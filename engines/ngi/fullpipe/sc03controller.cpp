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
#include "ngi/font.h"
#include "ngi/gameloader.h"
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
#include "ngi/fullpipe/controllerhelpers.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/inventorycontroller.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc03controller.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

// CSc03Controller::CSc03Controller (163678): the first tutorial of the scene, no hint
Sc03Controller::Sc03Controller(int sceneId) : FPController(sceneId), _tutorial("TUTORIAL_MAKE_TASK_BOOT") {
}

// CSc03Controller::CleanXml (163D18)
void Sc03Controller::cleanXml() {
	_tutorial = "TUTORIAL_MAKE_TASK_BOOT";
	resetEggs();
}

// CStateManager::GetObjStatePtr("Проглоченные яйца") and the three eggs' logic states (ENUMSTATES)
void Sc03Controller::findEggStates() {
	GameVar *object = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES")->getSubVarByName(sO_GulpedEggs);
	GameVar *states = object->getSubVarByName("ENUMSTATES");
	_egg1 = states->getSubVarByName(sO_Egg1);
	_egg2 = states->getSubVarByName(sO_Egg2);
	_egg3 = states->getSubVarByName(sO_Egg3);
}

// CSc03Controller::ResetEggs (163C40)
void Sc03Controller::resetEggs() {
	findEggStates();
	_egg1->_value.intValue = 0;
	_egg2->_value.intValue = 0;
	_egg3->_value.intValue = 0;
}

// CSc03Controller::OnSceneInit (16427C): the font of the hint
void Sc03Controller::onSceneInit() {
	FPController::onSceneInit();
	_font = g_ngi->getFont("task_dlg_19.fnt");
}

// CSc03Controller::OnShow (164300): after the base: tasks visited, margins and offsets, objects and
// swallowed-egg states found, lift set up (the Windows-derived code does it in scene03_initScene)
void Sc03Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic())
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	_boot = _scene->findAniObjectById(ANI_SC4_BOOT, 0);
	_eggeater = _scene->findAniObjectById(ANI_EGGEATER, 0);
	_hintTime = -1;
	_hintText.clear();
	findEggStates();
	if (!controllerRunsSceneLogic())
		return;
	g_ngi->lift().enableButton(sO_Level2, 23073);
	g_ngi->lift().initLift(_scene, hero(), QU_SC3_ENTERLIFT, QU_SC3_EXITLIFT);
}

// CSc03Controller::IsInventoryEnabled: CTutorialManager::IsTutorialCompleted
bool Sc03Controller::isInventoryEnabled() {
	return g_ngi->_tutorialManager->isTutorialCompleted();
}

// CSc03Controller::OnUpdate (164764): hint timer runs while the tutorials are over, up to 4 s
void Sc03Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	if (_hintTime != -1 && g_ngi->_tutorialManager->isTutorialCompleted()) {
		const uint32 time = elapsed + _hintTime;
		if (time <= 3999)
			_hintTime = time;
		else
			_hintTime = -1;
	}
}

// CSc03Controller::OnRender (16479C): a text cloud at a fixed place (the hint is kept in
// scene03_showEatenHint while the Windows-derived code runs the scene)
void Sc03Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	const bool own = controllerRunsSceneLogic();
	const int time = own ? _hintTime : g_vars->scene03_hintTimer;
	const BitmapFont *font = own ? _font : g_vars->scene03_hintFont;
	const Common::String &text = own ? _hintText : g_vars->scene03_hintText;
	if (time <= 0 || !font)
		return;

	if (PictureObject *cloud = _scene->findPictureObjectById(PIC_SC3_CLOUD_1, 0))
		cloud->_picture->blitTo(g_ngi->_backgroundSurface, Common::Point(500, 200));
	font->drawCentered(g_ngi->_backgroundSurface, Common::Rect(520, 215, 520 + 113, 215 + 71), text);
}

// CSc03Controller::GetCursorType (164474): the lift buttons have their own cursor
int Sc03Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	return FPController::getCursorType(x, y);
}

