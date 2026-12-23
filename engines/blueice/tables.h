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

// Original struct RoomAnim (12 bytes): looping animation of room sprites, shown while its
// conditions hold
struct RoomAnim {
	byte room;
	byte firstSprite; // sprites of the room sprite bank, shown in turn
	byte lastSprite;
	byte delay;       // room updates between two sprites, minus 1
	byte reqFlag;     // kNone, else _flags[reqFlag] must be set
	byte notFlag;     // kNone, else _flags[notFlag] must be clear
	byte reqVar;      // kNone, else _vars[reqVar] must not be 0
	byte reqItem;     // kNone, else the item must be in the inventory
	int16 x;
	int16 y;
};

// Original ambient sound record (8 bytes): random sound effect of a room
struct AmbientSfx {
	int16 room;
	int16 chance;  // played when rand() (0..32767) is below it, once per room update
	byte sample;   // room sample + 1
	byte pan;
	byte motion;   // PanMotion, 7: second sample handle, centred, without pan motion
	byte speed;    // pan step
};

// Original struct RoomText (5 bytes): an extra #MISC entry printed after the text of a display
// action (text_printEntry), when its flag / var condition holds
struct RoomText {
	byte entry;    // text entry of the display action it follows
	byte reqFlag;  // kNone, else _flags[reqFlag] must be set
	byte miscText; // #MISC entry printed
	byte var;      // kNone, else _vars[var] must equal value
	byte value;
};

// Original struct ScreenRect: x0, y0, x1, y1, bounds included
struct ScreenRect {
	int16 x0, y0, x1, y1;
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
static const int kRoomAnimCount = 24;
static const int kAmbientSfxCount = 34;
static const int kHotspotCount = 636;
static const int kPointerAnimCount = 23;
static const int kPictureCount = 20;
static const int kMenuButtonCount = 6;
static const int kThoughtCharCount = 6;
static const int kThoughtSpriteMax = 4;
static const int kThoughtVarFlagCount = 12;
static const int kRoomTextCount = 19;

extern const FlagCombo kFlagCombos[kFlagComboCount];
extern const RoomSpriteDef kRoomSpriteDefs[kRoomSpriteDefCount];
extern const RoomTimer kRoomTimers[kRoomTimerCount];
// Room animations
extern const RoomAnim kRoomAnims[kRoomAnimCount];
// Ambient sounds
extern const AmbientSfx kAmbientSfx[kAmbientSfxCount];
extern const Hotspot kHotspots[kHotspotCount];
// Pointer animations (frames of ptrs.img, 0 = end): consumed item (Hotspot.takeItem - 100) or held item
extern const int16 kPointerAnims[kPointerAnimCount][10];

static const int kHeldAnimCount = 41;
extern const int16 kHeldAnimRow[kHeldAnimCount];
extern const int16 kHeldAnimFlag[kHeldAnimCount];
// Main loop: the room update (timers, anims, effects) runs every kRoomFrameDelay[room] / 2 timer ticks
extern const byte kRoomFrameDelay[32];
// Position of the room flic
extern const int16 kRoomFlicX[32];
extern const int16 kRoomFlicY[32];
// Pictures of the display actions (Hotspot.setVarVal)
extern const char *const kPictureNames[kPictureCount];
extern const RoomText kRoomTexts[kRoomTextCount];
// Initial room names, used by the code puzzle (30 names, the last one empty)
extern const char *const kInitialRoomNames[30];
// In-game menu buttons: hint, story, rules at the top, load, travel, save at the bottom
extern const ScreenRect kMenuRects[kMenuButtonCount];
// Thoughts (do_thought), per character (Hotspot.clearFlag): first #THOUGHTS entry, text shape,
// number of sprites in text\thNN, and per sprite its chance (out of 32768 every timer tick) and position
extern const int16 kThoughtFirstEntry[kThoughtCharCount];
extern const int16 kThoughtShape[kThoughtCharCount];
extern const int16 kThoughtSpriteCount[kThoughtCharCount];
extern const int16 kThoughtSpriteChance[kThoughtCharCount][kThoughtSpriteMax];
extern const int16 kThoughtSpriteX[kThoughtCharCount][kThoughtSpriteMax];
extern const int16 kThoughtSpriteY[kThoughtCharCount][kThoughtSpriteMax];
// HA_THOUGHT with Hotspot.setVar == 1: the flag that, once set, stops the thought from giving pointer 9
extern const int16 kThoughtVarFlags[kThoughtVarFlagCount];

} // End of namespace BlueIce

#endif // BLUEICE_TABLES_H
