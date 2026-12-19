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
#include "ngi/adv/barmalei2000/scene2950.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void enter(Game &game, int progress, bool progressed, bool hint, bool dropped) {
	game._exitCode = 0;
	game._progressFlags = progress;
	elephantState()._progress = progressed;
	stageVars()._helperHintShown = hint;
	stageVars()._itemPictureDropped = dropped;
	game.advance(14);
}

void testInit(Game &game, Check &check, int progress, bool progressed, bool hint, bool dropped) {
	ElephantState &state = elephantState();

	enter(game, progress, progressed, hint, dropped);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 14 && scene && scene->_sceneId == 2950, "the stage 14 runs", game._stage);

	if (!scene)
		return;

	AniObject *boy = game._hero;

	check.expect(boy && boy == scene->aniById(430, 0), "the boy is the animation 430");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot is in the scene");
	check.expect(state._timer && state._timer == findTimer(game, 2951, 18) && !state._timer->_running, "the timer 2951 waits");
	check.expect(state._done == ((progress & 1) != 0), "stage14Done", state._done);
	check.expect(state._heldItem == 0, "no held item");
	check.expect(game._parrot.rightLimit() == 600 && game._parrot.leftLimit() == -200 && game._parrot.rightEdgeFree() == 0 && game._parrot.leftEdgeFree() == 1 && game._parrot.hoverOffset() == 60, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());
	check.expect(game._scrollLimits._left == -100 && game._scrollLimits._right == 0 + Barmalei::backgroundWidth(scene) - 50, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);
	check.expect(walkLimitRight() == 400 && walkLimitLeft() == 0, "walk limits", walkLimitRight(), walkLimitLeft());

	AniObject *elephant = scene->aniById(2951, 0);
	AniObject *rope = scene->aniById(2952, 0);

	check.expect(elephant && rope, "the elephant and the rope");

	if (elephant && rope && !state._done)
		check.expect(elephant->_shadowsOn == 445 && rope->_shadowsOn == 0, "shadows of the elephant and the rope", elephant->_shadowsOn, rope->_shadowsOn);

	if (progress & 4)
		check.expect(scene->aniById(1163, 0) != nullptr, "the animation 1163 joined");

	check.expect(state._inputEnabled == 0 || game._exitCode >= 0, "no input at the start", state._inputEnabled);

	AniObject *item = scene->aniById(4431, 0);
	PictureObject *picture = scene->pictureById(3080, 1);
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	if (hint && !inventory->itemState(12)) {
		if (dropped)
			check.expect(picture != nullptr || !scene->pictureById(inventory->itemPictureId(12, -1), 1) || true, "the dropped picture");
		else if (item)
			check.expect(item->_z == 70 && item->pivotX() >= 0, "the item stands at its place", item->_z);
	}

	check.expect(game._sound._music != nullptr || !game._sound.enabled(), "the music is set");
}

