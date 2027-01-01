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
#include "common/memstream.h"
#include "common/ptr.h"

#include "common/formats/iff_container.h"

#include "graphics/cursorman.h"

#include "image/pict.h"

#include "director/director.h"
#include "director/accelerator.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/overview.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/sprite.h"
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
 *   -  long: size of the names, the same in words (1003: a long), names with their length in a word.
 *      The settings of a bullet chart follow its name, again with their length in a word
 */

namespace Director {

const uint kMaxNestedOverviews = 6;

/*
 * Settings of a bullet chart, words if nothing else is said:
 *
 *    2  number of the speed in its menu
 *    4  speed in quarter pixels per step
 *    6  delay before each line, 10 before the first and 12 after the last one: numbers in a menu
 *    8  most space between two lines
 *   16  byte: lines are centered
 *   18  wait for a click after each line
 *   20  byte: the title moves too
 *   24  origin of the lines
 *   26  sign in front of the lines
 *  128  title and six lines, 256 bytes each: length, text
 * 1930  length of the styles, styles of the title and the lines: font, face, size, color, background, ink
 */
const uint kChartLines = 7;
const uint kChartLineSize = 256;
const uint kChartText = 128;
const uint kChartStyles = 1932;
const uint kChartStyleSize = 20;

bool Overview::isOverview(const Common::Path &path) {
	Common::MacFinderInfo info;
	return Common::MacResManager::getFileFinderInfo(path, info) && info.type == MKTAG('V', 'W', 'O', 'V');
}

Common::Rect Overview::getStageRect(const Common::Path &path) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::MacResManager::openFileOrDataFork(path));
	Common::Rect rect;

	if (stream) {
		stream->skip(2);
		rect.top = stream->readSint16BE();
		rect.left = stream->readSint16BE();
		rect.bottom = stream->readSint16BE();
		rect.right = stream->readSint16BE();
	}

	// The first ones do not have it
	return rect.isValidRect() && !rect.isEmpty() ? rect : Common::Rect(640, 480);
}

