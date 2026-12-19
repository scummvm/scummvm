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
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/scene3290.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kStage = 29,
	kItemScene = 965,
	kShipScene = 3242,
	kMusicScene = 4747,
	kEndScene = 4860,
	kHeroId = 430,
	kParrotId = 560,
	kDancerId = 4861,
	kDancerSource = 4785
};

// word_4CDAB0: the lines that the animation 3308 and the entry choose from
const uint16 kChatterLines[9] = { 8323, 8324, 8325, 8326, 8327, 8328, 8329, 8330, 8331 };
// word_4CDAA8: the lines of the boy at the entry, word_4CDA98: the pairs of the lines at the entry
const uint16 kEntryLines[4] = { 8319, 8320, 8321, 8322 };
const uint16 kEntryPairs[3][2] = { { 8315, 8316 }, { 8317, 8316 }, { 8318, 8316 } };
// unk_4CDA88, word_4CDA90, dword_4CDA78: the animations 3297, 3296 and their queues, the cut flags
const uint16 kClickAnis[3] = { 3297, 3296, 3293 };
const uint16 kClickQueues[3] = { 3303, 3302, 3304 };
const int kClickCut[3] = { 0, 0, 0 };

// off_4E1B78, word_4CDAE0, word_4CDAC8, word_4CDAF8: the movie, the scene, whether the scene has
// a .FA file and the queue of each step of the end
const char *const kStepMovie[9] = { "", "", "", "barff003", "", "", "", "", "" };
const uint16 kStepScene[9] = { 3242, 3290, 3242, 183, 702, 183, 702, 183, 4860 };
const bool kStepFa[9] = { true, false, false, false, false, false, false, false, true };
const uint16 kStepQueue[9] = { 4640, 4642, 4526, 4539, 4568, 4540, 4569, 4541, 4682 };

// the variables of the stage
EndState &room() {
	return endState();
}

// a line of the entry: the first four are told in turn, then they are chosen at random
int nextEntryLine(int &counter, int count) {
	if (counter < count)
		return counter++;

	return randomNumber() % count;
}

// Scene3290_updateCursor (439610): the cursor of the object under the mouse
void updateCursor(Game &game) {
	if (!game._active || game._menu || !room()._inputEnabled)
		return;

	game._statusBar->_inventory->cursor();

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	switch (id) {
	case 3272:
	case 3295:
	case 3296:
	case 3297:
	case 3308:
	case kDancerId:
		cursor = kCursorHand;
		break;

	case 3294:
		cursor = kCursorRight;
		break;

	case kHeroId:
		cursor = heldItemCursor(game);
		break;

	default:
		cursor = edgeCursor(game, x, y);
		break;
	}

	game.setCursor(cursor);
}

// Scene3290_handleMessage (437AE0): the click on the animation 3308
void clickChatterAni(Game &game) {
	EndState &end = room();
	AniObject *ani = aniOf(game, 3308);
	MessageQueue *queue = nullptr;

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (end._heldItem == 3204) {
		end._chatter = 0;
		game._statusBar->_inventory->dropHeld(true);
		queue = copyQueue(game._scene, 3400, 0);
		end._inputEnabled = 0;
		game.setWaitCursor();
		Ani::moveToStatic(game._hero, 16461);
		end._inputEnabled = 0;
	} else if (!(ani->_flags & 1)) {
		queue = copyQueue(game._scene, randomNumber() % 2 + 3351, 0);
		setCommandZ(queue, 1, kChatterLines[randomNumber() % 9]);
	}

	if (!queue)
		return;

	Ani::queueMessageQueue(ani, nullptr);
	queueOn(ani, queue);
}

// Scene3290_handleMessage (437AE0): the click on the animation 3295
void clickThirdAni(Game &game) {
	EndState &end = room();
	AniObject *ani = aniOf(game, 3295);
	AniObject *other = aniOf(game, 3291);

	// crash guard: the original takes the animations without a test
	if (!ani || !other)
		return;

	if ((ani->_flags & 1) || (other->_flags & 1)) {
		Ani::queueMessageQueue(ani, nullptr);
		Ani::queueMessageQueue(other, nullptr);
		Ani::hide(other);
		dropIdleQueue(Ani::moveToStaticOrIdle(ani, 77));
		return;
	}

	if (end._clickCount++ <= 1) {
		queueOn(ani, copyQueue(game._scene, 3300, 0));
		return;
	}

	MessageQueue *queue = copyQueue(game._scene, 3301, 1);
	const int cuts = randomNumber() % 10;

	for (int i = 0; queue && i < cuts; i++)
		queue->removeCommand(4, true);

	queueOn(ani, queue);
}

