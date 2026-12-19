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
using Newbarmalei::Scene;

struct Checks {
	const char *_test;
	uint _checks = 0;
	uint _failed = 0;

	explicit Checks(const char *test) : _test(test) {}

	void check(bool ok, const char *what, int id) {
		_checks++;

		if (!ok) {
			_failed++;
			debug("DT %s missing %s %d", _test, what, id);
		}
	}
};

// the queues, animations and pictures that the code of a scene reads from the data of the scene
struct SceneNeeds {
	int _scene = 0;
	const int *_queues = nullptr;
	uint _queueCount = 0;
	const int *_queuesMore = nullptr;
	uint _moreCount = 0;
	const int *_anis = nullptr;
	uint _aniCount = 0;
	const int *_pictures = nullptr;
	uint _pictureCount = 0;
};

const int k159Queues[] = { 171, 1667, 1668, 1669, 1693, 1702, 1703, 1896 };
const int k159Anis[] = { 160, 560, 593, 803, 1671 };
const int k183Queues[] = { 198, 199 };
const int k183Anis[] = { 184, 185, 954, 7006 };
const int k702QueuesA[] = { 599, 740, 741, 742, 743, 745, 750, 755, 756, 793, 794, 795, 798, 805, 816, 818, 1977, 1998, 2029, 2039, 2092, 2099 };
const int k702QueuesB[] = { 2122, 2123, 2124, 2157, 2165, 2168, 2174, 2175, 2178, 2180, 2194, 2198, 2199, 2201, 2202, 2207, 2214, 2215, 2217, 4037, 4201 };
const int k702Anis[] = { 560, 593, 703, 730, 731, 792, 2018, 2023, 2145, 4014, 4018, 4107 };
const int k702Pictures[] = { 774, 775, 776, 797, 2094, 2143, 2146, 2147, 2148, 2150, 4087, 4109 };

void checkQueues(Checks &checks, Game &game, Scene *scene, const int *queues, uint count) {
	for (uint i = 0; i < count; i++) {
		// the queues of the library scene 429 and of the shore 2177 are read from those scenes
		Scene *owner = scene;

		if (queues[i] == 599 || queues[i] == 4201)
			owner = game.sceneById(429);
		else if (queues[i] == 2180 || queues[i] == 2194 || queues[i] == 2199 || queues[i] == 2201)
			owner = game.sceneById(2177);

		checks.check(owner && owner->queueById(queues[i]) != nullptr, "queue", queues[i]);
	}
}

void checkNeeds(Checks &checks, Game &game, const SceneNeeds &needs) {
	Scene *scene = game.sceneById(needs._scene);

	checks.check(scene != nullptr, "scene", needs._scene);

	if (!scene)
		return;

	checkQueues(checks, game, scene, needs._queues, needs._queueCount);
	checkQueues(checks, game, scene, needs._queuesMore, needs._moreCount);

	for (uint i = 0; i < needs._aniCount; i++)
		checks.check(scene->aniById(needs._anis[i], 0) != nullptr || game.sceneById(429)->aniById(needs._anis[i], 0) != nullptr, "animation", needs._anis[i]);

	for (uint i = 0; i < needs._pictureCount; i++)
		checks.check(scene->pictureById(needs._pictures[i], 0) != nullptr, "picture", needs._pictures[i]);
}

// the stage runs 1200 ticks, the mouse clicks the places in turn, the state is logged every 200
void playStage(Game &game, int stage, const char *name, const Common::Point *clicks, uint clickCount, const int *messages, uint messageCount) {
	uint failed = 0;

	game.changeStage(stage);

	for (int frame = 0; frame < 1200; frame++) {
		if (frame % 60 == 59 && clickCount) {
			const Common::Point place = clicks[(frame / 60) % clickCount];

			game._mouse = place;
			game.sendWindowInput(1001, place.x, place.y);
		}

		if (frame % 100 == 50 && messageCount)
			game.post(new Message(0, messages[(frame / 100) % messageCount], 0, 0, 1, 1, 0, 0, 0));

		game.tick();

		if (!game._scene || !game._hero) {
			failed++;

			break;
		}

		if (game._stage != stage) {
			debug("DT %s play frame %d the stage ended: stage %d", name, frame + 1, game._stage);

			break;
		}

		if (frame % 200 == 199) {
			const int movement = game._hero->currMovement() ? game._hero->currMovement()->_id : 0;
			const Common::Rect &view = g_ngi->_sceneRect;

			debug("DT %s play frame %d scene %d hero %d,%d movement %d view %d,%d", name, frame + 1, game._scene->_sceneId, game._hero->pivotX(),
				game._hero->pivotY(), movement, view.left, view.top);
		}
	}

	debug("DT %s play stage %d done failed %u", name, stage, failed);
}