Overview *Overview::load(const Common::Path &path) {
	if (!isOverview(path))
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

		if (icon.kind == kOverviewBulletChart) {
			stream->skip((length & 1) + 2);
			icon.settings.resize(kChartStyles + 2 * kChartStyleSize);
			if (stream->read(icon.settings.data(), icon.settings.size()) != icon.settings.size())
				icon.settings.clear();
		}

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
	_overviewIsSkipped = false;
	clearOverviewClips();
	getSoundManager()->stopSound(1);	// The next column starts its sound again, also if it is the same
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
		_overviewSound = Common::Point();
		_overviewUsesTimer = true;	// Without a movie
		for (uint i = 0; i < column.size(); i++) {
			const OverviewIcon &icon = column[i];

			switch (icon.kind) {
			case kOverviewMovie: {
				const Common::Path path = findMoviePath(icon.name, true, true, folder);
				if (path.empty()) {
					warning("Window::playOverviewColumn(): Movie '%s' not found", icon.name.c_str());
				} else if (!i && !(icon.flags & (kOverviewHasPosition | kOverviewNoSound)) && (!icon.delay || g_director->getVersion() < 100)) {
					// The first movie is the stage, the others are clips on it. In Director one with a delay is a clip too
					movie = path;
					_overviewRepeats = icon.repeats;
					_overviewUsesTimer = icon.flags & kOverviewUseTimer;
				} else {
					OverviewClip *clip = new OverviewClip();
					clip->icon = icon;
					clip->icon.name = path.toString(g_director->_dirSeparator);
					if (_overviewSound.x)	// The first icon with sound has the channel
						clip->icon.flags |= kOverviewNoSound;

					_overviewClips.push_back(clip);
					if (movie.empty())
						_overviewUsesTimer = false;
				}
				break;
			}

			case kOverviewAccelerator: {
				const Common::Path path = findPath(icon.name, true, true, false, nullptr, folder);
				if (path.empty()) {
					warning("Window::playOverviewColumn(): Accelerator movie '%s' not found", icon.name.c_str());
				} else {
					movie = path;
					_overviewRepeats = icon.repeats;
					_overviewUsesTimer = icon.flags & kOverviewUseTimer;
				}
				break;
			}

			case kOverviewSound:
				if (!_overviewSound.x)
					_overviewSound = Common::Point(icon.values[0], icon.values[1]);
				break;

			case kOverviewMacPaint:
			case kOverviewPict:
			case kOverviewGlue: {
				const Common::Path path = findPath(icon.name, true, true, false, nullptr, folder);
				if (path.empty() || !loadOverviewDocument(icon, path))
					warning("Window::playOverviewColumn(): Cannot load document '%s'", icon.name.c_str());
				break;
			}

			case kOverviewTimer:
				_overviewSeconds = atoi(icon.name.c_str());
				break;

			case kOverviewNested: {
				const Common::Path path = findPath(icon.name, true, true, false, nullptr, folder);
				if (path.empty() || !startOverview(path))
					warning("Window::playOverviewColumn(): Overview '%s' not found", icon.name.c_str());
				break;
			}

			case kOverviewBulletChart:
				if (!loadOverviewChart(icon, movie.empty() && _overviewClips.empty() && _overviewCharts.empty() && !_overviewSound.x))
					warning("Window::playOverviewColumn(): Cannot load bullet chart");
				else if (movie.empty())
					_overviewUsesTimer = false;
				break;

			default:
				if (icon.kind > kOverviewTransition && icon.kind < kOverviewBulletChart) {
					delete _puppetTransition;

					// Director has quarter seconds for the whole transition in place of the ticks
					_puppetTransition = new TransParams(CLIP<int>(icon.values[0], 0, 120) * 250, 0, icon.values[1] ? icon.values[1] : 16, (TransitionType)(icon.kind - kOverviewTransition));
					if (g_director->getVersion() < 100)
						_puppetTransition->stepTicks = MAX<int>(icon.values[0], 0);
				} else {
					warning("STUB: Window::playOverviewColumn(): Kind %d '%s'", icon.kind, icon.name.c_str());
				}
				break;
			}
		}

		if (movie.empty() && _overviewClips.empty() && !_overviewDocument && _overviewCharts.empty() && !_overviewSound.x)
			continue;

		if (movie.empty()) {
			// Clips, documents, charts and sounds are on an empty stage. The overview itself is loaded as a movie without anything
			movie = overview->_path;
			_overviewRepeats = 1;
		}

		_overviewIsStarting = true;
		_nextMovie.movie = movie.toString(g_director->_dirSeparator);
		_nextMovie.frameI = 1;		// It may be the one which has just ended
		return true;
	}

	return false;
}

void Window::clearOverviewClips() {
	for (auto &clip : _overviewClips) {
		delete clip->movie;
		delete clip;
	}

	_overviewClips.clear();
	delete _overviewDocument;
	_overviewDocument = nullptr;
	for (auto &chart : _overviewCharts)
		delete chart;

	_overviewCharts.clear();
	_overviewHasSound = false;
	_overviewSoundMovie = nullptr;
	_overviewSound = Common::Point();
	_resetScreen = true;
}

