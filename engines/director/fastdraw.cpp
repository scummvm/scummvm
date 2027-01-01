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

#include "graphics/managed_surface.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/movie.h"
#include "director/util.h"
#include "director/window.h"

#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"

namespace Director {

// A frame has only the changed rows. They are drawn straight to the screen, the sprites do not know about it
static void drawFastFrame(Common::SeekableReadStream &stream, Graphics::ManagedSurface *surface, const uint32 *colors) {
	const int kUnitSize = 4;		// Pixels, all have 8 bits
	const int kMaxUnits = 161;

	stream.skip(2);
	const uint rows = stream.readUint16BE();
	for (uint i = 0; i < rows; i++) {
		const int y = stream.readUint16BE();
		const uint segments = stream.readUint16BE() + 1;
		int x = 0;
		for (uint j = 0; j < segments; j++) {
			// The counts are stored as places in a list of copying instructions
			const byte repeated = stream.readByte();
			const byte color = stream.readByte();
			x += stream.readByte() * kUnitSize;

			const byte literal = stream.readByte();
			if (stream.eos() || repeated > kMaxUnits || literal > kMaxUnits) {
				warning("drawFastFrame(): Invalid data in row %d", y);
				return;
			}

			const int literalEnd = x + (literal ? kMaxUnits - literal : 0) * kUnitSize;
			const int end = literalEnd + (repeated ? kMaxUnits - repeated : 0) * kUnitSize;
			for (; x < end; x++) {
				const uint32 pixel = colors[x < literalEnd ? stream.readByte() : color];
				if (x < surface->w && y < surface->h)
					surface->setPixel(x, y, pixel);
			}
		}
	}
}

// FASTDRAW name: plays an animation which was loaded with the movie. VWFN lists the files, VWCI is the time of
// the frames and VWCF are the frames. How often is in FASTREPEAT, 0 until a key is pressed
void LB::b_vwFastDraw(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	Common::SharedPtr<Archive> archive = g_director->getCurrentMovie()->getArchive();
	bool isListed = false;
	for (auto &it : archive->getResourceIDList(MKTAG('V', 'W', 'F', 'N'))) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(archive->getResource(MKTAG('V', 'W', 'F', 'N'), it));
		isListed |= stream->readPascalString(false) == name;
	}

	Common::MacResManager file;
	if (!isListed || !file.open(findPath(name))) {
		warning("b_vwFastDraw(): No animation '%s'", name.c_str());
		return;
	}

	Common::ScopedPtr<Common::SeekableReadStream> info(file.getResource(MKTAG('V', 'W', 'C', 'I'), 1));
	const uint count = info ? info->readUint16BE() : 0;
	Common::Array<Common::SharedPtr<Common::SeekableReadStream>> frames;
	Common::Array<uint16> ticks;

	for (uint i = 1; i <= count; i++) {
		Common::SharedPtr<Common::SeekableReadStream> frame(file.getResource(MKTAG('V', 'W', 'C', 'F'), i));
		info->seek(i * 4);
		const uint16 time = info->readUint16BE();
		if (!frame || info->eos())
			break;

		frames.push_back(frame);
		ticks.push_back(MAX<uint16>(time, 2) + 1);		// The next one is drawn after the tick in which the time is over
	}

	if (frames.empty())
		return;

	uint32 colors[256];
	for (int i = 0; i < 256; i++)
		colors[i] = g_director->transformColor(i);

	const char *const kRepeat = "vwFastRepeat";
	int repeats = g_lingo->_globalvars.contains(kRepeat) ? MAX(g_lingo->_globalvars[kRepeat].asInt(), 0) : 1;
	const bool isEndless = !repeats;
	Window *window = g_director->getCurrentWindow();
	uint wait = 0;		// It goes on at once after the last frame
	while (isEndless || repeats-- > 0) {
		for (uint i = 0; i < frames.size(); i++) {
			g_director->delayMillis(wait);
			g_director->processSysEvents();
			if (!g_director->_pressedKeys.empty() || g_director->shouldQuit())
				return;

			frames[i]->seek(0);
			drawFastFrame(*frames[i], window->getSurface(), colors);
			window->setDirty(true);		// The sprites are not drawn again
			g_director->draw();
			wait = ticks[i] * 1000 / 60;
		}
	}
}

} // End of namespace Director
