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
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/arcadeinterface.h"
#include "ngi/fullpipe/mobile/catalog.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/mainmenucontroller.h"
#include "ngi/fullpipe/mobile/settings.h"
#include "ngi/fullpipe/mobile/map.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace {

// CSettings::GetIsFull: the settings are not ported, the game counts as the full version
bool settingsIsFull() {
	warnOnce("CSettings::GetIsFull: the settings are not ported (the game counts as the full version)");
	return true;
}

// CSettings::IsChapterUnlocked
bool settingsIsChapterUnlocked(int chapter) {
	warnOnce("CSettings::IsChapterUnlocked: the settings are not ported (no chapter is locked)");
	return true;
}

// CDebugger::IsCheater: the debug class is not ported
bool debuggerIsCheater() {
	warnOnce("CDebugger::IsCheater: the debug class is not ported (the player is not a cheater)");
	return false;
}

// the platform services (PP_FB_isConnected, PP_GC_IsAuthorized ...): none, nothing is connected
bool platformService(const char *name) {
	warnOnce(Common::String::format("%s: the platform services of the Android application are not ported", name).c_str());
	return false;
}

// CGame::SetScene(sceneId, entranceId)
void setScene(int sceneId, int entranceId) {
	g_ngi->_gameLoader->preloadScene(sceneId, entranceId);
}

// the element of the GUI of the scene (CGuiManager::GetElement of the GUI of the menu)
GuiElement *guiElement(Scene *scene, const char *id) {
	return scene && scene->_guiManager ? scene->_guiManager->getElement(id) : nullptr;
}

// CScene::FindVisibleObject (11FE44), CScene::GetVisObjVHit (11FDE0)
GameObject *findVisibleObjectAt(Scene *scene, float x, float y) {
	GameObject *found = nullptr;
	for (PictureObject *picture : scene->_pictureObjects) {
		if ((picture->_flags & 4) && picture->hit((int)x, (int)y) && (!found || picture->_z < found->_z))
			found = picture;
	}
	for (PictureObject *picture : scene->_roamingPictures) {
		if ((picture->_flags & 4) && picture->hit((int)x, (int)y) && (!found || picture->_z < found->_z))
			found = picture;
	}
	for (AniObject *ani : scene->_renderableAnis) {
		if ((ani->_flags & 4) && ani->hit((int)x, (int)y) && (!found || ani->_z < found->_z))
			found = ani;
	}
	return found;
}

// SC_CONFIRMATION (CConfirmationDlg, +40: 1 exits, 2 restarts), options and upsell scenes
void pushDialog(int sceneId, int mode) {
	warnOnce(Common::String::format("CGame::PushScene(%d) (mode %d): the controller of the scene (CConfirmationDlg, CScOptionsController, CUpsellController) is not ported, the scene is not pushed", sceneId, mode).c_str());
}

} // End of anonymous namespace

// CMainMenu::CMainMenu (19AA98)
MainMenuController::MainMenuController(int sceneId) : FPGuiController(sceneId) {
}

// CMainMenu::CleanXml (19A760)
void MainMenuController::cleanXml() {
	_tutorial = "";
}

// CMainMenu::CheckTutorial (19B484)
void MainMenuController::checkTutorial() {
	TutorialManager *manager = g_ngi->_tutorialManager.get();
	if (!manager->isActive() || _tutorial == "UNDEF" || g_ngi->_sceneStack.size() != 2)
		return;
	if (!manager->activateTutorial(_tutorial))
		_tutorial = "UNDEF";
}

