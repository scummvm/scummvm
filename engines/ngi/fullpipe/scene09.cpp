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

namespace NGI {

struct Hanger {
	AniObject *ani;
	int field_4;
	int phaseVelocity;
	int phase;
};

void scene09_setupGrit(Scene *sc) {
	if (g_vars->scene09_grit->currStatics()->_id == ST_GRT9_GRIT) {
		if (!getGameLoaderInventory()->getCountItemsWithId(ANI_INV_COIN)) {
			if (g_ngi->getStateId(sO_CoinSlot_1) == g_ngi->getStateValue(sO_CoinSlot_1, sO_Empty)
				&& (g_vars->swallowedEgg1->_value.intValue == ANI_INV_EGGBOOT || g_vars->swallowedEgg2->_value.intValue == ANI_INV_EGGBOOT || g_vars->swallowedEgg3->_value.intValue == ANI_INV_EGGBOOT)) {
				Scene *oldsc = g_ngi->_currentScene;
				g_ngi->_currentScene = sc;
				g_vars->scene09_grit->setStatic(ST_GRT9_NORM);
				g_ngi->_currentScene = oldsc;
			}
		}
	}
}

void scene09_initScene(Scene *sc) {
	g_vars->scene09_flyingBall = nullptr;
	g_vars->scene09_numSwallenBalls = 0;
	g_vars->scene09_gulper = sc->findAniObjectByCopy(ANI_GLOTATEL);
	g_vars->scene09_spitter = sc->findAniObjectByCopy(ANI_PLEVATEL);
	g_vars->scene09_grit = sc->findAniObjectByCopy(ANI_GRIT_9);
	g_vars->scene09_gulperIsPresent = true;
	g_vars->scene09_dudeIsOnLadder = false;
	g_vars->scene09_interactingHanger = -1;
	g_vars->scene09_intHangerPhase = -1;
	g_vars->scene09_intHangerMaxPhase = -1000;

	g_vars->scene09_flyingBalls.clear();

	for (uint i = 0; i < g_vars->scene09_hangers.size(); i++)
		delete g_vars->scene09_hangers[i];

	g_vars->scene09_hangers.clear();

	g_vars->scene09_numMovingHangers = 4;

	AniObject *hanger = sc->findAniObjectByCopy(ANI_VISUNCHIK);
	Hanger *hng = new Hanger;

	hng->ani = hanger;
	hng->phase = 0;
	hng->field_4 = 0;
	hng->phaseVelocity = 0;

	g_vars->scene09_hangers.push_back(hng);

	for (int x = 75; x < 300; x += 75) {
		AniObject *ani = new AniObject(hanger);

		ani->show1(x + hanger->pivotX(), hanger->pivotY(), MV_VSN_CYCLE2, 0);
		sc->addStaticAni(ani, 1);

		hng = new Hanger;

		hng->ani = ani;
		hng->phase = 0;
		hng->field_4 = 0;
		hng->phaseVelocity = 0;

		g_vars->scene09_hangers.push_back(hng);
	}

	g_vars->scene09_sceneBalls.clear();

	AniObject *ball9 = sc->findAniObjectByCopy(ANI_BALL9);
	ball9->setAlpha(0xc8);

	g_vars->scene09_sceneBalls.push_back(ball9);

	for (int i = 0; i < 4; i++) {
		AniObject *newball = new AniObject(ball9);

		newball->setAlpha(0xc8);
		g_vars->scene09_sceneBalls.push_back(newball);

		sc->addStaticAni(newball, 1);
	}

	g_ngi->setState(sO_RightStairs_9, g_ngi->getStateValue(sO_RightStairs_9, sO_IsClosed));

	GameVar *eggvar = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES")->getSubVarByName(sO_GulpedEggs);

	g_vars->swallowedEgg1 = eggvar->getSubVarByName(sO_Egg1);
	g_vars->swallowedEgg2 = eggvar->getSubVarByName(sO_Egg2);
	g_vars->swallowedEgg3 = eggvar->getSubVarByName(sO_Egg3);

	scene09_setupGrit(sc);

	g_ngi->initArcadeKeys("SC_9");

	g_ngi->lift_setButton(sO_Level1, ST_LBN_1N);

	g_ngi->setArcadeOverlay(PIC_CSR_ARCADE4);
}

int sceneHandler09_updateScreenCallback() {
	int res = g_ngi->drawArcadeOverlay(g_ngi->_objectIdAtCursor == ANI_VISUNCHIK || g_vars->scene09_interactingHanger >= 0);

	if (!res)
		g_ngi->_updateScreenCallback = nullptr;

	return res;
}

int scene09_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_vars->scene09_interactingHanger < 0) {
		if (g_ngi->_objectIdAtCursor == ANI_VISUNCHIK) {
			if (g_ngi->_cursorId == PIC_CSR_ITN)
				g_ngi->_updateScreenCallback = sceneHandler09_updateScreenCallback;
		} else {
			if (g_ngi->_objectIdAtCursor == PIC_SC9_LADDER_R && g_ngi->_cursorId == PIC_CSR_ITN)
				g_ngi->_cursorId = (g_vars->scene09_dudeY < 350) ? PIC_CSR_GOD : PIC_CSR_GOU;
		}
	} else {
		g_ngi->_cursorId = PIC_CSR_ITN;
	}

	return g_ngi->_cursorId;
}

