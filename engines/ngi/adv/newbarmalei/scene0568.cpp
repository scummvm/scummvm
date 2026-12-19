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
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/borrow.h"
#include "ngi/adv/newbarmalei/menu.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/parrot.h"
#include "ngi/adv/newbarmalei/quiz.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0702.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/sound.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kGlobalScene = 429,
	kRobberScene = 135,
	kMusicScene = 9
};

// word_4CE2C8, word_4CE2D0, dword_4CE2E0 as words: the monkeys of the stage 23
const uint16 kMonkeyMovements23[3] = { 460, 122, 122 };
const uint16 kThrowAnis23[8] = { 1776, 1777, 1775, 2391, 2388, 2387, 2389, 2399 };
const uint16 kThrowMovements23[8] = { 210, 230, 2412, 210, 210, 210, 639, 210 };
// dword_4E7330 .. dword_4E7344
const Common::Point kMonkeyPlaces23[3] = { Common::Point(983, 52), Common::Point(1067, 60), Common::Point(1140, 48) };

// dword_4E7348, dword_4E7308, dword_4E7328
int s_throwState23 = 0;
int s_throwCount23[8] = {};
TimedCommand *s_throwTimer23 = nullptr;

// the music of a scene list, as the scenes set it up
void startMusic(Game &game, Sound *music, int volume) {
	game._sound._music = music;

	if (!music)
		return;

	music->load();

	if (music->buffer())
		music->buffer()->setVolume(volume);

	if (game._sound._musicVolume > game._sound._minVolume)
		music->play(1);
}

void releaseMusic(Game &game) {
	Sound *music = game._sound._music;

	if (music && music->buffer())
		music->release();
}

// scene_findWordInTable (406AA0)
int findThrowAni23(int id) {
	int result = 0;

	for (; result < 8; result++) {
		if (kThrowAnis23[result] == id)
			break;
	}

	return result;
}

// Scene0568_handleMessage_stage23 (406AD0)
void handlerStage23(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;
	const int kind = message->_cmd;
	const int parentId = static_cast<uint16>(message->_parentId);

	if (kind <= 1001) {
		if (kind == 130)
			game.sceneEnd();
	} else if (kind > 2000) {
		switch (kind) {
		case 2004: {
			SoundList *list = game._sound.list(scene->_sceneId);

			if (list) {
				Sound *sound = list->byId(parentId);

				if (sound)
					sound->play(1);
			}
			break;
		}

		case 2100:
			s_throwState23 = message->_z;
			scene->aniById(2389, 0)->_shadowsOn = 1;
			scene->aniById(2388, 0)->_shadowsOn = 1;
			scene->aniById(2391, 0)->_shadowsOn = 1;
			break;

		case 2102:
			scene->aniById(parentId, message->_param);

			if (parentId == 1776 && s_throwState23) {
				const int index = randomNumber() % 8;
				AniObject *ani = scene->aniById(kThrowAnis23[index], 0);

				if (!(ani->_flags & 1)) {
					Ani::startAnim(ani, kThrowMovements23[index], 0);
					s_throwCount23[index] = 0;
				}
			}
			break;

		default:
			break;
		}
	} else if (kind == 2000) {
		if (message->_z == 1) {
			SoundList *list = game._sound.list(scene->_sceneId);

			if (list) {
				releaseMusic(game);
				startMusic(game, list->byId(1894), game._sound._musicVolume);
			}
		} else if (message->_z == 3) {
			releaseMusic(game);
		}
	} else if (kind == 1011) {
		scene->aniById(parentId, message->_param);

		if (parentId == 136 && message->_z == 460) {
			for (int i = 1; i < 3; i++) {
				MessageQueue *queue = copyQueue(scene, 2413, 1);
				AniObject *ani = scene->aniById(136, i);

				if (queue) {
					Ani::setQueueObject(queue, 136, i);
					Ani::queueMessageQueue(ani, queue);
				}
			}
		}
	} else if (kind == 1012) {
		AniObject *ani = scene->aniById(parentId, message->_param);

		if ((parentId >= 1775 && parentId <= 1777) || (parentId >= 2387 && parentId <= 2391) || parentId == 2399) {
			if (findThrowAni23(parentId) == 0 && randomNumber() % 2) {
				Ani::startAnim(ani, 210, 0);
				s_throwCount23[0]++;
			}
		}
	}
}

// Scene0568_init_stage23 (407090)
void initStage23(Game &game) {
	Scene *scene = game._scene;

	game._hero = scene->aniById(586, 0);
	game._handler = handlerStage23;

	if (!scene->aniById(560, 0))
		scene->enterAni(game.sceneById(kGlobalScene)->aniById(560, 0), true);

	AniObject *monkey = scene->aniById(136, 0);

	if (!monkey) {
		monkey = game.sceneById(kRobberScene)->aniById(136, 0);
		scene->enterAni(monkey, true);
	}

	Ani::setStaticsAt(monkey, kMonkeyPlaces23[0].x, kMonkeyPlaces23[0].y, kMonkeyMovements23[0], 0);
	monkey->_shadowsOn = 0;

	for (int i = 1; i < 3; i++) {
		AniObject *copy = scene->aniById(136, i);

		if (!copy) {
			copy = new AniObject(monkey);
			scene->enterAni(copy, true);
		}

		Ani::setStaticsAt(copy, kMonkeyPlaces23[i].x, kMonkeyPlaces23[i].y, kMonkeyMovements23[i], 0);
		copy->_shadowsOn = 0;
	}

	game._startQueue = copyQueue(scene, 2396, 0);

	if (game._startQueue) {
		MessageQueue *queue = new MessageQueue(game._startQueue, 0, 0);

		queue->next();
	}

	scene->update(0);
	scene->update(0);

	scene->aniById(2416, 0)->_shadowsOn = 0;
	scene->aniById(2389, 0)->_shadowsOn = 0;
	scene->aniById(2388, 0)->_shadowsOn = 0;
	scene->aniById(2391, 0)->_shadowsOn = 0;

	s_throwTimer23 = game.addTimedCommand(new Message(1776, 2102, 0, 0, 0, 1, 0, 0, 0), 3, 1008, false, 0);
	s_throwTimer23->startAt(-1);

	game._status = nullptr;

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, game.sceneById(kMusicScene), 1500);
}