// Scene3290_handleMessage (437AE0): the click on the animations 3296 and 3297
void clickPairedAni(Game &game, int id) {
	AniObject *ani = aniOf(game, id);

	// crash guard: the original takes the animation without a test
	if (!ani || (ani->_flags & 1))
		return;

	int index = -1;

	for (int i = 0; i < 3; i++) {
		if (kClickAnis[i] == id) {
			index = i;
			break;
		}
	}

	// crash guard: the original reads the tables at -1 for an animation that is not in them
	if (index < 0)
		return;

	MessageQueue *queue = copyQueue(game._scene, kClickQueues[index], 1);

	if (kClickCut[index]) {
		const int cuts = randomNumber() % 3;

		for (int i = 0; queue && i < cuts; i++)
			queue->removeCommand(0, true);
	}

	queueOn(ani, queue);
}

// Scene3290_handleMessage (437AE0): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	EndState &end = room();
	Inventory *inventory = game._statusBar->_inventory.get();
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	int walkX = x;

	if (taken)
		return;

	end._heldItem = heldItemId(game);

	if (end._inputEnabled) {
		bool handled = false;

		if (game._scene->_sceneId == kEndScene) {
			AniObject *dancer = aniOf(game, kDancerSource);

			if (dancer && (dancer->_flags & 4) && staticsIdOf(dancer) == 317) {
				queueOn(dancer, copyQueue(game._scene, 4863, 0));
				handled = true;
			}
		}

		if (!handled) {
			const int id = static_cast<uint16>(game._scene->clickHit(x, y));
			bool walk = false;

			switch (id) {
			case 3272:
				inventory->addItem(15, true);

				// crash guard: the original takes the picture without a test
				if (PictureObject *picture = game._scene->pictureById(3272, 1))
					picture->setPos(-1000, -1000);

				gestureSound(game, 0, 8361, kHeroId);
				break;

			case kHeroId:
				useHeldItem(game, end._heldItem);
				break;

			case 3308:
				clickChatterAni(game);
				break;

			case 3294:
				if (end._heldItem)
					break;

				setWalkLimits(0, 200);
				queueOn(aniOf(game, 3294), copyQueue(game._scene, 3307, 0));
				end._inputEnabled = 0;
				game.setWaitCursor();
				walkX = 900;
				walk = true;
				break;

			case 3295:
				clickThirdAni(game);
				break;

			case 3296:
			case 3297:
				clickPairedAni(game, id);
				break;

			case kDancerId:
				game._exitCode = 4;
				game._forced = false;
				game.sceneEnd();
				break;

			default:
				walk = true;
				break;
			}

			if (walk && !end._heldItem && game._scene->_sceneId != kEndScene)
				runOnObject(game._hero, buildWalkQueueLimited(game, false, 330, walkX, y, 50));
		}
	}

	if (end._heldItem) {
		inventory->dropHeld(false);
		end._heldItem = 0;
	}
}

// Scene3290_handleMessage (437AE0): the dance of the animation 594 plays out at once
void settleAni594(Game &game) {
	Ani::update(aniOf(game, 594));
	Ani::startAnim(aniOf(game, 594), 3315, 0);

	for (int i = 0; i < 21; i++)
		Ani::update(aniOf(game, 594));
}

