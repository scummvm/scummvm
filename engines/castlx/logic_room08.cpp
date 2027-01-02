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

void CastlxEngine::initRoom08() {
	if (_flags[kFlagCleanMaevaPaintings])
		drawRoomSprite(4);

	if (_flags[kFlagUseStatueHead]) {
		drawRoomSprite(0);
		drawRoomSprite(7);
	}

	drawRoomSprite(12);
	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlLibrary() {
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(40, 25, 152, 135, &_r08LookBust);
	_msgPosY = _msgPosX = 0;
	addHotSpotTake(40, 25, 152, 135, &_r08TakeBust, nullptr);

	// Bust: its head turns and opens the trapdoor hiding the halogen bulb
	if (!_flags[kFlagSeeBustStria]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(34, 15, 156, 100, &_r08LookBust);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(34, 15, 156, 100, &_r08UseOnBust, &_inventory[0x26]);
		_msgPosY = _msgPosX = 0;
		addHotSpotTake(34, 15, 156, 100, &_r08TakeBust, nullptr);
		_flags[kFlagSeeBustStria] |= _r08TakeBust._shownCount | _r08UseOnBust._shownCount;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(34, 15, 156, 100, &_r08LookBustHead);
		if (!_flags[kFlagUseBulb]) {
			bool headTurned = _flags[kFlagUseStatueHead] != 0;
			if (!headTurned) {
				_msgPosY = _msgPosX = 0;
				addHotSpotUse(34, 15, 156, 100, &_r08UseBustHead);
				_flags[kFlagUseStatueHead] |= _r08UseBustHead._shownCount;
				headTurned = _flags[kFlagUseStatueHead] != 0;
				if (headTurned) {
					playSoundEffect(3);
					drawRoomSprite(0);
					drawRoomSpriteAndShow(7);
				}
			}

			if (headTurned) {
				_msgPosY = _msgPosX = 0;
				addHotSpotLook(42, 40, 29, 358, &_r08LookTrapdoor);
				if (!_flags[kFlagUseBulb]) {
					_msgPosY = _msgPosX = 0;
					addHotSpotUse(42, 40, 29, 358, &_r08UseTrapdoor);
					_flags[kFlagUseBulb] |= _r08UseTrapdoor._shownCount;
					if (_flags[kFlagUseBulb]) {
						playSoundEffect(3);
						_inventory[0x19] = 1;
					}
				}
			}
		}
	}

	// Lamp: the new bulb, then Maeva's voice, then the necklace makes her appear
	if (!_flags[kFlagChangeBulb]) {
		_msgPosY = _msgPosX = 0;
		// Original bug fixed: description swapped
		addHotSpotLook(21, 21, 152, 220, &_r08LookLamp_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(21, 21, 152, 220, &_r08UseOnLamp, &_inventory[0x19]);
		_flags[kFlagChangeBulb] |= _r08UseOnLamp._shownCount;
		if (_flags[kFlagChangeBulb])
			_flags[kCounterHearMaevaVoice1] = 1;
	} else {
		_msgPosY = _msgPosX = 0;
		// Original bug fixed: description swapped
		addHotSpotLook(21, 21, 152, 220, &_r08LookLamp);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotUse(21, 21, 152, 220, &_r08UseLamp);

	// A word in the original; it never goes past 141, so the byte saved with the flags is enough
	byte voiceCounter = (byte)_flags[kCounterHearMaevaVoice1];
	if (voiceCounter) {
		voiceCounter++;
		if (voiceCounter > 140) {
			voiceCounter = 0;
			displayInfoMessage(&_r08InfoVoice, 10, 350);
		}
		_flags[kCounterHearMaevaVoice1] = (int8)voiceCounter;
	}

	if (_flags[kFlagChangeBulb] && !_flags[kCounterHearMaevaVoice2]) {
		_msgPosY = 20;
		_msgPosX = 10;
		addHotSpotUseObjectOn(21, 21, 152, 220, &_r08UseOnLamp_2, &_inventory[0x29]);
		_flags[kCounterHearMaevaVoice2] |= _r08UseOnLamp_2._shownCount;
		if (_flags[kCounterHearMaevaVoice2]) {
			hideInfoMessage(&_r08InfoVoice);
			playMissionSong();
			playSoundEffect(6);
			revealSprite(1);
			waitForClick();
			drawRoomSprite(5);
			if (_flags[kFlagCleanMaevaPaintings]) {
				drawRoomSprite(4);
				if (_flags[kFlagUseStatueHead])
					drawRoomSprite(0);
			}
			showFrame();
			cleanEvents();
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(101, 21, 17, 95, &_r08LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(47, 29, 117, 169, &_r08LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(28, 16, 123, 221, &_r08LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(49, 29, 181, 170, &_r08LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(27, 13, 189, 223, &_r08LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(51, 19, 301, 77, &_r08LookPaintings);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(59, 16, 305, 138, &_r08LookPaintings);

	// Damaged book holding the missing page of the recipe
	if (_flags[kFlagLookUnnamedBook]) {
		bool looked = _flags[kFlagLookLibraryBook] != 0;
		if (!looked) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 7, 89, 139, &_r08LookBook);
			_flags[kFlagLookLibraryBook] |= _r08LookBook._shownCount;
			looked = _flags[kFlagLookLibraryBook] != 0;
		}

		if (looked && !_flags[kFlagGetMissingRecipePage]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(26, 7, 89, 139, &_r08LookPage);
			if (_inventory[4]) {
				_msgPosY = _msgPosX = 0;
				addHotSpotUseObjectOn(26, 7, 89, 139, &_r08UseOnPage, &_inventory[0x17]);
				_flags[kFlagGetMissingRecipePage] |= _r08UseOnPage._shownCount;
			}
		}
	}

	if (_flags[kFlagGetMissingRecipePage]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(26, 7, 89, 139, &_r08LookPage_2);
	}

	// Stepladder: using it before examining it is fatal
	_msgPosY = 320;
	_msgPosX = 80;
	addHotSpotLook(91, 34, 45, 138, &_r08LookStepladder);
	_msgPosY = 320;
	_msgPosX = 80;
	addHotSpotLook(82, 26, 68, 201, &_r08LookStepladder);
	_flags[kFlagExamineStool] |= _r08LookStepladder._shownCount;
	if (_flags[kFlagExamineStool]) {
		_msgPosY = 320;
		_msgPosX = 80;
		addHotSpotUse(91, 34, 45, 138, &_r08UseStepladder);
		_msgPosY = 320;
		_msgPosX = 80;
		addHotSpotUse(82, 26, 68, 201, &_r08UseStepladder);
		_flags[kFlagMoveStool] |= _r08UseStepladder._shownCount;
	} else {
		_msgPosY = 50;
		_msgPosX = 90;
		addHotSpotUse(91, 34, 45, 138, &_r08UseStepladder_2);
		_msgPosY = 50;
		_msgPosX = 90;
		addHotSpotUse(82, 26, 68, 201, &_r08UseStepladder_2);
		if (_r08UseStepladder_2._shownCount) {
			playSoundEffect(3);
			drawRoomSpriteAndShow(2);
			gameOver();
			return;
		}
	}

	// Maeva's portrait, painted over: turpentine reveals the real painting.
	// The original tests kFlagExamineStool twice here, probably meaning kFlagMoveStool once.
	bool cleanable = true;
	if (!_flags[kFlagExamineStool]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(152, 72, 128, 0, &_r08LookPortrait);
	} else if (!_flags[kFlagLookMaevaPaintings1]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(152, 72, 128, 0, &_r08LookPortrait_2);
		_flags[kFlagLookMaevaPaintings1] |= _r08LookPortrait_2._shownCount;
	} else if (!_flags[kFlagCleanMaevaPaintings]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(152, 72, 128, 0, &_r08LookPortrait_3);
		_flags[kFlagLookMaevaPaintings2] |= _r08LookPortrait_3._shownCount;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(152, 72, 128, 0, &_r08LookPortrait_4);
		cleanable = false;
	}

	if (cleanable && _flags[kFlagLookMaevaPaintings2] && !_flags[kFlagCleanMaevaPaintings]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(152, 72, 128, 0, &_r08UseOnPortrait, &_inventory[0x2F]);
		_flags[kFlagCleanMaevaPaintings] |= _r08UseOnPortrait._shownCount;
		if (_flags[kFlagCleanMaevaPaintings]) {
			waitSlowTicks(60);
			playMissionSong();
			revealSprite(4);
			if (_flags[kFlagUseStatueHead])
				drawRoomSpriteAndShow(0);
		}
	}

	// Sideboard, opened with the vase key: turpentine
	bool open = _flags[kFlagOpenBuffet] != 0;
	if (!open) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(96, 32, 149, 174, &_r08LookSideboard);
		_msgPosY = _msgPosX = 0;
		addHotSpotUse(96, 32, 149, 174, &_r08LookSideboard);
		_msgPosY = _msgPosX = 0;
		addHotSpotUseObjectOn(96, 32, 149, 174, &_r08UseOnSideboard, &_inventory[0x3C]);
		_flags[kFlagOpenBuffet] |= _r08UseOnSideboard._shownCount;
		open = _flags[kFlagOpenBuffet] != 0;
		if (open) {
			playSoundEffect(12);
			_inventory[0x3C] = 0;
		}
	}

	if (open) {
		if (!_flags[kFlagGetTurpentine]) {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(96, 32, 149, 174, &_r08LookSideboard_2);
			_flags[kFlagGetTurpentine] |= _r08LookSideboard_2._shownCount;
			if (_flags[kFlagGetTurpentine])
				_inventory[0x2F] = 1;
		} else {
			_msgPosY = _msgPosX = 0;
			addHotSpotLook(96, 32, 149, 174, &_r08LookSideboard_3);
		}
	}

	// Painting on the lectern, whose hollow tube hides the parchment
	if (!_flags[kFlagLookPaintings]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(31, 20, 239, 153, &_r08LookPainting);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(28, 21, 234, 184, &_r08LookPainting);
		_flags[kFlagLookPaintings] |= _r08LookPainting._shownCount;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(31, 20, 239, 153, &_r08LookPainting_2);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(28, 21, 234, 184, &_r08LookPainting_2);
	}

	if (!_flags[kFlagGetParchment]) {
		_msgPosY = 300;
		_msgPosX = 80;
		addHotSpotLook(70, 6, 246, 248, &_r08LookLectern);
		_flags[kFlagGetParchment] |= _r08LookLectern._shownCount;
		if (_flags[kFlagGetParchment]) {
			playSoundEffect(3);
			drawRoomSpriteAndShow(3);
			_inventory[0x32] = 1;
			waitForClick();
			drawRoomSprite(6);
			if (_flags[kFlagCleanMaevaPaintings])
				drawRoomSprite(4);
			showFrame();
			cleanEvents();
		}
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(106, 6, 246, 212, &_r08LookLectern_2);

	_msgPosY = 300;
	_msgPosX = 160;
	addHotSpotLook(136, 110, 0, 0, &_r08LookBookcase);
	if (_r08LookBookcase._shownCount) {
		playSoundEffect(5);
		drawRoomSpriteAndShow(8);
		waitForClick();
		drawRoomSpriteAndShow(9);
		cleanEvents();
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(164, 110, 0, 136, &_r08LookBookcase_3);
	_flags[kFlagLookUnnamedBook] |= _r08LookBookcase_3._shownCount;

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(37, 9, 296, 182, &_r08LookStatuette);
	_flags[kFlagExamineStatuette] |= _r08LookStatuette._shownCount;
	if (_flags[kFlagExamineStatuette]) {
		_msgPosY = 10;
		_msgPosX = 80;
		addHotSpotLook(28, 8, 220, 229, &_r08LookNotebook);
	}

	_msgPosY = 200;
	_msgPosX = 16;
	addHotSpotLook(310, 90, 215, 0, &_r08LookBookcase_2);
	if (_r08LookBookcase_2._shownCount) {
		playSoundEffect(5);
		drawRoomSpriteAndShow(10);
		waitForClick();
		drawRoomSpriteAndShow(11);
		cleanEvents();
	}

	_msgPosY = _msgPosX = 0;
	displayExit(200, 9, 310, 200, 0x4D, &_r08ExitHall); // Right arrow
	if (_r08ExitHall._shownCount) {
		_r08ExitHall._shownCount = 0;
		goRoom(2);
		return;
	}

	setBackgroundHotspot();
}

} // End of namespace Castlx
