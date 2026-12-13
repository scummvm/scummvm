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
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/scenehelp5.h"
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	// consts begin
	ANI_ALESHA = 317,
	ANI_TIHON = 400,
	MV_TIH_GO_W = 1108,
	ST_TIH_E = 1131,
	ST_TIH_W = 1134,
	MSG_TIHON_OUT = 1264,
	SC_48 = 5815,
	ANI_SC48_KASHCHEY = 5817,
	ANI_SC48_FIRE = 5818,
	MV_SC48_FIRE = 5819,
	MV_SC48_KSHCH_GETUP = 5823,
	ST_SC48_KSHCH_GETUP = 5824,
	QU_SC48_SC47 = 5825,
	PIC_SC48_FORWARD = 5827,
	PIC_SC48_LADDER = 5829,
	PIC_SC48_LIGHT = 5830,
	ANI_SC48_GEAR_F = 5836,
	MV_TIH_KRADETSYA = 5838,
	ST_TIH_ISPUG = 5839,
	MV_TIH_LADDER_DOWN = 5842,
	MV_TIH_POLZET_FW = 5844,
	MV_TIH_POLZET_BK = 5845,
	MV_TIH_LADDER_RUN = 5846,
	MV_SC48_GEAR_F = 5848,
	ANI_SC48_GEAR_M = 5862,
	MV_SC48_GEAR_M = 5864,
	ANI_SC48_GEAR_B = 5866,
	MV_SC48_GEAR_B = 5867,
	ANI_SC48_GEAR_S = 5869,
	MV_SC48_GEAR_S = 5870,
	MV_TIH_PUT_GEAR_B = 5871,
	MV_TIH_PUT_GEAR_M = 5873,
	MV_TIH_PUT_GEAR_S = 5874,
	MSG_PUT_GEAR = 5875,
	QU_SC48_PUT_GEAR_M = 5876,
	QU_SC48_PUT_GEAR_S = 5877,
	QU_SC48_PUT_GEAR_B = 5878,
	MSG_TRY_PUT_GEAR = 5879,
	MSG_TAKE_GEAR = 5880,
	MV_TIH_NEP_4 = 5881,
	SND_48_017 = 6211,
	SND_48_018 = 6212,
	MV_TIH_DRINK_1 = 7444,
	ANI_SC48_BOTTLE_1 = 7447,
	ANI_SC48_BOTTLE_2 = 7448,
	PIC_CSR_GOLEFT_FAR = 10046,
	PIC_CSR_GORIGHT_FAR = 10047
	// consts end
};

// The states of Кащеев_родник: "Насос работает" and "Насос не работает"
const char kState_NasosRabotaet[] = "\xCD\xE0\xF1\xEE\xF1 \xF0\xE0\xE1\xEE\xF2\xE0\xE5\xF2";
const char kState_NasosNeRabotaet[] = "\xCD\xE0\xF1\xEE\xF1 \xED\xE5 \xF0\xE0\xE1\xEE\xF2\xE0\xE5\xF2";

// Gear slots (41BD10) and the offset of a carried gear to Tihon (41BD60)
const int kSlotX[3] = { 358, 336, 301 };
const int kSlotY[3] = { 369, 395, 381 };
const int kCarryDx[3] = { -37, -38, -31 };
const int kCarryDy[3] = { -29, -29, -29 };

// The tables of 4708DC (queue per item), 4708E8 (weight per item) and 4708FC (mask bit per gear)
const int kPutQueue[3] = { QU_SC48_PUT_GEAR_M, QU_SC48_PUT_GEAR_S, QU_SC48_PUT_GEAR_B };
const int kWeight[3] = { 20, 10, 30 };
const int kMask[3] = { 1, 2, 4 };

PictureObject *s_light; // 47F6A8
double s_flickerBase; // 47F6B0
double s_flickerAmp; // 47F6B8
double s_flickerStep; // 47F6C0
double s_flickerPhase; // 47F6C8
double s_flickerJitter; // 47F6D0
int s_flickerPeriod; // 47F6D8
AniObject *s_kashchey; // 47F6DC
PictureObject *s_ladder; // 47F6E4
AniObject *s_gear[3]; // 47F6E8: ANI_SC48_GEAR_M, _S, _B
int s_gearMask; // 47F6F4: 1 M, 2 S, 4 B
int s_cursor; // 47F6F8
int s_busy; // 47F708: the walking controller was enabled at the end of the last frame
MctlCompound *s_mctl; // 47F70C
PSound *s_soundWork; // 47F710: SND_48_018
PSound *s_soundStay; // 47F714: SND_48_017
AniObject *s_bottle1; // 47F718
AniObject *s_bottle2; // 47F71C
int s_weights[3]; // 47F720: the weight on each of the three slots

