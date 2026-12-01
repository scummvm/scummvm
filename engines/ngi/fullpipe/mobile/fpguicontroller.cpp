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
#include "ngi/scene.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

// CFPGuiController::CFPGuiController (151578): ISceneController, +12 is 0
FPGuiController::FPGuiController(int sceneId) : ISceneController(sceneId) {
}

// CFPGuiController::OnUpdate (151564): CBehaviorController::UpdateMusic of the scene below
void FPGuiController::onUpdate(uint32 elapsed) {
	if (_sceneBelow && _sceneBelow->_behaviorController)
		warnOnce("CBehaviorController::UpdateMusic: not ported as a method (BehaviorController::update does the sounds and the music together), the music of the scene below is not updated while the dialog is shown");
}

// CFPGuiController::OnShow (1515A0)
void FPGuiController::onShow() {
	if (g_ngi->_sceneStack.size() < 2)
		_sceneBelow = nullptr;
	else
		_sceneBelow = g_ngi->getSceneInStack(0);
}

// CFPGuiController::OnGuiEvent (1515C8)
void FPGuiController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event == "unpress" && id == "BTN_CLOSE")
		g_ngi->popScene();
}

// CFPGuiController::OnKeyUp (1515FC)
void FPGuiController::onKeyUp(uint32 key) {
	if (key != 4) // AKEYCODE_BACK
		return;
	if (g_ngi->_sceneStack.size() < 2) {
		Scene *current = g_ngi->getCurrentScene();
		if (current && current->_sceneId == SC_MAINMENU)
			current->message("MSG_RESTART_GAME", "", nullptr);
	} else {
		g_ngi->popScene();
	}
}

} // End of namespace NGI