bool Window::loadOverviewDocument(const OverviewIcon &icon, const Common::Path &path) {
	const int kHeaderSize = 512, kPaintWidth = 576, kPaintHeight = 720;
	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::MacResManager::openFileOrDataFork(path));
	if (!stream || stream->size() <= kHeaderSize)
		return false;

	if (icon.kind == kOverviewGlue) {
		// Two rectangles, a picture for each page, the offsets of the pages, the offset of these offsets
		stream->seek(-4, SEEK_END);
		const uint32 pages = stream->readUint32BE();
		const int count = ((int64)stream->size() - pages) / 4 - 1;
		if (count < 1)
			return false;

		stream->seek(pages + (CLIP<int>(icon.delay, 1, count) - 1) * 4);
		const uint32 start = stream->readUint32BE();
		const uint32 end = stream->readUint32BE();
		if (start >= end || end > stream->size())
			return false;

		// Like a PICT file
		const uint32 size = kHeaderSize + end - start;
		byte *data = (byte *)calloc(size, 1);
		stream->seek(start);
		stream->read(data + kHeaderSize, end - start);
		stream.reset(new Common::MemoryReadStream(data, size, DisposeAfterUse::YES));
	}

	Graphics::ManagedSurface *document;
	Common::Point origin;
	if (icon.kind == kOverviewMacPaint) {
		stream->seek(kHeaderSize);
		Common::PackBitsReadStream bits(*stream);
		document = new Graphics::ManagedSurface(kPaintWidth, kPaintHeight, _wm->_pixelformat);

		for (int y = 0; y < kPaintHeight; y++) {
			byte row[kPaintWidth / 8] = { 0 };
			bits.read(row, sizeof(row));
			for (int x = 0; x < kPaintWidth; x++)
				document->setPixel(x, y, (row[x / 8] & (0x80 >> (x % 8))) ? _wm->_colorBlack : _wm->_colorWhite);
		}
	} else {
		stream->seek(kHeaderSize + 2);

		origin.y = stream->readSint16BE();
		origin.x = stream->readSint16BE();
		stream->seek(0);

		Image::PICTDecoder pict;
		pict.setFontManager(_wm->_fontMan);
		if (!pict.loadStream(*stream) || !pict.getSurface())
			return false;

		const Graphics::Palette &palette = pict.getPalette();
		Graphics::Surface *surface = pict.getSurface()->convertTo(_wm->_pixelformat, palette.data(), palette.size(),
				_wm->getPalette(), _wm->getPaletteSize(), Graphics::kDitherNaive);
		document = new Graphics::ManagedSurface();
		document->copyFrom(*surface);
		surface->free();
		delete surface;
	}

	delete _overviewDocument;
	_overviewDocument = document;
	// The icon has the point of the document which is at the top left of the stage
	_overviewDocumentPos = origin - Common::Point(icon.values[1], icon.values[0]);
	return true;
}

void Window::drawStage(Graphics::ManagedSurface *blitTo, const Common::Rect &rect) {
	blitTo->fillRect(rect, _stageColor);
	if (_overviewDocument) {
		Common::Rect source = rect;
		source.translate(-_overviewDocumentPos.x, -_overviewDocumentPos.y);
		source.clip(_overviewDocument->getBounds());
		if (!source.isEmpty())
			blitTo->simpleBlitFrom(*_overviewDocument, source, _overviewDocumentPos + Common::Point(source.left, source.top));
	}
}

// Frames of a delay from its number in the menu
static int getChartDelay(int16 number) {
	static const byte steps[] = { 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 40, 48, 56, 64, 72, 80, 100, 120, 140, 160, 200 };
	return 3 * (number >= 0 && number < ARRAYSIZE(steps) ? steps[number] : 240) - 6;
}

// The part of the text which is not empty
static Common::Rect getInkRect(const Common::String &text, const Graphics::Font *font) {
	Graphics::ManagedSurface surface(font->getStringWidth(text) + 2, font->getFontHeight(), Graphics::PixelFormat::createFormatCLUT8());
	font->drawString(&surface, text, 1, 0, surface.w, 1);

	Common::Rect ink;
	for (int y = 0; y < surface.h; y++)
		for (int x = 0; x < surface.w; x++)
			if (surface.getPixel(x, y)) {
				const Common::Rect pixel(x, y, x + 1, y + 1);
				if (ink.isEmpty())
					ink = pixel;
				else
					ink.extend(pixel);
			}

	return ink;
}

