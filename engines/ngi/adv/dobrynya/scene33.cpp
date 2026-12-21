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
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	// consts begin
	ANI_DOBRYNYA = 377,
	PIC_CSR_DEFAULT = 379,
	ST_ELI_2 = 5013,
	QU_SC33_ENTERDBG = 5498,
	ANI_SC33_DOOR = 5506,
	ANI_SC33_PLITA = 5510,
	QU_SC34_SC33_ELI = 5520,
	QU_SC34_ENTERDBG = 5698,
	ANI_SC34_FIRE = 5717,
	MV_SC34_FIRE = 5718,
	ANI_SC34_TARGET = 5720,
	ST_SC34_TARGET_1 = 5722,
	ST_SC34_TARGET_2 = 5724,
	ST_SC34_TARGET_3 = 5726,
	MV_SC34_TARGET_4 = 5727,
	PIC_SC34_LIGHT = 5740,
	QU_SC34_RUNOUT = 5744,
	QU_SC34_SC33_DOB = 5745,
	MSG_SC34_LEVER_SWITCHOFF = 5746,
	GD_SC34_SC33 = 5748,
	QU_SC33_SC34_GOOD = 5749,
	QU_SC34_SC35 = 5756,
	QU_SC34_SC36 = 5759,
	QU_SC33_SC31 = 5816,
	TK_SC33_DOB_009 = 6748,
	QU_SC33_PLITA_DN = 6749,
	QU_SC33_PLITA_UP = 6750,
	QU_SC33_ABOUT_RAT = 6785,
	QU_SC34_TRY_RUN = 6786,
	QU_SC33_DOOR_OPEN = 6787
	// consts end
};

const char kVar_Dobrynya[] = "\xC4\xEE\xE1\xF0\xFB\xED\xFF"; // Добрыня
const char kVar_Myshi[] = "\xCC\xFB\xF8\xE8"; // Мыши
const char kVar_Plita[] = "\xCF\xEB\xE8\xF2\xE0"; // Плита
const char kVar_Dver_v_peshcheru_Dobrynycha[] = "\xC4\xE2\xE5\xF0\xFC_\xE2_\xEF\xE5\xF9\xE5\xF0\xF3_\xC4\xEE\xE1\xF0\xFB\xED\xFB\xF7\xE0"; // Дверь_в_пещеру_Добрыныча
const char kState_Nado_bit_nogoj[] = "\xCD\xE0\xE4\xEE_\xE1\xE8\xF2\xFC_\xED\xEE\xE3\xEE\xE9"; // Надо_бить_ногой
const char kVar_Mishen[] = "\xCC\xE8\xF8\xE5\xED\xFC"; // Мишень
const char kVar_Vyhod_v_sc36[] = "\xC2\xFB\xF5\xEE\xE4_\xE2_\xF1\xF6""36"; // Выход_в_сц36

int g_dobEntered = 0; // 494C68: Dobrynya came into scene 34

// the cells under the picture of the animation get the value (the loops of 40F800 and 410050)
void fillCellsUnderAni(Scene *scene, AniObject *ani, int value) {
	MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);
	Popovich::MctlGrid *grid = static_cast<Popovich::MctlGrid *>(Popovich::MctlCompound_getMotionController(compound, 0));

	const Common::Point pos = ani->getPos();
	const Vector2 size = ani->getFullSize();
	const int width = static_cast<int>(size.x);
	const int height = static_cast<int>(size.y);
	const int right = pos.x + width / 2;
	const int bottom = pos.y + height / 2;

	for (int x = pos.x - width / 2; x < right; x += 33) {
		for (int y = pos.y - height / 2; y < bottom; y += 10) {
			if (Popovich::AniObject_hitTestAlpha(ani, x, y)) {
				const Common::Point cell = grid->pointToCell(x, y);

				grid->setCell(cell.x, cell.y, value);
			}
		}
	}
}

// the queue goes to the end of the queue of the animation, else it is sent as a command
void postQueue(AniObject *ani, Command *cmd) {
	MessageQueue *queue = ani->getMessageQueue();

	if (queue)
		queue->addCommandToEnd(cmd);
	else
		cmd->sendMessage();
}

// the slab of the door of the den (vtable 482A24): the hero on it lets it down, off it up again
class Scene33SlabCtrl : public SceneObject {
public:
	int _state = 0; // +40: bit 0 the slab is down, bit 1 it is up

	// scene33_slabCtrl_ctor (40FC90)
	Scene33SlabCtrl(int queueDown, int queueUp, const Common::Rect &rect, AniObject *hero, AniObject *slab)
		: _queueDown(queueDown), _queueUp(queueUp), _rect(rect), _hero(hero), _slab(slab) {}

	// scene33_slabCtrl_onFrame (40FD00)
	void update(int ms) override;

private:
	// scene33_slabCtrl_queue (40FD90)
	void queue(int queueId);
	// scene33_slabCtrl_isHeroOnSlab (40FE40)
	bool isHeroOnSlab() const;

