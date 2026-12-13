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
#include "ngi/inventory.h"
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
	MSG_AL_TAKE = 366,
	QU_SC52_LSH_ALESHA = 699,
	ST_TIH_NE = 1137,
	MSG_TIHON_OUT = 1264,
	SC_52 = 1299,
	ANI_INV_SVISTOK = 1326,
	ANI_SC52_CHAIN = 1339,
	ANI_SC52_RING = 1345,
	ST_SC52_RING = 1347,
	ST_SC52_RING_NO = 1349,
	ANI_SC52_KRUK = 1350,
	PIC_SC52_LIGHT1 = 1363,
	PIC_SC52_LIGHT2 = 1364,
	PIC_SC52_LIGHT3 = 1365,
	PIC_SC52_LIGHT4 = 1366,
	PIC_SC52_LIGHT5 = 1367,
	ANI_SC52_LESHYI = 1371,
	ST_SC52_LSH_IN = 1373,
	QU_SC52_LSH_OUT = 1375,
	QU_SC52_ENTER_FR_SC53 = 1440,
	TK_SC52_TIH_003 = 2226,
	TK_SC52_TIH_004 = 2227,
	QU_SC52_RING_TRIPLE = 2303,
	QU_SC52_LSH_BACKHOME_BAD = 2304,
	QU_SC52_LSH_TIHON_NEW = 2311,
	QU_SC52_LSH_HIDE = 2527
	// consts end
};

// The state of Леший_болотный that the whistle gives: "Уже отдал свисток"
const char kState_UzheOtdalSvistok[] = "\xD3\xE6\xE5 \xEE\xF2\xE4\xE0\xEB \xF1\xE2\xE8\xF1\xF2\xEE\xEA";

// Леший_болотный_сц52
const char kVar_LeshijSc52[] = "\xCB\xE5\xF8\xE8\xE9_\xE1\xEE\xEB\xEE\xF2\xED\xFB\xE9_\xF1\xF6""52";

PictureObject *s_light1; // 47F840
PictureObject *s_light2; // 47F844
PictureObject *s_lights[3]; // 47F848: PIC_SC52_LIGHT3 to 5
double s_flickerBase; // 47F858
double s_flickerAmp; // 47F860
double s_flickerStep; // 47F868
double s_flickerPhase; // 47F870
double s_flickerJitter; // 47F878
int s_flickerPeriod; // 47F880
uint32 s_time; // 47F884: the frame counter when the Leshyi may come out, 0 for none
AniObject *s_kruk; // 47F888
AniObject *s_ring; // 47F88C
AniObject *s_leshyi; // 47F890
AniObject *s_chain; // 47F894
int s_talked; // 47F898: Tihon talked on the way in
MotionController *s_motion; // 47F89C

// scene52_flickerLight (41D790)
void scene52_flickerLight(PictureObject *picture) {
	const int value = static_cast<int>(sin(s_flickerPhase) * s_flickerAmp + s_flickerBase);

	s_flickerPhase = s_flickerStep + s_flickerPhase;

	if (!(static_cast<uint32>(g_ngi->_updateTicks) % static_cast<uint32>(s_flickerPeriod)))
		s_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * s_flickerJitter * 0.00003051850947599719 + s_flickerPhase;

	if (s_flickerPhase > 6.28)
		s_flickerPhase = s_flickerPhase - 6.28;

	// guard: the picture or its texture is missing
	if (picture && picture->getTexture())
		picture->getTexture()->setAlpha(static_cast<byte>(value));
}

// scene52_onAleshaTake (41D830): Alesha takes the ring
void scene52_onAleshaTake() {
	if (!s_ring->_staticsId)
		return;

	if (s_ring->_staticsId == ST_SC52_RING) {
		if (!(s_leshyi->_flags & 4)) {
			runQueue(QU_SC52_LSH_OUT, 0);
			s_time = g_ngi->_updateTicks;

			MessageQueue *queue = g_alesha->getMessageQueue();

			if (queue) {
				Command *cmd = new Command(g_alesha->_id, kCmdSetFlags, 128, 0, 0, 0, 1, 0, 0, 0);

				cmd->_excFlags |= 3;
				cmd->_messageNum = 128;
				cmd->_z = 0;
				queue->addCommandToEnd(cmd);
			}
		}
	} else if (s_ring->_staticsId == ST_SC52_RING_NO) {
		runQueue(QU_SC52_RING_TRIPLE, 0);
	}
}

// scene52_updateLeshyi (41D9E0)
void scene52_updateLeshyi() {
	if (s_leshyi->currMovement())
		s_leshyi->_objectFlags &= 0xFFFFFEFF;
	else
		s_leshyi->_objectFlags |= 0x100;

	if (s_time) {
		s_chain->_objectFlags &= ~0x100;

		const uint32 elapsed = static_cast<uint32>(g_ngi->_updateTicks) - s_time;

		if (logicVar_get(kVar_LeshijSc52) != 1 || elapsed <= 50 || s_leshyi->currMovement()) {
			if (!logicVar_get(kVar_LeshijSc52) && elapsed > 50) {
				if (!s_leshyi->currMovement()) {
					s_time = 0;
					runQueue(QU_SC52_LSH_ALESHA, 0);
				}
			}
		} else {
			s_time = 0;
			runQueue(QU_SC52_LSH_BACKHOME_BAD, 0);
		}
	} else {
		if (!(s_leshyi->_flags & 4) || s_leshyi->currMovement() || s_leshyi->_messageQueueId > 0) {
			if (!(s_leshyi->_flags & 4))
				s_chain->_objectFlags |= 0x100;
		} else if (s_leshyi->_staticsId == ST_SC52_LSH_IN) {
			runQueue(QU_SC52_LSH_HIDE, 0);
			s_time = 0;
		}
	}
}

