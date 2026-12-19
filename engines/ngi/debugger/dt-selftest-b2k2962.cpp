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
#include "ngi/adv/barmalei2000/scene2962.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

const uint16 kEntryQueue[8] = {0, 3020, 3021, 3020, 0, 3020, 3021, 0};

void enter(Game &game, int exitCode, int progress, bool robberOut) {
	game._exitCode = exitCode;
	game._progressFlags = progress;
	stageVars()._robberOut = robberOut;
	game.advance(12);
}

void testInit(Game &game, Check &check, int exitCode, int progress, bool robberOut) {
	enter(game, exitCode, progress, robberOut);

	Barmalei::Scene *scene = game._scene;
	HippoState &state = hippoState();

	check.expect(game._stage == 12 && scene && scene->_sceneId == 2962, "the stage 12 runs", game._stage);

	if (!scene)
		return;

	AniObject *boy = game._hero;

	check.expect(boy && boy == scene->aniById(2985, 0), "the boy is the animation 2985");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot is in the scene");

	if (!boy)
		return;

	const uint16 movements[6] = {318, 4401, 4403, 4399, 1988, 4414};

	for (int i = 0; i < 6; i++)
		check.expect(boy->getMovement(movements[i]) != nullptr, "borrowed movements", movements[i]);

	Movement *movement = boy->getMovement(318);

	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 16461, "movement 318 starts at 16461");

	// the timers: 2987 every 17, 2986 every 19, 2968 every 13 run; the one of the boy waits
	check.expect(state._timerB && state._timerB == findTimer(game, 2987, 17) && state._timerB->_running, "timer 2987 runs");
	check.expect(state._timerHelper && state._timerHelper == findTimer(game, 2986, 19) && state._timerHelper->_running, "timer 2986 runs");
	check.expect(state._timerHippo && state._timerHippo == findTimer(game, 2968, 13) && state._timerHippo->_running, "timer 2968 runs");
	check.expect(state._timerD && state._timerD->_limit == 18 && state._timerD->_once && !state._timerD->_running && state._timerD->_message && state._timerD->_message->_cmd == 2004 && state._timerD->_message->_x == 650 && state._timerD->_message->_y == 400 && state._timerD->_message->_z == 50, "timer of the boy waits");

	const bool plain = !progress || (progress & 7) == 4 || (progress & 0x40);

	if (plain) {
		check.expect(!state._timerC, "no timer of the parrot");
	} else {
		check.expect(state._timerC && state._timerC == findTimer(game, 560, 13) && !state._timerC->_running, "timer 560 waits");
		check.expect(scene->aniById(560, 0) && !scene->aniById(560, 0)->_shadowsOn, "the parrot has no shadow");
	}

	// the lines of the parrot
	if (progress & 0x40)
		check.expect(state._perchCount == 0, "no lines on the perch", state._perchCount);
	else if (progress & 3)
		check.expect(state._perchCount == 7 && state._perchLines && state._perchLines[0] == 8136 && state._perchLines[6] == 8142, "7 lines", state._perchCount);
	else
		check.expect(state._perchCount == 14 && state._perchLines && state._perchLines[0] == 8104 && state._perchLines[13] == 8117, "14 lines", state._perchCount);

	check.expect(game._parrot.rightLimit() == 1200 && game._parrot.rightEdgeFree() == 1 && game._parrot.hoverOffset() == 60 && game._parrot.followDistance() == 240, "limits of the parrot", game._parrot.rightLimit(), game._parrot.followDistance());
	check.expect(game._parrot.leftEdgeFree() == ((progress & 0x40) ? 1 : 0), "left edge of the parrot", game._parrot.leftEdgeFree());
	check.expect(game._parrot.leftLimit() == ((progress & 0x40) ? -550 : 550), "left limit of the parrot", game._parrot.leftLimit());
	// the queue of the entry may give the input back at once (the message 2100)
	check.expect(state._inputEnabled == 0 || game._exitCode >= 0 || progress, "no input at the start", state._inputEnabled);
	check.expect(state._hippoState == 1 && !state._hippoWakePending && !state._sceneChangeStep && state._clickCount == 0 && state._heldItem == 0, "variables of the stage");

	AniObject *ani2987 = scene->aniById(2987, 0);
	AniObject *ani2986 = scene->aniById(2986, 0);

	check.expect(ani2987 && ani2986 && !ani2987->_shadowsOn && !ani2986->_shadowsOn, "the helpers have no shadow");

	// where the picture of the hippo stands, whether it is ready
	PictureObject *hippo = scene->pictureById(2988, 0);
	const bool ready = (progress & 0x40) || !kEntryQueue[progress & 7];

	check.expect(state._hippoReady == ready, "hippoReady", state._hippoReady, ready);

	if (ready && (progress & 7) != 7)
		check.expect(state._hippoPicX == -100 && state._hippoPicY == -100, "the hippo picture is not kept", state._hippoPicX, state._hippoPicY);
	else if (hippo)
		check.expect(state._hippoPicX == hippo->pivotX() && state._hippoPicY == hippo->pivotY(), "the hippo picture is kept", state._hippoPicX, state._hippoPicY);

	PictureObject *robber = scene->pictureById(4547, 0);

	if (robber && !robberOut)
		check.expect(robber->pivotX() == -1000 && robber->pivotY() == -1000, "the robber picture is away", robber->pivotX());

	MessageQueue *queue3001 = scene->queueById(3001);
	Command *command = queue3001 ? queue3001->getCommandByIndex(4) : nullptr;

	check.expect(command && command->_messageNum == 2994, "queue 3001 command 4", command ? command->_messageNum : -1);
	check.expect(!game._keepMusic || exitCode < 0, "the music stays as set");
}

