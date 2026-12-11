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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/sc20controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/statemanager.h"

namespace NGI {

namespace {

// n * lrand48() / 0x7FFFFFFF as the original, for a value that was drawn earlier
int scaleRandom(int n, uint32 value) {
	const int32 product = (int32)((uint32)n * value);
	return product / 0x7FFFFFFF;
}

} // End of anonymous namespace

// CSc20Controller::CSc20Controller (18035C)
Sc20Controller::Sc20Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
}

// CSc20Controller::~CSc20Controller (180310): the fly pack goes with it
Sc20Controller::~Sc20Controller() {
}

// CSc20Controller::TryFly (1803B0): another fly comes, or one of them is sent away
void Sc20Controller::tryFly() {
	const int count = _flyPack->_flies.size();
	if (count <= 2) {
		_flyPack->addFly(_scene, 253, 650, 200, 0);
		GutlFly &fly = _flyPack->_flies.back();
		fly.targetX = 250;
		fly.targetY = 200;
	} else {
		const uint index = (uint32)(count * random31()) == 0x80000000u ? 1 : 0;
		GutlFly &fly = _flyPack->_flies[index];
		fly.countdown = 0;
		fly.flags |= 4;
		fly.targetX = 250;
		fly.targetY = 200;
		fly.exitX = 253;
		fly.exitY = 650;
		fly.ani->_z = 200;
	}
	_flyTimer = scaledRandom(16600) + 33200;
}

// CSc20Controller::UpdateLockable (180478): the links that the grandma's place locks
void Sc20Controller::updateLockable() {
	MotionController *controller = _scene->_motionController.get();
	if (isState(sO_Grandma, sO_OnStool) || isState(sO_Grandma, sO_OnFloor)) {
		controller->lockLink(sO_CloseThing, true);
		controller->lockLink(sO_CloseThing2, false);
		controller->lockLink(sO_CloseThing3, true);
	} else if (isState(sO_Grandma, sO_AtPipe)) {
		controller->lockLink(sO_CloseThing, true);
		controller->lockLink(sO_CloseThing2, true);
		controller->lockLink(sO_CloseThing3, false);
	} else if (isState(sO_Grandma, sO_AtPipeWithStool)) {
		controller->lockLink(sO_CloseThing, true);
		controller->lockLink(sO_CloseThing2, true);
		controller->lockLink(sO_CloseThing3, false);
	} else {
		controller->lockLink(sO_CloseThing, false);
		controller->lockLink(sO_CloseThing2, false);
		controller->lockLink(sO_CloseThing3, true);
	}
}

// CSc20Controller::OnShow (1807C0)
void Sc20Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_grandma = _scene->findAniObjectById(ANI_GRANDMA_20, 0);
	_stool = _scene->findAniObjectById(ANI_STOOL_20, 0);
	_grandma->_flags |= 4;
	if (isState(sO_Grandma, sO_OnFloor))
		g_ngi->setState(sO_Grandma, sO_AtPipe);
	if (isState(sO_Grandma, sO_OnStool)) {
		_grandma->moveToStaticChain(ST_GMA20_STOOL);
	} else if (isState(sO_Grandma, sO_OnFloor)) {
		_grandma->moveToStaticChain(ST_GMA20_FLOOR);
	} else if (isState(sO_Grandma, sO_AtPipe) || isState(sO_Grandma, sO_AtPipeWithStool)) {
		_grandma->moveToStaticChain(ST_GMA20_STOOL);
		_grandma->moveToStaticChain(ST_GMA20_STAND);
	} else {
		_grandma->_flags &= ~4;
	}
	if (isState(sO_Grandma, sO_AtPipeWithStool))
		_stool->_flags |= 4;
	updateLockable();
	_flyPack->init(g_ngi->_stateManager->getRootData("SC_20"), _scene);
	for (int i = 0; i < 3; i++) {
		const uint32 randomX = random31();
		const int y = scaledRandom(50) + 175;
		_flyPack->addFly(_scene, scaleRandom(100, randomX) + 70, y, 100, 0);
		_flyPack->_flies.back().idleTicks = scaledRandom(664);
	}
	_flyTimer = scaledRandom(16600) + 33200;
}

// CSc20Controller::OnHide (180C54)
void Sc20Controller::onHide() {
	if (controllerRunsSceneLogic())
		_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc20Controller::OnUpdate (180C6A)
void Sc20Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	const int time = _flyTimer;
	_flyTimer = time - elapsed;
	if (_flyTimer <= 0)
		tryFly();
	_flyPack->onUpdate(elapsed);
}

// CSc20Controller::OnMessage (180C94)
void Sc20Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC20_UPDATELOCKABLE")
		updateLockable();
	else
		FPController::onMessage(message, param, queue);
}

} // End of namespace NGI
