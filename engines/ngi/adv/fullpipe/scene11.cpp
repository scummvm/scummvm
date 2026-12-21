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

#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"


namespace NGI {

namespace Fullpipe {

void scene11_dudeSwingCallback(int *arg) {
	int oldarg = *arg;

	*arg = 45 - (int)(g_vars->scene11_swingAngle * -29.66666666666666);

	if (*arg < 1)
		*arg = 1;

	if (*arg > 90)
		*arg = 90;

	g_vars->scene11_swingAngleDiff = (g_vars->scene11_swingAngle - g_vars->scene11_swingOldAngle) * -490.0000000000001;
	g_vars->scene11_swingSpeed = g_vars->scene11_swingAngleDiff * 0.0042 + g_vars->scene11_swingSpeed - g_vars->scene11_swingInertia * (g_vars->scene11_swingAngleDiff * 0.0042 + g_vars->scene11_swingSpeed);
	g_vars->scene11_swingAngle = g_vars->scene11_swingSpeed * 0.0042 + g_vars->scene11_swingAngle;

	if (g_vars->scene11_swingAngle < -1.5) {
		g_vars->scene11_swingAngle = -1.5; //1.0004882812500000;
		g_vars->scene11_swingSpeed = 0.0;
		g_vars->scene11_swingAngleDiff = 0.0;
	}

	if (g_vars->scene11_swingAngle > 1.5) {
		g_vars->scene11_swingAngle = 1.5; //1.9990234375;
		g_vars->scene11_swingSpeed = 0.0;
		g_vars->scene11_swingAngleDiff = 0.0;
	}

	if (g_vars->scene11_swingMaxAngle == *arg && 0.0 != g_vars->scene11_swingSpeed && fabs(g_vars->scene11_swingSpeed) < 2.5) {
		g_vars->scene11_swingSpeed = 0.0;
		g_vars->scene11_swingAngleDiff = 0.0;
		g_vars->scene11_swingAngle = g_vars->scene11_swingOldAngle;
	}

	g_vars->scene11_swingCounter++;

	if (g_vars->scene11_arcadeIsOn) {
		if (g_vars->scene11_hintCounter <= 720) {
			g_vars->scene11_hintCounter++;

			if (g_vars->scene11_hintCounter == 720)
				g_vars->scene11_hint->_flags |= 4;
		}
	}

	if ((oldarg >= 45) != (*arg >= 45) && g_vars->scene11_arcadeIsOn) {
		if (oldarg >= *arg)
			g_ngi->playSound(SND_11_031, 0);
		else
			g_ngi->playSound(SND_11_020, 0);
	}
}

void scene11_setupMusic() {
	if (g_ngi->getStateId(sO_DudeHasJumped) == g_ngi->getStateValue(sO_DudeHasJumped, sO_Yes))
		g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_11"), "MUSIC2", 1);
}

void scene11_initScene(Scene *sc) {
	g_vars->scene11_swingie = sc->findAniObjectByCopy(ANI_SWINGER);
	g_vars->scene11_boots = sc->findAniObjectByCopy(ANI_BOOTS_11);
	g_vars->scene11_aniHandler.detachAllObjects();
	g_vars->scene11_dudeOnSwing = sc->findAniObjectByCopy(ANI_MAN11);
	g_vars->scene11_dudeOnSwing->_callback2 = scene11_dudeSwingCallback;
	g_vars->scene11_dudeOnSwing = sc->findAniObjectByCopy(ANI_KACHELI);
	g_vars->scene11_dudeOnSwing->_callback2 = scene11_dudeSwingCallback;
	g_vars->scene11_hint = sc->findPictureObjectById(PIC_SC11_HINT, 0);
	g_vars->scene11_hint->_flags &= 0xFFFB;

	g_vars->scene11_arcadeIsOn = false;
	g_vars->scene11_scrollIsEnabled = false;
	g_vars->scene11_scrollIsMaximized = false;
	g_vars->scene11_hintCounter = 0;
	g_vars->scene11_swingieScreenEdge = 0;
	g_vars->scene11_crySound = 0;
	g_vars->scene11_swingAngle = 0.0;
	g_vars->scene11_swingOldAngle = 0.0;
	g_vars->scene11_swingSpeed = 0.0;
	g_vars->scene11_swingAngleDiff = 0.0;
	g_vars->scene11_swingInertia = 0.01; //1.9849218750000000;
	g_vars->scene11_swingCounter = 0;
	g_vars->scene11_swingCounterPrevTurn = 0;
	g_vars->scene11_swingDirection = 0;
	g_vars->scene11_swingDirectionPrevTurn = 0;

	Scene *oldsc = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;

	int swingie = g_ngi->getStateId(sO_Swingie);

	if (swingie == g_ngi->getStateValue(sO_Swingie, sO_IsSwinging)
		|| swingie == g_ngi->getStateValue(sO_Swingie, sO_IsSwingingWithBoot)) {
		g_vars->scene11_swingIsSwinging = true;
		g_vars->scene11_swingieStands = false;

		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing1, 1);
		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing2, 1);
		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing3, 0);
		getCurrSceneSc2MotionController()->replaceNodeX(805, 905);
		getSc2MctlCompoundBySceneId(sc->_sceneId)->replaceNodeX(303, 353);
	} else if (swingie == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInBoots)
				|| swingie == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInCorner)) {
		g_vars->scene11_swingIsSwinging = false;
		g_vars->scene11_swingieStands = true;

		g_vars->scene11_swingie->setStatic(ST_SWR_STAND3);

		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing1, 0);
		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing2, 1);
		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing3, 0);
		getCurrSceneSc2MotionController()->replaceNodeX(905, 805);
	} else {
		g_vars->scene11_swingIsSwinging = false;
		g_vars->scene11_swingieStands = false;

		if (swingie == g_ngi->getStateValue(sO_Swingie, sO_IsSitting)) {
			g_vars->scene11_swingie->setCurMovement(nullptr);
			g_vars->scene11_swingie->setCurStatics(g_vars->scene11_swingie->getStatic(ST_SWR_SIT));
			g_vars->scene11_swingie->setPos(144, 389);

			getCurrSceneSc2MotionController()->lockLink(sO_CloseThing1, 0);
			getCurrSceneSc2MotionController()->lockLink(sO_CloseThing2, 0);
			getCurrSceneSc2MotionController()->lockLink(sO_CloseThing3, 1);
		} else {
			g_vars->scene11_swingie->setCurMovement(nullptr);
			g_vars->scene11_swingie->setCurStatics(g_vars->scene11_swingie->getStatic(ST_SWR_SITBALD));
			g_vars->scene11_swingie->setPos(144, 415);

			getCurrSceneSc2MotionController()->lockLink(sO_CloseThing1, 0);
			getCurrSceneSc2MotionController()->lockLink(sO_CloseThing2, 0);
			getCurrSceneSc2MotionController()->lockLink(sO_CloseThing3, 1);
		}
	}

	if (!g_vars->scene11_swingIsSwinging) {
		g_vars->scene11_dudeOnSwing->setStatic(ST_KCH_STATIC);
		g_vars->scene11_dudeOnSwing->setPos(691, 371);
		g_vars->scene11_dudeOnSwing->_z = 20;

		g_vars->scene11_dudeOnSwing->_flags |= 4;
	}

	g_ngi->_currentScene = oldsc;

	g_ngi->initArcadeKeys("SC_11");
	g_ngi->setArcadeOverlay(PIC_CSR_ARCADE5);
}