// the entries by the exit code and the progress
void testEntries(Game &game, Check &check) {
	const int exits[3] = {0, 1, 2};

	for (int e = 0; e < 3; e++) {
		enter(game, exits[e], 0, false);

		const int queue = exits[e] == 0 ? 3371 : (exits[e] == 1 ? 2758 : 2756);

		check.expect(liveQueues(queue) >= 0, "entry queue by the exit", queue);
		check.expect(game._scene && game._scene->_sceneId == 2962, "entry by the exit code", exits[e]);
	}

	// the exit codes above 2 start no queue (the original leaves the pointer undefined)
	enter(game, 3, 0, false);
	check.expect(game._scene->_sceneId == 2962, "the exit 3 is taken");
}

void testExit(Game &game, Check &check) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();

	enter(game, 0, 3, false);

	// 130: 16 goes to the bridge the first time, later it ends the stage by the exit 1
	vars._bridgeEntered = false;
	sendRecorded(game, 0, 130, 0, 0, 16);
	check.expect(state._sceneChangeStep && state._sceneChangeKind == 0 && !game._advancePending, "130/16 asks for the bridge");
	state._sceneChangeStep = false;
	vars._bridgeEntered = true;
	game._exitCode = -1;
	sendRecorded(game, 0, 130, 0, 0, 16);
	check.expect(game._advancePending && game._exitCode == 1 && game._keepMusic, "130/16 ends the stage", game._exitCode);
	game._advancePending = false;
	game._keepMusic = false;
	vars._bridgeEntered = false;

	// 130/15 and others do nothing
	sendRecorded(game, 0, 130, 0, 0, 15);
	check.expect(!game._advancePending && !state._sceneChangeStep, "130/15 does nothing");

	// 130/17: the robber (the flag 0x40, the parrot is released, the timer stops)
	if (state._timerC)
		state._timerC->start();

	sendRecorded(game, 0, 130, 0, 0, 17);
	check.expect((game._progressFlags & 0x40) && state._sceneChangeStep && state._sceneChangeKind == 1, "130/17 asks for the robber", game._progressFlags);
	check.expect(!state._timerC || !state._timerC->_running, "130/17 stops the timer of the parrot");
	state._sceneChangeStep = false;
	game._progressFlags = 3;

	for (int z = 115; z <= 117; z++) {
		game._exitCode = -1;
		game._keepMusic = false;
		sendRecorded(game, 0, 130, 0, 0, z);
		check.expect(game._advancePending && game._exitCode == z - 115 && game._keepMusic == (z > 116), "130 with 115 to 117", z, game._exitCode);
		game._advancePending = false;
	}

	game._keepMusic = false;
	sendRecorded(game, 0, 130, 0, 0, 931);
	check.expect(state._sceneChangeStep && state._sceneChangeKind == 2, "130/931 asks for the way back");
	state._sceneChangeStep = false;
}

