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
	ANI_S04_631 = 631,
	ANI_S04_646 = 646,
	ANI_S04_784 = 784,

	PIC_S04_812 = 812,
	PIC_S04_813 = 813,
	PIC_S04_814 = 814,

	ST_S04_633 = 633,
	ST_S04_636 = 636,
	ST_S04_657 = 657,
	ST_S04_658 = 658,
	ST_S04_786 = 786,
	ST_S04_799 = 799,
	ST_S04_2721 = 2721,
	ST_S04_2723 = 2723,

	MV_S04_632 = 632,
	MV_S04_634 = 634,
	MV_S04_647 = 647,
	MV_S04_652 = 652,
	MV_S04_785 = 785,
	MV_S04_800 = 800,
	MV_S04_806 = 806,
	MV_S04_807 = 807,
	MV_S04_808 = 808,
	MV_S04_809 = 809,
	MV_S04_810 = 810,
	MV_S04_811 = 811,
	MV_S04_2717 = 2717,
	MV_S04_2718 = 2718,
	MV_S04_2720 = 2720,
	MV_S04_2722 = 2722,

	QU_S04_815 = 815,
	QU_S04_817 = 817,
	QU_S04_818 = 818,
	QU_S04_2726 = 2726,
	QU_S04_3319 = 3319,
	QU_S04_3320 = 3320,
	QU_S04_3321 = 3321,

	MSG_SC04_803 = 803,
	MSG_SC04_2727 = 2727
};

const int kTrajectoryCount = 100;

// the globals of scene 04 (4778A8 to 477FC0)
AniObject *scene04_strikerAni;        // 4778A8
AniObject *scene04_keeperAni;         // 4778AC
AniObject *scene04_ballAni;           // 4778B0
PictureObject *scene04_leftPostPic;   // 4778B4
PictureObject *scene04_rightPostPic;  // 4778B8
PictureObject *scene04_crossbarPic;   // 4778BC
int scene04_nSlighStartPhase;         // 4778C0
int scene04_nSlighEndPhase;           // 4778C4
int scene04_nSlighMaxOfs;             // 4778C8
int scene04_nSlighAnchorX;            // 4778CC
int scene04_flag4778D0;               // 4778D0
int scene04_nMouseSensivityX;         // 4778D4
int scene04_nMouseSensivityY;         // 4778D8
int scene04_nShefAccelX;              // 4778DC
int scene04_kickDx;                   // 4778E0
int scene04_kickPower;                // 4778E4
int scene04_nMouseMaxSpeed;           // 4778E8
int scene04_var4778EC;                // 4778EC
int scene04_lastMouseX;               // 4778F0
int scene04_strikerSpeed;             // 4778F4
int scene04_nKarbBrainSpeed;          // 4778F8
int scene04_strikerX;                 // 4778FC
int scene04_strikerTargetX;           // 477900
int scene04_nShefWalkY;               // 477904
int scene04_nMouseThreshold;          // 477908
int scene04_nShefRunX1;               // 47790C
int scene04_nShefRunX2;               // 477910
int scene04_nShefRunX3;               // 477914
int scene04_nShefRunX4;               // 477918
int scene04_nShefRunPhases;           // 47791C
int scene04_nTrajectoryParamX;        // 477920
int scene04_nTrajectoryParamDX;       // 477924
int scene04_nTrajectoryParamNStart;   // 477928
int scene04_nTrajectoryParamY;        // 47792C
float scene04_fTrajectoryParam;       // 477930
int scene04_runX[kTrajectoryCount];   // 477934
int scene04_runY[kTrajectoryCount];   // 477AC4
// 477C54: the trajectory of the ball (x, y per phase), entry 100 aliases 477F74 in the original
int scene04_trajectory[kTrajectoryCount + 1][2];
int scene04_ballInFlight;             // 477F74
int scene04_nBallAfterTest;           // 477F78
int scene04_nBallAfterSwitch;         // 477F7C
int scene04_nBallLastPhase;           // 477F80
int scene04_nKarbWalkY;               // 477F84
int scene04_keeperTargetX;            // 477F88
int scene04_nKarbWalkEps;             // 477F8C
int scene04_nKarbPosX1;               // 477F90
int scene04_nKarbPosX2;               // 477F94
int scene04_nKarbPosX3;               // 477F98
int scene04_var477F9C;                // 477F9C
int scene04_nKarbCatchDx;             // 477FA0
int scene04_nKarbCatchY1;             // 477FA4
int scene04_nKarbCatchY2;             // 477FA8
int scene04_nFrameUY1;                // 477FAC
int scene04_nFrameUY2;                // 477FB0
int scene04_nKarbCatch1Startphase;    // 477FB4
int scene04_nKarbCatch2Startphase;    // 477FB8
int scene04_nKarbCatch3Startphase;    // 477FBC
int scene04_shotResultVar;            // 477FC0