// Scene3290_handleMessage (437AE0): the scene of the step of the end comes
void showEndScene(Game &game) {
	EndState &end = room();

	game.dropMenu();

	if (end._step == 8) {
		end._step = -1;
		game.showCursor(false);
		game.showCursor(false);
		game.fadePalette(0, 256, -1, true);

		// crash guard: the original takes the music without a test
		if (game._sound._music)
			game._sound._music->release();

		game._sound._music = nullptr;
		end._step = 8;
	}

	if (game._faList) {
		removeFaAnis(game, game._faList);
		game._faList = nullptr;
	}

	game.dropMenu();

	Scene *scene = game.sceneById(kStepScene[end._step]);

	game._scene = scene;

	if (kStepFa[end._step]) {
		game._faList = const_cast<Fa *>(sceneFa(game));
		addFaAnis(game, sceneFa(game));
	}

	scene->reset();

	if (scene->_sceneId == kShipScene) {
		PictureObject *picture = scene->pictureById(3089, 1);

		if (picture)
			picture->setPos(-1000, -1000);
	} else if (scene->_sceneId == 3290) {
		PictureObject *picture = scene->pictureById(3272, 1);

		if (picture)
			picture->setPos(-1000, -1000);
	} else if (end._step == 3 && game._sound.list(702)) {
		game._sound._lists.push_back(game._sound.list(702));
		game._sound._lists.push_back(game._sound.list(183));
	}

	runQueue(copyQueue(scene, kStepQueue[end._step], 0));

	if (kStepQueue[end._step] == 4640) {
		settleAni594(game);
		end._step = -1;
		return;
	}

	if (kStepQueue[end._step] == 4642) {
		Ani::update(aniOf(game, 3294));
		Ani::setStaticsAt(aniOf(game, 3294), 709, 192, 2185, 0);
		end._step = -1;
		return;
	}

	if (scene->_sceneId == kEndScene) {
		clearNotifyEvent();

		Sound *music = sceneSound(game, game.sceneById(kMusicScene), 4761);

		game._sound._music = music;

		// crash guard: the original takes the sound without a test
		if (music) {
			music->load();

			if (music->buffer()) {
				music->buffer()->setVolume(game._sound._musicVolume);
				recreateNotifyEvent(game);
				game._menuAllowed = false;
			}
		}

		game.setScenePalette(scene, false, true);
		game.showCursor(true);
		end._inputEnabled = 1;
		end._step = -1;
		return;
	}

	end._step = -1;
}

// Scene3290_handleMessage (437AE0): the step of the end that the message 2004 asked for
void playEndStep(Game &game) {
	EndState &end = room();

	if (end._step >= 9) {
		game._exitCode = 4;
		game._forced = false;
		game.sceneEnd();
		return;
	}

	bool show = true;
	const char *movie = kStepMovie[end._step];

	if (*movie) {
		const int result = game.playMovie(movie, false, true);

		show = result == 0;

		if (!result) {
			byte black[1024] = {};

			game.setPalette(black);
			show = game.playMovie("barff004", true, true) == 0;
		}
	}

	if (show) {
		showEndScene(game);
		return;
	}

	end._step = -1;
}

// Scene3290_handleMessage (437AE0): the message 2004 of the parrot (560)
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		break;
	}

	case 1:
		game._parrot.attach();
		game._parrot.leave();
		break;

	case 3:
	case 5:
		game._parrot.attach();
		game.post(new Message(kParrotId, 1012, 0, 0, 1048, 1, 0, 0, 0));
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(aniOf(game, kParrotId), 0, 0, 2, 0);
		break;

	case 6:
		game._parrot.release();
		break;

	case 7:
		Ani::startAnimEx(aniOf(game, kParrotId), 23, 0);
		break;

	default:
		break;
	}
}

// Scene3290_handleMessage (437AE0): the message 2004
void handleCommand(Game &game, Message *message) {
	EndState &end = room();
	const int id = static_cast<uint16>(message->_parentId);

	if (id <= 430) {
		if (id == kHeroId) {
			if (message->_z == 1717)
				turnToAni(game, 3308, kHeroId);
			else if (message->_z == 1718)
				gestureSound(game, 0, 8103, kHeroId);
		} else if (!id) {
			end._step = (message->_z - 387) / 10;
		}

		return;
	}

	if (id <= 593) {
		if (id == 593) {
			SoundList *list = game._sound.list(game._scene->_sceneId);

			if (list) {
				Sound *sound = list->byId(4842);

				// crash guard: the original takes the sound without a test
				if (sound) {
					sound->load();

					if (sound->buffer()) {
						game._sound._musicVolume = game._volumeSaved;
						sound->buffer()->setVolume(game._volumeSaved);
						sound->play(1);

						if (game._sound._music)
							game._sound._music->release();

						game._sound._music = sound;
					}
				}
			}
		} else if (id == kParrotId) {
			handleParrotCommand(game, message);
		}

		return;
	}

	if (id == 2319 || id == 4785) {
		game._showCredits = message->_z != 0;
	} else if (id == 3308) {
		if (game._statusBar->_inventory->itemState(16) != 2)
			end._chatter = message->_z;
	}
}

