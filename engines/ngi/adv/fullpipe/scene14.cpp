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
#include "ngi/input.h"

namespace NGI {

namespace Fullpipe {

void scene14_initScene(Scene *sc) {
	g_vars->scene14_grandma = sc->findAniObjectByCopy(ANI_GRANDMA);
	g_vars->scene14_sceneDeltaX = 200;
	g_vars->scene14_sceneDeltaY = 200;
	g_vars->scene14_arcadeIsOn = false;
	g_vars->scene14_dudeIsKicking = false;
	g_vars->scene14_ballIsFlying = false;
	g_vars->scene14_dudeCanKick = false;
	g_vars->scene14_sceneDiffX = 300;
	g_vars->scene14_sceneDiffY = 300;
	g_vars->scene14_pink = nullptr;
	g_vars->scene14_flyingBall = nullptr;
	g_vars->scene14_balls.clear();

	if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_In_14)) {
		g_vars->scene14_grandmaIsHere = true;

		AniObject *ball = sc->findAniObjectByCopy(ANI_BALL14);

		ball->_flags &= 0xFFFB;
		g_vars->scene14_balls.push_back(ball);

		for (uint i = 0; i < 3; i++) {
			ball = new AniObject(ball); // create a copy

			ball->_flags &= 0xFFFB;
			g_vars->scene14_balls.push_back(ball);

			sc->addStaticAni(ball, 1);
		}
	} else {
		g_vars->scene14_grandmaIsHere = false;
		g_vars->scene14_grandma->hide();
	}

	g_ngi->lift_setButton(sO_Level4, ST_LBN_4N);
	g_ngi->lift_init(sc, QU_SC14_ENTERLIFT, QU_SC14_EXITLIFT);

	g_ngi->initArcadeKeys("SC_14");
	g_ngi->setArcadeOverlay(PIC_CSR_ARCADE6);
}

void scene14_setupMusic() {
	if (!g_vars->scene14_grandmaIsHere)
		g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_14"), "MUSIC2", 0);
}

int scene14_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_vars->scene14_arcadeIsOn) {
		if (g_vars->scene14_dudeIsKicking) {
			g_ngi->_cursorId = PIC_CSR_ARCADE2_D;
		} else {
			if (g_ngi->_aniMan != g_ngi->_objectAtCursor || g_ngi->_aniMan->currMovement() || g_ngi->_cursorId != PIC_CSR_DEFAULT) {
				if (g_ngi->_cursorId != PIC_CSR_DEFAULT_INV && g_ngi->_cursorId != PIC_CSR_ITN_INV) {
					g_ngi->_cursorId = PIC_CSR_DEFAULT;
				}
			} else {
				g_ngi->_cursorId = PIC_CSR_ITN;
			}
		}
	}

	return g_ngi->_cursorId;
}

int sceneHandler14_updateScreenCallback() {
	int res;

	res = g_ngi->drawArcadeOverlay(g_vars->scene14_arcadeIsOn);
	if (!res)
		g_ngi->_updateScreenCallback = nullptr;

	return res;
}

void sceneHandler14_showBallGrandmaHit2() {
	if (g_vars->scene14_flyingBall) {
		g_vars->scene14_flyingBall->show1(g_vars->scene14_grandmaX + 223, g_vars->scene14_grandmaY + 35, MV_BAL14_SPIN, 0);
		g_vars->scene14_flyingBall->_z = 27;

		g_vars->scene14_pink = g_vars->scene14_flyingBall;

		g_vars->scene14_flyingBall = nullptr;
	}
}

void sceneHandler14_showBallGrandmaDive() {
	if (g_vars->scene14_flyingBall) {
		g_vars->scene14_flyingBall->show1(g_vars->scene14_grandmaX + 506, g_vars->scene14_grandmaY - 29, -1, 0);

		g_vars->scene14_balls.push_back(g_vars->scene14_flyingBall);
		g_vars->scene14_flyingBall = nullptr;
	}

	g_ngi->_aniMan2 = g_ngi->_aniMan;
}