// the variables of the stages 11 and 22 (data section of the exe)
int s_heroCanTalk = 1;
int s_monkeyActive = 5;
int s_bananaVisible = 1;
int s_livesActive = 1;
int s_walkMode = 1;
int s_introDone = 0;
int s_quizDebugClick = 0;
int s_thrown = 0;
int s_questionOpen = 0;
int s_reactionKind = 0;
int s_tushToggle = 0;
int s_quizDone = 0;
int s_finalWalkDone = 0;
int s_autoScrollOn = 0;
int s_parrotFollows = 0;
int s_pendingStageChange = 0;
int s_statusBarFirst = 0;
int s_levelMapIndex = 0;
TimedCommand *s_timerParrot = nullptr;
VisibleObject *s_scrollObjects[2] = { nullptr, nullptr };
// monkeyCount (4CE524), monkeyQueueIds (4CE538)
const int kMonkeyCount[4] = { 0, 3, 4, 5 };
const uint16 kMonkeyQueueIds[5] = { 676, 677, 678, 1898, 1899 };

// the places of the monkeys and of their arms: 4E75F0, 4E7618, 4E7640, 4E75C8
const Common::Point kMonkeyStart[5] = {
	Common::Point(60, -25), Common::Point(380, -55), Common::Point(470, -38), Common::Point(290, -78), Common::Point(560, -78)
};
const Common::Point kMonkeyStop[5] = {
	Common::Point(60, 115), Common::Point(380, 90), Common::Point(470, 107), Common::Point(290, 67), Common::Point(560, 67)
};
const Common::Point kArmStart[5] = {
	Common::Point(63, -18), Common::Point(383, -48), Common::Point(473, -31), Common::Point(293, -71), Common::Point(563, -71)
};
const Common::Point kArmStop[5] = {
	Common::Point(58, 164), Common::Point(378, 139), Common::Point(468, 156), Common::Point(288, 119), Common::Point(558, 116)
};

// the statics and movements taken from the library (4E05A8, 4E0530)
const uint16 kHeroStatics[5] = { 312, 324, 16708, 111, 0 };
const uint16 kHeroMovements[16] = { 591, 323, 325, 328, 315, 313, 327, 326, 329, 1031, 808, 76, 109, 78, 0, 0 };
const uint16 kHeroPrev[16] = { 592, 77, 0, 0, 77, 0, 16461, 0, 0, 77, 77, 77, 0, 0, 0, 0 };
const uint16 kHeroNext[16] = { 592, 0, 0, 77, 0, 0, 0, 0, 16461, 77, 77, 0, 0, 77, 0, 0 };
const uint16 kRobberStatics[9] = { 234, 16618, 317, 16701, 699, 17083, 312, 16696, 0 };
const uint16 kRobberMovements[20] = { 589, 605, 658, 595, 455, 291, 458, 1765, 1842, 456, 457, 459, 1766, 1063, 1064, 1066, 625, 1764, 1067, 0 };
const uint16 kRobberPrev[20] = { 16662, 0, 16635, 0, 251, 0, 0, 251, 16662, 16635, 0, 0, 16635, 0, 0, 0, 16662, 16635, 16662, 0 };
const uint16 kRobberNext[20] = { 0, 16662, 16662, 0, 0, 0, 251, 16635, 16635, 0, 0, 16635, 251, 0, 0, 0, 16662, 16635, 16662, 0 };
const uint16 kNoStatics[1] = { 0 };
const uint16 kBoxMovements[4] = { 625, 1067, 658, 0 };
const uint16 kBoxPrev[4] = { 0, 0, 16635, 0 };
const uint16 kBoxNext[4] = { 0, 0, 0, 0 };

// MessageQueue_setObjectCopyForId and AniObject_queueMessageQueue of a copied queue
void bindQueue(AniObject *ani, MessageQueue *queue, int id, int copy) {
	if (queue)
		Ani::setQueueObject(queue, id, copy);

	Ani::queueMessageQueue(ani, queue);
}

// AniObject_makeRunQueue (4752F0): the walk of an object, then its statics
MessageQueue *makeRunQueue(AniObject *ani, int x, int y, int flag, const uint16 *movements, int endStatics, int unused,
		int parentId, int startX, int startY, int startFlag) {
	warning("STUB/untested: AniObject_makeRunQueue");
	return nullptr;
}

// the cursor of Quiz_getCursor as the kind of the cursors of the exe
int quizCursor(Game &game, int id) {
	switch (game._quiz->cursorOf(id)) {
	case Quiz::kCursorQuestion:
		return kCursorQst;

	case Quiz::kCursorExclamation:
		return kCursorExcl;

	default:
		return kCursorPointer;
	}
}

// the position of the mouse in the scene
Common::Point mouseInScene(Game &game) {
	return Common::Point(game._mouse.x + g_ngi->_sceneRect.left, game._mouse.y + g_ngi->_sceneRect.top);
}

