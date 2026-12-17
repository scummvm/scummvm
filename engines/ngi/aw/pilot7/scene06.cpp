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
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/behavior.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S06_948 = 948,		// the runner
	ANI_S06_953 = 953,		// the vaulter
	ANI_S06_2576 = 2576,
	ANI_S06_986 = 986,		// the plank at the level position
	ANI_S06_1007 = 1007,	// the bar
	ANI_S06_957 = 957,		// the hay
	ANI_S06_2677 = 2677,
	ANI_S06_2607 = 2607,

	ST_S06_951 = 951,
	ST_S06_955 = 955,
	ST_S06_959 = 959,
	ST_S06_988 = 988,
	ST_S06_2658 = 2658,

	QU_S06_1021 = 1021,
	QU_S06_1024 = 1024,
	QU_S06_1026 = 1026,
	QU_S06_1027 = 1027,
	QU_S06_2674 = 2674,
	QU_S06_2580 = 2580,
	QU_S06_2581 = 2581,
	QU_S06_3384 = 3384,

	MSG_SC06_1020 = 1020,
	MSG_SC06_1023 = 1023,
	MSG_SC06_1025 = 1025,
	MSG_SC06_1028 = 1028,
	MSG_SC06_2613 = 2613,
	MSG_SC06_2614 = 2614,
	MSG_SC06_2675 = 2675,
	MSG_SC06_2694 = 2694,
	MSG_SC06_3316 = 3316,
	MSG_SC06_3385 = 3385,

	ENTRANCE_S06_2581 = 2581
};

// the ani 986 statics of the levels 1 to 6 (the bar), the movements 987.. on it
const int kBarStatics[6] = { 2683, 2685, 2687, 2689, 2691, 2693 };
const int kBarMovements[6] = { 987, 990, 991, 992, 993, 994 };
const int kPlankMovements[6] = { 1002, 1003, 1004, 1005, 1006, 0 };
const int kSenoMovements[6] = { 958, 960, 961, 962, 963, 964 };

// the table of the results (4781A8, 10 dwords per level 1..6)
struct Result {
	int _dx1;
	int _phase1;
	int _dx2;
	int _phase2;
	int _dx3;
	int _phase3;
	int _senoShowDx;
	int _senoShowDy;
	int _plankX;
	int _plankY;
};

Result s_results[8];

AniObject *scene06_vaulterAni;	// 478140 (948)
AniObject *scene06_barAni;		// 478144 (953)
AniObject *s_ani2576;			// 478148
AniObject *s_ani986;			// 47814C
AniObject *s_ani1007;			// 478150
AniObject *scene06_senoAni;		// 478154 (957)
AniObject *s_ani2677;			// 478158
int s_runnerX;					// 47815C
int s_runnerY;					// 478160
int s_barX;						// 478164
int s_barY;						// 478168
int s_nStartScrollX;			// 47816C
int s_nScrollDestX;				// 478170
int s_prevRunnerX;				// 478174
int s_success;					// 478178
int scene06_level;				// 47817C
int scene06_barPhase;			// 478180
int s_distance;					// 478184
int s_nRunMaxX;					// 478188
int s_nStartSenoX;				// 47818C
int s_nStartSeno2X;				// 478190
int s_nShefAfterSwitch;			// 478194
int s_phase3Hit;				// 478198
int s_nKarbSenoDx;				// 47819C
int s_nKarbSenoDy;				// 4781A0
int s_nKarbHeight;				// 4781A4

MessageQueue *copyQueue(int id) {
	return new MessageQueue(g_ngi->_currentScene->findMessageQueue(id), 0, 0);
}

void showAni(AniObject *ani) {
	ani->_flags |= 4;
}

void hideFlag(AniObject *ani) {
	ani->_flags &= 0xFFFB;
}

int readSetting(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

// the original takes the statics at +40 and clears the movement at +36
void putStatics(AniObject *ani, int staticsId) {
	ani->setCurStatics(ani->getStatic(staticsId));
	ani->setCurMovement(nullptr);
}

} // End of anonymous namespace

// scene06_setLevelStatics (410C10)
static void scene06_setLevelStatics() {
	s_ani986->setStatic(ST_S06_988);
	s_ani986->setPos(s_results[scene06_level]._plankX, s_results[scene06_level]._plankY);

	switch (scene06_level) {
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
		s_ani1007->setStatic(kBarStatics[scene06_level - 1]);
		break;
	default:
		s_ani1007->setStatic(kBarStatics[5]);
		break;
	}
}

