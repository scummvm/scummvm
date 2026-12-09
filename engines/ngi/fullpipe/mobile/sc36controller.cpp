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
#include "ngi/input.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/sc36controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc36Controller::CSc36Controller (194808)
Sc36Controller::Sc36Controller(int sceneId) : FPController(sceneId) {
}

// CSc36Controller::~CSc36Controller (1947D0)
Sc36Controller::~Sc36Controller() {
}

// CSc36Controller::OnShow (194834)
void Sc36Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_taskManager->activateTask("USE_ROTOHRUST_SC36");
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_rotohrust = _scene->findAniObjectById(ANI_ROTOHRUST, 0);
	_scissors = _scene->findAniObjectById(ANI_SCISSORS_36, 0);
}

// CSc36Controller::GetCursorType (1948CC): the open rotohrust shows the hand
int Sc36Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->_inputController->isObjectHit(ANI_ROTOHRUST) && _rotohrust->currStatics()->_staticsId == ST_RHT_OPEN)
		return 3;
	g_ngi->_inputController->isObjectHit(PIC_SC36_MASK); // result unused, as in the original
	return FPController::getCursorType(x, y);
}

// CSc36Controller::OnUpdate (194918)
void Sc36Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
}

// CSc36Controller::OnMessage (194920)
void Sc36Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	FPController::onMessage(message, param, queue);
}

} // End of namespace NGI