bool Window::loadOverviewChart(const OverviewIcon &icon, bool isFirst) {
	if (icon.settings.empty())
		return false;

	const byte *settings = icon.settings.data();
	const int16 speedNumber = READ_BE_INT16(settings + 2);
	const int speed = READ_BE_INT16(settings + 4);
	const int origin = READ_BE_INT16(settings + 24);
	if (speed <= 0)
		return false;

	OverviewChart *chart = new OverviewChart();
	_overviewCharts.push_back(chart);
	chart->clipsBelow = _overviewClips.size();
	chart->usesTimer = icon.flags & kOverviewUseTimer;
	chart->waitForClick = isFirst && READ_BE_INT16(settings + 18);	// Only the first one with a score waits, a document has none
	chart->sign = (OverviewSign)READ_BE_INT16(settings + 26);

	if (origin >= kOriginWipeRight && origin <= kOriginDissolve) {
		static const TransitionType types[] = { kTransWipeRight, kTransWipeLeft, kTransDissolvePixels };
		const bool isDissolve = origin == kOriginDissolve;
		chart->transition = types[origin - kOriginWipeRight];
		chart->transDuration = CLIP((30 - speedNumber) / (isDissolve ? 1 : 3), 0, 127) * 250;
		chart->transChunkSize = isDissolve ? 1 : 4;
	}

	Common::Array<OverviewChart::Line> &lines = chart->lines;
	uint used = 0;		// Without the empty lines at the end
	for (uint i = 0; i < kChartLines; i++) {
		const byte *text = settings + kChartText + i * kChartLineSize;
		const byte *style = settings + kChartStyles + (i ? kChartStyleSize : 0);
		if (!i && !text[0])
			continue;

		OverviewChart::Line line;
		line.text = Common::String((const char *)text + 1, text[0]);
		line.font = _wm->_fontMan->getFont(Graphics::MacFont(READ_BE_UINT16(style), READ_BE_UINT16(style + 4), style[2]));
		line.color = _wm->findBestColor(style[6], style[8], style[10]);
		line.backColor = _wm->findBestColor(style[12], style[14], style[16]);
		if (READ_BE_UINT16(style + 18) == kInkTypeCopy)
			line.back = getInkRect(line.text, line.font);

		line.isTitle = !i;
		lines.push_back(line);
		if (text[0])
			used = lines.size();
	}

	lines.resize(used);

	const byte *lineStyle = settings + kChartStyles + kChartStyleSize;
	const int fontSize = READ_BE_UINT16(lineStyle + 4);
	const int lineHeight = _wm->_fontMan->getFont(Graphics::MacFont(READ_BE_UINT16(lineStyle), fontSize, lineStyle[2]))->getFontHeight();
	const bool hasSign = chart->sign > kSignNoneCentered;
	int width = 0, height = 0;
	for (auto &line : lines) {
		width = MAX(width, line.font->getStringWidth(line.text) + 2);
		height += line.isTitle ? line.font->getFontHeight() : lineHeight;
	}

	const Common::Rect stage = Overview::getStageRect(_overviews.back()->_path);
	const int gaps = (int)used - 1;
	const int spacing = gaps > 0 ? CLIP<int>((stage.height() - height) / gaps, 0, MAX<int>(READ_BE_INT16(settings + 8), 0)) : 0;
	const int indent = hasSign ? lineHeight * 5 / 4 : 0;
	Common::Point pos(stage.width() / 2 - width / 2, stage.height() / 2 - (height + gaps * spacing) / 2);
	if (icon.flags & kOverviewHasPosition)
		pos = Common::Point(icon.values[1] + indent, icon.values[0]);

	switch (chart->sign) {
	case kSignFlyingHand:
	case kSignFlyingArrow:
		chart->signSteps = MAX(pos.x * 4 / (2 * speed) + 1, 1);
		chart->signWay = chart->signSteps > 1 ? pos.x / (chart->signSteps - 1) : 0;
		break;

	case kSignAnimatedCheck:
		chart->signSteps = 5;
		break;

	default:
		chart->signSteps = hasSign ? 1 : 0;
		break;
	}

	chart->signSize = fontSize <= 12 ? 0 : fontSize <= 24 ? 1 : 2;

	int frame = getChartDelay(READ_BE_INT16(settings + 10));
	for (auto &line : lines) {
		const int lineWidth = line.font->getStringWidth(line.text) + 2;
		line.end = pos;

		if (settings[16])		// Around the position, or the left side of the block
			line.end.x -= lineWidth / 2;
		if (line.isTitle)
			line.end.x -= indent;
		line.start = line.end;
		pos.y += (line.isTitle ? line.font->getFontHeight() : lineHeight) + spacing;

		if ((!line.isTitle || settings[20]) && origin < kOriginStationary) {
			if (origin == kOriginLeft || origin == kOriginTopLeft || origin == kOriginBottomLeft)
				line.start.x = -lineWidth;
			else if (origin == kOriginRight || origin == kOriginTopRight || origin == kOriginBottomRight)
				line.start.x = stage.width();
			if (origin == kOriginTop || origin == kOriginTopRight || origin == kOriginTopLeft)
				line.start.y = -lineHeight;
			else if (origin == kOriginBottom || origin == kOriginBottomRight || origin == kOriginBottomLeft)
				line.start.y = stage.height();

			// All steps are the same in the direction of the longer way, the first one starts further away for this
			Common::Point way = line.end - line.start;
			int16 &longer = ABS(way.x) > ABS(way.y) ? way.x : way.y;
			line.steps = ABS(longer) * 4 / speed + 1;
			longer = (longer < 0 ? -1 : 1) * speed * line.steps / 4;
			line.start = line.end - way;
		}

		line.first = frame;
		frame += line.steps + chart->signSteps + getChartDelay(READ_BE_INT16(settings + (&line == &lines.back() ? 12 : 6)));
	}

	chart->length = frame;

	return true;
}