// the movement is the position of the ani while it moves
Common::Point positionOf(AniObject *ani) {
	Movement *mov = ani->currMovement();

	if (mov)
		return Common::Point(mov->pivotX(), mov->pivotY());

	return Common::Point(ani->pivotX(), ani->pivotY());
}

// the id of the movement of the ani, 0 without one
int movementIdOf(AniObject *ani) {
	Movement *mov = ani->currMovement();

	return mov ? mov->_id : 0;
}

// the x where a post picture ends toward the goal mouth: its centre
int postEdge(PictureObject *post) {
	return post->pivotX() + post->getFullSize().x / 2;
}

// scene04_shotResult (40E660)
void scene04_shotResult() {
	if (scene04_shotResultVar == 0)
		profile_addScore(g_profile, 0, 1);
	else if (scene04_shotResultVar == 1)
		profile_addScore(g_profile, 1, 1);

	profile_useAmmo(g_profile, 0, 1);

	if (profile_getAmmo(g_profile, 0) >= 1) {
		runQueue(QU_S04_3321, 0);
		return;
	}

	game_setState(16, 0);

	if (profile_isLeading(g_profile, 0))
		runQueue(QU_S04_3319, 1);
	else
		runQueue(QU_S04_3320, 1);
}

// scene04_shotResultThunk (40F3D0)
void scene04_shotResultThunk() {
	scene04_shotResult();
}

// scene04_getRunMovement (40E6B0)
int scene04_getRunMovement() {
	const double left = scene04_nShefRunX1;
	const double right = scene04_nShefRunX2;
	const double x = scene04_strikerX;

	if (x < (right - left) * 0.3333333333333333 + left)
		return MV_S04_2718;

	if (x >= (right - left) * 0.6666666666666666 + left)
		return MV_S04_2720;

	return MV_S04_2717;
}

// scene04_walkStriker (40E720)
void scene04_walkStriker() {
	AniObject *striker = scene04_strikerAni;

	if (!striker->currMovement()) {
		const int staticsId = striker->getStaticsId();

		if (staticsId == ST_S04_799)
			striker->startMovement(MV_S04_800, 0, -1);
		else if (staticsId == ST_S04_2723)
			striker->startMovement(MV_S04_2722, 0, -1);
	}

	const int x = positionOf(striker).x;
	int target = scene04_strikerTargetX;

	if (scene04_strikerX != target) {
		scene04_strikerX = x;

		const int delta = target - x;

		if (delta > scene04_nMouseThreshold) {
			if (!striker->currMovement() || movementIdOf(striker) != MV_S04_2722) {
				striker->setStatic(ST_S04_2723);
				striker->setPos(x, scene04_nShefWalkY);
				striker->startMovement(MV_S04_2722, 0, -1);
				target = scene04_strikerTargetX;
			}
		} else if (delta < -scene04_nMouseThreshold) {
			if (!striker->currMovement() || movementIdOf(striker) != MV_S04_800) {
				striker->setStatic(ST_S04_799);
				striker->setPos(x, scene04_nShefWalkY);
				striker->startMovement(MV_S04_800, 0, -1);
				target = scene04_strikerTargetX;
			}
		}
	}

	if (!striker->currMovement())
		return;

	const int id = movementIdOf(striker);

	if (id == MV_S04_2722 && x >= target) {
		striker->setStatic(ST_S04_786);
		striker->setPos(scene04_strikerTargetX, scene04_nShefWalkY);
		scene04_strikerTargetX = scene04_strikerX;
	} else if (id == MV_S04_800 && x <= target) {
		striker->setStatic(ST_S04_2721);
		striker->setPos(scene04_strikerTargetX, scene04_nShefWalkY);
		scene04_strikerTargetX = scene04_strikerX;
	}
}

