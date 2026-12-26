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

void CastlxEngine::initRoom02() {
	if (_flags[kStatusLightSwitch]) {
		drawRoomSprite(1);
		drawRoomSprite(2);
		drawRoomSprite(3);
		if (_flags[kFlagTakeMessage_2])
			drawRoomSprite(12);
	}

	if (_flags[kFlagTakeMessage])
		drawRoomSprite(13);

	if (!_flags[kFlagTakeAmChair])
		drawRoomSprite(4);

	if (_flags[kFlagUseRemovableWall])
		drawRoomSprite(0);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlHall() {
	// Timed messages
	if (!_flags[kFlagUnkFlag_0] && _int8Counter3 > 1 && !_flags[kFlagEnterHall] && !isMessageDisplayed()) {
		displayInfoMessage(&_r02InfoEnterHall, 100, 25);
		++_flags[kFlagEnterHall];
	}

	if (!_flags[kFlagUnkFlag_0] && _int8Counter3 > 150 && !_flags[kFlagHearMoanings]) {
		displayInfoMessage(&_r02InfoMoanings, 20, 320);
		++_flags[kFlagHearMoanings];
	}

	// Not on the first visit
	if (!_flags[kFlagUnkFlag_0] && _defineArray[2]._value != 1 && _int8Counter3 > 600 && !_flags[kFlagHearGhost] && !isMessageDisplayed()) {
		displayInfoMessage(&_r02InfoGhost, 160, 350);
		++_flags[kFlagHearGhost];
	}

	// Armchair
	if (!_flags[kFlagTakeAmChair]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(73, 31, 150, 253, &_r02LookArmchair);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(73, 31, 150, 253, &_r02TakeArmchair, &_inventory[1]);
		_flags[kFlagTakeAmChair] |= _r02TakeArmchair._shownCount;
		if (_flags[kFlagTakeAmChair])
			drawRoomSpriteAndShow(10);
	} else if (_flags[kFlagTakeMessage]) {
		// The armchair is under the painting
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(73, 28, 78, 253, &_r02LookArmchair);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(73, 28, 78, 253, &_r02TakeArmchair, &_inventory[1]);
		if (_r02TakeArmchair._shownCount) {
			drawRoomSpriteAndShow(9);
			_flags[kFlagTakeMessage] = 0;
		}
	}

	// Exits
	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_r02ExitOutside); // Down arrow
	if (_r02ExitOutside._shownCount) {
		_r02ExitOutside._shownCount = 0;
		leaveHall(1);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(100, 32, 112, 200, 0x48, &_r02ExitDiningRoom); // Up arrow
	if (_r02ExitDiningRoom._shownCount) {
		_r02ExitDiningRoom._shownCount = 0;
		leaveHall(5);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(151, 17, 288, 172, &_r02LookKitchen);
	_msgPosY = _msgPosX = 0;
	displayExit(151, 17, 288, 172, 0x4D, &_r02ExitKitchen); // Right arrow
	if (_r02ExitKitchen._shownCount) {
		_r02ExitKitchen._shownCount = 0;
		leaveHall(3);
		return;
	}

	// Light switch
	if (!_flags[kStatusLightSwitch]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(17, 6, 104, 256, &_r02LookSwitch);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(17, 6, 104, 256, &_r02UseSwitch);
		if (_r02UseSwitch._shownCount) {
			if (!_flags[kStatusLightSwitch]) {
				playSoundEffect(9);
				_flags[kStatusLightSwitch] = 1;
				drawRoomSprite(1);
				drawRoomSprite(2);
				drawRoomSprite(3);
				if (_flags[kFlagTakeMessage_2])
					drawRoomSprite(12);
				showFrame();
			}
		} else {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(60, 26, 77, 189, &_r02LookPainting_3);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(58, 23, 153, 192, &_r02LookPainting_3);
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(17, 7, 104, 256, &_r02LookSwitch);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(17, 7, 104, 256, &_r02UseSwitch_2);
		if (_r02UseSwitch_2._shownCount && _flags[kStatusLightSwitch]) {
			playSoundEffect(9);
			_flags[kStatusLightSwitch] = 0;
			drawRoomSprite(6);
			drawRoomSprite(7);
			drawRoomSpriteAndShow(8);
		}
	}

	// Paintings, and the message stuck behind one of them
	if (_flags[kStatusLightSwitch]) {
		bool lookPaintings = true;
		if (!_flags[kFlagTakeMessage_2]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(6, 6, 96, 192, &_r02LookMessage);
			if (!_flags[kFlagTakeMessage]) {
				_msgPosY = _msgPosX = 0;
				addHotSpotTake(6, 6, 96, 192, &_r02TakeMessage, nullptr);
				_msgPosY = _msgPosX = 0;
				addHotSpotUseObjectOn(60, 26, 77, 189, &_r02UseOnScaffold, &_inventory[1]);
				_msgPosY = _msgPosX = 0;
				addHotSpotUseObjectOn(73, 28, 78, 253, &_r02UseOnScaffold, &_inventory[1]);
				if (_r02UseOnScaffold._shownCount) {
					_flags[kFlagTakeMessage] = 1;
					_inventory[1] = 0;
					drawRoomSpriteAndShow(13);
					lookPaintings = false;
				}
			} else {
				_msgPosY = _msgPosX = 0;
				addHotSpotTake(6, 6, 96, 192, &_r02TakeMessage_2, &_inventory[0x30]);
				_flags[kFlagTakeMessage_2] |= _r02TakeMessage_2._shownCount;
				if (_flags[kFlagTakeMessage_2])
					drawRoomSpriteAndShow(12);
			}
		}

		if (lookPaintings) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(60, 26, 77, 189, &_r02LookPainting_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(58, 23, 153, 192, &_r02LookPainting);
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(60, 26, 77, 189, &_r02TakePainting, nullptr);
	_msgPosY = _msgPosX = 0;
	addHotSpotTake(58, 23, 153, 192, &_r02TakePainting, nullptr);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(95, 24, 273, 66, &_r02LookMaevaPortrait);

	// Basin and its key
	if (!_flags[kFlagTakeKeyInBasin]) {
		if (!_flags[kFlagSeeKeyInBasin]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 10, 208, 205, &_r02LookBasin);
			_flags[kFlagSeeKeyInBasin] |= _r02LookBasin._shownCount;
		}

		if (_flags[kFlagSeeKeyInBasin]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 10, 208, 205, &_r02LookBasin);
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(26, 10, 208, 205, &_r02TakeBasin, &_inventory[0x28]);
			_flags[kFlagTakeKeyInBasin] |= _r02TakeBasin._shownCount;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(95, 24, 273, 66, &_r02TakeMaevaPortrait, nullptr);

	// Library door
	if (!_flags[kFlagOpenLibraryDoor]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(86, 25, 13, 75, &_r02LookLibraryDoor);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(86, 25, 13, 75, &_r02UseOnLibraryDoor, &_inventory[0x28]);
		if (_r02UseOnLibraryDoor._shownCount) {
			playSoundEffect(3);
			++_flags[kFlagOpenLibraryDoor];
			_inventory[0x28] = 0;
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(86, 25, 13, 75, &_r02UseOnLibraryDoor);
		_msgPosY = _msgPosX = 0;
		displayExit(86, 25, 13, 75, 0x02, &_r02ExitLibraryDoor); // 1
		if (_r02ExitLibraryDoor._shownCount) {
			_r02ExitLibraryDoor._shownCount = 0;
			leaveHall(8);
			return;
		}
	}

	// Upstairs doors
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(81, 24, 66, 83, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(75, 22, 115, 92, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(73, 22, 156, 99, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(71, 20, 193, 101, &_r02UseOnDoor, &_inventory[0x28]);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(81, 24, 66, 83, &_r02LookMaevaRoomDoor);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(73, 22, 156, 99, &_r02LookBedroomDoor);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(71, 20, 193, 101, &_r02LookBedroomDoor);

	_msgPosY = _msgPosX = 0;
	displayExit(81, 24, 66, 83, 0x03, &_r02ExitMaevaRoomDoor); // 2
	if (_r02ExitMaevaRoomDoor._shownCount) {
		_r02ExitMaevaRoomDoor._shownCount = 0;
		leaveHall(9);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(73, 22, 156, 99, 0x05, &_r02ExitBedroomDoor); // 4
	if (_r02ExitBedroomDoor._shownCount) {
		_r02ExitBedroomDoor._shownCount = 0;
		leaveHall(11);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(71, 20, 193, 101, 0x06, &_r02ExitBedroomDoor_2); // 5
	if (_r02ExitBedroomDoor_2._shownCount) {
		_r02ExitBedroomDoor_2._shownCount = 0;
		leaveHall(12);
		return;
	}

	// Bathroom door
	if (!_flags[kFlagOpenBathRoom]) {
		_msgPosY = _msgPosX = 0;
		displayExit(75, 22, 115, 92, 0x04, &_r02LookBathroomDoor); // 3
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(75, 22, 115, 92, &_r02LookBathroomDoor);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(75, 22, 115, 92, &_r02UseOnBathroomDoor, &_inventory[0x3B]);
		if (_r02UseOnBathroomDoor._shownCount) {
			playSoundEffect(12);
			++_flags[kFlagOpenBathRoom];
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(75, 22, 115, 92, &_r02LookBathroomDoor_2);
		_msgPosY = _msgPosX = 0;
		displayExit(75, 22, 115, 92, 0x04, &_r02ExitBathroomDoor); // 3
		if (_r02ExitBathroomDoor._shownCount) {
			_r02ExitBathroomDoor._shownCount = 0;
			leaveHall(10);
			return;
		}
	}

	// Chandelier: the third look is fatal
	if (!_flags[kFlagLookChandelier]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(176, 78, 201, 0, &_r02LookChandelier);
		_flags[kFlagLookChandelier] |= _r02LookChandelier._shownCount;
	}

	if (!_flags[kFlagLookChandelier_2]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(176, 78, 201, 0, &_r02LookChandelier_2);
		_flags[kFlagLookChandelier_2] |= _r02LookChandelier_2._shownCount;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(176, 78, 201, 0, &_r02LookChandelier_3);
	if (_r02LookChandelier_3._shownCount) {
		gameOver();
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotTake(176, 78, 201, 0, &_r02TakeChandelier, nullptr);

	// Stairs
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(86, 42, 0, 242, &_r02LookStairs);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(73, 45, 219, 245, &_r02LookStairs);
	_msgPosY = _msgPosX = 0;
	displayExit(86, 42, 0, 242, 0, &_r02ExitStairs);
	_msgPosY = _msgPosX = 0;
	displayExit(73, 45, 219, 245, 0, &_r02ExitStairs);

	if (!_flags[kFlagFindPhotoDetail])
		return;

	// Hidden wall and the urn
	if (!_flags[kFlagUseRemovableWall]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(39, 32, 17, 174, &_r02LookWall);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(39, 32, 17, 174, &_r02UseWall);
		_flags[kFlagUseRemovableWall] |= _r02UseWall._shownCount;
		if (!_flags[kFlagUseRemovableWall])
			return;

		drawRoomSpriteAndShow(0);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(14, 8, 27, 188, &_r02LookUrn);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(22, 19, 22, 182, &_r02LookRecess);

	// At least 2 of the 3 message parts
	if (_flags[kFlagTakeMessage_2] + _flags[kFlagGetMessageFragment] + _flags[kFlagGetParchment] < 2)
		return;

	// The potion ingredients
	if (!_inventory[0x17] || !_flags[kFlagGetMissingRecipePage] || !_inventory[4] || !_inventory[0x21] || !_inventory[0] || !_inventory[2]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[0]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[4]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[0x17]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[2]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn, &_inventory[0x21]);
		return;
	}

	if (!_flags[kFlagUseLiquorOnUrn]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[0]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[4]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[0x17]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[2]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_2, &_inventory[0x21]);
		_flags[kFlagUseLiquorOnUrn] |= _r02UseOnUrn_2._shownCount;
		if (!_flags[kFlagUseLiquorOnUrn])
			return;

		if (!drinkPotion())
			return;
	}

	// The incantation, with an object that belonged to Maeva
	static const int familiarObjects[] = { 0x0E, 0x12, 0x33, 0x3D, 0x29 };
	for (int i = 0; i < ARRAYSIZE(familiarObjects); ++i) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(14, 8, 27, 188, &_r02UseOnUrn_3, &_inventory[familiarObjects[i]]);
	}

	if (_r02UseOnUrn_3._shownCount)
		endGame();
}

/**
 * @brief The potion is drunk at the urn: the spirit travels to Maeva
 * @return false if no object of Maeva is carried: the game is over
 */
bool CastlxEngine::drinkPotion() {
	eraseAllMessages();
	displayInfoMessage(&_r02InfoPotion, 60, 130);
	waitSlowTicks(100);
	waitRetrace();
	eraseAllMessages();

	memcpy(_savedPalette, _currentPalette, 768);
	setNegativeGrayPalette();
	memcpy(_loadedPalette, _currentPalette, 768);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 200;
	createTransparencyMapping();
	displayInfoMessage(&_r02InfoPotion, 60, 130);
	waitForClick();

	displayInfoMessage(&_r02InfoSpiritJourney, 86, 200);
	waitSlowTicks(30);
	eraseAllMessages();
	waitRetrace();
	opAFFSPRITEF(11, 1, 0, 0);
	waitRetrace();

	// Short flash of the room in its normal colours, then back to the negative grey
	memcpy(_inventorySavedPalette, _currentPalette, 768);
	setPaletteFrom(_savedPalette);
	switchSurfaceBuffers();
	waitSlowTicks(8);
	waitRetrace();
	setPaletteFrom(_inventorySavedPalette);
	switchSurfaceBuffers();
	waitRetrace();
	opCOPYVF(0, 0, 400, 320);
	displayInfoMessage(&_r02InfoSpiritJourney, 86, 200);

	if (_inventory[0x0E] || _inventory[0x33] || _inventory[0x12] || _inventory[0x3D] || _inventory[0x29])
		return true;

	waitForClick();
	memcpy(_currentPalette, _savedPalette, 768);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	createTransparencyMapping();
	displayInfoMessage(&_r02InfoMaevaHorrified, 70, 70);
	gameOver();
	return false;
}

/**
 * @brief The incantation succeeds: final messages, then back to the start
 */
void CastlxEngine::endGame() {
	eraseAllMessages();
	displayInfoMessage(&_r02InfoDissociation, 50, 70);
	waitForClick();
	displayInfoMessage(&_r02InfoAwakening, 76, 240);
	waitForClick();
	waitRetrace();
	setPaletteFrom(_savedPalette); // Back to the normal colours
	waitRetrace();
	drawRoomSpriteAndShow(11);
	_blendingCol1[0] = _blendingCol1[1] = _blendingCol1[2] = 110;
	createTransparencyMapping();
	displayInfoMessage(&_r02InfoCongratulations, 86, 352);
	playMissionSong();
	waitForClick();
	displayInfoMessage(&_r02InfoCopyright, 86, 356);
	waitForClick();
	cleanEvents();
	waitForInput();
	stopMusic();

	resetGameState();
	goRoom(0);
}

/**
 * @brief Leave the hall to another room. Out of the house and the kitchen, the ghost's lamentations make you faint first
 */
void CastlxEngine::leaveHall(int room) {
	if (_flags[kFlagUseLiquorOnUrn]) {
		eraseAllMessages();
		displayInfoMessage(&_r02InfoNoExit, 90, 200);
		return;
	}

	if (_flags[kFlagUnkFlag]) {
		goRoom(room);
		return;
	}

	eraseAllMessages();
	if (room == 1 || room == 3 || _flags[kFlagUnkFlag_0]) {
		goRoom(room);
		return;
	}

	int16 msgY, msgX;
	pickMessagePosition(_r02InfoLamentations._width, msgY, msgX);
	displayInfoMessage(&_r02InfoLamentations, msgX, msgY);
	_r02InfoLamentations._shownCount = 0;
	cleanEvents();
	waitForInput();
	cleanEvents();

	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	for (int level = 256; level; level -= 4) {
		fadePaletteStep(level);
		waitSlowTicks(2);
	}

	eraseAllMessages();
	displayInfoMessage(&_r02InfoWakeUp, 56, 180);
	for (int level = 4; level != 260; level += 4) {
		setScaledPalette(_loadedPalette, level);
		waitSlowTicks(2);
	}

	waitForClick();
	cleanEvents();
}

} // End of namespace Castlx
