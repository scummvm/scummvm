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
#include "ngi/fullpipe/floaters.h"


namespace NGI {

// Android timers are milliseconds, 83 ms per Windows tick (CSc02Controller: 8300 * rand + 12450 and 41500 * rand + 83000).
static int scene02_randomDelay(int rangeTicks, int baseTicks) {
	const int scale = g_ngi->isAndroidFullPipe() ? 83 : 1;
	return rangeTicks * scale * g_ngi->_rnd.getRandomNumber(32767) / 32767 + baseTicks * scale;
}

void scene02_initScene(Scene *sc) {
	g_vars->scene02_guvTheDrawer = sc->findAniObjectById(ANI_DADAYASHIK, -1);

	if (g_ngi->getStateId(sO_GuvTheDrawer) == g_ngi->getStateValue(sO_GuvTheDrawer, sO_IsSleeping)) {
		Scene *s = g_ngi->_currentScene;

		g_ngi->_currentScene = sc;
		g_vars->scene02_guvTheDrawer->setStatic(ST_DYAS_LIES);
		g_ngi->_currentScene = s;
	}

	g_vars->scene02_boxDelay = 0;

	AniObject *box = sc->findAniObjectById(ANI_SC2_BOX, -1);

	if (box && box->_flags & 4) {
		g_vars->scene02_boxOpen = false;
	} else {
		g_vars->scene02_boxOpen = true;
		g_vars->scene02_boxDelay = scene02_randomDelay(100, 150);
	}

	g_ngi->_floaters->init(g_ngi->_gameLoader->_gameVar->getSubVarByName("SC_2"));
}

void sceneHandler02_ladderClick() {
	handleObjectInteraction(g_ngi->_aniMan2, g_ngi->_currentScene->findPictureObjectById(PIC_SC2_DTRUBA, 0), 0);
}

void sceneHandler02_onShowLadder() {
	g_ngi->_currentScene->findPictureObjectById(PIC_SC2_LADDER, 0)->_flags |= 4;
}

void sceneHandler02_onHideLadder() {
	g_ngi->_currentScene->findPictureObjectById(PIC_SC2_LADDER, 0)->_flags &= 0xfffb;
	g_ngi->_aniMan2->_z = 25;
}

int sceneHandler02(Command *ex) {
	int res = 0;

	if (ex->_cmd != kCmdMessage)
		return 0;

	switch(ex->_messageNum) {
	case MSG_SC2_LADDERCLICK:
		sceneHandler02_ladderClick();
		break;

	case MSG_SC2_SHOWLADDER:
		sceneHandler02_onShowLadder();
		break;

	case MSG_SC2_PUTMANUP:
		g_ngi->_aniMan2->_z = 0;
		break;

	case MSG_SC2_HIDELADDER:
		sceneHandler02_onHideLadder();
		break;

	case kMsgUpdate:
		// Android: CFPController scrolls, Scene::update drives behaviors and audio.
		if (g_ngi->_aniMan2 && !g_ngi->isAndroidFullPipe()) {
			if (g_ngi->_aniMan2->_x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = g_ngi->_aniMan2->_x - g_ngi->_sceneRect.left - 300;

			if (g_ngi->_aniMan2->_x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = g_ngi->_aniMan2->_x - g_ngi->_sceneRect.right + 300;

			res = 1;
		}

		if (g_vars->scene02_boxOpen) {
			if (g_vars->scene02_boxDelay >= 1) {
				g_vars->scene02_boxDelay -= g_ngi->isAndroidFullPipe() ? ex->_param : 1;
			} else if (g_ngi->_floaters->_flies.size() >= 1) {
				if (g_ngi->_floaters->_flies[0].y == -50) {
					g_ngi->_floaters->deleteAllFlies();
					g_vars->scene02_boxOpen = false;
					g_vars->scene02_boxDelay = scene02_randomDelay(100, 150);
				} else {
					g_ngi->_floaters->_flies[0].targetY = -50;
				}
			} else {
				g_ngi->_floaters->addFly(g_ngi->_currentScene, g_ngi->_rnd.getRandomNumber(700) + 100, -50, 0, 0);
				g_vars->scene02_boxDelay = scene02_randomDelay(500, 1000);
			}
		}

		g_ngi->_floaters->onUpdate(g_ngi->isAndroidFullPipe() ? ex->_param : 1);
		if (!g_ngi->isAndroidFullPipe()) {
			g_ngi->_behaviorManager->update();

			g_ngi->startSceneTrack();
		}
		break;

	default:
		break;
	}

	return res;
}

} // End of namespace NGI