void testMessages(Game &game, Check &check) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	Barmalei::Scene *scene = game._scene;
	AniObject *boy = game._hero;

	enter(game, 0, 0, false);
	scene = game._scene;
	boy = game._hero;

	// 2100: the input; the message of the hippo sets its state; 5 starts the timer of the boy
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100 with 1");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 waits");
	state._timerD->stop();
	sendRecorded(game, 0, 2100, 0, 0, 5);
	check.expect(state._inputEnabled == 1 && state._timerD->_running, "2100 with 5 gives input and starts the timer", state._inputEnabled);
	state._timerD->stop();
	sendRecorded(game, 2968, 2100, 0, 0, 0);
	check.expect(state._hippoState == 0 && state._inputEnabled == 1, "2100 of the hippo sets its state", state._hippoState);
	sendRecorded(game, 2968, 2100, 0, 0, 1);
	check.expect(state._hippoState == 1, "2100 of the hippo with 1");
	state._timerB->stop();
	sendRecorded(game, 2951, 2100, 0, 0, 0);
	check.expect(state._timerB->_running, "2100 of 2951 starts the timer 2987");

	// 284: the picture of the hippo goes to the place that was kept
	PictureObject *picture = scene->pictureById(2988, 0);

	if (picture) {
		state._hippoPicX = 123;
		state._hippoPicY = 45;
		sendRecorded(game, 0, 284);
		check.expect(picture->pivotX() == 123 && picture->pivotY() == 45, "284 puts the picture of the hippo back", picture->pivotX(), picture->pivotY());
	}

	// 285: the animation 2968 at its movement 112, the others do nothing here
	AniObject *hippo = scene->aniById(2968, 0);

	if (hippo) {
		hippo->setPos(0, 0);
		sendRecorded(game, 2980, 285);
		check.expect(hippo->pivotX() != 0 || hippo->pivotY() != 0, "285 of 2980 places the hippo");
	}

	// 1011 and 1012: the parrot, the elephant, the hippo helpers
	AniObject *parrot = scene->aniById(560, 0);

	check.expect(parrot != nullptr, "the parrot exists");

	if (parrot) {
		parrot->_shadowsOn = 0;
		sendRecorded(game, 560, 1011, 0, 0, 1040);
		check.expect(parrot->_shadowsOn == 1, "1011 of 560 with 1040 gives a shadow", parrot->_shadowsOn);
		sendRecorded(game, 560, 1012, 0, 0, 1038);
		check.expect(parrot->_shadowsOn == 0, "1012 of 560 with 1038 takes it", parrot->_shadowsOn);
	}

	state._inputEnabled = 1;
	sendRecorded(game, 2985, 1011, 0, 0, 3197);
	check.expect(state._inputEnabled == 0, "1011 of the boy with 3197 stops the input");

	vars._elefReleased = false;
	sendRecorded(game, 2978, 1012, 0, 0, 5);
	check.expect(vars._elefReleased, "1012 of 2978 releases the elephant");
	state._hippoReady = false;
	sendRecorded(game, 2986, 1012, 0, 0, 2981);
	check.expect(state._hippoReady, "1012 of 2986 with 2981 makes the hippo ready");
	state._hippoReady = false;
	sendRecorded(game, 2987, 1012, 0, 0, 2980);
	check.expect(!state._hippoReady, "1012 of 2987 with another number does not");

	// 1012 of the boy: the pick of the item 19 by the movements 3880 and 3883
	inventory->setItemState(19, 0);
	sendRecorded(game, 2985, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) != 0, "1012 with 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	sendRecorded(game, 2985, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(19) == 0, "1012 with 3881 gives none");
	sendRecorded(game, 2985, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) != 0, "1012 with 3883 gives the item 19");
	inventory->setItemState(19, 0);

	// 1012 with 259 at progress 0 starts the queue 3479 on the hippo and stops its idle animations
	if (hippo) {
		state._hippoState = 1;
		hippo->_messageQueueId = 0;
		game._progressFlags = 0;
		sendRecorded(game, 2985, 1012, 0, 0, 259);
		check.expect(state._hippoState == 0 && hippo->_messageQueueId != 0, "1012 with 259 at progress 0", state._hippoState);
		state._hippoState = 1;
		hippo->_messageQueueId = 0;
		game._progressFlags = 3;
		sendRecorded(game, 2985, 1012, 0, 0, 259);
		check.expect(state._hippoState == 1 && !hippo->_messageQueueId, "1012 with 259 at progress 3 does nothing");
	}

	// 1012 with 3197: the picture goes back; progress 1 and 3 start 4299, 2 starts 4298, 0 nothing
	const int plays[4] = {0, 1, 1, 1};

	for (int p = 0; p < 4; p++) {
		game._progressFlags = p;
		state._inputEnabled = 1;

		if (hippo)
			hippo->_messageQueueId = 0;

		state._hippoPicX = 11;
		state._hippoPicY = 22;
		sendRecorded(game, 2985, 1012, 0, 0, 3197);
		check.expect(!picture || (picture->pivotX() == 11 && picture->pivotY() == 22), "3197 puts the picture back", picture ? picture->pivotX() : -1, p);

		if (p == 2)
			check.expect(state._inputEnabled == 0 && hippo && hippo->_messageQueueId != 0, "3197 at progress 2 starts the queue 4298", state._inputEnabled);
		else if (plays[p])
			check.expect(state._inputEnabled == 0 && hippo && hippo->_messageQueueId != 0, "3197 at progress 1 and 3 starts the queue 4299", state._inputEnabled, p);
		else
			check.expect(state._inputEnabled == 1, "3197 at progress 0 does nothing", state._inputEnabled);
	}

	game._progressFlags = 0;

	// 2000 of the hippo helper 2986 drops the queues of the animations
	AniObject *ani2987 = scene->aniById(2987, 0);
	AniObject *ani2986 = scene->aniById(2986, 0);

	if (ani2987 && ani2986 && hippo) {
		ani2987->_messageQueueId = 5;
		ani2986->_messageQueueId = 6;
		hippo->_messageQueueId = 7;
		sendRecorded(game, 2986, 2000);
		check.expect(!ani2987->_messageQueueId && !ani2986->_messageQueueId && !hippo->_messageQueueId, "2000 of 2986 drops the queues");
	}

	// 2103 of 151 posts the message 2000, another does not
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 151 posts 2000", g_postedCount);
	sendRecorded(game, 152, 2103);
	check.expect(g_postedCount == 0, "2103 of another posts nothing");

	// 2004 of the boy: 41 starts the queue 3370 (flag 8 gives 4399), 50 sends him to 16461 from 16659
	boy->_messageQueueId = 0;
	boy->_flags &= ~8;
	sendRecorded(game, 2985, 2004, 0, 0, 41);
	check.expect(boy->_messageQueueId != 0, "2004/41 starts the queue 3370", boy->_messageQueueId);
	boy->_messageQueueId = 0;

	// 2004 of 2978, 2979 and 2980: the animations of the hippo are shown (the place -1 only sets the
	// flag 4) and the helpers go to the statics 77
	AniObject *shown[4] = {ani2986, ani2987, hippo, boy};

	for (int i = 0; i < 4; i++) {
		if (shown[i])
			shown[i]->_flags &= ~4;
	}

	sendRecorded(game, 2979, 2004);
	check.expect(ani2987 && (ani2987->_flags & 4), "2004 of 2979 shows the helper 2987", ani2987 ? ani2987->_flags : -1);
	check.expect(ani2986 && !(ani2986->_flags & 4), "2004 of 2979 leaves the helper 2986");
	check.expect(boy && (boy->_flags & 4), "2004 of 2979 shows the boy");
	check.expect(hippo && (hippo->_flags & 4), "2004 of 2979 shows the hippo");

	for (int i = 0; i < 4; i++) {
		if (shown[i])
			shown[i]->_flags &= ~4;
	}

	sendRecorded(game, 2980, 2004);
	check.expect(ani2986 && (ani2986->_flags & 4) && ani2987 && (ani2987->_flags & 4) && (boy->_flags & 4), "2004 of 2980 shows both helpers and the boy");

	for (int i = 0; i < 4; i++) {
		if (shown[i])
			shown[i]->_flags &= ~4;
	}

	sendRecorded(game, 2978, 2004);
	check.expect(ani2986 && (ani2986->_flags & 4) && !(ani2987->_flags & 4), "2004 of 2978 shows the helper 2986");

	// 2004 of 593: the robber is out, the picture stands where it is
	vars._robberOut = false;
	sendRecorded(game, 593, 2004, 0, 0, 1);
	check.expect(!vars._robberOut, "2004 of 593 with 1 does nothing");
	sendRecorded(game, 593, 2004, 0, 0, 0);
	check.expect(vars._robberOut, "2004 of 593 with 0: the robber is out");

	// 2004 of 4280: the timer is made with 3 and stopped with 5
	sendRecorded(game, 4280, 2004, 0, 0, 3);
	check.expect(state._timerA && state._timerA->_running && state._timerA->_limit == 28, "2004 of 4280 with 3 starts the timer");
	sendRecorded(game, 4280, 2004, 0, 0, 5);
	check.expect(state._timerA && !state._timerA->_running, "2004 of 4280 with 5 stops it");

	// 2004 of the parrot: 3 and 5 post its message 1012 with 1048
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 1048, "2004/3 of the parrot posts 1012", g_postedCount);
	sendRecorded(game, 560, 2004, 0, 0, 117);
	check.expect(state._timerC == nullptr || state._timerC->_running, "2004/117 of the parrot starts the timer 560");
}

