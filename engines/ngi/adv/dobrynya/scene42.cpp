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

#include "ngi/adv/dobrynya/scenesc.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	// consts begin
	QU_SC42_ELI_ENTER_FR_SC41 = 1173,
	QU_SC42_ELI_ENTER_FR_SC45 = 1175,
	QU_SC42_TALK = 1219,
	ANI_SC42_VERBLUD = 5906,
	MV_SC42_VERBLUD_DN = 5907,
	ANI_SC42_WATER = 5916,
	ANI_SC42_RAIN = 6128,
	MV_SC42_RAIN = 6129,
	QU_SC42_WATER = 6131,
	SND_42_015 = 7421,
	// consts end
	// local begin
	// local end
};

const char kVar_Bereg_pruda[] = "\xC1\xE5\xF0\xE5\xE3_\xEF\xF0\xF3\xE4\xE0"; // Берег_пруда

// scene42_update (414F70): Elisei is put behind at the end of his walk in from the scenes 41 and 45
void scene42_update() {
	if (!g_eliAni->currMovement())
		return;

	Common::Array<MessageQueue *> &queues = *g_ngi->_globalMessageQueueList;

	for (uint i = 0; i < queues.size(); i++) {
		MessageQueue *queue = queues[i];

		if (!queue)
			continue;

		if (queue->_id != QU_SC42_ELI_ENTER_FR_SC41 && queue->_id != QU_SC42_ELI_ENTER_FR_SC45)
			continue;

		// the movement can end while the queues are walked: the original reads it without a test
		if (queue->getCount() == 1 && g_eliAni->currMovement() && g_eliAni->currMovement()->_curFrame == 3)
			g_eliAni->_z = -30;
	}
}

} // End of anonymous namespace

// sceneHandler42 (414F50)
int sceneHandler42(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate)
		scene42_update();

	return 0;
}

// scene42_initScene (414FD0)
void scene42_initScene(Scene *scene, const Entrance &entrance) {
	if (Popovich::logicVar_get(kVar_Bereg_pruda) == 1) {
		g_ngi->_behaviorManager->enableAllQueuesForAni(scene->findAniObjectById(ANI_SC42_WATER, -1), 0);

		scene->findAniObjectById(ANI_SC42_RAIN, -1)->show1(400, 300, MV_SC42_RAIN, 0);
		scene->findAniObjectById(ANI_SC42_RAIN, -1)->_z = -40;

		Popovich::sound_playById(SND_42_015, 1, 0, -1);

		MessageQueue *queue = scene->findMessageQueue(entrance._queueId);

		if (queue) {
			Command *cmd = new Command();

			cmd->_cmd = kCmdQueue;
			cmd->_messageNum = QU_SC42_WATER;
			cmd->_wait = 1;
			queue->addCommandToEnd(cmd);
		}
	} else {
		g_ngi->_behaviorManager->enableAllQueuesForAni(scene->findAniObjectById(ANI_SC42_WATER, -1), 1);
		scene->findAniObjectById(ANI_SC42_RAIN, -1)->hide();
	}

	if (Popovich::logicVar_get(kVar_Bereg_pruda) != 2) {
		scene->findAniObjectById(ANI_SC42_VERBLUD, -1)->hide();
		return;
	}

	scene->findAniObjectById(ANI_SC42_VERBLUD, -1)->show1(387, 352, MV_SC42_VERBLUD_DN, 0);
	scene->findAniObjectById(ANI_SC42_VERBLUD, -1)->_z = -40;

	MessageQueue *queue = scene->findMessageQueue(entrance._queueId);

	if (queue) {
		Command *cmd = new Command();

		cmd->_cmd = kCmdQueue;
		cmd->_messageNum = QU_SC42_TALK;
		cmd->_wait = 1;
		queue->addCommandToEnd(cmd);
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
