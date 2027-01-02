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

void CastlxEngine::initRoom07() {
	drawRoomSprite(0);
	if (!_flags[kFlagTakeDildo])
		drawRoomSprite(12);
	if (!_flags[kFlagTakeEroticObject4])
		drawRoomSprite(2);
	if (!_flags[kFlagTakeEroticObject3])
		drawRoomSprite(4);
	if (!_flags[kFlagTakeEroticObject2])
		drawRoomSprite(6);
	if (!_flags[kFlagTakeEroticObject1])
		drawRoomSprite(8);
	if (!_flags[kFlagTakeEroticObject5])
		drawRoomSprite(10);
	if (!_flags[kFlagTakeLubricant])
		drawRoomSprite(14);

	if (_flags[kFlagUseDildo]) {
		drawRoomSprite(16);
		drawRoomSprite(17);
	}

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlDungeon() {
	if (_int8Counter3 > 1 && !_flags[kFlagDungeonFirstDescription] && !isMessageDisplayed()) {
		displayInfoMessage(&_r07InfoRoom, 100, 25);
		_flags[kFlagDungeonFirstDescription]++;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(69, 28, 70, 307, &_r07LookBrazier);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(19, 22, 52, 341, &_r07LookBrazier);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(50, 10, 226, 128, &_r07LookHooks);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(36, 13, 82, 130, &_r07LookHooks);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(66, 22, 294, 39, &_r07LookHooks);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(8, 24, 206, 192, &_r07LookVibrator_2);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(57, 10, 120, 236, &_r07LookDoor);

	if (!_flags[kFlagTakeLubricant]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(48, 12, 290, 300, &_r07LookBottle);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(48, 12, 290, 300, &_r07TakeLubricant, &_inventory[0x0C]);
		_flags[kFlagTakeLubricant] |= _r07TakeLubricant._shownCount;
		if (_flags[kFlagTakeLubricant])
			drawRoomSpriteAndShow(15);
	}

	if (!_flags[kFlagTakeEroticObject1]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(40, 10, 292, 156, &_r07LookVibrator_3);
	}
	if (!_flags[kFlagTakeEroticObject2]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(39, 8, 281, 158, &_r07LookVibrator_4);
	}
	if (!_flags[kFlagTakeEroticObject3]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(31, 11, 267, 166, &_r07LookGadget);
	}
	if (!_flags[kFlagTakeEroticObject5]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(68, 32, 229, 198, &_r07LookLingerie);
	}
	if (!_flags[kFlagTakeEroticObject4]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(52, 7, 237, 148, &_r07LookVibrator);
	}

	// Strap-on: batteries (put in the wrong way, then working), Maeva's message, then it can be taken
	if (!_flags[kFlagUseBatteriesInDildo]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(40, 32, 260, 246, &_r07LookStrapOn_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(40, 32, 260, 246, &_r07UseStrapOn);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(32, 16, 260, 246, &_r07UseOnStrapOn, &_inventory[0x0A]);
		_flags[kFlagUseBatteriesInDildo] |= _r07UseOnStrapOn._shownCount;
		if (_flags[kFlagUseBatteriesInDildo])
			_inventory[0x0A] = 0;
	} else if (!_flags[kFlagUseDildo]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(40, 32, 260, 246, &_r07LookStrapOn);
		_flags[kFlagLookDildo] |= _r07LookStrapOn._shownCount;
		if (_flags[kFlagLookDildo]) {
			_msgPosY = 150;
			_msgPosX = 20;
			addHotSpotUse(40, 32, 260, 246, &_r07UseStrapOn_2);
			_flags[kFlagUseDildo] |= _r07UseStrapOn_2._shownCount;
			if (_flags[kFlagUseDildo]) {
				playMissionSong();
				playSoundEffect(13);
				drawRoomSprite(16);
				drawRoomSpriteAndShow(17);
			}
		}
	} else if (!_flags[kFlagTakeDildo]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(40, 32, 260, 246, &_r07LookStrapOn_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(40, 32, 260, 246, &_r07TakeStrapOn, &_inventory[0x0F]);
		_flags[kFlagTakeDildo] |= _r07TakeStrapOn._shownCount;
		if (_flags[kFlagTakeDildo])
			drawRoomSpriteAndShow(13);
	}

	takeEroticObject();

	_msgPosY = _msgPosX = 0;
	displayExit(133, 40, 27, 213, 0x4B, &_r07ExitSecretPassage); // Left arrow
	if (_r07ExitSecretPassage._shownCount) {
		_r07ExitSecretPassage._shownCount = 0;
		playSoundEffect(3);
		goRoom(6);
		return;
	}

	if (!_flags[kFlagTakeDildo]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(40, 32, 260, 246, &_r07LookStrapOn_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(40, 32, 260, 246, &_r07TakeStrapOn_2, nullptr);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(55, 165, 145, 315, &_r07LookTortureBench);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(25, 85, 223, 288, &_r07LookChains);

	setBackgroundHotspot();
}

/**
 * @brief The five erotic objects on the shelf: at most one taken per frame.
 * The first one taken shows _r07TakeEroticObject, the second _r07TakeEroticObject_2, the others _r07TakeEroticObject_3.
 */
void CastlxEngine::takeEroticObject() {
	static const struct {
		int flag;
		int16 ax, bx, cx, dx;
		byte slot;
		int sprite;
	} objects[] = {
		{ kFlagTakeEroticObject1, 40, 10, 292, 156, 0x0D, 9 },
		{ kFlagTakeEroticObject2, 39, 8, 281, 158, 0x0B, 7 },
		{ kFlagTakeEroticObject3, 31, 11, 267, 166, 0x08, 5 },
		{ kFlagTakeEroticObject4, 52, 7, 237, 148, 0x09, 3 },
		{ kFlagTakeEroticObject5, 68, 32, 229, 198, 0x0E, 11 }
	};

	DisplMessage *message;
	int counterFlag = -1;
	if (!_flags[kFlagTakeFamiliarThing1]) {
		message = &_r07TakeEroticObject;
		counterFlag = kFlagTakeFamiliarThing1;
	} else if (!_flags[kFlagTakeFamiliarThing2]) {
		message = &_r07TakeEroticObject_2;
		counterFlag = kFlagTakeFamiliarThing2;
	} else {
		message = &_r07TakeEroticObject_3;
	}

	for (const auto &obj : objects) {
		if (_flags[obj.flag])
			continue;

		_msgPosY = _msgPosX = 0;
		addHotSpotTake(obj.ax, obj.bx, obj.cx, obj.dx, message, &_inventory[obj.slot]);
		// From the third object on, the original tests the inventory slot instead of the message
		byte taken = (counterFlag >= 0) ? message->_shownCount : _inventory[obj.slot];
		if (counterFlag >= 0)
			_flags[counterFlag] |= taken;
		_flags[obj.flag] |= taken;
		if (_flags[obj.flag]) {
			drawRoomSpriteAndShow(obj.sprite);
			return;
		}
	}
}

} // End of namespace Castlx
