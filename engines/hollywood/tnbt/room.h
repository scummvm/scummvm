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

#ifndef HOLLYWOOD_TNBT_ROOM_H
#define HOLLYWOOD_TNBT_ROOM_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/rect.h"

namespace Hollywood {

class ChunkArchive;

namespace NextBigThing {

struct Entrance;
struct Room;

// Each pixel of a room belongs to an area. Nine maps give the walking zone, the hotspot, the lights... of the areas.
class RoomMap {
public:
	enum Map { kZone, kHotspot, kLight, kSurface = 6, kHeight, kSlope, kMapCount };

	bool load(ChunkArchive &archive, uint chunk, int width, int height);
	byte at(Map map, Common::Point position) const;
	// A scene can close a zone, or give the areas of a hotspot to another one. The routes only know the first zones.
	void change(Map map, byte from, byte to);
	byte firstZone(Common::Point position) const;
	bool contains(Map map, byte value) const;

private:
	enum { kMapSize = 0x10000 };

	int area(Common::Point position) const;

	int _width = 0, _height = 0;
	Common::Array<uint16> _areas;
	Common::Array<byte> _maps, _firstMaps;
};

// RESOURCE.TAB describes every room: its size, scrolling, perspective, lighting and hotspots. The program of the original
// knows the rest, that is in the Room of each scene.
struct RoomInfo {
	enum { kHotspotCount = 32, kLightGroups = 4 };

	// Three points of the floor and their values make a plane.
	struct Plane {
		float x = 0, y = 0, z = 1, offset = 0;

		float at(Common::Point position) const { return (position.x * x + position.y * y + offset) / -z; }
	};

	// The light multiplies the colors of the player, from a corner to the others. The shadow has its own color and strength.
	struct Light {
		uint16 corners[4][3];
		byte shadow[4];
	};
	// All the lights at the place of the player.
	struct PlayerLight {
		float corners[4][3];
		float shadow[4];
	};

	// What the player does before an action.
	enum Approach { kTurn, kWalk, kWalkFreely, kWalkAway, kStay = 0xff };

	struct Hotspot {
		// The verbs are a pair, and the first one that the cursor shows.
		byte verbs = 0, verb = 0;
		// The cursor of an exit is an arrow, that can go through a door or up some stairs.
		byte arrow = 0, arrowDirection = 0;
		byte facing = 0xff;
		// With a double click the player goes out without walking there.
		bool leavesAtOnce = false;
		// Where an exit goes when it is always open: the number of the room, and the way into it as the last digit.
		uint16 exit = 0;
		Common::Point walkPoint, turnPoint;
		// Where its cursor goes when all the hotspots are shown.
		Common::Point markerPoint;
		// Where the hotspot is, to choose on which side of the cursor its name goes.
		Common::Point namePoint;
		// The number of its name, that most of the times is its own, and another name for the same thing.
		byte name = 0, nameVariant = 0;
		// For each verb. The other actions on the hotspot are for the items.
		byte approaches[5] = {};
		Common::HashMap<byte, byte> itemApproaches;
	};

	// Where the player faces when it goes from a zone to the next one, or inside a zone, to the right and to the left.
	struct Turn {
		byte from, to, right, left;
	};

	bool load(const Room &room);
	const Entrance *findEntrance(uint way) const;
	// The corner of the screen when the player is at a point.
	Common::Point camera(Common::Point position) const;
	// The size of the player at a point, in thousandths, and how much it leans, in radians.
	uint playerHeight(const RoomMap &map, Common::Point position) const;
	float playerSlope(const RoomMap &map, Common::Point position) const;
	PlayerLight playerLight(const RoomMap &map, Common::Point position) const;

	// The lines can be the ones of another room.
	uint id = 0, texts = 0;
	int width = 0, height = 0;
	// The screen moves inside the first one while the player moves inside the second one.
	Common::Rect scrolling, scrollingPlayer;
	Common::HashMap<byte, Plane> heights, slopes;
	Common::HashMap<byte, Light> lights[kLightGroups];
	Hotspot hotspots[kHotspotCount];
	// In some rooms there is no player. Each chapter has up to four sets of pictures, for more or less light.
	bool hasPlayer = false;
	byte sprites = 0;
	// Where a click can take the player.
	Common::Rect floor;
	// The chunks with the picture of the room, with its maps and with the routes. A close-up has only the first one.
	byte background = 0, maps = 1, routes = 3;
	// The chunks with what hides the player.
	Common::Array<byte> covers;
	// In some rooms the player never goes straight to a point, it follows the zones.
	bool followsZones = false;
	Common::Array<Turn> turns;

private:
	const Room *_room = nullptr;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
