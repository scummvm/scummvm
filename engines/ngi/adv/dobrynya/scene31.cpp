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
	SC_31 = 331,
	SC_33 = 333,
	ANI_ELISEI = 378,
	MSG_SHOW_VIDEO = 508,
	ST_ELI_7 = 5019,
	PIC_SC31_PERILA = 5451,
	QU_SC31_SC32 = 5496,
	ANI_SC32_KARLS = 5650,
	MV_SC32_KARLS = 5651,
	ST_SC32_KARLS = 5652,
	PIC_SC32_LIGHT = 5687,
	QU_SC32_TO_MEHA = 5694,
	MSG_SC32_STOP_MEHA = 5695,
	MSG_SC32_START_MEHA = 5696,
	QU_SC31_TALKS_01 = 6730,
	QU_SC31_TALKS_02 = 6731
	// consts end
};

const char kVar_Dobrynya[] = "\xC4\xEE\xE1\xF0\xFB\xED\xFF"; // Добрыня

// the mechanism of scene 32 (vtable 4829F8): the walk of the karl, stopped while Elisei is called
class Scene32MehaCtrl : public SceneObject {
public:
	// scene32_mehaCtrl_ctor (40F530)
	Scene32MehaCtrl() {}

	// scene32_mehaCtrl_handleMessage (40F580)
	bool handleMessage(Command *cmd) override;
	// scene32_mehaCtrl_onFrame (40F5C0)
	void update(int ms) override;

private:
	// scene32_stopMeha (40F5E0), scene32_startMeha (40F660)
	void stopMeha();
	void startMeha();
	// scene32_isEliseiCalled (40F720)
	bool isEliseiCalled() const;

	int _stopped = 0; // +12
};

// scene32_mehaCtrl_handleMessage (40F580)
bool Scene32MehaCtrl::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == MSG_SC32_STOP_MEHA)
		stopMeha();
	else if (cmd->_messageNum == MSG_SC32_START_MEHA)
		startMeha();

	return result;
}

// scene32_mehaCtrl_onFrame (40F5C0)
void Scene32MehaCtrl::update(int ms) {
	if (isEliseiCalled())
		stopMeha();
}

// scene32_stopMeha (40F5E0)
void Scene32MehaCtrl::stopMeha() {
	AniObject *karls = g_ngi->_currentScene->findAniObjectById(ANI_SC32_KARLS, -1);

	g_ngi->_behaviorManager->enableAni(karls, ST_SC32_KARLS, QU_SC32_TO_MEHA, 0);

	karls = g_ngi->_currentScene->findAniObjectById(ANI_SC32_KARLS, -1);

	// guard: the original writes the weight of the queue without a test
	BehaviorMove *move = Popovich::BehaviorController_getAniQueue(g_ngi->_behaviorManager.get(), karls, ST_SC32_KARLS, MV_SC32_KARLS);

	if (move)
		move->_percent = 0x7FFF;

	_stopped = 1;
}

// scene32_startMeha (40F660)
void Scene32MehaCtrl::startMeha() {
	AniObject *karls = g_ngi->_currentScene->findAniObjectById(ANI_SC32_KARLS, -1);

	g_ngi->_behaviorManager->enableAni(karls, ST_SC32_KARLS, QU_SC32_TO_MEHA, 1);

	karls = g_ngi->_currentScene->findAniObjectById(ANI_SC32_KARLS, -1);

	// guards: the original reads and writes the weights of the queues without a test
	BehaviorMove *tomeha = Popovich::BehaviorController_getAniQueue(g_ngi->_behaviorManager.get(), karls, ST_SC32_KARLS, QU_SC32_TO_MEHA);
	const int weight = 0x7FFF - (tomeha ? tomeha->_percent : 0);

	karls = g_ngi->_currentScene->findAniObjectById(ANI_SC32_KARLS, -1);

	BehaviorMove *move = Popovich::BehaviorController_getAniQueue(g_ngi->_behaviorManager.get(), karls, ST_SC32_KARLS, MV_SC32_KARLS);

	if (move)
		move->_percent = weight;

	_stopped = 0;
}

// scene32_isEliseiCalled (40F720)
bool Scene32MehaCtrl::isEliseiCalled() const {
	if (_stopped)
		return false;

	bool setStatic = false;
	bool show = false;
	MessageQueue *queue = g_eliAni->getMessageQueue();

	if (!queue || queue->getCount() == 0)
		return false;

	for (uint i = 0; i < queue->getCount(); i++) {
		Command *cmd = queue->getCommandByIndex(i);

		if (cmd->_cmd == kCmdSetStatic && static_cast<int16>(cmd->_parentId) == ANI_ELISEI && cmd->_messageNum == ST_ELI_7)
			setStatic = true;
		else if (cmd->_cmd == kCmdShow && static_cast<int16>(cmd->_parentId) == ANI_ELISEI && cmd->_x == 521 && cmd->_y == 428)
			show = true;
	}

	return setStatic && show;
}

// scene32_adjustZ (40F2F0)
void scene32_adjustZ() {
	if (g_eliAni->getPosY() >= 390)
		g_eliAni->_z = 0;
	else
		g_eliAni->_z = 100;
}

} // End of anonymous namespace

// sceneHandler31 (40EFA0)
int sceneHandler31(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_SHOW_VIDEO) {
		ModalVideoPlayer *player = new ModalVideoPlayer();

		player->_parentObj = nullptr;

		Command *end = new Command();

		end->_cmd = kCmdMessage;
		end->_messageNum = kMsgPreloadScene;
		end->_parentId = SC_31;
		end->_param = SC_33;
		end->_excFlags = 2;

		player->_endCommand = end;

		playVideo(player, "movie04.avi");

		g_ngi->_modalObject = player;
	}

	return 0;
}

// scene31_initScene (40F0B0)
void scene31_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_eliAni, true, -1);
	depthList->add(g_dobAni, true, -1);
	depthList->add(scene->findPictureObjectById(PIC_SC31_PERILA, 0), false, -1);

	sceneObjects().push_back(depthList);

	if (entrance._queueId != QU_SC31_SC32)
		return;

	MessageQueue *queue = scene->findMessageQueue(QU_SC31_SC32);

	if (!queue)
		return;

	int talk;

	if (Popovich::logicVar_get(kVar_Dobrynya) == 14)
		talk = QU_SC31_TALKS_01;
	else if (Popovich::logicVar_get(kVar_Dobrynya) == 16)
		talk = QU_SC31_TALKS_02;
	else
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_wait = 1;
	cmd->_messageNum = talk;

	queue->addCommandToEnd(cmd);
}

// sceneHandler32 (40F2A0)
int sceneHandler32(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == kMsgUpdate)
		scene32_adjustZ();

	return 0;
}

// scene32_initScene (40F320)
void scene32_initScene(Scene *scene, const Entrance &entrance) {
	sceneObjects().push_back(new Blink(PIC_SC32_LIGHT));
	sceneObjects().push_back(new Scene32MehaCtrl());
}

} // End of namespace Dobrynya

} // End of namespace NGI