// Scene0568_walkTo (414D00)
MessageQueue *walkTo(Game &game, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	MessageQueue *queue = nullptr;
	Common::Point start(startX, startY);

	if (startX == -1 && startY == -1)
		start = Common::Point(hero->pivotX(), hero->pivotY());

	uint16 movements[2] = { 0, 0 };
	int endStatics = 0;

	if (x > 1700)
		x = 1700;

	if (x < 50)
		x = 80;

	if (ABS(x - start.x) > 60 || hero->currMovement()) {
		switch (s_walkMode) {
		case 0:
			movements[0] = 109;
			endStatics = 77;
			break;

		case 1:
			if (x <= start.x) {
				movements[0] = 326;
				endStatics = 16461;
			} else {
				movements[0] = 325;
				endStatics = 77;
			}
			break;

		default:
			break;
		}

		queue = makeRunQueue(hero, x, y, 1, movements, endStatics, 0, 0, startX, startY, 0);

		Scene *scene = game._scene;

		if (x > start.x && scene->_x < 0)
			scene->_x = 0;
		else if (x < start.x && scene->_x > 0)
			scene->_x = 0;
	}

	return queue;
}

// Scene0568_autoScroll (414EF0)
void autoScroll(Game &game) {
	if (!s_autoScrollOn)
		return;

	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int heroX = game._hero->pivotX();
	const int step = g_ngi->_scrollSpeed;

	if (facesRight(game._hero)) {
		if (heroX <= view.right - 400 || view.right >= scene->_pictureObjects[0]->getFullSize().x - step) {
			if (scene->_x < 0)
				scene->_x = 0;
		} else {
			scene->_x = step;
		}
	} else if (heroX >= view.left + 400) {
		if (scene->_x > 0)
			scene->_x = 0;
	} else {
		scene->_x = -8;
	}

	int dx = 0;

	if (static_cast<int>(scene->_x) >= step)
		dx = step / 2;
	else if (static_cast<int>(scene->_x) <= -step && view.left > 0)
		dx = -step / 2;

	Common::Array<VisibleObject *> objects;

	for (int i = 0; i < 2; i++) {
		if (s_scrollObjects[i])
			objects.push_back(s_scrollObjects[i]);
	}

	shiftObjects(objects, dx, 0);
}

// Scene0568_chooseCursor (4151B0)
void chooseCursor(Game &game) {
	if (!game._active)
		return;

	Scene *scene = game._scene;
	const Common::Point point = mouseInScene(game);
	int copyId = 0;
	const int id = static_cast<uint16>(scene->hitTest(point.x, point.y, &copyId));
	int cursor = kCursorHand;

	if (id > 1733) {
		if (id != 1745 && id != 1749 && id != 1753)
			cursor = -1;
	} else if (id != 1733) {
		if (id == 570) {
			AniObject *robber = scene->aniById(570, 0);

			if (s_parrotFollows || (s_heroCanTalk && robber->currMovement() && static_cast<uint16>(robber->currMovement()->_id) == 643))
				cursor = kCursorHand;
			else
				cursor = quizCursor(game, id);

			game.setCursor(cursor);
			return;
		}

		cursor = -1;
	}

	if (cursor != -1) {
		game.setCursor(cursor);
		return;
	}

	if (s_parrotFollows) {
		game.setCursor(game._scrollLimits.cursorAt(point.x));
		return;
	}

	cursor = quizCursor(game, id);

	if (cursor != kCursorExcl) {
		game.setCursor(cursor);
		return;
	}

	AniObject *monkey = scene->aniById(136, copyId);
	const int monkeyMovement = monkey->currMovement() ? static_cast<uint16>(monkey->currMovement()->_id) : 0;

	if (monkeyMovement == 216 || monkeyMovement == 213 || monkeyMovement == 314 || monkeyMovement == 309
			|| monkeyMovement == 0x254 || monkeyMovement == 0x271 || monkeyMovement == 0x274 || monkeyMovement == 0x275) {
		game.setCursor(cursor);
		return;
	}

	AniObject *robber = scene->aniById(570, 0);
	const int robberState = robber->currMovement() ? static_cast<uint16>(robber->currMovement()->_id)
		: static_cast<uint16>(robber->currStatics()->_id);

	switch (robberState) {
	case 625:
	case 658:
	case 660:
	case 662:
	case 663:
		break;

	default:
		if (s_questionOpen) {
			g_ngi->_globalMessageQueueList->_deleteParent = true;
			game._quiz->startReaction(copyId);
			g_ngi->_globalMessageQueueList->_deleteParent = false;
		}
		break;
	}

	game.setCursor(cursor);
}

// Scene0568_setupRobberMonkeys (414930)
void setupRobberMonkeys(Game &game) {
	Scene *scene = game._scene;

	game._borrow.borrowMovementsFor(kRobberStatics, kRobberMovements, kRobberPrev, kRobberNext, scene->aniById(570, 0));
	Ani::setStaticsAt(scene->aniById(570, 0), 461, 305, -1, 0);
	game._status = game.sceneById(965);

	MessageQueue *queue = copyQueue(game.sceneById(kGlobalScene), 598, 0);

	if (queue)
		queue->next();

	for (int i = 0; i < s_monkeyActive; i++) {
		queue = copyQueue(game.sceneById(kRobberScene), 1876, 1);

		if (queue) {
			Ani::setQueueObject(queue, 136, i);
			queue->getCommandByIndex(1)->_x = kMonkeyStart[i].x;
			queue->getCommandByIndex(1)->_y = kMonkeyStart[i].y;
			queue->getCommandByIndex(3)->_x = kMonkeyStop[i].x;
			queue->getCommandByIndex(3)->_y = kMonkeyStop[i].y;
			queue->getCommandByIndex(3)->_z = 90;
			queue->getCommandByIndex(1)->_z = 90;
			queue->getCommandByIndex(0)->_messageNum = 10 * i;
			queue->next();
		}

		queue = copyQueue(game.sceneById(kRobberScene), 1876, 1);

		if (queue) {
			Ani::setQueueObject(queue, 388, i);
			queue->getCommandByIndex(1)->_x = kArmStart[i].x;
			queue->getCommandByIndex(1)->_y = kArmStart[i].y;
			queue->getCommandByIndex(3)->_x = kArmStop[i].x;
			queue->getCommandByIndex(3)->_y = kArmStop[i].y;
			queue->getCommandByIndex(3)->_z = 110;
			queue->getCommandByIndex(1)->_z = 110;
			queue->getCommandByIndex(0)->_messageNum = 10 * i;
			queue->next();
		}
	}
}