void sceneHandler11_restartMan() {
	runQueueByIdWithAni(nullptr, QU_SC11_RESTARTMAN, 1);

	getGameLoaderInteractionController()->enable();
	getCurrSceneSc2MotionController()->activate();

	g_vars->scene11_scrollIsEnabled = false;
}

void sceneHandler11_hitMan() {
	if (g_ngi->_aniMan->pivotX() > 345 && g_ngi->_aniMan->pivotX() < 355) {
		g_ngi->_aniMan->setStatic(ST_MAN_RIGHT);

		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC11_MANFALL), 0, 0);

		mq->setFlags(mq->getFlags() | 1);
		if (!mq->run(g_ngi->_aniMan))
			delete mq;

		getCurrSceneSc2MotionController()->replaceNodeX(353, 303);
	}
}

int scene11_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_vars->scene11_arcadeIsOn) {
		if (g_ngi->_cursorId != PIC_CSR_DEFAULT_INV && g_ngi->_cursorId != PIC_CSR_ITN_INV)
			g_ngi->_cursorId = -1;
	} else if (g_vars->scene11_swingie == g_ngi->_objectAtCursor && g_ngi->_inventory2->getSelectedItemId() == ANI_INV_BOOT)
		g_ngi->_cursorId = PIC_CSR_ITN_INV;

	return g_ngi->_cursorId;
}

