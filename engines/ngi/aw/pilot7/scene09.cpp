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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/behavior.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S09_459 = 459,		// the first buoy
	ANI_S09_462 = 462,		// the buoy of the cycle
	ANI_S09_465 = 465,		// the last buoy
	ANI_S09_477 = 477,		// the first water
	ANI_S09_480 = 480,		// the water of the cycle
	ANI_S09_483 = 483,		// the last water
	ANI_S09_1327 = 1327,	// the starter
	ANI_S09_1335 = 1335,	// Kol
	ANI_S09_1358 = 1358,	// Karb
	ANI_S09_1373 = 1373,
	ANI_S09_2699 = 2699,

	ST_S09_1337 = 1337,
	ST_S09_1361 = 1361,
	ST_S09_1375 = 1375,

	QU_S09_1364 = 1364,
	QU_S09_1377 = 1377,
	QU_S09_1379 = 1379,
	QU_S09_1388 = 1388,
	QU_S09_1390 = 1390,
	QU_S09_3401 = 3401,

	MSG_SC09_1366 = 1366,
	MSG_SC09_1378 = 1378,
	MSG_SC09_1380 = 1380,
	MSG_SC09_1384 = 1384,
	MSG_SC09_1387 = 1387,
	MSG_SC09_1389 = 1389,
	MSG_SC09_1391 = 1391,

	STATIC_MIRROR = 0x4000,
	SCENE_ID_309 = 309,
	TILE_WIDTH = 800
};

int s_nBuoyFirstX;				// 4784C8
int s_nBuoyFirstY;				// 4784CC
int s_nBuoyCycleX;				// 4784D0
int s_nBuoyCycleY;				// 4784D4
int s_nBuoyLastX;				// 4784D8
int s_nBuoyLastY;				// 4784DC
int s_nBuoyZ;					// 4784E0
int s_nWaterFirstX;				// 4784E4
int s_nWaterFirstY;				// 4784E8
int s_nWaterCycleX;				// 4784EC
int s_nWaterCycleY;				// 4784F0
int s_nWaterLastX;				// 4784F4
int s_nWaterLastY;				// 4784F8
int s_nWaterAlpha;				// 4784FC
int s_nWaterZ;					// 478500
int s_nCycles;					// 478504
int scene09_kolSwimming;		// 478508
int scene09_karbSwimming;		// 47850C
int s_kolStartX;				// 478510
int s_kolSpeed;					// 478514
int s_nKolFlounderSpeed;		// 478518
int s_nKolSwimSpeed;			// 47851C
int s_nKolTurnX;				// 478520
int s_nKolTurnX2;				// 478524
int s_nKolFinishX;				// 478528
int s_kolReturning;				// 47852C
int s_karbStartX;				// 478530
int s_karbSpeedState;			// 478534
int s_nKarbSwimSpeed;			// 478538
int s_nKarbSwimAddSpeed;		// 47853C
int s_nKarbSwimAddFreq;			// 478540
int s_nKarbTurnX;				// 478544
int s_nKarbFinishX;				// 478548
int s_karbReturning;			// 47854C
int s_nMaxTimeUnder;			// 478550
int s_strokeHeld;				// 478554
int s_diving;					// 478558
int s_diveCounter;				// 47855C
int scene09_raceClockRunning;	// 478560
int scene09_kolFinishedFlag;	// 478564
int scene09_karbFinishedFlag;	// 478568
int s_finishers;				// 47856C
int s_clock;					// 478570
int s_buttonDown;				// 478574
AniObject *s_starterAni;		// 478578
AniObject *scene09_kolAni;		// 47857C
AniObject *scene09_karbAni;		// 478580
AniObject *s_ani1373;			// 478584
ScrollScene *s_scene;			// 478588

int readSetting(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

// the id of the statics of the animation that stands, 0 without one
int staticsId(AniObject *ani) {
	// guard: the original reads the statics without a test
	return ani->currStatics() ? ani->currStatics()->_id & 0xFFFF : 0;
}

// the id of the movement that runs, 0 without one
int movementId(AniObject *ani) {
	return ani->currMovement() ? ani->currMovement()->_id & 0xFFFF : 0;
}

} // End of anonymous namespace

// scene09_scrollCamera (414330)
static void scene09_scrollCamera() {
	int x = s_scene->_scrollX;
	const int dx = scene09_kolAni->pivotX() - x;

	if (dx > 500)
		x = x + s_kolSpeed;
	else if (dx >= 300)
		return;
	else
		x = x - s_kolSpeed;

	s_scene->_scrollX = x;
	s_scene->clampScroll();
}

