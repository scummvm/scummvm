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

void scene15_initScene(Scene *sc) {
	g_vars->scene15_chantingCountdown = 0;

	AniObject *grandma = sc->findAniObjectByCopy(ANI_GRANDMA_ASS);

	Scene *oldsc = g_ngi->_currentScene;
	g_ngi->_currentScene = sc;

	int grandmaState = g_ngi->getStateId(sO_Grandma);

	if (grandmaState == g_ngi->getStateValue(sO_Grandma, sO_In_15)) {
		grandma->setStatic(ST_GMS_BOOT);
		grandma->setPos(97, 399);
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (grandmaState == g_ngi->getStateValue(sO_Grandma, sO_In_15_1)) {
		grandma->setStatic(ST_GMS_BOOT);
		grandma->setPos(86, 399);
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (grandmaState == g_ngi->getStateValue(sO_Grandma, sO_In_15_2)) {
		grandma->setStatic(ST_GMS_BOOT);
		grandma->setPos(71, 399);
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (grandmaState == g_ngi->getStateValue(sO_Grandma, sO_In_15_3)) {
		grandma->setStatic(ST_GMS_BOOT);
		grandma->setPos(49, 399);
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (grandmaState == g_ngi->getStateValue(sO_Grandma, sO_WithoutBoot)) {
		grandma->setStatic(ST_GMS_BOOT);
		grandma->setPos(97, 399);
		grandma->setStatic(ST_GMS_BOOTLESS2);
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else {
		grandma->hide();
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsOpened));
	}

	g_vars->scene15_plusminus = sc->findAniObjectByCopy(ANI_PLUSMINUS);

	if (g_ngi->getStateId(sO_Guard_2) == g_ngi->getStateValue(sO_Guard_2, sO_Off))
		g_vars->scene15_plusminus->setCurStatics(g_vars->scene15_plusminus->getStatic(ST_PMS_MINUS));
	else
		g_vars->scene15_plusminus->setCurStatics(g_vars->scene15_plusminus->getStatic(ST_PMS_PLUS));

	g_vars->scene15_ladder = sc->findPictureObjectById(PIC_SC15_LADDER, 0);
	g_vars->scene15_boot = sc->findAniObjectByCopy(ANI_BOOT_15);

	if (g_ngi->getStateId(sO_Boot_15) != g_ngi->getStateValue(sO_Boot_15, sO_IsPresent))
		g_vars->scene15_boot->_flags &= 0xFFFB;

	g_ngi->_currentScene = oldsc;

	g_ngi->lift_setButton(sO_Level5, ST_LBN_5N);
	g_ngi->lift_init(sc, QU_SC15_ENTERLIFT, QU_SC15_EXITLIFT);
}

int scene15_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_cursorId == PIC_CSR_ITN && g_ngi->_objectIdAtCursor == PIC_SC15_LTRUBA)
		g_ngi->_cursorId = PIC_CSR_GOL;

	return g_ngi->_cursorId;
}

int sceneHandler15(Command *cmd) {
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

	case MSG_SC4_HIDEBOOT:
		g_vars->scene15_boot->_flags &= 0xFFFB;
		break;

	case MSG_SC15_STOPCHANTING:
		g_ngi->stopAllSoundInstances(SND_15_001);

		g_vars->scene15_chantingCountdown = 120;
		break;

	case MSG_SC15_ASSDRYG:
		if (g_ngi->_rnd.getRandomNumber(1)) {
			g_ngi->playSound(SND_15_011, 0);
		} else {
			g_ngi->playSound(SND_15_006, 0);
		}
		break;

	case MSG_SC15_LADDERTOBACK:
		g_vars->scene15_ladder->_z = 60;
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC15_PULL:
		if (g_vars->scene15_plusminus->currStatics()->_id == ST_PMS_MINUS) {
			g_vars->scene15_plusminus->setCurStatics(g_vars->scene15_plusminus->getStatic(ST_PMS_PLUS));
		} else {
			g_vars->scene15_plusminus->setCurStatics(g_vars->scene15_plusminus->getStatic(ST_PMS_MINUS));
		}
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(cmd);
		break;

	case kMsgLButtonDown:
		{
			if (g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY) == PIC_SC15_LADDER) {
				handleObjectInteraction(g_ngi->_aniMan, g_ngi->_currentScene->findPictureObjectById(PIC_SC15_DTRUBA, 0), cmd->_param);
				cmd->_cmd = kCmdNone;

				return 0;
			}

			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (ani && ani->_id == ANI_LIFTBUTTON) {
				g_ngi->lift_animateButton(ani);

				cmd->_cmd = kCmdNone;
			}
		}
		break;

	case kMsgLButtonUp:
		// nop
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;
		}

		if (g_vars->scene15_chantingCountdown > 0) {
			g_vars->scene15_chantingCountdown--;

			if (!g_vars->scene15_chantingCountdown)
				g_ngi->playSound(SND_15_001, 1);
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
