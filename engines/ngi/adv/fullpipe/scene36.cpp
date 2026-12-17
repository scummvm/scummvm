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

void scene36_initScene(Scene *sc) {
	g_vars->scene36_rotohrust = sc->findAniObjectByCopy(ANI_ROTOHRUST);
	g_vars->scene36_scissors = sc->findAniObjectByCopy(ANI_SCISSORS_36);
}

int scene36_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_cursorId != PIC_CSR_ITN || g_ngi->_objectIdAtCursor != ANI_ROTOHRUST) {
		if (g_ngi->_objectIdAtCursor == PIC_SC36_MASK && g_ngi->_cursorId == PIC_CSR_DEFAULT && (g_vars->scene36_scissors->_flags & 4))
			g_ngi->_cursorId = PIC_CSR_ITN;
	} else if (g_vars->scene36_rotohrust->currStatics()->_id == ST_RHT_OPEN)
		g_ngi->_cursorId = PIC_CSR_GOL;

	return g_ngi->_cursorId;
}

int sceneHandler36(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY) == PIC_SC36_MASK)
			if (g_vars->scene36_scissors)
				if (g_vars->scene36_scissors->_flags & 4)
					if (g_ngi->_aniMan->isIdle())
						if (!(g_ngi->_aniMan->_flags & 0x100) && g_ngi->_msgObjectId2 != g_vars->scene36_scissors->_id ) {
							handleObjectInteraction(g_ngi->_aniMan, g_vars->scene36_scissors, cmd->_param);

							cmd->_cmd = kCmdNone;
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

} // End of namespace Fullpipe

} // End of namespace NGI