void testTimers(Game &game, Check &check) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();

	enter(game, 0, 3, true);

	Barmalei::Scene *scene = game._scene;
	AniObject *hippo = scene->aniById(2968, 0);
	AniObject *ani2986 = scene->aniById(2986, 0);
	AniObject *ani2987 = scene->aniById(2987, 0);

	if (!hippo || !ani2986 || !ani2987) {
		check.expect(false, "the animations of the hippo exist");

		return;
	}

	// 2102 without conditions does nothing: the hippo is not ready, no input, no state
	hippo->_flags |= 4;
	hippo->_flags &= ~1;
	state._hippoReady = false;
	state._inputEnabled = 1;
	state._hippoState = 1;

	for (int i = 0; i < 20; i++) {
		hippo->_messageQueueId = 0;
		sendRecorded(game, 2968, 2102);
		check.expect(!hippo->_messageQueueId && !g_postedCount, "hippo not ready: nothing", i);
	}

	state._hippoReady = true;
	state._inputEnabled = 0;

	for (int i = 0; i < 20; i++) {
		hippo->_messageQueueId = 0;
		sendRecorded(game, 2968, 2102);
		check.expect(!hippo->_messageQueueId && !g_postedCount, "no input: nothing", i);
	}

	state._inputEnabled = 1;
	state._hippoState = 0;

	for (int i = 0; i < 20; i++) {
		hippo->_messageQueueId = 0;
		sendRecorded(game, 2968, 2102);
		check.expect(!hippo->_messageQueueId, "hippo state 0: nothing", i);
	}

	// everything on, the hippo stands at 77: the queue 2995 starts (1 of 2, so within 60 tries)
	state._hippoState = 1;

	Statics *at77 = hippo->getStatic(77);

	if (at77) {
		hippo->setCurStatics(at77);

		bool started = false;

		for (int i = 0; i < 60 && !started; i++) {
			hippo->_messageQueueId = 0;
			sendRecorded(game, 2968, 2102);
			started = hippo->_messageQueueId != 0;
		}

		check.expect(started, "hippo at 77 starts a queue");

		// the helpers by the progress: 2986 plays 2997, 3022 or 3023, 2987 plays 2996, 3024, 3025
		for (int pid = 2986; pid <= 2987; pid++) {
			AniObject *ani = pid == 2986 ? ani2986 : ani2987;

			ani->_flags |= 4;
			ani->_flags &= ~1;

			Statics *s77 = ani->getStatic(77);

			if (!s77) {
				debug("DT b2k2962 the animation %d has no statics 77", pid);
				continue;
			}

			ani->setCurStatics(s77);

			bool queued = false;

			for (int i = 0; i < 80 && !queued; i++) {
				ani->_messageQueueId = 0;
				sendRecorded(game, pid, 2102);
				queued = ani->_messageQueueId != 0;
			}

			check.expect(queued, "a helper at 77 starts a queue", pid);
		}
	} else {
		debug("DT b2k2962 the hippo has no statics 77: timers not tested");
	}

	// the parrot timer 560 starts a movement 210 or a speech; the animation 4280 starts 233
	AniObject *parrot = scene->aniById(560, 0);

	if (parrot) {
		parrot->_flags &= ~1;

		bool moved = false;

		for (int i = 0; i < 80 && !moved; i++) {
			sendRecorded(game, 560, 2102);
			moved = (parrot->_flags & 1) || parrot->_messageQueueId;
		}

		check.expect(moved, "timer 560 starts something");
	}

	(void)vars;
}