// scene06_startRun (410CE0)
static void scene06_startRun() {
	game_setState(4, 0);
	runQueue(0x3FD, 0);
}

// scene06_takeOff (410D00)
static void scene06_takeOff() {
	g_ngi->_currentScene->_x = s_nScrollDestX - g_ngi->_sceneRect.left;
	scene06_vaulterAni->setStatic(ST_S06_951);
	g_ngi->_globalMessageQueueList->deleteAllById(0x3FD);

	s_runnerY = scene06_vaulterAni->pivotY();
	scene06_vaulterAni->setPos(s_runnerX, s_runnerY);

	s_distance = s_runnerX - s_ani986->pivotX();

	int plankMovement;
	int missMovement;

	switch (scene06_level) {
	case 1:
		plankMovement = 954;
		missMovement = 996;
		break;
	case 2:
		plankMovement = 967;
		missMovement = 997;
		break;
	case 3:
		plankMovement = 968;
		missMovement = 998;
		break;
	case 4:
		plankMovement = 969;
		missMovement = 999;
		break;
	case 5:
		plankMovement = 970;
		missMovement = 1000;
		break;
	default:
		plankMovement = 971;
		missMovement = 1001;
		break;
	}

	const Result &row = s_results[scene06_level];

	if (s_distance >= row._dx1) {
		missMovement = plankMovement;

		if (s_distance >= row._dx2) {
			if (s_distance >= row._dx3) {
				scene06_barPhase = row._phase3;
				s_success = 0;
				s_phase3Hit = 1;
			} else {
				scene06_barPhase = -1;
				s_success = 1;
				s_phase3Hit = 0;
			}
		} else {
			scene06_barPhase = row._phase1 + (row._dx2 - s_distance) * (row._phase2 - row._phase1) / (row._dx2 - row._dx1);
			s_success = 0;
			s_phase3Hit = 0;
		}
	} else {
		scene06_barPhase = -1;
		s_success = 0;
		s_phase3Hit = 0;
	}

	MessageQueue *mq = copyQueue(QU_S06_1026);

	mq->setFlags(mq->getFlags() | 1);

	game_setState(1, 1);

	putStatics(scene06_barAni, ST_S06_955);
	s_barX = s_runnerX;
	s_barY = s_runnerY;
	scene06_barAni->setPos(s_runnerX, s_runnerY);
	scene06_barAni->_z = scene06_vaulterAni->_z;
	scene06_barAni->startMovement(missMovement, mq->_listId, -1);

	hideFlag(scene06_vaulterAni);
	showAni(scene06_barAni);
}

// scene06_beginTurn (410FD0)
static void scene06_beginTurn() {
	scene06_vaulterAni->setStatic(ST_S06_2658);

	Command *cmd = new Command(g_ngi->_currentScene->findMessageQueue(QU_S06_1021)->getCommandByIndex(0));

	cmd->handleMessage();

	s_success = -1;
	scene06_setLevelStatics();
	hideFlag(scene06_barAni);
	s_ani2576->hide();
	runQueue(QU_S06_2581, 1);

	g_ngi->_sceneRect.top = 0;
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 800;
	g_ngi->_sceneRect.bottom = 600;

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 0);
}

// scene06_afterJump (4110E0)
static void scene06_afterJump() {
	int queueId;

	if (s_success == 1) {
		MessageQueue *mq = copyQueue(QU_S06_1024);

		if (scene06_level >= 1 && scene06_level <= 5)
			s_ani986->startMovement(kPlankMovements[scene06_level - 1], mq->_listId, -1);

		profile_addScore(g_profile, 0, scene06_level);

		if (++scene06_level <= 6) {
			game_setState(1, 0);
			return;
		}

		queueId = QU_S06_3384;
	} else {
		profile_useAmmo(g_profile, 0, 1);
		queueId = profile_getAmmo(g_profile, 0) < 1 ? QU_S06_3384 : QU_S06_1024;
	}

	runQueue(queueId, 1);
}

// scene06_playResultAnim (411260)
static void scene06_playResultAnim() {
	if (s_success == 1)
		s_ani2677->startMovement(2681, 0, -1);
	else if (s_phase3Hit)
		s_ani2677->startMovement(2680, 0, -1);
	else
		s_ani2677->startMovement(2678, 0, -1);
}

