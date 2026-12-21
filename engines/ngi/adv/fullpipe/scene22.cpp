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

void scene22_initScene(Scene *sc) {
	g_vars->scene22_bag = sc->findAniObjectByCopy(ANI_MESHOK);

	Scene *oldsc = g_ngi->_currentScene;
	g_ngi->_currentScene = sc;

	g_vars->scene22_giraffeMiddle = sc->findAniObjectByCopy(ANI_GIRAFFE_MIDDLE);
	g_vars->scene22_dudeIsOnStool = false;
	g_vars->scene22_interactionIsDisabled = false;
	g_vars->scene22_craneIsOut = true;

	if (g_ngi->getStateId(sO_Bag_22) == g_ngi->getStateValue(sO_Bag_22, sO_NotFallen))
		g_vars->scene22_numBagFalls = 0;
	else if (g_ngi->getStateId(sO_Bag_22) == g_ngi->getStateValue(sO_Bag_22, sO_FallenOnce))
		g_vars->scene22_numBagFalls = 1;
	else if ( g_ngi->getStateId(sO_Bag_22) == g_ngi->getStateValue(sO_Bag_22, sO_FallenTwice))
		g_vars->scene22_numBagFalls = 2;
	else {
		g_vars->scene22_numBagFalls = 3;
		g_vars->scene22_craneIsOut = false;
	}


	if ( g_ngi->getStateId(sO_LowerPipe_21) == g_ngi->getStateValue(sO_LowerPipe_21, sO_IsOpened))
		g_vars->scene22_giraffeMiddle->setStatic(ST_GRFM_AFTER);
	else
		g_vars->scene22_giraffeMiddle->setStatic(ST_GRFM_NORM);

	g_ngi->_currentScene = oldsc;

	g_ngi->initArcadeKeys("SC_22");
}

int scene22_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor != ANI_HANDLE_L)
		return g_ngi->_cursorId;

	int sel = g_ngi->_inventory2->getSelectedItemId();

	if (!sel) {
		g_ngi->_cursorId = PIC_CSR_ITN;
		return g_ngi->_cursorId;
	}

	if (g_vars->scene22_dudeIsOnStool || (sel != ANI_INV_STOOL && sel != ANI_INV_BOX))
		; //empty
	else
		g_ngi->_cursorId = PIC_CSR_ITN_INV;

	return g_ngi->_cursorId;
}

void scene22_setBagState() {
	if (g_vars->scene22_craneIsOut) {
		g_ngi->_behaviorManager->enableAni(g_vars->scene22_bag, ST_MSH_SIT, QU_MSH_CRANEOUT, 1);
		g_ngi->_behaviorManager->enableAni(g_vars->scene22_bag, ST_MSH_SIT, QU_MSH_MOVE, 0);
	} else {
		g_ngi->_behaviorManager->enableAni(g_vars->scene22_bag, ST_MSH_SIT, QU_MSH_CRANEOUT, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene22_bag, ST_MSH_SIT, QU_MSH_MOVE, 1);
	}
}

void sceneHandler22_showStool() {
	runQueue(QU_SC22_SHOWSTOOL, 0);
}

void sceneHandler22_hideStool() {
	g_ngi->_currentScene->findAniObjectByCopy(ANI_TABURETTE)->hide();
}

