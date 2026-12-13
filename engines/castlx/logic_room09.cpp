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

void CastlxEngine::initRoom09() {
	_flags[kCounterUnknown] = 0;
	drawRoomSprite(_flags[kFlagGetEnvelope] ? 7 : 6);
	if (_flags[kFlagPutPaintingsOnWall])
		drawRoomSprite(8);

	showFrame();
	initRoomCommon();
}

void CastlxEngine::hlMaevaRoom() {
	if (_int8Counter3 > 1 && !_flags[kFlagDescribeMaevaRoom] && !isMessageDisplayed()) {
		displayInfoMessage(&_r09InfoRoom, 100, 25);
		_flags[kFlagDescribeMaevaRoom]++;
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(30, 64, 114, 159, &_r09LookBed);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(37, 102, 181, 148, &_r09LookBed);

	// Under the bed: the painting
	if (!_flags[kFlagLookUnderBed]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(44, 40, 220, 233, &_r09LookUnderBed);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(34, 16, 220, 277, &_r09LookUnderBed);
		_flags[kFlagLookUnderBed] |= _r09LookUnderBed._shownCount;
		if (_flags[kFlagLookUnderBed])
			_inventory[0x11] = 1;
	}

	// Hanging the painting back on the wall makes Maeva appear
	bool hung = _flags[kFlagPutPaintingsOnWall] != 0;
	if (!hung) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(105, 52, 205, 19, &_r09LookWall);
		_msgPosY = 30;
		_msgPosX = 30;
		addHotSpotUseObjectOn(105, 52, 205, 19, &_r09UseOnWall, &_inventory[0x11]);
		_flags[kFlagPutPaintingsOnWall] |= _r09UseOnWall._shownCount;
		hung = _flags[kFlagPutPaintingsOnWall] != 0;
		if (hung) {
			_flags[kCounterUnknown]++;
			playSoundEffect(7);
			_inventory[0x11] = 0;
			drawRoomSpriteAndShow(8);
			waitForClick();
			playMissionSong();
			playSoundEffect(6);
			maevaPaintingAnimation();
			eraseAllMessages();
			displayInfoMessage(&_r09InfoMaeva, 80, 300);
			waitForClick();
			cleanEvents();
		}
	}

	if (hung) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(105, 52, 205, 19, &_r09LookPainting);
	}

	// Cushions: the right one hides the envelope
	if (!_flags[kFlagGetEnvelope]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(76, 20, 127, 223, &_r09LookCushion_2);
		_flags[kFlagGetEnvelope] |= _r09LookCushion_2._shownCount;
		if (_flags[kFlagGetEnvelope]) {
			_inventory[0x10] = 1;
			drawRoomSpriteAndShow(7);
		}
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(76, 20, 127, 223, &_r09LookCushion_3);
	}

	// Vase on the wardrobe, with the cloth inside
	if (!_flags[kFlagGetClothInVase]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(43, 13, 9, 34, &_r09LookVase);
		// Original bug fixed: the original reads the low byte of the message's expiry time instead of its shown
		// count, so the cloth wasn't given when that byte happened to be 0
		_flags[kFlagGetClothInVase] |= _r09LookVase._shownCount;
		if (_flags[kFlagGetClothInVase])
			_inventory[0x3A] = 1;
	} else {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(43, 13, 9, 34, &_r09LookVase_2);
	}

	if (!_flags[kCounterUnknown]) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(32, 8, 162, 100, &_r09LookVase_3);
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(25, 20, 154, 131, &_r09LookBedsideTable_2);
	}

	_msgPosY = _msgPosX = 0;
	addHotSpotLook(50, 14, 305, 100, &_r09LookVase_3);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(21, 93, 182, 127, &_r09LookEiderdown);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(155, 95, 43, 0, &_r09LookWindow);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(33, 25, 85, 150, &_r09LookWindow);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(27, 57, 41, 185, &_r09LookCushion);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(66, 104, 43, 210, &_r09LookSofa);
	_msgPosY = _msgPosX = 0;
	addHotSpotLook(184, 27, 0, 78, &_r09LookWardrobe);

	// Bedside table drawer: the jewellery
	bool taken = _flags[kFlagGetOrnament] != 0;
	if (!taken) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(54, 30, 291, 144, &_r09LookBedsideTable);
		_flags[kFlagGetOrnament] |= _r09LookBedsideTable._shownCount;
		taken = _flags[kFlagGetOrnament] != 0;
		if (taken)
			_inventory[0x29] = 1;
	}

	if (taken) {
		_msgPosY = _msgPosX = 0;
		addHotSpotLook(54, 30, 291, 144, &_r09LookBedsideTable_2);
	}

	_msgPosY = _msgPosX = 0;
	displayExit(4, 320, 0, 396, 0x50, &_r09ExitHall); // Down arrow
	if (_r09ExitHall._shownCount) {
		_r09ExitHall._shownCount = 0;
		goRoom(2);
		return;
	}

	setBackgroundHotspot();
}

/**
 * @brief Maeva appears in the painting: sprites 0 to 5, going back one step each time
 * (0 0 1 0 1 2 1 2 3 2 3 4 3 4 5 4 5), 21 ticks (145.65 Hz) apart
 */
void CastlxEngine::maevaPaintingAnimation() {
	int savedCounter = _int8Counter3;
	auto wait = [this](bool inclusive) {
		_int8Counter3 = 0;
		while (!shouldQuit() && (inclusive ? _int8Counter3 <= 21 : _int8Counter3 < 21))
			waitRetrace();
	};

	for (int frame = 0; frame < 6; ++frame) {
		wait(false);
		drawRoomSpriteAndShow(frame);
		if (frame > 0) {
			wait(true);
			drawRoomSpriteAndShow(frame - 1);
		}
		wait(true);
		drawRoomSpriteAndShow(frame);
	}

	_int8Counter3 = savedCounter;
}

} // End of namespace Castlx
