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
// 7..18: save slot numbers, 19..51: room numbers (51: none), 52..53: confirm and cancel of the
// load and save buttons.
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
		for (int i = 0; i < 3; i++)
			_menuTravelShown[i] = -1;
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
		// Numbers of the previous, current and next rooms, only drawn when they changed
		for (int i = 0; i < 3; i++) {
			int16 room = menuTravelRoom(_menuTravel[i]);
			if (_menuTravelShown[i] != room) {
				imgDraw(_panel[19 + room], 220 + i * 68, 441, true);
				_menuTravelShown[i] = room;
			}
		}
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
	// Travel: the room of the menu and the unlocked rooms (_menuRooms) before and after it
	_menuDragX = 0;
	_menuRoom = _room;
	if (_menuRoom == 29)
		_menuRoom = 10;
	if (_menuRoom == 30)
		_menuRoom = 14;
	if (_menuRoom == 31)
		_menuRoom = 27;
	_menuTravel[1] = _menuRoom;
	_menuTravel[0] = 32;
	for (int i = _menuRoom - 1; i >= 0; i--) {
		if (_menuRooms[i]) {
			_menuTravel[0] = i;
			break;
		}
	}
	_menuTravel[2] = 32;
	for (int i = _menuRoom + 1; i < 29; i++) {
		if (_menuRooms[i]) {
			_menuTravel[2] = i;
			break;
		}
	}

	// Not in the original: the thumbnail of a savegame shows the screen without the highlighted
	// buttons and the load/save icons
	_menuScreenCopy.copyFrom(_screen);

	_menuHeldPointer = _curPointer;
	_curPointer = kPointerMenu;
	ptrSelectCurrent();
	_menuHover = -1;

	do {
		// With the right button held, the pointer stays in place and the mouse moves are measured
		if (_mouseButtons & 2) {
			frameWait();
		} else {
			handleEvents();
			_ptrLockX = -1;
		}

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
			case 3:
				menuLoadButton();
				break;
			case 4:
				menuTravel();
				break;
			case 5:
				menuSaveButton();
				break;
			default:
				break;
			}
			_clickPending = false;
		}

		// Right button held over a bottom button: moving the mouse by more than 20 pixels left or
		// right changes the room (travel)
		if (_mouseButtons & 2) {
			switch (_menuHover) {
			case 4:
				_menuDragX += _mouseDX;
				if (_menuDragX < -20) {
					_menuDragX = 0;
					menuTravelPrev();
				}
				if (_menuDragX > 20) {
					_menuDragX = 0;
					menuTravelNext();
				}
				break;
			case 3:
				if (!_originalSaveLoad) {
					frameWait();
					break;
				}
				// Load slot: moving right shows the next one
				_menuHover = -1;
				frameWait();
				_menuDragX += _mouseDX;
				if (_menuDragX < -20) {
					_menuDragX = 0;
					_loadSlot--;
					if (_loadSlot < 0)
						_loadSlot = kPanelSlotCount - 1;
				}
				if (_menuDragX > 20) {
					_menuDragX = 0;
					_loadSlot++;
					if (_loadSlot >= kPanelSlotCount)
						_loadSlot = 0;
				}
				break;
			case 5:
				if (!_originalSaveLoad) {
					frameWait();
					break;
				}
				// Save slot: the original sums the moves the other way round, moving right also
				// shows the next one
				_menuHover = -1;
				frameWait();
				_menuDragX -= _mouseDX;
				if (_menuDragX < -20) {
					_menuDragX = 0;
					_saveSlot++;
					if (_saveSlot >= kPanelSlotCount)
						_saveSlot = 0;
				}
				if (_menuDragX > 20) {
					_menuDragX = 0;
					_saveSlot--;
					if (_saveSlot < 0)
						_saveSlot = kPanelSlotCount - 1;
				}
				break;
			default:
				// Like the original, the other buttons wait a second time
				frameWait();
				break;
			}
		}

		_system->updateScreen();
		_system->delayMillis(5);
	} while (menuPointerInArea() && !shouldQuit());

	_curPointer = _menuHeldPointer;
	_menuHeldPointer = -1;
	ptrSelectCurrent();
}

// Original WinMain, room update: until its story page has been read, the story button of the room
// shows for 10 room updates out of 200 (not in room 27 before kFlagRooms14And27Open is set, nor
// in rooms 30 and 31)
void BlueIceEngine::storyButtonBlink() {
	_storyBlink--;
	if (_storyBlink <= 0) {
		_storyBlink = 200;
		imgDraw(_panel[3], 280, 0, true);
	}

	if (_storyBlink < 10 && (_room != 27 || _flags[kFlagRooms14And27Open]) && _room < 30 && !_storyRead[_room])
		imgDraw(_panel[1], 280, 1, true);
}

// Original WinMain, menu hint button: screens\cdNN.fi1 with the first #MISC entry
void BlueIceEngine::menuHint() {
	// TODO: menu_disableItem / menu_enableItem (in-game menu bar)
	Common::String name = Common::String::format("screens\\cd%02d.fi1", _room);
	screenShowPictureText(kTextMisc, name.c_str(), 0, 4, 0, nullptr, 0, 0);
	waitForClick();
	roomDraw();
}