// Sound_play on ANI_SC48_GEAR_F (vtable +28); a sound that the scene lacks is skipped (guard)
void soundPlay(PSound *sound) {
	if (sound)
		sound->play(1, ANI_SC48_GEAR_F, -1);
}

void soundStop(PSound *sound) {
	if (sound)
		sound->stop();
}

} // End of anonymous namespace

// scene48_updateTihonPriority (41BDA0)
static void scene48_updateTihonPriority() {
	g_tihonAni->_z = 0;

	Movement *movement = g_tihonAni->currMovement();

	if (movement && movement->_id == MV_TIH_DRINK_1)
		g_tihonAni->_z = 10;
}

static void scene48_updateGears();

// scene48_tryPutWeight (41BDD0)
static void scene48_tryPutWeight() {
	const int item = logicVar_get(kVar_Nasos) - 1;
	const int slot = logicVar_get(kVar_Shtyri);

	// guard: the original reads the tables past their end for an item outside 1 to 3
	if (item < 0 || item > 2)
		return;

	bool fits = false;

	if (slot == 1) {
		fits = !(kWeight[item] + s_weights[1] > 30);
	} else if (slot == 2) {
		fits = kWeight[item] + s_weights[0] <= 30 && s_weights[2] + kWeight[item] <= 40;
	} else if (slot == 3) {
		fits = kWeight[item] + s_weights[1] <= 40;
	}

	if (fits) {
		runQueue(kPutQueue[item], 0);
		s_weights[slot - 1] = kWeight[item];
	} else {
		g_tihonAni->startMovement(MV_TIH_NEP_4, S5::newQueueId(), -1);
	}

	logicVar_set(kVar_Nasos, 4);
	logicVar_set(kVar_Shtyri, 4);
}

// scene48_areGearsRunning (41BEC0)
static bool scene48_areGearsRunning() {
	bool result = true;

	for (int i = 0; i < 3; i++) {
		if (!s_gear[i]->currMovement())
			result = false;
	}

	return result;
}

// scene48_updateGears (41BEF0)
static void scene48_updateGears() {
	int placed[3] = { 0, 0, 0 };

	for (int i = 0; i < 3; i++) {
		if ((s_gear[i]->_flags & 4) && (s_gearMask & kMask[i]))
			placed[i] = 1;
	}

	if (placed[0]) {
		s_gear[0]->startAnimEx(MV_SC48_GEAR_M, S5::newQueueId(), -1, -1);

		if (placed[1]) {
			s_gear[1]->startAnimEx(MV_SC48_GEAR_S, S5::newQueueId(), -1, -1);

			if (placed[2]) {
				s_gear[2]->startAnimEx(MV_SC48_GEAR_B, S5::newQueueId(), -1, -1);
				logicVar_set(kVar_Kascheev_rodnik, logicVar_getState(kVar_Kascheev_rodnik, kState_NasosRabotaet));
			}
		}
	}

	// a gear runs while the one before it stands: it goes back to its slot
	for (int i = 1; i < 3; i++) {
		AniObject *gear = s_gear[i];

		if (gear->currMovement() && !s_gear[i - 1]->currMovement()) {
			gear->stopMovementClearAnimEx();
			logicVar_set(kVar_Kascheev_rodnik, logicVar_getState(kVar_Kascheev_rodnik, kState_NasosNeRabotaet));
			gear->show1(kSlotX[i], kSlotY[i], MV_SC48_GEAR_S, 0);
			gear->show1(kSlotX[i], kSlotY[i], MV_SC48_GEAR_B, 0);
		}
	}
}

// scene48_removeWeight (41C060)
static void scene48_removeWeight() {
	const int item = logicVar_get(kVar_Nasos) - 1;

	// guard: the original reads the tables past their end for an item outside 1 to 3
	if (item < 0 || item > 2)
		return;

	for (int i = 0; i < 3; i++) {
		if (s_weights[i] == kWeight[item])
			s_weights[i] = 0;

		logicVar_set(kVar_Kolesa, s_gearMask);
	}

	s_gearMask &= ~kMask[item];
	scene48_updateGears();

	soundStop(s_soundWork);

	if (s_soundStay && !s_soundStay->getStatus())
		soundPlay(s_soundStay);
}

