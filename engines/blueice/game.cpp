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
#include "common/events.h"
#include "common/system.h"
#include "common/translation.h"

#include "graphics/cursorman.h"

#include "gui/message.h"

#include "video/flic_decoder.h"

#include "blueice/blueice.h"
#include "blueice/detection.h"

namespace BlueIce {

// Original SetTimer interval: calibrated at startup between 55 and 155 ms, the fastest
// machines get 55 ms. Each WM_TIMER adds 10 to the tick counter.
static const uint32 kTimerInterval = 55;
static const int16 kTickStep = 10;

// Last room number HA_GOTO_ROOM accepts
static const int16 kLastRoom = 31;

// Position of each marker on the map picture of HA_PICTURE_MARKS
static const int16 kMarkerX[kMarkerCount] = { 317, 70, 165, 32, 377, 120 };
static const int16 kMarkerY[kMarkerCount] = { 11, 3, 107, 183, 194, 274 };

// Original WM_TIMER handler
void BlueIceEngine::updateTimerTicks() {
	uint32 now = _system->getMillis();
	// Not in the original: after a long pause (GMM, debugger), count a single timer
	if (now - _lastTimerMillis > 10 * kTimerInterval)
		_lastTimerMillis = now - kTimerInterval;
	while (now - _lastTimerMillis >= kTimerInterval) {
		_lastTimerMillis += kTimerInterval;
		_timerTicks += kTickStep;
	}
}

// Original waitTicks: waits until the tick counter reaches n * 6
void BlueIceEngine::waitTicks(int16 n) {
	_timerTicks = 0;
	while (_timerTicks < n * 6 && !shouldQuit()) {
		handleEvents();
		_system->updateScreen();
		_system->delayMillis(5);
	}
}

// Original waitTimerTick: waits for the next WM_TIMER
void BlueIceEngine::waitTimerTick() {
	_timerTicks = 0;
	while (_timerTicks == 0 && !shouldQuit()) {
		handleEvents();
		_system->updateScreen();
		_system->delayMillis(5);
	}
}

// Original WinMain main loop
void BlueIceEngine::mainLoop() {
	_lastTimerMillis = _system->getMillis();

	while (!shouldQuit()) {
		// Not in the original: ScummVM can save or load while the main loop waits for input
		_saveLoadAllowed = !_waitingPress;
		_mainLoopPolling = true;
		handleEvents();
		_mainLoopPolling = false;
		_saveLoadAllowed = false;
		if (_loadPending)
			savegameRoomRefresh();

		// Not in the original: debug console requests
		if (_debugPointer != -1) {
			_curPointer = _debugPointer;
			if (_curPointer < kInventoryCount)
				_inventory[_curPointer] = 1;
			_debugPointer = -1;
			ptrSelectCurrent();
		}
		if (_debugRoom != -1) {
			_room = _debugRoom;
			_debugRoom = -1;
			roomLoad();
			roomDraw();
			// Like the original debug room key, the voice is played again
			playVoice();
		}

		if (_mouseButtons & 2) {
			// The original keeps the pointer between 50 and 590
			_mouseX = CLIP<int16>(_mouseX, 50, 590);
			_system->warpMouse(_mouseX, _mouseY);
			inventorySelect();
			ptrSelectCurrent();
		}

		// The soot and the snow move at each pass of the main loop, not in the room update
		if (_room == 20)
			sootUpdate();
		if (_room == 21 && _snowStarted)
			snowUpdate();
		paletteCycle();

		// The room update runs every kRoomFrameDelay[room] / 2 ticks
		if (kRoomFrameDelay[_room] / 2 <= _timerTicks)
			roomUpdate();

		// The sparks are drawn, shown, then erased from the screen buffer at once: the window keeps
		// them until that area is shown again.
		// Not in the original: the rectangles shown here reach the window together, with the
		// screen update at the end of the pass, instead of one screen update each.
		_batchScreenUpdates = true;
		for (int n = 0; n < sparkRoomCount(); n++)
			sparkDraw(n);
		for (int n = 0; n < sparkRoomCount(); n++)
			sparkShow(n);
		roomAnimsShow();
		if (_screenDirty) {
			screenUpdateAll();
			_screenDirty = false;
		} else if (_roomFlicDirty && _roomFlic) {
			screenUpdateRect(kRoomFlicX[_room], kRoomFlicY[_room], _roomFlic->getWidth(), _roomFlic->getHeight());
		}
		_roomFlicDirty = false;
		for (int n = sparkRoomCount() - 1; n >= 0; n--)
			sparkErase(n);
		_batchScreenUpdates = false;

		// Escape asks whether to quit. The original's 't' key, which switches between window and
		// full screen, is left to ScummVM.
		// Like the original, only the keys pressed while the main loop polls count: a key that
		// skipped the intro or closed another screen is not seen here.
		if (_mainLoopChar) {
			uint16 c = _mainLoopChar;
			_mainLoopChar = 0;
			if (c == Common::ASCII_ESCAPE)
				confirmQuit();
		}

		// The press is recorded when the left button goes down
		if (!_waitingPress && (_mouseButtons & 1)) {
			_pressX = _mouseX;
			_pressY = _mouseY;
			_releaseX = _releaseY = 0;
			_waitingPress = true;
			_clickPending = false;
			if (_curPointer == kPointerGrab)
				grabStart();
		}

		// The release is recorded when it goes up, then the click handler runs
		if (_waitingPress && !(_mouseButtons & 1)) {
			_releaseX = _mouseX;
			_releaseY = _mouseY;
			_waitingPress = false;
			_clickPending = true;
			if (_curPointer == kPointerGrabbing) {
				_curPointer = kPointerGrab;
				ptrSelectCurrent();
			}
		}

		// Pointer over the top bar or the bottom of the screen with no button down: in-game menu.
		// The original's demo mode is not ported: nothing in the game turns it on. It would block
		// the menu and the clicks, and show rooms 0, 1, 2, 5 and 6 in turn with their voice.
		if (!_waitingPress && !_mouseButtons && menuPointerInArea())
			menuRun();

		if (_clickPending) {
			if (_curPointer == kPointerSickle && _flags[kFlagQuotes])
				sparkSetLoop();
			clickHandle();
		}
		// The original then gives the held pointer back from a hint when a variable equals 99,
		// but that variable is never written, so that code never runs.

		_system->updateScreen();
		_system->delayMillis(10);
	}

	paletteFade(0x10000, 0, 25, _fi1Palette);
	_screen.fillRect(Common::Rect(kScreenWidth, kScreenHeight), 0);
	screenUpdateAll();
	musicFadeOut();
	soundStopAll();
}

// Original dialog_confirmQuit: the original shows a Windows dialog from its resources
void BlueIceEngine::confirmQuit() {
	GUI::MessageDialog dialog(_("Do you really want to quit?"), _("Yes"), _("No"));
	if (dialog.runModal() == GUI::kMessageOK)
		quitGame();
}

// Original WinMain, room update block
void BlueIceEngine::roomUpdate() {
	if (_room == 8)
		bubblesUpdate();

	// The room flic plays while the entry of the room is set
	if (_save20B[_room]) {
		roomFlicStep();
		_roomFlicDirty = true;
	}

	// Room timers: they count down while no drag is in progress
	for (int i = 0; i < 2; i++) {
		if (_timerDelay[i] == -1 || _curPointer == kPointerGrabbing)
			continue;
		if (_timerDelay[i]-- != 0)
			continue;

		if (_timerVar[i] == kNone) {
			// Flag timer: 'from' is replaced by 'to'
			if (_timerFrom[i] != 0 && _flags[_timerFrom[i]] == 1) {
				_flags[_timerFrom[i]] = 0;
				_flags[_timerTo[i]] = 1;
				_timerFrom[i] = -1;
				if (_timerTo[i] == kFlagRoom11Done) {
					_vars[kVarCombos]++;
					sfxPlay(14, 64, 100);
					_sfxPanMotion = kPanNone;
					_sfxPanSpeed = 0;
				}
				flagsApplyCombos();
			}
		} else if (_vars[_timerVar[i]] == _timerFrom[i]) {
			// Variable timer: the variable goes from 'from' to 'to'
			_vars[_timerVar[i]] = (byte)_timerTo[i];
			_timerFrom[i] = -1;
			if (_timerVar[i] == kVarRoom10Seq && _timerTo[i] == 2) {
				sfxPlay(9, 127, 100);
				_sfxPanMotion = kPanNone;
				_sfxPanSpeed = 0;
			}
		}
		roomStateSelect();
		roomAnimsSelect();
	}

	if (_room == 28)
		videoUpdate();
	storyButtonBlink();
	ambientUpdate();
	ptrAnimUpdate();

	_timerTicks = 0;

	roomAnimsUpdate();

	// The spark only moves once the quotes screen is available
	if (_flags[kFlagQuotes]) {
		for (int n = 0; n < sparkRoomCount(); n++)
			sparkStepForward(n);
	}
}

// Hotspot conditions: required flag set, done flag clear (unless repeatable), variable value
bool BlueIceEngine::hotspotConditionsHold(const Hotspot &hs) const {
	if (hs.reqFlag != kNone && _flags[hs.reqFlag] != 1)
		return false;
	if (hs.doneFlag != kNone && _flags[hs.doneFlag] != 0 && !hs.repeatable)
		return false;
	if (hs.reqVar != kNone && _vars[hs.reqVar] != hs.reqVarVal)
		return false;
	return true;
}

// Original WinMain, press with the grab pointer: if a draggable hotspot is under the press,
// a frame is shown briefly and the pointer becomes the 'grabbing' one until the release.
void BlueIceEngine::grabStart() {
	for (int i = 0; i < kHotspotCount; i++) {
		const Hotspot &hs = kHotspots[i];
		if (hs.room != _room || hs.pointer != _curPointer || hs.dragX0 == -1)
			continue;
		if (_pressX < hs.x0 || _pressX > hs.x1 || _pressY < hs.y0 || _pressY > hs.y1)
			continue;
		if (!hotspotConditionsHold(hs))
			continue;

		ptrShowFrame(kPointerGrabFlash);
		_system->updateScreen();
		waitTicks(2);
		_curPointer = kPointerGrabbing;
		ptrSelectCurrent();
		break;
	}
}

// Original WinMain click handler: the first hotspot of the room under the press
// (and under the release: main rect, or drag rect for draggable ones) that accepts the held
// pointer runs its action. A refused click flashes the UI colours red.
void BlueIceEngine::clickHandle() {
	_clickPending = false;

	// 0 = nothing, 1 = refused (red flash), 2 = already done (no flash)
	int refused = 0;

	for (int i = 0; i < kHotspotCount; i++) {
		const Hotspot &hs = kHotspots[i];
		if (hs.room != _room)
			continue;
		if (_pressX < hs.x0 || _pressX > hs.x1 || _pressY < hs.y0 || _pressY > hs.y1)
			continue;

		bool released = false;
		if (hs.dragX0 == -1)
			released = (_releaseX >= hs.x0 && _releaseX <= hs.x1 && _releaseY >= hs.y0 && _releaseY <= hs.y1);
		if (!released)
			released = (_releaseX >= hs.dragX0 && _releaseX <= hs.dragX1 && _releaseY >= hs.dragY0 && _releaseY <= hs.dragY1);
		if (!released)
			continue;

		if (hs.pointer != _curPointer && hs.pointer != 255)
			continue;


		if (hs.doneFlag != kNone && _flags[hs.doneFlag] && !hs.repeatable)
			refused = 2;

		if (!hotspotConditionsHold(hs)) {
			if (refused == 0 && hs.action != kActionUseMarkRoom && hs.pointer != kPointerInfo)
				refused = 1;
			continue;
		}

		debugC(1, kDebugGeneral, "clickHandle: hotspot %d, action %d", i, hs.action);
		switch (hs.action) {
		case kActionGotoRoom:
			actionGotoRoom(hs);
			break;
		case kActionUse:
			actionUse(hs, false);
			break;
		case kActionDefaultSfx:
			sfxPlay(0, 0, 50);
			_sfxPanMotion = kPanPingPongRight;
			_sfxPanSpeed = 8;
			break;
		case kActionUseMarkRoom:
			actionUse(hs, true);
			break;
		case kActionThought:
			actionThought(hs);
			break;
		case kActionShowPicture:
			actionShowPicture(hs);
			break;
		case kActionPointerInfo:
			actionPointerInfo(hs);
			break;
		case kActionTvSwap:
			actionTvSwap(hs);
			break;
		case kActionCodePuzzle:
			codeEnter(hs.giveItem);
			roomLoad();
			roomDraw();
			break;
		case kActionBook:
			actionBook(hs);
			break;
		case kActionPictureMarks:
			actionPictureMarks(hs);
			break;
		case kActionPictureGive:
			actionPictureGive(hs);
			break;
		default:
			// HA_ROOM_TEXT is not ported: no hotspot uses it
			warning("clickHandle: hotspot %d, action %d not implemented", i, hs.action);
			break;
		}

		// The first hotspot that runs its action ends the scan
		refused = 0;
		break;
	}

	if (refused == 1)
		failFlash();
}

// Original WinMain: red UI colours for 5 ticks
void BlueIceEngine::failFlash() {
	paletteSetRedTint();
	screenSetPalette(_fi1Palette, 256);
	_system->updateScreen();
	waitTicks(5);
	paletteSetBlueTint();
	screenSetPalette(_fi1Palette, 256);
}

// Original HA_GOTO_ROOM: room giveItem; the held item is used up
void BlueIceEngine::actionGotoRoom(const Hotspot &hs) {
	_room = hs.giveItem;
	if (_room > kLastRoom)
		_room = 0;

	if (hs.doneFlag != kNone)
		_flags[hs.doneFlag] = 1;
	if (hs.clearFlag != kNone)
		_flags[hs.clearFlag] = 0;
	if (hs.setVar != kNone)
		_vars[hs.setVar] = hs.setVarVal;

	// The cursor follows in roomLoad, which puts the held pointer back
	if (_curPointer != kPointerTravel) {
		_inventory[_curPointer] = 0;
		_curPointer = kPointerTravel;
	}

	// The original plays the whole room flic here when the target is room 21 (flic_playMemLoop),
	// but flic_openMem starts reading at the FLC header instead of a frame (reserved header
	// field 0x58 = 0) and the call fails at once: nothing is shown, "READFLIC had troubles 2" is
	// logged. Even if it worked, the flic would be the one of the room being left, as room 21 is
	// not loaded yet. So nothing is played here.

	roomLoad();
	roomDraw();

	if (!_roomVisited[_room]) {
		// Room 31 (a later state of room 27) has no voice of its own, it plays the one of room 30
		if (_room == 31) {
			_room = 30;
			playVoice();
			_room = 31;
		} else {
			playVoice();
		}
	}
	// The original also tests hs.sfx when the room was visited, and does nothing with it

	_roomVisited[_room] = 1;
	_menuRooms[_room] = 1;
	// Rooms 29, 30 and 31 are later states of rooms 10, 14 and 27 (see room_enter),
	// the menu lists them under the first ones
	if (_room == 29)
		_menuRooms[10] = 1;
	if (_room == 30)
		_menuRooms[14] = 1;
	if (_room == 31)
		_menuRooms[27] = 1;

}

// Original HA_USE and HA_USE_MARK_ROOM, which only differ by
// the lines marked below
void BlueIceEngine::actionUse(const Hotspot &hs, bool markRoom) {
	if (markRoom) {
		_roomDone8[_room] = 1;
		sparkUpdateState();
	} else if (hs.giveItem != kNone && _inventory[hs.giveItem] && _curPointer == kPointerGrab) {
		// HA_USE only: the item was already taken, only the wind can be grabbed again
		if (hs.giveItem == kPointerWind) {
			_curPointer = hs.giveItem;
			ptrSelectCurrent();
		}
		return;
	}

	if (hs.doneFlag != kNone)
		_flags[hs.doneFlag] = 1;

	if (hs.clearFlag != kNone) {
		_flags[hs.clearFlag] = 0;
		// A running flag timer waiting for that flag gets flag 0 instead (not -1)
		if (hs.clearFlag == _timerFrom[0])
			_timerFrom[0] = 0;
		if (hs.clearFlag == _timerFrom[1])
			_timerFrom[1] = 0;
	}

	if (hs.setVar != kNone) {
		if (!markRoom && hs.setVar == 0xFE) {
			// HA_USE only: shows a marker on the map
			_mapMarkers[_curMarkerSlot] = 1;
		} else {
			_vars[hs.setVar] = hs.setVarVal;
			if (!markRoom && hs.setVar == 2 && hs.setVarVal == 4) {
				// HA_USE only: the original clears a byte that is never read
			}
		}
	}

	if (hs.sfx) {
		sfxPlay(hs.sfx - 1, hs.sfxPan, 100);
		_sfxPanMotion = hs.panMotion;
		_sfxPanSpeed = hs.panSpeed;
	}

	actionTakeItem(hs.takeItem);

	if (hs.giveItem != kNone) {
		_curPointer = hs.giveItem;
		_inventory[_curPointer] = 1;
		ptrSelectCurrent();
		// HA_USE only: the scrap of paper selects the marker of the room
		if (!markRoom && _curPointer == kPointerScrap) {
			for (int i = 0; i < kMarkerCount; i++) {
				if (kMarkerRoom[i] == _room)
					_curMarkerSlot = i;
			}
		}
	}

	flagsApplyCombos();
	if (hs.setVar == kNone)
		roomStateOnFlag(hs.doneFlag);
	else
		roomStateSelect();
	roomAnimsSelect();
}

// takeItem below 100 removes that item from the inventory. From 100, the held item is used
// up, with pointer animation takeItem - 100 (2 timer ticks per frame). The last frame stays
// until ptr_selectCurrent is called.
void BlueIceEngine::actionTakeItem(int16 takeItem) {
	if (takeItem == kNone)
		return;

	if (takeItem < 100) {
		_inventory[takeItem] = 0;
		return;
	}

	_inventory[_curPointer] = 0;
	const int16 *anim = kPointerAnims[takeItem - 100];
	int frame = 0;
	do {
		ptrShowFrame(anim[frame]);
		_system->updateScreen();
		waitTimerTick();
		waitTimerTick();
		frame++;
	} while (frame < 10 && anim[frame] != 0);
}

// Start of the display actions: the pointer given (if any) goes into the inventory and is held,
// doneFlag is set, clearFlag is reset and stops a timer waiting on it
void BlueIceEngine::actionGiveAndFlags(const Hotspot &hs) {
	if (hs.giveItem != kNone) {
		_curPointer = hs.giveItem;
		_inventory[_curPointer] = 1;
		ptrSelectCurrent();
	}

	if (hs.doneFlag != kNone)
		_flags[hs.doneFlag] = 1;

	if (hs.clearFlag != kNone) {
		_flags[hs.clearFlag] = 0;
		if (hs.clearFlag == _timerFrom[0])
			_timerFrom[0] = 0;
		if (hs.clearFlag == _timerFrom[1])
			_timerFrom[1] = 0;
	}
}

// Original HA_SHOW_PICTURE: picture setVarVal with #MISC entry setVar and its extra texts, an
// optional sound effect, until a click, then the room is drawn again
void BlueIceEngine::actionShowPicture(const Hotspot &hs) {

	actionGiveAndFlags(hs);

	if (hs.setVarVal >= kPictureCount) {
		warning("actionShowPicture: invalid picture %d", hs.setVarVal);
		return;
	}
	screenShowPictureText(kTextMisc, kPictureNames[hs.setVarVal], hs.setVar, 4, 0, nullptr, 0, 0);
	textPrintEntry(hs.setVar);

	if (hs.sfx) {
		sfxPlay(hs.sfx - 1, hs.sfxPan, 100);
		_sfxPanMotion = hs.panMotion;
		_sfxPanSpeed = hs.panSpeed;
	}

	waitForClick();
	roomDraw();

}

// Original HA_PICTURE_GIVE: like HA_SHOW_PICTURE, but an item is taken first (with its pointer
// animation when the held item is used up), and the scrap of paper given selects the marker of
// the room
void BlueIceEngine::actionPictureGive(const Hotspot &hs) {

	actionTakeItem(hs.takeItem);

	if (hs.giveItem != kNone) {
		_curPointer = hs.giveItem;
		_inventory[_curPointer] = 1;
		ptrSelectCurrent();
		if (_curPointer == kPointerScrap) {
			for (int i = 0; i < kMarkerCount; i++) {
				if (kMarkerRoom[i] == _room)
					_curMarkerSlot = i;
			}
		}
	}

	if (hs.doneFlag != kNone)
		_flags[hs.doneFlag] = 1;

	if (hs.clearFlag != kNone) {
		_flags[hs.clearFlag] = 0;
		if (hs.clearFlag == _timerFrom[0])
			_timerFrom[0] = 0;
		if (hs.clearFlag == _timerFrom[1])
			_timerFrom[1] = 0;
	}

	if (hs.setVarVal >= kPictureCount) {
		warning("actionPictureGive: invalid picture %d", hs.setVarVal);
		return;
	}
	// The original calls screen_showPictureText2, which only differs by an unused argument
	screenShowPictureText(kTextMisc, kPictureNames[hs.setVarVal], hs.setVar, 4, 0, nullptr, 0, 0);
	textPrintEntry(hs.setVar);

	if (hs.sfx) {
		sfxPlay(hs.sfx - 1, hs.sfxPan, 100);
		_sfxPanMotion = hs.panMotion;
		_sfxPanSpeed = hs.panSpeed;
	}

	waitForClick();
	roomDraw();

}

// Original HA_PICTURE_MARKS: picture setVarVal with #MISC entry setVar, and the markers found
// so far drawn on it, until a click, then the room is drawn again. The marker sprites are
// sprites 1 to 6 of the current room's bank: its only hotspot is in room 21.
// Unlike the other display actions, no item, flag or extra room text.
void BlueIceEngine::actionPictureMarks(const Hotspot &hs) {

	if (hs.setVarVal >= kPictureCount) {
		warning("actionPictureMarks: invalid picture %d", hs.setVarVal);
		return;
	}
	screenShowPictureText(kTextMisc, kPictureNames[hs.setVarVal], hs.setVar, 4, 0, nullptr, 0, 0);

	if (hs.sfx) {
		sfxPlay(hs.sfx - 1, hs.sfxPan, 100);
		_sfxPanMotion = hs.panMotion;
		_sfxPanSpeed = hs.panSpeed;
	}

	for (int i = 0; i < kMarkerCount; i++) {
		if (!_mapMarkers[i])
			continue;
		if ((uint)(i + 1) >= _roomSprites.size()) {
			warning("actionPictureMarks: no sprite for marker %d", i);
			continue;
		}
		imgDraw(_roomSprites[i + 1], kMarkerX[i], kMarkerY[i], true);
	}

	waitForClick();
	roomDraw();

}

// Original HA_TV_SWAP: screen setVarVal of the room 28 wall. A screen already on swaps its
// picture with the last selected screen, and the wall is drawn again. Otherwise the screen is
// switched on (it is drawn by the next room_draw). Either way it becomes the selected screen.
void BlueIceEngine::actionTvSwap(const Hotspot &hs) {
	int slot = hs.setVarVal;
	if (slot < 1 || slot > kTvSlotCount) {
		warning("actionTvSwap: invalid screen %d", slot);
		return;
	}

	if (_tvSlotOn[slot]) {
		int last = _vars[kVarTvSlot];
		if (last > kTvSlotCount)
			last = 0;
		int16 picture = _tvPicture[slot];
		_tvPicture[slot] = _tvPicture[last];
		_tvPicture[last] = picture;
		tvDraw();
	} else {
		_tvSlotOn[slot] = 1;
	}
	_vars[kVarTvSlot] = slot;
	roomStateSelect();

	actionBookSfx(hs);
}

// First #BOOKS entry of the pages of books 0 to 3 (the books with pages)
static const int16 kBookFirstPage[4] = { 0, 5, 14, 19 };

// Original HA_BOOK: book setVar. Its cover bkNN_00.fi1 is shown (with #MISC entry 0) until a
// click. Books 0 to 3 then show the page opened so far: _vars[clearFlag] (0: none yet), when
// the item setVarVal (if any) is in the inventory, as #BOOKS entry over bkNN_01.fi1, until a
// click. Then the room is drawn again.
void BlueIceEngine::actionBook(const Hotspot &hs) {

	int16 page = 0;
	if (hs.clearFlag != kNone && hs.setVar < ARRAYSIZE(kBookFirstPage))
		page = _vars[hs.clearFlag] + kBookFirstPage[hs.setVar];

	// The original uses screen_showPictureText2 here
	Common::String name = Common::String::format("bk%02d_00.fi1", hs.setVar);
	screenShowPictureText(kTextMisc, name.c_str(), 0, 4, 0, nullptr, 0, 0);
	actionBookSfx(hs);
	waitForClick();

	if (hs.clearFlag != kNone && _vars[hs.clearFlag] &&
	    (hs.setVarVal == kNone || _inventory[hs.setVarVal])) {
		// The original also builds the name bkNN_PP.txt (page PP), but never uses it
		name = Common::String::format("bk%02d_01.fi1", hs.setVar);
		screenShowPictureText(kTextBooks, name.c_str(), page - 1, 5, 0, nullptr, 0, 0);
		actionBookSfx(hs);
		waitForClick();
	}

	roomDraw();

}

void BlueIceEngine::actionBookSfx(const Hotspot &hs) {
	if (hs.sfx) {
		sfxPlay(hs.sfx - 1, hs.sfxPan, 100);
		_sfxPanMotion = hs.panMotion;
		_sfxPanSpeed = hs.panSpeed;
	}
}

// Original HA_POINTER_INFO: optional pointer given, flags, then the description of the held
// pointer over picture setVarVal until a click, and the room is drawn again
void BlueIceEngine::actionPointerInfo(const Hotspot &hs) {

	actionGiveAndFlags(hs);

	// The original also builds the name "text\ptrNN.txt" (NN = held pointer) but never uses it
	if (hs.setVarVal >= kPictureCount) {
		warning("actionPointerInfo: invalid picture %d", hs.setVarVal);
		return;
	}
	screenShowPointerInfo(kPictureNames[hs.setVarVal], _curPointer, 4, 0, 110);

	// The original tests hs.sfx here and does nothing with it
	waitForClick();
	roomDraw();

}

// Original waitForClick: shows the screen and waits for a click, the pan of the sound effect
// keeps moving (every 2 ticks)
void BlueIceEngine::waitForClick() {
	screenUpdateAll();
	flushMouseClicks();

	do {
		if (_timerTicks >= 2) {
			ambientUpdate();
			_timerTicks = 0;
		}
		handleEvents();
		if (_mouseButtons & 2) {
			// Here the original only keeps the pointer at 50 and up
			_mouseX = MAX<int16>(_mouseX, 50);
			_system->warpMouse(_mouseX, _mouseY);
			inventorySelect();
			ptrSelectCurrent();
		}
		waitTimerTick();
	} while (!(_mouseButtons & 1) && !shouldQuit());
}

// Original flushMouseClicks: pending button events are dropped and the buttons are released,
// a button held down is only seen again at its next press
void BlueIceEngine::flushMouseClicks() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		if (event.type == Common::EVENT_MOUSEMOVE) {
			_mouseX = event.mouse.x;
			_mouseY = event.mouse.y;
		}
	}
	_mouseButtons = 0;
}

} // End of namespace BlueIce
