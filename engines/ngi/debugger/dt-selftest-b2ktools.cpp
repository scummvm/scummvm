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
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/statusbar.h"
#include "ngi/adv/barmalei2000/stagetools.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;

struct Check {
	uint _cases = 0;
	uint _failed = 0;

	void expect(bool ok, const char *what, int a = 0, int b = 0) {
		_cases++;

		if (!ok) {
			_failed++;
			debug("DT b2kstagetools FAILED %s %d %d", what, a, b);
		}
	}
};

// the queues of the global list that carry the id of a queue of the library scene
int liveQueues(int id) {
	int count = 0;

	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_id == id)
			count++;
	}

	return count;
}

// the hero stands at the point and looks the way of the statics (77 right, 16461 left)
void placeHero(AniObject *hero, int x, int y, int staticsId) {
	hero->setCurMovement(nullptr);
	hero->setCurStatics(hero->getStatic(staticsId));
	hero->setPos(x, y);
}

// Scene_exitDirection (455450): the edges are 50 beyond the picture
void testExitDirection(Game &game, Check &check, const char *name) {
	AniObject *hero = game._hero;
	const int width = Barmalei::backgroundWidth(game._scene);
	const uint16 ids[3] = { 1, 2, 3 };
	const int gate[3] = { 1, 1, 1 };

	check.expect(hero->getStatic(77) && hero->getStatic(16461), "hero has the statics 77 and 16461", 0, 0);
	check.expect(width > 0, name, width);

	struct Case {
		int _x;
		int _statics;
		int _expected;
	} cases[] = {
		{ -51, 16461, 1 },
		{ -51, 77, 0 },
		{ -50, 16461, 0 },
		{ -500, 16461, 1 },
		{ 100, 16461, 0 },
		{ 100, 77, 0 },
		{ width + 51, 77, 2 },
		{ width + 51, 16461, 0 },
		{ width + 50, 77, 0 },
		{ width + 800, 77, 2 }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		game._parrot.setSpeechList(3, ids, gate);
		placeHero(hero, cases[i]._x, 300, cases[i]._statics);
		check.expect(hero->pivotX() == cases[i]._x, "hero stands at the point", cases[i]._x, hero->pivotX());

		const int result = exitDirection(game);

		check.expect(result == cases[i]._expected, "exitDirection", i, result);
		check.expect(game._parrot.speechCount() == (cases[i]._expected ? 0 : 3), "speech list of the parrot after the exit", i, game._parrot.speechCount());
	}
}

// Scene_chooseEdgeCursor (428B80): the cursor kind for the point and the edges of the view
void testEdgeCursor(Game &game, Check &check) {
	const Common::Rect saved = g_ngi->_sceneRect;
	const int savedLeft = game._scrollLimits._left;
	const int savedRight = game._scrollLimits._right;

	struct Case {
		int _viewLeft;
		int _limitLeft;
		int _limitRight;
		int _x;
		int _y;
		int _expected;
	} cases[] = {
		// the view is 800 wide: right = left + 799
		{ 100, 50, 1500, 120, 100, Barmalei::kCursorLeft },
		{ 100, 50, 1500, 249, 100, Barmalei::kCursorLeft },
		{ 100, 50, 1500, 250, 100, Barmalei::kCursorPointer },
		{ 100, 50, 1500, 500, 100, Barmalei::kCursorPointer },
		{ 100, 50, 1500, 749, 100, Barmalei::kCursorPointer },
		{ 100, 50, 1500, 750, 100, Barmalei::kCursorRight },
		{ 100, 50, 800, 800, 100, Barmalei::kCursorPointer },
		{ 100, 50, 899, 800, 100, Barmalei::kCursorRight },
		{ 40, 50, 1500, 120, 100, Barmalei::kCursorPointer },
		{ 40, 50, 1500, 800, 100, Barmalei::kCursorRight },
		{ 100, 50, 1500, 500, 520, Barmalei::kCursorPointer }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		g_ngi->_sceneRect.left = cases[i]._viewLeft;
		g_ngi->_sceneRect.right = cases[i]._viewLeft + 799;
		g_ngi->_sceneRect.top = 0;
		g_ngi->_sceneRect.bottom = 479;
		game._scrollLimits._left = cases[i]._limitLeft;
		game._scrollLimits._right = cases[i]._limitRight;

		const int result = edgeCursor(game, cases[i]._x, cases[i]._y);

		check.expect(result == cases[i]._expected, "edgeCursor", i, result);
	}

	g_ngi->_sceneRect = saved;
	game._scrollLimits._left = savedLeft;
	game._scrollLimits._right = savedRight;
}

