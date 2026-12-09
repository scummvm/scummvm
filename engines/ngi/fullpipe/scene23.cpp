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

#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

bool sceneHandler23_testCalendar() {
	int cal0, cal1, cal2, cal3;

	if (g_vars->scene23_calend0->currMovement())
		cal0 = g_vars->scene23_calend0->currMovement()->_nextStatic->_staticsId;
	else
		cal0 = g_vars->scene23_calend0->currStatics()->_staticsId;

	if (g_vars->scene23_calend1->currMovement())
		cal1 = g_vars->scene23_calend1->currMovement()->_nextStatic->_staticsId;
	else
		cal1 = g_vars->scene23_calend1->currStatics()->_staticsId;

	if (g_vars->scene23_calend2->currMovement())
		cal2 = g_vars->scene23_calend2->currMovement()->_nextStatic->_staticsId;
	else
		cal2 = g_vars->scene23_calend2->currStatics()->_staticsId;

	if (g_vars->scene23_calend3->currMovement())
		cal3 = g_vars->scene23_calend3->currMovement()->_nextStatic->_staticsId;
	else
		cal3 = g_vars->scene23_calend3->currStatics()->_staticsId;

	return (cal0 == ST_CND_1 && cal1 == ST_CND_4 && cal2 == ST_CND_0 && cal3 == ST_CND_2 && (g_vars->scene23_giraffee->_flags & 4));
}

void scene23_initScene(Scene *sc) {
	g_vars->scene23_calend0 = sc->findAniObjectById(ANI_CALENDWHEEL, 0);
	g_vars->scene23_calend1 = sc->findAniObjectById(ANI_CALENDWHEEL, 1);
	g_vars->scene23_calend2 = sc->findAniObjectById(ANI_CALENDWHEEL, 2);
	g_vars->scene23_calend3 = sc->findAniObjectById(ANI_CALENDWHEEL, 3);
	g_vars->scene23_topReached = false;
	g_vars->scene23_isOnStool = false;
	g_vars->scene23_someVar = 0;
	g_vars->scene23_giraffeTop = sc->findAniObjectById(ANI_GIRAFFE_TOP, -1);
	g_vars->scene23_giraffee = sc->findAniObjectById(ANI_GIRAFFEE, -1);

	g_ngi->_floaters->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_23"));

	Scene *oldsc = g_ngi->_currentScene;
	g_ngi->_currentScene = sc;

	if (g_ngi->getStateId(sO_UpperHatch_23) == g_ngi->getStateValue(sO_UpperHatch_23, sO_Opened)) {
		sc->findPictureObjectById(PIC_SC23_BOXOPEN, 0)->_flags |= 4;
		sc->findPictureObjectById(PIC_SC23_BOXCLOSED, 0)->_flags &= 0xFFFB;
		sc->findPictureObjectById(PIC_SC23_BTN1, 0)->_flags |= 4;
		sc->findPictureObjectById(PIC_SC23_BTN2, 0)->_flags |= 4;
		sc->findPictureObjectById(PIC_SC23_BTN3, 0)->_flags |= 4;
		sc->findPictureObjectById(PIC_SC23_BTN4, 0)->_flags |= 4;

		if (g_vars->scene23_giraffee->currStatics()->_staticsId == ST_GRFG_EMPTY || !(g_vars->scene23_giraffee->_flags & 4)) {
			g_vars->scene23_giraffee->setStatic(ST_GRFG_BALD);
			g_vars->scene23_giraffee->_flags |= 4;
		}
		g_vars->scene23_calend0->show1(-1, -1, -1, 0);
		g_vars->scene23_calend1->show1(-1, -1, -1, 0);
		g_vars->scene23_calend2->show1(-1, -1, -1, 0);
		g_vars->scene23_calend3->show1(-1, -1, -1, 0);

		sc->findAniObjectById(ANI_LUK23_U, -1)->setStatic(ST_LUK23U_OPEN);
	} else {
		sc->findPictureObjectById(PIC_SC23_BOXOPEN, 0)->_flags &= 0xFFFB;
		sc->findPictureObjectById(PIC_SC23_BOXCLOSED, 0)->_flags |= 4;
		sc->findPictureObjectById(PIC_SC23_BTN1, 0)->_flags &= 0xFFFB;
		sc->findPictureObjectById(PIC_SC23_BTN2, 0)->_flags &= 0xFFFB;
		sc->findPictureObjectById(PIC_SC23_BTN3, 0)->_flags &= 0xFFFB;
		sc->findPictureObjectById(PIC_SC23_BTN4, 0)->_flags &= 0xFFFB;

		g_vars->scene23_giraffee->hide();
		g_vars->scene23_calend0->hide();
		g_vars->scene23_calend1->hide();
		g_vars->scene23_calend2->hide();
		g_vars->scene23_calend3->hide();

		sc->findAniObjectById(ANI_LUK23_U, -1)->setStatic(ST_LUK23U_CLOSED);

		g_ngi->_floaters->addFly(sc, 600, 90, 0, 0);
	}

	if (g_ngi->getStateId(sO_LowerHatch_23) == g_ngi->getStateValue(sO_LowerHatch_23, sO_Opened)) {
		g_vars->scene23_giraffeTop->show1(-1, -1, -1, 0);
		g_vars->scene23_giraffeTop->setStatic(ST_GRFU_UP);

		if (g_ngi->getStateId(sO_LowerPipe_21) == g_ngi->getStateValue(sO_LowerPipe_21, sO_IsOpened)) {
			g_vars->scene23_giraffeTop->setStatic(ST_GRFU_KISS);
			g_vars->scene23_giraffee->hide();
		} else {
			if (g_ngi->getStateId(sO_UpperHatch_23) == g_ngi->getStateValue(sO_UpperHatch_23, sO_Opened)
				&& (g_vars->scene23_giraffee->_flags & 4))
				g_vars->scene23_giraffeTop->setPos(614, 362);
			else
				g_vars->scene23_giraffeTop->setPos(618, 350);

			if (sceneHandler23_testCalendar())
				g_vars->scene23_calend1->setCurStatics(g_vars->scene23_calend1->getStatic(ST_CND_5));
		}

		sc->findAniObjectById(ANI_LUK23_D, -1)->setStatic(ST_LUK23_OPEN);

		if (g_ngi->getStateId(sO_Lever_23) == g_ngi->getStateValue(sO_Lever_23, sO_Taken))
			sc->findAniObjectById(ANI_INV_LEVERHANDLE, -1)->hide();

		sc->findAniObjectById(ANI_HANDLE23, -1)->hide();
	} else {
		g_vars->scene23_giraffeTop->hide();

		sc->findAniObjectById(ANI_LUK23_D, -1)->setStatic(ST_LUK23_WHANDLE2);

		sc->findAniObjectById(ANI_INV_LEVERHANDLE, -1)->hide();
	}

	g_ngi->_currentScene = oldsc;
}