// Scene0568_startMonkeyQueues (410230)
void startMonkeyQueues(Game &game) {
	Scene *scene = game._scene;

	for (int i = 0; i < s_monkeyActive; i++) {
		AniObject *monkey = scene->aniById(136, i);

		if (monkey->_flags & 4) {
			MessageQueue *queue = copyQueue(game.sceneById(kRobberScene), kMonkeyQueueIds[i], 1);

			bindQueue(monkey, queue, 136, i);

			queue = copyQueue(game.sceneById(kRobberScene), kMonkeyQueueIds[i], 1);

			AniObject *arm = scene->aniById(388, i);

			bindQueue(arm, queue, 388, i);
		}
	}

	s_bananaVisible = 0;
}

// Scene_removeAni of the animation with the id; crash guard: nothing without the animation
void removeAniOf(Scene *scene, int id) {
	AniObject *ani = scene->aniById(id, 0);

	if (ani)
		scene->removeAni(ani);
}

// Scene0568_changeStage (414190)
void changeStage(Game &game) {
	if (!s_pendingStageChange)
		return;

	if (game._menu)
		game._menu.reset();

	switch (s_pendingStageChange) {
	case 10:
		game.showCursor(false);
		removeAniOf(game._scene, 593);
		game._scene = game.sceneById(1828);
		game._scene->enterAni(game.sceneById(kGlobalScene)->aniById(593, 0), true);
		startQueue(game._scene, 4053, 0);
		break;

	case 11:
		s_pendingStageChange = 0;
		removeAniOf(game._scene, 593);
		game.fadePalette(0, 256, -1, true);
		game._scene = game.sceneById(702);
		game._scene->reset();
		startQueue(game._scene, 4013, 0);
		game._scene->update(0);
		game._scene->render();
		game.setScenePalette(game._scene, true, true);
		break;

	case 13:
		s_pendingStageChange = 0;
		game.fadePalette(0, 256, -1, true);
		game._borrow.restoreObject();

		if (game._sound.list(game._scene->_sceneId)) {
			releaseMusic(game);
			startMusic(game, sceneSound(game, game.sceneById(1673), 1712), -10000);
		}

		Ani::queueMessageQueue(game._scene->aniById(4014, 0), nullptr);
		game._scene = game.sceneById(568);

		if (!game._scene->aniById(593, 0))
			game._scene->enterAni(game.sceneById(kGlobalScene)->aniById(593, 0), true);

		startQueue(game.sceneById(kGlobalScene), 4012, 0);
		game.setScenePalette(game._scene, true, true);
		break;

	case 17: {
		game.showCursor(false);
		g_ngi->_globalMessageQueueList->_deleteParent = true;
		game._scene->reset();
		g_ngi->_globalMessageQueueList->compact();
		game._borrow.restoreObject();
		removeAniOf(game._scene, 593);
		removeAniOf(game._scene, 560);
		removeAniOf(game._scene, 136);
		removeAniOf(game._scene, 388);
		g_ngi->_globalMessageQueueList->_deleteParent = false;
		game._scene = game.sceneById(1828);

		Scene *library = game.sceneById(kGlobalScene);

		game._scene->enterAni(library->aniById(593, 0), true);
		game._scene->enterAni(library->aniById(430, 0), true);
		game._scene->enterAni(library->aniById(560, 0), true);
		startQueue(library, 4055, 0);
		startQueue(library, 4056, 0);
		break;
	}

	default:
		break;
	}

	s_pendingStageChange = 0;
}

void handlerStages1122(Game &game, Message *message);

