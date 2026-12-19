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
#include "ngi/adv/newbarmalei/scene0568.h"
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

		queue = Ani::makeRunQueue(hero, x, y, 1, movements, endStatics, 0, 0, startX, startY, 0);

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

// the data of the stage 14 (the data section of the exe)
const uint16 kRobberStatics14[7] = { 77, 16461, 2306, 18690, 261, 317, 0 };
const uint16 kRobberMovements14[11] = { 2309, 2311, 257, 1766, 260, 280, 455, 291, 458, 1763, 0 };
const uint16 kRobberPrev14[10] = { 0, 0, 0, 16635, 251, 251, 251, 0, 0, 251 };
const uint16 kRobberNext14[10] = { 0, 0, 16635, 251, 0, 278, 0, 0, 251, 251 };
const uint16 kHeroStatics14[3] = { 111, 16495, 0 };
const uint16 kHeroMovements14[3] = { 255, 256, 0 };
const uint16 kHeroPrev14[2] = { 0, 0 };
const uint16 kHeroNext14[2] = { 0, 16461 };
// dword_4CE2F4, dword_4CE304: the slots of the fruits by the difficulty and their width
const int kSlotCount14[4] = { 0, 12, 10, 8 };
const int kSlotWidth14[4] = { 0, 140, 168, 210 };
const uint16 kFruitAnis[3] = { 825, 826, 2258 };
// word_4CE320, word_4CE328, word_4CE330
const uint16 kFruitHeroStatics[4] = { 17208, 18654, 18651, 16461 };
const uint16 kFruitHeroMovements[4] = { 2237, 2275, 2261, 2263 };
const uint16 kFruitRobberMovements[4] = { 2265, 2237, 2261, 2263 };

int s_robberActive = 0;
AniObject *s_heroFruit = nullptr;
AniObject *s_robberFruit = nullptr;
AniObject *s_robberHeld = nullptr;
AniObject *s_heroHeld = nullptr;
int s_throwOdds = 1;
int s_moviePlayed = 0;
int s_fruitHideOn = 1;
int s_houseDebugClick = 0;
int s_slotCount[12] = {};
int s_freeSlots[12] = {};
TimedCommand *s_timerFruit = nullptr;
TimedCommand *s_timerRobber = nullptr;
TimedCommand *s_timerRobberAct = nullptr;
TimedCommand *s_timerFruitLost = nullptr;
TimedCommand *s_timerAnimals = nullptr;

// the number of the command is for the queue; crash guard: the queue may be missing
void setMessageNum(MessageQueue *queue, int index, int value) {
	if (!queue)
		return;

	Command *command = queue->getCommandByIndex(index);

	if (command)
		command->_messageNum = value;
}

// the index of the object in the table of the fruits, 3 for none (scene_findAniInTable, 4079B0)
int fruitIndex(AniObject *ani) {
	int result = 0;

	for (; result < 3; result++) {
		if (ani && static_cast<uint16>(ani->_id) == kFruitAnis[result])
			break;
	}

	return result;
}

// the slot of a position of a fruit gets one fruit less; crash guard: the slot must exist
void releaseSlot(Game &game, int x) {
	const int slot = (x - 100) / kSlotWidth14[game._difficulty];

	if (slot >= 0 && slot < 12)
		s_slotCount[slot]--;
}

// the slot of a position of a fruit gets one fruit more
void occupySlot(Game &game, int x) {
	const int slot = (x - 100) / kSlotWidth14[game._difficulty];

	if (slot >= 0 && slot < 12)
		s_slotCount[slot]++;
}

// the animation of a thrown fruit leaves the scene with the next clearing
void dropFruit(Game &game, AniObject *ani) {
	if (ani->_copyId)
		game._tempAnis.push_back(ani);
}

// Scene0568_findNearestThrown (4079F0)
AniObject *findNearestThrown(Game &game, int x, int radius, int flag) {
	AniObject *result = nullptr;
	Scene *scene = game._scene;

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		AniObject *ani = scene->_aniObjects[i];
		const int id = static_cast<uint16>(ani->_id);

		if (id >= 825 && (id <= 826 || id == 2258) && ABS(ani->pivotX() - x) < radius) {
			Movement *movement = ani->currMovement();

			if ((!movement || (flag && static_cast<uint16>(movement->_id) == 116)) && (ani->_flags & 4) && ani != s_robberHeld && ani != s_heroHeld) {
				result = ani;
				radius = ABS(ani->pivotX() - x);
			}
		}
	}

	return result;
}

// Scene0568_robberThrow (407AD0)
void robberThrow(Game &game) {
	Scene *scene = game._scene;
	AniObject *robber = scene->aniById(570, 0);

	if (!s_robberActive || !s_heroFruit)
		return;

	if (movementIdOf(s_heroFruit) != 23)
		return;

	if (s_heroFruit->pivotX() >= robber->pivotX() + 300)
		return;

	bool throws = !(robber->_flags & 1) && staticsIdOf(robber) == 17208;

	if (!throws) {
		const int id = movementIdOf(robber);

		if ((robber->pivotX() < g_ngi->_sceneRect.left + 200 || (game._difficulty == 3 && randomNumber() % 4 != 0))
				&& (!robber->currMovement() || (id != 711 && id != 2372)))
			throws = true;
	}

	if (throws && game._hero->pivotX() > robber->pivotX() + 350) {
		Ani::setStatic(robber, 17208);
		Ani::queueMessageQueue(robber, copyQueue(scene, 829, 0));

		if (s_robberHeld) {
			if (!(s_robberHeld->_flags & 4))
				dropFruit(game, s_robberHeld);

			s_robberHeld = nullptr;
		}
	}
}

// Scene0568_pickSpawnSlot (409B90)
int pickSpawnSlot(Game &game) {
	const int count = kSlotCount14[game._difficulty];
	int free = 0;

	for (int slot = 0; slot < count; slot++) {
		const int room = 1 - s_slotCount[slot];

		if (room > 0) {
			// crash guard: the list of the free slots has 12 places
			for (int i = 0; i < room && free + i < 12; i++)
				s_freeSlots[free + i] = slot;

			free += room;
		}
	}

	if (!free)
		return -1;

	const int result = s_freeSlots[randomNumber() % MIN(free, 12)];

	s_slotCount[result]++;

	return result;
}

// scene_getAniOffset (407940)
Common::Point fruitOffset(AniObject *ani) {
	switch (static_cast<uint16>(ani->_id)) {
	case 826:
		return Common::Point(130, -40);

	case 825:
	case 2258:
		return Common::Point(100, -40);

	default:
		return Common::Point(0, 0);
	}
}

// the message 2000 of the fruits: the robber picks one up, or a new one falls
void handleFruitTimer14(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);

	if (parentId == 570) {
		AniObject *robber = scene->aniById(570, 0);

		if (s_robberActive && !(robber->_flags & 1) && staticsIdOf(robber) == 17208 && randomNumber() % s_throwOdds) {
			const int x = robber->pivotX() + 100;

			s_throwOdds = 3;

			AniObject *fruit = findNearestThrown(game, x, 60, 0);

			if (fruit)
				releaseSlot(game, x);

			const int index = fruitIndex(fruit);
			MessageQueue *queue = copyQueue(scene, 836, 1);

			setMessageNum(queue, 0, kFruitRobberMovements[index]);
			Ani::queueMessageQueue(robber, queue);
			s_robberHeld = fruit;
		} else {
			s_throwOdds++;
		}
	} else if (parentId == 825 && !(randomNumber() % 3)) {
		int x = -1;
		AniObject *robber = scene->aniById(570, 0);

		if (s_robberActive && game._hero->pivotX() - robber->pivotX() < 350) {
			const int near = robber->pivotX() + 100;

			if (!findNearestThrown(game, near, 60, 1))
				x = near;
		}

		if (x == -1) {
			const int slot = pickSpawnSlot(game);

			if (slot > -1) {
				const int width = kSlotWidth14[game._difficulty];

				x = randomNumber() % width + slot * width + 100;
			}
		}

		if (x != -1) {
			AniObject *source = scene->aniById(kFruitAnis[randomNumber() % 3], 0);
			AniObject *fruit = new AniObject(source);

			scene->enterAni(fruit, true);

			MessageQueue *queue = copyQueue(scene, 838, 1);

			if (queue) {
				queue->getCommandByIndex(0)->_x = x;
				Ani::setQueueObject(queue, static_cast<uint16>(fruit->_id), fruit->_copyId);
			}

			Ani::queueMessageQueue(fruit, queue);
			occupySlot(game, x);
		}
	} else if (parentId == 0) {
		Movement *movement = game._hero->currMovement();

		if (movement) {
			const int id = static_cast<uint16>(movement->_id);

			if (id == 2238 || id == 467 || id == 2268 || id == 2271 || id == 2237 || id == 2261 || id == 2275)
				return;
		} else if (staticsIdOf(game._hero) == 18643) {
			return;
		}

		if (!s_robberActive)
			return;

		AniObject *held = s_heroHeld;

		if (!held) {
			const int x = game._hero->pivotX() - 50;

			held = findNearestThrown(game, x, 40, 0);

			if (held)
				releaseSlot(game, x);
		}

		const int index = fruitIndex(held);
		MessageQueue *queue = copyQueue(scene, 832, 1);

		setMessageNum(queue, 0, kFruitHeroStatics[index]);
		setMessageNum(queue, 1, kFruitHeroMovements[index]);

		AniObject *robber = scene->aniById(570, 0);

		if (index == 3 && game._hero->pivotX() - robber->pivotX() < 350)
			setMessageNum(queue, 1, 2273);

		Ani::queueMessageQueue(game._hero, queue);
		s_heroHeld = held;
	}
}