void sceneHandler14_showBallGrandmaHit() {
	if (g_vars->scene14_flyingBall) {
		g_vars->scene14_flyingBall->show1(g_vars->scene14_grandmaX + 190, g_vars->scene14_grandmaY + 56, MV_BAL14_TOGMA, 0);
		g_vars->scene14_flyingBall->_z = 27;

		MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
		Command *ex = new Command(ANI_BALL14, kCmdStartMovement, MV_BAL14_TOGMA, 0, 0, 0, 1, 0, 0, 0);

		ex->_param = g_vars->scene14_flyingBall->_copyId;
		ex->_excFlags |= 2;
		ex->_wait = 1;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_BALL14, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = g_vars->scene14_flyingBall->_copyId;
		ex->_excFlags |= 3;
		mq->addCommandToEnd(ex);
		mq->run(nullptr);

		g_vars->scene14_balls.push_back(g_vars->scene14_flyingBall);
		g_vars->scene14_flyingBall = nullptr;
	}
}

void sceneHandler14_exitScene() {
	g_vars->scene14_arcadeIsOn = false;

	if (g_ngi->_aniMan->currMovement())
		g_ngi->_aniMan->currMovement()->setLast();

	g_ngi->_aniMan->stopMovement();

	handleObjectInteraction(g_ngi->_aniMan, g_ngi->_currentScene->findPictureObjectById(PIC_SC14_RTRUBA, 0), 0);

	g_vars->scene14_grandma->setStatic(ST_GMA_SIT);

	runQueue(QU_SC14_ENDARCADE, 0);

	getGameLoaderInteractionController()->disable();
	getCurrSceneSc2MotionController()->deactivate();
}

void sceneHandler14_showBallMan() {
	if (g_vars->scene14_flyingBall) {
		g_vars->scene14_flyingBall->show1(g_vars->scene14_dudeX - 166, g_vars->scene14_dudeY + 40, MV_BAL14_TOGMA, 0);
		g_vars->scene14_flyingBall->_z = 27;

		MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
		Command *ex = new Command(ANI_BALL14, kCmdStartMovement, MV_BAL14_TOGMA, 0, 0, 0, 1, 0, 0, 0);

		ex->_param = g_vars->scene14_flyingBall->_copyId;
		ex->_excFlags |= 2;
		ex->_wait = 1;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_BALL14, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = g_vars->scene14_flyingBall->_copyId;
		ex->_excFlags |= 3;
		mq->addCommandToEnd(ex);
		mq->run(nullptr);

		g_vars->scene14_flyingBall->startMovement(MV_BAL14_TOGMA, 0, -1);

		g_vars->scene14_balls.push_back(g_vars->scene14_flyingBall);
		g_vars->scene14_flyingBall = nullptr;

		if (g_vars->scene14_dudeX >= 1300)
			sceneHandler14_exitScene();
	}
}

void sceneHandler14_manKickBall() {
	int val = (g_vars->scene14_grandmaX + 65 - (g_vars->scene14_dudeX - 85)) / -32;
	int den = val;

	g_vars->scene14_ballX = g_vars->scene14_dudeX - 85;
	g_vars->scene14_ballY = g_vars->scene14_dudeY - 76;
	g_vars->scene14_ballDeltaX = -32;

	if (!val)
		den = 1;

	g_vars->scene14_ballDeltaY = (g_vars->scene14_grandmaY - 102 - val * val / 2 - (g_vars->scene14_dudeY - 76)) / den;

	g_vars->scene14_flyingBall->show1(g_vars->scene14_dudeX - 85, g_vars->scene14_dudeY - 76, -1, 0);
	g_vars->scene14_flyingBall->startMovement(MV_BAL14_SPIN, 0, -1);
	g_vars->scene14_flyingBall->_z = 5;

	g_vars->scene14_ballIsFlying = true;
}

