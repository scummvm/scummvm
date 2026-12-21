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
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/messages.h"
#include "ngi/behavior.h"

namespace NGI {

namespace Fullpipe {

void scene07_initScene(Scene *sc) {
	g_vars->scene07_lukeAnim = nullptr;
	g_vars->scene07_lukePercent = 0;
	g_vars->scene07_plusMinus = sc->findAniObjectByCopy(ANI_PLUSMINUS);

	if (g_ngi->getStateId(sO_Guard_1) == g_ngi->getStateValue(sO_Guard_1, sO_Off))
		g_vars->scene07_plusMinus->setCurStatics(g_vars->scene07_plusMinus->getStatic(ST_PMS_MINUS));
	else
		g_vars->scene07_plusMinus->setCurStatics(g_vars->scene07_plusMinus->getStatic(ST_PMS_PLUS));

	if (g_ngi->getStateId(sO_HareTheNooksiter) == g_ngi->getStateValue(sO_HareTheNooksiter, sO_WithoutHandle)) {
		Scene *oldsc = g_ngi->_currentScene;

		g_ngi->_currentScene = sc;

		sc->findAniObjectByCopy(ANI_CORNERSITTER)->setStatic(ST_CST_HANDLELESS);

		g_ngi->_currentScene = oldsc;
	}
}

void sceneHandler07_openLuke() {
	AniObject *luke = g_ngi->_currentScene->findAniObjectByCopy(ANI_LUKE);

	luke->setStatic(ST_LUK_OPEN);
	luke->show1(-1, -1, -1, 0);

	if (g_vars->scene07_lukeAnim) {
		g_vars->scene07_lukeAnim->_percent = g_vars->scene07_lukePercent;
	} else {
		AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_CORNERSITTER);

		g_vars->scene07_lukeAnim = g_ngi->_behaviorManager->getAniQueue(ani, ST_CST_HANDLELESS, QU_CST_CLOSELUKE);

		g_vars->scene07_lukeAnim->_percent = g_vars->scene07_lukePercent;
	}
}

void sceneHandler07_closeLuke() {
	g_ngi->_currentScene->findAniObjectByCopy(ANI_LUKE)->setStatic(ST_LUK_CLOSED);

	if (!g_vars->scene07_lukeAnim) {
		AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_CORNERSITTER);

		g_vars->scene07_lukeAnim = g_ngi->_behaviorManager->getAniQueue(ani, ST_CST_HANDLELESS, QU_CST_CLOSELUKE);
	}

	g_vars->scene07_lukePercent = g_vars->scene07_lukeAnim->_percent;
	g_vars->scene07_lukeAnim->_percent = 0;

	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_HOOLIGAN);

	ani->setStatic(ST_HGN_LUKE);
	ani->show1(-1, -1, -1, 0);
}

void sceneHandler07_hideLuke() {
	g_ngi->_currentScene->findAniObjectByCopy(ANI_LUKE)->hide();

	Movement *mov = g_ngi->_currentScene->findAniObjectByCopy(ANI_CORNERSITTER)->currMovement();

	if (mov) {
		if (mov->_id == MV_CST_CLOSELUKE) {
			AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_HOOLIGAN);

			ani->setStatic(ST_HGN_LOOK);
			ani->_flags &= 0xFFFB;
		}
	}
}

void sceneHandler07_showBox() {
	AniObject *box = g_ngi->_currentScene->findAniObjectByCopy(ANI_SC7_BOX);

	box->show1(492, 474, MV_SC7_BOX_default, 0);
	box->_z = 25;
}

void sceneHandler07_hideBox() {
	g_ngi->_currentScene->findAniObjectByCopy(ANI_SC7_BOX)->hide();
}

int sceneHandler07(Command *ex) {
	if (ex->_cmd != kCmdMessage)
		return 0;

	switch(ex->_messageNum) {
	case MSG_SC7_OPENLUKE:
		sceneHandler07_openLuke();
		break;

	case MSG_SC7_PULL:
		if (g_vars->scene07_plusMinus->currStatics()->_id == ST_PMS_MINUS) {
			g_vars->scene07_plusMinus->setCurStatics(g_vars->scene07_plusMinus->getStatic(ST_PMS_PLUS));
		} else {
			g_vars->scene07_plusMinus->setCurStatics(g_vars->scene07_plusMinus->getStatic(ST_PMS_MINUS));
		}
		break;

	case MSG_SC7_CLOSELUKE:
		sceneHandler07_closeLuke();
		break;

	case MSG_SC7_HIDELUKE:
		sceneHandler07_hideLuke();
		break;

	case MSG_SC7_SHOWBOX:
		sceneHandler07_showBox();
		break;

	case MSG_SC7_HIDEBOX:
		sceneHandler07_hideBox();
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
