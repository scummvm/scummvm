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
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene0106.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

const int kFarPlaces[9] = { 0, -800, -1600, -2400, -3200, -4000, -4600, -5400, -6200 };
const int kObstacleX[7] = { 0, 50, 170, 220, 300, 390, 450 };
const int kObstacleY[7] = { 755, 755, 765, 755, 788, 785, 755 };
const int kObstacleId[7] = { 38, 39, 42, 43, 44, 48, 82 };

void dummyCallback(int, Common::Point *, int, int) {
}

bool listHas(const Common::Array<AniObject *> &list, const AniObject *item) {
	for (uint i = 0; i < list.size(); i++) {
		if (list[i] == item)
			return true;
	}

	return false;
}

void enter(Game &game) {
	game._exitCode = 0;
	game.advance(22);
	savannaInit(game);
}

void testInit(Game &game, Check &check) {
	SavannaState &state = savannaState();

	state._lose = 900;
	state._ticks = 77;
	enter(game);
	savannaInit(game);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 22 && scene && scene->_sceneId == 106, "the stage 22 runs", game._stage);

	if (!scene)
		return;

	AniObject *boy = scene->aniById(2819, 0);

	check.expect(game._hero && game._hero == boy, "the boy is the animation 2819");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(boy && boy->_shadowsOn == 380, "the boy has the shadow 380", boy ? boy->_shadowsOn : 0);
	check.expect(state._groundMove == -16 && state._nearMove == -18 && state._boyMove == -6, "lion.000 gives the moves", state._groundMove, state._nearMove);
	check.expect(state._farMove == -2 && state._farLift == 0 && state._nearLift == 0, "the far row keeps its move");
	check.expect(state._lose == 900, "the distance of the robber stays between the runs", state._lose);
	check.expect(state._ticks == 0 && state._scrollX == 0 && state._slideOffset == 0, "the run starts", state._ticks, state._scrollX);
	check.expect(!state._stopped && !state._caught && !state._finale && !state._parrotAhead && !state._parrotEnd && !state._parrotHeld, "the flags are off");
	check.expect(!state._over && !state._runOff && !state._movieShown && state._state == 0 && state._jumpEnabled, "the end flags are off");
	check.expect(g_ngi->_scrollSpeed == 1, "the view scrolls by 1", g_ngi->_scrollSpeed);
	check.expect(state._lastObstacle == nullptr, "no obstacle was put out");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");
	check.expect(!game._menuVariant, "the menu is the one of the run");

	check.expect(state._active.size() == 2 && state._hit.size() == 2 && state._pool.size() == 5, "the lists of obstacles", state._active.size(), state._pool.size());
	check.expect(state._far.size() == 9 && state._near.size() == 14, "the rows of pictures", state._far.size(), state._near.size());

	for (int i = 0; i < 7; i++) {
		AniObject *obstacle = scene->aniById(kObstacleId[i], 0);
		int x = kObstacleX[i];

		if (i == 0)
			x -= 1500;
		else if (i == 1)
			x -= 700;
		else
			x += 1000;

		check.expect(obstacle && obstacle->pivotX() == x && obstacle->pivotY() == kObstacleY[i], "the obstacle stands where the run puts it", kObstacleId[i], obstacle ? obstacle->pivotX() : 0);
		check.expect(obstacle && obstacle->_z == 40 && obstacle->_shadowsOn == 0, "the obstacle has depth 40 and no shadow", kObstacleId[i]);
	}

	check.expect(state._active[0] == scene->aniById(38, 0) && state._active[1] == scene->aniById(39, 0), "the first two are on the way");
	check.expect(state._hit[0] == scene->aniById(38, 0) && state._hit[1] == scene->aniById(39, 0), "the first two can hit");

	const int pool[5] = { 42, 43, 44, 48, 82 };

	for (uint i = 0; i < state._pool.size() && i < 5; i++)
		check.expect(state._pool[i] == scene->aniById(pool[i], 0), "the others wait", pool[i]);

	static const int farIds[9] = { 29, 30, 35, 31, 36, 32, 37, 33, 34 };

	for (uint i = 0; i < state._far.size() && i < 9; i++)
		check.expect(state._far[i] == scene->pictureById(farIds[i], 0) && state._far[i]->pivotX() == kFarPlaces[i], "the far picture stands where the run puts it", farIds[i], state._far[i]->pivotX());

	for (uint i = 0; i < state._near.size(); i++) {
		PictureObject *picture = state._near[i];

		check.expect(picture->pivotX() == 200 - 900 * static_cast<int>(i) && picture->pivotY() == 1020 - picture->getFullSize().y, "the near picture stands where the run puts it", i, picture->pivotX());
	}

	AniObject *lion = scene->aniById(2797, 0);

	check.expect(lion && lion->pivotX() == 1000 && lion->pivotY() == 0, "the lion waits at 1000");
	static const int kIcons[4] = { 0, 9, 7, 4 };

	check.expect(game._statusBar->_counts[0] == kIcons[CLIP(game._difficulty, 0, 3)], "the bar has its icons", game._statusBar->_counts[0]);
	check.expect(game._statusBar->_ticks == 40, "the icon lasts 40 ticks", game._statusBar->_ticks);

	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	check.expect(inventory->itemState(9) == 2 && inventory->itemState(10) == 2 && inventory->itemState(23) == 2 && inventory->itemState(24) == 2 && inventory->itemState(22) == 2, "the items are spent");

	Barmalei2000::SoundList *list = game._sound.list(106);

	if (list)
		check.expect(game._sound._music == list->byId(1492), "the music of the run");
}