void sceneHandler14_showBallFly() {
	if (g_vars->scene14_balls.size()) {
		g_vars->scene14_flyingBall = g_vars->scene14_balls.front();
		g_vars->scene14_balls.pop_front();
	}

	int x, y;

	if (g_vars->scene14_grandma->currMovement()) {
		x = g_vars->scene14_grandma->currMovement()->_x;
		g_vars->scene14_ballX = x;
		y = g_vars->scene14_grandma->currMovement()->_y;
	} else {
		x = g_vars->scene14_grandmaX;
		y = g_vars->scene14_grandmaY;
	}

	x = x + 38;
	y = y - 77;

	g_vars->scene14_ballDeltaX = 32;

	int dist = (g_vars->scene14_dudeX - 16 - x) / 32;
	int den = dist;

	if (!dist)
		den = 1;

	g_vars->scene14_ballX = x + 32;
	g_vars->scene14_ballDeltaY = (g_vars->scene14_dudeY - 40 - dist * dist / 2 - y) / den;
	g_vars->scene14_ballY = g_vars->scene14_ballDeltaY + y;

	g_vars->scene14_flyingBall->show1(x + 32, g_vars->scene14_ballDeltaY + y, MV_BAL14_SPIN, 0);
	g_vars->scene14_flyingBall->_z = 5;
	g_vars->scene14_flyingBall->startMovement(MV_BAL14_SPIN, 0, -1);

	g_vars->scene14_ballIsFlying = true;
}

void sceneHandler14_grandmaJump() {
	BehaviorMove *beh1 = g_ngi->_behaviorManager->getAniQueue(g_vars->scene14_grandma, ST_GMA_SIT, QU_GMA_JUMPFW);
	BehaviorMove *beh2 = g_ngi->_behaviorManager->getAniQueue(g_vars->scene14_grandma, ST_GMA_SIT, QU_GMA_JUMPBK);

	if (beh1) {
		if (beh2) {
			int p = beh1->_percent;
			beh1->_percent = beh2->_percent;
			beh2->_percent = p;
		}
	}
}

void sceneHandler14_endArcade() {
	g_vars->scene14_arcadeIsOn = false;

	setInputDisabled(0);

	getGameLoaderInteractionController()->enable();
	getCurrSceneSc2MotionController()->activate();

	BehaviorMove *beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene14_grandma, ST_GMA_SIT, QU_GMA_BLINK);
	if (beh)
		beh->_percent = 327;

	beh = g_ngi->_behaviorManager->getAniQueue(g_vars->scene14_grandma, ST_GMA_SIT, QU_GMA_THROW);
	if (beh)
		beh->_percent = 0;

	g_vars->scene14_sceneDeltaX = 200;
	g_vars->scene14_sceneDeltaY = 200;

	g_ngi->_aniMan2 = g_ngi->_aniMan;

	g_vars->scene14_sceneDiffX = 300;
	g_vars->scene14_sceneDiffY = 300;
}

void sceneHandler14_winArcade() {
	if (g_vars->scene14_arcadeIsOn) {
		if (g_vars->scene14_dudeIsKicking) {
			g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

			g_vars->scene14_dudeIsKicking = false;
		}

		if (g_vars->scene14_flyingBall) {
			g_vars->scene14_balls.push_back(g_vars->scene14_flyingBall);

			g_vars->scene14_flyingBall->_flags &= 0xFFFB;
			g_vars->scene14_flyingBall = nullptr;
		}

		g_vars->scene14_ballIsFlying = false;

		sceneHandler14_endArcade();

		g_vars->scene14_grandmaIsHere = false;

		if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_In_14)) {
			g_ngi->setState(sO_Grandma, g_ngi->getStateValue(sO_Grandma, sO_In_15));
			g_vars->scene14_grandma->setStatic(ST_GMA_SIT);
			g_vars->scene14_grandma->_flags &= 0xFFFB;
		}

		if (g_ngi->_currentScene->_messageQueueId) {
			MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(g_ngi->_currentScene->_messageQueueId);
			if (mq)
				delete mq;

			g_ngi->_currentScene->_messageQueueId = 0;
		}
	}
}

void sceneHandler14_showBallLast() {
	if (g_vars->scene14_pink) {
		g_vars->scene14_pink->show1(693, 491, MV_BAL14_SPIN, 0);
		g_vars->scene14_pink->_z = 27;
	}
}

