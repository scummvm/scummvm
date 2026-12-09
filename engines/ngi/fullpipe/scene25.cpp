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

void scene25_showBoardOnRightFar() {
	g_vars->scene25_board->show1(453, 557, MV_BRD25_RIGHT, 0);
	g_vars->scene25_board->_z = 28;
}

void scene25_showBoardOnRightClose() {
	g_vars->scene25_board->show1(632, 557, rMV_BRD25_RIGHT, 0);
	g_vars->scene25_board->_z = 28;
}

void scene25_initScene(Scene *sc, int entranceId) {
	g_vars->scene25_water = sc->findAniObjectById(ANI_WATER25, -1);
	g_vars->scene25_board = sc->findAniObjectById(ANI_BOARD25, -1);
	g_vars->scene25_drop = sc->findAniObjectById(ANI_DROP_25, -1);
	g_vars->scene25_water->setAlpha(0xa0);
	g_vars->scene25_drop->setAlpha(0xa0);
	g_vars->scene25_dudeIsOnBoard = false;

	if (g_ngi->getStateId(sO_Pool) < g_ngi->getStateValue(sO_Pool, sO_HalfFull)) {
		g_vars->scene25_waterIsPresent = false;

		g_vars->scene25_water->hide();
	} else {
		g_vars->scene25_waterIsPresent = true;

		g_ngi->playSound(SND_25_006, 1);
	}

	int boardState = g_ngi->getStateId(sO_Board_25);

	if (entranceId == TrubaRight) {
		if (boardState == g_ngi->getStateValue(sO_Board_25, sO_FarAway)) {
			scene25_showBoardOnRightFar();

			g_ngi->playSound(SND_25_029, 0);

			g_vars->scene25_boardIsSelectable = false;
		} else {
			if (boardState == g_ngi->getStateValue(sO_Board_25, sO_Nearby)
				|| boardState == g_ngi->getStateValue(sO_Board_25, sO_WithDudeOnRight))
				scene25_showBoardOnRightClose();
			g_vars->scene25_boardIsSelectable = false;
		}
	} else {
		if (boardState == g_ngi->getStateValue(sO_Board_25, sO_WithDudeOnLeft)) {
			if (g_ngi->usesXMLProject()) {
				if (!g_ngi->_inventory->getItemByName("ANI_INV_BOARD")->_counter)
					g_ngi->_inventory->addItem("ANI_INV_BOARD", 1);
			} else if (!getGameLoaderInventory()->getCountItemsWithId(ANI_INV_BOARD)) {
				getGameLoaderInventory()->addItem(ANI_INV_BOARD, 1);
				getGameLoaderInventory()->recalcItemPos();
			}
		} else {
			g_vars->scene25_boardIsSelectable = true;
		}
	}

	g_vars->scene25_beardersAreThere = false;
	g_vars->scene25_beardersCounter = 0;
}

int scene25_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_vars->scene25_waterIsPresent) {
		int inv = getGameLoaderInventory()->getSelectedItemId();

		if (g_ngi->_objectIdAtCursor == ANI_WATER25) {
			if ((g_vars->scene25_boardIsSelectable && (!inv || inv == ANI_INV_BOARD)) || (g_vars->scene25_dudeIsOnBoard && (inv == ANI_INV_LOPAT || !inv)))
				g_ngi->_cursorId = (g_ngi->_cursorId != PIC_CSR_DEFAULT) ? PIC_CSR_ITN_INV : PIC_CSR_ITN;
		} else if (g_ngi->_objectIdAtCursor == ANI_BOARD25 && (!inv || inv == ANI_INV_SWAB || inv == ANI_INV_BROOM || inv == ANI_INV_LOPAT)) {
			g_ngi->_cursorId = (g_ngi->_cursorId != PIC_CSR_DEFAULT) ? PIC_CSR_ITN_INV : PIC_CSR_ITN;
		}
	}

	return g_ngi->_cursorId;
}