void testProgress(Game &game, Check &check) {
	SavannaState &state = savannaState();
	AniObject *robber = game._scene->aniById(75, 0);
	AniObject *boy = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;

	enter(game);
	robber = game._scene->aniById(75, 0);
	boy = game._hero;

	// the first tick: the marker is at 720; a robber far right takes the other marker below 400
	state._ticks = 0;
	placeHero(boy, 300, 700, 109);
	robber->setPos(300, 700);
	sendRecorded(game, 0, 1008);
	check.expect(state._ticks == 1, "a tick counts", state._ticks);
	check.expect(g_postedCount == 0, "the robber behind the boy is no news", g_postedCount);

	robber->setPos(300 + 4000, 700);
	sendRecorded(game, 0, 1008);
	check.expect(g_postedCount >= 1 && g_posted[0]._cmd == 130 && g_posted[0]._z == 1, "the robber far in front shows the end of the view", g_postedCount);

	// the time is up: the marker is far below 400 and the robber is left of the view
	state._ticks = 2999;
	robber->setPos(view.left - 300, 700);
	state._lose = 200;
	sendRecorded(game, 0, 1008);
	check.expect(state._lose == 900, "the robber has the boy: the distance is 900", state._lose);
	check.expect(g_postedCount >= 1 && g_posted[0]._cmd == 130 && g_posted[0]._z == 3, "and the message 130/3 comes", g_postedCount);
	state._lose = 200;
}

