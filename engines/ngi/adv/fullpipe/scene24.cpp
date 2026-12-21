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

void scene24_initScene(Scene *sc) {
	g_vars->scene24_water = sc->findAniObjectByCopy(ANI_WATER24);
	g_vars->scene24_jet = sc->findAniObjectByCopy(ANI_JET24);
	g_vars->scene24_drop = sc->findAniObjectByCopy(ANI_DROP_24);

	g_vars->scene24_water->setAlpha(0xa0);
	g_vars->scene24_jet->setAlpha(0xa0);
	g_vars->scene24_drop->setAlpha(0xa0);

	Scene *oldsc = g_ngi->_currentScene;
	g_ngi->_currentScene = sc;

	if (g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Overfull)) {
		g_vars->scene24_jetIsOn = true;
		g_vars->scene24_flowIsLow = false;
	} else {
		g_vars->scene24_jet->hide();

		g_vars->scene24_jetIsOn = false;

		g_vars->scene24_water->setStatic(ST_WTR24_FLOWLOWER);

		g_vars->scene24_flowIsLow = true;
	}

	if (g_ngi->getStateId(sO_Pool) < g_ngi->getStateValue(sO_Pool, sO_Full)) {
		g_vars->scene24_waterIsOn = false;

		g_vars->scene24_water->hide();

		g_ngi->setState(sO_StairsDown_24, g_ngi->getStateValue(sO_StairsDown_24, sO_IsOpened));
	} else {
		g_vars->scene24_waterIsOn = true;

		g_ngi->setState(sO_StairsDown_24, g_ngi->getStateValue(sO_StairsDown_24, sO_IsClosed));
	}

	g_ngi->_currentScene = oldsc;
}

void scene24_setPoolState() {
	if (g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Overfull)) {
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_vars->scene24_drop, 0);

		g_ngi->playSound(SND_24_007, 1);
	} else if (g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_Full)) {
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOFLOOR, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOWATER, 1);
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOWATER2, 0);

		g_ngi->playSound(SND_24_006, 1);
	} else if (g_ngi->getStateId(sO_Pool) == g_ngi->getStateValue(sO_Pool, sO_HalfFull)) {
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOFLOOR, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOWATER, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOWATER2, 1);
	} else {
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOFLOOR, 1);
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOWATER, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene24_drop, ST_DRP24_EMPTY, QU_DRP24_TOWATER2, 0);
	}
}

int sceneHandler24(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate) {
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x < g_ngi->_sceneRect.left + 200) {
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;
			}
			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;
		}

		if (g_vars->scene24_waterIsOn && !g_vars->scene24_water->currMovement()) {
			if (g_vars->scene24_flowIsLow)
				g_vars->scene24_water->startMovement(MV_WTR24_FLOWLOWER, 0, -1);
			else
				g_vars->scene24_water->startMovement(MV_WTR24_FLOW, 0, -1);
		}

		if (g_vars->scene24_jetIsOn && !g_vars->scene24_jet->currMovement())
			g_vars->scene24_jet->startMovement(MV_JET24_FLOW, 0, -1);

		g_ngi->_behaviorManager->update();
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
