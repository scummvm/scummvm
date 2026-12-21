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

#include "ngi/objects.h"
#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/gfx.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/statics.h"
#include "ngi/scene.h"
#include "ngi/messages.h"
#include "ngi/gameloader.h"
#include "ngi/behavior.h"
#include "ngi/interaction.h"

namespace NGI {

namespace Fullpipe {

void scene06_initMumsy() {
	g_vars->scene06_mumsyJumpFw = g_ngi->_behaviorManager->getAniQueue(g_vars->scene06_mumsy, ST_MOM_STANDS, QU_MOM_JUMPFW);
	g_vars->scene06_mumsyJumpBk = g_ngi->_behaviorManager->getAniQueue(g_vars->scene06_mumsy, ST_MOM_STANDS, QU_MOM_JUMPBK);
	g_vars->scene06_mumsyJumpFwPercent = g_vars->scene06_mumsyJumpFw->_percent;
	g_vars->scene06_mumsyJumpBkPercent = g_vars->scene06_mumsyJumpBk->_percent;
}

int scene06_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_vars->scene06_arcadeEnabled) {
		if (g_vars->scene06_aimingBall) {
			g_ngi->_cursorId = PIC_CSR_ARCADE2_D;

			return PIC_CSR_ARCADE2_D;
		}
		if (g_ngi->_aniMan == g_ngi->_objectAtCursor) {
			if (g_ngi->_aniMan->currStatics()->_id == ST_MAN6_BALL && g_ngi->_cursorId == PIC_CSR_DEFAULT) {
				g_ngi->_cursorId = PIC_CSR_ITN;

				return PIC_CSR_ITN;
			}
		} else if (g_ngi->_objectAtCursor && g_ngi->_objectAtCursor == g_vars->scene06_currentBall
					&& g_ngi->_cursorId == PIC_CSR_DEFAULT) {
			g_ngi->_cursorId = PIC_CSR_ITN;
		}
	}

	return g_ngi->_cursorId;
}

void sceneHandler06_setExits(Scene *sc) {
	MotionController *mc = getSc2MctlCompoundBySceneId(sc->_sceneId);

	mc->lockLink(sO_CloseThing, (g_ngi->getStateId(sO_BigMumsy) != g_ngi->getStateValue(sO_BigMumsy, sO_IsGone)));
	mc->lockLink(sO_CloseThing2, g_vars->scene06_arcadeEnabled);
}

void sceneHandler06_winArcade() {
	g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsGone));

	if (g_ngi->getStateId(sO_ClockAxis) == g_ngi->getStateValue(sO_ClockAxis, sO_IsNotAvailable))
		g_ngi->setState(sO_ClockAxis, g_ngi->getStateValue(sO_ClockAxis, sO_WithoutHandle));

	if (g_vars->scene06_arcadeEnabled) {
		g_ngi->_aniMan->_callback2 = nullptr; // Really NULL

		g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

		if (g_vars->scene06_someBall) {
			g_vars->scene06_someBall->_flags &= 0xFFFB;

			g_vars->scene06_balls.push_back(g_vars->scene06_someBall);

			g_vars->scene06_someBall = nullptr;
		}

		if (g_vars->scene06_flyingBall) {
			g_vars->scene06_flyingBall->_flags &= 0xFFFB;

			g_vars->scene06_balls.push_back(g_vars->scene06_flyingBall);

			g_vars->scene06_flyingBall = nullptr;
		}

		if (g_vars->scene06_ballInHands) {
			g_vars->scene06_ballInHands->_flags &= 0xFFFB;

			g_vars->scene06_balls.push_back(g_vars->scene06_ballInHands);

			g_vars->scene06_ballInHands = nullptr;
		}

		g_vars->scene06_arcadeEnabled = false;
		g_vars->scene06_aimingBall = false;
	}

	g_vars->scene06_mumsy->_flags &= 0xFFFB;

	sceneHandler06_setExits(g_ngi->_currentScene);

	getCurrSceneSc2MotionController()->activate();
	getGameLoaderInteractionController()->enable();
}

