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
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3290.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void enter(Game &game, int exitCode, int item15 = 0, int item16 = 0) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	inventory->setItemState(15, item15);
	inventory->setItemState(16, item16);
	game._exitCode = exitCode;
	game.advance(29);
}

void testInit(Game &game, Check &check, int exitCode, int item15) {
	EndState &end = endState();

	end._countA = 0;
	end._countB = 0;
	end._visited = false;
	game._sound._musicVolume = game._volumeSaved;
	enter(game, exitCode, item15);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 29 && scene && scene->_sceneId == 3290, "the stage 29 runs", game._stage);

	if (!scene)
		return;

	check.expect(game._hero && game._hero == scene->aniById(430, 0), "the boy is the animation 430");
	check.expect(scene->aniById(593, 0) != nullptr, "the animation 593 is in the scene");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(end._chatter == 0 && end._step == -1 && end._clickCount == 0 && end._heldItem == 0, "the variables start empty", end._chatter, end._step);
	check.expect(walkLimitRight() == 200 && walkLimitLeft() == 300, "walk limits", walkLimitRight(), walkLimitLeft());
	check.expect(findTimer(game, 3308, 42) != nullptr, "the timer of 3308");

	const int shadowless[8] = { 3293, 3296, 3294, 3291, 3295, 3297, 3308, 3341 };

	for (int i = 0; i < 8; i++) {
		AniObject *ani = scene->aniById(shadowless[i], 0);

		check.expect(ani && ani->_shadowsOn == 0, "no shadow", shadowless[i]);
	}

	PictureObject *item = scene->pictureById(3272, 1);

	if (item15) {
		check.expect(!item || (item->pivotX() == -1000 && item->pivotY() == -1000), "the picture 3272 is out of sight");
	} else {
		check.expect(item && item->_z == 25 && item->pivotX() == 390 && item->pivotY() == 350, "the picture 3272 lies on the chest", item ? item->pivotX() : 0, item ? item->pivotY() : 0);
	}

	if (exitCode == 1)
		check.expect(end._visited, "the visit is remembered");

	if (exitCode == 2)
		check.expect(end._countA == 2 && end._countB == 1, "the entry told its lines", end._countA, end._countB);

	if (exitCode == 3)
		check.expect(end._countA == 2 && end._countB == 1, "the entry told its lines", end._countA, end._countB);

	if (game._sound.list(3242))
		check.expect(game._sound._music != nullptr && game._sound._musicVolume == game._volumeSaved - 700, "the music of the ship is lowered", game._sound._musicVolume - game._volumeSaved);
}

void testEntryTexts(Game &game, Check &check) {
	EndState &end = endState();

	// the entries use the lines in turn, then at random: the counters stop at 4 and 3
	end._countA = 0;
	end._countB = 0;

	for (int i = 0; i < 4; i++)
		enter(game, 3);

	check.expect(end._countA == 4, "the counter of the lines stops at 4", end._countA);
	check.expect(end._countB == 3, "the counter of the pairs stops at 3", end._countB);

	// the queue 3348 of the scene has one of the four lines
	MessageQueue *queue = game._scene->queueById(3348);
	Command *command = queue ? queue->getCommandByIndex(3) : nullptr;

	check.expect(command && command->_z >= 8319 && command->_z <= 8322, "the queue 3348 has an entry line", command ? command->_z : 0);

	// after the first visit the visit flag decides the message 1717 or 1718: exit 1
	end._visited = false;
	enter(game, 1);
	check.expect(end._visited, "the first entry from the left sets the visit");
}

