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

void CastlxEngine::initRoom11() {
	if (_flags[kFlagUsePerfumeOnBulb]) {
		drawRoomSprite(5);
		drawRoomSprite(6);
	}

	if (!_flags[kFlagTakePerfume])
		drawRoomSprite(3);

	if (_flags[kFlagUsePerfumeOnBulb]) {
		drawRoomSprite(5);
		drawRoomSprite(6);
		drawRoomSprite(7);
		drawRoomSprite(8);
	}

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlBedroom1() {
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(26, 21, 258, 242, &_r11LookAshtray);

	if (_flags[kFlagUsePerfumeOnBulb]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 30, 89, 108, &_r11LookMaeva);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(88, 66, 100, 146, &_r11LookMaeva);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(33, 60, 163, 200, &_r11LookMaeva);
	}

	if (!_flags[kFlagTakePerfume]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(58, 15, 278, 210, &_r11LookPerfume);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(58, 15, 278, 210, &_r11TakePerfume, &_inventory[0x35]);
		_flags[kFlagTakePerfume] |= _r11TakePerfume._shownCount;
		if (_flags[kFlagTakePerfume])
			drawRoomSpriteAndShow(4);
	}

	_msgPosY = 120;
	_msgPosX = 140;
	addHotSpotLook(19, 10, 166, 153, &_r11LookPhoto);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(23, 21, 146, 99, &_r11LookLamp);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(43, 30, 290, 156, &_r11LookFlowers);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(118, 98, 212, 120, &_r11LookChestOfDrawers);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(38, 52, 75, 175, &_r11LookCushions);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(43, 58, 39, 357, &_r11LookCushions);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(193, 110, 21, 133, &_r11LookBed);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(127, 125, 130, 195, &_r11LookBed);

	// Perfume on the flat bulb: the smoke brings Maeva
	if (!_flags[kFlagUsePerfumeOnBulb]) {
		_msgPosY = 180;
		_msgPosX = 48;
		addHotSpotUseObjectOn(23, 21, 146, 99, &_r11UseOnLamp, &_inventory[0x35]);
		_flags[kFlagUsePerfumeOnBulb] |= _r11UseOnLamp._shownCount;
		if (_flags[kFlagUsePerfumeOnBulb]) {
			_inventory[0x35] = 0;
			playSoundEffect(9);
			drawRoomSpriteAndShow(2);
			waitForClick();
			drawRoomSprite(5);
			drawRoomSprite(6);
			drawRoomSprite(7);
			drawRoomSpriteAndShow(8);
			playMissionSong();
			displayInfoMessage(&_r11InfoMaeva, 85, 330);
			waitForClick();
			cleanEvents();
		}
	}

	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_r11ExitHall); // Down arrow
	if (_r11ExitHall._shownCount) {
		_r11ExitHall._shownCount = 0;
		goRoom(2);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(34, 32, 208, 16, &_r11TakeLamp, nullptr);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(34, 32, 208, 16, &_r11LookLamp_2);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(66, 36, 284, 46, &_r11LookLamp_2);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(42, 13, 274, 71, &_r11LookLamp_2);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(94, 22, 0, 22, &_r11LookPainting);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(84, 24, 32, 25, &_r11LookPainting);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(94, 60, 247, 0, &_r11LookPainting);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(146, 24, 0, 210, &_r11LookBedsideTable);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(29, 50, 132, 165, &_r11LookBedsideTable);

	setBackgroundHotspot();
}

} // End of namespace Castlx
