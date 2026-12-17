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
#include "math/utils.h"

#include "ngi/ngi.h"
#include "ngi/utils.h"
#include "ngi/gameloader.h"
#include "ngi/font.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlwriter.h"
#include "ngi/behavior.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/exitmanager.h"
#include "ngi/adv/fullpipe/mobile/inventorycontroller.h"
#include "ngi/adv/fullpipe/mobile/mapwindowcontroller.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/adv/fullpipe/mobile/tutorialcontroller.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace Fullpipe {

namespace {

InventoryController *inventoryController() {
	return static_cast<InventoryController *>(g_ngi->_inventory->_controller.get());
}

GuiElement *inventoryButton(const char *id) {
	return g_ngi->_inventory->_guiManager->getElement(id);
}

// The scene below the tutorial (CGame::GetSceneInStack(size - 2))
Scene *sceneBelow() {
	return g_ngi->getSceneInStack(g_ngi->_sceneStack.size() - 2);
}

} // End of anonymous namespace

// CTutorialController::CTutorialController
TutorialController::TutorialController(int sceneId) : ISceneController(sceneId) {
}

// CTutorialController::GetXmlData (1A2968)
void TutorialController::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "SC_TUTORIAL");
	xmlSerializeInt(text, "step", _step);
	xmlCloseNodeWithAttr(text);
}

// CTutorialController::SetXmlData (1A2950) and CleanXml (1A28E0)
void TutorialController::setXmlData(const XmlNode &node) {
	_step = node.attrInt("step", 0);
}

void TutorialController::cleanXml() {
	_arrowTime = -1;
	_step = 0;
}

// CTutorialController::IsInventoryEnabled (1A3A40): on for extra tutorials and those pointing at it
bool TutorialController::isInventoryEnabled() {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (!tutorial || tutorial->_isExtra)
		return true;
	if (tutorial->_id == "TUTORIAL_SEE_TASK" || tutorial->_id == "TUTORIAL_DO_EGG" || tutorial->_id == "TUTORIAL_GIVE_EGG" || tutorial->_id == "TUTORIAL_SEE_MAP")
		return true;
	return _skipButton && _skipButton->hit(g_ngi->_inputController->_hotSceneX, g_ngi->_inputController->_hotSceneY, _scene->_x, _scene->_y);
}

// CTutorialController::OnKeyUp (1A28F0): the key 90 is the skip button
void TutorialController::onKeyUp(uint32 key) {
	if (key == 90)
		onGuiEvent("BTN_SKIP", "unpress");
}

// CTutorialController::UnloadArrays (1A2F08): copied arrows leave the scene, its own one is hidden
void TutorialController::unloadArrays() {
	for (uint i = 0; i < _arrows.size(); i++) {
		if (_arrows[i]->_copyId) {
			// CAniObject::RemoveThis
			_scene->removeAni(_arrows[i]);
			delete _arrows[i];
		} else {
			_arrows[i]->_flags &= ~4;
		}
	}
	_arrows.clear();
}

// CTutorialController::UnloadLayout (1A2F3C)
void TutorialController::unloadLayout() {
	unloadArrays();
	if (_cloud) {
		_cloud->_flags &= ~4;
		_cloud = nullptr;
	}
	_text.clear();
	if (_button) {
		_button->deactivate();
		_button->hide();
		_button = nullptr;
	}
	if (_buttonNo) {
		_buttonNo->deactivate();
		_buttonNo->hide();
		_buttonNo = nullptr;
	}
	_font = nullptr;
}

// CTutorialController::SetTransmitCoord (1A2F00)
void TutorialController::setTransmitCoord(float x, float y, VisibleObject *object) {
	_transmitX = x;
	_transmitY = y;
	_transmitObject = object;
}

// CTutorialController::TransmitCoord (1A3950): the closing touch goes on to the scene below
void TutorialController::transmitCoord() {
	if (_transmitX == -1.0f)
		return;
	CursorController *cursor = g_ngi->_inputController;
	if (_transmitObject)
		cursor->setObject(_transmitObject, 0, 0);
	cursor->setCursorPos(_transmitX, _transmitY);
	cursor->update(0);
	g_ngi->getCurrentScene()->onMouseLKeyUp(0, _transmitX, _transmitY);
	_transmitObject = nullptr;
	_transmitX = -1;
	_transmitY = -1;
	cursor->setObject(nullptr, 0, 0);
}

