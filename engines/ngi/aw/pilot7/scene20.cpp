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
	ANI_S20_2334 = 2334,
	ANI_S20_2344 = 2344,
	ANI_S20_2349 = 2349,
	ST_S20_2341 = 2341,
	ST_S20_2346 = 2346,
	ST_S20_2354 = 2354,
	MV_S20_2338 = 2338,
	MV_S20_2340 = 2340,
	MV_S20_2353 = 2353,
	QU_S20_2358 = 2358,
	QU_S20_2359 = 2359,
	QU_S20_2360 = 2360,
	QU_S20_2362 = 2362,
	QU_S20_2367 = 2367,
	QU_S20_2371 = 2371,
	QU_S20_2372 = 2372,
	QU_S20_2374 = 2374,
	QU_S20_2376 = 2376,
	QU_S20_3450 = 3450,
	MSG_S20_2361 = 2361,
	MSG_S20_2363 = 2363,
	MSG_S20_2368 = 2368,
	MSG_S20_2369 = 2369,
	MSG_S20_2370 = 2370,
	MSG_S20_2373 = 2373,
	MSG_S20_2375 = 2375,
	MSG_S20_3316 = 3316,
	MSG_S20_3385 = 3385,
	MSG_S20_3417 = 3417,
	MSG_S20_3682 = 3682,
};

} // End of anonymous namespace


static double g_fShefResult[10];        // 483F60
static int g_nShefDestX1;               // 483F54
static int g_nShefDestX2;               // 483F58
static int g_nShefOnPlankY;             // 483FB0
static int g_nStartScrollX;             // 483FB4
static int g_nShefStartScroll;          // 483FB8
static int g_nKarbDestX;                // 483FBC
static int g_jumped;                    // 483FC0
static int g_takeoffFrame;              // 483FC4
static int g_nKarbScore;                // 483FC8
static int g_rating;                    // 483FCC
static AniObject *g_ani2334;            // 483FD0
static AniObject *g_ani2344;            // 483FD4
static AniObject *g_ani2349;            // 483FD8

// scene20_onSecondClick (425010)
static void scene20_onSecondClick() {
	if (!g_ani2344->currMovement() && g_ani2344->currStatics() && g_ani2344->currStatics()->_id == ST_S20_2346) {
		game_setState(1, 2);

		runQueueByIdWithAni(g_ani2344, QU_S20_2371, 1);
	}
}

// scene20_resetScroll (425050)
static void scene20_resetScroll() {
	g_ngi->_currentScene->_x = -g_ngi->_sceneRect.left;
	g_ngi->_scrollSpeed = 10;
}

// scene20_resetTurn (425070)
static void scene20_resetTurn() {
	g_ngi->_scrollSpeed = 20;

	g_ani2349->setFlags(g_ani2349->_flags & 0xFFFB);

	runQueue(QU_S20_2358, 0);
	runQueue(QU_S20_2359, 0);

	g_takeoffFrame = -1;

	g_ngi->_sceneRect.left = g_nStartScrollX;
	g_ngi->_sceneRect.right = g_nStartScrollX + 800;

	game_setState(2, 0);
}

// scene20_nextAttempt (4250E0)
static void scene20_nextAttempt() {
	if (profile_getAmmo(g_profile, 0) <= 0) {
		game_setState(16, 0);

		runQueue(QU_S20_3450, 0);
	} else {
		game_setState(1, 0);

		scene20_resetTurn();
	}
}

// scene20_karbofosRun (425120)
static void scene20_karbofosRun() {
	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	aniHandler.attachObject(ANI_S20_2349);

	mkQueue.x1 = g_nKarbDestX;
	mkQueue.ani = g_ani2349;
	mkQueue.staticsId2 = ST_S20_2354;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 66;
	mkQueue.movementId = MV_S20_2353;

	MessageQueue *queue = aniHandler.makeRunQueue(&mkQueue);

	MessageQueue *copy = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_S20_2362), 0, 1);

	// guard: the original has no test of the queue
	if (queue)
		queue->mergeQueue(copy);

	delete copy;

	if (queue && !queue->run(g_ani2349))
		delete queue;

	scene20_resetScroll();
}

// scene20_onShefStop (425250)
static void scene20_onShefStop() {
	if (g_jumped != 0) {
		runQueueByIdWithAni(g_ani2334, QU_S20_2376, 1);
		return;
	}

	runQueueByIdWithAni(g_ani2334, QU_S20_2372, 1);

	game_setState(1, 1);
}

// scene20_shefRun (425290)
static void scene20_shefRun() {
	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	aniHandler.attachObject(ANI_S20_2334);

	mkQueue.staticsId2 = ST_S20_2341;
	mkQueue.ani = g_ani2334;

	int destX;

	if (g_takeoffFrame >= 0)
		destX = static_cast<int>(static_cast<double>(g_nShefDestX1) - static_cast<double>(g_nShefDestX1 - g_nShefDestX2) * g_fShefResult[g_takeoffFrame]);
	else
		destX = g_nShefDestX1;

	mkQueue.x1 = destX;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 66;
	mkQueue.movementId = MV_S20_2340;

	MessageQueue *queue = aniHandler.makeRunQueue(&mkQueue);

	MessageQueue *copy = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_S20_2374), 0, 1);

	// guard: the original has no test of the queue
	if (queue)
		queue->mergeQueue(copy);

	delete copy;

	if (queue && !queue->run(g_ani2334))
		delete queue;

	// the run queue builder moves the end x of the struct to a whole number of cycles
	const double rating = static_cast<double>(g_nShefDestX1 - static_cast<int>(mkQueue.x1)) * 10.0 / static_cast<double>(g_nShefDestX1 - g_nShefDestX2);
	const double rounding = rating < 0.0 ? -0.5 : 0.5;

	g_rating = static_cast<int>(rating + rounding);

	if (g_rating > 10)
		g_rating = 10;
}

