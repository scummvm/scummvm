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
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/dobrynya/ui.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_21 = 321,
	ANI_SC21_ZLO = 546,
	PIC_SC22_CUP = 5238,
	QU_SC22_ENTER_FR_SC23_BAD = 734,
	QU_SC22_SC23_NORMAL = 5382,
	QU_SC22_ENTER_DBG = 5212,
	QU_SC22_ENTERTALK_FIRST = 6677,
	QU_SC22_ENTERTALK_GOOD = 6678,
	QU_SC22_ENTERTALK_BAD = 6679,
	QU_SC22_ENTERTALK_SC21 = 8421,
	ANI_SC23_FIRE = 632,
	MV_SC23_FIRE = 633,
	ANI_SC23_WATER = 629,
	MV_SC23_WATER = 630,
	ANI_SC23_ALESHA = 623,
	MSG_SC23_SETZ = 1198,
	PIC_SC24_TABLE = 746,
	MSG_SHOW_MOVIE = 6676,
	QU_SC24_ENTERDBG = 764
};

// the logic variable Двор_Поповича (the yard of Popovich)
const char kVarDvorPopovicha[] = "\xC4\xE2\xEE\xF0_\xCF\xEE\xEF\xEE\xE2\xE8\xF7\xE0";

// the scene follows the hero when he is within 200 px of an edge
void scrollToHero() {
	const Common::Rect &rc = g_ngi->_sceneRect;

	if (!g_heroAni)
		return;

	if (g_heroAni->getPos().x < rc.left + 200)
		g_ngi->_currentScene->_x = -300 - rc.left + g_heroAni->getPos().x;

	if (g_heroAni->getPos().x > rc.right - 200)
		g_ngi->_currentScene->_x = 300 - rc.right + g_heroAni->getPos().x;
}

void forwardToSceneObjects(Command *cmd) {
	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);
}

// the queue of the entrance gets the command that starts the talk queue at its end
void addTalkQueue(MessageQueue *queue, int talkQueueId) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_wait = 1;
	cmd->_messageNum = talkQueueId;
	queue->addCommandToEnd(cmd);
}

}

// scene21_initScene (40CA60)
void scene21_initScene(Scene *scene) {
	DepthList *depthList = new DepthList();

	depthList->add(scene->findAniObjectByCopy(ANI_SC21_ZLO, -1), true, -1);
	depthList->add(g_dobAni, true, -1);

	sceneObjects().push_back(depthList);
	sceneObjects().push_back(new TestoCtrl());

	Elisei *elisei = new Elisei(1, 0);

	elisei->loadScenePositions(scene->_sceneId);
	elisei->_hurryOffScreen = 1;
	elisei->_anyScreenSpot = 0;

	sceneObjects().push_back(elisei);
}

// sceneHandler21 (40C8B0)
int sceneHandler21(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToSceneObjects(cmd);

	if (cmd->_messageNum != kMsgUpdate) {
		if (cmd->_messageNum == MSG_SHOW_MOVIE) {
			ModalVideoPlayer *player = new ModalVideoPlayer();

			player->_parentObj = nullptr;

			playVideo(player, "movie02.avi");

			g_ngi->_modalObject = player;

			Command *end = new Command();

			end->_cmd = kCmdMessage;
			end->_messageNum = kMsgPreloadScene;
			end->_parentId = SC_21;
			end->_param = QU_SC24_ENTERDBG;
			end->_excFlags = 2;

			player->_endCommand = end;
		}

		return 0;
	}

	scrollToHero();

	return 1;
}

// scene22_initScene (40CE20)
void scene22_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	depthList->add(scene->findPictureObjectById(PIC_SC22_CUP, 0), false, -1);

	sceneObjects().push_back(depthList);

	if (entrance._id == QU_SC22_ENTER_FR_SC23_BAD || entrance._id == QU_SC22_SC23_NORMAL) {
		MessageQueue *queue = scene->findMessageQueue(entrance._id);

		if (queue) {
			int talkQueueId = 0;

			if (Popovich::logicVar_get(kVarDvorPopovicha) == 2)
				talkQueueId = QU_SC22_ENTERTALK_FIRST;
			else if (entrance._id == QU_SC22_ENTER_FR_SC23_BAD)
				talkQueueId = QU_SC22_ENTERTALK_BAD;
			else if (entrance._id == QU_SC22_SC23_NORMAL)
				talkQueueId = QU_SC22_ENTERTALK_GOOD;

			addTalkQueue(queue, talkQueueId);
		}
	}

	if (!Popovich::logicVar_get(kVarDvorPopovicha) && entrance._id == QU_SC22_ENTER_DBG) {
		MessageQueue *queue = scene->findMessageQueue(QU_SC22_ENTER_DBG);

		if (queue) {
			addTalkQueue(queue, QU_SC22_ENTERTALK_SC21);

			Popovich::logicVar_set(kVarDvorPopovicha, 2);
		}
	}

	sceneObjects().push_back(new TestoCtrl());
}

// sceneHandler22 (40CD40)
int sceneHandler22(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToSceneObjects(cmd);

	if (cmd->_messageNum != kMsgUpdate)
		return 0;

	scrollToHero();

	return 1;
}

// scene23_initScene (40D250)
void scene23_initScene(Scene *scene) {
	// guard: the original starts the movements of the animations without a test
	AniObject *fire = scene->findAniObjectByCopy(ANI_SC23_FIRE, -1);

	if (fire)
		fire->startAnimEx(MV_SC23_FIRE, 0, -1, -1);

	AniObject *water = scene->findAniObjectByCopy(ANI_SC23_WATER, -1);

	if (water)
		water->startAnimEx(MV_SC23_WATER, 0, -1, -1);

	sceneObjects().push_back(new TestoCtrl());
}

// sceneHandler23 (40D1E0)
int sceneHandler23(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToSceneObjects(cmd);

	if (cmd->_messageNum == MSG_SC23_SETZ) {
		AniObject *alesha = g_ngi->_currentScene->findAniObjectByCopy(ANI_SC23_ALESHA, -1);

		if (alesha)
			alesha->_z = g_eliAni->_z - 1;
	}

	return 0;
}

// scene24_initScene (40D730)
void scene24_initScene(Scene *scene) {
	DepthList *depthList = new DepthList();

	depthList->add(scene->findPictureObjectById(PIC_SC24_TABLE, 0), false, 570);
	depthList->add(g_dobAni, true, -1);

	sceneObjects().push_back(depthList);
	sceneObjects().push_back(new TestoCtrl());
}

// sceneHandler24 (40D680)
int sceneHandler24(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToSceneObjects(cmd);

	if (cmd->_messageNum == MSG_SHOW_MOVIE) {
		ModalVideoPlayer *player = new ModalVideoPlayer();

		player->_parentObj = nullptr;

		playVideo(player, "movie02.avi");

		g_ngi->_modalObject = player;
	}

	return 0;
}

} // End of namespace Dobrynya

} // End of namespace NGI