void Window::stepOverviewCharts() {
	bool hasChanged = false;
	if (isOverviewChartWaiting())
		return;

	for (auto &chart : _overviewCharts) {
		if (chart->isOver() || g_system->getMillis() < chart->nextTime)
			continue;

		chart->frame++;
		// A late step does not delay the next one
		const uint32 now = g_system->getMillis();
		chart->nextTime = (now < chart->nextTime + 1000 / 30 ? chart->nextTime : now) + 1000 / 30;
		hasChanged = true;

		for (auto &line : chart->lines) {
			const int step = chart->frame - line.first + 1;
			if (step == 1 && chart->transition && !line.isTitle) {
				_overviewTransitionRect = Common::Rect(line.end.x, line.end.y, line.end.x + line.font->getStringWidth(line.text) + 2, line.end.y + line.font->getFontHeight());
				if (chart->signSteps == 1)
					_overviewTransitionRect.extend(chart->getSignRect(line));
				playTransition(0, kRenderModeNormal, chart->transDuration, 1, chart->transChunkSize, chart->transition, CastMemberID());
				_overviewTransitionRect = Common::Rect();
			}

			if (step == line.steps + chart->signSteps && chart->waitForClick) {
				Score *score = _currentMovie->getScore();
				score->_waitForClick = true;
				score->_waitForClickCursor = false;
				score->renderCursor(getMousePos());
			}
		}
	}

	if (hasChanged)
		render();
}

// Everything stands still until the click
bool Window::isOverviewChartWaiting() const {
	return !_overviewCharts.empty() && _overviewCharts[0]->waitForClick && _currentMovie->getScore()->_waitForClick;
}

// Charts are between the movies, in the order of the icons
void Window::drawOverviewLayers(Graphics::ManagedSurface *blitTo) {
	const Common::Rect bounds = blitTo->getBounds();
	drawStage(blitTo, bounds);

	for (uint i = 0; i <= _overviewClips.size(); i++) {
		Movie *movie = i ? _overviewClips[i - 1]->movie : _currentMovie;
		if (!i || _overviewClips[i - 1]->isVisible())
			for (auto &channel : movie->getScore()->_channels)
				if (channel->_visible && !channel->_hideFromStage)
					inkBlitFrom(channel, bounds, blitTo);
		for (auto &chart : _overviewCharts)
			if (chart->clipsBelow == i)
				chart->draw(blitTo);
	}
}

Common::Rect OverviewChart::getSignRect(const Line &line) const {
	// Dot, square, hand, check, arrow
	static const byte sizes[][3][2] = {
		{ { 8, 8 }, { 12, 12 }, { 26, 26 } },
		{ { 8, 8 }, { 15, 15 }, { 26, 26 } },
		{ { 17, 11 }, { 29, 18 }, { 41, 25 } },
		{ { 17, 12 }, { 28, 19 }, { 44, 31 } },
		{ { 19, 12 }, { 32, 20 }, { 44, 27 } }
	};

	const int kind = sign <= kSignSquare ? sign - kSignDot : 2 + (sign - kSignHand) / 2;
	const byte *size = sizes[CLIP<int>(kind, 0, ARRAYSIZE(sizes) - 1)][signSize];
	const int half = line.font->getFontHeight() / 2;
	const Common::Point corner(line.end.x - half - size[0] + 1, line.end.y + half - size[1] / 2);

	return Common::Rect(corner.x, corner.y, corner.x + size[0], corner.y + size[1]);
}

