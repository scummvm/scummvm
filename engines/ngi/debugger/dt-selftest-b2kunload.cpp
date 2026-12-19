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

#include "common/array.h"
#include "common/debug.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/gameloader.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/scene.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;

struct Check {
	uint _done = 0;
	uint _failed = 0;

	void expect(bool condition, const char *what, int a = 0, int b = 0) {
		_done++;

		if (!condition) {
			_failed++;
			debug("DT b2kunload FAILED %s %d %d", what, a, b);
		}
	}
};

bool contains(const Common::Array<int> &list, int id) {
	for (uint i = 0; i < list.size(); i++) {
		if (list[i] == id)
			return true;
	}

	return false;
}

// the ids of the scenes in memory
Common::Array<int> loadedScenes() {
	Common::Array<int> ids;
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!loader || !loader->_gameProject)
		return ids;

	SceneTagList *tags = loader->_gameProject->_sceneTagList.get();

	for (SceneTagList::iterator it = tags->begin(); it != tags->end(); ++it) {
		if (it->_scene)
			ids.push_back(it->_sceneId);
	}

	return ids;
}

// the scenes that stay when the stage plays: its scenes, those of the first stage after its exits
// and the scenes that every stage has (calculated again from the tables)
Common::Array<int> wantedScenes(int stage) {
	Common::Array<int> ids;
	int next = -1;

	for (int i = 0; i < StageTable::kExits && next < 0; i++) {
		const int candidate = Game::table(stage)._next[i];

		if (candidate > -1 && candidate != stage)
			next = candidate;
	}

	for (int pass = 0; pass < 2; pass++) {
		const int which = pass ? next : stage;

		for (int i = 0; which > -1 && i < StageTable::kScenes && Game::table(which)._scenes[i]; i++)
			ids.push_back(Game::table(which)._scenes[i]);
	}

	ids.push_back(2322);
	ids.push_back(2316);
	ids.push_back(1658);
	ids.push_back(965);

	return ids;
}

// what an unload leaves in every case
void checkClean(Game &game, Check &check, const char *name, int stage) {
	const Common::Array<int> wanted = wantedScenes(stage);
	const Common::Array<int> loaded = loadedScenes();

	for (uint i = 0; i < loaded.size(); i++) {
		if (!contains(wanted, loaded[i])) {
			debug("DT b2kunload %s scene %d is still loaded", name, loaded[i]);
			check.expect(false, "a scene that is not needed stays", loaded[i], stage);
		}
	}

	check.expect(g_ngi->_globalMessageQueueList->empty(), "the message queues are gone", g_ngi->_globalMessageQueueList->size());
	check.expect(game._timedCommands.size() == 1 && game._timedCommands[0] == game._idleTimer, "only the idle timer stays", game._timedCommands.size());
	check.expect(game._sound._lists.empty(), "the sound lists are gone", game._sound._lists.size());
	check.expect(game._entryQueue == nullptr, "the entry queue is gone");
	check.expect(game._sound._music == nullptr, "the music is gone");
	check.expect(game._music2 == nullptr, "the second music is gone");
}

void ticks(Game &game, int count) {
	for (int i = 0; i < count; i++)
		game.tick();
}

// something of the scene that the original deletes: a queue, a timed command, the entry queue
void addLeftovers(Game &game) {
	Barmalei::Scene *library = game.sceneById(429);
	// the queue of a copy is in the global list of its own accord
	Barmalei::copyQueue(library, 3887);

	if (Barmalei::SoundList *list = game._sound.list(429))
		game._sound._lists.push_back(list);

	game.addTimedCommand(new Message(0, 1008, 0, 0, 0, 0, 0, 0, 0), 10, 1008, false, 0);
	game._entryQueue = Barmalei::copyQueue(library, 3887);
}

// the stage that has the scene in its lists (or, with inside false, a stage without it)
int stageFor(int sceneId, bool inside) {
	for (int stage = 0; stage < Game::kStages; stage++) {
		if (contains(wantedScenes(stage), sceneId) == inside)
			return stage;
	}

	return -1;
}

struct Section {
	// the scene, the stage that was left, the scene that unloads in its place (0: none)
	int _scene;
	int _prev;
	int _target;
};

