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

void scene32_initScene(Scene *sc) {
	g_vars->scene32_flagIsWaving = false;
	g_vars->scene32_flagNeedsStopping = false;
	g_vars->scene32_dudeIsSitting = false;
	g_vars->scene32_cactusCounter = -1;
	g_vars->scene32_dudeOnLadder = false;
	g_vars->scene32_cactusIsGrowing = false;
	g_vars->scene32_flag = sc->findAniObjectByCopy(ANI_FLAG);
	g_vars->scene32_cactus = sc->findAniObjectByCopy(ANI_CACTUS);
	g_vars->scene32_massOrange = sc->findAniObjectByCopy(ANI_TESTO_ORANGE);
	g_vars->scene32_massBlue = sc->findAniObjectByCopy(ANI_TESTO_BLUE);
	g_vars->scene32_massGreen = sc->findAniObjectByCopy(ANI_TESTO_GREEN);
	g_vars->scene32_button = sc->findAniObjectByCopy(ANI_BUTTON_32);

	g_vars->scene32_massOrange->startMovement(MV_TSTO_FLOW, 0, -1);
	g_vars->scene32_massOrange->currMovement()->setCurFrame(15);

	g_vars->scene32_massGreen->startMovement(MV_TSTG_FLOW, 0, -1);
	g_vars->scene32_massGreen->currMovement()->setCurFrame(26);

	Scene *oldsc = g_ngi->_currentScene;
	AniObject *ani;

	if (g_ngi->getStateId(sO_ClockHandle) == g_ngi->getStateValue(sO_ClockHandle, sO_In_32_Lies)) {
		ani = sc->findAniObjectByCopy(ANI_INV_HANDLE);
		if (ani) {
			g_ngi->_currentScene = sc;

			ani->setStatic(ST_HDL_LAID);
		}
	} else {
		if (g_ngi->getStateId(sO_ClockHandle) == g_ngi->getStateValue(sO_ClockHandle, sO_In_32_Sticks)) {
			ani = sc->findAniObjectByCopy(ANI_INV_HANDLE);

			g_ngi->_currentScene = sc;

			if (ani)
				ani->setStatic(ST_HDL_PLUGGED);

			g_vars->scene32_button->setStatic(ST_BTN32_ON);
		}
	}

	g_ngi->_currentScene = oldsc;

	if (g_ngi->getStateId(sO_Cube) == g_ngi->getStateValue(sO_Cube, sO_In_32)) {
		MessageQueue *mq = new MessageQueue(sc->findMessageQueue(QU_KBK32_START), 0, 0);

		mq->next();
	}

	g_ngi->lift_setButton(sO_Level9, ST_LBN_9N);
	g_ngi->lift_init(sc, QU_SC32_ENTERLIFT, QU_SC32_EXITLIFT);

	g_ngi->initArcadeKeys("SC_32");

	if (g_ngi->getStateId(sO_Cactus) == g_ngi->getStateValue(sO_Cactus, sO_HasGrown)) {
		g_ngi->_currentScene = sc;

		g_vars->scene32_cactus->setStatic(ST_CTS_GROWUP);
		g_vars->scene32_cactus->_z = 22;

		g_ngi->_currentScene = oldsc;
	}
}

void scene32_setupMusic() {
	if (g_ngi->lift_checkButton(sO_Level6))
		g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_32"), "MUSIC2", 1);
}

int scene32_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor == PIC_SC32_LADDER && g_ngi->_cursorId == PIC_CSR_ITN)
		g_ngi->_cursorId = g_vars->scene32_dudeOnLadder ? PIC_CSR_GOD : PIC_CSR_GOU;

	return g_ngi->_cursorId;
}

void sceneHandler32_tryCube() {
	if (g_ngi->getStateId(sO_Cube) == g_ngi->getStateValue(sO_Cube, sO_In_33))
		runQueue(QU_KBK32_GO, 0);
}

void sceneHandler32_startCactus() {
	g_vars->scene32_cactusCounter = 48;
	g_vars->scene32_cactusIsGrowing = false;
}

