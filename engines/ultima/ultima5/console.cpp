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

#include "ultima/ultima5/console.h"
#include "ultima/ultima5/ultima5.h"
#include "ultima/ultima5/data/combat_data.h"
#include "ultima/ultima5/logic/location_logic.h"
#include "ultima/ultima5/logic/world_logic.h"
#include "ultima/ultima5/views/asset_viewer.h"
#include "ultima/ultima5/views/game.h"

namespace Ultima {
namespace Ultima5 {

Console::Console() : GUI::Debugger() {
	registerCmd("tiles", WRAP_METHOD(Console, cmdTiles));
	registerCmd("image", WRAP_METHOD(Console, cmdImage));
	registerCmd("teleport", WRAP_METHOD(Console, cmdTeleport));
	registerCmd("location", WRAP_METHOD(Console, cmdLocation));
	registerCmd("combat", WRAP_METHOD(Console, cmdCombat));
	registerCmd("endgame", WRAP_METHOD(Console, cmdEndgame));
}

Console::~Console() {
}

static Views::AssetViewer *assetViewer() {
	return dynamic_cast<Views::AssetViewer *>(g_engine->findView("AssetViewer"));
}

bool Console::cmdTiles(int, const char **) {
	assetViewer()->showTiles();
	g_engine->replaceView("AssetViewer", true);
	return false;
}

bool Console::cmdImage(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("image <file> [index]  - Browses the images of a picture file, such as ULTIMA\n");
		return true;
	}

	// Drop any extension, which comes from the graphics mode
	Common::String name(argv[1]);
	const size_t dot = name.findLastOf('.');
	if (dot != Common::String::npos)
		name.erase(dot);

	if (!assetViewer()->showImages(name, argc > 2 ? atoi(argv[2]) : 0)) {
		debugPrintf("Could not load %s\n", argv[1]);
		return true;
	}

	g_engine->replaceView("AssetViewer", true);
	return false;
}

bool Console::cmdTeleport(int argc, const char **argv) {
	Data::Savegame &sg = _G(savegame);

	if (!sg.hasActiveGame()) {
		debugPrintf("Create a character first\n");
		return true;
	}

	if (argc < 3) {
		debugPrintf("teleport <x> <y> [under]  - Moves the party to Britannia, or the underworld\n");
		return true;
	}

	sg._mapId = 0;
	sg._mapX = atoi(argv[1]);
	sg._mapY = atoi(argv[2]);
	sg._mapLevel = (argc > 3) ? Data::MAP_LEVEL_UNDERGROUND : 0;
	if (sg._partyTile == 0)
		sg._partyTile = TILE_AVATAR;

	WorldLogic::centerWindow(sg);
	g_engine->_visibility.invalidate();

	if (!g_engine->loadWorld()) {
		debugPrintf("Could not load the map\n");
		return true;
	}

	g_engine->replaceView("Game", true);
	return false;
}

bool Console::cmdLocation(int argc, const char **argv) {
	Data::Savegame &sg = _G(savegame);

	if (!sg.hasActiveGame()) {
		debugPrintf("Create a character first\n");
		return true;
	}

	if (argc < 2) {
		debugPrintf("location <id> [level]  - Moves the party into a town, castle, keep or dwelling (1-32)\n");
		return true;
	}

	const int id = atoi(argv[1]);
	if (id < 1 || id > 32) {
		debugPrintf("The id must be from 1 to 32\n");
		return true;
	}

	if (sg._mapId == 0)
		sg.storeWorldObjects(sg._mapLevel != 0);

	sg.clearObjects();
	sg._mapId = id;
	sg._mapLevel = (argc > 2) ? atoi(argv[2]) : 0;
	sg._mapX = 15;
	sg._mapY = 30;
	if (sg._partyTile == 0)
		sg._partyTile = TILE_AVATAR;

	LocationLogic::arrive();

	if (!g_engine->loadMap()) {
		debugPrintf("Could not load the map\n");
		return true;
	}

	g_engine->replaceView("Game", true);
	return false;
}

bool Console::cmdCombat(int argc, const char **argv) {
	if (!_G(savegame).hasActiveGame()) {
		debugPrintf("Create a character first\n");
		return true;
	}

	if (argc < 2) {
		debugPrintf("combat <enemy> [map]  - Starts a fight with a kind of enemy (0-47), on a map of the fights (0-15)\n");
		return true;
	}

	const int kind = atoi(argv[1]);
	const int map = (argc > 2) ? atoi(argv[2]) : 2;
	if (kind < 0 || kind >= Data::ENEMY_COUNT || map < 0 || map > 15) {
		debugPrintf("The enemy is from 0 to 47 and the map from 0 to 15\n");
		return true;
	}

	g_engine->replaceView("Game", true);
	Views::Game *game = dynamic_cast<Views::Game *>(g_engine->findView("Game"));
	if (!game || !game->startCombat(kind, map, false)) {
		debugPrintf("Could not start the fight\n");
		return true;
	}

	return false;
}

bool Console::cmdEndgame(int argc, const char **argv) {
	Data::Savegame &sg = _G(savegame);

	if (!sg.hasActiveGame()) {
		debugPrintf("Create a character first\n");
		return true;
	}

	if (argc > 1 && !scumm_stricmp(argv[1], "help")) {
		debugPrintf("endgame [dead]  - Fills the party out to six, gives it the sandalwood box and the quest items, and\n"
			"brings it to Lord British. With dead, two of the party are dead, to be brought back to life\n");
		return true;
	}

	// Others to go with the Avatar, up to a full party
	static const struct {
		const char *_name;
		byte _gender;
		char _class;
	} COMPANIONS[5] = {
		{ "Iolo", Data::GENDER_MALE, 'B' },
		{ "Shamino", Data::GENDER_MALE, 'R' },
		{ "Dupre", Data::GENDER_MALE, 'F' },
		{ "Jaana", Data::GENDER_FEMALE, 'M' },
		{ "Gwenno", Data::GENDER_FEMALE, 'F' }
	};

	for (int i = sg._partySize; i < 6; ++i) {
		Data::Character &c = sg._party[i];
		const auto &companion = COMPANIONS[i - 1];

		c = Data::Character();
		Common::strlcpy(c._name, companion._name, sizeof(c._name));
		c._gender = companion._gender;
		c._class = companion._class;
		c._status = Data::STATUS_GOOD;
		c._str = c._dex = c._int = c._mag = 30;
		c._level = 8;
		c._hp = c._maxHp = 240;
		c._exp = 800;
	}

	sg._partySize = MAX<int>(sg._partySize, 6);

	for (int i = 0; i < sg._partySize; ++i) {
		sg._party[i]._status = Data::STATUS_GOOD;
		sg._party[i]._hp = sg._party[i]._maxHp;
	}

	if (argc > 1 && !scumm_stricmp(argv[1], "dead")) {
		sg._party[1]._status = Data::STATUS_DEAD;
		sg._party[3]._status = Data::STATUS_DEAD;
	}

	// What was needed to get here
	sg._sandalwoodBox = 1;
	sg._amulet = sg._crown = sg._sceptre = 1;

	g_engine->replaceView("Game", true);
	Views::Game *game = dynamic_cast<Views::Game *>(g_engine->findView("Game"));
	if (!game) {
		debugPrintf("Could not start the endgame\n");
		return true;
	}

	game->startEndgame();
	return false;
}

} // namespace Ultima5
} // namespace Ultima
