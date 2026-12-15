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
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	GD_SC61_SC63 = 6453,
	PIC_SC62_TABLE = 6471,
	QU_SC62_SHAR = 6544,
	MSG_SC62_INC_SHARSTATE = 6543
};

// the LOGICVAR names as windows-1251 bytes
const char kVarBalloon[] = "\xC2\xEE\xE7\xE4\xF3\xF8\xED\xFB\xE9_\xF8\xE0\xF0"; // Воздушный_шар
const char kVarExitSc62[] = "\xC2\xFB\xF5\xEE\xE4_\xE2_\xF1\xF6_62"; // Выход_в_сц_62

// the scene object with both heroes
DepthList *makeHeroesDepthList() {
	DepthList *depth = new DepthList();

	// guard: the original reads the type of the two anis without a test
	if (g_dobAni)
		depth->add(g_dobAni, true, -1);

	if (g_eliAni)
		depth->add(g_eliAni, true, -1);

	return depth;
}

// the balloon of the scene 62 (41A180): the second message of the logic variable launches it
class Balloon : public SceneObject {
public:
	int _queueId; // +8

	// scene62_balloonCtor (41A180)
	explicit Balloon(int queueId) : _queueId(queueId) {}
	// scene62_balloonHandleMessage (41A1B0)
	bool handleMessage(Command *cmd) override;

private:
	// scene62_balloonLaunch (41A210)
	void launch();
};

// scene62_balloonHandleMessage (41A1B0)
bool Balloon::handleMessage(Command *cmd) {
	if (cmd->_messageNum != MSG_SC62_INC_SHARSTATE)
		return SceneObject::handleMessage(cmd);

	Popovich::logicVar_set(kVarBalloon, Popovich::logicVar_get(kVarBalloon) + 1);

	if (Popovich::logicVar_get(kVarBalloon) == 2)
		launch();

	return true;
}

// scene62_balloonLaunch (41A210): Dobrynya walks to the balloon, then the queue of the balloon runs
void Balloon::launch() {
	// guard: the original uses the hero and the compound without a test
	if (!g_dobAni || !g_ngi->_currentScene)
		return;

	g_dobAni->setFlags(g_dobAni->_flags & 0xFEFF);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId);
	MessageQueue *queue = compound ? compound->startMove(g_dobAni, 274, 425, 1, 411) : nullptr;

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_messageNum = _queueId;
	cmd->_wait = 1;
	queue->addCommandToEnd(cmd);

	queue->setFlags(queue->getFlags() | 1);

	// the original looks for a queue of the scene with the list number of this queue as its id
	Popovich::Horse::runQueueCopy(queue->_listId, 0);

	g_dobAni->setFlags(g_dobAni->_flags | 0x100);
}

} // End of anonymous namespace

// scene61_initScene (419C90)
void scene61_initScene(Scene *scene) {
	sceneObjects().push_back(makeHeroesDepthList());

	Elisei *elisei = new Elisei(1, 0);

	elisei->loadScenePositions(scene->_sceneId);
	elisei->_hurryOffScreen = 1;
	elisei->_anyScreenSpot = 0;

	sceneObjects().push_back(elisei);
}

// scene62_initScene (419F10)
void scene62_initScene(Scene *scene) {
	DepthList *depth = makeHeroesDepthList();

	// guard: the original reads the type of the picture without a test
	PictureObject *table = scene->findPictureObjectById(PIC_SC62_TABLE, 0);

	if (table)
		depth->add(table, false, 494);

	sceneObjects().push_back(depth);
	sceneObjects().push_back(new Balloon(QU_SC62_SHAR));
}

// scene64_initScene (41E840)
void scene64_initScene(Scene *scene, const Entrance &entrance) {
	sceneObjects().push_back(makeHeroesDepthList());
}

// scene61_updateCursor (419C60)
int scene61_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (objectId == GD_SC61_SC63 && !Popovich::logicVar_get(kVarExitSc62))
		*cursor = 380;

	return 0;
}

} // End of namespace Dobrynya

} // End of namespace NGI