void sceneHandler14_hideBallLast() {
	if (g_vars->scene14_pink) {
		g_vars->scene14_pink->hide();
		g_vars->scene14_balls.push_back(g_vars->scene14_pink);
		g_vars->scene14_pink = nullptr;
	}
}

void sceneHandler14_startArcade() {
	g_vars->scene14_arcadeIsOn = true;
	g_vars->scene14_dudeCanKick = true;

	if (g_ngi->_aniMan->currMovement()) {
		g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);
		g_ngi->_aniMan->setPos(1237, 451);
		g_ngi->_aniMan->_z = 25;
	}

	getCurrSceneSc2MotionController()->deactivate();
	getGameLoaderInteractionController()->disable();

	g_ngi->_aniMan2 = nullptr;
	g_vars->scene14_sceneDeltaX = 50;
	g_vars->scene14_sceneDiffX = 100;
	g_vars->scene14_hitsLeft = 4;
	g_vars->scene14_pink = nullptr;

	runQueue(QU_SC14_STARTARCADE, 0);

	g_ngi->_updateScreenCallback = sceneHandler14_updateScreenCallback;
}

void sceneHandler14_clearCallback() {
	g_ngi->_aniMan->_callback2 = nullptr; // Really NULL
	g_vars->scene14_dudeIsKicking = false;
}

void sceneHandler14_kickAnimation() {
	if (g_ngi->_aniMan->currMovement()) {
		sceneHandler14_clearCallback();

		if (g_vars->scene14_flyingBall && g_vars->scene14_dudeX - g_vars->scene14_flyingBall->pivotX() < 180) {
			g_ngi->_aniMan->setStatic(g_ngi->_aniMan->currMovement()->_nextStatic->_id);
			g_ngi->_aniMan->startMovement(MV_MAN14_KICK, 0, -1);

			g_vars->scene14_ballIsFlying = false;

			g_vars->scene14_flyingBall->stopMovement();
			g_vars->scene14_flyingBall->hide();
		} else {
			g_ngi->_aniMan->setStatic(g_ngi->_aniMan->currMovement()->_nextStatic->_id);
			g_ngi->_aniMan->startMovement(MV_MAN14_KICKAIR, 0, -1);
		}
	}
}

void sceneHandler14_declineCallback(int *arg) {
	if (g_vars->scene14_dudeIsKicking) {
		*arg = (int)(sqrt((double)(g_ngi->_mouseVirtY - g_vars->scene14_mouseCursorPos.y)
							 * (g_ngi->_mouseVirtY - g_vars->scene14_mouseCursorPos.y)
					+ (g_ngi->_mouseVirtX - g_vars->scene14_mouseCursorPos.x)
							 * (g_ngi->_mouseVirtX - g_vars->scene14_mouseCursorPos.x)) * 0.1);

		if (*arg > 11)
			*arg = 11;
	} else {
		++*arg;
	}
}

void sceneHandler14_dudeDecline() {
	g_vars->scene14_mouseCursorPos.x = g_ngi->_mouseVirtX;
	g_vars->scene14_mouseCursorPos.y = g_ngi->_mouseVirtY;

	g_ngi->_aniMan->_callback2 = sceneHandler14_declineCallback;
	g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);
	g_ngi->_aniMan->startMovement(MV_MAN14_DECLINE, 0, -1);

	g_vars->scene14_dudeIsKicking = true;
}

