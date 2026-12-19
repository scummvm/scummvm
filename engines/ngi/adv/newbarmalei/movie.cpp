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

#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/newbarmalei/movie.h"

namespace NGI {

namespace Newbarmalei {

MoviePlayer::MoviePlayer(MovieHost &host, Vrt &context) : _host(host), _context(context) {
}

// Movie_play (4074C0)
int MoviePlayer::play(const Common::String &name, bool fadeIn, bool menuOnEscape, bool skipOnSpace) {
	_host.movieStart();

	_cues.loadFile(name + ".fls");
	_cues.begin();
	_useCues = true;

	const int result = playFrames(name + ".mv", 0, 0, fadeIn, menuOnEscape, skipOnSpace);

	_useCues = false;

	// the keys ESC that are waiting are dropped
	int key = 0;

	while (_host.peekKey(key) && key == kKeyEscape && !g_ngi->shouldQuit())
		_host.removeKey();

	return result;
}

// movie_play (47B590)
int MoviePlayer::playFrames(const Common::String &fileName, int dx, int dy, bool fadeIn, bool menuOnEscape, bool skipOnSpace) {
	NlLibrary library{Common::Path(fileName)};
	Common::Array<byte> header;

	// crash guard: the original takes the header of a library that did not open
	if (!library.isOpen() || !library.load(0, header) || header.size() < 16) {
		warning("MoviePlayer::playFrames: cannot read %s", fileName.c_str());

		return 0;
	}

	int result = 0;
	const bool paused = _host.setPaused(true);

	_context.setFadeRatio(0.0f);

	const uint32 table = READ_LE_UINT32(&header[0]);
	const int32 count = READ_LE_INT32(&header[8]);
	const uint32 delay = READ_LE_UINT32(&header[12]);
	uint32 time = g_system->getMillis();

	for (int32 i = 0; i < count; i++) {
		const uint32 entry = table + 8 * i;

		// crash guard: the original reads the entries behind the header
		if (entry + 8 > header.size())
			break;

		if (_useCues) {
			uint16 message = 0;

			if (_cues.onFrame(message))
				_host.sendCue(message);
		}

		const uint32 paletteIndex = READ_LE_UINT32(&header[entry]);
		const uint32 frameIndex = READ_LE_UINT32(&header[entry + 4]);
		Common::Array<byte> palette;
		Common::Array<byte> data;
		Ngb frame;
		bool haveFrame = false;

		if (paletteIndex)
			library.load(paletteIndex, palette);

		// crash guard: the original copies 1024 bytes of a palette member of any size
		if (palette.size() < 0x400)
			palette.clear();

		if (frameIndex) {
			library.load(frameIndex, data);
			haveFrame = !data.empty() && frame.load(data.data(), data.size());

			if (haveFrame && (dx || dy))
				frame.shiftOrigin(dx, dy);
		}

		if (!palette.empty()) {
			if (fadeIn) {
				fadeIn = false;

				if (haveFrame) {
					_context.putNgb(frame);
					_host.flush();
				}

				_host.fadeIn(palette.data());
			} else {
				_host.setPalette(palette.data());
			}
		}

		if (haveFrame)
			_context.putNgb(frame);

		_host.flush();

		int key = 0;

		if (_host.peekKey(key)) {
			if (key == kKeySpace) {
				if (skipOnSpace)
					break;
			} else {
				_host.removeKey();

				if (key == kKeyEscape && menuOnEscape) {
					result = _host.runMenu();

					if (result)
						break;
				}
			}
		}

		const int32 wait = static_cast<int32>(time + delay - g_system->getMillis());

		if (wait > 0 && !determinismActive())
			g_system->delayMillis(wait);

		time = g_system->getMillis();
	}

	_host.setPaused(paused);

	return result;
}

} // End of namespace Newbarmalei

} // End of namespace NGI