// Scene0568_init_common11_22 (415890)
void initCommon1122(Game &game) {
	Scene *scene = game._scene;

	scene->reset();

	for (int i = 0; i < 4; i++)
		scene->pictureById(i + 1734, 0)->setPos(-1000, 0);

	game._hero = scene->aniById(586, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	Ani::setStaticsAt(game._hero, 195, 274, 591, 0);
	game._hero->_z = 60;

	AniObject *parrot = game.sceneById(kGlobalScene)->aniById(560, 0);

	if (!scene->aniById(560, 0))
		scene->enterAni(parrot, true);

	parrot->setPos(100, 100);
	s_monkeyActive = kMonkeyCount[game._difficulty];

	AniObject *monkey = game.sceneById(kRobberScene)->aniById(136, 0);

	if (!scene->aniById(136, 0))
		scene->enterAni(monkey, true);

	monkey->_z = 90;
	monkey->_shadowsOn = 0;

	AniObject *arm = game.sceneById(kRobberScene)->aniById(388, 0);

	if (!scene->aniById(388, 0))
		scene->enterAni(arm, true);

	arm->_z = 110;
	arm->_shadowsOn = 0;

	for (int i = 0; i < s_monkeyActive - 1; i++) {
		AniObject *copy = scene->aniById(136, i + 1);

		if (!copy) {
			copy = new AniObject(monkey);
			scene->enterAni(copy, true);
		}

		copy->_z = 90;
		copy->_shadowsOn = 0;

		AniObject *armCopy = scene->aniById(388, i + 1);

		if (!armCopy) {
			armCopy = new AniObject(arm);
			scene->enterAni(armCopy, true);
		}

		armCopy->_z = 110;
		armCopy->_shadowsOn = 0;
	}

	scene->aniById(4124, 0)->_shadowsOn = 0;
	scene->aniById(1749, 0)->_shadowsOn = 0;
	scene->aniById(4141, 0)->_shadowsOn = 0;
	scene->aniById(606, 0)->_shadowsOn = 0;

	scene->enterAni(game.sceneById(kGlobalScene)->aniById(1163, 0), true);

	s_scrollObjects[0] = scene->pictureById(567, 0);
	s_scrollObjects[1] = scene->pictureById(569, 0);

	TimedCommand *timer = game.addTimedCommand(new Message(136, 2102, 0, 0, 0, 1, 0, 0, 0), 40, 1008, false, 0);

	timer->startAt(-1);

	timer = game.addTimedCommand(new Message(606, 2102, 0, 0, 0, 1, 0, 0, 0), 39, 1008, false, 0);
	timer->startAt(-1);

	timer = game.addTimedCommand(new Message(1749, 2102, 0, 0, 0, 1, 0, 0, 0), 46, 1008, false, 0);
	timer->startAt(-1);

	timer = game.addTimedCommand(new Message(1163, 2102, 0, 0, 0, 1, 0, 0, 0), 370, 1008, false, 0);
	timer->startAt(-1);

	s_timerParrot = game.addTimedCommand(new Message(1775, 2102, 0, 0, 0, 1, 0, 0, 0), 9, 1008, false, 0);

	game._handler = handlerStages1122;
	game._status = game.sceneById(965);
	game._statusBar->setup(1030, 3, 500, 1823, 0, 0, 5, 0, 0);
	g_ngi->_scrollSpeed = 4;

	startQueue(scene, 536, 0);

	for (int i = 0; i < 30; i++)
		scene->update(0);

	s_pendingStageChange = 0;
	s_quizDone = 0;
	s_thrown = 0;
	s_heroCanTalk = 1;
	game._quiz->setAnswerAni(136);
	s_questionOpen = 0;
}

// Scene0568_init_stage11 (415630)
void initStage11(Game &game) {
	initCommon1122(game);
	game._quiz->init(1, s_monkeyActive, 16611, 570, 602, 603, 574, 601, -1);
	Scene *scene = game._scene;

	if (game._sound.list(scene->_sceneId)) {
		game._sound._music = sceneSound(game, game.sceneById(106), 1492);
		game._sound._music = sceneSound(game, game.sceneById(1673), 1712);
		game._sound._music = sceneSound(game, game.sceneById(208), 1498);
	}

	Ani::hide(scene->aniById(570, 0));
	scene->pictureById(1824, 0)->setPos(198, 360);

	if (!scene->aniById(593, 0))
		scene->enterAni(game.sceneById(kGlobalScene)->aniById(593, 0), true);

	startQueue(game.sceneById(kGlobalScene), 4009, 0);
	s_statusBarFirst = 601;
	game._status = nullptr;
	game.showCursor(false);
	game._scrollLimits.init(scene, true, false);
}

// Scene0568_init_stage22 (416720)
void initStage22(Game &game) {
	initCommon1122(game);
	game._quiz->init(1, s_monkeyActive, 16611, 570, 2291, 2292, 16662, 2293, -1);
	s_statusBarFirst = 2293;
	setupRobberMonkeys(game);

	Scene *scene = game._scene;

	Ani::hide(scene->aniById(594, 0));

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, game.sceneById(1673), 1712);

	Ani::hide(scene->aniById(606, 0));
	game._scrollLimits.init(scene, false, false);
	scene->enterAni(game.sceneById(kGlobalScene)->aniById(593, 0), true);
}

// the sound starts at the full volume when that is louder than the lowest one
void playSoundOf(Game &game, Scene *scene, int soundId) {
	SoundList *list = game._sound.list(scene->_sceneId);

	if (!list || game._sound._fullVolume <= game._sound._minVolume)
		return;

	Sound *sound = list->byId(soundId);

	if (!sound)
		return;

	sound->load();

	if (sound->buffer())
		sound->buffer()->setVolume(game._sound._fullVolume);

	sound->play(1);
}

// the part of the handler for the messages 2004 with the stage changes and the status
void handleStep2004(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int z = message->_z;
	AniObject *ani = nullptr;

	switch (z) {
	case 3:
	case 4:
	case 5:
		if (z == s_monkeyActive && static_cast<uint16>(message->_parentId) == 136)
			s_thrown = 1;
		break;

	case 10:
		s_pendingStageChange = 10;
		break;

	case 11:
		s_pendingStageChange = 11;
		break;

	case 12: {
		game._borrow.borrowMovementsFor(kNoStatics, kBoxMovements, kBoxPrev, kBoxNext, scene->aniById(4014, 0));

		PictureObject *picture = scene->pictureById(797, 0);

		picture->setPos(static_cast<int>(picture->_x), -580);
		picture = scene->pictureById(776, 0);
		picture->setPos(static_cast<int>(picture->_x), -580);
		startQueue(scene, 4023, 0);

		ani = scene->aniById(593, 0);

		if (ani)
			ani->setPos(g_ngi->_sceneRect.left + 100, g_ngi->_sceneRect.top + 200);
		break;
	}

	case 13:
		s_pendingStageChange = 13;
		break;

	case 14:
		setupRobberMonkeys(game);
		game.showCursor(true);

		if (game._menu)
			game.showCursor(true);
		break;

	case 15: {
		++s_levelMapIndex;

		PictureObject *picture = scene->pictureById(774, 0);

		picture->setPos(static_cast<int>(picture->_x) - 400, static_cast<int>(picture->_y));
		updateMapPictures(game, z - 15);
		s_levelMapIndex = 0;
		break;
	}

	case 16:
		updateMapPictures(game, z - 15);
		s_levelMapIndex = 0;
		break;

	case 17:
		s_pendingStageChange = 17;
		break;

	case 18:
		startQueue(game.sceneById(kGlobalScene), 4062, 0);
		break;

	case 19:
		startQueue(game.sceneById(kGlobalScene), 4063, 0);
		break;

	case 20:
		ani = scene->aniById(593, 0);

		if (ani)
			ani->setPos(g_ngi->_sceneRect.left + 100, g_ngi->_sceneRect.top + 100);

		if (!game.playMovie("f", false, true, true))
			game.sceneEnd();
		break;

	case 21:
		if (game._sound._music) {
			game._sound._music->release();
			startMusic(game, sceneSound(game, game.sceneById(106), 1492), game._sound._musicVolume);
		}
		break;

	default:
		break;
	}
}