int sceneHandler11_updateScreenCallback() {
	int res = g_ngi->drawArcadeOverlay(g_vars->scene11_arcadeIsOn);

	if (!res)
		g_ngi->_updateScreenCallback = nullptr;

	return res;
}

void sceneHandler11_manToSwing() {
	debugC(1, kDebugSceneLogic, "sceneHandler11_manToSwing()");

	g_vars->scene11_arcadeIsOn = true;

	getCurrSceneSc2MotionController()->deactivate();
	getGameLoaderInteractionController()->disable();

	g_ngi->_aniMan2->hide();

	g_vars->scene11_swingCounter = 0;
	g_vars->scene11_swingInertia = 0.01; //1.9849218;

	g_vars->scene11_dudeOnSwing->_flags &= 0xFFFB;
	g_vars->scene11_dudeOnSwing = g_ngi->_currentScene->findAniObjectByCopy(ANI_MAN11);
	g_vars->scene11_dudeOnSwing->setCurStatics(g_vars->scene11_dudeOnSwing->getStatic(ST_MAN11_EMPTY));
	g_vars->scene11_dudeOnSwing->setCurMovement(nullptr);
	g_vars->scene11_dudeOnSwing->show1(690, 215, MV_MAN11_SWING_0, 0);
	g_vars->scene11_dudeOnSwing->_z = 20;
	g_vars->scene11_dudeOnSwing->startMovement(MV_MAN11_SWING_0, 0, -1);
	g_vars->scene11_dudeOnSwing->currMovement()->setCurFrame(45);

	g_vars->scene11_aniHandler.attachObject(g_ngi->_aniMan->_id);

	g_ngi->_currentScene->_x = 1400 - g_ngi->_sceneRect.right;

	g_vars->scene11_scrollIsEnabled = true;
	g_ngi->_updateScreenCallback = sceneHandler11_updateScreenCallback;
}

void sceneHandler11_putABoot() {
	if (g_vars->scene11_boots->_flags & 4) {
		if (g_vars->scene11_boots->currStatics()->_id == ST_BTS11_ONE)
			runQueueByIdWithAni(nullptr, QU_SC11_PUTBOOT2, 1);
	} else {
		runQueueByIdWithAni(nullptr, QU_SC11_PUTBOOT1, 1);
	}
}

void sceneHandler11_putBoot() {
	if (abs(353 - g_ngi->_aniMan->pivotX()) > 1 || abs(498 - g_ngi->_aniMan->pivotY()) > 1
		|| g_ngi->_aniMan->currMovement() || g_ngi->_aniMan->currStatics()->_id != ST_MAN_RIGHT) {
		MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, 353, 498, 1, ST_MAN_RIGHT);

		if (mq) {
			Command *ex = new Command(0, kCmdMessage, MSG_SC11_PUTBOOT, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 3;

			mq->addCommandToEnd(ex);

			postExCommand(g_ngi->_aniMan->_id, 2, 353, 498, 0, -1);
		}
	} else {
		sceneHandler11_putABoot();
	}
}