void sceneHandler22_onHandleDown() {
	if (g_vars->scene22_bag->currStatics()->_id == ST_MSH_SIT) {
		runQueue(QU_MSH_CRANEOUT, 1);
		g_vars->scene22_interactionIsDisabled = false;
	} else {
		++g_vars->scene22_numBagFalls;

		int qid;

		if (g_vars->scene22_numBagFalls == 3) {
			runQueue(QU_SC22_FALLSACK_GMA, 1);
			qid = QU_SC22_FALLBROOM;
		} else {
			qid = QU_SC22_FALLSACK;
		}

		runQueue(qid, 1);

		int state;

		if (g_vars->scene22_numBagFalls) {
			if (g_vars->scene22_numBagFalls == 1) {
				state = g_ngi->getStateValue(sO_Bag_22, sO_FallenOnce);
			} else if (g_vars->scene22_numBagFalls == 2) {
				state = g_ngi->getStateValue(sO_Bag_22, sO_FallenTwice);
			} else {
				state = g_ngi->getStateValue(sO_Bag_22, sO_BrushHasFallen);
			}
		} else {
			state = g_ngi->getStateValue(sO_Bag_22, sO_NotFallen);
		}

		g_ngi->setState(sO_Bag_22, state);
	}

	g_vars->scene22_craneIsOut = true;

	g_ngi->_behaviorManager->enableAni(g_vars->scene22_bag, ST_MSH_SIT, QU_MSH_CRANEOUT, 1);
	g_ngi->_behaviorManager->enableAni(g_vars->scene22_bag, ST_MSH_SIT, QU_MSH_MOVE, 0);
}

void sceneHandler22_fromStool(Command *cmd) {
	if (g_ngi->_aniMan->isIdle() && !(g_ngi->_aniMan->_flags & 0x100)) {
		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC22_FROMSTOOL), 0, 0);

		mq->addCommandToEnd(cmd->createClone());
		mq->setFlags(mq->getFlags() | 1);
		mq->run(nullptr);
	}
}

void sceneHandler22_stoolLogic(Command *cmd) {
	AniObject *ani;
	MessageQueue *mq;
	int xpos;
	int manId;

	if (g_ngi->_aniMan->isIdle() && !(g_ngi->_aniMan->_flags & 0x100)) {
		if (cmd->_param == ANI_INV_STOOL) {
			if (abs(841 - g_ngi->_aniMan->pivotX()) <= 1) {
				if (abs(449 - g_ngi->_aniMan->pivotY()) <= 1) {
					runQueue(QU_SC22_PUTSTOOL, 1);
					g_vars->scene22_interactionIsDisabled = true;

					return;
				}
			}
			goto LABEL_13;
		}

		if (cmd->_param == ANI_INV_BOX) {
			ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_TABURETTE);
			if (!ani || !(ani->_flags & 4)) {
				if (abs(841 - g_ngi->_aniMan->pivotX()) <= 1) {
					if (abs(449 - g_ngi->_aniMan->pivotY()) <= 1) {
						runQueueByIdWithAni(g_ngi->_aniMan, QU_SC22_TRYBOX, 1);
						return;
					}
				}
			LABEL_13:
				xpos = 841;
				manId = ST_MAN_RIGHT;
			LABEL_31:
				mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, xpos, 449, 1, manId);

				if (!mq)
					return;

				mq->addCommandToEnd(cmd->createClone());

				postExCommand(g_ngi->_aniMan->_id, 2, 841, 449, 0, -1);
				return;
			}
		} else {
			if (cmd->_param)
				return;

			if (g_vars->scene22_dudeIsOnStool) {
				if (g_ngi->_aniMan->currMovement())
					return;

				runQueue(QU_SC22_HANDLEDOWN, 1);

				g_vars->scene22_interactionIsDisabled = true;
				return;
			}

			ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_TABURETTE);
			if (ani && (ani->_flags & 4)) {
				int x = g_ngi->_aniMan->pivotX();
				int y = g_ngi->_aniMan->pivotY();

				if (sqrt((double)((841 - x) * (841 - x) + (449 - y) * (449 - y)))
					< sqrt((double)((1075 - x) * (1075 - x) + (449 - y) * (449 - y)))) {
					if (abs(841 - x) <= 1) {
						if (abs(449 - y) <= 1) {
							runQueue(QU_SC22_TOSTOOL, 1);

							g_vars->scene22_interactionIsDisabled = true;
							return;
						}
					}
					goto LABEL_13;
				}

				if (abs(1075 - x) > 1 || abs(449 - y) > 1) {
					xpos = 1075;
					manId = ST_MAN_RIGHT | 0x4000;
					goto LABEL_31;
				}

				AniHandler mgm;
				MakeQueueStruct mkQueue;

				mgm.attachObject(ANI_MAN);
				mkQueue.ani = g_ngi->_aniMan;
				mkQueue.staticsId2 = ST_MAN_RIGHT;
				mkQueue.x1 = 934;
				mkQueue.y1 = 391;
				mkQueue.destZ = 10;
				mkQueue.staticsId1 = 0x4145;
				mkQueue.x2 = 981;
				mkQueue.y2 = 390;
				mkQueue.cycleCount = 1;
				mkQueue.flags = 127;
				mkQueue.movementId = rMV_MAN_TURN_SRL;

				mq = mgm.makeRunQueue(&mkQueue);

				Command *ex = mq->getCommandByIndex(0);

				mq->removeCommand(0, 0);

				delete mq;

				mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC22_TOSTOOL_R), 0, 0);

				mq->addCommand(2, ex);
				mq->setFlags(mq->getFlags() | 1);
				mq->run(nullptr);

				g_vars->scene22_interactionIsDisabled = true;
			} else {
				if (abs(1010 - g_ngi->_aniMan->pivotX()) <= 1) {
					if (abs(443 - g_ngi->_aniMan->pivotY()) <= 1) {
						runQueue(QU_SC22_TRYHANDLE, 1);
						return;
					}
				}

				mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, 1010, 443, 1, ST_MAN_UP);

				if (mq) {
					mq->addCommandToEnd(cmd->createClone());

					postExCommand(g_ngi->_aniMan->_id, 2, 1010, 443, 0, -1);
					return;
				}
			}
		}
	}
}