// CTutorialController::MouseActionsZone (1A33BC): touch in the zone; finger up finishes
bool TutorialController::mouseActionsZone(float x, float y, int action, const Common::Rect &zone) {
	Scene *scene = g_ngi->getSceneInStack(0);
	const float sceneX = x + scene->_x;
	const float sceneY = y + scene->_y;
	if (sceneX >= zone.left && sceneX <= zone.right && sceneY >= zone.top && sceneY <= zone.bottom) {
		if (action == 3)
			finish();
		return true;
	}
	return false;
}

// CTutorialController::MouseActions (1A39D0): touch on the object below; finger up finishes
bool TutorialController::mouseActions(float x, float y, int action, uint pictureId) {
	Scene *scene = g_ngi->getSceneInStack(0);
	VisibleObject *object = scene->findVisibleObject(pictureId, 0);
	if (!object)
		return false;
	const bool hit = object->_objtype == kObjTypePictureObject ? static_cast<PictureObject *>(object)->hit(x + scene->_x, y + scene->_y) :
		static_cast<AniObject *>(object)->hit(x + scene->_x, y + scene->_y);
	if (!hit)
		return false;
	if (action == 3) {
		finish();
		setTransmitCoord(x, y, g_ngi->_inputController->getObject());
	}
	return true;
}

// CTutorialController::SetNotebookItemsActivity (1A3424): hides the give button hint
void TutorialController::setNotebookItemsActivity() {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	const uint depth = g_ngi->_sceneStack.size();
	if (depth > 1 && tutorial && !tutorial->_isExtra) {
		Scene *scene = g_ngi->getSceneInStack(depth - 2);
		if (scene->_sceneId == SC_NOTEBOOK) {
			if (AniObject *mark = scene->findAniObjectById(ANI_MARK_CATALOG, 0))
				mark->_flags &= ~4;
			Notebook *notebook = static_cast<Notebook *>(scene->_controller.get());
			notebook->showGiveButtonHint(false);
			notebook->clearHints();
		}
	}
}

// CTutorialController::ResetNotebookItemsActivity (1A3488)
void TutorialController::resetNotebookItemsActivity() {
	if (g_ngi->_tutorialManager->isTutorialCompleted()) {
		if (Scene *notebook = g_ngi->findScene(SC_NOTEBOOK)) {
			if (AniObject *mark = notebook->findAniObjectById(ANI_MARK_CATALOG, 0))
				mark->_flags |= 4;
		}
	}
}

// CTutorialController::SetExitManagerActivity (1A404C): hides the exits of scenes 1 to 3
void TutorialController::setExitManagerActivity() {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (!tutorial || tutorial->_isExtra)
		return;
	ExitManager &exits = *g_ngi->_exitManager;
	for (uint i = 0; i < exits.getNumExits(); i++) {
		const int sceneId = exits.getExitNum(i)->getSceneId();
		if (sceneId == SC_1 || sceneId == SC_2 || sceneId == SC_3)
			exits.getExitNum(i)->setState(kExitHidden);
	}
	if (tutorial->_id == "TUTORIAL_USE_TRANSITION")
		exits.setExitState(PIC_SC1_RTRUBA, kExitShown);
	else if (tutorial->_id == "TUTORIAL_USE_LADDER")
		exits.setExitState(PIC_SC3_LADDER, kExitShown);
}

// CTutorialController::ResetExitManagerActivity (1A4140)
void TutorialController::resetExitManagerActivity() {
	if (!g_ngi->_tutorialManager->isTutorialCompleted())
		return;
	ExitManager &exits = *g_ngi->_exitManager;
	for (uint i = 0; i < exits.getNumExits(); i++) {
		const int sceneId = exits.getExitNum(i)->getSceneId();
		if (sceneId == SC_1 || sceneId == SC_2 || sceneId == SC_3)
			exits.getExitNum(i)->setState(kExitShown);
	}
}