void sceneHandler09_winArcade() {
	if (g_vars->scene09_gulper->_flags & 4) {
		g_vars->scene09_gulper->setStatic(ST_GLT_SIT);
		g_vars->scene09_gulper->startMovement(MV_GLT_FLYAWAY, 0, -1);

		g_ngi->setState(sO_Jug, g_ngi->getStateValue(sO_Jug, sO_Unblocked));
		g_ngi->setState(sO_RightStairs_9, g_ngi->getStateValue(sO_RightStairs_9, sO_IsOpened));

		g_vars->scene09_gulperIsPresent = false;
	}
}

void sceneHandler09_startAuntie() {
	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_TTA9_GOL), 0, 1);

	mq->getCommandByIndex(0)->_x = g_ngi->_sceneRect.right + 30;
	mq->run(nullptr);
}

void sceneHandler09_spitterClick() {
	debugC(2, kDebugSceneLogic, "scene09: spitterClick");

	if (g_vars->scene09_spitter->_flags & 4) {
		PicAniInfo info;

		g_vars->scene09_spitter->getPicAniInfo(info);
		g_vars->scene09_spitter->resetQueue();
		g_vars->scene09_spitter->setStatic(ST_PLV_SIT);

		int x = g_vars->scene09_spitter->pivotX() - 10;
		int y = g_vars->scene09_spitter->pivotY() + 145;

		g_vars->scene09_spitter->setPicAniInfo(info);

		if (ABS(x - g_ngi->_aniMan->pivotX()) > 1 || ABS(y - g_ngi->_aniMan->pivotY()) > 1) {
			MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, x, y, 1, ST_MAN_UP);

			if (mq) {
				Command *ex = new Command(0, kCmdMessage, MSG_SC9_PLVCLICK, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags = 2;
				mq->addCommandToEnd(ex);

				postExCommand(g_ngi->_aniMan->_id, 2, x, y, 0, -1);
			}
		} else {
			if (!g_ngi->_aniMan->currMovement()) {
				g_vars->scene09_spitter->setStatic(ST_PLV_SIT);
				g_vars->scene09_spitter->hide();

				g_ngi->_aniMan->startMovement(MV_MAN9_SHOOT, 0, -1);

				g_ngi->stopAllSoundInstances(SND_9_006);
			}

			g_ngi->_aniMan2 = nullptr;

			if (g_ngi->_sceneRect.left < 800)
				g_ngi->_currentScene->_x = 800 - g_ngi->_sceneRect.left;
		}
	}
}

