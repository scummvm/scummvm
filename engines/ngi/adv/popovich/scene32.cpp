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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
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
	ANI_TIHON = 400,
	SC_31 = 696,
	SC_32 = 818,
	ANI_SC32_BARD1 = 819,
	MV_SC32_BD1_DEMAND = 820,
	ST_SC32_BD1_STA = 821,
	MV_SC32_BD1_PLAY = 822,
	MV_SC32_BD1_START = 824,
	MV_SC32_BD1_STOP = 825,
	MV_SC32_BD1_CANCEL = 826,
	ANI_SC32_BARD2 = 828,
	MV_SC32_BD2_PLAY = 829,
	MV_SC32_BD2_START = 831,
	ST_SC32_BD2_STA = 832,
	MV_SC32_BD2_STOP = 833,
	ANI_SC32_BARD3 = 834,
	MV_SC32_BD3_START = 837,
	ST_SC32_BD3_STA = 838,
	PIC_SC32_HAT = 843,
	ANI_SC32_NOTES = 894,
	MV_AL_PUT_NOTES = 906,
	QU_SC32_ALLTOGETHER = 910,
	ST_TIH_S = 1056,
	ANI_SC32_TABLE = 1211,
	MSG_TIHON_OUT = 1264,
	TK_SC32_TIH_002_7 = 2206
	// consts end
};

AniObject *g_notes; // 47F2D4
AniObject *g_table; // 47F2D0
AniObject *g_bard1; // 47F2D8
AniObject *g_bard2; // 47F2DC
AniObject *g_bard3; // 47F2E0
PictureObject *g_hat; // 47F2E4
MotionController *g_tihonMotion; // 47F2E8

// scene31_updateAleshaPriority (413E70): it stands between the code of SC_31 and SC_32
void scene31_updateAleshaPriority() {
	const Common::Point pos = g_alesha->getPos();

	if (pos.y <= 390) {
		if (pos.x >= 490) {
			if (pos.y < 350)
				g_alesha->_z = 250;
		} else {
			g_alesha->_z = 15;
		}
	} else {
		g_alesha->_z = 5;
	}
}

// the id of the movement that the animation runs, 0 for none
int runningMovementId(AniObject *ani) {
	Movement *movement = ani->currMovement();

	return movement ? movement->_id : 0;
}

// scene32_updateBardBehaviors (413EC0)
void scene32_updateBardBehaviors() {
	BehaviorController *behavior = g_ngi->_behaviorManager.get();

	if (runningMovementId(g_alesha) == MV_AL_PUT_NOTES) {
		const int move1 = runningMovementId(g_bard1);

		if (move1 == MV_SC32_BD1_PLAY || move1 == MV_SC32_BD1_START)
			g_bard1->startMovement(MV_SC32_BD1_STOP, 10, -1);

		const int move2 = runningMovementId(g_bard2);

		if (move2 == MV_SC32_BD2_PLAY || move2 == MV_SC32_BD2_START)
			g_bard2->startMovement(MV_SC32_BD2_STOP, 11, -1);

		g_bard3->stopMovement();
		g_bard3->show1(430, 370, MV_SC32_BD3_START, 0);
	}

	if (!(g_table->_flags & 4)) {
		behavior->enableAllQueuesForAni(g_bard2, 1);
		behavior->enableAllQueuesForAni(g_bard3, 1);
		behavior->enableAni(g_bard1, ST_SC32_BD1_STA, MV_SC32_BD1_START, 1);
		behavior->enableAni(g_bard1, ST_SC32_BD1_STA, MV_SC32_BD1_DEMAND, 0);
		behavior->enableAni(g_bard1, ST_SC32_BD1_STA, MV_SC32_BD1_CANCEL, 0);
		behavior->enableAni(g_bard1, ST_SC32_BD1_STA, QU_SC32_ALLTOGETHER, 0);
		return;
	}

	behavior->enableAni(g_bard2, ST_SC32_BD2_STA, MV_SC32_BD2_START, 0);
	behavior->enableAni(g_bard3, ST_SC32_BD3_STA, MV_SC32_BD3_START, 0);
	behavior->enableAni(g_bard1, ST_SC32_BD1_STA, MV_SC32_BD1_START, 0);

	int demand = 0;
	int cancel = 0;
	int together = 0;

	if (logicVar_get(kVar_Shlyapa) == 1) {
		demand = 1;
	} else if (logicVar_get(kVar_Shlyapa) != 4) {
		cancel = 1;
	} else {
		together = 1;
	}

	behavior->enableAni(g_bard1, ST_SC32_BD1_STA, MV_SC32_BD1_DEMAND, demand);
	behavior->enableAni(g_bard1, ST_SC32_BD1_STA, MV_SC32_BD1_CANCEL, cancel);
	behavior->enableAni(g_bard1, ST_SC32_BD1_STA, QU_SC32_ALLTOGETHER, together);
}

}

// scene32_handler (4140F0)
int scene32_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgUpdate) {
		g_ngi->_behaviorManager->update();
		scene31_updateAleshaPriority();
		scene32_updateBardBehaviors();
		tihon_update(g_tihon);
		return 0;
	}

	if (cmd->_messageNum != MSG_TIHON_OUT)
		return 0;

	const int talkId = (g_tihonAni->getPosX() <= static_cast<int>(g_hat->_x)) + TK_SC32_TIH_002_7;
	Command *talk = new Command();

	talk->_cmd = 11;
	talk->_parentId = ANI_TIHON;
	talk->_param = -1;
	talk->_messageNum = talkId;
	talk->_wait = 1;
	talk->_excFlags = 2;

	if (!g_tihon->_walking) {
		talk->postMessage();
		return 0;
	}

	const int targetX = g_tihon->_targetX;
	const int targetY = g_tihon->_targetY;
	Movement *movement = g_tihonAni->currMovement();

	if (movement) {
		// guard: the original reads the first statics of the movement without a test
		const int startId = movement->_prevStatic ? movement->_prevStatic->_id : 0;
		const Common::Point size = movement->getMovementSize(1, startId);

		g_tihonAni->setStatic(startId);

		const int y = g_tihonAni->getPos().y - size.y;

		g_tihonAni->setPos(g_tihonAni->getPos().x - size.x, y);
	}

	tihon_startWalk(g_tihon, targetX, targetY, ST_TIH_S, talk, nullptr);
	return 0;
}

// scene32_initScene (4142D0)
void scene32_initScene(Scene *sc) {
	// unusedSceneDy (4809AC) is only written (resetGlobals_4809A8)
	g_notes = sc->findAniObjectById(ANI_SC32_NOTES, -1);
	g_table = sc->findAniObjectById(ANI_SC32_TABLE, -1);
	g_bard1 = sc->findAniObjectById(ANI_SC32_BARD1, -1);
	g_bard2 = sc->findAniObjectById(ANI_SC32_BARD2, -1);
	g_bard3 = sc->findAniObjectById(ANI_SC32_BARD3, -1);
	g_hat = sc->findPictureObjectById(PIC_SC32_HAT, 0);

	if (logicVar_get(kVar_Shlyapa) == 0)
		logicVar_set(kVar_Shlyapa, 5);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *current = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = current;

	g_tihonMotion = MctlCompound_getMotionController(compound, 1);
	tihon_setMotion(g_tihon, g_tihonMotion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, SC_32);
}

} // End of namespace Popovich

} // End of namespace NGI