// CTutorialController::SetInventoryItemsActivity (1A42C8): deactivates the unused buttons
void TutorialController::setInventoryItemsActivity() {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (tutorial) {
		const Common::String &id = tutorial->_id;
		if (id == "TUTORIAL_SEE_TASK") {
			inventoryButton("PIC_INV_MAP")->deactivate();
			inventoryButton("PIC_INV_ESC")->deactivate();
		} else if (id == "TUTORIAL_USE_LADDER" || id == "TUTORIAL_DO_EGG" || id == "TUTORIAL_GIVE_EGG") {
			inventoryButton("PIC_INV_MAP")->deactivate();
			inventoryButton("PIC_INV_ESC")->deactivate();
			inventoryButton("PIC_INV_TASK")->deactivate();
		} else if (id == "TUTORIAL_SEE_MAP") {
			inventoryButton("PIC_INV_ESC")->deactivate();
			inventoryButton("PIC_INV_TASK")->deactivate();
		}
	}
	g_ngi->_exitManager->setExitState(PIC_SC1_RTRUBA, kExitHidden);
}

// CTutorialController::ResetInventoryItemsActivity (1A45FC)
void TutorialController::resetInventoryItemsActivity() {
	inventoryButton("PIC_INV_MAP")->activate();
	inventoryButton("PIC_INV_ESC")->activate();
	inventoryButton("PIC_INV_TASK")->activate();
	if (InventoryItem *boot = g_ngi->_inventory->getItemByName("ANI_INV_BOOT"))
		boot->_clickable = true;
}

// CTutorialController::Start (1A41BC): the bearded man falls
void TutorialController::start() {
	_state = 1;
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (!tutorial) {
		_state = 3;
		return;
	}
	_man = _scene->findAniObjectById(ANI_SC_TUTORIAL_BEARDED, 0);
	_man->setPositionF(tutorial->_beardedX, tutorial->_beardedY);
	_man->_flags |= 4;
	Movement *fall = _man->getMovement(MOV_SC_TUTORIAL_BEARDED_FALL);
	fall->_phases[0]->_delayMs = tutorial->_isArcade ? 1000 : 0;
	fall->_loopDelay = 83;
	_scene->findMessageQueue(tutorial->_isMirror ? QU_SC_TUTORIAL_BEARDED_FALL_MIRROR : QU_SC_TUTORIAL_BEARDED_FALL)->run(4);
	_skipButton = inventoryButton("BTN_SKIP");
	if (tutorial->_isExtra) {
		inventoryController()->setHelperVisible(false);
	} else {
		_skipButton->showAndActivate();
		inventoryController()->setHelperVisible(true);
	}
	// the man does not rotate while he falls
	_scene->_behaviorController->getAniQueue(ANI_SC_TUTORIAL_BEARDED, QU_SC_TUTORIAL_BEARDED_ROTATE)->_flags |= 1;
	_scene->_behaviorController->getAniQueue(ANI_SC_TUTORIAL_BEARDED, QU_SC_TUTORIAL_BEARDED_ROTATE_MIRROR)->_flags |= 1;
}

// CTutorialController::Finish (1A32BC): the man rises
void TutorialController::finish() {
	_state = 3;
	unloadLayout();
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	const int queueId = tutorial && tutorial->_isMirror ? QU_SC_TUTORIAL_BEARDED_RISE_MIRROR : QU_SC_TUTORIAL_BEARDED_RISE;
	MessageQueue *queue = _scene->findMessageQueue(queueId);
	if (queue->_curIndex == -1) {
		Movement *fall = _man->getMovement(MOV_SC_TUTORIAL_BEARDED_FALL);
		fall->_loopDelay = 60;
		fall->_phases[0]->_delayMs = 0;
		// CMessageQueue::Run(queue, 3): background queue, interactions starting meanwhile do not stop it
		queue->run(3);
	}
	if (tutorial && tutorial->_id == "TUTORIAL_LAST") {
		inventoryController()->setHelperVisible(false);
		_skipButton->hideAndDeactivate();
		g_ngi->getSceneInStack(0)->message("MSG_GAMECENTER_TRY", "", nullptr);
	}
}

// CTutorialController::OnShow (1A46C8)
void TutorialController::onShow() {
	_step++;
	unloadLayout();
	resetInventoryItemsActivity();
	setInventoryItemsActivity();
	resetExitManagerActivity();
	setExitManagerActivity();
	resetNotebookItemsActivity();
	setNotebookItemsActivity();
	if (g_ngi->_tutorialManager->findActiveTutorial())
		start();
	else
		g_ngi->popScene();
}

