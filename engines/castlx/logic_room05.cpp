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

void CastlxEngine::initRoom05() {
	if (_flags[kFlagStrangeNumbness]) {
		drawRoomSprite(0);
		drawRoomSprite(1);
	}

	drawRoomSprite(5);
	if (!_flags[kFlagChaliceTaken])
		drawRoomSprite(6);

	if (_flags[kFlagPaintingMoved])
		drawRoomSprite(3);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlDiningRoom() {
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(18, 31, 143, 200, &_r05LookPlate);

	// The soup is poisoned
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(14, 33, 210, 205, &_r05LookPlate_2);
	_msgPosY = 150;
	_msgPosX = 80;
	addHotSpotUse(14, 33, 210, 205, &_r05UseSoup);
	if (_r05UseSoup._shownCount) {
		cleanEvents();
		waitMessageOrInput();
		eraseAllMessages();
		displayInfoMessage(&_r05InfoSoup, 80, 150);
		waitMessageOrInput();
		eraseAllMessages();
		displayInfoMessage(&_r05InfoSoup_2, 80, 150);
		gameOver();
		return;
	}

	if (!_flags[kFlagGetSilverCuttlery]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 12, 208, 212, &_r05LookCutlery);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(12, 12, 238, 205, &_r05LookCutlery);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(16, 12, 208, 212, &_r05TakeCutlery, &_inventory[0x1D]);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(12, 12, 238, 205, &_r05TakeCutlery, &_inventory[0x1D]);
		_flags[kFlagGetSilverCuttlery] |= _r05TakeCutlery._shownCount;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(53, 56, 220, 254, &_r05LookArmchair);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(29, 13, 131, 158, &_r05LookCup);

	if (!_flags[kFlagChaliceTaken]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(40, 18, 175, 166, &_r05LookCup_2);
		_msgPosY = 300;
		_msgPosX = 50;
		addHotSpotTake(40, 18, 175, 166, &_r05TakeCup, &_inventory[0x2E]);
		_flags[kFlagChaliceTaken] |= _r05TakeCup._shownCount;
		if (_flags[kFlagChaliceTaken])
			drawRoomSpriteAndShow(7);
	}

	// Candelabra: lighting it brings Maeva's vision, touching it once lit is fatal
	if (!_flags[kFlagStrangeNumbness]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(56, 14, 237, 90, &_r05LookCandelabra);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(60, 14, 284, 89, &_r05LookCandelabra);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(56, 14, 237, 90, &_r05TakeCandelabra, nullptr);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(60, 14, 284, 89, &_r05TakeCandelabra, nullptr);
		_msgPosY = 20;
		_msgPosX = 10;
		addHotSpotUseObjectOn(56, 14, 237, 90, &_r05UseOnCandelabra, &_inventory[0x18]);
		_msgPosY = 20;
		_msgPosX = 10;
		addHotSpotUseObjectOn(60, 14, 284, 89, &_r05UseOnCandelabra, &_inventory[0x18]);
		_flags[kFlagStrangeNumbness] |= _r05UseOnCandelabra._shownCount;
		if (_flags[kFlagStrangeNumbness])
			candelabraVision();
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(56, 14, 237, 90, &_r05LookCandelabra_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(60, 14, 284, 89, &_r05LookCandelabra_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(56, 14, 237, 90, &_r05TakeCandelabra_2, nullptr);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(60, 14, 284, 89, &_r05TakeCandelabra_2, nullptr);
		if (_r05TakeCandelabra_2._shownCount) {
			gameOver();
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(54, 126, 109, 179, &_r05LookTable);

	_msgPosY = _msgPosX = 0;
	displayExit(202, 72, 16, 20, 0x48, &_r05ExitLivingRoom); // Up arrow
	if (_r05ExitLivingRoom._shownCount) {
		_r05ExitLivingRoom._shownCount = 0;
		goRoom(6);
		return;
	}

	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_r05ExitHall); // Down arrow
	if (_r05ExitHall._shownCount) {
		_r05ExitHall._shownCount = 0;
		goRoom(2);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(76, 25, 117, 46, &_r05LookPainting);

	// Tilted painting, hiding the safe
	bool hidden = false;
	if (!_flags[kFlagPaintingMoved]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(71, 39, 175, 49, &_r05LookPainting_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(71, 39, 175, 49, &_r05UsePainting);
		_flags[kFlagPaintingMoved] |= _r05UsePainting._shownCount;
		if (_flags[kFlagPaintingMoved]) {
			playSoundEffect(3);
			drawRoomSpriteAndShow(3);
		} else {
			hidden = true;
		}
	}

	if (!hidden) {
		bool open = _flags[kFlagOpenSafe] != 0;
		if (!open) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(74, 22, 190, 46, &_r05LookSafe);
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(74, 22, 190, 46, &_r05UseSafe);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(21, 14, 197, 73, &_r05UseOnSafe, &_inventory[0x1E]);
			_flags[kFlagOpenSafe] |= _r05UseOnSafe._shownCount;
			open = _flags[kFlagOpenSafe] != 0;
			if (open)
				playSoundEffect(13);
		}

		if (open && !_flags[kFlagGetMessageFragment]) {
			// The original examines the content with the painting's area
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(71, 39, 175, 49, &_r05LookSafe_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(71, 22, 190, 48, &_r05UseSafe_2);
			_flags[kFlagGetMessageFragment] |= _r05UseSafe_2._shownCount;
			if (_flags[kFlagGetMessageFragment])
				_inventory[0x31] = 1;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(46, 43, 137, 0, &_r05LookChandelier);
	_msgPosY = _msgPosX = 0;
	addHotSpotTake(46, 43, 137, 0, &_r05TakeChandelier, nullptr);

	// Once the candles are lit, the mirror replays the vision
	if (_flags[kFlagStrangeNumbness]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(98, 20, 260, 17, &_r05LookMirror);
		if (_r05LookMirror._shownCount) {
			eraseAllMessages();
			mirrorVision();
		}
	}

	setBackgroundHotspot();
}

/**
 * @brief Candles lit: the room fills with smoke, then Maeva appears
 */
void CastlxEngine::candelabraVision() {
	playSoundEffect(6);
	drawRoomSprite(0);
	drawRoomSprite(1);
	drawRoomSprite(5);
	if (!_flags[kFlagChaliceTaken])
		drawRoomSprite(6);

	showFrame();
	playMissionSong();
	waitTicksOrInput(0x41A);
	eraseAllMessages();
	maevaVision();
}

/**
 * @brief The mirror replays Maeva's vision
 */
void CastlxEngine::mirrorVision() {
	playMissionSong();
	maevaVision();
}

/**
 * @brief Maeva warns against the soup, then her voice fades: library, books, midnight
 */
void CastlxEngine::maevaVision() {
	drawRoomSpriteAndShow(4);
	displayInfoMessage(&_r05InfoMaeva, 76, 50);
	waitTicksOrInput(6750);
	eraseAllMessages();
	displayInfoMessage(&_r05InfoMaeva_2, 170, 250);
	waitTicksOrInput(1200);
	eraseAllMessages();
	cleanEvents();
	drawRoomSpriteAndShow(8);
}

} // End of namespace Castlx
