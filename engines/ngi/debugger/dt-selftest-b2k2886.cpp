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
#include "ngi/adv/barmalei2000/scene2886.h"
#include "ngi/adv/barmalei2000/scene2887.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void enter(Game &game, bool visited, int item6) {
	caveState()._visited = visited;
	game._statusBar->_inventory->setItemState(6, item6);
	game._exitCode = 0;
	game.advance(26);
}

void testInit(Game &game, Check &check, bool visited, int item6) {
	TreasureState &state = treasureState();

	enter(game, visited, item6);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 26 && scene && scene->_sceneId == 2886, "the stage 26 runs", game._stage);

	if (!scene)
		return;

	check.expect(game._hero && game._hero == scene->aniById(430, 0), "the boy is the animation 430");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(scene->aniById(560, 0) && scene->aniById(1163, 0), "the parrot and the animation 1163 are in the scene");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");
	check.expect(state._timer4462 && state._timer4462 == findTimer(game, 4462, 17), "the timer of 4462");
	check.expect(state._timer2888 && state._timer2888 == findTimer(game, 2888, 15), "the timer of 2888");
	check.expect((item6 != 0) == (state._timer4463 && state._timer4463 == findTimer(game, 4463, 60)), "the timer of 4463 only with the item 6 in the game", item6);
	check.expect((!visited) == (findTimer(game, 4513, 240) != nullptr), "the timer of 4513 only when the cave 2887 was not visited", visited);
	check.expect(state._crossingPending == (item6 == 0), "the crossing waits only without the item 6", item6, state._crossingPending);
	check.expect(!state._crossed && state._heldItem == 0 && !state._switchPending && state._offsetY == 0 && !state._parrotFollows && !state._itemTaken && state._parrotMovement == 0, "the variables start empty");
	check.expect(walkLimitRight() == 260 && walkLimitLeft() == 0, "walk limits", walkLimitRight(), walkLimitLeft());

	if (visited)
		check.expect(game._parrot.rightLimit() == 600 && game._parrot.leftLimit() == -200 && game._parrot.rightEdgeFree() == 0 && game._parrot.leftEdgeFree() == 1 && game._parrot.hoverOffset() == 60 && game._parrot.followDistance() == 50, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());

	const int ids[4] = { 2888, 4463, 4462, 4513 };

	for (int i = 0; i < 4; i++) {
		AniObject *ani = scene->aniById(ids[i], 0);

		check.expect(ani && ani->_shadowsOn == 0, "no shadow", ids[i]);
	}

	check.expect(game._sound._music != nullptr || !game._sound.enabled(), "the music is set");
}