void sceneHandler11_showSwing() {
	g_vars->scene11_dudeOnSwing = g_ngi->_currentScene->findAniObjectByCopy(ANI_KACHELI);
	g_vars->scene11_dudeOnSwing->setCurStatics(g_vars->scene11_dudeOnSwing->getStatic(ST_KCH_0));
	g_vars->scene11_dudeOnSwing->setCurMovement(nullptr);
	g_vars->scene11_dudeOnSwing->show1(691, 371, MV_KCH_START, 0);
	g_vars->scene11_dudeOnSwing->_z = 20;
}

void sceneHandler11_jumpFromSwing() {
	g_vars->scene11_arcadeIsOn = false;
	g_vars->scene11_hint->_flags &= 0xFFFB;
	g_vars->scene11_scrollIsEnabled = false;

	getCurrSceneSc2MotionController()->activate();
	getGameLoaderInteractionController()->enable();

	g_vars->scene11_swingOldAngle = 0.0;
	g_vars->scene11_swingAngleDiff = 0.0;
	g_vars->scene11_swingSpeed = 0.0;
	g_vars->scene11_swingAngle = 0.0;

	g_vars->scene11_dudeOnSwing = g_ngi->_currentScene->findAniObjectByCopy(ANI_MAN11);
	g_vars->scene11_dudeOnSwing->_flags &= 0xFFFB;
	g_vars->scene11_dudeOnSwing = g_ngi->_currentScene->findAniObjectByCopy(ANI_KACHELI);
	g_vars->scene11_dudeOnSwing->setStatic(ST_KCH_STATIC);
	g_vars->scene11_dudeOnSwing->setPos(691, 371);
	g_vars->scene11_dudeOnSwing->_z = 20;
	g_vars->scene11_dudeOnSwing->_flags |= 4;

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	Command *ex = new Command(g_ngi->_aniMan->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);
	ex->_z = 256;
	ex->_messageNum = 0;
	ex->_excFlags |= 3;
	mq->addCommandToEnd(ex);
	mq->setFlags(mq->getFlags() | 1);

	g_ngi->_globalMessageQueueList->addMessageQueue(mq);

	g_ngi->_aniMan->_flags |= 0x104;
	g_ngi->_aniMan->setStatic(ST_MAN11_SWING);
	g_ngi->_aniMan->setPos(685, 373);
	g_ngi->_aniMan->startMovement(MV_MAN11_JUMPFROMSWING, mq->_listId, -1);

	g_ngi->_aniMan2 = g_ngi->_aniMan;
}

void sceneHandler11_swing0() {
	debugC(1, kDebugSceneLogic, "sceneHandler11_swing0()");

	int phase = g_vars->scene11_dudeOnSwing->currMovement()->_curFrame;
	g_vars->scene11_dudeOnSwing->setCurStatics(g_vars->scene11_dudeOnSwing->getStatic(ST_MAN11_EMPTY));
	g_vars->scene11_dudeOnSwing->setCurMovement(nullptr);
	g_vars->scene11_dudeOnSwing->show1(690, 215, MV_MAN11_SWING_0, 0);
	g_vars->scene11_dudeOnSwing->startMovement(MV_MAN11_SWING_0, 0, -1);
	g_vars->scene11_dudeOnSwing->currMovement()->setCurFrame(phase);

	g_vars->scene11_swingDirection = 0;
	g_vars->scene11_swingMaxAngle = 45;
	g_vars->scene11_swingOldAngle = 0.0;
}

