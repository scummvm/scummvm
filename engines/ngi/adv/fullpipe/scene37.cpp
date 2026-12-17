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

Ring::Ring() {
	ani = nullptr;
	x = 0;
	y = 0;
	numSubRings = 0;

	for (int i = 0; i < 10; i++)
		subRings[i] = 0;

	state = false;
}

void scene37_initScene(Scene *sc) {
	Ring *ring;
	AniObject *ani;

	for (uint i = 0; i < g_vars->scene37_rings.size(); i++)
		delete g_vars->scene37_rings[i];

	g_vars->scene37_rings.clear();

	g_vars->scene37_lastDudeX = -1;

	ring = new Ring();
	ani = sc->findAniObjectById(ANI_GUARD_37, 0);
	ring->ani = ani;
	ring->x = ani->pivotX() - 40;
	ring->y = ani->pivotX() + 40;
	ring->numSubRings = 3;
	ring->subRings[0] = 1;
	ring->subRings[1] = 4;
	ring->subRings[2] = 8;
	ring->state = false;
	g_vars->scene37_rings.push_back(ring);

	ring = new Ring();
	ani = sc->findAniObjectById(ANI_GUARD_37, 1);
	ring->ani = ani;
	ring->x = ani->pivotX() - 40;
	ring->y = ani->pivotX() + 40;
	ring->numSubRings = 3;
	ring->subRings[0] = 2;
	ring->subRings[1] = 5;
	ring->subRings[2] = 9;
	ring->state = false;
	g_vars->scene37_rings.push_back(ring);

	ring = new Ring();
	ani = sc->findAniObjectById(ANI_GUARD_37, 2);
	ring->ani = ani;
	ring->x = ani->pivotX() - 40;
	ring->y = ani->pivotX() + 40;
	ring->numSubRings = 3;
	ring->subRings[0] = 3;
	ring->subRings[1] = 7;
	ring->subRings[2] = 11;
	ring->state = false;
	g_vars->scene37_rings.push_back(ring);

	g_ngi->setState(sO_LeftPipe_37, g_ngi->getStateValue(sO_LeftPipe_37, sO_IsClosed));

	Scene *oldsc = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;

	g_vars->scene37_pipeIsOpen = false;

	g_vars->scene37_plusMinus1 = sc->findAniObjectById(ANI_PLUSMINUS, 1);

	for (int i = 0; i < g_vars->scene37_rings[0]->numSubRings; i++) {
		ani = g_ngi->_currentScene->findAniObjectById(ANI_RING, g_vars->scene37_rings[0]->subRings[i]);

		if (g_ngi->getStateId(sO_Guard_1) == g_ngi->getStateValue(sO_Guard_1, sO_On)) {
			g_vars->scene37_plusMinus1->setCurStatics(g_vars->scene37_plusMinus1->getStatic(ST_PMS_PLUS));
			ani->setStatic(ST_RNG_OPEN);
		} else {
			g_vars->scene37_plusMinus1->setCurStatics(g_vars->scene37_plusMinus1->getStatic(ST_PMS_MINUS));
			ani->setStatic(ST_RNG_CLOSED2);
		}
	}

	g_vars->scene37_plusMinus2 = sc->findAniObjectById(ANI_PLUSMINUS, 2);

	for (int i = 0; i < g_vars->scene37_rings[1]->numSubRings; i++) {
		ani = g_ngi->_currentScene->findAniObjectById(ANI_RING, g_vars->scene37_rings[1]->subRings[i]);

		if (g_ngi->getStateId(sO_Guard_2) == g_ngi->getStateValue(sO_Guard_2, sO_On)) {
			g_vars->scene37_plusMinus2->setCurStatics(g_vars->scene37_plusMinus2->getStatic(ST_PMS_PLUS));
			ani->setStatic(ST_RNG_OPEN);
		} else {
			g_vars->scene37_plusMinus2->setCurStatics(g_vars->scene37_plusMinus2->getStatic(ST_PMS_MINUS));
			ani->setStatic(ST_RNG_CLOSED2);
		}
	}

	g_vars->scene37_plusMinus3 = sc->findAniObjectById(ANI_PLUSMINUS, 3);

	for (int i = 0; i < g_vars->scene37_rings[2]->numSubRings; i++) {
		ani = g_ngi->_currentScene->findAniObjectById(ANI_RING, g_vars->scene37_rings[2]->subRings[i]);

		if (g_ngi->getStateId(sO_Guard_3) == g_ngi->getStateValue(sO_Guard_3, sO_On)) {
			g_vars->scene37_plusMinus3->setCurStatics(g_vars->scene37_plusMinus3->getStatic(ST_PMS_PLUS));
			ani->setStatic(ST_RNG_OPEN);
		} else {
			g_vars->scene37_plusMinus3->setCurStatics(g_vars->scene37_plusMinus3->getStatic(ST_PMS_MINUS));
			ani->setStatic(ST_RNG_CLOSED2);
		}
	}

	g_ngi->_currentScene = oldsc;

	g_ngi->initArcadeKeys("SC_37");
}

