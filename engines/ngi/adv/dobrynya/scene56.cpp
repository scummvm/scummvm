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
	SC_56 = 356,
	SC_61 = 361,
	MSG_SHOW_VIDEO = 508,
	MSG_SC56_STONE_01 = 871,
	MSG_SC56_STONE_02 = 872,
	MSG_SC56_STONE_03 = 873,
	MSG_SC56_STONE_04 = 874,
	MSG_SC56_STONE_05 = 875,
	MSG_SC56_STONE_06 = 876,
	ANI_SC56_FIRE = 6327,
	MV_SC56_FIRE = 6328,
	ANI_SC56_STONE_01 = 6335,
	MV_SC56_STONE_01_OFF = 6339,
	ANI_SC56_STONE_02 = 6340,
	MV_SC56_STONE_02_OFF = 6344,
	ANI_SC56_STONE_03 = 6345,
	MV_SC56_STONE_03_OFF = 6349,
	ANI_SC56_STONE_04 = 6350,
	MV_SC56_STONE_04_OFF = 6354,
	ANI_SC56_STONE_05 = 6355,
	MV_SC56_STONE_05_OFF = 6359,
	ANI_SC56_STONE_06 = 6360,
	MV_SC56_STONE_06_OFF = 6364,
	ANI_SC56_DARKNESS = 6369,
	PIC_SC56_CANDLE01_LIGHT = 6374,
	PIC_SC56_CANDLE02_LIGHT = 6375,
	PIC_SC56_CANDLE03_LIGHT = 6376,
	PIC_SC56_LIGHT = 6377,
	PIC_SC56_FORCANDLE = 6378,
	MSG_SC56_SHOW_FIRE_1 = 6414,
	MSG_SC56_SHOW_FIRE_2 = 6415,
	MSG_SC56_SHOW_FIRE_3 = 6416,
	QU_SC56_ZLO = 6419,
	QU_SC56_TALK = 7068,
	SND_56_025 = 8240,
	// consts end
	// local begin
	// local end
};

const char kVar_Podval_Kolyvana[] = "\xCF\xEE\xE4\xE2\xE0\xEB_\xCA\xEE\xEB\xFB\xE2\xE0\xED\xE0"; // Подвал_Колывана
const char kVar_Knopka[] = "\xCA\xED\xEE\xEF\xEA\xE0"; // Кнопка

// The candles (0x24, vtable 482EA8): the fire that burns on the three candles of the button
class Candles : public SceneObject {
public:
	// scene56_candlesCtor (419680)
	explicit Candles(AniObject *fire) : _fire(fire) {}

	// scene56_candlesInit (4196B0)
	bool init(Scene *scene) override;
	// scene56_candlesHandleMessage (419840)
	bool handleMessage(Command *cmd) override;

private:
	// scene56_showFire (4198D0)
	void showFire(int x, int y, int pictureId);
	// the message that Command_handle (401930) sends
	static void dispatch(int messageNum);

	AniObject *_fire; // +8
	int _positions[3][2] = {}; // +12
};

bool Candles::init(Scene *scene) {
	_positions[0][0] = 544;
	_positions[0][1] = 356;
	_positions[1][0] = 563;
	_positions[1][1] = 334;
	_positions[2][0] = 580;
	_positions[2][1] = 358;

	if (!Popovich::logicVar_get(kVar_Knopka))
		return true;

	dispatch(MSG_SC56_SHOW_FIRE_1);
	dispatch(MSG_SC56_SHOW_FIRE_2);
	dispatch(MSG_SC56_SHOW_FIRE_3);

	return true;
}

