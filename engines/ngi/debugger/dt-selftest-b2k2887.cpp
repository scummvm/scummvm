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
#include "ngi/adv/barmalei2000/scene2887.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

const int kItemAnis[3] = { 4464, 4465, 4466 };
const int kItemPictures[3] = { 3098, 3077, 3092 };

void enter(Game &game, int keyIndex) {
	CaveState &cave = caveState();

	cave._keyIndex = keyIndex;

	for (int i = 0; i < 3; i++) {
		cave._places[i][0] = -1000;
		cave._places[i][1] = -1000;
	}

	game._exitCode = 0;
	game.advance(25);
}

void testInit(Game &game, Check &check, int keyIndex) {
	CaveRoomState &state = caveRoomState();

	enter(game, keyIndex);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 25 && scene && scene->_sceneId == 2887, "the stage 25 runs", game._stage);

	if (!scene)
		return;

	check.expect(game._hero && game._hero == scene->aniById(430, 0), "the boy is the animation 430");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot is in the scene");
	check.expect(scene->aniById(4445, 1) != nullptr, "the animation 4445 has a copy");
	check.expect(state._timerA && state._timerA == findTimer(game, 4509, 36), "the timer of 4509");
	check.expect(state._timerB && state._timerB == findTimer(game, 4445, 240), "the timer of 4445");
	check.expect(state._heldItem == 0 && !state._parrotFollows && state._parrotMovement == 0, "the variables start empty", state._heldItem, state._parrotFollows * 10 + state._parrotMovement + state._heldItem);
	check.expect(game._parrot.rightLimit() == 600 && game._parrot.leftLimit() == -200 && game._parrot.rightEdgeFree() == 0 && game._parrot.leftEdgeFree() == 1 && game._parrot.hoverOffset() == 60, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());
	check.expect(walkLimitRight() == 0 && walkLimitLeft() == 0, "no walk limits", walkLimitRight(), walkLimitLeft());
	check.expect(caveState()._visited, "the cave is visited");

	for (int i = 0; i < 3; i++) {
		AniObject *item = scene->aniById(kItemAnis[i], 0);

		check.expect(item && item->_shadowsOn == 0, "no shadow for the item", i);
	}

	// the item of the hole stands at its place and is in front
	static const int kHolePlace[3][2] = { { 686, 207 }, { 688, 199 }, { 687, 197 } };
	AniObject *key = scene->aniById(kItemAnis[keyIndex], 0);

	check.expect(key && key->pivotX() == kHolePlace[keyIndex][0] && key->pivotY() == kHolePlace[keyIndex][1] && key->_z == 100, "the item of the hole stands at its place", key ? key->pivotX() : -1, key ? key->pivotY() : -1);
	check.expect(game._sound._music != nullptr || !game._sound.enabled(), "the music is set");
}

void testPictures(Game &game, Check &check) {
	CaveState &cave = caveState();

	enter(game, 0);
	cave._places[1][0] = 300;
	cave._places[1][1] = 400;
	cave._places[2][0] = 0;
	game.advance(25);

	// the places are kept by the saved game: a place above 0 puts the picture there, else it waits
	PictureObject *picture = game._scene->pictureById(kItemPictures[1], 1);

	check.expect(picture && picture->_x == 300 && picture->_y == 400, "a saved place puts the picture there");
	check.expect(!game._scene->pictureById(kItemPictures[2], 1), "a place that is not above 0 adds no picture");
}

