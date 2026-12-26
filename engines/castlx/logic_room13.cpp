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

void CastlxEngine::initRoom13() {
	if (_flags[kFlagOpenChest])
		drawRoomSprite(2);

	if (_flags[kFlagUseOnArmours]) {
		drawRoomSprite(3);
		drawRoomSprite(4);
		drawRoomSprite(5);
	}

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlAttic() {
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(76, 58, 174, 226, &_r13LookPainting);

	// Chest: locked, then opened with the key from the helm
	if (!_flags[kFlagOpenChest]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(91, 77, 46, 263, &_r13LookChest);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(91, 77, 46, 263, &_r13TakeChest, nullptr);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(91, 77, 46, 263, &_r13UseOnChest, &_inventory[0x37]);
		_flags[kFlagOpenChest] |= _r13UseOnChest._shownCount;
		if (_flags[kFlagOpenChest]) {
			_inventory[0x37] = 0;
			playSoundEffect(7);
			drawRoomSpriteAndShow(2);
		}
	} else if (!_flags[kFlagLookMaevaPictures]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 70, 49, 278, &_r13LookAlbums);
		_flags[kFlagLookMaevaPictures] |= _r13LookAlbums._shownCount;
		if (_flags[kFlagLookMaevaPictures]) {
			waitForClick();
			showMessageNearHotspot(&_r13LookAlbums_2);
			waitForClick();
			showMessageNearHotspot(&_r13LookAlbums_3);
			waitForClick();
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 70, 49, 278, &_r13LookAlbums_4);
	}

	// Moving the chest reveals a piece of paper
	if (!_flags[kFlagMoveChest]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(91, 77, 46, 263, &_r13UseChest);
		_flags[kFlagMoveChest] |= _r13UseChest._shownCount;
		if (_flags[kFlagMoveChest])
			_inventory[0x36] = 1;
	}

	// Helm: the chest key is taped inside
	if (!_flags[kFlagGetKeyInHelm]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(20, 9, 162, 224, &_r13LookHelm);
		_msgPosY = 20;
		_msgPosX = 90;
		addHotSpotUse(20, 9, 162, 224, &_r13UseHelm);
		_flags[kFlagGetKeyInHelm] |= _r13UseHelm._shownCount;
		if (_flags[kFlagGetKeyInHelm]) {
			playSoundEffect(9);
			drawRoomSpriteAndShow(0);
			waitForClick();
			drawRoomSprite(1);
			if (_flags[kFlagUseOnArmours])
				drawRoomSprite(3);
			showFrame();
			_inventory[0x37] = 1;
			cleanEvents();
		}
	}

	// Armours: object 0Fh brings Maeva
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(108, 19, 157, 227, &_r13LookArmours);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(140, 20, 234, 210, &_r13LookArmours);
	if (!_flags[kFlagUseOnArmours]) {
		_msgPosY = 60;
		_msgPosX = 100;
		addHotSpotUseObjectOn(140, 20, 234, 210, &_r13UseOnArmours, &_inventory[0x0F]);
		_flags[kFlagUseOnArmours] |= _r13UseOnArmours._shownCount;
		if (_flags[kFlagUseOnArmours]) {
			_inventory[0x0F] = 0;
			playMissionSong();
			drawRoomSprite(5);
			drawRoomSpriteAndShow(4);
			revealSprite(3);
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(29, 119, 77, 0, &_r13LookBeams);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(42, 87, 94, 0, &_r13LookBeams);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(57, 71, 180, 38, &_r13LookBeams);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(40, 60, 259, 95, &_r13LookBeams);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(145, 30, 288, 161, &_r13LookWindow);

	// The paper on the albums: a detail on a photo (unlocks the hall's hidden wall)
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(16, 70, 49, 278, &_r13UseOnAlbums, &_inventory[0x36]);
	_flags[kFlagFindPhotoDetail] |= _r13UseOnAlbums._shownCount;
	if (_r13UseOnAlbums._shownCount) {
		waitForClick();
		drawRoomSpriteAndShow(6);
		displayInfoMessage(&_r13InfoPhotoDetail, 90, 50);
		playMissionSong();
		waitForClick();
		drawRoomSprite(7);
		if (_flags[kFlagUseOnArmours])
			drawRoomSprite(3);
		drawRoomSpriteAndShow(2);
		cleanEvents();
	}

	_msgPosY = _msgPosX = 0;
	displayExit(33, 85, 126, 368, 0x50, &_r13ExitHatch); // Down arrow
	if (_r13ExitHatch._shownCount) {
		_r13ExitHatch._shownCount = 0;
		goRoom(10);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(16, 34, 95, 225, &_r13LookCeilingLight);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(44, 67, 232, 146, &_r13LookCeilingLight);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(82, 33, 287, 313, &_r13LookTrunk);

	if (!_flags[kFlagGetPistols]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(38, 35, 248, 336, &_r13LookCases);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(38, 35, 248, 336, &_r13TakePistols, &_inventory[0x2A]);
		_flags[kFlagGetPistols] |= _r13TakePistols._shownCount;
	}

	setBackgroundHotspot();
}

} // End of namespace Castlx