// Cursor_forHeldItem (456ED0), Inventory_getHeld: nothing is held after the start
void testHeldItem(Game &game, Check &check) {
	check.expect(heldItemId(game) == 0, "no held item id", heldItemId(game));
	check.expect(heldItemCursor(game) == Barmalei::kCursorPointer, "pointer without a held item", heldItemCursor(game));
}

// Hero_useHeldItem (455600): the queue of the item goes to the hero, the id of some by facing
void testUseHeldItem(Game &game, Check &check) {
	Barmalei::Scene *library = game.sceneById(429);
	AniObject *hero = game._hero;
	StageVars &vars = stageVars();

	check.expect(library && library->queueById(2912) && library->queueById(2912)->_id == 2912, "queue ids of the library scene are the data ids");

	if (!library)
		return;

	// no held item, an item that has no use
	hero->_animExFlag = 99;
	useHeldItem(game, 0);
	useHeldItem(game, 4000);
	check.expect(hero->_animExFlag == 99, "no item, no queue");

	// the gift: counts from 8014 to 8017 and stays there
	placeHero(hero, 300, 300, 77);
	check.expect(vars._giftLine == 8014, "gift line at the start", vars._giftLine);

	const int expected[5] = { 8015, 8016, 8017, 8017, 8017 };

	for (int i = 0; i < 5; i++) {
		hero->_animExFlag = 99;
		useHeldItem(game, 3451);
		check.expect(vars._giftLine == expected[i], "gift line", i, vars._giftLine);
		check.expect(hero->_animExFlag == 0, "the gift queue goes to the hero", i, hero->_animExFlag);
	}

	vars._giftLine = 8014;

	// 3492 outside the scene 183: 3496 facing right, 3497 left, z of the command 8 in 8061 to 8063
	const int facing[2] = { 77, 16461 };
	const int queues[2] = { 3496, 3497 };

	for (int i = 0; i < 2; i++) {
		MessageQueue *a = library->queueById(3496);
		MessageQueue *b = library->queueById(3497);

		check.expect(a && b && a->getCommandByIndex(8) && b->getCommandByIndex(8), "queues 3496 and 3497 have the command 8");

		if (!a || !b || !a->getCommandByIndex(8) || !b->getCommandByIndex(8))
			continue;

		a->getCommandByIndex(8)->_z = 0;
		b->getCommandByIndex(8)->_z = 0;
		placeHero(hero, 300, 300, facing[i]);
		hero->_animExFlag = 99;
		useHeldItem(game, 3492);

		MessageQueue *used = library->queueById(queues[i]);
		MessageQueue *other = library->queueById(queues[1 - i]);
		const int z = used->getCommandByIndex(8)->_z;

		check.expect(z >= 8061 && z <= 8063, "command 8 of the queue of 3492 carries the line", queues[i], z);
		check.expect(other->getCommandByIndex(8)->_z == 0, "the other queue of 3492 stays", queues[1 - i]);
		check.expect(hero->_animExFlag == 0, "3492 queue goes to the hero", i);
	}

	// 3918 and 3922: nothing in the scenes 183, 2886, 2887, 2917, 3242, 3290, 3403
	const int sceneId = game._scene->_sceneId;
	const bool excluded = sceneId == 183 || sceneId == 2886 || sceneId == 2887 || sceneId == 2917 || sceneId == 3242 || sceneId == 3290 || sceneId == 3403;

	for (int i = 0; i < 2; i++) {
		hero->_animExFlag = 99;
		placeHero(hero, 300, 300, 77);
		useHeldItem(game, i ? 3922 : 3918);
		check.expect((hero->_animExFlag == 0) == !excluded, "3918, 3922 by scene", i, sceneId);
	}

	// 4306 is used everywhere
	hero->_animExFlag = 99;
	useHeldItem(game, 4306);
	check.expect(hero->_animExFlag == 0, "4306 queue goes to the hero");
}

