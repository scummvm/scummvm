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
#include "ngi/behavior.h"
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
	ANI_S03_702 = 702,
	ANI_S03_725 = 725,
	ANI_S03_732 = 732,

	ST_S03_704 = 704,
	ST_S03_736 = 736,
	ST_S03_739 = 739,
	ST_S03_765 = 765,
	ST_S03_773 = 773,
	ST_S03_775 = 775,

	MV_S03_330 = 330,
	MV_S03_332 = 332,
	MV_S03_710 = 710,
	MV_S03_711 = 711,
	MV_S03_712 = 712,
	MV_S03_733 = 733,
	MV_S03_772 = 772,
	MV_S03_774 = 774,
	MV_S03_776 = 776,
	MV_S03_2635 = 2635,

	QU_S03_760 = 760,
	QU_S03_761 = 761,
	QU_S03_767 = 767,
	QU_S03_769 = 769,
	QU_S03_777 = 777,
	QU_S03_3317 = 3317,
	QU_S03_3318 = 3318,

	MSG_SC03_513 = 513,
	MSG_SC03_762 = 762,
	MSG_SC03_768 = 768,
	MSG_SC03_770 = 770,
	MSG_SC03_771 = 771,
	MSG_SC03_2636 = 2636,
	MSG_SC03_2637 = 2637
};

// the movements of the shot codes 1..9 (scene03_startKick)
const int kShotMovements[9] = { 735, 738, 740, 743, 741, 744, 746, 745, 747 };

// the globals of scene 03 (476E.. to 4778..)
AniObject *scene03_ballAni;        // 477810
AniObject *scene03_karbAni;        // 477814
AniObject *scene03_keeperAni;      // 477818
int scene03_nBallStartX;           // 47781C
int scene03_nBallStartY;           // 477820
int scene03_nBallAfterTest;        // 477824
int scene03_nBallAfterSwitch;      // 477828
int scene03_nBallTestPhase;        // 47782C
int scene03_nBallSwitchPhase;      // 477830
int scene03_shotCode;              // 477834
int scene03_shotResultVar;         // 477838
int scene03_nDestX1;               // 47783C
int scene03_nDestX2;               // 477840
int scene03_nDestX3;               // 477844
int scene03_nCatchDx;              // 477848
int scene03_nCatchDy;              // 47784C
int scene03_catchMinX;             // 477850
int scene03_catchMaxX;             // 477854
int scene03_nKolJumpPhase1;        // 477858
int scene03_nKolJumpPhase2;        // 47785C
int scene03_nKolJumpPhase3;        // 477860
int scene03_nKolJumpPhase4;        // 477864
int scene03_nKolCatchPhase;        // 477868
int scene03_diveDir;               // 47786C
int scene03_nKolWalkY;             // 477870
int scene03_keeperX;               // 477874
int scene03_keeperTargetX;         // 477878
int scene03_nMouseThreshold;       // 47787C
int scene03_nFastMoveThreshold;    // 477880
int scene03_nMouseSpotX1;          // 477884
int scene03_nMouseSpotX2;          // 477888
int scene03_lastMouseX;            // 47788C
int scene03_bKolFast;              // 477890
int scene03_bKarbPreferHigh;       // 477894
int scene03_keeperDir;             // 477898
int scene03_ballInFlight;          // 47789C

// the movement of the keeper has the id, 0 without one
int movementIdOf(AniObject *ani) {
	Movement *mov = ani->currMovement();

	return mov ? mov->_id : 0;
}

// the movement is the position of the ani while it moves
Common::Point positionOf(AniObject *ani) {
	Movement *mov = ani->currMovement();

	if (mov)
		return Common::Point(mov->pivotX(), mov->pivotY());

	return Common::Point(ani->pivotX(), ani->pivotY());
}

// scene03_startKick (40D590)
void scene03_startKick() {
	scene03_ballAni->setStatic(ST_S03_736);
	scene03_ballAni->setPos(scene03_nBallStartX, scene03_nBallStartY);
	scene03_ballAni->_flags |= 4;

	const int code = (scene03_shotCode >= 1 && scene03_shotCode <= 9) ? scene03_shotCode : 9;
	const int column = (code - 1) % 3;
	const int dest = column == 0 ? scene03_nDestX1 : (column == 1 ? scene03_nDestX2 : scene03_nDestX3);

	scene03_catchMinX = dest - scene03_nCatchDx;
	scene03_catchMaxX = dest + scene03_nCatchDx;

	scene03_ballAni->startMovement(kShotMovements[code - 1], 0, -1);
	g_ngi->playSound(2832, 0);
}