// CTutorialController::OnHide (1A4718)
void TutorialController::onHide() {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (tutorial) {
		if (tutorial->_id == "TUTORIAL_LAST")
			g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_TUTORIAL", 100, "UNDEF");
		if (tutorial->_id == "TUTORIAL_USE_MAP")
			g_ngi->_tutorialManager->finishTutorial("EXTRA_TUTORIAL_USE_MAP");
	}
	_man->unloadMovements();
	g_ngi->_tutorialManager->finishActiveTutorial();
	resetExitManagerActivity();
	resetInventoryItemsActivity();
	resetNotebookItemsActivity();
	_state = 0;
}

// CTutorialController::OnMessage (1A64E0)
void TutorialController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_SC_TUTORIAL_LOAD_LAYOUT") {
		loadLayout();
	} else if (message == "MSG_SC_TUTORIAL_UNLOAD_BEARDED") {
		g_ngi->popScene();
		transmitCoord();
	}
	// the controller of the scene below gets the message too
	if (ISceneController *controller = g_ngi->getSceneInStack(0)->_controller.get())
		controller->onMessage(message, param, queue);
}

// CTutorialController::CheckArrowPos (1A37FC): the arrows that point at an object follow it
void TutorialController::checkArrowPos() {
	Scene *scene = g_ngi->getSceneInStack(0);
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (!tutorial)
		return;
	for (uint i = 0; i < _arrows.size(); i++) {
		const TutorialArrow &arrow = tutorial->getArrowData(i);
		if (arrow.shown && arrow.sceneId == scene->_sceneId) {
			VisibleObject *object = scene->findVisibleObject(arrow.objectId, 0);
			_arrows[i]->setPositionF((object->getPositionF().x - scene->_x) + arrow.offsetX, (object->getPositionF().y - scene->_y) + arrow.offsetY);
		}
	}
}

// CTutorialController::OnUpdate (1A38B8): the scene below goes on
void TutorialController::onUpdate(uint32 elapsed) {
	if (_arrowTime != -1.0f)
		_arrowTime += (float)elapsed / 1000.0f;
	if (g_ngi->_sceneStack.size() > 1) {
		// CScene::Update of the scene below
		sceneBelow()->update(elapsed);
	}
	checkArrowPos();
	addContinueBtnIfNeed(0, 0, 0);
}

// CTutorialController::OnRender (1A378C)
void TutorialController::onRender(Common::Point scroll) {
	if (g_ngi->_sceneStack.size() > 1) {
		Scene *below = sceneBelow();
		Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
		if (tutorial && tutorial->_id == "TUTORIAL_USE_LADDER")
			below->_controller->onRender(scroll);
	}
}

// CTutorialController::OnRenderTop (1A3744): over map and main menu the cloud follows the inventory
void TutorialController::onRenderTop(Common::Point scroll) {
	if (g_ngi->_sceneStack.size() > 1) {
		const int below = sceneBelow()->_sceneId;
		if (below == SC_MAINMENU || below == SC_MAP)
			onRenderAfterInventory();
	}
}