int sceneHandler22(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC22_CRANEOUT_GMA:
		runQueue(QU_MSH_CRANEOUT_GMA, 1);
		break;

	case MSG_SC22_CHECKGMABOOT:
		if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_In_15)) {
			g_ngi->setState(sO_Boot_15, g_ngi->getStateValue(sO_Boot_15, sO_IsPresent));
		}
		break;

	case MSG_SC22_SHOWSTOOL:
		sceneHandler22_showStool();
		break;

	case MSG_SC22_HIDESTOOL:
		sceneHandler22_hideStool();
		break;

	case MSG_SC22_FROMSTOOL:
		g_vars->scene22_dudeIsOnStool = false;
		g_vars->scene22_interactionIsDisabled = false;

		getCurrSceneSc2MotionController()->activate();
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 1);
		break;

	case MSG_SC22_ONSTOOL:
		g_vars->scene22_dudeIsOnStool = true;
		getCurrSceneSc2MotionController()->deactivate();
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);
		break;

	case MSG_SC22_HANDLEDOWN:
		sceneHandler22_onHandleDown();
		break;

	case kMsgLButtonDown:
		if (!g_vars->scene22_interactionIsDisabled) {
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (ani && ani->_id == ANI_HANDLE_L) {
				sceneHandler22_stoolLogic(cmd);
				return 0;
			}

			if (!g_vars->scene22_dudeIsOnStool) {
				if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
					int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
					PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

					if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
						if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
							|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
							g_ngi->processArcade(cmd);
							return 0;
						}
					}
				}
				return 0;
			}

			if (g_ngi->_aniMan->currStatics()->_id == ST_MAN_RIGHT && !g_ngi->_aniMan->currMovement()) {
				sceneHandler22_fromStool(cmd);

				return 0;
			}
		}

		cmd->_cmd = kCmdNone;
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x <= g_ngi->_sceneWidth - 460) {
				if (x < g_ngi->_sceneRect.left + 200)
					g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;
			} else {
				g_ngi->_currentScene->_x = g_ngi->_sceneWidth - x;
			}

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;

			g_ngi->sceneAutoScrolling();
		}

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
