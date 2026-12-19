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
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3331.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void enter(Game &game, int exitCode, int progress) {
	game._exitCode = exitCode;
	game._progressFlags = progress;
	game.advance(13);
}

void testInit(Game &game, Check &check, int exitCode, int progress) {
	WaysState &state = waysState();

	state._elefShown = false;
	state._monkeyShown = false;
	enter(game, exitCode, progress);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 13 && scene && scene->_sceneId == 3331, "the stage 13 runs", game._stage);

	if (!scene)
		return;

	AniObject *boy = game._hero;

	check.expect(boy && boy == scene->aniById(430, 0), "the boy is the animation 430");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot is in the scene");
	check.expect(state._timer4260 && state._timer4260 == findTimer(game, 4260, 120) && state._timer4260->_running, "timer 4260 runs");
	check.expect(state._timer4269 && state._timer4269 == findTimer(game, 4269, 60) && state._timer4269->_running, "timer 4269 runs");

	if (progress & 4) {
		check.expect(scene->aniById(1163, 0) != nullptr, "the animation 1163 joined");
		check.expect(stageVars()._helperTimer && stageVars()._helperTimer == findTimer(game, 1163, 360), "the helper timer exists");
	}

	check.expect(game._parrot.leftLimit() == -200 && game._parrot.rightLimit() == 900 && game._parrot.leftEdgeFree() == 1 && game._parrot.rightEdgeFree() == 1 && game._parrot.hoverOffset() == 60, "limits of the parrot", game._parrot.leftLimit(), game._parrot.rightLimit());
	check.expect(game._scrollLimits._left == -100 && game._scrollLimits._right == Barmalei::backgroundWidth(scene) + 100, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);
	check.expect(state._heldItem == 0, "no held item");

	const int hidden[4] = {4260, 4261, 4439, 4269};

	for (int i = 0; i < 4; i++) {
		AniObject *ani = scene->aniById(hidden[i], 0);

		check.expect(ani && !ani->_shadowsOn, "no shadow", hidden[i]);
	}

	StageVars &vars = stageVars();

	if (progress & 1)
		check.expect(vars._ambientCount == 0 || vars._ambientChance == 90, "no ambient message with the flag 1", vars._ambientCount);
	else
		check.expect(vars._ambientCount == 1 && vars._ambientIds && vars._ambientIds[0] == 4592 && vars._ambientChance == 240, "the ambient message 4592 with chance 240", vars._ambientCount, vars._ambientChance);

	if (exitCode == 0 && (progress & 1))
		check.expect(state._elefShown && scene->aniById(2951, 0) != nullptr, "the elephant joined");
	else
		check.expect(!state._elefShown, "no elephant");

	if (exitCode == 2 && (progress & 2))
		check.expect(state._monkeyShown && scene->aniById(2938, 0) != nullptr, "the monkey joined");
	else
		check.expect(!state._monkeyShown, "no monkey");

	Barmalei::Sound *music = game._sound._music;

	check.expect(music != nullptr || !game._sound.enabled(), "the music of the left stages is set");
}

