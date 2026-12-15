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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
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
	SC_11 = 311,
	SC_21 = 321,
	ANI_SC11_GUARD = 427,
	MV_SC11_GD_SLEEP = 428,
	ST_SC11_GD_SLEEP = 430,
	MV_SC11_GD_WAKES = 431,
	MV_SC11_GD_GOSLEEP = 433,
	PIC_SC11_LIGHT = 421,
	PIC_SC11_KOSYAK = 463,
	PIC_SC13_LIGHT = 5158,
	ANI_SC13_WRITER = 5142,
	ST_SC13_WRITER_SIT = 5144,
	MV_SC13_WRITER_DEF = 5145,
	ANI_SC13_TEAPOT = 5121,
	ST_SC13_TEAPOT_1 = 5123,
	SND_13_017 = 7148,
	MSG_SHOW_VIDEO = 508
};

// the logic variable Писец (writer)
const char kVarPise[] = "\xCF\xE8\xF1\xE5\xF6";

// the position where the guard falls asleep again (494AE0, 494AE4: set by the initialiser 40B060)
const int kGuardSleepX = 629;
const int kGuardSleepY = 421;

// the hero walks away from the left edge: the scene follows when he is within 200 px of an edge
void scrollToHero() {
	const Common::Rect &rc = g_ngi->_sceneRect;

	if (!g_heroAni)
		return;

	if (g_heroAni->getPos().x < rc.left + 200)
		g_ngi->_currentScene->_x = -300 - rc.left + g_heroAni->getPos().x;

	if (g_heroAni->getPos().x > rc.right - 200)
		g_ngi->_currentScene->_x = 300 - rc.right + g_heroAni->getPos().x;
}

// CSc11GuardController (vtable 4827F4): the guard of the gate sleeps while Elisei is on the left
class Sc11GuardController : public SceneObject {
public:
	AniObject *_guard = nullptr; // +8

	// scene11_guardInit (40B080)
	bool init(Scene *scene) override;
	// scene11_guardUpdate (40B0E0)
	void update(int ms) override;

	// scene11_guardIsSleeping (40B1E0)
	bool isSleeping() const;
};

bool Sc11GuardController::init(Scene *scene) {
	_guard = scene->findAniObjectByCopy(ANI_SC11_GUARD, -1);

	if (!_guard) {
		warning("CSc11GuardController::Init : guard not found!!!");

		return false;
	}

	_guard->startAnimEx(MV_SC11_GD_SLEEP, 0, -1, -1);

	return true;
}

void Sc11GuardController::update(int ms) {
	if (g_eliAni->getPos().x <= 400) {
		if (!_guard->currMovement() && !(_guard->_flags & 0x100)) {
			if (isSleeping()) {
				_guard->show1(kGuardSleepX, kGuardSleepY, MV_SC11_GD_SLEEP, 0);
				_guard->startAnimEx(MV_SC11_GD_SLEEP, 0, -1, -1);
			} else {
				_guard->stopMovementClearAnimEx();
				_guard->startMovement(MV_SC11_GD_GOSLEEP, 0, -1);
			}
		}
	} else if (isSleeping() && _guard->_id != g_ngi->_msgObjectId2) {
		_guard->stopMovementClearAnimEx();
		_guard->startMovement(MV_SC11_GD_WAKES, 0, -1);
	}
}

bool Sc11GuardController::isSleeping() const {
	if (_guard->currMovement())
		return _guard->currMovement()->_id == MV_SC11_GD_SLEEP;

	return _guard->_staticsId == ST_SC11_GD_SLEEP;
}

}

// scene11_initScene (40ADB0)
void scene11_initScene(Scene *scene) {
	sceneObjects().push_back(new Sc11GuardController());
	sceneObjects().push_back(new Blink(PIC_SC11_LIGHT));

	DepthList *depthList = new DepthList();

	depthList->add(scene->findPictureObjectById(PIC_SC11_KOSYAK, 0), false, -1);
	depthList->add(g_eliAni, true, -1);

	sceneObjects().push_back(depthList);
}

// sceneHandler11 (40ACA0)
int sceneHandler11(Command *cmd) {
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
		end->_parentId = SC_11;
		end->_param = SC_21;
		end->_excFlags = 2;

		player->_endCommand = end;

		playVideo(player, "movie01.avi");

		g_ngi->_modalObject = player;
	}

	return 0;
}

// scene12_initScene (40B2F0)
void scene12_initScene(Scene *scene, const Entrance &entrance) {
	g_scrollSpeed = 8;
}

// sceneHandler12 (40B240)
int sceneHandler12(Command *cmd) {
	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgUpdate)
		return 0;

	scrollToHero();

	return 1;
}

// scene13_initScene (40B370)
void scene13_initScene(Scene *scene) {
	sceneObjects().push_back(new Blink(PIC_SC13_LIGHT));

	if (static_cast<uint>(Popovich::logicVar_get(kVarPise)) >= 3)
		g_ngi->_behaviorManager->enableAni(scene->findAniObjectByCopy(ANI_SC13_WRITER, -1), ST_SC13_WRITER_SIT, MV_SC13_WRITER_DEF, 0);

	AniObject *teapot = scene->findAniObjectByCopy(ANI_SC13_TEAPOT, -1);

	if (teapot && teapot->_staticsId == ST_SC13_TEAPOT_1)
		Popovich::sound_playById(SND_13_017, 1, 0, -1);
}

// sceneHandler13 (40B330)
int sceneHandler13(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate) {
		for (uint i = 0; i < sceneObjects().size(); i++)
			sceneObjects()[i]->handleMessage(cmd);
	}

	return 0;
}

} // End of namespace Dobrynya

} // End of namespace NGI
