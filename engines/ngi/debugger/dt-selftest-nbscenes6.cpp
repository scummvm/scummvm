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
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;

int staticsIndex(AniObject *ani, Statics *statics) {
	for (uint i = 0; i < ani->_staticsList.size(); i++) {
		if (ani->_staticsList[i] == statics)
			return i;
	}

	return -1;
}

Common::String pathText(MessageQueue *queue) {
	Common::String text;

	for (uint i = 0; i < queue->getCount(); i++) {
		Command *command = queue->getCommandByIndex(i);

		if (command->_cmd == 1)
			text += Common::String::format("%s%d", text.empty() ? "" : ",", command->_messageNum);
		else
			text += Common::String::format("%s[%d:%d,%d,%d,%d]", text.empty() ? "" : ",", command->_messageNum, command->_x, command->_y, command->_z, command->_wait);
	}

	return text;
}

// dttest=nbrunqueue: the graph of every animation object and the queues of makeRunQueue
void testRunQueue() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!game || !loader || !loader->_gameProject) {
		debug("DT nbrunqueue FAILED: no game");

		return;
	}

	uint queues = 0;

	game->dropQueues();

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;

		if (!loader->loadScene(id))
			continue;

		SceneTag *tag = nullptr;
		loader->getSceneTagBySceneId(id, &tag);
		NGI::Scene *scene = tag->_scene;

		for (uint a = 0; a < scene->_aniObjects.size(); a++) {
			AniObject *ani = static_cast<AniObject *>(scene->_aniObjects[a]);

			if (ani->_movements.size() < 2 || ani->_staticsList.size() < 2)
				continue;

			debug("DT rq ani %d %d movements %u statics %u", id, ani->_id, ani->_movements.size(), ani->_staticsList.size());

			for (uint s = 0; s < ani->_staticsList.size(); s++) {
				const Common::Point point = ani->_staticsList[s]->getSomeXY();

				debug("DT rq st %d %d %u %d %d %d", id, ani->_id, s, static_cast<int16>(ani->_staticsList[s]->_id), point.x, point.y);
			}

			for (uint m = 0; m < ani->_movements.size(); m++) {
				Movement *movement = ani->_movements[m];
				const Common::Point offset = Newbarmalei::Ani::originOffset(movement, false, false);
				int mirror = 0;

				if (movement->_currMovement)
					mirror = static_cast<uint16>(movement->_currMovement->_id);

				debug("DT rq mv %d %d %u %d %d %d %d %d %d %u %d %d %d %d", id, ani->_id, m, static_cast<uint16>(movement->_id),
					staticsIndex(ani, movement->_prevStatic), staticsIndex(ani, movement->_nextStatic), movement->_link, mirror,
					movement->_flipFlag, movement->_phases.size(), offset.x, offset.y, movement->_prevStepX, movement->_prevStepY);
			}

			const uint count = ani->_staticsList.size();

			// no cycle: every pair of statics
			for (uint s = 0; s < count; s++) {
				for (uint e = 0; e < count; e++) {
					if (s == e)
						continue;

					Newbarmalei::Ani::reset(ani);
					ani->setCurStatics(ani->_staticsList[s]);

					uint16 cycle[1] = { 0 };
					MessageQueue *queue = Newbarmalei::Ani::makeRunQueue(ani, 100, 100, 1, cycle, static_cast<int16>(ani->_staticsList[e]->_id), false,
						static_cast<int16>(ani->_staticsList[s]->_id), 100, 100, false);

					debug("DT rq run %d %d none %d %d : %s", id, ani->_id, s, e, queue ? pathText(queue).c_str() : "null");
					queues++;

					delete queue;
				}
			}

			// a cycle of one movement that ends where it starts, the target to the right and to the left
			uint cycles = 0;

			for (uint m = 0; m < ani->_movements.size() && cycles < 3; m++) {
				Movement *movement = ani->_movements[m];

				if (!movement->_prevStatic || movement->_prevStatic != movement->_nextStatic || movement->_currMovement)
					continue;

				cycles++;

				const int cycleIndex = staticsIndex(ani, movement->_prevStatic);

				for (uint e = 0; e < count; e++) {
					for (int side = -1; side <= 1; side += 2) {
						for (int distance = 300; distance <= 900; distance += 600) {
							for (int vertical = 0; vertical < 2; vertical++) {
								Newbarmalei::Ani::reset(ani);
								ani->setCurStatics(ani->_staticsList[cycleIndex]);

								uint16 cycle[1] = { static_cast<uint16>(movement->_id) };
								MessageQueue *queue = Newbarmalei::Ani::makeRunQueue(ani, 500 + side * distance, 500 + side * distance, 1, cycle,
									static_cast<int16>(ani->_staticsList[e]->_id), vertical != 0, static_cast<int16>(ani->_staticsList[cycleIndex]->_id), 500, 500, false);

								debug("DT rq run %d %d cycle %d %d %d %d %d : %s", id, ani->_id, movement->_id, cycleIndex, e, side * distance, vertical,
									queue ? pathText(queue).c_str() : "null");
								queues++;

								delete queue;
							}
						}
					}
				}
			}

			Newbarmalei::Ani::reset(ani);
		}

		delete tag->_scene;
		tag->_scene = nullptr;
		tag->_initialized = false;
	}

	// the loop freed the scenes of the game too
	game->_scene = nullptr;
	game->_status = nullptr;

	debug("DT nbrunqueue queues %u", queues);
}

