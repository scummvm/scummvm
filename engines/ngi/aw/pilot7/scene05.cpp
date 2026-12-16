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
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

// shared with scene 11 (410580) and scene 17 (410BF0)
int scene05_11_updateCursor();
Common::Point *util_pointInit(Common::Point *pt, int x, int y);

namespace {

// ids of the scene (policy: the number is the truth)
enum {
	ANI_S05_913 = 913,   // the runner
	ANI_S05_887 = 887,   // the bar and the jumper
	ANI_S05_2574 = 2574, // the jump of the computer
	ANI_S05_823 = 823,   // the plank
	ANI_S05_857 = 857,   // the sign of the result
	ANI_S05_2650 = 2650, // the reaction to the jump
	ANI_S05_2645 = 2645, // the hay (seno)
	QU_S05_924 = 924,    // the run up
	QU_S05_927 = 927,    // the take off
	QU_S05_943 = 943,    // the jump starts too early
	QU_S05_944 = 944,
	QU_S05_2588 = 2588,  // the entrance of a turn
	QU_S05_3383 = 3383,
	MV_S05_914 = 914,    // the run
	ST_S05_916 = 916,
	ST_S05_923 = 923,
	ST_S05_2644 = 2644
};

enum {
	MSG_SC05_930 = 930,
	MSG_SC05_932 = 932,
	MSG_SC05_938 = 938,
	MSG_SC05_939 = 939,
	MSG_SC05_942 = 942,
	MSG_SC05_945 = 945,
	MSG_SC05_946 = 946,
	MSG_SC05_2605 = 2605,
	MSG_SC05_2655 = 2655,
	MSG_SC05_2656 = 2656,
	MSG_SC05_2657 = 2657,
	MSG_SC05_3316 = 3316,
	MSG_SC05_3385 = 3385
};

// The globals 477FE8 to 478148 are one block; g05[n] is the dword at 477FE8 + 4 * n
int g05[96];

// the fields of a row of the table
enum {
	kResDx1 = 0,
	kResPhase1 = 1,
	kResDx2 = 2,
	kResPhase2 = 3,
	kResDx3 = 4,
	kResPhase3 = 5,
	kResKolShowDx = 6,
	kResKolShowDy = 7,
	kResPlankX = 8,
	kResPlankY = 9,
	kResSenoShowDx = 10,
	kResSenoShowDy = 11
};

int &nJumpDx = g05[1];            // 477FEC
int &scene05_level = g05[2];      // 477FF0
int &jumpDist = g05[3];           // 477FF4
int &scene05_knockPhase = g05[4]; // 477FF8
int &nRes0KolShowDx = g05[5];     // 477FFC
int &nRes0KolShowDy = g05[6];     // 478000
int &nKarbHeight = g05[7];        // 478004
int &nKarbJumpQueue = g05[8];     // 478008
int &cleanJump = g05[9];          // 47800C
int &earlyJump = g05[10];         // 478010
int &touchedBar = g05[11];        // 478014

int &resField(int level, int field) {
	return g05[12 * level + field];
}

AniObject *scene05_runnerAni;   // 477FD0
AniObject *scene05_barAni;      // 477FD4
AniObject *scene05_karbJumpAni; // 477FD8
AniObject *scene05_plankAni;    // 477FDC
AniObject *scene05_resultAni;   // 477FE0
AniObject *scene05_reactionAni; // 477FE4
AniObject *scene05_senoAni;     // 477FE8

// the first command of a queue is run as a copy
void runFirstCommand(int queueId) {
	MessageQueue *mq = g_ngi->_currentScene->findMessageQueue(queueId);

	// guard: the original takes the command without a test
	Command *src = mq ? mq->getCommandByIndex(0) : nullptr;

	if (src) {
		Command *cmd = new Command(src);

		cmd->handleMessage();
	}
}

// scene05_resetRunner (40FC70)
void scene05_resetRunner() {
	int x = scene05_runnerAni->pivotX();

	scene05_runnerAni->setStatic(ST_S05_923);
	scene05_runnerAni->setPos(x, scene05_runnerAni->pivotY());
	scene05_runnerAni->hide();
}

// scene05_placeRunner (40FCC0)
void scene05_placeRunner() {
	int x = scene05_barAni->pivotX();
	int y = scene05_barAni->pivotY();

	scene05_runnerAni->setStatic(ST_S05_923);

	if (earlyJump)
		scene05_runnerAni->setPos(x + nRes0KolShowDx, nRes0KolShowDy + y);
	else
		scene05_runnerAni->setPos(x + resField(scene05_level, kResKolShowDx), y + resField(scene05_level, kResKolShowDy));

	scene05_runnerAni->setFlags(scene05_runnerAni->_flags | 4);
}

// scene05_jump (40FD40)
void scene05_jump() {
	int x = scene05_barAni->pivotX();

	jumpDist = x - scene05_plankAni->pivotX();

	Movement *mov = scene05_runnerAni->currMovement();
	bool running;

	if (!mov)
		running = scene05_runnerAni->getStaticsId() == ST_S05_916 || scene05_runnerAni->getStaticsId() == ST_S05_2644;
	else
		running = mov->_id == MV_S05_914;

	if (running) {
		cleanJump = 0;
		touchedBar = 0;
		game_setState(1, 2);
		return;
	}

	scene05_barAni->setStatic(892);
	scene05_barAni->setPos(x, scene05_barAni->pivotY());

	int queueId;

	switch (scene05_level) {
	case 1:
		queueId = 931;
		break;
	case 2:
		queueId = 933;
		break;
	case 3:
		queueId = 934;
		break;
	case 4:
		queueId = 935;
		break;
	case 5:
		queueId = 936;
		break;
	default:
		queueId = 937;
		break;
	}

	int dx1 = resField(scene05_level, kResDx1);

	if (jumpDist < dx1) {
		queueId = QU_S05_943;
		scene05_knockPhase = -1;
		earlyJump = 1;
		cleanJump = 0;
		touchedBar = 0;
	} else {
		int dx2 = resField(scene05_level, kResDx2);

		if (jumpDist < dx2) {
			int phase1 = resField(scene05_level, kResPhase1);

			scene05_knockPhase = phase1 + (dx2 - jumpDist) * (resField(scene05_level, kResPhase2) - phase1) / (dx2 - dx1);
			cleanJump = 0;
			touchedBar = 0;
		} else if (jumpDist < resField(scene05_level, kResDx3)) {
			scene05_knockPhase = -1;
			cleanJump = 1;
			touchedBar = 0;
		} else {
			scene05_knockPhase = resField(scene05_level, kResPhase3);
			cleanJump = 0;
			touchedBar = 1;
		}
	}

	runQueueByIdWithAni(scene05_barAni, queueId, 1);
	game_setState(1, 2);
}

// scene05_syncZ (40FF00)
void scene05_syncZ() {
	scene05_barAni->_z = scene05_plankAni->_z + 10;
}

// scene05_startRunMove (40FF20)
void scene05_startRunMove() {
	int x = scene05_runnerAni->pivotX();

	if ((g_gameState & 1) && g_gameSubState == 2) {
		scene05_runnerAni->setStatic(ST_S05_923);
		scene05_runnerAni->setPos(x, scene05_runnerAni->pivotY());
	} else {
		scene05_runnerAni->startMovement(MV_S05_914, 0, -1);
	}
}

// scene05_checkJumpPoint (40FF90)
void scene05_checkJumpPoint() {
	if (scene05_runnerAni->pivotX() - scene05_barAni->pivotX() < nJumpDx)
		scene05_jump();
}

// scene05_playResult (40FFD0)
void scene05_playResult() {
	int movementId;
	int staticsId;

	switch (scene05_level) {
	case 1:
		movementId = 875;
		staticsId = 2660;
		break;
	case 2:
		movementId = 874;
		staticsId = 2662;
		break;
	case 3:
		movementId = 873;
		staticsId = 2664;
		break;
	case 4:
		movementId = 872;
		staticsId = 2666;
		break;
	case 5:
		movementId = 871;
		staticsId = 2668;
		break;
	default:
		movementId = 869;
		staticsId = 2670;
		break;
	}

	scene05_plankAni->startMovement(movementId, 0, -1);
	scene05_resultAni->setStatic(staticsId);
}

// scene05_checkResultPhase (410060)
void scene05_checkResultPhase() {
	Movement *mov = scene05_barAni->currMovement();

	if (mov && mov->_curFrame == scene05_knockPhase)
		scene05_playResult();
}

// scene05_startRun (410090)
void scene05_startRun() {
	game_setState(4, 0);
	runQueue(QU_S05_924, 0);
}

// scene05_takeOff (4100B0)
void scene05_takeOff() {
	game_setState(1, 1);
	runQueue(QU_S05_927, 0);
}

// scene05_setupLevel (4100D0)
void scene05_setupLevel() {
	scene05_plankAni->setStatic(825);
	scene05_plankAni->setPos(resField(scene05_level, kResPlankX), resField(scene05_level, kResPlankY));

	int staticsId;

	switch (scene05_level) {
	case 1:
		staticsId = 859;
		break;
	case 2:
		staticsId = 860;
		break;
	case 3:
		staticsId = 862;
		break;
	case 4:
		staticsId = 864;
		break;
	case 5:
		staticsId = 866;
		break;
	default:
		staticsId = 868;
		break;
	}

	// guard: the original does not test the animation
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_S05_857);