void sceneHandler11_swing1() {
	debugC(1, kDebugSceneLogic, "sceneHandler11_swing1()");

	int phase = g_vars->scene11_dudeOnSwing->currMovement()->_curFrame;
	g_vars->scene11_dudeOnSwing->setCurStatics(g_vars->scene11_dudeOnSwing->getStatic(ST_MAN11_EMPTY));
	g_vars->scene11_dudeOnSwing->setCurMovement(nullptr);
	g_vars->scene11_dudeOnSwing->show1(690, 215, MV_MAN11_SWING_1, 0);
	g_vars->scene11_dudeOnSwing->startMovement(MV_MAN11_SWING_1, 0, -1);
	g_vars->scene11_dudeOnSwing->currMovement()->setCurFrame(phase);

	g_vars->scene11_swingDirection = 1;
	g_vars->scene11_swingMaxAngle = 42;
	g_vars->scene11_swingOldAngle = -(fabs(g_vars->scene11_swingAngle) * 0.075 + 0.12);
}

void sceneHandler11_swing2() {
	debugC(1, kDebugSceneLogic, "sceneHandler11_swing2()");

	int phase = g_vars->scene11_dudeOnSwing->currMovement()->_curFrame;
	g_vars->scene11_dudeOnSwing->setCurStatics(g_vars->scene11_dudeOnSwing->getStatic(ST_MAN11_EMPTY));
	g_vars->scene11_dudeOnSwing->setCurMovement(nullptr);
	g_vars->scene11_dudeOnSwing->show1(690, 215, MV_MAN11_SWING_2, 0);
	g_vars->scene11_dudeOnSwing->startMovement(MV_MAN11_SWING_2, 0, -1);
	g_vars->scene11_dudeOnSwing->currMovement()->setCurFrame(phase);

	g_vars->scene11_swingDirection = 2;
	g_vars->scene11_swingMaxAngle = 48;
	g_vars->scene11_swingOldAngle = fabs(g_vars->scene11_swingAngle) * 0.075 + 0.12;
}

void sceneHandler11_emptySwing() {
	int phase = g_vars->scene11_dudeOnSwing->currMovement()->_curFrame;
	if (g_vars->scene11_swingDirection)
		sceneHandler11_swing0();

	g_vars->scene11_dudeOnSwing->stopMovement();
	g_vars->scene11_dudeOnSwing->hide();
	g_vars->scene11_dudeOnSwing = g_ngi->_currentScene->findAniObjectByCopy(ANI_KACHELI);
	g_vars->scene11_dudeOnSwing->show1(-1, -1, -1, 0);
	g_vars->scene11_dudeOnSwing->setStatic(ST_KCH_EMPTY);
	g_vars->scene11_dudeOnSwing->startMovement(MV_KCH_MOVE2, 0, -1);
	g_vars->scene11_dudeOnSwing->currMovement()->setCurFrame(phase);

	g_vars->scene11_swingInertia = 0.03; //1.9881250;
}

void sceneHandler11_jumpHitAndWin() {
	MakeQueueStruct mkQueue;

	sceneHandler11_emptySwing();

	g_ngi->_aniMan->show1(690 - (int)(sin(g_vars->scene11_swingAngle) * -267.0), 215 - (int)(cos(g_vars->scene11_swingAngle) * -267.0),
						  MV_MAN11_JUMPHIT, 0);
	g_ngi->_aniMan->_z = 10;

	mkQueue.destZ = 10;
	mkQueue.ani = g_ngi->_aniMan;
	mkQueue.staticsId2 = ST_MAN_1PIX;
	mkQueue.x1 = 1400;
	mkQueue.y1 = 0;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 66;
	mkQueue.movementId = MV_MAN11_JUMPHIT;

	MessageQueue *mq = g_vars->scene11_aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		g_vars->scene11_crySound = SND_11_024;
		Command *ex = new Command(ANI_MAN, kCmdSetAniQueue, 36, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = -1;
		ex->_excFlags = 2;

		mq->addCommandToEnd(ex);

		ex = new Command(SC_11, kCmdMessage, kMsgPreloadScene, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = TrubaRight;
		ex->_excFlags = 3;

		mq->addCommandToEnd(ex);

		if (!mq->run(g_ngi->_aniMan))
			delete mq;


		if (g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInCorner))
			g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsSitting));

		g_ngi->setState(sO_DudeHasJumped, g_ngi->getStateValue(sO_DudeHasJumped, sO_Yes));
	}
}

