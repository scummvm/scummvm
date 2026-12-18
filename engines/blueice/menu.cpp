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

#include "common/debug.h"
#include "common/stream.h"
#include "common/system.h"

#include "blueice/blueice.h"
#include "blueice/detection.h"

namespace BlueIce {

// Original panel_load: sprites\panel holds the 54 IMG sprites of the in-game menu, one after
// the other. 0..2: top buttons on, 3: empty bar piece (button off), 4..6: bottom buttons on,
// 7..18: save slot numbers, 19..50: room numbers, 51..52: load and save arrows.
void BlueIceEngine::panelLoad() {
	Common::SeekableReadStream *file = openEither("sprites\\panel");
	if (!file)
		error("Can't open file sprites\\panel");

	uint32 size = file->size();
	_panelData = new byte[size];
	file->read(_panelData, size);
	delete file;

	uint32 pos = 0;
	for (int i = 0; i < kPanelCount; i++) {
		if (pos + 6 > size)
			error("panelLoad: sprites\\panel is too short");
		_panel[i] = _panelData + pos;
		pos += 6 + READ_LE_INT16(_panelData + pos) * READ_LE_INT16(_panelData + pos + 2);
	}
}

// The menu is shown while the pointer is over the top bar (y <= 50, x 100..540) or the bottom
// of the screen (y >= 430)
bool BlueIceEngine::menuPointerInArea() const {
	if (_mouseY <= 50 && _mouseX >= 100 && _mouseX <= 540)
		return true;
	return _mouseY >= 430;
}

// Original WinMain, button left by the pointer: the empty bar piece is drawn over it.
// The bottom buttons only exist in the original's full screen mode, which is always the case here.
void BlueIceEngine::menuButtonOff(int16 button) {
	switch (button) {
	case 0:
		imgDraw(_panel[3], 160, 0, true);
		break;
	case 1:
		imgDraw(_panel[3], 280, 0, true);
		break;
	case 2:
		imgDraw(_panel[3], 385, 0, true);
		break;
	case 3:
		imgDraw(_panel[3], 50, 430, true);
		break;
	case 4:
		imgDraw(_panel[3], 220, 430, true);
		imgDraw(_panel[3], 320, 430, true);
		// TODO: travel, the room numbers are drawn again next time
		break;
	case 5:
		imgDraw(_panel[3], 490, 430, true);
		break;
	default:
		break;
	}
}

// Original WinMain, button under the pointer: highlighted
void BlueIceEngine::menuButtonOn(int16 button) {
	switch (button) {
	case 0:
		imgDraw(_panel[0], 160, 1, true);
		break;
	case 1:
		// No story page in rooms 30 and 31
		if (_room < 30)
			imgDraw(_panel[1], 280, 1, true);
		break;
	case 2:
		imgDraw(_panel[2], 430, 6, true);
		break;
	case 3:
		imgDraw(_panel[4], 80, 431, true);
		imgDraw(_panel[7 + _loadSlot], 50, 451, true);
		break;
	case 4:
		imgDraw(_panel[5], 288, 430, true);
		// TODO: travel, numbers of the previous, current and next rooms
		break;
	case 5:
		imgDraw(_panel[6], 520, 431, true);
		imgDraw(_panel[7 + _saveSlot], 490, 451, true);
		break;
	default:
		break;
	}
}

// Original WinMain, in-game menu loop: runs while the pointer stays over the menu area, with
// pointer 41. The room is not updated meanwhile.
void BlueIceEngine::menuRun() {
	// TODO: travel, current room of the menu and previous / next rooms of _menuRooms

	int16 heldPointer = _curPointer;
	_curPointer = kPointerMenu;
	ptrSelectCurrent();
	_menuHover = -1;

	do {
		// TODO: sound_service (music)
		handleEvents();

		int16 prevHover = _menuHover;
		_menuHover = -1;
		for (int i = 0; i < kMenuButtonCount; i++) {
			const ScreenRect &r = kMenuRects[i];
			if (_mouseX >= r.x0 && _mouseX <= r.x1 && _mouseY >= r.y0 && _mouseY <= r.y1) {
				_menuHover = i;
				break;
			}
		}
		if (prevHover != _menuHover) {
			menuButtonOff(prevHover);
			menuButtonOn(_menuHover);
		}

		// A click is the release of the left button
		if (!_waitingPress && (_mouseButtons & 1))
			_waitingPress = true;
		if (_waitingPress && !_mouseButtons) {
			_waitingPress = false;
			_clickPending = true;
		}

		if (_clickPending) {
			debugC(1, kDebugGeneral, "menuRun: button %d clicked", _menuHover);
			switch (_menuHover) {
			case 0:
				menuHint();
				break;
			case 1:
				menuStory();
				break;
			case 2:
				menuRules();
				break;
			default:
				// TODO: load, travel, save (bottom)
				break;
			}
			_clickPending = false;
		}

		// TODO: right button held over load, travel or save: the mouse moves left and right
		// change the slot or the room

		_system->updateScreen();
		_system->delayMillis(5);
	} while (menuPointerInArea() && !shouldQuit());

	_curPointer = heldPointer;
	ptrSelectCurrent();
}

// Original WinMain, room update: until its story page has been read, the story button of the room
// shows for 10 room updates out of 200 (not in room 27 before the key is found, nor in rooms 30
// and 31)
void BlueIceEngine::storyButtonBlink() {
	_storyBlink--;
	if (_storyBlink <= 0) {
		_storyBlink = 200;
		imgDraw(_panel[3], 280, 0, true);
	}

	if (_storyBlink < 10 && (_room != 27 || _flags[80]) && _room < 30 && !_storyRead[_room])
		imgDraw(_panel[1], 280, 1, true);
}

// Original WinMain, menu hint button: screens\cdNN.fi1 with the first #MISC entry
void BlueIceEngine::menuHint() {
	// TODO: menu_disableItem / menu_enableItem (in-game menu bar), sound_service (music)
	Common::String name = Common::String::format("screens\\cd%02d.fi1", _room);
	screenShowPictureText(kTextMisc, name.c_str(), 0, 4, 0, nullptr, 0, 0);
	waitForClick();
	roomDraw();
}

// Original WinMain, menu story button: the story page of the room (text\text00.fi1, its #STORY
// entry and drop letter). Not in rooms 30 and 31, nor in room 27 before the key is found.
void BlueIceEngine::menuStory() {
	if (_room >= 30 || (_room == 27 && !_flags[80]))
		return;

	// TODO: menu_disableItem / menu_enableItem (in-game menu bar), sound_service (music)
	// The original also builds the name "text\game00.txt" (room) but never uses it
	Common::String imgName = Common::String::format("text\\let%02d.img", _initLet[_room] & 0x1F);
	screenShowPictureText(kTextStory, "text\\text00.fi1", _room, 2, 20, imgName.c_str(), 108, 26);
	waitForClick();
	roomDraw();
	_storyRead[_room] = 1;
}

// Original WinMain, menu rules button: the #RULES entry of the room on text\scroll.fi1 (room 31
// shows the one of room 30). Once flag 239 is set, the quotes screen instead.
void BlueIceEngine::menuRules() {
	// TODO: menu_disableItem / menu_enableItem (in-game menu bar), sound_service (music)
	if (_flags[239]) {
		// TODO: show_quote, then room_load
		warning("menuRules: quotes screen not implemented");
		roomDraw();
		return;
	}

	screenShowRule("text\\scroll.fi1", _room < 31 ? _room : 30, 4, 0, 140);
	waitForClick();
	roomDraw();
}

} // End of namespace BlueIce
