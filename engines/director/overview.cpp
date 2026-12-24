/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/macresman.h"
#include "common/ptr.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/overview.h"
#include "director/score.h"
#include "director/util.h"
#include "director/window.h"

/*
 * The documents of an overview only have a data fork:
 *
 *   0  version: 1002, 1003 since Director 1.1
 *   2  4 words: stage rectangle (1002: the last two are its height and width)
 *  16  long: size of the rest
 *  20  long: size of the icon table
 *  24  4 words: number of icons, first free one, first icon, last icon. They count from 1
 *  32  icons: kind, flags, 4 words place in the overview window, offset of the name in words (1003: a long),
 *      next icon, previous icon, two values, delay in ticks, number of times
 *   -  long: size of the names, the same in words (1003: a long), names with their length in a word
 */

namespace Director {

const uint kMaxNestedOverviews = 6;

Overview *Overview::load(const Common::Path &path) {
	Common::MacFinderInfo info;
	if (!Common::MacResManager::getFileFinderInfo(path, info) || info.type != MKTAG('V', 'W', 'O', 'V'))
		return nullptr;

	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::MacResManager::openFileOrDataFork(path));
	if (!stream)
		return nullptr;

	const uint32 headerSize = 32;
	if (stream->size() < headerSize)
		return nullptr;

	const uint16 version = stream->readUint16BE();
	if (version != 1002 && version != 1003) {
		warning("Overview::load(): Unknown version %d", version);
		return nullptr;
	}
	const bool hasLongs = version == 1003;

	stream->seek(24);
	const uint16 count = stream->readUint16BE();
	stream->skip(2);
	uint16 next = stream->readUint16BE();
	const uint32 iconSize = hasLongs ? 28 : 26;
	const int64 names = 32 + count * iconSize + (hasLongs ? 8 : 6);

	Overview *overview = new Overview();
	overview->_path = path;

	// The links must not go round in circles
	for (uint i = 0; next && next <= count && i < count; i++) {
		if (headerSize + next * iconSize > stream->size())
			break;
		stream->seek(headerSize + (next - 1) * iconSize);

		OverviewIcon icon;
		icon.kind = stream->readUint16BE();
		icon.flags = stream->readUint16BE();
		stream->skip(8);
		const uint32 nameOffset = hasLongs ? stream->readUint32BE() : stream->readUint16BE();
		next = stream->readUint16BE();
		stream->skip(2);
		icon.values[0] = stream->readSint16BE();
		icon.values[1] = stream->readSint16BE();
		icon.delay = stream->readSint16BE();
		icon.repeats = stream->readSint16BE();

		const int64 namePos = names + (int64)nameOffset * 2;
		if (stream->eos() || namePos + 2 > stream->size()) {
			warning("Overview::load(): Invalid icon");
			break;
		}
		stream->seek(namePos);
		const uint16 length = stream->readUint16BE();
		icon.name = stream->readString(0, MIN<int64>(length, stream->size() - stream->pos())).decode(Common::kMacRoman).encode();

		debugC(2, kDebugLoading, "Overview::load(): kind: %d, flags: 0x%02x, values: %d %d, delay: %d, repeats: %d, '%s'",
				icon.kind, icon.flags, icon.values[0], icon.values[1], icon.delay, icon.repeats, icon.name.c_str());
		overview->_icons.push_back(icon);
	}

	return overview;
}

Common::Array<OverviewIcon> Overview::readColumn() {
	Common::Array<OverviewIcon> column;

	while (_next < _icons.size() && (column.empty() || !(_icons[_next].flags & kOverviewNewColumn)))
		column.push_back(_icons[_next++]);

	return column;
}

bool Window::startOverview(const Common::Path &path) {
	Overview *overview = _overviews.size() < kMaxNestedOverviews ? Overview::load(path) : nullptr;
	if (!overview)
		return false;

	debugC(1, kDebugLoading, "Window::startOverview(): %s", path.toString().c_str());
	_overviews.push_back(overview);
	return true;
}

// Sets the next movie, false if there is nothing to play
bool Window::playOverviewColumn() {
	bool isRewound = false;

	_overviewMovieIsOver = false;
	while (!_overviews.empty()) {
		Overview *overview = _overviews.back();
		const Common::String folder = overview->_path.getParent().toString(g_director->_dirSeparator);
		const Common::Array<OverviewIcon> column = overview->readColumn();

		if (column.empty()) {
			if (_overviews.size() > 1) {
				delete overview;
				_overviews.pop_back();
			} else if (isRewound) {
				return false;
			} else {
				overview->rewind();		// starts over like a movie
				isRewound = true;
			}
			continue;
		}

		Common::Path movie;
		for (uint i = 0; i < column.size(); i++) {
			const OverviewIcon &icon = column[i];

			switch (icon.kind) {
			case kOverviewMovie:
				// The first movie is the stage, the others are clips on it
				if (i || (icon.flags & (kOverviewHasPosition | kOverviewNoSound))) {
					warning("STUB: Window::playOverviewColumn(): Clip '%s'", icon.name.c_str());
					continue;
				}
				movie = findMoviePath(icon.name, true, true, folder);
				if (movie.empty())
					warning("Window::playOverviewColumn(): Movie '%s' not found", icon.name.c_str());
				_overviewRepeats = icon.repeats;
				_overviewUsesTimer = icon.flags & kOverviewUseTimer;
				break;
			case kOverviewTimer:
				_overviewSeconds = atoi(icon.name.c_str());
				break;
			case kOverviewNested: {
				const Common::Path path = findPath(icon.name, true, true, false, nullptr, folder);
				if (path.empty() || !startOverview(path))
					warning("Window::playOverviewColumn(): Overview '%s' not found", icon.name.c_str());
				break;
			}
			default:
				if (icon.kind > kOverviewTransition) {
					delete _puppetTransition;
					_puppetTransition = new TransParams(0, 0, icon.values[1] ? icon.values[1] : 16, (TransitionType)(icon.kind - kOverviewTransition));
					_puppetTransition->stepTicks = MAX<int>(icon.values[0], 0);
				} else {
					warning("STUB: Window::playOverviewColumn(): Kind %d '%s'", icon.kind, icon.name.c_str());
				}
				break;
			}
		}

		if (!movie.empty()) {
			_overviewEndTime = g_system->getMillis() + _overviewSeconds * 1000;
			_nextMovie.movie = movie.toString(g_director->_dirSeparator);
			_nextMovie.frameI = 1;		// It may be the one which has just ended
			return true;
		}
	}

	return false;
}

// Called at the end of a movie, false if it has to be played again
bool Window::endOverviewMovie() {
	_overviewMovieIsOver = !_overviews.empty() && --_overviewRepeats <= 0;
	return _overviewMovieIsOver;
}

} // End of namespace Director