	if (ani)
		ani->setStatic(staticsId);
}

// scene05_startFirstTurn (410170)
void scene05_startFirstTurn() {
	runFirstCommand(QU_S05_924);
	runFirstCommand(QU_S05_927);

	cleanJump = 0;
	earlyJump = 0;
	scene05_setupLevel();
	scene05_karbJumpAni->hide();
	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 0);
	runQueue(QU_S05_2588, 1);
}

// scene05_startNextPlayerTurn (410290)
void scene05_startNextPlayerTurn() {
	runFirstCommand(QU_S05_924);
	runFirstCommand(QU_S05_927);

	scene05_karbJumpAni->hide();
	cleanJump = 0;
	earlyJump = 0;
	scene05_level = 1;
	scene05_setupLevel();
	runQueue(QU_S05_2588, 1);
}

// scene05_afterJump (4103A0)
void scene05_afterJump() {
	game_setState(1, 0);

	bool finished = false;

	if (cleanJump) {
		int movementId = 0;

		switch (scene05_level) {
		case 1:
			movementId = 876;
			break;
		case 2:
			movementId = 879;
			break;
		case 3:
			movementId = 881;
			break;
		case 4:
			movementId = 883;
			break;
		case 5:
			movementId = 885;
			break;
		default:
			break;
		}

		if (movementId)
			scene05_plankAni->startMovement(movementId, 0, -1);

		profile_addScore(g_profile, 0, scene05_level);

		scene05_level++;

		if (scene05_level > 6)
			finished = true;

		scene05_reactionAni->startMovement(2654, 0, -1);
	} else {
		profile_useAmmo(g_profile, 0, 1);
		finished = profile_getAmmo(g_profile, 0) < 1;

		if (touchedBar)
			scene05_reactionAni->startMovement(2653, 0, -1);
		else
			scene05_reactionAni->startMovement(2651, 0, -1);
	}

	runQueue(finished ? QU_S05_3383 : QU_S05_944, 1);
}