// scene09_startRace (414390)
static void scene09_startRace() {
	scene09_kolAni->setStatic(ST_S09_1337);
	runQueueByIdWithAni(scene09_kolAni, QU_S09_1379, 1);
	game_setState(1, 0);
	s_kolSpeed = 0;
}

// scene09_startKarb (4143D0)
static void scene09_startKarb() {
	scene09_karbAni->setStatic(ST_S09_1361);
	runQueueByIdWithAni(scene09_karbAni, QU_S09_1377, 1);
}

// scene09_prepareRace (414400)
static void scene09_prepareRace() {
	s_ani1373->setStatic(ST_S09_1375);
	scene09_kolAni->setStatic(ST_S09_1337);
	runQueueByIdWithAni(scene09_kolAni, QU_S09_1364, 1);
	game_setState(1, 0);
	s_kolSpeed = 0;
}

// scene09_startDive (414450)
static void scene09_startDive() {
	s_diving = 1;
	s_kolSpeed = s_nKolSwimSpeed;
	s_diveCounter = 0;
}

// scene09_startStroke (414470)
static void scene09_startStroke() {
	if (!s_kolReturning) {
		scene09_kolAni->setStatic(0xDF0);
		scene09_kolAni->startMovement(0x542, 0, -1);
	} else {
		scene09_kolAni->setStatic(0x4DF0);
		scene09_kolAni->startMovement(0x549, 0, -1);
	}
}

// scene09_endDive (4144D0)
static void scene09_endDive() {
	if (!s_kolReturning) {
		scene09_kolAni->setStatic(0x541);
		scene09_kolAni->startMovement(0x544, 0, -1);
	} else {
		scene09_kolAni->setStatic(0x4541);
		scene09_kolAni->startMovement(0x54B, 0, -1);
	}

	s_diving = 0;
}

// scene09_strokeButton (414530)
static void scene09_strokeButton() {
	if (!scene09_kolAni->currMovement()) {
		const int id = staticsId(scene09_kolAni);

		if ((id & ~STATIC_MIRROR) == 0x53D || id == 0x53B) {
			scene09_startStroke();
			s_strokeHeld = 1;
		}

		return;
	}

	const int id = movementId(scene09_kolAni);

	if (id == 0x53E || id == 0x53C || id == 0x54C || id == 0x54A) {
		scene09_startStroke();
		s_strokeHeld = 1;
	} else if (id == 0x544 || id == 0x54B) {
		s_strokeHeld = 1;
	}
}

// scene09_leave (4145C0)
static void scene09_leave() {
	scene09_kolFinishedFlag = 0;
	scene09_karbFinishedFlag = 0;
	g_ngi->_gameLoader->preloadScene(SCENE_ID_309, SCENE_ID_309);
}

// the part of the update of Kol that turns him (4145F0)
static void scene09_kolTurn() {
	if (!s_diving) {
		scene09_kolAni->setStatic(0xDF0);
		scene09_kolAni->startMovement(0xA89, 0, -1);
		scene09_kolSwimming = 0;
		s_kolReturning = 1;
		game_setState(1, 0);
	} else {
		scene09_kolAni->setStatic(0x4541);
		s_kolReturning = 1;
	}
}

// scene09_kolFinish (414660)
static void scene09_kolFinish() {
	scene09_kolAni->setStatic(0x4541);
	runQueueByIdWithAni(scene09_kolAni, QU_S09_1388, 1);
	scene09_kolSwimming = 0;
	game_setState(1, 0);
}

// the part of the update of Karb that turns him (4146A0)
static void scene09_karbTurn() {
	scene09_karbAni->setStatic(0x558);
	scene09_karbAni->startMovement(0x55A, 0, -1);
	scene09_karbSwimming = 0;
	s_karbReturning = 1;
}

// scene09_karbFinish (4146E0)
static void scene09_karbFinish() {
	scene09_karbAni->setStatic(0x4558);
	runQueueByIdWithAni(scene09_karbAni, QU_S09_1390, 1);
	scene09_karbSwimming = 0;
}

// scene09_diveSpeed (414710)
static int scene09_diveSpeed(int n) {
	int speed = (int)((double)s_nKolSwimSpeed - (double)n * 0.1);

	if (n > s_nMaxTimeUnder)
		return -1;

	if (speed < 0)
		speed = 0;

	return speed;
}

// scene09_flounderDecel (414750)
static int scene09_flounderDecel() {
	int speed = s_kolSpeed;

	if (speed > s_nKolFlounderSpeed && (uint32)g_ngi->_updateTicks % 3 == 0)
		speed--;

	return speed;
}

