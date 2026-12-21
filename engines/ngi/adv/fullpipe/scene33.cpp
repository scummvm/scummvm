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

const int ventsInit[9] = { 0, 0, 1, 0, 0, 1, 0, 0, 1 };

void scene33_initScene(Scene *sc) {
	g_vars->scene33_mug = sc->findAniObjectByCopy(ANI_MUG_33);
	g_vars->scene33_jettie = sc->findAniObjectByCopy(ANI_JETTIE_FLOW);
	g_vars->scene33_cube = nullptr;
	g_vars->scene33_cubeX = -1;
	g_vars->scene33_handleIsDown = false;

	if (g_ngi->getStateId(sO_Cube) == g_ngi->getStateValue(sO_Cube, sO_In_33)) {
		MessageQueue *mq = new MessageQueue(sc->findMessageQueue(QU_KBK33_START), 0, 0);

		mq->next();
	}


	for (int i = 0; i < 9; i++) {
		g_vars->scene33_ventsX[i] = sc->findAniObjectById(ANI_VENT_33, i)->pivotX();

		g_vars->scene33_ventsState[i] = ventsInit[i];
	}

	g_ngi->initArcadeKeys("SC_33");
}

void scene33_setupMusic() {
	if (g_ngi->lift_checkButton(sO_Level6))
		g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_33"), "MUSIC2", 1);
}

int scene33_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor == PIC_SC33_ZONES && g_ngi->_cursorId == PIC_CSR_DEFAULT)
		g_ngi->_cursorId = PIC_CSR_ITN;

	return g_ngi->_cursorId;
}

void sceneHandler33_processJettie(Command *cmd) {
	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(cmd->_parId);

	if (mq && g_vars->scene33_jettie->currMovement()) {
		Command *ex = mq->getCommandByIndex(0);

		if (ex) {
			ex->_cmd = kCmdNone;
			ex->_excFlags |= 1;
		}

		ex = mq->getCommandByIndex(1);

		if (ex) {
			ex->_cmd = kCmdNone;
			ex->_excFlags |= 1;
		}
	}
}

void sceneHandler33_switchVent(AniObject *ani) {
	int mv = 0;

	if (ani->currStatics()->_id == ST_VNT33_DOWN)
		mv = MV_VNT33_TURNR;

	if (ani->currStatics()->_id == ST_VNT33_RIGHT)
		mv = MV_VNT33_TURND;

	if (mv)
		ani->startMovement(mv, 0, -1);

	g_vars->scene33_ventsState[ani->_copyId] = !g_vars->scene33_ventsState[ani->_copyId];
}

void sceneHandler33_processVents() {
	for (int i = 0; i < 9; i++)
		if (((g_vars->scene33_cubeX < g_vars->scene33_ventsX[i]) != (g_vars->scene33_cube->pivotX() < g_vars->scene33_ventsX[i]))
			&& g_vars->scene33_ventsState[i] != ventsInit[i])
				sceneHandler33_switchVent(g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, i));

	g_vars->scene33_cubeX = g_vars->scene33_cube->pivotX();
}

void sceneHandler33_tryCube() {
	if (g_ngi->getStateId(sO_Cube) == g_ngi->getStateValue(sO_Cube, sO_In_32))
		runQueue(QU_KBK33_GO, 0);
}

void sceneHandler33_pour() {
	bool solved = true;

	for (int i = 0; i < 9; i++)
		if (g_vars->scene33_ventsState[i] != ventsInit[i])
			solved = false;

	if (solved) {
		if ((g_vars->scene33_mug->_flags & 4) && g_vars->scene33_mug->currStatics()->_id == ST_MUG33_EMPTY) {
			g_vars->scene33_jettie->startMovement(MV_JTI33_POUR, 0, -1);

			g_vars->scene33_handleIsDown = false;

			return;
		}

		if ((g_vars->scene33_mug->_flags & 4) && g_vars->scene33_mug->currStatics()->_id == ST_MUG33_FULL) {
			g_vars->scene33_jettie->startMovement(MV_JTI33_POURFULL, 0, -1);

			g_vars->scene33_handleIsDown = false;

			return;
		}

		g_vars->scene33_jettie->startMovement(MV_JTI33_FLOW, 0, -1);
	}

	g_vars->scene33_handleIsDown = false;
}

void sceneHandler33_handleDown() {
  if (!g_vars->scene33_handleIsDown && !g_vars->scene33_jettie->currMovement() && !g_vars->scene33_jettie->getMessageQueue() ) {
	  runQueue(QU_SC33_STARTWATER, 0);

	  g_vars->scene33_handleIsDown = true;
  }
}

void sceneHandler33_zoneClickProcess(AniObject *ani) {
	if (!ani->currMovement()) {
		sceneHandler33_switchVent(ani);

		AniObject *vent1 = nullptr;
		AniObject *vent2 = nullptr;

		switch (ani->_copyId) {
		case 0:
			vent1 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 2);
			vent2 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 3);
			break;

		case 1:
			vent1 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 3);
			vent2 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 4);
			break;

		case 2:
			vent1 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 4);
			vent2 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 0);
			break;

		case 3:
			vent1 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 0);
			vent2 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 1);
			break;

		case 4:
			vent1 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 1);
			vent2 = g_ngi->_currentScene->findAniObjectById(ANI_VENT_33, 2);
			break;

		default:
			return;
		}

		if (vent1) {
			sceneHandler33_switchVent(vent1);
			sceneHandler33_switchVent(vent2);
		}
	}
}

void sceneHandler33_clickZones(Command *cmd) {
	AniObject *closest = nullptr;
	double mindist = 1e10;

	for (uint i = 0; i < g_ngi->_currentScene->_aniObjects.size(); i++) {
		AniObject *ani = g_ngi->_currentScene->_aniObjects[i];

		if (ani->_id == ANI_VENT_33) {
			int dx = ani->pivotX() - cmd->_sceneClickX;
			int dy = ani->pivotY() - cmd->_sceneClickY;
			double dist = sqrt((double)(dx * dx + dy * dy));

			if (dist < mindist) {
				mindist = dist;
				closest = ani;
			}
		}
	}

	if (closest)
		sceneHandler33_zoneClickProcess(closest);
}

int sceneHandler33(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC32_TRUBATOFRONT:
		g_ngi->_currentScene->findPictureObjectById(PIC_SC33_LTRUBA, 0)->_z = 0;
		break;

	case MSG_SC32_TRUBATOBACK:
		g_ngi->_currentScene->findPictureObjectById(PIC_SC33_LTRUBA, 0)->_z = 20;
		break;

	case MSG_SC33_TESTMUG:
		sceneHandler33_processJettie(cmd);
		break;

	case MSG_SC33_UPDATEKUBIK:
		g_vars->scene33_cube = g_ngi->_currentScene->findAniObjectByCopy(ANI_KUBIK);

		if (g_vars->scene33_cube)
			g_vars->scene33_cubeX = g_vars->scene33_cube->pivotX();

		break;

	case MSG_SC33_TRYKUBIK:
		sceneHandler33_tryCube();
		break;

	case MSG_SC33_POUR:
		sceneHandler33_pour();
		break;

	case MSG_SC33_HANDLEDOWN:
		sceneHandler33_handleDown();
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y);

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (pic && pic->_id == PIC_SC33_ZONES) {
					sceneHandler33_clickZones(cmd);
					break;
				}

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1) || (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0))
						g_ngi->processArcade(cmd);
				}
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

			g_ngi->sceneAutoScrolling();
		}

		if (g_vars->scene33_cube)
			sceneHandler33_processVents();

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