// the tables of the scene 441 as they are in the data of the exe (unk_4E0C08 and the others)
const uint16 kBorrowStatics[9] = { 317, 16701, 212, 16596, 215, 312, 111, 16495, 0 };
const uint16 kBorrowMovements[23] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 1031, 254, 109, 255, 1257, 1141, 625, 596, 0
};
const uint16 kBorrowPrev[22] = { 16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 77, 16461, 0, 0, 77, 16461, 0, 16461 };
const uint16 kBorrowNext[22] = { 0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 77, 0, 0, 0, 0, 0, 0, 0 };

// the count of the cases and of the failed ones
struct Check {
	uint _cases = 0;
	uint _failed = 0;

	void expect(bool ok, const char *what, int a = 0, int b = 0) {
		_cases++;

		if (!ok) {
			_failed++;
			debug("DT nb441 FAILED %s %d %d", what, a, b);
		}
	}
};

// dttest=nb441: the state that Scene0441_init (42AAF0) leaves, checked against the original
void testScene441() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	Check check;

	if (!game || !game->_scene || game->_scene->_sceneId != 441) {
		debug("DT nb441 FAILED: the scene 441 is not running");

		return;
	}

	Newbarmalei::Scene *scene = game->_scene;

	AniObject *hero = scene->aniById(463, 0);

	check.expect(hero && hero == game->_hero, "hero is the animation 463");

	for (int i = 0; i < 5; i++) {
		AniObject *kitten = scene->aniById(444, i);

		check.expect(kitten != nullptr, "kitten exists", i);

		if (!kitten)
			continue;

		check.expect(kitten->_copyId == i, "copy number", i, kitten->_copyId);

		if (i)
			check.expect(static_cast<int>(kitten->_z) == 50, "kitten z", i, static_cast<int>(kitten->_z));
	}

	check.expect(scene->aniById(442, 0) && scene->aniById(442, 0)->_shadowsOn == 0, "Pan shadow");
	check.expect(scene->aniById(443, 0) && scene->aniById(443, 0)->_shadowsOn == 0, "tail shadow");
	check.expect(scene->aniById(444, 0) && scene->aniById(444, 0)->_shadowsOn == 470, "kitten shadow");

	const int libraryIds[4] = { 560, 593, 1163, 282 };

	for (int i = 0; i < 4; i++)
		check.expect(scene->aniById(libraryIds[i], 0) != nullptr, "animation of the library scene", libraryIds[i]);

	for (int i = 0; i < 3; i++) {
		AniObject *ani = scene->aniById(libraryIds[i], 0);

		check.expect(ani && ani->_callback1 == nullptr, "callback of the library animation", libraryIds[i]);
	}

	if (hero) {
		for (int i = 0; kBorrowStatics[i]; i++)
			check.expect(hero->getStatic(kBorrowStatics[i]) != nullptr, "borrowed statics", kBorrowStatics[i]);

		for (int i = 0; kBorrowMovements[i]; i++) {
			Movement *movement = hero->getMovement(kBorrowMovements[i]);

			check.expect(movement != nullptr, "borrowed movement", kBorrowMovements[i]);

			if (!movement)
				continue;

			if (kBorrowPrev[i])
				check.expect(movement->_prevStatic && static_cast<uint16>(movement->_prevStatic->_id) == kBorrowPrev[i], "previous statics", kBorrowMovements[i]);

			if (kBorrowNext[i])
				check.expect(movement->_nextStatic && static_cast<uint16>(movement->_nextStatic->_id) == kBorrowNext[i], "next statics", kBorrowMovements[i]);
		}

		check.expect(hero->getMovement(500) && hero->getMovement(500)->_link == 0, "link of the movement 500");
		check.expect(hero->getMovement(501) && hero->getMovement(501)->_link == 0, "link of the movement 501");
	}

	check.expect(game->_handler != nullptr, "handler is set");
	check.expect(game->_ambientCount == 10 && game->_ambientList && game->_ambientList[0] == 1654 && game->_ambientList[9] == 1819, "ambient list");
	check.expect(game->_scrollStep == 4, "scroll step", game->_scrollStep);
	check.expect(game->_scrollLimits._left == 50 && game->_scrollLimits._right == 1300, "scroll limits", game->_scrollLimits._left, game->_scrollLimits._right);
	check.expect(game->_status == nullptr, "status scene is cleared after the setup");

	// the timers 2102 of the kittens, Pan and the flower: 45, 45 and 100 ticks of 1008
	const int parents[3] = { 444, 442, 1163 };
	const int limits[3] = { 45, 45, 100 };
	int found = 0;

	for (uint i = 0; i < game->_timedCommands.size(); i++) {
		TimedCommand *command = game->_timedCommands[i];

		if (!command->_message || command->_message->_cmd != 2102)
			continue;

		check.expect(command->_trigger == 1008, "timer trigger", command->_trigger);

		for (int j = 0; j < 3; j++) {
			if ((command->_message->_parentId & 0xFFFF) == parents[j]) {
				check.expect(command->_limit == limits[j], "timer limit", parents[j], command->_limit);
				found++;
			}
		}
	}

	check.expect(found == 3, "three timers", found);

	debug("DT nb441 cases %u failed %u", check._cases, check._failed);
}

} // End of anonymous namespace

bool selfTestNbScenes6(const Common::String &tool) {
	if (tool == "nbrunqueue")
		testRunQueue();
	else if (tool == "nb441")
		testScene441();
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
