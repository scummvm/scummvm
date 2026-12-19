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
#include "ngi/adv/barmalei2000/scene2937.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void enter(Game &game, int progress, bool progressed) {
	game._exitCode = 0;
	game._progressFlags = progress;
	monkeyState()._progress = progressed;
	game.advance(16);
}

void testInit(Game &game, Check &check, int progress, bool progressed) {
	MonkeyState &state = monkeyState();

	enter(game, progress, progressed);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 16 && scene && scene->_sceneId == 2937, "the stage 16 runs", game._stage);

	if (!scene)
		return;

	check.expect(game._hero && game._hero == scene->aniById(430, 0), "the boy is the animation 430");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot is in the scene");
	check.expect(state._timer && state._timer == findTimer(game, 2938, 12) && !state._timer->_running, "the timer 2938 waits");
	check.expect(state._done == ((progress & 2) != 0), "the monkey is fed by the flag 2", state._done);
	check.expect(state._heldItem == 0, "no held item");
	check.expect(game._parrot.rightLimit() == 400 && game._parrot.leftLimit() == -200 && game._parrot.rightEdgeFree() == 0 && game._parrot.leftEdgeFree() == 1 && game._parrot.hoverOffset() == 60, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());
	check.expect(game._scrollLimits._left == -100 && game._scrollLimits._right == Barmalei::backgroundWidth(scene) - 50, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);
	check.expect(walkLimitRight() == 300 && walkLimitLeft() == 0, "walk limits", walkLimitRight(), walkLimitLeft());

	AniObject *banana = scene->aniById(2947, 0);
	AniObject *monkey = scene->aniById(2938, 0);

	check.expect(banana && monkey && banana->_shadowsOn == 0 && monkey->_shadowsOn == 0, "no shadows for the banana and the monkey");

	if (progress & 4)
		check.expect(scene->aniById(1163, 0) != nullptr, "the animation 1163 joined");

	check.expect(game._sound._music != nullptr || !game._sound.enabled(), "the music is set");
}

void testMessages(Game &game, Check &check) {
	MonkeyState &state = monkeyState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0, false);

	AniObject *monkey = game._scene->aniById(2938, 0);

	// 2100: without the progress and the flag 2 only the values 0 and 7 count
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
	sendRecorded(game, 2938, 2100, 0, 0, 0);
	check.expect(state._timer->_running, "2100 of 2938 starts the timer");
	state._progress = false;
	game._progressFlags = 2;
	sendRecorded(game, 0, 2100, 0, 0, 5);
	check.expect(state._inputEnabled == 5, "2100/5 with the flag 2 takes the value", state._inputEnabled);
	game._progressFlags = 0;

	// 1012: the item 19
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) != 0, "1012/3880 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(19) == 0, "1012/3881 gives none");
	sendRecorded(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) != 0, "1012/3883 gives the item 19");
	inventory->setItemState(19, 0);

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
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._z == 1048, "2004/5 posts 1012");
	state._progress = false;

	// 2103
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103/151 posts 2000");

	// 2102 of 2938: with the monkey fed nothing; else about half of the times a queue
	if (monkey) {
		state._done = true;

		for (int i = 0; i < 20; i++) {
			monkey->_messageQueueId = 0;
			sendRecorded(game, 2938, 2102);
			check.expect(!monkey->_messageQueueId, "the fed monkey plays nothing", i);
		}

		state._done = false;

		int started = 0;

		for (int i = 0; i < 60; i++) {
			monkey->_flags &= ~1;
			monkey->_messageQueueId = 0;
			sendRecorded(game, 2938, 2102);

			if (monkey->_messageQueueId)
				started++;
		}

		check.expect(started > 5 && started < 55, "the monkey starts queues about half of the times", started);
	}
}

void testTick(Game &game, Check &check) {
	enter(game, 0, false);

	AniObject *boy = game._hero;

	// the exit to the left: exit 2, the music stays; no exit to the right here
	placeHero(boy, -300, 400, 16461);
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 2 && game._keepMusic, "the exit to the left gives 2", game._exitCode);
	game._advancePending = false;

	placeHero(boy, Barmalei::backgroundWidth(game._scene) + 300, 400, 77);
	game._exitCode = -1;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending, "no exit to the right");
}

void testClicks(Game &game, Check &check) {
	MonkeyState &state = monkeyState();

	enter(game, 0, false);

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

	// the monkey: a click starts the queue 2944 when it is not fed
	if (findHit(game, 2938, px, py)) {
		AniObject *monkey = game._scene->aniById(2938, 0);

		state._inputEnabled = 1;
		monkey->_flags &= ~1;
		monkey->_messageQueueId = 0;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(monkey->_messageQueueId != 0 || (monkey->_flags & 1), "a click on the monkey starts a queue");

		state._done = true;
		monkey->_flags &= ~1;
		monkey->_messageQueueId = 0;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(!monkey->_messageQueueId, "a click on the fed monkey does nothing");
		state._done = false;
	} else {
		debug("DT b2k2937 the monkey is not in the view: click not tested");
	}

	// the banana without the item: no progress
	if (findHit(game, 2947, px, py)) {
		state._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(!(game._progressFlags & 2) && !state._done, "a click on the banana without an item does not feed");
	} else {
		debug("DT b2k2937 the banana is not in the view: click not tested");
	}

	// the cursor over the monkey and the banana
	state._inputEnabled = 1;
	state._done = false;

	if (findHit(game, 2938, px, py)) {
		game._mouse = Common::Point(px, py);
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "the hand over the monkey", game._cursors.current());
		state._done = true;
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() != Barmalei::kCursorHand, "no hand over the fed monkey", game._cursors.current());
		state._done = false;
	}
}

// the music that the stage keeps comes from a scene that the unload deletes
void testKeptMusic(Game &game, Check &check) {
	Barmalei::SoundList *list = game._sound.enabled() ? game._sound.loadList(3290) : nullptr;

	if (list && list->count()) {
		const Barmalei::Sound *sound = list->at(0);

		check.expect(game._sound.owns(sound), "a loaded sound is owned");
		game._sound.releaseList(3290);
		check.expect(!game._sound.owns(sound), "a sound of a released list is not owned");
	}

	game._keepMusic = true;
	enter(game, 0, false);

	check.expect(!game._sound.enabled() || !game._sound._music || game._sound.owns(game._sound._music), "the kept music is alive");
}

} // namespace

bool selfTestB2k2937(const Common::String &tool) {
	if (tool != "b2k2937")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 2937) {
		debug("DT %s FAILED the stage 16 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0, false);
	testInit(*game, check, 0, true);
	testInit(*game, check, 2, false);
	testInit(*game, check, 4, true);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	testKeptMusic(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
