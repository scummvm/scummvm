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
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0009.h"

namespace NGI {
namespace DT {

namespace {

struct Counter {
	uint _checks = 0;
	uint _failed = 0;
	const char *_name;

	explicit Counter(const char *name) : _name(name) {
	}

	void expect(bool condition, const char *what) {
		_checks++;

		if (!condition) {
			_failed++;
			debug("DT %s FAILED: %s", _name, what);
		}
	}

	void report() const {
		debug("DT %s checks %u failed %u", _name, _checks, _failed);
	}
};

void post(Newbarmalei::Game &game, int parent, int kind, int x = 0, int y = 0, int z = 0) {
	game.post(new Message(parent, kind, x, y, z, 1, 0, 0, 0));
}

Common::String queueText(int id) {
	MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(id);

	if (!queue)
		return "gone";

	Common::String text;

	for (uint i = 0; i < queue->getCount(); i++) {
		Command *command = queue->getCommandByIndex(i);

		text += Common::String::format("%s%d:%d", i ? "," : "", command->_cmd, command->_messageNum);
	}

	return text;
}

Common::String aniText(AniObject *ani) {
	if (!ani)
		return "none";

	Movement *movement = ani->currMovement();
	Statics *statics = ani->currStatics();

	return Common::String::format("at %d,%d z %d mov %d st %d queue %d", ani->pivotX(), ani->pivotY(), static_cast<int>(ani->_z),
		movement ? static_cast<uint16>(movement->_id) : -1, statics ? static_cast<uint16>(statics->_id) : -1, ani->_messageQueueId);
}

// dttest=nb208@FRAME with switches=sc8: the messages arrive one by one and the state is read
void testScene208() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	Counter check("nb208");

	if (!game || !game->_scene || !game->_hero) {
		debug("DT nb208 FAILED: no game");

		return;
	}

	Newbarmalei::Scene *scene = game->_scene;
	AniObject *hero = game->_hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	check.expect(scene->_sceneId == 208, "the scene is 208");
	check.expect(hero->_id == 306, "the hero is the animation 306");

	AniObject *parrot = scene->aniById(560, 0);
	AniObject *pursuer = scene->aniById(249, 0);
	AniObject *lion = scene->aniById(209, 0);

	check.expect(parrot && pursuer && lion, "the parrot, the pursuer and the lion are in the scene");

	if (!parrot || !pursuer || !lion) {
		check.report();

		return;
	}

	debug("DT nb208 start hero %s parrot %s pursuer %s view %d,%d", aniText(hero).c_str(), aniText(parrot).c_str(), aniText(pursuer).c_str(), view.left, view.top);

	// 359 sets the depth of the pursuer; the hero in the movement 238 stands in front of everything
	post(*game, 249, 359, 0, 0, 77);
	check.expect(static_cast<int>(pursuer->_z) == 77, "359 sets the depth of the pursuer");

	post(*game, 306, 359, 0, 0, 55);

	Movement *movement = hero->currMovement();

	check.expect(static_cast<int>(hero->_z) == (movement && static_cast<uint16>(movement->_id) == 238 ? 260 : 55), "359 sets the depth of the hero");

	// 361 sets the step of an animation
	post(*game, 560, 361, 7, -3, 600);
	debug("DT nb208 361 parrot %s", aniText(parrot).c_str());

	// the input is on and the animals are active: a click far to the right and one near a hiding place
	post(*game, 0, 360, 0, 0, 1);
	post(*game, 0, 376, 0, 0, 1);
	Newbarmalei::Ani::queueMessageQueue(hero, nullptr);

	const int clicks[3] = {700, 1000, 1300};

	for (int i = 0; i < 3; i++) {
		post(*game, 0, 1001, clicks[i] - view.left, 250);
		debug("DT nb208 click %d hero %s queue %s", clicks[i], aniText(hero).c_str(), hero->_messageQueueId ? queueText(hero->_messageQueueId).c_str() : "none");
		Newbarmalei::Ani::queueMessageQueue(hero, nullptr);
	}