// shortcut: simple shapes of the right size, the pictures are part of the original program
void OverviewChart::drawSign(Graphics::ManagedSurface *surface, const Line &line, int step) const {
	Common::Rect rect = getSignRect(line);
	const int w = rect.width(), h = rect.height();
	int columns = w;

	if (sign == kSignFlyingHand || sign == kSignFlyingArrow)
		rect.translate(-signWay * MAX(signSteps - step, 0), 0);
	else if (sign == kSignAnimatedCheck && step < signSteps)
		columns = w * 3 / 5;

	for (int x = 0; x < columns; x++) {
		int top = 0, bottom = h;
		switch (sign) {
		case kSignDot:
			top = (h - (int)sqrt((double)(w * w - (2 * x + 1 - w) * (2 * x + 1 - w)))) / 2;
			bottom = h - top;
			break;

		case kSignSquare:
			break;

		case kSignCheck:
		case kSignAnimatedCheck:
			top = x < w / 3 ? h / 3 + x * h / w : (w - 1 - x) * (h * 2 / 3) / (w - w / 3);
			bottom = MIN(top + h / 3 + 2, h);
			break;

		default:
			top = x < w / 3 ? h / 3 : (x - w / 3) * (h / 2) / (w - w / 3);
			bottom = h - top;
			break;
		}

		surface->fillRect(Common::Rect(rect.left + x, rect.top + top, rect.left + x + 1, rect.top + bottom), line.color);
	}
}

void OverviewChart::draw(Graphics::ManagedSurface *surface) const {
	for (const auto &line : lines) {
		const int step = frame - line.first + 1;
		if (step < 1)
			break;

		const Common::Point way = line.end - line.start;
		const int moved = MIN(step, line.steps);
		const Common::Point pos(line.start.x + way.x * moved / line.steps, line.start.y + way.y * moved / line.steps);
		if (!line.back.isEmpty()) {
			Common::Rect back = line.back;
			back.translate(pos.x, pos.y);
			surface->fillRect(back, line.backColor);
		}

		line.font->drawString(surface, line.text, pos.x + 1, pos.y, surface->w, line.color);

		// With an effect the sign appears together with its line
		const int signStep = step - line.steps + (transition && signSteps == 1 ? 1 : 0);
		if (signSteps && signStep > 0 && !line.isTitle)
			drawSign(surface, line, signStep);
	}
}

static bool hasSoundInScore(const Score *score) {
	for (const auto &frame : score->_scoreCache)
		if (frame->_mainChannels.soundType1 || frame->_mainChannels.soundType2)
			return true;
	return false;
}

// The place of the first sprite in the first frame, the position of an icon is relative to it.
// If that frame is empty it moves the sprites as it is
static Common::Point getFirstPosition(const Score *score) {
	if (!score->_scoreCache.empty())
		for (const auto &sprite : score->_scoreCache[0]->_sprites)
			if (sprite->_spriteType != kInactiveSprite)
				return sprite->_startPoint;
	return Common::Point();
}

// It has a window of its own in the middle of the screen, the stage is hidden and the desktop visible around it
static void drawAcceleratorWindow(Graphics::ManagedSurface *g, const Common::Rect &r) {
	const uint32 black = g_director->_wm->_colorBlack, white = g_director->_wm->_colorWhite;
	for (int y = 0; y < g->h; y++)
		for (int x = 0; x < g->w; x++)
			g->setPixel(x, y, (x + y) & 1 ? white : black);

	g->frameRect(Common::Rect(r.left - 1, r.top - 1, r.right + 1, r.bottom + 1), black);
	g->fillRect(Common::Rect(r.right + 1, r.top + 1, r.right + 3, r.bottom + 3), black);
	g->fillRect(Common::Rect(r.left + 1, r.bottom + 1, r.right + 3, r.bottom + 3), black);
}