// Original WinMain, menu story button: the story page of the room (text\text00.fi1, its #STORY
// entry and drop letter). Not in rooms 30 and 31, nor in room 27 before kFlagRooms14And27Open is
// set.
void BlueIceEngine::menuStory() {
	if (_room >= 30 || (_room == 27 && !_flags[kFlagRooms14And27Open]))
		return;

	// TODO: menu_disableItem / menu_enableItem (in-game menu bar)
	// The original also builds the name "text\game00.txt" (room) but never uses it
	Common::String imgName = Common::String::format("text\\let%02d.img", _initLet[_room] & 0x1F);
	screenShowPictureText(kTextStory, "text\\text00.fi1", _room, 2, 20, imgName.c_str(), 108, 26);
	waitForClick();
	roomDraw();
	_storyRead[_room] = 1;
}

// Original WinMain, menu rules button: the #RULES entry of the room on text\scroll.fi1 (room 31
// shows the one of room 30). Once kFlagQuotes is set, the quotes screen instead.
void BlueIceEngine::menuRules() {
	// TODO: menu_disableItem / menu_enableItem (in-game menu bar)
	if (_flags[kFlagQuotes]) {
		showQuote();
		roomLoad();
		roomDraw();
		return;
	}

	screenShowRule("text\\scroll.fi1", _room < 31 ? _room : 30, 4, 0, 140);
	waitForClick();
	roomDraw();
}

// Original show_quote: text\quotes.fi1 with the quote sprites of the rooms whose spark is done.
// quoteNN (NN: room) lists them as (sprite, x, y) words, the sprite number being the room of the
// spark; text\quotes holds the 26 sprites. Shown until a click or the 'q' key.
void BlueIceEngine::showQuote() {
	static const int kQuoteSpriteCount = 26;

	Common::Array<int16> quotes;
	Common::String name = Common::String::format("quote%02d", _room);
	Common::SeekableReadStream *file = openEither(name.c_str());
	if (file) {
		while (file->pos() + 2 <= file->size())
			quotes.push_back(file->readSint16LE());
		delete file;
	}

	// Not in the original: text\ files are looked for in the language folder first
	file = openTextInLang("text\\quotes");
	if (!file)
		file = openEither("text\\quotes");
	if (!file)
		error("internal: can't open text\\quotes");
	uint32 size = file->size();
	byte *spriteData = new byte[size];
	file->read(spriteData, size);
	delete file;

	const byte *sprites[kQuoteSpriteCount];
	uint32 pos = 0;
	for (int i = 0; i < kQuoteSpriteCount; i++) {
		if (pos + 6 > size)
			error("showQuote: text\\quotes is too short");
		sprites[i] = spriteData + pos;
		pos += 6 + READ_LE_INT16(spriteData + pos) * READ_LE_INT16(spriteData + pos + 2);
	}

	fi1LoadScreen("text\\quotes.fi1", 240, 0, 0, false, false);
	flushMouseClicks();
	screenUpdateAll();
	screenSetPalette(_fi1Palette, 240);

	for (uint i = 0; i + 2 < quotes.size() && quotes[i] != -1; i += 3) {
		int16 sprite = quotes[i];
		if (sprite < 0 || sprite >= kQuoteSpriteCount || sprite >= kSparkRoomCount) {
			warning("showQuote: bad sprite %d in %s", sprite, name.c_str());
			continue;
		}
		if (_sparkDone[sprite])
			imgDraw(sprites[sprite], quotes[i + 1], quotes[i + 2], true);
	}
	screenUpdateAll();

	_lastChar = 0;
	while (!shouldQuit() && _lastChar != 'q' && !_mouseButtons) {
		handleEvents();
		_system->updateScreen();
		_system->delayMillis(5);
	}
	flushMouseClicks();

	delete[] spriteData;
}

// Original WinMain, travel: rooms 10, 14 and 27 are shown and entered as their other states
// (29, 30 and 31) until kFlagRoom10Open, respectively kFlagRooms14And27Open (the same flag for
// both rooms), is set. 32 (none) stays 32.
int16 BlueIceEngine::menuTravelRoom(int16 room) const {
	if (room == 10 && !_flags[kFlagRoom10Open])
		return 29;
	if (room == 14 && !_flags[kFlagRooms14And27Open])
		return 30;
	if (room == 27 && !_flags[kFlagRooms14And27Open])
		return 31;
	return room;
}

// Original WinMain, travel to the left: the previous room becomes the current one
void BlueIceEngine::menuTravelPrev() {
	if (_menuTravel[0] == 32)
		return;

	_menuHover = -1; // the button is drawn again
	_menuTravel[2] = _menuTravel[1];
	_menuTravel[1] = _menuTravel[0];
	_menuTravel[0] = 32;
	for (int i = _menuTravel[1] - 1; i >= 0; i--) {
		if (_menuRooms[i]) {
			_menuTravel[0] = i;
			break;
		}
	}
}

