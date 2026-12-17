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
#include "ngi/adv/fullpipe/floaters.h"

namespace NGI {

namespace Fullpipe {

void sceneHandler34_setExits() {
	int state;

	if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_NearPipeWithStool)) {
		if (g_ngi->getStateId(sO_Hatch_34) == g_ngi->getStateValue(sO_Hatch_34, sO_Closed))
			state = g_ngi->getStateValue(sO_Plank_34, sO_ClosedWithBoot);
		else
			state = g_ngi->getStateValue(sO_Plank_34, sO_OpenedWithBoot);
	} else {
		if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_OnStool)) {
			if (g_ngi->getStateId(sO_Hatch_34) == g_ngi->getStateValue(sO_Hatch_34, sO_Closed))
				state = g_ngi->getStateValue(sO_Plank_34, sO_IsClosed);
			else
				state = g_ngi->getStateValue(sO_Plank_34, sO_IsOpened);
		} else {
			state = g_ngi->getStateValue(sO_Plank_34, sO_Passive);
		}
	}

	g_ngi->setState(sO_Plank_34, state);
}

void scene34_initScene(Scene *sc) {
	g_vars->scene34_cactus = sc->findAniObjectByCopy(ANI_CACTUS_34);
	g_vars->scene34_vent = sc->findAniObjectByCopy(ANI_VENT_34);
	g_vars->scene34_hatch = sc->findAniObjectByCopy(ANI_LUK_34);
	g_vars->scene34_boot = sc->findAniObjectByCopy(ANI_BOOT_34);

	if (g_ngi->getStateId(sO_Cactus) == g_ngi->getStateValue(sO_Cactus, sO_HasGrown)) {
		Scene *oldsc = g_ngi->_currentScene;

		g_ngi->_currentScene = sc;

		g_vars->scene34_cactus->setStatic(ST_CTS34_EMPTY);
		g_vars->scene34_cactus->setPos(506, 674);
		g_vars->scene34_cactus->_z = 30;

		g_vars->scene34_cactus->setStatic(ST_CTS34_GROWNEMPTY2);
		g_vars->scene34_cactus->_flags |= 4;

		g_ngi->_currentScene = oldsc;
	}

	if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_Strolling))
		g_ngi->setState(sO_Grandma, g_ngi->getStateValue(sO_Grandma, sO_OnStool));

	sceneHandler34_setExits();

	g_vars->scene34_dudeClimbed = false;
	g_vars->scene34_dudeOnBoard = false;
	g_vars->scene34_dudeOnCactus = false;
	g_vars->scene34_fliesCountdown = g_ngi->_rnd.getRandomNumber(500) + 500;

	g_ngi->_floaters->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_34"));

	g_ngi->lift_setButton(sO_Level7, ST_LBN_7N);
	g_ngi->lift_init(sc, QU_SC34_ENTERLIFT, QU_SC34_EXITLIFT);

	g_ngi->initArcadeKeys("SC_34");
}

void scene34_initBeh() {
	g_ngi->_behaviorManager->enableAni(g_vars->scene34_cactus, ST_CTS34_GROWNEMPTY2, QU_CTS34_FALLEFT, 0);
	g_ngi->_behaviorManager->enableAni(g_vars->scene34_cactus, ST_CTS34_GROWNEMPTY2, QU_CTS34_FALLRIGHT, 0);
}

int scene34_updateCursor() {
	g_ngi->updateCursorCommon();

	if ((g_ngi->_objectIdAtCursor != ANI_STOOL_34 || getGameLoaderInventory()->getSelectedItemId() != ANI_INV_BOX)
		 && (g_ngi->_objectIdAtCursor != ANI_BOX_34 || getGameLoaderInventory()->getSelectedItemId() != ANI_INV_STOOL))
		; // emtpy
	else
		g_ngi->_cursorId = PIC_CSR_ITN_INV;

	return g_ngi->_cursorId;
}

void sceneHandler34_onLeaveBoard() {
	getCurrSceneSc2MotionController()->activate();
	getGameLoaderInteractionController()->enable();

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 1);

	g_vars->scene34_dudeOnBoard = false;
}

void sceneHandler34_onBoard() {
	getCurrSceneSc2MotionController()->deactivate();
	getGameLoaderInteractionController()->disable();

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);

	g_vars->scene34_dudeOnBoard = true;
}