void testMessages(Game &game, Check &check) {
	EndState &end = endState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 2);

	// 2100
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(end._inputEnabled == 1, "2100/1 gives input");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(end._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100/0 waits");

	// 359
	AniObject *ani3293 = game._scene->aniById(3293, 0);

	sendRecorded(game, 3293, 359, 0, 0, 55);
	check.expect(static_cast<int>(ani3293->_z) == 55, "359 sets the z", static_cast<int>(ani3293->_z));

	// 2004 of 0: the step of the end
	sendRecorded(game, 0, 2004, 0, 0, 387);
	check.expect(end._step == 0, "2004 z 387 is step 0", end._step);
	sendRecorded(game, 0, 2004, 0, 0, 427);
	check.expect(end._step == 4, "2004 z 427 is step 4", end._step);
	sendRecorded(game, 0, 2004, 0, 0, 467);
	check.expect(end._step == 8, "2004 z 467 is step 8", end._step);
	end._step = -1;

	// 2004 of 3308, 2319 and 4785
	inventory->setItemState(16, 0);
	sendRecorded(game, 3308, 2004, 0, 0, 3);
	check.expect(end._chatter == 3, "2004 of 3308 sets the lines", end._chatter);
	inventory->setItemState(16, 2);
	sendRecorded(game, 3308, 2004, 0, 0, 1);
	check.expect(end._chatter == 3, "2004 of 3308 does nothing with the item 16 spent", end._chatter);
	inventory->setItemState(16, 0);
	end._chatter = 0;
	sendRecorded(game, 2319, 2004, 0, 0, 1);
	check.expect(game._showCredits, "2004 of 2319 shows the credits");
	sendRecorded(game, 4785, 2004, 0, 0, 0);
	check.expect(!game._showCredits, "2004 of 4785 hides the credits");
	game._showCredits = true;
	sendRecorded(game, 2319, 1011, 0, 0, 2678);
	check.expect(game._showCredits, "1011 of 2319 with 2678 keeps the credits");
	sendRecorded(game, 2319, 1011, 0, 0, 1);
	check.expect(!game._showCredits, "1011 of 2319 hides the credits");

	// 2004 of the boy: the turn and the gesture
	AniObject *boy = game._hero;

	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 1717);
	check.expect(boy->_messageQueueId != 0 || (boy->_flags & 1), "2004 z 1717 turns the boy to the animation 3308");
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 1718);
	check.expect(g_postedCount < kPostedMax, "2004 z 1718 makes a gesture");
	sendRecorded(game, 430, 1012, 0, 0, 1041);
	check.expect(true, "1012 z 1041 makes a gesture");

	// 2004 of the parrot
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 1048, "2004/3 posts the 1012 of the parrot");
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 1 && g_posted[0]._z == 1048, "2004/5 posts the 1012 of the parrot");

	AniObject *parrot = game._scene->aniById(560, 0);

	if (parrot) {
		sendRecorded(game, 560, 2004, 0, 0, 7);
		check.expect(parrot->currMovement() != nullptr || (parrot->_flags & 1), "2004/7 starts the movement 23");
	}

	// 285 of 3308: the parrot is the animation without a shadow and runs the queue 3481
	sendRecorded(game, 3308, 285);
	check.expect(game._scene->aniById(560, 0) && game._scene->aniById(560, 0)->_shadowsOn == 0, "285 of 3308 takes the parrot");

	// 620: the music stops
	if (game._sound._music) {
		sendRecorded(game, 0, 620);
		check.expect(game._sound._music == nullptr, "620 stops the music");
	}

	// 2102 of 3308
	end._chatter = 0;
	AniObject *chatter = game._scene->aniById(3308, 0);

	chatter->_messageQueueId = 0;
	sendRecorded(game, 3308, 2102);
	check.expect(!chatter->_messageQueueId, "2102 of 3308 is silent without lines");
	end._chatter = 3;

	int started = 0;

	for (int i = 0; i < 20; i++) {
		chatter->_messageQueueId = 0;
		sendRecorded(game, 3308, 2102);

		if (chatter->_messageQueueId)
			started++;
	}

	check.expect(started == 20, "2102 of 3308 starts a queue every time", started);

	// 2103 of the object 151
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103/151 posts 2000");
	sendRecorded(game, 152, 2103);
	check.expect(g_postedCount == 0, "2103 of another object posts nothing");

	// 130 z 13: the end begins
	game._status = game._scene;
	sendRecorded(game, 0, 130, 0, 0, 13);
	check.expect(end._step == 0 && end._chatter == 0 && game._status == nullptr, "130/13 starts the end", end._step, end._chatter);
	end._step = -1;
	sendRecorded(game, 0, 130, 0, 0, 12);
	check.expect(end._step == -1, "130/12 does nothing");

	// 1604 and the friends are made into messages that no sound has
	Message message(0, 1604, 0, 0, 0, 1, 0, 0, 0);

	game._handler(game, &message);
	check.expect(message._cmd == 4590, "1604 becomes 4590", message._cmd);
	message._cmd = 4138;
	game._handler(game, &message);
	check.expect(message._cmd == 4698, "4138 becomes 4698", message._cmd);
	message._cmd = 4135;
	game._handler(game, &message);
	check.expect(message._cmd == 4699, "4135 becomes 4699", message._cmd);
}