// Plays it on the stage, the script waits until it is over
void Window::playAccelerator(const Common::Path &path, const AcceleratorOptions &options) {
	Common::SharedPtr<Archive> archive = g_director->openArchive(path);
	if (!archive)
		return;

	Movie *movie = new Movie(this);
	movie->_isEmbedded = true;		// The stage stays as it is
	movie->_acceleratorTempo = options.tempo;
	movie->_acceleratorScreen = Common::Point(_window->getInnerDimensions().width(), _window->getInnerDimensions().height());
	movie->setArchive(archive);

	if (!movie->loadArchive()) {
		warning("Window::playAccelerator(): Cannot load '%s'", path.toString().c_str());
		delete movie;
		return;
	}

	movie->_isEmbedded = false;

	Movie *stageMovie = _currentMovie;
	const CastMemberID palette = g_director->_lastPalette;
	const bool isNew = _newMovieStarted;
	const bool isPaused = _playbackPaused;
	Score *score = movie->getScore();
	const int length = score->getFramesNum() - 1;
	const bool hasSound = options.hasSound && hasSoundInScore(score);
	int repeats = options.repeats;
	bool isOver = false;

	_currentMovie = movie;
	_newMovieStarted = _playbackPaused = false;
	score->_haveInteractivity = false;
	score->setCurrentFrame(1);
	score->startPlay();

	const Accelerator *accelerator = movie->getCast()->_accelerator;
	if (accelerator->_width < movie->_acceleratorScreen.x || accelerator->_height < movie->_acceleratorScreen.y) {
		Common::Rect rect(accelerator->_width, accelerator->_height);
		rect.moveTo(accelerator->_position);
		drawAcceleratorWindow(_window->getWindowSurface(), rect);
		_window->setDirty(true);
	}

	const bool isCursorVisible = CursorMan.showMouse(false);
	_isPlayingAccelerator = true;
	_acceleratorTakesKeys = !options.stopsOnClick;

	do {
		for (int i = 1; i <= length && !isOver; i++) {
			if (i == 1)
				score->setCurrentFrame(1);
			score->step();
			if (!options.hasSound)
				score->_currentFrame->_mainChannels.sound1 = score->_currentFrame->_mainChannels.sound2 = CastMemberID();
			score->renderFrame(i);

			do {
				// Later the movie on the stage gets the events
				if (!options.dropsEvents)
					_currentMovie = stageMovie;
				const bool isClicked = g_director->processSysEvents(true, options.dropsEvents);
				_currentMovie = movie;

				if (isClicked && score->_waitForClick)
					score->_waitForClick = false;
				else if (isClicked && options.stopsOnClick)
					isOver = true;
				if (g_director->shouldQuit() || (!options.stopsOnClick && !_acceleratorTakesKeys) || (options.hasRect && !options.rect.contains(getMousePos())))
					isOver = true;

				g_director->draw();
				if (!isOver)
					g_director->delayMillis(getIdleTime());
			} while (!isOver && score->isWaitingForNextFrame());
		}
	} while (!isOver && (--repeats > 0 || options.isEndless));

	_isPlayingAccelerator = _acceleratorTakesKeys = false;
	CursorMan.showMouse(isCursorVisible);
	if (hasSound) {
		getSoundManager()->stopSound(1);
		getSoundManager()->stopSound(2);
	}

	_currentMovie = stageMovie;
	if (options.dropsEvents) {		// The release of the click must not find an earlier press
		stageMovie->_currentMouseDownChannelId = 0;
		stageMovie->_currentMouseDownCastID = stageMovie->_currentMouseDownSpriteScriptID = CastMemberID();
	}

	_newMovieStarted = isNew;
	_playbackPaused = isPaused;
	delete movie;

	if (g_director->_lastPalette != palette) {
		g_director->_lastPalette = palette;
		if (g_director->hasPalette(palette))
			g_director->setPalette(palette);
	}

	if (options.updatesStage)
		_resetScreen = true;
}