void sceneHandler06_enableDrops() {
	runQueue(QU_SC6_DROPS, 0);

	g_vars->scene06_mumsy->setStatic(ST_MOM_SITS);
	g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsPlaying));

	runQueue(QU_MOM_STANDUP, 1);

	g_vars->scene06_arcadeEnabled = true;
	g_vars->scene06_numBallsGiven = 0;
	g_vars->scene06_mumsyPos = 0;
	g_vars->scene06_mumsyNumBalls = 0;
	g_vars->scene06_mumsyGotBall = false;

	sceneHandler06_setExits(g_ngi->_currentScene);
}

void sceneHandler06_mumsyBallTake() {
	int momAni = 0;

	switch (g_vars->scene06_mumsyNumBalls) {
	case 1:
		momAni = MV_MOM_TAKE1;
		break;
	case 2:
		momAni = MV_MOM_TAKE2;
		break;
	case 3:
		momAni = MV_MOM_TAKE3;
		break;
	case 4:
		momAni = MV_MOM_TAKE4;
		break;
	case 5:
		momAni = MV_MOM_TAKE5;
		break;
	default:
		break;
	}

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	Command *ex = new Command(ANI_MAMASHA, kCmdSetAniQueue, 50, 0, 0, 0, 1, 0, 0, 0);

	ex->_excFlags = 2u;
	mq->addCommandToEnd(ex);

	if (g_vars->scene06_mumsyNumBalls >= 5) {
		g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsGone));

		if (g_ngi->getStateId(sO_ClockAxis) == g_ngi->getStateValue(sO_ClockAxis, sO_IsNotAvailable))
			g_ngi->setState(sO_ClockAxis, g_ngi->getStateValue(sO_ClockAxis, sO_WithoutHandle));

		ex = new Command(ANI_MAMASHA, kCmdStartMovement, momAni, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		mq->addCommandToEnd(ex);

		if (g_vars->scene06_mumsyPos + 3 >= 0) {
			ex = new Command(ANI_MAMASHA, kCmdStartMovement, MV_MOM_STARTBK, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2u;
			mq->addCommandToEnd(ex);

			for (int i = 0; i < g_vars->scene06_mumsyPos + 3; i++) {
				ex = new Command(ANI_MAMASHA, kCmdStartMovement, MV_MOM_CYCLEBK, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 2;
				mq->addCommandToEnd(ex);
			}

			ex = new Command(ANI_MAMASHA, kCmdStartMovement, MV_MOM_STOPBK, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			mq->addCommandToEnd(ex);
		}

		ex = new Command(0, kCmdQueue, QU_MOM_TOLIFT, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		mq->addCommandToEnd(ex);
	} else {
		if (momAni) {
			ex = new Command(ANI_MAMASHA, kCmdStartMovement, momAni, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			mq->addCommandToEnd(ex);
		}

		if (g_vars->scene06_mumsyPos < 0) {
			for (int i = 0; i > g_vars->scene06_mumsyPos; i--) {
				ex = new Command(ANI_MAMASHA, kCmdStartMovement, MV_MOM_JUMPFW, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 2;
				mq->addCommandToEnd(ex);
			}
		} else if (g_vars->scene06_mumsyPos > 0) {
			for (int i = 0; i < g_vars->scene06_mumsyPos; i++) {
				ex = new Command(ANI_MAMASHA, kCmdStartMovement, MV_MOM_JUMPBK, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 2;
				mq->addCommandToEnd(ex);
			}
		}

		ex = new Command(0, kCmdQueue, QU_MOM_SITDOWN, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3u;
		mq->addCommandToEnd(ex);
	}

	mq->setFlags(mq->getFlags() | 1);
	mq->run(nullptr);

	g_vars->scene06_mumsyNumBalls = 0;
	g_vars->scene06_arcadeEnabled = false;

	g_ngi->_aniMan2 = nullptr;
}

void sceneHandler06_onSpinHandle() {
	int tummy = g_ngi->getStateId(sO_TummyTrampie);

	if (tummy == g_ngi->getStateValue(sO_TummyTrampie, sO_IsEating))
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping));
	else if (tummy == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping))
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsDrinking));
	else if (tummy == g_ngi->getStateValue(sO_TummyTrampie, sO_IsDrinking))
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsScratchingBelly));
	else if (tummy == g_ngi->getStateValue(sO_TummyTrampie, sO_IsScratchingBelly))
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsEating));
}