// scene09_karbSpeed (414780)
static int scene09_karbSpeed() {
	int speed = s_nKarbSwimSpeed;

	// guard: the original divides by the setting
	if (s_nKarbSwimAddFreq && (uint32)g_ngi->_updateTicks % (uint32)s_nKarbSwimAddFreq == 0)
		speed += s_nKarbSwimAddSpeed;

	return speed;
}

// scene09_updateKol (4147A0)
static void scene09_updateKol() {
	AniObject *kol = scene09_kolAni;

	if (!kol->currMovement()) {
		const int id = staticsId(kol);
		const bool mirror = (id & STATIC_MIRROR) != 0;

		switch (id & ~STATIC_MIRROR) {
		case 0x53D:
			kol->startMovement(mirror ? 0x54C : 0x53E, 0, -1);
			break;
		case 0xDF0:
			if (s_strokeHeld) {
				scene09_startStroke();
			} else if (!mirror) {
				kol->setStatic(0x53D);
				kol->startMovement(0x53E, 0, -1);
			} else {
				kol->setStatic(0x453D);
				kol->startMovement(0x54C, 0, -1);
			}
			break;
		case 0x541:
			kol->startMovement(mirror ? 0x54D : 0x540, 0, -1);
			break;
		default:
			break;
		}
	}

	if (kol->currMovement() ? (movementId(kol) == 0x53E || movementId(kol) == 0x54C) : (staticsId(kol) & ~STATIC_MIRROR) == 0x53D) {
		if (s_kolSpeed < s_nKolFlounderSpeed)
			s_kolSpeed++;
	}

	int x = kol->pivotX();
	const int y = kol->pivotY();

	if (!s_kolReturning)
		x += s_kolSpeed;
	else
		x -= s_kolSpeed;

	kol->setPos(x, y);

	if (s_diving) {
		const int speed = scene09_diveSpeed(s_diveCounter);

		s_kolSpeed = speed;
		s_diveCounter++;

		if (s_strokeHeld || (kol->currMovement() && movementId(kol) != 0x540 && movementId(kol) != 0x54D)) {
			if (speed < 0) {
				s_kolSpeed = 0;
				s_diving = 0;

				if (!s_kolReturning) {
					kol->setStatic(0x53B);
					kol->startMovement(0x53C, 0, -1);
				} else {
					kol->setStatic(0x453B);
					kol->startMovement(0x54A, 0, -1);
				}
			}
		} else {
			scene09_endDive();
		}
	} else {
		s_kolSpeed = scene09_flounderDecel();
	}

	if (!s_kolReturning) {
		if ((x > s_nKolTurnX && !s_diving) || (x > s_nKolTurnX2 && s_diving))
			scene09_kolTurn();
	} else if (x < s_nKolFinishX) {
		scene09_kolFinish();
	}
}

// scene09_updateKarb (414A00)
static void scene09_updateKarb() {
	AniObject *karb = scene09_karbAni;

	if (!karb->currMovement() && (staticsId(karb) & ~STATIC_MIRROR) == 0x558)
		karb->startMovement(s_karbReturning ? 0x566 : 0x557, 0, -1);

	int x = karb->pivotX();
	const int y = karb->pivotY();

	if (!s_karbReturning)
		x += scene09_karbSpeed();
	else
		x -= scene09_karbSpeed();

	karb->setPos(x, y);

	if (!s_karbReturning) {
		if (x > s_nKarbTurnX)
			scene09_karbTurn();
	} else if (x < s_nKarbFinishX) {
		scene09_karbFinish();
	}
}

// scene09_startSignal (414AB0)
static void scene09_startSignal() {
	if (g_gameState & 2) {
		s_starterAni->startMovement(0x530, 0, -1);
		scene09_startKarb();
		scene09_raceClockRunning = 1;
	}
}

// the arrival of a swimmer: the finish statics, the score of the time, the queue
static void finishRace(int copy, int player, int *flag) {
	AniObject *ani = g_ngi->_currentScene->findAniObjectById(ANI_S09_2699, copy);

	// guard: the original calls the animation without a test
	if (ani)
		ani->setStatic(0x0A8E);

	s_finishers++;
	*flag = 1;
	profile_addScore(g_profile, player, s_clock);

	if (s_finishers > 1)
		runQueue(QU_S09_3401, 1);
}

