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

#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"

#include "ngi/modal.h"

#include "audio/mixer.h"

namespace NGI {

void sceneFinal_initScene() {
	g_ngi->_gameLoader->loadScene(SC_FINAL2);
	g_ngi->findScene(SC_FINAL2)->setPictureObjectsFlag4();
	g_ngi->_gameLoader->loadScene(SC_FINAL3);
	g_ngi->findScene(SC_FINAL3)->setPictureObjectsFlag4();
	g_ngi->_gameLoader->loadScene(SC_FINAL4);
	g_ngi->findScene(SC_FINAL4)->setPictureObjectsFlag4();

	if (g_ngi->usesXMLProject()) {
		warning("STUB/untested: the inventory is not slid in for the final scenes (CInventory has no slide)");
	} else {
		getGameLoaderInventory()->setIsLocked(false);
		getGameLoaderInventory()->slideIn();
	}

	g_ngi->_updateFlag = false;
	g_ngi->_flgCanOpenMap = false;

	g_vars->sceneFinal_var01 = 0;
	g_vars->sceneFinal_var02 = 0;
	g_vars->sceneFinal_var03 = 0;
	g_vars->sceneFinal_trackHasStarted = false;
}

int sceneFinal_updateCursor() {
	if (g_vars->sceneFinal_var01)
		g_ngi->_cursorId = 0;
	else
		g_ngi->updateCursorCommon();

	return g_ngi->_cursorId;
}

void sceneHandlerFinal_endFinal() {
	g_vars->sceneFinal_var01 = 0;
}

void sceneHandlerFinal_startMusic(const char *track) {
	g_ngi->startSoundStream1(track);
	g_vars->sceneFinal_trackHasStarted = true;
}

void sceneHandlerFinal_goto4() {
	g_ngi->_currentScene = g_ngi->findScene(SC_FINAL4);

	g_ngi->_gameLoader->loadScene(SC_FINAL4);

	runQueue(QU_FN4_DOFINAL, 1);
}

void sceneHandlerFinal_goto3() {
	g_ngi->_currentScene = g_ngi->findScene(SC_FINAL3);

	runQueue(QU_FN3_DOFINAL, 1);
}

void sceneHandlerFinal_goto2() {
	g_ngi->_currentScene = g_ngi->findScene(SC_FINAL2);

	runQueue(QU_FN2_DOFINAL, 1);
}

void sceneHandlerFinal_startFinal() {
	g_vars->sceneFinal_var01 = 1;

	getCurrSceneSc2MotionController()->deactivate();
	getGameLoaderInteractionController()->disable();

	g_ngi->_aniMan2 = nullptr;

	g_ngi->_aniMan->_flags &= 0xFFFB;

	runQueue(QU_FIN1_TAKECOIN, 1);

	g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_FINAL1"), "MUSIC2", 1);

	g_ngi->_modalObject = new ModalFinal;
}

void sceneHandlerFinal_fallCoin() {
	AniObject *coin = g_ngi->_currentScene->findAniObjectById(ANI_FIN_COIN, -1);

	if (!coin->currMovement()) {
		if (!coin->currStatics() || coin->currStatics()->_staticsId != ST_FCN_NORM)
			runQueue(QU_FIN1_FALLCOIN, 1);
	}
}

void updateMusic() {
	if (g_vars->sceneFinal_trackHasStarted && !g_ngi->_mixer->isSoundHandleActive(g_ngi->_soundStream1)) {
		sceneHandlerFinal_startMusic("track16.ogg");
	}
}

int sceneHandlerFinal(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_FIN_ENDFINAL:
		sceneHandlerFinal_endFinal();
		break;

	case MSG_FN4_STARTMUSIC:
		sceneHandlerFinal_startMusic("track16.ogg");
		break;

	case MSG_FIN_GOTO4:
		sceneHandlerFinal_goto4();

		g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_FINAL1"), "MUSIC3", 1);
		break;

	case MSG_FIN_GOTO3:
		sceneHandlerFinal_goto3();
		break;

	case MSG_FIN_GOTO2:
		sceneHandlerFinal_goto2();
		break;

	case MSG_FIN_STARTFINAL:
		sceneHandlerFinal_startFinal();
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			g_vars->sceneFinal_var03 = g_ngi->_aniMan2->pivotX();

			if (g_vars->sceneFinal_var03 < 450 && g_vars->sceneFinal_var02 >= 450 )
				sceneHandlerFinal_fallCoin();

			g_vars->sceneFinal_var02 = g_vars->sceneFinal_var03;
		}

		g_ngi->_behaviorManager->update();

		g_ngi->startSceneTrack();

		break;

	default:
		break;
	}

	updateMusic();

	return 0;
}

} // End of namespace NGI