	int _queueDown; // +8
	int _queueUp; // +12
	Common::Rect _rect; // +16
	AniObject *_hero; // +32
	AniObject *_slab; // +36
};

// scene33_slabCtrl_onFrame (40FD00)
void Scene33SlabCtrl::update(int ms) {
	if (Popovich::logicVar_get(kVar_Plita) != 1)
		return;

	if (!(_state & 1)) {
		if (isHeroOnSlab()) {
			if (Popovich::logicVar_get(kVar_Dobrynya) == 16)
				Popovich::logicVar_set(kVar_Dobrynya, 17);

			queue(_queueDown);
			_state = 1;
		}
	}

	if (!(_state & 2)) {
		if (!isHeroOnSlab()) {
			queue(_queueUp);
			_state = 2;
		}
	}
}

// scene33_slabCtrl_queue (40FD90)
void Scene33SlabCtrl::queue(int queueId) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_wait = 1;
	cmd->_messageNum = queueId;

	// guard: the original asks the animation without a test
	if (_slab)
		postQueue(_slab, cmd);
	else
		cmd->sendMessage();
}

// scene33_slabCtrl_isHeroOnSlab (40FE40)
bool Scene33SlabCtrl::isHeroOnSlab() const {
	return _rect.contains(_hero->getPos());
}

// the door of the den opens by itself when the hero is a long time on the scene (vtable 482A50)
class Scene33DoorTimer : public SceneObject {
public:
	// scene33_doorTimer_ctor (40FE60)
	Scene33DoorTimer() {}

	// scene33_doorTimer_onFrame (40FEB0)
	void update(int ms) override;

private:
	int _time = 0; // +8
	int _state = 0; // +12
};

// scene33_doorTimer_onFrame (40FEB0)
void Scene33DoorTimer::update(int ms) {
	_time += ms;

	if (_time <= 15000)
		return;

	Command *cmd = new Command();
	AniObject *ani;

	if (_state) {
		if (_state != 1) {
			delete cmd;
			return;
		}

		_time = 0;
		_state = 2;

		cmd->_cmd = kCmdQueue;
		cmd->_wait = 1;
		cmd->_messageNum = QU_SC33_DOOR_OPEN;

		ani = g_ngi->_currentScene->findAniObjectById(ANI_SC33_DOOR, -1);
	} else {
		_time = 0;
		_state = 1;

		cmd->_cmd = kCmdUnused11;
		cmd->_parentId = ANI_DOBRYNYA;
		cmd->_messageNum = TK_SC33_DOB_009;
		cmd->_wait = 1;

		ani = g_dobAni;
	}

	// guard: the original asks the animation without a test
	if (ani)
		postQueue(ani, cmd);
	else
		cmd->sendMessage();
}

// the run out timer of Elisei in scene 34 (vtable 482A7C): Elisei runs to the lever when it is over
class Scene34RunTimer : public SceneObject {
public:
	// scene34_runTimer_ctor (410780)
	explicit Scene34RunTimer(int limit) : _limit(limit) {}

	// scene34_runTimer_handleMessage (4107C0)
	bool handleMessage(Command *cmd) override;
	// scene34_runTimer_onFrame (410820)
	void update(int ms) override;

private:
	int _time = 0; // +8
	int _limit; // +12
	int _active = 1; // +16
};

// scene34_eliseiRun (410860): Elisei walks to (114, 488) and then runs the queue
void scene34_eliseiRun(int queueId) {
	MctlCompound *compound = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId);

	// guard: the original calls the compound without a test
	if (!compound)
		return;

	MessageQueue *queue = compound->startMove(g_eliAni, 114, 488, 1, ST_ELI_2);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_messageNum = queueId;
	cmd->_wait = 1;

	queue->addCommandToEnd(cmd);
	queue->setFlags(queue->getFlags() | 1);

	runQueueByIdWithAni(nullptr, queue->_listId, 0);

	g_eliAni->setFlags(g_eliAni->_flags | 0x100);
}

// scene34_runOut (410950), scene34_tryRun (410960)
void scene34_runOut() {
	scene34_eliseiRun(QU_SC34_RUNOUT);
}

void scene34_tryRun() {
	scene34_eliseiRun(QU_SC34_TRY_RUN);
}

// scene34_runTimer_handleMessage (4107C0)
bool Scene34RunTimer::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == MSG_SC34_LEVER_SWITCHOFF) {
		g_eliAni->stopQueue();
		g_eliAni->setFlags(g_eliAni->_flags & 0xFEFF);

		scene34_tryRun();

		_active = 0;
	}

	return result;
}

// scene34_runTimer_onFrame (410820)
void Scene34RunTimer::update(int ms) {
	if (!_active)
		return;

	_time += ms;

	if (_limit < _time && !(g_eliAni->_flags & 0x100))
		scene34_runOut();
}

} // End of anonymous namespace