// sceneHandler09 (414AE0)
int sceneHandler09(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		s_buttonDown = 1;

		if (g_gameState & 2) {
			if (scene09_raceClockRunning)
				scene09_startRace();
			else
				scene09_prepareRace();
		} else if (g_gameState & 4) {
			scene09_strokeButton();
		}
		break;
	case kMsgLButtonUp:
		s_buttonDown = 0;
		s_strokeHeld = 0;
		break;
	case kMsgUpdate:
		if (scene09_kolSwimming)
			scene09_updateKol();

		if (scene09_karbSwimming)
			scene09_updateKarb();

		if (scene09_raceClockRunning) {
			s_clock++;

			if (!scene09_kolFinishedFlag)
				InfoPanel_setTimerText(g_infoPanel, 0, 7 * s_clock);

			if (!scene09_karbFinishedFlag)
				InfoPanel_setTimerText(g_infoPanel, 1, 7 * s_clock);
		}

		scene09_scrollCamera();
		g_ngi->_behaviorManager->update();
		break;
	case MSG_SC09_1366:
		scene09_leave();
		break;
	case MSG_SC09_1378:
		scene09_karbSwimming = 1;
		s_karbStartX = scene09_karbAni->pivotX();
		s_karbSpeedState = s_nKarbSwimSpeed;
		break;
	case MSG_SC09_1380:
		game_setState(4, 0);
		scene09_kolSwimming = 1;
		s_kolStartX = scene09_kolAni->pivotX();

		if (s_buttonDown)
			scene09_strokeButton();
		else
			scene09_kolAni->startMovement(0x53C, 0, -1);
		break;
	case MSG_SC09_1384:
		scene09_startDive();
		break;
	case MSG_SC09_1387:
		scene09_startSignal();
		break;
	case MSG_SC09_1389:
		finishRace(0, 0, &scene09_kolFinishedFlag);
		break;
	case MSG_SC09_1391:
		finishRace(1, 1, &scene09_karbFinishedFlag);
		break;
	default:
		break;
	}

	return 0;
}

// a layer animation: the statics, the position, the depth and the flags
static void placeAni(AniObject *ani, int staticsId, int x, int y, int z) {
	ani->setCurStatics(ani->getStatic(staticsId));
	ani->setPos(x, y);
	ani->_z = z;
	ani->_flags |= 4;
}

// the animation of the cycle of the layer: the original of copy 0, the others are copies of it
static AniObject *cycleAni(Scene *sc, int aniId, int index, int x) {
	AniObject *ani = sc->findAniObjectById(aniId, index);

	if (!ani && x != TILE_WIDTH) {
		ani = new AniObject(sc->findAniObjectById(aniId, -1));
		sc->addStaticAni(ani, true);
	}

	return ani;
}

// scene09_setupBuoys (415270)
static void scene09_setupBuoys(Scene *sc) {
	AniObject *ani = sc->findAniObjectById(ANI_S09_459, -1);

	ani->setCurStatics(ani->getStatic(475));
	ani->setPos(s_nBuoyFirstX, s_nBuoyFirstY);
	ani->_z = s_nBuoyZ;
	ani->_flags |= 4;

	int x = TILE_WIDTH;

	for (int i = 0; i < s_nCycles; i++, x += TILE_WIDTH) {
		ani = cycleAni(sc, ANI_S09_462, i, x);

		// guard: the original calls the animation without a test
		if (!ani)
			continue;

		placeAni(ani, 464, s_nBuoyCycleX + x, s_nBuoyCycleY, s_nBuoyZ);
	}

	ani = sc->findAniObjectById(ANI_S09_465, -1);
	ani->setCurStatics(ani->getStatic(476));
	ani->setPos(s_nBuoyLastX + TILE_WIDTH * (s_nCycles + 1), s_nBuoyLastY);
	ani->_flags |= 4;
	ani->_z = s_nBuoyZ;
}

// scene09_setupWater (415410)
static void scene09_setupWater(Scene *sc) {
	AniObject *ani = sc->findAniObjectById(ANI_S09_477, -1);

	ani->setCurStatics(ani->getStatic(1458));
	ani->setPos(s_nWaterFirstX, s_nWaterFirstY);
	ani->_z = s_nWaterZ;
	ani->_flags |= 4;
	ani->setAlpha((byte)s_nWaterAlpha);

	int x = TILE_WIDTH;

	for (int i = 0; i < s_nCycles; i++, x += TILE_WIDTH) {
		ani = cycleAni(sc, ANI_S09_480, i, x);

		// guard: the original calls the animation without a test
		if (!ani)
			continue;

		placeAni(ani, 479, s_nWaterCycleX + x, s_nWaterCycleY, s_nWaterZ);
		ani->setAlpha((byte)s_nWaterAlpha);
	}

	ani = sc->findAniObjectById(ANI_S09_483, -1);
	ani->setCurStatics(ani->getStatic(1459));
	ani->setPos(s_nWaterLastX + TILE_WIDTH * (s_nCycles + 1), s_nWaterLastY);
	ani->_flags |= 4;
	ani->_z = s_nWaterZ;
	ani->setAlpha((byte)s_nWaterAlpha);
}