// scene48_updateGearCarry (41C100)
static void scene48_updateGearCarry() {
	Movement *movement = g_tihonAni->currMovement();

	if (movement) {
		int index = -1;
		int movementId = 0;

		switch (movement->_id) {
		case MV_TIH_PUT_GEAR_B:
			index = 2;
			movementId = MV_SC48_GEAR_B;
			break;
		case MV_TIH_PUT_GEAR_M:
			index = 0;
			movementId = MV_SC48_GEAR_M;
			break;
		case MV_TIH_PUT_GEAR_S:
			index = 1;
			movementId = MV_SC48_GEAR_S;
			break;
		default:
			break;
		}

		if (index >= 0) {
			const Common::Point pos = g_tihonAni->getPos();
			const int x = pos.x + kCarryDx[index];
			const int y = pos.y + kCarryDy[index];

			s_gear[index]->show1(x, y, movementId, 0);

			if (x == kSlotX[index] && y == kSlotY[index])
				s_gearMask |= kMask[index];
		}

		logicVar_set(kVar_Kolesa, s_gearMask);
	}

	scene48_updateGears();

	if (logicVar_get(kVar_Kolesa) == 7) {
		if (s_soundWork && !s_soundWork->getStatus())
			soundPlay(s_soundWork);

		soundStop(s_soundStay);
	} else {
		soundStop(s_soundWork);

		if (s_soundStay && !s_soundStay->getStatus())
			soundPlay(s_soundStay);
	}
}

// scene48_isOverBottle (41C2A0)
static bool scene48_isOverBottle() {
	uint32 pixel;

	if (s_bottle1->getPixelAtPos(S5::mouseX(), S5::mouseY(), &pixel))
		return true;

	return s_bottle2->getPixelAtPos(S5::mouseX(), S5::mouseY(), &pixel);
}

// scene48_walkToScrollEdge (41C310)
static void scene48_walkToScrollEdge() {
	if (!s_mctl->_isEnabled)
		return;

	if (scene48_isOverBottle())
		return;

	const int x = g_tihonAni->getPos().x;

	if (x >= 1962 && (S5::mouseX() < 1987 || s_cursor == PIC_CSR_GOLEFT_FAR))
		MctlCompound_startMove(s_mctl, g_tihonAni, 1996, 457, 1, ST_TIH_W);

	if (x <= 1117 && (S5::mouseX() > 1092 || s_cursor == PIC_CSR_GORIGHT_FAR))
		MctlCompound_startMove(s_mctl, g_tihonAni, 1091, 457, 1, ST_TIH_E);
}

// scene48_updateTihonState (41C3D0)
static void scene48_updateTihonState() {
	const int busy = s_busy;

	if (busy == 0) {
		if (g_tihonAni->currMovement()) {
			s_busy = s_mctl->_isEnabled;
			return;
		}

		const int x = g_tihonAni->getPos().x;

		if (x < 1200) {
			if (g_tihonAni->_staticsId == ST_TIH_W) {
				logicVar_set(kVar_Krovat, 2);
				s_mctl->activate();
			}
		} else {
			if (g_tihonAni->_staticsId == ST_TIH_E) {
				logicVar_set(kVar_Krovat, 1);
				s_mctl->activate();
			}
		}
	}

	if (busy == 1) {
		Movement *movement = g_tihonAni->currMovement();

		if (movement) {
			if (movement->_id == MV_TIH_KRADETSYA || movement->_id == MV_TIH_POLZET_FW)
				s_mctl->deactivate();

			s_busy = s_mctl->_isEnabled;
			return;
		}

		if (g_tihonAni->_staticsId == ST_TIH_E) {
			const Common::Point pos = g_tihonAni->getPos();

			if (pos.x == 1091 && pos.y == 377)
				s_mctl->deactivate();
		}

		if (g_tihonAni->_staticsId == ST_TIH_W) {
			const Common::Point pos = g_tihonAni->getPos();

			if (pos.x == 1996 && pos.y == 377)
				s_mctl->deactivate();
		}
	}

	s_busy = s_mctl->_isEnabled;
}