void sceneHandler09_eatBall() {
	debugC(2, kDebugSceneLogic, "scene09: eatBall");

	if (g_vars->scene09_flyingBall) {
		g_vars->scene09_flyingBall->hide();

		for (uint i = 0; i < g_vars->scene09_flyingBalls.size(); i++) {
			if (g_vars->scene09_flyingBalls[i] == g_vars->scene09_flyingBall) {
				g_vars->scene09_flyingBalls.remove_at(i);
				break;
			}
		}

		g_vars->scene09_sceneBalls.push_back(g_vars->scene09_flyingBall);

		g_vars->scene09_flyingBall = nullptr;
		g_vars->scene09_numSwallenBalls++;

		if (g_vars->scene09_numSwallenBalls >= 3) {
			MessageQueue *mq = g_vars->scene09_gulper->getMessageQueue();

			if (mq) {
				Command *ex = new Command(ANI_GLOTATEL, kCmdStartMovement, MV_GLT_FLYAWAY, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 2;

				mq->addCommandToEnd(ex);
			}

			g_ngi->setState(sO_Jug, g_ngi->getStateValue(sO_Jug, sO_Unblocked));
			g_ngi->setState(sO_RightStairs_9, g_ngi->getStateValue(sO_RightStairs_9, sO_IsOpened));

			g_vars->scene09_gulperIsPresent = false;
		}
	}
}

void sceneHandler09_showBall() {
	debugC(2, kDebugSceneLogic, "scene09: showBall");

	if (g_vars->scene09_sceneBalls.size()) {
		AniObject *ani = g_vars->scene09_sceneBalls.front();
		g_vars->scene09_sceneBalls.remove_at(0);

		g_vars->scene09_flyingBalls.push_back(ani);

		ani->show1(g_ngi->_aniMan->pivotX() + 94, g_ngi->_aniMan->pivotY() - 162, MV_BALL9_EXPLODE, 0);
	}
}

void sceneHandler09_cycleHangers() {
	for (int i = 0; i < g_vars->scene09_numMovingHangers; i++) {
		Movement *mov = g_vars->scene09_hangers[i]->ani->currMovement();

		if (mov && mov->_id == MV_VSN_CYCLE2) {
			int idx;

			if (g_vars->scene09_hangers[i]->phase >= 0)
				idx = 18 - g_vars->scene09_hangers[i]->phase / 5;
			else
				idx = 18 - g_vars->scene09_hangers[i]->phase * 10 / 43;

			if (idx > 38)
				idx = 38;

			if (idx < 1)
				idx = 1;

			mov->setCurFrame(idx);
		}
	}
}

void sceneHandler09_limitHangerPhase() {
	for (int i = 0; i < g_vars->scene09_numMovingHangers; i++) {
		if (i != g_vars->scene09_interactingHanger) {
			g_vars->scene09_hangers[i]->phase += g_vars->scene09_hangers[i]->phaseVelocity;

			if (g_vars->scene09_hangers[i]->phase > 85)
				g_vars->scene09_hangers[i]->phase = 85;

			if (g_vars->scene09_hangers[i]->phase < -85)
				g_vars->scene09_hangers[i]->phase = -85;

			if (g_vars->scene09_hangers[i]->phase < 0)
				g_vars->scene09_hangers[i]->phaseVelocity++;

			if (g_vars->scene09_hangers[i]->phase > 0)
				g_vars->scene09_hangers[i]->phaseVelocity--;
		}
	}
}

void sceneHandler09_collideBall(uint num) {
	debugC(2, kDebugSceneLogic, "scene09: collideBall");

	if (g_vars->scene09_gulperIsPresent) {
		g_vars->scene09_flyingBall = g_vars->scene09_flyingBalls[num];

		if (g_vars->scene09_gulper) {
			g_vars->scene09_gulper->setStatic(ST_GLT_SIT);

			MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC9_EATBALL), 0, 0);

			mq->setFlags(mq->getFlags() | 1);

			if (!mq->run(g_vars->scene09_gulper))
				delete mq;
		}
	}
}

void sceneHandler09_ballExplode(uint num) {
	debugC(2, kDebugSceneLogic, "scene09: ballExplode(%d) of %d", num, g_vars->scene09_flyingBalls.size());

	AniObject *ball = g_vars->scene09_flyingBalls[num];

	g_vars->scene09_flyingBalls.remove_at(num);
	g_vars->scene09_sceneBalls.push_back(ball);

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC9_BALLEXPLODE), 0, 1);

	mq->setObjectCopy(-1, ball->_copyId);

	if (!mq->run(ball))
		delete mq;
}