// scene03_chooseShot (40D6B0)
void scene03_chooseShot() {
	const int x = scene03_keeperAni->pivotX();

	if (x >= scene03_nDestX2 - scene03_nCatchDx) {
		if (x <= scene03_nDestX2 + scene03_nCatchDx) {
			if (scene03_bKarbPreferHigh) {
				scene03_shotCode = 3 * g_ngi->_rnd.getRandomNumber(32767) / 0x8000 + 7;
			} else {
				scene03_shotCode = 8 * g_ngi->_rnd.getRandomNumber(32767) / 0x8000 + 1;

				if (scene03_shotCode >= 5)
					scene03_shotCode++;
			}
		} else if (scene03_bKarbPreferHigh) {
			scene03_shotCode = 7;
		} else {
			scene03_shotCode = 3 * (3 * g_ngi->_rnd.getRandomNumber(32767) / 0x8000) + 1;
		}
	} else if (scene03_bKarbPreferHigh) {
		scene03_shotCode = 9;
	} else {
		scene03_shotCode = 3 * (3 * g_ngi->_rnd.getRandomNumber(32767) / 0x8000 + 1);
	}
}

// scene03_nextShot (40D7F0)
void scene03_nextShot() {
	profile_useAmmo(g_profile, 0, 1);

	if (profile_getAmmo(g_profile, 0) < 1) {
		game_setState(16, 0);

		if (profile_isLeading(g_profile, 0))
			runQueue(QU_S03_3317, 1);
		else
			runQueue(QU_S03_3318, 1);
	} else {
		scene03_chooseShot();
		runQueue(QU_S03_761, 1);
	}
}

// scene03_shotResult (40D830)
void scene03_shotResult() {
	if (scene03_shotResultVar == 0) {
		runQueue(QU_S03_767, 1);
		profile_addScore(g_profile, 1, 1);
	} else if (scene03_shotResultVar == 1) {
		runQueue(QU_S03_769, 1);
		profile_addScore(g_profile, 0, 1);
	} else {
		scene03_nextShot();
	}
}

// scene03_standUp (40D880)
void scene03_standUp() {
	runQueue(QU_S03_760, 1);
	scene03_shotResultVar = -1;
}