// Scene3290_handleMessage (437AE0): the message 1012, the end of a movement
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);

	if (id <= kParrotId) {
		if (id == kParrotId)
			game._parrot.onMovementEnd(message);
		else if (id == kHeroId && message->_z == 1041)
			gestureSound(game, 0, 8103, kHeroId);

		return;
	}

	if (id == kDancerSource) {
		postMessage(game, kDancerId, 608);
	} else if (id == kDancerId) {
		// crash guard: the original takes the animation without a test
		if (ani && ani->pivotY() > 200)
			Ani::setStepMove(ani, 0, 0, 0, 0);
	}
}

// Scene3290_handleMessage (437AE0): the message 608 for the dancer
void handleDancerCall(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kDancerId)
		return;

	if (game._menu && message->_z == 2678)
		return;

	AniObject *source = aniOf(game, kDancerSource);

	if (!((source && (source->_flags & 0x40)) || message->_z == 2))
		return;

	AniObject *dancer = aniOf(game, kDancerId);

	if (dancer && !(dancer->_flags & 4))
		runQueue(copyQueue(game._scene, 4838, 0));
}

// Scene3290_handleMessage (437AE0): the message 285
void handleMovementDone(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != 3308)
		return;

	AniObject *parrot = aniOrLibrary(game, kParrotId);

	parrot->_shadowsOn = 0;
	queueOn(parrot, copyQueue(game._scene, 3481, 0));
}

// Scene3290_handleMessage (437AE0): the message 2102 of a timer
void handleTimer(Game &game, Message *message) {
	EndState &end = room();

	if (static_cast<uint16>(message->_parentId) != 3308 || end._chatter <= 0)
		return;

	AniObject *ani = aniOf(game, 3308, message->_param);
	const int pick = randomNumber() % end._chatter;
	MessageQueue *queue = copyQueue(game._scene, pick + 3349, 0);

	if (pick > 1)
		setCommandZ(queue, 1, kChatterLines[randomNumber() % 9]);

	queueOn(ani, queue);
}

// Scene3290_handleMessage (437AE0): every tick
void handleTick(Game &game) {
	EndState &end = room();

	if (end._step > -1) {
		playEndStep(game);
		return;
	}

	const int sceneId = game._scene->_sceneId;

	if (sceneId == 3290) {
		if (exitDirection(game) == 2) {
			game._exitCode = 0;
			game._keepMusic = true;
			game.sceneEnd();
			return;
		}
	} else if (sceneId == kEndScene) {
		parIntroTick(game, kDancerId);
	} else {
		return;
	}

	updateCursor(game);
}

// Scene3290_handleMessage (437AE0)
void handler(Game &game, Message *message) {
	EndState &end = room();

	if (message->_cmd == 1604)
		message->_cmd = 4590;
	else if (message->_cmd == 4138)
		message->_cmd = 4698;
	else if (message->_cmd == 4135)
		message->_cmd = 4699;

	Game::globalHandler(game, message);

	Inventory *inventory = game._statusBar->_inventory.get();
	const bool taken = inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 13) {
			game._status = nullptr;
			game.renderStatusPanel(true);
			end._step = 0;

			if (game._sound.list(game._scene->_sceneId))
				game._sound._lists.push_back(game._sound.list(kShipScene));

			end._chatter = 0;
		}
		break;

	case 285:
		handleMovementDone(game, message);
		break;

	case 359: {
		AniObject *ani = aniOf(game, static_cast<uint16>(message->_parentId));

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_z = message->_z;
		break;
	}

	case 608:
		handleDancerCall(game, message);
		break;

	case 620:
		if (game._sound._music) {
			game._sound._music->release();
			game._sound._music = nullptr;
		}
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1011:
		if (static_cast<uint16>(message->_parentId) == 2319 && message->_z != 2678)
			game._showCredits = false;
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2004:
		handleCommand(game, message);
		break;

	case 2100:
		end._inputEnabled = message->_z;

		if (!end._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		handleTimer(game, message);
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151)
			postMessage(game, 0, 2000);
		break;

	default:
		break;
	}
}

