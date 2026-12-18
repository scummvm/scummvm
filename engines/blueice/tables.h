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

#ifndef BLUEICE_TABLES_H
#define BLUEICE_TABLES_H

#include "common/scummsys.h"

namespace BlueIce {

static const byte kNone = 0xFF;

// Original struct FlagCombo (7 bytes): when all required flags are set and the result is not,
// the result is set and 'clear' is reset
struct FlagCombo {
	byte result; // kNone: only 'clear' happens
	byte req[5]; // req[2..4] kNone = unused
	byte clear;  // kNone: none
};

// Original struct RoomSprite (10 bytes): static sprite of a room, drawn when its flag / var
// condition holds
struct RoomSpriteDef {
	byte room;
	byte reqFlag; // kNone: no flag condition
	byte var;     // kNone: no var condition, else _vars[var] must equal value
	byte value;
	byte sprite;  // index in the room sprite bank
	byte unused;
	int16 x, y;
};

// Original struct RoomTimer (10 bytes): delayed state change, 2 can run at once
struct RoomTimer {
	int16 from;  // var == kNone: flag that must be set, else value _vars[var] must have
	int16 to;    // var == kNone: flag set when the timer fires, else new value of _vars[var]
	int16 delay; // main loop frames
	int16 room;
	int16 var;
};

// Original struct Hotspot (36 bytes): the interaction table, scanned by the click handler
struct Hotspot {
	int16 pointer;  // pointer needed, 255 = any
	int16 room;
	int16 x0, y0, x1, y1;         // the press must be in this rect
	int16 dragX0, dragY0, dragX1, dragY1; // -1: the release must be in the main rect, else in this one
	int16 action;   // HotspotAction
	byte reqFlag;   // kNone, else _flags[reqFlag] must be 1
	byte reqVar;    // kNone, else _vars[reqVar] must equal reqVarVal
	byte reqVarVal;
	byte doneFlag;  // must be 0 (unless repeatable), set when the action runs
	byte clearFlag; // flag reset (HA_BOOK: var holding the page)
	byte setVar;    // _vars[setVar] = setVarVal; 0xFE: map marker (text index for display actions)
	byte setVarVal; // (picture index for display actions)
	byte giveItem;  // pointer given (HA_GOTO_ROOM: target room, HA_CODE_PUZZLE: code number)
	byte takeItem;  // < 100: item removed, >= 100: held item consumed with pointer anim (takeItem - 100)
	byte sfx;       // room sfx number, 1-based (0 = none)
	byte repeatable;
	byte sfxPan;    // start pan 0..127
	byte panMotion;
	byte panSpeed;
};

enum HotspotAction {
	kActionGotoRoom = 0,
	kActionUse = 1,
	kActionDefaultSfx = 2,
	kActionRoomText = 3,
	kActionTvSwap = 4,
	kActionThought = 5,
	kActionShowPicture = 6,
	kActionBook = 7,
	kActionUseMarkRoom = 8,
	kActionCodePuzzle = 9,
	kActionPointerInfo = 10,
	kActionPictureMarks = 11,
	kActionPictureGive = 12
};

static const int kFlagComboCount = 31;
static const int kRoomSpriteDefCount = 401;
static const int kRoomTimerCount = 112;
static const int kHotspotCount = 636;
static const int kPointerAnimCount = 23;

extern const FlagCombo kFlagCombos[kFlagComboCount];
extern const RoomSpriteDef kRoomSpriteDefs[kRoomSpriteDefCount];
extern const RoomTimer kRoomTimers[kRoomTimerCount];
extern const Hotspot kHotspots[kHotspotCount];
// Pointer animations (frames of ptrs.img, 0 = end): consumed item (Hotspot.takeItem - 100) or held item
extern const int16 kPointerAnims[kPointerAnimCount][10];
// Main loop: the room update (timers, anims, effects) runs every kRoomFrameDelay[room] / 2 timer ticks
extern const byte kRoomFrameDelay[32];
// Position of the room flic
extern const int16 kRoomFlicX[32];
extern const int16 kRoomFlicY[32];

} // End of namespace BlueIce

#endif // BLUEICE_TABLES_H
