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

#include "ngi/objects.h"
#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/floaters.h"
#include "ngi/gameloader.h"
#include "ngi/behavior.h"
#include "ngi/interaction.h"
#include "ngi/modal.h"

namespace NGI {

namespace Fullpipe {

void scene08_clockCallback(int *phase) {
	// do nothing
}

void scene08_initScene(Scene *sc) {
	g_vars->scene08_inArcade = false;
	g_vars->scene08_inAir = false;
	g_vars->scene08_flyingUp = false;
	g_vars->scene08_onBelly = false;
	g_vars->scene08_batuta = sc->findAniObjectByCopy(ANI_BATUTA);
	g_vars->scene08_vmyats = sc->findAniObjectByCopy(ANI_VMYATS);
	g_vars->scene08_clock = sc->findAniObjectByCopy(ANI_CLOCK_8);
	g_vars->scene08_stairsOffset = -37;
	g_vars->scene08_snoringCountdown = -1;

	Scene *oldsc = g_ngi->_currentScene;
	g_ngi->_currentScene = sc;

	int batuta = g_ngi->getStateId(sO_TummyTrampie);
	MovGraphLink *lock = getSc2MctlCompoundBySceneId(sc->_sceneId)->getGraphLink(sO_CloseThing);

	if (lock)
		lock->_flags &= 0xDFFFFFFF;

	if (batuta == g_ngi->getStateValue(sO_TummyTrampie, sO_IsEating)) {
		g_vars->scene08_batuta->setStatic(ST_BTT_SPOON);
	} else if (batuta == g_ngi->getStateValue(sO_TummyTrampie, sO_IsDrinking)) {
		g_vars->scene08_batuta->setStatic(ST_BTT_NOSPOON);

		g_vars->scene08_clock->startMovement(MV_CLK8_GO, 0, -1);
		g_vars->scene08_clock->currMovement()->setCurFrame(3);
	} else if (batuta== g_ngi->getStateValue(sO_TummyTrampie, sO_IsScratchingBelly)) {
		g_vars->scene08_batuta->setStatic(ST_BTT_CHESHET);

		g_vars->scene08_clock->startMovement(MV_CLK8_GO, 0, -1);
		g_vars->scene08_clock->currMovement()->setCurFrame(8);
	} else if (batuta == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping)) {
		g_vars->scene08_batuta->setStatic(ST_BTT_SLEEPS);

		g_vars->scene08_clock->startMovement(MV_CLK8_GO, 0, -1);
		g_vars->scene08_clock->currMovement()->setCurFrame(2);

		if (lock)
			lock->_flags |= 0x20000000;

		g_vars->scene08_snoringCountdown = 71;
	}

	g_vars->scene08_clock->_callback2 = scene08_clockCallback;

	if (g_ngi->getStateId(sO_StairsUp_8) == g_ngi->getStateValue(sO_StairsUp_8, sO_Broken)) {
		g_vars->scene08_stairsVisible = false;

		sc->findPictureObjectById(PIC_SC8_LADDER, 0)->_flags &= 0xFFFB;

		g_vars->scene08_stairsOffset = -39;
	} else {
		g_vars->scene08_stairsVisible = true;
	}

	sc->findPictureObjectById(PIC_SC8_ARCADENOW, 0)->_flags &= 0xFFFB;

	g_ngi->_currentScene = oldsc;

	g_ngi->_floaters->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_8"));
	g_ngi->_floaters->addFly(sc, 100, 100, 0, 0);

	g_ngi->setArcadeOverlay(PIC_CSR_ARCADE3);
}

void scene08_setupMusic() {
	if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping))
		g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_8"), "MUSIC_ARCADE", 1);
}

