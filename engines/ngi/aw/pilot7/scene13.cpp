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
#include "ngi/anihandler.h"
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
	ANI_S13_1681 = 1681,
	ANI_S13_1672 = 1672,
	ANI_S13_1696 = 1696,
	ANI_S13_1701 = 1701,

	// Kolleague
	ST_S13_1687 = 1687,
	ST_S13_1683 = 1683,
	ST_S13_1685 = 1685,
	MV_S13_1682 = 1682,
	MV_S13_1684 = 1684,
	MV_S13_1689 = 1689,
	MV_S13_1690 = 1690,
	MV_S13_1700 = 1700,

	// Karbofos
	ST_S13_1675 = 1675,

	// the ball mark
	ST_S13_1698 = 1698,
	MV_S13_1697 = 1697,

	// the ball
	ST_S13_1703 = 1703,
	ST_S13_1706 = 1706,

	QU_S13_1718 = 1718,
	QU_S13_1726 = 1726,
	QU_S13_1743 = 1743,
	QU_S13_3419 = 3419,

	SND_S13_3043 = 3043,
	SND_S13_3044 = 3044,
	SND_S13_3047 = 3047,
	SND_S13_3048 = 3048,

	MSG_SC13_1720 = 1720,
	MSG_SC13_1722 = 1722,
	MSG_SC13_1723 = 1723,
	MSG_SC13_1724 = 1724,
	MSG_SC13_1725 = 1725,
	MSG_SC13_1727 = 1727,
	MSG_SC13_1728 = 1728,
	MSG_SC13_1729 = 1729,
	MSG_SC13_1730 = 1730,
	MSG_SC13_1731 = 1731,
	MSG_SC13_1732 = 1732,
	MSG_SC13_1740 = 1740,
	MSG_SC13_1741 = 1741,
	MSG_SC13_1742 = 1742,

	// the bits of ballState (483654)
	kBallToKol = 2,
	kBallFromKarbLow = 4,
	kBallToKarb = 8,
	kBallFromKarbHigh = 0x10
};

int nKolWalkX1;
int nKolWalkX2;
int nKolWalkY;
int nMouseThresholdDx;
int nKarbShowJumpDx;
int nKarbShowJumpDy;
int nKarbShowHitDx;
int nKarbShowHitDy;
int nKarbShowServeDx;
int nKarbShowServeDy;
int nKarbServeX1;
int nKarbServeY1;
int nKarbServeX2;
int nKarbServeY2;
int nKarbZ;
int nKarbCatches;
int nBallShowKarbserveDx;
int nBallShowKarbserveDy;
int nBallShowKolshootDx;
int nBallShowKolshootDy;
int nBallKolZ;
int nBallKarbZ;
int nBallOutZ;
int nBallDestKarbshootDx;
int nKolCatchDx;
int nKolBumpDy;
int nKolCatchKarbPhase1;
int nKolCatchKarbPhase2;
int nKolCatchShefPhase1;
int nKolCatchShefPhase2;
int nZoneX1;
int nZoneX2;
int nZoneX3;
int nBallKtoshX1;
int nBallKtoshY1;
int nBallKtoshX2;
int nBallKtoshX3;
int nBallKtoshX4;
int nBallKtoshDx;
int nBallKtoshDy;
int nBallShtokarbX1;
int nBallShtokarbY1;
int nBallShtokarbX2;
int nBallKtoshOutX1;
int nBallKtoshOutY1;
int nBallKtoshOutX2;

int kolX;
int targetX;
int lastMouseX; // 483640
int serveStartX; // 483644
int catchesLeft;
int ballX; // 48364C
int ballDestX; // 483650
int ballState; // 483654
int serveReady; // 483658

AniObject *ani1672;
AniObject *ani1681;
AniObject *ani1696;
AniObject *ani1701;

struct Setting {
	const char *_name;
	int *_value;
};

