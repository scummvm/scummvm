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
	ANI_S12_1397 = 1397,
	ANI_S12_1408 = 1408,
	ANI_S12_1445 = 1445,
	ANI_S12_1441 = 1441,
	ANI_S12_1417 = 1417,
	ANI_S12_1435 = 1435,
	ANI_S12_2728 = 2728,

	PIC_S12_1451 = 1451,
	PIC_S12_1452 = 1452,
	PIC_S12_1455 = 1455,
	PIC_S12_1456 = 1456,
	PIC_S12_3688 = 3688,
	PIC_S12_3689 = 3689,
	PIC_S12_3690 = 3690,

	// the player: statics 1399 upright, 1403 fast, 1433 slow, 1401 pit
	ST_S12_1399 = 1399,
	ST_S12_1401 = 1401,
	ST_S12_1403 = 1403,
	ST_S12_1433 = 1433,
	MV_S12_1398 = 1398,
	MV_S12_1400 = 1400,
	MV_S12_1402 = 1402,
	MV_S12_1404 = 1404,

	// the rival: statics 1410 upright, 1414 fast, 1412 slow
	ST_S12_1410 = 1410,
	ST_S12_1412 = 1412,
	ST_S12_1414 = 1414,
	MV_S12_1409 = 1409,
	MV_S12_1411 = 1411,
	MV_S12_1413 = 1413,
	MV_S12_1415 = 1415,

	ST_S12_1419 = 1419,
	ST_S12_1437 = 1437,
	ST_S12_2716 = 2716,
	ST_S12_2730 = 2730,
	ST_S12_2731 = 2731,

	QU_S12_1453 = 1453,
	QU_S12_3418 = 3418,

	SND_S12_2033 = 2033,
	SND_S12_3025 = 3025,
	SND_S12_3026 = 3026,
	SND_S12_3033 = 3033,
	SND_S12_3034 = 3034,

	MSG_SC12_1431 = 1431,
	MSG_SC12_1449 = 1449,
	MSG_SC12_1450 = 1450,
	MSG_SC12_1454 = 1454,

	kStateFinished = 1,
	kStateNormal = 0x10,
	kStateFast = 0x20,
	kStateSlow = 0x40,
	kStateStunned = 0x80,

	kLayersPerSet = 10,
	kFramesPerKind = 100,
	kMaxObstacles = 342
};

struct BikeFrame {
	int _x;
	int _y;
};

// 480B18: 36 byte record
struct Obstacle {
	int _x;
	int _y;
	int _z;
	int _box[4];
	int _type;
	AniObject *_ani;
};

int nRoadY1;
int nRoadY2;
int nBorderY1;
int nBorderY2;
int nKolSpeedNorm;
int nKolSpeedSlow;
int nKolSpeedFast;
int nKarbSpeedNorm;
int nKarbSpeedSlow;
int nKarbSpeedFast;
double fKolMaxVel;
double fKarbMaxVel;
int nStartTimeout;
int nKolYOfs;
int nKarbYOfs;
int rcKolBox[4];
int rcKarbBox[4];
int rcPitBox[4];
int rcPit2Box[4];
int rcFrogBox[4];
int nRingerDuration;
int nMultiplyLength;
int nPitZ;
int nFrogZ;
double fKolNitroIncrease;
double fKolNitroIncreaseFrog;
double fKolNitroDecreaseAccel;
double fKolNitroDecreaseBorder;
double fKolNitroDecreasePit;
double fKarbNitroIncrease;
double fKarbNitroDecreaseAccel;
double fKarbNitroDecreaseBorder;
double fKarbNitroDecreasePit;
int nDriveZ;
int nDriveX;
int finishX;
int nKarbAiDelay;
double fKarbAiNitroPercent;
double fKarbNitroStart;
double fMouseSensivity;
int nMouseBaseY;

int playerState;
int rivalState;
int raceRunning;
double playerY;
double playerVelY;
double playerAccelY;
double rivalY;
double rivalVelY;
double rivalAccelY;
double playerNitro;
double rivalNitro;
int raceTicks;
int layerCount;
ScrollLayerSpec layerSets[3][kLayersPerSet];
int speedMode;
BikeFrame playerFrames[4 * kFramesPerKind];
int playerFrameKind;
BikeFrame rivalFrames[4 * kFramesPerKind];
int rivalFrameKind;
int bellTimer;
int obstacleCount;
Obstacle obstacles[kMaxObstacles];
int courseLength;

int raceLayerIndex; // 4789C4, the index of the layer the race moves (always 0)
int rivalSeeking; // 4789C0, the rival steers to the target
int playerSpeed; // 4789CC, the speed of the player
int rivalSpeed; // 4789D0, the speed of the rival
int startTimer; // 4789D4, set to nStartTimeout
int raceSpare; // 4789D8, only cleared
int aiTimer; // 480B04
double rivalTarget; // 480B08

AniObject *ani1397;
AniObject *ani1408;
AniObject *ani1445;
AniObject *ani1441;
PictureObject *picture1451;
PictureObject *picture1452;
PictureObject *picture3688;
PictureObject *picture3689;
PictureObject *picture3690;
Scene *scene483570;

int msvcRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