void sceneHandler06_uPipeClick() {
	if (getGameLoaderInteractionController()->_enabled)
		handleObjectInteraction(g_ngi->_aniMan2, g_ngi->_currentScene->findPictureObjectById(PIC_SC6_LADDER, 0), 0);
}

void sceneHandler06_buttonPush() {
	g_vars->scene06_invHandle = g_ngi->_currentScene->findAniObjectByCopy(ANI_INV_HANDLE);

	if (g_vars->scene06_invHandle)
		if (g_vars->scene06_invHandle->_flags & 4)
			if (g_vars->scene06_invHandle->currStatics())
				if (g_vars->scene06_invHandle->currStatics()->_id == ST_HDL_PLUGGED)
					runQueue(QU_SC6_FALLHANDLE, 1);
}

void sceneHandler06_showNextBall() {
	if (g_vars->scene06_balls.size()) {
		g_vars->scene06_currentBall = g_vars->scene06_balls.remove_at(0);

		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC6_SHOWNEXTBALL), 0, 1);

		mq->setObjectCopy(-1, g_vars->scene06_currentBall->_copyId);
		mq->run(nullptr);

		++g_vars->scene06_numBallsGiven;
	}
}

void sceneHandler06_doInstHandle() {
	runQueue(QU_SC6_SHOWHANDLE, 0);
}

int sceneHandler06_updateScreenCallback() {
	int res;

	res = g_ngi->drawArcadeOverlay(g_vars->scene06_arcadeEnabled);

	if (!res)
		g_ngi->_updateScreenCallback = nullptr;

	return res;
}

void sceneHandler06_startAiming() {
	if (g_vars->scene06_currentBall) {
		g_vars->scene06_currentBall->hide();

		g_ngi->_aniMan->startMovement(MV_MAN6_TAKEBALL, 0, -1);

		g_vars->scene06_ballInHands = g_vars->scene06_currentBall;
		g_vars->scene06_currentBall = nullptr;

		if (getCurrSceneSc2MotionController()->_isEnabled)
			g_ngi->_updateScreenCallback = sceneHandler06_updateScreenCallback;

		getCurrSceneSc2MotionController()->deactivate();
		getGameLoaderInteractionController()->disable();

		g_vars->scene06_ballDrop->setQueue(nullptr);
	}
}

void sceneHandler06_takeBall() {
	if (g_vars->scene06_currentBall && !g_vars->scene06_currentBall->currMovement() && g_vars->scene06_currentBall->currStatics()->_id == ST_NBL_NORM) {
		if (abs(1158 - g_ngi->_aniMan->pivotX()) > 1
			|| abs(452 - g_ngi->_aniMan->pivotY()) > 1
			|| g_ngi->_aniMan->currMovement()
			|| g_ngi->_aniMan->currStatics()->_id != (0x4000 | ST_MAN_RIGHT)) {
			MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, 1158, 452, 1, (0x4000 | ST_MAN_RIGHT));

			if (mq) {
				Command *ex = new Command(0, kCmdMessage, MSG_SC6_TAKEBALL, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				mq->addCommandToEnd(ex);

				postExCommand(g_ngi->_aniMan->_id, 2, 1158, 452, 0, -1);
			}
		} else {
			sceneHandler06_startAiming();
		}
	}
}