const Setting kSettings[] = {
	{ "nKolWalkX1", &nKolWalkX1 },
	{ "nKolWalkX2", &nKolWalkX2 },
	{ "nKolWalkY", &nKolWalkY },
	{ "nMouseThresholdDx", &nMouseThresholdDx },
	{ "nKarbShowJumpDx", &nKarbShowJumpDx },
	{ "nKarbShowJumpDy", &nKarbShowJumpDy },
	{ "nKarbShowHitDx", &nKarbShowHitDx },
	{ "nKarbShowHitDy", &nKarbShowHitDy },
	{ "nKarbShowServeDx", &nKarbShowServeDx },
	{ "nKarbShowServeDy", &nKarbShowServeDy },
	{ "nKarbServeX1", &nKarbServeX1 },
	{ "nKarbServeY1", &nKarbServeY1 },
	{ "nKarbServeX2", &nKarbServeX2 },
	{ "nKarbServeY2", &nKarbServeY2 },
	{ "nKarbZ", &nKarbZ },
	{ "nKarbCatches", &nKarbCatches },
	{ "nBallShowKarbserveDx", &nBallShowKarbserveDx },
	{ "nBallShowKarbserveDy", &nBallShowKarbserveDy },
	{ "nBallShowKolshootDx", &nBallShowKolshootDx },
	{ "nBallShowKolshootDy", &nBallShowKolshootDy },
	{ "nBallKolZ", &nBallKolZ },
	{ "nBallKarbZ", &nBallKarbZ },
	{ "nBallOutZ", &nBallOutZ },
	{ "nBallDestKarbshootDx", &nBallDestKarbshootDx },
	{ "nKolCatchDx", &nKolCatchDx },
	{ "nKolBumpDy", &nKolBumpDy },
	{ "nKolCatchKarbPhase1", &nKolCatchKarbPhase1 },
	{ "nKolCatchKarbPhase2", &nKolCatchKarbPhase2 },
	{ "nKolCatchShefPhase1", &nKolCatchShefPhase1 },
	{ "nKolCatchShefPhase2", &nKolCatchShefPhase2 },
	{ "nZoneX1", &nZoneX1 },
	{ "nZoneX2", &nZoneX2 },
	{ "nZoneX3", &nZoneX3 },
	{ "nBallKtoshX1", &nBallKtoshX1 },
	{ "nBallKtoshY1", &nBallKtoshY1 },
	{ "nBallKtoshX2", &nBallKtoshX2 },
	{ "nBallKtoshX3", &nBallKtoshX3 },
	{ "nBallKtoshX4", &nBallKtoshX4 },
	{ "nBallKtoshDx", &nBallKtoshDx },
	{ "nBallKtoshDy", &nBallKtoshDy },
	{ "nBallShtokarbX1", &nBallShtokarbX1 },
	{ "nBallShtokarbY1", &nBallShtokarbY1 },
	{ "nBallShtokarbX2", &nBallShtokarbX2 },
	{ "nBallKtoshOutX1", &nBallKtoshOutX1 },
	{ "nBallKtoshOutY1", &nBallKtoshOutY1 },
	{ "nBallKtoshOutX2", &nBallKtoshOutX2 }
};

int msvcRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

