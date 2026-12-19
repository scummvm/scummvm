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
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/scroll.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kStageMonkeys = 3
};

// the monkeys and their arms stand here (4E7F38, 4E7F50), the goal of the boy (4E7EB8, 4E7EBC)
const Common::Point kMonkeyPoints[3] = {Common::Point(1410, 115), Common::Point(1510, 100), Common::Point(1610, 85)};
const Common::Point kArmPoints[3] = {Common::Point(1413, 177), Common::Point(1513, 162), Common::Point(1613, 147)};
const Common::Point kGoalPoint(1112, 280);

// dword_4E0EF4, dword_4E0F04: the time of an icon and the cells of the bar by the difficulty
const int kTickPeriod[4] = {0, 100, 100, 100};
const int kCells[4] = {0, 2, 2, 2};

// the speech of the parrot (4E0F18 to 4E0F68): the sounds and the gate of each
const uint16 kSpeechA[3] = {1351, 1352, 1353};
const int kGateA[3] = {1, 1, 1};
const uint16 kSpeechB[6] = {1367, 1365, 1366, 1368, 1364, 1363};
const int kGateB[6] = {1, 1, 1, 1, 1, 1};
const uint16 kSpeechC[5] = {1374, 1375, 1376, 1377, 1378};
const int kGateC[5] = {1, 1, 1, 1, 1};

// unk_4E0F80: the messages that play now and then
const uint16 kAmbient[7] = {1654, 1640, 1641, 1642, 1650, 1644, 1645};

// unk_4E0FC0, word_4E0FD0, unk_4E0FF8, word_4E1018: what the boy takes from the library hero
const uint16 kHeroStatics[7] = {317, 16701, 16461, 16495, 212, 312, 0};
const uint16 kHeroMovements[17] = {316, 320, 253, 259, 319, 318, 322, 321, 1031, 76, 254, 255, 309, 213, 315, 313, 0};
const uint16 kHeroPrev[16] = {77, 0, 77, 0, 0, 0, 0, 0, 77, 77, 0, 0, 77, 0, 77, 0};
const uint16 kHeroNext[16] = {0, 77, 0, 77, 0, 0, 0, 0, 77, 0, 0, 0, 0, 0, 0, 0};