bool sceneHandler14_arcadeProcessClick(Command *cmd) {
	if (!getCurrSceneSc2MotionController()->_isEnabled)
		return 0;

	if (!g_vars->scene14_grandmaIsHere) {
		if (!cmd->_param) {
			if (g_vars->scene14_pink) {
				if (g_vars->scene14_pink->_flags & 4) {
					if (cmd->_sceneClickX < g_vars->scene14_pink->pivotX() + 40) {
						handleObjectInteraction(g_ngi->_aniMan, g_vars->scene14_pink, 0);
						cmd->_cmd = kCmdNone;
						return true;
					}
				}
			}
		}
		return false;
	}

	if (getCurrSceneSc2MotionController()->_objtype != kObjTypeMctlCompound)
		return false;

	if (!getCurrSceneSc2MotionController()->_motionControllers[0]->_movGraphReactObj->hitTest(cmd->_sceneClickX, cmd->_sceneClickY))
		return false;

	if (cmd->_sceneClickX > 1237)
		return false;

	MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, 1237, 451, 1, 0);

	if (!mq)
		return false;

	Command *ex = new Command(0, kCmdMessage, MSG_SC14_STARTARCADE, 0, 0, 0, 1, 0, 0, 0);

	ex->_excFlags |= 3;
	mq->addCommandToEnd(ex);
	mq->setFlags(mq->getFlags() | 1);

	postExCommand(g_ngi->_aniMan->_id, 2, 1237, 451, 0, -1);

	cmd->_cmd = kCmdNone;

	getCurrSceneSc2MotionController()->deactivate();
	getGameLoaderInteractionController()->disable();
	return true;
}

