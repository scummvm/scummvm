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

void CastlxEngine::initRoom06() {
	if (_flags[kFlagSearchBathrobe] && !_flags[kFlagTakeHandkerchief])
		drawRoomSprite(2);

	if (!_flags[kFlagTakeDuckPottery])
		drawRoomSprite(1);

	if (_flags[kFlagTakeDictionnaries]) {
		drawRoomSprite(0);
		if (_flags[kFlagLookBoatInBottle_2])
			drawRoomSprite(10);
	}

	if (_flags[kFlagUseClock])
		drawRoomSprite(7);

	if (_flags[kFlagTakeAshtray])
		drawRoomSprite(12);

	drawRoomSprite(8);
	if (_flags[kFlagStartVCR])
		drawRoomSprite(13);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlLivingRoom() {
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(70, 135, 180, 325, &_r06LookCushion);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(64, 46, 47, 115, &_r06LookTv);

	// Looking at the VCR takes the remote control lying on it
	bool remoteTaken = _flags[kFlagTakeRemote] != 0;
	if (!remoteTaken) {
		_msgPosY = 10;
		_msgPosX = 50;
		addHotSpotLook(18, 43, 50, 193, &_r06LookVcr);
		_flags[kFlagTakeRemote] |= _r06LookVcr._shownCount;
		remoteTaken = _flags[kFlagTakeRemote] != 0;
		if (remoteTaken) {
			_inventory[0x38] = 1;
			drawRoomSpriteAndShow(3);
			waitForClick();
			drawRoomSpriteAndShow(4);
			cleanEvents();
		}
	}

	if (remoteTaken) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(18, 43, 50, 193, &_r06LookVcr_2);
	}

	// TV and VCR: they need power (cellar circuit breaker), the remote, then the video tape
	if (!(_defineArray[13]._value & 1)) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(64, 46, 47, 115, &_r06UseTv);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(18, 43, 50, 193, &_r06UseVcr_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(18, 43, 50, 193, &_r06UseOnVcr_2, &_inventory[0x38]);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(18, 43, 50, 193, &_r06UseOnVcr_2, &_inventory[0x1B]);
	} else {
		bool vcrOn = _flags[kFlagSwitchVCR] != 0;
		if (!vcrOn) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(64, 46, 47, 115, &_r06UseTv_2);
			_msgPosY = _msgPosX = 0;
			addHotSpotUse(18, 43, 50, 193, &_r06UseVcr);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(64, 46, 47, 115, &_r06UseOnVcr_3, &_inventory[0x38]);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(18, 43, 50, 193, &_r06UseOnVcr_3, &_inventory[0x38]);
			_flags[kFlagSwitchVCR] |= _r06UseOnVcr_3._shownCount;
			vcrOn = _flags[kFlagSwitchVCR] != 0;
		}

		if (!vcrOn) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(18, 43, 50, 193, &_r06UseOnVcr_2, &_inventory[0x1B]);
		} else {
			if (!_flags[kFlagStartVCR]) {
				_msgPosY = 30;
				_msgPosX = 30;
				addHotSpotUseObjectOn(18, 43, 50, 193, &_r06UseOnVcr, &_inventory[0x1B]);
				_flags[kFlagStartVCR] |= _r06UseOnVcr._shownCount;
				if (_flags[kFlagStartVCR]) {
					_inventory[0x1B] = 0;
					playSoundEffect(7);
					drawRoomSpriteAndShow(13);
				}
			}

			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(64, 46, 47, 115, &_r06UseOnTv, &_inventory[0x38]);
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(18, 43, 50, 193, &_r06UseOnVcr_4, &_inventory[0x38]);
		}
	}

	// Ashtray, lying on a fake book which hides the video tape
	if (!_flags[kFlagTakeAshtray]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(16, 15, 27, 332, &_r06LookAshtray);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(16, 15, 27, 332, &_r06TakeAshtray, &_inventory[0x23]);
		_flags[kFlagTakeAshtray] |= _r06TakeAshtray._shownCount;
		if (_flags[kFlagTakeAshtray])
			drawRoomSpriteAndShow(12);
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(62, 51, 11, 338, &_r06LookBook);
		if (!_flags[kFlagOpenFakeBook]) {
			_msgPosY = 60;
			_msgPosX = 86;
			addHotSpotUse(62, 51, 11, 338, &_r06UseBook);
			_flags[kFlagOpenFakeBook] |= _r06UseBook._shownCount;
			if (_flags[kFlagOpenFakeBook]) {
				playSoundEffect(5);
				_inventory[0x1B]++;
				drawRoomSpriteAndShow(5);
				waitForClick();
				drawRoomSpriteAndShow(6);
				cleanEvents();
			}
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(41, 22, 298, 148, &_r06LookCandelabra);
	_msgPosY = _msgPosX = 0;
	addHotSpotTake(41, 22, 298, 148, &_r06TakeCandelabra, nullptr);

	// Duck pottery: its neck unscrews, the body hides the golden vibrator
	if (!_flags[kFlagTakeDuckPottery]) {
		bool examined = _flags[kFlagExamineDuckPottery] != 0;
		if (!examined) {
			_msgPosY = _msgPosX = 0;
			addHotSpotUseObjectOn(15, 17, 26, 267, &_r06UseOnDuck, &_inventory[0x26]);
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(15, 17, 26, 267, &_r06LookDuck);
			_flags[kFlagExamineDuckPottery] |= _r06LookDuck._shownCount | _r06UseOnDuck._shownCount;
			examined = _flags[kFlagExamineDuckPottery] != 0;
		}

		if (examined) {
			if (!_flags[kFlagOpenDuckPottery]) {
				_msgPosY = _msgPosX = 0;
				addHotSpotLook(15, 17, 26, 267, &_r06LookDuck_2);
				_msgPosY = _msgPosX = 0;
				addHotSpotUse(15, 17, 26, 267, &_r06UseDuck);
				_flags[kFlagOpenDuckPottery] |= _r06UseDuck._shownCount;
				if (_flags[kFlagOpenDuckPottery])
					_inventory[0x39]++;
			} else {
				_msgPosY = _msgPosX = 0;
				addHotSpotLook(20, 10, 34, 250, &_r06LookDuck);
			}
		}

		if (_flags[kFlagOpenDuckPottery]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(15, 17, 26, 267, &_r06TakeDuck, &_inventory[0x24]);
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(20, 10, 34, 250, &_r06TakeDuck, &_inventory[0x24]);
			_flags[kFlagTakeDuckPottery] |= _r06TakeDuck._shownCount;
			if (_flags[kFlagTakeDuckPottery])
				drawRoomSpriteAndShow(9);
		}
	}

	// Dictionaries, hiding the bottle with the boat
	if (!_flags[kFlagTakeDictionnaries]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(27, 19, 49, 85, &_r06LookDictionaries);
		_flags[kFlagLookDictionnaries] |= _r06LookDictionaries._shownCount;
		if (_flags[kFlagLookDictionnaries]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotTake(27, 19, 49, 85, &_r06TakeDictionaries, &_inventory[0x20]);
			_flags[kFlagTakeDictionnaries] |= _r06TakeDictionaries._shownCount;
			if (_flags[kFlagTakeDictionnaries]) {
				_inventory[0x2C]++;
				_inventory[0x2D]++;
				playSoundEffect(5);
				drawRoomSpriteAndShow(0);
			}
		}
	} else if (!_flags[kFlagLookBoatInBottle_2]) {
		_msgPosY = 200;
		_msgPosX = 80;
		addHotSpotLook(11, 19, 61, 95, &_r06LookBottle);
		byte shown = _r06LookBottle._shownCount;
		_flags[kFlagLookBoatInBottle_1] |= shown;
		if (_flags[kFlagLookBoatInBottle_1] && shown) {
			drawRoomSpriteAndShow(15);
			waitForClick();
			drawRoomSpriteAndShow(16);
			cleanEvents();
		}
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(11, 19, 61, 95, &_r06TakeBottle, &_inventory[0x1E]);
		_flags[kFlagLookBoatInBottle_2] |= _r06TakeBottle._shownCount;
		if (_flags[kFlagLookBoatInBottle_2]) {
			playSoundEffect(5);
			drawRoomSpriteAndShow(10);
		}
	}

	// Tilted painting
	if (!_flags[kFlagFixPainting]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(60, 41, 243, 68, &_r06LookPainting_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(60, 41, 243, 68, &_r06UsePainting);
		if (_r06UsePainting._shownCount) {
			playSoundEffect(7);
			_flags[kFlagFixPainting] = 1;
		}
	}

	// Clock: turning its hands opens the passage behind the hearth
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(32, 16, 244, 155, &_r06LookClock);
	_msgPosY = _msgPosX = 0;
	addHotSpotTake(32, 16, 244, 155, &_r06TakeClock, nullptr);
	if (!_flags[kFlagUseClock]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(32, 16, 244, 155, &_r06UseClock);
		_msgPosY = 220;
		_msgPosX = 50;
		addHotSpotUseObjectOn(32, 16, 244, 155, &_r06UseOnClock, &_inventory[0x34]);
		if (_r06UseOnClock._shownCount) {
			playSoundEffect(0);
			_flags[kFlagUseClock] = 1;
			_defineArray[7]._value = 1;
			drawRoomSpriteAndShow(7);
		}
	}

	if (!_flags[kFlagTakeKeyInVase]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(39, 21, 276, 150, &_r06LookVase);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(39, 21, 276, 150, &_r06TakeVase, &_inventory[0x3C]);
		_flags[kFlagTakeKeyInVase] |= _r06TakeVase._shownCount;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(39, 21, 276, 150, &_r06LookVase_2);
	}

	if (_defineArray[7]._value) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(93, 41, 263, 217, &_r06LookHearth_2);
		_msgPosY = _msgPosX = 0;
		displayExit(93, 41, 263, 217, 0x4D, &_r06ExitHearth); // Right arrow
		if (_r06ExitHearth._shownCount) {
			_r06ExitHearth._shownCount = 0;
			playSoundEffect(3);
			cleanEvents();
			goRoom(7);
			return;
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(93, 41, 263, 217, &_r06LookHearth);
	}

	// Bathrobe, hiding the handkerchief
	bool searched = _flags[kFlagSearchBathrobe] != 0;
	if (!searched) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(97, 57, 99, 226, &_r06LookBathrobe);
		_flags[kFlagSearchBathrobe] |= _r06LookBathrobe._shownCount;
		searched = _flags[kFlagSearchBathrobe] != 0;
		if (searched)
			drawRoomSpriteAndShow(2);
	}

	if (searched && !_flags[kFlagTakeHandkerchief]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(15, 9, 152, 289, &_r06LookHandkerchief);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(15, 9, 152, 289, &_r06TakeHandkerchief, &_inventory[0x33]);
		_flags[kFlagTakeHandkerchief] |= _r06TakeHandkerchief._shownCount;
		if (_flags[kFlagTakeHandkerchief])
			drawRoomSpriteAndShow(11);
	}

	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_r06ExitDiningRoom); // Down arrow
	if (_r06ExitDiningRoom._shownCount) {
		_r06ExitDiningRoom._shownCount = 0;
		goRoom(5);
		return;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(43, 25, 181, 201, &_r06LookVase_3);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(46, 12, 187, 240, &_r06LookVase_3);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(20, 13, 218, 97, &_r06LookHalogenLamp);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(190, 2, 224, 116, &_r06LookHalogenLamp);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(46, 25, 213, 69, &_r06LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(55, 22, 218, 120, &_r06LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(37, 20, 218, 180, &_r06LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(83, 25, 295, 47, &_r06LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(148, 29, 177, 82, &_r06LookPainting);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(168, 164, 0, 63, &_r06LookBookcase);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(55, 77, 0, 231, &_r06LookBookcase);

	setBackgroundHotspot();
}

} // End of namespace Castlx