	// the parrot is asked to fly in from the right and from the left
	for (int z = 1; z <= 2; z++) {
		Newbarmalei::Ani::queueMessageQueue(parrot, nullptr);
		post(*game, 560, 2102, 0, 0, z);
		debug("DT nb208 parrot %d %s queue %s", z, aniText(parrot).c_str(), parrot->_messageQueueId ? queueText(parrot->_messageQueueId).c_str() : "none");
		check.expect(parrot->_messageQueueId != 0, "2102 gives the parrot a queue");
	}

	// the timer of the lion starts its reaction when it stands
	Newbarmalei::Ani::queueMessageQueue(lion, nullptr);
	post(*game, 209, 2102);
	debug("DT nb208 lion %s", aniText(lion).c_str());

	// the pursuer reacts to 520 and to 608
	Newbarmalei::Ani::queueMessageQueue(pursuer, nullptr);
	post(*game, 0, 520);
	check.expect(pursuer->_messageQueueId != 0, "520 gives the pursuer a queue");
	debug("DT nb208 520 pursuer %s queue %s", aniText(pursuer).c_str(), pursuer->_messageQueueId ? queueText(pursuer->_messageQueueId).c_str() : "none");

	// the restart after the lives are used up puts the parrot back
	post(*game, 0, 130, 0, 0, 2);
	debug("DT nb208 restart parrot %s hero %s view %d,%d", aniText(parrot).c_str(), aniText(hero).c_str(), view.left, view.top);
	check.expect(parrot->pivotX() == 1735 && parrot->pivotY() == 400, "130 puts the parrot at its start");

	check.report();
}

// dttest=nb9@FRAME with switches=sc1: the flight of the plane
void testScene9() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	Counter check("nb9");

	if (!game || !game->_scene || !game->_hero) {
		debug("DT nb9 FAILED: no game");

		return;
	}

	Newbarmalei::Scene *scene = game->_scene;
	AniObject *plane = game->_hero;

	check.expect(scene->_sceneId == 9, "the scene is 9");
	debug("DT nb9 start plane %s clouds %u", aniText(plane).c_str(), Newbarmalei::flight()._clouds.size());

	const int keys[4] = {1002, 1003, 1001, 1008};

	for (int i = 0; i < 4; i++) {
		post(*game, 0, keys[i], 400, 300);
		debug("DT nb9 message %d plane %s scroll %d,%d", keys[i], aniText(plane).c_str(), Newbarmalei::flight()._scrollDx, Newbarmalei::flight()._scrollDy);
	}

	for (int i = 0; i < 20; i++)
		post(*game, 0, 1008);

	debug("DT nb9 after 20 ticks plane %s clouds %u", aniText(plane).c_str(), Newbarmalei::flight()._clouds.size());
	check.expect(game->_scene->_sceneId == 9, "the flight goes on");
	check.report();
}

// dttest=nb83@FRAME with switches=sc18: the fall of the boy
void testScene83() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	Counter check("nb83");

	if (!game || !game->_scene || !game->_hero) {
		debug("DT nb83 FAILED: no game");

		return;
	}

	Newbarmalei::Scene *scene = game->_scene;
	AniObject *boy = game->_hero;

	check.expect(scene->_sceneId == 83, "the scene is 83");
	debug("DT nb83 start boy %s", aniText(boy).c_str());

	const int mouse[3][2] = {{100, 200}, {700, 200}, {400, 100}};

	for (int i = 0; i < 3; i++) {
		post(*game, 0, 1001, mouse[i][0], mouse[i][1]);

		for (int tick = 0; tick < 10; tick++)
			post(*game, 0, 1008);

		debug("DT nb83 steer %d,%d boy %s", mouse[i][0], mouse[i][1], aniText(boy).c_str());
	}

	check.expect(game->_scene->_sceneId == 83, "the fall goes on");
	check.report();
}

} // End of anonymous namespace

bool selfTestNbScenes4(const Common::String &tool) {
	if (tool == "nb208")
		testScene208();
	else if (tool == "nb9")
		testScene9();
	else if (tool == "nb83")
		testScene83();
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
