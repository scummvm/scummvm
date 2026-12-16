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
#include "ngi/debugchannels.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/sound.h"

#include "common/debug.h"

namespace NGI {

namespace Popovich {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_67 = 5913,
	ANI_SC67_VOROTA = 5915,
	ANI_SC67_SHTYR_H = 5919,
	ANI_SC67_TABLE = 5924,
	ANI_SC67_FIRE = 5931,
	ANI_SC67_SHTYR_V = 5936,
	PIC_SC67_ALL = 10070,
	PIC_SC67_BOX = 5941,
	PIC_SC67_PLANKA = 5942,
	PIC_SC67_LIGHT = 5943,
	PIC_SC67_PL_1 = 5944,
	PIC_SC67_PL_2 = 5945,
	PIC_SC67_STOYKA = 7313,
	PIC_SC67_UHO = 7314,
	MV_SC67_SHTYR_H_R_L = 5920,
	MV_SC67_SHTYR_H_L_R = 5923,
	MV_SC67_TABLE = 5925,
	MV_SC67_FIRE = 5934,
	MV_SC67_SHTYR_V_CLOSE = 5937,
	MV_SC67_SHTYR_V_OPEN = 5939,
	MV_AL_PUT_FAKEL = 5948,
	MV_AL_SHTYR_DOWN = 5949,
	MV_AL_NEP_1 = 1093,
	QU_SC67_SC63 = 5914,
	QU_SC67_OPENED = 5253,
	QU_SC67_CLOSED = 5258,
	QU_SC67_SC68 = 5932,
	QU_SC67_VOROTA = 5946,
	SND_67_013 = 7283,
	MSG_SHTYR_DOWN = 5922,
	MSG_GOTO_SHTYR = 5956,
	MSG_SHOW_VIDEO = 2507,
	MSG_HELP = 109,
	CURSOR_HAND = 312
};

// the variable of the vertical bolts, not a LOGICVAR of popovich.xml (windows-1251)
const char kVar_Shtyr_vert[] = "\xD8\xF2\xFB\xF0\xFC_\xE2\xE5\xF0\xF2"; // Штырь_верт

// kShtyrLinks (47B31C): the vertical bolts that a press on the bolt of the row toggles
const int kShtyrLinks[6][6] = {
	{ 0, 0, 1, 0, 1, 0 },
	{ 0, 0, 0, 1, 1, 1 },
	{ 1, 0, 0, 1, 1, 0 },
	{ 0, 1, 1, 0, 1, 1 },
	{ 1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 0, 0 }
};

AniObject *g_vert[6]; // 47FA3C: ANI_SC67_SHTYR_V and its 5 copies
AniObject *g_horiz[6]; // 47FA54: ANI_SC67_SHTYR_H and its 5 copies
AniObject *g_vorota; // 47FA6C: ANI_SC67_VOROTA
AniObject *g_table; // 47FA70: ANI_SC67_TABLE
AniObject *g_fire; // 47FA74: ANI_SC67_FIRE
PictureObject *g_planka; // 47FA78: PIC_SC67_PLANKA
PictureObject *g_box; // 47FA7C: PIC_SC67_BOX
PictureObject *g_pl1; // 47FA80: PIC_SC67_PL_1
PictureObject *g_pl2; // 47FA84: PIC_SC67_PL_2
PictureObject *g_stoyka; // 47FA8C: PIC_SC67_STOYKA
PictureObject *g_light; // 47FA88: PIC_SC67_LIGHT
PictureObject *g_all; // 47FA90: PIC_SC67_ALL
int g_solved; // 47FA94
int g_presses; // 47FA98
PSound *g_sound; // 47FA9C: SND_67_013
double g_flickerBase; // 47FA10
double g_flickerAmp; // 47FA18
double g_flickerStep; // 47FA20
double g_flickerPhase; // 47FA28
double g_flickerJitter; // 47FA30
int g_flickerInterval; // 47FA38

// Scene_runQueueByIdWithAni (404000)
bool runQueueById(int queueId, int flags) {
	return Horse::runQueueCopy(queueId, flags);
}

// scene67_flickerLight (420730)
void scene67_flickerLight() {
	const int8 alpha = static_cast<int8>(static_cast<int64>((sin(g_flickerPhase) * g_flickerAmp + g_flickerBase) * 0.5));

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (!(static_cast<uint32>(g_ngi->_updateTicks) % static_cast<uint32>(g_flickerInterval)))
		g_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_flickerJitter * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	g_light->_picture->setAlpha(alpha);
}

// scene67_updatePriorities (4207E0)
void scene67_updatePriorities() {
	if (g_alesha->getPosY() <= 290) {
		g_box->_z = -60;
		g_planka->_z = -30;

		for (uint i = 0; i < ARRAYSIZE(g_vert); i++)
			g_vert[i]->_z = -40;
	} else {
		g_box->_z = 30;
		g_planka->_z = 60;

		for (uint i = 0; i < ARRAYSIZE(g_vert); i++)
			g_vert[i]->_z = 40;
	}
}

// scene67_pushShtyr (420860)
void scene67_pushShtyr() {
	const int index = (g_alesha->getPosX() - 655) / 14;

	// guard: the original indexes the bolts without a test
	if (index < 0 || index >= static_cast<int>(ARRAYSIZE(g_vert)))
		return;

	if (2 * index + 300 == g_vert[index]->getPosY())
		g_alesha->startMovement(MV_AL_SHTYR_DOWN, 0x69, -1);
	else
		g_alesha->startMovement(MV_AL_NEP_1, 0x69, -1);
}

// scene67_getPuzzleResult (4208D0)
int scene67_getPuzzleResult() {
	for (uint i = 0; i < ARRAYSIZE(g_horiz); i++) {
		AniObject *bolt = g_horiz[i];

		if (!(i % 2) && bolt->getPosX() != 345 && (bolt->_flags & 4))
			return 0;

		if (i % 2 == 1 && bolt->getPosX() != 258 && (bolt->_flags & 4))
			return 0;
	}

	if (!(g_horiz[0]->_flags & 4) && !(g_horiz[1]->_flags & 4) && !(g_horiz[2]->_flags & 4) &&
			!(g_horiz[3]->_flags & 4) && !(g_horiz[4]->_flags & 4) && !(g_horiz[5]->_flags & 4))
		return 0;

	return g_solved;
}

// scene67_resetBoltsIfWrong (420980)
void scene67_resetBoltsIfWrong() {
	if (g_presses < 6)
		return;

	bool wrong = false;

	for (uint i = 0; i < ARRAYSIZE(g_horiz); i++) {
		if (g_vert[i]->currMovement())
			return;

		if (!(i % 2)) {
			const int x = g_horiz[i]->getPosX();

			if (x != 345 && x != 335)
				wrong = true;
		}

		if (i % 2 == 1) {
			const int x = g_horiz[i]->getPosX();

			if (x != 258 && x != 268)
				wrong = true;
		}
	}

	if (wrong) {
		int y = 300;

		for (uint i = 0; i < ARRAYSIZE(g_vert); i++, y += 2) {
			if (y != g_vert[i]->getPosY())
				g_vert[i]->startMovement(MV_SC67_SHTYR_V_CLOSE, 0x6E, -1);
		}

		// guard: the sound may be missing
		if (g_sound)
			g_sound->play(0, 0, -1);
	}

	g_presses = 0;
}

// scene67_toggleVertBolt (420A70)
void scene67_toggleVertBolt(int index) {
	if (2 * index + 300 == g_vert[index]->getPosY())
		g_vert[index]->startMovement(MV_SC67_SHTYR_V_OPEN, 0x6E, -1);
	else
		g_vert[index]->startMovement(MV_SC67_SHTYR_V_CLOSE, 0x6E, -1);
}

// scene67_onShtyrDown (420AC0)
void scene67_onShtyrDown() {
	const int index = (g_alesha->getPosX() - 671) / 14 + 1;

	// guard: the original indexes the bolts and the table without a test
	if (index < 0 || index >= static_cast<int>(ARRAYSIZE(g_vert)))
		return;

	g_vert[index]->startMovement(MV_SC67_SHTYR_V_OPEN, 0x64, -1);
	g_presses++;

	for (int i = 0; i < 6; i++) {
		if (kShtyrLinks[index][i])
			scene67_toggleVertBolt(i);
	}
}

// scene67_updateHorizBolts (420B30)
void scene67_updateHorizBolts() {
	for (uint i = 0; i < ARRAYSIZE(g_horiz); i++) {
		const Movement *movement = g_vert[i]->currMovement();

		if (!movement)
			continue;

		if (static_cast<uint16>(movement->_id) == MV_SC67_SHTYR_V_OPEN) {
			if (i % 2)
				g_horiz[i]->startMovement(MV_SC67_SHTYR_H_R_L, 0x65, -1);
			else
				g_horiz[i]->startMovement(MV_SC67_SHTYR_H_L_R, 0x65, -1);
		}

		movement = g_vert[i]->currMovement();

		// guard: the original reads the movement again without a test
		if (movement && static_cast<uint16>(movement->_id) == MV_SC67_SHTYR_V_CLOSE) {
			if (i % 2)
				g_horiz[i]->startMovement(MV_SC67_SHTYR_H_L_R, 0x65, -1);
			else
				g_horiz[i]->startMovement(MV_SC67_SHTYR_H_R_L, 0x65, -1);
		}
	}
}

// scene67_updateLight (420BC0)
void scene67_updateLight() {
	if ((logicVar_get(kVar_Fakel) == 1 || !(g_fire->_flags & 4) || (g_vorota->_flags & 4)) && !g_table->currMovement())
		g_light->_flags &= ~4;

	if (g_alesha->currMovement() && logicVar_get(kVar_Svet) == 1) {
		const Movement *movement = g_alesha->currMovement();

		if (static_cast<uint16>(movement->_id) == MV_AL_PUT_FAKEL) {
			if (movement->_curFrame == 15) {
				g_light->setFlags(g_light->_flags | 4);
				g_light->_picture->setAlpha(21);
				g_table->startMovement(MV_SC67_TABLE, 0x69, -1);
			}

			const int frame = g_alesha->currMovement()->_curFrame;

			if (frame > 12)
				g_light->_picture->setAlpha(255 * (frame - 11) / 15);

			if (g_alesha->currMovement()->_curFrame == 15)
				logicVar_set(kVar_Svet, 2);
		}
	}

	if ((g_fire->_flags & 4) && !g_fire->currMovement())
		g_fire->startAnimEx(MV_SC67_FIRE, 200, -1, -1);
}

// scene67_onSolved (420D10)
void scene67_onSolved() {
	g_solved = 0;
	g_pl1->_flags &= ~4;
	g_pl2->_flags &= ~4;
	g_table->hide();
	g_vorota->setFlags(g_vorota->_flags | 4);
	g_all->setFlags(4);
	logicVar_set(kVar_Vorota, 1);

	for (uint i = 0; i < ARRAYSIZE(g_horiz); i++) {
		g_horiz[i]->stopMovement();
		g_horiz[i]->hide();
	}

	runQueueById(QU_SC67_VOROTA, 0);
	static_cast<MctlGrid *>(MctlCompound_getMotionController(getSc2MctlCompoundBySceneId(SC_67), 0))->fillCells(4, 35, 14, 41, 1);
}

// the video modal of movie11.avi (scene67_videoPlayerCtor 421510, destructor body 421550)
class Scene67Movie : public ModalVideoPlayer {
public:
	~Scene67Movie() override {
		GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_67, QU_SC67_SC68);
	}
};

} // End of anonymous namespace

