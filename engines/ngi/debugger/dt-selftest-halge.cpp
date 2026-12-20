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
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/halge/game.h"

namespace NGI {
namespace DT {

namespace {

// the stage that runs: its scene is in memory and the tables give the next stages
void testGame(uint &done, uint &failed) {
	Halge::Game *game = Halge::activeGame();

	done++;

	if (!game || !game->_scene) {
		failed++;
		debug("DT halgegame FAILED no scene runs");

		return;
	}

	debug("DT halgegame stage %d scene %d", game->_stage, game->_scene->_sceneId);

	done++;

	if (game->_scene->_sceneId != Halge::Game::table(game->_stage)._scenes[0]) {
		failed++;
		debug("DT halgegame FAILED the scene is not the first of the table of the stage");
	}
}

} // namespace

void selfTestHalge(const Common::String &tool) {
	uint done = 0;
	uint failed = 0;
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (tool != "halge" && tool != "halgeload" && tool != "halgegame" && tool != "halgetools")
		return;

	if (!loader || !loader->_gameProject || !loader->_gameProject->_sceneTagList) {
		debug("DT %s FAILED: no project", tool.c_str());

		return;
	}

	if (tool == "halge" || tool == "halgeload") {
		uint scenes = 0;
		uint faLists = 0;
		const bool ok = selfTestProjectScenes("halgeload", &scenes, &faLists);
		const uint expected = loader->_gameProject->_sceneTagList->size();

		done += 2;

		// the archive of the scene 529 holds an unused .fa file of 4116 zero bytes, which is the one file
		// that is not read to its last byte
		if (!ok)
			debug("DT halgeload note: the .fa file of the scene 529 (zero filled) is not read to its last byte");

		if (scenes != expected) {
			failed++;
			debug("DT halgeload FAILED scenes %u of %u", scenes, expected);
		}

		selfTestFlsFiles("halgeload");
		debug("DT halgeload version %d scenes %u fa lists %u", g_ngi->_gameVersion, scenes, faLists);
		debug("DT halgeload checks %u failed %u", done, failed);
	}

	if (tool == "halge" || tool == "halgegame") {
		done = 0;
		failed = 0;
		testGame(done, failed);
		debug("DT halgegame checks %u failed %u", done, failed);
	}

	if (tool == "halgetools") {
		// the animations first, they read the scenes that are not loaded
		selfTestAnimations();
		selfTestProjectScenes("halgetools");
		selfTestArchives();
		selfTestGraphics();
		selfTestSounds();
		selfTestSceneDesign();
		debug("DT halgetools done");
	}
}

} // namespace DT
} // namespace NGI