// Scene3290_init (439780): the entry from the stage before
void enter(Game &game, MessageQueue *&queue) {
	EndState &end = room();
	Scene *scene = game._scene;

	switch (game._exitCode) {
	case 1: {
		MessageQueue *line = copyQueue(scene, 3346, 0);

		setCommandZ(line, 1, kChatterLines[randomNumber() % 9]);
		runQueue(line);

		queue = libraryQueue(game, 2758, true);
		setCommandY(queue, 1, 225);
		setCommandX(queue, 1, 900);

		if (end._visited) {
			appendCommand(queue, kHeroId, 17, 2004, 0, 0, 1718, 0);
		} else {
			end._visited = true;
			appendCommand(queue, kHeroId, 17, 2004, 0, 0, 1717, 0);
		}
		break;
	}

	case 2: {
		MessageQueue *line = copyQueue(scene, 3347, 0);

		setCommandZ(line, 3, kEntryLines[nextEntryLine(end._countA, 4)]);
		runQueue(line);

		queue = copyQueue(scene, 3318, 0);

		const int pair = nextEntryLine(end._countB, 3);

		setCommandZ(queue, 1, kEntryPairs[pair][0]);
		setCommandZ(queue, 9, kEntryPairs[pair][1]);
		setCommandZ(scene->queueById(3348), 3, kEntryLines[nextEntryLine(end._countA, 4)]);
		break;
	}

	case 3: {
		MessageQueue *line = copyQueue(scene, 3347, 0);

		setCommandZ(line, 3, kEntryLines[nextEntryLine(end._countA, 4)]);
		runQueue(line);

		const int pair = nextEntryLine(end._countB, 3);

		queue = copyQueue(scene, 3322, 0);
		setCommandZ(queue, 1, kEntryPairs[pair][0]);
		setCommandZ(scene->queueById(3348), 3, kEntryLines[nextEntryLine(end._countA, 4)]);
		break;
	}

	default:
		break;
	}
}

// Scene3290_init (439780)
void init(Game &game) {
	EndState &end = room();
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	game._hero = aniOrLibrary(game, kHeroId);
	aniOrLibrary(game, 593);
	game._handler = handler;

	MessageQueue *queue = copyQueue(scene, 4657, 0);

	runQueue(queue);
	scene->update(0);
	enter(game, queue);
	end._chatter = 0;
	runQueue(queue);
	scene->update(0);

	PictureObject *item = scene->pictureById(3272, 1);

	if (inventory->itemState(15)) {
		if (item)
			item->setPos(-1000, -1000);
	} else {
		if (!item) {
			item = new PictureObject(game.sceneById(kItemScene)->pictureById(3272, 0));
			scene->addPicture(item);
		}

		item->_z = 25;
		item->setPos(390, 350);
	}

	game._scrollLimits.init(scene, false, false);
	end._inputEnabled = 0;
	game.setWaitCursor();
	setWalkLimits(200, 300);
	game.addTimedCommand(new Message(3308, 2102, 0, 0, 0, 1, 0, 0, 0), 42, 1008, false, 0)->startAt(-1);
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	const int shadowless[8] = { 3293, 3296, 3294, 3291, 3295, 3297, 3308, 3341 };

	for (int i = 0; i < 8; i++)
		aniOf(game, shadowless[i])->_shadowsOn = 0;

	end._heldItem = 0;
	end._clickCount = 0;
	end._step = -1;

	if (game._sound.list(kShipScene)) {
		game._sound._music = sceneSound(game, game.sceneById(kShipScene), 4779);

		if (game._sound._musicVolume == game._volumeSaved)
			game._sound._musicVolume -= 700;
	}
}

}

void registerScene3290(Game &game) {
	game.registerStage(kStage, init);
	savedSlots().bind(0x4F0E6C, endState()._visited);
}

EndState &endState() {
	static EndState state;

	return state;
}

} // End of namespace Barmalei2000

} // End of namespace NGI