void sceneHandler11_jumpOver(double angle) {
	MakeQueueStruct mkQueue;

	sceneHandler11_emptySwing();

	g_ngi->_aniMan->show1(690 - (int)(sin(g_vars->scene11_swingAngle) * -267.0), 215 - (int)(cos(g_vars->scene11_swingAngle) * -267.0),
						  MV_MAN11_JUMPOVER, 0);
	g_ngi->_aniMan->_z = 0;

	mkQueue.staticsId2 = ST_MAN_1PIX;
	mkQueue.ani = g_ngi->_aniMan;
	mkQueue.x1 = 1163;
	mkQueue.y1 = 837 - (int)(angle * 153.0);
	mkQueue.destZ = 0;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_MAN11_JUMPOVER;

	MessageQueue *mq = g_vars->scene11_aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		g_vars->scene11_crySound = SND_11_022;

		Command *ex = new Command(0, kCmdMessage, MSG_SC11_RESTARTMAN, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags = 2;

		mq->addCommandToEnd(ex);

		if (!mq->run(g_ngi->_aniMan))
			delete mq;
	}
}

void sceneHandler11_jumpHit(double angle) {
	MakeQueueStruct mkQueue;

	sceneHandler11_emptySwing();

	if (angle >= 0.0) {
		if (angle > 1.0)
			angle = 1.0;
	} else {
		angle = 0.0;
	}

	g_ngi->_aniMan->show1(690 - (int)(sin(g_vars->scene11_swingAngle) * -267.0), 215 - (int)(cos(g_vars->scene11_swingAngle) * -267.0),
						  MV_MAN11_JUMPOVER, 0);
	g_ngi->_aniMan->_z = 0;

	mkQueue.staticsId2 = ST_MAN_1PIX;
	mkQueue.ani = g_ngi->_aniMan;
	mkQueue.x1 = 1017 - (int)(angle * -214.0);
	mkQueue.y1 = 700;
	mkQueue.destZ = 0;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_MAN11_JUMPHIT;

	MessageQueue *mq = g_vars->scene11_aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		g_vars->scene11_crySound = SND_11_022;

		Command *ex = new Command(0, kCmdMessage, MSG_SC11_RESTARTMAN, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags = 2;

		mq->addCommandToEnd(ex);

		if (!mq->run(g_ngi->_aniMan))
			delete mq;

	}
}

void sceneHandler11_swingLogic() {
	if (g_vars->scene11_dudeOnSwing->currMovement()) {
		int ph = g_vars->scene11_dudeOnSwing->currMovement()->_curFrame;
		if (ph > 53 && ph < 90) {
			if (ph < 70 && g_vars->scene11_swingSpeed >= 22.0) {
				sceneHandler11_jumpOver((double)ph * 0.01428571428571429);  // = 1 / 70
			} else if (ph <= 80 && g_vars->scene11_swingSpeed >= 22.0) {
				sceneHandler11_jumpHitAndWin();
			} else {
				sceneHandler11_jumpHit((double)ph * g_vars->scene11_swingSpeed * 0.0006493506493506494); // = 1/1540
			}

			g_vars->scene11_arcadeIsOn = false;
			g_vars->scene11_hint->_flags &= 0xFFFB;
			return;
		}

		if (ph > 38 && ph < 53 && fabs(g_vars->scene11_swingSpeed) <= 5.0)
			sceneHandler11_jumpFromSwing();
	}
}