// scene03_makeSaveQueue (40D8A0)
MessageQueue *scene03_makeSaveQueue() {
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	Command *ex = new Command(ANI_S03_702, kCmdStartMovement, scene03_keeperAni->pivotX() > scene03_nDestX2 ? MV_S03_712 : MV_S03_711, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 2;
	ex->_param = -1;
	mq->addCommandToEnd(ex);

	ex = new Command(0, kCmdMessage, MSG_SC03_513, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 2;
	ex->_param = -1;
	mq->addCommandToEnd(ex);

	mq->setFlags(mq->getFlags() | 1);
	g_ngi->_globalMessageQueueList->addMessageQueue(mq);

	return mq;
}

// the keeper dives at the ball: movement 332 with a frame between the first and the last jump phase
bool keeperDiving() {
	Movement *mov = scene03_keeperAni->currMovement();

	return mov && mov->_id == MV_S03_332 && mov->_curFrame >= scene03_nKolJumpPhase1 && mov->_curFrame <= scene03_nKolJumpPhase4;
}

// scene03_testCatch (40DA40)
bool scene03_testCatch() {
	const int x = scene03_keeperAni->pivotX();

	if (x < scene03_catchMinX || x > scene03_catchMaxX)
		return false;

	if (scene03_shotCode > 3 && scene03_shotCode <= 6) {
		if (keeperDiving())
			return false;

		MessageQueue *mq = scene03_makeSaveQueue();

		scene03_keeperAni->setStatic(ST_S03_704);
		scene03_keeperAni->setPos(x, scene03_keeperAni->pivotY());
		scene03_keeperAni->startMovement(MV_S03_710, mq->_listId, -1);

		// guard: the movement of the original is not tested
		if (scene03_keeperAni->currMovement())
			scene03_keeperAni->currMovement()->setCurFrame(3);

		game_setState(1, 0);
		g_ngi->playSound(2840, 0);

		return true;
	}

	if (!keeperDiving())
		return false;

	MessageQueue *mq = scene03_makeSaveQueue();
	const int frame = scene03_keeperAni->currMovement()->_curFrame;

	scene03_keeperAni->setStatic(ST_S03_704);
	scene03_keeperAni->setPos(x, scene03_keeperAni->pivotY());
	scene03_keeperAni->startMovement(MV_S03_330, mq->_listId, -1);

	// guard: the movement of the original is not tested
	if (scene03_keeperAni->currMovement())
		scene03_keeperAni->currMovement()->setCurFrame(frame);

	game_setState(1, 0);
	g_ngi->playSound(2840, 0);

	return true;
}

// scene03_updateBall (40DBF0)
void scene03_updateBall() {
	AniObject *ball = scene03_ballAni;

	if (!(ball->_flags & 4))
		return;

	Movement *mov = ball->currMovement();

	if (!mov) {
		const int staticsId = ball->getStaticsId();

		if (staticsId == 737 || staticsId == 742)
			ball->_flags &= 0xFFFB;

		return;
	}

	if (mov->_id == MV_S03_733)
		return;

	if (scene03_nBallTestPhase == mov->_curFrame) {
		if (scene03_testCatch()) {
			scene03_shotResultVar = 1;
			ball->_flags &= 0xFFFB;
		} else {
			scene03_shotResultVar = 0;
			ball->_z = scene03_nBallAfterTest;
		}
	}

	// guard: the movement of the original is not tested
	mov = ball->currMovement();

	if (mov && scene03_nBallSwitchPhase == mov->_curFrame)
		ball->_z = scene03_nBallAfterSwitch;
}

// scene03_moveKeeper (40DCB0)
void scene03_moveKeeper() {
	AniObject *keeper = scene03_keeperAni;

	if (!keeper->currMovement()) {
		const int staticsId = keeper->getStaticsId();

		if (staticsId == ST_S03_773)
			keeper->startMovement(scene03_bKolFast ? MV_S03_776 : MV_S03_772, 0, -1);
		else if (staticsId == ST_S03_775)
			keeper->startMovement(scene03_bKolFast ? MV_S03_2635 : MV_S03_774, 0, -1);
	}

	const int x = positionOf(keeper).x;
	int target = scene03_keeperTargetX;

	if (scene03_keeperX != target) {
		scene03_keeperX = x;

		const int delta = target - x;

		if (delta > scene03_nMouseThreshold) {
			const int id = movementIdOf(keeper);

			if (!keeper->currMovement() || (id != MV_S03_774 && id != MV_S03_2635)) {
				keeper->setStatic(ST_S03_775);
				keeper->setPos(x, scene03_nKolWalkY);
				keeper->startMovement(scene03_bKolFast ? MV_S03_2635 : MV_S03_774, 0, -1);
				scene03_keeperDir = 2;
				target = scene03_keeperTargetX;
			}
		} else if (delta < -scene03_nMouseThreshold) {
			const int id = movementIdOf(keeper);

			if (!keeper->currMovement() || (id != MV_S03_772 && id != MV_S03_776)) {
				keeper->setStatic(ST_S03_773);
				keeper->setPos(x, scene03_nKolWalkY);
				keeper->startMovement(scene03_bKolFast ? MV_S03_776 : MV_S03_772, 0, -1);
				scene03_keeperDir = 1;
				target = scene03_keeperTargetX;
			}
		}
	}

	if (!keeper->currMovement())
		return;

	const int id = movementIdOf(keeper);

	if ((id == MV_S03_774 || id == MV_S03_2635) && x >= target) {
		keeper->setStatic(ST_S03_765);
		keeper->setPos(scene03_keeperTargetX, scene03_nKolWalkY);
		scene03_keeperDir = 0;
		scene03_keeperTargetX = scene03_keeperX;
	} else if ((id == MV_S03_772 || id == MV_S03_776) && x <= target) {
		keeper->setStatic(ST_S03_704);
		keeper->setPos(scene03_keeperTargetX, scene03_nKolWalkY);
		scene03_keeperDir = 0;
		scene03_keeperTargetX = scene03_keeperX;
	}
}

// scene03_holdKeeperPos (40DEF0)
void scene03_holdKeeperPos() {
	if (scene03_keeperDir && scene03_ballInFlight) {
		const Common::Point pos = positionOf(scene03_keeperAni);

		scene03_keeperAni->setPos(pos.x, pos.y);
	}
}

// scene03_readMouse (40DF40)
void scene03_readMouse() {
	int x = g_ngi->_mouseScreenPos.x;

	if (x > scene03_nMouseSpotX2)
		x = scene03_nMouseSpotX2;
	else if (x < scene03_nMouseSpotX1)
		x = scene03_nMouseSpotX1;

	const int delta = x - scene03_keeperX;

	if (delta > scene03_nMouseThreshold || delta < -scene03_nMouseThreshold)
		scene03_keeperTargetX = x;
}

// scene03_keeperJump (40DF80)
void scene03_keeperJump() {
	const int x = scene03_keeperAni->pivotX();

	scene03_keeperAni->setStatic(ST_S03_704);
	scene03_keeperAni->setPos(x, scene03_nKolWalkY);

	MessageQueue *src = g_ngi->_currentScene->findMessageQueue(QU_S03_777);

	// guard: the original copies the queue without a test
	if (!src)
		return;

	MessageQueue *mq = new MessageQueue(src, 0, 0);

	game_setState(1, 1);
	scene03_keeperAni->startMovement(MV_S03_332, mq->_listId, -1);

	Movement *mov = scene03_keeperAni->currMovement();

	// guard: the movement of the original is not tested
	if (!mov)
		return;

	Movement *base = mov->_currMovement ? mov->_currMovement : mov;
	const int count = base->_phases.size();

	// guard: the original divides by the count without a test
	scene03_diveDir = count ? (g_ngi->_mouseVirtX - x) / count : 0;

	if (scene03_diveDir > 10)
		scene03_diveDir = 10;
	else if (scene03_diveDir < -10)
		scene03_diveDir = -10;
}

// the game variable of the setting with the name
int setting(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

} // End of anonymous namespace

// scene03_loadSettings (40E1C0)
void scene03_loadSettings(Scene *sc, GameVar *var) {
	scene03_nBallStartX = setting(var, "nBallStartX");
	scene03_nBallStartY = setting(var, "nBallStartY");
	scene03_nBallTestPhase = setting(var, "nBallTestPhase");
	scene03_nBallSwitchPhase = setting(var, "nBallSwitchPhase");
	scene03_nBallAfterTest = setting(var, "nBallAftertestZ");
	scene03_nBallAfterSwitch = setting(var, "nBallAfterswitchZ");
	scene03_nDestX1 = setting(var, "nDestX1");
	scene03_nDestX2 = setting(var, "nDestX2");
	scene03_nDestX3 = setting(var, "nDestX3");
	scene03_nCatchDx = setting(var, "nCatchDx");
	scene03_nCatchDy = setting(var, "nCatchDy");
	scene03_nKolJumpPhase1 = setting(var, "nKolJumpPhase1");
	scene03_nKolJumpPhase2 = setting(var, "nKolJumpPhase2");
	scene03_nKolJumpPhase3 = setting(var, "nKolJumpPhase3");
	scene03_nKolJumpPhase4 = setting(var, "nKolJumpPhase4");
	scene03_nKolCatchPhase = setting(var, "nKolCatchPhase");
	scene03_nKolWalkY = setting(var, "nKolWalkY");
	scene03_nMouseThreshold = setting(var, "nMouseThresholdDx");
	scene03_nFastMoveThreshold = setting(var, "nFastmoveThresholdDx");
	scene03_nMouseSpotX1 = setting(var, "nMouseSpotX1");
	scene03_nMouseSpotX2 = setting(var, "nMouseSpotX2");
	scene03_bKolFast = setting(var, "bKolFast");
	scene03_bKarbPreferHigh = setting(var, "bKarbPreferHigher");
}

// scene03_initScene (40E550)
void scene03_initScene(Scene *sc, int entrance) {
	scene03_ballAni = sc->findAniObjectById(ANI_S03_732, -1);
	scene03_karbAni = sc->findAniObjectById(ANI_S03_725, -1);
	scene03_keeperAni = sc->findAniObjectById(ANI_S03_702, -1);

	scene03_ballAni->setCurStatics(scene03_ballAni->getStatic(ST_S03_739));
	scene03_ballAni->setCurMovement(nullptr);

	scene03_shotCode = 1;
	scene03_shotResultVar = -1;
	scene03_catchMinX = 0;
	scene03_catchMaxX = 0;
	scene03_lastMouseX = 0;
	scene03_keeperX = 0;
	scene03_keeperTargetX = 0;
	scene03_diveDir = 0;
	scene03_ballInFlight = 0;

	scene03_chooseShot();

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);
}

// sceneHandler03 (40E0A0)
int sceneHandler03(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_gameState & 4)
			scene03_keeperJump();

		break;

	case kMsgUpdate:
		scene03_updateBall();

		if (g_gameState & 4) {
			scene03_moveKeeper();

			if (g_ngi->_mouseScreenPos.x != scene03_lastMouseX) {
				scene03_readMouse();
				scene03_lastMouseX = g_ngi->_mouseScreenPos.x;
			}
		} else if ((g_gameState & 1) && (g_gameSubState & 1)) {
			scene03_holdKeeperPos();
		}

		g_ngi->_behaviorManager->update();
		break;

	case MSG_SC03_762:
		scene03_startKick();
		break;

	case MSG_SC03_768:
		scene03_nextShot();
		break;

	case MSG_SC03_770:
		scene03_standUp();
		break;

	case MSG_SC03_771:
		scene03_shotResult();
		break;

	case MSG_SC03_2636:
		g_ngi->playSound(2838, 0);
		scene03_ballInFlight = 1;
		break;

	case MSG_SC03_2637:
		scene03_ballInFlight = 0;
		break;

	default:
		break;
	}

	return 0;
}

int scene03_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