// the sections of Stage_unloadScene that unload another scene
void testSections(Game &game, Check &check) {
	static const Section sections[] = {
		{ 702, 4, 842 },
		{ 702, 29, 3290 },
		{ 702, 3, 0 },
		{ 183, 29, 3290 },
		{ 183, 3, 0 },
		{ 3242, 3, 183 },
		{ 3242, 7, 2860 },
		{ 3242, 8, 3180 },
		{ 3242, 24, 106 },
		{ 3242, 29, 3290 },
		{ 3242, 1, 0 },
		{ 3229, 12, 2962 },
		{ 3229, 9, 0 },
		{ 3330, 21, 3106 },
		{ 3330, 18, 0 },
		{ 3331, 12, 2962 },
		{ 3331, 13, 0 },
		{ 3927, 22, 0 },
		{ 3944, 26, 2886 },
		{ 4860, 29, 3290 },
		{ 4860, 1, 0 },
		{ 568, 1, 0 },
		{ 1673, 0, 0 },
		{ 2835, 6, 0 },
		{ 2917, 1, 0 },
		{ 2917, 5, 0 },
		{ 3106, 21, 0 },
		{ 3290, 29, 0 },
		{ 3403, 11, 0 },
		{ 3404, 17, 0 },
		{ 3418, 15, 0 },
		{ 135, 2, 0 },
		{ 106, 22, 0 },
		{ 3180, 8, 0 },
		{ 842, 4, 0 }
	};

	// the scene that plays gives back what it took (the flock, the parrot): the sections take other
	// scenes as the current one
	game.unloadScene();

	for (uint i = 0; i < ARRAYSIZE(sections); i++) {
		const Section &section = sections[i];

		for (int inside = 1; inside >= 0; inside--) {
			// the scene that stays in the end: the one that unloads in its place, else its own
			int last = section._target ? section._target : section._scene;

			// the scene 3927 is replaced by 106, the scene 2917 after the stage 1 by 568
			if (section._scene == 3927)
				last = 106;
			else if (section._scene == 2917 && section._prev == 1)
				last = 568;

			const int stage = stageFor(last, inside);

			if (stage < 0)
				continue;

			Barmalei::Scene *scene = game.sceneById(section._scene);
			char name[64];

			snprintf(name, sizeof(name), "section %d prev %d %s", section._scene, section._prev, inside ? "inside" : "outside");

			if (!scene) {
				debug("DT b2kunload %s: the scene is not in the project", name);
				continue;
			}

			// the stage is entered, the scene of the stage that was left is the current one
			game._stage = stage;
			game._prevStage = section._prev;
			game._scene = scene;
			addLeftovers(game);
			game.unloadScene();

			checkClean(game, check, name, stage);

			const int after = game._scene ? game._scene->_sceneId : 0;
			// the lists of the scenes of the stages only (not the scenes that every stage has)
			bool listed = false;

			for (int pass = 0; pass < 2; pass++) {
				int which = stage;

				if (pass) {
					which = -1;

					for (int e = 0; e < StageTable::kExits && which < 0; e++) {
						const int candidate = Game::table(stage)._next[e];

						if (candidate > -1 && candidate != stage)
							which = candidate;
					}
				}

				for (int s = 0; which > -1 && s < StageTable::kScenes && Game::table(which)._scenes[s]; s++)
					listed = listed || Game::table(which)._scenes[s] == last;
			}

			check.expect(after == (listed ? last : 0), name, after, last);

			debug("DT b2kunload %s stage %d: the scene after is %d", name, stage, after);
		}
	}
}

// the animations that a scene took from the library leave it again
void testAnis(Game &game, Check &check) {
	static const int ids[] = { 560, 593, 430, 1163, 1164, 136, 388 };
	Barmalei::Scene *scene = game.sceneById(1673);
	int taken = 0;

	for (uint i = 0; i < ARRAYSIZE(ids); i++) {
		if (Barmalei::takeFromScene(game, 429, ids[i]) || scene->aniById(ids[i], 0))
			taken++;
	}

	game._stage = 1;
	game._prevStage = 0;
	game._scene = scene;
	game.unloadScene();

	check.expect(game._scene == scene, "the scene of the stage 0 stays");

	for (uint i = 0; i < ARRAYSIZE(ids); i++)
		check.expect(scene->aniById(ids[i], 0) == nullptr, "the animation leaves the scene", ids[i]);

	debug("DT b2kunload animations: %d of %u were in the scene 1673", taken, ARRAYSIZE(ids));
}

// the hero gives back a movement that the scene 702 lent it
void testHero(Game &game, Check &check) {
	// the hero joins the scene that is left, as it does in the game
	Barmalei::Scene *lake = game.sceneById(3180);

	game._scene = lake;

	AniObject *source = Barmalei::takeFromScene(game, 429, 430);
	AniObject *lender = game.sceneById(702) ? game.sceneById(702)->aniById(731, 0) : nullptr;
	Movement *movement = lender ? lender->getMovement(813) : nullptr;
	Statics *statics = lender ? lender->getStatic(77) : nullptr;

	if (!source || !movement || !statics) {
		debug("DT b2kunload hero: the scene has no such movement (%d %d %d)", source != nullptr, movement != nullptr, statics != nullptr);
		return;
	}

	game._hero = source;
	movement->_prevStatic = nullptr;
	Ani::addMovement(game._hero, movement);
	check.expect(game._hero->getMovement(813) == movement, "the hero has the movement");

	game._stage = 8;
	game._prevStage = 0;
	game._scene = game.sceneById(3180);
	game.unloadScene();

	check.expect(game._hero->getMovement(813) == nullptr, "the hero gave the movement back");
	check.expect(movement->_prevStatic == statics, "the movement starts at the statics of the lender");
	// the hero belongs to the library, the scene of the lake does not keep it
	lake->removeAni(source);
	game._hero = nullptr;

	// the scenes that the test loaded go
	game._stage = 1;
	game._prevStage = 0;
	game._scene = game.sceneById(1673);
	game.unloadScene();
}