// scene09_loadSettings (414DB0)
void scene09_loadSettings(Scene *sc, GameVar *var) {
	GameVar *layerMap = var ? var->getSubVarByName("LAYERMAP") : nullptr;
	int spec[4];

	spec[0] = GameVar_getAttrAsInt(layerMap, "dwFirstId");
	spec[1] = GameVar_getAttrAsInt(layerMap, "dwCycleId");
	spec[2] = GameVar_getAttrAsInt(layerMap, "dwLastId");
	spec[3] = GameVar_getAttrAsInt(layerMap, "nCycles");

	ScrollScene *scroll = static_cast<ScrollScene *>(sc);

	scroll->setupTiles(spec);

	s_nBuoyFirstX = readSetting(var, "nBuoyFirstX");
	s_nBuoyFirstY = readSetting(var, "nBuoyFirstY");
	s_nBuoyCycleX = readSetting(var, "nBuoyCycleX");
	s_nBuoyCycleY = readSetting(var, "nBuoyCycleY");
	s_nBuoyLastX = readSetting(var, "nBuoyLastX");
	s_nBuoyLastY = readSetting(var, "nBuoyLastY");
	s_nBuoyZ = readSetting(var, "nBuoyZ");
	s_nWaterFirstX = readSetting(var, "nWaterFirstX");
	s_nWaterFirstY = readSetting(var, "nWaterFirstY");
	s_nWaterCycleX = readSetting(var, "nWaterCycleX");
	s_nWaterCycleY = readSetting(var, "nWaterCycleY");
	s_nWaterLastX = readSetting(var, "nWaterLastX");
	s_nWaterLastY = readSetting(var, "nWaterLastY");
	s_nWaterAlpha = readSetting(var, "nWaterAlpha");
	s_nWaterZ = readSetting(var, "nWaterZ");
	s_nCycles = spec[3];
	s_nKolFlounderSpeed = readSetting(var, "nKolFlounderSpeed");
	s_nKolSwimSpeed = readSetting(var, "nKolSwimSpeed");
	s_nKolTurnX = readSetting(var, "nKolTurnX");
	s_nKolTurnX2 = readSetting(var, "nKolTurnX2");
	s_nKolFinishX = readSetting(var, "nKolFinishX");
	s_nKarbSwimSpeed = readSetting(var, "nKarbSwimSpeed");
	s_nKarbSwimAddSpeed = readSetting(var, "nKarbSwimAddSpeed");
	s_nKarbSwimAddFreq = readSetting(var, "nKarbSwimAddFreq");
	s_nKarbTurnX = readSetting(var, "nKarbTurnX");
	s_nKarbFinishX = readSetting(var, "nKarbFinishX");
	s_nMaxTimeUnder = readSetting(var, "nMaxTimeUnder");

	scene09_setupBuoys(sc);
	scene09_setupWater(sc);
	scroll->buildDrawList();
}

// scene09_initScene (4155E0)
void scene09_initScene(Scene *sc, int entrance) {
	s_starterAni = sc->findAniObjectById(ANI_S09_1327, -1);
	scene09_kolAni = sc->findAniObjectById(ANI_S09_1335, -1);
	scene09_karbAni = sc->findAniObjectById(ANI_S09_1358, -1);
	s_ani1373 = sc->findAniObjectById(ANI_S09_1373, -1);
	s_scene = static_cast<ScrollScene *>(sc);

	scene09_kolSwimming = 0;
	scene09_karbSwimming = 0;
	s_kolStartX = 0;
	s_kolSpeed = 0;
	s_karbStartX = 0;
	s_karbSpeedState = 0;
	s_strokeHeld = 0;
	s_diving = 0;
	s_diveCounter = 0;
	s_kolReturning = 0;
	s_karbReturning = 0;
	scene09_raceClockRunning = 0;
	scene09_kolFinishedFlag = 0;
	scene09_karbFinishedFlag = 0;
	s_finishers = 0;
	s_clock = 0;
	s_buttonDown = 0;

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);
	InfoPanel_setTimerText(g_infoPanel, 0, s_clock);
	InfoPanel_setTimerText(g_infoPanel, 1, s_clock);
}

int scene09_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