void scene25_setupWater(Scene *a1, int entranceId) {
	if (g_vars->scene25_waterIsPresent) {
		g_ngi->_behaviorManager->enableAni(g_vars->scene25_drop, ST_DRP25_EMPTY, QU_DRP25_TOFLOOR, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene25_drop, ST_DRP25_EMPTY, QU_DRP25_TOWATER, 1);

		if (entranceId != TrubaRight)
			g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_25"), "MUSIC2", 0);
	} else {
		g_ngi->_behaviorManager->enableAni(g_vars->scene25_drop, ST_DRP25_EMPTY, QU_DRP25_TOFLOOR, 1);
		g_ngi->_behaviorManager->enableAni(g_vars->scene25_drop, ST_DRP25_EMPTY, QU_DRP25_TOWATER, 0);
	}
}

void sceneHandler25_doStopBeardeds() {
	g_vars->scene25_beardersAreThere = false;

	g_vars->scene25_bearders.clear();
}

void sceneHandler25_doStartBeardeds() {
	g_vars->scene25_bearders.clear();
	g_vars->scene25_beardersCounter = 0;

	AniObject *bearded = g_ngi->findScene(SC_COMMON)->findAniObjectById(ANI_BEARDED_CMN, -1);

	for (int i = 0; i < 3; i++) {
		AniObject *ani = new AniObject(bearded);

		g_vars->scene25_bearders.push_back(ani);

		ani->setCurStatics(ani->getStatic(ST_BRDCMN_EMPTY));

		g_ngi->_currentScene->addStaticAni(ani, 1);
	}

	g_vars->scene25_beardersAreThere = true;
}

void sceneHandler25_enterMan() {
	if (g_vars->scene25_waterIsPresent) {
		runQueue(QU_SC25_ENTERUP_WATER, 1);

		getCurrSceneSc2MotionController()->deactivate();
	} else {
		runQueue(QU_SC25_ENTERUP_FLOOR, 1);
	}
}

void sceneHandler25_enterTruba() {
	PicAniInfo info;

	g_ngi->_aniMan->getPicAniInfo(info);
	g_ngi->_aniMan->resetQueue();
	g_ngi->_aniMan->setStatic(g_ngi->_aniMan->currStatics()->_staticsId);

	int x = g_ngi->_aniMan->pivotX();
	int y = g_ngi->_aniMan->pivotY();

	g_ngi->_aniMan->setPicAniInfo(info);

	int id = g_ngi->_aniMan->currStatics()->_staticsId;
	int qid = 0;

	if (id == ST_MAN25_ONBOARD && x == 634 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD);

		qid = QU_SC25_MANTOTRUBA;
	} else if (id == (ST_MAN25_ONBOARD|0x4000) && x == 632 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD|0x4000);

		qid = QU_SC25_MANTOTRUBA_R;
	}

	if (qid) {
		runQueue(qid, 1);
		g_vars->scene25_sneezeFlipper = false;
	}
}

void sceneHandler25_saveEntrance(int value) {
	g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES")->getSubVarByName("SAVEGAME")->setSubVarAsInt("Entrance", value);
}

void sceneHandler25_toLadder() {
	PicAniInfo info;

	g_ngi->_aniMan->getPicAniInfo(info);
	g_ngi->_aniMan->resetQueue();
	g_ngi->_aniMan->setStatic(g_ngi->_aniMan->currStatics()->_staticsId);

	int x = g_ngi->_aniMan->pivotX();
	int y = g_ngi->_aniMan->pivotY();

	g_ngi->_aniMan->setPicAniInfo(info);

	int id = g_ngi->_aniMan->currStatics()->_staticsId;
	int qid = 0;

	if (id == ST_MAN25_ONBOARD && x == 307 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD);

		qid = QU_SC25_BACKTOLADDER;
	} else if (id == (ST_MAN25_ONBOARD|0x4000) && x == 192 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD|0x4000);

		qid = QU_SC25_BOARDTOLADDER;
	}

	if (qid) {
		runQueue(qid, 1);
		g_vars->scene25_dudeIsOnBoard = false;
		g_vars->scene25_boardIsSelectable = true;
		g_vars->scene25_sneezeFlipper = false;

		sceneHandler25_saveEntrance(TrubaUp);
	}
}