// scene06_checkBarPhase (411340)
static void scene06_checkBarPhase() {
	Movement *mov = scene06_barAni->currMovement();

	if (!mov || mov->_curFrame != scene06_barPhase)
		return;

	int level = scene06_level >= 1 && scene06_level <= 5 ? scene06_level - 1 : 5;

	s_ani986->startMovement(kBarMovements[level], 0, -1);
	s_ani1007->setStatic(kBarStatics[level]);
}

// scene06_syncZ (411370)
static void scene06_syncZ() {
	scene06_barAni->_z = s_nShefAfterSwitch;
}

// scene06_playVaultResult (411380)
static void scene06_playVaultResult() {
	s_runnerX = scene06_barAni->pivotX();
	s_runnerY = scene06_barAni->pivotY();

	int staticsId;
	int movementId;

	switch (scene06_level) {
	case 1:
		staticsId = 974;
		movementId = 973;
		break;
	case 2:
		staticsId = 977;
		movementId = 976;
		break;
	case 3:
		staticsId = 979;
		movementId = 978;
		break;
	case 4:
		staticsId = 981;
		movementId = 980;
		break;
	case 5:
		staticsId = 983;
		movementId = 982;
		break;
	default:
		staticsId = 985;
		movementId = 984;
		break;
	}

	MessageQueue *mq = copyQueue(QU_S06_2674);

	scene06_vaulterAni->setStatic(staticsId);
	scene06_vaulterAni->setPos(s_runnerX, s_runnerY);
	scene06_vaulterAni->startMovement(movementId, mq->_listId, -1);
	showAni(scene06_vaulterAni);
}

// scene06_checkRunMax (4114D0)
static void scene06_checkRunMax() {
	if (s_runnerX > s_nRunMaxX && s_prevRunnerX <= s_nRunMaxX)
		game_setState(1, 2);
}

// scene06_checkSenoStart (411500)
static void scene06_checkSenoStart() {
	if ((s_runnerX > s_nStartSenoX && s_prevRunnerX <= s_nStartSenoX) || (s_runnerX > s_nStartSeno2X && s_prevRunnerX <= s_nStartSeno2X))
		runQueue(QU_S06_1027, 0);
}

// scene06_showSeno (411540)
static void scene06_showSeno() {
	putStatics(scene06_senoAni, ST_S06_959);
	scene06_senoAni->setPos(s_barX + s_results[scene06_level]._senoShowDx, s_barY + s_results[scene06_level]._senoShowDy);
	showAni(scene06_senoAni);

	if (scene06_level >= 1 && scene06_level <= 5)
		scene06_senoAni->startMovement(kSenoMovements[scene06_level - 1], 0, -1);
	else
		scene06_senoAni->startMovement(kSenoMovements[5], 0, -1);
}

// scene06_showSenoKarb (411660)
static void scene06_showSenoKarb() {
	AniObject *ani = g_ngi->_currentScene->findAniObjectById(ANI_S06_2607, -1);

	putStatics(scene06_senoAni, ST_S06_959);

	// guard: the original reads the position without a test
	if (!ani)
		return;

	scene06_senoAni->setPos(ani->pivotX() + s_nKarbSenoDx, ani->pivotY() + s_nKarbSenoDy);
	showAni(scene06_senoAni);
	scene06_senoAni->startMovement(kSenoMovements[3], 0, -1);
}

