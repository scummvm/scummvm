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
#include "ngi/fullpipe/tutorialcontroller.h"
#include "ngi/fullpipe/tutorialmanager.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/inventory.h"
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

// CInventoryController::CInventoryController
InventoryController::InventoryController(int sceneId) : ISceneController(sceneId) {
}

// CInventoryController::SetXmlData (199B9C) and CleanXml (199B90)
void InventoryController::setXmlData(const XmlNode &node) {
	_stateHintMap = node.attrInt("stateHintMap", 0);
	_stateHintNotebook = node.attrInt("stateHintNotebook", 0);
}

void InventoryController::cleanXml() {
	_stateHintMap = 0;
	_stateHintNotebook = 0;
}

// CInventoryController::UpdateTaskButtons (19A664): add (once) or remove the button; they slide in
void InventoryController::updateTaskButtons(GuiElement *button, bool add) {
	_showTaskButtons = true;
	if (add) {
		for (uint i = 0; i < _taskButtons.size(); i++) {
			if (_taskButtons[i] == button)
				return;
		}
		_taskButtons.push_back(button);
	} else {
		for (uint i = 0; i < _taskButtons.size(); i++) {
			if (_taskButtons[i] == button) {
				_taskButtons.remove_at(i);
				return;
			}
		}
	}
}

// CInventoryController::Hit (199EA4)
bool InventoryController::hit(uint32 x, uint32 y) {
	if ((float)y >= 60.0f)
		return false;
	return g_ngi->arcadeInterface().getState() == ArcadeInterface::kShown;
}

// CInventoryController::OnRenderBottom (199DA0): a transparent black band behind the bar
void InventoryController::onRenderBottom(Common::Point scroll) {
	// the band starts at -scroll - margin (CRender +24, +28) and is as wide as the screen
	const int left = -scroll.x;
	const int top = -scroll.y;
	const int x1 = MAX(0, left);
	const int y1 = MAX(0, top);
	const int x2 = MIN<int>(g_ngi->_backgroundSurface.w, left + g_ngi->gameWidth() + 2 * g_ngi->_wideOfs);
	const int y2 = MIN<int>(g_ngi->_backgroundSurface.h, top + 60);
	if (x1 < x2 && y1 < y2)
		g_ngi->drawAlphaRectangle(x1, y1, x2, y2, 178); // CRender::DrawQuad with the color (0, 0, 0, 0.3)
}

// CInventoryController::OnRenderTop (199E48)
void InventoryController::onRenderTop(Common::Point scroll) {
	if (g_ngi->getCurrentScene()->_sceneId == SC_TUTORIAL)
		static_cast<TutorialController *>(g_ngi->getCurrentScene()->_controller.get())->onRenderAfterInventory();
	if (!_helperPicture)
		_helperPicture = _scene->findPictureObjectById(PIC_SC_TUTORIAL_MARKER, 0);
	if (_helperVisible && _helperPicture)
		_helperPicture->render(Common::Point());
}