void scene23_setGiraffeState() {
	if (g_ngi->getStateId(sO_UpperHatch_23) == g_ngi->getStateValue(sO_UpperHatch_23, sO_Opened)) {
		g_ngi->_behaviorManager->enableAni(g_vars->scene23_giraffeTop, ST_GRFU_UP, QU_GRFU_TURN_UL, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene23_giraffeTop, ST_GRFU_UP, QU_GRFU_TURN_UD, 0);
	}
}

int scene23_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor == PIC_SC23_LADDERU) {
		if (g_vars->scene23_topReached)
			return g_ngi->_cursorId;

		g_ngi->_cursorId = getGameLoaderInventory()->getSelectedItemId() ? PIC_CSR_GOU : PIC_CSR_ITN; // FIXME check
	}

	if (g_ngi->_objectIdAtCursor == PIC_SC23_BTN1 || g_ngi->_objectIdAtCursor == PIC_SC23_BTN2
		|| g_ngi->_objectIdAtCursor == PIC_SC23_BTN3 || g_ngi->_objectIdAtCursor == PIC_SC23_BTN4
		|| g_ngi->_objectIdAtCursor == ANI_CALENDWHEEL)
		g_ngi->_cursorId = PIC_CSR_LIFT;

	return g_ngi->_cursorId;
}

void sceneHandler23_showStool() {
	runQueue(QU_SC23_SHOWSTOOL, 0);
}

void sceneHandler23_hideStool() {
	g_ngi->_currentScene->findAniObjectById(ANI_TABURETTE, -1)->hide();
}

void sceneHandler23_startKiss() {
	g_vars->scene23_giraffeTop->setStatic(ST_GRFU_UP);
	g_vars->scene23_giraffeTop->startMQIfIdle(QU_SC23_STARTKISS, 0);
}

void sceneHandler23_spinWheel1() {
	int mv = 0;

	switch (g_vars->scene23_calend0->currStatics()->_staticsId) {
	case ST_CND_0:
		mv = MV_CND_0_1;
		break;

	case ST_CND_1:
		mv = MV_CND_1_2;
		break;

	case ST_CND_2:
		mv = MV_CND_2_3;
		break;

	case ST_CND_3:
		g_vars->scene23_calend0->setStatic(ST_CND_9);
		mv = MV_CND_9_0;
		break;

	default:
		break;
	}

	if (mv)
		g_vars->scene23_calend0->startMovement(mv, 0, -1);

	if (sceneHandler23_testCalendar())
		sceneHandler23_startKiss();
}

