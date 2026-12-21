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
#include "ngi/anihandler.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S19_2377 = 2377,
	ANI_S19_2394 = 2394,
	ST_S19_2379 = 2379,
	ST_S19_2397 = 2397,
	ST_S19_2399 = 2399,
	MV_S19_2383 = 2383,
	MV_S19_2385 = 2385,
	MV_S19_2386 = 2386,
	MV_S19_2388 = 2388,
	MV_S19_2398 = 2398,
	QU_S19_2377 = 2377,
	QU_S19_2402 = 2402,
	QU_S19_2403 = 2403,
	QU_S19_2406 = 2406,
	QU_S19_2411 = 2411,
	QU_S19_2412 = 2412,
	QU_S19_3447 = 3447,
	QU_S19_3448 = 3448,
	QU_S19_3449 = 3449,
	MSG_S19_2404 = 2404,
	MSG_S19_2405 = 2405,
	MSG_S19_2410 = 2410,
	MSG_S19_3316 = 3316,
	MSG_S19_3385 = 3385,
	MSG_S19_3417 = 3417,
	SND_S19_3166 = 3166,
	SND_S19_3167 = 3167,
	SND_S19_3168 = 3168,
	SND_S19_3407 = 3407,
};

} // End of anonymous namespace


// the messages that the queues of the jump post themselves
enum {
	MSG_S19_MINUS3 = -3,
	MSG_S19_MINUS2 = -2,
	MSG_S19_MINUS1 = -1
};

static int g_nSandX;                    // 483E60
static int g_nNoSandLandingShift;       // 483E64
static int g_nFirstJumpX;               // 483E68
static int g_n7meterX;                  // 483E6C
static int g_nStartX;                   // 483E70
static int g_nStartY;                   // 483E74
static int g_nCanPushTime;              // 483E78
static int g_nRightScreenPos;           // 483E7C
static int g_nMinJumpHeight;            // 483E80
static int g_nFlyTime1;                 // 483E84
static int g_nKolRunScrollWait;         // 483E88
static int g_nKarboJumpX;               // 483E8C
static int g_nKolBestJumpTime;          // 483E90
static int g_nKolBestJumpDelta;         // 483E94
static double g_fKolJumpQualityDecay;   // 483E98
static double g_fKolMaxJumpScrewup;     // 483EA0
static int g_nScrollSpeedReturn;        // 483EA8
static int g_nScrollSpeedRun;           // 483EAC
static int g_nScrollSpeedKarboRun;      // 483EB0
static int g_nKarboJumpLen;             // 483EB8
static int g_hopLength1;                // 483EC0
static int g_hopLength2;                // 483EC4
static int g_nSandL;                    // 483EC8
static double g_fJumpHeightKoef;        // 483ED8
static int g_nKolMinLen;                // 483EE0
static int g_nKarbScore;                // 483EE4

static int g_flightDuration;            // 483EB4
static int g_jumpCount;                 // 483ECC
static int g_flightTicks;               // 483ED0
static int g_rating;                    // 483EE8
static int g_cursorId;                  // 483EEC
static int g_lastX;                     // 483EF0
static int g_flying;                    // 483EF4
static int g_inputEnabled;              // 483EF8
static int g_running;                   // 483EFC
static double g_posX;                   // 483F00
static double g_posY;                   // 483F08
static double g_speedX;                 // 483F10
static double g_speedY;                 // 483F18
static double g_gravity;                // 483F20
static double g_quality;                // 483F28
static double g_lastSpeed;              // 483F30
static AniObject *g_ani2377;            // 483F38
static AniObject *g_ani2394;            // 483F3C

// scene19_flightFrameCallback (4242B0): the frame of the jump from the time that is left
static void scene19_flightFrameCallback(int *frame) {
	Movement *movement = g_ani2377->currMovement();

	// guard: the original reads the movement without a test
	if (!movement)
		return;

	const int frames = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

	if (g_flightTicks >= 0)
		*frame = static_cast<int>(static_cast<double>(frames * (g_flightDuration - g_flightTicks)) / g_flightDuration);
	else
		*frame = frames;
}

// scene19_karbofosJump (423C90)
static void scene19_karbofosJump() {
	const int x = g_nKarboJumpX;
	const int y = g_ani2394->pivotY();

	g_ani2394->setStatic(ST_S19_2397);
	g_ani2394->setPos(x, y);

	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	aniHandler.attachObject(ANI_S19_2394);

	mkQueue.x1 = g_nSandX - g_nKarboJumpLen;
	mkQueue.ani = g_ani2394;
	mkQueue.staticsId2 = ST_S19_2399;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 66;
	mkQueue.movementId = MV_S19_2398;

	MessageQueue *queue = aniHandler.makeRunQueue(&mkQueue);

	MessageQueue *copy = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_S19_2403), 0, 1);

	// guard: the original has no test of the queue
	if (queue)
		queue->mergeQueue(copy);

	delete copy;

	if (queue)
		queue->run(g_ani2394);
}