// the variables of the scene (4E0ED8 to 4E7F94)
struct MonkeyState {
	int _inputEnabled = 0;
	int _monkeysActive = 1;
	// dword_4E0EE4: [0] is the flag that the boy is placed, the others the pauses by difficulty
	int _pause[4] = {1, 80, 40, 24};
	int _flockLeftward = 0;
	TimedCommand *_monkeyTimer = nullptr;
	TimedCommand *_throwTimer = nullptr;
	TimedCommand *_jerboaTimer = nullptr;
	TimedCommand *_flockTimer = nullptr;
	int _throwSource[3] = {0, 0, 0};
	int _throwSourceSpare = 0;
	int _flockCounter = 0;
	int _flockStepX = 0;
	int _flockStepY = 0;
	// unk_4E7F18: the pictures that move with the view
	VisibleObject *_scrolled[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
	int _scrolledCount = 0;
	int _lossCount = 0;
	int _monkeysBeaten = 0;
	int _climbOpen = 0;
	int _heroClimbing = 0;
	int _failed = 0;
	int _finalRun = 0;
	int _monkeysAngry = 0;
	int _monkeyHits = 0;
	int _armHits = 0;
	// dword_4E7ED0, dword_4E7ED4: the step that phaseOffsetByGlobals adds
	int _phaseX = 0;
	int _phaseY = 0;
};

MonkeyState g_monkeys;

// the animation of the scene or none
AniObject *aniOf(Game &game, int id, int copyId = 0) {
	return game._scene ? game._scene->aniById(id, copyId) : nullptr;
}

// the number of the pause table that the difficulty names
int &pauseOf(Game &game) {
	return g_monkeys._pause[CLIP(game._difficulty, 0, 3)];
}

// dword_4E7ED8 by the copy of a thrown object
int &throwSourceOf(int copyId) {
	// crash guard: the original writes past the three entries
	if (copyId < 0 || copyId >= 3)
		return g_monkeys._throwSourceSpare;

	return g_monkeys._throwSource[copyId];
}

// the test that the original makes in seven places: the boy looks the way of statics 77
bool faceUnmirrored(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (movement)
		return (movement->_currMovement != nullptr) == (movement->_flipFlag != 0);

	Statics *statics = ani->currStatics();

	if (statics)
		return !(statics->_id & 0x4000);

	return true;
}

// phaseOffset_byGlobals (436650)
void phaseOffsetByGlobals(int frame, Common::Point *delta, int, int) {
	delta->x += g_monkeys._phaseX;
	delta->y += g_monkeys._phaseY;
}

// phaseOffset_left25down3 (4366A0)
void phaseOffsetLeft25Down3(int frame, Common::Point *delta, int, int) {
	delta->x -= 25;
	delta->y += 3;
}

// Scene0135_throwPathStep3a (4366D0)
void throwPathStep3a(int frame, Common::Point *delta, int, int) {
	delta->x -= 50;
	delta->y += 6;
}

// phaseOffset_right10up8 (436700)
void phaseOffsetRight10Up8(int frame, Common::Point *delta, int, int) {
	delta->x += 10;
	delta->y -= 8;
}

// Scene0135_throwPathStep3b (436730)
void throwPathStep3b(int frame, Common::Point *delta, int, int) {
	delta->x += 35;
	delta->y -= 8;
}

// Scene0135_throwPathStep3c (436760)
void throwPathStep3c(int frame, Common::Point *delta, int, int) {
	delta->x += 50;
	delta->y -= 12;
}

// phaseOffset_down9 (436790)
void phaseOffsetDown9(int frame, Common::Point *delta, int, int) {
	if (frame <= 5)
		delta->y += 9;
}

// Scene0135_fallPathStep1 (4367C0)
void fallPathStep1(int frame, Common::Point *delta, int, int) {
	if (frame <= 5)
		delta->y += 9;
}

// Scene0135_fallPathStep2 (4367F0)
void fallPathStep2(int frame, Common::Point *delta, int, int) {
	if (frame <= 5)
		delta->y += 13;
}

// off_4E0F90, off_4E0FA0, off_4E0FB0
void (*const kThrowCallbacks[3])(int, Common::Point *, int, int) = {phaseOffsetByGlobals, phaseOffsetLeft25Down3, throwPathStep3a};
void (*const kArcCallbacks[3])(int, Common::Point *, int, int) = {phaseOffsetRight10Up8, throwPathStep3b, throwPathStep3c};
void (*const kFallCallbacks[3])(int, Common::Point *, int, int) = {phaseOffsetDown9, fallPathStep1, fallPathStep2};

// scene_mapMovementId (436B10): the thrown object of a message
int thrownObjectOf(int kind) {
	switch (kind) {
	case 5:
		return 152;

	case 418:
		return 386;

	case 419:
		return 387;

	default:
		return 0;
	}
}

// the movements in which a monkey is busy (the test of 1012 and 436F10)
bool monkeyBusy(AniObject *monkey) {
	Movement *movement = monkey->currMovement();

	if (movement) {
		const int id = movement->_id & 0xFFFF;

		return id == 112 || id == 122 || id == 140 || id == 141 || (id >= 389 && id <= 391)
			|| id == 404 || id == 406 || id == 407 || id == 409 || id == 439 || id == 440;
	}

	Statics *statics = monkey->currStatics();

	return statics && ((statics->_id & 0xFFFF) == 113 || (statics->_id & 0xFFFF) == 138);
}

// the monkey stands still (the test of 2102)
bool monkeyIdle(AniObject *monkey) {
	return !(monkey->_flags & 1) && monkey->currStatics() && (monkey->currStatics()->_id & 0xFFFF) == 138;
}

// sub_436B60: the object does not step back and has no callback
void clearBehaviour(AniObject *ani) {
	Ani::setFlags40(ani, false);
	ani->_callback2 = nullptr;
}

// scene_startEffectAnis (436A30): the monkeys and their arms are back at the start
void placeMonkeys(Game &game) {
	for (int i = 0; i < 3; i++) {
		AniObject *monkey = aniOf(game, 136, i);
		AniObject *arm = aniOf(game, 388, i);

		// crash guard: the original takes the animations without a test
		if (!monkey || !arm)
			continue;

		Ani::queueMessageQueue(monkey, nullptr);
		Ani::setStaticsAt(monkey, kMonkeyPoints[i].x, kMonkeyPoints[i].y, 389, 0);
		monkey->_z = 100;
		Ani::update(monkey);

		Ani::queueMessageQueue(arm, nullptr);
		Ani::setStaticsAt(arm, kArmPoints[i].x, kArmPoints[i].y, 137, 0);
		arm->_z = 150;
		Ani::update(arm);
	}
}

// Scene0135_restartMonkeyQueue (436B90)
void restartMonkeyQueue(Game &game, int index, int queueId) {
	AniObject *monkey = aniOf(game, 136, index);

	if (!monkey)
		return;

	bool busy = monkeyBusy(monkey);
	Movement *movement = monkey->currMovement();

	if (busy && movement) {
		const int id = movement->_id & 0xFFFF;

		if (id == 140 || (id >= 389 && id <= 391))
			busy = false;
	}

	if (!busy)
		return;

	Ani::queueMessageQueue(monkey, nullptr);
	clearBehaviour(monkey);
	Ani::moveToStaticWait(monkey, 138);
	queueOn(monkey, copyQueueFor(game._scene, queueId, true, 136, index));

	AniObject *arm = aniOf(game, 388, index);

	// crash guard: the original takes the animation without a test
	if (!arm)
		return;

	Ani::queueMessageQueue(arm, nullptr);
	clearBehaviour(arm);
	Ani::moveToStaticWait(arm, 138);
	queueOn(arm, copyQueueFor(game._scene, queueId, true, 388, index));
}

// sub_436E90: the queues of the throwing sequence of a monkey start again
void restartMonkeys(Game &game, int which) {
	g_monkeys._monkeysActive = 0;

	switch (which) {
	case 0:
		restartMonkeyQueue(game, 1, 433);
		break;

	case 1:
		restartMonkeyQueue(game, 2, 433);
		restartMonkeyQueue(game, 0, 434);
		break;

	case 2:
		restartMonkeyQueue(game, 1, 434);
		break;

	default:
		break;
	}

	g_monkeys._monkeysActive = 1;
}

// Scene0135_monkeysReact (436F10)
void monkeysReact(Game &game) {
	const int rolled = randomNumber() % 3 + 1;
	const int count = g_monkeys._monkeysAngry ? rolled : 1;
	int picked[3] = {0, 0, 0};
	int taken = 0;

	while (taken < count) {
		const int index = g_monkeys._monkeysAngry ? randomNumber() % 3 : 0;
		bool known = false;

		for (int i = 0; i < taken; i++) {
			if (picked[i] == index)
				known = true;
		}

		if (!known)
			picked[taken++] = index;
	}

	for (int i = 0; i < count; i++) {
		const int index = picked[i];
		AniObject *monkey = aniOf(game, 136, index);

		// crash guard: the original takes the animation without a test
		if (!monkey)
			continue;

		if (monkeyBusy(monkey)) {
			const int queueId = 438 - (randomNumber() & 1);

			queueOn(monkey, copyQueueFor(game._scene, queueId, true, 136, index));
			queueOn(aniOf(game, 388, index), copyQueueFor(game._scene, queueId, true, 388, index));
		}
	}
}

// Scene0135_monkeyTalk (437250)
void monkeyTalk(Game &game, int copyId) {
	AniObject *monkey = aniOf(game, 136, copyId);
	MessageQueue *queue = copyQueueFor(game._scene, 11, true, 136, copyId);

	// crash guard: the original takes the animation and the queue without a test
	if (!monkey || !queue)
		return;

	if (copyId > 0)
		queue->getCommandByIndex(0)->_messageNum = 0;

	queue->getCommandByIndex(7)->_messageNum = copyId + 1371;

	int times = 1;
	const int duration = game.soundDurationMs(copyId + 1371);
	Movement *movement = monkey->getMovement(313);

	if (duration >= 0 && movement && movement->calcDuration() > 0) {
		const double ratio = static_cast<double>(duration) * 0.5 / static_cast<double>(movement->calcDuration());

		times = static_cast<int>(ratio + (ratio < 0.0 ? -0.5 : 0.5));
	}

	const int repeats = times - 2;

	for (int i = 0; i < repeats; i++) {
		Command *cmd = new Command(136, 1, 313, 0, 0, 0, 1, 0, 0, 0);

		cmd->_param = copyId;
		queue->addCommand(8, cmd);
	}

	Ani::queueMessageQueue(monkey, queue);

	AniObject *arm = aniOf(game, 388, copyId);
	MessageQueue *armQueue = copyQueueFor(game._scene, 11, true, 388, copyId);

	// crash guard: the original takes the animation and the queue without a test
	if (!arm || !armQueue)
		return;

	if (copyId > 0)
		armQueue->getCommandByIndex(0)->_messageNum = 0;

	armQueue->getCommandByIndex(7)->_messageNum = 0;

	for (int i = 0; i < repeats; i++) {
		Command *cmd = new Command(388, 1, 313, 0, 0, 0, 1, 0, 0, 0);

		cmd->_param = copyId;
		armQueue->addCommand(8, cmd);
	}

	Ani::queueMessageQueue(arm, armQueue);
}

// AniObject_makeRunQueue (4752F0) for the walk of the boy
MessageQueue *makeWalkQueue(AniObject *hero, int x, int y, int movementId, int staticsId, int fromX, int fromY, bool flag) {
	uint16 cycle[2] = {static_cast<uint16>(movementId), 0};

	return Ani::makeRunQueue(hero, x, y, 1, cycle, staticsId, false, 0, fromX, fromY, flag);
}

// Scene0135_makeHeroWalkQueue (43AE00)
MessageQueue *makeHeroWalkQueue(Game &game, int x, int y, int fromX, int fromY) {
	AniObject *hero = game._hero;
	int startX = hero->pivotX();

	if (fromX != -1 || fromY != -1)
		startX = fromX;

	int target = x;
	bool flag = false;

	if (ABS(x - kGoalPoint.x) < 20) {
		if (g_monkeys._heroClimbing) {
			target = kGoalPoint.x;
			flag = true;
		} else {
			target = kGoalPoint.x + 100;
		}
	}

	const int width = backgroundWidth(game._scene);

	if (target > width - 200) {
		target = width + 300;
		game._parrot.setRightEdgeFree(1);
	}

	if (target < 50)
		target = 80;

	const int distance = ABS(target - startX);

	if (distance <= 60 && !hero->currMovement() && (!flag || distance <= 5))
		return nullptr;

	int movementId;
	int staticsId;

	if (target <= startX) {
		movementId = 321;
		staticsId = 16461;
	} else {
		movementId = 319;
		staticsId = 77;
	}

	MessageQueue *queue = makeWalkQueue(hero, target, y, movementId, staticsId, fromX, fromY, flag);

	if (target > startX && game._scene->_x < 0)
		game._scene->_x = 0;
	else if (target < startX && game._scene->_x > 0)
		game._scene->_x = 0;

	return queue;
}

// the music of the scene 429 starts; the old one is stopped, or released at the end of the run
void playRescueMusic(Game &game, bool releaseOld) {
	game.sceneById(429);

	SoundList *list = game._sound.list(429);

	if (!list)
		return;

	Sound *old = game._sound._music;

	if (old) {
		if (releaseOld)
			old->release();
		else if (old->buffer())
			old->buffer()->stop();
	}

	Sound *music = list->byId(1507);

	game._sound._music = music;

	// crash guard: the original takes the sound and its buffer without a test
	if (!music)
		return;

	if (game._sound._musicVolume > game._sound._minVolume)
		music->play(1);

	if (music->buffer())
		music->buffer()->setVolume(game._sound._musicVolume);
}

// the states that the init and the restart both clear
void clearState(Game &game) {
	g_monkeys._monkeyHits = 0;
	g_monkeys._armHits = 0;
	g_monkeys._phaseX = 0;
	g_monkeys._phaseY = 0;
	g_monkeys._monkeysActive = 1;
	g_monkeys._inputEnabled = 0;
	g_monkeys._monkeysBeaten = 0;
	g_monkeys._failed = 0;
	g_monkeys._heroClimbing = 0;
	g_monkeys._finalRun = 0;
	g_monkeys._pause[0] = 1;
	g_monkeys._monkeysAngry = 0;
	game._parrot.setRightLimit(1200);
	g_monkeys._flockLeftward = 1;
	g_monkeys._flockStepX = 0;
	g_monkeys._flockStepY = 0;
	g_monkeys._flockCounter = 0;
}

// the speech of the parrot that the scene sets in many places
void setSpeechB(Game &game, int count) {
	game._parrot.setSpeechList(count, kSpeechB, kGateB);
}

// the cursor of the climb picture is hand where the click works
bool insidePicture(PictureObject *picture, int x, int y) {
	const Common::Point size = picture->getFullSize();
	const int left = static_cast<int>(picture->_x);
	const int top = static_cast<int>(picture->_y);

	return x >= left && x <= left + size.x && y >= top && y <= top + size.y;
}

// Scene0135_handleMessage (437610)
void handleMessage(Game &game, Message *msg) {
	Game::globalHandler(game, msg);

	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	const int mouseX = view.left + msg->_x;
	const int mouseY = view.top + msg->_y;
	const int pid = msg->_parentId & 0xFFFF;

	switch (msg->_cmd) {
	case 5:
	case 418:
	case 419: {
		if (!g_monkeys._monkeysActive)
			break;

		const int objectId = thrownObjectOf(msg->_cmd);
		AniObject *thrower = aniOf(game, pid, msg->_param);
		AniObject *source = aniOf(game, objectId, 0);

		// crash guard: the original takes the animations without a test
		if (!thrower || !source)
			break;

		AniObject *thrown = new AniObject(source);

		game._scene->enterAni(thrown, true);

		// crash guard: the original reads the table without a test of the copy
		thrown->_callback1 = kThrowCallbacks[CLIP(msg->_param, 0, 2)];

		const Common::Point start(thrower->pivotX() - 61, thrower->pivotY() + 46);

		throwSourceOf(static_cast<uint16>(thrown->_copyId)) = static_cast<uint16>(thrower->_copyId);

		MessageQueue *queue = copyQueueFor(game._scene, 6, true, objectId, thrown->_copyId);

		if (queue) {
			queue->getCommandByIndex(0)->_x = start.x;
			queue->getCommandByIndex(0)->_y = start.y;
			queue->next();
		}
		break;
	}

	case 12:
		if (pid == 136) {
			if (msg->_z) {
				g_monkeys._monkeyHits++;
				game._statusBar->addCells(1);

				if (g_monkeys._monkeyHits == 3) {
					for (int i = 0; i < 3; i++) {
						queueOn(aniOf(game, 136, i), copyQueueFor(game._scene, 10, true, 136, i));
						queueOn(aniOf(game, 388, i), copyQueueFor(game._scene, 10, true, 388, i));
					}

					g_monkeys._monkeysBeaten = 1;
					game._parrot.setFollowDistance(120);
				}
			} else if (!g_monkeys._monkeysBeaten) {
				g_monkeys._monkeyHits--;
				game._statusBar->removeCells(1);
			}
		}
		break;

	case 13:
		if (!g_monkeys._failed && pid == 388 && ++g_monkeys._armHits == 3) {
			monkeyTalk(game, 0);
			g_monkeys._monkeyTimer->stop();

			MessageQueue *queue = copyQueueFor(game._scene, 547, false, 151, 0);

			queueOn(hero, queue);
			game._parrot.setMode(1);
			game._parrot.setRightLimit(3000);
			g_monkeys._finalRun = 1;
			g_monkeys._inputEnabled = 0;
		}
		break;

	case 130:
		if (msg->_z == 2) {
			g_monkeys._failed = 1;
			g_monkeys._inputEnabled = 0;
			game.showCursor(false);
			takeFromScene(game, 429, 593);

			AniObject *robber = aniOf(game, 593);

			if (robber)
				robber->_initialCounter = 1;

			game._parrot.setRightLimit(0);

			MessageQueue *queue;
			int copyId;
			int queueId;

			if (g_monkeys._lossCount) {
				queue = copyQueue(game._scene, 1214, false);
				copyId = 1;
				queueId = 1216;
			} else {
				queue = copyQueue(game._scene, 1202, false);

				static const int kFirst[4] = {1206, 1208, 1211, 1212};

				for (int i = 0; i < 4; i++)
					setTemplateQueue(game._scene, kFirst[i], 136, 1);

				setTemplateQueue(game._scene, 1207, 136, 2);
				setTemplateQueue(game._scene, 1210, 136, 2);
				copyId = 2;
				queueId = 1213;
			}

			setTemplateQueue(game._scene, queueId, 136, copyId);
			playRescueMusic(game, false);
			g_monkeys._lossCount++;
			queueOn(hero, queue);
			game._parrot.release();
			queueOn(aniOf(game, 560), copyQueue(game.sceneById(429), 1096, false));
		} else if (msg->_z == 6) {
			game.sceneEnd();
		} else if (msg->_z == 7) {
			game.showCursor(false);
			game.fadePalette(0, 256, -1, true);
			game.dropMenu();
			clearState(game);
			game._scene->reset();
			game._flock.clear();
			game._flock.spawnArea(3, -10, 0, 900, 300, 1, 0, 256);

			static const int kPictureIds[6] = {412, 1521, 413, 1533, 1534, 1535};
			static const Common::Point kPicturePlaces[6] = {
				Common::Point(100, 323), Common::Point(2020, 393), Common::Point(1210, 363),
				Common::Point(200, 0), Common::Point(1300, 0), Common::Point(2100, 0)
			};

			for (int i = 0; i < 6; i++) {
				PictureObject *picture = game._scene->pictureById(kPictureIds[i], 0);

				// crash guard: the original takes the picture without a test
				if (picture)
					picture->setPos(kPicturePlaces[i].x, kPicturePlaces[i].y);
			}

			runQueue(copyQueue(game._scene, 1088, false));
			placeMonkeys(game);
			g_monkeys._monkeyTimer->start();
			g_monkeys._throwTimer->start();

			for (int i = 0; i < 17; i++)
				game._statusBar->placeIcon(0);

			for (int i = 0; i < 3; i++)
				game._statusBar->removeCells(1);

			game._status = nullptr;
			game._parrot.release();

			AniObject *parrot = aniOf(game, 560);

			if (parrot)
				parrot->_shadowsOn = 1;

			game.post(new Message(151, 285, 0, 0, 0, 1, 0, 0, 0));
			game.drawStatusBar(true);

			SoundList *list = game._sound.list(game._scene->_sceneId);

			if (list) {
				Sound *old = game._sound._music;

				if (old && old->buffer())
					old->buffer()->stop();

				Sound *music = list->byId(1497);

				game._sound._music = music;

				// crash guard: the original takes the sound and its buffer without a test
				if (music) {
					if (music->buffer())
						music->buffer()->setVolume(SoundBuffer::kVolumeMin);

					if (game._sound._musicVolume > game._sound._minVolume)
						music->play(1);
				}
			}

			game.setScenePalette(game._scene, true, true);
			game.showCursor(true);
		}
		break;

	case 284:
		if (pid == 151) {
			PictureObject *picture = game._scene->pictureById(414, 0);

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(0, 500);

			Ani::setStepMove(hero, 0, 0, 0, 0);
		} else if (pid == 593) {
			AniObject *ani = aniOf(game, 282);

			if (ani)
				Ani::hide(ani);
		}
		break;

	case 285:
		if (pid == 593) {
			AniObject *effect = aniOf(game, 282);
			AniObject *robber = aniOf(game, 593);

			// crash guard: the original takes the animations without a test
			if (effect && robber)
				Ani::setStaticsAt(effect, robber->pivotX() + 126, robber->pivotY() + 68, 866, 0);
		} else {
			PictureObject *picture = game._scene->pictureById(414, 0);

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(1159, 353);

			g_monkeys._monkeysAngry = 0;
			g_monkeys._monkeyTimer->_limit = 5;

			if (g_monkeys._armHits < 3)
				game._parrot.setRightLimit(1200);

			game._parrot.setFollowDistance(200);
			game._parrot.setLeftEdgeFree(0);
			setSpeechB(game, 0);
		}
		break;

	case 359: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		// crash guard: the original takes the animation and its movement without a test
		if (ani && ani->currMovement()) {
			if (movementIdOf(ani) == 116)
				ani->_z = 110;
			else if (movementIdOf(ani) == 140)
				ani->_z = 150;
		}
		break;
	}

	case 361: {
		AniObject *ani = aniOf(game, pid, 0);

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::setStepMove(ani, 0, 0, msg->_x, msg->_y);
		break;
	}

	case 431:
		g_monkeys._monkeysAngry = 1;
		g_monkeys._monkeyTimer->_limit = 20;
		break;

	case 436: {
		if (!g_monkeys._inputEnabled)
			break;

		AniObject *object = aniOf(game, pid, msg->_param);

		// crash guard: the original takes the animation without a test
		if (!object)
			break;

		if (!g_monkeys._monkeysAngry && faceUnmirrored(hero) && !g_monkeys._heroClimbing
			&& ABS(hero->pivotX() - object->pivotX()) < 50) {
			Movement *movement = hero->currMovement();

			if (!(movement && movementIdOf(hero) == 363 && movement->_curFrame <= 1)) {
				if (movement && movementIdOf(hero) == 363)
					hero->setPos(hero->pivotX() - 15, hero->pivotY());

				Ani::queueMessageQueue(hero, nullptr);
				g_monkeys._pause[0] = 0;
				Ani::setStatic(hero, 77);
				g_monkeys._pause[0] = 1;

				MessageQueue *queue = copyQueue(game._scene, 426, false);

				setSpeechB(game, 0);
				queueOn(hero, queue);
				game._parrot.activate();
				game._parrot.setRightLimit(1050);
			}

			Ani::queueMessageQueue(object, nullptr);
			Ani::setStatic(object, 40);
			object->setPos(hero->pivotX(), hero->pivotY());
			queueOn(object, copyQueueFor(game._scene, 425, true, pid, msg->_param));
		}

		AniObject *parrot = aniOf(game, 560);

		if (parrot && Ani::pixelOverlap(parrot, object))
			game._parrot.activate();
		break;
	}

	case 452:
		restartMonkeys(game, msg->_param);
		break;

	case 1001: {
		// Hook_returnZero (45B630) answers no
		if (!g_monkeys._inputEnabled)
			break;

		PictureObject *climb = game._scene->pictureById(414, 0);
		const Common::Point offset = hero->getSomeXY();

		if (mouseX >= hero->pivotX() - offset.x && g_monkeys._monkeysAngry) {
			postMessage(game, 0, 2000);
			break;
		}

		if (g_monkeys._climbOpen && climb && insidePicture(climb, mouseX, mouseY)) {
			postMessage(game, 414, 2103);
			break;
		}

		const int hit = game._scene->clickHit(mouseX, mouseY);

		if (hit && hit != 412 && hit != 1521 && hit != 413)
			break;

		if (!g_monkeys._monkeysBeaten && hero->pivotX() >= kGoalPoint.x)
			break;

		if (hero->currMovement() && movementIdOf(hero) == 363)
			break;

		if (g_monkeys._heroClimbing)
			break;

		bool walk = false;

		if (mouseX < hero->pivotX() && faceUnmirrored(hero) && !g_monkeys._monkeysAngry) {
			Ani::setStatic(hero, 77);
			walk = true;
		}

		if (!walk && mouseX > hero->pivotX() && !faceUnmirrored(hero))
			Ani::setStatic(hero, 16461);

		MessageQueue *queue = makeHeroWalkQueue(game, mouseX, mouseY, -1, -1);

		if (queue) {
			g_ngi->_globalMessageQueueList->addMessageQueue(queue);
			Ani::queueMessageQueue(hero, queue);
		}
		break;
	}

	case 1006:
	case 1007:
		break;

	case 1008:
	case 2001:
		if (msg->_cmd == 1008) {
			game.clearTempList();

			if (!g_monkeys._failed)
				game.playRandomAmbientMessage();

			if (game._active) {
				const Common::Point point(game._mouse.x + view.left, game._mouse.y + view.top);
				int cursor = -1;

				if (game._scene->hitTest(point.x, point.y, nullptr) == 414) {
					if (g_monkeys._inputEnabled && g_monkeys._climbOpen)
						cursor = kCursorHand;
				} else {
					PictureObject *climb = game._scene->pictureById(414, 0);

					// crash guard: the original takes the picture without a test
					if (g_monkeys._climbOpen && g_monkeys._inputEnabled && climb && insidePicture(climb, point.x, point.y))
						cursor = kCursorHand;
					else if ((!g_monkeys._monkeysBeaten && (g_monkeys._climbOpen || g_monkeys._heroClimbing)) || !g_monkeys._inputEnabled)
						cursor = kCursorPointer;
					else
						cursor = game._scrollLimits.cursorAt(point.x);
				}

				if (cursor >= 0)
					game.setCursor(cursor);
			}

			AniObject *parrot = aniOf(game, 560);

			if (g_monkeys._finalRun && parrot) {
				const int width = backgroundWidth(game._scene);

				if (hero->pivotX() > width + 100 && parrot->pivotX() > width + 50) {
					g_monkeys._finalRun = 0;
					game.showCursor(false);
					takeFromScene(game, 429, 593);

					AniObject *robber = aniOf(game, 593);

					if (robber)
						robber->_initialCounter = 1;

					takeFromScene(game, 429, 282);

					MessageQueue *queue = copyQueue(game._scene, 559, false);

					playRescueMusic(game, true);

					game._parrot.release();
					g_monkeys._inputEnabled = 0;
					runQueue(queue);
				}
			}

			if (!g_monkeys._monkeysBeaten) {
				if (g_monkeys._failed)
					break;

				if (game._status && !g_monkeys._heroClimbing)
					game._statusBar->tick(0);
			}
		}

		if (g_monkeys._failed)
			break;

		{
			int shiftX = 0;
			Scene *scene = game._scene;

			if (faceUnmirrored(hero)) {
				if (hero->pivotX() > 948 && view.left < 948) {
					scene->_x = 948 - view.left;
					scene->_y = 0;
				} else if (hero->pivotX() > view.right - 400 && view.right < backgroundWidth(scene) - g_ngi->_scrollSpeed) {
					scene->_x = g_ngi->_scrollSpeed;
				} else if (scene->_x < 0) {
					scene->_x = 0;
				}
			} else {
				if (hero->pivotX() < view.left + 400)
					scene->_x = -8;
				else if (scene->_x > 0)
					scene->_x = 0;
			}

			if (static_cast<int>(scene->_x) >= g_ngi->_scrollSpeed)
				shiftX = g_ngi->_scrollSpeed / 2;
			else if (static_cast<int>(scene->_x) <= -g_ngi->_scrollSpeed && view.left > 0)
				shiftX = -(g_ngi->_scrollSpeed / 2);

			Common::Array<VisibleObject *> scrolled;

			for (int i = 0; i < g_monkeys._scrolledCount; i++)
				scrolled.push_back(g_monkeys._scrolled[i]);

			shiftObjects(scrolled, shiftX, 0);
		}
		break;

	case 1011:
		if (pid == 560) {
			const int z = msg->_z;

			if (z == 1037 || z == 1038) {
				postMessage(game, 0, 1381);
			} else if (z == 1042) {
				postMessage(game, 0, 1370);
				setSpeechB(game, 0);
			}
		}
		break;

	case 1012: {
		if (game._flock.rebounce(msg))
			break;

		AniObject *ani = aniOf(game, pid, msg->_param);
		const int z = msg->_z;

		if (pid == 151) {
			if (z == 362) {
				if (!g_monkeys._heroClimbing) {
					game._parrot.activate();
					setSpeechB(game, 6);
					game._parrot.setLeftEdgeFree(1);
					game._parrot.setFollowDistance(600);
				}
			} else if (z == 363) {
				if (hero->pivotX() < 1145 && !g_monkeys._heroClimbing && g_monkeys._pause[0]) {
					MessageQueue *queue;

					if (g_monkeys._climbOpen) {
						setTemplateQueue(game._scene, 1108, 136, 1);
						queue = copyQueue(game._scene, 1104, false);
					} else {
						queue = copyQueue(game._scene, 1103, false);
						g_monkeys._climbOpen = 1;
					}

					placeMonkeys(game);
					g_monkeys._heroClimbing = 1;
					Ani::queueMessageQueue(hero, nullptr);
					queueOn(hero, queue);
				}
			}
		} else if (pid == 136) {
			AniObject *arm = aniOf(game, 388, msg->_param);

			// crash guard: the original takes the animations without a test
			if (!ani || !arm)
				break;

			if (z == 112) {
				if (!g_monkeys._monkeysActive)
					break;

				if (!g_monkeys._monkeysAngry || !(randomNumber() % 2)) {
					msg->_cmd = 2000;
					handleMessage(game, msg);
					break;
				}

				Ani::startAnim(ani, 112, 0);
			} else if (z == 116) {
				msg->_parentId = 0;
				break;
			} else if (z != 122 || !g_monkeys._monkeysActive) {
				break;
			} else {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnim(ani, 112, 0);
				Ani::queueMessageQueue(arm, nullptr);
			}

			Ani::startAnim(arm, 112, 0);
		} else if (pid == 152 || pid == 386 || pid == 387) {
			// crash guard: the original takes the animation without a test
			if (!ani)
				break;

			ani->_callback1 = nullptr;

			if (z == 23) {
				bool hit = false;
				Movement *movement = hero->currMovement();
				int &source = throwSourceOf(msg->_param);

				if (movement && movementIdOf(hero) == 1) {
					switch (movement->_curFrame - 4) {
					case 0:
						source = 2;
						hit = true;
						break;

					case 1:
						source = 1;
						hit = true;
						break;

					case 2:
						source = 0;
						hit = true;
						break;

					default:
						break;
					}
				}

				if (hit) {
					MessageQueue *queue = copyQueueFor(game._scene, 7, true, pid, msg->_param);

					ani->_callback1 = kArcCallbacks[CLIP(source, 0, 2)];
					queueOn(ani, queue);
					Ani::update(ani);
					g_monkeys._throwTimer->start();
				} else {
					AniObject *monkey = aniOf(game, 136, source);
					AniObject *arm = aniOf(game, 388, source);

					if (g_monkeys._monkeysAngry) {
						// crash guard: the original takes the movement of the monkey without a test
						if (monkey && arm && monkey->currMovement()) {
							const int id = movementIdOf(monkey);

							if (id == 389 || id == 390 || id == 391) {
								queueOn(monkey, copyQueueFor(game._scene, 148, true, 136, source));
								queueOn(arm, copyQueueFor(game._scene, 148, true, 388, source));
							}
						}

						game.tickTimed(g_monkeys._throwTimer);
					} else if (hero->pivotX() < kGoalPoint.x - 20) {
						game.tickTimed(g_monkeys._throwTimer);
					}
				}
			} else if (z == 4) {
				const int index = throwSourceOf(msg->_param);

				ani->_z = 200;
				ani->_callback1 = kFallCallbacks[CLIP(index, 0, 2)];

				AniObject *monkey = aniOf(game, 136, index);
				AniObject *arm = aniOf(game, 388, index);

				// crash guard: the original takes the animations without a test
				if (monkey && arm && monkeyBusy(monkey)) {
					g_monkeys._monkeysActive = 0;
					Ani::moveToStaticWait(monkey, 138);
					Ani::moveToStaticWait(arm, 138);

					MessageQueue *armQueue = copyQueue(game._scene, 8, true);

					if (armQueue) {
						armQueue->getCommandByIndex(5)->_messageNum = pauseOf(game);
						Ani::setQueueObject(armQueue, 388, throwSourceOf(msg->_param));
						Ani::queueMessageQueue(arm, armQueue);
					}

					MessageQueue *monkeyQueue = copyQueue(game._scene, 8, true);

					if (monkeyQueue) {
						monkeyQueue->getCommandByIndex(5)->_messageNum = pauseOf(game);
						Ani::setQueueObject(monkeyQueue, 136, throwSourceOf(msg->_param));
						Ani::queueMessageQueue(monkey, monkeyQueue);
					}

					g_monkeys._monkeysActive = 1;

					AniObject *object = aniOf(game, pid, msg->_param);

					if (object) {
						object->_z = 70;
						queueOn(object, copyQueueFor(game._scene, 424, true, pid, msg->_param));
					}
				}
			}
		} else if (pid == 560) {
			game._parrot.onMovementEnd(msg);
		} else if (pid == 1536) {
			// crash guard: the original takes the animation without a test
			if (!ani)
				break;

			if (g_monkeys._flockLeftward) {
				if (ani->pivotX() < view.left - 10) {
					Ani::hide(ani);
					break;
				}
			} else if (ani->pivotX() > view.right + 10) {
				Ani::hide(ani);
				break;
			}

			Ani::queueMessageQueue(ani, nullptr);

			if (--g_monkeys._flockCounter <= 0) {
				int step;

				g_monkeys._flockCounter = randomNumber() % 5 + 5;

				if (g_monkeys._flockStepX) {
					g_monkeys._flockStepX = 0;
					g_monkeys._flockCounter = randomNumber() % 5 + 25;
					step = 0;
				} else {
					step = (g_monkeys._flockLeftward ? -20 : 0) + 10;
					g_monkeys._flockStepX = step;
				}

				Ani::setStepMove(ani, 0, 0, step, g_monkeys._flockStepY);
			}

			Ani::startAnim(ani, z, 0);
		}
		break;
	}

	case 2000:
		if (!pid) {
			Movement *movement = hero->currMovement();

			if ((hero->_flags & 1) || staticsIdOf(hero) != 2) {
				if (!(hero->_flags & 1))
					break;

				// crash guard: the original takes the movement without a test
				if (!movement || movementIdOf(hero) != 1 || movement->_curFrame <= 14)
					break;
			}

			Ani::moveToStaticWait(hero, 2);
			queueOn(hero, copyQueue(game._scene, 428, false));
		} else if (pid == 136) {
			AniObject *monkey = aniOf(game, 136, msg->_param);
			AniObject *arm = aniOf(game, 388, msg->_param);

			// crash guard: the original takes the animations without a test
			if (!monkey || !arm)
				break;

			if (g_monkeys._monkeysAngry || (hero->pivotX() > kGoalPoint.x - 50 && hero->pivotX() < kGoalPoint.x + 320)) {
				MessageQueue *queue = copyQueue(game._scene, 149, true);

				if (queue) {
					const int roll = randomNumber() % 3;

					queue->getCommandByIndex(1)->_messageNum = roll == 0 ? 389 : (roll == 1 ? 390 : 391);
					Ani::setQueueObject(queue, pid, msg->_param);
					Ani::queueMessageQueue(monkey, queue);
				}

				queueOn(arm, copyQueueFor(game._scene, 416, true, 388, msg->_param));
				game._status = game.sceneById(965);
			} else {
				dropIdleQueue(Ani::moveToStaticOrIdle(monkey, 138));
				dropIdleQueue(Ani::moveToStaticOrIdle(arm, 138));
			}
		}
		break;

	case 2004:
		if (!pid) {
			if (msg->_z == 17) {
				g_monkeys._heroClimbing = 0;
				setSpeechB(game, 6);
				game._parrot.setLeftEdgeFree(1);
				game._parrot.setFollowDistance(600);
				game._parrot.setRightLimit(800);
			}
		} else if (pid == 388) {
			if (msg->_z == 17) {
				const int copyId = msg->_param;

				if (copyId >= 0) {
					if (copyId <= 1) {
						monkeyTalk(game, copyId + 1);
					} else if (copyId == 2) {
						for (int k = 0; k < 3; k++) {
							AniObject *monkey = aniOf(game, 136, k);
							MessageQueue *queue = copyQueueFor(game._scene, 2748, true, 136, k);
							const int pause = 10 * (k + 3);

							// crash guard: the original takes the queue and the animations without a test
							if (!monkey || !queue)
								continue;

							queue->getCommandByIndex(0)->_messageNum = pause;

							if (k == 2) {
								queue->getCommandByIndex(0)->_parentId = 152;
								queue->getCommandByIndex(0)->_param = 0;
								queue->next();
							} else {
								Ani::queueMessageQueue(monkey, queue);
							}

							AniObject *arm = aniOf(game, 388, k);

							queue = copyQueueFor(game._scene, 2748, true, 388, k);

							if (!arm || !queue)
								continue;

							queue->getCommandByIndex(0)->_messageNum = pause;

							if (k == 2) {
								queue->getCommandByIndex(0)->_parentId = 386;
								queue->getCommandByIndex(0)->_param = 0;
								queue->next();
							} else {
								Ani::queueMessageQueue(arm, queue);
							}
						}
					}
				}
			} else if (msg->_z == 21 && msg->_param == 2) {
				queueOn(hero, copyQueue(game._scene, 2749, false));
			}
		} else if (pid == 560) {
			AniObject *parrot = aniOf(game, 560);

			switch (msg->_z) {
			case 0:
				// crash guard: the original takes the animation without a test
				if (parrot) {
					game._parrot.place(static_cast<int>(parrot->_z), parrot->pivotX(), parrot->pivotY());
					game._parrot.setSpeechList(3, kSpeechA, kGateA);
				}
				break;

			case 1:
				setSpeechB(game, 6);
				game._parrot.setLeftEdgeFree(1);
				game._parrot.setFollowDistance(600);
				break;

			case 3:
				game._parrot.attach();
				break;

			case 4:
				game._parrot.release();

				if (parrot)
					Ani::setStepMove(parrot, 0, 0, 2, 0);
				break;

			case 5:
				game._parrot.setMode(1);
				game._parrot.setRightLimit(3000);
				game._parrot.setSpeechList(5, kSpeechC, kGateC);
				game._scrollLimits.setRight(game._scene, true);
				game._parrot.attach();
				break;

			default:
				break;
			}
		}
		break;

	case 2021:
		if (msg->_param) {
			AniObject *ani = aniOf(game, pid, msg->_param);

			// crash guard: the original adds the animation without a test
			if (ani)
				game._tempAnis.push_back(ani);
		}
		break;

	case 2100:
		g_monkeys._inputEnabled = msg->_z;

		if (!g_monkeys._inputEnabled)
			break;

		if (g_monkeys._finalRun) {
			game._parrot.setSpeechList(5, kSpeechC, kGateC);
			game._scrollLimits.setRight(game._scene, true);
		} else if (!g_monkeys._monkeysAngry && !g_monkeys._heroClimbing) {
			game._parrot.setSpeechList(3, kSpeechA, kGateA);
		}
		break;

	case 2102:
		if (pid == 413) {
			if (!g_monkeys._failed && !g_monkeys._heroClimbing)
				monkeysReact(game);
		} else if (pid == 136) {
			if (!g_monkeys._failed && !g_monkeys._heroClimbing) {
				bool found = false;

				for (int i = 0; i < 3 && !found; i++) {
					AniObject *monkey = aniOf(game, 136, i);

					// crash guard: the original takes the animation without a test
					found = monkey && monkeyIdle(monkey);
				}

				while (found) {
					const int index = randomNumber() % 3;
					AniObject *monkey = aniOf(game, 136, index);

					if (monkey && monkeyIdle(monkey)) {
						Message *throwMessage = new Message(136, 2000, 0, 0, 0, 1, 0, 0, 0);

						throwMessage->_param = index;
						game.post(throwMessage);
						break;
					}
				}
			}
		} else if (pid == 1163) {
			if (!g_monkeys._monkeysAngry)
				break;

			MessageQueue *queue;

			if (randomNumber() % 3) {
				const int roll = randomNumber();
				int queueId = roll % 5 + 1483;

				if (roll % 5 == 4)
					queueId = 1489;

				queue = copyQueue(game._scene, queueId, false);
			} else {
				queue = copyQueue(game._scene, 1529, false);
			}

			runQueue(queue);
		}
		break;

	case 2103:
		if (pid == 151) {
			postMessage(game, 0, 2000);
		} else if (pid == 414 && g_monkeys._inputEnabled && g_monkeys._heroClimbing) {
			MessageQueue *queue = makeHeroWalkQueue(game, kGoalPoint.x, kGoalPoint.y, -1, -1);

			if (queue) {
				queue->addCommandToEnd(new Command(0, 18, 420, 0, 0, 0, 1, 0, 0, 0));
				g_ngi->_globalMessageQueueList->addMessageQueue(queue);
				Ani::queueMessageQueue(hero, queue);
			} else {
				queueOn(hero, copyQueue(game._scene, 420, false));
			}
		}
		break;

	case 3340:
		if (!g_monkeys._monkeysAngry || !g_monkeys._inputEnabled || !g_monkeys._heroClimbing)
			break;

		if (hero->currMovement() && movementIdOf(hero) == 358)
			break;

		queueOn(hero, copyQueue(game._scene, 427, false));
		break;

	default:
		break;
	}
}