// the messages 2102 of the animations of the stages 11 and 22
void handleTimer2102(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parentId, message->_param);

	if (parentId > 570) {
		if (parentId > 1163) {
			switch (parentId) {
			case 1749:
				if (s_thrown && !(ani->_flags & 4)) {
					int queueId;
					int y;
					int x;

					if (randomNumber() % 2 == 0) {
						queueId = 1750;

						const int pick = randomNumber() % 3;

						y = 20 * pick + 170;
						x = pick ? 265 : 255;
					} else {
						queueId = 1751;
						y = 20 * (randomNumber() % 2) + 230;
						x = 100;
					}

					MessageQueue *queue = copyQueue(scene, queueId, 1);

					if (queue) {
						queue->getCommandByIndex(0)->_y = y;
						queue->getCommandByIndex(0)->_x = x;
						queue->next();
					}
				}
				break;

			case 1775:
				ani = scene->aniById(randomNumber() % 3 + 1775, 0);

				if (ani) {
					int queueId;

					if (static_cast<uint16>(ani->_id) == 1776)
						queueId = 1792;
					else
						queueId = 1800 - (randomNumber() % 2 != 0);

					if (!(ani->_flags & 1)) {
						MessageQueue *queue = copyQueue(scene, queueId, 1);

						if (queue) {
							Ani::setQueueObject(queue, static_cast<uint16>(ani->_id), 0);

							if (queueId == 1792 || queueId == 1799) {
								const int count = randomNumber() % 2;

								for (int i = 0; i < count; i++)
									queue->removeCommand(1, true);
							}
						}

						Ani::queueMessageQueue(ani, queue);
					}
				}
				break;

			case 1776:
				for (int id = 1775; id <= 1777; id++) {
					MessageQueue *queue = copyQueue(scene, 1791, 1);

					if (queue) {
						Ani::setQueueObject(queue, id, 0);
						queue->next();
					}
				}
				break;

			default:
				break;
			}
		} else if (parentId == 1163) {
			if (scene->_sceneId == 568 && !(ani->_flags & 4)) {
				s_tushToggle = s_tushToggle == 0;
				startQueue(scene, s_tushToggle + 2476, 0);
			}
		} else if (parentId == 606 && game._step == 8 && scene->_sceneId == 568 && s_bananaVisible) {
			MessageQueue *queue = copyQueue(scene, randomNumber() % 3 + 685, 0);

			Ani::queueMessageQueue(ani, queue);
		}
	} else if (parentId == 570) {
		const int pick = randomNumber() % 21;
		const int queueId = pick >= 16 ? pick + 630 : pick / 2 + 609;
		MessageQueue *queue = copyQueue(scene, queueId, 0);

		Ani::queueMessageQueue(ani, queue);
	} else if (parentId == 136 && !s_quizDone && scene->_sceneId == 568) {
		const int index = randomNumber() % s_monkeyActive;
		AniObject *monkey = scene->aniById(136, index);

		if (!(monkey->_flags & 1) && monkey->currStatics() && static_cast<uint16>(monkey->currStatics()->_id) == 16611) {
			MessageQueue *queue = nullptr;

			if (randomNumber() % 2) {
				queue = copyQueue(game.sceneById(kRobberScene), 640, 1);

				const int count = randomNumber() % 4;

				for (int i = 0; i < count && queue; i++)
					queue->removeCommand(0, true);
			} else {
				AniObject *arm = scene->aniById(388, index);
				MessageQueue *armQueue;

				if (randomNumber() % 2) {
					queue = copyQueue(game.sceneById(kRobberScene), 668, 1);
					armQueue = copyQueue(game.sceneById(kRobberScene), 668, 1);
				} else {
					queue = copyQueue(game.sceneById(kRobberScene), 675, 1);
					armQueue = copyQueue(game.sceneById(kRobberScene), 675, 1);
				}

				bindQueue(arm, armQueue, 388, index);
			}

			bindQueue(monkey, queue, 136, index);
		}
	}
}

// the messages 2103 (the clicks on the animations) of the stages 11 and 22
void handleClick2103(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parentId, message->_param);

	if (parentId > 570) {
		if (parentId == 1749) {
			if (s_thrown && s_heroCanTalk) {
				MessageQueue *queue = copyQueue(scene, 1852, 1);

				if (s_statusBarFirst == 2293) {
					for (int i = 0; i < 11 && queue; i++)
						queue->removeCommand(9, true);
				}

				Ani::queueMessageQueue(ani, queue);
				s_thrown = 0;
				s_heroCanTalk = 0;
			}
		} else if (parentId == 1753 && !(ani->_flags & 1)) {
			Ani::startAnim(ani, 291, 0);
		}
	} else if (parentId == 570) {
		if (game._quiz->playQuestion()) {
			s_questionOpen = 0;
		} else if (s_parrotFollows) {
			MessageQueue *queue = copyQueue(scene, 2744, 0);

			Ani::setStatic(ani, 571);
			Ani::queueMessageQueue(ani, queue);
			s_walkMode = 0;

			MessageQueue *walk = walkTo(game, 2000, 0, -1, -1);

			if (walk) {
				g_ngi->_globalMessageQueueList->addMessageQueue(walk);
				Ani::queueMessageQueue(game._hero, walk);
			}

			game._parrot.release();
			ani = scene->aniById(560, 0);
			Ani::setStatic(ani, 4058);
			Ani::moveToStaticOrIdle(ani, 111);
			s_parrotFollows = 0;
			game.showCursor(false);
		} else if (s_heroCanTalk && ani->currMovement() && static_cast<uint16>(ani->currMovement()->_id) == 643) {
			MessageQueue *queue = copyQueue(scene, 1900, 0);

			Ani::setStatic(ani, 571);
			Ani::queueMessageQueue(ani, queue);
			s_heroCanTalk = 0;
			game.showCursor(false);
		}
	} else if (parentId == 136) {
		s_quizDone = game._quiz->onOptionClicked(message);

		if (s_quizDone)
			s_livesActive = 0;
	}
}