void testMessages(Game &game, Check &check) {
	WaysState &state = waysState();
	StageVars &vars = stageVars();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 1, 0);

	AniObject *boy = game._hero;

	// 2100
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100 with 1");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 waits");

	// 130/10: exit 0, the music goes on when it is that of the left stages
	game._exitCode = -1;
	game._keepMusic = true;
	sendRecorded(game, 0, 130, 0, 0, 10);
	check.expect(game._advancePending && game._exitCode == 0, "130/10 exits by 0", game._exitCode);
	check.expect(game._keepMusic == (game._sound._music && leftStagesMusicId(game) == game._sound._music->id()), "130/10 keeps the music of the left stages");
	game._advancePending = false;

	// 130/11 and 130/12 with the elephant released and no hint shown: Scene3331_enter(11, 12)
	vars._elefReleased = true;
	vars._helperHintShown = false;
	game._exitCode = -1;
	sendRecorded(game, 0, 130, 0, 0, 11);
	check.expect(vars._helperHintShown && !game._advancePending, "130/11 enters the scene once", game._exitCode);
	check.expect(game._scene->queueById(4428) != nullptr && game.sceneById(429)->queueById(4428) == nullptr, "the queue 4428 is a queue of the scene 3331");
	game._advancePending = false;

	// the hint is shown now: 11 ends by exit 3 (the music stays unless the robbers came), 12 by exit 2
	game._progressFlags = 0;
	game._keepMusic = false;
	sendRecorded(game, 0, 130, 0, 0, 11);
	check.expect(game._advancePending && game._exitCode == 3 && game._keepMusic, "130/11 exits by 3", game._exitCode);
	game._advancePending = false;
	game._progressFlags = 0x40;
	game._keepMusic = false;
	sendRecorded(game, 0, 130, 0, 0, 11);
	check.expect(game._advancePending && game._exitCode == 3 && !game._keepMusic, "130/11 with the flag 0x40 drops the music", game._exitCode);
	game._advancePending = false;
	game._progressFlags = 0;
	game._keepMusic = false;
	sendRecorded(game, 0, 130, 0, 0, 12);
	check.expect(game._advancePending && game._exitCode == 2 && game._keepMusic, "130/12 exits by 2", game._exitCode);
	game._advancePending = false;
	vars._helperHintShown = false;
	vars._elefReleased = false;
	game._keepMusic = false;
	sendRecorded(game, 0, 130, 0, 0, 12);
	check.expect(game._advancePending && game._exitCode == 2 && game._keepMusic, "130/12 without the elephant exits by 2", game._exitCode);
	game._advancePending = false;
	sendRecorded(game, 0, 130, 0, 0, 13);
	check.expect(!game._advancePending, "130/13 does nothing");

	// 285: the boy and the parrot item
	sendRecorded(game, 430, 285);
	sendRecorded(game, 2018, 285);

	// 1011, 1012 of the parrot: the shadow
	AniObject *parrot = game._scene->aniById(560, 0);

	if (parrot) {
		parrot->_shadowsOn = 0;
		sendRecorded(game, 560, 1011, 0, 0, 1039);
		check.expect(parrot->_shadowsOn == 1, "1011/1039 gives a shadow");
		sendRecorded(game, 560, 1012, 0, 0, 1037);
		check.expect(parrot->_shadowsOn == 0, "1012/1037 takes it");
		parrot->_shadowsOn = 0;
		sendRecorded(game, 560, 1011, 0, 0, 1038);
		check.expect(parrot->_shadowsOn == 0, "1011/1038 does not");
	}

	// 1012 of the boy: the item 19 by the movements 3880 and 3883
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) != 0, "1012/3880 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(19) == 0, "1012/3881 gives none");
	sendRecorded(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) != 0, "1012/3883 gives the item 19");
	inventory->setItemState(19, 0);

	// 2004 of the boy: 41 and 42 start the queues 3433 and 3435
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 41);
	check.expect(boy->_messageQueueId != 0, "2004/41 starts a queue", boy->_messageQueueId);
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 42);
	check.expect(boy->_messageQueueId != 0, "2004/42 starts a queue", boy->_messageQueueId);
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 43);
	check.expect(!boy->_messageQueueId, "2004/43 does nothing");

	// 2004 of the parrot: 0 sets 14 lines, 3 and 5 post 1012 with 1048
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechCount() == 14 && game._parrot.speechFlags() == 2, "2004/0 sets 14 lines", game._parrot.speechCount(), game._parrot.speechFlags());
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 1048, "2004/3 posts 1012", g_postedCount);
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 1 && g_posted[0]._z == 1048, "2004/5 posts 1012");

	// 2103 of 151
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103/151 posts 2000");
	sendRecorded(game, 152, 2103);
	check.expect(g_postedCount == 0, "2103/152 posts nothing");

	// 2102: 4269 starts the queue 4263 (a live queue), 4260 starts 866 on 4260 or 4261, 1163 the birds
	const int queues = liveQueues(4263);

	sendRecorded(game, 4269, 2102);
	check.expect(liveQueues(4263) >= queues, "2102/4269 starts the queue 4263");

	AniObject *ani4260 = game._scene->aniById(4260, 0);
	AniObject *ani4261 = game._scene->aniById(4261, 0);

	if (ani4260 && ani4261) {
		bool started = false;

		for (int i = 0; i < 30 && !started; i++) {
			ani4260->_flags &= ~1;
			ani4261->_flags &= ~1;
			sendRecorded(game, 4260, 2102);
			started = (ani4260->_flags & 1) || (ani4261->_flags & 1);
		}

		check.expect(started, "2102/4260 starts an animation");
	}

	bool bird = false;

	for (int i = 0; i < 60 && !bird; i++) {
		const int left = liveQueues(4266) + liveQueues(4267);

		sendRecorded(game, 1163, 2102);
		bird = liveQueues(4266) + liveQueues(4267) > left;
	}

	check.expect(bird, "2102/1163 sends a bird (1 of 3)");
}

