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

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene4747.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kExitAni = 4757,
	kTitlePicture = 4758,
	kMusicId = 4761,
	kIntroQueue = 4839,
	kStartQueue = 4760
};

// Scene4747_handleMessage (416860): the cursor of the mouse over the scene
void chooseCursor(Game &game) {
	game._statusBar->_inventory->cursor();

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	game.setCursor(id == kExitAni ? kCursorHand : kCursorPointer);
}

// Scene4747_handleMessage (416860): the music of the stage starts with the first message 2004
void startMusic(Game &game) {
	SoundList *list = game._sound.list(game._scene->_sceneId);

	if (!list || game._sound._music)
		return;

	Sound *music = list->byId(kMusicId);

	game._sound._music = music;

	// crash guard: the original takes the sound without a test
	if (!music)
		return;

	music->load();

	if (music->buffer()) {
		music->buffer()->setVolume(game._sound._musicVolume);
		recreateNotifyEvent(game);
		game._stageLoaded = true;
		game._menuAllowed = false;
	}
}

} // End of anonymous namespace

Scene4747State &introState() {
	static Scene4747State state;

	return state;
}

// Scene4747_playIntroQueue (416740): no code of the exe calls it
void playIntroQueue(Game &game) {
	game._scene->reset();

	MessageQueue *queue = copyQueue(game._scene, kIntroQueue, 0);
	PictureObject *picture = game._scene->pictureById(kTitlePicture, 0);

	// crash guard: the original takes the picture without a test
	if (picture) {
		const Common::Point size = picture->getFullSize();

		setCommandX(queue, 0, 379 - size.x / 2);
		setCommandY(queue, 0, 239 - size.y / 2);
	}

	runQueue(queue);
}

namespace {

// Scene4747_handleMessage (416860)
void handler(Game &game, Message *msg) {
	Scene4747State &state = introState();
	const int pid = msg->_parentId & 0xFFFF;

	Game::globalHandler(game, msg);

	const bool inventoryTook = game._statusBar->_inventory->handleMessage(msg);

	switch (msg->_cmd) {
	case 1001:
		// dword_4EA6A0 (a box that shows the click) is never set
		if (!inventoryTook) {
			state._heldItem = heldItemId(game);

			if (state._heldItem) {
				game._statusBar->_inventory->dropHeld(false);
				state._heldItem = 0;
			}

			const int hit = game._scene->clickHit(msg->_x + g_ngi->_sceneRect.left, msg->_y + g_ngi->_sceneRect.top);

			if (state._inputEnabled && hit == kExitAni) {
				game._exitCode = 1;
				game._keepMusic = true;
				game.sceneEnd();
			}
		}
		break;

	case 1008:
		if (game._active && !game._menu && state._inputEnabled)
			chooseCursor(game);

		parIntroTick(game, kExitAni);
		break;

	case 1012:
		if (pid == kExitAni) {
			AniObject *ani = aniOf(game, pid, msg->_param);

			// crash guard: the original takes the animation without a test
			if (ani && ani->pivotY() > 200)
				Ani::setStepMove(ani, 0, 0, 0, 0);
		}
		break;

	case 2004:
		if (pid == 1717) {
			if (state._introPending) {
				playIntroQueue(game);
				state._introPending = false;
			}
		} else {
			startMusic(game);
		}
		break;

	case 2100:
		state._inputEnabled = msg->_z;

		if (!state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2103:
		if (pid == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene4747_init (416EE0)
void init(Game &game) {
	game._hero = nullptr;
	game._handler = handler;

	MessageQueue *queue = copyQueue(game._scene, kStartQueue, 0);
	PictureObject *picture = game._scene->pictureById(kTitlePicture, 0);

	// crash guard: the original takes the picture without a test
	if (picture) {
		const Common::Point size = picture->getFullSize();

		setCommandX(queue, 16, 379 - size.x / 2);
		setCommandY(queue, 16, 239 - size.y / 2);
	}

	runQueue(queue);
	game._status = nullptr;
	introState()._heldItem = 0;
}

} // End of anonymous namespace

void registerScene4747(Game &game) {
	game.registerStage(10, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
