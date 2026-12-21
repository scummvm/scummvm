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

#include "ngi/adv/fullpipe/floaters.h"

namespace NGI {

namespace Fullpipe {

void scene35_initScene(Scene *sc) {
	g_vars->scene35_hose = sc->findAniObjectByCopy(ANI_HOSE);
	g_vars->scene35_bellyInflater = sc->findAniObjectByCopy(ANI_PUZODUV);
	g_vars->scene35_flowCounter = 0;
	g_vars->scene35_fliesCounter = 0;

	MovGraphLink *lnk = getSc2MctlCompoundBySceneId(sc->_sceneId)->getGraphLink(sO_CloseThing);

	if (g_vars->scene35_bellyInflater->currStatics()->_id == ST_PDV_LARGE)
		lnk->_flags |= 0x20000000;
	else
		lnk->_flags &= 0xDFFFFFFF;

	int sndId = 0;

	if (g_ngi->getStateId(sO_Valve_35) == g_ngi->getStateValue(sO_Valve_35, sO_TurnedOn)) {
		if ((g_vars->scene35_hose->_flags & 4) && g_vars->scene35_hose->currStatics()->_id == ST_HZE_NORM) {
			sndId = SND_35_012;
		} else if (g_vars->scene35_bellyInflater->currStatics()->_id == ST_PDV_SMALL) {
			sndId = SND_35_011;
		}
	}

	if (sndId)
		g_ngi->playSound(sndId, 1);

	g_ngi->lift_setButton(sO_Level6, ST_LBN_6N);
	g_ngi->lift_init(sc, QU_SC35_ENTERLIFT, QU_SC35_EXITLIFT);

	g_ngi->initArcadeKeys("SC_35");

	g_ngi->_floaters->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_35"));
}

void sceneHandler35_stopFlow() {
	g_ngi->setState(sO_Valve_35, g_ngi->getStateValue(sO_Valve_35, sO_TurnedOff));
	g_ngi->stopAllSoundInstances(SND_35_011);
	g_ngi->playSound(SND_35_026, 0);
}

void sceneHandler35_shrink() {
	getCurrSceneSc2MotionController()->lockLink(sO_CloseThing, 0);
}

void sceneHandler35_startFlow() {
	if (g_ngi->getStateId(sO_Valve_35) == g_ngi->getStateValue(sO_Valve_35, sO_TurnedOn)) {
		if ((g_vars->scene35_hose->_flags & 4) && g_vars->scene35_hose->currStatics()->_id == ST_HZE_NORM) {
			g_ngi->_behaviorManager->enableAni(g_vars->scene35_bellyInflater, ST_PDV_SMALL, QU_PDV_SML_BLINK, 0);
			g_ngi->_behaviorManager->enableAni(g_vars->scene35_bellyInflater, ST_PDV_SMALL, QU_PDV_SML_TRY, 0);

			g_vars->scene35_bellyInflater->setStatic(ST_PDV_SMALL);
			g_vars->scene35_bellyInflater->_flags &= ~0x100;

			MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC35_EATHOZE), 0, 0);

			mq->setFlags(mq->getFlags() | 1);

			Command *cmd = new Command(g_vars->scene35_bellyInflater->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

			cmd->_excFlags |= 3;
			cmd->_z = 256;
			cmd->_messageNum = 0;

			mq->addCommandToEnd(cmd);

			if (!mq->run(g_vars->scene35_bellyInflater))
				delete mq;

			g_vars->scene35_bellyInflater->_flags |= 0x100;

			getCurrSceneSc2MotionController()->lockLink(sO_CloseThing, 1);

			g_ngi->playSound(SND_35_012, 1);
		} else {
			if (!g_vars->scene35_flowCounter)
				g_vars->scene35_flowCounter = 98;

			g_ngi->playSound(SND_35_011, 1);
		}
	}
}

void sceneHandler35_genFlies() {
	AniObject *fly = g_ngi->_currentScene->findAniObjectByCopy(ANI_FLY);

	int xoff = 0;
	if ((!fly || !(fly->_flags & 4)) && !(g_ngi->_rnd.getRandomNumber(32767) % 30)) {
		int x, y;

		if (g_ngi->_rnd.getRandomNumber(1)) {
			x = 600;
			y = 0;
		} else {
			x = 0;
			y = 600;
		}

		int numFlies = g_ngi->_rnd.getRandomNumber(3) + 1;

		while (numFlies--) {
			g_ngi->_floaters->addFly(g_ngi->_currentScene, g_ngi->_rnd.getRandomNumber(55) + 1057,  g_ngi->_rnd.getRandomNumber(60) + x + xoff, 4, 1);

			xoff += 40;

			g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].targetX = 1084;
			g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].targetY = y;
			g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].maxSpeed = 8.0;
		}

		g_vars->scene35_fliesCounter = 0;
	}
}

int sceneHandler35(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(cmd);
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC35_STOPFLOW:
		sceneHandler35_stopFlow();
		break;

	case MSG_SC35_CHECKPIPESOUND:
		if (g_ngi->getStateId(sO_Valve_35) == g_ngi->getStateValue(sO_Valve_35, sO_TurnedOn)) {
			g_ngi->stopAllSoundInstances(SND_35_011);
			g_ngi->playSound(SND_35_012, 1);

			g_vars->scene35_flowCounter = 0;
		}
		break;

	case MSG_SC35_SHRINK:
		sceneHandler35_shrink();
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_SC35_STARTFLOW:
	case MSG_SC35_PLUGHOSE:
		sceneHandler35_startFlow();
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(cmd);
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y);

			if (ani)
				if (ani->_id == ANI_LIFTBUTTON) {
					g_ngi->lift_animateButton(ani);
					cmd->_cmd = kCmdNone;
					break;
				}

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1) || (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(cmd);
						break;
					}
				}
			}
		}
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;

			g_ngi->sceneAutoScrolling();
		}

		if (g_vars->scene35_flowCounter > 0) {
			--g_vars->scene35_flowCounter;

			if (!g_vars->scene35_flowCounter)
				sceneHandler35_stopFlow();
		}

		g_vars->scene35_fliesCounter++;

		if (g_vars->scene35_fliesCounter > 160)
			sceneHandler35_genFlies();

		g_ngi->_floaters->onUpdate();

		g_ngi->_behaviorManager->update();
		g_ngi->startSceneTrack();

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