// CSc03Controller::OnMouseLKeyDown/Up (1644A0, 164518): after the ladder or egg tutorial the touch
// goes nowhere, after the boot tutorial only the boot counts; then the base, CLift::OnButtonDown/Up
bool Sc03Controller::tutorialBlocksTouch() const {
	if (_tutorial == "AFTER_TUTORIAL_USE_LADDER" || _tutorial == "AFTER_TUTORIAL_GIVE_EGG")
		return true;
	return _tutorial == "AFTER_TUTORIAL_MAKE_TASK_BOOT" && _boot != g_ngi->_inputController->getHitObject();
}

bool Sc03Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (tutorialBlocksTouch())
		return true;
	if (FPController::onMouseLKeyDown(id, x, y))
		return true;
	return g_ngi->lift().onButtonDown(x, y);
}

bool Sc03Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (tutorialBlocksTouch())
		return true;
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	return g_ngi->lift().onButtonUp(x, y);
}

bool Sc03Controller::hasEggBootOrEaten() const {
	return g_ngi->_inventory->getItemByName("ANI_INV_EGGBOOT")->_counter > 0 || (_egg1 && _egg1->_value.intValue != 0);
}

// CSc03Controller::OnUTrubaClick (163704): hero goes to the ladder unless already on his way
void Sc03Controller::onUTrubaClick() {
	if (!canInterruptManQueue())
		return;
	if (_interactObjectId == PIC_SC3_LADDER)
		return;
	// CInteractionController::FindInteraction(scene, PIC_SC3_LADDER, -1) and CInteract::Run are done by handleObjectInteraction of the Windows-derived engine
	warnOnce("CSc03Controller::OnUTrubaClick: the interaction with the ladder is run by handleObjectInteraction (CInteractionController::FindInteraction, CInteract::Run) (D17)");
	handleObjectInteraction(hero(), _scene->findPictureObjectById(PIC_SC3_LADDER, 0), 0);
}

// CSc03Controller::GetFirstEaten (163768)
int Sc03Controller::getFirstEaten() const {
	return _egg1->_value.intValue;
}

// CSc03Controller::RemoveFirstEaten (163770): eggs move up; the apple egg stays behind the boot egg
int Sc03Controller::removeFirstEaten() {
	_egg1->_value.intValue = _egg2->_value.intValue;
	_egg2->_value.intValue = _egg3->_value.intValue;
	_egg3->_value.intValue = 0;
	const int second = _egg2->_value.intValue;
	if (second == ANI_INV_EGGBOOT && _egg1->_value.intValue == ANI_INV_EGGAPL) {
		_egg1->_value.intValue = ANI_INV_EGGBOOT;
		_egg2->_value.intValue = ANI_INV_EGGAPL;
	}
	return second;
}

// CSc03Controller::PrepareReleaseEgg (1637B8): the egg eater shows
void Sc03Controller::prepareReleaseEgg() {
	_eggeater->_flags |= 4;
}

// CSc03Controller::DoTestFat (1637C8): with an egg in him the first two commands are movements
void Sc03Controller::doTestFat(MessageQueue *queue) {
	if (!queue || !queue->getCount())
		return;
	Command *first = queue->getCommandByIndex(0);
	Command *second = queue->getCommandByIndex(1);
	if (!first || !second)
		return;
	if (getFirstEaten()) {
		first->_cmd = kCmdStartMovement;
		second->_cmd = kCmdStartMovement;
		// the original passes 1 to CInventory::RemoveItem (the Windows-derived code passes -1)
		g_ngi->_inventory->removeItem("ANI_INV_COIN", 1);
	} else {
		// the engine queue goes on through a none command only with flag 1 (Command::handleMessage)
		first->_cmd = kCmdNone;
		first->_excFlags |= 1;
		second->_cmd = kCmdNone;
		second->_excFlags |= 1;
	}
}