// scene48_updateTihonMovement (41C500)
static void scene48_updateTihonMovement() {
	if (!g_tihonAni->currMovement()) {
		if (g_tihonAni->getPosX() >= 1962 && g_tihonAni->getPosX() <= 1987)
			g_tihonAni->setPos(1987, g_tihonAni->getPosY());

		if (g_tihonAni->getPosX() >= 1092 && g_tihonAni->getPosX() <= 1117)
			g_tihonAni->setPos(1092, g_tihonAni->getPosY());
	}

	if (s_kashchey->_staticsId == ST_SC48_KSHCH_GETUP) {
		Movement *movement = g_tihonAni->currMovement();

		if (movement && movement->_id != MV_TIH_LADDER_RUN) {
			g_tihonAni->stopQueue();
			g_tihonAni->startMovement(MV_TIH_LADDER_RUN, S5::newQueueId(), -1);
		}

		if (!g_tihonAni->currMovement()) {
			g_tihonAni->stopQueue();
			g_tihonAni->startMovement(MV_TIH_LADDER_RUN, S5::newQueueId(), -1);
		}

		movement = g_tihonAni->currMovement();

		if (movement && movement->_id == MV_TIH_LADDER_RUN && movement->_curFrame == 17)
			gameLoaderPreloadScene(SC_48, QU_SC48_SC47);

		return;
	}

	if (s_busy != 0)
		return;

	if (g_tihonAni->_staticsId == ST_TIH_ISPUG)
		return;

	if (logicVar_get(kVar_Krovat) == 1) {
		if (logicVar_get(kVar_Kaschej) - 1 != 0)
			return;

		if (g_tihonAni->getPos().x <= 1820) {
			g_tihonAni->stopQueue();
			g_tihonAni->show1(1825, 376, MV_TIH_LADDER_RUN, S5::newQueueId());
		} else {
			g_tihonAni->stopQueue();
			g_tihonAni->startMovement(MV_TIH_GO_W, S5::newQueueId(), -1);
		}
	} else if (logicVar_get(kVar_Krovat) == 2) {
		if (g_tihonAni->getPos().x < 1739) {
			g_tihonAni->stopQueue();
			g_tihonAni->startMovement(MV_TIH_POLZET_BK, S5::newQueueId(), -1);
		}
	}
}

// scene48_kashcheyGetUp (41C750)
static void scene48_kashcheyGetUp() {
	if (s_busy != 0)
		return;

	Movement *movement = g_tihonAni->currMovement();

	if (!movement)
		return;

	const int id = movement->_id;

	if (id == MV_TIH_LADDER_DOWN || id == MV_TIH_LADDER_RUN || id == MV_TIH_POLZET_FW || id == MV_TIH_POLZET_BK)
		return;

	if (g_tihonAni->getPos().x < 1970 && g_tihonAni->getPos().x > 990)
		s_kashchey->startMovement(MV_SC48_KSHCH_GETUP, S5::newQueueId(), -1);
}

// scene48_flickerLight (41C7C0)
static void scene48_flickerLight() {
	const int value = static_cast<int>(sin(s_flickerPhase) * s_flickerAmp + s_flickerBase);

	s_flickerPhase = s_flickerStep + s_flickerPhase;

	if (!(static_cast<uint32>(g_ngi->_updateTicks) % static_cast<uint32>(s_flickerPeriod)))
		s_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * s_flickerJitter * 0.00003051850947599719 + s_flickerPhase;

	if (s_flickerPhase > 6.28)
		s_flickerPhase = s_flickerPhase - 6.28;

	s_light->getTexture()->setAlpha(static_cast<byte>(value / 2));
}

// scene48_saveCursor (41C870): the cursor that the controller proposes
int scene48_saveCursor(int *cursor, int objectId, CObject *arg3) {
	s_cursor = *cursor;

	return 0;
}