// CInventoryController::OnUpdate (199ECC). Not ported: the tutorials started from the hints
// (CTutorialManager::ActivateTutorial); nothing adds task buttons yet, the sliding is ported
void InventoryController::onUpdate(uint32 elapsed) {
	Inventory *inventory = g_ngi->_inventory;
	if (inventory->getItemByName("ANI_INV_COIN")->_counter > 0 && _stateHintNotebook == 0)
		_stateHintNotebook = 1;
	Scene *firstScene = g_ngi->getSceneInStack(0);
	if (firstScene->_sceneId == SC_5 && !firstScene->isQueuesProcessed(true) && _stateHintMap == 0)
		_stateHintMap = 1;
	if (_stateHintMap == 1)
		g_ngi->_tutorialManager->activateTutorial("ADDITIONAL_TUTORIAL_MAP");
	else if (_stateHintNotebook == 1)
		g_ngi->_tutorialManager->activateTutorial("ADDITIONAL_TUTORIAL_NOTEBOOK");

	g_ngi->arcadeInterface().update(elapsed);

	// the bar leaves (1) and comes back (2): the scene scroll changes by 1.5 per update
	if (_scrollState != 0 && _scrollState != 3) {
		if (_scrollState == 1) {
			_scrollY += 1.5f;
			if (_scrollY >= 100.0f) {
				_scrollY = 100.0f;
				_scrollState = 3;
			}
		} else if (_scrollState == 2) {
			_scrollY -= 1.5f;
			if (_scrollY <= 0.0f) {
				_scrollY = 0.0f;
				_scrollState = 0;
			}
		}
		_scene->_y = (int)_scrollY;
	}

	if (_showTaskButtons && !_taskButtons.empty()) {
		// the buttons slide in from the right (0.1 pixel per millisecond) to their places under the bar
		const float step = (float)elapsed * 0.1f;
		for (uint i = 0; i < _taskButtons.size(); i++) {
			const Common::Point pos = _taskButtons[i]->_pos;
			const Common::Point size = _taskButtons[i]->_size;
			float x = MAX(800.0f - (size.x + 10.0f), pos.x - step);
			float y = MAX((float)i * (size.y + 5.0f) + 150.0f, pos.y - step);
			_taskButtons[i]->setPos(Common::Point((int)x, (int)y));
		}
		bool arrived = true;
		for (uint i = 0; i < _taskButtons.size(); i++) {
			const Common::Point pos = _taskButtons[i]->_pos;
			const Common::Point size = _taskButtons[i]->_size;
			if (pos.x == (int)(800.0f - (size.x + 10.0f)))
				arrived = arrived && pos.y == (int)((float)i * (size.y + 5.0f) + 150.0f);
			else
				arrived = false;
		}
		if (arrived)
			_showTaskButtons = false;
	}
	if (_hideTaskButtons && !_taskButtons.empty()) {
		// and out to the right again (0.05 pixel per millisecond)
		const float step = (float)elapsed * 0.05f;
		for (uint i = 0; i < _taskButtons.size(); i++) {
			const Common::Point pos = _taskButtons[i]->_pos;
			const Common::Point size = _taskButtons[i]->_size;
			float x = MIN((size.x + 10.0f) + 800.0f, pos.x + step);
			_taskButtons[i]->setPos(Common::Point((int)x, pos.y));
		}
		bool gone = true;
		for (uint i = 0; i < _taskButtons.size(); i++) {
			const Common::Point pos = _taskButtons[i]->_pos;
			const Common::Point size = _taskButtons[i]->_size;
			if (pos.x == (int)((size.x + 10.0f) + 800.0f))
				gone = gone && pos.y == (int)((float)i * (size.y + 5.0f) + 150.0f);
			else
				gone = false;
		}
		if (gone)
			_hideTaskButtons = false;
	}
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

// CInventoryController::OnGuiEvent. The map (SC_MAP), the main menu (SC_MAINMENU) and the hint helper are not ported (STUB warnings). The tutorial
// scene on the stack is popped first by the buttons that leave it.
void InventoryController::onGuiEvent(const Common::String &id, const Common::String &event) {
	debugC(2, kDebugEvents, "InventoryController::onGuiEvent(%s, %s)", id.c_str(), event.c_str());
	if (event != "unpress")
		return;

	Scene *current = g_ngi->getCurrentScene();
	if (id == "PIC_INV_MAP") {
		if (current->_sceneId == SC_TUTORIAL)
			g_ngi->popScene();
		_stateHintMap = 3;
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
		// a shown extra tutorial goes back to waiting; the notebook hint ends without one
		Tutorial *active = g_ngi->_tutorialManager->findActiveTutorial();
		if (current->_sceneId == SC_TUTORIAL) {
			if (active && active->_isExtra)
				active->setState(1);
			g_ngi->popScene();
		}
		if (!active || active->_isExtra)
			_stateHintNotebook = 3;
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
