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

void CastlxEngine::initRoom04() {
	_cellarLightLevel = 0;
	if (_flags[kFlagCleanEngravedText])
		drawRoomSprite(4);

	if (!_flags[kFlagTakeLadder])
		drawRoomSprite(0);

	drawRoomSprite(_flags[kStatusElectricLever] ? 2 : 1);
	if (_flags[kFlagUnkFlag_0])
		drawRoomSprite(7);

	showFrame();
	// The palette stays black: hlCellar fades the light in
	initRoomCommon(false);
}

void CastlxEngine::hlCellar() {
	if (!(_cellarLightLevel & 0x8000)) {
		cellarLightStep();
		return;
	}

	// Once the light is on, the ghost appears at the first click, or when the lever message is gone
	if (!_flags[kFlagUnkFlag] && _flags[kFlagUnkFlag_0]) {
		bool hit = !(_selectedObjectFlags & 0x80) && _flagEnableHotspots && checkHotspot(400, 320, 0, 0);
		if (hit || !_r04UseElectricBox._shownCount) {
			cellarGhostMission(false);
			setBackgroundHotspot();
			return;
		}
	}

	_msgPosY = _msgPosX = 0;
	displayExit(330, 13, 305, 35, 0x4D, &_r04ExitKitchen); // Right arrow
	if (_r04ExitKitchen._shownCount) {
		_r04ExitKitchen._shownCount = 0;
		goRoom(3);
		return;
	}

	// Circuit breaker of the attic and the living room, in _Passage13
	if (_flags[kStatusElectricLever]) {
		if (_flags[kFlagLookCircuitBreaker]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(32, 27, 89, 213, _defineArray[13]._value ? &_r04UseLever_2 : &_r04UseLever);
		}

		_msgPosY = _msgPosX = 0;
		addHotSpotLook(32, 27, 89, 213, &_r04LookPillar_3);
		_flags[kFlagLookCircuitBreaker] |= _r04LookPillar_3._shownCount;
		if (_r04UseLever._shownCount || _r04UseLever_2._shownCount) {
			playSoundEffect(7);
			_defineArray[13]._value = (_defineArray[13]._value + 1) & 1;
			waitForClick();
			cleanEvents();
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(223, 26, 88, 137, &_r04LookPillar);

	// First visit, in the dark. The message has its own duration
	if (_defineArray[4]._value == 1 && _int8Counter3 > 150 && !_flags[kFlagUnkFlag_1] && !_r04InfoDark._shownCount) {
		++_flags[kFlagUnkFlag_1];
		++_r04InfoDark._shownCount;
		_r04InfoDark._expiry = _int8Counter3 + 300;
		if (setDisplayStringQueue(_r04InfoDark._shownCount, 56, 350, _r04InfoDark._detail, &_r04InfoDark))
			showMessage(_r04InfoDark._width, _r04InfoDark._detail, 56, 350);
	}

	if (!_flags[kStatusElectricLever] && !_flags[kFlagTakeLadder]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(124, 27, 106, 101, &_r04LookLadder);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(122, 24, 117, 224, &_r04LookLadder);
		_flags[kFlagLookLadder] |= _r04LookLadder._shownCount;
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(124, 27, 106, 101, &_r04TakeLadder, nullptr);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(122, 24, 117, 224, &_r04TakeLadder, nullptr);
	}

	if (!_flags[kStatusElectricLever]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(180, 78, 0, 116, &_r04LookBottle);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(180, 78, 0, 116, &_r04LookBottle, nullptr);
	}

	// Electric box: examine the pillar, then the box, then use the lever
	if (!_flags[kFlagLookElectricBox]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(32, 12, 233, 229, &_r04LookPillar_2);
		if (_r04LookPillar_2._shownCount)
			++_flags[kFlagLookElectricBox];
	} else {
		if (_flags[kFlagLookElectricBox_2]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(32, 12, 233, 229, &_r04UseElectricBox);
			if (_r04UseElectricBox._shownCount) {
				playSoundEffect(7);
				_flags[kStatusElectricLever] = (_flags[kStatusElectricLever] + 1) & 1;
				if (!_flags[kStatusElectricLever]) {
					drawRoomSpriteAndShow(1);
					fadeCellarLight(30);
				} else {
					drawRoomSpriteAndShow(2);
					_flags[kFlagUnkFlag_0] = 1;
					fadeCellarLight(256);
				}
			}
		}

		_msgPosY = _msgPosX = 0;
		addHotSpotLook(32, 12, 233, 229, &_r04LookElectricBox);
		if (_r04LookElectricBox._shownCount)
			_flags[kFlagLookElectricBox_2] = 1;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(223, 30, 224, 137, &_r04LookPillar);
	if (!_flags[kStatusElectricLever]) {
		setBackgroundHotspot();
		return;
	}

	// The ghost's aura replays its request
	if (_flags[kFlagUnkFlag_0]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(24, 14, 162, 236, &_r04LookGhostAura);
		_msgPosY = _msgPosX = 0;
		displayExit(24, 14, 162, 236, 0, &_txtCannotGo);
		if (_r04LookGhostAura._shownCount) {
			_r04LookGhostAura._shownCount = 0;
			eraseAllMessages();
			drawRoomSpriteAndShow(8);
			cellarGhostMission(true);
		}
	}

	if (!_flags[kFlagTakeLadder]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(124, 27, 106, 101, &_r04LookLadder);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(122, 24, 117, 224, &_r04LookLadder);
		_flags[kFlagLookLadder] |= _r04LookLadder._shownCount;
		_msgPosY = 50;
		_msgPosX = 160;
		addHotSpotTake(124, 27, 106, 101, &_r04TakeLadder_2, &_inventory[5]);
		_msgPosY = 50;
		_msgPosX = 160;
		addHotSpotTake(122, 24, 117, 224, &_r04TakeLadder_2, &_inventory[5]);
		_flags[kFlagTakeLadder] |= _r04TakeLadder_2._shownCount;
		if (_flags[kFlagTakeLadder]) {
			playSoundEffect(3);
			drawRoomSpriteAndShow(5);
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(223, 30, 224, 137, &_r04LookPillar);

	// Bottles on the high shelf: the ladder makes them reachable
	bool reachable = _flags[kFlagReachableBottles] != 0;
	if (!reachable) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(28, 33, 44, 160, &_r04LookBottles_4);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(28, 33, 44, 160, &_r04UseOnBottles, &_inventory[5]);
		_flags[kFlagReachableBottles] |= _r04UseOnBottles._shownCount;
		reachable = _flags[kFlagReachableBottles] != 0;
	}

	if (reachable) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(28, 16, 44, 160, &_r04LookBottles_5);
		if (!_flags[kFlagTakeBottle]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(28, 16, 60, 160, &_r04LookBottles_6);
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(28, 16, 60, 160, &_r04TakeBottle_3, &_inventory[0x21]);
			_flags[kFlagTakeBottle] |= _r04TakeBottle_3._shownCount;
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(28, 16, 60, 160, &_r04LookBottles_5);

	// Close-up on a bottle
	_msgPosY = 22;
	_msgPosX = 102;
	addHotSpotLook(47, 35, 8, 181, &_r04LookBottles);
	if (_r04LookBottles._shownCount) {
		drawRoomSpriteAndShow(11);
		waitForClick();
		drawRoomSprite(12);
		if (_flags[kFlagUnkFlag_0])
			drawRoomSprite(7);
		if (!_flags[kFlagTakeLadder])
			drawRoomSprite(0);
		if (_flags[kFlagCleanEngravedText])
			drawRoomSprite(4);
		showFrame();
		cleanEvents();
	}

	// Dirty bottle with a photograph inside
	if (!_flags[kFlagUseOnBottle]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 29, 43, 225, &_r04LookBottles_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(44, 29, 43, 225, &_r04TakeBottle, nullptr);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle, &_inventory[0x12]);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle, &_inventory[0x3A]);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle, &_inventory[0x33]);
		_flags[kFlagUseOnBottle] |= _r04UseOnBottle._shownCount;
	} else if (!_flags[kFlagLookPicture]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 29, 43, 225, &_r04LookBottle_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(44, 29, 43, 225, &_r04TakeBottle_2, nullptr);
		_msgPosY = 120;
		_msgPosX = 30;
		addHotSpotUseObjectOn(44, 29, 43, 225, &_r04UseOnBottle_2, &_inventory[0x16]);
		_flags[kFlagLookPicture] |= _r04UseOnBottle_2._shownCount;
		if (_flags[kFlagLookPicture]) {
			_inventory[6] = 1;
			drawRoomSpriteAndShow(9);
			waitForClick();
			drawRoomSpriteAndShow(10);
			displayInfoMessage(&_r04InfoPhotoCrumbles, 80, 180);
			cleanEvents();
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 29, 43, 225, &_r04LookBottles_3);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(80, 39, 150, 200, &_r04LookRoom);
	_msgPosY = _msgPosX = 0;
	displayExit(80, 39, 150, 200, 0x48, &_r04ExitRoom); // Up arrow

	// Engraved text on the floor: dust it off, then translate it
	bool cleaned = _flags[kFlagCleanEngravedText] != 0;
	if (!cleaned) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(101, 93, 124, 299, &_r04LookFloor);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(38, 240, 81, 362, &_r04LookFloor);
		if (_r04LookFloor._shownCount)
			_flags[kFlagFindEngravedText] = 1;

		if (_flags[kFlagFindEngravedText]) {
			static const int kDustingObjects[] = { 0x3A, 0x33, 0x12 };
			for (int i = 0; i < ARRAYSIZE(kDustingObjects); ++i) {
				_msgPosY = 10;
				_msgPosX = 80;
				addHotSpotUseObjectOn(101, 93, 124, 299, &_r04UseOnFloor, &_inventory[kDustingObjects[i]]);
			}
			for (int i = 0; i < ARRAYSIZE(kDustingObjects); ++i) {
				_msgPosY = 10;
				_msgPosX = 80;
				addHotSpotUseObjectOn(38, 240, 81, 362, &_r04UseOnFloor, &_inventory[kDustingObjects[i]]);
			}
			_flags[kFlagCleanEngravedText] |= _r04UseOnFloor._shownCount;
			if (_flags[kFlagCleanEngravedText]) {
				drawRoomSprite(4);
				if (!_flags[kFlagTakeLadder])
					drawRoomSprite(0);
				showFrame();
				cleaned = true;
			}
		}
	}

	if (cleaned) {
		bool translated = _flags[kFlagTranslateEngravedText] != 0;
		if (!translated) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(101, 93, 124, 299, &_r04LookFloor_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(38, 240, 81, 362, &_r04LookFloor_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(101, 93, 124, 299, &_r04UseOnFloor_2, &_inventory[0x20]);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(38, 240, 81, 362, &_r04UseOnFloor_2, &_inventory[0x20]);
			_flags[kFlagTranslateEngravedText] |= _r04UseOnFloor_2._shownCount;
			translated = _flags[kFlagTranslateEngravedText] != 0;
		}

		if (translated) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(101, 93, 124, 299, &_r04LookFloor_3);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(38, 240, 81, 362, &_r04LookFloor_3);
		}
	}

	// Crate: examine it, then take the batteries and the screwdriver
	bool emptied = _flags[kFlagEmptyBox] != 0;
	if (!emptied && _flags[kFlagSearchBox]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(18, 35, 27, 327, &_r04TakeTools, &_inventory[0x0A]);
		_flags[kFlagEmptyBox] |= _r04TakeTools._shownCount;
		if (_flags[kFlagEmptyBox]) {
			_inventory[0x34] = 1;
			emptied = true;
		}
	}

	if (!emptied) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(125, 55, 25, 275, &_r04LookCrate);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(65, 80, 0, 335, &_r04LookCrate);
		_flags[kFlagSearchBox] |= _r04LookCrate._shownCount;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(125, 55, 25, 275, &_r04LookCrate_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(65, 80, 0, 335, &_r04LookCrate_2);
	}

	setBackgroundHotspot();
}

/**
 * @brief Cellar entry: one step of the light fade-in per frame, dim with the lever down, full with the lever up
 */
void CastlxEngine::cellarLightStep() {
	_paletteFctStart = 0;
	_paletteFctCounter = 219;
	int maxLevel = _flags[kStatusElectricLever] ? 256 : 30;
	_cellarLightLevel += _flags[kStatusElectricLever] ? 32 : 16;
	int level = _cellarLightLevel;
	if (level <= maxLevel) {
		setScaledPalette(_loadedPalette, level);
		return;
	}

	if (_flags[kStatusElectricLever]) {
		_cellarLightLevel = 0x8100;
		level = 256;
	} else {
		// The original goes slightly above 30 here
		_cellarLightLevel |= 0x8000;
	}

	setScaledPalette(_loadedPalette, level);
	_paletteFctStart = 219;
	_paletteFctCounter = 37;
	setPaletteFrom(_loadedPalette);
	createTransparencyMapping();
}

/**
 * @brief Fade the cellar light to 30 (lever down) or 256 (lever up), 5 by 5
 */
void CastlxEngine::fadeCellarLight(int target) {
	_paletteFctStart = 0;
	_paletteFctCounter = 219;
	int level = _cellarLightLevel & 0x7FFF;
	if (target < level) {
		while (level > target && !shouldQuit()) {
			waitRetrace();
			setScaledPalette(_loadedPalette, level);
			level -= 5;
		}
	} else {
		// The original goes up to 263: clamped, as 8-bit colors would overflow
		while (level < target + 8 && !shouldQuit()) {
			waitRetrace();
			setScaledPalette(_loadedPalette, MIN(level, 256));
			level += 5;
		}
	}

	setScaledPalette(_loadedPalette, target);
	_cellarLightLevel = 0x8000 | target;
	createTransparencyMapping();
	eraseAllMessages();
}

/**
 * @brief The ghost appears and explains its request in three messages
 * @param fromAura - replayed by examining the aura: the ghost sprite was already drawn and the music not restarted first
 */
void CastlxEngine::cellarGhostMission(bool fromAura) {
	if (!fromAura) {
		playMissionSong();
		_flags[kFlagUnkFlag] = 1;
		eraseAllMessages();
		revealSprite(3);
	} else {
		revealSprite(3);
		playMissionSong();
	}

	displayInfoMessage(&_r04InfoGhost, 68, 86);
	waitForClick();
	displayInfoMessage(&_r04InfoGhost_2, 12, 180);
	waitForClick();
	displayInfoMessage(&_r04InfoGhost_3, 190, 200);
	waitForClick();
	// Deviation: the original leaves the three messages queued. The refresh below copies the page holding
	// them over the clean one, so erasing them later restored broken pieces instead of the room
	eraseAllMessages();
	drawRoomSprite(6);
	drawRoomSprite(7);
	if (_flags[kFlagCleanEngravedText])
		drawRoomSprite(4);
	showFrame();
	cleanEvents();
}

/**
 * @brief Stop the music and play SONG1.OUT
 */
void CastlxEngine::playMissionSong() {
	stopMusic();
	startMusic(1);
}

} // End of namespace Castlx
