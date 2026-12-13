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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of gameobj.h
enum {
	ST_SC44_BEARS_SLEEP = 5513,
	MV_SC44_BEARS_WORK = 5510,
	TK_SC44_AL_010 = 7677,
	MSG_TIH_TALK = 7303,
	ANI_ALESHA = 317,
	ANI_TIHON = 400,
	SC_21 = 383,
	ANI_SC21_CANDLE = 414,
	MV_SC21_CANDLE = 415,
	PIC_SC44_LIGHT1 = 5518,
	PIC_SC44_LIGHT2 = 5519,
	PIC_SC44_LIGHT3 = 5520,
	PIC_SC44_LIGHT4 = 5521,
	PIC_SC44_LIGHT5 = 5522,
	PIC_SC44_LIGHT6_1 = 5523,
	PIC_SC44_LIGHT6_2 = 7114,
	PIC_SC44_LIGHT6_3 = 5470,
	PIC_SC44_LIGHT7 = 5524,
	ANI_SC44_SWORD = 5525,
	ANI_SC44_SMOKE = 7384,
	MV_SC44_SWORD_B = 7307,
	MV_SC44_SMOKE = 7392,
	ANI_SC44_BEARS = 5509
};
// end ids

PictureObject *g_lights[9]; // 47F4C8 to 47F4E8
AniObject *g_candles[4]; // 47F4EC to 47F4F8
AniObject *g_sword; // 47F4FC
AniObject *g_smoke; // 47F500
AniObject *g_bears; // 47F504
double g_flickerCenter; // 47F508
double g_flickerAmplitude; // 47F510
double g_flickerStep; // 47F518
double g_flickerPhase; // 47F520
double g_flickerRandom; // 47F528
uint g_flickerInterval; // 47F530

// rand ()
int randomNumber() {
	return static_cast<int>(g_ngi->_rnd.getRandomNumber(32767));
}

// scene44_flickerLights (418700)
void scene44_flickerLights() {
	const int alpha = static_cast<int>(sin(g_flickerPhase) * g_flickerAmplitude + g_flickerCenter);

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (static_cast<uint>(g_ngi->_updateTicks) % g_flickerInterval == 0)
		g_flickerPhase = static_cast<double>(randomNumber()) * g_flickerRandom * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	for (int i = 0; i < 9; i++)
		g_lights[i]->_picture->setAlpha(alpha);
}

// scene44_stopBears (418820)
void scene44_stopBears() {
	if (logicVar_get(kVar_Mech) == 1 && g_bears->currMovement()) {
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_bears, 0);
		g_bears->stopQueue();
		g_bears->setStatic(ST_SC44_BEARS_SLEEP);
	}
}

} // End of anonymous namespace

// scene44_fadeBearSmoke (418870): the frame callback
void scene44_fadeBearSmoke() {
	Movement *bears = g_bears->currMovement();

	if (!bears || bears->_id != MV_SC44_BEARS_WORK)
		return;

	Movement *movement = g_smoke->getMovementByIndex(1);

	// guard: the animation of the smoke has no movement
	if (!movement)
		return;

	const float frame = static_cast<float>(bears->_curFrame - 65);

	if (frame > 0.0f && frame < 31.0f) {
		const uint count = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

		for (uint i = 0; i < count; i++) {
			Phase *phase = movement->getPhase(i);

			// guard: the phase list ends
			if (!phase)
				break;

			Texture_toRaw(phase->getTexture());
			phase->setAlpha(static_cast<int>((1.0 - frame * 0.033333335f) * 255.0));
		}
	}

	if (frame == 31.0f)
		g_smoke->hide();
}