// scene05_startKarbJump (4104C0)
void scene05_startKarbJump() {
	scene05_level = nKarbHeight;
	scene05_setupLevel();
	runQueueByIdWithAni(scene05_karbJumpAni, nKarbJumpQueue, 0);
}

// scene05_showSeno (4104F0)
void scene05_showSeno() {
	int x = scene05_barAni->pivotX();
	int y = scene05_barAni->pivotY();
	int movementId;

	if (scene05_level < 3)
		movementId = 2649;
	else
		movementId = scene05_level >= 5 ? 2646 : 2648;

	x += resField(scene05_level, kResSenoShowDx);
	y += resField(scene05_level, kResSenoShowDy);

	scene05_senoAni->setStatic(2647);

	Common::Point pt;

	util_pointInit(&pt, x, y);
	scene05_senoAni->show1(pt.x, pt.y, -1, 0);
	scene05_senoAni->startMovement(movementId, 0, -1);
}

// scene05_loadResults (410760)
void scene05_loadResults(GameVar *var) {
	static const char *const kNames[] = {
		"Dx1", "Phase1", "Dx2", "Phase2", "Dx3", "Phase3", "KolShowDx", "KolShowDy", "PlankX", "PlankY", "SenoShowDx", "SenoShowDy"
	};

	for (int level = 1; level <= 6; level++) {
		for (int field = 0; field < 12; field++) {
			Common::String name = Common::String::format("nRes%i%s", level, kNames[field]);
			GameVar *child = GameVar_getChildByAttrString(var, "name", name.c_str());

			resField(level, field) = GameVar_getAttrAsInt(child, "value");
		}
	}
}

} // End of anonymous namespace