// scene33_initScene (40F800)
void scene33_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_eliAni, true, -1);
	depthList->add(g_dobAni, true, -1);

	sceneObjects().push_back(depthList);

	const Common::Rect rect(390, 365, 470, 395);
	Scene33SlabCtrl *slab = new Scene33SlabCtrl(QU_SC33_PLITA_DN, QU_SC33_PLITA_UP, rect, g_dobAni, scene->findAniObjectById(ANI_SC33_PLITA, -1));

	if (entrance._queueId == QU_SC33_ENTERDBG || entrance._queueId == QU_SC33_SC31)
		slab->_state = 2;
	else
		slab->_state = 1;

	sceneObjects().push_back(slab);

	if (Popovich::logicVar_get(kVar_Myshi) == 1) {
		MessageQueue *queue = scene->findMessageQueue(entrance._queueId);

		if (queue) {
			Command *cmd = new Command();

			cmd->_cmd = kCmdQueue;
			cmd->_messageNum = QU_SC33_ABOUT_RAT;
			cmd->_wait = 1;

			queue->addCommandToEnd(cmd);
		}
	}

	if (Popovich::logicVar_get(kVar_Plita) == 2) {
		AniObject *plita = scene->findAniObjectById(ANI_SC33_PLITA, -1);

		// guard: the original uses the animation without a test
		if (plita)
			fillCellsUnderAni(scene, plita, 1);
	}

	if (entrance._queueId == QU_SC33_SC34_GOOD) {
		sceneObjects().push_back(new Scene33DoorTimer());

		logicVar_setState(kVar_Dver_v_peshcheru_Dobrynycha, kState_Nado_bit_nogoj);
	}
}

// scene34_updateCursor_410030 (410030)
int scene34_updateCursor_410030(int *cursor, int objectId, CObject *arg3) {
	if (g_dobEntered && objectId == GD_SC34_SC33)
		*cursor = PIC_CSR_DEFAULT;

	return 0;
}

// scene34_initScene (410050)
void scene34_initScene(Scene *scene, const Entrance &entrance) {
	const int queueId = entrance._queueId;

	if (queueId == QU_SC34_SC33_DOB || queueId == QU_SC34_ENTERDBG || queueId == QU_SC34_SC35) {
		Elisei *elisei = new Elisei(1, 0);

		elisei->loadScenePositions(scene->_sceneId);
		elisei->_hurryOffScreen = 1;
		elisei->_anyScreenSpot = 0;

		sceneObjects().push_back(elisei);
	}

	switch (queueId) {
	case QU_SC34_SC33_ELI:
		sceneObjects().push_back(new Scene34RunTimer(11300));
		break;

	case QU_SC34_SC35: {
		AniObject *target = scene->findAniObjectById(ANI_SC34_TARGET, -1);
		const int mishen = Popovich::logicVar_get(kVar_Mishen);

		// guard: the original uses the animation without a test
		if (!target) {
			break;
		} else if (mishen == 1) {
			target->setStatic(ST_SC34_TARGET_1);
		} else if (mishen == 2) {
			target->setStatic(ST_SC34_TARGET_2);
		} else if (mishen == 3) {
			target->setStatic(ST_SC34_TARGET_3);
		} else if (mishen == 4) {
			target->show1(546, 445, MV_SC34_TARGET_4, g_ngi->_globalMessageQueueList->compact());

			target->_objectFlags &= ~0x100;
			target->_z = 12;

			MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);
			Popovich::MctlGrid *grid = static_cast<Popovich::MctlGrid *>(Popovich::MctlCompound_getMotionController(compound, 0));

			// the cells of the five rows that the target stood on
			for (int x = 41; x <= 49; x++)
				grid->setCell(14, x, 0);

			for (int x = 40; x <= 49; x++)
				grid->setCell(15, x, 0);

			for (int x = 40; x <= 49; x++)
				grid->setCell(16, x, 0);

			for (int x = 40; x <= 46; x++)
				grid->setCell(17, x, 0);

			for (int x = 40; x <= 44; x++)
				grid->setCell(18, x, 0);

			Popovich::logicVar_set(kVar_Vyhod_v_sc36, 2);
		}

		break;
	}

	case QU_SC34_SC36: {
		AniObject *target = scene->findAniObjectById(ANI_SC34_TARGET, -1);

		// guard: the original uses the animation without a test
		if (target)
			fillCellsUnderAni(scene, target, 0);

		break;
	}

	default:
		break;
	}

	sceneObjects().push_back(new Blink(PIC_SC34_LIGHT));

	// guards: the original uses the animation and the picture without a test
	AniObject *fire = scene->findAniObjectById(ANI_SC34_FIRE, -1);

	if (fire)
		fire->show1(390, 273, MV_SC34_FIRE, 0);

	PictureObject *light = scene->findPictureObjectById(PIC_SC34_LIGHT, 0);

	if (light)
		light->_flags |= 4;

	if (entrance._heroId == ANI_DOBRYNYA)
		g_dobEntered = 1;
}

} // End of namespace Dobrynya

} // End of namespace NGI
