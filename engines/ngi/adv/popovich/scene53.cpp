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

#include <math.h>

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/scenehelp5.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	// consts begin
	ANI_ALESHA = 317,
	ANI_TIHON = 400,
	MSG_TIHON_OUT = 1264,
	PIC_SC53_LIGHT1 = 1381,
	PIC_SC53_LIGHT2 = 1382,
	ANI_SC53_CLOCK = 1394,
	ANI_SC53_ROACH = 1396,
	ANI_SC53_FIREDOOR = 1409,
	ST_SC53_FRDR_CLOSED = 1413,
	ANI_SC53_SVISTOK = 1418,
	ANI_SC53_NAIL = 1420,
	QU_SC53_DROP = 1428,
	MV_TIH_EAT_ROACH = 1429,
	MV_TIH_CLOSE_FRDR = 1432,
	ST_SC53_CLOCK_STOP = 1438,
	SND_53_008 = 6417,
	SND_CMN_004 = 6624,
	SND_CMN_005 = 6625,
	PIC_SC53_LIGHT3 = 7520
	// consts end
};

PictureObject *s_lights[3]; // 47F8B0: PIC_SC53_LIGHT1, 2, 3
double s_flickerBase; // 47F8C0
double s_flickerAmp; // 47F8C8
double s_flickerStep; // 47F8D0
double s_flickerPhase; // 47F8D8
double s_flickerJitter; // 47F8E0
int s_flickerPeriod; // 47F8E8
uint32 s_idleTime; // 47F8A8: the frame of the last idle queue
AniObject *s_roach; // 47F8EC
AniObject *s_clock; // 47F8F0
AniObject *s_fireDoor; // 47F8F4
AniObject *s_nail; // 47F8F8
AniObject *s_svistok; // 47F8FC
MctlGrid *s_grid; // 47F900

// scene53_idleQueue (41E170): every 26 frames
void scene53_idleQueue() {
	if (static_cast<uint32>(g_ngi->_updateTicks) - s_idleTime > 25) {
		runQueue(QU_SC53_DROP, 0);
		s_idleTime = g_ngi->_updateTicks;
	}
}

// scene53_isFireDoorReady (41E1A0)
bool scene53_isFireDoorReady() {
	if (s_roach->_flags & 4)
		return false;

	if (s_clock->_staticsId != ST_SC53_CLOCK_STOP)
		return false;

	if (s_fireDoor->_staticsId != ST_SC53_FRDR_CLOSED)
		return false;

	if (s_nail->_flags & 4)
		return false;

	return logicVar_get(kVar_Kran) == 2;
}

// scene53_updateFireDoor (41E200)
void scene53_updateFireDoor() {
	Movement *movement = g_tihonAni->currMovement();
	int movementId = 0;

	if (movement) {
		movementId = movement->_id;

		if (movementId == MV_TIH_CLOSE_FRDR) {
			s_grid->fillCells(10, 32, 12, 36, 0);
			g_ngi->_currentScene->findPictureObjectById(PIC_SC53_LIGHT3, 0)->_flags &= ~4;
		}
	}

	if (g_tihonAni->getPosX() < 350) {
		if (g_tihonAni->getPosY() >= 350 || movementId == MV_TIH_EAT_ROACH)
			s_fireDoor->_z = 400;
		else
			s_fireDoor->_z = -10;
	}
}

} // End of anonymous namespace

// scene53_flickerLights (41E0C0, thunk 41E2A0): the frame callback
void scene53_flickerLights() {
	const int value = static_cast<int>(sin(s_flickerPhase) * s_flickerAmp + s_flickerBase);

	s_flickerPhase = s_flickerStep + s_flickerPhase;

	if (!(static_cast<uint32>(g_ngi->_updateTicks) % static_cast<uint32>(s_flickerPeriod)))
		s_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * s_flickerJitter * 0.00003051850947599719 + s_flickerPhase;

	if (s_flickerPhase > 6.28)
		s_flickerPhase = s_flickerPhase - 6.28;

	for (int i = 0; i < 3; i++) {
		// guard: the picture or its texture is missing
		if (s_lights[i] && s_lights[i]->getTexture())
			s_lights[i]->getTexture()->setAlpha(static_cast<byte>(value));
	}
}