void testMessages(Game &game, Check &check) {
	TreasureState &state = treasureState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, true, 0);

	// 2100
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100/1 gives input");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100/0 waits");

	// 2000: the animation 184 gives the step, the animation 4463 lets the crossing wait
	state._crossingPending = false;
	sendRecorded(game, 4463, 2000);
	check.expect(state._crossingPending, "2000 of 4463 lets the crossing wait");
	sendRecorded(game, 184, 2000, 0, 77);
	check.expect(state._offsetY == 77, "2000 of 184 takes the y", state._offsetY);
	state._offsetY = 0;

	// 130: 1 asks for the scene 3944, 3 leaves with the exit 1 and the music
	sendRecorded(game, 0, 130, 0, 0, 1);
	check.expect(state._switchPending, "130/1 asks for the switch");
	state._switchPending = false;
	game._exitCode = -1;
	game._keepMusic = false;
	sendRecorded(game, 0, 130, 0, 0, 3);
	check.expect(game._advancePending && game._exitCode == 1 && game._keepMusic, "130/3 leaves with the exit 1", game._exitCode);
	game._advancePending = false;
	sendRecorded(game, 0, 130, 0, 0, 2);
	check.expect(!game._advancePending && !state._switchPending, "130/2 does nothing");

	// 284: the parrot goes, the animations of the scene 3944 hide
	AniObject *parrot = game._scene->aniById(560, 0);

	parrot->_flags |= 4;
	sendRecorded(game, 430, 284);
	check.expect(!(parrot->_flags & 4), "284 of the boy hides the parrot");

	// 1012
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) != 0, "1012/3880 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) != 0, "1012/3883 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3882);
	check.expect(inventory->itemState(19) == 0, "1012/3882 gives none");

	AniObject *boy = game._hero;

	state._parrotFollows = true;
	placeHero(boy, 400, 400, 77);
	placeHero(parrot, 500, 400, 212);
	sendRecorded(game, 430, 1012, 0, 0, 320);
	check.expect(state._parrotMovement == 596, "1012/320 with the parrot right of the boy", state._parrotMovement);
	placeHero(parrot, 300, 400, 212);
	sendRecorded(game, 430, 1012, 0, 0, 322);
	check.expect(state._parrotMovement == 309, "1012/322 with the parrot left of the boy", state._parrotMovement);
	state._parrotMovement = 5;
	sendRecorded(game, 430, 1012, 0, 0, 321);
	check.expect(state._parrotMovement == 5, "1012/321 does nothing");

	// 1011
	sendRecorded(game, 430, 1011, 0, 0, 316);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 5, "1011/316 posts 1012 for the parrot");
	sendRecorded(game, 430, 1011, 0, 0, 317);
	check.expect(g_postedCount == 0, "1011/317 posts nothing");

	// 2004 of the parrot
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechCount() == 7 && game._parrot.speechFlags() == 2 && state._parrotFollows, "2004/0 sets 7 lines", game._parrot.speechCount());
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 2 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 1044 && g_posted[1]._parent == 430 && g_posted[1]._z == 320, "2004/5 posts the two 1012");
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 2, "2004/3 posts the two 1012");
	placeHero(boy, 400, 400, 77);
	placeHero(parrot, 800, 410, 212);
	sendRecorded(game, 560, 2004, 0, 0, 6);
	check.expect(parrot->_messageQueueId != 0 || (parrot->_flags & 1) || staticsIdOf(parrot) == 16461, "2004/6 sends the parrot to the boy");

	// 2004 with no object: the music of the scene
	// the list of the scene 2886 has no sound 4819: the original would fail, the music stays
	Barmalei::Sound *before = game._sound._music;

	sendRecorded(game, 0, 2004, 0, 0, 1);
	check.expect(game._sound._music == before, "2004/1 keeps the music (no sound 4819 in the list)");
	sendRecorded(game, 0, 2004, 0, 0, 5);
	check.expect(!game._sound.enabled() || (game._sound._music && game._sound._music->id() == 4821), "2004/5 starts the music 4821");
	sendRecorded(game, 0, 2004, 0, 0, 2);
	check.expect(!game._sound.enabled() || (game._sound._music && game._sound._music->id() == 1492), "2004/2 starts the music 1492 of the scene 106");
	sendRecorded(game, 0, 2004, 0, 0, 6);
	check.expect(g_postedCount == 0, "2004/6 posts nothing");

	// 2103 of the object 151
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103/151 posts 2000");
	sendRecorded(game, 152, 2103);
	check.expect(g_postedCount == 0, "2103 of another object posts nothing");

	// 2102 of the animation 2888 in the statics 77 starts the movement 866 about half of the times
	AniObject *lid = game._scene->aniById(2888, 0);

	if (lid && lid->getStatic(77)) {
		int started = 0;

		for (int i = 0; i < 60; i++) {
			placeHero(lid, 600, 300, 77);
			sendRecorded(game, 2888, 2102);

			if (lid->_flags & 1)
				started++;
		}

		check.expect(started > 5 && started < 55, "the animation 2888 starts the movement 866 about half of the times", started);
	} else {
		debug("DT b2k2886 the animation 2888 has no statics 77: 2102 not tested");
	}
}