int scene37_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_cursorId == PIC_CSR_ITN && g_ngi->_objectIdAtCursor == PIC_SC37_MASK) {
		if (g_vars->scene37_pipeIsOpen)
			g_ngi->_cursorId = PIC_CSR_GOL;
	}

	return g_ngi->_cursorId;
}

void sceneHandler37_updateRing(int ringNum) {
	g_vars->scene37_rings[ringNum]->ani->setStatic(ST_GRD37_STAND);
	g_vars->scene37_rings[ringNum]->ani->startMovement(MV_GRD37_PULL, 0, -1);
	g_vars->scene37_rings[ringNum]->state = !g_vars->scene37_rings[ringNum]->state;

	AniObject *ani;

	for (int i = 0; i < g_vars->scene37_rings[ringNum]->numSubRings; i++) {
		ani = g_ngi->_currentScene->findAniObjectById(ANI_RING, g_vars->scene37_rings[ringNum]->subRings[i]);

		if ((ani->currMovement() && ani->currMovement()->_id != MV_RNG_CLOSE) || ani->currStatics()->_id != ST_RNG_CLOSED2) {
			ani->setStatic(ST_RNG_OPEN);
			ani->startMovement(MV_RNG_CLOSE, 0, -1);
		} else {
			ani->setStatic(ST_RNG_CLOSED2);
			ani->startMovement(MV_RNG_OPEN, 0, -1);
		}
	}

	g_vars->scene37_pipeIsOpen = true;

	for (uint i = 0; i < g_vars->scene37_rings.size(); i++) {
		for (int j = 0; j < g_vars->scene37_rings[i]->numSubRings; j++) {
			ani = g_ngi->_currentScene->findAniObjectById(ANI_RING, g_vars->scene37_rings[i]->subRings[j]);

			debugC(2, kDebugSceneLogic, "ring[%d][%d]: mov: %d st: %d", i, j, (ani->currMovement() ? ani->currMovement()->_id : 0), ani->currStatics()->_id);

			if (ani->currMovement()) {
				if (ani->currMovement()->_id == MV_RNG_CLOSE)
					g_vars->scene37_pipeIsOpen = false;
			} else {
				if (ani->currStatics()->_id == ST_RNG_CLOSED2)
					g_vars->scene37_pipeIsOpen = false;
			}
		}
	}

	debugC(1, kDebugSceneLogic, "Pipe is: %s", g_vars->scene37_pipeIsOpen ? "open" : "closed");

	int state;

	if (g_vars->scene37_pipeIsOpen)
		state = g_ngi->getStateValue(sO_LeftPipe_37, sO_IsOpened);
	else
		state = g_ngi->getStateValue(sO_LeftPipe_37, sO_IsClosed);

	g_ngi->setState(sO_LeftPipe_37, state);
}

