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


namespace NGI {

void scene26_initScene(Scene *sc) {
	g_vars->scene26_chhi = sc->findAniObjectById(ANI_CHHI, -1);
	g_vars->scene26_drop = sc->findAniObjectById(ANI_DROP_26, -1);
	g_vars->scene26_sockPic = sc->findPictureObjectById(PIC_SC26_SOCK, 0);
	g_vars->scene26_sock = sc->findAniObjectById(ANI_SOCK_26, -1);

	if (g_ngi->getStateId(sO_Hatch_26) == g_ngi->getStateValue(sO_Hatch_26, sO_WithSock)) {
		g_ngi->setState(sO_Hatch_26, g_ngi->getStateValue(sO_Hatch_26, sO_Closed));
		g_ngi->setState(sO_Sock_26, g_ngi->getStateValue(sO_Sock_26, sO_HangsOnPipe));
	}

	Interact *inter = getGameLoaderInteractionController()->findInteraction(ANI_LUK26, ANI_MAN, ANI_INV_SOCK);

	if ((g_ngi->usesXMLProject() ? g_ngi->_inventory->getItemByName("ANI_INV_VENT")->_counter : getGameLoaderInventory()->getCountItemsWithId(ANI_INV_VENT)) == 0)
		inter->_flags &= 0xFFFDFFFF;
	else
		inter->_flags |= 0x20000;

	if (g_ngi->getStateId(sO_Sock_26) == g_ngi->getStateValue(sO_Sock_26, sO_HangsOnPipe))
		g_vars->scene26_sockPic->_flags |= 4;
	else
		g_vars->scene26_sockPic->_flags &= 0xFFFB;

	if (g_ngi->getStateId(sO_Valve1_26) == g_ngi->getStateValue(sO_Valve1_26, sO_Opened))
		g_ngi->playSound(SND_26_018, 1);
}

int scene26_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor != ANI_VENT || g_ngi->_cursorId != PIC_CSR_DEFAULT) {
		if (g_ngi->_cursorId == PIC_CSR_ITN && g_ngi->_objectIdAtCursor == PIC_SC26_LTRUBA)
			g_ngi->_cursorId = PIC_CSR_GOL;

		// WORKAROUND: Fixing cursor
		if (g_ngi->_objectIdAtCursor == PIC_SC26_LTRUBA &&
			(g_ngi->_cursorId == PIC_CSR_GOU || g_ngi->_cursorId == PIC_CSR_GOD || g_ngi->_cursorId == PIC_CSR_GOR))
				g_ngi->_cursorId = PIC_CSR_GOL;
	} else {
		g_ngi->_cursorId = PIC_CSR_ITN;
	}

  return g_ngi->_cursorId;
}

void sceneHandler26_updateDrop() {
	if (g_ngi->getStateId(sO_Valve5_26) == g_ngi->getStateValue(sO_Valve5_26, sO_Closed))
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_vars->scene26_drop, 0);
	else
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_vars->scene26_drop, 1);
}

void scene26_setupDrop(Scene *sc) {
	sceneHandler26_updateDrop();
}

void sceneHandler26_showChi() {
	g_vars->scene26_chhi->setStatic(ST_CHI_EMPTY);

	runQueue(QU_CHI_SHOW, 1);
}

void sceneHandler26_updatePool() {
	if (g_ngi->getStateId(sO_Valve1_26) == g_ngi->getStateValue(sO_Valve1_26, sO_Opened))
		g_ngi->setState(sO_Pool, g_ngi->getStateValue(sO_Pool, sO_Overfull));
	else if (g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Overfull))
		g_ngi->setState(sO_Pool, g_ngi->getStateValue(sO_Pool, sO_Full));

	if (g_ngi->getStateId(sO_Valve2_26) == g_ngi->getStateValue(sO_Valve2_26, sO_Opened)) {
		if (g_ngi->getStateId(sO_Pool) >= g_ngi->getStateValue(sO_Pool, sO_Full))
			g_ngi->setState(sO_Pool, g_ngi->getStateValue(sO_Pool, sO_HalfFull));
	}

	if (g_ngi->getStateId(sO_Valve3_26) == g_ngi->getStateValue(sO_Valve3_26, sO_Opened)) {
		if (g_ngi->getStateId(sO_Pool) >= g_ngi->getStateValue(sO_Pool, sO_HalfFull))
			g_ngi->setState(sO_Pool, g_ngi->getStateValue(sO_Pool, sO_Empty));
	}
}