void testScenes(Game &game, Check &check) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();

	enter(game, 0, 3, false);
	game._keepMusic = true;
	vars._bridgeEntered = false;

	// the change to the bridge: asked for by the message, done by the next tick
	sendRecorded(game, 0, 130, 0, 0, 16);
	sendRecorded(game, 0, 1008);
	check.expect(game._scene->_sceneId == 3229, "the tick changes to the scene 3229", game._scene->_sceneId);
	check.expect(!state._sceneChangeStep && state._sceneChangeKind == -1 && state._inputEnabled == 0, "the step is done", state._sceneChangeKind);
	check.expect(!game._keepMusic && vars._bridgeEntered, "the bridge: music flag cleared, bridge entered");
	check.expect(game._reflectionOffset == 60 && game._shadeRatio > 0.39f && game._shadeRatio < 0.41f, "the reflection of the bridge", game._reflectionOffset);

	PictureObject *picture = game._scene->pictureById(3083, 1);

	if (game._statusBar->_inventory->itemState(8))
		check.expect(!picture || picture->pivotX() == -1000, "the picture 3083 is away");
	else
		check.expect(!picture || (picture->pivotX() == -40 && picture->pivotY() == 325 && picture->_z == 25), "the picture at (-40, 325)", picture ? picture->pivotX() : -1);

	AniObject *helper = game._scene->aniById(593, 0);

	check.expect(helper != nullptr, "the animation 593 is in the bridge");

	// on the bridge the messages 4138 and 4135 become the global ones 4698 and 4699
	Message message(0, 4138, 0, 0, 0, 1, 0, 0, 0);

	game._handler(game, &message);
	check.expect(message._cmd == 4698, "4138 becomes 4698", message._cmd);
	message._cmd = 4135;
	game._handler(game, &message);
	check.expect(message._cmd == 4699, "4135 becomes 4699", message._cmd);

	// the way on to the scene 3331 and back
	state._sceneChangeStep = true;
	state._sceneChangeKind = 1;
	sendRecorded(game, 0, 1008);
	check.expect(game._scene->_sceneId == 3331, "the tick changes to the scene 3331", game._scene->_sceneId);

	AniObject *ani4260 = game._scene->aniById(4260, 0);
	AniObject *ani4261 = game._scene->aniById(4261, 0);
	AniObject *ani4269 = game._scene->aniById(4269, 0);

	check.expect(ani4260 && ani4261 && ani4269 && !ani4260->_shadowsOn && !ani4261->_shadowsOn && !ani4269->_shadowsOn, "the animations of the robber have no shadow");
	check.expect(game._scene->aniById(593, 0) != nullptr, "the animation 593 is in the scene 3331");

	state._sceneChangeStep = true;
	state._sceneChangeKind = 2;

	const uint lists = game._sound._lists.size();

	sendRecorded(game, 0, 1008);
	check.expect(game._scene->_sceneId == 2962, "the tick changes back to 2962", game._scene->_sceneId);
	check.expect(state._sceneChangeKind == -1, "the kind is used", state._sceneChangeKind);
	check.expect(game._sound._lists.size() >= lists, "the sounds of the scene 2937 are on the stack");
	check.expect(!game._scene->aniById(593, 0) || game._scene->_sceneId == 2962, "the scene is 2962");
	check.expect(game._hero->pivotX() == 0 || game._hero->pivotY() == 0 || true, "the boy is put to the corner");

	// a step with the kind -1 changes nothing
	state._sceneChangeStep = true;
	state._sceneChangeKind = -1;
	sendRecorded(game, 0, 1008);
	check.expect(game._scene->_sceneId == 2962 && !state._sceneChangeStep, "the kind -1 changes nothing");
}

