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

void scene21_initScene(Scene *sc) {
	Scene *oldsc = g_ngi->_currentScene;

	g_vars->scene21_giraffeBottom = sc->findAniObjectByCopy(ANI_GIRAFFE_BOTTOM);
	g_ngi->_currentScene = sc;

	if (g_ngi->getStateId(sO_LowerPipe_21) == g_ngi->getStateValue(sO_LowerPipe_21, sO_IsOpened)) {
		g_vars->scene21_giraffeBottom->setStatic(ST_GRFB_HANG);
		g_vars->scene21_pipeIsOpen = true;
		g_vars->scene21_wigglePos = 0.0;
		g_vars->scene21_giraffeBottomX = g_vars->scene21_giraffeBottom->pivotX();
		g_vars->scene21_giraffeBottomY = g_vars->scene21_giraffeBottom->pivotY();
		g_vars->scene21_wiggleTrigger = false;
	} else {
		g_vars->scene21_pipeIsOpen = false;
	}
	g_ngi->_currentScene = oldsc;
	g_ngi->initArcadeKeys("SC_21");
}

int scene21_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_cursorId == PIC_CSR_ITN && g_ngi->_objectIdAtCursor == PIC_SC21_DTRUBA)

		g_ngi->_cursorId = PIC_CSR_GOD;

	return g_ngi->_cursorId;
}

void sceneHandler21_doWiggle() {
	g_vars->scene21_giraffeBottom->setPos((int)(cos(g_vars->scene21_wigglePos) * 4.0) + g_vars->scene21_giraffeBottom->pivotX(),
										  g_vars->scene21_giraffeBottom->pivotY());

	g_vars->scene21_wigglePos += 0.19635;

	if (g_vars->scene21_wigglePos > 6.2831853) {
		g_vars->scene21_wigglePos = 0;

		if (!g_vars->scene21_giraffeBottom->currMovement())
			g_vars->scene21_giraffeBottom->setPos(g_vars->scene21_giraffeBottomX, g_vars->scene21_giraffeBottomY);
	}
}

int sceneHandler21(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC21_UPDATEASS:
		if (g_ngi->getStateId(sO_LowerPipe_21) == g_ngi->getStateValue(sO_LowerPipe_21, sO_IsOpened)) {
			g_vars->scene21_giraffeBottom->setStatic(ST_GRFB_HANG);
			g_vars->scene21_giraffeBottom->setPos(g_vars->scene21_giraffeBottomX, g_vars->scene21_giraffeBottomY);
			g_vars->scene21_giraffeBottom->setStatic(ST_GRFB_SIT);

			g_vars->scene21_pipeIsOpen = false;

			g_ngi->setState(sO_LowerPipe_21, g_ngi->getStateValue(sO_LowerPipe_21, sO_IsClosed));
		}

		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param) ) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0))
						g_ngi->processArcade(cmd);
				}
			}
		}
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

		if (g_vars->scene21_pipeIsOpen && !g_vars->scene21_wiggleTrigger)
			sceneHandler21_doWiggle();

		g_vars->scene21_wiggleTrigger = !g_vars->scene21_wiggleTrigger;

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