int getInt(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

// the id of the running movement of the animation (the original reads it without a test)
int movementId(AniObject *ani) {
	const Movement *movement = ani->currMovement();

	return movement ? static_cast<uint16>(movement->_id) : 0;
}

// the command of a queue that starts a movement (parent, kind, message) or sends a message
Command *makeCommand(int parentId, int kind, int messageNum) {
	return new Command(parentId, kind, messageNum, 0, 0, 0, 1, 0, 0, 0);
}

// the queue starts at once: the global list owns it
void startQueue(MessageQueue *mq) {
	g_ngi->_globalMessageQueueList->addMessageQueue(mq);
	mq->next();
}

// the position of the animation: the one of its movement while it runs
Common::Point aniPosition(AniObject *ani) {
	const Movement *movement = ani->currMovement();

	if (movement)
		return Common::Point(movement->pivotX(), movement->pivotY());

	return Common::Point(ani->pivotX(), ani->pivotY());
}

// scene13_karbSwing (41AD50)
void scene13_karbSwing() {
	const bool second = ani1672->getStaticsId() == ST_S13_1675;
	bool inZone = false;

	if (!second) {
		if (kolX > nZoneX1 && kolX < nZoneX2)
			inZone = true;
	} else if (kolX > nZoneX2 && kolX < nZoneX3) {
		inZone = true;
	}

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	mq->setFlags(mq->getFlags() | 1);

	int movement;

	if (inZone)
		movement = (second ? 1 : 0) + 1679;
	else
		movement = (second ? 1 : 0) + 1677;

	Command *cmd = makeCommand(ANI_S13_1672, kCmdStartMovement, movement);

	cmd->_excFlags |= 2;
	cmd->_param = -1;
	mq->addCommandToEnd(cmd);

	cmd = makeCommand(ANI_S13_1672, kCmdStartMovement, (second ? 3 : 0) + 1673);
	cmd->_excFlags |= 2;
	cmd->_param = -1;
	mq->addCommandToEnd(cmd);

	startQueue(mq);
}

// scene13_ballToKarb (41AF20)
void scene13_ballToKarb() {
	const Movement *movement = ani1672->currMovement();
	bool flagA = false;
	bool running = false;

	if (!movement) {
		if (ani1672->getStaticsId() == ST_S13_1675)
			flagA = true;
	} else {
		if (static_cast<uint16>(movement->_id) == 1676)
			flagA = true;

		running = true;
	}

	int ballMovement;

	if (kolX < nZoneX1) {
		ballMovement = (flagA ? 0x1D : 0) + 1707;
	} else if (kolX < nZoneX2) {
		if (!running)
			ballMovement = (flagA ? 0x19 : 0) + 1710;
		else
			ballMovement = 1737;
	} else if (kolX < nZoneX3) {
		if (!running)
			ballMovement = (flagA ? 0x16 : 0) + 1712;
		else
			ballMovement = 1717;
	} else {
		ballMovement = (flagA ? 0x14 : 0) + 1713;
	}

	const int x = nBallKtoshDx + kolX;
	const int y = nBallKtoshDy + nKolWalkY;
	Movement *ballMov = ani1701->getMovement(ballMovement);

	// guard: the original has no test
	if (!ballMov || !ballMov->_prevStatic || !ballMov->_nextStatic)
		return;

	ani1701->setStatic(ballMov->_prevStatic->_id);
	ani1701->setPos(x, y);
	ani1701->_z = nBallKolZ;
	ani1701->setFlags(4);

	AniHandler handler;

	handler.attachObject(ANI_S13_1701);

	MakeQueueStruct make;

	make.ani = ani1701;
	make.staticsId2 = ballMov->_nextStatic->_id;

	if (running) {
		if (flagA) {
			make.x1 = nBallKtoshOutX1;
			make.y1 = nBallKtoshOutY1;
		} else {
			make.x1 = nBallKtoshOutX2;
			make.y1 = nBallKtoshOutY1;
		}
	} else {
		if (flagA)
			make.x1 = nBallShtokarbX1;
		else
			make.x1 = nBallShtokarbX2;

		make.y1 = nBallShtokarbY1;
	}

	make.destZ = nBallKolZ;
	make.cycleCount = 1;
	make.flags = 0x4E;
	make.movementId = ballMovement;

	MessageQueue *mq = handler.makeRunQueue(&make);

	while (mq->getCount() > 1)
		mq->removeCommand(1, true);

	Command *cmd = makeCommand(1701, 2, 2);

	cmd->_excFlags |= 2;
	mq->addCommandToFront(cmd);

	if (running) {
		cmd = makeCommand(0, kCmdMessage, MSG_SC13_1730);
		cmd->_excFlags |= 3;
		mq->addCommandToEnd(cmd);
	}

	startQueue(mq);

	ballState = kBallToKarb;
}

// scene13_checkCatch (41B260)
void scene13_checkCatch() {
	if (movementId(ani1681) == MV_S13_1689)
		return;

	if (ani1701->pivotY() <= nKolWalkY - nKolBumpDy)
		return;

	if (ABS(kolX - ani1701->pivotX()) >= nKolCatchDx)
		return;

	if (static_cast<int>(ani1701->_z) < nBallKolZ)
		return;

	ani1681->setStatic(ST_S13_1687);
	ani1681->setPos(kolX, nKolWalkY);

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_S13_1718), 0, 0);

	game_setState(1, 0);
	ani1681->startMovement(MV_S13_1700, mq->_listId, -1);
	scene13_ballToKarb();
}

// scene13_showBallMark (41B380)
void scene13_showBallMark() {
	if (catchesLeft < 1)
		return;

	const int x = nKarbShowServeDx + ballDestX;
	int y = nKarbShowServeDy + nKarbServeY1;

	// guard: the original divides without a test
	if (nKarbServeX2 != nKarbServeX1)
		y += (ballDestX - nKarbServeX1) * (nKarbServeY2 - nKarbServeY1) / (nKarbServeX2 - nKarbServeX1);

	ani1696->setStatic(ST_S13_1698);
	ani1696->setPos(x, y);
	ani1696->_z = nKarbZ;
	ani1696->setFlags(4);
	ani1696->startMovement(MV_S13_1697, 0, -1);

	catchesLeft--;
}