void sceneHandler11_setSwingDirection() {
	if (g_vars->scene11_swingDirection == 2)
		g_vars->scene11_swingDirectionPrevTurn = 1;
	else if (g_vars->scene11_swingDirection == 1)
		g_vars->scene11_swingDirectionPrevTurn = 2;
	else
		g_vars->scene11_swingDirectionPrevTurn = (g_vars->scene11_dudeOnSwing->currMovement()->_curFrame <= 45 ? 1 : 0) + 1;
}

void sceneHandler11_swingieSit() {
	if (g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInBoots)) {
		g_vars->scene11_swingIsSwinging = false;
		g_vars->scene11_swingieStands = false;

		g_vars->scene11_swingie->setStatic(ST_SWR_SIT);
		g_vars->scene11_swingie->setPos(144, 389);

		g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsSitting));

		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing1, 0);
		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing2, 0);
		getCurrSceneSc2MotionController()->lockLink(sO_CloseThing3, 1);
	}
}

void sceneHandler11_doSwingerJumpdown() {
	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SWR_JUMPDOWN), 0, 0);

	mq->setFlags(mq->getFlags() | 1);

	if (!mq->run(g_vars->scene11_swingie))
		delete mq;

	g_vars->scene11_swingIsSwinging = false;
	g_vars->scene11_swingieStands = true;
	g_vars->scene11_swingieScreenEdge = g_ngi->_sceneRect.left;

	getCurrSceneSc2MotionController()->lockLink(sO_CloseThing1, 0);
	getCurrSceneSc2MotionController()->lockLink(sO_CloseThing2, 1);
	getCurrSceneSc2MotionController()->lockLink(sO_CloseThing3, 0);

	getCurrSceneSc2MotionController()->replaceNodeX(905, 805);
}

void sceneHandler11_winArcade() {
	if (g_vars->scene11_arcadeIsOn) {
		g_vars->scene11_arcadeIsOn = false;

		sceneHandler11_emptySwing();

		g_ngi->_gameLoader->preloadScene(SC_11, TrubaRight);
	}
}