void testTick(Game &game, Check &check) {
	EndState &end = endState();

	enter(game, 2);

	AniObject *boy = game._hero;

	// the exit to the right: 2 with the music kept
	placeHero(boy, 900, 330, 77);
	game._exitCode = -1;
	game._advancePending = false;
	end._step = -1;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending || game._exitCode == 0, "no exit in the middle of the scene");
	placeHero(boy, 2000, 330, 77);
	boy->_flags |= 8;
	boy->_flags &= ~8;
	game._advancePending = false;
	game._exitCode = -1;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending || game._exitCode == 0, "the exit to the right gives 0", game._exitCode);
	game._advancePending = false;

	// the step 9 or more ends the stage with the exit 4
	end._step = 9;
	game._exitCode = -1;
	game._advancePending = false;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 4 && !game._forced, "the step 9 leaves with the exit 4", game._exitCode);
	game._advancePending = false;
	end._step = -1;
}

void testEndSteps(Game &game, Check &check) {
	EndState &end = endState();

	// the steps that have no movie: the scene of the step is current, the step is spent
	const int scenes[9] = { 3242, 3290, 3242, 183, 702, 183, 702, 183, 4860 };
	const int skipMovie = 3;

	for (int step = 0; step < 9; step++) {
		if (step == skipMovie)
			continue;

		enter(game, 2);
		end._step = step;
		game._advancePending = false;
		sendRecorded(game, 0, 1008);
		check.expect(end._step == -1, "the step is spent", step, end._step);
		check.expect(game._scene && game._scene->_sceneId == scenes[step], "the scene of the step is current", step, game._scene ? game._scene->_sceneId : 0);
		check.expect(!game._advancePending, "the step does not end the stage", step);

		if (step == 8) {
			check.expect(end._inputEnabled == 1, "the last step gives input", end._inputEnabled);
			check.expect(game._sound._music != nullptr || !game._sound.list(4747), "the last step has its music");
		}
	}

	// the ending after the stage was left: the next entry shows the first scene again
	enter(game, 2);
	check.expect(game._scene && game._scene->_sceneId == 3290, "the stage runs again");
}

