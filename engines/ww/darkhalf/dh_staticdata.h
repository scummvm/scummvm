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

#ifndef WW_DARKHALF_DH_STATICDATA_H
#define WW_DARKHALF_DH_STATICDATA_H

#include "common/scummsys.h"

namespace WW {
namespace DarkHalf {

const int kRoomObjectsCount = 289;
const int kInventoryItemsCount = 40;
const int kVerbsCount = 14;			// 12 verbs, plus the "inv" and "menu" buttons
const int kRoomCount = 33;			// Rooms 30 to 32 are close-up screens
const int kWalkRoomCount = 29;		// Rooms with a walk grid (0 to 28)
const int kStaticRoomObjectsPerRoom = 5;

// An object (hotspot) of a room. In the original, the structure is 0x26 bytes long.
struct RoomObject {
	int16 roomNumber;	// -2: not present in any room
	const char *name;
	int16 x1, y1, x2, y2;
	int16 direction;
	int16 walkX, walkY;
	uint16 verbFlags;	// Verbs accepted by the object, see kVerbObjectFlags (0x1000: can be the second object of "use X with Y")
};

// Sprite drawn over the background, possibly in front of Thad
struct StaticRoomObject {
	const char *name;	// "<name>.pcx" in the room library
	int16 width, height;
	int16 x, y;
};

// A verb of the interface
struct Verb {
	const char *spriteName;	// "w<spriteName>.pcx" in kua00.gxl
	const char *name;
	int16 x1, x2;
};

struct InventoryItemData {
	const char *name;		// The icon is "icon<index>.pcx", with a 2-digit index
	int16 locationId;
};

extern const RoomObject kRoomObjects[kRoomObjectsCount];
extern const StaticRoomObject kStaticRoomObjects[kWalkRoomCount][kStaticRoomObjectsPerRoom];
extern const Verb kVerbs[kVerbsCount];
extern const uint16 kVerbObjectFlags[12];
extern const InventoryItemData kInventoryItems[kInventoryItemsCount];
extern const char *const kRoomNames[kRoomCount];

// Walk grids: one bit per 10x10 pixel cell, for y from 30 to 129 (10 rows) and x from 0 to 319 (2 words of 16 bits per row).
// The leftmost cell of a word is its bit 15. In the original:
//   grid[room][y / 10 - 3][x / 160] & (0x8000 >> ((x / 10) % 16))
// Note: walkIsPixelWalkable accepts y = 130, which reads the first row of the next room in the original.
extern const uint16 kWalkGrid[kWalkRoomCount][10][2];
// Same layout. When Thad stands on a set cell, the static room objects are drawn over him (used by displayCharacterSpriteAction).
extern const uint16 kStaticObjectGrid[kWalkRoomCount][10][2];

// Pathfinding (walkCalcPath): the steps tried from a cell, in order of preference, for each general direction of the destination.
// Steps: 0 down, 1 left, 2 up-left, 3 up, 4 up-right, 5 right, 6 down-left, 7 down-right (10 pixels each)
extern const int16 kWalkStepsByDirection[8][5];
// Opposite of each step. 8 is used for the first step, which has no previous step
extern const int16 kOppositeWalkSteps[9];

} // End of namespace DarkHalf
} // End of namespace WW

#endif // WW_DARKHALF_DH_STATICDATA_H
