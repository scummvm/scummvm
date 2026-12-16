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
	ANI_S11_1612 = 1612,
	ANI_S11_1467 = 1467,
	ANI_S11_2592 = 2592,
	ANI_S11_1464 = 1464,
	ANI_S11_1570 = 1570,

	PIC_S11_1336 = 1336,
	PIC_S11_1585 = 1585,
	PIC_S11_1586 = 1586,
	PIC_S11_1587 = 1587,
	PIC_S11_1588 = 1588,
	PIC_S11_1589 = 1589,
	PIC_S11_1590 = 1590,
	PIC_S11_1603 = 1603,

	MV_S11_1465 = 1465,
	ST_S11_1572 = 1572,

	QU_S11_1584 = 1584,
	QU_S11_1606 = 1606,
	QU_S11_2596 = 2596,
	QU_S11_2597 = 2597,
	QU_S11_3416 = 3416,

	SND_S11_3008 = 3008,
	SND_S11_3016 = 3016,

	MSG_SC11_1583 = 1583,
	MSG_SC11_1592 = 1592,
	MSG_SC11_1597 = 1597,
	MSG_SC11_1604 = 1604,
	MSG_SC11_1605 = 1605,
	MSG_SC11_3316 = 3316,
	MSG_SC11_3385 = 3385,
	MSG_SC11_3417 = 3417
};

// the ids that scene11_setLevel selects (478828 to 478868, named by their address)
struct Level {
	int _m828; // lift movement
	int _m830; // idle movement
	int _m834;
	int _m838;
	int _m83C;
	int _m840;
	int _m844;
	int _m848;
	int _m84C;
	int _m850;
	int _m854;
	int _q858; // queue of the goal
	int _q82C; // queue of the podium
	int _s85C; // first statics
	int _s860; // statics, upright
	int _s864; // statics, leaning left
	int _s868; // statics, leaning right
};

const Level kLevels[5] = {
	{ 1468, 1471, 1472, 1474, 1478, 1479, 1476, 1477, 1484, 1482, 1485, 1591, 1598, 1469, 1470, 1473, 1475 },
	{ 1488, 1500, 1504, 1512, 1524, 1532, 1520, 1525, 1551, 1544, 1558, 1593, 1599, 1489, 1490, 1505, 1513 },
	{ 1491, 1501, 1506, 1514, 1529, 1533, 1521, 1526, 1552, 1545, 1559, 1594, 1600, 1492, 1493, 1507, 1515 },
	{ 1494, 1502, 1508, 1516, 1530, 1534, 1522, 1527, 1554, 1547, 1560, 1595, 1601, 1495, 1496, 1509, 1517 },
	{ 1497, 1503, 1510, 1518, 1531, 1535, 1523, 1528, 1556, 1549, 1561, 1596, 1602, 1498, 1499, 1511, 1519 }
};

int nKolSpeed;
double fMouseParamX[5];
double fMouseParamX2[5];
int ptWalk[4][2];
int ptStand[2][2];
int nKolStartX;
int nKolStartY;
int nBoardStartX;
int nBoardStartY;
int nKolYOfs;
double fKolSelfAccel;
int nKolStateDelay[5];
double fKolTurnSensivity;
double fKolMaxVel;
double fKolHitpipeVel;
double fKolHitpipeAccel;
int nKolHitpipeDelay;
int nKarbScore;

double levelMouseParamX; // 478700, the mouse parameter of the level in the same direction
double levelMouseParamX2; // 478708, the mouse parameter of the level in the other direction
int levelStateDelay; // 4787B0, the state delay of the level
Level ids;

double lifterX;
double lifterVel;
double selfAccel;
double mouseAccel;
int level;
int balanceActive;
int swayState;
int swayTimerVar;
int probeX;
int probeY;

Texture *zone1585;
Texture *zone1586;
Texture *zone1587;
Texture *zone1588;
Texture *zone1589;
Texture *zone1590;
Texture *zone1336;
Texture *zone1603;

AniObject *ani1612;
AniObject *ani1467;
AniObject *ani2592;
AniObject *ani1464;
AniObject *ani1570;

int msvcRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