// scene67_updateCursor (420DC0)
int scene67_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if ((!(g_fire->_flags & 4) || g_fire->getPosX() < 400) && objectId == PIC_SC67_UHO)
		*cursor = CURSOR_HAND;

	return 0;
}

// scene67_handler (420DF0)
int scene67_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SHTYR_DOWN:
		scene67_onShtyrDown();
		return 0;
	case MSG_GOTO_SHTYR:
		scene67_pushShtyr();
		return 0;
	case MSG_SHOW_VIDEO: {
		video_clearScreen();

		Scene67Movie *player = new Scene67Movie();

		player->_parentObj = nullptr;
		g_ngi->_modalObject = player;

		// the headless recorder cannot time a video: the flag skipIntro ends it at once
		if (!DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
			player->play("movie11.avi");

		return 0;
	}
	case kMsgUpdate:
		scene67_updatePriorities();

		if (g_heroAni && (g_heroAni->_flags & 4)) {
			Scene *scene = g_ngi->_currentScene;

			if (g_heroAni->getPos().x < g_ngi->_sceneRect.left + 200)
				scene->_x = -300 - g_ngi->_sceneRect.left + g_heroAni->getPos().x;

			if (g_heroAni->getPos().x > g_ngi->_sceneRect.right - 200)
				scene->_x = 300 - g_ngi->_sceneRect.right + g_heroAni->getPos().x;
		}

		scene67_updateHorizBolts();
		scene67_updateLight();

		if (scene67_getPuzzleResult())
			scene67_onSolved();

		if (settings_getDetailLevel() != 1 && logicVar_get(kVar_Svet) == 2)
			scene67_flickerLight();

		scene67_resetBoltsIfWrong();
		return 0;
	case MSG_HELP:
		scene67_onSolved();
		return 0;
	default:
		return 0;
	}
}