// the end of the flight of a fruit: the hero or the robber has it
void endFlight(AniObject *fruit) {
	s_fruitHideOn = 0;
	Ani::setStatic(fruit, static_cast<uint16>(fruit->currMovement()->_nextStatic->_id));
	Ani::queueMessageQueue(fruit, nullptr);
	Ani::startAnim(fruit, 711, 0);
	s_fruitHideOn = 1;
}

// the part of the message 1008 for the stage 14 that moves the fruits (the label of robberThrow)
void handleFruitTick14(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	if (!s_robberActive) {
		AniObject *fruit = s_robberFruit;

		if (fruit && movementIdOf(fruit) == 562) {
			const int width = Ani::currentSize(hero).x;
			const int x = fruit->pivotX();

			if ((x > hero->pivotX() - 3 * width / 2 && x < hero->pivotX() + 3 * width / 2) || Ani::pixelOverlap(fruit, hero)) {
				endFlight(fruit);
				s_robberFruit = nullptr;
				game.post(new Message(0, 2367, 0, 0, 0, 1, 0, 0, 0), true);
			}
		}

		robberThrow(game);
		return;
	}

	AniObject *robber = scene->aniById(570, 0);
	Movement *heroMovement = hero->currMovement();
	int heroMovementId = 0;
	bool catching = false;

	if (heroMovement) {
		heroMovementId = static_cast<uint16>(heroMovement->_id);

		if (heroMovementId == 2287 || heroMovementId == 2285 || heroMovementId == 2283 || heroMovementId == 2281)
			catching = true;
	}

	AniObject *fruit = s_robberFruit;

	if (fruit && movementIdOf(fruit) == 562) {
		bool hit = false;
		bool direct = true;

		if (heroMovement && (heroMovementId == 2238 || heroMovementId == 333 || heroMovementId == 711 || heroMovementId == 2279
				|| heroMovementId == 2277 || heroMovementId == 2239 || catching))
			direct = false;

		if (direct) {
			const int width = Ani::currentSize(hero).x;
			const int x = fruit->pivotX();

			hit = x > hero->pivotX() - 3 * width / 2 && x < hero->pivotX() + 3 * width / 2;
		}

		if (!hit)
			hit = Ani::pixelOverlap(fruit, hero) || (hero->pivotX() - robber->pivotX() < 350 && !catching);

		if (hit) {
			Ani::queueMessageQueue(hero, nullptr);
			Ani::setStatic(hero, 16461);

			MessageQueue *queue = copyQueue(scene, 833, 0);

			if (static_cast<uint16>(fruit->_id) == 2258) {
				setMessageNum(queue, 1, 24);
				game.post(new Message(0, 2366, 0, 0, 0, 1, 0, 0, 0), true);
			} else {
				setMessageNum(queue, 1, 0);
				game.post(new Message(0, 2367, 0, 0, 0, 1, 0, 0, 0), true);
			}

			Ani::queueMessageQueue(hero, queue);
			endFlight(fruit);
			s_robberFruit = nullptr;

			if (s_heroHeld) {
				dropFruit(game, s_heroHeld);
				s_heroHeld = nullptr;
			}

			game.tickTimed(s_timerFruitLost);
			game._statusBar->stepIcon(2, 1);
		}
	}

	AniObject *thrown = s_heroFruit;

	if (thrown && movementIdOf(thrown) == 23) {
		const int robberMovementId = movementIdOf(robber);
		bool hit = false;

		if (robber->currMovement() && robberMovementId == 2372) {
			robberThrow(game);
			return;
		}

		bool range;

		if (robber->currMovement())
			range = robberMovementId != 2238 && robberMovementId != 333 && robberMovementId != 2372 && robberMovementId != 711;
		else
			range = staticsIdOf(robber) == 17208;

		if (range)
			hit = thrown->pivotX() < robber->pivotX() + 70 && thrown->pivotX() > robber->pivotX() - 70;

		if (!hit)
			hit = Ani::pixelOverlap(thrown, robber) || hero->pivotX() - robber->pivotX() < 350;

		if (hit) {
			Ani::queueMessageQueue(robber, nullptr);
			Ani::setStatic(robber, 17208);

			MessageQueue *queue = copyQueue(scene, 835, 0);

			if (static_cast<uint16>(thrown->_id) == 2258) {
				game.post(new Message(0, 2365, 0, 0, 0, 1, 0, 0, 0), true);
				setMessageNum(queue, 1, 24);
			} else {
				game.post(new Message(0, 2364, 0, 0, 0, 1, 0, 0, 0), true);
				setMessageNum(queue, 1, 0);
			}

			Ani::queueMessageQueue(robber, queue);
			s_fruitHideOn = 0;
			Ani::setStatic(thrown, static_cast<uint16>(thrown->currMovement()->_nextStatic->_id));
			Ani::queueMessageQueue(thrown, nullptr);
			Ani::startAnim(thrown, 710, 0);
			thrown->setPos(thrown->pivotX(), thrown->pivotY() - 50);
			s_fruitHideOn = 1;
			game._statusBar->stepIcon(2, 0);
			s_heroFruit = nullptr;

			if (s_robberHeld) {
				dropFruit(game, s_robberHeld);
				s_robberHeld = nullptr;
			}
		}
	}

	robberThrow(game);
}

// the tick of the stage 14: the temporary animations go, the robber side scrolls
void tickScene14(Game &game) {
	game.clearTempList();

	if (!s_robberActive)
		return;

	Scene *scene = game._scene;
	AniObject *robber = scene->aniById(570, 0);
	const Common::Rect &view = g_ngi->_sceneRect;
	const int heroX = game._hero->pivotX();

	if (heroX <= view.right - 100) {
		if (robber->pivotX() < view.left + 200 && heroX < view.right - 120)
			scene->_x = -20;
	} else {
		scene->_x = 20;
	}
}

// the messages 2102 of the stage 14
void handleTimer14(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parentId, message->_param);

	if (parentId == 570) {
		if (!s_robberActive || (game._hero->_flags & 1) || !ani || (ani->_flags & 1) || staticsIdOf(ani) != 17208)
			return;

		Ani::queueMessageQueue(ani, copyQueue(scene, 2297, 0));
	} else if (parentId == 594) {
		Ani::queueMessageQueue(scene->aniById(570, 0), copyQueue(scene, 2304, 0));
	} else if (parentId == 1776) {
		AniObject *animal = scene->aniById(randomNumber() % 3 + 1775, 0);

		// crash guard: the animal is read before the test
		if (!animal)
			return;

		const int id = static_cast<uint16>(animal->_id);
		const int queueId = id == 1776 ? 1792 : 1800 - (randomNumber() % 3 != 0);

		if (!(animal->_flags & 1)) {
			MessageQueue *queue = copyQueue(scene, queueId, 1);

			if (queue) {
				Ani::setQueueObject(queue, id, 0);

				if (queueId == 1792 || queueId == 1799) {
					const int count = randomNumber() % 2;

					for (int i = 0; i < count; i++)
						queue->removeCommand(1, true);
				}
			}

			Ani::queueMessageQueue(animal, queue);
		}
	}
}

