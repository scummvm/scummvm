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
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of the authors (gameobj.h)
enum {
	SC_22 = 503,
	SC_22_LOW = 1445,
	ANI_SC22_GUARD = 504,
	ANI_SC22_CUP = 546,
	ANI_SC22_FIRE = 992,
	MV_SC22_FIRE = 993,
	PIC_SC22_LIGHT = 991,
	PIC_SC22_LIGHT_LEFT = 2483,
	PIC_SC22_LIGHT_BOTLEFT = 2485,
	PIC_SC22_LIGHT_BOTRIGHT = 2487,
	PIC_INV_HAT = 1201,
	ST_AL_E = 347,
	ST_SC22_GD_SIT = 507,
	ST_SC22_GD_OUT = 517,
	ST_SC21_GD_HALFSLEEP = 557,
	ST_SC22_CUP_EMPTY = 549,
	ST_SC22_CUP_TEA = 550,
	ST_SC22_CUP_WHINE = 552,
	ST_SC22_CUP_UKSUS = 554,
	MV_SC22_GD_HALFSLEEP = 520,
	MV_SC22_GD_WAKEUP = 513,
	MV_SC22_GD_SLEEP = 521,
	MV_SC22_GD_DRINK_TEA_ALL_NEW = 2470,
	MV_SC22_GD_DRINK_WHINE_NEW = 2521,
	MV_SC22_CUP_WHINE = 551,
	QU_SC22_GD_HALFSLEEP = 555,
	QU_SC22_GD_DRINK_UKSUS = 556,
	QU_SC22_GD_AWAKES = 558,
	QU_SC22_GD_ENFORCE = 559,
	QU_SC22_GD_HALFDRINK = 563,
	QU_SC22_ENTER_FR_SC21 = 525,
	QU_SC22_AWAYNORUN = 2518,
	MSG_SC22_109 = 109 // the cup starts to whine
};

AniObject *g_guard; // 47EEB8
AniObject *g_cup; // 47EEBC
AniObject *g_fire; // 47EEC0
AniObject *g_fireCopy; // 47EEC4
PictureObject *g_light1; // 47EECC
PictureObject *g_light2; // 47EED0
PictureObject *g_light3; // 47EED4
PictureObject *g_light4; // 47EED8

// the flicker of the lights (47EEE0 to 47EF08)
double g_flickerBase;
double g_flickerAmp;
double g_flickerStep;
double g_flickerPhase;
double g_flickerRandom;
int g_flickerPeriod;

uint g_guardTimer; // 47EEA8
int g_guardLeft; // 47EF18
int g_guardDrinks; // 47EF1C
int g_aleshaLeft; // 47EF20
int g_guardEnforced; // 47EF24
int g_aleshaFar; // 47EF28

// scene22_guardWakeCheck (40FEA0)
void guardWakeCheck() {
	Movement *movement = g_guard->currMovement();

	g_aleshaFar = 1;

	if ((!movement || movement->_id == MV_SC22_GD_HALFSLEEP) && g_guard->getStaticsId() == ST_SC21_GD_HALFSLEEP) {
		if (logicVar_get(kVar_Strazhnik) == 1 && g_alesha->pivotX() > 1100) {
			g_guard->stopMovement();
			runQueueByIdWithAni(nullptr, QU_SC22_GD_AWAKES, 0);
			g_guardTimer = g_ngi->_updateTicks;
		}
	}
}