void sceneHandler14_grandmaThrow() {
	g_vars->scene14_grandma->setStatic(ST_GMA_SIT);

	MessageQueue *mq = new MessageQueue(0);
	Command *ex = new Command(ANI_GRANDMA, kCmdSetAniQueue, 30, 0, 0, 0, 1, 0, 0, 0);

	ex->_excFlags |= 2;
	mq->addCommandToEnd(ex);

	ex = new Command(ANI_GRANDMA, kCmdStartMovement, MV_GMA_THROW, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 2;
	mq->addCommandToEnd(ex);

	mq->run(nullptr);
}

void sceneHandler14_passToGrandma() {
	g_vars->scene14_flyingBall->stopMovement();
	g_vars->scene14_flyingBall->_z = 27;

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	Command *ex = new Command(ANI_BALL14, kCmdStartMovement, MV_BAL14_FALL, 0, 0, 0, 1, 0, 0, 0);

	ex->_param = g_vars->scene14_flyingBall->_copyId;
	ex->_excFlags |= 2;
	ex->_wait = 1;
	mq->addCommandToEnd(ex);

	ex = new Command(ANI_BALL14, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);
	ex->_param = g_vars->scene14_flyingBall->_copyId;
	ex->_excFlags |= 3;
	mq->addCommandToEnd(ex);
	mq->run(nullptr);

	g_vars->scene14_balls.push_back(g_vars->scene14_flyingBall);
	g_vars->scene14_flyingBall = nullptr;

	sceneHandler14_grandmaThrow();
}

void sceneHandler14_grandmaJumpThrow() {
	g_vars->scene14_grandma->setStatic(ST_GMA_SIT);

	MessageQueue *mq = new MessageQueue(0);
	Command *ex = new Command(ANI_GRANDMA, kCmdSetAniQueue, 30, 0, 0, 0, 1, 0, 0, 0);

	ex->_excFlags |= 2;
	mq->addCommandToEnd(ex);

	ex = new Command(ANI_GRANDMA, kCmdStartMovement, MV_GMA_JUMPFW, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 2;
	mq->addCommandToEnd(ex);

	ex = new Command(ANI_GRANDMA, kCmdStartMovement, MV_GMA_THROW, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 2;
	mq->addCommandToEnd(ex);

	mq->run(nullptr);

	g_vars->scene14_dude2X += 71;
	g_ngi->_currentScene->_x = 71;

	g_ngi->_aniMan2 = g_ngi->_aniMan;
}

void sceneHandler14_dudeFall() {
	if (!g_ngi->_aniMan->currMovement() || g_ngi->_aniMan->currMovement()->_id != MV_MAN14_FALL) {
		sceneHandler14_clearCallback();

		g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);
		g_ngi->_aniMan->startMovement(MV_MAN14_FALL, 0, -1);
		g_vars->scene14_flyingBall->stopMovement();
		g_vars->scene14_flyingBall->hide();

		sceneHandler14_grandmaJumpThrow();
	}
	++g_vars->scene14_hitsLeft;
}

void sceneHandler14_grandmaStepForward() {
	g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);
	g_ngi->_aniMan->startMovement(MV_MAN14_STEPFW, 0, -1);

	g_vars->scene14_dude2X -= 71;

	g_ngi->_currentScene->_x = -71;
	g_ngi->_aniMan2 = g_vars->scene14_grandma;
}

void sceneHandler14_arcadeLogic() {
	g_vars->scene14_flyingBall->stopMovement();
	g_vars->scene14_flyingBall->hide();

	if (g_vars->scene14_dudeIsKicking)
		sceneHandler14_clearCallback();

	if (g_vars->scene14_hitsLeft <= 1) {
		setInputDisabled(1);

		sceneHandler14_clearCallback();

		g_vars->scene14_dudeCanKick = false;
		g_ngi->_aniMan2 = nullptr;

		runQueue(QU_SC14_WINARCADE, 1);

		--g_vars->scene14_hitsLeft;
	} else {
		Command *ex;

		g_vars->scene14_grandma->setStatic(ST_GMA_SIT);

		if (g_vars->scene14_hitsLeft != 3 || g_vars->scene14_pink) {
			MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

			ex = new Command(ANI_GRANDMA, kCmdStartMovement, MV_GMA_BACKOFF, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			mq->addCommandToEnd(ex);

			ex = new Command(ANI_GRANDMA, kCmdStartMovement, MV_GMA_THROW, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			mq->addCommandToEnd(ex);

			mq->run(nullptr);
		} else {
			MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

			ex = new Command(ANI_GRANDMA, kCmdStartMovement, MV_GMA_BACKOFF2, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			mq->addCommandToEnd(ex);

			ex = new Command(ANI_GRANDMA, kCmdStartMovement, MV_GMA_THROW, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			mq->addCommandToEnd(ex);

			mq->run(nullptr);
		}

		sceneHandler14_grandmaStepForward();
		--g_vars->scene14_hitsLeft;
	}
}

void sceneHandler14_animateBall() {
	g_vars->scene14_ballX += g_vars->scene14_ballDeltaX;
	g_vars->scene14_ballY += g_vars->scene14_ballDeltaY;

	int x = g_vars->scene14_ballX;
	int y = g_vars->scene14_ballY;

	g_vars->scene14_ballDeltaY++;

	if (g_vars->scene14_ballY <= 517) {
		if (x <= g_vars->scene14_dudeX - 16) {
			if (g_vars->scene14_ballDeltaX >= 0 || x >= g_vars->scene14_grandmaX + 65
					|| x <= g_vars->scene14_grandmaX - 135 || y <= g_vars->scene14_grandmaY - 102) {
				if (g_vars->scene14_flyingBall->currMovement())
					g_vars->scene14_flyingBall->currMovement()->setPos(x, y);
				else
					g_vars->scene14_flyingBall->setPos(x, y);
			} else {
				sceneHandler14_arcadeLogic();
				g_vars->scene14_ballIsFlying = false;
			}
		} else {
			sceneHandler14_dudeFall();
			g_vars->scene14_ballIsFlying = false;
		}
	} else {
		sceneHandler14_passToGrandma();
		g_vars->scene14_ballIsFlying = false;
	}
}

int sceneHandler14(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch(cmd->_messageNum) {
	case MSG_SC14_SHOWBALLGMAHIT2:
		sceneHandler14_showBallGrandmaHit2();
		break;

	case MSG_SC14_SHOWBALLGMADIVE:
		sceneHandler14_showBallGrandmaDive();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC14_SHOWBALLGMAHIT:
		sceneHandler14_showBallGrandmaHit();
		break;

	case MSG_SC14_SHOWBALLMAN:
		sceneHandler14_showBallMan();
		break;

	case MSG_SC14_MANKICKBALL:
		sceneHandler14_manKickBall();
		break;

	case MSG_SC14_SHOWBALLFLY:
		sceneHandler14_showBallFly();
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_SC14_GMAJUMP:
		sceneHandler14_grandmaJump();
		break;

	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(cmd);
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_SC14_RESTORESCROLL:
		g_ngi->_aniMan2 = g_ngi->_aniMan;
		g_ngi->_scrollSpeed = 8;
		break;

	case MSG_CMN_WINARCADE:
		sceneHandler14_winArcade();
		break;

	case MSG_SC14_SCROLLLEFT:
		g_ngi->_aniMan2 = nullptr;
		g_ngi->_currentScene->_x = -g_ngi->_sceneRect.left;
		g_ngi->_scrollSpeed = 24;
		break;

	case MSG_SC14_SHOWBALLLAST:
		sceneHandler14_showBallLast();
		break;

	case MSG_SC14_HIDEBALLLAST:
		sceneHandler14_hideBallLast();
		break;

	case MSG_SC14_HIDEPINK:
		if (g_vars->scene14_pink) {
			g_vars->scene14_pink->hide();
		}
		break;

	case MSG_SC14_GMATOTRUBA:
		g_ngi->_currentScene->_x = -g_ngi->_sceneRect.left;
		break;

	case MSG_SC14_STARTARCADE:
		sceneHandler14_startArcade();
		break;

	case MSG_SC14_ENDARCADE:
		sceneHandler14_endArcade();

		g_vars->scene14_grandmaIsHere = false;
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(cmd);
		break;

	case kMsgUpdate:
		{
			Movement *mov = g_ngi->_aniMan->currMovement();

			if (mov) {
				g_vars->scene14_dudeX = mov->_x;
				g_vars->scene14_dudeY = mov->_y;

				if (mov->_id == MV_MAN14_KICK)
					g_vars->scene14_dudeX = mov->_x + 2 * g_ngi->_aniMan->currMovement()->_curFrame;
			} else {
				g_vars->scene14_dudeX = g_ngi->_aniMan->pivotX();
				g_vars->scene14_dudeY = g_ngi->_aniMan->pivotY();
			}

			mov = g_vars->scene14_grandma->currMovement();
			if (mov) {
				g_vars->scene14_grandmaX = mov->_x;
				g_vars->scene14_grandmaY = mov->_y;
			} else {
				g_vars->scene14_grandmaX = g_vars->scene14_grandma->pivotX();
				g_vars->scene14_grandmaY = g_vars->scene14_grandma->pivotY();
			}

			if (g_ngi->_aniMan2) {
				int x = g_ngi->_aniMan2->pivotX();
				g_vars->scene14_dude2X = x;

				if (x < g_ngi->_sceneRect.left + g_vars->scene14_sceneDeltaX) {
					g_ngi->_currentScene->_x = x - g_vars->scene14_sceneDiffX - g_ngi->_sceneRect.left;
					x = g_vars->scene14_dude2X;
				}

				if (x > g_ngi->_sceneRect.right - g_vars->scene14_sceneDeltaX)
					g_ngi->_currentScene->_x = x + g_vars->scene14_sceneDiffX - g_ngi->_sceneRect.right;

				g_ngi->sceneAutoScrolling();
			}

			if (g_vars->scene14_ballIsFlying)
				sceneHandler14_animateBall();

			g_ngi->_behaviorManager->update();
			g_ngi->startSceneTrack();
		}
		break;

	case kMsgLButtonUp:
		if (g_vars->scene14_dudeIsKicking) {
			sceneHandler14_kickAnimation();
			break;
		}

		if (!g_vars->scene14_arcadeIsOn) {
			break;
		}
		break;

	case kMsgLButtonDown:
		if (g_vars->scene14_arcadeIsOn) {
			if (g_vars->scene14_dudeCanKick && g_ngi->_aniMan->hit(cmd->_sceneClickX, cmd->_sceneClickY) && !g_ngi->_aniMan->currMovement()) {
				sceneHandler14_dudeDecline();
				break;
			}
		} else {
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (ani && ani->_id == ANI_LIFTBUTTON) {
				g_ngi->lift_animateButton(ani);
				cmd->_cmd = kCmdNone;
				break;
			}

			if (!sceneHandler14_arcadeProcessClick(cmd) && (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param))) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
							|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(cmd);
						sceneHandler14_arcadeProcessClick(cmd);
						break;
					}
				}
			}
		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI
