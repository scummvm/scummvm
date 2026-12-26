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

void CastlxEngine::initRoom03() {
	if (!_flags[kFlagTakeMarmite])
		drawRoomSprite(0);

	if (_flags[kFlagUseCellarStairs])
		drawRoomSprite(3);

	if (_flags[kStatusKitchenHood] && !_flags[kFlagTakeCookingBookPage])
		drawRoomSprite(1);

	showFrame();
	_kitchenDrawerOpen = 0;
	initRoomCommon();
}

void CastlxEngine::hlKitchen() {
	if (_kitchenDrawerOpen) {
		hlKitchenDrawer();
		return;
	}

	if (!_flags[kFlagSmellKitchen] && _int8Counter3 > 5 && !isMessageDisplayed()) {
		displayInfoMessage(&_r03InfoSmell, 60, 120);
		++_flags[kFlagSmellKitchen];
	}

	// Hatch to the cellar
	bool hatchUsed = false;
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(70, 46, 274, 251, &_r03LookHatch);
	_flags[kFlagLookHatch] |= _r03LookHatch._shownCount;
	if (_flags[kFlagLookHatch]) {
		if (!_flags[kFlagUseCellarStairs]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(70, 46, 274, 251, &_r03UseHatch);
			_flags[kFlagUseCellarStairs] |= _r03UseHatch._shownCount;
			if (_flags[kFlagUseCellarStairs]) {
				playSoundEffect(3);
				drawRoomSpriteAndShow(3);
				hatchUsed = true;
			}
		} else {
			_msgPosY = _msgPosX = 0;
			displayExit(53, 44, 276, 254, 0x50, &_r03ExitCellar); // Down arrow
			if (_r03ExitCellar._shownCount) {
				_r03ExitCellar._shownCount = 0;
				goRoom(4);
				return;
			}
		}
	}

	if (!hatchUsed) {
		_msgPosY = _msgPosX = 0;
		displayExit(53, 44, 276, 254, 0, &_r03ExitHatch);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(36, 90, 0, 201, &_r03LookSink);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(21, 57, 85, 180, &_r03LookStove);

	// Window: lighting a match with the window closed is fatal
	if (!_flags[kFlagOpenWindow]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(89, 55, 188, 0, &_r03LookWindow);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(89, 55, 188, 0, &_r03UseWindow);
		_flags[kFlagOpenWindow] |= _r03UseWindow._shownCount;
		if (_flags[kFlagOpenWindow])
			playSoundEffect(3);

		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(24, 64, 82, 180, &_r03UseOnStove, &_inventory[0x18]);
		if (_r03UseOnStove._shownCount) {
			gameOver();
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotUseObjectOn(24, 64, 82, 180, &_r03UseOnStove_2, &_inventory[0x18]);

	// Hood: switching it on blows a paper onto the grid
	if (!_flags[kStatusKitchenHood]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(64, 80, 64, 14, &_r03LookHood);
		_msgPosY = 200;
		_msgPosX = 96;
		addHotSpotUse(64, 80, 64, 14, &_r03UseHood);
		_flags[kStatusKitchenHood] |= _r03UseHood._shownCount;
		if (_flags[kStatusKitchenHood]) {
			drawRoomSpriteAndShow(1);
			cleanEvents();
			waitMessageOrInput();
			eraseAllMessages();
			displayInfoMessage(&_r03InfoBut, 142, 200);
			waitMessageOrInput();
			eraseAllMessages();
			displayInfoMessage(&_r03InfoObjectOnGrid, 94, 200);
			waitMessageOrInput();
			eraseAllMessages();
		}
	}

	if (!_flags[kFlagTakeCookingBookPage]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 18, 111, 65, &_r03LookObject);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(16, 18, 111, 65, &_r03TakeObject, nullptr);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(10, 70, 68, 66, &_r03LookGrid);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(65, 55, 218, 161, &_r03LookPlant);

	if (!_flags[kFlagTakeMarmite]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 38, 8, 0, &_r03LookPot);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(44, 38, 8, 0, &_r03TakePot, &_inventory[2]);
		_flags[kFlagTakeMarmite] |= _r03TakePot._shownCount;
		if (_flags[kFlagTakeMarmite])
			drawRoomSpriteAndShow(9);
	}

	// Pans: the recipe needs the cooking book, then the ginger
	if (!_flags[kFlagSoupComplete]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(29, 28, 142, 101, &_r03LookPans);
		_msgPosY = _msgPosX = 0;
		if (!_flags[kFlagMissingGinger]) {
			addHotSpotUseObjectOn(29, 28, 142, 101, &_r03UseOnPans, &_inventory[0x17]);
			_flags[kFlagMissingGinger] |= _r03UseOnPans._shownCount;
		} else {
			addHotSpotUseObjectOn(29, 28, 142, 101, &_r03UseOnPans_2, &_inventory[0]);
			_flags[kFlagSoupComplete] |= _r03UseOnPans_2._shownCount;
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(29, 28, 142, 101, &_r03LookPans_2);
	}

	// Drawer
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(16, 27, 101, 209, &_r03LookDrawer);
	bool drawerSearched = _flags[kStatusKitchenDrawerDescription] != 0;
	if (!drawerSearched) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 23, 128, 200, &_r03LookDrawer_2);
		_flags[kFlagSearchDrawer] |= _r03LookDrawer_2._shownCount;
		drawerSearched = _flags[kFlagSearchDrawer] != 0;
	}

	if (drawerSearched) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(16, 23, 128, 200, &_r03UseDrawer);
		if (_r03UseDrawer._shownCount) {
			playSoundEffect(14);
			eraseAllMessages();
			++_kitchenDrawerOpen;
			drawKitchenDrawer();
			hlKitchenDrawer();
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	displayExit(180, 10, 309, 37, 0x4D, &_r03ExitHall); // Right arrow
	if (_r03ExitHall._shownCount) {
		_r03ExitHall._shownCount = 0;
		goRoom(2);
		return;
	}

	// Grid: any of two objects removes it
	if (!_flags[kFlagTakeCookingBookPage] && _flags[kStatusKitchenHood]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(64, 80, 64, 14, &_r03UseOnGrid, &_inventory[0x34]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(64, 80, 64, 14, &_r03UseOnGrid, &_inventory[0x16]);
		_flags[kFlagTakeCookingBookPage] |= _r03UseOnGrid._shownCount;
		if (_flags[kFlagTakeCookingBookPage]) {
			playSoundEffect(9);
			_inventory[4] = 1;
			drawRoomSpriteAndShow(8);
		}
	}

	// Trash bin: examine it to get objects back, use an object on it to throw it away
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(55, 25, 102, 227, &_r03LookTrashBin);
	if (_r03LookTrashBin._shownCount) {
		_r03LookTrashBin._shownCount = 0;
		playSoundEffect(10);
		handleTrashBin();
	}

	if (_selectedObjectFlags && !(_selectedObjectId & 0x80)) {
		_anyObjectSlot = 1;
		_msgPosY = 196;
		_msgPosX = 40;
		if (countTrashBinObjects() == 40) {
			addHotSpotUseObjectOn(55, 25, 102, 227, &_r03UseOnTrashBin_2, &_anyObjectSlot);
		} else {
			int object = _selectedObjectId & 0xFF;
			addHotSpotUseObjectOn(55, 25, 102, 227, &_r03UseOnTrashBin, &_anyObjectSlot);
			if (_r03UseOnTrashBin._shownCount) {
				_inventory[object] = 0;
				_trashbin[object] = 1;
				_selectedObjectId = -1;
			}
		}
	}

	setBackgroundHotspot();
}

/**
 * @brief Kitchen with the drawer open: only the book and the corkscrew are active, a click elsewhere closes it
 */
void CastlxEngine::hlKitchenDrawer() {
	_flags[kStatusKitchenDrawerDescription] = 1;

	if (!_flags[kFlagTakeCookingBook]) {
		_msgPosY = 300;
		_msgPosX = 100;
		addHotSpotLook(35, 36, 109, 184, &_r03LookBook);
		_msgPosY = 300;
		_msgPosX = 85;
		addHotSpotTake(35, 36, 109, 184, &_r03TakeBook, &_inventory[0x17]);
		_flags[kFlagTakeCookingBook] |= _r03TakeBook._shownCount;
		if (_flags[kFlagTakeCookingBook])
			drawKitchenDrawer();
	}

	if (!_flags[kFlagTakeCorkscrew]) {
		_msgPosY = 300;
		_msgPosX = 85;
		addHotSpotLook(37, 33, 171, 154, &_r03LookCorkscrew);
		_msgPosY = 300;
		_msgPosX = 85;
		addHotSpotTake(37, 33, 171, 154, &_r03TakeCorkscrew, &_inventory[0x16]);
		_flags[kFlagTakeCorkscrew] |= _r03TakeCorkscrew._shownCount;
		if (_flags[kFlagTakeCorkscrew])
			drawKitchenDrawer();
	}

	if (!(_selectedObjectFlags & 0x80) && _flagEnableHotspots && checkHotspot(400, 320, 0, 0)) {
		eraseAllMessages();
		playSoundEffect(14);
		drawRoomSpriteAndShow(10);
		_kitchenDrawerOpen = 0;
	}

	setBackgroundHotspot();
}

/**
 * @brief Open drawer, with the objects still in it
 */
void CastlxEngine::drawKitchenDrawer() {
	if (_flags[kFlagTakeCookingBook])
		drawRoomSpriteAndShow(_flags[kFlagTakeCorkscrew] ? 7 : 6);
	else
		drawRoomSpriteAndShow(_flags[kFlagTakeCorkscrew] ? 5 : 4);
}

} // End of namespace Castlx