// the message 3340: the hero stops and takes the fruit
void handleHeroCatch14(Game &game) {
	AniObject *hero = game._hero;
	Scene *scene = game._scene;

	if (!s_robberActive)
		return;

	Movement *movement = hero->currMovement();

	if (movement) {
		const int id = static_cast<uint16>(movement->_id);

		if (id == 2238 || id == 711 || id == 2239)
			return;
	} else if (staticsIdOf(hero) != 16461) {
		return;
	}

	Ani::queueMessageQueue(hero, nullptr);

	if (hero->currMovement())
		Ani::moveToStaticWait(hero, static_cast<uint16>(hero->currMovement()->_nextStatic->_id));

	MessageQueue *queue = copyQueue(scene, 834, 0);
	const int x = hero->pivotX();
	bool close = false;

	if (x < 1500 && x - scene->aniById(570, 0)->pivotX() < 500)
		close = true;

	const int id = staticsIdOf(hero);
	int movementId = 0;

	if (id > 17208) {
		if (id == 18651)
			movementId = close ? 2281 : 2277;
		else if (id == 18654)
			movementId = close ? 2283 : 2279;
	} else if (id == 17208) {
		movementId = close ? 2285 : 711;
	} else if (id == 16461) {
		movementId = close ? 2287 : 2239;
	}

	if (movementId)
		setMessageNum(queue, 0, movementId);

	Ani::queueMessageQueue(hero, queue);
}

// the messages 130 of the stage 14
void handleExit14(Game &game, Message *message) {
	Scene *scene = game._scene;

	switch (message->_z) {
	case 2: {
		AniObject *robber = scene->aniById(570, 0);
		MessageQueue *queue = copyQueue(scene, 2373, 0);

		// crash guard: the fruit of the hero may be missing
		if (s_heroFruit && static_cast<uint16>(s_heroFruit->_id) == 2258)
			setMessageNum(queue, 1, 24);
		else
			setMessageNum(queue, 1, 0);

		Ani::queueMessageQueue(robber, queue);
		break;
	}

	case 3: {
		s_robberActive = 0;

		AniObject *robber = scene->aniById(570, 0);
		MessageQueue *queue = copyQueue(scene, 2381, 1);

		if (queue && game._hero->pivotX() - robber->pivotX() < 200) {
			queue->removeCommand(1, true);
			queue->removeCommand(1, true);
			queue->removeCommand(1, true);
		}

		Ani::queueMessageQueue(robber, queue);
		Ani::queueMessageQueue(game._hero, nullptr);
		break;
	}

	case 17:
		game._progressState._ship = 0;
		game.sceneEnd();
		break;

	default:
		break;
	}
}

// the messages 1012 of the stage 14: a movement of an object ends
void handleMovementEnd14(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parentId, message->_param);

	if (parentId > 586) {
		if (parentId >= 825 && (parentId <= 826 || parentId == 2258)) {
			const int z = message->_z;

			if ((z == 23 || z == 562) && s_fruitHideOn && ani) {
				if (z == 562)
					s_timerFruitLost->start();

				Ani::hide(ani);

				if (ani == s_heroFruit)
					s_heroFruit = nullptr;

				if (ani == s_robberFruit)
					s_robberFruit = nullptr;

				dropFruit(game, ani);
			}
		}
	} else if (parentId == 570) {
		const int z = message->_z;

		if (z == 711) {
			game.post(new Message(570, 2000, 0, 0, 0, 1, 0, 0, 0), true);
		} else if (z == 2372) {
			for (int i = 0; i < 7; i++)
				game._statusBar->placeIcon(0);
		} else {
			s_timerRobberAct->start();
		}
	}
}

// Scene0568_handleMessage_stage14 (407CF0)
void handlerStage14(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;
	const int kind = message->_cmd;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *ani = nullptr;

	switch (kind) {
	case 130:
		handleExit14(game, message);
		break;

	case 284:
		if (parentId == 570) {
			if (s_robberHeld)
				Ani::hide(s_robberHeld);
		} else if (parentId == 586) {
			if (s_heroHeld) {
				Ani::hide(s_heroHeld);
			} else if (movementIdOf(game._hero) == 2451) {
				scene->pictureById(2452, 0)->setPos(-1000, 0);
			}
		}
		break;

	case 285:
		if (parentId == 570) {
			ani = scene->aniById(570, 0);

			AniObject *fruit = s_robberHeld;

			if (!fruit)
				fruit = scene->aniById(826, 0);

			s_robberFruit = fruit;
			s_robberHeld = nullptr;

			MessageQueue *queue = copyQueue(scene, 830, 1);
			const Common::Point offset = fruitOffset(fruit);

			if (queue) {
				queue->getCommandByIndex(0)->_x = ani->pivotX() + offset.x;
				queue->getCommandByIndex(0)->_y = ani->pivotY() + offset.y;
				Ani::setQueueObject(queue, static_cast<uint16>(fruit->_id), fruit->_copyId);
				Ani::queueMessageQueue(fruit, queue);
			}
		} else if (parentId == 586) {
			MessageQueue *queue = copyQueue(scene, 831, 1);
			AniObject *fruit = s_heroHeld;

			s_heroFruit = s_heroHeld;
			s_heroHeld = nullptr;

			// crash guard: the hero had no fruit in the hand
			if (queue && fruit) {
				queue->getCommandByIndex(0)->_x = game._hero->pivotX() - 100;
				queue->getCommandByIndex(0)->_y = game._hero->pivotY() - 50;
				Ani::setQueueObject(queue, static_cast<uint16>(fruit->_id), fruit->_copyId);
				Ani::queueMessageQueue(fruit, queue);
			}
		}
		break;

	case 1001:
		if (s_houseDebugClick)
			warning("Click x %d y %d", g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);

		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0), true);
		break;

	case 1008:
		handleFruitTick14(game);
		tickScene14(game);
		break;

	case 1011:
		if (parentId == 586 && (message->_z == 467 || message->_z == 2268 || message->_z == 2271) && s_heroHeld)
			Ani::hide(s_heroHeld);
		break;

	case 1012:
		handleMovementEnd14(game, message);
		break;

	case 2000:
		handleFruitTimer14(game, message);
		break;

	case 2001:
		tickScene14(game);
		break;

	case 2004:
		if (parentId == 570) {
			ani = scene->aniById(570, 0);

			if (!s_moviePlayed && ani->pivotX() < 100) {
				game._status = nullptr;
				game.drawStatusBar();

				if (!game.playMovie("win14", false, true, true)) {
					s_moviePlayed = 1;
					g_ngi->_sceneRect.translate(700, 0);
				}

				game.sceneEnd();
			}
		}
		break;

	case 2100:
		s_robberActive = message->_z;

		if (s_robberActive && !game._status)
			game._statusBar->setup(2355, 7, 1, 0, 0, 0, 0, 2354, 7);
		break;

	case 2102:
		handleTimer14(game, message);
		break;

	case 3340:
		handleHeroCatch14(game);
		break;

	default:
		break;
	}
}

// Scene0568_init_stage14 (409C20)
void initStage14(Game &game) {
	Scene *scene = game._scene;

	s_robberActive = 0;
	game._borrow.borrowMovementsFor(kRobberStatics14, kRobberMovements14, kRobberPrev14, kRobberNext14, scene->aniById(570, 0));
	game._hero = scene->aniById(586, 0);
	game._borrow.borrowMovements(kHeroStatics14, kHeroMovements14, kHeroPrev14, kHeroNext14);

	game._hero->_initialCounter = 1;
	scene->aniById(570, 0)->_initialCounter = 1;
	scene->aniById(1776, 0)->_initialCounter = 1;
	scene->aniById(1775, 0)->_initialCounter = 1;
	scene->aniById(1777, 0)->_initialCounter = 1;

	game._handler = handlerStage14;

	s_timerFruit = game.addTimedCommand(new Message(825, 2000, 0, 0, 0, 1, 0, 0, 0), 7, 1008, false, 0);
	s_timerFruit->startAt(-1);

	g_ngi->_scrollSpeed = 2;

	scene->aniById(825, 0)->_shadowsOn = 0;
	scene->aniById(826, 0)->_shadowsOn = 0;
	scene->aniById(2258, 0)->_shadowsOn = 0;

	for (int i = 0; i < 12; i++)
		s_slotCount[i] = 0;

	s_robberFruit = nullptr;
	s_heroFruit = nullptr;
	s_robberHeld = nullptr;
	s_heroHeld = nullptr;

	for (int i = 0; i < 1000; i++) {
		game.tickTimed(s_timerFruit);
		scene->update(0);
	}

	for (int i = 0; i < 4; i++)
		scene->pictureById(i + 1734, 0)->setPos(-1000, 0);

	MessageQueue *queue = copyQueue(scene, game._progressState._ship ? 827 : 2383, 0);

	game._startQueue = queue;

	if (queue)
		(new MessageQueue(queue, 0, 0))->next();

	scene->update(0);
	scene->update(0);

	s_timerRobber = game.addTimedCommand(new Message(570, 2000, 0, 0, 0, 1, 0, 0, 0), 25, 1008, false, 0);
	s_timerRobber->startAt(-1);

	s_timerRobberAct = game.addTimedCommand(new Message(570, 2102, 0, 0, 0, 1, 0, 0, 0), 36, 1008, false, 0);
	s_timerRobberAct->startAt(-1);

	s_timerFruitLost = game.addTimedCommand(new Message(594, 2102, 0, 0, 0, 1, 0, 0, 0), 2, 233, false, 0);
	s_timerFruitLost->startAt(-1);

	s_timerAnimals = game.addTimedCommand(new Message(1776, 2102, 0, 0, 0, 1, 0, 0, 0), 6, 1008, false, 0);
	s_timerAnimals->startAt(-1);

	s_robberHeld = scene->aniById(826, 0);
	scene->pictureById(567, 0)->setPos(0, -1000);
	scene->pictureById(569, 0)->setPos(0, -1000);
	game._status = nullptr;

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, game.sceneById(kMusicScene), 1500);

	s_moviePlayed = 0;
	game._progressState._ship = 1;
	s_fruitHideOn = 1;
	s_throwOdds = 1;
}