// scene20_followCamera (425450)
static void scene20_followCamera() {
	const int x = g_ani2334->pivotX();

	if (x - g_ngi->_sceneRect.left < g_nShefStartScroll) {
		g_ngi->_sceneRect.left = x - g_nShefStartScroll;
		g_ngi->_sceneRect.right = x - g_nShefStartScroll + 800;
	}
}

// scene20_onTakeoff (425490)
static void scene20_onTakeoff() {
	g_jumped = 1;

	Movement *movement = g_ani2334->currMovement();

	if (movement && movement->_id == MV_S20_2338) {
		g_takeoffFrame = movement->_curFrame;

		const int x = g_ani2334->pivotX();
		const int y = g_ani2334->pivotY();
		const int bottom = y + static_cast<int>(g_ani2334->getFullSize().y) / 2;

		if (bottom > g_nShefOnPlankY) {
			const int newY = g_nShefOnPlankY - bottom + y;

			g_ani2334->setPos(x, newY);

			// the movement of the ani is moved the same way
			g_ani2334->currMovement()->setPos(x, newY);
		}
	}
}

// scene20_updateCursor (425520)
int scene20_updateCursor() {
	NGI::defaultUpdateCursor();

	if (g_gameState != 2 && g_gameState != 4)
		return g_ngi->_cursorId;

	g_ngi->_cursorId = 381;

	return 381;
}

// sceneHandler20 (425550)
int sceneHandler20(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_S20_3417:
		profile_addScore(g_profile, 0, g_rating);
		profile_useAmmo(g_profile, 0, 1);
		break;

	case MSG_S20_3682:
		if (g_gameState == 1 && g_gameSubState == 2)
			game_setState(4, 0);
		break;

	case MSG_S20_2373:
		scene20_shefRun();
		break;

	case MSG_S20_2375:
		scene20_nextAttempt();
		break;

	case MSG_S20_3316:
		if (profile_getScore(g_profile, 1) <= 0) {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);

			runQueue(QU_S20_2360, 0);
		} else {
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);

			scene20_resetTurn();
		}
		break;

	case MSG_S20_3385:
		if (profile_getAmmo(g_profile, 1) > 0) {
			int i = 0;

			do {
				profile_addScore(g_profile, 1, g_nKarbScore);
				i++;
			} while (i < profile_getAmmo(g_profile, 1));
		}
		break;

	case MSG_S20_2370:
		g_jumped = 0;
		break;

	case MSG_S20_2368:
		scene20_onShefStop();
		break;

	case MSG_S20_2369:
		scene20_onTakeoff();
		break;

	case kMsgLButtonDown:
		if (g_gameState == 4) {
			scene20_onSecondClick();
		} else if (g_gameState == 2) {
			runQueue(QU_S20_2367, 0);

			game_setState(4, 0);
		}
		break;

	case kMsgUpdate:
		if (g_gameState == 1 && (g_gameSubState & 1))
			scene20_followCamera();

		g_ngi->_behaviorManager->update();
		break;

	case MSG_S20_2361:
		scene20_karbofosRun();
		break;

	case MSG_S20_2363:
		scene20_resetTurn();
		break;

	default:
		break;
	}

	return 0;
}

// scene20_loadShefResults (425760)
static void scene20_loadShefResults(Scene *sc, GameVar *var) {
	Movement *movement = sc->findAniObjectById(ANI_S20_2334, -1)->getMovement(MV_S20_2338);

	memset(g_fShefResult, 0, sizeof(g_fShefResult));

	// guard: the original reads the movement without a test
	if (!movement)
		return;

	const int frames = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

	// guard: the table has ten places, the original does not stop
	for (int i = 0; i < frames && i < 10; i++)
		g_fShefResult[i] = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", Common::String::format("fShefResult%i", i).c_str()), "value");
}

// scene20_loadSettings (425810)
void scene20_loadSettings(Scene *sc, GameVar *var) {
	g_nKarbDestX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbDestX"), "value");
	g_nShefDestX1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nShefDestX1"), "value");
	g_nShefDestX2 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nShefDestX2"), "value");
	g_nShefOnPlankY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nShefOnplankY"), "value");
	g_nStartScrollX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nStartScrollX"), "value");
	g_nShefStartScroll = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nShefStartscrollDx"), "value");
	g_nKarbScore = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbScore"), "value");

	scene20_loadShefResults(sc, var);
}

// scene20_initScene (425940)
void scene20_initScene(Scene *sc, int entrance) {
	g_ani2344 = sc->findAniObjectById(ANI_S20_2344, -1);
	g_ani2334 = sc->findAniObjectById(ANI_S20_2334, -1);
	g_ani2349 = sc->findAniObjectById(ANI_S20_2349, -1);
	g_jumped = 0;
	g_rating = 0;

	g_ngi->_scrollSpeed = 20;
}

} // End of namespace Pilot7

} // End of namespace NGI