// Original WinMain, travel to the right: the next room becomes the current one
void BlueIceEngine::menuTravelNext() {
	if (_menuTravel[2] == 32)
		return;

	_menuHover = -1; // the button is drawn again
	_menuTravel[0] = _menuTravel[1];
	_menuTravel[1] = _menuTravel[2];
	_menuTravel[2] = 32;
	for (int i = _menuTravel[1] + 1; i < 29; i++) {
		if (_menuRooms[i]) {
			_menuTravel[2] = i;
			break;
		}
	}
}

// Original WinMain, menu travel button click: goes to the room shown, its voice is played on the
// first visit. Unlike HA_GOTO_ROOM, the menu rooms are not changed.
void BlueIceEngine::menuTravel() {
	if (_menuTravel[1] == _room)
		return;

	_menuHover = -1;
	_room = menuTravelRoom(_menuTravel[1]);
	roomLoad();
	roomDraw();

	if (!_roomVisited[_room] && _room < 31)
		playVoice();
	_roomVisited[_room] = 1;
}

// Original WinMain, load button. Not in the original: unless the original screens are chosen in
// the game options, the ScummVM load dialog is used instead.
void BlueIceEngine::menuLoadButton() {
	if (_originalSaveLoad) {
		if (menuConfirm(0)) {
			menuLoad();
			_menuHeldPointer = _curPointer;
		}
	} else {
		_saveLoadAllowed = true;
		loadGameDialog();
		_saveLoadAllowed = false;
		if (_loadPending) {
			savegameRoomRefresh();
			_menuHeldPointer = _curPointer;
		}
	}

	_curPointer = kPointerMenu;
	ptrSelectCurrent();
	_menuHover = -1;
}

// Original WinMain, save button. Not in the original: unless the original screens are chosen in
// the game options, the ScummVM save dialog is used instead, with a description typed by the user.
void BlueIceEngine::menuSaveButton() {
	if (_originalSaveLoad) {
		if (menuConfirm(440))
			writeSavegame(_saveSlot, Common::String(), _menuHeldPointer, &_menuScreenCopy);
	} else {
		_saveLoadAllowed = true;
		saveGameDialog();
		_saveLoadAllowed = false;
		_menuHover = -1;
	}
}

// Original WinMain, load and save buttons: the confirm and cancel icons are shown next to the
// button (xOffset 0: load, 440: save), the pointer stays in the bottom bar until one of them is
// pressed. Returns true for confirm.
bool BlueIceEngine::menuConfirm(int16 xOffset) {
	imgDraw(_panel[52], 54 + xOffset, 443, true);
	imgDraw(_panel[53], 134 + xOffset, 443, true);

	int16 choice = 0;
	while (!shouldQuit()) {
		handleEvents();
		if (_mouseY < 430) {
			_mouseY = 430;
			_system->warpMouse(_mouseX, _mouseY);
		}
		_system->updateScreen();
		_system->delayMillis(5);

		choice = 0;
		if (_mouseX > 34 + xOffset && _mouseX < 79 + xOffset && _mouseY > 423 && _mouseY < 463)
			choice = 1;
		if (_mouseX > 114 + xOffset && _mouseX < 159 + xOffset && _mouseY > 423 && _mouseY < 463)
			choice = 2;

		// The right button is ignored, a left press outside of the icons too
		_mouseButtons &= ~2;
		if (_mouseButtons && choice)
			break;
	}

	// The button is drawn again by the menu loop, once the left button is released
	_menuHover = -1;
	_clickPending = false;
	while ((_mouseButtons & 1) && !shouldQuit()) {
		handleEvents();
		_system->updateScreen();
		_system->delayMillis(5);
	}
	imgDraw(_panel[3], 50 + xOffset, 430, true);

	return choice == 1;
}

// Original WinMain, load confirmed: SAVEnn.ICE of the load slot, then the room. Not in the original:
// a slot never saved in ScummVM is read from the game folder, where the original game finds it
// (all the slots of the game folder are a new game).
void BlueIceEngine::menuLoad() {
	int16 pointer = _curPointer;
	if (!readSavegame(_loadSlot, pointer, true))
		return;

	_curPointer = pointer;
	roomLoad();
	roomDraw();
}

// Original frame_wait: waits 6 timer ticks, then measures the horizontal mouse move and puts the
// pointer back where it was when the wait started
void BlueIceEngine::frameWait() {
	if (_ptrLockX == -1) {
		_ptrLockX = _mouseX;
		_ptrLockY = _mouseY;
	}

	_timerTicks = 0;
	while (_timerTicks < 6 && !shouldQuit()) {
		handleEvents();
		_system->updateScreen();
		_system->delayMillis(5);
	}

	_mouseDX = _mouseX - _ptrLockX;
	_system->warpMouse(_ptrLockX, _ptrLockY);
	_mouseX = _ptrLockX;
	_mouseY = _ptrLockY;
}

} // End of namespace BlueIce
