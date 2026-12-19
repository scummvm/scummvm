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

#include "castlx/castlx.h"

namespace Castlx {

void CastlxEngine::initRoom12() {
	if (_flags[kFlagCompletelyOpenDoor])
		drawRoomSprite(1);
	if (_flags[kFlagOpenWardrobe])
		drawRoomSprite(2);
	if (_flags[kFlagGiveSilkOutfit])
		drawRoomSprite(4);
	if (_flags[kFlagCompletelyOpenDoor] && !_flags[kFlagTakeMatchbox])
		drawRoomSprite(5);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlBedroom2() {
	// Matchbox, seen in the mirror once the door is wide open
	if (_flags[kFlagCompletelyOpenDoor] && !_flags[kFlagTakeMatchbox]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(13, 15, 124, 195, &_r12LookMatchbox);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(13, 15, 124, 195, &_r12TakeMatchbox, &_inventory[0x18]);
		_flags[kFlagTakeMatchbox] |= _r12TakeMatchbox._shownCount;
		if (_flags[kFlagTakeMatchbox])
			drawRoomSpriteAndShow(6);
	}

	// Door: opened in two steps
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(185, 30, 116, 98, &_r12LookDoor);
	if (!_flags[kFlagSlightlyOpenDoor]) {
		_msgPosY = 200;
		_msgPosX = 160;
		addHotSpotUse(185, 30, 116, 98, &_r12UseDoor);
		_flags[kFlagSlightlyOpenDoor] |= _r12UseDoor._shownCount;
		if (_flags[kFlagSlightlyOpenDoor]) {
			playSoundEffect(10);
			drawRoomSprite(0);
			if (_flags[kFlagGiveSilkOutfit])
				drawRoomSprite(3);
			showFrame();
		}
	} else if (!_flags[kFlagCompletelyOpenDoor]) {
		_msgPosY = 200;
		_msgPosX = 160;
		addHotSpotUse(185, 30, 116, 98, &_r12UseDoor_2);
		_flags[kFlagCompletelyOpenDoor] |= _r12UseDoor_2._shownCount;
		if (_flags[kFlagCompletelyOpenDoor]) {
			playSoundEffect(10);
			drawRoomSprite(1);
			drawRoomSprite(5);
			if (_flags[kFlagGiveSilkOutfit])
				drawRoomSprite(3);
			showFrame();
		}
	}

	_msgPosY = _msgPosX = 0;
	if (!_flags[kFlagCompletelyOpenDoor]) {
		displayExit(182, 26, 118, 102, 0x4D, &_r12ExitDoor); // Right arrow
	} else {
		displayExit(182, 26, 118, 102, 0x4D, &_r12ExitHall); // Right arrow
		if (_r12ExitHall._shownCount) {
			_r12ExitHall._shownCount = 0;
			goRoom(2);
			return;
		}
	}

	// Wardrobe: open it, then give Maeva her silk outfit
	if (!_flags[kFlagOpenWardrobe]) {
		_msgPosY = 370;
		_msgPosX = 10;
		addHotSpotUse(20, 16, 184, 163, &_r12UseWardrobe);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(300, 70, 160, 27, &_r12LookWardrobe);
		_flags[kFlagOpenWardrobe] |= _r12UseWardrobe._shownCount;
		if (_flags[kFlagOpenWardrobe]) {
			playSoundEffect(10);
			drawRoomSpriteAndShow(2);
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(61, 21, 181, 144, &_r12LookWardrobe_2);
		if (!_flags[kFlagGiveSilkOutfit]) {
			_msgPosY = 100;
			_msgPosX = 10;
			addHotSpotUseObjectOn(324, 9, 185, 16, &_r12UseOnWardrobe, &_inventory[0x3D]);
			_flags[kFlagGiveSilkOutfit] |= _r12UseOnWardrobe._shownCount;
			if (_flags[kFlagGiveSilkOutfit]) {
				playMissionSong();
				_inventory[0x3D] = 0;
				drawRoomSpriteAndShow(4);
				revealSprite(3);
			}
		}
	}

	// Desk: once looked at, it shows the paperclips instead
	if (!_flags[kFlagGetPaperclip]) {
		bool looked = _flags[kFlagLookDesk] != 0;
		if (!looked) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(15, 36, 44, 226, &_r12LookDesk);
			_flags[kFlagLookDesk] |= _r12LookDesk._shownCount;
			looked = _flags[kFlagLookDesk] != 0;
		}

		if (looked) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(15, 36, 44, 226, &_r12LookPaperclip);
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(15, 36, 44, 226, &_r12TakePaperclip, &_inventory[0x3B]);
			_flags[kFlagGetPaperclip] |= _r12TakePaperclip._shownCount;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(42, 13, 68, 193, &_r12LookLamp);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(32, 7, 154, 144, &_r12LookLamp);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(47, 18, 274, 125, &_r12LookLamp);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(217, 16, 0, 64, &_r12LookWindow);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(36, 70, 246, 298, &_r12LookSeat);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(65, 30, 270, 240, &_r12LookSeat);

	setBackgroundHotspot();
}

} // End of namespace Castlx