void sceneHandler09_checkHangerCollide() {
	// sceneHandler09_checkHangerCollide (4171C0): the next ball is kept, a removed one is not skipped
	for (uint b = 0; b < g_vars->scene09_flyingBalls.size();) {
		AniObject *ball = g_vars->scene09_flyingBalls[b];

		int newx = ball->pivotX() + 5;

		ball->setPos(newx, ball->pivotY());

		if (newx <= 1398 || g_vars->scene09_flyingBall) {
			if (g_vars->scene09_gulperIsPresent)
				goto LABEL_11;
		} else if (g_vars->scene09_gulperIsPresent) {
			sceneHandler09_collideBall(b);
			b++;
			continue;
		}

		if (newx > 1600) {
			sceneHandler09_ballExplode(b);
			continue;
		}

	LABEL_11:
		bool exploded = false;

		for (int i = 0; i < g_vars->scene09_numMovingHangers && !exploded; i++) {
			for (int j = 0; j < 4; j++) {
				int x1 = newx + g_vars->scene09_hangerOffsets[j].x;
				int y1 = ball->pivotY() + g_vars->scene09_hangerOffsets[j].y;

				// Check 2 pixels to compensate cord width (the copies of the hanger have no pixel data)
				if (g_vars->scene09_hangers[i]->ani->hit(x1, y1) && g_vars->scene09_hangers[i]->ani->hit(x1 + 10, y1)) {
					sceneHandler09_ballExplode(b);
					exploded = true;
					break;
				}
			}
		}

		// crash guard: the exe tests the other hangers after an explosion and removes the ball twice
		if (!exploded)
			b++;
	}
}

void sceneHandler09_hangerStartCycle() {
	AniObject *ani = g_vars->scene09_hangers[g_vars->scene09_interactingHanger]->ani;

	if (!ani->currMovement())
		ani->startMovement(MV_VSN_CYCLE2, 0, -1);

	if (ani->currMovement()) {
		g_vars->scene09_hangers[g_vars->scene09_interactingHanger]->phaseVelocity = 0;
		g_vars->scene09_hangers[g_vars->scene09_interactingHanger]->phase = g_vars->scene09_intHangerPhase + (g_ngi->_mouseScreenPos.y - g_vars->scene09_clickY) / 2;

		if (g_vars->scene09_intHangerMaxPhase != -1000 && g_vars->scene09_hangers[g_vars->scene09_interactingHanger]->phase != g_vars->scene09_intHangerMaxPhase) {
			Command *ex = new Command(0, kCmdSound, SND_9_019, 0, 0, 0, 1, 0, 0, 0);

			ex->_z = 1;
			ex->_excFlags |= 2;
			ex->postMessage();

			g_vars->scene09_intHangerMaxPhase = -1000;
		}
	} else {
		g_vars->scene09_interactingHanger = -1;
	}
}

void scene09_visCallback(int *phase) {
	// do nothing
}