// CSc03Controller::UpdateBehavior (163B9C): after the coin the thin and fat egg queues are disabled
void Sc03Controller::updateBehavior() {
	if (g_ngi->getStateId(sO_EggGulperGaveCoin) != g_ngi->getStateValue(sO_EggGulperGaveCoin, sO_Yes))
		return;
	BehaviorController *behavior = _scene->_behaviorController.get();
	behavior->enableMoves(_eggeater, QU_EGTR_SLIMSHOW, false);
	behavior->enableMoves(_eggeater, QU_EGTR_MD1_SHOW, false);
	behavior->enableMoves(_eggeater, QU_EGTR_MD2_SHOW, false);
}

// CSc03Controller::DoTakeEgg (163D34): the command behind the message gets the first swallowed egg,
// the next one the egg eater state (GetCurCommandNum + 1, + 2 are the first two commands left)
void Sc03Controller::doTakeEgg(MessageQueue *queue) {
	if (!queue || !queue->getCount())
		return;
	warnOnce("CMessageQueue::GetCurCommandNum (the queue of the engine drops the commands that ran): DoTakeEgg takes the first two commands of the queue");
	Command *take = queue->getCommandByIndex(0);
	const int firstEaten = getFirstEaten();
	Command *state = queue->getCommandByIndex(1);
	if (firstEaten && take) {
		take->_parentId = firstEaten; // CCommand::SetParamString("id", item name)
		removeFirstEaten();
		if (firstEaten == ANI_INV_EGGGLS)
			g_ngi->setState(sO_Hint_2_03, 0);
	}
	if (_egg1->_value.intValue == ANI_INV_EGGAPL && !_egg2->_value.intValue && !_egg3->_value.intValue && state) {
		const int value = g_ngi->getStateValue(sO_EggGulper, sO_WantsNothing);
		if (state->_objtype == kObjTypeObjstateCommand)
			static_cast<ObjstateCommand *>(state)->_value = value;
		else if (state->_cmd == kCmdSetLogic)
			state->_messageNum = value; // the XML SET_LOGIC command keeps the state in the message number
	}
}

// CSc03Controller::OnTakeCoin (163E6C): egg eater wants nothing more, coin queue stops, tasks go on
void Sc03Controller::onTakeCoin() {
	g_ngi->setState(sO_EggGulper, g_ngi->getStateValue(sO_EggGulper, sO_WantsNothing));
	_scene->_behaviorController->enableMoves(_eggeater, QU_EGTR_FATASK, false);
	g_ngi->_taskManager->deactivateTask("FIND_COIN_SC3");
	g_ngi->_taskManager->activateTask("FIND_EXIT_BOTLE_SC4");
}

// CSc03Controller::AddLastEaten (163F2C): next swallowed egg; the 1st and 2nd show the hint, the
// 3rd makes the egg eater give the coin (analytics not ported)
void Sc03Controller::addLastEaten(const Common::String &item) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(item, id);
	if (!_egg1->_value.intValue) {
		_egg1->_value.intValue = id;
		_hintTime = 0;
		_hintText = g_ngi->_textContainer->getText("STR_SC3_GIVE_ONE_EGG");
		warnOnce("CFlurryEventManager::Event 1st_egg_complete (the analytics events are not ported)");
	} else if (!_egg2->_value.intValue) {
		_egg2->_value.intValue = id;
		_hintTime = 0;
		_hintText = g_ngi->_textContainer->getText("STR_SC3_GIVE_TWO_EGG");
		warnOnce("CFlurryEventManager::Event 2nd_egg_complete (the analytics events are not ported)");
	} else if (!_egg3->_value.intValue) {
		_egg3->_value.intValue = id;
		warnOnce("CFlurryEventManager::Event 3rd_egg_complete (the analytics events are not ported)");
		g_ngi->setState(sO_EggGulperGaveCoin, g_ngi->getStateValue(sO_EggGulperGaveCoin, sO_Yes));
		updateBehavior();
	}
}

// CSc03Controller::OnInvDrop (1641F8): an egg that left the inventory (the egg eater swallowed it)
void Sc03Controller::onInvDrop(const Common::String &item) {
	if (item == "ANI_INV_EGGAPL" || item == "ANI_INV_EGGDOM" || item == "ANI_INV_EGGCOIN" || item == "ANI_INV_EGGBOOT" || item == "ANI_INV_EGGGLS")
		addLastEaten(item);
}

