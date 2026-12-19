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
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/scene4747.h"
#include "ngi/adv/barmalei2000/stagetools.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;
	Scene4747State &state = introState();

	check.expect(game._stage == 10 && scene && scene->_sceneId == 4747, "the stage 10 runs", game._stage);

	if (!scene)
		return;

	check.expect(!game._hero && !game._status, "no hero and no status scene");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(!state._heldItem, "no held item");

	// the queue 4760 runs; its command 16 shows the title picture in the middle
	check.expect(liveQueues(4760) == 1, "the queue 4760 runs", liveQueues(4760));

	MessageQueue *source = scene->queueById(4760);
	PictureObject *picture = scene->pictureById(4758, 0);

	check.expect(source && picture, "the queue and the title picture are there");

	if (source && picture) {
		// the copy shares its commands with the queue of the scene: the command 16 shows the title
		// in the middle
		Command *command = source->getCommandByIndex(16);
		const Common::Point size = picture->getFullSize();

		check.expect(command && command->_x == 379 - size.x / 2 && command->_y == 239 - size.y / 2, "the command 16 centres the title", command ? command->_x : -1, command ? command->_y : -1);
	}
}

void testMessages(Game &game, Check &check) {
	Scene4747State &state = introState();
	AniObject *totem = game._scene->aniById(4757, 0);

	check.expect(totem != nullptr, "the animation 4757 is in the scene");

	// the message 2100 sets the input; 0 shows the wait cursor
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100 with 1", state._inputEnabled);
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 waits", state._inputEnabled);

	// 2103 of 151 starts 2000; 2102 and 1011 do nothing
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 151 posts 2000", g_postedCount);
	sendRecorded(game, 4757, 2102);
	sendRecorded(game, 4757, 1011);
	check.expect(g_postedCount == 0, "2102 and 1011 post nothing", g_postedCount);

	// a click on the animation 4757 leaves with the exit 1 and the music stays, only with the input
	int px = 0;
	int py = 0;

	// the totem stands in the view
	if (totem) {
		totem->_flags |= 4;
		totem->_messageQueueId = 0;
		totem->setCurMovement(nullptr);
		totem->setCurStatics(totem->getStatic(317));
		totem->setPos(500, 250);
	}

	if (findHit(game, 4757, px, py)) {
		game._exitCode = -1;
		game._keepMusic = false;
		game._advancePending = false;
		state._inputEnabled = 0;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(!game._advancePending && game._exitCode == -1, "no exit without input", game._exitCode);
		state._inputEnabled = 1;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(game._advancePending && game._exitCode == 1 && game._keepMusic, "the click leaves by the exit 1", game._exitCode, game._keepMusic);
		game._advancePending = false;
		game._exitCode = -1;
		game._keepMusic = false;

		// the cursor over it: the hand, elsewhere the pointer
		game._mouse = Common::Point(px - g_ngi->_sceneRect.left, py - g_ngi->_sceneRect.top);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "the hand over the animation 4757", game._cursors.current());
	} else {
		debug("DT b2k4747 the animation 4757 is not in the view: click not tested");
	}

	game._mouse = Common::Point(2, 2);
	state._inputEnabled = 1;
	sendRecorded(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorPointer, "the pointer elsewhere", game._cursors.current());
	state._inputEnabled = 0;

	// the message 1012 of the animation 4757 below 200 stops its step
	if (totem) {
		totem->setPos(totem->pivotX(), 300);
		Ani::setStepMove(totem, 0, 0, 5, 5);
		sendRecorded(game, 4757, 1012, 0, 0, 0);
		check.expect(totem->pivotY() == 300, "1012 does not move the animation");
	}

	// the first message 2004 of the object 1717 plays the intro queue, the second does not
	const int before = liveQueues(4839);

	state._introPending = true;
	sendRecorded(game, 1717, 2004);
	check.expect(liveQueues(4839) == before + 1 && !state._introPending, "the intro queue runs once", liveQueues(4839) - before);
	sendRecorded(game, 1717, 2004);
	check.expect(liveQueues(4839) == before + 1, "not again", liveQueues(4839) - before);

	// another 2004 starts the music 4761 when there is none
	Barmalei::Sound *music = game._sound._music;

	game._sound._music = nullptr;
	sendRecorded(game, 0, 2004);
	check.expect(game._sound._music && game._sound._music->id() == 4761 && game._sound._music->buffer(), "2004 starts the music 4761", game._sound._music ? game._sound._music->id() : -1);

	if (!game._sound._music)
		game._sound._music = music;

	Barmalei::Sound *started = game._sound._music;

	sendRecorded(game, 0, 2004);
	check.expect(game._sound._music == started, "a music that plays is not replaced");
}

// the beats of the music: the totem starts its next movement on a beat
void testBeat(Game &game, Check &check) {
	AniObject *totem = game._scene->aniById(4757, 0);
	Barmalei::Sound *music = game._sound._music;

	check.expect(totem && music && music->buffer(), "the totem and the music");

	if (!totem || !music || !music->buffer())
		return;

	const Barmalei::WaveInfo &info = music->buffer()->info();

	debug("DT b2k4747 the music: %u bytes, %u bytes a second, the last beat at %u", info._dataSize, info._bytesPerSecond, 26460 + 126 * 33075);

	int beats = 0;

	for (int i = 0; i < 250; i++) {
		g_system->delayMillis(20);
		totem->_flags |= 4;
		totem->_flags &= ~1;
		totem->_messageQueueId = 0;
		totem->setCurMovement(nullptr);
		totem->setCurStatics(totem->getStatic(317));

		parIntroTick(game, 4757);

		if (movementIdOf(totem) == 291)
			beats++;
	}

	debug("DT b2k4747 beats in 5 seconds: %d", beats);
	check.expect(beats >= 3 && beats <= 20, "the totem starts a movement on the beats", beats);
}

} // namespace

bool selfTestB2k4747(const Common::String &tool) {
	if (tool != "b2k4747")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 4747) {
		debug("DT %s FAILED the stage 10 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check);
	testMessages(*game, check);
	testBeat(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
