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
#include "ngi/interaction.h"
#include "ngi/motion.h"
#include "ngi/preloadmanager.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/scfinalcontroller.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"

namespace NGI {

namespace Fullpipe {

// CScFinalController::CScFinalController (1982EC)
ScFinalController::ScFinalController(int sceneId) : FPController(sceneId) {
}

// CScFinalController::DoFallCoin (198324)
void ScFinalController::doFallCoin() {
	AniObject *coin = _scene->findAniObjectById(ANI_FIN_COIN, 0);
	if (!coin->currMovement() && coin->getStaticsId() != ST_FCN_NORM)
		_scene->runQueue(QU_FIN1_FALLCOIN, 2);
}

// CScFinalController::DoEndFinal (198360)
void ScFinalController::doEndFinal() {
	_state = 1;
}

// CScFinalController::DoSwitchTo2 (1983CC)
void ScFinalController::doSwitchTo2() {
	g_ngi->_gameLoader->preloadScene(SC_FINAL2, 0); // CGame::SetScene
}

// CScFinalController::DoSwitchTo3 (1983E0)
void ScFinalController::doSwitchTo3() {
	g_ngi->_gameLoader->preloadScene(SC_FINAL3, 0);
}

// CScFinalController::DoSwitchTo4 (1983F4)
void ScFinalController::doSwitchTo4() {
	g_ngi->_gameLoader->preloadScene(SC_FINAL4, 0);
}

// CScFinalController::DoStartFinal (19844C)
void ScFinalController::doStartFinal() {
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->_enabled = false;
	_follow = nullptr;
	hero()->_flags &= ~4;
	_scene->runQueueWithAni(QU_FIN1_TAKECOIN, hero(), 2);
	_scene->_behaviorController->disableAllMusic();
	enableSound(SND_MUS_17, true);
	_state = 0;
}

// CScFinalController::OnShow (19849C)
void ScFinalController::onShow() {
	FPController::onShow();
	getGameLoaderInteractionController()->_enabled = false;
	_scene->_motionController->deactivate();
	g_ngi->_chapterManager->setActiveChapter(12);
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_lastCoinX = 0;
	_coinX = 0;

	switch (_scene->_sceneId) {
	case SC_FINAL1:
		_state = -1;
		g_ngi->_preloadManager->unloadScene(SC_INV);
		break;
	case SC_FINAL2:
		_state = 0;
		if (!_scene->_currentEntranceId)
			_scene->runQueue(QU_FN2_DOFINAL, 2);
		break;
	case SC_FINAL3:
		_state = 0;
		if (!_scene->_currentEntranceId)
			_scene->runQueue(QU_FN3_DOFINAL, 2);
		break;
	case SC_FINAL4:
		_state = 0;
		if (!_scene->_currentEntranceId) {
			if (g_ngi->settings().getIsCompleted()) {
				warnOnce("CScFinalController::OnShow: the replay of a finished game (SetScene and DoSetScene inside OnShow) is not played");
				_state = -1;
				g_ngi->_preloadManager->loadScene(SC_INV);
				g_ngi->_gameLoader->preloadScene(SC_MAINMENU, 0);
				doSetScene();
				Chapter *chapter = g_ngi->_chapterManager->findChapter("CHAPTER_FINAL");
				chapter->_countShow = 0;
				chapter->_isStart = false;
				g_ngi->_chapterManager->showChapterDialog("CHAPTER_FINAL", true);
				return;
			}
			_scene->runQueue(QU_FN4_DOFINAL, 2);
			if (_scene->_behaviorController)
				_scene->_behaviorController->disableAllMusic();
			g_ngi->_soundManager.stopAllSoundsByFlag(2);
			g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_HELPLESS_FINISH", 100, "UNDEF");
			g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_FINISH", 100, "UNDEF");
		}
		break;
	default:
		break;
	}
	g_ngi->_fader.setFadeParams(0, 0.0f, 0, 0, 0);
}

// CScFinalController::OnUpdate (19872C)
void ScFinalController::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (_follow) {
		_coinX = (int)_follow->getCenterF().x;
		if (_coinX <= 449 && _lastCoinX > 449)
			doFallCoin();
		_lastCoinX = _coinX;
	}

	Fader &fader = g_ngi->_fader;
	fader.onUpdate(elapsed);
	if (fader.getState() != Fader::kIdle)
		return;
	if (_state == 1) {
		fader.startFade(0, 0, 1000);
		fader.setAlpha(0.0f);
		fader.setState(Fader::kFadeIn);
		_state = 2;
	} else if (_state == 2) {
		_state = -1;
		g_ngi->settings().setIsCompleted(true);
		g_ngi->_preloadManager->loadScene(SC_INV);
		g_ngi->_gameLoader->preloadScene(SC_MAINMENU, 0);
		doSetScene();
		g_ngi->_chapterManager->showChapterDialog("CHAPTER_FINAL", true);
	}
}

// CScFinalController::OnMouseLKeyUp (19882C)
bool ScFinalController::onMouseLKeyUp(uint32 id, float x, float y) {
	if (_scene->_sceneId == SC_FINAL1)
		return FPController::onMouseLKeyUp(id, x, y);
	return false;
}

// CScFinalController::OnMouseLKeyDown (198848)
bool ScFinalController::onMouseLKeyDown(uint32 id, float x, float y) {
	if (_scene->_sceneId == SC_FINAL1)
		return FPController::onMouseLKeyDown(id, x, y);
	return false;
}

// CScFinalController::OnRender (198864)
void ScFinalController::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	g_ngi->_fader.onRender();
}

// CScFinalController::OnMessage (19887C)
void ScFinalController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_FIN_ACTIVATE") {
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->_enabled = true;
	} else if (message == "MSG_FIN_GOTO2") {
		doSwitchTo2();
	} else if (message == "MSG_FIN_GOTO3") {
		doSwitchTo3();
	} else if (message == "MSG_FIN_GOTO4") {
		doSwitchTo4();
		if (_scene->_behaviorController)
			_scene->_behaviorController->disableAllMusic();
		g_ngi->_soundManager.stopAllSoundsByFlag(2);
	} else if (message == "MSG_FIN_STARTFINAL") {
		doStartFinal();
	} else if (message == "MSG_FIN_ENDFINAL") {
		doEndFinal();
	} else if (message == "MSG_SOUND_FIN_032") {
		g_ngi->playSound(SND_FIN_032, 1);
	} else if (message == "MSG_FN4_STARTMUSIC") {
		g_ngi->playSound(SND_MUS_16, 1);
	} else if (message == "MSG_FN3_SHOWHMR") {
		_scene->findAniObjectById(ANI_FN3_HAND3, 0)->startMovement(MV_FNHND3_SHOWHMR, 0, -1);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CScFinalController::GetCursorType (198A18)
int ScFinalController::getCursorType(float x, float y) {
	if (_state < 0)
		return FPController::getCursorType(x, y);
	return 6;
}

} // End of namespace Fullpipe

} // End of namespace NGI