// CMainMenu::RestartGame (19B4F8); the settings and the load list are not ported
void MainMenuController::restartGame() {
	ArcadeInterface &arcade = g_ngi->arcadeInterface();
	if (arcade.getState() != ArcadeInterface::kHidden)
		arcade.scrollOut();

	Scene *intro = g_ngi->findScene(SC_INTRO1);
	if (intro)
		intro->message("MSG_RESTART_GAME", "", nullptr);

	while (g_ngi->_sceneStack.size() >= 2) {
		Scene *scene = g_ngi->getSceneInStack(0);
		if (scene) {
			if (scene->_sceneId == SC_NOTEBOOK) {
				if (scene->_controller)
					scene->_controller->onHide();
			} else {
				scene->removeCopies();
				scene->stopAllQueues();
			}
		}
		g_ngi->removeSceneInStack(0);
	}

	setSaving(true); // CBaseSettings::SetSaving(1) when the saving flag (CSettings +28) is 0
	warnOnce("CGame::CleanXml(0): not ported (the load list of the scenes, CInventory::CleanXml, CInteractionController::CleanXml and the CleanXml of the scenes)");
	warnOnce("CStateManager::CleanXml (CStateManager::SetStartStates): not ported");
	if (g_ngi->_exitManager)
		g_ngi->_exitManager->cleanXml();
	if (g_ngi->_taskManager)
		g_ngi->_taskManager->cleanXml();
	if (g_ngi->_tutorialManager)
		g_ngi->_tutorialManager->cleanXml();
	if (g_ngi->_achievementsManager)
		g_ngi->_achievementsManager->cleanXml();
	if (g_ngi->_chapterManager)
		g_ngi->_chapterManager->cleanXml();
	if (g_ngi->_catalogManager)
		g_ngi->_catalogManager->cleanXml();
	if (g_ngi->_map)
		g_ngi->_map->cleanXml();
	warnOnce("CHelp::CleanXml and CHintManager::CleanXml: not hooked here (ported separately)");
	warnOnce("CTremble::CleanXml: not ported");
	// CFlurryEventManager::CleanXml: the analytics are not ported
	g_ngi->arcadeInterface().cleanProgress();

	warnOnce("CGame::AddScenesInLoadList and ClearLoadList: the load list of the scenes is not ported");
	setScene(SC_INTRO1, 0);
	// the two CSettings::Save calls of the original (all scenes, none) are one autosave here
	g_ngi->saveSettings();
	warnOnce("CObjHelperManager::SetObjHelperCount(0): not hooked here (ported separately)");
	if (g_ngi->_inventory && g_ngi->_inventory->_guiManager)
		g_ngi->_inventory->_guiManager->deselectAll();
	g_ngi->settings().setIsCompleted(false);
}

// CMainMenu::EnableDebugMenu (19BCC4)
void MainMenuController::enableDebugMenu() {
	GuiElement *button = guiElement(_scene, "BTN_MNU_DEBUG");
	if (!button)
		return;
	if (g_ngi->_gameLoader->_interactionController->_enabled)
		button->showAndActivate();
	else
		button->hideAndDeactivate();
}

// CMainMenu::InitButtons (19BD58)
void MainMenuController::initButtons() {
	GuiElement *button = nullptr;
	if (settingsIsFull() || settingsIsChapterUnlocked(9)) {
		if ((button = guiElement(_scene, "BTN_MNU_CONTINUE")))
			button->setPos(Common::Point(197, 147));
		if ((button = guiElement(_scene, "BTN_MNU_RESTART")))
			button->setPos(Common::Point(264, 222));
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->setPos(Common::Point(372, 492));
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->showAndActivate();
		if ((button = guiElement(_scene, "BTN_MNU_MAIL")))
			button->hide();
		if ((button = guiElement(_scene, "BTN_MNU_ACHIEVE")))
			button->setPos(Common::Point(242, 297));
		if ((button = guiElement(_scene, "BTN_MNU_GET_FULL")))
			button->hideAndDeactivate();
	} else {
		if ((button = guiElement(_scene, "BTN_MNU_CONTINUE")))
			button->setPos(Common::Point(197, 107));
		if ((button = guiElement(_scene, "BTN_MNU_RESTART")))
			button->setPos(Common::Point(264, 182));
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->setPos(Common::Point(372, 492));
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->showAndActivate();
		if ((button = guiElement(_scene, "BTN_MNU_MAIL")))
			button->hide();
		if ((button = guiElement(_scene, "BTN_MNU_ACHIEVE")))
			button->setPos(Common::Point(242, 257));
		if ((button = guiElement(_scene, "BTN_MNU_GET_FULL")))
			button->showAndActivate();
	}

	const bool connected = platformService("PP_FB_isConnected");
	if ((button = guiElement(_scene, "BTN_MNU_FACEBOOK"))) {
		if (connected)
			button->deactivate();
		else
			button->activate();
	}
}

// CMainMenu::OnShow (19C07C); analytics and Upsight are not ported
void MainMenuController::onShow() {
	FPGuiController::onShow();
	_field16 = false;
	if (debuggerIsCheater())
		enableDebugMenu();
	initButtons();
	_facebookTimer = 0;
	_debugSequence.clear();
}

// CMainMenu::OnUpdate (19C850)
void MainMenuController::onUpdate(uint32 elapsed) {
	FPGuiController::onUpdate(elapsed);
	checkTutorial();
	if (_facebookTimer != -1) {
		_facebookTimer += elapsed;
		if (_facebookTimer > 499) {
			_facebookTimer = 0;
			const bool connected = platformService("PP_FB_isConnected");
			if (GuiElement *button = guiElement(_scene, "BTN_MNU_FACEBOOK")) {
				if (connected)
					button->deactivate();
				else
					button->activate();
			}
		}
	}
}

// CMainMenu::OnRender (19ABCC)
void MainMenuController::onRender(Common::Point scroll) {
	if (_debugSequence.size() == 3)
		warnOnce("CMainMenu::OnRender: CFontController::GetFont(dbg.xml) and CFont::Print are not ported (the text of the debug purchases is not drawn)");
}

