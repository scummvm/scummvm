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

#include "common/system.h"

#include "graphics/cursorman.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original SetTimer interval: calibrated at startup between 55 and 155 ms, the fastest
// machines get 55 ms. Each WM_TIMER adds g_tickStep (10) to g_timerTicks.
static const uint32 kTimerInterval = 55;
static const int16 kTickStep = 10;

// Original var_4C of WinMain: last room number HA_GOTO_ROOM accepts
static const int16 kLastRoom = 31;

// Original g_markerRoom: room of each map marker (scrap of paper)
static const int16 kMarkerRoom[kMarkerCount] = { 2, 7, 14, 19, 26, 27 };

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

// Original waitTicks: waits until g_timerTicks reaches n * 6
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

// Original WinMain main loop, from loc_4075F8 to loc_40B452
void BlueIceEngine::mainLoop() {
	_lastTimerMillis = _system->getMillis();

	while (!shouldQuit()) {
		handleEvents();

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
		}

		if (_mouseButtons & 2) {
			// TODO: right button: x clamped to 50..590, sparkle_update
			ptrSelectCurrent();
		}

		// TODO: soot (room 20)

		// The room update runs every kRoomFrameDelay[room] / 2 ticks
		if (kRoomFrameDelay[_room] / 2 <= _timerTicks)
			roomUpdate();

		// TODO: sparks (rooms marked in _roomDone8), animation rectangles
		if (_screenDirty) {
			screenUpdateAll();
			_screenDirty = false;
		}

		// TODO: keyboard: 't' switches between window and full screen, Escape asks to quit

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

		// TODO: pointer over the top bar (y <= 50, x 100..540) or the bottom of the screen
		// (y >= 430) with no button down: in-game menu (g_menuRects)

		// TODO: demo mode (word_428C84) blocks the click handler
		if (_clickPending) {
			// TODO: pointer 3 with byte_426078 set edits the spark loop of the room
			clickHandle();
		}
		// The original then gives the held pointer back from a hint (WinMain var_48) when
		// word_428C80 == 99, but word_428C80 is never written, so that code never runs.

		_system->updateScreen();
		_system->delayMillis(10);
	}

	// TODO: palette fade out, clear the screen, music fade out, sound shutdown
}

// Original WinMain, room update block (loc_407731 to loc_407B1C)
void BlueIceEngine::roomUpdate() {
	// TODO: music streaming, bubbles (room 8), demo mode room cycling, snow (room 21), flic palette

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
				if (_timerTo[i] == 0xFB) {
					_vars[28]++;
					// TODO: sfx_play(14, 64, 100), no pan motion
				}
				flagsApplyCombos();
			}
		} else if (_vars[_timerVar[i]] == _timerFrom[i]) {
			// Variable timer: the variable goes from 'from' to 'to'
			_vars[_timerVar[i]] = (byte)_timerTo[i];
			_timerFrom[i] = -1;
			if (_timerVar[i] == 45 && _timerTo[i] == 2) {
				// TODO: sfx_play(9, 127, 100), no pan motion
			}
		}
		roomStateSelect();
		// TODO: roomAnims_select
	}

	// TODO: video (room 28), ambient sound, held pointer animation

	_timerTicks = 0;

	// TODO: rest of the room update (save_b20B, room animations, effects)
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

// Original WinMain click handler (loc_409523): the first hotspot of the room under the press
// (and under the release: main rect, or drag rect for draggable ones) that accepts the held
// pointer runs its action. A refused click flashes the UI colours red.
void BlueIceEngine::clickHandle() {
	_clickPending = false;

	// Original var_44: 0 = nothing, 1 = refused (red flash), 2 = already done (no flash)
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

		// TODO: g_clickHandled = 0 (demo mode)

		if (hs.doneFlag != kNone && _flags[hs.doneFlag] && !hs.repeatable)
			refused = 2;

		if (!hotspotConditionsHold(hs)) {
			if (refused == 0 && hs.action != kActionUseMarkRoom && hs.pointer != kPointerInfo)
				refused = 1;
			continue;
		}

		switch (hs.action) {
		case kActionGotoRoom:
			actionGotoRoom(hs);
			break;
		case kActionUse:
			actionUse(hs, false);
			break;
		case kActionDefaultSfx:
			// TODO: sfx_play(0, 0, 50), pan motion 5, speed 8
			break;
		case kActionUseMarkRoom:
			actionUse(hs, true);
			break;
		default:
			// TODO: HA_ROOM_TEXT, HA_TV_SWAP, HA_THOUGHT, HA_SHOW_PICTURE, HA_BOOK, HA_CODE_PUZZLE,
			// HA_POINTER_INFO, HA_PICTURE_MARKS, HA_PICTURE_GIVE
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

// Original WinMain (loc_40B395): red UI colours for 5 ticks
void BlueIceEngine::failFlash() {
	paletteSetRedTint();
	screenSetPalette(_fi1Palette, 256);
	_system->updateScreen();
	waitTicks(5);
	paletteSetBlueTint();
	screenSetPalette(_fi1Palette, 256);
}

// Original HA_GOTO_ROOM (loc_4099B1): room giveItem; the held item is used up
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
	// logged. TODO: check again against the original at the end (TODO file)

	roomLoad();
	roomDraw();

	if (!_roomVisited[_room]) {
		// TODO: play_voice, room 31 plays the voice of room 30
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

	// TODO: menu_build
}

// Original HA_USE (loc_409BE2) and HA_USE_MARK_ROOM (loc_40A8D7), which only differ by
// the lines marked below
void BlueIceEngine::actionUse(const Hotspot &hs, bool markRoom) {
	if (markRoom) {
		_roomDone8[_room] = 1;
		// TODO: room_updateSparkState(_room)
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
				// TODO: HA_USE only: byte_4260B3 = 0 (no reader found yet)
			}
		}
	}

	if (hs.sfx) {
		// TODO: sfx_play(hs.sfx - 1, hs.sfxPan, 100), pan motion hs.panMotion, speed hs.panSpeed
	}

	if (hs.takeItem != kNone) {
		if (hs.takeItem < 100) {
			_inventory[hs.takeItem] = 0;
		} else {
			// The held item is used up, with a pointer animation (2 timer ticks per frame).
			// The last frame stays until ptr_selectCurrent is called.
			_inventory[_curPointer] = 0;
			const int16 *anim = kPointerAnims[hs.takeItem - 100];
			int frame = 0;
			do {
				ptrShowFrame(anim[frame]);
				_system->updateScreen();
				waitTimerTick();
				waitTimerTick();
				frame++;
			} while (frame < 10 && anim[frame] != 0);
		}
	}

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
	// TODO: roomAnims_select
}

} // End of namespace BlueIce