int getInt(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

double getFloat(GameVar *var, const char *name) {
	return GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", name), "value");
}

void getRect(GameVar *var, const char *name, int *rect) {
	GameVar *node = GameVar_getChildByAttrString(var, "name", name);

	rect[0] = GameVar_getAttrAsInt(node, "left");
	rect[1] = GameVar_getAttrAsInt(node, "top");
	rect[2] = GameVar_getAttrAsInt(node, "right");
	rect[3] = GameVar_getAttrAsInt(node, "bottom");
}

ScrollScene *currentScene() {
	return static_cast<ScrollScene *>(g_ngi->_currentScene);
}

// scene12_applyLayerSet (418300)
void scene12_applyLayerSet(Scene *scene) {
	ScrollScene *sc = static_cast<ScrollScene *>(scene);

	for (int i = 0; i < layerCount; i++)
		sc->setLayerSpec(i, layerSets[speedMode][i]);
}

// scene12_playerSpeedUp (418340)
void scene12_playerSpeedUp() {
	if (!(playerState & kStateNormal))
		return;

	g_ngi->stopAllSoundInstances(SND_S12_3025);
	ani1397->setStatic(ST_S12_1403);
	speedMode = 1;
	playerSpeed = nKolSpeedFast;
	scene12_applyLayerSet(g_ngi->_currentScene);
	playerState = (playerState & 0xFFFFFF2F) | kStateFast;
}

// scene12_bikesCollide (4183A0)
void scene12_bikesCollide() {
	if (ABS(rivalVelY) < ABS(playerVelY)) {
		if (playerVelY <= 0.0)
			playerY = rivalY - rcKolBox[1] + 3.0;
		else
			playerY = rcKarbBox[1] + rivalY - 3.0;

		rivalVelY = playerVelY;
		playerVelY = playerVelY * -3.0;
	} else {
		if (rivalVelY <= 0.0)
			rivalY = playerY - rcKarbBox[1] + 3.0;
		else
			rivalY = rcKolBox[1] + playerY - 3.0;

		playerVelY = rivalVelY;
		rivalVelY = 0.0;
	}

	g_ngi->playSound(SND_S12_3033, 0);
}

// scene12_playerHitPit (4184A0)
void scene12_playerHitPit() {
	ani1397->setStatic(ST_S12_1401);
	ani1397->startMovement(MV_S12_1404, 0, -1);

	playerFrameKind = 3;
	playerSpeed = nKolSpeedNorm;
	speedMode = 0;
	scene12_applyLayerSet(g_ngi->_currentScene);

	playerNitro = playerNitro - fKolNitroDecreasePit;
	playerState = (playerState & 0xFFFFFF8F) | kStateStunned;

	if (playerNitro <= 0.0)
		playerNitro = 0.0;

	playerVelY = 0.0;
	playerAccelY = 0.0;
}

// scene12_playerHitFrog (418560)
void scene12_playerHitFrog(int index) {
	AniObject *frog = obstacles[index]._ani;

	if (frog->getStaticsId() == ST_S12_2731)
		return;

	frog->setStatic(ST_S12_2731);

	playerNitro = fKolNitroIncreaseFrog + playerNitro;

	if (playerNitro > 1.0)
		playerNitro = 1.0;

	g_ngi->playSound(SND_S12_3034, 0);
	scene12_playerSpeedUp();
}

// scene12_rivalHitPit (4185D0)
void scene12_rivalHitPit() {
	ani1408->setStatic(ST_S12_1410);
	ani1408->startMovement(MV_S12_1415, 0, -1);

	rivalNitro = rivalNitro - fKarbNitroDecreasePit;
	rivalSpeed = nKarbSpeedNorm;
	rivalState = (rivalState & 0xFFFFFF8F) | kStateStunned;
	rivalFrameKind = 3;

	if (rivalNitro <= 0.0)
		rivalNitro = 0.0;

	rivalVelY = 0.0;
	rivalAccelY = 0.0;
}


// scene12_rivalObstacleTest (418680)
int scene12_rivalObstacleTest() {
	const int left = rcKarbBox[0] + ani1408->pivotX();

	for (int i = 0; i < obstacleCount; i++) {
		const Obstacle &o = obstacles[i];
		const int ax = o._ani->pivotX();
		const int ay = o._ani->pivotY();

		if (left <= o._box[0] + ax)
			continue;

		if (left >= o._box[2] + ax)
			continue;

		if (!(static_cast<double>(o._box[1] + ay) < rivalY))
			continue;

		if (!(static_cast<double>(o._box[3] + ay) > rivalY))
			continue;

		if (o._type == 1 || o._type == 2)
			scene12_rivalHitPit();

		return 1;
	}

	return 0;
}

// scene12_playerObstacleTest (418750)
int scene12_playerObstacleTest() {
	const int px = ani1397->pivotX();
	const int left = rcKolBox[0] + px;

	for (int i = 0; i < obstacleCount; i++) {
		const Obstacle &o = obstacles[i];
		const int ax = o._ani->pivotX();
		const int ay = o._ani->pivotY();

		if (o._type == 1 || o._type == 2) {
			if (left <= o._box[0] + ax)
				continue;

			if (left >= o._box[2] + ax)
				continue;

			if (!(static_cast<double>(o._box[1] + ay) < playerY))
				continue;

			if (static_cast<double>(o._box[3] + ay) > playerY) {
				scene12_playerHitPit();
				return 1;
			}

			continue;
		}

		if (o._type != 3)
			continue;

		const int edge = o._box[2] + ax;

		if (left >= edge)
			continue;

		if (rcKolBox[2] + px > edge) {
			if (static_cast<double>(o._box[1] + ay) < playerY && static_cast<double>(o._box[3] + ay) > playerY) {
				scene12_playerHitFrog(i);
				return 1;
			}
		}

		if (rcKolBox[2] + px <= edge)
			continue;

		const double top = rcKolBox[1] + playerY;

		if (top <= static_cast<double>(o._box[1] + ay))
			continue;

		if (top < static_cast<double>(o._box[3] + ay)) {
			scene12_playerHitFrog(i);
			return 1;
		}
	}

	return 0;
}

// scene12_playerSlowDown (4188F0)
void scene12_playerSlowDown() {
	if (!(playerState & kStateFast))
		return;

	g_ngi->stopAllSoundInstances(SND_S12_3026);
	ani1397->setStatic(ST_S12_1399);
	speedMode = 0;
	playerSpeed = nKolSpeedNorm;
	scene12_applyLayerSet(g_ngi->_currentScene);
	playerState = (playerState & 0xFFFFFF1F) | kStateNormal;
}

// scene12_rivalSpeedUp (418950)
void scene12_rivalSpeedUp() {
	if (!(rivalState & kStateNormal))
		return;

	ani1408->setStatic(ST_S12_1414);
	rivalSpeed = nKarbSpeedFast;
	rivalState = (rivalState & 0xFFFFFF2F) | kStateFast;
}

// scene12_rivalSlowDown (418990)
void scene12_rivalSlowDown() {
	if (!(rivalState & kStateFast))
		return;

	ani1408->setStatic(ST_S12_1410);
	rivalSpeed = nKarbSpeedNorm;
	rivalState = (rivalState & 0xFFFFFF1F) | kStateNormal;
}

// scene12_rivalAI (4189D0)
void scene12_rivalAI() {
	if (aiTimer <= 0) {
		if (rivalState & kStateSlow) {
			rivalSeeking = 1;
			rivalTarget = (nRoadY1 + nRoadY2) / 2;
		}

		if (!(rivalNitro < fKarbNitroStart)) {
			if (msvcRand() * 0.00003051850947599719 <= fKarbAiNitroPercent)
				scene12_rivalSpeedUp();
		}

		aiTimer = nKarbAiDelay;
	} else {
		aiTimer = aiTimer - 1;
	}

	if (rivalSeeking != 1)
		return;

	if (rivalVelY == 0.0 || ABS((rivalTarget - rivalY) / rivalVelY) > 10.0) {
		rivalAccelY = -1.0;

		if (rivalY <= rivalTarget)
			rivalAccelY = 1.0;
	}

	if (ABS(rivalY - rivalTarget) < 0.5 && ABS(rivalVelY) < 2.0) {
		rivalSeeking = 0;
		rivalVelY = 0.0;
		rivalAccelY = 0.0;
	}
}

// the player and the rival slow down to the border speed when they leave the road
void leaveRoadPlayer() {
	if ((playerState & kStateNormal) || (playerState & kStateFast)) {
		ani1397->setStatic(ST_S12_1433);
		playerSpeed = nKolSpeedSlow;
		speedMode = 2;
		scene12_applyLayerSet(g_ngi->_currentScene);
		playerState = (playerState & 0xFFFFFF4F) | kStateSlow;
	}
}

// scene12_tick (418B40)
void scene12_tick() {
	ScrollScene *scene = currentScene();

	if ((g_gameSubState & 2) && !(playerState & kStateFinished)) {
		if (ani1397->pivotX() < nDriveX) {
			scene->setFrozen(false);
			g_gameSubState &= ~2;
		}
	}

	int kind = playerFrameKind;

	if (!ani1397->currMovement()) {
		const int id = ani1397->getStaticsId();

		if (id == ST_S12_1399) {
			if (!(g_gameSubState & 2))
				ani1397->setPos(nDriveX, ani1397->pivotY());

			ani1397->startMovement(MV_S12_1398, 0, -1);
			kind = 0;
			playerFrameKind = kind;
		} else if (id == ST_S12_1403) {
			ani1397->startMovement(MV_S12_1402, 0, -1);
			kind = 1;
			playerFrameKind = kind;
		} else if (id == ST_S12_1433) {
			ani1397->startMovement(MV_S12_1400, 0, -1);
			kind = 2;
			playerFrameKind = kind;
		} else if (id == ST_S12_1401) {
			if (playerNitro > 0.0) {
				scene12_playerSpeedUp();
				ani1397->startMovement(MV_S12_1402, 0, -1);
				kind = 1;
			} else {
				ani1397->setStatic(ST_S12_1399);
				ani1397->startMovement(MV_S12_1398, 0, -1);
				kind = 0;
			}

			playerFrameKind = kind;
		}
	}

	const Movement *movement = ani1397->currMovement();
	const int playerX = (movement ? movement->pivotX() : ani1397->pivotX()) - playerSpeed;
	// guard: the original reads the frame of the movement without a test
	const int playerFrame = movement ? movement->_curFrame : 0;
	const int playerIndex = playerFrame + kFramesPerKind * kind;

	if (playerIndex >= 0 && playerIndex < 4 * kFramesPerKind)
		ani1397->setPos(playerX, playerFrames[playerIndex]._y + static_cast<int>(playerY) + nKolYOfs);
	else
		ani1397->setPos(playerX, static_cast<int>(playerY) + nKolYOfs);

	playerY = playerVelY + playerY;

	const int y = static_cast<int>(playerY);

	if (y < nRoadY1) {
		if (y < nBorderY1) {
			playerY = nBorderY1;
			playerVelY = 0.0;
		}

		leaveRoadPlayer();
	} else if (y > nRoadY2) {
		if (y > nBorderY2) {
			playerY = nBorderY2;
			playerVelY = 0.0;
		}

		leaveRoadPlayer();
	} else if (playerState & kStateSlow) {
		ani1397->setStatic(ST_S12_1399);
		playerSpeed = nKolSpeedNorm;
		speedMode = 0;
		scene12_applyLayerSet(g_ngi->_currentScene);
		playerState = (playerState & 0xFFFFFF1F) | kStateNormal;

		if (playerNitro > 0.0)
			scene12_playerSpeedUp();
	}

	double accel = playerAccelY + playerVelY;

	playerVelY = accel - accel * 0.3333333333333333;

	if (playerVelY > fKolMaxVel)
		playerVelY = fKolMaxVel;
	else if (playerVelY < -fKolMaxVel)
		playerVelY = -fKolMaxVel;

	if (g_gameState & 4) {
		const int target = static_cast<int>((g_ngi->_mouseScreenPos.y - nMouseBaseY) * fMouseSensivity) + (nRoadY1 + nRoadY2) / 2;

		playerAccelY = ((target - playerY) - nKolYOfs) * 0.01;
	}

	if (!ani1408->currMovement()) {
		const int id = ani1408->getStaticsId();

		if (id == ST_S12_1410) {
			ani1408->startMovement(MV_S12_1409, 0, -1);
			rivalFrameKind = 0;
		} else if (id == ST_S12_1414) {
			ani1408->startMovement(MV_S12_1413, 0, -1);
			rivalFrameKind = 1;
		} else if (id == ST_S12_1412) {
			ani1408->startMovement(MV_S12_1411, 0, -1);
			rivalFrameKind = 2;
		}
	}

	const int rivalX = ani1408->pivotX() - rivalSpeed;
	const Movement *rivalMovement = ani1408->currMovement();
	// guard: the original reads the frame of the movement without a test
	const int rivalFrame = rivalMovement ? rivalMovement->_curFrame : 0;
	const int rivalIndex = rivalFrame + kFramesPerKind * rivalFrameKind;

	if (rivalIndex >= 0 && rivalIndex < 4 * kFramesPerKind)
		ani1408->setPos(rivalX, rivalFrames[rivalIndex]._y + static_cast<int>(rivalY) + nKarbYOfs);
	else
		ani1408->setPos(rivalX, static_cast<int>(rivalY) + nKarbYOfs);

	rivalY = rivalVelY + rivalY;

	if (static_cast<double>(nRoadY1) > rivalY) {
		if (rivalY < static_cast<double>(nBorderY1)) {
			rivalY = nBorderY1;
			rivalVelY = 0.0;
		}

		if ((rivalState & kStateNormal) || (rivalState & kStateFast)) {
			ani1408->setStatic(ST_S12_1412);
			rivalSpeed = nKarbSpeedSlow;
			rivalState = (rivalState & 0xFFFFFF4F) | kStateSlow;
		}
	} else if (static_cast<double>(nRoadY2) < rivalY) {
		if (rivalY > static_cast<double>(nBorderY2)) {
			rivalY = nBorderY2;
			rivalVelY = 0.0;
		}

		if ((rivalState & kStateNormal) || (rivalState & kStateFast)) {
			ani1408->setStatic(ST_S12_1412);
			rivalSpeed = nKarbSpeedSlow;
			rivalState = (rivalState & 0xFFFFFF4F) | kStateSlow;
		}
	} else if (rivalState & kStateSlow) {
		ani1408->setStatic(ST_S12_1410);
		rivalSpeed = nKarbSpeedNorm;
		rivalState = (rivalState & 0xFFFFFF1F) | kStateNormal;
	}

	accel = rivalAccelY + rivalVelY;

	rivalVelY = accel - accel * 0.3333333333333333;

	if (rivalVelY > fKarbMaxVel)
		rivalVelY = fKarbMaxVel;
	else if (rivalVelY < -fKarbMaxVel)
		rivalVelY = -fKarbMaxVel;

	if (g_gameState & 4) {
		const int pl = rcKolBox[0] + playerX;
		const int pr = rcKolBox[2] + playerX;
		const int rl = rcKarbBox[0] + rivalX;
		const int rr = rcKarbBox[2] + rivalX;

		if ((pl <= rr && pl >= rl) || (rl <= pr && rl >= pl)) {
			const int rivalYi = static_cast<int>(rivalY);
			const int playerYi = static_cast<int>(playerY);
			const int top = rivalYi + rcKarbBox[1];
			const int a = rcKolBox[1] + playerYi;

			// the bottom of the Karbofos box is also used for the player (as the original)
			if ((a >= top && a <= rivalYi + rcKarbBox[3]) || (a < top && top <= playerYi + rcKarbBox[3]))
				scene12_bikesCollide();
		}

		if (!(playerState & kStateStunned))
			scene12_playerObstacleTest();
	}

	if (!(rivalState & kStateStunned))
		scene12_rivalObstacleTest();

	if (playerState & kStateNormal) {
		playerNitro = fKolNitroIncrease + playerNitro;

		if (playerNitro > 1.0)
			playerNitro = 1.0;
	} else if (playerState & kStateFast) {
		playerNitro = playerNitro - fKolNitroDecreaseAccel;

		if (playerNitro <= 0.0) {
			playerNitro = 0.0;
			scene12_playerSlowDown();
		}
	} else if (playerState & kStateSlow) {
		playerNitro = playerNitro - fKolNitroDecreaseBorder;

		if (playerNitro <= 0.0)
			playerNitro = 0.0;
	}

	if (rivalState & kStateNormal) {
		rivalNitro = rivalNitro + fKarbNitroIncrease;

		if (rivalNitro > 1.0)
			rivalNitro = 1.0;
	} else if (rivalState & kStateFast) {
		rivalNitro = rivalNitro - fKarbNitroDecreaseAccel;

		if (rivalNitro <= 0.0) {
			rivalNitro = 0.0;
			scene12_rivalSlowDown();
		}
	} else if (rivalState & kStateSlow) {
		rivalNitro = rivalNitro - fKarbNitroDecreaseBorder;

		if (rivalNitro <= 0.0)
			rivalNitro = 0.0;
	}

	if (playerY > rivalY) {
		ani1397->_z = nDriveZ;
		ani1408->_z = nDriveZ + 1;
	} else {
		ani1397->_z = nDriveZ + 1;
		ani1408->_z = nDriveZ;
	}
}

// scene12_startRace (419490)
void scene12_startRace() {
	playerSpeed = nKolSpeedNorm;
	raceRunning = 1;
	rivalSpeed = nKarbSpeedNorm;
	startTimer = nStartTimeout;

	playerY = ani1397->pivotY() - nKolYOfs;
	playerAccelY = 0.0;
	playerVelY = 0.0;
	playerState = kStateNormal;
	rivalState = kStateNormal;

	rivalY = ani1408->pivotY() - nKarbYOfs;
	rivalTarget = rivalY;
	rivalAccelY = 0.0;
	rivalVelY = 0.0;
	rivalSeeking = 0;
	bellTimer = nRingerDuration;

	ScrollScene *scene = currentScene();

	scene->setFrozen(true);

	ScrollLayerSpec spec;

	// the spec is changed and not written back (the original has no setLayerSpec)
	scene->getLayerSpec(raceLayerIndex, spec);
	spec._cycleDistance = playerSpeed;
	spec._step = playerSpeed;

	game_setState(4, 2);
	scene12_playerSpeedUp();
	g_ngi->playSound(SND_S12_2033, 1);
}

// scene12_checkFinish (4195E0)
void scene12_checkFinish() {
	if (!(playerState & kStateFinished)) {
		if (ani1397->pivotX() < picture1451->pivotX()) {
			scene12_playerSlowDown();
			playerState |= kStateFinished;
			playerVelY = 0.0;
			playerAccelY = 0.0;
			game_setState(1, 2);
			currentScene()->setFrozen(true);
			profile_addScore(g_profile, 0, raceTicks);
		}
	}

	if (!(rivalState & kStateFinished)) {
		if (ani1408->pivotX() < picture1451->pivotX()) {
			scene12_rivalSlowDown();
			rivalState |= kStateFinished;
			rivalVelY = 0.0;
			rivalAccelY = 0.0;
			profile_addScore(g_profile, 1, raceTicks);
		}
	}

	if ((rivalState & kStateFinished) && (playerState & kStateFinished)) {
		if (g_gameState == 1 && (g_gameSubState & 1))
			return;

		g_ngi->_currentScene->runQueue(QU_S12_1453, 1);
		game_setState(1, 3);
	}
}

// scene12_loadLayerSet (419A40)
void scene12_loadLayerSet(int index, GameVar *set) {
	int count = 0;

	for (GameVar *node = set ? set->_subVars : nullptr; node; node = node->_nextVarObj) {
		// guard: a set has room for 10 layers
		if (count >= kLayersPerSet)
			break;

		ScrollLayerSpec &spec = layerSets[index][count];

		spec = ScrollLayerSpec();

		spec._id = GameVar_getAttrAsInt(node, "id");
		spec._interval = GameVar_getAttrAsInt(node, "dwScrollDelay");
		spec._cycleTicks = GameVar_getAttrAsInt(node, "dwFrameDelay");
		spec._step = GameVar_getAttrAsInt(node, "nTickDx");
		spec._cycleDistance = GameVar_getAttrAsInt(node, "nFrameDx");
		spec._x = GameVar_getAttrAsInt(node, "nStartX");
		spec._y = GameVar_getAttrAsInt(node, "nStartY");
		spec._flags = 0;

		if (GameVar_getAttr(node, "flags")) {
			const char *flags = GameVar_getAttrAsString(node, "flags");

			// guard: the original passes the string to strstr without a test
			if (flags) {
				if (strstr(flags, "LAYERFLAGS_SCROLLOBJECTS"))
					spec._flags |= 1;

				if (strstr(flags, "LAYERFLAGS_ONTOP"))
					spec._flags |= 2;
			}
		}

		count++;
	}

	layerCount = count;
}

// scene12_recordBikeFrames (419B70)
void scene12_recordBikeFrames(BikeFrame *table, AniObject *ani, int staticsId, int kind, int movementId) {
	ani->setCurStatics(ani->getStatic(staticsId));
	ani->setCurMovement(nullptr);
	ani->setPos(0, 0);

	Movement *movement = ani->getMovement(movementId);

	// guard: the original has no test
	if (!movement || !movement->_prevStatic)
		return;

	ani->setStatic(movement->_prevStatic->_id);
	ani->startMovement(static_cast<uint16>(movement->_id), 0, -1);

	const int count = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

	for (int frame = 0; frame < count; frame++) {
		Movement *current = ani->currMovement();

		// guard: a table of 100 frames per kind
		if (!current || frame >= kFramesPerKind)
			break;

		current->setCurFrame(frame);

		table[kind * kFramesPerKind + frame]._x = current->pivotX();
		table[kind * kFramesPerKind + frame]._y = current->pivotY();
	}

	ani->setCurStatics(ani->getStatic(staticsId));
	ani->setCurMovement(nullptr);
}

// scene12_buildObstacles (419C30)
void scene12_buildObstacles(Scene *scene, GameVar *var) {
	Common::Array<AniObject *> anis = scene->_aniObjects;

	for (uint i = 0; i < anis.size(); i++) {
		AniObject *ani = anis[i];

		if ((ani->_id == ANI_S12_1435 || ani->_id == ANI_S12_2728) && ani->_copyId != 0) {
			scene->removeAni(ani);
			delete ani;
		}
	}

	int count = 0;

	for (GameVar *node = var ? var->_subVars : nullptr; node; node = node->_nextVarObj) {
		if (scumm_stricmp(node->_varName.c_str(), "OBSTACLE"))
			continue;

		const int x = GameVar_getAttrAsInt(node, "nX");
		const int y = GameVar_getAttrAsInt(node, "nY");
		const int type = GameVar_getAttrAsInt(node, "nType");
		int aniId = 0;
		int staticsId = 0;
		int z = 0;
		const int *box = nullptr;

		switch (type) {
		case 1:
			aniId = ANI_S12_1435;
			staticsId = ST_S12_1437;
			box = rcPitBox;
			z = nPitZ;
			break;
		case 2:
			aniId = ANI_S12_1435;
			staticsId = ST_S12_2716;
			box = rcPit2Box;
			z = nPitZ;
			break;
		case 3:
			aniId = ANI_S12_2728;
			staticsId = ST_S12_2730;
			box = rcFrogBox;
			z = nFrogZ;
			break;
		default:
			break;
		}

		// guard: the original has no other type and uses unset values
		if (!box || count >= kMaxObstacles)
			continue;

		// guard: the original copies the template without a test
		AniObject *source = scene->findAniObjectByCopy(aniId);

		if (!source)
			continue;

		Obstacle &o = obstacles[count];

		for (int i = 0; i < 4; i++)
			o._box[i] = box[i];

		AniObject *ani = new AniObject(source);

		scene->addStaticAni(ani, true);
		ani->setCurStatics(ani->getStatic(staticsId));
		ani->setCurMovement(nullptr);
		ani->setPos(x, y);
		ani->_z = z;
		ani->setFlags(ani->_flags | 4);

		o._x = x;
		o._y = y;
		o._z = z;
		o._type = type;
		o._ani = ani;
		count++;
	}

	obstacleCount = count;

	if (nMultiplyLength > 0) {
		for (int copy = 1; copy < nMultiplyLength; copy++) {
			for (int j = 0; j < count; j++) {
				const int index = count * copy + j;

				// guard: the table has room for 342 records
				if (index >= kMaxObstacles)
					break;

				const Obstacle &src = obstacles[j];
				Obstacle &o = obstacles[index];

				o._x = src._x + obstacles[count - 1]._x * copy - 400;
				o._y = src._y;
				o._z = src._z;

				for (int i = 0; i < 4; i++)
					o._box[i] = src._box[i];

				o._type = src._type;

				AniObject *ani = new AniObject(src._ani);

				ani->setCurStatics(ani->getStatic(src._ani->getStaticsId()));
				ani->setCurMovement(nullptr);
				ani->setPos(o._x, o._y);
				ani->_z = o._z;
				ani->setFlags(4);
				scene->addStaticAni(ani, true);
				o._ani = ani;
			}
		}

		obstacleCount = nMultiplyLength * count;
	}

	// guard: no obstacle, no last record
	if (obstacleCount > 0 && obstacleCount <= kMaxObstacles)
		finishX = obstacles[obstacleCount - 1]._x - 400;
}

} // End of anonymous namespace