int scene08_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_vars->scene08_inArcade) {
		if (g_vars->scene08_onBelly) {
			if (g_ngi->_objectIdAtCursor == PIC_SC8_LADDERD && g_ngi->_cursorId == PIC_CSR_ITN)
				g_ngi->_cursorId = PIC_CSR_GOU;
		} else {
			g_ngi->_cursorId = -1;
		}
	} else {
		if (g_ngi->_objectIdAtCursor == PIC_SC8_LADDERD && g_ngi->_cursorId == PIC_CSR_ITN) {
			if (g_ngi->_aniMan2->pivotY() >= 520) {
				g_ngi->_cursorId = (g_ngi->_aniMan2->pivotY() <= 750) ? PIC_CSR_DEFAULT : PIC_CSR_GOU;
			} else {
				g_ngi->_cursorId = PIC_CSR_GOD;
			}
		}
	}

	return g_ngi->_cursorId;
}

void sceneHandler08_enterUp() {
	g_ngi->_currentScene->findPictureObjectById(PIC_SC8_LADDER, 0)->_flags &= 0xFFFB;

	g_ngi->_aniMan->setStatic(ST_MAN8_HANDSUP);
	g_ngi->_aniMan->setPos(386, 236);
	g_ngi->_aniMan->_z = 10;
	g_ngi->_aniMan->_flags = 4;

	runQueueByIdWithAni(g_ngi->_aniMan, QU_SC8_FINISH, 1);

	g_vars->scene08_inAir = false;
}

void sceneHandler08_winArcade() {
	if (g_vars->scene08_inArcade) {
		g_vars->scene08_inArcade = false;
		g_ngi->_sceneRect.top = 0;
		g_ngi->_sceneRect.bottom = 600;

		sceneHandler08_enterUp();
	}
}

void sceneHandler08_hideLadder() {
	g_ngi->_currentScene->findPictureObjectById(PIC_SC8_LADDER_D, 0)->_flags &= 0xFFFB;
}

void sceneHandler08_arcadeNow() {
	MovGraphLink *lnk = getCurrSceneSc2MotionController()->getGraphLink(sO_Stairway);

	g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping));

	g_vars->scene08_batuta->setStatic(ST_BTT_SLEEPS);

	if (lnk)
		lnk->_flags |= 0x20000000;
}

void sceneHandler08_resumeFlight() {
	g_vars->scene08_manOffsetY = 3;
	g_vars->scene08_stairsOffset = -39;
	g_vars->scene08_inAir = true;
	g_vars->scene08_stairsVisible = false;
}

int sceneHandler08_calcOffset(int off, int flag) {
	if (off > 0) {
		if (flag)
			return off * 31 / 10; // off * 3.1
		else
			return 5 * off;
	} else {
		return 5 * off;
	}
}

void sceneHandler08_pushCallback(int *par) {
	int y = g_ngi->_aniMan->pivotY() + g_ngi->_aniMan->getSomeXY().y;

	if (g_ngi->_aniMan->currStatics() && g_ngi->_aniMan->currStatics()->_id == ST_MAN8_FLYDOWN)
		y -= 25;

	*par = (y - 703) / 10;
	if (*par > 11) {
		*par = 11;
		g_vars->scene08_manOffsetY = 0;
	}
	if (*par >= 0)
		g_vars->scene08_manOffsetY -= sceneHandler08_calcOffset(*par, g_vars->scene08_manOffsetY < 0);
	else
		*par = 0;
}

int sceneHandler08_updateScreenCallback() {
	int res;

	res = g_ngi->drawArcadeOverlay(g_vars->scene08_inArcade);

	if (!res)
		g_ngi->_updateScreenCallback = nullptr;

	return res;
}

void sceneHandler08_startArcade() {
	g_vars->scene08_inArcade = true;
	g_vars->scene08_inAir = true;
	g_vars->scene08_flyingUp = false;
	g_vars->scene08_onBelly = false;

	getGameLoaderInteractionController()->disable();
	getCurrSceneSc2MotionController()->deactivate();

	g_vars->scene08_batuta->stopMovement();

	g_vars->scene08_vmyats->setCurStatics(g_vars->scene08_vmyats->getStatic(ST_VMT_MIN));
	g_vars->scene08_vmyats->setPos(382, 703);
	g_vars->scene08_vmyats->_z = 29;
	g_vars->scene08_vmyats->_callback2 = sceneHandler08_pushCallback;

	g_ngi->_aniMan = g_ngi->_currentScene->findAniObjectByCopy(ANI_MAN);

	g_vars->scene08_manOffsetY = 15;

	g_ngi->_currentScene->_y = 0;

	g_ngi->_updateScreenCallback = sceneHandler08_updateScreenCallback;
}