// the data of the village (the data section of the exe)
const uint16 kVillageStatics[9] = { 317, 16701, 212, 16596, 215, 312, 111, 16495, 0 };
const uint16 kVillageMovements[22] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 254, 109, 255, 1257, 1141, 625, 596, 0
};
const uint16 kVillagePrev[21] = { 16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 16461, 0, 0, 77, 16461, 0, 16461 };
const uint16 kVillageNext[21] = { 0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
const uint16 kVillageAmbient[21] = {
	1654, 1639, 1640, 1641, 1642, 1643, 1644, 1648, 1649, 1809, 1811, 1812, 1813, 1814, 1815, 1816, 1817, 1818, 1882, 1883, 1819
};
// dword_4CE694, dword_4CE6A4: the odds of the visits of Tush by the difficulty
const int kTushVisitOdds[4] = { 0, 7, 5, 4 };
const int kTushHideOdds[4] = { 0, 8, 5, 2 };
const int kTushSideLeft[2] = { 250, 1100 };
const int kTushSideRight[2] = { 650, 1500 };
// dword_4CE6C8: the places of the hero where Tush waits
const int kTushPlaces[5] = { 60, 320, 700, 1350, 1526 };
// dword_4E7A38: the places of the pictures 1734 to 1737
const Common::Point kVillagePictures[4] = { Common::Point(954, 27), Common::Point(1379, 58), Common::Point(1655, 56), Common::Point(1104, 0) };
// the speech of the parrot: 4E09D4 .. 4E09F8
const uint16 kParrotSpeech1[1] = { 2549 };
const int kParrotGate1[1] = { 1 };
const uint16 kParrotSpeechTush[1] = { 2541 };
const int kParrotGateTush[1] = { 1 };
const uint16 kParrotSpeech5[5] = { 2536, 2537, 2538, 2539, 2540 };
const int kParrotGate5[5] = { 1, 1, 1, 1, 1 };
const uint16 kParrotSpeech6[6] = { 2543, 2544, 2545, 2546, 2547, 2548 };
const int kParrotGate6[6] = { 1, 1, 1, 1, 1, 1 };

// dword_4E7A30, dword_4E7A34: the place where the hero goes to the plane
int s_planeX = 880;
int s_planeY = 300;
int s_heroMode = 0;
int s_tushMode = 0;
int s_tushHidden = 1;
int s_critterState = 0;
int s_critterOdds = 7;
int s_inputEnabled = 1;
int s_ripple = 0;
int s_leaveStep = 0;
int s_tushCalled = 0;
int s_tushSeen = 0;
int s_holdingItem = 0;
int s_scrollEnabled = 1;
int s_musicState = 0;
int s_wanderSide = 0;
int s_villageDebugClick = 0;
VisibleObject *s_villageScroll[2] = { nullptr, nullptr };
TimedCommand *s_timerRipple = nullptr;
TimedCommand *s_timerBird = nullptr;
TimedCommand *s_timerCritter = nullptr;

void handlerVillage(Game &game, Message *message);

// the object takes statics of another object; crash guard: the statics may be missing
void takeStatics(AniObject *to, AniObject *from, int id) {
	Statics *statics = from->getStatic(id);

	if (statics)
		Ani::addStatics(to, statics);
}

// the object takes a movement of another object; crash guard: the movement may be missing
void takeMovement(AniObject *to, AniObject *from, int id) {
	Movement *movement = from->getMovement(id);

	if (movement)
		Ani::addMovement(to, movement);
}

// the hero takes a movement of another object that begins and ends in statics of the hero
void takeHeroMovement(AniObject *hero, AniObject *from, int id, int prevId, int nextId) {
	Movement *movement = from->getMovement(id);

	// crash guard: the movement may be missing
	if (!movement)
		return;

	movement->_prevStatic = hero->getStatic(prevId);
	movement->_nextStatic = hero->getStatic(nextId);
	Ani::addMovement(hero, movement);
}

// nearestTableValue (41F860)
int nearestTableValue(int x, int upward) {
	int i;

	if (upward) {
		for (i = 0; i < 5 && kTushPlaces[i] <= x; i++) {
		}
	} else {
		for (i = 4; i >= 0 && kTushPlaces[i] >= x; i--) {
		}
	}

	if (i >= 5)
		i = 4;

	if (i < 0)
		i = 0;

	return kTushPlaces[i];
}

// Scene0568_moveHeroTo (424D80)
MessageQueue *moveHeroTo(Game &game, int startStatics, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	MessageQueue *queue = nullptr;
	int fromX;

	if (startX == -1 && startY == -1)
		fromX = hero->pivotX();
	else
		fromX = startX;

	uint16 list[2] = { 0, 0 };
	int endStatics = 0;
	bool fit = false;

	if (x > 1700)
		x = 1700;

	if (s_heroMode == 1 && x == s_planeX && y == s_planeY)
		fit = true;

	if (!s_heroMode && (x == 850 || x == 1100))
		fit = true;

	if (x < 50)
		x = 80;

	if (ABS(x - fromX) > 60 || hero->currMovement() || (fit && ABS(x - fromX) > 5)) {
		if (s_heroMode == 0) {
			if (x > fromX) {
				list[0] = 319;
				endStatics = 77;
			} else {
				list[0] = 321;
				endStatics = 16461;
			}
		} else if (s_heroMode == 1) {
			if (x > fromX) {
				list[0] = 1739;
				endStatics = 800;
			} else {
				list[0] = 1740;
				endStatics = 17184;
			}
		}

		if (x == 850 && !s_heroMode)
			endStatics = 77;

		if (x == 1100 && !s_heroMode)
			endStatics = 16461;

		queue = Ani::makeRunQueue(hero, x, y, 1, list, endStatics, false, startStatics, startX, startY, fit);

		Scene *scene = game._scene;

		if (s_scrollEnabled) {
			if (x > fromX && scene->_x < 0)
				scene->_x = 0;
			else if (x < fromX && scene->_x > 0)
				scene->_x = 0;
		}
	}

	return queue;
}

// Scene0568_moveTushTo (425060)
MessageQueue *moveTushTo(Game &game, bool fit, int x, int y) {
	AniObject *tush = game._scene->aniById(1163, 0);
	const int tushX = tush->pivotX();

	if (ABS(x - tushX) > 60 || tush->currMovement() || (fit && ABS(x - tushX) > 5)) {
		uint16 list[2] = { 0, 0 };
		int endStatics;

		if (s_tushMode) {
			if (x > tushX) {
				list[0] = 1724;
				endStatics = 1721;
			} else {
				list[0] = 1725;
				endStatics = 18105;
			}
		} else if (x > tushX) {
			list[0] = 109;
			endStatics = 77;
		} else {
			list[0] = 255;
			endStatics = 16461;
		}

		return Ani::makeRunQueue(tush, x, y, 1, list, endStatics, false, 0, -1, -1, fit);
	}

	return nullptr;
}

// Scene0568_findNearbyTush (4254B0)
AniObject *findNearbyTush(Game &game, bool facing) {
	AniObject *tush = game._scene->aniById(1163, 0);
	AniObject *hero = game._hero;

	if (static_cast<int>(tush->_z) < 170) {
		if (facing) {
			if ((tush->_flags & 4) && tush->pivotX() > hero->pivotX() && tush->pivotX() - hero->pivotX() < 140)
				return tush;
		} else if ((tush->_flags & 4) && tush->pivotX() < hero->pivotX() && hero->pivotX() - tush->pivotX() < 140) {
			return tush;
		}
	}

	return nullptr;
}

// Scene0568_setLeaveMovements (425B50)
void setLeaveMovements(Game &game, MessageQueue *queue) {
	if (game._hero->pivotX() <= 975) {
		setMessageNum(queue, 5, 212);
		setMessageNum(queue, 6, 213);
		setMessageNum(queue, 8, 309);
	} else {
		setMessageNum(queue, 5, 16596);
		setMessageNum(queue, 6, 625);
		setMessageNum(queue, 8, 596);
	}
}

// Scene0568_updateScroll (425300); the check of the facing is Scene0568_isHeroFacingRight (4251D0)
void updateScroll(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;

	if (s_scrollEnabled) {
		const int heroX = game._hero->pivotX();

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
	} else {
		scene->_x = 800 - view.left;
	}

	int dx = 0;

	if (static_cast<int>(scene->_x) >= step)
		dx = step / 2;
	else if (static_cast<int>(scene->_x) <= -step && view.left > 0)
		dx = -step / 2;

	Common::Array<VisibleObject *> objects;

	for (int i = 0; i < 2; i++) {
		if (s_villageScroll[i])
			objects.push_back(s_villageScroll[i]);
	}

	shiftObjects(objects, dx, 0);
	game._flock.offsetAll(dx, 0);
}

// Scene0568_getCursor (4256C0)
void getCursor(Game &game) {
	if (!game._active)
		return;

	const Common::Point point = mouseInScene(game);
	int copyId = 0;
	const int id = static_cast<uint16>(game._scene->hitTest(point.x, point.y, &copyId));
	int cursor = kCursorPointer;

	if (id > 1163) {
		switch (id) {
		case 1733:
		case 1734:
		case 1735:
		case 1736:
		case 1737:
		case 1745:
		case 1753:
			cursor = kCursorHand;
			break;

		case 1775:
		case 1776:
		case 1777:
			cursor = s_leaveStep && s_inputEnabled ? kCursorHand : kCursorPointer;
			break;

		default:
			cursor = game._flock.cursorAt(id);

			if (cursor == kCursorPointer)
				cursor = game._scrollLimits.cursorAt(point.x);
			break;
		}
	} else if (id == 1163 || id == 586) {
		if (s_tushMode == 1)
			cursor = kCursorHand;
	} else {
		cursor = game._flock.cursorAt(id);

		if (cursor == kCursorPointer)
			cursor = game._scrollLimits.cursorAt(point.x);
	}

	game.setCursor(cursor);
}

// Scene0568_updateMusic (425960)
void updateMusic(Game &game) {
	if (!s_musicState)
		return;

	Sound *music = game._sound._music;

	if (!music) {
		game._sound.disc().volumeTick(s_musicState == 2);
		return;
	}

	const int volume = music->buffer() ? music->buffer()->volume() : -1000;

	if (volume > -1000) {
		music->buffer()->setVolume(volume - 40);
		return;
	}

	bool keep = false;

	if (music->buffer()) {
		music->buffer()->setVolume(-1000);
		music->release();
	}

	switch (s_musicState) {
	case 1:
		game._sound._music = game._sound.list(game._scene->_sceneId) ? game._sound.list(game._scene->_sceneId)->byId(1894) : nullptr;
		break;

	case 2:
		game._sound._music = sceneSound(game, game.sceneById(1673), 1712);
		break;

	case 3:
		keep = true;
		break;

	default:
		break;
	}

	if (!keep) {
		music = game._sound._music;

		if (game._sound._musicVolume > game._sound._minVolume)
			music->play(1);

		music->buffer()->setVolume(game._sound._musicVolume);
		s_musicState = 0;
	}
}

// Scene0568_reset (4270B0)
void resetVillage(Game &game) {
	Scene *scene = game._scene;

	s_musicState = 0;

	for (int i = 0; i < 4; i++)
		scene->pictureById(i + 1734, 0)->setPos(-1000, 0);

	const int pick = randomNumber() % 4;

	scene->pictureById(pick + 1734, 0)->setPos(kVillagePictures[pick].x, kVillagePictures[pick].y);
	s_critterState = 0;
	s_critterOdds = 7;
	s_inputEnabled = 1;
	s_ripple = 0;
	s_leaveStep = 0;
	s_tushMode = 0;
	s_tushCalled = 0;
	s_tushSeen = 0;
	s_tushHidden = 1;
	s_holdingItem = 0;
	s_scrollEnabled = 1;
	s_heroMode = 0;
	game._statusBar->refresh(6, true);
}

// a copy of an animation of another scene is added to the scene when the scene has none of it
AniObject *enterCopy(Scene *scene, AniObject *source, int copyId) {
	AniObject *ani = scene->aniById(source->_id, copyId);

	if (!ani) {
		ani = copyId ? new AniObject(source) : source;
		scene->enterAni(ani, true);
	}

	return ani;
}

// Scene0568_init (425C10)
void initVillage(Game &game) {
	Scene *scene = game._scene;

	game._hero = scene->aniById(586, 0);
	game._borrow.borrowMovements(kVillageStatics, kVillageMovements, kVillagePrev, kVillageNext);
	game._statusBar->setup(1030, 6, 100, 1822, 1029, 1023, 0, 0, 0);
	game._handler = handlerVillage;

	AniObject *hero = game._hero;
	AniObject *parrot = game.sceneById(kGlobalScene)->aniById(560, 0);

	enterCopy(scene, parrot, 0);

	AniObject *source = game.sceneById(441)->aniById(463, 0);

	takeHeroMovement(hero, source, 497, 77, 498);
	takeHeroMovement(hero, source, 499, 16461, 16882);
	takeHeroMovement(hero, source, 488, 498, 77);
	takeHeroMovement(hero, source, 480, 16882, 16461);

	enterCopy(scene, game.sceneById(kGlobalScene)->aniById(1163, 0), 0);

	AniObject *library = game.sceneById(kGlobalScene)->aniById(593, 0);
	AniObject *robber = scene->aniById(570, 0);

	takeStatics(robber, library, 699);
	takeStatics(robber, library, 17083);
	takeStatics(robber, library, 312);
	takeStatics(robber, library, 16696);
	takeMovement(robber, library, 315);
	takeMovement(robber, library, 1063);
	takeMovement(robber, library, 313);
	takeMovement(robber, library, 1064);

	const Common::Point birds[3] = { Common::Point(450, 390), Common::Point(1150, 350), Common::Point(1450, 390) };

	game._flock.spawn(3, birds);
	game._flock.spawnArea(randomNumber() % 2 + 3, -10, 0, 2000, 300, true, 0, 140);
	g_ngi->_scrollSpeed = 4;
	resetVillage(game);

	AniObject *monkey = game.sceneById(kRobberScene)->aniById(136, 0);

	enterCopy(scene, monkey, 0);
	monkey->_shadowsOn = 0;

	AniObject *arm = game.sceneById(kRobberScene)->aniById(388, 0);

	enterCopy(scene, arm, 0);
	arm->_shadowsOn = 0;

	MessageQueue *queue = copyQueue(scene, 1825, 1);

	if (queue) {
		Ani::setQueueObject(queue, 388, 0);
		queue->getCommandByIndex(0)->_x += 3;
		queue->getCommandByIndex(0)->_y += 62;
		queue->getCommandByIndex(0)->_z = 110;
		queue->getCommandByIndex(1)->_messageNum += 3;
	}

	Ani::queueMessageQueue(arm, queue);

	AniObject *monkeyCopy = enterCopy(scene, monkey, 1);

	monkeyCopy->_shadowsOn = 0;
	queue = copyQueue(scene, 1825, 1);

	if (queue) {
		queue->getCommandByIndex(0)->_x += 90;
		queue->getCommandByIndex(0)->_y += 17;
		queue->getCommandByIndex(1)->_messageNum = 32;
		Ani::setQueueObject(queue, 136, 1);
	}

	Ani::queueMessageQueue(monkeyCopy, queue);

	AniObject *armCopy = enterCopy(scene, arm, 1);

	armCopy->_shadowsOn = 0;
	queue = copyQueue(scene, 1825, 1);

	if (queue) {
		queue->getCommandByIndex(0)->_x += 93;
		queue->getCommandByIndex(0)->_y += 79;
		queue->getCommandByIndex(0)->_z = 110;
		queue->getCommandByIndex(1)->_messageNum = 32;
		Ani::setQueueObject(queue, 388, 1);
	}

	Ani::queueMessageQueue(armCopy, queue);

	queue = copyQueue(scene, 1743, 0);
	game._startQueue = queue;

	if (queue)
		(new MessageQueue(queue, 0, 0))->next();

	for (int i = 0; i < 5; i++)
		scene->update(0);

	AniObject *ripple = scene->aniById(1747, 0);

	ripple->_shadowsOn = 0;

	for (int i = 1; i < 3; i++)
		enterCopy(scene, ripple, i)->_shadowsOn = 0;

	s_villageScroll[0] = scene->pictureById(567, 0);
	s_villageScroll[1] = scene->pictureById(569, 0);
	scene->aniById(1749, 0)->_shadowsOn = 0;
	scene->pictureById(1824, 0)->setPos(-250, 360);
	game._parrot.setRightLimit(1800);
	game._parrot.setHoverOffset(60);

	if (game._sound.list(scene->_sceneId)) {
		game._sound._music = sceneSound(game, game.sceneById(kRobberScene), 1497);
		game._sound._music = sceneSound(game, game.sceneById(1673), 1712);
		game._sound._music = sceneSound(game, game.sceneById(kGlobalScene), 1507);
	}

	s_timerRipple = game.addTimedCommand(new Message(1747, 2102, 0, 0, 0, 1, 0, 0, 0), 10, 1008, false, 0);
	s_timerRipple->startAt(-1);
	s_timerBird = game.addTimedCommand(new Message(1749, 2102, 0, 0, 0, 1, 0, 0, 0), 150, 1008, false, 0);
	s_timerBird->startAt(-1);
	s_timerCritter = game.addTimedCommand(new Message(1776, 2102, 0, 0, 0, 1, 0, 0, 0), 6, 1008, false, 0);
	s_timerCritter->startAt(-1);
	game._ambientCount = 21;
	game._ambientList = kVillageAmbient;
	game._scrollLimits.init(scene, false, false);
	s_inputEnabled = 0;
}

// the queue goes on the list of the queues that run
void addToRunning(MessageQueue *queue) {
	if (queue)
		g_ngi->_globalMessageQueueList->addMessageQueue(queue);
}

// the command goes to the end of the queue; crash guard: the queue may be missing
void appendCommand(MessageQueue *queue, int parentId, int kind, int number, bool wait) {
	if (!queue)
		return;

	Command *command = new Command(parentId, kind, number, 0, 0, 0, 1, 0, 0, 0);

	if (!wait)
		command->_wait = 0;

	queue->addCommandToEnd(command);
}

// the message 2102 of Tush: he is called, comes and goes by the table of the visits
void handleTushStep(Game &game, Message *message, AniObject *tush) {
	Scene *scene = game._scene;
	const int z = message->_z;

	if (z == 17) {
		if (game._sound.list(scene->_sceneId)) {
			if (game._sound._music)
				game._sound._music->release();

			Sound *music = sceneSound(game, game.sceneById(kRobberScene), 1497);

			game._sound._music = music;

			if (game._sound._musicVolume > game._sound._minVolume)
				music->play(1);

			music->buffer()->setVolume(game._sound._musicVolume);
		}
	} else if (z) {
		s_tushCalled = 1;
	}

	bool move = false;
	int low = 0;
	int high = 0;

	if (s_tushMode) {
		if (s_tushMode == 1) {
			if (randomNumber() % kTushVisitOdds[game._difficulty]) {
				if (!s_tushHidden && randomNumber() % kTushHideOdds[game._difficulty]) {
					s_tushHidden = 1;
					move = false;
				} else {
					if (!(randomNumber() % 8))
						s_wanderSide = s_wanderSide == 0;

					low = kTushSideLeft[s_wanderSide] - 100;
					high = kTushSideRight[s_wanderSide] + 100;
					move = true;
					s_tushHidden = 0;
				}
			} else {
				if (tush->pivotX() <= 900) {
					high = -100;
					low = -100;
				} else {
					high = 1850;
					low = 1850;
				}

				move = true;
				s_tushHidden = 1;
			}
		}
	} else {
		low = nearestTableValue(game._hero->pivotX(), 0);
		high = nearestTableValue(game._hero->pivotX(), 1);
		move = (game._hero->_flags & 1) != 0 || z;
	}

	MessageQueue *queue = nullptr;

	if (move) {
		int target;

		if (facesRight(game._hero))
			target = tush->pivotX() >= high ? low : high;
		else
			target = tush->pivotX() <= low ? high : low;

		queue = moveTushTo(game, s_tushMode == 0, target, 0);

		if (queue) {
			if (low == -100 && high == -100)
				appendCommand(queue, 0, 18, 1805, true);
			else if (low == 1850 && high == 1850)
				appendCommand(queue, 0, 18, 1806, true);
			else
				appendCommand(queue, 1163, 17, 2102, false);

			addToRunning(queue);
		}
	}

	if (!queue) {
		if (s_tushMode) {
			if (s_tushMode == 1)
				queue = copyQueue(scene, randomNumber() % 2 + 1771, 0);
		} else {
			queue = copyQueue(scene, randomNumber() % 3 + 1757, 0);
		}
	}

	Ani::queueMessageQueue(tush, queue);
}

// the messages 2102 of the village
void handleVillageTimer(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parentId, message->_param);

	if (parentId > 1228) {
		switch (parentId) {
		case 1747:
			if (randomNumber() % 3) {
				MessageQueue *queue = copyQueue(scene, 1748, 1);

				if (queue) {
					queue->getCommandByIndex(0)->_x += randomNumber() % 50;
					Ani::setQueueObject(queue, 1747, s_ripple);
					s_ripple = (s_ripple + 1) % 3;
					queue->next();
				}
			}
			break;

		case 1749: {
			MessageQueue *queue = nullptr;

			if (randomNumber() % 2) {
				if (game._hero->pivotX() > 130 && facesRight(game._hero))
					queue = copyQueue(scene, 1751, 0);
			} else if ((facesRight(game._hero) && game._hero->pivotX() > 287) || (!facesRight(game._hero) && game._hero->pivotX() < 227)) {
				queue = copyQueue(scene, 1750, 0);
			}

			if (queue)
				queue->next();
			break;
		}

		case 1775:
			for (int id = 1775; id <= 1777; id++) {
				MessageQueue *queue = copyQueue(scene, 1791, 1);

				if (queue) {
					Ani::setQueueObject(queue, id, 0);
					queue->next();
				}
			}
			break;

		case 1776: {
			AniObject *critter = nullptr;
			int queueId = 0;

			if (s_critterState) {
				if (s_critterState == 2) {
					critter = scene->aniById(2 * (randomNumber() % 2) + 1775, 0);
					queueId = 1799;
				} else if (s_critterState == 3) {
					critter = scene->aniById(randomNumber() % 3 + 1775, 0);

					// crash guard: the object is read before the test
					if (critter && static_cast<uint16>(critter->_id) == 1776)
						queueId = 1792;
					else
						queueId = 1800 - (randomNumber() % s_critterOdds != 0);
				}
			} else {
				critter = scene->aniById(randomNumber() % 3 + 1775, 0);
				queueId = (randomNumber() % 5 != 0) + 1791;

				if (critter && static_cast<uint16>(critter->_id) == 1776 && queueId == 1792)
					queueId = 0;
			}

			if (queueId && critter && !(critter->_flags & 1)) {
				MessageQueue *queue = copyQueue(scene, queueId, 1);

				if (queue) {
					Ani::setQueueObject(queue, static_cast<uint16>(critter->_id), 0);

					if (queueId == 1792 || queueId == 1799) {
						const int count = randomNumber() % 2;

						for (int i = 0; i < count; i++)
							queue->removeCommand(1, true);
					}
				}

				Ani::queueMessageQueue(critter, queue);
			}
			break;
		}

		default:
			break;
		}
	} else if (parentId == 1228) {
		game._flock.startQueue(message);
	} else {
		switch (parentId) {
		case 1163:
			// crash guard: the animation of Tush may be missing
			if (ani)
				handleTushStep(game, message, ani);
			break;

		case 1165:
		case 1167:
		case 1169:
		case 1171:
			game._flock.startQueue(message);
			break;

		default:
			break;
		}
	}
}