void selfTestScene(const char *name, const SceneNeeds &needs, int stage) {
	Game *game = activeGame();

	if (!game) {
		debug("DT %s FAILED: no game", name);

		return;
	}

	Checks checks(name);

	game->changeStage(stage);
	checkNeeds(checks, *game, needs);
	debug("DT %s data checks %u failed %u", name, checks._checks, checks._failed);
}

void selfTestPlay(int stage, const char *name, const Common::Point *clicks, uint clickCount, const int *messages, uint messageCount) {
	Game *game = activeGame();

	if (!game) {
		debug("DT %s FAILED: no game", name);

		return;
	}

	playStage(*game, stage, name, clicks, clickCount, messages, messageCount);
}

} // End of anonymous namespace

bool selfTestNbScenes3(const Common::String &tool) {
	// the places that a player clicks: the ground, both sides, the compass places, the cliff
	static const Common::Point kClicks[] = { Common::Point(400, 400), Common::Point(250, 420), Common::Point(560, 440), Common::Point(100, 300), Common::Point(700, 300), Common::Point(300, 200), Common::Point(500, 200), Common::Point(400, 100) };
	// 2100 turns the mouse on
	static const int kMessages[] = { 2100 };
	SceneNeeds needs159;
	SceneNeeds needs183;
	SceneNeeds needs702;

	needs159._scene = 159;
	needs159._queues = k159Queues;
	needs159._queueCount = ARRAYSIZE(k159Queues);
	needs159._anis = k159Anis;
	needs159._aniCount = ARRAYSIZE(k159Anis);
	needs183._scene = 183;
	needs183._queues = k183Queues;
	needs183._queueCount = ARRAYSIZE(k183Queues);
	needs183._anis = k183Anis;
	needs183._aniCount = ARRAYSIZE(k183Anis);
	needs702._scene = 702;
	needs702._queues = k702QueuesA;
	needs702._queueCount = ARRAYSIZE(k702QueuesA);
	needs702._queuesMore = k702QueuesB;
	needs702._moreCount = ARRAYSIZE(k702QueuesB);
	needs702._anis = k702Anis;
	needs702._aniCount = ARRAYSIZE(k702Anis);
	needs702._pictures = k702Pictures;
	needs702._pictureCount = ARRAYSIZE(k702Pictures);

	if (tool == "nb159")
		selfTestScene("nb159", needs159, 5);
	else if (tool == "nb159play")
		selfTestPlay(5, "nb159", kClicks, ARRAYSIZE(kClicks), nullptr, 0);
	else if (tool == "nb183")
		selfTestScene("nb183", needs183, 6);
	else if (tool == "nb183play")
		selfTestPlay(6, "nb183", kClicks, ARRAYSIZE(kClicks), nullptr, 0);
	else if (tool == "nb702")
		selfTestScene("nb702", needs702, 12);
	else if (tool == "nb702play12")
		selfTestPlay(12, "nb702s12", kClicks, ARRAYSIZE(kClicks), kMessages, ARRAYSIZE(kMessages));
	else if (tool == "nb702play13")
		selfTestPlay(13, "nb702s13", kClicks, ARRAYSIZE(kClicks), kMessages, ARRAYSIZE(kMessages));
	else if (tool == "nb702play21")
		selfTestPlay(21, "nb702s21", kClicks, ARRAYSIZE(kClicks), kMessages, ARRAYSIZE(kMessages));
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