void sceneHandler06_aiming() {
	if (g_vars->scene06_ballInHands) {
		g_vars->scene06_ballDeltaX = 4 * g_ngi->_aniMan->currMovement()->_curFrame + 16;
		g_vars->scene06_ballDeltaY = 5 * (g_ngi->_aniMan->currMovement()->_curFrame + 4);

		if (g_ngi->_aniMan->currMovement()->_curFrame < 4) {
			g_ngi->_aniMan->currMovement()->setCurFrame(11);

			g_vars->scene06_aimingBall = false;

			return;
		}

		g_ngi->_aniMan->currMovement()->setCurFrame(9);
	}

	g_vars->scene06_aimingBall = false;
}

void sceneHandler06_ballStartFly() {
	if (g_vars->scene06_ballInHands) {
		g_vars->scene06_flyingBall = g_vars->scene06_ballInHands;
		g_vars->scene06_ballInHands = nullptr;
		g_vars->scene06_flyingBall->show1(g_ngi->_aniMan->pivotX() - 60, g_ngi->_aniMan->pivotY() - 60, -1, 0);

		g_vars->scene06_flyingBall->_z = 27;
	}
}

void sceneHandler06_throwCallback(int *arg) {
	if (g_vars->scene06_aimingBall) {
		int dist = (g_ngi->_mouseVirtY - g_vars->scene06_sceneClickY)
			* (g_ngi->_mouseVirtY - g_vars->scene06_sceneClickY)
			+ (g_ngi->_mouseVirtX - g_vars->scene06_sceneClickX)
			* (g_ngi->_mouseVirtX - g_vars->scene06_sceneClickX);

		*arg = (int)(sqrt((double)dist) * 0.1);

		if (*arg > 8)
			*arg = 8;
	} else {
		*arg = *arg + 1;
		if (*arg == 12)
			sceneHandler06_ballStartFly();
	}
}

void sceneHandler06_throwBall() {
	g_ngi->_aniMan->_callback2 = sceneHandler06_throwCallback;
	g_ngi->_aniMan->startMovement(MV_MAN6_THROWBALL, 0, -1);

	g_vars->scene06_aimingBall = true;
}

void sceneHandler06_eggieWalk() {
	if (15 - g_vars->scene06_numBallsGiven >= 4 && !g_ngi->_rnd.getRandomNumber(9)) {
		AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_EGGIE);

		if (!ani || !(ani->_flags & 4)) {
			if (g_vars->scene06_eggieDirection)
				runQueue(QU_EGG6_GOR, 0);
			else
				runQueue(QU_EGG6_GOL, 0);

			g_vars->scene06_eggieTimeout = 0;
			g_vars->scene06_eggieDirection = !g_vars->scene06_eggieDirection;
		}
	}
}

void sceneHandler06_dropBall() {
	if (g_vars->scene06_numBallsGiven >= 15 || g_vars->scene06_mumsyNumBalls >= 5)
		g_vars->scene06_ballDrop->hide();
	else
		runQueue(QU_SC6_DROPS3, 0);
}

void sceneHandler06_fallBall() {
	g_vars->scene06_ballY = 475;

	g_vars->scene06_flyingBall->setPos(g_vars->scene06_ballX, g_vars->scene06_ballY);

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC6_FALLBALL), 0, 1);

	mq->setObjectCopy(-1, g_vars->scene06_flyingBall->_copyId);
	mq->run(nullptr);

	g_vars->scene06_balls.push_back(g_vars->scene06_flyingBall);

	g_vars->scene06_flyingBall = nullptr;

	sceneHandler06_dropBall();
	sceneHandler06_eggieWalk();
}