// scene19_startTurn (423DE0)
static void scene19_startTurn() {
	if (profile_getAmmo(g_profile, 0) < 1) {
		runQueue(QU_S19_3449, 0);
		return;
	}

	g_flying = 0;
	g_running = 0;
	g_inputEnabled = 1;
	g_cursorId = 381;

	g_ani2377->setStatic(ST_S19_2379);
	g_ani2377->setPos(g_nStartX, g_nStartY);
	g_ani2377->setFlags(4);

	g_jumpCount = 0;
	g_quality = 1.0;
	g_lastSpeed = 0.0;

	g_ngi->_currentScene->_x = 0;

	g_ngi->_sceneRect.left = g_ngi->_currentScene->_pictureObjects.front()->getFullSize().x - 800;
	g_ngi->_sceneRect.right = g_ngi->_sceneRect.left + 800;
}

// scene19_checkFoul (423ED0)
static void scene19_checkFoul() {
	const int x = g_ani2377->pivotX();
	const int y = g_ani2377->pivotY();

	if (x < g_nSandX && g_running) {
		g_running = 0;

		g_ani2377->setStatic(ST_S19_2379);
		g_ani2377->setPos(x, y);

		runQueueByIdWithAni(g_ani2377, QU_S19_2402, 0);

		g_rating = 0;
	}
}

// scene19_startJump (423F40)
static void scene19_startJump(int a1, int a2, double a3) {
	g_posX = g_ani2377->pivotX();
	g_posY = g_nStartY;

	if (a1 > a2)
		a1 = a2;

	const int low = a1;

	double quality;

	if (abs(g_flightTicks - g_nKolBestJumpTime) <= g_nKolBestJumpDelta)
		quality = 1.0;
	else
		quality = 1.0 / fabs(static_cast<double>(g_flightTicks - g_nKolBestJumpTime)) * g_fKolJumpQualityDecay;

	if (quality > 1.0)
		quality = 1.0;

	g_quality = quality * quality * quality;

	const double lowest = low;
	double speed = (static_cast<double>(a2 - a1) * g_quality + lowest) * a3;

	if (speed < lowest)
		speed = lowest;

	if (speed < static_cast<double>(g_nKolMinLen))
		speed = g_nKolMinLen;

	const double limit = g_fKolMaxJumpScrewup * g_lastSpeed;

	if (speed < limit)
		speed = limit;

	g_lastSpeed = speed;

	double height = g_fJumpHeightKoef * speed;

	if (height < static_cast<double>(g_nMinJumpHeight))
		height = g_nMinJumpHeight;

	g_flightDuration = static_cast<int>((static_cast<double>(5 * g_hopLength1) + speed) * static_cast<double>(g_nFlyTime1) / static_cast<double>(g_hopLength1) * 0.166666);
	g_flightTicks = g_flightDuration;
	g_flying = 1;
	g_jumpCount++;

	g_gravity = height * 4.0 / (static_cast<double>(g_flightDuration) * static_cast<double>(g_flightDuration));
	g_speedX = -(speed / static_cast<double>(g_flightDuration));
	g_speedY = static_cast<double>(-g_flightDuration) * g_gravity * 0.5;

	g_ngi->_scrollSpeed = static_cast<int>(-g_speedX);
}

