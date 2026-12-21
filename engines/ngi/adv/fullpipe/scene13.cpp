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

#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"


namespace NGI {

namespace Fullpipe {

void scene13_whirlgigCallback(int *phase) {
	// Do nothing
}

void scene13_initScene(Scene *sc) {
	g_vars->scene13_whirlgig = sc->findAniObjectByCopy(ANI_WHIRLGIG_13);
	g_vars->scene13_guard = sc->findAniObjectByCopy(ANI_STOROZH);
	g_vars->scene13_handleR = sc->findAniObjectByCopy(ANI_HANDLE_R);
	g_vars->scene13_handleL = sc->findAniObjectByCopy(ANI_HANDLE_L);
	g_vars->scene13_bridge = sc->findAniObjectByCopy(ANI_BRIDGE);
	g_vars->scene13_guardDirection = true;

	MovGraphLink *lnk = getSc2MctlCompoundBySceneId(sc->_sceneId)->getGraphLink(sO_Bridge);
	Scene *oldsc = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;

	if (g_ngi->getStateId(sO_Bridge) == g_ngi->getStateValue(sO_Bridge, sO_Convoluted)) {
		g_vars->scene13_bridge->setStatic(ST_BDG_CLOSED);

		lnk->_flags |= 0x20000000u;

		g_ngi->playSound(SND_13_018, 1);

		g_vars->scene13_whirlgig->_callback2 = nullptr; // Really NULL
	} else {
		g_vars->scene13_bridge->setStatic(ST_BDG_OPEN2);

		lnk->_flags &= 0xDFFFFFFF;

		g_vars->scene13_whirlgig->stopMovement();
		g_vars->scene13_whirlgig->_callback2 = scene13_whirlgigCallback;
		g_vars->scene13_whirlgig->startMovement(MV_WHR13_SPIN, 0, -1);

		if (g_vars->scene13_whirlgig->currMovement())
			g_vars->scene13_whirlgig->currMovement()->setCurFrame(30);

		g_ngi->playSound(SND_13_037, 1);
	}

	g_vars->scene13_bridge->_flags &= 0xFFFD;

	g_ngi->_currentScene = oldsc;

	g_ngi->initArcadeKeys("SC_13");
}

void sceneHandler13_openBridge() {
	Movement *mov = g_vars->scene13_bridge->currMovement();

	if (mov && mov->_id == MV_BDG_CLOSE) {
		int sz;

		if (mov->_currMovement)
			sz = mov->_currMovement->_phases.size();
		else
			sz = mov->_phases.size();

		int curFrame = mov->_curFrame;

		g_vars->scene13_bridge->setStatic(ST_BDG_CLOSED);
		g_vars->scene13_bridge->startMovement(MV_BDG_OPEN, 0, -1);

		if (g_vars->scene13_bridge->currMovement())
			g_vars->scene13_bridge->currMovement()->setCurFrame(sz - curFrame);
	} else {
		g_vars->scene13_bridge->setStatic(ST_BDG_CLOSED);
		g_vars->scene13_bridge->startMovement(MV_BDG_OPEN, 0, -1);
	}
}

void sceneHandler13_testClose() {
	int id = g_vars->scene13_handleL->currStatics()->_id;

	if (id == ST_HDLL_UP)
		runQueue(QU_SC13_CLOSEFAIL, 1);
	else if (id == ST_HDLL_FIRECAN || id == ST_HDLL_HAMMER)
		runQueue(QU_SC13_CLOSESUCCESS, 1);
}

void sceneHandler13_testOpen() {
	switch (g_vars->scene13_handleR->currStatics()->_id) {
	case ST_HDLR_DOWN:
		runQueue(QU_SC13_OPENFAIL, 1);
		break;

	case ST_HDLR_DOWN_GUM:
		runQueue(QU_SC13_OPENSUCCESS, 1);
		break;

	case ST_HDLR_GUM:
		g_vars->scene13_handleR->setStatic(ST_HDLR_DOWN_GUM);

		runQueue(QU_SC13_OPENSUCCESS, 1);
		break;

	default:
		break;
	}
}

void sceneHandler13_closeBridge() {
	Movement *mov = g_vars->scene13_bridge->currMovement();

	if (mov && mov->_id == MV_BDG_OPEN) {
		int sz;

		if (mov->_currMovement)
			sz = mov->_currMovement->_phases.size();
		else
			sz = mov->_phases.size();

		int curFrame = mov->_curFrame;

		g_vars->scene13_bridge->setStatic(ST_BDG_OPEN2);
		g_vars->scene13_bridge->startMovement(MV_BDG_CLOSE, 0, -1);

		if (g_vars->scene13_bridge->currMovement())
			g_vars->scene13_bridge->currMovement()->setCurFrame(sz - curFrame);
	} else {
		g_vars->scene13_bridge->setStatic(ST_BDG_OPEN2);
		g_vars->scene13_bridge->startMovement(MV_BDG_CLOSE, 0, -1);
	}
}

void sceneHandler13_closeFast() {
	g_vars->scene13_bridge->setStatic(ST_BDG_OPEN2);
	g_vars->scene13_bridge->startMovement(MV_BDG_CLOSE, 0, -1);
	g_vars->scene13_bridge->currMovement()->setCurFrame(21);
}

void sceneHandler13_stopWhirlgig() {
	g_vars->scene13_whirlgig->_callback2 = scene13_whirlgigCallback;

	g_ngi->stopAllSoundInstances(SND_13_018);
	g_ngi->playSound(SND_13_033, 0);
	g_ngi->playSound(SND_13_037, 1);
}

void sceneHandler13_startWhirlgig() {
	g_vars->scene13_whirlgig->_callback2 = nullptr; // Really NULL

	g_ngi->playSound(SND_13_018, 1);
	g_ngi->playSound(SND_13_034, 0);

	g_ngi->stopAllSoundInstances(SND_13_037);
}

void sceneHandler13_openFast() {
	g_vars->scene13_bridge->setStatic(ST_BDG_CLOSED);
	g_vars->scene13_bridge->startMovement(MV_BDG_OPEN, 0, -1);
	g_vars->scene13_bridge->currMovement()->setCurFrame(15);
}

void sceneHandler13_uneatGum() {
	BehaviorMove *beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene13_guard, ST_STR_RIGHT, QU_STR_CHEW);