// scene52_tihonTalkOnEnter (41DB80): Tihon talks when Alesha comes from the scene 53
void scene52_tihonTalkOnEnter() {
	if (!(g_alesha->_flags & 0x100))
		return;

	if (g_alesha->getPos().x != 490 || g_alesha->getPos().y != 260)
		return;

	if (s_talked)
		return;

	MessageQueue *queue = nullptr;

	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if (static_cast<uint16>((*g_ngi->_globalMessageQueueList)[i]->_id) == QU_SC52_ENTER_FR_SC53) {
			queue = (*g_ngi->_globalMessageQueueList)[i];
			break;
		}
	}

	if (!queue)
		return;

	int talk;

	if (static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_SVISTOK))) {
		talk = TK_SC52_TIH_003;
		logicVar_set(kVar_Alesha, 10);
	} else {
		talk = TK_SC52_TIH_004;
	}

	Command *say = new Command();

	say->_messageNum = talk;
	say->_param = -1;
	say->_cmd = kCmdUnused11;
	say->_parentId = ANI_ALESHA;
	say->_wait = 1;
	say->_excFlags = 2;
	queue->addCommandToEnd(say);
	s_talked = 1;
}

// scene52_tihonOut (41DCC0): Tihon walks over, then QU_SC52_LSH_TIHON_NEW runs
void scene52_tihonOut() {
	MessageQueue *queue = s_motion->makeQueue(g_tihonAni, 333, 313, 1, ST_TIH_NE);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_messageNum = QU_SC52_LSH_TIHON_NEW;
	cmd->_wait = 1;
	queue->addCommandToEnd(cmd);
	queue->setFlags(queue->getFlags() | 1);

	if (!queue->run(g_tihonAni))
		delete queue;
}

} // End of anonymous namespace

// scene52_flickerLights (41DB10): the frame callback
void scene52_flickerLights() {
	if (settings_getDetailLevel() == 1)
		return;

	scene52_flickerLight(s_light1);
	s_light1->renderAtPos(138, 68);
	s_light1->renderAtPos(690, 106);
	scene52_flickerLight(s_light2);

	for (int i = 0; i < 3; i++)
		scene52_flickerLight(s_lights[i]);
}

// scene52_handler (41DD90)
int scene52_handler(Command *cmd) {
	if (cmd->_cmd == kCmdObjectInteraction && cmd->_x == ANI_SC52_LESHYI)
		s_time = 0;

	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgUpdate:
		if (g_heroAni) {
			Scene *scene = g_ngi->_currentScene;

			if (g_heroAni->getPos().x < g_ngi->_sceneRect.left + 200)
				scene->_x = -300 - g_ngi->_sceneRect.left + g_heroAni->getPos().x;

			if (g_heroAni->getPos().x > g_ngi->_sceneRect.right - 200)
				scene->_x = 300 - g_ngi->_sceneRect.right + g_heroAni->getPos().x;
		}

		fishingPole_combineInventory();
		tihon_update(g_tihon);

		if (g_ngi->_currentScene->_sceneId == SC_52)
			scene52_updateLeshyi();

		scene52_tihonTalkOnEnter();
		break;
	case MSG_AL_TAKE:
		scene52_onAleshaTake();
		break;
	case MSG_TIHON_OUT:
		scene52_tihonOut();
		break;
	default:
		break;
	}

	return 0;
}

// scene52_initScene (41DEA0)
void scene52_initScene(Scene *sc) {
	s_light1 = sc->findPictureObjectById(PIC_SC52_LIGHT1, 0);
	s_light2 = sc->findPictureObjectById(PIC_SC52_LIGHT2, 0);
	s_lights[0] = sc->findPictureObjectById(PIC_SC52_LIGHT3, 0);
	s_lights[1] = sc->findPictureObjectById(PIC_SC52_LIGHT4, 0);
	s_lights[2] = sc->findPictureObjectById(PIC_SC52_LIGHT5, 0);
	s_flickerBase = 180.0;
	s_flickerAmp = 50.0;
	s_flickerStep = 0.4;
	s_flickerPhase = 0.0;
	s_flickerJitter = 3.0;
	s_flickerPeriod = 4;

	s_kruk = sc->findAniObjectById(ANI_SC52_KRUK, -1);
	s_ring = sc->findAniObjectById(ANI_SC52_RING, -1);
	s_leshyi = sc->findAniObjectById(ANI_SC52_LESHYI, -1);
	s_chain = sc->findAniObjectById(ANI_SC52_CHAIN, -1);

	if (s_kruk->_flags & 4)
		logicVar_set(kVar_Set, 1);
	else
		logicVar_set(kVar_Set, 2);

	g_krukSelected = 0;
	s_talked = 0;

	if (!(s_leshyi->_flags & 4) || s_leshyi->currMovement())
		s_time = 0;
	else
		s_time = g_ngi->_updateTicks;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	s_motion = MctlCompound_getMotionController(compound, 1);
	tihon_setMotion(g_tihon, s_motion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, SC_52);

	if (logicVar_get(kVar_Leshij_bolotnyj) == logicVar_getState(kVar_Leshij_bolotnyj, kState_UzheOtdalSvistok)) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		music_setTrackEnabled(2, true);
	}
}

} // End of namespace Popovich

} // End of namespace NGI