void testMessages(Game &game, Check &check) {
	CaveRoomState &state = caveRoomState();
	CaveState &cave = caveState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0);

	// 2100
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100/1 gives input");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100/0 waits");

	// 284: an item is taken from its picture
	state._clickedItem = kItemPictures[1];
	cave._places[1][0] = 300;
	cave._places[1][1] = 400;
	inventory->setItemState(3, 2);
	sendRecorded(game, 0, 284);
	check.expect(inventory->itemState(3) == 1, "284 gives the item 3", inventory->itemState(3));
	check.expect(cave._places[1][0] == -1000 && cave._places[1][1] == -1000, "284 clears the place");

	PictureObject *picture = game._scene->pictureById(kItemPictures[1], 1);

	check.expect(!picture || (picture->_x == -1000 && picture->_y == -1000), "284 moves the picture away");

	// 1012 of an item animation: its picture appears at the place and the animation hides
	AniObject *item = game._scene->aniById(4465, 0);

	item->_flags |= 4;
	sendRecorded(game, 4465, 1012, 0, 0, 2238);
	picture = game._scene->pictureById(3077, 1);
	check.expect(picture && picture->_z == 30 && picture->_x == 158 && picture->_y == 442, "1012/2238 puts the picture 3077 on the floor", picture ? (int)picture->_x : -1);
	check.expect(cave._places[1][0] == 158 && cave._places[1][1] == 442, "1012/2238 keeps the place", cave._places[1][0], cave._places[1][1]);
	check.expect(!(item->_flags & 4), "1012/2238 hides the animation");
	item->_flags |= 4;
	sendRecorded(game, 4465, 1012, 0, 0, 116);
	check.expect(picture->_x == 574 && picture->_y == 442 && cave._places[1][0] == 574, "1012/116 puts the picture at the other place");
	item->_flags |= 4;
	sendRecorded(game, 4465, 1012, 0, 0, 117);
	check.expect((item->_flags & 4) && picture->_x == 574, "1012 of another movement does nothing");
	sendRecorded(game, 4467, 1012, 0, 0, 116);
	check.expect(cave._places[1][0] == 574, "1012 of another animation does nothing");

	// 1012 of the boy: the items 19, the parrot follows
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) != 0, "1012/3880 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) != 0, "1012/3883 gives the item 19");
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3882);
	check.expect(inventory->itemState(19) == 0, "1012/3882 gives none");

	AniObject *parrot = game._scene->aniById(560, 0);
	AniObject *boy = game._hero;

	state._parrotFollows = false;
	state._parrotMovement = 0;
	sendRecorded(game, 430, 1012, 0, 0, 320);
	check.expect(state._parrotMovement == 0, "1012/320 without the parrot with the boy does nothing");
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

	// 1011 of the boy: the parrot is asked for the movement
	sendRecorded(game, 430, 1011, 0, 0, 316);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 5, "1011/316 posts 1012 for the parrot", g_postedCount);
	sendRecorded(game, 430, 1011, 0, 0, 317);
	check.expect(g_postedCount == 0, "1011/317 posts nothing");

	// 2004 of the parrot
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechCount() == 10 && game._parrot.speechFlags() == 2 && state._parrotFollows, "2004/0 sets 10 lines", game._parrot.speechCount());
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._z == 1048, "2004/5 posts 1012/1048");
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._z == 1048, "2004/3 posts 1012/1048");

	// 2103 of the object 151
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103/151 posts 2000");
	sendRecorded(game, 152, 2103);
	check.expect(g_postedCount == 0, "2103 of another object posts nothing");

	// 2004 of the boy: the item is taken by the queues 2896 (15) and 2897 (16)
	state._clickedItem = kItemPictures[2];
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 15);
	check.expect(boy->_messageQueueId != 0, "2004/15 of the boy starts a queue");
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 16);
	check.expect(boy->_messageQueueId != 0, "2004/16 of the boy starts a queue");
	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 17);
	check.expect(boy->_messageQueueId == 0, "2004/17 of the boy does nothing");
}

void testTick(Game &game, Check &check) {
	enter(game, 0);

	AniObject *boy = game._hero;

	placeHero(boy, -300, 400, 16461);
	game._exitCode = -1;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 0, "the exit to the left gives 0", game._exitCode);
	game._advancePending = false;

	placeHero(boy, Barmalei::backgroundWidth(game._scene) + 300, 400, 77);
	game._exitCode = -1;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending, "no exit to the right");
}

// an item of the strip is in the hand
bool holdItem(Game &game, int pictureId) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	inventory->dropHeld(false);

	PictureObject *source = game.sceneById(965)->pictureById(pictureId, 0);

	if (!source)
		return false;

	inventory->_held = new PictureObject(source);
	game._scene->addPicture(inventory->_held);

	return true;
}