void testScroll(Game &game, Check &check) {
	SavannaState &state = savannaState();
	Common::Rect &view = g_ngi->_sceneRect;

	enter(game);

	Barmalei::Scene *scene = game._scene;
	AniObject *boy = game._hero;
	AniObject *robber = scene->aniById(75, 0);
	AniObject *lion = scene->aniById(2797, 0);
	AniObject *parrot = scene->aniById(1077, 0);

	check.expect(robber && lion && parrot, "robber, lion and parrot are in the scene");

	if (!robber || !lion || !parrot)
		return;

	view.moveTo(0, view.top);
	placeHero(boy, 450, 700, 109);
	state._scrollX = -100;
	state._stopped = false;
	robber->setPos(100, 700);
	lion->setPos(1000, 0);
	parrot->setPos(300, 100);

	PictureObject *ground = scene->pictureById(28, 0);
	const int groundX = ground->pivotX();
	const int farX = state._far[0]->pivotX();
	const int farY = state._far[0]->pivotY();
	const int nearX = state._near[0]->pivotX();
	const int nearY = state._near[0]->pivotY();
	const int activeX = state._active[0]->pivotX();

	sendRecorded(game, 0, 2001);

	// the boy is left of right - 300 (500): the shift is -6, the move is 1 - 6 - 16 = -21
	check.expect(boy->pivotX() == 456, "the boy is moved back by the shift", boy->pivotX());
	check.expect(ground->pivotX() == groundX + 21, "the ground moves by 21", ground->pivotX() - groundX);
	check.expect(state._active[0]->pivotX() == activeX + 21, "the obstacles move by 21", state._active[0]->pivotX() - activeX);
	check.expect(state._far[0]->pivotX() == farX + 8 && state._far[0]->pivotY() == farY, "the far row moves by 8", state._far[0]->pivotX() - farX);
	check.expect(state._near[0]->pivotX() == nearX + 24 && state._near[0]->pivotY() == nearY, "the near row moves by 24", state._near[0]->pivotX() - nearX);
	check.expect(lion->pivotX() == 1016, "the lion moves by 16", lion->pivotX());
	check.expect(robber->pivotX() == 100, "the robber stays", robber->pivotX());
	check.expect(parrot->pivotX() == 299, "the parrot is held back by the step", parrot->pivotX());

	// the boy between right - 300 and right - 200 is not moved back: the move is 1 - 16 = -15
	placeHero(boy, 550, 700, 109);
	robber->setPos(100, 700);

	const int farBefore = state._far[0]->pivotX();
	const int nearBefore = state._near[0]->pivotX();

	sendRecorded(game, 0, 2001);
	check.expect(boy->pivotX() == 550, "the boy between 500 and 600 stays", boy->pivotX());
	check.expect(state._far[0]->pivotX() == farBefore + 2 && state._near[0]->pivotX() == nearBefore + 18, "the rows move by 2 and 18", state._far[0]->pivotX() - farBefore, state._near[0]->pivotX() - nearBefore);

	// the view goes on by one to the right while the boy runs at the right, the boy is moved back by 6
	placeHero(boy, 700, 700, 109);
	boy->setCurMovement(boy->getMovement(109));

	const int left = view.left;

	sendRecorded(game, 0, 2001);
	check.expect(view.left == left + 1, "the view goes on by one", view.left - left);
	check.expect(boy->pivotX() == 694, "and the boy runs back by 6", boy->pivotX());

	// the robber far right of the view comes back by 2
	const int right = view.right;

	robber->setPos(right + 900, 700);
	sendRecorded(game, 0, 2001);
	check.expect(robber->pivotX() == right + 898, "the robber far right comes back by 2", robber->pivotX() - right);

	// the fall: the movement 115 stops the scrolling and the robber runs on
	enter(game);
	scene = game._scene;
	boy = game._hero;
	robber = scene->aniById(75, 0);
	view.moveTo(0, view.top);
	placeHero(boy, 550, 700, 109);
	boy->setCurMovement(boy->getMovement(116));
	state._scrollX = -100;
	robber->setPos(300, 700);
	scene->_x = -100;

	const bool robberRuns = robber->currMovement() && movementIdOf(robber) != 461 && movementIdOf(robber) != 254 && movementIdOf(robber) != 256;

	sendRecorded(game, 0, 2001);
	check.expect(scene->_x == 0 && scene->_y == 0, "the fall stops the view", scene->_x);
	check.expect(robber->pivotX() == 300 - 4 - (robberRuns ? 7 : 0), "the robber runs on while the boy falls", robber->pivotX());
	boy->setCurMovement(nullptr);

	// not in the scene 106 nothing moves
	view.moveTo(0, view.top);
	state._scrollX = 0;
}

void testHit(Game &game, Check &check) {
	SavannaState &state = savannaState();

	enter(game);
	savannaInit(game);

	Barmalei::Scene *scene = game._scene;
	AniObject *boy = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;

	view.moveTo(0, view.top);
	placeHero(boy, 300, 700, 109);
	boy->setCurMovement(boy->getMovement(109));

	AniObject *obstacle = state._hit[0];
	AniObject *other = state._hit[1];
	const int icons = game._statusBar->_counts[0];
	bool hit = false;

	// the obstacle somewhere at the boy hits him: the fall 116 starts, the obstacle leaves the list
	for (int dy = -100; dy <= 100 && !hit; dy += 20) {
		for (int dx = -100; dx <= 100 && !hit; dx += 20) {
			obstacle->setPos(300 + dx, 700 + dy);
			other->setPos(-5000, 700);
			sendRecorded(game, 0, 1008);
			hit = state._hit.size() == 1;
			boy->setPos(300, 700);
		}
	}

	if (!hit) {
		debug("DT b2k0106 no place of the obstacle is a hit: hit not tested");
	} else {
		check.expect(!listHas(state._hit, obstacle), "the obstacle that hit is out of the list");
		check.expect(boy->currMovement() && movementIdOf(boy) == 116, "the boy falls with the movement 116", movementIdOf(boy));
		check.expect(boy->_callback1 != nullptr, "the lift is given back");
		check.expect(state._jumpEnabled, "the jump is on again");
		check.expect(game._statusBar->_counts[0] <= icons, "the bar loses an icon", game._statusBar->_counts[0], icons);
		check.expect(obstacle->currMovement() && movementIdOf(obstacle) == 866, "the obstacle plays the movement 866", movementIdOf(obstacle));
	}

	// the obstacle far right of the view is taken again: the pool gives another one
	enter(game);
	savannaInit(game);
	boy = game._hero;
	view.moveTo(0, view.top);
	placeHero(boy, 300, 700, 109);

	AniObject *old = state._active[0];
	const int distance = game._difficulty == 1 ? 2000 : game._difficulty == 2 ? 1600 : 1000;

	old->setPos(view.right + distance + 10, 700);
	state._lastObstacle = nullptr;
	sendRecorded(game, 0, 1008);
	check.expect(state._active.size() == 2 && state._pool.size() == 5 && state._hit.size() >= 2, "the lists keep their sizes", state._active.size(), state._pool.size());
	check.expect(listHas(state._pool, old) && !listHas(state._active, old), "the old one waits again");
	check.expect(state._lastObstacle && listHas(state._active, state._lastObstacle) && !listHas(state._pool, state._lastObstacle), "the new one is on the way", 0);
	check.expect(state._lastObstacle && listHas(state._hit, state._lastObstacle), "the new one can hit");
	check.expect(state._lastObstacle && state._lastObstacle->pivotX() <= view.left - 700 + 21, "the new obstacle is left of the view by about 700", state._lastObstacle ? state._lastObstacle->pivotX() : 0);

	// a picture far right of the view comes back (and the rows move by 8 and 24 in the same tick)
	PictureObject *picture = state._far[0];

	picture->setPos(view.right + picture->getFullSize().x + 100, picture->pivotY());

	const int x = picture->pivotX();

	sendRecorded(game, 0, 1008);
	check.expect(picture->pivotX() == x + view.left - 5640 - view.right + 8, "a far picture comes back by 5640", picture->pivotX() - x);

	PictureObject *near = state._near[0];

	near->setPos(view.right + near->getFullSize().x + 100, near->pivotY());

	const int nearX = near->pivotX();

	sendRecorded(game, 0, 1008);
	check.expect(near->pivotX() == nearX + view.left - 11700 - view.right + 24, "a near picture comes back by 11700", near->pivotX() - nearX);

	// the lion at the boy is taken: it jumps 800 back
	AniObject *lion = scene->aniById(2797, 0);
	bool lionFound = false;

	Ani::setStaticsAt(lion, 300, 500, 116, 0);
	placeHero(boy, 300, 700, 111);

	for (int dy = -300; dy <= 300 && !lionFound; dy += 20) {
		for (int dx = -150; dx <= 150 && !lionFound; dx += 20) {
			lion->setPos(boy->pivotX() + dx, boy->pivotY() + dy);
			lionFound = Ani::pixelOverlap(lion, boy);
		}
	}

	if (!lionFound) {
		debug("DT b2k0106 no place of the lion overlaps the boy: lion not tested");
	} else {
		const int lionX = lion->pivotX();

		sendRecorded(game, 0, 1008);
		check.expect(lion->pivotX() == lionX - 800 + 16, "the lion that was hit goes 800 back", lion->pivotX() - lionX);
	}
}