// Scene0135_init (43B000)
void init(Game &game) {
	AniObject *hero = aniOf(game, 151);

	game._hero = hero;
	hero->_initialCounter = 1;
	game._handler = handleMessage;

	AniObject *monkeyTemplate = aniOf(game, 136);
	AniObject *armTemplate = aniOf(game, 388);

	monkeyTemplate->_initialCounter = 1;
	monkeyTemplate->_shadowsOn = 0;
	armTemplate->_initialCounter = 1;
	armTemplate->_shadowsOn = 0;
	aniOf(game, 152)->_shadowsOn = 0;
	aniOf(game, 386)->_shadowsOn = 0;
	aniOf(game, 387)->_shadowsOn = 0;

	for (int i = 1; i < 3; i++) {
		AniObject *monkey = aniOf(game, 136, i);

		if (!monkey) {
			monkey = new AniObject(monkeyTemplate);
			game._scene->enterAni(monkey, true);
		}

		monkey->_initialCounter = 1;

		AniObject *arm = aniOf(game, 388, i);

		if (!arm) {
			arm = new AniObject(armTemplate);
			game._scene->enterAni(arm, true);
		}

		arm->_initialCounter = 1;
	}

	placeMonkeys(game);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	clearState(game);

	static const int kHelpers[3] = {560, 1163, 1164};

	for (int i = 0; i < 3; i++) {
		AniObject *helper = game.sceneById(429)->aniById(kHelpers[i], 0);

		// crash guard: the original takes the animation without a test
		if (!helper)
			continue;

		if (!game._scene->aniById(helper->_id, 0))
			game._scene->enterAni(helper, true);

		Ani::reset(helper);
		helper->_initialCounter = 1;
		helper->_z = 0;
	}

	game._parrot.setFollowDistance(120);
	game._startQueue = copyQueue(game._scene, 147, false);

	// crash guard: the original copies the queue without a test
	if (game._startQueue)
		runQueue(new MessageQueue(game._startQueue, 0, 0));

	runQueue(copyQueue(game.sceneById(429), 1482, false));

	g_monkeys._monkeyTimer = game.addTimedCommand(new Message(136, 2102, 0, 0, 0, 1, 0, 0, 0), 5, 1008, false, 0);
	g_monkeys._monkeyTimer->startAt(-1);
	g_monkeys._jerboaTimer = game.addTimedCommand(new Message(1163, 2102, 0, 0, 0, 1, 0, 0, 0), 480, 1008, false, 0);
	g_monkeys._jerboaTimer->startAt(-1);
	g_monkeys._throwTimer = game.addTimedCommand(new Message(413, 2102, 0, 0, 0, 1, 0, 0, 0), 5, 0, false, 0);
	g_monkeys._throwTimer->startAt(-1);
	g_monkeys._flockTimer = game.addTimedCommand(new Message(1536, 2102, 0, 0, 0, 1, 0, 0, 0), 480, 1008, false, 0);
	g_monkeys._flockTimer->startAt(-1);

	g_ngi->_scrollSpeed = 4;
	g_monkeys._scrolledCount = 0;

	static const int kScrolled[6] = {412, 1521, 413, 1533, 1534, 1535};

	for (int i = 0; i < 6; i++) {
		PictureObject *picture = game._scene->pictureById(kScrolled[i], 0);

		// crash guard: the original adds the picture without a test
		if (picture)
			g_monkeys._scrolled[g_monkeys._scrolledCount++] = picture;
	}

	game._status = game.sceneById(965);
	game._statusBar->setup(1030, kCells[CLIP(game._difficulty, 0, 3)], kTickPeriod[CLIP(game._difficulty, 0, 3)], 1033, 0, 0, 3, 0, 0);
	game._status = nullptr;
	game._parrot.setTalkChance(4);
	setTemplateQueue(game._scene, 1106, 136, 1);
	setTemplateQueue(game._scene, 1109, 136, 1);
	setTemplateQueue(game._scene, 1108, 136, 2);
	setTemplateQueue(game._scene, 1110, 136, 2);
	game._parrot.setHoverOffset(55);
	game._flock.spawnArea(3, -10, 0, 900, 300, 1, 0, 256);

	SoundList *list = game._sound.list(game._scene->_sceneId);

	if (list)
		game._sound._music = list->byId(1497);

	game._ambientList = kAmbient;
	game._ambientCount = 7;
	game._scrollLimits.init(game._scene, false, false);
	// ScrollLimits_setRightLimit (42B520)
	game._scrollLimits._right = 1300;
	g_monkeys._climbOpen = 0;
}

} // End of anonymous namespace

void registerScene0135(Game &game) {
	game.registerStage(kStageMonkeys, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