// WatchSea_leave: what the sea view put aside comes back
void testSea(Game &game, Check &check) {
	Barmalei::Scene *scene = game.sceneById(1673);

	game._scene = scene;
	game._hero = Barmalei::takeFromScene(game, 429, 430);
	game._seaScene = scene;
	game._seaStatus = game._status;
	game._seaHandler = game._handler;
	game._seaView = Common::Rect(10, 20, 810, 500);
	game._seaMenuAllowed = false;
	game._menuAllowed = true;
	game._stageLoaded = false;
	game._scene = nullptr;
	game.leaveSea();

	check.expect(game._scene == scene, "the scene of the view is back");
	check.expect(g_ngi->_sceneRect == Common::Rect(10, 20, 810, 500), "the view is back");
	check.expect(game._seaScene == nullptr, "the view is not put aside any more");
	check.expect(game._stageLoaded && !game._menuAllowed, "the flags are back");
	check.expect(game._hero != nullptr, "the hero is there");

	// nothing is put aside: nothing happens
	game._scene = nullptr;
	game.leaveSea();
	check.expect(game._scene == nullptr, "no view, no change");

	// the hero belongs to the library, the scene does not keep it
	scene->removeAni(game._hero);
	game._hero = nullptr;
	game._menuAllowed = true;
}

// the stages through the machinery of the game: Stage_advance, the loading of the scenes
void testStages(Game &game, Check &check) {
	static const int stages[] = { 1, 2, 3, 4, 29, 28, 3, 6, 4, 3, 2, 1, 5, 1, 0, 1 };

	for (uint i = 0; i < ARRAYSIZE(stages); i++) {
		const int before = game._scene ? game._scene->_sceneId : 0;
		const int stage = stages[i];

		// the tunnel is entered with the exit code of the stage before
		if (stage == 6)
			game._exitCode = 0;

		game.advance(stage);
		ticks(game, 3);

		char name[64];

		snprintf(name, sizeof(name), "advance %d to stage %d", before, stage);

		const Common::Array<int> wanted = wantedScenes(stage);
		const Common::Array<int> loaded = loadedScenes();

		for (uint j = 0; j < loaded.size(); j++)
			check.expect(contains(wanted, loaded[j]), "a scene of the stage or of its neighbour only", loaded[j], stage);

		check.expect(game._scene != nullptr, "the stage has a scene", stage);
		check.expect(game._scene && game._scene->_sceneId == game._sceneOfStage, "the scene is the main scene of the stage", game._sceneOfStage);
		check.expect(g_ngi->_globalMessageQueueList->size() < 10, "no queues pile up", g_ngi->_globalMessageQueueList->size());

		debug("DT b2kunload %s: scene %d, %u scenes loaded", name, game._sceneOfStage, loaded.size());
	}
}

}

void selfTestB2kUnload() {
	Check check;
	Game *game = activeGame();

	if (!game || !game->_scene) {
		debug("DT b2kunload FAILED the game is not running");
		return;
	}

	// the stage 0 plays for some ticks
	check.expect(game->_stage == 0, "the game starts in the stage 0", game->_stage);
	check.expect(game->_scene->_sceneId == 1673, "the scene of the stage 0", game->_scene->_sceneId);

	if (check._failed) {
		debug("DT b2kunload needs the start of the stage 0 (-sc0 -i)");
		return;
	}

	ticks(*game, 5);
	debug("DT b2kunload sound lists: 429 %s, 1658 %s", game->_sound.list(429) ? "yes" : "no", game->_sound.list(1658) ? "yes" : "no");

	// the first step: the stage 1 by hand, what the lists keep and what goes
	{
		const Common::Array<int> before = loadedScenes();

		addLeftovers(*game);
		game->_stage = 1;
		game->_prevStage = 0;
		game->unloadScene();
		checkClean(*game, check, "stage 0 to 1", 1);

		const Common::Array<int> after = loadedScenes();

		for (uint i = 0; i < before.size(); i++) {
			const bool wanted = contains(wantedScenes(1), before[i]);

			check.expect(contains(after, before[i]) == wanted, "a scene stays only when the lists have it", before[i]);
		}

		check.expect(game->_scene && game->_scene->_sceneId == 1673, "the scene of the stage 0 is in the lists of the stage 0 that follows the stage 1");
		debug("DT b2kunload stage 0 to 1: %u scenes before, %u after", before.size(), after.size());
	}

	testAnis(*game, check);
	testHero(*game, check);
	testSea(*game, check);
	testStages(*game, check);
	testSections(*game, check);

	// the stage 1 plays and is looked at
	game->advance(1);
	ticks(*game, 5);
	game->onIdle(g_system->getMillis());
	testShotNow();

	debug("DT b2kunload checks %u failed %u", check._done, check._failed);
}

} // namespace DT
} // namespace NGI