void sceneHandler26_hideChi() {
	g_vars->scene26_chhi->setStatic(ST_CHI_NORM);

	runQueue(QU_CHI_HIDE, 1);
}

void sceneHandler26_testVent() {
	if (!g_vars->scene26_activeVent)
		return;

	if (g_vars->scene26_activeVent->_copyId == 0) {
		if (g_ngi->getStateId(sO_Valve1_26) == g_ngi->getStateValue(sO_Valve1_26, sO_Opened))
			g_ngi->stopAllSoundInstances(SND_26_018);
		else
			g_ngi->playSound(SND_26_018, 1);

		if (g_ngi->getStateId(sO_Valve2_26) == g_ngi->getStateValue(sO_Valve2_26, sO_Opened)) {
			runQueue(QU_SC26_AUTOCLOSE2, 0);

			g_ngi->playSound(SND_26_020, 0);
		}

		if (g_ngi->getStateId(sO_Valve3_26) == g_ngi->getStateValue(sO_Valve3_26, sO_Opened)) {
			runQueue(QU_SC26_AUTOCLOSE3, 0);

			g_ngi->playSound(SND_26_020, 0);
		}
	} else if (g_vars->scene26_activeVent->_copyId == 1) {
		if (g_ngi->getStateId(sO_Valve2_26) == g_ngi->getStateValue(sO_Valve2_26, sO_Opened))
			g_ngi->playSound(SND_26_020, 0);
		else
			g_ngi->playSound(SND_26_019, 0);

		if (g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Overfull)
			|| g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Full))
			g_ngi->playSound(SND_26_003, 0);

		if (g_ngi->getStateId(sO_Valve1_26) == g_ngi->getStateValue(sO_Valve1_26, sO_Opened)) {
			g_ngi->stopAllSoundInstances(SND_26_018);

			runQueue(QU_SC26_AUTOCLOSE1, 0);
		}
	} else if (g_vars->scene26_activeVent->_copyId == 2) {
		if (g_ngi->getStateId(sO_Valve3_26) == g_ngi->getStateValue(sO_Valve3_26, sO_Opened))
			g_ngi->playSound(SND_26_020, 0);
		else
			g_ngi->playSound(SND_26_019, 0);

		if (g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Overfull)
			 || g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Full)
			 || g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_HalfFull))
			g_ngi->playSound(SND_26_003, 0);

		if (g_ngi->getStateId(sO_Valve1_26) == g_ngi->getStateValue(sO_Valve1_26, sO_Opened)) {
			g_ngi->stopAllSoundInstances(SND_26_018);

			runQueue(QU_SC26_AUTOCLOSE1, 0);
		}
	}
}

void sceneHandler26_showVent() {
	if (g_vars->scene26_activeVent) {
		int id = g_vars->scene26_activeVent->currStatics()->_staticsId;

		if (id == ST_VNT26_UP2) {
			g_vars->scene26_activeVent->setStatic(ST_VNT26_RIGHT2);
		} else {
			if (id != ST_VNT26_RIGHT2)
				return;

			g_vars->scene26_activeVent->setStatic(ST_VNT26_UP2);
		}
		g_vars->scene26_activeVent->show1(-1, -1, -1, 0);
	}
}

void sceneHandler26_hideVent() {
	if (g_vars->scene26_activeVent)
		g_vars->scene26_activeVent->hide();
}