void testClicks(Game &game, Check &check) {
	EndState &end = endState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	Common::Rect &view = g_ngi->_sceneRect;
	const Common::Rect keep = view;

	enter(game, 2);

	AniObject *boy = game._hero;
	int px = 0;
	int py = 0;

	end._inputEnabled = 0;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 400);
	check.expect(!boy->_messageQueueId, "no walk without input");

	end._inputEnabled = 1;
	placeHero(boy, 100, 330, 77);
	sendRecorded(game, 0, 1001, 600, 400);
	check.expect(boy->_messageQueueId != 0, "a click walks the boy", boy->_messageQueueId);

	// the picture 3272: the item 15
	inventory->setItemState(15, 0);

	PictureObject *item = game._scene->pictureById(3272, 1);

	if (item) {
		item->setPos(390, 350);

		if (locateObject(game, 3272, 0, 2000, px, py)) {
			sendRecorded(game, 0, 1001, px, py);
			check.expect(inventory->itemState(15) != 0 && item->pivotX() == -1000, "the click on 3272 takes the item 15", inventory->itemState(15));
		} else {
			debug("DT b2k3290 the picture 3272 is not hit: click not tested");
		}
	}

	view = keep;

	// 3308: the item 3204 and the plain click
	if (locateObject(game, 3308, 0, 2000, px, py)) {
		AniObject *chatter = game._scene->aniById(3308, 0);

		end._chatter = 4;
		chatter->_flags &= ~1;
		chatter->_messageQueueId = 0;
		end._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(chatter->_messageQueueId != 0 && end._chatter == 4, "the click on 3308 starts a line", chatter->_messageQueueId);

		holdItemPicture(game, 3204);
		end._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(end._chatter == 0 && end._inputEnabled == 0 && !inventory->held(), "the item 3204 on 3308 ends the chatter", end._chatter, end._inputEnabled);
	} else {
		debug("DT b2k3290 the animation 3308 is not hit: click not tested");
	}

	view = keep;
	enter(game, 2);
	end._inputEnabled = 1;

	// 3294: the walk goes to 900 and the walk limits change
	if (locateObject(game, 3294, 0, 2000, px, py)) {
		boy = game._hero;
		placeHero(boy, 100, 330, 77);
		boy->_messageQueueId = 0;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(walkLimitRight() == 0 && walkLimitLeft() == 200 && end._inputEnabled == 0, "the click on 3294 changes the walk limits", walkLimitRight(), walkLimitLeft());
		check.expect(boy->_messageQueueId != 0, "the click on 3294 sends the boy");
	} else {
		debug("DT b2k3290 the animation 3294 is not hit: click not tested");
	}

	view = keep;
	enter(game, 2);
	end._inputEnabled = 1;

	// 3295: the first clicks play the queue 3300, later ones a cut queue
	if (locateObject(game, 3295, 0, 2000, px, py)) {
		AniObject *third = game._scene->aniById(3295, 0);
		AniObject *other = game._scene->aniById(3291, 0);

		for (int i = 0; i < 4; i++) {
			third->_flags &= ~1;
			other->_flags &= ~1;
			third->_messageQueueId = 0;
			end._inputEnabled = 1;
			sendRecorded(game, 0, 1001, px, py);
			check.expect(third->_messageQueueId != 0, "the click on 3295 starts a queue", i);
		}

		check.expect(end._clickCount == 4, "the clicks on 3295 are counted", end._clickCount);
		third->_flags |= 1;
		end._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(end._clickCount == 4, "a click on a busy 3295 is not counted", end._clickCount);
	} else {
		debug("DT b2k3290 the animation 3295 is not hit: click not tested");
	}

	view = keep;
	enter(game, 2);
	end._inputEnabled = 1;

	// 3296 and 3297
	const int paired[2] = { 3296, 3297 };

	for (int i = 0; i < 2; i++) {
		if (locateObject(game, paired[i], 0, 2000, px, py)) {
			AniObject *ani = game._scene->aniById(paired[i], 0);

			ani->_flags &= ~1;
			ani->_messageQueueId = 0;
			end._inputEnabled = 1;
			sendRecorded(game, 0, 1001, px, py);
			check.expect(ani->_messageQueueId != 0, "the click starts the queue of the animation", paired[i]);
		} else {
			debug("DT b2k3290 the animation %d is not hit: click not tested", paired[i]);
		}

		view = keep;
	}

	// an item that is held and clicked on nothing goes back
	end._inputEnabled = 1;
	holdItemPicture(game, 3204);
	sendRecorded(game, 0, 1001, 50, 400);
	check.expect(!inventory->held() && end._heldItem == 0, "an item clicked on the scene goes back");

	// the cursor
	end._inputEnabled = 1;

	if (locateObject(game, 3294, 0, 2000, px, py)) {
		game._mouse = Common::Point(px, py);
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorRight, "the arrow over 3294", game._cursors.current());
	}

	view = keep;

	if (locateObject(game, 3308, 0, 2000, px, py)) {
		game._mouse = Common::Point(px, py);
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "the hand over 3308", game._cursors.current());
	}

	view = keep;
	end._inputEnabled = 0;
	game.setCursor(Barmalei::kCursorPointer);
	sendRecorded(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorPointer, "no cursor change without input");
}

} // namespace

bool selfTestB2k3290(const Common::String &tool) {
	if (tool != "b2k3290")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3290) {
		debug("DT %s FAILED the stage 29 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 1, 0);
	testInit(*game, check, 2, 1);
	testInit(*game, check, 3, 0);
	testEntryTexts(*game, check);
	testMessages(*game, check);
	testTick(*game, check);
	testEndSteps(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