// the messages 2103 of the village: the click on an object
void handleVillageClick(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *hero = game._hero;

	if (parentId > 1163) {
		if (parentId > 1228) {
			switch (parentId) {
			case 1734:
			case 1735:
			case 1736:
			case 1737:
				if (s_inputEnabled) {
					game._statusBar->setMarker(500, 0);
					s_holdingItem = 1;

					MessageQueue *queue = copyQueue(scene, 1752, 0);
					PictureObject *picture = scene->pictureById(parentId, 0);
					const int x = picture->getFullSize().x / 2 + static_cast<int>(picture->_x);

					if (queue) {
						queue->getCommandByIndex(0)->_x = x;
						queue->next();
					}

					picture->setPos(-1000, 0);

					AniObject *tush = scene->aniById(1163, 0);

					if (static_cast<int>(tush->_z) == 170) {
						queue = moveTushTo(game, false, 1300, 0);

						if (queue) {
							addToRunning(queue);
							appendCommand(queue, 0, 18, 1781, true);
						} else {
							queue = copyQueue(scene, 1781, 0);
						}

						s_tushCalled = 1;
						s_tushSeen = 1;
						Ani::queueMessageQueue(tush, queue);
					}
				}
				break;

			case 1745: {
				AniObject *ani = scene->aniById(1745, 0);

				if (!(ani->_flags & 1)) {
					Ani::startAnim(ani, 142, 0);

					if (game._sound.list(scene->_sceneId)) {
						if (sceneSound(game, game.sceneById(kGlobalScene), 1507) == game._sound._music)
							s_musicState = 2;
					}
				}
				break;
			}

			case 1753: {
				AniObject *ani = scene->aniById(1753, 0);

				if (s_heroMode) {
					if (s_heroMode == 1 && s_inputEnabled) {
						s_scrollEnabled = 0;

						MessageQueue *queue = moveHeroTo(game, 0, s_planeX, s_planeY, -1, -1);

						if (queue) {
							appendCommand(queue, 0, 18, 1754, true);
							addToRunning(queue);
							s_critterState = 1;
						} else {
							queue = copyQueue(scene, 1754, 0);
							Ani::queueMessageQueue(scene->aniById(1775, 0), nullptr);
							Ani::queueMessageQueue(scene->aniById(1777, 0), nullptr);
						}

						Ani::queueMessageQueue(hero, queue);
						game._parrot.setFallStep(28);
						game._parrot.setPerch(1000, 50);
						game._parrot.setMode(2);
						s_inputEnabled = 0;
						game.showCursor(false);

						Message *speech = new Message(0, 2525, 0, 0, 0, 1, 0, 0, 0);

						Game::globalHandler(game, speech);
						delete speech;
						Ani::queueMessageQueue(scene->aniById(560, 0), nullptr);
					}
				} else if (!(ani->_flags & 1)) {
					Ani::startAnim(ani, 291, 0);
				}
				break;
			}

			case 1775:
			case 1776:
			case 1777:
				if (s_leaveStep && s_inputEnabled) {
					const int x = hero->pivotX() <= 975 ? 850 : 1100;
					MessageQueue *queue = moveHeroTo(game, 0, x, 0, -1, -1);

					if (queue) {
						if (!s_tushMode && !s_heroMode)
							appendCommand(queue, 1776, 17, 2000, false);

						addToRunning(queue);
						Ani::queueMessageQueue(hero, queue);
					} else if (!s_tushMode && !s_heroMode) {
						game.post(new Message(1776, 2000, 0, 0, 0, 1, 0, 0, 0), true);
					}
				}
				break;

			default:
				break;
			}
		} else if (parentId == 1228) {
			game._flock.goStatics(message);
		} else {
			switch (parentId) {
			case 1165:
			case 1167:
			case 1169:
			case 1171:
				game._flock.goStatics(message);
				break;

			default:
				break;
			}
		}
	} else if (parentId == 1163) {
		if (s_tushMode == 1 && !s_heroMode && s_inputEnabled) {
			AniObject *tush = scene->aniById(parentId, 0);

			Ani::queueMessageQueue(hero, nullptr);

			if (tush->pivotX() <= hero->pivotX())
				Ani::setStatic(hero, 16461);
			else
				Ani::setStatic(hero, 77);

			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0), true);
		}
	} else if (parentId == 586 && s_tushMode == 1) {
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0), true);
	}
}

