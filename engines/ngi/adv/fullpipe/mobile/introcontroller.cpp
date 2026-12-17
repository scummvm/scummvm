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
#include "ngi/fader.h"
#include "ngi/gameloader.h"
#include "ngi/guimanager.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/soundmanager.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/introcontroller.h"

namespace NGI {

namespace Fullpipe {

namespace {

// the bits of +232
const uint32 kStateTapToEnd = 1;
const uint32 kStateWaitSound = 4;
const uint32 kStateStart = 8;
const uint32 kStateRunning = 0x10;
const uint32 kStateEnd = 0x20;
const uint32 kStateTapToEnd2 = 0x40;

GuiElement *skipButton(int sceneId, const char *id) {
	Scene *scene = g_ngi->findScene(sceneId);
	return scene && scene->_guiManager ? scene->_guiManager->getElement(id) : nullptr;
}

} // End of anonymous namespace

// CScIntoController::CScIntoController (198BB4)
ScIntroController::ScIntroController(int sceneId) : FPController(sceneId) {
}

// CScIntoController::OnShow (19921C)
void ScIntroController::onShow() {
	if (_stage != 2 && _scene->_sceneId == SC_INTRO1)
		_scene->cleanXml();

	Scene *first = g_ngi->findScene(SC_INTRO1);
	_man = first->findAniObjectById(ANI_IN1MAN, 0);
	_titlePicture = first->findPictureObjectById(PIC_IN1_GAMETITLE, 0);
	if (_state == 0 && _scene->_sceneId == SC_INTRO1) {
		_titlePicture->_flags &= ~4;
		_state = kStateStart;
		_restart = false;
		g_ngi->_fader.startFade(1025, 0, 0);
		// CFlurryEventManager::StartLocalTime: the analytics are not ported
	}
	_needSleep = true;
	_needGetup = false;

	// the skip buttons at the right edge of the screen (CRender +8, +24, +36)
	GuiElement *button = skipButton(SC_INTRO1, "BTN_SC_INTRO_SKIP_1");
	const float x = (g_ngi->_render._marginX + g_ngi->_render._offsetX) + static_cast<float>(g_ngi->gameWidth()) - button->getSize().x;
	button->setPos(x, button->getXY().y);
	skipButton(SC_INTRO2, "BTN_SC_INTRO_SKIP_2")->setPos(x, button->getXY().y);
}

// CScIntoController::OnUpdate (19938C)
void ScIntroController::onUpdate(uint32 elapsed) {
	Fader &fader = g_ngi->_fader;
	fader.onUpdate(elapsed);
	if (fader.getState() != Fader::kIdle) {
		if (fader.getState() == Fader::kWait && (_state & kStateWaitSound) && _playSound) {
			g_ngi->_soundManager.play(SND_INTR_019, 0, -1.0f, -1.0f, 0);
			_playSound = false;
		}
		return;
	}

	if (_state & kStateTapToEnd2) {
		doEndIntro();
	} else if (_state & kStateTapToEnd) {
		fader.startFade(1025, 4150, 1025);
		_field216->_flags &= ~4;
		_titlePicture->_flags |= 4;
		_state = (_state & ~5u) | kStateWaitSound;
		_playSound = true;
	} else if (_state & kStateWaitSound) {
		fader.startFade(1025, 0, 0);
		_titlePicture->_flags &= ~4;
		_state = (_state & ~0xCu) | kStateStart;
		// CFlurryEventManager::StartLocalTime: the analytics are not ported
	} else if (_state & kStateEnd) {
		doEndIntro();
	} else if (_state & kStateStart) {
		skipButton(_scene->_sceneId, "BTN_SC_INTRO_SKIP_1")->showAndActivate();
		_scene->runQueue(QU_INTR_STARTINTRO, 2);
		_state = (_state & ~0x18u) | kStateRunning;
		g_ngi->findScene(SC_INTRO2)->message("MSG_SETFLIC_WAIT", "", nullptr);
		if (_scene->_sceneId == SC_INTRO1)
			_stage = 1;
	} else if (_state & kStateRunning) {
		if (_needSleep) {
			if (!_man->currMovement() && _man->getStaticsId() == ST_IN1MAN_SLEEP)
				_man->startMovement(MV_IN1MAN_SLEEP, 0, -1);
		} else if (_needGetup && !_man->currMovement() && _man->getStaticsId() == ST_IN1MAN_SLEEP) {
			_needGetup = false;
			_scene->runQueue(QU_INTR_GETUPMAN, 4);
		}
	}
}

// CScIntoController::OnRender (198D98)
void ScIntroController::onRender(Common::Point scroll) {
	g_ngi->_fader.onRender();
}

// CScIntoController::OnRenderBottom (15ADCC)
void ScIntroController::onRenderBottom(Common::Point scroll) {
	if (g_ngi->_gameVersion >= 202104)
		dimScreen(1.0f);
}

// CScIntoController::OnMessage (19971C)
void ScIntroController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_INTR_SWITCHTO2") {
		doSwitchTo2();
	} else if (message == "MSG_INTR_SWITCHTO1") {
		doSwitchTo1();
	} else if (message == "MSG_INTR_ENDINTRO") {
		g_ngi->_chapterManager->showChapterDialog("CHAPTER_1", true);
		_state = (_state & ~0x30u) | kStateEnd;
	} else if (message == "MSG_INTR_GETUPMAN") {
		_needSleep = false;
		_needGetup = true;
	} else if (message == "MSG_ENABLE_BHV_SOUND") {
		_scene->_behaviorController->enableAllMusic();
	} else if (message == "MSG_RESTART_GAME") {
		_restart = true;
		_state = 0;
	} else if (message == "MSG_SET_STAGE_2") {
		_stage = 2;
	} else if (message == "MSG_SETFLIC_WAIT") {
		_state = kStateRunning;
	} else if (message == "MSG_DO_END_INTRO") {
		_state = 0;
		_stage = 0;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CScIntoController::OnGuiEvent (1995EC)
void ScIntroController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if ((id == "BTN_SC_INTRO_SKIP_1" || id == "BTN_SC_INTRO_SKIP_2") && event == "unpress") {
		tryEndIntro();
		skipButton(SC_INTRO1, "BTN_SC_INTRO_SKIP_1")->hideAndDeactivate();
		skipButton(SC_INTRO2, "BTN_SC_INTRO_SKIP_2")->hideAndDeactivate();
	}
}

// CScIntoController::OnKeyUp (198EE4)
void ScIntroController::onKeyUp(uint32 key) {
	if ((key & 0xFFFFFF7F) == 4)
		tryEndIntro();
}

// CScIntoController::OnMouseLKeyUpTop (198EF4)
bool ScIntroController::onMouseLKeyUpTop(uint32 id, float x, float y) {
	if (_state == kStateTapToEnd || _state == kStateWaitSound || _state == kStateTapToEnd2) {
		tryEndIntro();
		return true;
	}
	return false;
}

// CScIntoController::DoSwitchTo2 (1996A0)
void ScIntroController::doSwitchTo2() {
	g_ngi->_gameLoader->preloadScene(SC_INTRO2, 0); // CGame::SetScene
	Scene *second = g_ngi->findScene(SC_INTRO2);
	second->runQueue(QU_IN2_DO, 4);
	skipButton(SC_INTRO2, "BTN_SC_INTRO_SKIP_2")->showAndActivate();
}

// CScIntoController::DoSwitchTo1 (198D1C)
void ScIntroController::doSwitchTo1() {
	g_ngi->_gameLoader->preloadScene(SC_INTRO1, 0);
	Scene *first = g_ngi->findScene(SC_INTRO1);
	first->message("MSG_SET_STAGE_2", "", nullptr);
	first->runQueue(QU_INTR_FINISH, 4);
}

// CScIntoController::TryEndIntro (198DAC)
void ScIntroController::tryEndIntro() {
	Fader &fader = g_ngi->_fader;
	if (_state & kStateTapToEnd) {
		fader.startFade(1025, 4150, 1025);
		_field216->_flags &= ~4;
		_titlePicture->_flags |= 4;
		_state = (_state & ~5u) | kStateWaitSound;
		_playSound = true;
	} else if (_state & kStateWaitSound) {
		fader.startFade(1025, 0, 0);
		_titlePicture->_flags &= ~4;
		_state = (_state & ~0xCu) | kStateStart;
		// CFlurryEventManager::StartLocalTime: the analytics are not ported
	} else if (_state & kStateEnd) {
		doEndIntro();
	} else if (_state & (kStateStart | kStateRunning)) {
		_state &= ~(kStateStart | kStateRunning);
		_state |= kStateEnd;
		g_ngi->_chapterManager->showChapterDialog("CHAPTER_1", true);
		// CFlurryEventManager::Event("1st_run_press_video"): the analytics are not ported
	}
}

// CScIntoController::DoEndIntro (198C48)
void ScIntroController::doEndIntro() {
	_state = 0;
	_stage = 0;
	if (g_ngi->_sceneStack.size() == 1) {
		Scene *first = g_ngi->findScene(SC_INTRO1);
		if (_scene->_sceneId == SC_INTRO2) {
			g_ngi->_gameLoader->preloadScene(SC_INTRO1, 0);
			first->message("MSG_DO_END_INTRO", "", nullptr);
		}
		MessageQueue *queue = first->findMessageQueue(QU_INTR_STARTINTRO);
		if (queue && queue->_curIndex != -1)
			queue->stop(false);
		g_ngi->_gameLoader->preloadScene(SC_1, TrubaLeft);
	} else {
		g_ngi->popScene();
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI
