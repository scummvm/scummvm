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

#include "ultima/ultima5/logic/world_logic.h"
#include "ultima/ultima5/logic/location_logic.h"
#include "ultima/ultima5/logic/transport_logic.h"
#include "ultima/ultima5/logic/time_logic.h"
#include "ultima/ultima5/data/shrine_data.h"
#include "ultima/ultima5/data/world_map.h"
#include "ultima/ultima5/ultima5.h"

namespace Ultima {
namespace Ultima5 {

constexpr int MOONSTONE_CARRIED = 0xFF;
constexpr int FIRST_DUNGEON_MAP = 0x21;
constexpr int MINUTES_PER_SLOW_STEP = 2;
constexpr byte NIGHT_HOUR = 20;
constexpr byte DAWN_HOUR = 5;
constexpr byte MOONGATE_HEIGHT = 0x10;
constexpr byte TILE_MOONGATE = 0xDC;
constexpr byte TILE_GRASS = 5;
constexpr int MINUTES_PER_VERY_SLOW_STEP = 4;

// What can move over what. Each terrain tile is a bit, which is set if it blocks
static const byte BLOCKING_TERRAIN[32] = {
	0x70, 0x0C, 0x00, 0x28, 0x01, 0xF3, 0x00, 0xBD,
	0x72, 0x3F, 0xFF, 0xFF, 0xFF, 0xCF, 0xFF, 0xFF,
	0xFC, 0xF6, 0x0F, 0xFF, 0xFF, 0xC7, 0xFF, 0xF7,
	0xF0, 0x3F, 0xFF, 0xF3, 0xFF, 0xFF, 0xFF, 0xBE
};

enum MovementKind {
	MOVE_NORMAL = 0, MOVE_SEA_MONSTER = 1, MOVE_FLYING = 2, MOVE_HORSE = 3, MOVE_GHOST = 4,
	MOVE_SKIFF = 5, MOVE_FRIGATE = 6, MOVE_ROTWORM = 7, MOVE_CORPSER = 8, MOVE_WHIRLPOOL = 9,
	MOVE_SAND_TRAP = 10, MOVE_NONE = 0xFF
};

// The kind of movement of each group of 4 actor tiles
static const byte MOVEMENT_KINDS[64] = {
	0x00, 0x00, 0x00, 0x00, 0x03, 0x02, 0x00, 0x00,
	0x06, 0x06, 0x05, 0x06, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02,
	0x01, 0x01, 0x01, 0x01, 0x00, 0x02, 0x00, 0x04,
	0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x02,
	0x0A, 0x00, 0xFF, 0x09, 0x02, 0x08, 0x07, 0x04
};

// Which ways a boat can go through each of the river and shore tiles, a bit per
// direction
static const byte BOAT_RIVER_DIRECTIONS[16] = {
	0x0A, 0x05, 0x03, 0x09, 0x0C, 0x06, 0x0B, 0x0D, 0x0E, 0x07, 0x0A, 0x05, 0x08, 0x04, 0x02, 0x01
};
static const byte BOAT_CHANNEL_DIRECTIONS[4] = { 0x06, 0x03, 0x09, 0x0C };

constexpr int WINDOW_SIZE = 32;
constexpr int WINDOW_MARGIN = 5;
constexpr int CHUNK_SIZE = 16;

constexpr byte TILE_FIRST_RIVER = 0x34;
constexpr byte TILE_FIRST_SHORE = 0x60;
constexpr byte TILE_LAVA = 0x8F;
constexpr byte TILE_CHAIR_FIRST = 0x90;
constexpr byte TILE_VERY_SLOW_FIRST = 9;
constexpr byte TILE_SLOW_A = 0x1E;
constexpr byte TILE_SLOW_B = 0x1F;

constexpr byte ACTOR_FIRST_FRIGATE = 0x20;
constexpr byte ACTOR_SECOND_FRIGATE = 0x24;
constexpr byte ACTOR_SKIFF = 0x28;
constexpr byte ACTOR_PIRATE = 0x2C;
constexpr byte ACTOR_FIRST_LAND = 0x30;
constexpr byte ACTOR_HORSE = 0x10;
constexpr byte ACTOR_CARPET = 0x1B;
constexpr byte ACTOR_WIZARD_GROUP = 0x40;

static bool isOpenWater(byte tile) {
	return tile < 4 || (tile & 0xF0) == TILE_FIRST_SHORE;
}

// Land creatures, which can't sit on furniture meant for people
static bool isWalkableByLand(byte actorTile, byte terrain) {
	bool open = (BLOCKING_TERRAIN[terrain >> 3] & (0x80 >> (terrain & 7))) == 0;

	if ((actorTile & 0xFE) != TILE_AVATAR && (actorTile & 0xF0) != ACTOR_WIZARD_GROUP &&
			(terrain & 0xFC) == TILE_CHAIR_FIRST)
		open = false;

	return open;
}

bool WorldLogic::isWalkable(byte actorTile, byte terrain) {
	switch (MOVEMENT_KINDS[actorTile >> 2]) {
	case MOVE_NORMAL:
		return isWalkableByLand(actorTile, terrain);

	case MOVE_SEA_MONSTER:
		return isOpenWater(terrain);

	case MOVE_FLYING:
		return (terrain & 0xF0) == TILE_FIRST_SHORE || isOpenWater(terrain) || isWalkableByLand(actorTile, terrain);

	case MOVE_HORSE:
		return isWalkableByLand(actorTile, terrain) && terrain != TILE_LAVA && terrain != Data::TILE_POISON;

	case MOVE_GHOST:
		return !isOpenWater(terrain);

	case MOVE_SKIFF:
		if ((terrain & 0xFC) == TILE_FIRST_RIVER)
			return ((8 >> (actorTile & 3)) & BOAT_CHANNEL_DIRECTIONS[terrain - TILE_FIRST_RIVER]) != 0;
		if (!isOpenWater(terrain))
			return false;
		if (terrain < TILE_FIRST_SHORE)
			return true;
		return (BOAT_RIVER_DIRECTIONS[terrain - TILE_FIRST_SHORE] & (8 >> (actorTile & 3))) != 0;

	case MOVE_FRIGATE:
		return terrain <= 2;

	case MOVE_ROTWORM:
		return terrain == Data::TILE_POISON;

	case MOVE_CORPSER:
		return terrain == Data::TILE_GRASS;

	case MOVE_WHIRLPOOL:
		return terrain == Data::TILE_WATER;

	case MOVE_SAND_TRAP:
		return terrain == 7;

	default:
		return false;
	}
}

void WorldLogic::centerWindow(Data::Savegame &sg) {
	sg._chunkX = sg._mapX & 0xF0;
	if ((sg._mapX & 0x0F) < CHUNK_SIZE / 2)
		sg._chunkX = (sg._chunkX - CHUNK_SIZE) & 0xF0;

	sg._chunkY = sg._mapY & 0xF0;
	if ((sg._mapY & 0x0F) < CHUNK_SIZE / 2)
		sg._chunkY = (sg._chunkY - CHUNK_SIZE) & 0xF0;
}

void WorldLogic::updateMoongates() {
	Data::Savegame &sg = _G(savegame);
	byte tile = TILE_MOONGATE;

	// They grow a step at a time to their full height, and by day shrink away to nothing
	if (sg._hour >= NIGHT_HOUR || sg._hour < DAWN_HOUR) {
		if (sg._moongateHeight < MOONGATE_HEIGHT)
			++sg._moongateHeight;
	} else {
		if (sg._moongateHeight > 0)
			--sg._moongateHeight;
		if (sg._moongateHeight == 0)
			tile = TILE_GRASS;
	}

	for (int i = 0; i < 8; ++i) {
		const int x = sg._moonstoneX[i];
		const int y = sg._moonstoneY[i];

		if (sg._moonstoneState[i] != sg._mapId || sg._moonstoneZ[i] != sg._mapLevel)
			continue;

		if (sg._mapId == 0) {
			if ((byte)(x - sg._chunkX) >= WINDOW_SIZE || (byte)(y - sg._chunkY) >= WINDOW_SIZE)
				continue;

			if (_G(world).getTile(x, y) == tile)
				continue;

			_G(world).setTile(x, y, tile);
		} else {
			if (x >= Data::LOCATION_SIZE || y >= Data::LOCATION_SIZE || _G(location).getTile(x, y) == tile)
				continue;

			_G(location).setTile(x, y, tile);
		}

		_G(visibility).invalidate();
	}
}

bool WorldLogic::jumpToMoonstone(Data::Savegame &sg, int stone) {
	if (stone < 0 || stone >= 8)
		return false;

	// A stone in the party's pack is nowhere to go to, and none are buried in the dungeons
	const int map = sg._moonstoneState[stone];
	if (map == MOONSTONE_CARRIED || map >= FIRST_DUNGEON_MAP)
		return false;

	const int from = sg._mapId;

	if (from == 0)
		sg.storeWorldObjects(sg._mapLevel != 0);

	sg._mapX = sg._moonstoneX[stone];
	sg._mapY = sg._moonstoneY[stone];
	sg._mapLevel = sg._moonstoneZ[stone];
	sg._mapId = map;
	sg._doorOpen = 0;

	if (map == 0) {
		// Back out in the open, with the things that were out there
		sg.restoreWorldObjects(sg._mapLevel != 0);
		centerWindow(sg);
		_G(visibility).invalidate();
	} else {
		sg.clearObjects();
		LocationLogic::arrive();
	}

	return true;
}

int WorldLogic::gateMoonstone(const Data::Savegame &sg) {
	return Data::MOON_PHASES[(sg._day - 1) * 2 + (sg._hour < 12 ? 0 : 1)];
}

void WorldLogic::syncPartyObject(Data::Savegame &sg) {
	Data::ActorRecord party = sg.getActor(0);
	party._x = sg._mapX;
	party._y = sg._mapY;
	party._z = sg._mapLevel;
	party._tile = party._animTile = sg._partyTile;
	sg.setActor(0, party);
}

byte WorldLogic::objectTileAt(const Data::Savegame &sg, int x, int y) {
	for (int i = 1; i < Data::ACTOR_COUNT; ++i) {
		const Data::ActorRecord actor = sg.getActor(i);
		if (actor._x == x && actor._y == y && actor._z == sg._mapLevel)
			return actor._tile;
	}

	return 0;
}

bool WorldLogic::walk(Direction direction) {
	static const char *const NAMES[] = { "North\n", "East\n", "South\n", "West\n" };
	static const int8 DX[] = { 0, 1, 0, -1 };
	static const int8 DY[] = { -1, 0, 1, 0 };

	Data::Savegame &sg = _G(savegame);
	TransportLogic transport(_log);

	// A vehicle turns before it goes
	if (transport.steer(direction))
		return true;

	if (sg._sailHeading == 0)
		_log.print(NAMES[direction]);

	g_engine->sound().walking(sg._partyTile);

	if (!transport.canMove(DX[direction], DY[direction]))
		return false;

	const byte x = sg._mapX + DX[direction];
	const byte y = sg._mapY + DY[direction];

	g_engine->sound().walking(sg._partyTile, true);
	sg._mapX = x;
	sg._mapY = y;

	// The 32x32 tiles that are worked over move on when the party gets near their edge
	const int windowX = (x - sg._chunkX) & 0x1F;
	const int windowY = (y - sg._chunkY) & 0x1F;
	if (windowX < WINDOW_MARGIN || windowX > WINDOW_SIZE - 1 - WINDOW_MARGIN || windowY < WINDOW_MARGIN ||
			windowY > WINDOW_SIZE - 1 - WINDOW_MARGIN) {
		sg._chunkX = (DX[direction] * CHUNK_SIZE + sg._chunkX) & 0xF0;
		sg._chunkY = (DY[direction] * CHUNK_SIZE + sg._chunkY) & 0xF0;
		_G(visibility).invalidate();
	}

	// Rough ground slows the party down
	const byte ground = _G(world).getTile(x, y);
	int slowness = 0;
	if (ground == Data::TILE_GRASS) {
		slowness = 0;
	} else if (ground == TILE_SLOW_A || ground == TILE_SLOW_B) {
		slowness = 1;
	} else if (ground < Data::TILE_POISON || ground >= Data::TILE_HUT) {
		slowness = 0;
	} else if (ground >= TILE_VERY_SLOW_FIRST) {
		slowness = 2;
	} else {
		slowness = 1;
	}

	if (slowness == 1) {
		_log.print("Slow progress!\n");
		TimeLogic::advance(sg, MINUTES_PER_SLOW_STEP);
	} else if (slowness == 2) {
		_log.print("Very slow!\n");
		TimeLogic::advance(sg, MINUTES_PER_VERY_SLOW_STEP);
	}

	return true;
}

void WorldLogic::pass() {
	_log.print("Pass\n");
}

} // namespace Ultima5
} // namespace Ultima