void sceneHandler37_setRingsState() {
	if (g_vars->scene37_lastDudeX == -1) {
		g_vars->scene37_lastDudeX = g_vars->scene37_dudeX;
	} else {
		for (uint i = 0; i < g_vars->scene37_rings.size(); i++) {
			int x = g_vars->scene37_rings[i]->x;

			if (g_vars->scene37_lastDudeX > x && g_vars->scene37_dudeX <= x && !g_vars->scene37_rings[i]->state)
				sceneHandler37_updateRing(i);

			x = g_vars->scene37_rings[i]->y;

			if (g_vars->scene37_lastDudeX < x && g_vars->scene37_dudeX >= x) {
				if (g_vars->scene37_rings[i]->state)
					sceneHandler37_updateRing(i);
			}
		}

		g_vars->scene37_lastDudeX = g_vars->scene37_dudeX;
	}
}

int sceneHandler37(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch(cmd->_messageNum) {
	case MSG_SC37_EXITLEFT:
		sceneHandler37_updateRing(0);
		sceneHandler37_updateRing(1);
		sceneHandler37_updateRing(2);
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(cmd);
						break;
					}
				}
			}
		}
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			g_vars->scene37_dudeX = x;

			if (x >= 500) {
				if (x < g_ngi->_sceneRect.left + 200)
					g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;
			} else {
				g_ngi->_currentScene->_x = -g_ngi->_sceneRect.left;
			}
			x = g_vars->scene37_dudeX;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;

			g_ngi->sceneAutoScrolling();
		}

		sceneHandler37_setRingsState();

		g_ngi->_behaviorManager->update();
		g_ngi->startSceneTrack();

		++g_vars->scene37_soundFlipper;

		break;

	case MSG_SC37_PULL:
		if (g_vars->scene37_rings[0]->ani->currMovement() && g_vars->scene37_rings[0]->ani->currMovement()->_id == MV_GRD37_PULL) {
			if ((g_ngi->getStateId(sO_Guard_1) == g_ngi->getStateValue(sO_Guard_1, sO_On) && !g_vars->scene37_rings[0]->state)
				|| (g_ngi->getStateId(sO_Guard_1) == g_ngi->getStateValue(sO_Guard_1, sO_Off) && g_vars->scene37_rings[0]->state)) {
				g_vars->scene37_plusMinus1->setCurStatics(g_vars->scene37_plusMinus1->getStatic(ST_PMS_PLUS));
			} else {
				g_vars->scene37_plusMinus1->setCurStatics(g_vars->scene37_plusMinus1->getStatic(ST_PMS_MINUS));
			}
		} else if (g_vars->scene37_rings[1]->ani->currMovement() && g_vars->scene37_rings[1]->ani->currMovement()->_id == MV_GRD37_PULL) {
			if ((g_ngi->getStateId(sO_Guard_2) == g_ngi->getStateValue(sO_Guard_2, sO_On) && !g_vars->scene37_rings[1]->state)
				|| (g_ngi->getStateId(sO_Guard_2) == g_ngi->getStateValue(sO_Guard_2, sO_Off) && g_vars->scene37_rings[1]->state)) {
				g_vars->scene37_plusMinus2->setCurStatics(g_vars->scene37_plusMinus2->getStatic(ST_PMS_PLUS));
			} else {
				g_vars->scene37_plusMinus2->setCurStatics(g_vars->scene37_plusMinus2->getStatic(ST_PMS_MINUS));
			}
		} else if (g_vars->scene37_rings[2]->ani->currMovement() && g_vars->scene37_rings[2]->ani->currMovement()->_id == MV_GRD37_PULL) {
			if ((g_ngi->getStateId(sO_Guard_3) == g_ngi->getStateValue(sO_Guard_3, sO_On) && !g_vars->scene37_rings[2]->state)
				|| (g_ngi->getStateId(sO_Guard_3) == g_ngi->getStateValue(sO_Guard_3, sO_Off) && g_vars->scene37_rings[2]->state)) {
				g_vars->scene37_plusMinus3->setCurStatics(g_vars->scene37_plusMinus3->getStatic(ST_PMS_PLUS));
			} else {
				g_vars->scene37_plusMinus3->setCurStatics(g_vars->scene37_plusMinus3->getStatic(ST_PMS_MINUS));
			}
		}

		if (g_vars->scene37_soundFlipper) {
			g_ngi->playSound(SND_37_007, 0);

			g_vars->scene37_soundFlipper = 0;
		}

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
