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

void CastlxEngine::initRoom01() {
	debugC(5, kDebugScript, "STUB initRoom01");
	// The sprites show the state after the action (tit pressed, seeds taken)
	if (_flags[kFlagUseTit])
		drawRoomSprite(1);

	if (_flags[kFlagTakeSeed])
		drawRoomSprite(2);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlGate() {
	
	if (!_flags[kFlagLookTit]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(34, 45, 46, 167, &_r01LookBust);
		_flags[kFlagLookTit] |= _r01LookBust._shownCount;
	}

	if (_flags[kFlagLookTit] && !_flags[kFlagUseTit]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(10, 9, 48, 174, &_r01UseNipple);
		_flags[kFlagUseTit] |= _r01UseNipple._shownCount;

		if (_flags[kFlagUseTit]) {
			drawRoomSpriteAndShow(1);
			playSoundEffect(7);
		}
	}

	if (!_flags[kFlagUseTit]) {
		_msgPosY = 98;
		_msgPosX = 87;
		addHotSpotLook(36, 13, 176, 242, &_r01LookGate);
	}

	if (!_flags[kFlagUseTit]) {
		_msgPosY = 98;
		_msgPosX = 87;
		displayExit(36, 13, 176, 242, 0x48, &_r01LookGate); // Up arrow
	} else {
		_msgPosY = 98;
		_msgPosX = 87;
		displayExit(36, 13, 176, 242, 0x48, &_r01ExitGate); // Up arrow
		if (_r01ExitGate._shownCount) {
			_r01ExitGate._shownCount = 0;
			goRoom(2);
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(98, 37, 51, 45, &_r01LookStatue);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(262, 75, 27, 138, &_r01LookStatue);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(111, 102, 131, 168, &_r01LookHouse);

	if (!_flags[kFlagLookAlley]) {
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(51, 50, 139, 365, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(26, 40, 150, 339, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(20, 33, 157, 319, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(16, 24, 165, 303, &_r01TakeGravel, &_inventory[0x1C]);
		_msgPosY = 120;
		_msgPosX = 10;
		addHotSpotTake(17, 24, 172, 279, &_r01TakeGravel, &_inventory[0x1C]);		
	}

	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(20, 51, 139, 365, &_r01LookAlley);
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(16, 39, 150, 339, &_r01LookAlley); // It's also 1 off compared to Take in the original
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(20, 33, 157, 319, &_r01LookAlley);
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(16, 24, 165, 303, &_r01LookAlley); // It's also 1 off compared to Take in the original
	_msgPosY = 120;
	_msgPosX = 10;
	addHotSpotLook(17, 24, 172, 279, &_r01LookAlley);
	_flags[kFlagLookAlley] |= _r01LookAlley._shownCount;

	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(121, 136, 82, 279, &_r01LookLawn);

	if (!_flags[kFlagTakeSeed]) {
		_msgPosY = 120;
		_msgPosX = 0;
		addHotSpotTake(34, 18, 240, 322, &_r01TakeSeeds, &_inventory[0]);
		_flags[kFlagTakeSeed] |= _r01TakeSeeds._shownCount;
		if (_flags[kFlagTakeSeed])
			drawRoomSpriteAndShow(2);
	}

	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(110, 90, 222, 290, &_r01LookShrub);
	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(35, 19, 114, 244, &_r01LookOutbuildings);
	_msgPosY = 0;
	_msgPosX = 0;
	addHotSpotLook(43, 18, 231, 236, &_r01LookOutbuildings);
	_msgPosY = 0;
	_msgPosX = 0;
	displayExit(35, 19, 114, 244, 0, &_r01LookOutbuildings);
	_msgPosY = 0;
	_msgPosX = 0;
	displayExit(43, 18, 231, 236, 0, &_r01LookOutbuildings);
	setBackgroundHotspot();
}

} // End of namespace Castlx