// sceneHandler06 (411700)
int sceneHandler06(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	Scene *scene = g_ngi->_currentScene;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_gameState & 2)
			scene06_startRun();
		else if (g_gameState & 4)
			scene06_takeOff();
		break;
	case kMsgUpdate:
		s_prevRunnerX = s_runnerX;
		s_runnerX = scene06_vaulterAni->pivotX();
		s_runnerY = scene06_vaulterAni->pivotY();
		s_barX = scene06_barAni->pivotX();
		s_barY = scene06_barAni->pivotY();

		if (s_prevRunnerX < s_nStartScrollX && s_runnerX >= s_nStartScrollX)
			scene->_x = s_nScrollDestX - g_ngi->_sceneRect.left;

		if (g_gameState & 4) {
			scene06_checkRunMax();
		} else if (g_gameState & 1) {
			if (g_gameSubState == 2)
				scene06_checkSenoStart();
			else if (g_gameSubState == 1)
				scene06_checkBarPhase();
		}

		g_ngi->_behaviorManager->update();
		break;
	case MSG_SC06_1020:
		scene06_afterJump();
		break;
	case MSG_SC06_1023:
		scene06_playVaultResult();
		break;
	case MSG_SC06_1025:
		scene06_beginTurn();
		break;
	case MSG_SC06_1028:
		scene06_showSeno();
		break;
	case MSG_SC06_2613:
		scene->_x = s_nScrollDestX - g_ngi->_sceneRect.left;
		break;
	case MSG_SC06_2614:
		scene06_showSenoKarb();
		break;
	case MSG_SC06_2675:
		scene06_playVaultResult();
		scene06_syncZ();
		break;
	case MSG_SC06_2694:
		scene06_playResultAnim();
		break;
	case MSG_SC06_3316:
		if (!profile_getScore(g_profile, 1)) {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
			scene06_level = s_nKarbHeight;
			scene06_setLevelStatics();
			runQueue(QU_S06_2580, 1);
		} else {
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
			scene06_level = 1;
			scene06_setLevelStatics();
			scene06_beginTurn();
		}
		break;
	case MSG_SC06_3385:
		profile_addScore(g_profile, 1, s_nKarbHeight);
		break;
	default:
		break;
	}

	return 0;
}

// scene06_loadResults (411950)
static void scene06_loadResults(GameVar *var) {
	for (int i = 1; i <= 6; i++) {
		Result &row = s_results[i];

		row._dx1 = readSetting(var, Common::String::format("nRes%iDx1", i).c_str());
		row._phase1 = readSetting(var, Common::String::format("nRes%iPhase1", i).c_str());
		row._dx2 = readSetting(var, Common::String::format("nRes%iDx2", i).c_str());
		row._phase2 = readSetting(var, Common::String::format("nRes%iPhase2", i).c_str());
		row._dx3 = readSetting(var, Common::String::format("nRes%iDx3", i).c_str());
		row._phase3 = readSetting(var, Common::String::format("nRes%iPhase3", i).c_str());
		row._senoShowDx = readSetting(var, Common::String::format("nRes%iSenoShowDx", i).c_str());
		row._senoShowDy = readSetting(var, Common::String::format("nRes%iSenoShowDy", i).c_str());
		row._plankX = readSetting(var, Common::String::format("nRes%iPlankX", i).c_str());
		row._plankY = readSetting(var, Common::String::format("nRes%iPlankY", i).c_str());
	}
}

// scene06_loadSettings (411BA0)
void scene06_loadSettings(Scene *sc, GameVar *var) {
	scene06_loadResults(var);

	s_nStartScrollX = readSetting(var, "nStartScrollX");
	s_nScrollDestX = readSetting(var, "nScrollDestX");
	s_nRunMaxX = readSetting(var, "nRunMaxX");
	s_nStartSenoX = readSetting(var, "nStartSenoX");
	s_nStartSeno2X = readSetting(var, "nStartSeno2X");
	s_nKarbSenoDx = readSetting(var, "nKarbSenoDx");
	s_nKarbSenoDy = readSetting(var, "nKarbSenoDy");
	s_nShefAfterSwitch = readSetting(var, "nShefAfterswitchZ");
	s_nKarbHeight = readSetting(var, "nKarbHeight");
	g_ngi->_scrollSpeed = readSetting(var, "nScrollDelta");
}

// scene06_initScene (411D40)
void scene06_initScene(Scene *sc, int entrance) {
	scene06_vaulterAni = sc->findAniObjectById(ANI_S06_948, -1);
	scene06_barAni = sc->findAniObjectById(ANI_S06_953, -1);
	s_ani2576 = sc->findAniObjectById(ANI_S06_2576, -1);
	s_ani986 = sc->findAniObjectById(ANI_S06_986, -1);
	s_ani1007 = sc->findAniObjectById(ANI_S06_1007, -1);
	scene06_senoAni = sc->findAniObjectById(ANI_S06_957, -1);
	s_ani2677 = sc->findAniObjectById(ANI_S06_2677, -1);

	s_runnerY = 0;
	s_barY = 0;
	s_runnerX = 0;
	s_barX = 0;
	s_prevRunnerX = 0;
	s_success = -1;
	scene06_level = 1;
	scene06_barPhase = -1;
	s_distance = 0;
	s_phase3Hit = 0;

	if (entrance == ENTRANCE_S06_2581)
		s_ani2576->hide();
	else
		scene06_vaulterAni->hide();
}

int scene06_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
