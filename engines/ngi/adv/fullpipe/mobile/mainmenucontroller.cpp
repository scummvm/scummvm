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
#include "ngi/debugger.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/mobile/arcadeinterface.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/confirmationdlg.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/exitmanager.h"
#include "ngi/adv/fullpipe/mobile/help.h"
#include "ngi/adv/fullpipe/mobile/hintmanager.h"
#include "ngi/adv/fullpipe/mobile/mainmenucontroller.h"
#include "ngi/adv/fullpipe/mobile/platformservices.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/adv/fullpipe/mobile/map.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/mobile/objhelper.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/adv/fullpipe/mobile/tremble.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace Fullpipe {

namespace {

// CGame::SetScene(sceneId, entranceId)
void setScene(int sceneId, int entranceId) {
	g_ngi->_gameLoader->preloadScene(sceneId, entranceId);
}

// the element of the GUI of the scene (CGuiManager::GetElement of the GUI of the menu)
GuiElement *guiElement(Scene *scene, const char *id) {
	return scene && scene->_guiManager ? scene->_guiManager->getElement(id) : nullptr;
}

// CGame::PushScene of a dialog; the caller sets the mode first (+40 of CConfirmationDlg)
void pushDialog(int sceneId, int mode) {
	if (sceneId == SC_CONFIRMATION) {
		Scene *dialog = g_ngi->findScene(sceneId);
		static_cast<ConfirmationDlg *>(dialog->_controller.get())->setMode(mode);
		g_ngi->pushScene(sceneId);
		return;
	}
	// the only other caller pushes SC_OPTIONS
	g_ngi->pushScene(sceneId);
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

// CMainMenu::RestartGame (19B4F8)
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

	if (!g_ngi->settings().getSaving())
		setSaving(true);
	g_ngi->cleanXml(false);
	if (g_ngi->_stateManager)
		g_ngi->_stateManager->cleanXml(); // SetStartStates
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
	if (g_ngi->_help)
		g_ngi->_help->cleanXml();
	if (g_ngi->_hintManager)
		g_ngi->_hintManager->cleanXml();
	if (g_ngi->_tremble)
		g_ngi->_tremble->cleanXml();
	// CFlurryEventManager::CleanXml: the analytics are not ported
	g_ngi->arcadeInterface().cleanProgress(); // CArcadeInterface::CleanXml (146A2C)

	g_ngi->addScenesInLoadList();
	g_ngi->settings().save(); // CSettings::Save with all scenes in the list
	g_ngi->_loadList.clear(); // CGame::ClearLoadList (FCF8A)
	g_ngi->settings().save();
	setScene(SC_INTRO1, 0);
	if (g_ngi->_objHelperManager)
		g_ngi->_objHelperManager->setObjHelperCount(0);
	if (g_ngi->_inventory && g_ngi->_inventory->_guiManager)
		g_ngi->_inventory->_guiManager->deselectAll();
	g_ngi->settings().setIsCompleted(false);
}

// CMainMenu::EnableDebugMenu (19BCC4)
void MainMenuController::enableDebugMenu() {
	GuiElement *button = guiElement(_scene, "BTN_MNU_DEBUG");
	if (!button) // crash guard (D1552): the original calls the element unchecked
		return;
	if (g_ngi->_gameLoader->_interactionController->_enabled)
		button->showAndActivate();
	else
		button->hideAndDeactivate();
}

// CMainMenu::InitButtons (19BD58)
void MainMenuController::initButtons() {
	GuiElement *button = nullptr;
	const bool v202104 = g_ngi->_gameVersion >= 202104;
	const float gcX = v202104 ? 346.0f : 372.0f;
	const float gcY = g_ngi->_gameVersion >= 201611 ? 493.0f : 492.0f;
	if (g_ngi->settings().getIsFull() || g_ngi->settings().isChapterUnlocked(9)) {
		if ((button = guiElement(_scene, "BTN_MNU_CONTINUE")))
			button->setPos(197, 147);
		if ((button = guiElement(_scene, "BTN_MNU_RESTART")))
			button->setPos(264, 222);
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->setPos(gcX, gcY);
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->showAndActivate();
		if ((button = guiElement(_scene, "BTN_MNU_MAIL")))
			button->hide();
		if ((button = guiElement(_scene, "BTN_MNU_ACHIEVE")))
			button->setPos(242, 297);
		if ((button = guiElement(_scene, "BTN_MNU_GET_FULL")))
			button->hideAndDeactivate();
	} else {
		if ((button = guiElement(_scene, "BTN_MNU_CONTINUE")))
			button->setPos(197, 107);
		if ((button = guiElement(_scene, "BTN_MNU_RESTART")))
			button->setPos(264, 182);
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->setPos(gcX, gcY);
		if ((button = guiElement(_scene, "BTN_MNU_GC")))
			button->showAndActivate();
		if ((button = guiElement(_scene, "BTN_MNU_MAIL")))
			button->hide();
		if ((button = guiElement(_scene, "BTN_MNU_ACHIEVE")))
			button->setPos(242, 257);
		if ((button = guiElement(_scene, "BTN_MNU_GET_FULL")))
			button->showAndActivate();
	}

	// the Facebook button is gone in 202104
	if (!v202104) {
		const bool connected = platformQuery("PP_FB_isConnected");
		if ((button = guiElement(_scene, "BTN_MNU_FACEBOOK"))) {
			if (connected)
				button->deactivate();
			else
				button->activate();
		}
	}
}

// CMainMenu::OnShow (19C07C); analytics and Upsight are not ported
void MainMenuController::onShow() {
	FPGuiController::onShow();
	_field16 = false;
	if (g_ngi->debugger().isCheater())
		enableDebugMenu();
	initButtons();
	_facebookTimer = 0;
	if (g_ngi->_gameVersion >= 202104) {
		// the More games button needs the internet
		const bool online = platformQuery("PP_CheckInternetConnection");
		if (GuiElement *moreGames = guiElement(_scene, "BTN_MNU_MORE_GAMES")) { // crash guard (D2901)
			if (online)
				moreGames->activate();
			else
				moreGames->deactivate();
		}
	}
	_debugSequence.clear();
}

// CMainMenu::OnUpdate (19C850)
void MainMenuController::onUpdate(uint32 elapsed) {
	FPGuiController::onUpdate(elapsed);
	checkTutorial();
	if (g_ngi->_gameVersion < 202104 && _facebookTimer != -1) {
		_facebookTimer += elapsed;
		if (_facebookTimer > 499) {
			_facebookTimer = 0;
			const bool connected = platformQuery("PP_FB_isConnected");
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
	_flags.render(g_ngi->_backgroundSurface, scroll);
	if (g_ngi->_gameVersion < 202104 && _debugSequence.size() == 3) {
		XmlColor green;
		green.r = 0.0f;
		green.b = 0.0f;
		// "The purchases will be cancelled after the restart of the application"
		g_ngi->getFont("dbg.xml")->print(g_ngi->_backgroundSurface, "\xCF\xEE\xF1\xEB\xE5 \xEF\xE5\xF0\xE5\xE7\xE0\xEF\xF3\xF1\xEA\xE0 \xEF\xF0\xE8\xEB\xEE\xE6\xE5\xED\xE8\xFF \xEF\xEE\xEA\xF3\xEF\xEA\xE8 \xE1\xF3\xE4\xF3\xF2 \xEE\xF2\xEC\xE5\xED\xE5\xED\xFB",
			100.0f, 200.0f, 200.0f, 0.0f, BitmapFont::kAlignLeft, BitmapFont::kVerticalTop, green, 0.0f);
	}
}

// CMainMenu::OnRenderBottom (15D5AC)
void MainMenuController::onRenderBottom(Common::Point scroll) {
	if (g_ngi->_gameVersion >= 202104)
		dimScreen(1.0f);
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
		if (param == g_ngi->settings().getUnlockId()) {
			g_ngi->settings().setIsFull(true);
			initButtons();
		} else {
			Scene *notebook = g_ngi->findScene(SC_NOTEBOOK);
			static_cast<Notebook *>(notebook->_controller.get())->onPurchaseCompleted(param, true);
		}
	}
}

// CMainMenu::OnGuiEvent (19B9E4); the platform buttons say "Not implemented"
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
		} else if (id == "BTN_MNU_ACHIEVE" || id == "BTN_MNU_GC" || (g_ngi->_gameVersion >= 201611 && id == "BTN_MNU_AMZN_GC")) {
			// PP_CheckInternetConnection, PP_GC_IsAuthorized, PP_GC_ShowAchievements / PP_GC_Authenticate
			// D126: our own list instead of the Google Play Games overlay
			g_ngi->pushScene(SC_ACHIEVEMENTS);
		} else if (id == "BTN_MNU_OPTIONS") {
			pushDialog(SC_OPTIONS, 0);
		} else if (id == "BTN_MNU_REVIEW") {
			showNotImplemented("Review link (PP_OpenLink)");
		} else if (id == "BTN_MNU_MAIL") {
			showNotImplemented("Mail link (PP_OpenLink)");
		} else if (id == "BTN_MNU_FACEBOOK" && g_ngi->_gameVersion < 202104) {
			if (!platformQuery("PP_FB_isConnected")) {
				showNotImplemented("Facebook login (PP_FB_Login)");
			} else if (GuiElement *button = guiElement(_scene, "BTN_MNU_FACEBOOK")) {
				button->deactivate();
			}
		} else if (id == "BTN_MNU_MORE_GAMES") {
			if (g_ngi->_gameVersion < 202104)
				showNotImplemented("More games (PP_UpsightContent)");
			else if (platformQuery("PP_CheckInternetConnection"))
				showNotImplemented("More games (PP_ShowWebView, CSettings::GetMoreGamesLink)");
		} else if (id == "BTN_MNU_GET_FULL") {
			showNotImplemented("Get the full version (the upsell scene)");
		}
	}

	if (event == "unpress_unactive") {
		if (id == "BTN_MNU_FACEBOOK" && g_ngi->_gameVersion < 202104) {
			if (platformQuery("PP_FB_isConnected")) {
				platformQuery("PP_FB_Logout");
			} else if (GuiElement *button = guiElement(_scene, "BTN_MNU_FACEBOOK")) {
				button->activate();
			}
		} else if (id == "BTN_MNU_GC" || (g_ngi->_gameVersion >= 201611 && id == "BTN_MNU_AMZN_GC")) {
			if (platformQuery("PP_GC_IsAuthorized")) {
				platformQuery("PP_GC_SignOut");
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
	// a flag: the language of the game (D6515)
	const int flag = _flags.hit(x, y);
	if (flag >= 0) {
		if (flag != _flags.current())
			g_ngi->setResourceLocale(LanguageFlags::locale(flag));
		_debugSequence.clear();
		return true;
	}

	// CScene::FindVisibleObject (11FE44) cuts the point to ints
	VisibleObject *object = _scene->getVisObjVHit(static_cast<int>(x), static_cast<int>(y));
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

	if (_debugSequence.size() == 3) {
		if (g_ngi->_gameVersion >= 202104) {
			g_ngi->debugger().switchCheater();
		} else {
			g_ngi->settings().setDebugPurchase(true);
			g_ngi->settings().preSave();
		}
	}
	return true;
}

} // End of namespace Fullpipe

} // End of namespace NGI
