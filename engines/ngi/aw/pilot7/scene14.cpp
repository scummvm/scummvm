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
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S14_1630 = 1630,
	ANI_S14_1618 = 1618,
	ANI_S14_2598 = 2598,
	ANI_S14_1615 = 1615,
	ANI_S14_1639 = 1639,

	// the shooter 1630
	ST_S14_1633 = 1633,
	ST_S14_1635 = 1635,
	MV_S14_1632 = 1632,
	MV_S14_1634 = 1634,
	MV_S14_1636 = 1636,
	MV_S14_2232 = 2232,
	MV_S14_2234 = 2234,
	MV_S14_2737 = 2737,

	// the ball 1615 (dropped) and 1639 (flying)
	ST_S14_1617 = 1617,
	ST_S14_1656 = 1656,
	ST_S14_1667 = 1667,
	MV_S14_1650 = 1650,
	MV_S14_1655 = 1655,

	MV_S14_1619 = 1619,
	MV_S14_1620 = 1620,
	MV_S14_1628 = 1628,
	MV_S14_1629 = 1629,

	QU_S14_1652 = 1652,
	QU_S14_1654 = 1654,
	QU_S14_1658 = 1658,
	QU_S14_1661 = 1661,
	QU_S14_1662 = 1662,
	QU_S14_2602 = 2602,
	QU_S14_3420 = 3420,

	SND_S14_3065 = 3065,
	SND_S14_3066 = 3066,
	SND_S14_3068 = 3068,

	MSG_SC14_1653 = 1653,
	MSG_SC14_1657 = 1657,
	MSG_SC14_1660 = 1660,
	MSG_SC14_1663 = 1663,
	MSG_SC14_1664 = 1664,
	MSG_SC14_1665 = 1665,
	MSG_SC14_1666 = 1666,
	MSG_SC14_1668 = 1668,
	MSG_SC14_1669 = 1669,
	MSG_SC14_2743 = 2743,
	MSG_SC14_3316 = 3316,
	MSG_SC14_3385 = 3385,
	MSG_SC14_513 = 513
};

int nKolDelay[5];
int nKolPhasePulldown;
int nKolPhasePullup;
int nShefPosDx;
int nBallServeX1;
int nBallServeY1;
int nBallBackX;
int nBallBackY;
int nKarbScore;
int nKarbBalls;

int stage; // 4836BC
int timerActive; // 4836B0
int delay; // 4836B4
int delayLeft; // 4836B8
int stageMovement; // 4836C0
int ballMovement; // 4836C4
MessageQueue *stageQueues[5]; // 4836C8
int queuesBuilt; // 4836F0

AniObject *ani1630;
AniObject *ani1618;
AniObject *ani2598;
AniObject *ani1615;
AniObject *ani1639;