// scene04_runStriker (40E8E0)
void scene04_runStriker() {
	AniObject *striker = scene04_strikerAni;
	int speed = scene04_strikerSpeed;

	if (scene04_strikerX < scene04_strikerTargetX) {
		if (speed >= 0)
			speed += scene04_nShefAccelX;
		else
			speed = 0;

		scene04_strikerSpeed = speed;
	} else if (scene04_strikerX > scene04_strikerTargetX) {
		if (speed > 0)
			speed = 0;
		else
			speed -= scene04_nShefAccelX;

		scene04_strikerSpeed = speed;
	}

	scene04_strikerX += speed;

	// guard: the original reads the movement without a test
	if (!striker->currMovement())
		return;

	const Common::Point pos = positionOf(striker);
	int y = pos.y;

	if (scene04_getRunMovement() != movementIdOf(striker)) {
		Movement *old = striker->currMovement();
		const int frame = old->_curFrame;
		const int counter = old->_counter;

		Movement *next = striker->getMovement(scene04_getRunMovement());

		// guard: the original takes the movement of the id without a test
		if (next) {
			striker->setCurMovement(next);

			next->setCurFrame(frame);
			y = scene04_nShefWalkY + next->getMovementSize(0, frame).y;
			striker->setPos(pos.x, y);
			next->_counter = counter;
		}
	}

	const double span = scene04_nShefRunX2 - scene04_nShefRunX1;
	double t = (scene04_strikerX - scene04_nShefRunX1) / span;

	if (t > 1.0)
		t = 1.0;
	else if (t < 0.0)
		t = 0.0;

	Movement *mov = striker->currMovement();
	double phase;

	if (mov)
		phase = (double)mov->_curFrame / (double)scene04_nShefRunPhases;
	else
		phase = 0.0;

	const double x = ((double)(scene04_nShefRunX4 - scene04_nShefRunX3) * t + (double)scene04_nShefRunX3
		- ((double)scene04_nShefRunX1 + span * t)) * phase + (double)scene04_nShefRunX1 + span * t;

	striker->setPos((int)x, y);
}

// scene04_readMouse (40EAD0)
void scene04_readMouse() {
	int x = g_ngi->_mouseScreenPos.x;

	if (x > scene04_nShefRunX2)
		x = scene04_nShefRunX2;
	else if (x < scene04_nShefRunX1)
		x = scene04_nShefRunX1;

	const int delta = x - scene04_strikerX;

	if (!(g_gameState & 4) || delta > scene04_nMouseThreshold || delta < -scene04_nMouseThreshold)
		scene04_strikerTargetX = x;
}

// the queue of the ani from the run queue builder, the queue goes when it does not start
void runAniQueue(AniHandler &handler, MakeQueueStruct &mk) {
	MessageQueue *mq = handler.makeRunQueue(&mk);

	// guard: the original runs the queue without a test
	if (mq && !mq->run(mk.ani))
		delete mq;
}

// scene04_ballRebound (40EB20)
void scene04_ballRebound() {
	AniObject *ball = scene04_ballAni;
	const int x = ball->pivotX();
	const int y = ball->pivotY();

	scene04_ballInFlight = 0;
	ball->setStatic(ST_S04_657);
	ball->setPos(x, y);

	AniHandler handler;
	MakeQueueStruct mk;

	handler.attachObject(ANI_S04_646);

	mk.ani = ball;
	mk.staticsId2 = ST_S04_658;
	mk.movementId = MV_S04_652;
	mk.cycleCount = 1;
	mk.x1 = x >= 400 ? 850 : -50;
	mk.y1 = y >= scene04_keeperAni->pivotY() ? 300 : 0;
	mk.destZ = ball->_z;
	mk.flags = 78;

	runAniQueue(handler, mk);
}