void sceneHandler34_testVent() {
	if (g_ngi->_aniMan->currMovement()->_id == MV_MAN34_TURNVENT_R) {
		g_vars->scene34_hatch->setStatic(ST_LUK34_CLOSED);

		runQueue(QU_LUK34_OPEN, 0);
	} else if (g_ngi->_aniMan->currMovement()->_id == MV_MAN34_TURNVENT_L) {
		g_vars->scene34_hatch->setStatic(ST_LUK34_OPEN);

		runQueue(QU_LUK34_CLOSE, 0);
	}
}

void sceneHandler34_hideStool() {
	g_ngi->_currentScene->findAniObjectByCopy(ANI_STOOL_34)->hide();
}

void sceneHandler34_climb() {
	getCurrSceneSc2MotionController()->deactivate();
	getGameLoaderInteractionController()->disable();

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);

	g_vars->scene34_dudeClimbed = true;
}

void sceneHandler34_genFlies() {
	g_ngi->_floaters->addFly(g_ngi->_currentScene, 1072, -50, 100, 4);

	g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].countdown = 1;
	g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].exitX = 1072;
	g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].exitY = -50;

	g_vars->scene34_fliesCountdown = g_ngi->_rnd.getRandomNumber(500) + 500;
}

void sceneHandler34_fromCactus(Command *cmd) {
	if (g_ngi->_aniMan->currMovement() || g_vars->scene34_cactus->currMovement() || (g_ngi->_aniMan->_flags & 0x100)) {
		cmd->_cmd = kCmdNone;

		return;
	}

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC34_FROMCACTUS), 0, 0);

	Command *ex = new Command(ANI_MAN, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

	ex->_messageNum = 0;
	ex->_excFlags |= 3;
	ex->_z = 256;
	mq->addCommandToEnd(ex);

	ex = cmd->createClone();
	mq->addCommandToEnd(ex);

	mq->setFlags(mq->getFlags() | 1);
	mq->run(nullptr);

	g_ngi->_aniMan->_flags |= 0x100;
}

void sceneHandler34_animateLeaveBoard(Command *cmd) {
	if (!g_ngi->_aniMan->currMovement()) {
		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC34_LEAVEBOARD), 0, 0);

		mq->addCommandToEnd(cmd->createClone());
		mq->setFlags(mq->getFlags() | 1);
		mq->run(nullptr);
	}

	cmd->_cmd = kCmdNone;
}

void sceneHandler34_animateAction(Command *cmd) {
	if (g_ngi->_aniMan->currMovement())
		return;

	int ox = g_ngi->_aniMan->pivotX();
	int oy = g_ngi->_aniMan->pivotY();
	AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y);

	if (!ani || ani->_id != ANI_VENT_34) {
		int qId = 0;

		if (ox == 887) {
			if (oy != 370)
				return;

			qId = QU_SC34_FROMSTOOL;
		} else {
			if (ox != 916)
				return;

			if (oy == 286) {
				MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC34_FROMBOX), 0, 0);

				mq->addCommandToEnd(cmd->createClone());
				mq->run(nullptr);

				sceneHandler34_setExits();

				return;
			}

			if (oy != 345)
				return;

			qId = QU_SC34_FROMBOX_FLOOR;
		}

		if (qId) {
			MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(qId), 0, 0);

			mq->addCommandToEnd(cmd->createClone());
			mq->run(nullptr);
		}

		return;
	}

	if (ox == 887) {
		if (oy == 370)
			g_ngi->_aniMan->startMovement(MV_MAN34_TRYTABUR, 0, -1);

	} else if (ox == 916) {
		if (oy == 286) {
			int id = g_vars->scene34_vent->currStatics()->_id;
			if (id == ST_VNT34_UP2) {
				g_ngi->_aniMan->startMovement(MV_MAN34_TURNVENT_R, 0, -1);
			} else if (id == ST_VNT34_RIGHT3) {
				g_ngi->_aniMan->startMovement(MV_MAN34_TURNVENT_L, 0, -1);
			}
		} else if (oy == 345) {
			g_ngi->_aniMan->startMovement(MV_MAN34_TRY, 0, -1);
		}
	}
}

void sceneHandler34_showVent() {
	if (g_vars->scene34_vent->currStatics()->_id == ST_VNT34_UP2)
		g_vars->scene34_vent->setStatic(ST_VNT34_RIGHT3);
	else if (g_vars->scene34_vent->currStatics()->_id == ST_VNT34_RIGHT3)
		g_vars->scene34_vent->setStatic(ST_VNT34_UP2);

	g_vars->scene34_vent->show1(-1, -1, -1, 0);
}