void sceneHandler06_catchBall() {
	if (g_vars->scene06_flyingBall) {
		g_vars->scene06_flyingBall->hide();

		g_vars->scene06_balls.push_back(g_vars->scene06_flyingBall);

		g_vars->scene06_flyingBall = nullptr;

		g_vars->scene06_mumsyNumBalls++;

		if (g_vars->scene06_mumsy->currMovement()) {
			Common::Point point;

			if (g_vars->scene06_mumsy->currMovement()->_id == MV_MOM_JUMPFW) {
				if (g_vars->scene06_mumsy->currMovement()->_curFrame <= 5) {
					point = g_vars->scene06_mumsy->currMovement()->getMovementSize(0, g_vars->scene06_mumsy->currMovement()->_curFrame);

					point.x = -point.x;
					point.y = -point.y;
				} else {
					point = g_vars->scene06_mumsy->currMovement()->getMovementSize(1, -1);

					g_vars->scene06_mumsyPos++;
				}
			} else if (g_vars->scene06_mumsy->currMovement()->_id == MV_MOM_JUMPBK) {
				if (g_vars->scene06_mumsy->currMovement()->_curFrame <= 4) {
					point = g_vars->scene06_mumsy->currMovement()->getMovementSize(0, g_vars->scene06_mumsy->currMovement()->_curFrame);

					point.x = -point.x;
					point.y = -point.y;
				} else {
					point = g_vars->scene06_mumsy->currMovement()->getMovementSize(1, -1);

					g_vars->scene06_mumsyPos--;
				}
			}

			g_vars->scene06_mumsy->setStatic(ST_MOM_STANDS);
			g_vars->scene06_mumsy->setPos(point.x + g_vars->scene06_mumsy->pivotX(),
										  point.y + g_vars->scene06_mumsy->pivotY());
		} else {
			g_vars->scene06_mumsy->setStatic(ST_MOM_STANDS);
		}

		runQueue(QU_MOM_PUTBALL, 1);
		g_vars->scene06_mumsyGotBall = true;

		sceneHandler06_dropBall();
	}
}

void sceneHandler06_checkBallTarget(int par) {
	if (g_vars->scene06_ballY <= 475) {
		if (g_vars->scene06_mumsy->hit(g_vars->scene06_ballX, g_vars->scene06_ballY)) {
			runQueueByIdWithAni(g_vars->scene06_mumsy, QU_MOM_JUMPBK, 0);

			sceneHandler06_catchBall();
		}
	} else {
		sceneHandler06_fallBall();
	}
}

void scene06_initScene(Scene *sc) {
	g_vars->scene06_mumsy = sc->findAniObjectByCopy(ANI_MAMASHA);
	g_vars->scene06_someBall = nullptr;
	g_vars->scene06_invHandle = sc->findAniObjectByCopy(ANI_INV_HANDLE);
	g_vars->scene06_liftButton = sc->findAniObjectByCopy(ANI_BUTTON_6);
	g_vars->scene06_ballDrop = sc->findAniObjectByCopy(ANI_BALLDROP);
	g_vars->scene06_arcadeEnabled = false;
	g_vars->scene06_aimingBall = false;
	g_vars->scene06_currentBall = nullptr;
	g_vars->scene06_ballInHands = nullptr;
	g_vars->scene06_flyingBall = nullptr;
	g_vars->scene06_balls.clear();
	g_vars->scene06_numBallsGiven = 0;
	g_vars->scene06_mumsyNumBalls = 0;
	g_vars->scene06_eggieTimeout = 0;
	g_vars->scene06_eggieDirection = true;

	AniObject *ball = sc->findAniObjectByCopy(ANI_NEWBALL);

	ball->hide();
	ball->setCurStatics(ball->getStatic(ST_NBL_NORM));
	g_vars->scene06_balls.push_back(ball);

	for (int i = 0; i < 3; i++) {
		AniObject *ball2 = new AniObject(ball);

		ball2->hide();
		ball2->setCurStatics(ball2->getStatic(ST_NBL_NORM));

		sc->addStaticAni(ball2, 1);

		g_vars->scene06_balls.push_back(ball2);
	}

	if (g_ngi->getStateId(sO_BigMumsy) == g_ngi->getStateValue(sO_BigMumsy, sO_IsPlaying))
		g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsSleeping));

	if (g_ngi->getStateId(sO_BigMumsy) != g_ngi->getStateValue(sO_BigMumsy, sO_IsSleeping))
		g_vars->scene06_mumsy->hide();

	g_ngi->lift_setButton(sO_Level3, ST_LBN_3N);
	g_ngi->lift_init(sc, QU_SC6_ENTERLIFT, QU_SC6_EXITLIFT);
	g_ngi->initArcadeKeys("SC_6");

	sceneHandler06_setExits(sc);

	g_ngi->setArcadeOverlay(PIC_CSR_ARCADE2);
}

