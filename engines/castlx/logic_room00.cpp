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

void CastlxEngine::initRoom00() {
	debug("initRoom00");
	if (_ageChecked) {
		cleanEvents();
		eraseAllMessages();
		return;
	}

	_ageChecked = true;
	cleanEvents();
	++_displayMessageRect;

	displayInfoMessage(&_r00InfoAgeQuestion, 92, 250);
	_displayMessageRect = 0;

	// Improvement: the "(O) Oui" and "(N) Non" answers can be clicked, for platforms without a keyboard.
	// They are on the 6th text line of the box (10 pixels per line), Oui in its left half, Non in the right one
	Common::Rect yesArea, noArea;
	for (int i = 0; i < 5; ++i) {
		const DisplayStringQueue &entry = _displayStringList[i];
		if (!entry._id || entry._headerPtr != &_r00InfoAgeQuestion)
			continue;

		int16 top = entry._rectY + 47;
		int16 middle = entry._rectX + entry._rectWidth / 2;
		yesArea = Common::Rect(entry._rectX, top, middle, top + 16);
		noArea = Common::Rect(middle, top, entry._rectX + entry._rectWidth, top + 16);
	}

	// Keycodes: 0x18 = O, 0x15 = Y (addition), 0x31 = N
	for (;;) {
		waitRetrace();
		if (shouldQuit())
			return;
		bool clickYes = (_mouseButtonStatus & 1) && yesArea.contains(_mousePosX, _mousePosY);
		bool clickNo = (_mouseButtonStatus & 1) && noArea.contains(_mousePosX, _mousePosY);
		if (_keyPressed[0x18] || _keyPressed[0x15] || clickYes) {
			cleanEvents();
			eraseAllMessages();
			return;
		}
		if (_keyPressed[0x31] || clickNo)
			break;
	}

	displayInfoMessage(&_r00InfoTooYoung, 68, 200);
	cleanEvents();

	int endTime = _int8Counter3 + 750;
	_keycode = 0;
	while (!_keycode && _int8Counter3 <= endTime && !shouldQuit())
		waitRetrace();

	eraseAllMessages();
	stopMusic();
	fadeToBlack();

	quitGame();
}

void CastlxEngine::hlInit() {
	int room = _defineArray[0]._value;
	debugC(5, kDebugScript, "hlInit %2d", room);

	switch (room) {
	case 0:
		initRoom00();
		return;
	case 100:
		startMusic(0);
		return;
	case 101:
		stopMusic();
		return;
	default:
		break;
	}

	_roomFileNumber = room;
	loadBackgroundAndSprites();
	
	switch (room) {
	case 1:
		initRoom01();
		break;
	case 2:
		initRoom02();
		break;
	case 3:
		initRoom03();
		break;
	case 4:
		initRoom04();
		break;
	case 5:
		initRoom05();
		break;
	case 6:
		initRoom06();
		break;
	case 7:
		initRoom07();
		break;
	case 8:
		initRoom08();
		break;
	case 9:
		initRoom09();
		break;
	case 10:
		initRoom10();
		break;
	case 11:
		initRoom11();
		break;
	case 12:
		initRoom12();
		break;
	case 13:
		initRoom13();
		break;
	default:
		error("Unexpected room %d", room);
	}
}

} // End of namespace Castlx