int getInt(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

double getFloat(GameVar *var, const char *name) {
	return GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", name), "value");
}

void getPoint(GameVar *var, const char *name, int *point) {
	point[0] = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "x");
	point[1] = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "y");
}

// the id of the running movement of the animation (the original reads it without a test)
int movementId(AniObject *ani) {
	const Movement *movement = ani->currMovement();

	return movement ? static_cast<uint16>(movement->_id) : 0;
}

// the fall movement runs with a copy of the queue 1606 (scene11_failA, B, C)
void startFall(int movement) {
	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_S11_1606), 0, 0);

	ani1467->startMovement(movement, mq->_listId, -1);
}

// scene11_setLevel (417330)
void scene11_setLevel() {
	if (level < 1 || level > 5)
		return;

	levelMouseParamX = fMouseParamX[level - 1];
	levelMouseParamX2 = fMouseParamX2[level - 1];
	levelStateDelay = nKolStateDelay[level - 1];
	ids = kLevels[level - 1];
}

// scene11_startAttempt (416780)
void scene11_startAttempt() {
	Scene *scene = g_ngi->_currentScene;

	if (profile_getAmmo(g_profile, 0) <= 0) {
		scene->runQueue(QU_S11_3416, 1);
		return;
	}

	scene11_setLevel();

	ani1467->setStatic(ids._s85C);
	ani1467->setPos(nKolStartX, nKolStartY - static_cast<int>(ani1467->getFullSize().y) / 2);
	ani1467->show1(-1, -1, -1, 0);

	ani1464->setPos(nBoardStartX, nBoardStartY);
	ani1464->show1(-1, -1, -1, 0);

	ani1570->setStatic(ST_S11_1572);
	ani1570->show1(-1, -1, -1, 0);
	ani1612->show1(-1, -1, -1, 0);
	ani2592->hide();

	scene->findPictureObjectById(PIC_S11_1336, 0)->setFlags(4);

	game_setState(1, 0);
	scene->runQueue(QU_S11_2597, 1);
}

// scene11_showLevelPlate (4168D0)
void scene11_showLevelPlate() {
	static const int kPlates[5] = { 1571, 1574, 1576, 1578, 1580 };

	ani1464->startMovement(MV_S11_1465, 0, -1);
	ani1570->startMovement(level >= 1 && level <= 5 ? kPlates[level - 1] : 0, 0, -1);

	g_ngi->playSound(SND_S11_3008, 0);
}

// scene11_failA (416950)
void scene11_failA() {
	game_setState(1, 0);
	balanceActive = 0;
	ani1467->setStatic(ids._s860);
	startFall(ids._m854);
	profile_useAmmo(g_profile, 0, 1);
}

// scene11_failB (416A10)
void scene11_failB() {
	game_setState(1, 0);
	balanceActive = 0;
	ani1467->setStatic(ids._s864);
	startFall(ids._m84C);
	profile_useAmmo(g_profile, 0, 1);
}

// scene11_bouncePipe (416AD0)
void scene11_bouncePipe(Texture *zone) {
	const int center = zone->_x + zone->getDimensions().x / 2;

	if (static_cast<double>(center) >= lifterX) {
		swayState = 1;
		lifterVel = -fKolHitpipeVel;
		selfAccel = -fKolHitpipeAccel;
		swayTimerVar = nKolHitpipeDelay;
	} else {
		lifterVel = fKolHitpipeVel;
		selfAccel = fKolHitpipeAccel;
		swayTimerVar = nKolHitpipeDelay;
		swayState = 1;
	}
}

// scene11_reachGoal (416B90)
void scene11_reachGoal() {
	game_setState(1, 0);
	balanceActive = 0;
	ani1467->setStatic(ids._s860);
	g_ngi->_currentScene->runQueue(ids._q858, 1);
	profile_useAmmo(g_profile, 0, 1);
}

// scene11_failC (416BE0)
void scene11_failC() {
	game_setState(1, 0);
	balanceActive = 0;
	ani1467->setStatic(ids._s868);
	startFall(ids._m850);
	profile_useAmmo(g_profile, 0, 1);
}

