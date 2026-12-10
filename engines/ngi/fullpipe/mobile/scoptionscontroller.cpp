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
#include "ngi/guimanager.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/notebook.h"
#include "ngi/fullpipe/mobile/scoptionscontroller.h"
#include "ngi/fullpipe/mobile/settings.h"

namespace NGI {

// CScOptionsController::CScOptionsController (19C954)
ScOptionsController::ScOptionsController(int sceneId) : FPGuiController(sceneId) {
}

// CScOptionsController::OnShow (19CDBC)
void ScOptionsController::onShow() {
	FPGuiController::onShow();
	_timer = -1;
	GuiManager *gui = _scene->_guiManager.get();
	_soundSlider = static_cast<GuiSlider *>(gui->getElement("SLIDER_OPT_SOUND"));
	_musicSlider = static_cast<GuiSlider *>(gui->getElement("SLIDER_OPT_MUSIC"));
	_checkbox = static_cast<GuiCheckbox *>(gui->getElement("CHECK_OPT_CHECK"));
	_soundSlider->setPowPos(10.0f, (float)g_ngi->getSoundSetting() / 100.0f);
	_musicSlider->setPowPos(10.0f, (float)g_ngi->getMusicSetting() / 100.0f);
	_checkbox->setChecked(g_ngi->settings().getSendNotif());
	_scene->findPictureObjectById(PIC_OPT_BGR, 0)->_flags |= 4;
	_scene->findPictureObjectById(PIC_OPT_BGR_IOS, 0)->_flags &= ~4;
	gui->getElement("BTN_SC_OPT_RESTORE")->hideAndDeactivate();
	debugC(1, kDebugInfo, "INFO t %u OPTIONS shown: sound %d music %d notifications %d", g_system->getMillis(), g_ngi->getSoundSetting(), g_ngi->getMusicSetting(),
		g_ngi->settings().getSendNotif());
}

// CScOptionsController::OnHide (19C8EC)
void ScOptionsController::onHide() {
	_timer = -1;
}

// CScOptionsController::OnUpdate (19CF0C): the volume follows a pressed slider every half second
void ScOptionsController::onUpdate(uint32 elapsed) {
	FPGuiController::onUpdate(elapsed);
	if (_timer != -1) {
		_timer += elapsed;
		if (_timer > 499) {
			_timer = 0;
			g_ngi->_soundManager.attenuate();
		}
	}
}

// CScOptionsController::OnRenderBottom (19CD14)
void ScOptionsController::onRenderBottom(Common::Point scroll) {
	dimScreen(0.4f);
}

// CScOptionsController::OnMessage (19C984)
void ScOptionsController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message != "PURCHASE_COMPLETED")
		return;
	warnOnce("STUB/untested: CScOptionsController::OnMessage PURCHASE_COMPLETED is never sent (no store)");
	if (param == g_ngi->settings().getUnlockId()) {
		g_ngi->settings().setIsFull(true);
		g_ngi->findScene(SC_MAINMENU)->message(message, param, nullptr);
		g_ngi->getSceneInStack(0)->message("MSG_COMPLTEUPSELL", "", nullptr);
		g_ngi->popScene();
	} else {
		Scene *notebook = g_ngi->findScene(SC_NOTEBOOK);
		static_cast<Notebook *>(notebook->_controller.get())->onPurchaseCompleted(param, true);
	}
}

// CScOptionsController::OnGuiEvent (19CA9C)
void ScOptionsController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event == "unpress") {
		if (id == "BTN_OPT_CLOSE") {
			g_ngi->popScene();
		} else if (id == "BTN_OPT_CREDITS") {
			g_ngi->pushScene(SC_TITLES);
		} else if (id == "SLIDER_OPT_SOUND") {
			_timer = -1;
			g_ngi->setSoundSetting((int)(float)((double)_soundSlider->getPowPos(10.0f) * 100.0));
			g_ngi->_soundManager.attenuate();
			debugC(1, kDebugInfo, "INFO t %u OPTIONS sound %d music %d", g_system->getMillis(), g_ngi->getSoundSetting(), g_ngi->getMusicSetting());
		} else if (id == "SLIDER_OPT_MUSIC") {
			_timer = -1;
			g_ngi->setMusicSetting((int)(float)((double)_musicSlider->getPowPos(10.0f) * 100.0));
			g_ngi->_soundManager.attenuate();
			if (g_ngi->_sceneStack.size() >= 2)
				g_ngi->getSceneInStack(0)->message("MSG_MUSIC_VOL_CHANGED", "", nullptr);
			debugC(1, kDebugInfo, "INFO t %u OPTIONS sound %d music %d", g_system->getMillis(), g_ngi->getSoundSetting(), g_ngi->getMusicSetting());
		} else if (id == "CHECK_OPT_CHECK") {
			g_ngi->settings().setSendNotif(!g_ngi->settings().getSendNotif());
			debugC(1, kDebugInfo, "INFO t %u OPTIONS notifications %d", g_system->getMillis(), g_ngi->settings().getSendNotif());
		} else if (id == "BTN_SC_OPT_RESTORE") {
			warnOnce("PP_storeRestorePurchases: the store of the Android application is not ported");
		}
	} else if (event == "press") {
		if (id == "SLIDER_OPT_SOUND" || id == "SLIDER_OPT_MUSIC")
			_timer = 0;
	} else if (event == "slider_move") {
		if (id == "SLIDER_OPT_SOUND")
			g_ngi->setSoundSetting((int)(float)((double)_soundSlider->getPowPos(10.0f) * 100.0));
		else if (id == "SLIDER_OPT_MUSIC")
			g_ngi->setMusicSetting((int)(float)((double)_musicSlider->getPowPos(10.0f) * 100.0));
	}
}

// CScOptionsController::OnMouseLKeyDown (19C8D8): the click stays in the dialog
bool ScOptionsController::onMouseLKeyDown(uint32 id, float x, float y) {
	return true;
}

// CScOptionsController::OnMouseLKeyUp (19C8DC)
bool ScOptionsController::onMouseLKeyUp(uint32 id, float x, float y) {
	return true;
}

// CScOptionsController::OnMouseRKeyDown (19C8E0)
bool ScOptionsController::onMouseRKeyDown(uint32 id, float x, float y) {
	return true;
}

// CScOptionsController::OnMouseRKeyUp (19C8E4)
bool ScOptionsController::onMouseRKeyUp(uint32 id, float x, float y) {
	return true;
}

} // End of namespace NGI