void sceneHandler34_showBox() {
	g_ngi->_currentScene->findAniObjectByCopy(ANI_STOOL_34)->setStatic(ST_STL34_BOX2);
}

void sceneHandler34_showStool() {
	runQueue(QU_SC34_SHOWSTOOL, 0);
}

void sceneHandler34_unclimb() {
	getCurrSceneSc2MotionController()->activate();
	getGameLoaderInteractionController()->enable();

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 1);

	g_vars->scene34_dudeClimbed = false;
}

int sceneHandler34(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC4_HIDEBOOT:
		g_vars->scene34_boot->_flags &= 0xFFFB;
		break;

	case MSG_SC34_LEAVEBOARD:
		sceneHandler34_onLeaveBoard();
		break;

	case MSG_SC34_ONBOARD:
		sceneHandler34_onBoard();
		break;

	case MSG_SC34_TESTVENT:
		sceneHandler34_testVent();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC34_FROMCACTUS:
		g_vars->scene34_dudeOnCactus = false;

		getCurrSceneSc2MotionController()->activate();
		getGameLoaderInteractionController()->enable();

		g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 1);
		break;

	case MSG_SC34_RETRYVENT:
		if (!g_ngi->_aniMan->isIdle())
			break;

		g_ngi->_aniMan->setStatic(ST_MAN_RIGHT);
		g_ngi->_aniMan->_flags &= 0xFEFF;

		getGameLoaderInteractionController()->handleInteraction(g_ngi->_aniMan, g_vars->scene34_vent, cmd->_param);
		break;

	case MSG_SC34_ONBUMP:
		g_ngi->_behaviorManager->enableAni(g_vars->scene34_cactus, ST_CTS34_GROWNEMPTY2, QU_CTS34_FALLEFT, 1);
		g_ngi->_behaviorManager->enableAni(g_vars->scene34_cactus, ST_CTS34_GROWNEMPTY2, QU_CTS34_FALLRIGHT, 1);
		break;

	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(cmd);
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_SC22_HIDESTOOL:
		sceneHandler34_hideStool();
		break;

	case MSG_SC34_CLIMB:
		sceneHandler34_climb();
		break;

	case MSG_SC34_UNCLIMB:
		sceneHandler34_unclimb();
		break;

	case MSG_SC22_SHOWSTOOL:
		sceneHandler34_showStool();
		break;

	case MSG_SC34_SHOWBOX:
		sceneHandler34_showBox();
		break;

	case MSG_SC34_ONCACTUS:
		g_vars->scene34_dudeOnCactus = true;

		getCurrSceneSc2MotionController()->deactivate();
		getGameLoaderInteractionController()->disable();

		g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);
		break;

	case MSG_SC34_SHOWVENT:
		sceneHandler34_showVent();
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(cmd);
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case kMsgLButtonDown:
		{
			if (g_vars->scene34_dudeClimbed) {
				sceneHandler34_animateAction(cmd);
				break;
			}

			if (g_vars->scene34_dudeOnBoard) {
				sceneHandler34_animateLeaveBoard(cmd);
				break;
			}

			if (g_vars->scene34_dudeOnCactus) {
				sceneHandler34_fromCactus(cmd);
				break;
			}

			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y);

			if (ani) {
				if ((ani->_id == ANI_STOOL_34 && cmd->_param == ANI_INV_BOX) || (ani->_id == ANI_BOX_34 && cmd->_param == ANI_INV_STOOL)) {
					getGameLoaderInteractionController()->handleInteraction(g_ngi->_aniMan, g_vars->scene34_vent, cmd->_param);

					cmd->_cmd = kCmdNone;
				}

				if (ani->_id == ANI_LIFTBUTTON) {
					g_ngi->lift_animateButton(ani);

					cmd->_cmd = kCmdNone;

					break;
				}
			}

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1) || (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(cmd);
						break;
					}
				}
			}
		}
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

		--g_vars->scene34_fliesCountdown;

		if (!g_vars->scene34_fliesCountdown)
			sceneHandler34_genFlies();

		g_ngi->_floaters->onUpdate();

		g_ngi->_behaviorManager->update();

		g_ngi->startSceneTrack();
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