void Window::startOverviewClips() {
	if (_overviewClips.empty() && !_overviewSound.x)
		return;

	Movie *stageMovie = _currentMovie;
	_overviewHasSound = hasSoundInScore(stageMovie->getScore());
	_overviewSoundMovie = _overviewHasSound ? stageMovie : nullptr;

	for (uint i = 0; i < _overviewClips.size(); i++) {
		OverviewClip *clip = _overviewClips[i];
		Common::SharedPtr<Archive> archive = g_director->openArchive(Common::Path(clip->icon.name, g_director->_dirSeparator));

		Movie *movie = new Movie(this);
		movie->_isEmbedded = true;
		movie->_isClip = true;
		if (archive)
			movie->setArchive(archive);

		if (!archive || !movie->loadArchive()) {
			warning("Window::startOverviewClips(): Cannot load '%s'", clip->icon.name.c_str());
			delete movie;
			delete clip;
			for (auto &chart : _overviewCharts)
				if (chart->clipsBelow > i)
					chart->clipsBelow--;

			_overviewClips.remove_at(i--);
			continue;
		}

		clip->movie = movie;

		Score *score = movie->getScore();
		score->_haveInteractivity = false;
		if (g_director->getVersion() >= 100 && movie->getCast()->_version < kFileVer100)	// VideoWorks movies have no tempo for Director
			score->_frameTicks = 16;
		if (!_overviewHasSound && !(clip->icon.flags & kOverviewNoSound) && hasSoundInScore(score)) {
			_overviewHasSound = true;
			_overviewSoundMovie = movie;
		}

		if (clip->icon.flags & kOverviewHasPosition)
			score->_offset = Common::Point(clip->icon.values[1], clip->icon.values[0]) - getFirstPosition(score);
		if (clip->icon.flags & kOverviewNewColumn)		// It starts the page, but it is not the stage itself
			setStageColor(movie->_stageColor);

		if (clip->icon.delay <= 0 || (clip->icon.flags & kOverviewShowFirst)) {
			_currentMovie = movie;
			score->setCurrentFrame(1);
			score->startPlay();
			clip->isStarted = true;
			_currentMovie = stageMovie;
		}
	}

	if (!_overviewHasSound && _overviewSound.x) {
		getSoundManager()->_synthPlace = Common::Point(240, 154);	// The usual one of cells
		getSoundManager()->playExternalSound(_overviewSound.x, _overviewSound.y, 1);
	}
}

void Window::stepOverviewClips() {
	if (_overviewClips.empty() || isOverviewChartWaiting())
		return;

	Movie *stageMovie = _currentMovie;
	for (auto &clip : _overviewClips) {
		if (clip->isOver || g_system->getMillis() < _overviewStartTime + MAX<int>(clip->icon.delay, 0) * 1000 / 60)
			continue;

		Score *score = clip->movie->getScore();
		const int frame = clip->isStarted ? score->getCurrentFrameNum() : 0;
		_currentMovie = clip->movie;
		if (!score->_nextFrameTime)		// The first frame has its time too
			score->setCurrentFrame(1);

		if (!clip->isStarted) {
			score->startPlay();
			score->setCurrentFrame(1);
			clip->isStarted = true;
		}

		score->step();
		if (score->getCurrentFrameNum() != frame)
			score->playSoundChannel(false);
		_currentMovie = stageMovie;

		if (clip->isOver && !clip->isVisible())
			_resetScreen = true;
	}

	render();
}

bool Window::isOverviewColumnOver() const {
	bool usesTimer = _overviewUsesTimer;

	if (_overviewIsSkipped)
		return true;
	if (!_overviewMovieIsOver && !usesTimer)
		return false;

	for (auto &chart : _overviewCharts) {
		if (chart->usesTimer)
			usesTimer = true;
		else if (!chart->isOver())
			return false;
	}

	for (auto &clip : _overviewClips) {
		if (clip->icon.flags & kOverviewUseTimer)
			usesTimer = true;
		else if (!clip->isOver)
			return false;
	}

	return !usesTimer || g_system->getMillis() >= _overviewStartTime + _overviewSeconds * 1000;
}

// Alone each movie has its own sound
bool Window::hasOverviewSound(Movie *movie) const {
	return (_overviewClips.empty() && !_overviewSound.x) || movie == _overviewSoundMovie;
}

Common::Array<Channel *> Window::getStageChannels() const {
	Common::Array<Channel *> channels = _currentMovie->getScore()->_channels;
	for (auto &clip : _overviewClips)
		if (clip->isVisible())
			channels.push_back(clip->movie->getScore()->_channels);
	return channels;
}

// Called at the end of a movie, false if it has to be played again
bool Window::endOverviewMovie(Movie *movie) {
	for (auto &clip : _overviewClips) {
		if (clip->movie == movie) {
			clip->isOver = --clip->icon.repeats <= 0;
			return clip->isOver;
		}
	}

	_overviewMovieIsOver = !_overviews.empty() && --_overviewRepeats <= 0;
	return _overviewMovieIsOver;
}

} // End of namespace Director