// scene13_ballFromKarbHigh (41B430) and scene13_ballFromKarbLow (41B680)
void ballFromKarb(int firstMovement, int secondMovement, int firstBall, int secondBall, int message, int state, int sound) {
	const int karbMovement = movementId(ani1672);
	int x = 0;
	int ballMovement = 0;

	if (karbMovement == firstMovement) {
		x = nBallShtokarbX2;
		ballMovement = firstBall;
		ballDestX = nKarbServeX1 + (nKarbServeX2 - nKarbServeX1) / 20;
	} else if (karbMovement == secondMovement) {
		x = nBallShtokarbX1;
		ballMovement = secondBall;
		ballDestX = nKarbServeX2 - (nKarbServeX2 - nKarbServeX1) / 5;
	}

	ani1701->setStatic(ST_S13_1706);
	ani1701->setPos(x, nBallShtokarbY1);
	ani1701->_z = nBallKolZ;
	ani1701->setFlags(4);

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	mq->setFlags(mq->getFlags() | 1);

	Command *cmd = makeCommand(ANI_S13_1701, kCmdStartMovement, ballMovement);

	cmd->_excFlags |= 2;
	cmd->_param = -1;
	mq->addCommandToEnd(cmd);

	cmd = makeCommand(0, kCmdMessage, message);
	cmd->_excFlags |= 3;
	mq->addCommandToEnd(cmd);

	if (!mq->run(ani1701))
		delete mq;

	ballX = ani1701->pivotX();
	ballState = state;
	g_ngi->playSound(sound, 0);
}

void scene13_ballFromKarbHigh() {
	ballFromKarb(1679, 1680, 1714, 1738, MSG_SC13_1730, kBallFromKarbHigh, SND_S13_3048);
}

void scene13_ballFromKarbLow() {
	ballFromKarb(1677, 1678, 1715, 1739, MSG_SC13_1729, kBallFromKarbLow, SND_S13_3047);
}

// scene13_ballToKol (41B8D0)
void scene13_ballToKol() {
	const int x = ani1696->pivotX() + nBallShowKarbserveDx;
	const int y = ani1696->pivotY() + nBallShowKarbserveDy;

	ani1701->setStatic(ST_S13_1703);
	ani1701->setPos(x, y);
	ani1701->_z = nBallKarbZ;
	ani1701->setFlags(4);

	AniHandler handler;

	handler.attachObject(ANI_S13_1701);

	MakeQueueStruct make;

	make.ani = ani1701;
	make.staticsId2 = 1704;
	make.x1 = nBallDestKarbshootDx + serveStartX;
	make.y1 = 0;
	make.destZ = 0;
	make.cycleCount = 1;
	make.flags = 0x42;
	make.movementId = 1702;

	MessageQueue *mq = handler.makeRunQueue(&make);

	while (mq->getCount() > 1)
		mq->removeCommand(1, true);

	Command *cmd = makeCommand(0, kCmdMessage, MSG_SC13_1730);

	cmd->_excFlags |= 3;
	mq->addCommandToEnd(cmd);

	if (!mq->run(ani1701))
		delete mq;

	ballX = ani1701->pivotX();
	ballDestX = static_cast<int>(make.x1);
	ballState = kBallToKol;

	if (serveStartX == nBallKtoshX1)
		serveStartX = nBallKtoshX2;
	else if (serveStartX == nBallKtoshX2)
		serveStartX = nBallKtoshX3;
	else if (serveStartX == nBallKtoshX3)
		serveStartX = nBallKtoshX4;
	else
		serveStartX = nBallKtoshX1;
}

// scene13_serveBall (41BAF0)
void scene13_serveBall() {
	const int x = ani1681->pivotX() + nBallShowKolshootDx;
	const int y = ani1681->pivotY() + nBallShowKolshootDy;

	ani1701->setStatic(ST_S13_1706);
	ani1701->setPos(x, y);
	ani1701->_z = nBallKolZ;
	ani1701->setFlags(4);

	AniHandler handler;

	handler.attachObject(ANI_S13_1701);

	MakeQueueStruct make;

	make.ani = ani1701;
	make.staticsId2 = 1703;
	make.x1 = msvcRand() * (nKarbServeX2 - nKarbServeX1) / 32767 + nKarbServeX1;
	make.y1 = 0;
	make.destZ = 0;
	make.cycleCount = 1;
	make.flags = 0x42;
	make.movementId = 1705;

	MessageQueue *mq = handler.makeRunQueue(&make);

	while (mq->getCount() > 1)
		mq->removeCommand(1, true);

	Command *cmd = makeCommand(0, kCmdMessage, MSG_SC13_1729);

	cmd->_excFlags |= 3;
	mq->addCommandToEnd(cmd);

	if (!mq->run(ani1701))
		delete mq;

	ballX = ani1701->pivotX();
	ballDestX = static_cast<int>(make.x1);
	ballState = movementId(ani1681) == 1693 ? 1 : 0x10000001;
	g_ngi->playSound(3043, 0);
}

