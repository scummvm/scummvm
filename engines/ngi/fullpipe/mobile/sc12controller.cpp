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
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc12controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc12Controller::CSc12Controller (1774E0)
Sc12Controller::Sc12Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
}

// CSc12Controller::~CSc12Controller (177494): the fly pack goes with it
Sc12Controller::~Sc12Controller() {
}

// CSc12Controller::StartFly (177530)
void Sc12Controller::startFly() {
	_flyPack->addFly(_scene, 397, -50, 100, 6);
	GutlFly &fly = _flyPack->_flies[0];
	fly.countdown = scaledRandom(5) + 4;
	fly.exitX = 397;
	fly.exitY = -50;
}

// CSc12Controller::OnShow (17757C)
void Sc12Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_taskManager->activateTask("GET_BOOT_SC12");
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_flyPack->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_12"));
	_flyPending = g_ngi->getStateId(sO_Fly_12) != 0;
	if (_flyPending)
		_flyTimer = scaledRandom(49800) + 49800;
	g_ngi->setState(sO_Fly_12, random31() % 2);
	_elephant = _scene->findAniObjectById(ANI_SLONIK, 0);
	if (isState(sO_Elephantine, sO_IsSleeping)) {
		getGameLoaderInteractionController()->setActive("INT_052", SC_12, ANI_SLONIK, 0.0f, 0.0f);
		getGameLoaderInteractionController()->setActive("INT_053", SC_12, ANI_SLONIK, 0.0f, 0.0f);
	}
}

// CSc12Controller::OnMessage (17777C)
void Sc12Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC12_CHANGE_SLONIK") {
		g_ngi->setState(sO_Elephantine, g_ngi->getStateValue(sO_Elephantine, sO_IsSleeping));
		getGameLoaderInteractionController()->setActive("INT_052", SC_12, ANI_SLONIK, 0.0f, 0.0f);
		getGameLoaderInteractionController()->setActive("INT_053", SC_12, ANI_SLONIK, 0.0f, 0.0f);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc12Controller::OnHide (177880)
void Sc12Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	if (isState(sO_Elephantine, sO_WithJug))
		g_ngi->setState(sO_Elephantine, g_ngi->getStateValue(sO_Elephantine, sO_IsSleeping));
	_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc12Controller::GetCursorType (177934): the sleeping elephant girl takes an item
int Sc12Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (!g_ngi->_inputController->isObjectHit(_elephant))
		return FPController::getCursorType(x, y);
	bool takes = false;
	if (isState(sO_Elephantine, sO_IsSleeping))
		takes = g_ngi->_inputController->getObject() != nullptr;
	if (!takes)
		return FPController::getCursorType(x, y);
	return 102;
}

// CSc12Controller::OnMouseLKeyUp (1779D8)
bool Sc12Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	return FPController::onMouseLKeyUp(id, x, y);
}

// CSc12Controller::OnUpdate (1779E0)
void Sc12Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	if (_flyPending) {
		const int time = _flyTimer;
		_flyTimer = time - elapsed;
		if (_flyTimer <= 0) {
			startFly();
			_flyPending = false;
		}
	}
	_flyPack->onUpdate(elapsed);
}

} // End of namespace NGI
