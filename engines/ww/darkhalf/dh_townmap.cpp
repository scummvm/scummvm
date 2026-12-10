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
#include "graphics/cursorman.h"

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/gxlarchive.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// The 6 boxes of the town map, at (kTownMapBoxX[i / 2], kTownMapBoxY[i % 2])
static const int kTownMapBoxX[3] = { 0, 108, 216 };
static const int kTownMapBoxY[2] = { 6, 102 };
static const int kTownMapBoxHeight = 91;

// Location of the town map, and room where Thad is when it's hidden (Thad is already there)
static const struct {
	int location;
	int roomNumber;
} kTownMapLocationRooms[12] = {
	{0, 12}, {0, 19},					// Thad's house, by day and by night
	{1, 10}, {1, 11}, {1, 17}, {1, 18},	// Town
	{2, 28}, {2, 26},					// Rick's office
	{3, 24},							// Miriam's apartment
	{4, 6}, {4, 7},						// Cemetery
	{5, 15}								// Hospital
};

// Travel verb: displays the places Thad can go to, and moves him there
void GameDarkHalf::guess_townMap() {
	// Pictures of the names of the places, the house and the town have a version by day
	const char *locationPictures[6] = { "nhouse.pcx", "ntown.pcx", "rick.pcx", "miriam.pcx", "cem.pcx", "hosp.pcx" };
	int currentLocation = -1;

	if (_roomNumber == 0 && (_gameFlags6 & 0x20)) {
		_gameFlags6 &= ~0x20;
		moveObjectToRoom(kObjR00Plant, 0);
	}

	if (_gameFlags4 & 0x4000)
		return;

	if (_gameFlags4 & 8) {
		guess_showDialogMessage(72, 4);
		return;
	}

	if (_gameFlags0 & 0x20) {
		locationPictures[0] = "dhouse.pcx";
		locationPictures[1] = "dtown.pcx";
	}

	if (_roomNumber == 7)
		freeAnimationVirtuals(2);
	else if (_roomNumber == 2)
		freeAnimationVirtuals(3);

	GxlArchive *kua03Gxl = new GxlArchive("kua03");
	CursorMan.showMouse(false);
	_vm->paletteFadeOut(0, 256, 8);
	_vm->_screen->clear(0);

	// The place where Thad is isn't proposed. It's hidden by clearing its entry in guess_townMapLocations, and restored at the end.
	// Original bug: only the first 11 entries of the table are checked, so the hospital (room 15) is still proposed
	// when Thad is in front of it
	for (int i = 0; i < 6 && currentLocation == -1; ++i) {
		if (!guess_townMapLocations[i])
			continue;
		for (int j = 0; j < 11; ++j) {
			if (kTownMapLocationRooms[j].location == i && kTownMapLocationRooms[j].roomNumber == _roomNumber) {
				currentLocation = i;
				guess_townMapLocations[i] = 0;
				break;
			}
		}
	}

	for (int i = 0; i < 6; ++i) {
		const int x = kTownMapBoxX[i / 2];
		const int y = kTownMapBoxY[i % 2];
		_vm->drawImageToScreen(kua03Gxl, "box.pcx", x, y);
		if (guess_townMapLocations[i])
			_vm->drawImageToScreen(kua03Gxl, locationPictures[i], x + 4, y + 4);
	}

	delete kua03Gxl;
	_vm->paletteFadeIn(0, 256, 8);
	CursorMan.showMouse(true);

	// 1 when a place is chosen, -1 when the click is outside of the proposed places
	int result = 0;
	while (result == 0) {
		if (_vm->shouldQuit())
			return;

		InputEvent event;
		if (!pollInput(event)) {
			g_system->updateScreen();
			g_system->delayMillis(10);
			continue;
		}

		if (!(event.flags & kInputLeftClick))
			continue;

		result = 1;
		const int x = event.x;
		const int y = event.y;
		const bool isTopRow = y >= kTownMapBoxY[0] && y <= kTownMapBoxY[0] + kTownMapBoxHeight;
		const bool isBottomRow = y >= kTownMapBoxY[1] && y <= kTownMapBoxY[1] + kTownMapBoxHeight;

		if (x <= kTownMapBoxX[1] - 4) {
			if (isTopRow && guess_townMapLocations[0]) {
				// Thad's house
				if (_gameFlags3 & 0x8000) {
					gameOverArrested(16);
					// Not in the original: gameOverArrested doesn't return in the original
					return;
				} else if (_gameFlags4 & 0x20) {
					CursorMan.showMouse(false);
					_vm->_screen->clear(0);
					refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
					// Possible original bug: the place where Thad is isn't restored in guess_townMapLocations
					guess_showDialogMessage(74, 5);
					return;
				}

				if (_gameFlags0 & 0x20)
					refreshBackground(12, 85, 75, 0, true);
				else
					refreshBackground(19, 85, 75, 0, true);

				if ((_gameFlags2 & 0x8000) && (_gameFlags7 & 0x200) && (_gameFlags6 & 0x800) && _chapter == 3)
					_gameFlags3 |= 1;
			} else if (isBottomRow && guess_townMapLocations[1]) {
				// Town
				if (_gameFlags2 & 2) {
					gameOverArrested(11);
					// Not in the original: gameOverArrested doesn't return in the original
					return;
				}

				if (_gameFlags0 & 0x20)
					refreshBackground(10, 265, 125, 3, true);
				else
					refreshBackground(17, 265, 125, 3, true);
			} else {
				result = -1;
			}
		} else if (x >= kTownMapBoxX[1] && x <= kTownMapBoxX[2] - 4) {
			if (isTopRow && guess_townMapLocations[2]) {
				// Rick's office. No fade: the taxi animation of room 28 takes care of it
				if (_gameFlags4 & 0x10) {
					CursorMan.showMouse(false);
					_vm->_screen->clear(0);
					refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
					// Possible original bug: the place where Thad is isn't restored in guess_townMapLocations
					guess_showDialogMessage(73, 4);
					return;
				}
				refreshBackground(28, 125, 115, 5, false);
			} else if (isBottomRow && guess_townMapLocations[3]) {
				// Miriam's apartment
				refreshBackground(24, 75, 95, 5, true);
			} else {
				result = -1;
			}
		} else if (x >= kTownMapBoxX[2]) {
			if (isTopRow && guess_townMapLocations[4]) {
				// Cemetery
				refreshBackground(6, 155, 105, 1, true);
			} else if (isBottomRow && guess_townMapLocations[5]) {
				// Hospital
				if (_gameFlags4 & 0x10) {
					CursorMan.showMouse(false);
					_vm->_screen->clear(0);
					refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
					// Possible original bug: the place where Thad is isn't restored in guess_townMapLocations
					guess_showDialogMessage(73, 4);
					return;
				}
				refreshBackground(15, 155, 125, 1, true);
			} else {
				result = -1;
			}
		} else {
			// Between two columns: the click is ignored
			result = 0;
		}
	}

	if (result == -1) {
		// Back to the current room. In front of Rick's office, coming "from" his office avoids the taxi animation
		if (_roomNumber != 28) {
			refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
		} else {
			_roomNumber = 26;
			refreshBackground(28, _thadX, _thadY, _thadDirection, true);
		}
	}

	if (currentLocation != -1)
		guess_townMapLocations[currentLocation] = 1;
}

} // End of namespace DarkHalf
} // End of namespace WW