// CSc03Controller::OnMessage (164590): all but the last two messages are sceneHandler03 logic
void Sc03Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC3_UTRUBACLICK") {
		onUTrubaClick();
	} else if (message == "MSG_SC3_TESTFAT") {
		doTestFat(queue);
	} else if (message == "MSG_SC3_TAKEEGG") {
		doTakeEgg(queue);
	} else if (message == "MSG_SC3_RELEASEEGG") {
		prepareReleaseEgg();
	} else if (message == "MSG_SC3_ONTAKECOIN") {
		onTakeCoin();
	} else if (message == "INVENTORY_ITEM_DEC_COUNTER") {
		const InventoryItem *item = g_ngi->_inventory->getItemByName(param);
		if (item && item->_counter == 0)
			onInvDrop(param);
		FPController::onMessage(message, param, queue);
	} else if (message == "MSG_SC3_MOVEEGGEATER") {
		// CVisibleObject::SetPos (vtable slot 20): the position sc_3.xml gives the egg eater (609, 425),
		// not the picture corner (setPosition put him 70 px right and 86 down)
		_eggeater->setPos(609, 424);
		_eggeater->_z = 60;
	} else if (message == "MSG_SC4_HIDEBOOT") {
		_boot->_flags &= ~4;
	} else if (message == "MSG_HIDE_BOX") {
		if (AniObject *box = _scene->findAniObjectById(ANI_SC2_BOX, 0))
			box->_flags &= ~4;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc03Controller::CheckTutorial (163834): MAKE_TASK_BOOT, SEE_INVENTORY, USE_LADDER,
// GIVE_EGG, LAST, each followed by an "AFTER_..." that waits for the player
void Sc03Controller::checkTutorial() {
	TutorialManager *manager = g_ngi->_tutorialManager.get();
	if (!manager->isActive()) {
		if (_tutorial != "UNDEF")
			_tutorial = "UNDEF";
		return;
	}
	if (!canInterruptManQueue() || _tutorial == "UNDEF" || g_ngi->_sceneStack.size() != 1)
		return;
	if (manager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial == "TUTORIAL_MAKE_TASK_BOOT") {
		_tutorial = "AFTER_TUTORIAL_MAKE_TASK_BOOT";
	} else if (_tutorial == "AFTER_TUTORIAL_MAKE_TASK_BOOT") {
		if (g_ngi->_inventory->getItemByName("ANI_INV_BOOT")->_counter > 0 || hasEggBootOrEaten()) {
			manager->findTutorial("TUTORIAL_MAKE_TASK_BOOT")->setState(4);
			_tutorial = "TUTORIAL_SEE_INVENTORY";
		}
	} else if (_tutorial == "TUTORIAL_SEE_INVENTORY") {
		_tutorial = "AFTER_TUTORIAL_SEE_INVENTORY";
	} else if (_tutorial == "AFTER_TUTORIAL_SEE_INVENTORY") {
		g_ngi->_taskManager->showActiveTaskDialog(true);
		_tutorial = "TUTORIAL_USE_LADDER";
	} else if (_tutorial == "TUTORIAL_USE_LADDER") {
		_tutorial = "AFTER_TUTORIAL_USE_LADDER";
	} else if (_tutorial == "AFTER_TUTORIAL_USE_LADDER") {
		if (hasEggBootOrEaten())
			_tutorial = "TUTORIAL_GIVE_EGG";
	} else if (_tutorial == "TUTORIAL_GIVE_EGG") {
		_tutorial = "AFTER_TUTORIAL_GIVE_EGG";
	} else if (_tutorial == "AFTER_TUTORIAL_GIVE_EGG") {
		if (g_ngi->_inventory->getItemByName("ANI_INV_EGGBOOT")->_counter == 0) {
			manager->findTutorial("TUTORIAL_GIVE_EGG")->setState(4);
			_tutorial = "TUTORIAL_LAST";
		}
	} else {
		_tutorial = "UNDEF";
	}
	if (previous != _tutorial)
		checkTutorial();
}

} // End of namespace NGI