void sceneHandler32_spin(Command *cmd) {
	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(cmd->_parId);

	if (!mq || mq->getCount() == 0)
		return;

	Command *ex = mq->getCommandByIndex(0);
	Command *newex;

	if (g_vars->scene32_cactus->currMovement() && g_vars->scene32_cactus->currMovement()->_id != MV_CTS_DEFAULT)
		return;

	if (g_vars->scene32_cactus->currMovement() || g_vars->scene32_cactus->currStatics()->_id == ST_CTS_GROWUP) {
		for (int i = 0; i < 12; i++) {
			newex = ex->createClone();
			newex->_excFlags |= 2;
			mq->addCommand(1, newex);
		}

		g_vars->scene32_cactus->setStatic(ST_CTS_GROWUP);

		runQueue(QU_CTS_BACK, 1);

		g_vars->scene32_cactusIsGrowing = false;

		return;
	}

	if (g_vars->scene32_cactus->currStatics()->_id == ST_CTS_EMPTY && g_vars->scene32_cactusCounter < 0) {
		for (int i = 0; i < 2; i++) {
			newex = ex->createClone();
			newex->_excFlags |= 2;
			mq->addCommand(1, newex);
		}

		runQueue(QU_KDK_DRIZZLE, 0);
	}
}

void sceneHandler32_startFlagLeft() {
	g_vars->scene32_flag->setStatic(ST_FLG_NORM);
	g_vars->scene32_flag->startMovement(MV_FLG_STARTL, 0, -1);

	g_vars->scene32_flagIsWaving = true;
}

void sceneHandler32_startFlagRight() {
	g_vars->scene32_flag->setStatic(ST_FLG_NORM);
	g_vars->scene32_flag->startMovement(MV_FLG_STARTR, 0, -1);

	g_vars->scene32_flagIsWaving = true;
}

void sceneHandler32_trySit(Command *cmd) {
	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(cmd->_parId);

	if (!mq || mq->getCount() == 0)
		return;

	Command *ex = mq->getCommandByIndex(0);

	if (g_vars->scene32_cactusIsGrowing || g_vars->scene32_cactus->currMovement()
		|| g_vars->scene32_cactus->currStatics()->_id != ST_CTS_EMPTY
		|| (g_vars->scene32_cactusCounter >= 0 && g_vars->scene32_cactusCounter <= 20)) {
		ex->_cmd = kCmdNone;
		ex->_excFlags |= 1;
	} else {
		ex->_parentId = ANI_MAN;
		ex->_cmd = kCmdStartMovement;
		ex->_messageNum = MV_MAN32_SITDOWN;
		ex->_param = g_ngi->_aniMan->_copyId;

		g_vars->scene32_dudeIsSitting = true;

		getCurrSceneSc2MotionController()->deactivate();
		getGameLoaderInteractionController()->disable();
	}
}

void sceneHandler32_buttonPush() {
	if (g_ngi->getStateId(sO_ClockHandle) == g_ngi->getStateValue(sO_ClockHandle, sO_In_32_Sticks)) {
		AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_INV_HANDLE);
		if (ani)
			ani->setStatic(ST_HDL_PLUGGED);

		runQueue(QU_SC32_FALLHANDLE, 1);

		g_vars->scene32_button->setStatic(ST_BTN32_OFF);
	}
}

void sceneHandler32_installHandle() {
	runQueue(QU_SC32_SHOWHANDLE, 0);

	g_vars->scene32_button->setStatic(ST_BTN32_ON);
}

void sceneHandler32_animateCactus() {
	if (g_ngi->_aniMan->currStatics()->_id != ST_MAN32_SIT)
		runQueue(QU_CTS_GROW, 1);
	else
		runQueue(QU_CTS_GROWMAN, 1);

	g_vars->scene32_cactusCounter = -1;
	g_vars->scene32_cactusIsGrowing = true;
}

void sceneHandler32_ladderLogic(Command *cmd) {
	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC32_FROMLADDER), 0, 0);

	if (g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY) != PIC_SC32_LADDER)
		mq->addCommandToEnd(cmd->createClone());

	mq->setFlags(mq->getFlags() | 1);

	g_ngi->_aniMan->setStatic(ST_MAN_STANDLADDER);
	if (!mq->run(g_ngi->_aniMan))
		delete mq;

	g_vars->scene32_dudeOnLadder = false;

	getCurrSceneSc2MotionController()->activate();
	getGameLoaderInteractionController()->enable();
}