// scene12_drawProgress (419760)
void scene12_drawProgress() {
	picture3688->renderAtPos(178, 26);

	// guard: the original divides without a test
	if (!courseLength)
		return;

	int x = (ani1397->pivotX() - picture1451->pivotX()) * 324 / courseLength + 237;

	if (x < 237)
		x = 237;
	else if (x > 561)
		x = 561;

	picture3689->renderAtPos(x, 35);

	x = (ani1408->pivotX() - picture1451->pivotX()) * 324 / courseLength + 237;

	if (x < 237)
		x = 237;
	else if (x > 561)
		x = 561;

	picture3690->renderAtPos(x, 25);
}

// sceneHandler12 (419850)
int sceneHandler12(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC12_1431:
		scene12_startRace();
		break;
	case MSG_SC12_1449:
		game_setState(4, 0);
		playerState = (playerState & 0xFFFFFF1F) | kStateNormal;
		break;
	case MSG_SC12_1450:
		rivalState = (rivalState & 0xFFFFFF1F) | kStateNormal;
		break;
	case MSG_SC12_1454:
		g_ngi->_currentScene->runQueue(QU_S12_3418, 0);
		break;
	case kMsgUpdate:
		if (picture1451->pivotX() == -1)
			picture1451->setPos(0, picture1451->pivotY());

		if (picture1452->pivotX() == -1)
			picture1452->setPos(0, picture1452->pivotY());

		if (raceRunning) {
			scene12_tick();
			scene12_rivalAI();
			scene12_checkFinish();

			raceTicks++;

			if (!(playerState & kStateFinished))
				InfoPanel_setTimerText(g_infoPanel, 0, raceTicks * 7);

			if (!(rivalState & kStateFinished))
				InfoPanel_setTimerText(g_infoPanel, 1, raceTicks * 7);
		}

		if (bellTimer > 0) {
			bellTimer--;

			if (!bellTimer) {
				g_ngi->stopAllSoundInstances(SND_S12_2033);
				g_ngi->_currentScene->findAniObjectByCopy(ANI_S12_1417)->setStatic(ST_S12_1419);
			}
		}

		InfoPanel_setProgress(g_infoPanel, 0, static_cast<int>(playerNitro * 100.0));
		InfoPanel_setProgress(g_infoPanel, 1, static_cast<int>(rivalNitro * 100.0));
		g_ngi->_behaviorManager->update();
		break;
	default:
		break;
	}

	return 0;
}

