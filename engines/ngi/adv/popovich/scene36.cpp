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
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	// consts begin
	ANI_ALESHA = 317,
	QU_SC36_ENTER_FR_SC37_GOOD = 849,
	ANI_INV_HAT = 1198,
	MV_AL_CLIMB_TREE = 1225,
	MV_AL_FALL_ON_PIPE = 1230,
	MV_TIH_CLIMB_TREE = 1235,
	ANI_SC36_HUT = 1245,
	ST_SC36_HUT_180 = 1251,
	QU_SC36_ENTER_FR_SC37_BAD = 1259,
	PIC_SC36_LIGHT = 1276,
	ANI_SC36_FENCELADDER = 1281,
	ST_SC36_LADDER = 1285,
	TK_SC36_TIH_004 = 2268
	// consts end
};

AniObject *g_hut; // 47F360
AniObject *g_fenceLadder; // 47F364
PictureObject *g_light; // 47F368
double g_lightBase; // 47F370
double g_lightAmplitude; // 47F378
double g_lightStep; // 47F380
double g_lightPhase; // 47F388
double g_lightJump; // 47F390
int g_lightPeriod; // 47F398
int g_talkAdded; // 47F39C

// scene36_updateAleshaPriority (415A30)
void scene36_updateAleshaPriority() {
	Movement *movement = g_alesha->currMovement();

	if (movement && movement->_id == MV_AL_FALL_ON_PIPE) {
		if (movement->_curFrame > 2)
			g_alesha->_z = 300;

		if (movement->_curFrame > 6)
			g_alesha->_z = 10;
	}
}

// scene36_updateQuestVars (415A70)
void scene36_updateQuestVars() {
	const int ladder = g_fenceLadder->getStaticsId();
	const int hut = g_hut->getStaticsId();

	if (ladder == ST_SC36_LADDER) {
		if (hut == ST_SC36_HUT_180) {
			logicVar_set(kVar_Zabor_lestnica, 3);
			logicVar_set(kVar_Tihon, 3);
		} else {
			logicVar_set(kVar_Zabor_lestnica, 2);
			logicVar_set(kVar_Tihon, 2);
		}
	} else {
		logicVar_set(kVar_Zabor_lestnica, 1);
		logicVar_set(kVar_Tihon, 0);
	}

	if (getGameLoaderInventory()->getCountItemsWithId(ANI_INV_HAT) != 0) {
		logicVar_set(kVar_Tihon, 1);
		return;
	}

	if (logicVar_get(kVar_Cygan) == 4)
		logicVar_set(kVar_Tihon, 1);
}

// scene36_pickScrollTarget (415B20)
void scene36_pickScrollTarget() {
	Movement *tihon = g_tihonAni->currMovement();
	const int tihonMovement = tihon ? tihon->_id : 0;
	Movement *alesha = g_alesha->currMovement();
	const int aleshaMovement = alesha ? alesha->_id : 0;

	if (tihonMovement == MV_TIH_CLIMB_TREE)
		g_heroAni = g_tihonAni;
	else if (aleshaMovement == MV_AL_CLIMB_TREE)
		g_heroAni = g_alesha;
}

// scene36_tihonTalkOnEnter (415B80)
void scene36_tihonTalkOnEnter() {
	if (!(g_alesha->_flags & 0x100))
		return;

	const Common::Point pos = g_alesha->getPos();

	if (pos.x != 280 || pos.y != 615 || g_talkAdded)
		return;

	Common::Array<MessageQueue *> &queues = *g_ngi->_globalMessageQueueList;

	for (uint i = 0; i < queues.size(); i++) {
		MessageQueue *queue = queues[i];

		if (static_cast<uint16>(queue->_id) != QU_SC36_ENTER_FR_SC37_GOOD && static_cast<uint16>(queue->_id) != QU_SC36_ENTER_FR_SC37_BAD)
			continue;

		const int talkId = (getGameLoaderInventory()->getCountItemsWithId(ANI_INV_HAT) != 0) + TK_SC36_TIH_004;
		Command *cmd = new Command();

		cmd->_messageNum = talkId;
		cmd->_param = -1;
		cmd->_cmd = 11;
		cmd->_parentId = ANI_ALESHA;
		cmd->_wait = 1;
		cmd->_excFlags = 2;
		queue->addCommandToEnd(cmd);
		g_talkAdded = 1;
		return;
	}
}

}

// scene36_flickerLight (415B70): the jump to 415990
void scene36_flickerLight() {
	if (settings_getDetailLevel() == 1)
		return;

	const int alpha = static_cast<int>(sin(g_lightPhase) * g_lightAmplitude + g_lightBase);

	g_lightPhase = g_lightStep + g_lightPhase;

	if (!(static_cast<uint>(g_ngi->_updateTicks) % static_cast<uint>(g_lightPeriod)))
		g_lightPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_lightJump * 0.00003051850947599719 + g_lightPhase;

	if (g_lightPhase > 6.28)
		g_lightPhase = g_lightPhase - 6.28;

	if (g_light->_picture)
		g_light->_picture->setAlpha(static_cast<byte>(alpha));
}

// scene36_handler (415CC0)
int scene36_handler(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate) {
		const Common::Rect &rc = g_ngi->_sceneRect;

		if (g_heroAni) {
			if (g_heroAni->getPos().y < rc.top + 200)
				g_ngi->_currentScene->_y = g_heroAni->getPos().y - rc.top - 300;

			if (g_heroAni->getPos().y > rc.bottom - 200)
				g_ngi->_currentScene->_y = g_heroAni->getPos().y - rc.bottom + 300;
		}

		scene36_updateQuestVars();
		scene36_updateAleshaPriority();
		scene36_pickScrollTarget();
		tihon_update(g_tihon);
		scene36_tihonTalkOnEnter();
	}

	return 0;
}

// scene36_initScene (415D90)
void scene36_initScene(Scene *sc) {
	g_hut = sc->findAniObjectById(ANI_SC36_HUT, -1);
	g_fenceLadder = sc->findAniObjectById(ANI_SC36_FENCELADDER, -1);
	g_talkAdded = 0;
	g_light = sc->findPictureObjectById(PIC_SC36_LIGHT, 0);
	g_lightBase = 180.0;
	g_lightAmplitude = 50.0;
	g_lightStep = 0.4;
	g_lightPhase = 0.0;
	g_lightJump = 3.0;
	g_lightPeriod = 4;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *current = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = current;

	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_clearPositions(g_tihon);
}

} // End of namespace Popovich

} // End of namespace NGI
