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

} // End of anonymous namespace

bool selfTestNbScenes6(const Common::String &tool) {
	if (tool == "nbrunqueue")
		testRunQueue();
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
