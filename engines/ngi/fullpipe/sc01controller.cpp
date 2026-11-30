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
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/help.h"
#include "ngi/fullpipe/inventorycontroller.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc01controller.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

// CSc01Controller::CSc01Controller (162484)
Sc01Controller::Sc01Controller(int sceneId) : FPController(sceneId), _tutorial("TUTORIAL_FIRST") {
}

// CSc01Controller::CleanXml (1623F0)
void Sc01Controller::cleanXml() {
	_tutorial = "TUTORIAL_FIRST";
}

// CSc01Controller::CreateLadder (162510): no caller; the original does not delete the ladder either
void Sc01Controller::createLadder() {
	_ladder = new MctlLadder();
	_ladder->_x = 543;
	_ladder->_y = 442;
	_ladder->_z = 10;
	_ladder->_stepX = 0;
	_ladder->_stepY = -40;
	_ladder->_entryOffsetX = 0;
	_ladder->_entryOffsetY = -60;
	_ladder->attachObject(hero());
}

// CSc01Controller::OnUTrubaClick (162574): runs the ladder interaction (PIC_SC1_LADDER)
void Sc01Controller::onUTrubaClick() {
	if (!controllerRunsSceneLogic())
		return;
	if (!canInterruptManQueue())
		return;
	if (_interactObjectId == 0 || _interactObjectId != PIC_SC1_LADDER) {
		warning("STUB/untested: CSc01Controller::OnUTrubaClick: CInteractionController::FindInteraction(scene, object, -1) and CInteract::Run are not ported (D17)");
	}
}

// CSc01Controller::OnShow (1627F8): also done by scene01_initScene until D02
void Sc01Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(1);
		g_ngi->_chapterManager->setActiveChapter(1);
		// the byte +13 of the CBaseSettings of CGame (+112) is cleared when it is set
		warning("STUB/untested: CSc01Controller::OnShow: the byte +13 of CBaseSettings is not ported (the settings are not ported)");
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_1", true);
			g_ngi->_taskManager->activateTask("FIND_BOOT_SC4");
		}
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (controllerRunsSceneLogic()) {
		_field232 = false;
		_osk = _scene->findPictureObjectById(PIC_SC1_OSK, 0);
		_osk->_flags &= ~4;
		_osk2 = _scene->findPictureObjectById(PIC_SC1_OSK2, 0);
		_osk2->_flags &= ~4;
		if (PictureObject *heap = _scene->findPictureObjectById(PIC_SC1_KUCHKA, 0)) {
			if (g_ngi->getStateId(sO_EggCracker) == g_ngi->getStateValue(sO_EggCracker, sO_DidNotCrackEgg))
				heap->_flags &= ~4;
			else
				heap->_flags |= 4;
		}
		if (_scene->_currentEntranceId != TrubaLeft) {
			if (AniObject *boot = _scene->findAniObjectById(ANI_BOOT_1, 0))
				boot->_flags &= ~4;
		}
		// Android button statics, numbered from 23070
		g_ngi->lift().enableButton(sO_Level2, 23073);
	}

	if (const Tutorial *active = g_ngi->_tutorialManager->findActiveTutorial()) {
		if (_scene->_currentEntranceId == 0 && active->_id == "TUTORIAL_LAST")
			_tutorial = "TUTORIAL_LAST";
	}
	if (_tutorial == "AFTER_TUTORIAL_USE_TRANSITION")
		_tutorial = "TUTORIAL_LAST";
}

// CSc01Controller::OnGuiEvent: BTN_SKIP ends the tutorials and shows the exits of scenes 1 and 3
void Sc01Controller::onGuiEvent(const Common::String &id, const Common::String &event) {
	FPController::onGuiEvent(id, event);
	if (event != "unpress" || id != "BTN_SKIP")
		return;
	g_ngi->_tutorialManager->deactivate();
	static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->setHelperVisible(false);
	if (GuiElement *button = g_ngi->_inventory->_guiManager->getElement("BTN_SKIP"))
		button->hideAndDeactivate();
	for (uint i = 0; i < g_ngi->_exitManager->getNumExits(); i++) {
		Exit *exit = g_ngi->_exitManager->getExitNum(i);
		if (exit->getSceneId() == SC_1 || exit->getSceneId() == SC_3)
			exit->setState(1);
	}
}