// scene11_leavePodium (416CA0)
void scene11_leavePodium() {
	game_setState(1, 0);
	balanceActive = 0;
	ani1467->setStatic(ids._s860);
	g_ngi->_currentScene->runQueue(ids._q82C, 1);
}

// scene11_hitTest (416CE0)
int scene11_hitTest() {
	if (zone1603->hit(probeX, probeY)) {
		scene11_leavePodium();
		return 1;
	}

	if (zone1587->hit(probeX, probeY)) {
		scene11_failA();
		return 1;
	}

	if (zone1585->hit(probeX, probeY)) {
		scene11_failB();
		return 1;
	}

	if (zone1586->hit(probeX, probeY)) {
		scene11_failC();
		return 1;
	}

	Texture *pipe = nullptr;

	if (zone1588->hit(probeX, probeY))
		pipe = zone1588;
	else if (zone1589->hit(probeX, probeY))
		pipe = zone1589;
	else if (zone1590->hit(probeX, probeY))
		pipe = zone1590;

	if (pipe) {
		scene11_bouncePipe(pipe);
		g_ngi->playSound(SND_S11_3016, 0);
		return 1;
	}

	if (zone1336->hit(probeX, probeY)) {
		scene11_reachGoal();
		return 1;
	}

	return 0;
}

// scene11_updateLean (416E70)
void scene11_updateLean() {
	const double accel = mouseAccel + selfAccel;
	const int id = movementId(ani1467);

	if (ABS(accel) <= fKolTurnSensivity) {
		if (id == ids._m838) {
			ani1467->setStatic(ids._s868);
			ani1467->startMovement(ids._m848, 0, -1);
		} else if (id == ids._m834) {
			ani1467->setStatic(ids._s864);
			ani1467->startMovement(ids._m840, 0, -1);
		}

		return;
	}

	if (accel < 0.0) {
		if (id == ids._m834 || id == ids._m83C || id == ids._m848)
			return;

		if (id == ids._m838) {
			ani1467->setStatic(ids._s868);
			ani1467->startMovement(ids._m848, 0, -1);
		} else {
			ani1467->setStatic(ids._s860);
			ani1467->startMovement(ids._m83C, 0, -1);
		}

		return;
	}

	if (accel <= 0.0)
		return;

	if (id == ids._m838 || id == ids._m844 || id == ids._m840)
		return;

	if (id == ids._m834) {
		ani1467->setStatic(ids._s864);
		ani1467->startMovement(ids._m840, 0, -1);
	} else {
		ani1467->setStatic(ids._s860);
		ani1467->startMovement(ids._m844, 0, -1);
	}
}

// scene11_swayTimer (416FD0)
void scene11_swayTimer() {
	if (swayTimerVar <= 0)
		return;

	swayTimerVar--;

	if (swayTimerVar)
		return;

	if (swayState == 1) {
		if (msvcRand() < 0x3FFF)
			selfAccel = fKolSelfAccel;
		else
			selfAccel = -fKolSelfAccel;

		swayState = 2;
		swayTimerVar = levelStateDelay;
		return;
	}

	if (swayState == 2) {
		selfAccel = 0.0;
		swayState = 1;
	}

	swayTimerVar = levelStateDelay;
}

// scene11_tick (417090)
void scene11_tick() {
	if (!ani1467->currMovement()) {
		const int statics = ani1467->getStaticsId();

		if (statics == ids._s860)
			ani1467->startMovement(ids._m830, 0, -1);
		else if (statics == ids._s864)
			ani1467->startMovement(ids._m834, 0, -1);
		else if (statics == ids._s868)
			ani1467->startMovement(ids._m838, 0, -1);
	}

	probeX = ani1467->pivotX();
	probeY = ani1467->pivotY() + nKolSpeed;
	probeX = static_cast<int>(lifterX);

	ani1467->setPos(probeX, probeY);
	probeY += static_cast<int>(ani1467->getFullSize().y) / 2 + nKolYOfs;
	ani1467->_z = 600 - probeY;

	lifterX = lifterVel + lifterX;

	if (scene11_hitTest())
		return;

	const double mouseX = g_ngi->_mouseScreenPos.x;

	if ((mouseX > lifterX && lifterVel > 0.0) || (mouseX < lifterX && lifterVel < 0.0))
		mouseAccel = (mouseX - lifterX) / levelMouseParamX;
	else
		mouseAccel = (mouseX - lifterX) / levelMouseParamX2;

	lifterVel = selfAccel + mouseAccel + lifterVel;

	if (lifterVel > fKolMaxVel)
		lifterVel = fKolMaxVel;
	else if (lifterVel < -fKolMaxVel)
		lifterVel = -fKolMaxVel;

	scene11_updateLean();
	scene11_swayTimer();
}