// scene22_update (40FF20)
void update() {
	if (g_alesha->pivotX() <= 950)
		g_aleshaFar = 0;
	else
		guardWakeCheck();

	MessageQueue *queue = g_guard->getMessageQueue();

	if (queue && !g_guardEnforced) {
		if (queue->_id == QU_SC22_GD_AWAKES || queue->_id == QU_SC22_GD_ENFORCE) {
			alesha_alignToMovementEnd(ST_AL_E);
			g_alesha->_flags |= 0x80;
			g_guardEnforced = 1;
		}
	}

	if (logicVar_get(kVar_Strazhnik) == 2) {
		if (g_alesha->pivotX() >= 400) {
			if (!g_aleshaLeft) {
				g_aleshaLeft = 1;
				g_alesha->setFlags(g_alesha->_flags | 0x100);
				g_alesha->_flags &= ~0x80;
				tihon_clearPositions(g_tihon);
				runQueueByIdWithAni(nullptr, QU_SC22_AWAYNORUN, 0);
			}
		} else {
			GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_22, QU_SC22_ENTER_FR_SC21);
		}
	} else if (g_guard->getStaticsId() == ST_SC22_GD_OUT) {
		tihon_loadScenePositions(g_tihon, SC_22);
		logicVar_set(kVar_Okoshko, 4);
		g_guardLeft = 1;
	}

	const int cupStatics = g_cup->getStaticsId();

	if (cupStatics == ST_SC22_CUP_WHINE || cupStatics == ST_SC22_CUP_UKSUS) {
		if (!g_alesha->currMovement() && !g_alesha->getMessageQueue() && (g_cup->_flags & 4) && !(g_alesha->_flags & 0x80)) {
			Command *cmd = new Command();

			cmd->_cmd = kCmdSetFlags;
			cmd->_parentId = g_alesha->_id;
			cmd->_param = static_cast<uint16>(g_alesha->_copyId);
			cmd->_messageNum = 128;
			cmd->_excFlags = 2;
			cmd->_wait = 0;

			MessageQueue *walk = alesha_makeWalkQueue(900, 550, 0, nullptr);

			if (walk)
				walk->addCommandToEnd(cmd);
			else
				delete cmd;
		}
	}
}

// scene22_guardBehavior (410160)
void guardBehavior() {
	Movement *guardMovement = g_guard->currMovement();
	const int guardStatics = g_guard->getStaticsId();
	const int cupStatics = g_cup->getStaticsId();

	if (guardStatics == ST_SC22_GD_SIT) {
		if (!guardMovement && !g_guardDrinks) {
			g_guardDrinks = 1;

			if (cupStatics == ST_SC22_CUP_UKSUS)
				runQueueByIdWithAni(nullptr, QU_SC22_GD_DRINK_UKSUS, 0);
		}

		return;
	}

	if (guardStatics == ST_SC21_GD_HALFSLEEP) {
		if (guardMovement)
			return;

		if (g_ngi->_updateTicks - g_guardTimer <= 300) {
			runQueueByIdWithAni(nullptr, QU_SC22_GD_HALFSLEEP, 0);

			if (cupStatics == ST_SC22_CUP_EMPTY)
				g_guardTimer = g_ngi->_updateTicks;
			else if (cupStatics == ST_SC22_CUP_WHINE && g_ngi->_updateTicks - g_guardTimer < 200)
				g_guardTimer = g_ngi->_updateTicks - 200;
		} else if (g_aleshaFar) {
			g_guard->stopMovement();
			runQueueByIdWithAni(nullptr, QU_SC22_GD_AWAKES, 0);
			g_guardTimer = g_ngi->_updateTicks;
		} else {
			if (cupStatics == ST_SC22_CUP_TEA) {
				g_guard->stopMovement();
				g_guard->show1(PIC_INV_HAT, 416, MV_SC22_GD_HALFSLEEP, 0);

				if (static_cast<uint>(logicVar_get(kVar_Chashka)) < 2)
					runQueueByIdWithAni(nullptr, QU_SC22_GD_HALFDRINK, 0);
				else
					g_guard->startMovement(MV_SC22_GD_DRINK_TEA_ALL_NEW, 300, -1);
			} else if (cupStatics == ST_SC22_CUP_WHINE) {
				g_guard->stopMovement();
				g_guard->show1(PIC_INV_HAT, 416, MV_SC22_GD_HALFSLEEP, 0);
				g_guard->startMovement(MV_SC22_GD_DRINK_WHINE_NEW, 0, -1);
			} else if (cupStatics != ST_SC22_CUP_EMPTY) {
				g_guard->startMovement(MV_SC22_GD_WAKEUP, 10, -1);
			}

			g_guardTimer = g_ngi->_updateTicks;
		}

		if (g_guardDrinks) {
			g_guardDrinks = 0;
			g_guardTimer = g_ngi->_updateTicks;
		}

		return;
	}

	if (guardStatics == ST_SC22_GD_OUT && !guardMovement)
		g_guard->startMovement(MV_SC22_GD_SLEEP, 10, -1);
}

} // End of anonymous namespace