// scene04_testBallHit (40EC70)
int scene04_testBallHit() {
	AniObject *ball = scene04_ballAni;
	AniObject *keeper = scene04_keeperAni;
	const int x = ball->pivotX();
	const int y = ball->pivotY();
	const int keeperX = keeper->pivotX();
	const int keeperY = keeper->pivotY();

	if ((y > scene04_nFrameUY1 && y <= scene04_nFrameUY2) || scene04_leftPostPic->hit(x, y) || scene04_rightPostPic->hit(x, y)) {
		scene04_ballRebound();
		scene04_keeperTargetX = -1;
		keeper->setStatic(ST_S04_636);
		runQueueByIdWithAni(keeper, QU_S04_815, 0);
		scene04_shotResultVar = 1;

		return 1;
	}

	if (x < keeperX - scene04_nKarbCatchDx || x > keeperX + scene04_nKarbCatchDx) {
		if (y > scene04_nFrameUY2 && x > postEdge(scene04_leftPostPic) && x < postEdge(scene04_rightPostPic)) {
			scene04_keeperTargetX = -1;
			keeper->setStatic(ST_S04_636);
			keeper->setPos(keeperX, scene04_nKarbWalkY);
			runQueueByIdWithAni(keeper, x < keeperX ? QU_S04_817 : QU_S04_818, 0);
			scene04_shotResultVar = 0;
			game_setState(1, 0);

			return 0;
		}
	} else if (y > scene04_nFrameUY2) {
		int frame;
		int sound;

		if (y <= keeperY + scene04_nKarbCatchY2) {
			keeper->setStatic(ST_S04_633);
			keeper->setPos(keeperX, scene04_nKarbWalkY);
			keeper->startMovement(x >= 400 ? MV_S04_809 : MV_S04_808, 0, -1);
			frame = scene04_nKarbCatch3Startphase;
			sound = 2856;
		} else if (y <= keeperY + scene04_nKarbCatchY1) {
			keeper->setStatic(ST_S04_633);
			keeper->setPos(keeperX, scene04_nKarbWalkY);
			keeper->startMovement(x >= 400 ? MV_S04_807 : MV_S04_806, 0, -1);
			frame = scene04_nKarbCatch2Startphase;
			sound = 2856;
		} else {
			keeper->setStatic(ST_S04_636);
			keeper->setPos(keeperX, scene04_nKarbWalkY);
			keeper->startMovement(x >= 400 ? MV_S04_811 : MV_S04_810, 0, -1);
			frame = scene04_nKarbCatch1Startphase;
			sound = 2855;
		}

		// guard: the movement of the original is not tested
		if (keeper->currMovement())
			keeper->currMovement()->setCurFrame(frame);

		g_ngi->playSound(sound, 0);
		scene04_keeperTargetX = -1;
		scene04_ballInFlight = 0;
		ball->stopMovement();
		ball->hide();

		runQueueByIdWithAni(keeper, QU_S04_815, 0);
		scene04_shotResultVar = 1;

		return 1;
	}

	keeper->setStatic(ST_S04_636);
	runQueueByIdWithAni(keeper, QU_S04_815, 0);
	scene04_shotResultVar = 1;
	game_setState(1, 0);

	return 0;
}

// scene04_updateKeeper (40EFB0)
void scene04_updateKeeper() {
	if (scene04_keeperTargetX == -1)
		return;

	AniObject *keeper = scene04_keeperAni;
	const int x = keeper->pivotX();
	Movement *mov = keeper->currMovement();
	const int id = mov ? mov->_id : 0;
	const int target = scene04_keeperTargetX;

	if ((mov && id == MV_S04_634 && x < target) || (mov && id == MV_S04_632 && x > target) || x == target) {
		scene04_keeperTargetX = -1;
		keeper->setStatic(ST_S04_633);
		keeper->setPos(x, scene04_nKarbWalkY);
	} else if (target < x - scene04_nKarbWalkEps) {
		if (!mov || id != MV_S04_634) {
			keeper->setStatic(ST_S04_633);
			keeper->setPos(x, scene04_nKarbWalkY);
			keeper->startMovement(MV_S04_634, 0, -1);
		}
	} else if (target > x + scene04_nKarbWalkEps) {
		if (!mov || id != MV_S04_632) {
			keeper->setStatic(ST_S04_633);
			keeper->setPos(x, scene04_nKarbWalkY);
			keeper->startMovement(MV_S04_632, 0, -1);
		}
	}
}

// scene04_updateBall (40F0D0)
void scene04_updateBall() {
	AniObject *ball = scene04_ballAni;

	// guard: the original reads the movement without a test
	if (!ball->currMovement())
		return;

	// the original reads the table at 477C5C: one entry after the phase
	const int index = ball->currMovement()->_curFrame + 1;

	if (index >= 0 && index <= kTrajectoryCount)
		ball->setPos(scene04_trajectory[index][0], scene04_trajectory[index][1]);

	const int frame = ball->currMovement()->_curFrame;

	if (scene04_nTrajectoryParamNStart == frame + 1) {
		if (!scene04_testBallHit())
			ball->_z = scene04_nBallAfterSwitch;
	} else if (frame == scene04_nBallLastPhase) {
		scene04_ballInFlight = 0;
		ball->stopMovement();
		ball->hide();
		g_ngi->playSound(2858, 0);
	}
}