// CMainMenu::OnMessage (19C16C)
void MainMenuController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_RESTART_GAME") {
		restartGame();
	} else if (message == "MSG_EXIT") {
		g_ngi->quitGame(); // CGame::ExitGame
	} else if (message == "MSG_SKIP_PURCHASE" || message == "MSG_INIT_BUTTONS") {
		initButtons();
	} else if (message == "PURCHASE_COMPLETED") {
		warnOnce("CSettings::GetUnlockId and SetIsFull: the settings are not ported (no purchase unlocks the full version)");
		const Common::String unlockId; // CSettings::GetUnlockId
		if (param == unlockId) {
			initButtons();
		} else {
			warnOnce("CNotebookController::OnPurchaseCompleted: not ported");
		}
	}
}

// CMainMenu::OnGuiEvent (19B9E4); the platform services are not ported
void MainMenuController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event == "unpress") {
		if (id == "BTN_MNU_DEBUG") {
			setScene(SC_DBGMENU, 0);
		} else if (id == "BTN_MNU_CONTINUE") {
			if (g_ngi->_sceneStack.size() < 2) {
				setScene(SC_1, TrubaLeft_fin);
			} else {
				if (g_ngi->getCurrentScene()->_sceneId == SC_TUTORIAL)
					g_ngi->popScene();
				if (g_ngi->getCurrentScene() == _scene)
					g_ngi->popScene();
			}
		} else if (id == "BTN_MNU_RESTART") {
			pushDialog(SC_CONFIRMATION, 2);
		} else if (id == "BTN_MNU_ACHIEVE" || id == "BTN_MNU_GC") {
						// PP_CheckInternetConnection, PP_GC_IsAuthorized, PP_GC_ShowAchievements / PP_GC_Authenticate
			if (platformService("PP_CheckInternetConnection")) {
				if (platformService("PP_GC_IsAuthorized"))
					platformService("PP_GC_ShowAchievements");
				else
					platformService("PP_GC_Authenticate");
			}
		} else if (id == "BTN_MNU_OPTIONS") {
			pushDialog(SC_OPTIONS, 0);
		} else if (id == "BTN_MNU_REVIEW") {
			platformService("PP_OpenLink (CSettings::GetReviewLink)");
		} else if (id == "BTN_MNU_MAIL") {
			platformService("PP_OpenLink (CSettings::GetMailLink)");
		} else if (id == "BTN_MNU_FACEBOOK") {
			if (!platformService("PP_FB_isConnected")) {
				platformService("PP_FB_Login");
			} else if (GuiElement *button = guiElement(_scene, "BTN_MNU_FACEBOOK")) {
				button->deactivate();
			}
		} else if (id == "BTN_MNU_MORE_GAMES") {
			if (platformService("PP_CheckInternetConnection"))
				platformService("PP_UpsightContent");
		} else if (id == "BTN_MNU_GET_FULL") {
			pushDialog(SC_UPSELL, 0);
		}
	}

	if (event == "unpress_unactive") {
		if (id == "BTN_MNU_FACEBOOK") {
			if (platformService("PP_FB_isConnected")) {
				platformService("PP_FB_Logout");
			} else if (GuiElement *button = guiElement(_scene, "BTN_MNU_FACEBOOK")) {
				button->activate();
			}
		} else if (id == "BTN_MNU_GC") {
			if (platformService("PP_GC_IsAuthorized")) {
				platformService("PP_GC_SignOut");
			} else if (GuiElement *button = guiElement(_scene, "BTN_MNU_GC")) {
				button->activate();
			}
		}
	}
}

// CMainMenu::OnKeyUp (19ACF8)
void MainMenuController::onKeyUp(uint32 key) {
	if (key == 4) // AKEYCODE_BACK
		pushDialog(SC_CONFIRMATION, 1);
}

// CMainMenu::OnMouseLKeyDown (19A6F4)
bool MainMenuController::onMouseLKeyDown(uint32 id, float x, float y) {
	return true;
}

// CMainMenu::OnMouseLKeyUp (19C7C0)
bool MainMenuController::onMouseLKeyUp(uint32 id, float x, float y) {
	GameObject *object = findVisibleObjectAt(_scene, x, y);
	if (!object || (uint)(object->_id - GD_MNU_DEBUG1) > 2) {
		_debugSequence.clear();
		return true;
	}

	if (!_debugSequence.empty()) {
		if (_debugSequence.back() + 1 == object->_id)
			_debugSequence.push_back(_debugSequence.back() + 1);
	} else if (object->_id == GD_MNU_DEBUG1) {
		_debugSequence.push_back(GD_MNU_DEBUG1);
	}

	if (_debugSequence.size() == 3)
		warnOnce("CSettings::SetDebugPurchase and PreSave: the settings are not ported");
	return true;
}

} // End of namespace NGI
