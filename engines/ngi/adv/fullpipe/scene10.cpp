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

#include "ngi/behavior.h"
#include "ngi/interaction.h"

namespace NGI {

namespace Fullpipe {

void scene10_initScene(Scene *sc) {
	g_vars->scene10_gum = sc->findAniObjectByCopy(ANI_GUM);
	g_vars->scene10_packet = sc->findAniObjectByCopy(ANI_PACHKA);
	g_vars->scene10_packet2 = sc->findAniObjectByCopy(ANI_PACHKA2);
	g_vars->scene10_inflater = sc->findAniObjectByCopy(ANI_NADUVATEL);
	g_vars->scene10_ladder = sc->findPictureObjectById(PIC_SC10_LADDER, 0);

	g_ngi->lift_setButton(sO_Level1, ST_LBN_1N);
	g_ngi->lift_init(sc, QU_SC10_ENTERLIFT, QU_SC10_EXITLIFT);

	if (g_ngi->getStateId(sO_Inflater) == g_ngi->getStateValue(sO_Inflater, sO_WithGum)) {
		g_vars->scene10_hasGum = 1;
	} else {
		g_vars->scene10_hasGum = 0;
		g_vars->scene10_gum->hide();
	}
}

bool sceneHandler10_inflaterIsBlind() {
	return g_vars->scene10_inflater->currMovement()
		&& g_vars->scene10_inflater->currMovement()->_id == MV_NDV_BLOW2
		&& g_vars->scene10_inflater->currMovement()->_curFrame < 42;
}

int scene10_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor == ANI_PACHKA || g_ngi->_objectIdAtCursor == ANI_GUM) {
		if (g_ngi->_cursorId == PIC_CSR_ITN) {
			if (g_vars->scene10_hasGum)
				g_ngi->_cursorId = (sceneHandler10_inflaterIsBlind() != 0) ? PIC_CSR_ITN_GREEN : PIC_CSR_ITN_RED;
			else
				g_ngi->_cursorId = PIC_CSR_DEFAULT;
		}
	}

	return g_ngi->_cursorId;
}

void sceneHandler10_clickGum() {
	if (g_vars->scene10_hasGum) {
		if (sceneHandler10_inflaterIsBlind()) {
			if (g_vars->scene10_hasGum) {
				int x = g_vars->scene10_gum->pivotX() - 139;
				int y = g_vars->scene10_gum->pivotY() - 48;

				if (abs(x - g_ngi->_aniMan->pivotX()) > 1 || abs(y - g_ngi->_aniMan->pivotY()) > 1) {
					MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, x, y, 1, ST_MAN_RIGHT);
					if (mq) {
						Command *ex = new Command(0, kCmdMessage, MSG_SC10_CLICKGUM, 0, 0, 0, 1, 0, 0, 0);
						ex->_excFlags = 2;
						mq->addCommandToEnd(ex);

						postExCommand(g_ngi->_aniMan->_id, 2, x, y, 0, -1);
					}
				} else {
					g_vars->scene10_hasGum = 0;

					runQueue(QU_SC10_TAKEGUM, 1);
				}
			}
		} else {
			g_vars->scene10_inflater->setStatic(ST_NDV_SIT);

			if (g_ngi->getStateId(sO_Inflater) == g_ngi->getStateValue(sO_Inflater, sO_WithGum))
				g_vars->scene10_inflater->startMovement(MV_NDV_DENIES, 0, -1);
			else
				g_vars->scene10_inflater->startMovement(MV_NDV_DENY_NOGUM, 0, -1);
		}
	}
}

void sceneHandler10_hideGum() {
	g_vars->scene10_gum->hide();
	g_vars->scene10_packet->hide();
	g_vars->scene10_packet2->hide();
}

void sceneHandler10_showGum() {
	if (g_vars->scene10_hasGum)
		g_vars->scene10_gum->show1(-1, -1, -1, 0);

	g_vars->scene10_packet->show1(-1, -1, -1, 0);
	g_vars->scene10_packet2->show1(-1, -1, -1, 0);
}


int sceneHandler10(Command *ex) {
	if (ex->_cmd != kCmdMessage)
		return 0;

	switch(ex->_messageNum) {
	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(ex);
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC10_LADDERTOBACK:
		g_vars->scene10_ladder->_z = 49;
		break;

	case MSG_SC10_LADDERTOFORE:
		g_vars->scene10_ladder->_z = 0;
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_SC10_CLICKGUM:
		sceneHandler10_clickGum();

		ex->_cmd = kCmdNone;
		break;

	case MSG_SC10_HIDEGUM:
		sceneHandler10_hideGum();
		break;

	case MSG_SC10_SHOWGUM:
		sceneHandler10_showGum();
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(ex);
		break;

	case kMsgLButtonDown:
		{
			if (g_ngi->_currentScene->getPictureObjectIdAtPos(ex->_sceneClickX, ex->_sceneClickY) == PIC_SC10_LADDER) {
				handleObjectInteraction(g_ngi->_aniMan, g_ngi->_currentScene->findPictureObjectById(PIC_SC10_DTRUBA, 0), ex->_param);
				ex->_cmd = kCmdNone;

				return 0;
			}

			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(ex->_sceneClickX, ex->_sceneClickY);

			if (ani && ani->_id == ANI_LIFTBUTTON) {
				g_ngi->lift_animateButton(ani);
				ex->_cmd = kCmdNone;

				return 0;
			}
		}
		break;

	case kMsgUpdate:
		{
			int res = 0;

			if (g_ngi->_aniMan2) {
				if (g_ngi->_aniMan2->pivotX() < g_ngi->_sceneRect.left + 200)
					g_ngi->_currentScene->_x = g_ngi->_aniMan2->pivotX() - g_ngi->_sceneRect.left - 300;

				if (g_ngi->_aniMan2->pivotX() > g_ngi->_sceneRect.right - 200)
					g_ngi->_currentScene->_x = g_ngi->_aniMan2->pivotX() - g_ngi->_sceneRect.right + 300;

				res = 1;
			}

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
