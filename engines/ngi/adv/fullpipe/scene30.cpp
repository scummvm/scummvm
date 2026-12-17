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

void scene30_enablePass(Scene *sc) {
	MovGraphLink *lnk = getSc2MctlCompoundBySceneId(sc->_sceneId)->getGraphLink(sO_WayToPipe);

	if (g_ngi->getStateId(sO_Leg) == g_ngi->getStateValue(sO_Leg, sO_WithAll))
		lnk->_flags &= 0xDFFFFFFF;
	else
		lnk->_flags |= 0x20000000;
}

void scene30_initScene(Scene *sc, int flag) {
	Scene *oldsc = g_ngi->_currentScene;

	g_vars->scene30_leg = sc->findAniObjectByCopy(ANI_LEG);
	g_ngi->_currentScene = sc;

	if (g_ngi->getStateId(sO_Leg) == g_ngi->getStateValue(sO_Leg, sO_ShowingHeel))
		g_vars->scene30_leg->setStatic(ST_LEG_UP);
	else if (g_ngi->getStateId(sO_Leg) == g_ngi->getStateValue(sO_Leg, sO_WithoutJugs))
		g_vars->scene30_leg->setStatic(ST_LEG_DOWN);
	else if (g_ngi->getStateId(sO_Leg) == g_ngi->getStateValue(sO_Leg, sO_WithBig))
		g_vars->scene30_leg->setStatic(ST_LEG_DOWN1);
	else if (g_ngi->getStateId(sO_Leg) == g_ngi->getStateValue(sO_Leg, sO_WithSmall))
		g_vars->scene30_leg->setStatic(ST_LEG_DOWN2);
	else if (g_ngi->getStateId(sO_Leg) == g_ngi->getStateValue(sO_Leg, sO_WithAll))
		g_vars->scene30_leg->setStatic(ST_LEG_EMPTY);

	g_ngi->_currentScene = oldsc;

	scene30_enablePass(sc);

	if (flag == LiftUp || flag == LiftDown)
		g_vars->scene30_liftFlag = 0;
	else
		g_vars->scene30_liftFlag = 1;

	g_ngi->lift_setButton(sO_Level8, ST_LBN_8N);

	g_ngi->lift_init(sc, QU_SC30_ENTERLIFT, QU_SC30_EXITLIFT);
}

int scene30_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_cursorId == PIC_CSR_ITN && g_ngi->_objectIdAtCursor == PIC_SC30_LTRUBA) {
		g_ngi->_cursorId = PIC_CSR_GOL;
	}
	return g_ngi->_cursorId;
}

int sceneHandler30(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch(cmd->_messageNum) {
	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(cmd);
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC30_UPDATEPATH:
		scene30_enablePass(g_ngi->_currentScene);
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(cmd);
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y);

			if (ani && ani->_id == ANI_LIFTBUTTON) {
				g_ngi->lift_animateButton(ani);

				cmd->_cmd = kCmdNone;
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

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