// scene04_kick (40F170)
void scene04_kick() {
	AniObject *ball = scene04_ballAni;
	const int ballX = ball->pivotX();
	const double ballY = ball->pivotY();

	scene04_kickPower = 10;
	scene04_kickDx = scene04_strikerX - ballX;

	for (int i = 0; i < kTrajectoryCount; i++) {
		scene04_trajectory[i][0] = ballX - i * (scene04_kickDx / scene04_nTrajectoryParamX);

		const int p = scene04_nTrajectoryParamNStart;
		const int q = scene04_nTrajectoryParamDX;
		const int arc = q * (p * p * q - q * (p - i) * (p - i)) / scene04_nTrajectoryParamY;

		scene04_trajectory[i][1] = (int)(ballY - (double)arc * ((double)scene04_fTrajectoryParam * (double)scene04_kickPower / (double)scene04_nMouseMaxSpeed + 1.0));
	}

	scene04_ballInFlight = 1;
	ball->startMovement(MV_S04_647, 0, -1);

	MessageQueue *src = g_ngi->_currentScene->findMessageQueue(QU_S04_2726);

	// guard: the original copies the queue without a test
	if (src) {
		MessageQueue *mq = new MessageQueue(src, 0, 0);

		mq->run(scene04_strikerAni);
	}

	game_setState(1, 0);
}

// scene04_predictBallX (40F2D0)
void scene04_predictBallX() {
	const int x = scene04_ballAni->pivotX();
	const int predicted = x - scene04_nTrajectoryParamNStart * ((scene04_strikerX - x) / scene04_nTrajectoryParamX);

	if (predicted > postEdge(scene04_leftPostPic) && predicted < postEdge(scene04_rightPostPic))
		scene04_keeperTargetX = predicted;
}

// scene04_startRun (40F360)
void scene04_startRun() {
	scene04_strikerSpeed = 0;
	game_setState(4, 0);
	scene04_strikerAni->setStatic(ST_S04_786);
	scene04_strikerAni->setPos(scene04_strikerAni->pivotX(), scene04_nShefWalkY);
	scene04_strikerAni->startMovement(scene04_getRunMovement(), 0, -1);
}

// the game variable of the setting with the name
int setting(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

} // End of anonymous namespace

// scene04_loadSettings (40F4F0)
void scene04_loadSettings(Scene *sc, GameVar *var) {
	scene04_nSlighStartPhase = setting(var, "nSlighStartPhase");
	scene04_nSlighEndPhase = setting(var, "nSlighEndPhase");
	scene04_nSlighMaxOfs = setting(var, "nSlighMaxOfs");
	scene04_nSlighAnchorX = setting(var, "nSlighAnchorX");
	scene04_nMouseSensivityX = setting(var, "nMouseSensivityX");
	scene04_nMouseSensivityY = setting(var, "nMouseSensivityY");
	scene04_nMouseMaxSpeed = setting(var, "nMouseMaxSpeed");
	scene04_nShefAccelX = setting(var, "nShefAccelX");
	scene04_nTrajectoryParamX = setting(var, "nTrajectoryParamX");
	scene04_nTrajectoryParamY = setting(var, "nTrajectoryParamY");
	scene04_nTrajectoryParamDX = setting(var, "nTrajectoryParamDX");
	scene04_nTrajectoryParamNStart = setting(var, "nTrajectoryParamNStart");
	scene04_fTrajectoryParam = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fTrajectoryParamMaxheight"), "value");
	scene04_nBallAfterTest = setting(var, "nBallAftertestZ");
	scene04_nBallAfterSwitch = setting(var, "nBallAfterswitchZ");
	scene04_nBallLastPhase = setting(var, "nBallLastPhase");
	scene04_nKarbWalkY = setting(var, "nKarbWalkY");
	scene04_nKarbWalkEps = setting(var, "nKarbWalkEps");
	scene04_nKarbPosX1 = setting(var, "nKarbPosX1");
	scene04_nKarbPosX2 = setting(var, "nKarbPosX2");
	scene04_nKarbPosX3 = setting(var, "nKarbPosX3");
	scene04_nKarbCatchDx = setting(var, "nKarbCatchDx");
	scene04_nKarbCatchY1 = setting(var, "nKarbCatchY1");
	scene04_nKarbCatchY2 = setting(var, "nKarbCatchY2");
	scene04_nFrameUY1 = setting(var, "nFrameUY1");
	scene04_nFrameUY2 = setting(var, "nFrameUY2");
	scene04_nKarbCatch1Startphase = setting(var, "nKarbCatch1Startphase");
	scene04_nKarbCatch2Startphase = setting(var, "nKarbCatch2Startphase");
	scene04_nKarbCatch3Startphase = setting(var, "nKarbCatch3Startphase");
	scene04_nKarbBrainSpeed = setting(var, "nKarbBrainSpeed");
	scene04_nShefWalkY = setting(var, "nShefWalkY");
	scene04_nMouseThreshold = setting(var, "nMouseThresholdDx");
	scene04_nShefRunX1 = setting(var, "nShefRunX1");
	scene04_nShefRunX2 = setting(var, "nShefRunX2");
	scene04_nShefRunX3 = setting(var, "nShefRunX3");
	scene04_nShefRunX4 = setting(var, "nShefRunX4");
	scene04_nShefRunPhases = setting(var, "nShefRunPhases");
}