int sceneHandler11(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_CMN_WINARCADE:
		sceneHandler11_winArcade();
		break;

	case MSG_SC11_SITSWINGER:
		if (g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInBoots)
				|| g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInCorner)) {
			g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsSitting));
		}
		break;

	case MSG_SC11_MANCRY:
		g_ngi->playSound(g_vars->scene11_crySound, 0);

		g_vars->scene11_crySound = 0;
		break;

	case MSG_SC11_RESTARTMAN:
		sceneHandler11_restartMan();
		break;

	case MSG_SC11_HITMAN:
		sceneHandler11_hitMan();
		break;

	case MSG_SC11_MANTOSWING:
		sceneHandler11_manToSwing();
		break;

	case MSG_SC11_PUTBOOT:
		sceneHandler11_putBoot();
		break;

	case MSG_SC11_SHOWSWING:
		sceneHandler11_showSwing();
		break;

	case kMsgRButtonDown:
		if (g_vars->scene11_arcadeIsOn) {
			sceneHandler11_swingLogic();
		}
		break;

	case kMsgUpdate:
		{
			int res = 0;

			if (g_ngi->_aniMan2) {
				int x, y;
				x = g_ngi->_aniMan2->pivotX();
				y = g_ngi->_aniMan2->pivotY();

				g_vars->scene11_dudeX = x;
				g_vars->scene11_dudeY = y;

				if (g_vars->scene11_scrollIsEnabled) {
					if (x > g_ngi->_sceneRect.right - 200)
						g_ngi->_sceneRect.translate(x - g_ngi->_sceneRect.right + 200, 0);
				} else if (g_vars->scene11_scrollIsMaximized) {
					g_ngi->_currentScene->_x = g_ngi->_sceneWidth - x;

					if (g_vars->scene11_dudeX < 910)
						g_vars->scene11_scrollIsMaximized = false;
				} else {
					if (x < g_ngi->_sceneRect.left + 200)
						g_ngi->_currentScene->_x = x - g_ngi->_sceneRect.left - 300;
					else if (x > g_ngi->_sceneRect.right - 200)
						g_ngi->_currentScene->_x = x - g_ngi->_sceneRect.right + 300;

					if (y < g_ngi->_sceneRect.top + 200)
						g_ngi->_currentScene->_y = y - g_ngi->_sceneRect.top - 300;
					if (y > g_ngi->_sceneRect.bottom - 300)
						g_ngi->_currentScene->_y = y - g_ngi->_sceneRect.bottom + 300;

					if (x >= 940)
						g_vars->scene11_scrollIsMaximized = true;

					g_ngi->sceneAutoScrolling();
				}
				res = 1;
			}

			if (g_vars->scene11_swingieStands) {
				if (g_ngi->_sceneRect.left >= 534 && g_vars->scene11_swingieScreenEdge < 534)
						sceneHandler11_swingieSit();

				g_vars->scene11_swingieScreenEdge = g_ngi->_sceneRect.left;
			}

			if (g_vars->scene11_arcadeIsOn) {
				if (g_vars->scene11_swingCounterPrevTurn > 0 && g_vars->scene11_swingCounter - g_vars->scene11_swingCounterPrevTurn > 72) {
					sceneHandler11_swing0();
					g_vars->scene11_swingDirectionPrevTurn = 0;
					g_vars->scene11_swingCounterPrevTurn = 0;
				}
			}

			if (g_vars->scene11_arcadeIsOn) {
				if (g_vars->scene11_swingDirection != g_vars->scene11_swingDirectionPrevTurn
					&& g_vars->scene11_swingCounterPrevTurn > 0 && g_vars->scene11_swingCounter - g_vars->scene11_swingCounterPrevTurn > 2) {

					if (g_vars->scene11_swingDirectionPrevTurn == 1) {
						if (g_vars->scene11_swingDirection == 0)
							sceneHandler11_swing1();
						else
							sceneHandler11_swing0();
					} else if (g_vars->scene11_swingDirectionPrevTurn == 2) {
						if (g_vars->scene11_swingDirection == 0)
							sceneHandler11_swing2();
						else
							sceneHandler11_swing0();
					}

					g_vars->scene11_swingCounterPrevTurn = g_vars->scene11_swingCounter;
				}
			}

			if (!g_vars->scene11_arcadeIsOn && !g_vars->scene11_swingIsSwinging) {
				if (g_vars->scene11_swingSpeed == 0.0
					&& g_vars->scene11_dudeOnSwing->currMovement() && g_vars->scene11_dudeOnSwing->currMovement()->_curFrame == 45) {
					g_vars->scene11_dudeOnSwing->setStatic(ST_KCH_STATIC);
				}
			}

			if (!g_vars->scene11_arcadeIsOn && g_vars->scene11_swingIsSwinging) {
				if (!g_vars->scene11_swingie->currMovement()) {
					if ((g_vars->scene11_boots->_flags & 4) && g_vars->scene11_boots->currStatics()->_id == ST_BTS11_2)
						sceneHandler11_doSwingerJumpdown();
					else
						g_vars->scene11_swingie->startMovement(MV_SWR_SWING, 0, -1);
				}
			}

			g_ngi->_behaviorManager->update();
			g_ngi->startSceneTrack();
			return res;
		}
		break;

	case kMsgLButtonDown:
		if (g_vars->scene11_swingIsSwinging) {
			if (g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y) == g_vars->scene11_swingie
				&& cmd->_param == ANI_INV_BOOT)
				sceneHandler11_putBoot();
		} else {
			if (!g_vars->scene11_arcadeIsOn)
				goto LABEL_69;

			sceneHandler11_setSwingDirection();

			g_vars->scene11_swingCounterPrevTurn = g_vars->scene11_swingCounter;
		}

		if (!g_vars->scene11_arcadeIsOn) {
		LABEL_69:
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(cmd);

						break;
					}
				}
			}
			break;
		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
