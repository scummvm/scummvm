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

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/inventorycontroller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/guimanager.h"
#include "ngi/scene.h"

namespace NGI {

namespace {

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

} // End of anonymous namespace

InventoryController::InventoryController(int sceneId) : ISceneController(sceneId) {
}

// CInventoryController::OnShow: the buttons of the map, the menu and the notebook are 60 x 80
void InventoryController::onShow() {
	static const char *const buttons[] = { "PIC_INV_MAP", "PIC_INV_ESC", "PIC_INV_TASK", "PIC_INV_TASK_PRESSED" };
	if (!_scene->_guiManager)
		return;
	for (const char *button : buttons) {
		if (GuiElement *element = _scene->_guiManager->getElement(button))
			element->_size = Common::Point(60, 80);
	}
}

// CInventoryController::OnGuiEvent. The map (SC_MAP), the main menu (SC_MAINMENU) and the hint helper are not ported (STUB warnings), the
// tutorial is not a scene on the stack yet (the case of SC_TUTORIAL in the original pops it first).
void InventoryController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;

	Scene *current = g_ngi->getCurrentScene();
	if (id == "PIC_INV_MAP") {
		if (current->_sceneId == SC_TUTORIAL)
			g_ngi->popScene();
		current = g_ngi->getCurrentScene();
		if (current->_sceneId == SC_NOTEBOOK)
			g_ngi->popScene();
		warnOnce("CGame::PushScene(SC_MAP): the map is not ported");
		return;
	}
	if (id == "PIC_INV_ESC") {
		if (current->_sceneId == SC_TUTORIAL)
			g_ngi->popScene();
		warnOnce("CGame::PushScene(SC_MAINMENU): the main menu of the Android build is not ported");
		return;
	}
	if (id == "PIC_INV_HELPER_ACTIONS" || id == "PIC_INV_HELPER_BUBBLE") {
		warnOnce("CObjHelperManager::ShowObjHelperActionMessage: the object helper is not ported");
		return;
	}
	if (id == "PIC_INV_TASK" || id == "PIC_INV_TASK_PRESSED") {
		// the active tutorial (CTutorialManager::FindActiveTutorial) is not a scene yet: only the notebook toggles
		current = g_ngi->getCurrentScene();
		if (current->_sceneId == SC_NOTEBOOK)
			g_ngi->popScene();
		else if (g_ngi->_taskManager)
			g_ngi->_taskManager->showActiveTaskDialog(false);

		// PIC_INV_TASK while the notebook is closed, PIC_INV_TASK_PRESSED while it is open
		const bool pressed = id == "PIC_INV_TASK";
		if (_scene->_guiManager) {
			if (GuiElement *task = _scene->_guiManager->getElement("PIC_INV_TASK")) {
				if (!pressed)
					task->show();
				else
					task->hide();
			}
			if (GuiElement *taskPressed = _scene->_guiManager->getElement("PIC_INV_TASK_PRESSED")) {
				if (pressed)
					taskPressed->show();
				else
					taskPressed->hide();
			}
		}
	}
	// the skip buttons belong to the controller of the current scene (CScene::OnGuiEvent)
	if (id == "BTN_SKIP") {
		current->onGuiEvent(id, event);
	} else if (id == "BTN_SKIP_ARCADE") {
		if (g_ngi->arcadeInterface().getState() == ArcadeInterface::kShown)
			current->onGuiEvent(id, event);
	}
}

} // End of namespace NGI