// scene04_initScene (40FAA0)
void scene04_initScene(Scene *sc, int entrance) {
	scene04_strikerAni = sc->findAniObjectById(ANI_S04_784, -1);
	scene04_keeperAni = sc->findAniObjectById(ANI_S04_631, -1);
	scene04_ballAni = sc->findAniObjectById(ANI_S04_646, -1);

	scene04_leftPostPic = sc->findPictureObjectById(PIC_S04_812, 0);
	scene04_leftPostPic->_flags &= 0xFFFB;
	scene04_rightPostPic = sc->findPictureObjectById(PIC_S04_813, 0);
	scene04_rightPostPic->_flags &= 0xFFFB;
	scene04_crossbarPic = sc->findPictureObjectById(PIC_S04_814, 0);
	scene04_crossbarPic->_flags &= 0xFFFB;

	scene04_flag4778D0 = 0;
	scene04_kickDx = 0;
	scene04_kickPower = 0;
	scene04_var4778EC = 0;
	scene04_lastMouseX = 0;
	scene04_ballInFlight = 0;
	scene04_keeperTargetX = -1;
	scene04_var477F9C = 2;
	scene04_strikerSpeed = 0;
	scene04_strikerX = 0;
	scene04_strikerTargetX = 0;
	scene04_shotResultVar = -1;

	Movement *run = scene04_strikerAni->getMovement(MV_S04_785);
	const int x = scene04_strikerAni->pivotX();
	const int y = scene04_strikerAni->pivotY();

	// guard: the original reads the movement without a test
	for (int i = 0; run && i < kTrajectoryCount; i++) {
		Movement *base = run->_currMovement ? run->_currMovement : run;

		if (i >= (int)base->_phases.size())
			break;

		scene04_runX[i] = x + run->getMovementSize(0, i).x;
		scene04_runY[i] = y + run->getMovementSize(0, i).y;
	}

	memset(scene04_trajectory, 0, sizeof(scene04_trajectory));

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);
}

// sceneHandler04 (40F420)
int sceneHandler04(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_gameState & 2)
			scene04_startRun();

		break;

	case kMsgUpdate:
		scene04_updateKeeper();

		if (g_gameState & 4) {
			scene04_readMouse();
			scene04_predictBallX();
			scene04_runStriker();
		} else if (g_gameState & 2) {
			scene04_walkStriker();
			scene04_predictBallX();

			if (g_ngi->_mouseScreenPos.x != scene04_lastMouseX) {
				scene04_readMouse();
				scene04_lastMouseX = g_ngi->_mouseScreenPos.x;
			}
		}

		if (scene04_ballInFlight)
			scene04_updateBall();

		g_ngi->_behaviorManager->update();
		break;

	case MSG_SC04_803:
		scene04_kick();
		break;

	case MSG_SC04_2727:
		scene04_shotResultThunk();
		break;

	default:
		break;
	}

	return 0;
}

// scene04_updateCursor (40F3E0)
int scene04_updateCursor() {
	updateCursorCommon();

	if (g_gameState & 4)
		g_ngi->_cursorId = 381;
	else if (g_gameState & 2)
		g_ngi->_cursorId = 381;

	return g_ngi->_cursorId;
}

} // End of namespace Pilot7

} // End of namespace NGI