	if (beh) {
		beh->_percent = 0;
		beh->_delay = 36;
	}

	beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene13_guard, ST_STR_RIGHT, QU_STR_PLUU);
	if (beh) {
		beh->_percent = 0;
		beh->_delay = 36;
	}
}

void sceneHandler13_eatGum() {
	BehaviorMove *beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene13_guard, ST_STR_RIGHT, QU_STR_CHEW);

	if (beh) {
		beh->_percent = 10922;
		beh->_delay = 0;
	}
}

void sceneHandler13_updateBridge() {
	MovGraphLink *lnk = getCurrSceneSc2MotionController()->getGraphLink(sO_Bridge);

	if (lnk) {
		if (g_ngi->getStateId(sO_Bridge) == g_ngi->getStateValue(sO_Bridge, sO_Convoluted))
			lnk->_flags |= 0x20000000;
		else
			lnk->_flags &= 0xDFFFFFFF;
	}
}

void sceneHandler13_showGum() {
	runQueue(QU_SC13_SHOWGUM, 0);
}

void sceneHandler13_setBehFlag(BehaviorMove *beh, bool flag) {
	if (!flag) {
		beh->_percent = 327;
		beh->_flags |= 1;
		beh->_delay = 36;
	} else {
		beh->_percent = 0x7FFF;
		beh->_flags &= 0xFFFFFFFE;
		beh->_delay = 0;
	}
}

void sceneHandler13_walkForward(bool flag) {
	BehaviorMove *beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene13_guard, ST_STR_RIGHT, QU_STR_RTOL);

	sceneHandler13_setBehFlag(beh, flag);

	beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene13_guard, ST_STR_LEFT, QU_STR_TURNR);

	sceneHandler13_setBehFlag(beh, flag);

	beh->_flags &= 0xFE;
}

void sceneHandler13_walkBackward(bool flag) {
	BehaviorMove *beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene13_guard, ST_STR_RIGHT|0x4000, QU_STR_LTOR);

	sceneHandler13_setBehFlag(beh, flag);

	beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene13_guard, ST_STR_LEFT|0x4000, QU_STR_TURNR_L);

	sceneHandler13_setBehFlag(beh, flag);

	beh->_flags &= 0xFE;
}

int sceneHandler13(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch(cmd->_messageNum) {
	case MSG_SC13_OPENBRIDGE:
		sceneHandler13_openBridge();
		break;

	case MSG_SC13_TESTCLOSE:
		sceneHandler13_testClose();
		break;

	case MSG_SC13_TESTOPEN:
		sceneHandler13_testOpen();
		break;

	case MSG_SC13_CLOSEBRIDGE:
		sceneHandler13_closeBridge();
		break;

	case MSG_SC13_CLOSEFAST:
		sceneHandler13_closeFast();
		break;

	case MSG_SC13_STOPWHIRLGIG:
		sceneHandler13_stopWhirlgig();
		break;

	case MSG_SC13_STARTWHIRLGIG:
		sceneHandler13_startWhirlgig();
		break;

	case MSG_SC13_OPENFAST:
		sceneHandler13_openFast();
		break;

	case MSG_SC13_UNEATGUM:
		sceneHandler13_uneatGum();
		break;

	case MSG_SC13_EATGUM:
		sceneHandler13_eatGum();
		break;

	case MSG_SC13_CHEW:
		g_vars->scene13_guard->_flags &= 0xFF7Fu;
		break;

	case MSG_SC13_UPDATEBRIDGE:
		sceneHandler13_updateBridge();
		break;

	case MSG_SC13_SHOWGUM:
		sceneHandler13_showGum();
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47
						 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(cmd);
					}
				}
			}
		}
		break;

	case kMsgUpdate:
		{
			int res = 0;
			int x;

			if (g_ngi->_aniMan2) {
				x = g_ngi->_aniMan2->pivotX();
				g_vars->scene13_dudeX = x;

				if (x < g_ngi->_sceneRect.left + 200)
					g_ngi->_currentScene->_x = x - g_ngi->_sceneRect.left - 300;

				if (x > g_ngi->_sceneRect.right - 200)
					g_ngi->_currentScene->_x = x - g_ngi->_sceneRect.right + 300;

				res = 1;

				g_ngi->sceneAutoScrolling();
			} else {
				x = g_vars->scene13_dudeX;
			}

			if (g_vars->scene13_guardDirection) {
				if (x < 1022) {
					sceneHandler13_walkForward(1);
					sceneHandler13_walkBackward(0);

					g_vars->scene13_guardDirection = false;

					g_ngi->_behaviorManager->update();
					g_ngi->startSceneTrack();

					return res;
				}
			} else if (x > 1022) {
				sceneHandler13_walkForward(0);
				sceneHandler13_walkBackward(1);

				g_vars->scene13_guardDirection = true;
			}

			g_ngi->_behaviorManager->update();
			g_ngi->startSceneTrack();

			return res;
		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