int getInt(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

// the command of a queue: the parent, the kind, the message, then the wait and the flags
void addCommand(MessageQueue *mq, int parentId, int kind, int messageNum, int wait, int flags) {
	Command *cmd = new Command(parentId, kind, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = -1;
	cmd->_wait = wait;
	cmd->_excFlags |= flags;
	mq->addCommandToEnd(cmd);
}

// a command of a stage queue: only the flags are set
void addStageCommand(MessageQueue *mq, int parentId, int kind, int messageNum, int flags) {
	Command *cmd = new Command(parentId, kind, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= flags;
	mq->addCommandToEnd(cmd);
}

// scene14_afterMiss (41CCB0)
void scene14_afterMiss() {
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	addCommand(mq, ANI_S14_1618, kCmdStartMovement, MV_S14_1620, 1, 0);

	if (profile_getAmmo(g_profile, 0) > 0) {
		if (stage < 5) {
			addCommand(mq, 0, kCmdMessage, MSG_SC14_1669, 0, 1);
			addCommand(mq, ANI_S14_1618, kCmdStartMovement, MV_S14_1629, 1, 0);
		}

		addCommand(mq, 0, kCmdMessage, MSG_SC14_1657, 0, 1);
		addCommand(mq, 0, kCmdMessage, MSG_SC14_513, 0, 1);
	} else {
		addCommand(mq, 0, kCmdQueue, QU_S14_3420, 0, 1);
	}

	g_ngi->_globalMessageQueueList->addMessageQueue(mq);
	mq->next();
}

// scene14_afterHit (41CF70)
void scene14_afterHit() {
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	Command *cmd = new Command(ANI_S14_1639, kCmdShow, MV_S14_1650, 0, 0, 0, 1, 0, 0, 0);

	cmd->_x = nBallServeX1 - (stage - 1) * nShefPosDx;
	cmd->_y = nBallServeY1;
	cmd->_param = -1;
	cmd->_wait = 1;
	mq->addCommandToEnd(cmd);

	addCommand(mq, ANI_S14_1639, kCmdStartMovement, MV_S14_1650, 1, 0);
	addCommand(mq, ANI_S14_1618, kCmdStartMovement, MV_S14_1619, 1, 0);

	if (stage > 1) {
		addCommand(mq, 0, kCmdMessage, MSG_SC14_1668, 0, 1);
		addCommand(mq, ANI_S14_1618, kCmdStartMovement, MV_S14_1628, 1, 0);
	}

	addCommand(mq, 0, kCmdMessage, MSG_SC14_1657, 0, 1);
	addCommand(mq, 0, kCmdMessage, MSG_SC14_513, 0, 1);

	g_ngi->_globalMessageQueueList->addMessageQueue(mq);
	mq->next();
}

// scene14_flyBall (41D290)
void scene14_flyBall() {
	ani1639->setStatic(ST_S14_1667);
	ani1639->setPos(nBallBackX, nBallBackY);
	ani1639->setFlags(4);

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	addCommand(mq, ANI_S14_1639, kCmdHide, 0, 0, 1);

	g_ngi->_globalMessageQueueList->addMessageQueue(mq);
	ani1639->startMovement(ballMovement, mq->_listId, -1);

	if (stage == 1)
		scene14_afterMiss();

	g_ngi->playSound(SND_S14_3066, 0);
}

// scene14_missShot (41D440)
void scene14_missShot() {
	ani1630->setStatic(ST_S14_1633);
	ani1630->setQueue(nullptr);
	ani1615->setStatic(ST_S14_1617);
	ani1615->setFlags(4);

	game_setState(1, 0);
	timerActive = 0;
	g_ngi->_currentScene->runQueue(QU_S14_1661, 1);
	profile_useAmmo(g_profile, 0, 1);
}

// scene14_judgeShot (41D4F0)
void scene14_judgeShot() {
	const Movement *movement = ani1630->currMovement();
	const int id = movement ? static_cast<uint16>(movement->_id) : 0;
	const int frame = movement ? movement->_curFrame : 0;
	bool perfect = false;

	if (!movement) {
		if (ani1630->getStaticsId() == ST_S14_1635)
			perfect = true;
	} else if (id == MV_S14_1634 && frame > nKolPhasePulldown) {
		perfect = true;
	}

	if (!perfect && movement && id == MV_S14_1636 && frame < nKolPhasePullup)
		perfect = true;

	if (perfect) {
		ani1630->setStatic(ST_S14_1635);
		ani1630->setQueue(nullptr);
		game_setState(1, 0);
		timerActive = 0;
		g_ngi->_currentScene->runQueue(QU_S14_1662, 1);
		g_ngi->playSound(SND_S14_3065, 0);
		profile_addScore(g_profile, 0, stage);
		profile_useAmmo(g_profile, 0, 1);
		return;
	}

	if (movement && ((id == MV_S14_1634 && frame == nKolPhasePulldown) || (id == MV_S14_1636 && frame == nKolPhasePullup))) {
		game_setState(1, 0);
		g_ngi->_currentScene->runQueue(QU_S14_1658, 1);
		g_ngi->playSound(SND_S14_3068, 0);
		profile_useAmmo(g_profile, 0, 1);
		return;
	}

	scene14_missShot();
}

// scene14_startShot (41D580)
void scene14_startShot() {
	game_setState(1, 0);
	ani1618->startMovement(stageMovement, 0, -1);
}

// scene14_runStageQueue (41D5C0)
void scene14_runStageQueue() {
	// guard: the table has five stages
	if (ani1630->getMessageQueue() || stage < 1 || stage > 5)
		return;

	MessageQueue *mq = new MessageQueue(stageQueues[stage - 1], 0, 0);

	mq->run(ani1630);
}

// scene14_startTimer (41D640)
void scene14_startTimer() {
	timerActive = 1;
	delayLeft = delay;
}

// scene14_setStage (41D660)
void scene14_setStage() {
	static const int kStageMovements[5] = { 1623, 1624, 1625, 1626, 1627 };
	static const int kBallMovements[5] = { 1642, 1643, 1646, 1649, 1647 };

	if (stage < 1 || stage > 5)
		return;

	stageMovement = kStageMovements[stage - 1];
	ballMovement = kBallMovements[stage - 1];
	delay = nKolDelay[stage - 1];
}

// scene14_buildStageQueues (41D9D0)
void scene14_buildStageQueues(GameVar *var) {
	for (int i = 0; i < 5; i++) {
		GameVar *node = GameVar_getChildByAttrInt(var, "nShefPos", i + 1);

		if (stageQueues[i] && queuesBuilt)
			delete stageQueues[i];

		stageQueues[i] = new MessageQueue(i + 1);

		// guard: the original reads the children of the node without a test
		bool afterPulldown = false;

		for (GameVar *child = node ? node->_subVars : nullptr; child; child = child->_nextVarObj) {
			const char *type = GameVar_getAttrAsString(child, "type");

			// guard: the original passes the string to stricmp without a test
			if (!type)
				continue;

			if (!scumm_stricmp(type, "TAKEIT")) {
				addStageCommand(stageQueues[i], ANI_S14_1630, kCmdStartMovement, MV_S14_2232, 2);
			} else if (!scumm_stricmp(type, "PULLDOWN")) {
				addStageCommand(stageQueues[i], ANI_S14_1630, kCmdStartMovement, MV_S14_1634, 2);
				afterPulldown = true;
			} else if (!scumm_stricmp(type, "PULLUP")) {
				addStageCommand(stageQueues[i], ANI_S14_1630, kCmdStartMovement, MV_S14_1636, 2);
				afterPulldown = false;
			} else if (!scumm_stricmp(type, "DROPIT")) {
				if (!afterPulldown) {
					addStageCommand(stageQueues[i], ANI_S14_1630, kCmdStartMovement, MV_S14_2737, 2);
				} else {
					addStageCommand(stageQueues[i], 0, kCmdMessage, MSG_SC14_2743, 3);
					addStageCommand(stageQueues[i], ANI_S14_1630, kCmdStartMovement, MV_S14_2234, 2);
				}
			} else if (!scumm_stricmp(type, "PAUSE")) {
				addStageCommand(stageQueues[i], ANI_S14_1630, kCmdSetAniQueue, GameVar_getAttrAsInt(child, "nDelay"), 2);
			}
		}
	}

	queuesBuilt = 1;
}

} // End of anonymous namespace

// sceneHandler14 (41D770)
int sceneHandler14(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC14_1653:
		scene14_startTimer();
		break;
	case kMsgUpdate:
		if (timerActive && g_gameState == 4)
			scene14_runStageQueue();

		g_ngi->_behaviorManager->update();
		break;
	case kMsgLButtonDown:
		if (g_gameState & 4)
			scene14_startShot();

		break;
	case MSG_SC14_1657:
		scene14_setStage();
		break;
	case MSG_SC14_1660:
		scene14_afterHit();
		break;
	case MSG_SC14_1663:
		scene14_judgeShot();
		break;
	case MSG_SC14_1664:
		scene14_flyBall();
		break;
	case MSG_SC14_1665:
		scene14_afterMiss();
		break;
	case MSG_SC14_1666:
		if (stage == 1)
			scene14_afterMiss();

		break;
	case MSG_SC14_1668:
		stage--;
		break;
	case MSG_SC14_1669:
		stage++;
		break;
	case MSG_SC14_2743:
		ani1615->setStatic(ST_S14_1656);
		ani1615->setPos(ani1630->pivotX(), ani1630->pivotY());
		ani1615->setFlags(ani1615->_flags | 4);
		ani1615->startMovement(MV_S14_1655, 0, -1);
		break;
	case MSG_SC14_3316:
		if (profile_getScore(g_profile, 1) > 0) {
			ani2598->hide();
			ani1615->setFlags(ani1615->_flags | 4);
			ani1639->setFlags(ani1639->_flags | 4);
			g_ngi->_currentScene->runQueue(QU_S14_1652, 0);
			g_ngi->_currentScene->runQueue(QU_S14_1654, 0);
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
		} else {
			ani1615->hide();
			ani1639->hide();
			g_ngi->_currentScene->runQueue(QU_S14_2602, 0);
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
		}

		break;
	case MSG_SC14_3385:
		for (int i = 0; i < nKarbBalls; i++)
			profile_addScore(g_profile, 1, nKarbScore);

		break;
	default:
		break;
	}

	return 0;
}

// scene14_updateCursor (41D740)
int scene14_updateCursor() {
	updateCursorCommon();

	if (g_gameState & 4) {
		g_ngi->_cursorId = 381;
		return 381;
	}

	return g_ngi->_cursorId;
}

// scene14_loadSettings (41DDB0)
void scene14_loadSettings(Scene *sc, GameVar *var) {
	nKolDelay[0] = getInt(var, "nKolDelay1");
	nKolDelay[1] = getInt(var, "nKolDelay2");
	nKolDelay[2] = getInt(var, "nKolDelay3");
	nKolDelay[3] = getInt(var, "nKolDelay4");
	nKolDelay[4] = getInt(var, "nKolDelay5");
	nKolPhasePulldown = getInt(var, "nKolPhasePulldown");
	nKolPhasePullup = getInt(var, "nKolPhasePullup");
	nShefPosDx = getInt(var, "nShefPosDx");
	nBallServeX1 = getInt(var, "nBallServeX1");
	nBallServeY1 = getInt(var, "nBallServeY1");
	nBallBackX = getInt(var, "nBallBackX");
	nBallBackY = getInt(var, "nBallBackY");
	nKarbScore = getInt(var, "nKarbScore");
	nKarbBalls = getInt(var, "nKarbBalls");

	scene14_buildStageQueues(var);
}

// scene14_initScene (41DFF0)
void scene14_initScene(Scene *sc, int entrance) {
	ani1630 = sc->findAniObjectByCopy(ANI_S14_1630);
	ani1618 = sc->findAniObjectByCopy(ANI_S14_1618);
	ani2598 = sc->findAniObjectByCopy(ANI_S14_2598);
	ani1615 = sc->findAniObjectByCopy(ANI_S14_1615);
	ani1639 = sc->findAniObjectByCopy(ANI_S14_1639);

	delay = 50;
	delayLeft = 0;
	timerActive = 0;
	stage = 1;

	ani1618->hide();
	ani1630->hide();
	ani1615->hide();
	ani1639->hide();
}

} // End of namespace Pilot7

} // End of namespace NGI