// scene11_lift (417280)
void scene11_lift() {
	game_setState(1, 0);

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_S11_1584), 0, 0);
	Command *cmd = mq->getCommandByIndex(0);

	// guard: the original has no test
	if (cmd)
		cmd->_messageNum = ids._m828;

	mq->setFlags(mq->getFlags() | 1);
	mq->next();
}

// scene11_startBalance (4177D0)
void scene11_startBalance() {
	game_setState(4, 0);

	balanceActive = 1;
	swayTimerVar = levelStateDelay;
	lifterX = ani1467->pivotX();
	lifterVel = 0.0;
	selfAccel = 0.0;
	probeX = 0;
	probeY = 0;
	mouseAccel = 0.0;
}

} // End of anonymous namespace

// sceneHandler11 (417860)
int sceneHandler11(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_gameState == 2)
			scene11_lift();
		break;
	case kMsgUpdate:
		if (balanceActive)
			scene11_tick();

		g_ngi->_behaviorManager->update();
		break;
	case MSG_SC11_1583:
		scene11_startBalance();
		break;
	case MSG_SC11_1592:
		profile_setPlayerFlag(g_profile, 0, 1);
		profile_setPlayerFlag(g_profile, 1, 0);
		scene11_startAttempt();
		break;
	case MSG_SC11_1597:
		g_ngi->_currentScene->findPictureObjectById(PIC_S11_1336, 0)->setFlags(0);
		break;
	case MSG_SC11_1604:
		scene11_showLevelPlate();
		break;
	case MSG_SC11_1605:
		level++;

		if (level > 5)
			profile_useAmmo(g_profile, 0, profile_getAmmo(g_profile, 0));

		break;
	case MSG_SC11_3316:
		if (profile_getScore(g_profile, 1) > 0) {
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
			g_ngi->_currentScene->runQueue(QU_S11_2597, 0);
		} else {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
			g_ngi->_currentScene->runQueue(QU_S11_2596, 0);
		}

		break;
	case MSG_SC11_3385:
		profile_addScore(g_profile, 1, nKarbScore);
		break;
	case MSG_SC11_3417:
		profile_addScore(g_profile, 0, level);
		break;
	default:
		break;
	}

	return 0;
}

// scene11_updateCursor (410580, shared with scene 05)
int scene11_updateCursor() {
	updateCursorCommon();

	if (g_gameState == 2) {
		g_ngi->_cursorId = 381;
		return 381;
	}

	return g_ngi->_cursorId;
}