void testHoleClick(Game &game, Check &check, int id) {
	CaveRoomState &state = caveRoomState();
	CaveState &cave = caveState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	int px = 0;
	int py = 0;

	enter(game, 0);
	state._inputEnabled = 1;

	if (!findHit(game, id, px, py)) {
		debug("DT b2k2887 the hole %d is not in the view: click not tested", id);

		return;
	}

	AniObject *key = game._scene->aniById(4464, 0);
	AniObject *next = game._scene->aniById(4465, 0);
	const bool mirrored = (key->_flags & 8) != 0;
	const bool changes = (mirrored && id == 4467) || (!mirrored && id == 4468);

	if (!holdItem(game, 3077)) {
		debug("DT b2k2887 the item 3077 cannot be held: click not tested");

		return;
	}

	sendRecorded(game, 0, 1001, px - g_ngi->_sceneRect.left, py - g_ngi->_sceneRect.top);
	check.expect(cave._keyIndex == (changes ? 1 : 0), "the click on the hole puts the item in or not", id, cave._keyIndex);
	check.expect(!inventory->held() && state._heldItem == 0, "the item is not in the hand after the click", id);

	if (changes) {
		check.expect(static_cast<int>(key->_z) == 30 && static_cast<int>(next->_z) == 100, "the item of the hole is behind, the new one in front", static_cast<int>(key->_z), static_cast<int>(next->_z));
		check.expect(next->pivotX() == (id == 4468 ? 111 : 688) && next->pivotY() == 199, "the new item stands at its place", next->pivotX(), next->pivotY());
	}
}

void testClicks(Game &game, Check &check) {
	CaveRoomState &state = caveRoomState();
	CaveState &cave = caveState();

	enter(game, 0);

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

	// a click with an item in the hand on the floor: the item goes back
	boy->_messageQueueId = 0;
	placeHero(boy, 400, 330, 16461);

	if (holdItem(game, 3077)) {
		sendRecorded(game, 0, 1001, 100 - view.left, 330 - view.top);
		check.expect(!boy->_messageQueueId && !game._statusBar->_inventory->held(), "a click with an item does not walk, the item goes back");
	}

	int px = 0;
	int py = 0;

	// the item in the hole: a click puts it at the other hole, the animation 4445 speaks
	if (findHit(game, 4464, px, py)) {
		AniObject *key = game._scene->aniById(4464, 0);
		AniObject *speaker = game._scene->aniById(4445, 0);
		const bool mirrored = (key->_flags & 8) != 0;

		state._inputEnabled = 1;
		key->_flags &= ~1;
		speaker->_messageQueueId = 0;
		sendRecorded(game, 0, 1001, px - view.left, py - view.top);
		check.expect(cave._keyIndex == 0, "a click on the item keeps the key index");
		check.expect(mirrored ? (key->pivotX() == 686 && key->pivotY() == 207) : (key->pivotX() == 113 && key->pivotY() == 207), "a click on the item moves it to the hole of its side", key->pivotX(), key->pivotY());
		check.expect(speaker->_messageQueueId != 0, "a click on the item makes the animation 4445 speak");
	} else {
		debug("DT b2k2887 the item 4464 is not in the view: click not tested");
	}

	testHoleClick(game, check, 4467);
	testHoleClick(game, check, 4468);

	// the cursor: the hand over the item and the hole, the pointer elsewhere
	enter(game, 0);
	state._inputEnabled = 1;

	const int kHandIds[3] = { 4464, 4467, 4468 };

	for (int i = 0; i < 3; i++) {
		if (findHit(game, kHandIds[i], px, py)) {
			game._mouse = Common::Point(px - view.left, py - view.top);
			game.setCursor(Barmalei::kCursorPointer);
			sendRecorded(game, 0, 1008);
			check.expect(game._cursors.current() == Barmalei::kCursorHand, "the hand over the item or the hole", kHandIds[i], game._cursors.current());
		}
	}

	state._inputEnabled = 0;
	game.setCursor(Barmalei::kCursorPointer);
	sendRecorded(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorPointer, "no cursor change without input");
}

} // namespace

bool selfTestB2k2887(const Common::String &tool) {
	if (tool != "b2k2887")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 2887) {
		debug("DT %s FAILED the stage 25 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0);
	testInit(*game, check, 1);
	testInit(*game, check, 2);
	testPictures(*game, check);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