void sceneHandler25_animateBearders() {
	if (g_ngi->_rnd.getRandomNumber(32767) < 218) {
		MessageQueue *mq;

		mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC25_BEARDED), 0, 1);

		mq->setObjectCopy(-1, g_vars->scene25_bearders[0]->_copyId);
		mq->getCommandByIndex(0)->_x = g_ngi->_rnd.getRandomNumber(650) + 100;
		mq->run(nullptr);

		g_vars->scene25_beardersCounter = 0;

		if (g_ngi->_rnd.getRandomNumber(32767) < 0x1FFF) {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC25_BEARDED2), 0, 1);

			mq->setObjectCopy(-1, g_vars->scene25_bearders[1]->_copyId);
			mq->getCommandByIndex(0)->_x = g_ngi->_rnd.getRandomNumber(650) + 100;
			mq->run(nullptr);

			if (g_ngi->_rnd.getRandomNumber(32767) < 8191) {
				mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC25_BEARDED3), 0, 1);

				mq->setObjectCopy(-1, g_vars->scene25_bearders[2]->_copyId);
				mq->getCommandByIndex(0)->_x = g_ngi->_rnd.getRandomNumber(650) + 100;
				mq->run(nullptr);
			}
		}
	}
}

void sceneHandler25_sneeze() {
	if (g_ngi->_rnd.getRandomNumber(32767) % 10) {
		if (g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN25_ONBOARD) {
			g_ngi->_aniMan->startMovement(MV_MAN25_ONBOARD, 0, -1);
		} else if (g_ngi->_aniMan->currStatics()->_staticsId == (ST_MAN25_ONBOARD|0x4000)) {
			g_ngi->_aniMan->startMovement(rMV_MAN25_ONBOARD, 0, -1);
		}
	} else if (g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN25_ONBOARD) {
		g_ngi->_aniMan->startMovement(MV_MAN25_CHIH, 0, -1);
	} else if (g_ngi->_aniMan->currStatics()->_staticsId == (ST_MAN25_ONBOARD|0x4000)) {
		g_ngi->_aniMan->startMovement(rMV_MAN25_CHIH, 0, -1);
	}
}

void sceneHandler25_rowShovel() {
	PicAniInfo info;

	g_ngi->_aniMan->getPicAniInfo(info);
	g_ngi->_aniMan->resetQueue();
	g_ngi->_aniMan->setStatic(g_ngi->_aniMan->currStatics()->_staticsId);

	int x = g_ngi->_aniMan->pivotX();
	int y = g_ngi->_aniMan->pivotY();

	g_ngi->_aniMan->setPicAniInfo(info);

	int id = g_ngi->_aniMan->currStatics()->_staticsId;
	int qid = 0;

	if (id == ST_MAN25_ONBOARD && x == 370 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD);

		qid = QU_SC25_ROWTOTRUBA;
	} else if (id == (ST_MAN25_ONBOARD|0x4000) && x == 632 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD|0x4000);

		qid = QU_SC25_ROWTOLADDER;

		g_ngi->playSound(SND_25_030, 0);
	}

	if (qid) {
		runQueue(qid, 1);

		g_vars->scene25_sneezeFlipper = false;
	}
}

void sceneHandler25_rowHand() {
	PicAniInfo info;

	g_ngi->_aniMan->getPicAniInfo(info);
	g_ngi->_aniMan->resetQueue();
	g_ngi->_aniMan->setStatic(g_ngi->_aniMan->currStatics()->_staticsId);

	int x = g_ngi->_aniMan->pivotX();
	int y = g_ngi->_aniMan->pivotY();

	g_ngi->_aniMan->setPicAniInfo(info);

	int id = g_ngi->_aniMan->currStatics()->_staticsId;
	int qid = 0;

	if (id == ST_MAN25_ONBOARD && x == 370 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD);

		qid = QU_SC25_TRYROWHAND;
	} else if (id == (ST_MAN25_ONBOARD|0x4000) && x == 632 && y == 502) {
		g_ngi->_aniMan->setStatic(ST_MAN25_ONBOARD|0x4000);

		qid = QU_SC25_TRYROWHAND_R;
	}

	if (qid) {
		runQueueByIdWithAni(g_ngi->_aniMan, qid, 1);
		g_vars->scene25_sneezeFlipper = false;
	}
}