// scene13_resetServe (41BD10)
void scene13_resetServe() {
	ani1696->setStatic(ST_S13_1698);
	ani1696->setFlags(4);
	ani1696->setPos(nKarbShowServeDx + nKarbServeX1, nKarbShowServeDy + nKarbServeY1);

	serveReady = 0;
	catchesLeft = nKarbCatches;
	g_ngi->_currentScene->runQueue(QU_S13_1743, 1);
}

// scene13_kolReady (41BD80)
void scene13_kolReady() {
	catchesLeft = nKarbCatches;

	exCommandList_removeByCmdAndNum(kCmdMessage, 513);

	const Common::Point position = aniPosition(ani1681);

	ani1681->setStatic(ST_S13_1687);
	ani1681->setPos(position.x, position.y);

	if (kolX < nKolWalkX2) {
		game_setState(1, 1);
		serveReady = 1;
		targetX = nKolWalkX2;
	} else {
		game_setState(1, 2);
		g_ngi->_currentScene->runQueue(QU_S13_1726, 1);
		serveReady = 1;
	}
}

// scene13_kolFollowMouse (41BE60)
void scene13_kolFollowMouse() {
	if (!ani1681->currMovement()) {
		const int id = ani1681->getStaticsId();

		if (id == ST_S13_1683)
			ani1681->startMovement(MV_S13_1682, 0, -1);
		else if (id == ST_S13_1685)
			ani1681->startMovement(MV_S13_1684, 0, -1);
	}

	const int x = aniPosition(ani1681).x;

	if (kolX != targetX) {
		const int dx = targetX - x;

		kolX = x;

		if (dx > nMouseThresholdDx) {
			if (movementId(ani1681) != MV_S13_1682 || !ani1681->currMovement()) {
				ani1681->setStatic(ST_S13_1683);
				ani1681->setPos(x, nKolWalkY);
				ani1681->startMovement(MV_S13_1682, 0, -1);
			}
		} else if (dx < -nMouseThresholdDx) {
			if (movementId(ani1681) != MV_S13_1684 || !ani1681->currMovement()) {
				ani1681->setStatic(ST_S13_1685);
				ani1681->setPos(x, nKolWalkY);
				ani1681->startMovement(MV_S13_1684, 0, -1);
			}
		} else if (g_gameState == 1 && g_gameSubState == 1) {
			kolX = targetX;
			ani1681->setStatic(ST_S13_1687);
			ani1681->setPos(kolX, nKolWalkY);
			scene13_kolReady();
		}
	}

	const Movement *movement = ani1681->currMovement();

	if (!movement)
		return;

	if (static_cast<uint16>(movement->_id) == MV_S13_1682 && x >= targetX) {
		ani1681->setStatic(ST_S13_1687);
		ani1681->setPos(x, nKolWalkY);
		targetX = kolX;

		if (g_gameState == 1 && g_gameSubState == 1)
			scene13_kolReady();

		return;
	}

	if (static_cast<uint16>(movement->_id) == MV_S13_1684 && x <= targetX) {
		ani1681->setStatic(ST_S13_1687);
		ani1681->setPos(x, nKolWalkY);
		targetX = kolX;

		if (g_gameState == 1 && g_gameSubState == 1)
			scene13_kolReady();
	}
}

// scene13_setTargetX (41C0A0)
void scene13_setTargetX() {
	int x = g_ngi->_mouseScreenPos.x;

	if (x > nKolWalkX2)
		x = nKolWalkX2;
	else if (x < nKolWalkX1)
		x = nKolWalkX1;

	const int dx = x - kolX;

	if (dx > nMouseThresholdDx || dx < -nMouseThresholdDx)
		targetX = x;
}

// scene13_endEvent (41C0E0)
void scene13_endEvent() {
	game_setState(16, 0);
	g_ngi->_currentScene->runQueue(QU_S13_3419, 1);
}

