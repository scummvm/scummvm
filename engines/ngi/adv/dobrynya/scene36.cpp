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
#include "ngi/modal.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/dobrynya/ui.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	// consts begin
	SC_36 = 336,
	SC_37 = 337,
	MSG_SHOW_VIDEO = 508,
	ANI_SC36_REMEN = 5593,
	MV_SC36_REMEN = 5594,
	MSG_SC36_STARTKVAS = 5631,
	MSG_SC36_ADDTOKVAS = 5632,
	MSG_SC36_STOP_REMEN = 5818,
	QU_SC36_FIRSTTALK = 6788,
	SND_36_038 = 8196,
	SND_36_039 = 8197,
	SND_36_040 = 8198
	// consts end
};

const char kVar_Kolesa_apparata[] = "\xCA\xEE\xEB\xE5\xF1\xE0_\xE0\xEF\xEF\xE0\xF0\xE0\xF2\xE0"; // Колеса_аппарата
const char kVar_Scena_s_mashinoj[] = "\xD1\xF6\xE5\xED\xE0_\xF1_\xEC\xE0\xF8\xE8\xED\xEE\xE9"; // Сцена_с_машиной
const char kVar_Kvasoperegonnaya_mashina[] = "\xCA\xE2\xE0\xF1\xEE\xEF\xE5\xF0\xE5\xE3\xEE\xED\xED\xE0\xFF_\xEC\xE0\xF8\xE8\xED\xE0"; // Квасоперегонная_машина

} // End of anonymous namespace

// sceneHandler36 (4124D0)
int sceneHandler36(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	const int message = cmd->_messageNum;

	if (message > MSG_SC36_ADDTOKVAS) {
		if (message == MSG_SC36_STOP_REMEN) {
			AniObject *belt = g_ngi->_currentScene->findAniObjectById(ANI_SC36_REMEN, -1);

			// guard: the original uses the animation without a test
			if (belt)
				belt->stopMovementClearAnimEx();
		}

		return 0;
	}

	if (message == MSG_SC36_ADDTOKVAS) {
		Popovich::logicVar_set(kVar_Kolesa_apparata, Popovich::logicVar_get(kVar_Kolesa_apparata) + 1);

		return 0;
	}

	if (message != MSG_SHOW_VIDEO) {
		if (message == MSG_SC36_STARTKVAS) {
			const int queueId = g_ngi->_globalMessageQueueList->compact();
			AniObject *belt = g_ngi->_currentScene->findAniObjectById(ANI_SC36_REMEN, -1);

			// guard: the original uses the animation without a test
			if (belt)
				belt->startAnimEx(MV_SC36_REMEN, queueId, -1, -1);
		}

		return 0;
	}

	ModalVideoPlayer *player = new ModalVideoPlayer();

	player->_parentObj = nullptr;

	Command *end = new Command();

	end->_cmd = kCmdMessage;
	end->_messageNum = kMsgPreloadScene;
	end->_parentId = SC_36;
	end->_param = SC_37;
	end->_excFlags = 2;

	player->_endCommand = end;

	playVideo(player, "movie05.avi");

	g_ngi->_modalObject = player;

	return 0;
}

// scene36_initScene (4126B0)
void scene36_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);

	sceneObjects().push_back(depthList);

	if (Popovich::logicVar_get(kVar_Kvasoperegonnaya_mashina) == 1)
		Popovich::sound_playById(SND_36_039, 1, 0, -1);
	else if (Popovich::logicVar_get(kVar_Kvasoperegonnaya_mashina) == 2)
		Popovich::sound_playById(SND_36_040, 1, 0, -1);
	else
		Popovich::sound_playById(SND_36_038, 1, 0, -1);

	if (Popovich::logicVar_get(kVar_Scena_s_mashinoj))
		return;

	MessageQueue *queue = scene->findMessageQueue(entrance._queueId);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_messageNum = QU_SC36_FIRSTTALK;
	cmd->_wait = 1;

	queue->addCommandToEnd(cmd);
}

} // End of namespace Dobrynya

} // End of namespace NGI