void testTick(Game &game, Check &check) {
	WaysState &state = waysState();
	AniObject *boy;

	enter(game, 1, 0);
	boy = game._hero;

	const Common::Rect &view = g_ngi->_sceneRect;

	// the exit to the right: exit 1, the music stays
	state._inputEnabled = 1;
	placeHero(boy, game._scene->_pictureObjects[0]->getFullSize().x + 300, 400, 77);
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 1008);

	if (game._advancePending)
		check.expect(game._exitCode == 1 && game._keepMusic, "the exit to the right gives 1", game._exitCode);

	game._advancePending = false;

	// the exit to the left: the parrot must be left of the view first, then the robbers come
	state._inputEnabled = 1;
	state._robberFirst = false;
	state._robberSecond = false;

	AniObject *parrot = game._scene->aniById(560, 0);

	placeHero(boy, view.left - 300, 400, 16461);
	game._scene->_x = 0;

	if (parrot) {
		parrot->setPos(100, 300);
		sendRecorded(game, 0, 1008);
		check.expect(!state._robberFirst && state._inputEnabled == 1, "the parrot in the view: no robbers");
		parrot->setPos(-20, 300);
		state._inputEnabled = 1;
		placeHero(boy, view.left - 300, 400, 16461);
		sendRecorded(game, 0, 1008);

		if (game._advancePending) {
			debug("DT b2k3331 the exit to the left ended the stage");
			game._advancePending = false;
		}

		check.expect(state._robberFirst && !state._robberSecond && state._inputEnabled == 0, "the first robber scene", state._robberFirst, state._inputEnabled);
		// AniObject_hide does nothing while the animation runs a queue
		check.expect(!(parrot->_flags & 4) || parrot->_messageQueueId, "the parrot is hidden");

		state._inputEnabled = 1;
		placeHero(boy, view.left - 300, 400, 16461);
		parrot->setPos(-20, 300);
		sendRecorded(game, 0, 1008);
		check.expect(state._robberFirst && state._robberSecond && state._inputEnabled == 0, "the second robber scene", state._robberSecond, state._inputEnabled);

		state._inputEnabled = 1;
		placeHero(boy, view.left - 300, 400, 16461);
		game._exitCode = -1;
		sendRecorded(game, 0, 1008);
		check.expect(game._advancePending && game._exitCode == 0, "after both the exit to the left gives 0", game._exitCode);
		game._advancePending = false;
	}

	// the scroll: left of 400 the view goes by -8, else it stops
	state._inputEnabled = 0;
	game._scene->_x = 5;
	boy->setPos(view.left + 100, 400);
	sendRecorded(game, 0, 2001);
	check.expect(game._scene->_x == -8 || heroFacesRight(game), "the view goes left", static_cast<int>(game._scene->_x));
}

void testClicks(Game &game, Check &check) {
	WaysState &state = waysState();

	enter(game, 1, 0);

	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	state._inputEnabled = 0;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 300);
	check.expect(!boy->_messageQueueId, "no walk without input");

	state._inputEnabled = 1;
	placeHero(boy, 400, 330, 16461);
	sendRecorded(game, 0, 1001, 600 - view.left, 330 - view.top);
	check.expect(boy->_messageQueueId != 0 || g_postedCount == 0, "a click walks the boy", boy->_messageQueueId);

	int px = 0;
	int py = 0;

	// the paths 3432 and 3434 walk to (175, 350) and (630, 350) and send 2004 with 41 and 42
	const int hits[2] = {3432, 3434};

	for (int i = 0; i < 2; i++) {
		if (findHit(game, hits[i], px, py)) {
			placeHero(boy, 400, 330, 16461);
			state._inputEnabled = 1;
			boy->_messageQueueId = 0;
			sendRecorded(game, 0, 1001, px, py);

			MessageQueue *queue = queueOfAni(boy);
			bool ends = false;

			if (queue) {
				Command *last = queue->getCommandByIndex(queue->getCount() - 1);

				ends = last && last->_cmd == 17 && last->_messageNum == 2004 && last->_z == 41 + i && last->_parentId == 430;
			} else {
				ends = g_postedCount == 1 && g_posted[0]._cmd == 2004 && g_posted[0]._z == 41 + i;
			}

			check.expect(ends, "the path click ends with 2004", hits[i], 41 + i);
		} else {
			debug("DT b2k3331 the object %d is not in the view: click not tested", hits[i]);
		}
	}
}

} // namespace

bool selfTestB2k3331(const Common::String &tool) {
	if (tool != "b2k3331")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3331) {
		debug("DT %s FAILED the stage 13 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0, 1);
	testInit(*game, check, 0, 0);
	testInit(*game, check, 1, 4);
	testInit(*game, check, 2, 2);
	testInit(*game, check, 2, 0);
	testInit(*game, check, 3, 0);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
