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
	SC_63 = 1586,
	ANI_TIHON = 400,
	ANI_SC63_RAT = 1597,
	PIC_SC63_NORA = 1627,
	MV_AL_SMALLING = 1602,
	MV_AL_HOLEHEAD = 1604,
	QU_SC63_RAT_IN = 1636,
	QU_SC63_RAT_OUT = 1637,
	QU_SC63_NORA = 7574,
	TK_SC63_TIH_003 = 2241,
	TK_SC63_TIH_004 = 2302,
	ST_AL_SW = 341,
	ST_TIH_S = 1056,
	MSG_TIHON_OUT = 1264,
	MSG_AL_GO = 7575
};

AniObject *g_rat; // 47F9A0: ANI_SC63_RAT
PictureObject *g_nora; // 47F9A4: PIC_SC63_NORA
MotionController *g_tihonMotion; // 47F9A8
int g_ratTick; // 47F9AC: the frame of the last rat queue

// Scene_runQueueByIdWithAni (404000)
bool runQueueById(int queueId, int flags) {
	return Horse::runQueueCopy(queueId, flags);
}

// scene63_updateRatQueues (41F460)
void scene63_updateRatQueues() {
	const Movement *movement = g_alesha->currMovement();
	bool holeMovement = false;

	if (movement && (static_cast<uint16>(movement->_id) == MV_AL_HOLEHEAD || static_cast<uint16>(movement->_id) == MV_AL_SMALLING)) {
		holeMovement = true;
		g_ratTick = g_ngi->_updateTicks;
	}

	const uint32 elapsed = static_cast<uint32>(g_ngi->_updateTicks - g_ratTick);

	if (g_rat->_flags & 4) {
		if ((holeMovement && !g_rat->currMovement()) || elapsed > 100) {
			runQueueById(QU_SC63_RAT_IN, 0);
			g_ratTick = g_ngi->_updateTicks;
		}
	} else if (elapsed > 150) {
		runQueueById(QU_SC63_RAT_OUT, 0);
		g_ratTick = g_ngi->_updateTicks;
	}
}

// scene63_aleshaGoToNora (41F500)
void scene63_aleshaGoToNora() {
	MctlCompound *compound = getSc2MctlCompoundBySceneId(SC_63);
	MessageQueue *queue = compound->startMove(g_alesha, 224, 414, 1, ST_AL_SW);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_messageNum = QU_SC63_NORA;
	cmd->_wait = 1;
	queue->addCommandToEnd(cmd);
	queue->setFlags(queue->getFlags() | 1);

	runQueueById(queue->_listId, 0);
	g_alesha->setFlags(g_alesha->_flags | 0x100);
}

} // End of anonymous namespace

// scene63_initScene (41F7D0)
void scene63_initScene(Scene *sc) {
	g_ratTick = g_ngi->_updateTicks;
	g_rat = sc->findAniObjectById(ANI_SC63_RAT, -1);
	g_nora = sc->findPictureObjectById(PIC_SC63_NORA, 0);
	logicVar_set(kVar_Tihon, 10);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *saved = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = saved;

	g_tihonMotion = MctlCompound_getMotionController(compound, 1);
	tihon_setMotion(g_tihon, g_tihonMotion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, SC_63);
}

// scene63_handler (41F5E0)
int scene63_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgUpdate) {
		scene63_updateRatQueues();
		glasses_combineInventory();
		tihon_update(g_tihon);
		return 0;
	}

	if (cmd->_messageNum != MSG_TIHON_OUT) {
		if (cmd->_messageNum == MSG_AL_GO)
			scene63_aleshaGoToNora();

		return 0;
	}

	const uint16 talkId = g_tihonAni->getPosX() <= g_nora->pivotX() ? TK_SC63_TIH_004 : TK_SC63_TIH_003;

	Command *say = new Command();

	say->_cmd = kCmdUnused11;
	say->_parentId = ANI_TIHON;
	say->_param = -1;
	say->_messageNum = talkId;
	say->_wait = 1;
	say->_excFlags = 2;

	if (!g_tihon->_walking) {
		say->postMessage();
		return 0;
	}

	const int targetX = g_tihon->_targetX;
	const int targetY = g_tihon->_targetY;
	Movement *movement = g_tihonAni->currMovement();

	if (movement) {
		const int staticsId = static_cast<uint16>(movement->_nextStatic->_id);
		const Common::Point size = movement->getMovementSize(1, staticsId);

		g_tihonAni->setStatic(staticsId);

		const int y = g_tihonAni->pivotY() - size.y;

		g_tihonAni->setPos(g_tihonAni->pivotX() - size.x, y);
	}

	tihon_startWalk(g_tihon, targetX, targetY, ST_TIH_S, say, nullptr);
	return 0;
}

} // End of namespace Popovich

} // End of namespace NGI