// CTutorialController::OnRenderAfterInventory (1A3654)
void TutorialController::onRenderAfterInventory() {
	if (_cloud)
		_cloud->render(Common::Point());
	if (_button)
		_button->render(g_ngi->_backgroundSurface, Vector2{ 0, 0 });
	if (_buttonNo)
		_buttonNo->render(g_ngi->_backgroundSurface, Vector2{ 0, 0 });
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	for (uint i = 0; i < _arrows.size(); i++) {
		if (tutorial && tutorial->getArrowData(i).shown) {
			// CVisibleObject::Render ignores the visible flag (the scene checks it); the arrow was hidden
			const int flags = _arrows[i]->_flags;
			_arrows[i]->_flags |= 4;
			_arrows[i]->render(Common::Point());
			_arrows[i]->_flags = flags;
		}
	}
	if (_font)
		_font->print(g_ngi->_backgroundSurface, _text, _textLeft, _textTop, _textRight - _textLeft, _textBottom - _textTop, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
}

// CTutorialController::LoadLayout (1A5D50): the fallen man, cloud with text, buttons and arrows
void TutorialController::loadLayout() {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (!tutorial)
		return;
	// the analytics (CFlurryEventManager::StartLocalTime) is not ported
	static const int clouds[] = { 0, PIC_SC_TUTORIAL_CLOUD_1, PIC_SC_TUTORIAL_CLOUD_2, PIC_SC_TUTORIAL_CLOUD_3, PIC_SC_TUTORIAL_CLOUD_4, PIC_SC_TUTORIAL_CLOUD_5 };
	if (tutorial->_view >= 1 && tutorial->_view <= 5)
		_cloud = _scene->findPictureObjectById(clouds[tutorial->_view], 0);
	if (!_cloud) {
		finish();
		_state = 2;
		return;
	}
	const Vector2 manPos = _man->getPositionF();
	const Vector2 manSize = _man->getSizeF();
	const Vector2 cloudSize = _cloud->getSizeF();
	float cloudY = manPos.y + manSize.y;
	if (tutorial->_view <= 3)
		cloudY -= cloudSize.y;
	cloudY -= 50.0f;
	const float cloudX = tutorial->_isMirror ? (manPos.x + manSize.x) - 50.0f : (manPos.x - cloudSize.x) + 50.0f;
	_cloud->setPos(cloudX, cloudY);
	_cloud->_z = -100;
	_button = nullptr;
	_buttonNo = nullptr;
	float buttonWidth = 0;
	float buttonHeight = 0;
	GuiManager &gui = *_scene->_guiManager;
	int pictureId = 0;
	const char *buttonId = nullptr;
	switch (tutorial->_viewButton) {
	case 2:
		pictureId = PIC_SC_TUTORIAL_BTN_OK;
		buttonId = "BTN_SC_TUTORIAL_OK";
		break;
	case 1:
		pictureId = PIC_SC_TUTORIAL_BTN_CONTINUE;
		buttonId = "BTN_SC_TUTORIAL_CONTINUE";
		break;
	case 3:
		pictureId = PIC_SC_TUTORIAL_BTN_YES;
		break;
	default:
		break;
	}
	if (pictureId) {
		const Vector2 size = _scene->findPictureObjectById(pictureId, 0)->getSizeF();
		buttonWidth = size.x;
		buttonHeight = size.y;
	}
	if (buttonId) {
		_button = gui.getElement(buttonId);
	} else if (tutorial->_viewButton == 3) {
		_button = gui.getElement("BTN_SC_TUTORIAL_YES");
		_buttonNo = gui.getElement("BTN_SC_TUTORIAL_NO");
	}
	const float buttonX = cloudX + (cloudSize.x - buttonWidth) * 0.5f;
	float buttonY = (cloudY + (cloudSize.y - buttonHeight) * 0.5f) + 50.0f;
	if (tutorial->_view == 4)
		buttonY += 20.0f;
	else if (tutorial->_view == 2)
		buttonY -= 10.0f;
	else if (tutorial->_id == "EXTRA_TUTORIAL_USE_DEVICES")
		buttonY += 15.0f;
	else if (tutorial->_id == "TUTORIAL_LAST" || tutorial->_id == "EXTRA_TUTORIAL_SEE_HELP")
		buttonY += 7.0f;
	if (_button) {
		_button->setPos(buttonX, buttonY);
		if (tutorial->_isButton) {
			_button->activate();
			_button->show();
		}
	}
	if (_buttonNo) {
		const float yesX = buttonX - buttonWidth * 0.5f;
		_button->setPos(yesX, buttonY);
		_buttonNo->setPos(yesX + buttonWidth, buttonY);
		_buttonNo->activate();
		_buttonNo->show();
	}
	_text = tutorial->_text;
	_font = g_ngi->getFont("task_dlg_19.fnt");
	_textLeft = cloudX + tutorial->_leftOffset;
	_textTop = cloudY + tutorial->_topOffset;
	_textRight = (cloudX + cloudSize.x) + tutorial->_rightOffset;
	_textBottom = buttonY + tutorial->_bottomOffset;
	for (uint i = 0; i < tutorial->_arrows.size(); i++) {
		const TutorialArrow &arrow = tutorial->getArrowData(i);
		AniObject *ani = nullptr;
		if (arrow.shown) {
			if (!_arrows.empty()) {
				ani = new AniObject(_arrows[0]);
				_scene->addAni(ani, false);
				ani->_copyId = (_arrows.size() + 1) << 16 | (uint16)ani->_id;
			} else {
				ani = _scene->findAniObjectById(ANI_SC_TUTORIAL_ARROW, 0);
			}
		}
		if (ani) {
			ani->setPositionF(arrow.x, arrow.y);
			ani->_rotation = Math::deg2rad((float)arrow.angle);
			ani->startMovement(MV_SC_TUTORIAL_ARROW, 0, -1, false, true);
			_arrows.push_back(ani);
		}
	}
	if (tutorial->_id == "TUTORIAL_MAKE_TASK_BOOT") {
		_arrowTime = 0;
		tutorial->_arrows[0].shown = false;
	}
	// the man rotates now
	_scene->_behaviorController->getAniQueue(ANI_SC_TUTORIAL_BEARDED, QU_SC_TUTORIAL_BEARDED_ROTATE)->_flags &= ~1;
	_scene->_behaviorController->getAniQueue(ANI_SC_TUTORIAL_BEARDED, QU_SC_TUTORIAL_BEARDED_ROTATE_MIRROR)->_flags &= ~1;
	_state = 2;
	// the scripted playthroughs (scripts/ngi_play_actions.sh, `waittut`) tap a second after this line
	debugC(1, kDebugEvents, "TUTORIAL ready: %s", tutorial->_id.c_str());
	debugC(1, kDebugInfo, "INFO t %u TUTORIAL ready %s", g_system->getMillis(), tutorial->_id.c_str());
}

// CTutorialController::AddContinueBtnIfNeed (1A34C0): MAKE_TASK_BOOT shows its arrow after 5 s;
// the MOVE_MAN part (asks the scene's controller whether the touch walks the hero) is not ported
void TutorialController::addContinueBtnIfNeed(float x, float y, int action) {
	if (!_button)
		return;
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (!_button->isVisible()) {
		if (!tutorial)
			return;
		// finger up on the motion graph of the scene below: the man was sent there
		if (tutorial->_id == "TUTORIAL_MOVE_MAN" && action == 3 && g_ngi->_sceneStack.size() == 2) {
			if (sceneBelow()->_motionController->checkPoint(x, y))
				finish();
		}
	} else if (!tutorial) {
		return;
	}
	if (tutorial->_id == "TUTORIAL_MAKE_TASK_BOOT") {
		if (_arrowTime >= 5.0f) {
			tutorial->_arrows[0].shown = true;
			_arrowTime = -1;
		}
		if (!_button->isVisible()) {
			AniObject *boot = g_ngi->getSceneInStack(0)->findAniObjectById(ANI_SC4_BOOT, 0);
			if (action == 3 && boot && boot->hit(x, y)) {
				_arrowTime = -1;
				finish();
			}
		}
	}
}

// CTutorialController::OnGuiEvent (1A3B4C); analytics (CFlurryEventManager) not ported
void TutorialController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;
	if (id == "BTN_SC_TUTORIAL_OK" || id == "BTN_SC_TUTORIAL_CONTINUE") {
		finish();
		return;
	}
	if (id == "BTN_SC_TUTORIAL_NO") {
		Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
		finish();
		if (tutorial)
			tutorial->setState(1);
	}
	if (id == "BTN_SC_TUTORIAL_YES") {
		Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
		finish();
		if (tutorial)
			tutorial->setState(1);
		g_ngi->pushScene(SC_NOTEBOOK);
		static_cast<Notebook *>(g_ngi->getCurrentScene()->_controller.get())->setAutoFoil();
	}
	if (id == "BTN_SKIP") {
		finish();
		g_ngi->_tutorialManager->deactivate();
		inventoryController()->setHelperVisible(false);
		_skipButton->hideAndDeactivate();
		if (!g_ngi->_taskManager->isTaskClosed("FIND_DOMINO_SC3"))
			g_ngi->_taskManager->activateTask("FIND_DOMINO_SC3");
		if (!g_ngi->_taskManager->isTaskClosed("FIND_APPLE_SC4"))
			g_ngi->_taskManager->activateTask("FIND_APPLE_SC4");
	}
}