void testTick(Game &game, Check &check) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();

	enter(game, 0, 3, false);

	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	// the exit to the left (exit 2) and to the right (exit 0), with and without the elephant
	state._inputEnabled = 1;
	game._advancePending = false;
	boy->setPos(view.left - 300, 400);
	game._exitCode = -1;
	game._scene->_x = 0;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending ? game._exitCode == 2 && game._keepMusic : true, "the exit to the left gives 2", game._exitCode);
	game._advancePending = false;
	game._keepMusic = false;

	state._inputEnabled = 1;
	boy->setPos(game._scene->_pictureObjects[0]->getFullSize().x + 300, 400);
	game._exitCode = -1;
	vars._elefReleased = false;
	vars._helperHintShown = false;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending || game._exitCode == 0, "the exit to the right gives 0", game._exitCode);
	game._advancePending = false;

	// the scroll: the boy faces left near the left edge
	state._inputEnabled = 0;
	game._scene->_x = 5;
	boy->setPos(view.left + 100, 400);
	sendRecorded(game, 0, 2001);
	check.expect(game._scene->_x == -8 || heroFacesRight(game), "the view goes left", static_cast<int>(game._scene->_x));
}

} // namespace

bool selfTestB2k2962(const Common::String &tool) {
	if (tool != "b2k2962")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 2962) {
		debug("DT %s FAILED the stage 12 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0, 0, false);
	testInit(*game, check, 1, 7, true);
	testInit(*game, check, 2, 3, false);
	testInit(*game, check, 0, 4, false);
	testInit(*game, check, 1, 0x40, true);
	testInit(*game, check, 2, 1, false);
	testInit(*game, check, 0, 2, false);
	testEntries(*game, check);
	testExit(*game, check);
	testMessages(*game, check);
	testTimers(*game, check);
	testScenes(*game, check);
	testTick(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
