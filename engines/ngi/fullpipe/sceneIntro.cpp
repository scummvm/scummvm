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

#include "ngi/fullpipe/constants.h"
#include "ngi/behavior.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/modal.h"
#include "ngi/statics.h"

namespace NGI {

static GuiElement *skipButton(Scene &scene) {
	return scene._guiManager ? scene._guiManager->getElement(scene._sceneId == SC_INTRO1 ? "BTN_SC_INTRO_SKIP_1" : "BTN_SC_INTRO_SKIP_2") : nullptr;
}

static void sceneIntro_onGuiEvent(Scene &scene, const Common::String &id, const Common::String &event) {
	if (!g_vars->sceneIntro_playing || event != "unpress" || (id != "BTN_SC_INTRO_SKIP_1" && id != "BTN_SC_INTRO_SKIP_2"))
		return;
	debugC(2, kDebugEvents, "Skipping Android intro from scene %d", scene._sceneId);
	for (int sceneId : {SC_INTRO1, SC_INTRO2}) {
		if (GuiElement *button = skipButton(*g_ngi->findScene(sceneId)))
			button->hideAndDeactivate();
	}
	clearGlobalMessageQueueList1();
	for (int sceneId : {SC_INTRO1, SC_INTRO2})
		g_ngi->findScene(sceneId)->stopAllQueues();
	if (scene._soundList)
		scene.stopAllSounds();
	g_ngi->stopAllSounds(Sound::kSpeech);
	sceneIntro_end();
}

void sceneIntro_initGui(Scene &first, Scene &second, int width) {
	first._guiEventHandler = second._guiEventHandler = sceneIntro_onGuiEvent;
	GuiElement *button = skipButton(first);
	if (!button)
		return;
	Common::Point pos(width - button->_size.x, button->_pos.y);
	button->setPos(pos);
	if (GuiElement *other = skipButton(second))
		other->setPos(pos);
}

void sceneIntro_initMan(Scene &scene) {
	g_vars->sceneIntro_aniin1man = scene.findAniObjectById(ANI_IN1MAN, -1);
	g_vars->sceneIntro_needSleep = true;
	g_vars->sceneIntro_needGetup = false;
	g_vars->sceneIntro_playing = true;
	g_ngi->_fader.startFade(1025, 0, 0);
}

static bool sceneIntro_updateMan() {
	AniObject *man = g_vars->sceneIntro_aniin1man;
	if (!man || man->_movement || !man->_statics || man->_statics->_staticsId != ST_IN1MAN_SLEEP)
		return false;

	if (g_vars->sceneIntro_needSleep)
		return man->startMovement(MV_IN1MAN_SLEEP, 0, -1);
	if (g_vars->sceneIntro_needGetup) {
		g_vars->sceneIntro_needGetup = false;
		return runQueue(QU_INTR_GETUPMAN, 0);
	}
	return false;
}

bool sceneIntro_updateAndroid(uint32 elapsed, byte &brightness) {
	if (!g_vars->sceneIntro_playing)
		return false;

	// D08: CScIntoController::OnUpdate / OnRender run the fader; brightness = opposite of its alpha
	Fader &fader = g_ngi->_fader;
	if (fader.getState() != Fader::kIdle) {
		fader.onUpdate(elapsed);
		const byte level = fader.getState() == Fader::kIdle ? 255 : CLIP<int>((int)(255.0f * (1.0f - fader.getAlpha())), 0, 255);
		const bool changed = brightness != level;
		brightness = level;
		if (fader.getState() == Fader::kIdle) {
			if (GuiElement *button = skipButton(*g_ngi->_currentScene))
				button->showAndActivate();
			runQueue(QU_INTR_STARTINTRO, 0);
		}
		return changed;
	}

	return sceneIntro_updateMan();
}

int sceneIntro_updateCursor() {
	g_ngi->_cursorId = 0;

	return 0;
}

void sceneIntro_initScene(Scene *sc) {
	g_ngi->_gameLoader->loadScene(SC_INTRO2);

	sceneIntro_initMan(*sc);
	g_vars->sceneIntro_needBlackout = false;

	if (g_ngi->_recordEvents || g_ngi->_inputArFlag)
		g_vars->sceneIntro_skipIntro = false;

	g_ngi->_modalObject = new ModalIntro;
}

void sceneHandlerIntro_part1() {
	g_ngi->_currentScene = g_ngi->findScene(SC_INTRO1);
	runQueue(QU_INTR_FINISH, 0);
}

void sceneHandlerIntro_part2() {
	g_ngi->_currentScene = g_ngi->findScene(SC_INTRO2);
	runQueue(QU_IN2_DO, 0);
	if (g_ngi->isAndroidFullPipe()) {
		if (GuiElement *button = skipButton(*g_ngi->_currentScene))
			button->showAndActivate();
	}
}

void sceneIntro_end() {
	if (g_vars->sceneIntro_playing && g_ngi->isAndroidFullPipe()) {
		g_ngi->_gameLoader->preloadScene(SC_1, TrubaLeft);
		g_ngi->_chapterManager->showChapterDialog("CHAPTER_1", true);
	}
	g_vars->sceneIntro_playing = false;
}

int sceneHandlerIntro(Command *ex) {
	if (ex->_cmd != kCmdMessage)
		return 0;

	if (g_ngi->isAndroidFullPipe() && !ex->_messageName.empty()) {
		debugC(3, kDebugEvents, "Android intro message %s", ex->_messageName.c_str());
		if (ex->_messageName == "MSG_ENABLE_BHV_SOUND") {
			if (g_ngi->_currentScene->_behaviorController)
				g_ngi->_currentScene->_behaviorController->enableAllMusic();
			return 0;
		}
	}

	switch (ex->_messageNum) {
	case MSG_INTR_ENDINTRO:
		sceneIntro_end();
		return 0;

	case MSG_INTR_SWITCHTO1:
		sceneHandlerIntro_part1();
		return 0;

	case MSG_INTR_GETUPMAN:
		g_vars->sceneIntro_needSleep = 0;
		g_vars->sceneIntro_needGetup = 1;
		return 0;

	case MSG_INTR_SWITCHTO2:
		sceneHandlerIntro_part2();
		return 0;

	case kMsgUpdate:
		// fall through
		break;

	default:
		return 0;
	}

	sceneIntro_updateMan();

	g_ngi->startSceneTrack();

	return 0;
}

} // End of namespace NGI
