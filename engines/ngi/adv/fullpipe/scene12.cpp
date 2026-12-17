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
#include "ngi/adv/fullpipe/floaters.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/behavior.h"

namespace NGI {

namespace Fullpipe {

void scene12_initScene(Scene *sc) {
	GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_12");
	g_ngi->_floaters->init(var);

	g_vars->scene12_fly = g_ngi->getStateId(sO_Fly_12);

	if (g_vars->scene12_fly)
		g_vars->scene12_flyCountdown = g_ngi->_rnd.getRandomNumber(600) + 600;

	g_ngi->setState(sO_Fly_12, g_ngi->_rnd.getRandomNumber(1));
}

void sceneHandler12_updateFloaters() {
	g_ngi->_floaters->addFly(g_ngi->_currentScene, 397, -50, 100, 6);

	g_ngi->_floaters->_flies[0].countdown = g_ngi->_rnd.getRandomNumber(5) + 4;
	g_ngi->_floaters->_flies[0].exitX = 397;
	g_ngi->_floaters->_flies[0].exitY = -50;
}

int sceneHandler12(Command *cmd) {
	int res = 0;

	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate) {
		if (g_ngi->_aniMan2) {
			if (g_ngi->_aniMan2->pivotX() < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = g_ngi->_aniMan2->pivotX() - g_ngi->_sceneRect.left - 300;

			if (g_ngi->_aniMan2->pivotX() > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = g_ngi->_aniMan2->pivotX() - g_ngi->_sceneRect.right + 300;

			res = 1;
		}

		g_vars->scene12_flyCountdown--;

		if (!g_vars->scene12_flyCountdown)
			sceneHandler12_updateFloaters();

		g_ngi->_floaters->onUpdate();

		g_ngi->_behaviorManager->update();
	}

	return res;
}

} // End of namespace Fullpipe

} // End of namespace NGI