// scene67_initScene (421000)
void scene67_initScene(Scene *sc) {
	g_vorota = sc->findAniObjectById(ANI_SC67_VOROTA, -1);
	g_table = sc->findAniObjectById(ANI_SC67_TABLE, -1);
	g_fire = sc->findAniObjectById(ANI_SC67_FIRE, -1);

	if (g_fire->_flags & 4)
		g_fire->startAnimEx(MV_SC67_FIRE, 200, -1, -1);

	g_all = sc->findPictureObjectById(PIC_SC67_ALL, 0);
	g_box = sc->findPictureObjectById(PIC_SC67_BOX, 0);
	g_planka = sc->findPictureObjectById(PIC_SC67_PLANKA, 0);
	g_pl1 = sc->findPictureObjectById(PIC_SC67_PL_1, 0);
	g_pl2 = sc->findPictureObjectById(PIC_SC67_PL_2, 0);
	g_stoyka = sc->findPictureObjectById(PIC_SC67_STOYKA, 0);
	g_light = sc->findPictureObjectById(PIC_SC67_LIGHT, 0);
	g_horiz[0] = sc->findAniObjectById(ANI_SC67_SHTYR_H, -1);
	g_horiz[0]->_z = 30;
	g_solved = 1;
	g_presses = 0;
	g_sound = sound_findById(SND_67_013);

	MessageQueue *queue = sc->findMessageQueue(QU_SC67_SC63);
	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;

	if (logicVar_get(kVar_Vorota)) {
		g_pl1->_flags &= ~4;
		g_pl2->_flags &= ~4;
		g_table->hide();
		static_cast<MctlGrid *>(MctlCompound_getMotionController(getSc2MctlCompoundBySceneId(SC_67), 0))->fillCells(4, 35, 14, 41, 1);
		cmd->_messageNum = QU_SC67_OPENED;
		g_vorota->setFlags(g_vorota->_flags | 4);
		g_all->setFlags(4);
	} else {
		g_horiz[0]->show1(305, 191, MV_SC67_SHTYR_H_L_R, 0);
		cmd->_messageNum = QU_SC67_CLOSED;
		g_vorota->setFlags(g_vorota->_flags & 0xFFFB);
		g_all->setFlags(0);
	}

	// guard: the queue is in the scene data
	if (queue)
		queue->addCommandToEnd(cmd);

	g_vert[0] = sc->findAniObjectById(ANI_SC67_SHTYR_V, -1);
	g_vert[0]->_z = 40;
	g_vert[0]->show1(598, logicVar_get(kVar_Vorota) ? 321 : 300, MV_SC67_SHTYR_V_CLOSE, 0);

	int copyIndex = 1;
	int y = 323;
	int x = 612;

	for (int bar = 198; bar < 233; bar += 7) {
		AniObject *horiz = new AniObject(sc->findAniObjectById(ANI_SC67_SHTYR_H, -1));

		g_horiz[copyIndex] = horiz;
		sc->addStaticAni(horiz, true);

		if (!logicVar_get(kVar_Vorota)) {
			horiz->_z = 30;
			horiz->show1(305 - 7 * (copyIndex % 2), bar, MV_SC67_SHTYR_H_L_R, 0);
		}

		AniObject *vert = new AniObject(sc->findAniObjectById(ANI_SC67_SHTYR_V, -1));

		g_vert[copyIndex] = vert;
		sc->addStaticAni(vert, true);
		vert->_z = 40;

		if (logicVar_get(kVar_Vorota))
			vert->show1(x, y, MV_SC67_SHTYR_V_CLOSE, 0);
		else
			vert->show1(x, y - 21, MV_SC67_SHTYR_V_CLOSE, 0);

		copyIndex++;
		x += 14;
		y += 2;
	}

	g_flickerBase = 180.0;
	g_flickerAmp = 50.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerJitter = 3.0;
	g_flickerInterval = 4;

	if (!logicVar_get(kVar_Svet))
		logicVar_set(kVar_Svet, 1);

	if (!logicVar_get(kVar_Shtyr_vert))
		logicVar_set(kVar_Shtyr_vert, 1);

	if (!logicVar_get(kVar_Fakel))
		logicVar_set(kVar_Fakel, 1);

	if (logicVar_get(kVar_Fakel) == 1)
		g_light->_flags &= ~4;
}

} // End of namespace Popovich

} // End of namespace NGI