// scene53_handler (41E2B0)
int scene53_handler(Command *cmd) {
	if (cmd->_cmd == kCmdMessage) {
		if (cmd->_messageNum == kMsgUpdate) {
			if (g_tihonAni) {
				Scene *scene = g_ngi->_currentScene;

				if (g_tihonAni->getPos().x < g_ngi->_sceneRect.left + 150)
					scene->_x = -300 - g_ngi->_sceneRect.left + g_tihonAni->getPos().x;

				if (g_tihonAni->getPos().x > g_ngi->_sceneRect.right - 150)
					scene->_x = 300 - g_ngi->_sceneRect.right + g_tihonAni->getPos().x;
			}

			if (logicVar_get(kVar_Leshij_bolotnyj) != 3) {
				scene53_updateFireDoor();

				if (scene53_isFireDoorReady())
					logicVar_set(kVar_Leshij_bolotnyj, 2);
			}

			if (logicVar_get(kVar_Kran) != 2)
				scene53_idleQueue();
		} else if (cmd->_messageNum == MSG_TIHON_OUT) {
			g_ngi->_gameLoader->_heroId = ANI_ALESHA;
		}
	}

	if (cmd->_cmd == kCmdSound && (s_nail->_flags & 4)) {
		if ((cmd->_messageNum == SND_CMN_004 || cmd->_messageNum == SND_CMN_005)
				&& static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * 0.00003051850947599719 < 0.35) {
			Command *sound = new Command(0, kCmdSound, SND_53_008, 0, 0, 0, 1, 0, 0, 0);

			sound->_z = 5;
			sound->_sceneClickX = ANI_TIHON;
			sound->_param = 0;
			sound->_sceneClickY = static_cast<uint16>(g_tihonAni->_copyId);
			sound->_excFlags |= 2;
			sound->postMessage();
		}
	}

	return 0;
}

// scene53_initScene (41E4B0)
void scene53_initScene(Scene *sc) {
	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	compound->detachAllObjects();
	compound->attachObject(g_tihonAni);
	s_grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));
	g_ngi->_currentScene = previous;

	g_ngi->_gameLoader->_heroId = ANI_TIHON;
	CursorController_setScene(inputController(g_ngi->_gameLoader.get()), sc->_sceneId);

	s_lights[0] = sc->findPictureObjectById(PIC_SC53_LIGHT1, 0);
	s_lights[1] = sc->findPictureObjectById(PIC_SC53_LIGHT2, 0);
	s_lights[2] = sc->findPictureObjectById(PIC_SC53_LIGHT3, 0);
	s_flickerBase = 180.0;
	s_flickerAmp = 50.0;
	s_flickerStep = 0.4;
	s_flickerPhase = 0.0;
	s_flickerJitter = 3.0;
	s_flickerPeriod = 4;

	s_roach = sc->findAniObjectById(ANI_SC53_ROACH, -1);
	s_clock = sc->findAniObjectById(ANI_SC53_CLOCK, -1);
	s_fireDoor = sc->findAniObjectById(ANI_SC53_FIREDOOR, -1);
	s_nail = sc->findAniObjectById(ANI_SC53_NAIL, -1);
	s_svistok = sc->findAniObjectById(ANI_SC53_SVISTOK, -1);

	if (!logicVar_get(kVar_Leshij_bolotnyj))
		logicVar_set(kVar_Leshij_bolotnyj, 1);

	if (logicVar_get(kVar_Kran) != 2)
		logicVar_set(kVar_Kran, 1);

	if (logicVar_get(kVar_Chasy) != 2)
		logicVar_set(kVar_Chasy, 1);

	s_idleTime = g_ngi->_updateTicks;

	if (s_fireDoor->_staticsId == ST_SC53_FRDR_CLOSED) {
		sc->findPictureObjectById(PIC_SC53_LIGHT3, 0)->_flags &= ~4;
		s_grid->fillCells(10, 32, 12, 36, 0);
	}
}

} // End of namespace Popovich

} // End of namespace NGI