void sceneHandler25_putBoard() {
	if (g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_STANDLADDER
		|| g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_LADDERDOWN_R) {
		g_ngi->_aniMan->setStatic(ST_MAN_STANDLADDER);
		g_ngi->_aniMan->setPos(281, 481);

		runQueue(QU_SC25_PUTBOARD, 1);

		g_vars->scene25_dudeIsOnBoard = true;
		g_vars->scene25_sneezeFlipper = false;
		g_vars->scene25_boardIsSelectable = false;
	}
}

void sceneHandler25_tryWater() {
	if (g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_STANDLADDER
		|| g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_LADDERDOWN_R) {
		g_ngi->_aniMan->setStatic(ST_MAN_STANDLADDER);

		runQueue(QU_SC25_TRYWATER, 1);
	}
}

void sceneHandler25_tryRow(int obj) {
	PicAniInfo info;

	g_ngi->_aniMan->getPicAniInfo(info);
	g_ngi->_aniMan->resetQueue();
	g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

	int x = g_ngi->_aniMan->pivotX();
	int y = g_ngi->_aniMan->pivotY();

	g_ngi->_aniMan->setPicAniInfo(info);

	int qid = 0;

	if (x == 788 && y == 468) {
		if (g_vars->scene25_board->currStatics()->_staticsId == ST_BRD25_RIGHT2) {
			if (obj == ANI_INV_BROOM) {
				g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

				qid = QU_SC25_TRYBROOM;
			}
			if (obj == ANI_INV_LOPAT) {
				g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

				qid = QU_SC25_TRYSPADE;
			}

			if (qid) {
				runQueue(qid, 1);

				g_ngi->playSound(SND_25_028, 0);

				return;
			}

			if (obj == ANI_INV_SWAB) {
				g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

				runQueue(QU_SC25_TRYSWAB, 1);
			} else if (!obj) {
				g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

				runQueueByIdWithAni(g_ngi->_aniMan, QU_SC25_TRYHAND, 1);

				g_ngi->playSound(SND_25_028, 0);
			}
		} else if (g_vars->scene25_board->currStatics()->_staticsId == (ST_BRD25_RIGHT2 | 0x4000) && !obj) {
			g_ngi->_aniMan->setStatic(ST_MAN_RIGHT | 0x4000);

			runQueue(QU_SC25_TRUBATOBOARD, 1);

			g_vars->scene25_dudeIsOnBoard = true;
		}
	}
}

void sceneHandler25_ladderUp() {
	if (g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_STANDLADDER
		|| g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_LADDERDOWN_R) {
		g_ngi->_aniMan->setStatic(ST_MAN_STANDLADDER);

		runQueue(QU_SC25_LADDERUP, 1);
	}
}

void sceneHandler25_backToPipe() {
	if (!g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currStatics()->_staticsId == (ST_MAN_RIGHT|0x4000)) {
		g_ngi->_aniMan->setStatic(ST_MAN_RIGHT|0x4000);

		runQueue(QU_SC25_BACKTOTRUBA, 1);
	}
}

