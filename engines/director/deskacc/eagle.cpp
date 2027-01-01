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

#include "graphics/managed_surface.h"

#include "director/director.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/deskacc/deskacc.h"

namespace Director {

// Each pattern has the pixels of the one before
static const uint64 kDissolvePatterns[kDissolveSteps] = {
	0x8000000000000000, 0x8000000008000000, 0x8800000088000000, 0x8800220088002200, 0xaa002200aa002200,
	0xaa00aa00aa00aa00, 0xaa44aa00aa44aa00, 0xaa44aa11aa44aa11, 0xaa55aa11aa55aa11, 0xaa55aa55aa55aa55,
	0xee55aa55ee55aa55, 0xee55bb55ee55bb55, 0xff55bb55ff55bb55, 0xff55ff55ff55ff55, 0xffddff55ffddff55,
	0xffddff77ffddff77, 0xffffff77ffffff77, 0xfffffff7ffffff7f, 0xffffffffffffff7f, 0xffffffffffffffff
};

uint64 getDissolvePattern(int step) {
	return kDissolvePatterns[step - 1];
}

// The Stage changes to a color or to a picture, but not inside of the rectangles. Returns true after a click
static bool dissolveStage(uint32 color, const Graphics::ManagedSurface *picture, const Common::Array<Common::Rect> &keep, int ticks) {
	Window *window = g_director->getCurrentWindow();
	Graphics::ManagedSurface *surface = window->getSurface();
	bool stop = false;

	for (uint step = 0; step < ARRAYSIZE(kDissolvePatterns); step++) {
		if (stop)
			step = ARRAYSIZE(kDissolvePatterns) - 1;

		for (int y = 0; y < surface->h; y++) {
			const byte row = kDissolvePatterns[step] >> (56 - 8 * (y & 7));
			for (int x = 0; x < surface->w; x++) {
				if (!(row & (0x80 >> (x & 7))))
					continue;

				bool kept = false;
				for (auto &rect : keep)
					kept |= rect.contains(x, y);
				if (!kept)
					surface->setPixel(x, y, picture ? picture->getPixel(x, y) : color);
			}
		}

		window->setDirty(true);
		stop |= waitTicks(ticks);
	}

	return stop;
}

// MacDraw II: the Stage dissolves to white
void openEagle3() {
	dissolveStage(g_director->_wm->_colorWhite, nullptr, Common::Array<Common::Rect>(), 2);
}

// Scanner Tour: only up to five rectangles stay visible for some time
void openEagle4() {
	const int mode = savedVarVW('a').asInt(), hold = savedVarVW('d').asInt(), ticks = savedVarVW('f').asInt();
	Common::Array<Common::Rect> keep;
	for (char c = 'g'; c <= 'w'; c += 4) {		// Left, top, right and bottom
		int side[4];
		for (int i = 0; i < 4; i++)
			side[i] = savedVarVW(c + i).asInt();
		if (!side[3])
			break;
		if (side[0] < side[2] && side[1] < side[3])
			keep.push_back(Common::Rect(side[0], side[1], side[2], side[3]));
	}

	Graphics::MacWindowManager *wm = g_director->_wm;
	Graphics::ManagedSurface before;
	before.copyFrom(*g_director->getCurrentWindow()->getSurface());

	// The fastest speed was as fast as the Mac could draw
	bool stop = dissolveStage(savedVarVW('b').asInt() ? wm->_colorBlack : wm->_colorWhite, nullptr, keep, MAX(ticks, 1));
	if (!stop)
		stop = waitTicks(hold);
	if (mode != 2)
		stop |= dissolveStage(0, &before, keep, stop || mode == 1 ? 0 : 1);
	if (stop)
		savedVarVW('e') = 1;
}

} // End of namespace Director