// scene05_11_updateCursor (410580)
int scene05_11_updateCursor() {
	updateCursorCommon();

	if (g_gameState == 2)
		g_ngi->_cursorId = 381;

	return g_ngi->_cursorId;
}

// util_pointInit (410BF0)
Common::Point *util_pointInit(Common::Point *pt, int x, int y) {
	pt->x = x;
	pt->y = y;

	return pt;
}

// scene05_loadSettings (410A20)
void scene05_loadSettings(Scene *sc, GameVar *var) {
	nJumpDx = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nJumpDx"), "value");
	scene05_loadResults(var);
	nRes0KolShowDx = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nRes0KolShowDx"), "value");
	nRes0KolShowDy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nRes0KolShowDy"), "value");
	nKarbHeight = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbHeight"), "value");
	nKarbJumpQueue = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbJumpQueue"), "value");
}

// scene05_initScene (410B00)
void scene05_initScene(Scene *sc, int entrance) {
	scene05_runnerAni = sc->findAniObjectByCopy(ANI_S05_913);
	scene05_barAni = sc->findAniObjectByCopy(ANI_S05_887);
	scene05_karbJumpAni = sc->findAniObjectByCopy(ANI_S05_2574);
	scene05_plankAni = sc->findAniObjectByCopy(ANI_S05_823);
	scene05_resultAni = sc->findAniObjectByCopy(ANI_S05_857);
	scene05_reactionAni = sc->findAniObjectByCopy(ANI_S05_2650);
	scene05_senoAni = sc->findAniObjectByCopy(ANI_S05_2645);

	scene05_level = 1;
	jumpDist = 0;
	scene05_knockPhase = -1;
	cleanJump = 0;
	earlyJump = 0;
	touchedBar = 0;

	if (entrance == QU_S05_2588) {
		scene05_karbJumpAni->hide();
	} else {
		scene05_barAni->hide();
		scene05_runnerAni->hide();
	}
}

// sceneHandler05 (4105A0)
int sceneHandler05(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgUpdate:
		if (g_gameState & 1) {
			if (g_gameSubState == 1) {
				scene05_checkJumpPoint();
				g_ngi->_behaviorManager->update();

				return 0;
			}

			if (g_gameSubState == 2)
				scene05_checkResultPhase();
		}

		g_ngi->_behaviorManager->update();

		return 0;

	case kMsgLButtonDown:
		if (g_gameState & 4)
			scene05_takeOff();
		else if (g_gameState & 2)
			scene05_startRun();

		return 0;

	case MSG_SC05_930:
		scene05_syncZ();
		return 0;

	case MSG_SC05_932:
		scene05_afterJump();
		return 0;

	case MSG_SC05_938:
		scene05_resetRunner();
		return 0;

	case MSG_SC05_939:
		scene05_startRunMove();
		return 0;

	case MSG_SC05_942:
		scene05_startRun();
		return 0;

	case MSG_SC05_945:
		scene05_placeRunner();
		return 0;

	case MSG_SC05_946:
		scene05_startFirstTurn();
		return 0;

	case MSG_SC05_2605:
		scene05_startKarbJump();
		return 0;

	case MSG_SC05_2655:
		scene05_syncZ();
		scene05_placeRunner();
		return 0;

	case MSG_SC05_2656:
		scene05_showSeno();
		return 0;

	case MSG_SC05_2657:
		scene05_playResult();
		return 0;

	case MSG_SC05_3316:
		if (profile_getScore(g_profile, 1) == 0) {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
			scene05_startKarbJump();
		} else {
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
			scene05_startNextPlayerTurn();
		}

		return 0;

	case MSG_SC05_3385:
		profile_addScore(g_profile, 1, nKarbHeight);
		return 0;

	default:
		return 0;
	}
}

int scene05_updateCursor() {
	return scene05_11_updateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