// Stage_boyMovementEnd (4563C0): the movement of the hero starts what follows it
void testBoyMovementEnd(Game &game, Check &check) {
	Barmalei::Scene *library = game.sceneById(429);
	AniObject *hero = game._hero;
	StageVars &vars = stageVars();

	if (!library)
		return;

	const int hx = 400;
	const int hy = 350;

	placeHero(hero, hx, hy, 77);

	// 2260 and 2261: the flower 2258 flies from the hero, the queue 830 (831) gets the place
	const int movements[2] = { 2260, 2261 };
	const int queues[2] = { 830, 831 };
	const int dx[2] = { 60, -60 };

	check.expect(aniOrLibrary(game, 2258) != nullptr, "the flower 2258 joins the scene");

	for (int i = 0; i < 2; i++) {
		Movement *movement = hero->getMovement(movements[i]);

		check.expect(movement != nullptr, "the hero has the movement", movements[i]);

		if (!movement)
			continue;

		vars._boyBusy = false;
		vars._flowerState = 0;
		hero->setCurMovement(movement);
		boyMovementEnd(game);

		MessageQueue *queue = library->queueById(queues[i]);

		check.expect(queue && queue->getCommandByIndex(0) && queue->getCommandByIndex(0)->_x == hx + dx[i] && queue->getCommandByIndex(0)->_y == hy - 60, "flower queue place", queues[i]);
		check.expect(vars._boyBusy && vars._flowerState == 1, "flower variables", movements[i]);
	}

	// 1988, 4318, 4474: the animation 2018 is placed at the hero, z 46, shadow of the movement 4311
	const int pickups[3] = { 1988, 4318, 4474 };

	for (int i = 0; i < 3; i++) {
		Movement *movement = hero->getMovement(pickups[i]);

		check.expect(movement != nullptr, "the hero has the movement", pickups[i]);

		if (!movement)
			continue;

		AniObject *item = aniOrLibrary(game, 2018);

		check.expect(item != nullptr, "the animation 2018 joins the scene");

		if (!item)
			continue;

		item->_z = 0;
		hero->setCurMovement(movement);
		boyMovementEnd(game);
		check.expect(static_cast<int>(item->_z) == 46, "z of the animation 2018", pickups[i], static_cast<int>(item->_z));
		check.expect(item->pivotX() == hx + (pickups[i] == 1988 ? 32 : -31), "x of the animation 2018", pickups[i], item->pivotX());
		check.expect(item->pivotY() == hy + 52, "y of the animation 2018", pickups[i], item->pivotY());
	}

	// 0x113B to 0x113E: Stage_spawnHelperAni with the queue and the place
	const int spawns[4][5] = {
		{ 0x113B, 0x113F, 0x1147, 126, -70 },
		{ 0x113C, 0x113F, 0x1148, -126, -70 },
		{ 0x113D, 0x1140, 4421, 126, -71 },
		{ 0x113E, 0x1140, 4422, -126, -71 }
	};

	for (int i = 0; i < 4; i++) {
		Movement *movement = hero->getMovement(spawns[i][0]);

		check.expect(movement != nullptr, "the hero has the movement", spawns[i][0]);

		if (!movement)
			continue;

		MessageQueue *queue = library->queueById(spawns[i][2]);

		check.expect(queue && queue->getCommandByIndex(0), "helper queue exists", spawns[i][2]);

		if (!queue || !queue->getCommandByIndex(0))
			continue;

		queue->getCommandByIndex(0)->_x = 0;
		queue->getCommandByIndex(0)->_y = 0;
		hero->setCurMovement(movement);
		boyMovementEnd(game);
		check.expect(queue->getCommandByIndex(0)->_x == hx + spawns[i][3] && queue->getCommandByIndex(0)->_y == hy + spawns[i][4], "helper queue place", spawns[i][2]);
		check.expect(aniOf(game, spawns[i][1]) != nullptr, "the helper animation joined the scene", spawns[i][1]);
	}

	// another movement: nothing happens
	const int handled[] = { 2260, 2261, 1988, 4318, 4474, 0x113B, 0x113C, 0x113D, 0x113E };
	int other = 0;

	for (uint i = 0; i < hero->_movements.size() && !other; i++) {
		const int id = hero->_movements[i]->_id & 0xFFFF;
		bool known = false;

		for (uint j = 0; j < ARRAYSIZE(handled); j++)
			known = known || handled[j] == id;

		if (!known)
			other = id;
	}

	vars._boyBusy = false;
	vars._flowerState = 0;
	hero->setCurMovement(other ? hero->getMovement(other) : nullptr);
	boyMovementEnd(game);
	check.expect(!vars._boyBusy && !vars._flowerState, "other movements do nothing", other);
	hero->setCurMovement(nullptr);
}

// Stage_parrotPickup (456210), Stage_parrotItemQueue (456950)
void testParrotHelpers(Game &game, Check &check) {
	AniObject *parrot = aniOrLibrary(game, 2018);

	check.expect(parrot != nullptr, "the animation 2018 is there");

	if (!parrot)
		return;

	// the pickup brings the animation 4310 into the scene
	parrot->setPos(500, 300);
	Ani::queueMessageQueue(parrot, nullptr);
	parrotPickup(game);
	check.expect(aniOf(game, 4310) != nullptr, "the animation 4310 joins the scene");
	// the item 5 is taken: state 0, then added (owned)
	check.expect(game._statusBar->_inventory->itemState(5) == 1, "item 5 state after the pickup", game._statusBar->_inventory->itemState(5));

	// the queue 4312 (4313) plays only when 2018 stands in the statics 77 and is not moving
	Barmalei::Scene *library = game.sceneById(429);

	check.expect(library->queueById(4312) && library->queueById(4313), "queues 4312 and 4313 exist");

	for (int i = 0; i < 2; i++) {
		const int id = 4312 + i;

		parrot->setCurMovement(nullptr);
		parrot->setCurStatics(parrot->getStatic(77));
		parrot->_flags |= 1;

		int before = liveQueues(id);

		parrotItemQueue(game, i != 0);
		check.expect(liveQueues(id) == before, "no queue while 2018 moves", id);

		parrot->_flags &= ~1;
		before = liveQueues(id);
		parrotItemQueue(game, i != 0);
		check.expect(liveQueues(id) == before + 1, "queue of 2018 runs", id, liveQueues(id) - before);
	}
}

// Parrot_randomIdleMessage (42F580): the message goes to the global handler, a timer counts it
void testAmbient(Game &game, Check &check) {
	StageVars &vars = stageVars();
	static const uint16 kinds[1] = { 9999 };
	TimedCommand *timer = game.addTimedCommand(new Message(0, 2102, 0, 0, 0, 1, 0, 0, 0), 1000000, 9999, false, 0);

	timer->start();

	vars._ambientChance = 1;
	setAmbientMessages(nullptr, 1);
	playAmbientMessage(game);
	check.expect(timer->_counter == 0, "no list, no message", timer->_counter);

	setAmbientMessages(kinds, 0);
	playAmbientMessage(game);
	check.expect(timer->_counter == 0, "no count, no message", timer->_counter);

	setAmbientMessages(kinds, 1);

	for (int i = 1; i <= 3; i++) {
		playAmbientMessage(game);
		check.expect(timer->_counter == i, "chance 1: the message goes out", i, timer->_counter);
	}

	// a chance of 1 in 32768 sends (almost) nothing in a few calls
	vars._ambientChance = 32768;

	int sent = 0;

	for (int i = 0; i < 20; i++) {
		const int before = timer->_counter;

		playAmbientMessage(game);

		if (timer->_counter != before)
			sent++;
	}

	check.expect(sent <= 1, "chance 32768 sends (almost) nothing", sent);
	timer->stop();
	vars._ambientChance = 5;
	setAmbientMessages(kinds, 1);
	resetAmbientMessages();
	check.expect(vars._ambientChance == 90 && vars._ambientCount == 0, "reset of the ambient messages", vars._ambientChance, vars._ambientCount);
	setAmbientMessages(nullptr, 0);
}

// Scene2917_setupScene (406E40): the pictures follow the items of the inventory
void testScene2917(Game &game, Check &check) {
	Barmalei::Scene *scene = game.sceneById(2917);

	check.expect(scene != nullptr, "scene 2917 loads");

	if (!scene)
		return;

	Barmalei::Scene *saved = game._scene;
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	StageVars &vars = stageVars();

	game._scene = scene;
	vars._axeState = 0;
	vars._knifeState = 0;

	// no item 10, 19, 20, 21: the picture 4259 at (571, 378), 2961 is new at (430, 270) z 300
	inventory->setItemState(10, 0);
	inventory->setItemState(19, 0);
	inventory->setItemState(20, 0);
	inventory->setItemState(21, 0);
	check.expect(scene->pictureById(2961, 1) == nullptr, "no copy 1 of the picture 2961 before");
	setupScene2917(game);

	PictureObject *flag = scene->pictureById(4259, 0);
	PictureObject *copy = scene->pictureById(2961, 1);

	check.expect(flag && flag->pivotX() == 571 && flag->pivotY() == 378, "picture 4259 shown", flag ? flag->pivotX() : -1, flag ? flag->pivotY() : -1);
	check.expect(copy && copy->pivotX() == 430 && copy->pivotY() == 270 && static_cast<int>(copy->_z) == 300, "picture 2961 shown", copy ? copy->pivotX() : -1, copy ? copy->pivotY() : -1);

	// the items 10, 19, 20, 21 owned: the pictures move away
	inventory->setItemState(10, 1);
	inventory->setItemState(19, 1);
	inventory->setItemState(20, 1);
	inventory->setItemState(21, 1);
	setupScene2917(game);

	PictureObject *axe = scene->pictureById(3908, 0);
	PictureObject *knife = scene->pictureById(3909, 0);

	check.expect(axe && axe->pivotX() == -1000 && axe->pivotY() == -1000, "picture 3908 away");
	check.expect(knife && knife->pivotX() == -1000 && knife->pivotY() == -1000, "picture 3909 away");
	check.expect(flag && flag->pivotX() == -1000 && flag->pivotY() == -1000, "picture 4259 away");
	check.expect(copy && copy->pivotX() == -1000 && copy->pivotY() == -1000, "picture 2961 away");

	inventory->setItemState(10, 0);
	inventory->setItemState(19, 0);
	inventory->setItemState(20, 0);
	inventory->setItemState(21, 0);
	game._scene = saved;
}

// Music_startHouse (402D20): 4764 (scene 183) with item 7 in state 2, else 1497 (135) or 1894 (568)
void testHouseMusic(Game &game, Check &check) {
	StageVars &vars = stageVars();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	Barmalei::Sound *saved = game._sound._music;

	if (!game._sound.enabled()) {
		game._sound._music = nullptr;
		startHouseMusic(game);
		check.expect(game._sound._music == nullptr, "no sound, no house music");
		game._sound._music = saved;
		debug("DT b2kstagetools sound is not enabled: the music ids are not tested");

		return;
	}

	struct Case {
		int _item7;
		int _variant;
		int _scene;
		int _id;
	} cases[] = {
		{ 0, 0, 568, 1894 },
		{ 0, 1, 135, 1497 },
		{ 2, 0, 183, 4764 },
		{ 2, 1, 183, 4764 },
		{ 1, 1, 135, 1497 }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		inventory->setItemState(7, cases[i]._item7);
		vars._houseVariant = cases[i]._variant;
		game._sound._music = reinterpret_cast<Barmalei::Sound *>(1);
		startHouseMusic(game);
		check.expect(game._sound._music == Barmalei::sceneSound(game, game.sceneById(cases[i]._scene), cases[i]._id), "house music", i, cases[i]._id);
		check.expect(game._sound._music != reinterpret_cast<Barmalei::Sound *>(1), "the music was set", i);
	}

	inventory->setItemState(7, 0);
	vars._houseVariant = 0;
	game._sound._music = saved;
}

// Fa_addAnisToScene (47C460): the animations named by the .FA file of the scene join it
void testFa(Game &game, Check &check) {
	const Fa *fa = sceneFa(game);

	if (!fa) {
		debug("DT b2kstagetools the scene %d has no .FA file", game._scene->_sceneId);

		return;
	}

	for (uint i = 0; i < fa->_entries.size(); i++) {
		AniObject *ani = aniOf(game, fa->_entries[i]._aniId);

		if (ani)
			game._scene->removeAni(ani);
	}

	addFaAnis(game, fa);

	for (uint i = 0; i < fa->_entries.size(); i++) {
		Barmalei::Scene *source = game.sceneById(fa->_entries[i]._sceneId);
		const bool exists = source && source->aniById(fa->_entries[i]._aniId, 0);

		check.expect(!exists || aniOf(game, fa->_entries[i]._aniId) != nullptr, "an animation of the .FA file joined", fa->_entries[i]._sceneId, fa->_entries[i]._aniId);
	}

	debug("DT b2kstagetools .FA entries %u", (uint)fa->_entries.size());
}

// the helpers of the two stages on the scene that is loaded: 1673 (stage 0) and 568 (stage 1)
void testStages(Game &game, Check &check) {
	Barmalei::Scene *library = game.sceneById(429);
	Barmalei::Scene *stage0 = game._scene;

	check.expect(stage0 && stage0->_sceneId == 1673, "stage 0 runs the scene 1673", stage0 ? stage0->_sceneId : -1);

	if (!library || !stage0)
		return;

	// the hero of the library scene (430) is the boy of stage 0
	AniObject *hero = library->aniById(430, 0);

	check.expect(hero != nullptr, "the hero 430 is in the library scene");

	if (!hero)
		return;

	if (!stage0->aniById(430, 0))
		stage0->enterAni(hero, true);

	game._hero = hero;

	debug("DT b2kstagetools stage 0 scene 1673 width %d", Barmalei::backgroundWidth(stage0));
	testExitDirection(game, check, "background width of 1673");
	testEdgeCursor(game, check);
	testHeldItem(game, check);
	testUseHeldItem(game, check);
	testBoyMovementEnd(game, check);
	testParrotHelpers(game, check);
	testAmbient(game, check);
	testHouseMusic(game, check);
	testScene2917(game, check);
	testFa(game, check);

	// stage 1: the scene 568 with its own boy (586)
	Barmalei::Scene *stage1 = game.sceneById(568);

	check.expect(stage1 != nullptr, "scene 568 loads");

	if (!stage1)
		return;

	AniObject *boy = stage1->aniById(586, 0);

	check.expect(boy != nullptr, "the boy 586 is in the scene 568");

	if (!boy)
		return;

	game._scene = stage1;
	game._hero = boy;
	debug("DT b2kstagetools stage 1 scene 568 width %d", Barmalei::backgroundWidth(stage1));

	if (boy->getStatic(77) && boy->getStatic(16461))
		testExitDirection(game, check, "background width of 568");
	else
		debug("DT b2kstagetools the boy 586 lacks the statics 77 and 16461 before the borrow");

	game._scene = stage0;
	game._hero = hero;

	// what the helpers took from the other scenes goes back: the scene 1673 does not give it back
	// when the game ends, and the scene that owns it deletes it
	for (uint i = stage0->_aniObjects.size(); i > 0; i--) {
		AniObject *ani = stage0->_aniObjects[i - 1];

		if (ani->_sceneId != stage0->_sceneId)
			stage0->removeAni(ani);
	}
}

} // End of anonymous namespace

// dttest=b2kstagetools: the helpers of the stage handlers, checked against the original
void selfTestB2kStageTools() {
	Game *game = activeGame();
	Check check;

	if (!game || !game->_scene || !game->_statusBar) {
		debug("DT b2kstagetools FAILED: the game does not run");

		return;
	}

	testStages(*game, check);
	debug("DT b2kstagetools cases %u failed %u", check._cases, check._failed);
}

} // namespace DT
} // namespace NGI
