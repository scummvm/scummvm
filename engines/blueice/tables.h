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
// the result is set and 'clear' is reset (flags_applyCombos)
struct FlagCombo {
	byte result; // kNone: only 'clear' happens
	byte req[5]; // req[2..4] kNone = unused
	byte clear;  // kNone: none
};

// Original struct RoomSprite (10 bytes): static sprite of a room, drawn when its flag / var
// condition holds (roomState_select / roomState_onFlag)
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

static const int kFlagComboCount = 31;
static const int kRoomSpriteDefCount = 401;
static const int kRoomTimerCount = 112;

extern const FlagCombo kFlagCombos[kFlagComboCount];
extern const RoomSpriteDef kRoomSpriteDefs[kRoomSpriteDefCount];
extern const RoomTimer kRoomTimers[kRoomTimerCount];

} // End of namespace BlueIce

#endif // BLUEICE_TABLES_H
