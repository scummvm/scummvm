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

void CastlxEngine::initRoom10() {
	if (!_flags[kFlagTakeBathSalts])
		drawRoomSprite(0);
	if (!_flags[kFlagTakeSponge])
		drawRoomSprite(2);
	if (!_flags[kFlagGetMaevaTowel])
		drawRoomSprite(5);
	if (_flags[kFlagOpenCellarHatch])
		drawRoomSprite(7);
	if (_flags[kFlagUseBathSalts])
		drawRoomSprite(4);
	if (_flags[kFlagHearMaevaVoice_Bathroom])
		drawRoomSprite(8);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlBathroom() {
	if (_int8Counter3 > 1 && !_flags[kFlagLookMasonryWork] && !isMessageDisplayed()) {
		displayInfoMessage(&_r10InfoMasonry, 25, 25);
		_flags[kFlagLookMasonryWork]++;
	}

	if (!_flags[kFlagGetMaevaTowel]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(112, 23, 230, 77, &_r10LookTowel);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(112, 23, 230, 77, &_r10TakeTowel, &_inventory[0x12]);
		_flags[kFlagGetMaevaTowel] |= _r10TakeTowel._shownCount;
		if (_flags[kFlagGetMaevaTowel]) {
			drawRoomSprite(6);
			if (_flags[kFlagHearMaevaVoice_Bathroom])
				drawRoomSprite(8);
			showFrame();
		}
	}

	if (!_flags[kFlagTakeSponge]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(34, 24, 148, 295, &_r10LookSponge);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(34, 24, 148, 295, &_r10TakeSponge, &_inventory[0x14]);
		_flags[kFlagTakeSponge] |= _r10TakeSponge._shownCount;
		if (_flags[kFlagTakeSponge])
			drawRoomSpriteAndShow(3);
	}

	if (!_flags[kFlagTakeBathSalts]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(71, 20, 34, 247, &_r10LookBathSalts);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(71, 20, 34, 247, &_r10TakeBathSalts, &_inventory[0x13]);
		_flags[kFlagTakeBathSalts] |= _r10TakeBathSalts._shownCount;
		if (_flags[kFlagTakeBathSalts])
			drawRoomSpriteAndShow(1);
	}

	// Plant: a fallen leaf
	if (!_flags[kFlagTakeLeaf]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(61, 55, 19, 186, &_r10LookPlant);
		_flags[kFlagTakeLeaf] |= _r10LookPlant._shownCount;
		if (_flags[kFlagTakeLeaf])
			_inventory[0x27] = 1;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(61, 55, 19, 186, &_r10LookPlant_2);
	}

	// Bath: the salts, then the leaf brings Maeva
	if (!_flags[kFlagUseBathSalts]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(105, 132, 188, 265, &_r10UseOnBath, &_inventory[0x13]);
		_flags[kFlagUseBathSalts] |= _r10UseOnBath._shownCount;
		if (_flags[kFlagUseBathSalts]) {
			playSoundEffect(4);
			_inventory[0x13] = 0;
			revealSprite(4);
		}
	} else {
		bool maevaHere = _flags[kFlagHearMaevaVoice_Bathroom] != 0;
		if (!maevaHere) {
			_msgPosY = 10;
			_msgPosX = 50;
			addHotSpotUseObjectOn(105, 132, 188, 265, &_r10UseOnBath_2, &_inventory[0x27]);
			_flags[kFlagHearMaevaVoice_Bathroom] |= _r10UseOnBath_2._shownCount;
			maevaHere = _flags[kFlagHearMaevaVoice_Bathroom] != 0;
			if (maevaHere) {
				_inventory[0x27] = 0;
				playMissionSong();
				revealSprite(8);
			}
		}

		if (maevaHere) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(152, 50, 248, 171, &_r10LookMaeva);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(60, 25, 260, 115, &_r10LookMaeva);
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(38, 23, 243, 334, &_r10LookTap);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(105, 132, 188, 265, &_r10LookBath);

	// Hatch to the attic: the ladder (object 5) must have been examined first, or it breaks
	if (!_inventory[5]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(18, 88, 172, 0, &_r10LookHatch);
	} else if (!_flags[kFlagLookLadder]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(18, 88, 172, 0, &_r10LookHatch);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(18, 88, 172, 0, &_r10UseOnHatch, &_inventory[5]);
		if (_r10UseOnHatch._shownCount) {
			gameOver();
			return;
		}
	} else if (!_flags[kFlagOpenCellarHatch]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(18, 88, 172, 0, &_r10LookHatch);
		_msgPosY = 150;
		_msgPosX = 60;
		addHotSpotUseObjectOn(18, 88, 172, 0, &_r10UseOnHatch_2, &_inventory[5]);
		_flags[kFlagOpenCellarHatch] |= _r10UseOnHatch_2._shownCount;
		if (_flags[kFlagOpenCellarHatch]) {
			playSoundEffect(3);
			drawRoomSpriteAndShow(7);
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(18, 88, 172, 0, &_r10LookHatch_2);
		_msgPosY = _msgPosX = 0;
		if (!_defineArray[13]._value) {
			// Too dark up there without electricity
			displayExit(18, 88, 172, 0, 0x48, &_r10ExitAttic); // Up arrow
		} else {
			displayExit(18, 88, 172, 0, 0x48, &_r10ExitAttic_2); // Up arrow
			if (_r10ExitAttic_2._shownCount) {
				_r10ExitAttic_2._shownCount = 0;
				cleanEvents();
				waitForInput();
				goRoom(13);
				return;
			}
		}
	}

	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_r10ExitHall); // Down arrow
	if (_r10ExitHall._shownCount) {
		_r10ExitHall._shownCount = 0;
		goRoom(2);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(43, 21, 3, 19, &_r10LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(51, 21, 29, 74, &_r10LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(58, 20, 53, 21, &_r10LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(75, 29, 153, 37, &_r10LookMirror);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(36, 45, 155, 149, &_r10LookWashbasin);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(46, 27, 8, 281, &_r10LookDuck);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(16, 33, 73, 235, &_r10LookStool);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(28, 15, 79, 3, &_r10LookLamp);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(75, 38, 279, 160, &_r10LookTowel_2);

	if (!_flags[kFlagGetSilkOutfit]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(48, 56, 27, 347, &_r10LookChestOfDrawers);
		_flags[kFlagGetSilkOutfit] |= _r10LookChestOfDrawers._shownCount;
		if (_flags[kFlagGetSilkOutfit])
			_inventory[0x3D]++;
	}

	setBackgroundHotspot();
}

} // End of namespace Castlx