// scene12_loadSettings (41A010)
void scene12_loadSettings(Scene *sc, GameVar *var) {
	ScrollScene *scene = static_cast<ScrollScene *>(sc);

	scene12_loadLayerSet(0, GameVar_getChildByAttrString(var, "name", "norm"));
	scene12_loadLayerSet(1, GameVar_getChildByAttrString(var, "name", "fast"));
	scene12_loadLayerSet(2, GameVar_getChildByAttrString(var, "name", "slow"));

	if (static_cast<int>(scene->_layers.size()) != layerCount) {
		scene->clearLayers();

		for (int i = 0; i < layerCount; i++)
			scene->addLayer(layerSets[speedMode][i]);
	} else {
		scene12_applyLayerSet(scene);
	}

	nRoadY1 = getInt(var, "nRoadY1");
	nRoadY2 = getInt(var, "nRoadY2");
	nBorderY1 = getInt(var, "nBorderY1");
	nBorderY2 = getInt(var, "nBorderY2");
	nKolSpeedNorm = getInt(var, "nKolSpeedNorm");
	nKolSpeedFast = getInt(var, "nKolSpeedFast");
	nKolSpeedSlow = getInt(var, "nKolSpeedSlow");
	nKarbSpeedNorm = getInt(var, "nKarbSpeedNorm");
	nKarbSpeedFast = getInt(var, "nKarbSpeedFast");
	nKarbSpeedSlow = getInt(var, "nKarbSpeedSlow");
	nStartTimeout = getInt(var, "nStartTimeout");
	fKolMaxVel = getFloat(var, "fKolMaxVel");
	fKarbMaxVel = getFloat(var, "fKarbMaxVel");
	nKolYOfs = getInt(var, "nKolYOfs");
	nKarbYOfs = getInt(var, "nKarbYOfs");
	getRect(var, "rcKolBox", rcKolBox);
	getRect(var, "rcKarbBox", rcKarbBox);
	getRect(var, "rcPitBox", rcPitBox);
	getRect(var, "rcPit2Box", rcPit2Box);
	getRect(var, "rcFrogBox", rcFrogBox);
	nPitZ = getInt(var, "nPitZ");
	nFrogZ = getInt(var, "nFrogZ");
	nDriveZ = getInt(var, "nDriveZ");
	nDriveX = getInt(var, "nDriveX");
	fKolNitroIncrease = getFloat(var, "fKolNitroIncrease");
	fKolNitroIncreaseFrog = getFloat(var, "fKolNitroIncreaseFrog");
	fKolNitroDecreaseAccel = getFloat(var, "fKolNitroDecreaseAccel");
	fKolNitroDecreaseBorder = getFloat(var, "fKolNitroDecreaseBorder");
	fKolNitroDecreasePit = getFloat(var, "fKolNitroDecreasePit");
	fKarbNitroIncrease = getFloat(var, "fKarbNitroIncrease");
	fKarbNitroDecreaseAccel = getFloat(var, "fKarbNitroDecreaseAccel");
	fKarbNitroDecreaseBorder = getFloat(var, "fKarbNitroDecreaseBorder");
	fKarbNitroDecreasePit = getFloat(var, "fKarbNitroDecreasePit");
	nKarbAiDelay = getInt(var, "nKarbAiDelay");
	fKarbAiNitroPercent = getFloat(var, "fKarbAiNitroPercent");
	fKarbNitroStart = getFloat(var, "fKarbNitroStart");
	nRingerDuration = getInt(var, "nRingerDuration");
	nMultiplyLength = getInt(var, "nMultiplyLength");
	fMouseSensivity = getFloat(var, "fMouseSensivity");
	nMouseBaseY = getInt(var, "nMouseBaseY");

	scene12_buildObstacles(scene, var);

	const int delta = finishX - scene->findPictureObjectById(PIC_S12_1451, 0)->pivotX();

	PictureObject *pic = scene->findPictureObjectById(PIC_S12_1451, 0);

	pic->setPos(pic->pivotX() + delta, pic->pivotY());
	pic->setFlags(pic->_flags | 4);
	picture1451 = pic;

	pic = scene->findPictureObjectById(PIC_S12_1452, 0);
	pic->setPos(pic->pivotX() + delta, pic->pivotY());
	pic->setFlags(pic->_flags | 4);
	picture1452 = pic;

	scene->buildDrawList();
}

