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

// The ids of the authors (gameobj.h)
enum {
	SC_64 = 1607,
	ANI_SC64_WITCH = 1614,
	ANI_SC64_EYES = 1645,
	PIC_SC64_TREES = 1634,
	PIC_SC64_TABLE = 1609,
	PIC_SC64_HRS_BGR = 7531,
	MV_SC64_WITCH_TAKE_APPLE = 1617,
	MV_SC64_WITCH_GIVE_POTION = 1621,
	MV_SC64_EYES = 1646,
	MV_AL_TRY_TAKE = 2306,
	QU_SC64_HIT = 1661,
	QU_SC64_ENTER_FR_SC63 = 1632,
	MSG_TIHON_OUT = 1264,
	MSG_SHOW_VIDEO = 2507
};

// The states of the variable of the apple garden (windows-1251)
const char kState_Zahodil_v_sad[] = "\xC7\xE0\xF5\xEE\xE4\xE8\xEB \xE2 \xF1\xE0\xE4"; // Заходил в сад
const char kState_Videl_yabloki[] = "\xC2\xE8\xE4\xE5\xEB \xFF\xE1\xEB\xEE\xEA\xE8"; // Видел яблоки

AniObject *g_witch; // 47F9B0: ANI_SC64_WITCH
AniObject *g_eyes; // 47F9B4: ANI_SC64_EYES
PictureObject *g_trees; // 47F9B8: PIC_SC64_TREES
MctlGrid *g_cellGrid; // 47F9BC
PictureObject *g_hrsBgr; // 47F9C0: PIC_SC64_HRS_BGR
int g_eyesTick; // 47F9C4: the frame of the last change of the eyes
int g_tryTake; // 47F9C8: the click on the table

// Scene_runQueueByIdWithAni (404000)
bool runQueueById(int queueId, int flags) {
	return Horse::runQueueCopy(queueId, flags);
}

// scene64_checkTryTake (41F8A0)
void scene64_checkTryTake() {
	const Movement *movement = g_alesha->currMovement();
	const int movementId = movement ? static_cast<uint16>(movement->_id) : 0;

	if (g_tryTake && movementId == MV_AL_TRY_TAKE) {
		runQueueById(QU_SC64_HIT, 0);
		g_tryTake = 0;

		const Common::Point pos = g_alesha->getPos();

		g_alesha->setPos(pos.x + 2, pos.y);
	}
}

// scene64_updateEyes (41F900)
void scene64_updateEyes() {
	const uint32 elapsed = static_cast<uint32>(g_ngi->_updateTicks - g_eyesTick);

	if ((g_eyes->_flags & 4) || elapsed <= 25) {
		if ((g_eyes->_flags & 4) && elapsed > 200) {
			g_eyes->hide();
			g_eyesTick = g_ngi->_updateTicks;
		}
	} else {
		g_eyes->show1(140, 30, MV_SC64_EYES, 0);
		g_eyesTick = g_ngi->_updateTicks;
	}
}

// scene64_updatePriorities (41F970)
void scene64_updatePriorities() {
	const Movement *movement = g_witch->currMovement();
	int movementId = 0;
	int frame = 0;

	if (movement) {
		movementId = static_cast<uint16>(movement->_id);

		if (movementId)
			frame = movement->_curFrame;
	}

	int priority;

	if (movementId == MV_SC64_WITCH_TAKE_APPLE)
		priority = frame <= 15 ? 100 : 300;
	else if (movementId != MV_SC64_WITCH_GIVE_POTION || frame <= 16 || frame >= 20)
		priority = 300;
	else
		priority = 100;

	g_witch->_z = priority;

	if (g_alesha->getPos().y <= 340)
		g_alesha->_z = 160;
	else
		g_alesha->_z = 5;
}

} // End of anonymous namespace

// scene64_initScene (41FB80)
void scene64_initScene(Scene *sc) {
	g_witch = sc->findAniObjectById(ANI_SC64_WITCH, -1);
	g_eyes = sc->findAniObjectById(ANI_SC64_EYES, -1);
	g_trees = sc->findPictureObjectById(PIC_SC64_TREES, 0);
	g_eyesTick = g_ngi->_updateTicks;
	g_tryTake = 0;
	g_glassesLastLens = g_glassesLastLens & ~0xFFFF;

	if (!logicVar_get(kVar_Stol))
		logicVar_set(kVar_Stol, 1);

	if (static_cast<uint>(logicVar_get(kVar_Vedma)) < 2)
		logicVar_set(kVar_Tihon, 13);

	if (logicVar_get(kVar_Vedma) == 4)
		g_witch->hide();

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *saved = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = saved;

	g_cellGrid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));
	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, g_cellGrid);
	tihon_clearPositions(g_tihon);

	g_hrsBgr = sc->findPictureObjectById(PIC_SC64_HRS_BGR, 0);
	g_hrsBgr->_flags &= ~4;

	const int state = logicVar_getState(kVar_Alesha_i_Yabloki, kState_Zahodil_v_sad);

	if (logicVar_get(kVar_Alesha_i_Yabloki) == state) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
		music_setTrackEnabled(2, false);
	} else if (logicVar_get(kVar_Alesha_i_Yabloki) == logicVar_getState(kVar_Alesha_i_Yabloki, kState_Videl_yabloki)) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		music_setTrackEnabled(2, true);
	}
}

// sceneHandler64 (41FA00)
int sceneHandler64(Command *cmd) {
	if (cmd->_cmd == kCmdObjectInteraction)
		g_tryTake = static_cast<uint16>(cmd->_x) == PIC_SC64_TABLE;

	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_TIHON_OUT:
		g_cellGrid->fillCells(9, 46, 12, 49, 0);
		g_cellGrid->fillCells(8, 48, 10, 52, 0);
		return 0;
	case kMsgLButtonDown:
		return 0;
	case kMsgUpdate: {
		AniObject *hero = g_heroAni;
		Scene *scene = g_ngi->_currentScene;

		if (hero && hero->isIdle()) {
			if (hero->getPos().x < 480) {
				scene->_x = -480;
			} else if (hero->getPos().x < g_ngi->_sceneRect.left + 200) {
				scene->_x = -300 - g_ngi->_sceneRect.left + hero->getPos().x;
			} else if (hero->getPos().x > g_ngi->_sceneRect.right - 200) {
				scene->_x = 300 - g_ngi->_sceneRect.right + hero->getPos().x;
			}
		}

		scene64_updatePriorities();
		tihon_update(g_tihon);
		scene64_updateEyes();
		scene64_checkTryTake();
		glasses_combineInventory();
		return 0;
	}
	case MSG_SHOW_VIDEO:
		GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_64, QU_SC64_ENTER_FR_SC63);
		return 0;
	default:
		return 0;
	}
}

} // End of namespace Popovich

} // End of namespace NGI