// scene11_loadSettings (417A20)
void scene11_loadSettings(Scene *sc, GameVar *var) {
	nKolSpeed = getInt(var, "nKolSpeed");

	fMouseParamX[0] = getFloat(var, "fMouseParamX_1");
	fMouseParamX2[0] = getFloat(var, "fMouseParamX2_1");
	fMouseParamX[1] = getFloat(var, "fMouseParamX_2");
	fMouseParamX2[1] = getFloat(var, "fMouseParamX2_2");
	fMouseParamX[2] = getFloat(var, "fMouseParamX_3");
	fMouseParamX2[2] = getFloat(var, "fMouseParamX2_3");
	fMouseParamX[3] = getFloat(var, "fMouseParamX_4");
	fMouseParamX2[3] = getFloat(var, "fMouseParamX2_4");
	fMouseParamX[4] = getFloat(var, "fMouseParamX_5");
	fMouseParamX2[4] = getFloat(var, "fMouseParamX2_5");

	getPoint(var, "ptWalk1", ptWalk[0]);
	getPoint(var, "ptWalk2", ptWalk[1]);
	getPoint(var, "ptWalk3", ptWalk[2]);
	getPoint(var, "ptWalk4", ptWalk[3]);
	getPoint(var, "ptStand1", ptStand[0]);
	getPoint(var, "ptStand2", ptStand[1]);

	nKolYOfs = getInt(var, "nKolYOfs");
	fKolSelfAccel = getFloat(var, "fKolSelfAccel");
	nKolStateDelay[0] = getInt(var, "nKolStateDelay_1");
	nKolStateDelay[1] = getInt(var, "nKolStateDelay_2");
	nKolStateDelay[2] = getInt(var, "nKolStateDelay_3");
	nKolStateDelay[3] = getInt(var, "nKolStateDelay_4");
	nKolStateDelay[4] = getInt(var, "nKolStateDelay_5");
	fKolTurnSensivity = getFloat(var, "fKolTurnSensivity");
	fKolMaxVel = getFloat(var, "fKolMaxVel");
	fKolHitpipeVel = getFloat(var, "fKolHitpipeVel");
	fKolHitpipeAccel = getFloat(var, "fKolHitpipeAccel");
	nKolHitpipeDelay = getInt(var, "nKolHitpipeDelay");
	nKolStartX = getInt(var, "nKolStartX");
	nKolStartY = getInt(var, "nKolStartY");
	nBoardStartX = getInt(var, "nBoardStartX");
	nBoardStartY = getInt(var, "nBoardStartY");
	nKarbScore = getInt(var, "nKarbScore");
}

// scene11_initScene (418060)
void scene11_initScene(Scene *sc, int entrance) {
	ani1612 = sc->findAniObjectByCopy(ANI_S11_1612);
	ani1467 = sc->findAniObjectByCopy(ANI_S11_1467);
	ani2592 = sc->findAniObjectByCopy(ANI_S11_2592);
	ani1464 = sc->findAniObjectByCopy(ANI_S11_1464);
	ani1570 = sc->findAniObjectByCopy(ANI_S11_1570);

	level = 1;
	balanceActive = 0;

	sc->findPictureObjectById(PIC_S11_1585, 0)->setFlags(0);
	zone1585 = sc->findPictureObjectById(PIC_S11_1585, 0)->_picture;
	sc->findPictureObjectById(PIC_S11_1586, 0)->setFlags(0);
	zone1586 = sc->findPictureObjectById(PIC_S11_1586, 0)->_picture;
	sc->findPictureObjectById(PIC_S11_1587, 0)->setFlags(0);
	zone1587 = sc->findPictureObjectById(PIC_S11_1587, 0)->_picture;
	sc->findPictureObjectById(PIC_S11_1588, 0)->setFlags(0);
	zone1588 = sc->findPictureObjectById(PIC_S11_1588, 0)->_picture;
	sc->findPictureObjectById(PIC_S11_1589, 0)->setFlags(0);
	zone1589 = sc->findPictureObjectById(PIC_S11_1589, 0)->_picture;
	sc->findPictureObjectById(PIC_S11_1590, 0)->setFlags(0);
	zone1590 = sc->findPictureObjectById(PIC_S11_1590, 0)->_picture;
	zone1336 = sc->findPictureObjectById(PIC_S11_1336, 0)->_picture;
	sc->findPictureObjectById(PIC_S11_1603, 0)->setFlags(0);
	zone1603 = sc->findPictureObjectById(PIC_S11_1603, 0)->_picture;

	lifterX = 0.0;
	lifterVel = 0.0;
	selfAccel = 0.0;
	swayState = 1;
	swayTimerVar = 0;
	probeX = 0;
	probeY = 0;
	mouseAccel = 0.0;
	levelMouseParamX = 0.0;
	levelMouseParamX2 = 0.0;
	levelStateDelay = 0;

	scene11_setLevel();

	if (profile_getScore(g_profile, 1) > 0) {
		ani2592->hide();
		return;
	}

	ani1612->hide();
	ani1467->hide();
}

} // End of namespace Pilot7

} // End of namespace NGI