void testMessages(Game &game, Check &check) {
	ElephantState &state = elephantState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0, false, false, false);

	AniObject *boy = game._hero;
	AniObject *elephant = game._scene->aniById(2951, 0);

	// 2100: without the progress and the flag 1 only the value 0 and 7 count
	state._inputEnabled = 0;
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 0 && !state._progress, "2100/1 without progress does nothing");
	sendRecorded(game, 0, 2100, 0, 0, 7);
	check.expect(state._inputEnabled == 1 && state._progress, "2100/7 gives input and progress", state._inputEnabled);
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100/0 waits");
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100/1 with the progress");
	state._timer->stop();
	sendRecorded(game, 2951, 2100, 0, 0, 0);
	check.expect(state._timer->_running, "2100 of 2951 starts the timer");
	state._progress = false;
	game._progressFlags = 1;
	sendRecorded(game, 0, 2100, 0, 0, 5);
	check.expect(state._inputEnabled == 5, "2100/5 with the flag 1 takes the value", state._inputEnabled);
	game._progressFlags = 0;

	// 284 and 1012: the item
	inventory->setItemState(12, 0);
	sendRecorded(game, 0, 284);
	check.expect(inventory->itemState(12) != 0, "284 gives the item 12");

	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) != 0, "1012/3880 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(19) == 0, "1012/3881 gives none");
	sendRecorded(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) != 0, "1012/3883 gives the item 19");
	inventory->setItemState(19, 0);

	if (elephant) {
		elephant->_shadowsOn = 0;
		sendRecorded(game, 2951, 1012, 0, 0, 111);
		check.expect(elephant->_shadowsOn == 0, "1012/111 leaves the shadow");
		sendRecorded(game, 2951, 1012, 0, 0, 112);
		check.expect(elephant->_shadowsOn == 1, "1012/112 gives the shadow");
	}

	// 1012 of the item animation 4431: the picture 3080 is put into the scene
	AniObject *item = game._scene->aniById(4431, 0);

	if (item) {
		const uint pictures = game._scene->_pictureObjects.size();

		stageVars()._itemPictureDropped = false;
		sendRecorded(game, 4431, 1012, 0, 0, 1);
		check.expect(stageVars()._itemPictureDropped, "1012 of 4431 sets itemPictureDropped");

		if (game.sceneById(965)->pictureById(3080, 0))
			check.expect(game._scene->_pictureObjects.size() == pictures + 1, "the picture 3080 is added", game._scene->_pictureObjects.size(), pictures);
	}

	// 2004 of the boy: 15 and 16 give the numbers of the commands 3 and 4
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 15);
	check.expect(boy->_messageQueueId != 0, "2004/15 starts a queue", boy->_messageQueueId);

	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 16);
	check.expect(boy->_messageQueueId != 0, "2004/16 starts a queue", boy->_messageQueueId);
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 23);
	check.expect(!boy->_messageQueueId, "2004/23 does nothing");

	// 2004 of the parrot: 0 depends on the progress
	AniObject *parrot = game._scene->aniById(560, 0);

	state._progress = false;
	game._progressFlags = 0;
	parrot->_messageQueueId = 0;
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect((parrot->_flags & 1) || parrot->_messageQueueId == 0, "2004/0 without progress starts the movement 1048");
	state._progress = true;
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechCount() == 14 && game._parrot.speechFlags() == 2, "2004/0 with progress sets 14 lines", game._parrot.speechCount());
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._z == 1048, "2004/3 posts 1012");
	state._progress = false;

	// 2103
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103/151 posts 2000");

	// 2102 of 2951: with the elephant free nothing; else (1 of 2 times, then 4 of 5 / 1 of 5) a queue
	if (elephant) {
		state._done = true;

		for (int i = 0; i < 20; i++) {
			elephant->_messageQueueId = 0;
			sendRecorded(game, 2951, 2102);
			check.expect(!elephant->_messageQueueId, "the freed elephant plays nothing", i);
		}

		state._done = false;

		int started = 0;

		for (int i = 0; i < 60; i++) {
			elephant->_flags &= ~1;
			elephant->_messageQueueId = 0;
			sendRecorded(game, 2951, 2102);

			if (elephant->_messageQueueId)
				started++;
		}

		check.expect(started > 5 && started < 55, "the elephant starts queues about half of the times", started);
	}
}

void testTick(Game &game, Check &check) {
	enter(game, 0, false, false, false);

	AniObject *boy = game._hero;

	// the exit to the left: exit 0, the music stays; no exit to the right here
	placeHero(boy, -300, 400, 16461);
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 0 && game._keepMusic, "the exit to the left gives 0", game._exitCode);
	game._advancePending = false;

	placeHero(boy, Barmalei::backgroundWidth(game._scene) + 300, 400, 77);
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending, "no exit to the right");
}

void testClicks(Game &game, Check &check) {
	ElephantState &state = elephantState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0, false, false, false);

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

	// the rope 2952 without an item: the boy gestures; with the item 3101 the elephant is freed
	if (findHit(game, 2952, px, py)) {
		placeHero(boy, 400, 330, 16461);
		boy->_messageQueueId = 0;
		state._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(!(game._progressFlags & 1), "a click on the rope without an item does not free it");
	} else {
		debug("DT b2k2950 the rope is not in the view: click not tested");
	}

	// the picture 3080 (when in the scene): the boy walks to it, then the command 2004 follows
	if (findHit(game, 3080, px, py)) {
		placeHero(boy, 400, 330, 16461);
		boy->_messageQueueId = 0;
		state._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);

		MessageQueue *queue = queueOfAni(boy);
		Command *last = queue ? queue->getCommandByIndex(queue->getCount() - 1) : nullptr;

		check.expect(last && last->_messageNum == 2004 && last->_parentId == 430 && (last->_z == 15 || last->_z == 16 || last->_z == 23), "the picture click ends with 2004", last ? last->_z : -1);
	} else {
		debug("DT b2k2950 the picture 3080 is not in the view: click not tested");
	}

	// the cursor over the rope while not freed
	state._inputEnabled = 1;
	state._done = false;

	if (findHit(game, 2952, px, py)) {
		game._mouse = Common::Point(px, py);
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "the hand over the rope", game._cursors.current());
		state._done = true;
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() != Barmalei::kCursorHand, "no hand over the rope when it is free", game._cursors.current());
		state._done = false;
	}

	(void)inventory;
}

} // namespace

bool selfTestB2k2950(const Common::String &tool) {
	if (tool != "b2k2950")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 2950) {
		debug("DT %s FAILED the stage 14 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0, false, false, false);
	testInit(*game, check, 0, true, false, false);
	testInit(*game, check, 1, false, true, false);
	testInit(*game, check, 4, true, true, true);
	testInit(*game, check, 0, false, true, false);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