// the scroll, the status bar and the clouds that every tick moves (the label of the messages 2001)
void tickScene1122(Game &game) {
	if (game._status && s_livesActive)
		game._statusBar->tick(0);

	autoScroll(game);

	PictureObject *clouds = game._scene->pictureById(774, 0);

	if (clouds)
		clouds->setPos(static_cast<int>(clouds->_x) - 1, static_cast<int>(clouds->_y));
}

// the message 1008 of every tick
void handleTick1008(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	if (s_reactionKind) {
		if (s_reactionKind == 4) {
			MessageQueue *queue = copyQueue(game.sceneById(kGlobalScene), 659, 0);

			if (queue)
				Ani::setQueueObject(queue, 570, 0);

			Ani::queueMessageQueue(scene->aniById(570, 0), queue);
		} else if (s_reactionKind == 5) {
			MessageQueue *queue = copyQueue(scene, 657, 0);

			Ani::queueMessageQueue(scene->aniById(570, 0), queue);
		}

		s_reactionKind = 0;
	}

	chooseCursor(game);
	changeStage(game);

	if (!s_parrotFollows || hero->pivotX() <= 700 || s_introDone) {
		if (!s_finalWalkDone && hero->pivotX() > 1300 && g_ngi->_sceneRect.right > 1300) {
			MessageQueue *queue = copyQueue(scene, 1854, 0);

			dropIdleQueue(Ani::moveToStaticOrIdle(hero, 77));
			game._parrot.release();

			AniObject *parrot = scene->aniById(560, 0);

			dropIdleQueue(Ani::moveToStaticOrIdle(parrot, 77));
			Ani::stopAnimPlain(scene->aniById(570, 0));

			if (queue)
				queue->next();

			s_parrotFollows = 0;
			s_finalWalkDone = 1;
		}
	} else {
		s_timerParrot->startAt(-1);
		s_introDone = 1;
	}

	tickScene1122(game);
}

