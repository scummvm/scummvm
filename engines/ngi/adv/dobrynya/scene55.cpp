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
	ANI_SC55_ROGA = 6281,
	PIC_SC55_TABLE = 6303,
	PIC_SC55_SUNDUK = 6305,
	PIC_SC55_SC56 = 6412,
	QU_SC55_ELI_TO_HORNS = 6426,
	MSG_SC55_START_HORNS = 6428,
	MSG_SC55_ELI_TAKE_HORNS = 6429,
	QU_SC55_DOB_STANDUP = 6430,
	MSG_SC55_DOB_TAKE_HORNS = 6431,
	MSG_SC55_STOP_HORNS = 6432,
	QU_SC55_HIDE_HORNS = 6439,
	MSG_SC55_GET_HORNS = 6440,
	QU_SC55_SC55M = 7077,
	QU_SC55_HIDE_CLOCK = 7078,
	// consts end
	// local begin
	// local end
};

const char kVar_Holl_doma[] = "\xD5\xEE\xEB\xEB_\xE4\xEE\xEC\xE0"; // Холл_дома
const char kVar_Elisej[] = "\xC5\xEB\xE8\xF1\xE5\xE9"; // Елисей
const char kVar_Stol[] = "\xD1\xF2\xEE\xEB"; // Стол

// The horns controller (0x14, vtable 482E50): the queue that takes the horns down is replaced
class HornsController : public SceneObject {
public:
	// scene55_hornsCtor (418470)
	explicit HornsController(AniObject *dob) : _dob(dob) {}

	// scene55_hornsHandleMessage (418600)
	bool handleMessage(Command *cmd) override;
	// scene55_hornsUpdate (4184C0)
	void update(int elapsed) override;

private:
	// scene55_replaceQueueWithStandup (418540)
	static void replaceQueueWithStandup(MessageQueue *queue);

	int _active = 0; // +8
	AniObject *_dob; // +12
	MessageQueue *_adopted = nullptr; // +16
};

// scene55_hornsHandleMessage (418600)
bool HornsController::handleMessage(Command *cmd) {
	Scene *scene = g_ngi->_currentScene;

	switch (cmd->_messageNum) {
	case MSG_SC55_START_HORNS:
		_active = 1;
		return true;
	case MSG_SC55_ELI_TAKE_HORNS:
		Popovich::logicVar_set(kVar_Elisej, 12);
		Popovich::logicVar_set(kVar_Stol, 0);

		runQueueByIdWithAni(nullptr, QU_SC55_ELI_TO_HORNS, 1);

		_adopted = scene->findMessageQueue(QU_SC55_ELI_TO_HORNS);
		return true;
	case MSG_SC55_DOB_TAKE_HORNS:
		Popovich::logicVar_set(kVar_Elisej, 12);

		runQueueByIdWithAni(nullptr, QU_SC55_DOB_STANDUP, 1);
		return true;
	case MSG_SC55_STOP_HORNS:
		Popovich::logicVar_set(kVar_Elisej, 12);

		if (scene->findAniObjectById(ANI_SC55_ROGA, -1)->_flags & 4)
			runQueueByIdWithAni(nullptr, QU_SC55_HIDE_HORNS, 1);

		_active = 0;
		_adopted = nullptr;
		return true;
	case MSG_SC55_GET_HORNS:
		_adopted = nullptr;
		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// scene55_hornsUpdate (4184C0): the first running queue with a command for Dobrynya is replaced
void HornsController::update(int elapsed) {
	if (!_active)
		return;

	Common::Array<MessageQueue *> &queues = *g_ngi->_globalMessageQueueList;

	for (uint i = 0; i < queues.size(); i++) {
		MessageQueue *queue = queues[i];

		if (!queue || _adopted)
			continue;

		for (uint j = 0; j < queue->getCount(); j++) {
			Command *cmd = queue->getCommandByIndex(j);

			if (cmd && static_cast<int16>(cmd->_parentId) == static_cast<int16>(_dob->_id)) {
				replaceQueueWithStandup(queue);

				_adopted = queue;
				return;
			}
		}
	}
}

// scene55_replaceQueueWithStandup (418540): the commands of the standup queue replace its own
void HornsController::replaceQueueWithStandup(MessageQueue *queue) {
	while (queue->getCount() > 0)
		queue->removeCommand(0, true);

	MessageQueue *standup = g_ngi->_currentScene->findMessageQueue(QU_SC55_DOB_STANDUP);

	// guard: the original reads the queue without a test
	if (!standup)
		return;

	for (int i = static_cast<int>(standup->getCount()) - 1; i >= 0; i--)
		queue->addCommandToFront(new Command(standup->getCommandByIndex(i)));
}

} // End of anonymous namespace

// scene55_initScene (418270)
void scene55_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	depthList->add(scene->findPictureObjectById(PIC_SC55_SUNDUK, 0), false, -1);
	depthList->add(scene->findPictureObjectById(PIC_SC55_TABLE, 0), false, 415);
	depthList->add(scene->findPictureObjectById(PIC_SC55_SC56, 0), false, 415);
	sceneObjects().push_back(depthList);

	sceneObjects().push_back(new HornsController(g_dobAni));

	if (Popovich::logicVar_get(kVar_Holl_doma) == 1 && entrance._queueId == QU_SC55_SC55M) {
		MessageQueue *queue = scene->findMessageQueue(QU_SC55_SC55M);

		if (queue) {
			Command *cmd = new Command();

			cmd->_cmd = kCmdQueue;
			cmd->_wait = 1;
			cmd->_messageNum = QU_SC55_HIDE_CLOCK;
			queue->addCommandToEnd(cmd);
		}
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