void testTick(Game &game, Check &check) {
	TreasureState &state = treasureState();

	enter(game, true, 0);

	AniObject *boy = game._hero;

	// the exit to the left: exit 2
	placeHero(boy, -300, 400, 16461);
	game._exitCode = -1;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 2, "the exit to the left gives 2", game._exitCode);
	game._advancePending = false;

	// the hero crosses 350, then 400 looking right
	placeHero(boy, 340, 400, 77);
	state._crossed = false;
	state._crossingPending = true;
	state._inputEnabled = 0;
	sendRecorded(game, 0, 1008);
	check.expect(!state._crossed && state._crossingPending, "no crossing left of 350");
	placeHero(boy, 360, 400, 77);
	sendRecorded(game, 0, 1008);
	check.expect(state._crossed && state._crossingPending, "crossed at 350");
	placeHero(boy, 410, 400, 16461);
	boy->_flags |= 8;
	sendRecorded(game, 0, 1008);
	check.expect(state._crossingPending, "no queue 4469 for a hero that looks left");
	boy->_flags &= ~8;
	sendRecorded(game, 0, 1008);
	check.expect(!state._crossingPending, "the queue 4469 starts right of 400");

	// the item 3098 was taken from the strip: the queue 4517 starts once
	state._itemTaken = true;
	sendRecorded(game, 0, 1008);
	check.expect(!state._itemTaken, "the queue 4517 starts at the tick");

	// the scene 3944 takes over
	state._switchPending = true;
	state._inputEnabled = 1;
	sendRecorded(game, 0, 1008);
	check.expect(!state._switchPending && state._inputEnabled == 0, "the switch clears the flags");
	check.expect(game._scene && game._scene->_sceneId == 3944, "the scene 3944 is current", game._scene ? game._scene->_sceneId : 0);

	// in the scene 3944 the animation 184 moves by the offset at every tick
	AniObject *rope = game._scene ? game._scene->aniById(184, 0) : nullptr;

	if (rope) {
		const int y = rope->pivotY();

		state._offsetY = 0;
		sendRecorded(game, 0, 1008);
		check.expect(rope->pivotY() == y, "no offset, no move");
		state._offsetY = 5;
		sendRecorded(game, 0, 1008);
		check.expect(rope->pivotY() == y + 5, "the offset moves the animation 184", rope->pivotY() - y);
	} else {
		debug("DT b2k2886 the animation 184 is not in the scene 3944");
	}
}

void testClicks(Game &game, Check &check) {
	TreasureState &state = treasureState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, true, 0);

	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	state._inputEnabled = 0;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 300);
	check.expect(!boy->_messageQueueId, "no walk without input");

	state._inputEnabled = 1;
	placeHero(boy, 400, 330, 16461);
	sendRecorded(game, 0, 1001, 100 - view.left, 330 - view.top);
	check.expect(boy->_messageQueueId != 0, "a click walks the boy", boy->_messageQueueId);

	int px = 0;
	int py = 0;

	// the lock (2888): the item 3098 opens it, any other item goes back
	if (findHit(game, 2888, px, py)) {
		PictureObject *source = game.sceneById(965)->pictureById(3098, 0);

		if (source) {
			inventory->dropHeld(false);
			inventory->_held = new PictureObject(source);
			game._scene->addPicture(inventory->_held);
			state._inputEnabled = 1;
			sendRecorded(game, 0, 1001, px - view.left, py - view.top);
			check.expect(!inventory->held() && state._heldItem == 0, "the item 3098 is used up on the lock");
			check.expect(inventory->itemState(6) == 2, "the item 6 is spent", inventory->itemState(6));
		}

		source = game.sceneById(965)->pictureById(3077, 0);

		if (source) {
			inventory->dropHeld(false);
			inventory->_held = new PictureObject(source);
			game._scene->addPicture(inventory->_held);
			sendRecorded(game, 0, 1001, px - view.left, py - view.top);
			check.expect(!inventory->held() && state._heldItem == 0, "another item goes back from the lock");
		}
	} else {
		debug("DT b2k2886 the lock 2888 is not in the view: click not tested");
	}

	// the cursor
	enter(game, true, 0);
	state._inputEnabled = 1;

	if (findHit(game, 2888, px, py)) {
		game._mouse = Common::Point(px - view.left, py - view.top);
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "the hand over the lock", game._cursors.current());
	}

	state._inputEnabled = 0;
	game.setCursor(Barmalei::kCursorPointer);
	sendRecorded(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorPointer, "no cursor change without input");
}

} // namespace

bool selfTestB2k2886(const Common::String &tool) {
	if (tool != "b2k2886")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 2886) {
		debug("DT %s FAILED the stage 26 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, false, 0);
	testInit(*game, check, true, 0);
	testInit(*game, check, true, 1);
	testInit(*game, check, false, 2);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