void sceneHandler26_animateVents(AniObject *ani) {
	int qId = 0;

	switch (ani->_copyId) {
	case 0:
		if (g_ngi->getStateId(sO_Valve1_26) == g_ngi->getStateValue(sO_Valve1_26, sO_Closed)) {
			qId = QU_SC26_OPEN1;
		} else {
			qId = QU_SC26_CLOSE1;
		}
		break;

	case 1:
		if (g_ngi->getStateId(sO_Valve2_26) == g_ngi->getStateValue(sO_Valve2_26, sO_Closed)) {
			qId = QU_SC26_OPEN2;
		} else {
			qId = QU_SC26_CLOSE2;
		}
		break;

	case 2:
		if (g_ngi->getStateId(sO_Valve3_26) == g_ngi->getStateValue(sO_Valve3_26, sO_Closed)) {
			qId = QU_SC26_OPEN3;
		} else {
			qId = QU_SC26_CLOSE3;
		}
		break;

	case 3:
		if (g_ngi->getStateId(sO_Valve4_26) == g_ngi->getStateValue(sO_Valve4_26, sO_Closed)) {
			qId = QU_SC26_OPEN4;
		} else {
			qId = QU_SC26_CLOSE4;
		}
		break;

	case 4:
		if (g_ngi->getStateId(sO_Valve5_26) == g_ngi->getStateValue(sO_Valve5_26, sO_Closed)) {
			qId = QU_SC26_OPEN5;
		} else {
			qId = QU_SC26_CLOSE5;
		}
		break;

	default:
		return;
	}

	if (qId) {
		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(qId), 0, 0);

		mq->setFlags(mq->getFlags() | 1);
		mq->run(nullptr);
	}
}

void sceneHandler26_clickVent(AniObject *ani, Command *cmd) {
	if (ani->_copyId || g_ngi->getStateId(sO_Hatch_26) != g_ngi->getStateValue(sO_Hatch_26, sO_Opened)) {
		if (g_ngi->_aniMan->isIdle() && !(g_ngi->_aniMan->_flags & 0x100)) {
			g_vars->scene26_activeVent = ani;

			int x = ani->pivotX() - 20;
			int y = ani->pivotY() + 61;

			if (abs(x - g_ngi->_aniMan->pivotX()) > 1 || abs(y - g_ngi->_aniMan->pivotY()) > 1 || g_ngi->_aniMan->currMovement() || g_ngi->_aniMan->currStatics()->_staticsId != ST_MAN_UP) {
				MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, x, y, 1, ST_MAN_UP);

				if (mq) {
					Command *ex = new Command(0, kCmdMessage, MSG_SC26_CLICKVENT, 0, 0, 0, 1, 0, 0, 0);

					ex->_excFlags |= 3;
					ex->_param = ani->_copyId;

					mq->addCommandToEnd(ex);

					postExCommand(g_ngi->_aniMan->_id, 2, x, y, 0, -1);
				}
			} else {
				sceneHandler26_animateVents(ani);
			}
		}
	}

	cmd->_cmd = kCmdNone;
}

int sceneHandler26(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC26_UPDATEDROP:
		sceneHandler26_updateDrop();
		break;

	case MSG_SC26_SHOWCHI:
		sceneHandler26_showChi();
		break;

	case MSG_SC26_UPDATEPOOL:
		sceneHandler26_updatePool();
		break;

	case MSG_SC26_HIDECHI:
		sceneHandler26_hideChi();
		break;

	case MSG_SC26_TESTVENT:
		sceneHandler26_testVent();
		break;

	case MSG_SC26_SHOWVENT:
		sceneHandler26_showVent();
		break;

	case MSG_SC26_CLICKVENT:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectById(ANI_VENT, cmd->_param);

			if (ani && ani->_id == ANI_VENT) {
				sceneHandler26_clickVent(ani, cmd);
			}
		}
		break;

	case MSG_SC26_HIDEVENT:
		sceneHandler26_hideVent();
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (ani && ani->_id == ANI_VENT) {
				sceneHandler26_clickVent(ani, cmd);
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
		}

		g_ngi->_behaviorManager->update();

		g_ngi->startSceneTrack();

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace NGI