// CTutorialController::OnMouseLKeyDown (1A5318)
bool TutorialController::onMouseLKeyDown(uint32 id, float x, float y) {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (tutorial && tutorial->_isExtra && _state == 2 && _cloud && _cloud->hit(x, y))
		finish();
	if (!passMouseActions(x, y, 2) || g_ngi->_sceneStack.size() < 2)
		return true;
	return sceneBelow()->onMouseLKeyDown(id, x, y);
}

// CTutorialController::OnMouseLKeyUp (1A53A4); analytics (CFlurryEventManager) not ported
bool TutorialController::onMouseLKeyUp(uint32 id, float x, float y) {
	addContinueBtnIfNeed(x, y, 3);
	if (passMouseActions(x, y, 3) && g_ngi->_sceneStack.size() >= 2)
		return sceneBelow()->onMouseLKeyUp(id, x, y);
	if (!_button)
		return true;
	if (!_button->isVisible())
		return true;
	if (_cloud && _cloud->hit(x, y))
		finish();
	return true;
}

// CTutorialController::OnMouseMove (1A55BC)
bool TutorialController::onMouseMove(uint32 id, float x, float y) {
	if (passMouseActions(x, y, 1) && g_ngi->_sceneStack.size() >= 2)
		return sceneBelow()->onMouseMove(id, x, y);
	return false;
}