void sceneHandler25_walkOnLadder(AniObject *ani, Common::Point *pnt, MessageQueue *mq, int flag) {
	int aniY = ani->pivotY();
	int newx = 0, newy = 0;
	Common::Point point;
	Command *ex;

	if (flag) {
		if (ani->currMovement()) {
			point = ani->currMovement()->getMovementSize(0, ani->currMovement()->_curFrame);
			newx = point.x;
			aniY = ani->pivotY() - point.y;
		}
	}

	int pntx = pnt->x;
	int pnty = pnt->y;
	int numObsolete = -1;
	int minDistance = 20000;
	Command *lastEx = nullptr;

	for (uint i = 0; i < mq->getCount(); i++) {
		int curDistance = abs(pnty - aniY);

		ex = mq->getCommandByIndex(i);

		if (ex->_cmd == kCmdStartMovement && ani->_id == ex->_parentId) {
			if (ex->_excFlags & 0x10000) {
				if (ex->_messageNum == MV_MAN_TOLADDER)
					ex->_messageNum = MV_MAN_TOLADDER2;
				if (ex->_messageNum == MV_MAN_STARTLADDER)
					ex->_messageNum = MV_MAN_STARTLADDER2;
				if (ex->_messageNum == MV_MAN_GOLADDER)
					ex->_messageNum = MV_MAN_GOLADDER2;
				if (ex->_messageNum == MV_MAN_STOPLADDER)
					ex->_messageNum = MV_MAN_STOPLADDER2;
			}

			if (curDistance < minDistance || numObsolete < 0) {
				numObsolete = i;
				minDistance = curDistance;
				lastEx = ex;
				newx = pntx;
				newy = pnty;
			}

			point = ani->getMovement(ex->_messageNum)->getMovementSize(0, -1);
			pntx += point.x;
			pnty += point.y;
		}
	}

	for (int i = 0; i < numObsolete; i++)
		mq->removeCommand(0, 1);

	ex = new Command(ani->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

	ex->_z = 256;
	ex->_messageNum = 0;
	ex->_excFlags |= 3;

	mq->addCommandToEnd(ex);

	if (flag && ani->currMovement() && ani->currMovement()->_id == mq->getCommandByIndex(0)->_messageNum) {
		mq->removeCommand(0, 1);

		int movId = ani->currMovement()->_id;
		int idx = ani->currMovement()->_curFrame;

		ani->setStatic(ani->currMovement()->_prevStatic->_staticsId);
		ani->setPos(newx, newy);

		ani->startMovement(movId, mq->_id, -1);

		ani->currMovement()->setCurFrame(idx);
	} else {
		if (!lastEx)
			error("sceneHandler25_walkOnLadder(): Incorrect state. Please report this to sev");

		ani->setStatic(ani->getMovement(lastEx->_messageNum)->_prevStatic->_staticsId);
		ani->setPos(newx, newy);
		ani->restartMessageQueue(mq);
	}

	ani->_flags |= 0x100;
}

bool sceneHandler25_isOnLadder(Command *cmd) {
	if ((g_ngi->_aniMan->currMovement() && g_ngi->_aniMan->currMovement()->_id == MV_MAN_GOLADDERDOWN)
		|| g_ngi->_aniMan->currStatics()->_staticsId == ST_MAN_GOLADDERD) {
		Interact *inter = getGameLoaderInteractionController()->findInteraction(PIC_SC25_LADDERDOWN, ANI_MAN, cmd->_param);

		if (!inter)
			return 0;

		MessageQueue *mq = new MessageQueue(inter->_messageQueue, 0, 1);
		PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(PIC_SC25_LADDERDOWN, 0);
		Common::Point point;

		point.x = inter->_heroOffsetX + pic->_x;
		point.y = inter->_heroOffsetY + pic->_y;

		mq->setFlags(mq->getFlags() | 1);

		sceneHandler25_walkOnLadder(g_ngi->_aniMan, &point, mq, 0);

		return true;
	} else {
		return false;
	}
}

int sceneHandler25(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC25_STOPBEARDEDS:
		sceneHandler25_doStopBeardeds();
		break;

	case MSG_SC25_STARTBEARDEDS:
		sceneHandler25_doStartBeardeds();
		break;

	case MSG_SC25_ENTERMAN:
		sceneHandler25_enterMan();
		break;

	case MSG_SC25_ENTERTRUBA:
		sceneHandler25_enterTruba();
		break;

	case MSG_SC25_TOLADDER:
		sceneHandler25_toLadder();
		break;

	case MSG_BRD_TURN:
		switch (g_ngi->_rnd.getRandomNumber(3)) {
		case 0:
			g_ngi->playSound(SND_25_025, 0);
			break;

		case 1:
			g_ngi->playSound(SND_25_026, 0);
			break;

		case 2:
		default:
			g_ngi->playSound(SND_25_027, 0);
			break;
		}
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();
			int y = g_ngi->_aniMan2->pivotY();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;

			if (!g_vars->scene25_waterIsPresent) {
				if (y < g_ngi->_sceneRect.top + 200)
					g_ngi->_currentScene->_y = y - 300 - g_ngi->_sceneRect.top;

				if (y > g_ngi->_sceneRect.bottom - 200)
					g_ngi->_currentScene->_y = y + 300 - g_ngi->_sceneRect.bottom;
			}
		}

		if (g_vars->scene25_beardersAreThere) {
			g_vars->scene25_beardersCounter++;

			if (g_vars->scene25_beardersCounter >= 120)
				sceneHandler25_animateBearders();
		}

		g_ngi->_behaviorManager->update();
		g_ngi->startSceneTrack();

		if (g_vars->scene25_waterIsPresent && !g_vars->scene25_water->currMovement())
			g_vars->scene25_water->startMovement(MV_WTR25_FLOW, 0, -1);

		if (g_vars->scene25_dudeIsOnBoard && !g_ngi->_aniMan->currMovement() && g_vars->scene25_sneezeFlipper)
			sceneHandler25_sneeze();

		g_vars->scene25_sneezeFlipper = true;

		if (g_vars->scene25_board->_flags & 4) {
			if (!g_vars->scene25_board->currMovement()) {
				if (g_vars->scene25_board->currStatics()->_staticsId & 0x4000)
					g_vars->scene25_board->startMovement(rMV_BRD25_RIGHT, 0, -1);
				else
					g_vars->scene25_board->startMovement(MV_BRD25_RIGHT, 0, -1);
			}
		}
		break;

	case kMsgLButtonDown:
		{
			int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (!g_vars->scene25_waterIsPresent) {
				if ((picId == PIC_SC25_LADDERUP || picId == PIC_SC25_LADDERDOWN) && sceneHandler25_isOnLadder(cmd))
					cmd->_cmd = kCmdNone;

				return 0;
			}

			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (ani) {
				if (g_ngi->_aniMan != ani) {
					if (g_ngi->_aniMan->isIdle()) {
						if (!(g_ngi->_aniMan->_flags & 0x100)) {
							if (ani->_id == ANI_WATER25) {
								if (g_vars->scene25_dudeIsOnBoard) {
									if (cmd->_param == ANI_INV_LOPAT) {
										sceneHandler25_rowShovel();
										return 0;
									}

									if (!cmd->_param) {
										sceneHandler25_rowHand();
										return 0;
									}
								} else {
									if (cmd->_param == ANI_INV_BOARD) {
										sceneHandler25_putBoard();
										return 0;
									}

									if (!cmd->_param) {
										sceneHandler25_tryWater();
										return 0;
									}
								}
							} else if (ani->_id == ANI_BOARD25) {
								sceneHandler25_tryRow(cmd->_param);
								return 0;
							}
							return 0;
						}
					}
				}
			}

			if (picId == PIC_SC25_LADDERUP && sceneHandler25_isOnLadder(cmd))
				cmd->_cmd = kCmdNone;

			if (!g_ngi->_aniMan->isIdle() || (g_ngi->_aniMan->_flags & 0x100))
				return 0;

			if (g_vars->scene25_dudeIsOnBoard) {
				if (picId == PIC_SC25_RTRUBA && !cmd->_param) {
					sceneHandler25_enterTruba();
					return 0;
				}
			} else {
				if (picId != PIC_SC25_RTRUBA) {
					if (picId == PIC_SC25_LADDERUP && !cmd->_param)
						sceneHandler25_ladderUp();
					return 0;
				}

				if (!cmd->_param) {
					sceneHandler25_backToPipe();
					return 0;
				}
			}
			if (g_vars->scene25_dudeIsOnBoard) {
				if (picId != PIC_SC25_LADDERUP || cmd->_param)
					return 0;

				sceneHandler25_toLadder();
				return 0;
			}

			if (picId == PIC_SC25_LADDERUP && !cmd->_param) {
				sceneHandler25_ladderUp();
			}
		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace NGI