void sceneHandler08_airMoves() {
	if (g_ngi->_aniMan->isIdle() && !(g_ngi->_aniMan->_flags & 0x100)) {
		int x = g_ngi->_aniMan->pivotX();
		int y = g_ngi->_aniMan->pivotY();

		if (703 - g_ngi->_aniMan->getSomeXY().y - y < 150) {
			if (g_ngi->_aniMan->currStatics()) {
				if (g_ngi->_aniMan->currStatics()->_id == ST_MAN8_FLYDOWN) {
					y -= 25;

					g_ngi->_aniMan->setPos(x, y);
				}
			}

			g_ngi->_aniMan->setStatic(ST_MAN8_STAND);
			g_ngi->_aniMan->setPos(380, y);
			g_ngi->_aniMan->startMovement(MV_MAN8_JUMP, 0, -1);

		} else if (g_ngi->_aniMan->currStatics()) {
			if (g_ngi->_aniMan->currStatics()->_id == ST_MAN8_FLYUP) {
				g_ngi->_aniMan->startMovement(MV_MAN8_DRYGUP, 0, -1);

			} else if (g_ngi->_aniMan->currStatics()->_id == ST_MAN8_FLYDOWN) {
				g_ngi->_aniMan->startMovement(MV_MAN8_DRYGDOWN, 0, -1);
			}
		}
	}
}

void sceneHandler08_finishArcade() {
	g_vars->scene08_inArcade = false;

	getGameLoaderInteractionController()->enable();
	getCurrSceneSc2MotionController()->activate();
}

void sceneHandler08_jumpOff(Command *cmd) {
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	mq->addCommandToEnd(cmd->createClone());
	mq->setFlags(mq->getFlags() | 1);

	g_ngi->_globalMessageQueueList->addMessageQueue(mq);

	g_ngi->_aniMan->startMovement(MV_MAN8_JUMPOFF, mq->_listId, -1);

	sceneHandler08_finishArcade();
}

void sceneHandler08_standUp() {
	runQueue(QU_SC8_STANDUP, 1);
	g_vars->scene08_onBelly = false;
}

void sceneHandler08_jumpLogic(Command *cmd) {
	if (g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY) == PIC_SC8_LADDERD) {
		sceneHandler08_jumpOff(cmd);

		cmd->_cmd = kCmdNone;
	} else {
		sceneHandler08_standUp();
	}
}

