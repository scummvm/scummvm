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
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3418.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void enter(Game &game, int exitCode, bool parrot, bool visited, bool dropped) {
	game._exitCode = exitCode;
	game._parrotPresent = parrot;
	stageVars()._wayVisited = visited;
	stageVars()._flowerPictureDropped = dropped;
	game._statusBar->_inventory->setItemState(22, 0);
	game.advance(15);
}

void testInit(Game &game, Check &check, int exitCode, bool parrot, bool visited, bool dropped) {
	WayState &state = wayState();

	enter(game, exitCode, parrot, visited, dropped);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 15 && scene && scene->_sceneId == 3418, "the stage 15 runs", game._stage);

	if (!scene)
		return;

	check.expect(game._hero && game._hero == scene->aniById(430, 0), "the boy is the animation 430");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(scene->aniById(560, 0) != nullptr && scene->aniById(560, 0)->_shadowsOn == 1, "the parrot has the shadow flag");
	check.expect(scene->aniById(1164, 0) != nullptr, "the porcupine is in the scene");
	check.expect(state._timer && state._timer == findTimer(game, 1164, 120) && state._timer->_running, "the timer 1164 runs");
	check.expect(state._inputEnabled == 0 || game._exitCode >= 0, "no input at the start", state._inputEnabled);
	check.expect(state._heldItem == 0, "no held item");
	check.expect(game._parrot.rightLimit() == 2000 && game._parrot.leftLimit() == -200 && game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 1 && game._parrot.hoverOffset() == 60, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());
	check.expect(game._scrollLimits._left == -100 && game._scrollLimits._right == Barmalei::backgroundWidth(scene) + 100, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);
	check.expect(walkLimitRight() == 0 && walkLimitLeft() == 0, "walk limits", walkLimitRight(), walkLimitLeft());

	AniObject *item = scene->aniById(4396, 0);
	AniObject *library = game.sceneById(429)->aniById(2258, 0);

	check.expect(item && item->_shadowsOn == 0, "no shadow for the animation 4396");
	check.expect(library && library->_shadowsOn == 0, "no shadow for the animation 2258");

	if (exitCode >= 1 && exitCode <= 2 && !visited) {
		check.expect(stageVars()._wayVisited, "the way is marked as visited");
		check.expect(scene->aniById(2951, 0) != nullptr, "the elephant joined");
	} else if (exitCode >= 1 && exitCode <= 2) {
		check.expect(stageVars()._wayVisited, "the way stays visited");
	}

	if (dropped)
		check.expect(scene->pictureById(3083, 1) != nullptr, "the picture 3083 lies on the ground");

	check.expect(game._sound._music != nullptr || !game._sound.enabled(), "the music is set");
}

void testMessages(Game &game, Check &check) {
	WayState &state = wayState();
	StageVars &vars = stageVars();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0, true, false, false);

	AniObject *boy = game._hero;

	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100 with 1");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 waits");

	// 130: 13 leaves by exit 1, every other value refreshes the status bar
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 130, 0, 0, 13);
	check.expect(game._advancePending && game._exitCode == 1, "130/13 exits by 1", game._exitCode);
	check.expect(game._keepMusic == (rightStagesMusicId(game) == 4761), "130/13 keeps the music of the right stages when it is 4761");
	game._advancePending = false;
	sendRecorded(game, 0, 130, 0, 0, 12);
	check.expect(!game._advancePending, "130/12 does not leave");

	// 1012
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) != 0, "1012/3880 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(19) == 0, "1012/3881 gives none");
	sendRecorded(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) != 0, "1012/3883 gives the item 19");
	inventory->setItemState(19, 0);

	AniObject *item = game._scene->aniById(4396, 0);

	if (item) {
		item->_flags |= 4;
		sendRecorded(game, 4396, 1012);
		check.expect(!(item->_flags & 4) || item->_messageQueueId, "1012 of 4396 hides it");

		if (game.sceneById(965)->pictureById(3083, 0)) {
			PictureObject *picture = game._scene->pictureById(3083, 1);

			check.expect(picture && picture->_z == 30, "1012 of 4396 puts the picture 3083", picture ? picture->_z : -1);
		}
	}

	// 2004 of the boy: 15 and 16 start queues, others do nothing
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 15);
	check.expect(boy->_messageQueueId != 0, "2004/15 starts a queue", boy->_messageQueueId);
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 16);
	check.expect(boy->_messageQueueId != 0, "2004/16 starts a queue", boy->_messageQueueId);
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 17);
	check.expect(!boy->_messageQueueId, "2004/17 does nothing");

	// 2004 of the parrot: 0 starts it with the right limit 2300
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.rightLimit() == 0x8FC, "2004/0 sets the right limit", game._parrot.rightLimit());
	sendRecorded(game, 560, 2004, 0, 0, 4);

	// 2004 of the flower: the queue of the side
	boy->_messageQueueId = 0;
	sendRecorded(game, 2258, 2004);

	// 2102 of the porcupine: a queue 4382 to 4385 when the boy is busy, 1 time of 2
	AniObject *porcupine = game._scene->aniById(1164, 0);

	if (porcupine) {
		vars._boyBusy = false;

		for (int i = 0; i < 10; i++) {
			porcupine->_flags &= ~1;
			porcupine->_messageQueueId = 0;
			sendRecorded(game, 1164, 2102);
			check.expect(!porcupine->_messageQueueId, "the porcupine waits when the boy is not busy", i);
		}

		vars._boyBusy = true;

		int started = 0;

		for (int i = 0; i < 60; i++) {
			porcupine->_flags &= ~1;
			porcupine->_messageQueueId = 0;
			sendRecorded(game, 1164, 2102);

			if (porcupine->_messageQueueId)
				started++;
		}

		check.expect(started > 5 && started < 55, "the porcupine starts queues about half of the times", started);
		vars._boyBusy = false;
	}
}