int sceneHandler06(Command *ex) {
	if (ex->_cmd != kCmdMessage)
		return 0;

	switch(ex->_messageNum) {
	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(ex);
		break;

	case MSG_CMN_WINARCADE:
		sceneHandler06_winArcade();
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_SC6_RESTORESCROLL:
		g_ngi->_aniMan2 = g_ngi->_aniMan;
		getCurrSceneSc2MotionController()->activate();
		getGameLoaderInteractionController()->enable();
		sceneHandler06_setExits(g_ngi->_currentScene);
		break;

	case MSG_SC6_STARTDROPS:
		if (g_ngi->getStateId(sO_BigMumsy) == g_ngi->getStateValue(sO_BigMumsy, sO_IsSleeping))
			sceneHandler06_enableDrops();
		break;

	case MSG_SC6_TESTNUMBALLS:
		g_vars->scene06_mumsyGotBall = false;

		if (g_vars->scene06_mumsyNumBalls < 5 || !g_vars->scene06_arcadeEnabled)
			return 0;

		sceneHandler06_mumsyBallTake();
		break;

	case MSG_SC6_JUMPFW:
		++g_vars->scene06_mumsyPos;
		break;

	case MSG_SC6_JUMPBK:
		--g_vars->scene06_mumsyPos;
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SPINHANDLE:
		sceneHandler06_onSpinHandle();
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_SC6_UTRUBACLICK:
		sceneHandler06_uPipeClick();
		break;

	case MSG_SC6_BTNPUSH:
		sceneHandler06_buttonPush();
		break;

	case MSG_SC6_SHOWNEXTBALL:
		sceneHandler06_showNextBall();
		break;

	case MSG_SC6_INSTHANDLE:
		sceneHandler06_doInstHandle();
		break;

	case MSG_SC6_ENABLEDROPS:
		sceneHandler06_enableDrops();
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(ex);
		break;

	case MSG_SC6_TAKEBALL:
		sceneHandler06_takeBall();
		break;

	case kMsgLButtonUp:
		if (g_vars->scene06_aimingBall) {
			sceneHandler06_aiming();
			break;
		}

		if (!g_vars->scene06_arcadeEnabled) {
			// Do nothing
			break;
		}
		break;

	case kMsgLButtonDown:
		{
			AniObject *st = g_ngi->_currentScene->findAniObjectAtPos(ex->_sceneClickX, ex->_sceneClickY);

			if (st) {
				if (!g_vars->scene06_arcadeEnabled && st->_id == ANI_LIFTBUTTON) {
					g_ngi->lift_animateButton(st);
					ex->_cmd = kCmdNone;
					return 0;
				}

				if (g_vars->scene06_currentBall == st) {
					if (g_vars->scene06_numBallsGiven == 1)
						sceneHandler06_takeBall();

					ex->_cmd = kCmdNone;
				} else if (g_vars->scene06_ballInHands && g_ngi->_aniMan == st && !g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currStatics()->_id == ST_MAN6_BALL) {
					g_vars->scene06_sceneClickX = ex->_sceneClickX;
					g_vars->scene06_sceneClickY = ex->_sceneClickY;

					sceneHandler06_throwBall();
				}
			}

			if (!st || !canInteractAny(g_ngi->_aniMan, st, ex->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(ex->_sceneClickX, ex->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, ex->_param)) {
					if ((g_ngi->_sceneRect.right - ex->_sceneClickX < 47
						 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (ex->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(ex);
						return 0;
					}
				}
			}
		}
		break;

	case kMsgUpdate:
		{
			int res = 0;

			if (g_ngi->_aniMan2) {
				int ox = g_ngi->_aniMan2->pivotX();
				int oy = g_ngi->_aniMan2->pivotY();

				g_vars->scene06_manX = ox;
				g_vars->scene06_manY = oy;

				if (g_vars->scene06_arcadeEnabled && oy <= 470 && ox >= 1088) {
					if (ox < g_ngi->_sceneRect.left + 600) {
						g_ngi->_currentScene->_x = ox - g_ngi->_sceneRect.left - 700;
						ox = g_vars->scene06_manX;
					}

					if (ox > g_ngi->_sceneRect.right - 50)
						g_ngi->_currentScene->_x = ox - g_ngi->_sceneRect.right + 70;
				} else {
					if (ox < g_ngi->_sceneRect.left + 200) {
						g_ngi->_currentScene->_x = ox - g_ngi->_sceneRect.left - 300;
						ox = g_vars->scene06_manX;
					}

					if (ox > g_ngi->_sceneRect.right - 200)
						g_ngi->_currentScene->_x = ox - g_ngi->_sceneRect.right + 300;
				}

				res = 1;

				g_ngi->sceneAutoScrolling();
			}
			if (g_vars->scene06_arcadeEnabled) {
				if (g_vars->scene06_mumsyPos > -3)
					g_vars->scene06_mumsyJumpBk->_percent = g_vars->scene06_mumsyJumpBkPercent;
				else
					g_vars->scene06_mumsyJumpBk->_percent = 0;

				if (g_vars->scene06_mumsyPos < 4)
					g_vars->scene06_mumsyJumpFw->_percent = g_vars->scene06_mumsyJumpFwPercent;
				else
					g_vars->scene06_mumsyJumpFw->_percent = 0;

				if (g_vars->scene06_aimingBall) {
					g_vars->scene06_eggieTimeout++;

					if (g_vars->scene06_eggieTimeout >= 600)
						sceneHandler06_eggieWalk();
				}
			} else {
				g_vars->scene06_mumsyJumpFw->_percent = 0;
				g_vars->scene06_mumsyJumpBk->_percent = 0;
			}

			if (g_vars->scene06_flyingBall) {
				g_vars->scene06_ballX = g_vars->scene06_flyingBall->pivotX() - g_vars->scene06_ballDeltaX;
				g_vars->scene06_ballY = g_vars->scene06_flyingBall->pivotY() - g_vars->scene06_ballDeltaY;

				g_vars->scene06_flyingBall->setPos(g_vars->scene06_ballX, g_vars->scene06_ballY);

				if (g_vars->scene06_ballDeltaX >= 2)
					g_vars->scene06_ballDeltaX -= 2;

				g_vars->scene06_ballDeltaY -= 5;

				sceneHandler06_checkBallTarget(g_vars->scene06_ballDeltaX);
			}
			if (g_vars->scene06_arcadeEnabled
				&& !g_vars->scene06_currentBall
				&& !g_vars->scene06_ballInHands
				&& !g_vars->scene06_flyingBall
				&& g_vars->scene06_numBallsGiven >= 15
				&& !g_vars->scene06_ballDrop->currMovement()
				&& !g_vars->scene06_mumsy->currMovement()
				&& !g_vars->scene06_mumsyGotBall)
				sceneHandler06_mumsyBallTake();
			g_ngi->_behaviorManager->update();
			g_ngi->startSceneTrack();

			return res;
		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