// scene44_handler (418960)
int scene44_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		keg_aleshaComment(TK_SC44_AL_010);

		return 0;
	case kMsgUpdate:
		if (settings_getDetailLevel() != 1)
			scene44_flickerLights();

		tihon_update(g_tihon);
		keg_updateInventory();
		scene44_stopBears();

		if (g_heroAni) {
			const Common::Rect &rc = g_ngi->_sceneRect;
			Scene *scene = g_ngi->_currentScene;

			if (g_heroAni->getPos().x < rc.left + 200)
				scene->_x = -300 - rc.left + g_heroAni->getPos().x;

			if (g_heroAni->getPos().x > rc.right - 200)
				scene->_x = 300 - rc.right + g_heroAni->getPos().x;
		}

		return 1;
	case MSG_TIH_TALK: {
		// guard: the original writes through the interaction without a test
		Interact *interaction = getGameLoaderInteractionController()->findInteraction(0, ANI_ALESHA, 0);

		if (interaction)
			interaction->_objectId = ANI_TIHON;

		return 0;
	}
	default:
		return 0;
	}
}

// scene44_initScene (418A80)
void scene44_initScene(Scene *sc) {
	if (logicVar_get(kVar_Ivashka) == 0)
		logicVar_set(kVar_Ivashka, 1);

	static const int kCandlePos[4][2] = { { 105, 180 }, { 269, 80 }, { 845, 171 }, { 1123, 289 } };

	for (int i = 0; i < 4; i++) {
		g_candles[i] = new AniObject(findScene(SC_21)->findAniObjectById(ANI_SC21_CANDLE, -1));
		sc->addStaticAni(g_candles[i], true);
		g_candles[i]->_z = 10;
		g_candles[i]->show1(kCandlePos[i][0], kCandlePos[i][1], MV_SC21_CANDLE, 0);
		g_candles[i]->startAnimEx(MV_SC21_CANDLE, 101 + i, -1, -1);
	}

	g_lights[0] = sc->findPictureObjectById(PIC_SC44_LIGHT1, 0);
	g_lights[1] = sc->findPictureObjectById(PIC_SC44_LIGHT2, 0);
	g_lights[2] = sc->findPictureObjectById(PIC_SC44_LIGHT3, 0);
	g_lights[3] = sc->findPictureObjectById(PIC_SC44_LIGHT4, 0);
	g_lights[4] = sc->findPictureObjectById(PIC_SC44_LIGHT5, 0);
	g_lights[5] = sc->findPictureObjectById(PIC_SC44_LIGHT6_1, 0);
	g_lights[6] = sc->findPictureObjectById(PIC_SC44_LIGHT6_2, 0);
	g_lights[7] = sc->findPictureObjectById(PIC_SC44_LIGHT6_3, 0);
	g_lights[8] = sc->findPictureObjectById(PIC_SC44_LIGHT7, 0);
	g_flickerCenter = 180.0;
	g_flickerAmplitude = 50.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerRandom = 3.0;
	g_flickerInterval = 4;
	g_sword = sc->findAniObjectById(ANI_SC44_SWORD, -1);
	g_smoke = sc->findAniObjectById(ANI_SC44_SMOKE, -1);

	if (logicVar_get(kVar_Ivashka) == 2 && !(g_sword->_flags & 4)) {
		g_sword->_z = 15;
		g_smoke->_z = 15;
		g_sword->show1(429, 393, MV_SC44_SWORD_B, 0);
		g_smoke->show1(438, 325, MV_SC44_SMOKE, 0);
	}

	g_bears = sc->findAniObjectById(ANI_SC44_BEARS, -1);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	MotionController *motion = MctlCompound_getMotionController(compound, 1);

	tihon_setMotion(g_tihon, motion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, sc->_sceneId);

	Scene *prev = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = prev;

	keg_loadState();

	const int flowing = logicVar_getState(kVar_Voda, kS4_StateTechet);

	if (logicVar_get(kVar_Voda) == flowing) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		music_setTrackEnabled(2, true);
	}

	if (logicVar_get(kVar_Kuznya) == 2) {
		Interact *interaction = getGameLoaderInteractionController()->findInteraction(0, ANI_ALESHA, 0);

		if (interaction)
			interaction->_objectId = ANI_TIHON;
	} else {
		Interact *interaction = getGameLoaderInteractionController()->findInteraction(ANI_TIHON, ANI_ALESHA, 0);

		if (interaction)
			interaction->_objectId = 0;
	}
}

} // End of namespace Popovich

} // End of namespace NGI