// scene22_initScene (4104A0)
void scene22_initScene(Scene *sc) {
	g_light1 = sc->findPictureObjectById(PIC_SC22_LIGHT, 0);
	g_light2 = sc->findPictureObjectById(PIC_SC22_LIGHT_LEFT, 0);
	g_light3 = sc->findPictureObjectById(PIC_SC22_LIGHT_BOTLEFT, 0);
	g_light4 = sc->findPictureObjectById(PIC_SC22_LIGHT_BOTRIGHT, 0);
	g_flickerBase = 120.0;
	g_flickerAmp = 30.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerRandom = 3.0;
	g_flickerPeriod = 4;

	g_guard = sc->findAniObjectById(ANI_SC22_GUARD, -1);
	g_cup = sc->findAniObjectById(ANI_SC22_CUP, -1);
	g_fire = sc->findAniObjectById(ANI_SC22_FIRE, -1);
	g_fire->startAnimEx(MV_SC22_FIRE, 10, -1, -1);

	g_fireCopy = new AniObject(g_fire);
	sc->addStaticAni(g_fireCopy, true);

	// util_unpackPoint (4107E0) of the id of the movement: x = 993, y = 0
	g_fireCopy->show1(MV_SC22_FIRE, 0, -1, 0);
	g_fireCopy->setPos(1022, 77);
	g_fireCopy->startAnimEx(MV_SC22_FIRE, 11, -1, -1);

	g_aleshaLeft = 0;
	g_guardTimer = g_ngi->_updateTicks;
	g_guardEnforced = 0;
	g_aleshaFar = 0;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	MotionController *tihonMotion = MctlCompound_getMotionController(compound, 1);

	g_sceneMctl = MctlCompound_getMotionController(compound, 0);

	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	tihonMotion->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	tihon_setMotion(g_tihon, tihonMotion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(g_sceneMctl));

	if (logicVar_get(kVar_Okoshko) != 4)
		g_guard->show1(PIC_INV_HAT, 416, MV_SC22_GD_HALFSLEEP, 0);

	if (logicVar_get(kVar_Strazhnik) == 2)
		logicVar_set(kVar_Strazhnik, 1);

	if (g_guard->getStaticsId() == ST_SC22_GD_OUT) {
		tihon_loadScenePositions(g_tihon, SC_22);
		g_guardLeft = 1;
	} else {
		tihon_loadScenePositions(g_tihon, SC_22_LOW);
		g_tihon->_flag76 = 1;
		g_guardLeft = 0;
	}
}

// sceneHandler22 (4103A0)
int sceneHandler22(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum != kMsgUpdate) {
		if (cmd->_messageNum == MSG_SC22_109) {
			g_cup->show1(1132, 425, MV_SC22_CUP_WHINE, 0);
			g_cup->_z = 200;
		}

		return 0;
	}

	guardBehavior();

	if (!g_guardLeft)
		update();

	if (g_heroAni) {
		const Common::Rect &rc = g_ngi->_sceneRect;

		if (g_heroAni->pivotX() < rc.left + 300)
			g_ngi->_currentScene->_x = -400 - rc.left + g_heroAni->pivotX();

		if (g_heroAni->pivotX() > rc.right - 300)
			g_ngi->_currentScene->_x = 400 - rc.right + g_heroAni->pivotX();
	}

	tihon_update(g_tihon);

	return 1;
}

// scene22_flickerLights (410390)
void scene22_flickerLights() {
	if (settings_getDetailLevel() == 1)
		return;

	const byte alpha = static_cast<byte>(static_cast<int>(sin(g_flickerPhase) * g_flickerAmp + g_flickerBase));

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (!(g_ngi->_updateTicks % static_cast<uint>(g_flickerPeriod)))
		g_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_flickerRandom * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	PictureObject *lights[] = { g_light1, g_light2, g_light3, g_light4 };

	for (uint i = 0; i < ARRAYSIZE(lights); i++) {
		// guard: the original reads the texture without a test
		if (lights[i]->_picture)
			lights[i]->_picture->setAlpha(alpha);
	}
}

} // End of namespace Popovich

} // End of namespace NGI