// sceneHandler48 (41C880)
int sceneHandler48(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_PUT_GEAR:
		scene48_updateGearCarry();
		break;
	case kMsgLButtonDown:
		scene48_walkToScrollEdge();
		break;
	case kMsgUpdate:
		if (g_tihonAni->_flags & 4) {
			Scene *scene = g_ngi->_currentScene;

			if (g_heroAni->getPos().x < g_ngi->_sceneRect.left + 200)
				scene->_x = -300 - g_ngi->_sceneRect.left + g_heroAni->getPos().x;

			if (g_heroAni->getPos().x > g_ngi->_sceneRect.right - 200)
				scene->_x = 300 - g_ngi->_sceneRect.right + g_heroAni->getPos().x;
		}

		if (settings_getDetailLevel() != 1)
			scene48_flickerLight();

		if (g_tihonAni->_flags & 4) {
			scene48_updateTihonPriority();
			scene48_updateTihonState();
			scene48_updateTihonMovement();
			scene48_kashcheyGetUp();
		}
		break;
	case MSG_TIHON_OUT:
		g_ngi->_gameLoader->_heroId = ANI_ALESHA;
		g_heroAni = g_alesha;
		g_scrollSpeed = 6;
		s_mctl->activate();

		if (scene48_areGearsRunning())
			logicVar_set(kVar_Voda, 2);
		break;
	case MSG_TRY_PUT_GEAR:
		scene48_tryPutWeight();
		break;
	case MSG_TAKE_GEAR:
		scene48_removeWeight();
		break;
	default:
		break;
	}

	return 0;
}

// scene48_initScene (41CA00)
void scene48_initScene(Scene *sc) {
	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	getSc2MctlCompoundBySceneId(sc->_sceneId)->detachAllObjects();
	getSc2MctlCompoundBySceneId(sc->_sceneId)->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	g_ngi->_gameLoader->_heroId = ANI_TIHON;
	g_heroAni = g_tihonAni;
	CursorController_setScene(inputController(g_ngi->_gameLoader.get()), sc->_sceneId);

	s_light = sc->findPictureObjectById(PIC_SC48_LIGHT, 0);
	s_flickerBase = 180.0;
	s_flickerAmp = 50.0;
	s_flickerStep = 0.8;
	s_flickerPhase = 0.0;
	s_flickerJitter = 3.0;
	s_flickerPeriod = 4;

	AniObject *fire = sc->findAniObjectById(ANI_SC48_FIRE, -1);

	fire->startAnimEx(MV_SC48_FIRE, 200, -1, -1);

	// three copies of the fire at fixed spots
	static const int kFireX[3] = { 1135, 1466, 1506 };
	static const int kFireY[3] = { 165, 159, 159 };

	for (int i = 0; i < 3; i++) {
		AniObject *copy = new AniObject(sc->findAniObjectById(ANI_SC48_FIRE, -1));

		sc->addStaticAni(copy, true);
		copy->show1(kFireX[i], kFireY[i], MV_SC48_FIRE, 0);
		copy->startAnimEx(MV_SC48_FIRE, 201 + i, -1, -1);
	}

	s_kashchey = sc->findAniObjectById(ANI_SC48_KASHCHEY, -1);

	AniObject *gearF = sc->findAniObjectById(ANI_SC48_GEAR_F, -1);

	gearF->startAnimEx(MV_SC48_GEAR_F, 204, -1, -1);

	s_ladder = sc->findPictureObjectById(PIC_SC48_LADDER, 0);
	s_gear[0] = sc->findAniObjectById(ANI_SC48_GEAR_M, -1);
	s_gear[1] = sc->findAniObjectById(ANI_SC48_GEAR_S, -1);
	s_gear[2] = sc->findAniObjectById(ANI_SC48_GEAR_B, -1);

	for (int i = 0; i < 3; i++)
		s_gear[i]->_z = 20;

	logicVar_set(kVar_Kaschej, 1);
	logicVar_set(kVar_Krovat, 1);
	s_busy = 1;
	s_mctl = getSc2MctlCompoundBySceneId(sc->_sceneId);

	Texture_toRle(sc->findPictureObjectById(PIC_SC48_FORWARD, 0)->getTexture());

	s_soundWork = sound_findById(SND_48_018);
	s_soundStay = sound_findById(SND_48_017);

	if (!logicVar_get(kVar_Kascheev_rodnik))
		logicVar_set(kVar_Kascheev_rodnik, logicVar_getState(kVar_Kascheev_rodnik, kState_NasosNeRabotaet));

	if (logicVar_get(kVar_Kascheev_rodnik) == logicVar_getState(kVar_Kascheev_rodnik, kState_NasosNeRabotaet))
		soundPlay(s_soundStay);
	else
		soundPlay(s_soundWork);

	s_bottle1 = sc->findAniObjectById(ANI_SC48_BOTTLE_1, -1);
	s_bottle2 = sc->findAniObjectById(ANI_SC48_BOTTLE_2, -1);
	s_gearMask = logicVar_get(kVar_Kolesa);
	scene48_updateGears();
}

} // End of namespace Popovich

} // End of namespace NGI