// the messages 2000 of the village
void handleVillageTick(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	AniObject *hero = game._hero;

	if (parentId > 1163) {
		if (parentId == 1747) {
			game.post(new Message(0, randomNumber() % 7 + 1868, 0, 0, 0, 1, 0, 0, 0), true);
		} else if (parentId == 1776) {
			AniObject *flyer = scene->aniById(1777, 0);
			MessageQueue *queue = nullptr;

			if (s_leaveStep) {
				if (s_leaveStep == 1) {
					Ani::queueMessageQueue(flyer, nullptr);
					queue = copyQueue(scene, 1796, 0);
					setLeaveMovements(game, queue);
				} else if (s_leaveStep == 2) {
					Ani::queueMessageQueue(flyer, nullptr);
					queue = copyQueue(scene, 1847, 0);
				} else {
					Ani::queueMessageQueue(flyer, nullptr);
					queue = copyQueue(scene, 1796, 0);
					setLeaveMovements(game, queue);

					if (queue) {
						queue->getCommandByIndex(6)->_z = 2534;
						queue->getCommandByIndex(12)->_z = 2535;
					}
				}
			} else {
				Ani::queueMessageQueue(flyer, nullptr);
				queue = copyQueue(scene, 1793, 0);
			}

			Ani::queueMessageQueue(scene->aniById(1775, 0), queue);
			s_leaveStep++;
		}
	} else if (parentId == 1163) {
		AniObject *tush = scene->aniById(1163, 0);
		AniObject *target = scene->aniById(1733, 0);
		const Common::Rect &view = g_ngi->_sceneRect;
		MessageQueue *queue;

		if (tush->pivotX() >= view.left - 20 && tush->pivotX() <= view.right + 20) {
			queue = moveTushTo(game, true, target->pivotX(), target->pivotY());
		} else {
			tush->setPos(view.left - 50, tush->pivotY());
			queue = moveTushTo(game, true, target->pivotX(), target->pivotY());
		}

		if (!queue)
			queue = new MessageQueue(7777);

		addToRunning(queue);
		appendCommand(queue, 1163, 1, 1730, true);
		appendCommand(queue, 1163, 1, 1720, true);

		for (int i = 0; i < 7; i++)
			appendCommand(queue, 1163, 1, 1724, true);

		Command *walk = new Command(1163, 5, 1723, 1800, 350, 80, 1, 0, 0, 0);

		queue->addCommandToEnd(walk);

		Command *end = new Command(1163, 17, 2102, 0, 0, 17, 1, 0, 0, 0);

		end->_wait = 0;
		queue->addCommandToEnd(end);
		Ani::queueMessageQueue(tush, queue);

		if (!s_critterState)
			s_critterState = 3;
	} else if (!parentId && s_inputEnabled && s_tushMode == 1 && !s_heroMode) {
		MessageQueue *queue = nullptr;

		Ani::queueMessageQueue(hero, nullptr);

		if (facesRight(game._hero)) {
			if (hero->pivotX() < 1520) {
				queue = copyQueue(game.sceneById(441), 493, 0);
				Ani::setStatic(hero, 77);
				setMessageNum(queue, 2, 799);
				appendCommand(queue, 0, 1, 1774, true);
			}
		} else if (hero->pivotX() > 100) {
			queue = copyQueue(game.sceneById(441), 494, 0);
			Ani::setStatic(hero, 16461);
			setMessageNum(queue, 2, 693);
			appendCommand(queue, 0, 1, 1783, true);
		}

		if (queue) {
			Ani::setQueueObject(queue, 586, 0);
			Ani::queueMessageQueue(hero, queue);
			s_inputEnabled = 0;
		}
	}
}