int sceneHandler09(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_CMN_WINARCADE:
		sceneHandler09_winArcade();
		break;

	case MSG_SC9_STARTTIOTIA:
		sceneHandler09_startAuntie();
		break;

	case MSG_SC9_FROMLADDER:
		getCurrSceneSc2MotionController()->activate();
		getGameLoaderInteractionController()->enable();

		g_vars->scene09_dudeIsOnLadder = false;
		break;

	case MSG_SC9_TOLADDER:
		getCurrSceneSc2MotionController()->deactivate();
		getGameLoaderInteractionController()->disable();

		g_vars->scene09_dudeIsOnLadder = true;
		break;

	case MSG_SC9_PLVCLICK:
		sceneHandler09_spitterClick();
		break;

	case MSG_SC9_FLOWN:
		g_vars->scene09_gulperIsPresent = false;
		break;

	case MSG_SC9_EATBALL:
		sceneHandler09_eatBall();
		break;

	case MSG_SC9_SHOWBALL:
		sceneHandler09_showBall();
		break;

	case 367:
		if (g_ngi->isDemo() && g_ngi->getLanguage() == Common::RU_RUS) {
			g_ngi->_needRestart = true;
			return 0;
		}
		break;

	case kMsgUpdate:
		{
			int res = 0;

			if (g_ngi->_aniMan2) {
				int x = g_ngi->_aniMan2->pivotX();

				g_vars->scene09_dudeY = g_ngi->_aniMan2->pivotY();

				if (x < g_ngi->_sceneRect.left + 200)
					g_ngi->_currentScene->_x = x - g_ngi->_sceneRect.left - 300;

				if (x > g_ngi->_sceneRect.right - 200)
					g_ngi->_currentScene->_x = x - g_ngi->_sceneRect.right + 300;

				res = 1;

				g_ngi->sceneAutoScrolling();
			} else {
				if (g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currMovement()->_id != MV_MAN9_SHOOT)
					g_ngi->_aniMan2 = g_ngi->_aniMan;
			}

			sceneHandler09_cycleHangers();
			sceneHandler09_limitHangerPhase();
			sceneHandler09_checkHangerCollide();

			if (g_vars->scene09_interactingHanger >= 0)
				sceneHandler09_hangerStartCycle();

			g_ngi->_behaviorManager->update();

			g_ngi->startSceneTrack();

			return res;
		}
		break;

	case kMsgLButtonUp:
		if (g_vars->scene09_interactingHanger >= 0)  {
			if (ABS(g_vars->scene09_hangers[g_vars->scene09_interactingHanger]->phase) < 15) {
				g_vars->scene09_hangers[g_vars->scene09_interactingHanger]->ani->_callback2 = nullptr; // Really NULL
				g_vars->scene09_hangers[g_vars->scene09_interactingHanger]->ani->setStatic(ST_VSN_NORMAL);
			}
		}

		g_vars->scene09_interactingHanger = -1;

		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y);

			if (ani) {
				if (ani->_id == ANI_PLEVATEL) {
					sceneHandler09_spitterClick();
					break;
				}

				if (ani->_id == ANI_VISUNCHIK) {
					debugC(2, kDebugSceneLogic, "scene09: VISUNCHIK");

					if (g_vars->scene09_numMovingHangers > 0) {
						int hng = 0;

						while (g_vars->scene09_hangers[hng]->ani != ani) {
							++hng;

							if (hng >= g_vars->scene09_numMovingHangers)
								break;
						}

						g_vars->scene09_interactingHanger = hng;
						g_vars->scene09_intHangerPhase = g_vars->scene09_hangers[hng]->phase;
						g_vars->scene09_intHangerMaxPhase = g_vars->scene09_hangers[hng]->phase;

						g_vars->scene09_clickY = cmd->_y;

						if (!g_vars->scene09_hangers[hng]->ani->currMovement() || g_vars->scene09_hangers[hng]->ani->currMovement()->_id != MV_VSN_CYCLE2) {
							g_vars->scene09_hangers[hng]->ani->setStatic(ST_VSN_NORMAL);
							g_vars->scene09_hangers[hng]->ani->startMovement(MV_VSN_CYCLE2, 0, -1);
							g_vars->scene09_hangers[hng]->ani->_callback2 = scene09_visCallback;
						}

						Command *ex = new Command(0, kCmdSound, SND_9_018, 0, 0, 0, 1, 0, 0, 0);

						ex->_z = 1;
						ex->_excFlags |= 2;
						ex->postMessage();
					}

					break;
				}
			}

			if (g_vars->scene09_dudeIsOnLadder && g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY) == PIC_SC9_LADDER_R
				&& !cmd->_param && !g_ngi->_aniMan->currMovement()) {
				handleObjectInteraction(g_ngi->_aniMan, g_ngi->_currentScene->findPictureObjectById(PIC_SC9_LADDER_R, 0), 0);
			}

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1) || (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0))
						g_ngi->processArcade(cmd);
				}
			}
		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace NGI