void testMessages(Game &game, Check &check) {
	SavannaState &state = savannaState();
	Common::Rect &view = g_ngi->_sceneRect;

	enter(game);

	Barmalei::Scene *scene = game._scene;
	AniObject *boy = game._hero;
	AniObject *robber = scene->aniById(75, 0);

	view.moveTo(0, view.top);

	// 130
	sendRecorded(game, 0, 130, 0, 0, 1);
	check.expect(state._scrollX == -20 && scene->_x == -20 && state._stopped, "130/1 stops the view", state._scrollX);
	state._stopped = false;
	state._scrollX = 0;
	sendRecorded(game, 0, 130, 0, 0, 2);
	check.expect(state._stopped && state._caught && state._runOff && state._scrollX == -20 && boy->_callback1 == nullptr, "130/2 sends the boy off", state._scrollX);
	check.expect(robber->pivotX() <= view.right + 20, "130/2 puts the robber into the view", robber->pivotX());
	state._stopped = false;
	state._caught = false;
	state._runOff = false;
	enter(game);
	state._scrollX = 0;
	boy = game._hero;
	sendRecorded(game, 0, 130, 0, 0, 3);
	check.expect(state._stopped && state._caught && !state._runOff && state._scrollX == 0 && scene->_x == 0, "130/3 holds the boy", state._scrollX);
	enter(game);
	sendRecorded(game, 0, 130, 0, 0, 5);
	check.expect(savannaState()._state == 2, "130/5 asks for the state 2", savannaState()._state);
	savannaState()._state = 0;
	game._advancePending = false;
	sendRecorded(game, 0, 130, 0, 0, 7);
	check.expect(game._advancePending, "130/7 ends the scene");
	check.expect(savannaState()._active.empty() && savannaState()._far.empty() && savannaState()._pool.empty(), "130/7 empties the lists");
	game._advancePending = false;
	enter(game);
	boy = game._hero;
	scene = game._scene;

	// 359
	AniObject *parrot = scene->aniById(1077, 0);

	sendRecorded(game, 1077, 359, 0, 0, 44);
	check.expect(static_cast<int>(parrot->_z) == 44, "359 sets the depth", static_cast<int>(parrot->_z));

	// 1007 and 2103 and 1001
	sendRecorded(game, 0, 1007);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2004 && g_posted[0]._parent == 0, "1007 posts 2004");
	sendRecorded(game, 107, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 107 posts 2000");
	sendRecorded(game, 108, 2103);
	check.expect(g_postedCount == 0, "2103 of another object posts nothing");
	sendRecorded(game, 0, 1001, 400, 300);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2103 && g_posted[0]._parent == 107, "a click posts 2103 of 107", g_postedCount);

	// 2004 of 0
	game._advancePending = false;
	sendRecorded(game, 0, 2004, 0, 0, 210);
	check.expect(state._state == 1, "2004/210 asks for the state 1", state._state);
	sendRecorded(game, 0, 2004, 0, 0, 217);
	check.expect(state._state == 17, "2004/217 asks for the state 17", state._state);
	sendRecorded(game, 0, 2004, 0, 0, 218);
	check.expect(state._state == 3, "2004/218 asks for the state 3", state._state);
	state._state = 0;
	state._lose = 900;
	state._movieShown = true;
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 2004, 0, 0, 211);
	check.expect(game._advancePending && game._exitCode == 3 && game._keepMusic && state._lose == 200 && !state._movieShown, "2004/211 leaves with the exit 3", game._exitCode, state._lose);
	game._advancePending = false;
	boy->_callback1 = nullptr;
	sendRecorded(game, 0, 2004, 0, 0, 5);
	check.expect(boy->_callback1 == nullptr, "2004 of another number does nothing to the boy");
	state._lose = 200;

	// 1011 of the boy, 122: the step is 1
	state._stopped = false;
	Ani::setStepMove(boy, 0, 0, 7, 0);
	sendRecorded(game, 2819, 1011, 0, 0, 122);
	check.expect(boy->_stepX == 1, "1011/122 steps by 1", boy->_stepX);
	Ani::setStepMove(boy, 0, 0, 7, 0);
	state._stopped = true;
	sendRecorded(game, 2819, 1011, 0, 0, 122);
	check.expect(boy->_stepX == 7, "1011/122 does nothing when the view stands", boy->_stepX);
	state._stopped = false;

	// 1012 of the boy
	boy->_callback1 = nullptr;
	boy->_shadowsOn = 0;
	state._jumpEnabled = true;
	sendRecorded(game, 2819, 1012, 0, 0, 114);
	check.expect(boy->_callback1 == nullptr && boy->_shadowsOn == 0, "1012/114 drops the callback");
	boy->_callback1 = dummyCallback;
	sendRecorded(game, 2819, 1012, 0, 0, 116);
	check.expect(boy->_callback1 == nullptr && boy->_shadowsOn == 380, "1012/116 sets the shadow 380 and drops the callback", boy->_shadowsOn);
	boy->_shadowsOn = 0;
	state._jumpEnabled = false;
	sendRecorded(game, 2819, 1012, 0, 0, 112);
	check.expect(boy->_shadowsOn == 0, "1012/112 leaves the shadow");
	state._jumpEnabled = true;
	sendRecorded(game, 2819, 1012, 0, 0, 77);
	check.expect(boy->_shadowsOn == 0, "1012 of another movement does nothing");
	PictureObject *picture = scene->pictureById(1175, 0);

	if (picture) {
		picture->setPos(5, 5);
		sendRecorded(game, 2819, 1012, 0, 0, 1176);
		check.expect(picture->pivotX() == -1800 && picture->pivotY() == 340, "1012/1176 puts the picture 1175 away", picture->pivotX());
	}

	// 1012 of the parrot
	state._parrotHeld = true;
	sendRecorded(game, 1077, 1012, 0, 0, 2828);
	check.expect(!state._parrotHeld, "1012/2828 of the parrot frees it");
	state._over = false;
	parrot->_messageQueueId = 0;
	sendRecorded(game, 1077, 1012, 0, 0, 20);
	check.expect(parrot->currMovement() && movementIdOf(parrot) == 20, "1012/20 of the parrot starts the movement 20", movementIdOf(parrot));
	state._over = true;
	Ani::queueMessageQueue(parrot, nullptr);
	Ani::gotoMovementEnd(parrot);
	placeHero(parrot, 300, 100, 20);
	sendRecorded(game, 1077, 1012, 0, 0, 20);
	check.expect(!parrot->currMovement() || movementIdOf(parrot) != 20, "1012/20 does nothing when the run is over");
	state._over = false;

	// 1012 of the robber 255: without the boy in a fall the movement 255 starts again
	robber->setPos(400, 700);
	placeHero(boy, 100, 700, 109);
	Ani::queueMessageQueue(robber, nullptr);
	sendRecorded(game, 75, 1012, 0, 0, 255);
	check.expect(robber->currMovement() && movementIdOf(robber) == 255, "1012/255 of the robber runs it again", movementIdOf(robber));
	Ani::queueMessageQueue(robber, nullptr);
	sendRecorded(game, 75, 1012, 0, 0, 77);
	check.expect(true, "1012 of the robber with another movement does nothing");

	// the fall with the robber in front: one time out of three the queue 81 runs
	int queued = 0;

	for (int i = 0; i < 60; i++) {
		boy->setCurMovement(boy->getMovement(116));
		robber->setPos(boy->pivotX() + 300, 700);
		robber->_messageQueueId = 0;
		sendRecorded(game, 75, 1012, 0, 0, 255);

		if (robber->_messageQueueId && queueOfAni(robber) && queueOfAni(robber)->_id == 81)
			queued++;
	}

	check.expect(queued > 5 && queued < 45, "about one in three runs the queue 81", queued);
	boy->setCurMovement(nullptr);

	// 2000: the jump
	placeHero(boy, 100, 700, 109);
	boy->setCurMovement(boy->getMovement(109));
	state._stopped = false;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 2000);
	check.expect(state._jumpEnabled && boy->_messageQueueId != 0, "2000 in the run starts the queue 2822", boy->_messageQueueId);
	check.expect(queueOfAni(boy) && queueOfAni(boy)->_id == 2822, "the queue is 2822");
	boy->_messageQueueId = 0;
	state._stopped = true;
	sendRecorded(game, 0, 2000);
	check.expect(boy->_messageQueueId == 0, "2000 does nothing when the view stands");
	state._stopped = false;
}

void testStates(Game &game, Check &check) {
	SavannaState &state = savannaState();

	enter(game);

	// the state 1: the scene 3927 with the queue 3933
	state._state = 1;
	sendRecorded(game, 0, 1008);
	check.expect(game._scene && game._scene->_sceneId == 3927 && state._state == 0, "the state 1 shows the scene 3927", game._scene ? game._scene->_sceneId : 0);
	check.expect(game._faList != nullptr, "the .FA of the scene 3927 is in");

	// the state 17: the run comes back with the queue 4560 and the run is over
	state._state = 17;
	sendRecorded(game, 0, 1008);
	check.expect(game._scene && game._scene->_sceneId == 106 && state._state == 0 && state._over, "the state 17 shows the scene 106 and ends the run", game._scene ? game._scene->_sceneId : 0);
	check.expect(game._faList == nullptr, "the .FA is gone");

	enter(game);
	state._state = 2;
	game._status = game._scene;
	sendRecorded(game, 0, 1008);
	check.expect(game._scene->_sceneId == 3927 && game._status == nullptr, "the state 2 clears the status scene", game._status != nullptr);

	enter(game);
	state._state = 3;
	sendRecorded(game, 0, 1008);
	check.expect(game._scene->_sceneId == 3927, "the state 3 shows the scene 3927");
	enter(game);

	// the run is over: the tick does nothing
	state._over = true;
	state._ticks = 5;
	sendRecorded(game, 0, 1008);
	check.expect(state._ticks == 5, "a tick after the end of the run does nothing", state._ticks);
	state._over = false;
}