// the messages 1011 of the village
void handleVillageMovementStart(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	const int z = message->_z;

	if (parentId > 1163) {
		if (parentId == 1775) {
			if (z == 1779)
				stopSceneSound(game, scene, 2707);
		} else if (parentId == 1776) {
			if (z == 1779)
				stopSceneSound(game, scene, 2733);
		} else if (parentId == 1777 && z == 1779) {
			stopSceneSound(game, scene, 2706);
		}
	} else if (parentId == 1163) {
		if (z == 1730) {
			Ani::hide(scene->aniById(1733, 0));
			game._parrot.release();
			Ani::queueMessageQueue(scene->aniById(560, 0), copyQueue(scene, 1850, 0));
		}
	} else if (parentId == 586) {
		if (z == 480 || z == 488)
			s_inputEnabled = 1;
		else if (z == 1741)
			game._statusBar->setMarker(770, 0);
	}
}

// the message 1012 of the hero in the village
void handleHeroMovementEnd(Game &game, Message *message) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const int z = message->_z;

	if (z <= 497) {
		if (z != 497) {
			if ((z == 316 || z == 318) && s_tushCalled && !s_tushMode && !s_holdingItem)
				game.post(new Message(1163, 2102, 0, 0, 2, 1, 0, 0, 0), true);

			return;
		}
	} else if (z > 693) {
		if (z != 799) {
			if (z == 1774 || z == 1783) {
				if (s_scrollEnabled) {
					s_inputEnabled = 1;
					Ani::queueMessageQueue(scene->aniById(1777, 0), nullptr);
					Ani::queueMessageQueue(scene->aniById(1775, 0), nullptr);

					MessageQueue *queue = copyQueue(scene, 1801, 0);

					if (queue)
						queue->next();
				} else {
					AniObject *parrot = scene->aniById(560, 0);

					if (g_ngi->_sceneRect.right == 800 && ABS(parrot->pivotX() - 1000) < 50)
						Ani::queueMessageQueue(hero, copyQueue(scene, 1754, 0));
					else
						Ani::queueMessageQueue(hero, copyQueue(scene, 1851, 0));
				}
			}

			return;
		}

		s_musicState = 1;
		s_critterOdds = 1;
		game._parrot.setFollowDistance(30);
		game._statusBar->setMarker(700, 0);
		return;
	} else if (z != 693) {
		if (z != 499)
			return;
	} else {
		s_musicState = 1;
		s_critterOdds = 1;
		game._parrot.setFollowDistance(30);
		game._statusBar->setMarker(700, 0);
		return;
	}

	const bool facing = facesRight(game._hero);

	if (!findNearbyTush(game, facing)) {
		MessageQueue *queue;

		if (facesRight(game._hero))
			queue = copyQueue(game.sceneById(441), 495, 0);
		else
			queue = copyQueue(game.sceneById(441), 496, 0);

		if (queue)
			Ani::setQueueObject(queue, 586, 0);

		Ani::queueMessageQueue(hero, queue);
	}
}