void sceneHandler08_badLuck() {
	g_ngi->_currentScene->findPictureObjectById(PIC_SC8_LADDER, 0)->_flags &= 0xFFFB;

	g_ngi->_aniMan->setStatic(ST_MAN8_HANDSUP);
	g_ngi->_aniMan->setPos(376, 280);
	g_ngi->_aniMan->_z = 10;

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	Command *ex = new Command(g_ngi->_aniMan->_id, kCmdStartMovement, MV_MAN8_BADLUCK, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 2;
	ex->_param = g_ngi->_aniMan->_copyId;
	mq->addCommandToEnd(ex);

	mq->setFlags(mq->getFlags() | 1);
	mq->run(nullptr);

	g_ngi->setState(sO_StairsUp_8, g_ngi->getStateValue(sO_StairsUp_8, sO_NotBroken));

	g_vars->scene08_inAir = false;
}

void sceneHandler08_sitDown() {
	g_ngi->_aniMan->setPos(380, g_ngi->_aniMan->pivotY());

	g_ngi->_aniMan->setStatic(ST_MAN8_FLYDOWN);
	g_ngi->_aniMan->startMovement(MV_MAN8_SITDOWN, 0, -1);

	g_vars->scene08_vmyats->setStatic(ST_VMT_MIN);
	g_vars->scene08_vmyats->hide();

	g_vars->scene08_inAir = false;
	g_vars->scene08_onBelly = true;
}

void sceneHandler08_calcFlight() {
	int y = g_vars->scene08_manOffsetY + g_ngi->_aniMan->pivotY();

	g_ngi->_aniMan->setPos(g_ngi->_aniMan->pivotX(), y);

	g_vars->scene08_manOffsetY += 2;

	if (g_vars->scene08_manOffsetY < g_vars->scene08_stairsOffset)
		g_vars->scene08_manOffsetY = g_vars->scene08_stairsOffset;

	y = y + g_ngi->_aniMan->getSomeXY().y;

	if (g_ngi->_aniMan->currStatics() && g_ngi->_aniMan->currStatics()->_id == ST_MAN8_FLYDOWN)
		y -= 25;

	if (y <= g_vars->scene08_vmyats->pivotY()) {
		g_vars->scene08_vmyats->hide();
	} else {
		g_vars->scene08_vmyats->show1(-1, -1, -1, 0);

		if (!g_vars->scene08_vmyats->currMovement())
			g_vars->scene08_vmyats->startMovement(MV_VMT_DEF, 0, -1);
	}

	if (g_ngi->_aniMan->pivotY() <= 280 && g_vars->scene08_stairsVisible
		&& g_ngi->_aniMan->currStatics() && g_ngi->_aniMan->currStatics()->_id == ST_MAN8_HANDSUP) {
		sceneHandler08_badLuck();
	} else if (g_ngi->_aniMan->pivotY() > 236 || g_vars->scene08_stairsVisible
				|| !g_ngi->_aniMan->currStatics() || g_ngi->_aniMan->currStatics()->_id != ST_MAN8_HANDSUP) {
		if (g_ngi->_aniMan->currMovement() || g_ngi->_aniMan->pivotY() < 660
			|| (g_vars->scene08_vmyats->currMovement() && g_vars->scene08_vmyats->currMovement()->_curFrame > 0)
			|| abs(g_vars->scene08_manOffsetY) > 2) {
			if (g_vars->scene08_manOffsetY >= 0 && !g_ngi->_aniMan->currMovement()) {
				if (g_ngi->_aniMan->currStatics()->_id == ST_MAN8_HANDSUP)
					g_ngi->_aniMan->startMovement(MV_MAN8_HANDSDOWN, 0, -1);
				else
					g_ngi->_aniMan->setStatic(ST_MAN8_FLYDOWN);
			}

			if (g_ngi->_aniMan->pivotY() < 500 && !g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currStatics()->_id == ST_MAN8_FLYUP && g_vars->scene08_manOffsetY < 0)
				g_ngi->_aniMan->startMovement(MV_MAN8_HANDSUP, 0, -1);
		} else {
			sceneHandler08_sitDown();
		}
	} else {
		sceneHandler08_enterUp();
	}
}

void sceneHandler08_checkEndArcade() {
	if (g_vars->scene08_flyingUp) {
		int x = g_ngi->_aniMan->pivotX();
		int y = g_vars->scene08_manOffsetY + g_ngi->_aniMan->pivotY();

		if (!((g_vars->scene08_manOffsetY + g_ngi->_aniMan->pivotY()) % 3))
			g_vars->scene08_manOffsetY--;

		g_ngi->_aniMan->setPos(x, y);

		if (y < 80) {
			sceneHandler08_finishArcade();

			if (g_ngi->isDemo() && g_ngi->getLanguage() == Common::DE_DEU) {
				ModalDemo *demo = new ModalDemo;
				demo->launch();

				g_ngi->_modalObject = demo;

				return;
			}

			Command *ex = new Command(SC_8, kCmdMessage, 0, 0, 0, 0, 1, 0, 0, 0);
			ex->_messageNum = kMsgPreloadScene;
			ex->_excFlags |= 2;
			ex->_param = TrubaUp;

			ex->postMessage();
		}
	}
}

int sceneHandler08(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_CMN_WINARCADE:
		sceneHandler08_winArcade();
		break;

	case MSG_SC8_ENTERUP:
		sceneHandler08_enterUp();
		break;

	case MSG_SC8_HIDELADDER_D:
		sceneHandler08_hideLadder();
		break;

	case MSG_SC8_STANDUP:
		g_vars->scene08_manOffsetY = -10;
		g_vars->scene08_vmyats->setStatic(ST_VMT_MIN);
		g_vars->scene08_vmyats->setPos(382, 703);
		g_vars->scene08_vmyats->_z = 29;
		g_vars->scene08_vmyats->_callback2 = sceneHandler08_pushCallback;
		g_vars->scene08_inAir = true;
		break;

	case MSG_SC8_ARCADENOW:
		sceneHandler08_arcadeNow();
		break;

	case MSG_SC8_RESUMEFLIGHT:
		sceneHandler08_resumeFlight();
		break;

	case MSG_SC8_GETHIMUP:
		g_vars->scene08_manOffsetY = 0;
		g_vars->scene08_flyingUp = true;
		break;

	case MSG_STARTARCADE:
		sceneHandler08_startArcade();
		break;

	case kMsgLButtonDown:
		if (g_vars->scene08_inArcade) {
			if (g_vars->scene08_inAir) {
				sceneHandler08_airMoves();
				break;
			}
			if (g_vars->scene08_onBelly) {
				sceneHandler08_jumpLogic(cmd);
				break;
			}
		}
		break;

	case kMsgUpdate:
		{
			int res = 0;

			if (g_ngi->_aniMan2) {
				if (g_vars->scene08_inArcade) {
					int scHeight = g_ngi->_sceneRect.bottom - g_ngi->_sceneRect.top;

					if (g_ngi->_aniMan2->pivotY() < g_ngi->_sceneRect.top + 200) {
						g_ngi->_sceneRect.top = g_ngi->_aniMan2->pivotY() - 200;

						if (g_ngi->_sceneRect.top < 0)
							g_ngi->_sceneRect.top = 0;

						g_ngi->_sceneRect.bottom = scHeight + g_ngi->_sceneRect.top;
					}

					if (g_ngi->_aniMan2->pivotY() > g_ngi->_sceneRect.bottom - 350) {
						g_ngi->_sceneRect.bottom = g_ngi->_aniMan2->pivotY() + 350;
						g_ngi->_sceneRect.top = g_ngi->_aniMan2->pivotY() + 350 - scHeight;
					}
				} else {
					if (g_ngi->_aniMan2->pivotX() < g_ngi->_sceneRect.left + 200)
						g_ngi->_currentScene->_x = g_ngi->_aniMan2->pivotX() - g_ngi->_sceneRect.left - 300;

					if (g_ngi->_aniMan2->pivotX() > g_ngi->_sceneRect.right - 200)
						g_ngi->_currentScene->_x = g_ngi->_aniMan2->pivotX() - g_ngi->_sceneRect.right + 300;

					res = 1;
				}
			}

			g_ngi->_floaters->onUpdate();

			if (g_vars->scene08_inArcade) {
				if (g_vars->scene08_inAir)
					sceneHandler08_calcFlight();
			} else {
				Movement *mov = g_ngi->_aniMan->currMovement();

				if (mov) {
					if (mov->_id == MV_MAN_TOLADDERD && mov->_curFrame == 8)
						g_ngi->_aniMan->_z = 2;

					if (mov && mov->_id == MV_MAN_FROMLADDERUP && mov->_curFrame == 13)
						g_ngi->_aniMan->_z = 20;
				}

				g_ngi->_behaviorManager->update();
				g_ngi->startSceneTrack();
			}

			if (g_vars->scene08_flyingUp)
				sceneHandler08_checkEndArcade();

			if (g_vars->scene08_snoringCountdown > 0) {
				g_vars->scene08_snoringCountdown--;

				if (!g_vars->scene08_snoringCountdown) {
					g_ngi->playSound(SND_8_014, 0);

					g_vars->scene08_snoringCountdown = 71;
				}
			}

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