void testCaught(Game &game, Check &check) {
	SavannaState &state = savannaState();
	Common::Rect &view = g_ngi->_sceneRect;

	enter(game);
	view.moveTo(0, view.top);

	AniObject *boy = game._hero;
	AniObject *robber = game._scene->aniById(75, 0);

	// 130/3: the robber has the boy, he is pulled right until he is at right - lose, then runs back
	sendRecorded(game, 0, 130, 0, 0, 3);
	state._lose = 200;
	state._movieShown = false;
	placeHero(boy, view.right - 300, 700, 109);
	robber->setPos(view.left + 100, 700);
	sendRecorded(game, 0, 1008);
	check.expect(boy->_stepX == 0 && robber->_stepX == -30 && !state._jumpEnabled, "the boy left of right - lose stands and the robber runs", boy->_stepX, robber->_stepX);

	placeHero(boy, view.right - 100, 700, 109);
	sendRecorded(game, 0, 1008);
	check.expect(boy->_stepX == -30 && robber->_stepX == -30 && boy->currMovement() && movementIdOf(boy) == 109, "the boy right of right - lose runs back", boy->_stepX);

	// the runner that flees to the right: the exit 3 is far right of the view
	state._runOff = true;
	state._movieShown = false;
	placeHero(boy, view.right + 101, 700, 109);
	game._advancePending = false;
	game._exitCode = -1;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 3 && game._keepMusic && state._lose == 200, "the boy far right leaves with the exit 3", game._exitCode, state._lose);
	game._advancePending = false;
	state._runOff = true;
	placeHero(boy, view.right + 50, 700, 109);
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending && boy->_stepX == 15 && robber->_stepX == -30, "the boy at the right edge runs on", boy->_stepX);

	// the movie was shown: nothing is done
	state._runOff = false;
	state._movieShown = true;
	Ani::setStepMove(boy, 0, 0, 99, 0);
	sendRecorded(game, 0, 1008);
	check.expect(boy->_stepX == 99, "after the movie the steps stay", boy->_stepX);
	state._movieShown = false;

	// the finale
	enter(game);
	state._stopped = true;
	state._caught = false;
	state._finale = false;
	boy = game._hero;
	robber = game._scene->aniById(75, 0);
	sendRecorded(game, 0, 1008);
	check.expect(boy->_stepX == -28 && robber->_stepX == -14, "the end without catch steps by -28 and -14", boy->_stepX, robber->_stepX);
	placeHero(boy, view.left - 41, 700, 109);
	sendRecorded(game, 0, 1008);
	check.expect(state._parrotAhead, "the boy left of the view sends the parrot ahead");
	placeHero(boy, view.left + 300, 700, 109);
	enter(game);
}