// scene19_startRun (424120)
static void scene19_startRun() {
	g_inputEnabled = 1;
	g_running = 1;
	g_flying = 0;

	const int x = g_ani2377->pivotX();

	g_ani2377->setStatic(ST_S19_2379);
	g_ani2377->setPos(x, g_nStartY);

	runQueueByIdWithAni(g_ani2377, QU_S19_2406, 0);

	g_ngi->_scrollSpeed = g_nScrollSpeedRun;

	MessageQueue *queue = new MessageQueue(QU_S19_2377);

	Command *cmd = new Command(ANI_S19_2394, kCmdSetAniQueue, g_nKolRunScrollWait, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 2;
	queue->addCommandToEnd(cmd);

	cmd = new Command(0, kCmdScrollScene, 1, 0, 0, 0, 1, 0, 0, 0);
	cmd->_param = -1;
	cmd->_excFlags |= 2;
	queue->addCommandToEnd(cmd);

	queue->run(g_ani2394);
}

// scene19_queueJumpAnim (424320)
static void scene19_queueJumpAnim(int movement1, int movement2, int staticsId) {
	const int x = g_ani2377->pivotX();

	g_ani2377->_callback2 = nullptr;
	g_ani2377->setStatic(staticsId);
	g_ani2377->setPos(x, g_nStartY);

	MessageQueue *queue = new MessageQueue(QU_S19_2377);

	Command *cmd = new Command(ANI_S19_2377, kCmdStartMovement, movement1, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = -1;
	cmd->_excFlags |= 2;
	queue->addCommandToEnd(cmd);

	cmd = new Command(0, kCmdMessage, MSG_S19_MINUS3, 0, 0, 0, 1, 0, 0, 0);
	cmd->_param = -1;
	cmd->_excFlags |= 2;
	queue->addCommandToEnd(cmd);

	cmd = new Command(ANI_S19_2377, kCmdStartMovement, movement2, 0, 0, 0, 1, 0, 0, 0);
	cmd->_param = -1;
	cmd->_excFlags |= 2;
	queue->addCommandToEnd(cmd);

	queue->run(g_ani2377);
}

// scene19_flightStep (4244F0)
static void scene19_flightStep() {
	g_ani2377->setPos(static_cast<int>(g_posX), static_cast<int>(g_posY));

	g_posX = g_speedX + g_posX;
	g_posY = g_speedY + g_posY;
	g_speedY = g_gravity + g_speedY;

	if (g_posY > static_cast<double>(g_nStartY)) {
		g_ani2377->setPos(static_cast<int>(g_posX), g_nStartY);

		Command *cmd = new Command(0, kCmdMessage, MSG_S19_MINUS2, 0, 0, 0, 1, 0, 0, 0);

		cmd->_param = -1;
		cmd->_excFlags |= 2;
		cmd->postMessage();

		g_flying = 0;
		g_ani2377->_callback2 = nullptr;
	}
}

// scene19_canPush (424610)
static bool scene19_canPush() {
	return g_flying == 0 || (g_flightTicks < g_nCanPushTime && static_cast<double>(g_flightDuration) * 0.5 > static_cast<double>(g_flightTicks));
}

// scene19_runQueueStand (424650)
static void scene19_runQueueStand(int queueId) {
	const int x = g_ani2377->pivotX();

	g_ani2377->setStatic(ST_S19_2379);
	g_ani2377->setPos(x, g_nStartY);

	runQueueByIdWithAni(g_ani2377, queueId, 0);
}

// sceneHandler19 (4246B0)
int sceneHandler19(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_S19_MINUS3:
		g_ani2377->_callback2 = scene19_flightFrameCallback;
		break;

	case MSG_S19_MINUS2: {
		const int x = g_ani2377->pivotX();

		if (g_jumpCount <= 0)
			break;

		if (g_jumpCount <= 2) {
			if (x >= g_nSandX) {
				scene19_startRun();
				break;
			}

			g_running = 0;
			scene19_runQueueStand(QU_S19_2411);
			g_ngi->_currentScene->_x = 0;
		} else {
			if (g_jumpCount != 3)
				break;

			g_running = 0;

			int queueId = QU_S19_2412;

			if (x <= g_nSandX - g_nNoSandLandingShift)
				queueId = QU_S19_2411;

			scene19_runQueueStand(queueId);
			g_ngi->_currentScene->_x = 0;
		}

		g_rating = 10 * (g_nSandX - x) / g_nSandL;

		if (g_rating > 10)
			g_rating = 10;
		break;
	}

	case MSG_S19_MINUS1:
		g_inputEnabled = 1;
		g_cursorId = 381;
		break;

	case kMsgLButtonDown:
		if (g_inputEnabled == 0 || g_lastX < g_nSandX || g_jumpCount > 2)
			break;

		if (g_jumpCount == 0) {
			if (g_running != 0) {
				scene19_startJump(g_hopLength1, g_hopLength1, 1.0);

				g_quality = 1.0;

				scene19_queueJumpAnim(MV_S19_2383, MV_S19_2386, ST_S19_2379);

				g_ngi->playSound(SND_S19_3407, 0);
			} else {
				g_ngi->playSound(SND_S19_3166, 0);

				scene19_startRun();
			}
			break;
		}

		if (g_jumpCount != 1) {
			if (g_jumpCount == 2 && scene19_canPush()) {
				scene19_startJump(g_hopLength1, g_nSandL, g_quality);
				scene19_queueJumpAnim(MV_S19_2383, MV_S19_2386, ST_S19_2379);

				g_cursorId = 380;

				g_ngi->playSound(SND_S19_3168, 0);
			}
			break;
		}

		if (!scene19_canPush())
			break;

		scene19_startJump(g_hopLength1, g_hopLength2, g_quality);
		scene19_queueJumpAnim(MV_S19_2385, MV_S19_2388, ST_S19_2379);

		g_ngi->playSound(SND_S19_3167, 0);
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();

		g_flightTicks--;

		if (g_flying != 0) {
			scene19_flightStep();
		} else if (g_running != 0) {
			scene19_checkFoul();

			if (g_flying != 0)
				scene19_flightStep();
		}

		g_lastX = g_ani2377->pivotX();
		break;

	case MSG_S19_2404:
	case MSG_S19_2405:
		scene19_startTurn();
		break;

	case MSG_S19_2410:
		scene19_karbofosJump();
		break;

	case MSG_S19_3316:
		if (profile_getScore(g_profile, 1) <= 0) {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
			runQueue(QU_S19_3447, 0);
		} else {
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
			runQueue(QU_S19_3448, 0);
		}
		break;

	case MSG_S19_3385:
		if (profile_getAmmo(g_profile, 1) > 0) {
			int i = 0;

			do {
				profile_addScore(g_profile, 1, g_nKarbScore);
				i++;
			} while (i < profile_getAmmo(g_profile, 1));
		}
		break;

	case MSG_S19_3417:
		profile_addScore(g_profile, 0, g_rating);
		profile_useAmmo(g_profile, 0, 1);
		break;

	default:
		break;
	}

	return 0;
}

// scene19_loadSettings (424B00)
void scene19_loadSettings(Scene *sc, GameVar *var) {
	g_nStartX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nStartX"), "value");
	g_nStartY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nStartY"), "value");
	g_nSandX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nSandX"), "value");
	g_nNoSandLandingShift = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nNoSandLandingShift"), "value");
	g_n7meterX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "n7meterX"), "value");
	g_nFirstJumpX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nFirstJumpX"), "value");
	g_nFlyTime1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nFlyTime1"), "value");
	g_nCanPushTime = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nCanPushTime"), "value");
	g_nScrollSpeedReturn = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nScrollSpeedReturn"), "value");
	g_nScrollSpeedRun = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nScrollSpeedRun"), "value");
	g_nMinJumpHeight = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMinJumpHeight"), "value");
	g_nScrollSpeedKarboRun = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nScrollSpeedKarboRun"), "value");
	g_fJumpHeightKoef = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fJumpHeightKoef"), "value");
	g_nRightScreenPos = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nRightScreenPos"), "value");
	g_nKolRunScrollWait = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKolRunScrollWait"), "value");
	g_nKarboJumpX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarboJumpX"), "value");
	g_nKolMinLen = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKolMinLen"), "value");
	g_nKolBestJumpTime = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKolBestJumpTime"), "value");
	g_nKolBestJumpDelta = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKolBestJumpDelta"), "value");
	g_fKolJumpQualityDecay = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fKolJumpQualityDecay"), "value");
	g_fKolMaxJumpScrewup = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fKolMaxJumpScrewup"), "value");
	g_nKarboJumpLen = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarboJumpLen"), "value");
	g_nSandL = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nSandL"), "value");

	g_hopLength1 = static_cast<int>(static_cast<double>(2 * (g_nFirstJumpX - g_nSandX) - g_nSandL) * 0.3333333333333333);
	g_hopLength2 = g_nFirstJumpX - g_hopLength1 - g_nSandX;

	g_nKarbScore = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbScore"), "value");
}

// scene19_initScene (424F00)
void scene19_initScene(Scene *sc, int entrance) {
	g_ani2377 = sc->findAniObjectById(ANI_S19_2377, -1);
	g_ani2394 = sc->findAniObjectById(ANI_S19_2394, -1);
	g_jumpCount = 0;
	g_quality = 1.0;
	g_flightTicks = 0;
	g_lastSpeed = 0.0;
	g_flying = 0;
	g_inputEnabled = 0;
	g_running = 0;
	g_nKarbScore = 0;
	g_rating = 0;
	g_cursorId = 380;

	if (profile_getScore(g_profile, 1) > 0) {
		g_ani2394->hide();

		sc->_x = 0;

		g_ngi->_sceneRect.left = sc->_pictureObjects.front()->getFullSize().x - 800;
		g_ngi->_sceneRect.right = g_ngi->_sceneRect.left + 800;
	}

	g_ngi->_scrollSpeed = g_nScrollSpeedKarboRun;
}

// scene19_updateCursor (425000)
int scene19_updateCursor() {
	NGI::defaultUpdateCursor();

	g_ngi->_cursorId = g_cursorId;

	return g_cursorId;
}

} // End of namespace Pilot7

} // End of namespace NGI