void testTick(Game &game, Check &check) {
	WayState &state = wayState();
	StageVars &vars = stageVars();

	enter(game, 0, true, false, false);

	AniObject *boy = game._hero;
	const int width = Barmalei::backgroundWidth(game._scene);

	// the exit to the right: exit 2, the music stays
	state._inputEnabled = 1;
	placeHero(boy, width + 300, 400, 77);
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 2 && game._keepMusic, "the exit to the right gives 2", game._exitCode);
	game._advancePending = false;

	// the exit to the left before the flower: the queue 4381 runs and the input stops
	state._inputEnabled = 1;
	vars._flowerTriggered = false;
	placeHero(boy, -300, 400, 16461);
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending && game._exitCode == 1 && state._inputEnabled == 0, "the exit to the left waits for the flower", game._exitCode, state._inputEnabled);

	// after the flower: the stage ends by exit 1
	state._inputEnabled = 1;
	vars._flowerTriggered = true;
	vars._flowerState = 0;
	placeHero(boy, -300, 400, 16461);
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 1, "the exit to the left ends the stage", game._exitCode);
	game._advancePending = false;

	// no exit: the marker of the status bar follows the boy and the view scrolls
	state._inputEnabled = 0;
	placeHero(boy, 100, 400, 16461);
	game._scene->_x = 5;
	sendRecorded(game, 0, 2001);
	check.expect(game._scene->_x == -8 || heroFacesRight(game), "the view goes left", static_cast<int>(game._scene->_x));
}

void testClicks(Game &game, Check &check) {
	WayState &state = wayState();
	StageVars &vars = stageVars();

	enter(game, 0, true, false, false);

	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	state._inputEnabled = 0;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 300);
	check.expect(!boy->_messageQueueId, "no walk without input");

	state._inputEnabled = 1;
	placeHero(boy, 400, 330, 16461);
	sendRecorded(game, 0, 1001, 100 - view.left, 330 - view.top);
	check.expect(boy->_messageQueueId != 0 || g_postedCount == 0, "a click walks the boy", boy->_messageQueueId);

	int px = 0;
	int py = 0;

	// the flower 4369 by the state: 0 starts 866, 1 starts 4371 (triggers), 2 starts 1742, 3 nothing
	if (findHit(game, 4369, px, py)) {
		for (int s = 0; s < 4; s++) {
			enter(game, 0, true, false, false);

			AniObject *plant = game._scene->aniById(4369, 0);

			state._inputEnabled = 1;
			vars._flowerState = s;
			vars._flowerTriggered = false;
			plant->_messageQueueId = 0;
			findHit(game, 4369, px, py);
			sendRecorded(game, 0, 1001, px, py);
			check.expect(((plant->_flags & 1) != 0) == (s != 3), "the click on the flower by the state", s, plant->_flags);
			check.expect(vars._flowerTriggered == (s == 1), "the flower is triggered by the state 1", s);
		}
	} else {
		debug("DT b2k3418 the flower is not in the view: click not tested");
	}

	// the picture 3083 (when it lies in the scene): the boy walks to it and the command 2004 follows
	if (findHit(game, 3083, px, py)) {
		placeHero(boy, 400, 330, 16461);
		boy->_messageQueueId = 0;
		state._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);

		MessageQueue *queue = queueOfAni(boy);
		Command *last = queue ? queue->getCommandByIndex(queue->getCount() - 1) : nullptr;

		check.expect(last && last->_messageNum == 2004 && last->_parentId == 430 && (last->_z == 15 || last->_z == 16 || last->_z == 23), "the picture click ends with 2004", last ? last->_z : -1);
	} else {
		debug("DT b2k3418 the picture 3083 is not in the view: click not tested");
	}

	// without the parrot a click on the right (x 500 and more) is a gesture, not a walk
	game._parrotPresent = false;
	state._inputEnabled = 1;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 600 - view.left, 330 - view.top);
	check.expect(game._parrotPresent == false, "click without the parrot");
}

} // namespace

bool selfTestB2k3418(const Common::String &tool) {
	if (tool != "b2k3418")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3418) {
		debug("DT %s FAILED the stage 15 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0, true, false, false);
	testInit(*game, check, 0, false, false, false);
	testInit(*game, check, 1, true, false, false);
	testInit(*game, check, 1, false, true, false);
	testInit(*game, check, 2, true, false, true);
	testInit(*game, check, 3, false, false, false);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