// Scene0568_handleMessage_stage11_22 (410450)
void handlerStages1122(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;
	const int kind = message->_cmd;
	const int parentId = static_cast<uint16>(message->_parentId);
	const int clickX = g_ngi->_sceneRect.left + message->_x;
	const int clickY = g_ngi->_sceneRect.top + message->_y;
	AniObject *ani = nullptr;

	switch (kind) {
	case 284:
		if (parentId == 593) {
			scene->pictureById(1824, 0)->setPos(-198, 360);
		} else if (parentId == 606) {
			s_bananaVisible = 0;
		} else {
			if (parentId == 1749)
				ani = scene->aniById(4124, 0);
			else
				ani = scene->aniById(594, 0);

			Ani::hide(ani);
		}
		break;

	case 130:
		if (message->_z == 2) {
			s_livesActive = 0;
			game._statusBar->removeCells(5);
			game._quiz->cancel();
			game._groups->fadeOut(593);

			MessageQueue *exit = scene->queueById(1838);

			exit->getCommandByIndex(3)->_z = game._step != 8 ? 2692 : 2564;
			exit->getCommandByIndex(6)->_z = game._step == 8 ? randomNumber() % 3 + 2565 : 2695;

			if (game._step == 8)
				scene->queueById(1840)->getCommandByIndex(4)->_z = randomNumber() % 3 + 2593;

			const int variant = game._step == 8 ? randomNumber() % 3 : 1;

			if (variant) {
				if (variant == 2) {
					scene->queueById(1832)->getCommandByIndex(0)->_z = 2572;
					scene->queueById(1833)->getCommandByIndex(2)->_z = 2573;
				}
			} else {
				scene->queueById(1832)->getCommandByIndex(0)->_z = 2568;
				scene->queueById(1833)->getCommandByIndex(2)->_z = 2569;
			}

			MessageQueue *queue = copyQueue(scene, variant + 1835, 0);

			if (variant == 1 && queue) {
				if (game._step == 8) {
					queue->getCommandByIndex(3)->_messageNum = 1840;
					queue->getCommandByIndex(2)->_cmd = 18;
					queue->getCommandByIndex(2)->_wait = 1;
				} else if (game._step == 20) {
					queue->getCommandByIndex(3)->_messageNum = 2294;
					queue->getCommandByIndex(2)->_cmd = 17;
					queue->getCommandByIndex(2)->_wait = 0;
				}
			}

			g_ngi->_globalMessageQueueList->_deleteParent = true;
			Ani::queueMessageQueue(scene->aniById(570, 0), queue);
			g_ngi->_globalMessageQueueList->_deleteParent = false;
		} else if (message->_z == 17) {
			game.sceneEnd();
		}
		break;

	case 285:
		switch (parentId) {
		case 586:
			s_livesActive = 1;

			for (int i = 0; i < 10; i++)
				game._statusBar->placeIcon(0);

			game._statusBar->removeCells(5);
			break;

		case 606:
			s_bananaVisible = 1;
			break;

		case 1749: {
			ani = scene->aniById(1749, 0);

			MessageQueue *queue = copyQueue(scene, 1887, 0);

			if (queue) {
				queue->getCommandByIndex(0)->_x = ani->pivotX();
				queue->getCommandByIndex(0)->_y = ani->pivotY();
				queue->next();
			}
			break;
		}

		default:
			Ani::queueMessageQueue(scene->aniById(594, 0), copyQueue(scene, 607, 0));
			break;
		}
		break;

	case 484:
		if (parentId == 570) {
			MessageQueue *queue = nullptr;

			switch (message->_z) {
			case 0:
				if (game._step == 8)
					queue = copyQueue(scene, 597, 0);
				else
					queue = copyQueue(scene, 2295, 0);

				Ani::queueMessageQueue(scene->aniById(570, 0), queue);
				break;

			case 1:
				if (game._step == 8)
					queue = copyQueue(game.sceneById(kGlobalScene), 599, 0);
				else
					queue = copyQueue(scene, 2453, 0);

				Ani::queueMessageQueue(game._hero, queue);
				break;

			case 2:
				s_questionOpen = 1;
				break;

			case 4:
			case 5:
				s_reactionKind = message->_z;
				break;

			case 6:
				startMonkeyQueues(game);
				break;

			default:
				break;
			}
		} else if (parentId == 586) {
			MessageQueue *queue;

			if (game._step == 8)
				queue = copyQueue(scene, 600, 0);
			else
				queue = copyQueue(scene, 2296, 0);

			Ani::queueMessageQueue(scene->aniById(570, 0), queue);
		}
		break;

	case 608: {
		MessageQueue *queue = nullptr;

		if (s_quizDone) {
			if (game._step == 8)
				queue = copyQueue(scene, 656, 0);
			else if (game._step == 20)
				queue = copyQueue(scene, 2290, 0);
		} else {
			game._quiz->_needsOptions = 1;
			queue = copyQueue(scene, static_cast<uint16>(s_statusBarFirst), 0);

			const int text = static_cast<uint16>(game._quiz->start());

			if (queue)
				queue->getCommandByIndex(2)->_z = text;

			game.showCursor(true);

			if (game._menu)
				game.showCursor(true);

			s_questionOpen = 0;
		}

		Ani::queueMessageQueue(scene->aniById(570, 0), queue);
		break;
	}

	case 1001:
		if (s_quizDebugClick)
			warning("Click x %d y %d", clickX, clickY);

		scene->clickHit(clickX, clickY);

		if (s_parrotFollows) {
			MessageQueue *walk = walkTo(game, clickX, clickY, -1, -1);

			if (walk) {
				g_ngi->_globalMessageQueueList->addMessageQueue(walk);
				Ani::queueMessageQueue(game._hero, walk);
			}
		}
		break;

	case 1008:
		handleTick1008(game);
		break;

	case 1011:
		ani = scene->aniById(parentId, message->_param);

		if (parentId > 1775) {
			if (parentId == 1776) {
				if (message->_z == 1779)
					stopSceneSound(game, scene, 2733);
			} else if (parentId == 1777 && message->_z == 1779) {
				stopSceneSound(game, scene, 2706);
			}
		} else if (parentId == 1775) {
			if (message->_z == 1779)
				stopSceneSound(game, scene, 2707);
		} else if (parentId == 586) {
			game._hero->_z = 30;
		}
		break;

	case 1012:
		ani = scene->aniById(parentId, message->_param);

		if (parentId > 560) {
			if (parentId > 1775) {
				switch (parentId) {
				case 1776:
					if (message->_z == 1778)
						playSoundOf(game, scene, 2733);
					break;

				case 1777:
					if (message->_z == 1778)
						playSoundOf(game, scene, 2706);
					break;

				case 4107:
					Ani::queueMessageQueue(ani, nullptr);
					Ani::startAnimEx(ani, 4107, 0);
					break;

				default:
					break;
				}
			} else if (parentId == 1775) {
				if (message->_z == 1778)
					playSoundOf(game, scene, 2707);
			} else if (parentId == 570 && message->_z == 641) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnimEx(ani, 643, 0);
				startMonkeyQueues(game);
			}
		} else if (parentId == 560) {
			if (s_parrotFollows || s_finalWalkDone) {
				game._parrot.onMovementEnd(message);
			} else if (message->_z == 76 || message->_z == 109) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnim(ani, 109, 0);
			}
		} else if (parentId == 136) {
			if (message->_z == 596 || message->_z == 628)
				game._quiz->startOption(message);
		}
		break;

	case 2000:
		ani = scene->aniById(parentId, 0);

		if (ani)
			ani->setPos(message->_x, message->_y);
		break;

	case 2001:
		tickScene1122(game);
		break;

	case 2004:
		handleStep2004(game, message);
		break;

	case 2100:
		if (s_statusBarFirst == 601) {
			if (message->_z <= 20) {
				s_parrotFollows = message->_z;
				ani = scene->aniById(560, 0);
				s_autoScrollOn = 1;
				game._parrot.setAltPose(1);
				game._parrot.place(static_cast<int>(ani->_z), ani->pivotX(), ani->pivotY());
				game._parrot.setRightLimit(1600);
			} else {
				s_heroCanTalk = 1;
			}

			game.showCursor(true);

			if (game._menu)
				game.showCursor(true);
		} else if (s_statusBarFirst == 2293) {
			MessageQueue *queue = copyQueue(scene, 2382, 0);

			Ani::queueMessageQueue(game._hero, queue);
			game._progressState._ship = 0;
		}
		break;

	case 2102:
		handleTimer2102(game, message);
		break;

	case 2103:
		handleClick2103(game, message);
		break;

	default:
		break;
	}
}

} // End of anonymous namespace

void registerScene0568(Game &game) {
	game.registerStage(11, initStage11);
	game.registerStage(22, initStage22);
	game.registerStage(23, initStage23);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