// the messages 1012 of the village
void handleVillageMovementEnd(Game &game, Message *message) {
	if (game._flock.rebounce(message))
		return;

	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);
	const int z = message->_z;

	if (parentId > 586) {
		if (parentId > 1733) {
			if (parentId == 1775) {
				if (z == 1778)
					playSoundOf(game, scene, 2707);
			} else if (parentId == 1776) {
				if (z == 1778)
					playSoundOf(game, scene, 2733);
			} else if (parentId == 1777 && z == 1778) {
				playSoundOf(game, scene, 2706);
			}
		} else if (parentId == 1733) {
			if (z == 116) {
				AniObject *tush = scene->aniById(1163, 0);

				if (static_cast<int>(tush->_z) == 170) {
					MessageQueue *queue = moveTushTo(game, true, 1300, 0);

					appendCommand(queue, 0, 18, 1781, true);
					appendCommand(queue, 1163, 17, 2000, false);
					addToRunning(queue);
					Ani::queueMessageQueue(tush, queue);
				} else {
					game.post(new Message(1163, 2000, 0, 0, 0, 1, 0, 0, 0), true);
				}

				game._parrot.setSpeechList(1, kParrotSpeechTush, kParrotGateTush);
			}
		} else if (parentId == 1163 && z == 1730) {
			s_tushMode = 1;
		}

		return;
	}

	if (parentId != 586) {
		if (parentId == 560)
			game._parrot.onMovementEnd(message);

		return;
	}

	handleHeroMovementEnd(game, message);
}

// the messages 2004 of the village
void handleVillageStep(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parentId = static_cast<uint16>(message->_parentId);

	if (parentId > 560) {
		if (parentId == 586) {
			s_musicState = 3;
		} else if (parentId == 1163 && !s_tushSeen) {
			MessageQueue *queue = copyQueue(scene, 1756, 0);

			if (queue)
				queue->next();

			s_tushSeen = 1;
		}
	} else if (parentId == 560) {
		AniObject *parrot;

		switch (message->_z) {
		case 0:
			parrot = scene->aniById(560, 0);
			game._parrot.place(static_cast<int>(parrot->_z), parrot->pivotX(), parrot->pivotY());
			break;

		case 1:
			game._parrot.attach();
			game._parrot.activate();

			if (s_tushMode)
				game._parrot.setSpeechList(6, kParrotSpeech6, kParrotGate6);
			else
				game._parrot.setSpeechList(1, kParrotSpeech1, kParrotGate1);
			break;

		case 3:
		case 5:
			game._parrot.attach();
			game.post(new Message(560, 1012, 0, 0, 1048, 1, 0, 0, 0), true);

			if (s_leaveStep < 3)
				game._parrot.setSpeechList(5, kParrotSpeech5, kParrotGate5);
			break;

		case 4:
			game._parrot.release();
			Ani::setStepMove(scene->aniById(560, 0), 0, 0, 2, 0);
			break;

		case 6:
			game._parrot.release();
			break;

		default:
			break;
		}
	} else if (parentId == 151) {
		game.sceneEnd();
	}
}

// the messages 2100 of the village
void handleVillageState(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) == 1776) {
		switch (message->_z) {
		case 0:
			s_critterState = 1;
			break;

		case 1:
			s_critterState = s_tushMode ? 3 : 0;
			break;

		case 2:
			s_critterState = 2;
			break;

		case 3:
			s_critterState = 3;
			break;

		default:
			break;
		}
	} else {
		s_inputEnabled = message->_z;

		if (s_inputEnabled) {
			game.showCursor(true);

			if (game._menu)
				game.showCursor(true);
		} else {
			game.showCursor(false);
		}

		game._parrot.setSpeechEnabled(s_inputEnabled);
	}
}

// the message 1001 of the village: a click
void handleVillageMouse(Game &game, Message *message) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (s_villageDebugClick)
		warning("Click x %d y %d", x, y);

	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	if (!s_inputEnabled)
		return;

	if (id > 567) {
		if (id > 1719) {
			if (id != 1733 && id != 1755)
				return;
		} else if (id < 1716 && id != 569) {
			return;
		}
	} else if (id < 566 && id) {
		return;
	}

	MessageQueue *queue = moveHeroTo(game, 0, x, y, -1, -1);

	if (queue) {
		addToRunning(queue);
		Ani::queueMessageQueue(game._hero, queue);
	}
}

// the message 1008 of the village: every tick
void handleVillageTickMessage(Game &game) {
	AniObject *hero = game._hero;

	getCursor(game);
	updateMusic(game);

	if (!s_leaveStep && hero->pivotX() > 750 && (hero->_flags & 4)) {
		dropIdleQueue(Ani::moveToStaticOrIdle(hero, 77));
		game.post(new Message(1776, 2000, 0, 0, 0, 1, 0, 0, 0), true);
	}

	game._statusBar->tick(0);
	updateScroll(game);
	game.playRandomAmbientMessage();
}

// Scene0568_handleMessage (41F920)
void handlerVillage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;

	switch (message->_cmd) {
	case 130:
		game._statusBar->refresh(6, false);
		break;

	case 284: {
		AniObject *tush = scene->aniById(1163, 0);

		Ani::queueMessageQueue(tush, nullptr);
		Ani::setStaticsAt(tush, tush->pivotX(), tush->pivotY(), 76, 0);
		s_heroMode = 1;
		s_tushMode = 0;

		MessageQueue *queue = moveTushTo(game, false, 2000, 0);

		addToRunning(queue);
		Ani::queueMessageQueue(tush, queue);
		game._parrot.setSpeechList(1, kParrotSpeech1, kParrotGate1);
		break;
	}

	case 285: {
		AniObject *robber = scene->aniById(570, 0);

		Ani::queueMessageQueue(robber, nullptr);
		Ani::setStaticsAt(robber, 1260, 293, 1063, 0);
		break;
	}

	case 1001:
		handleVillageMouse(game, message);
		break;

	case 1008:
		handleVillageTickMessage(game);
		break;

	case 1011:
		handleVillageMovementStart(game, message);
		break;

	case 1012:
		handleVillageMovementEnd(game, message);
		break;

	case 2000:
		handleVillageTick(game, message);
		break;

	case 2001:
		updateScroll(game);
		game.playRandomAmbientMessage();
		break;

	case 2004:
		handleVillageStep(game, message);
		break;

	case 2100:
		handleVillageState(game, message);
		break;

	case 2102:
		handleVillageTimer(game, message);
		break;

	case 2103:
		handleVillageClick(game, message);
		break;

	default:
		break;
	}
}

} // End of anonymous namespace

namespace Scene568 {

Snapshot snapshot() {
	Snapshot result;

	result._tushMode = s_tushMode;
	result._heroMode = s_heroMode;
	result._critterState = s_critterState;
	result._leaveStep = s_leaveStep;
	result._inputEnabled = s_inputEnabled;
	result._robberActive = s_robberActive;

	for (int i = 0; i < 12; i++)
		result._slots[i] = s_slotCount[i];

	return result;
}

int placeNextTo(int x, int upward) {
	return nearestTableValue(x, upward);
}

} // End of namespace Scene568

void registerScene0568(Game &game) {
	game.registerStage(11, initStage11);
	game.registerStage(14, initStage14);
	game.registerStage(20, initVillage);
	game.registerStage(22, initStage22);
	game.registerStage(23, initStage23);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