void sceneHandler32_potLogic(Command *cmd) {
	if (g_vars->scene32_cactusCounter < 0 || g_vars->scene32_cactusCounter > 20) {
		MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

		Command *ex = new Command(ANI_MAN, kCmdStartMovement, MV_MAN32_STANDUP, 0, 0, 0, 1, 0, 0, 0);

		ex->_excFlags |= 2;

		mq->addCommandToEnd(ex);

		AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

		if (!ani || ani->_id != ANI_KADKA)
			mq->addCommandToEnd(cmd->createClone());

		mq->setFlags(mq->getFlags() | 1);
		mq->run(nullptr);

		getCurrSceneSc2MotionController()->activate();
		getGameLoaderInteractionController()->enable();

		g_vars->scene32_dudeIsSitting = false;
	}
}

int sceneHandler32(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(cmd);
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_SC32_TRUBATOBACK:
		g_ngi->_currentScene->findPictureObjectById(PIC_SC32_RTRUBA, 0)->_z = 20;
		break;

	case MSG_SC32_TRUBATOFRONT:
		g_ngi->_currentScene->findPictureObjectById(PIC_SC32_RTRUBA, 0)->_z = 0;
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC33_TRYKUBIK:
		sceneHandler32_tryCube();
		break;

	case MSG_SC32_STARTCACTUS:
		sceneHandler32_startCactus();
		break;

	case MSG_SC32_STOPFLAG:
		g_vars->scene32_flagIsWaving = false;
		g_vars->scene32_flagNeedsStopping = true;
		break;

	case MSG_SC32_SPIN:
		sceneHandler32_spin(cmd);
		break;

	case MSG_SC32_STARTFLAGLEFT :
		sceneHandler32_startFlagLeft();
		break;

	case MSG_SC32_STARTFLAGRIGHT:
		sceneHandler32_startFlagRight();
		break;

	case MSG_SC32_TRYSIT:
		sceneHandler32_trySit(cmd);
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_SC32_ONLADDER:
		g_vars->scene32_dudeOnLadder = true;

		getCurrSceneSc2MotionController()->deactivate();
		getGameLoaderInteractionController()->disable();
		break;

	case MSG_SC6_BTNPUSH:
		sceneHandler32_buttonPush();
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(cmd);
		break;

	case MSG_SC6_INSTHANDLE:
		sceneHandler32_installHandle();
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;

			g_ngi->sceneAutoScrolling();
		}

		if (!g_vars->scene32_flag->currMovement()) {
			if (g_vars->scene32_flagIsWaving) {
				if (g_vars->scene32_flag->currStatics()->_id == ST_FLG_RIGHT)
					g_vars->scene32_flag->startMovement(MV_FLG_CYCLER, 0, -1);
				else if (g_vars->scene32_flag->currStatics()->_id == ST_FLG_LEFT)
					g_vars->scene32_flag->startMovement(MV_FLG_CYCLEL, 0, -1);
			}

			if (g_vars->scene32_flagNeedsStopping && !g_vars->scene32_flagIsWaving) {
				if (g_vars->scene32_flag->currStatics()->_id == ST_FLG_RIGHT)
					g_vars->scene32_flag->startMovement(MV_FLG_STOPR, 0, -1);
				else if (g_vars->scene32_flag->currStatics()->_id == ST_FLG_LEFT)
					g_vars->scene32_flag->startMovement(MV_FLG_STOPL, 0, -1);

				g_vars->scene32_flagNeedsStopping = false;
			}
		}

		if (g_vars->scene32_cactusCounter) {
			if (g_vars->scene32_cactusCounter > 0)
				--g_vars->scene32_cactusCounter;

			g_ngi->_behaviorManager->update();

			g_ngi->startSceneTrack();
		} else {
			sceneHandler32_animateCactus();

			g_ngi->_behaviorManager->update();

			g_ngi->startSceneTrack();

		}
		break;

	case kMsgLButtonDown:
		if (g_vars->scene32_dudeOnLadder) {
			sceneHandler32_ladderLogic(cmd);
			cmd->_cmd = kCmdNone;
			break;
		}

		if (!g_vars->scene32_dudeIsSitting || g_ngi->_aniMan->currMovement()) {
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (ani && ani->_id == ANI_LIFTBUTTON) {
				g_ngi->lift_animateButton(ani);

				cmd->_cmd = kCmdNone;
				break;
			}

			if (g_ngi->_cursorId == PIC_CSR_GOFAR_R || g_ngi->_cursorId == PIC_CSR_GOFAR_L) {
				if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
					|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0))
					g_ngi->processArcade(cmd);
			}
			break;
		}

		if (!g_vars->scene32_cactusIsGrowing)
			sceneHandler32_potLogic(cmd);

		cmd->_cmd = kCmdNone;

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