void sceneHandler23_spinWheel2and4(AniObject *ani) {
	int mv = 0;

	switch (ani->currStatics()->_staticsId) {
	case ST_CND_0:
		mv = MV_CND_0_1;
		break;

	case ST_CND_1:
		mv = MV_CND_1_2;
		break;

	case ST_CND_2:
		mv = MV_CND_2_3;
		break;

	case ST_CND_3:
		mv = MV_CND_3_4;
		break;

	case ST_CND_4:
		mv = MV_CND_4_5;
		break;

	case ST_CND_5:
		mv = MV_CND_5_6;
		break;

	case ST_CND_6:
		mv = MV_CND_6_7;
		break;

	case ST_CND_7:
		mv = MV_CND_7_8;
		break;

	case ST_CND_8:
		mv = MV_CND_8_9;
		break;

	case ST_CND_9:
		mv = MV_CND_9_0;
		break;

	default:
		break;
	}

	if (mv)
		ani->startMovement(mv, 0, -1);

	if (sceneHandler23_testCalendar())
		sceneHandler23_startKiss();
}

void sceneHandler23_spinWheel3() {
	if (g_vars->scene23_calend2->currStatics()->_staticsId == ST_CND_0) {
		g_vars->scene23_calend2->startMovement(MV_CND_0_1, 0, -1);
	} else if (g_vars->scene23_calend2->currStatics()->_staticsId == ST_CND_1) {
		g_vars->scene23_calend2->setStatic(ST_CND_9);
		g_vars->scene23_calend2->startMovement(MV_CND_9_0, 0, -1);
	}

	if (sceneHandler23_testCalendar())
		sceneHandler23_startKiss();
}

void sceneHandler23_pushButton(Command *cmd) {
	if (g_ngi->_aniMan->isIdle() || !(g_ngi->_aniMan->_flags & 0x100)) {
		if (!g_vars->scene23_topReached) {
			if (g_ngi->_aniMan->pivotX() != 405 || g_ngi->_aniMan->pivotY() != 220) {
				if (g_ngi->_aniMan->pivotX() != 276 || g_ngi->_aniMan->pivotY() != 438
					|| g_ngi->_aniMan->currMovement() || g_ngi->_aniMan->currStatics()->_staticsId != ST_MAN_RIGHT) {
					if (g_ngi->_msgX == 276 && g_ngi->_msgY == 438 )
						return;

					MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, 276, 438, 1, ST_MAN_RIGHT);

					if (mq) {
						mq->addCommandToEnd(cmd->createClone());

						postExCommand(g_ngi->_aniMan->_id, 2, 276, 438, 0, -1);
					}
				} else {
					MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC23_TOCALENDAR), 0, 0);

					mq->addCommandToEnd(cmd->createClone());
					mq->setFlags(mq->getFlags() | 1);
					mq->run(nullptr);
				}

				if (!g_vars->scene23_topReached)
					return;
			} else {
				g_vars->scene23_topReached = true;
			}
		}

		if (!g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_STANDLADDER) {
			int mv = 0;

			switch (cmd->_messageNum) {
			case MSG_SC23_CLICKBTN1:
				mv = MV_MAN23_PUSH1;
				break;

			case MSG_SC23_CLICKBTN2:
				mv = MV_MAN23_PUSH2;
				break;

			case MSG_SC23_CLICKBTN3:
				mv = MV_MAN23_PUSH3;
				break;

			case MSG_SC23_CLICKBTN4:
				mv = MV_MAN23_PUSH4;
				break;

			default:
				return;
			}

			if (mv)
				g_ngi->_aniMan->startMovement(mv, 0, -1);

		}
	}
}

void sceneHandler23_sendClick(AniObject *ani) {
	int msg = 0;
	switch (ani->_copyId) {
	case 0:
		msg = MSG_SC23_CLICKBTN1;
		break;
	case 1:
		msg = MSG_SC23_CLICKBTN2;
		break;
	case 2:
		msg = MSG_SC23_CLICKBTN3;
		break;
	case 3:
		msg = MSG_SC23_CLICKBTN4;
		break;
	default:
		break;
	}

	Command *ex = new Command(0, kCmdMessage, msg, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 3;

	ex->postMessage();
}

void sceneHandler23_checkReachingTop() {
	if (g_ngi->_aniMan->currMovement() || g_ngi->_aniMan->currStatics()->_staticsId != ST_MAN_STANDLADDER
		|| g_ngi->_aniMan->pivotX() != 405 || g_ngi->_aniMan->pivotY() != 220)
		g_vars->scene23_topReached = false;
	else
		g_vars->scene23_topReached = true;
}

void sceneHandler23_exitCalendar() {
	if (!g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_STANDLADDER
		&& !g_ngi->_aniMan->getMessageQueue() && !(g_ngi->_aniMan->_flags & 0x100)) {
		runQueue(QU_SC23_FROMCALENDAREXIT, 1);
		g_vars->scene23_someVar = 2;
	}
}

void sceneHandler23_fromCalendar(Command *cmd) {
	if (!g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_STANDLADDER
		&& !g_ngi->_aniMan->getMessageQueue() && !(g_ngi->_aniMan->_flags & 0x100)) {
		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC23_FROMCALENDAR), 0, 0);

		mq->addCommandToEnd(cmd->createClone());
		mq->setFlags(mq->getFlags() | 1);
		mq->run(nullptr);

		g_vars->scene23_topReached = false;
		g_vars->scene23_someVar = 0;
	}
}

void sceneHandler23_fromStool(Command *cmd) {
	if (!g_ngi->_aniMan->getMessageQueue() && !(g_ngi->_aniMan->_flags & 0x100)) {
		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC23_FROMSTOOL), 0, 0);

		mq->addCommandToEnd(cmd->createClone());
		mq->setFlags(mq->getFlags() | 1);
		mq->run(nullptr);

		cmd->_cmd = kCmdNone;
	}
}

int sceneHandler23(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC23_FROMSTOOL:
		g_vars->scene23_isOnStool = false;

		getCurrSceneSc2MotionController()->activate();
		getGameLoaderInteractionController()->enable();

		g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 1);
		break;

	case MSG_SC23_HIDEGIRAFFEE:
		g_vars->scene23_giraffee->setQueue(nullptr);
		g_vars->scene23_giraffee->_flags &= 0xFFFB;
		break;

	case MSG_SC23_ONSTOOL:
		g_vars->scene23_isOnStool = true;

		getCurrSceneSc2MotionController()->deactivate();
		getGameLoaderInteractionController()->disable();

		g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);
		break;

	case MSG_SC22_SHOWSTOOL:
		sceneHandler23_showStool();
		break;

	case MSG_SC22_HIDESTOOL:
		sceneHandler23_hideStool();
		break;

	case MSG_SC23_SPINWHEEL1:
		sceneHandler23_spinWheel1();
		break;

	case MSG_SC23_SPINWHEEL2:
		sceneHandler23_spinWheel2and4(g_vars->scene23_calend1);
		break;

	case MSG_SC23_SPINWHEEL3:
		sceneHandler23_spinWheel3();
		break;

	case MSG_SC23_SPINWHEEL4:
		sceneHandler23_spinWheel2and4(g_vars->scene23_calend3);
		break;

	case MSG_SC23_CLICKBTN1:
	case MSG_SC23_CLICKBTN2:
	case MSG_SC23_CLICKBTN3:
	case MSG_SC23_CLICKBTN4:
		sceneHandler23_pushButton(cmd);
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;
		}

		g_ngi->_floaters->onUpdate();
		g_ngi->_behaviorManager->update();

		g_ngi->startSceneTrack();

		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
			int picId;

			if (ani && ani->_id == ANI_CALENDWHEEL) {
				sceneHandler23_sendClick(ani);
				cmd->_cmd = kCmdNone;
			}

			sceneHandler23_checkReachingTop();

			if (g_vars->scene23_topReached) {
				picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				if (picId == PIC_SC23_LADDER) {
					sceneHandler23_exitCalendar();

					cmd->_cmd = kCmdNone;
					break;
				}

				if (cmd->_sceneClickY > 450) {
					sceneHandler23_fromCalendar(cmd);

					cmd->_cmd = kCmdNone;
					break;
				}
				break;
			}

			if (!g_vars->scene23_isOnStool) {
				picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				if (picId == PIC_SC23_LADDERU && !g_vars->scene23_topReached) {
					sceneHandler23_pushButton(cmd);

					cmd->_cmd = kCmdNone;
					break;
				}
				break;
			}

			if (ani && ani->_id == ANI_HANDLE23) {
				handleObjectInteraction(g_ngi->_aniMan, ani, cmd->_param);
				cmd->_cmd = kCmdNone;
			} else {
				sceneHandler23_fromStool(cmd);

				cmd->_cmd = kCmdNone;
			}

		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace NGI