// CSc01Controller::IsInventoryEnabled: after the entrance queue; while it runs only the skip button
bool Sc01Controller::isInventoryEnabled() {
	GuiElement *skip = g_ngi->_inventory->_guiManager ? g_ngi->_inventory->_guiManager->getElement("BTN_SKIP") : nullptr;
	CursorController *cursor = g_ngi->_inputController;
	return !isEntranceQueueRunning() || (skip && skip->hit(Common::Point(cursor->_hotSceneX, cursor->_hotSceneY)));
}

bool Sc01Controller::isEntranceQueueRunning() const {
	for (const MessageQueue *queue : *g_ngi->_globalMessageQueueList) {
		if (queue->_queueId == QU_SC1_ENTER && !queue->_isFinished)
			return true;
	}
	return false;
}

// CSc01Controller::CheckTutorial (1625D8): FIRST, MOVE_MAN, SEE_TASK, USE_TRANSITION in turn
void Sc01Controller::checkTutorial() {
	TutorialManager *manager = g_ngi->_tutorialManager.get();
	if (!manager->isActive()) {
		if (_tutorial != "UNDEF")
			_tutorial = "UNDEF";
		return;
	}
	if (isEntranceQueueRunning())
		return;
	if (_tutorial == "AFTER_TUTORIAL_USE_TRANSITION" || _tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (manager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial == "TUTORIAL_FIRST")
		_tutorial = "TUTORIAL_MOVE_MAN";
	else if (_tutorial == "TUTORIAL_MOVE_MAN")
		_tutorial = "TUTORIAL_SEE_TASK";
	else if (_tutorial == "TUTORIAL_SEE_TASK")
		_tutorial = "TUTORIAL_USE_TRANSITION";
	else if (_tutorial == "TUTORIAL_USE_TRANSITION")
		_tutorial = "AFTER_TUTORIAL_USE_TRANSITION";
	else if (_tutorial != "AFTER_TUTORIAL_USE_TRANSITION")
		_tutorial = "UNDEF";
	if (previous != _tutorial)
		checkTutorial();
}

// CSc01Controller::GetCursorType (162BB8)
int Sc01Controller::getCursorType(float x, float y) {
	return FPController::getCursorType(x, y);
}

// CSc01Controller::OnMessage (162BC0): the rest is CFPController's
void Sc01Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_SC1_SHOWOSK") {
		if (!controllerRunsSceneLogic())
			return FPController::onMessage(message, param, queue);
		_osk->_flags |= 4;
		_osk->_z = 20;
		_osk2->_z = 21;
		return;
	}
	if (message == "MSG_SC1_SHOWOSK2") {
		if (!controllerRunsSceneLogic())
			return FPController::onMessage(message, param, queue);
		_osk2->_flags |= 4;
		_osk2->_z = 20;
		_osk->_z = 21;
		return;
	}
	if (message == "MSG_SC1_UTRUBACLICK") {
		onUTrubaClick();
		return;
	}
	if (message == "MSG_ENABLE_BHV_SOUND") {
		_scene->_behaviorController->enableAllMusic();
		return;
	}
	if (message == "MSG_DISABLE_EXIT_MANAGER") {
		static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->setHelperVisible(true);
		for (uint i = 0; i < g_ngi->_exitManager->getNumExits(); i++) {
			Exit *exit = g_ngi->_exitManager->getExitNum(i);
			if (exit->getSceneId() == _scene->_sceneId)
				exit->setState(0);
		}
		g_ngi->_inventory->_guiManager->getElement("BTN_SKIP")->showAndActivate();
		return;
	}
	if (message == "MSG_DEACT_OBJ_SC1") {
		const InventoryItem *blackEgg = g_ngi->_inventory->getItemByName("ANI_INV_EGGBLACK");
		const InventoryItem *coinEgg = g_ngi->_inventory->getItemByName("ANI_INV_EGGCOIN");
		if (blackEgg->_counter != 0 || coinEgg->_counter != 0)
			return;
		g_ngi->_taskManager->deactivateTask("GET_OBJECT_SC1");
		return;
	}
	FPController::onMessage(message, param, queue);
}

// CSc01Controller::OnKeyUp (162DC0)
void Sc01Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
}

// CSc01Controller::OnRender (162DC8)
void Sc01Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
}


} // End of namespace NGI