// CTutorialController::GetCursorType (1A5608): egg tutorials show the interaction cursor
int TutorialController::getCursorType(float x, float y) {
	Tutorial *tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	if (tutorial) {
		Scene *scene = g_ngi->getSceneInStack(0);
		if (tutorial->_id == "TUTORIAL_DO_EGG" && g_ngi->_inputController->getObject()) {
			AniObject *drawer = scene->findAniObjectById(ANI_DADAYASHIK, 0);
			if (drawer && drawer->hit(x, y))
				return 102;
		}
		if (tutorial->_id == "TUTORIAL_GIVE_EGG" && g_ngi->_inputController->getObject()) {
			AniObject *eater = scene->findAniObjectById(ANI_EGGEATER, 0);
			if (eater && eater->hit(x, y))
				return 102;
		}
	}
	if (!passMouseActions(x, y, 0) || g_ngi->_sceneStack.size() < 2)
		return 0;
	// CScene::GetCursorType of the scene below
	return sceneBelow()->getCursorType(x, y);
}

// CTutorialController::PassMouseActions (1A4854): does the touch go on to the scene below;
// action 0 cursor, 1 move, 2 finger down, 3 finger up (docs/android-tutorial-passmouse.md)
bool TutorialController::passMouseActions(float x, float y, int action) {
	bool pass = false;
	Tutorial *tutorial = nullptr;
	if (_state != 1)
		tutorial = g_ngi->_tutorialManager->findActiveTutorial();
	const Common::String id = tutorial ? tutorial->_id : Common::String();
	if (!tutorial || (tutorial->_isExtra && !tutorial->_isArcade && id != "EXTRA_TUTORIAL_SEE_LIFT" && id != "EXTRA_TUTORIAL_SEE_HELP" && id != "EXTRA_TUTORIAL_SEE_EXTRA_HELP") ||
			id == "TUTORIAL_FIRST" || id == "TUTORIAL_SEE_TASK" || id == "TUTORIAL_USE_TASK" || id == "TUTORIAL_SEE_ALL_TASKS" || id == "TUTORIAL_SEE_EGGEATER" ||
			id == "TUTORIAL_LAST" || id == "TUTORIAL_SEE_INVENTORY" || id == "TUTORIAL_SEE_MAP") {
		// the man still falls, or only the bubble and its button take the touch
		pass = false;
	} else if (id == "TUTORIAL_MOVE_MAN") {
		// no interaction under the finger and the point is on the motion graph of the scene below
		if (g_ngi->_sceneStack.size() >= 2 && !getGameLoaderInteractionController()->findInteractionUnderCursor())
			pass = sceneBelow()->_motionController->checkPoint(x, y);
	} else if (id == "TUTORIAL_USE_TRANSITION") {
		// (the exits of a scene that was not visited are not made yet, see ExitManager::init)
		Exit *exit = g_ngi->_exitManager->find(PIC_SC1_RTRUBA);
		if (exit && exit->hitPicture(x, y) && _state != 3) {
			if (action == 3)
				finish();
			pass = true;
		}
	} else if (id == "TUTORIAL_MAKE_TASK_BOOT") {
		AniObject *boot = g_ngi->getSceneInStack(0)->findAniObjectById(ANI_SC4_BOOT, 0);
		pass = boot && boot->hit(x, y);
	} else if (id == "TUTORIAL_SEE_COMPLETE_TASK") {
		// the bookmarks of the notebook, the scene over the one of the game
		ISceneController *notebook = g_ngi->getSceneInStack(1)->_controller.get();
		if (notebook && static_cast<Notebook *>(notebook)->isBookMarksHit(x, y)) {
			if (action == 3)
				finish();
			pass = true;
		}
	} else if (id == "TUTORIAL_USE_LADDER") {
		Exit *exit = g_ngi->_exitManager->find(PIC_SC3_LADDER);
		if (exit && exit->hitPicture(x, y) && _state != 3) {
			if (action == 3)
				finish();
			pass = true;
		}
	} else if (id == "TUTORIAL_DO_EGG") {
		// the drop finishes the tutorial and is sent on by TransmitCoord, nothing passes here
		if (g_ngi->_inputController->getObject())
			mouseActions(x, y, action, ANI_DADAYASHIK);
	} else if (id == "TUTORIAL_GIVE_EGG") {
		if (g_ngi->_inputController->getObject())
			mouseActions(x, y, action, ANI_EGGEATER);
	} else if (id == "TUTORIAL_USE_CONTINUE_BUTTON") {
		PictureObject *continueButton = g_ngi->getSceneInStack(1)->findPictureObjectById(PIC_MNU_CONTINUE, 0);
		if (continueButton && continueButton->hit(x, y)) {
			if (action == 3)
				finish();
			pass = true;
		}
	} else if (id == "EXTRA_TUTORIAL_SEE_LIFT") {
		VisibleObject *lift = g_ngi->getSceneInStack(0)->findVisibleObject(GD_SC38_LIFT, 0);
		if (lift && static_cast<PictureObject *>(lift)->hit(x, y)) {
			if (action == 3) {
				finish();
				setTransmitCoord(x, y, nullptr);
			}
			pass = true;
		}
	} else if (id == "EXTRA_TUTORIAL_SEE_HELP") {
		// finger down on a foil of the notebook (the scene over the game) finishes
		Notebook *notebook = static_cast<Notebook *>(g_ngi->getSceneInStack(1)->_controller.get());
		if (notebook->isFoilHit(x, y)) {
			if (action == 2)
				finish();
			pass = true;
		}
	} else if (id == "EXTRA_TUTORIAL_SEE_EXTRA_HELP") {
		// CGuiElement::Hit(x, y, 0, 0) of GIVE_HINT in the notebook GUI
		GuiElement *hint = g_ngi->getSceneInStack(1)->_guiManager->getElement("GIVE_HINT");
		if (hint->hit(x, y, 0.0f, 0.0f)) {
			if (action == 2)
				finish();
			pass = true;
		}
	} else if (id == "ARCADE_TUTORIAL_04") {
		pass = mouseActions(x, y, action, PIC_SC4_LADDER);
	} else if (id == "ARCADE_TUTORIAL_06") {
		pass = mouseActions(x, y, action, ANI_NEWBALL);
	} else if (id == "ARCADE_TUTORIAL_08") {
		pass = mouseActions(x, y, action, ANI_BATUTA);
	} else if (id == "ARCADE_TUTORIAL_09") {
		pass = mouseActions(x, y, action, ANI_PLEVATEL);
	} else if (id == "ARCADE_TUTORIAL_11") {
		pass = mouseActions(x, y, action, ANI_KACHELI);
	} else if (id == "ARCADE_TUTORIAL_14") {
		pass = mouseActionsZone(x, y, action, Common::Rect(1100, 480, 1260, 580));
	} else if (id == "ARCADE_TUTORIAL_27") {
		pass = mouseActions(x, y, action, ANI_BITA);
	} else if (id == "ARCADE_TUTORIAL_29") {
		pass = mouseActions(x, y, action, ANI_PORTER);
	} else if (id == "TUTORIAL_USE_MAP") {
		// the picture of scene 3 on the map: finger up leaves the map for scene 3, nothing passes;
		// analytics event (CFlurryEventManager) not ported
		Scene *map = g_ngi->getSceneInStack(1);
		PictureObject *picture = map->findPictureObjectById(PIC_MAP_S03, 0);
		MapWindowController *controller = static_cast<MapWindowController *>(map->_controller.get());
		if (!picture || !picture->visibleHit(x + map->_x, y + map->_y)) {
			controller->setHitObject(nullptr);
		} else if (action == 2) {
			controller->setHitObject(picture);
		} else if (action == 3) {
			g_ngi->popScene();
			g_ngi->_gameLoader->preloadScene(SC_3, TrubaUp); // CGame::SetScene
			g_ngi->_tutorialManager->findTutorial("TUTORIAL_SEE_MAP")->setState(4);
		}
	} else {
		pass = true;
	}
	debugC(2, kDebugEvents, "TutorialController::passMouseActions(%g, %g, %d) = %d (%s, state %d)", x, y, action, pass, id.c_str(), _state);
	return pass;
}

} // End of namespace Fullpipe

} // End of namespace NGI