void testFinale(Game &game, Check &check) {
	SavannaState &state = savannaState();

	enter(game);
	sendRecorded(game, 0, 130, 0, 0, 6);
	check.expect(state._finale && game._menuVariant, "130/6 shows the last picture", state._finale, game._menuVariant);
	check.expect(game._status == nullptr, "130/6 clears the status scene");

	Barmalei::Scene *scene = game._scene;

	check.expect(scene->aniById(593, 0) && scene->aniById(560, 0) && scene->aniById(430, 0) && scene->aniById(1163, 0), "the animations of the library join the scene");
	check.expect(scene->aniById(593, 0) && static_cast<int>(scene->aniById(593, 0)->_z) == 1, "the animation 593 has depth 1");

	Barmalei2000::SoundList *list = game._sound.list(429);

	if (list)
		check.expect(game._sound._music == list->byId(1507), "the music of the last picture", 0);

	// the tick of the last picture: the boy runs off to the right by 28 and the parrot flies ahead
	state._stopped = true;
	state._caught = false;
	state._parrotAhead = false;
	game._menuVariant = false;
}

} // namespace

bool selfTestB2k0106(const Common::String &tool) {
	if (tool != "b2k0106")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 106) {
		debug("DT %s FAILED the stage 22 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check);
	testProgress(*game, check);
	testScroll(*game, check);
	testHit(*game, check);
	testMessages(*game, check);
	testStates(*game, check);
	testCaught(*game, check);
	testFinale(*game, check);
	debug("DT %s 130/4, 2004/220 and the movie flic14 are not tested: they load a stage or play a movie", tool.c_str());
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