// scene13_kolHit (41C100)
void scene13_kolHit() {
	ani1681->setStatic(ST_S13_1687);
	ani1681->setPos(ani1681->pivotX(), nKolWalkY);

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_S13_1718), 0, 0);

	game_setState(1, 0);

	const Movement *ball = ani1701->currMovement();

	if (ABS(kolX - ani1701->pivotX()) < nKolCatchDx && ball) {
		const int id = static_cast<uint16>(ball->_id);
		const int frame = ball->_curFrame;
		bool hit = false;

		if (id == 1702 && frame >= nKolCatchKarbPhase1 && frame <= nKolCatchKarbPhase2)
			hit = true;
		else if ((id == 1714 || id == 1738) && frame >= nKolCatchShefPhase1 && frame <= nKolCatchShefPhase2)
			hit = true;

		if (hit) {
			ani1681->startMovement(MV_S13_1689, mq->_listId, -1);
			return;
		}
	}

	ani1681->startMovement(MV_S13_1690, mq->_listId, -1);
	g_ngi->playSound(SND_S13_3044, 0);
}

// scene13_resetMouse (41C270)
void scene13_resetMouse() {
	kolX = ani1681->pivotX();
	targetX = kolX;
	lastMouseX = g_ngi->_mouseScreenPos.x;
	serveStartX = nBallKtoshX1;
}

} // End of anonymous namespace

// sceneHandler13 (41C2B0)
int sceneHandler13(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_gameState == 4)
			scene13_kolHit();

		break;
	case kMsgUpdate:
		if (g_gameState == 4) {
			scene13_kolFollowMouse();

			if (g_ngi->_mouseScreenPos.x != lastMouseX) {
				scene13_setTargetX();
				lastMouseX = g_ngi->_mouseScreenPos.x;
			}
		} else if (g_gameState == 1 && g_gameSubState == 1) {
			scene13_kolFollowMouse();
		}

		if ((ballState & kBallToKol) || (ballState & kBallFromKarbHigh))
			scene13_checkCatch();

		g_ngi->_behaviorManager->update();
		break;
	case MSG_SC13_1720:
		scene13_resetMouse();
		break;
	case MSG_SC13_1722:
		scene13_ballToKol();
		break;
	case MSG_SC13_1723:
		ani1701->_z = nBallKolZ;
		break;
	case MSG_SC13_1724:
		ani1701->_z = nBallKarbZ;
		break;
	case MSG_SC13_1725:
		ani1701->_z = nBallOutZ;
		break;
	case MSG_SC13_1727:
		scene13_kolReady();
		break;
	case MSG_SC13_1728:
		scene13_serveBall();
		break;
	case MSG_SC13_1729:
		profile_useAmmo(g_profile, 0, 1);
		profile_addScore(g_profile, 0, 1);

		if (profile_getAmmo(g_profile, 0) >= 1)
			scene13_kolReady();
		else
			scene13_endEvent();

		break;
	case MSG_SC13_1730:
		profile_useAmmo(g_profile, 0, 1);
		profile_addScore(g_profile, 1, 1);

		if (profile_getAmmo(g_profile, 0) >= 1)
			scene13_resetServe();
		else
			scene13_endEvent();

		break;
	case MSG_SC13_1731:
		scene13_showBallMark();
		break;
	case MSG_SC13_1732:
		ani1701->setFlags(ani1701->_flags & 0xFFFB);
		break;
	case MSG_SC13_1740:
		scene13_karbSwing();
		break;
	case MSG_SC13_1741:
		scene13_ballFromKarbLow();
		break;
	case MSG_SC13_1742:
		scene13_ballFromKarbHigh();
		break;
	default:
		break;
	}

	return 0;
}

// scene13_loadSettings (41C4F0)
void scene13_loadSettings(Scene *sc, GameVar *var) {
	for (uint i = 0; i < ARRAYSIZE(kSettings); i++)
		*kSettings[i]._value = getInt(var, kSettings[i]._name);
}

// scene13_initScene (41CC00)
void scene13_initScene(Scene *sc, int entrance) {
	ani1681 = sc->findAniObjectByCopy(ANI_S13_1681);
	ani1672 = sc->findAniObjectByCopy(ANI_S13_1672);
	ani1696 = sc->findAniObjectByCopy(ANI_S13_1696);
	ani1701 = sc->findAniObjectByCopy(ANI_S13_1701);

	kolX = 0;
	targetX = 0;
	lastMouseX = 0;
	ballX = 0;
	ballDestX = 0;
	ballState = 0;
	serveStartX = 0;
	catchesLeft = 0;
	serveReady = 1;

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);
}

int scene13_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