// scene12_initScene (41A9E0)
void scene12_initScene(Scene *sc, int entrance) {
	ScrollScene *scene = static_cast<ScrollScene *>(sc);

	for (uint i = 0; i < scene->_pictureObjects.size(); i++)
		scene->_pictureObjects[i]->setFlags(scene->_pictureObjects[i]->_flags & 0xFFFB);

	for (uint i = 0; i < scene->_renderableAnis.size(); i++) {
		AniObject *ani = scene->_renderableAnis[i];

		// guard: an animation without statics
		if (!ani->getStaticsId() && !ani->currMovement() && !ani->_staticsList.empty())
			ani->setCurStatics(ani->_staticsList[0]);
	}

	scene->findPictureObjectById(PIC_S12_1455, 0)->setFlags(4);
	scene->findPictureObjectById(PIC_S12_1456, 0)->setFlags(4);

	scene483570 = scene;
	scene->setFrozen(true);

	ani1397 = scene->findAniObjectByCopy(ANI_S12_1397);
	ani1408 = scene->findAniObjectByCopy(ANI_S12_1408);
	ani1445 = scene->findAniObjectByCopy(ANI_S12_1445);
	ani1441 = scene->findAniObjectByCopy(ANI_S12_1441);

	picture3688 = scene->findPictureObjectById(PIC_S12_3688, 0);
	picture3689 = scene->findPictureObjectById(PIC_S12_3689, 0);
	picture3690 = scene->findPictureObjectById(PIC_S12_3690, 0);

	raceLayerIndex = 0;
	raceRunning = 0;
	playerSpeed = 0;
	rivalSpeed = 0;
	startTimer = 0;
	speedMode = 0;
	playerY = 0.0;
	raceSpare = 0;
	playerVelY = 0.0;
	playerAccelY = 0.0;
	rivalVelY = 0.0;
	rivalAccelY = 0.0;
	playerFrameKind = 0;
	obstacleCount = 0;
	playerNitro = 1.0;
	rivalNitro = 1.0;
	playerState = kStateNormal;
	rivalState = kStateNormal;
	rivalSeeking = 0;
	aiTimer = 0;
	rivalTarget = 0.0;
	bellTimer = 0;
	raceTicks = 0;

	Scene *saved = g_ngi->_currentScene;

	g_ngi->_currentScene = scene;

	scene12_recordBikeFrames(playerFrames, ani1397, ST_S12_1399, 0, MV_S12_1398);
	scene12_recordBikeFrames(playerFrames, ani1397, ST_S12_1399, 1, MV_S12_1402);
	scene12_recordBikeFrames(playerFrames, ani1397, ST_S12_1399, 2, MV_S12_1400);
	scene12_recordBikeFrames(playerFrames, ani1397, ST_S12_1399, 3, MV_S12_1404);
	scene12_recordBikeFrames(rivalFrames, ani1408, ST_S12_1410, 0, MV_S12_1409);
	scene12_recordBikeFrames(rivalFrames, ani1408, ST_S12_1410, 1, MV_S12_1413);
	scene12_recordBikeFrames(rivalFrames, ani1408, ST_S12_1410, 2, MV_S12_1411);
	scene12_recordBikeFrames(rivalFrames, ani1408, ST_S12_1410, 3, MV_S12_1415);

	g_ngi->_currentScene = saved;

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);

	InfoPanel_setTimerText(g_infoPanel, 0, 0);
	InfoPanel_setTimerText(g_infoPanel, 1, 0);

	courseLength = ani1397->pivotX() - picture1451->pivotX();
}

int scene12_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