void Candles::dispatch(int messageNum) {
	Command *cmd = new Command(0, kCmdMessage, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 2;
	cmd->handle();
}

bool Candles::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_SC56_SHOW_FIRE_1:
		showFire(_positions[0][0], _positions[0][1], PIC_SC56_CANDLE01_LIGHT);
		return true;
	case MSG_SC56_SHOW_FIRE_2:
		showFire(_positions[1][0], _positions[1][1], PIC_SC56_CANDLE02_LIGHT);
		return true;
	case MSG_SC56_SHOW_FIRE_3:
		showFire(_positions[2][0], _positions[2][1], PIC_SC56_CANDLE03_LIGHT);

		g_ngi->_currentScene->findPictureObjectById(PIC_SC56_LIGHT, 0)->_flags |= 4;
		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

void Candles::showFire(int x, int y, int pictureId) {
	Scene *scene = g_ngi->_currentScene;
	AniObject *fire = new AniObject(_fire);

	scene->addStaticAni(fire, true);
	fire->_z = 100;
	fire->show1(x, y, MV_SC56_FIRE, 0);
	fire->startAnimEx(MV_SC56_FIRE, 0, -1, -1);

	scene->findPictureObjectById(pictureId, 0)->_flags |= 4;
	scene->findPictureObjectById(pictureId, 0)->_z = 100;

	Blink *blink = new Blink(pictureId);

	blink->init(scene);
	sceneObjects().push_back(blink);
}

// A stone of the wall (0x1C, vtable 482ED4): it goes up again a second after its message
class Stone : public SceneObject {
public:
	// scene56_stoneCtor (419B70)
	Stone(AniObject *ani, int offMovementId, int messageNum) : _ani(ani), _offMovementId(offMovementId), _messageNum(messageNum) {}

	// scene56_stoneHandleMessage (419BC0)
	bool handleMessage(Command *cmd) override;
	// scene56_stoneUpdate (419BF0)
	void update(int elapsed) override;

private:
	AniObject *_ani; // +8
	int _offMovementId; // +12
	int _messageNum; // +16
	int _timer = 0; // +20
	int _triggered = 0; // +24
};

bool Stone::handleMessage(Command *cmd) {
	if (cmd->_messageNum != _messageNum)
		return SceneObject::handleMessage(cmd);

	_triggered = 1;

	return true;
}

void Stone::update(int elapsed) {
	if (!_triggered)
		return;

	if (_timer >= 1000) {
		_triggered = 0;
		_timer = 0;

		_ani->startMovement(_offMovementId, 0, -1);
	} else {
		_timer += elapsed;
	}
}

} // End of anonymous namespace

// sceneHandler56 (419040)
int sceneHandler56(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_SHOW_VIDEO) {
		SceneVideo *movie09 = new SceneVideo();

		movie09->_parentObj = nullptr;
		movie09->_endCommand = createVideoEndCommand(SC_56, SC_61);

		playVideo(movie09, "movie09.avi");
		g_ngi->_modalObject = movie09;
	}

	return 0;
}

// scene56_initScene (419150)
void scene56_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	depthList->add(scene->findPictureObjectById(PIC_SC56_FORCANDLE, 0), false, -1);
	sceneObjects().push_back(depthList);

	sceneObjects().push_back(new Candles(scene->findAniObjectById(ANI_SC56_FIRE, -1)));
	sceneObjects().push_back(new Blink(PIC_SC56_LIGHT));

	sceneObjects().push_back(new Stone(scene->findAniObjectById(ANI_SC56_STONE_01, -1), MV_SC56_STONE_01_OFF, MSG_SC56_STONE_01));
	sceneObjects().push_back(new Stone(scene->findAniObjectById(ANI_SC56_STONE_02, -1), MV_SC56_STONE_02_OFF, MSG_SC56_STONE_02));
	sceneObjects().push_back(new Stone(scene->findAniObjectById(ANI_SC56_STONE_03, -1), MV_SC56_STONE_03_OFF, MSG_SC56_STONE_03));
	sceneObjects().push_back(new Stone(scene->findAniObjectById(ANI_SC56_STONE_04, -1), MV_SC56_STONE_04_OFF, MSG_SC56_STONE_04));
	sceneObjects().push_back(new Stone(scene->findAniObjectById(ANI_SC56_STONE_05, -1), MV_SC56_STONE_05_OFF, MSG_SC56_STONE_05));
	sceneObjects().push_back(new Stone(scene->findAniObjectById(ANI_SC56_STONE_06, -1), MV_SC56_STONE_06_OFF, MSG_SC56_STONE_06));

	if (!Popovich::logicVar_get(kVar_Podval_Kolyvana)) {
		Popovich::logicVar_set(kVar_Podval_Kolyvana, 1);

		MessageQueue *zlo = scene->findMessageQueue(QU_SC56_ZLO);

		if (zlo) {
			zlo->setFlags(1);

			MessageQueue *queue = scene->findMessageQueue(entrance._queueId);

			if (queue) {
				Command *cmd = new Command();

				cmd->_cmd = kCmdQueue;
				cmd->_messageNum = QU_SC56_ZLO;
				cmd->_wait = 1;
				queue->addCommand(2, cmd);
			}
		}
	}

	if (scene->findAniObjectById(ANI_SC56_DARKNESS, -1)->_flags & 4) {
		MessageQueue *queue = scene->findMessageQueue(entrance._queueId);

		if (queue) {
			Command *cmd = new Command();

			cmd->_cmd = kCmdQueue;
			cmd->_messageNum = QU_SC56_TALK;
			cmd->_wait = 1;
			queue->addCommandToEnd(cmd);
		}
	} else {
		Popovich::sound_playById(SND_56_025, 1, 0, -1);
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
