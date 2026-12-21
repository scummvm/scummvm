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
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	SC_S18_318 = 318,
	SC_S18_327 = 327,
	ANI_S18_2145 = 2145,
	ANI_S18_2215 = 2215,
	ANI_S18_2228 = 2228,
	ANI_S18_2235 = 2235,
	ANI_S18_2240 = 2240,
	ST_S18_2147 = 2147,
	ST_S18_2149 = 2149,
	ST_S18_2217 = 2217,
	ST_S18_2219 = 2219,
	ST_S18_2222 = 2222,
	ST_S18_2237 = 2237,
	ST_S18_2239 = 2239,
	ST_S18_2735 = 2735,
	ST_S18_18531 = 18531,
	ST_S18_18601 = 18601,
	ST_S18_18603 = 18603,
	ST_S18_18606 = 18606,
	MV_S18_2148 = 2148,
	MV_S18_2150 = 2150,
	MV_S18_2151 = 2151,
	MV_S18_2153 = 2153,
	MV_S18_2155 = 2155,
	MV_S18_2157 = 2157,
	MV_S18_2159 = 2159,
	MV_S18_2161 = 2161,
	MV_S18_2163 = 2163,
	MV_S18_2166 = 2166,
	MV_S18_2168 = 2168,
	MV_S18_2170 = 2170,
	MV_S18_2172 = 2172,
	MV_S18_2174 = 2174,
	MV_S18_2176 = 2176,
	MV_S18_2178 = 2178,
	MV_S18_2180 = 2180,
	MV_S18_2182 = 2182,
	MV_S18_2184 = 2184,
	MV_S18_2186 = 2186,
	MV_S18_2188 = 2188,
	MV_S18_2190 = 2190,
	MV_S18_2218 = 2218,
	MV_S18_2220 = 2220,
	MV_S18_2221 = 2221,
	MV_S18_2231 = 2231,
	MV_S18_2236 = 2236,
	MV_S18_2241 = 2241,
	MV_S18_2252 = 2252,
	MV_S18_2256 = 2256,
	MV_S18_2257 = 2257,
	MV_S18_2258 = 2258,
	MV_S18_2262 = 2262,
	MV_S18_2263 = 2263,
	MV_S18_2264 = 2264,
	MV_S18_2268 = 2268,
	MV_S18_2269 = 2269,
	MV_S18_2270 = 2270,
	MV_S18_2274 = 2274,
	MV_S18_2275 = 2275,
	MV_S18_2276 = 2276,
	MV_S18_2280 = 2280,
	MV_S18_2281 = 2281,
	MV_S18_2282 = 2282,
	MV_S18_2286 = 2286,
	MV_S18_2287 = 2287,
	MV_S18_2288 = 2288,
	MV_S18_2289 = 2289,
	MV_S18_2290 = 2290,
	MV_S18_2294 = 2294,
	MV_S18_2296 = 2296,
	MV_S18_2750 = 2750,
	QU_S18_2249 = 2249,
	QU_S18_2250 = 2250,
	PIC_S18_2245 = 2245,
	PIC_S18_2246 = 2246,
	PIC_S18_2247 = 2247,
	PIC_S18_2248 = 2248,
	PIC_S18_2299 = 2299,
	PIC_S18_3691 = 3691,
	PIC_S18_3692 = 3692,
	PIC_S18_3693 = 3693,
	PIC_S18_3694 = 3694,
	PIC_S18_3695 = 3695,
	MSG_S18_513 = 513,
	MSG_S18_2244 = 2244,
	MSG_S18_2251 = 2251,
	MSG_S18_2749 = 2749,
	SND_S18_3139 = 3139,
	SND_S18_3140 = 3140,
	SND_S18_3141 = 3141,
	SND_S18_3142 = 3142,
	SND_S18_3143 = 3143,
	SND_S18_3144 = 3144,
	SND_S18_3145 = 3145,
	SND_S18_3146 = 3146,
	SND_S18_3147 = 3147,
};

} // End of anonymous namespace


// the obstacles of the course (483C48, ten slots): a picture or an ani (the flag)
struct Obstacle {
	VisibleObject *_object;
	int _isAni;
};

// the settings of the scene (483D3C to 483DD0)
static int g_nShefDelayA;
static int g_nShefDelayB;
static int g_nBoatDelayNorm;
static int g_nBoatDelayAftergood;
static int g_nPhaseDelay;
static int g_nBoatNormalAmp;
static int g_nBoatMaxAmp;
static int g_nMovePeakU;
static int g_nMovePeakD;
static int g_nMovePeakM;
static int g_nKarbSpeed;
static int g_nBoatSpeedMin;
static int g_nBoatSpeedMax;
static int g_nSpeedUpdateDelay;
static int g_nBoatScreenSpeedFwd;
static int g_nBoatScreenSpeedBack;
static int g_nBoatPosMin;
static int g_nBoatPosMax;
static int g_nTurnX;
static int g_nTurnXOfs;
static int g_nFinishXOfs;
static int g_nFinishTimeout;
static int g_nBuoyX1;
static int g_nBuoyX2;
static int g_nBuoyY;
static int g_nBuoyZ;
static int g_nMineX;
static int g_nMineY;
static int g_nSubmarineX;
static int g_nWaveDelay;
static int g_nWavePercent;
static int g_nWaveX1;
static int g_nWaveX2;
static int g_nWaveY;
static int g_nWaveZ;
static int g_nWaveSpeed;
static int g_nWaveZoneX1;
static int g_nWaveZoneX2;

// the state of the race
static Obstacle g_obstacles[10];        // 483C48
static Movement *g_movements[21];       // 483CE8: seven speed levels with three variants of the stroke
static int g_playerRacing;              // 483DD4
static int g_rivalRacing;               // 483DD8
static int g_playerReturn;              // 483DDC
static int g_rivalReturn;               // 483DE0
static int g_playerWave;                // 483DE4
static int g_rivalWave;                 // 483DE8
static int g_speedLevel;                // 483DEC
static int g_strokeCounter;             // 483DF0
static int g_levelCounter;              // 483DF4
static int g_speed;                     // 483DF8
static int g_targetSpeed;               // 483DFC
static int g_targetX;                   // 483E00
static int g_screenSpeed;               // 483E04
static int g_rivalSpeed;                // 483E08
static int g_scrollDelta;               // 483E0C
static int g_strokeDelay;               // 483E10
static int g_waveCounter;               // 483E14
static int g_finished;                  // 483E18
static int g_finishCountdown;           // 483E1C
static int g_elapsed;                   // 483E20
static int g_timerRunning;              // 483E24
static int g_rivalDone;                 // 483E28
static int g_playerDone;                // 483E2C
static AniObject *g_player;             // 483E30
static AniObject *g_rival;              // 483E34
static AniObject *g_wave;               // 483E38
static PictureObject *g_strip1;         // 483E3C
static PictureObject *g_strip2;         // 483E40
static PictureObject *g_progressBar;    // 483E44
static PictureObject *g_markerPlayer;   // 483E48
static PictureObject *g_markerRival;    // 483E4C
static PictureObject *g_markerPlayerBack;  // 483E50
static PictureObject *g_markerRivalBack;   // 483E54
static int g_courseLength;              // 483E58

// the table of the movements: level, variant 0 to 2
static Movement *scene18_movement(int level, int variant) {
	return g_movements[3 * level + variant];
}

// the position of an object that the original reads from the movement while one runs
static void scene18_getPos(AniObject *ani, int &x, int &y) {
	Movement *movement = ani->currMovement();

	if (movement) {
		x = static_cast<int>(movement->_x);
		y = static_cast<int>(movement->_y);
	} else {
		x = ani->pivotX();
		y = ani->pivotY();
	}
}

// the original moves the ani to the position of its movement before it starts another
static void scene18_syncPos(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (movement)
		ani->setPos(static_cast<int>(movement->_x), static_cast<int>(movement->_y));
}

// at a change of the stroke the frame and the counter go to the new movement
static void scene18_switchMovement(AniObject *ani, Movement *target, int frame, int counter) {
	scene18_syncPos(ani);

	ani->setStatic(target->_prevStatic->_id);
	ani->startMovement(target->_id, 0, -1);

	// guard: the original reads the movement without a test
	if (Movement *movement = ani->currMovement()) {
		movement->setCurFrame(frame);
		movement->_counter = counter;
	}
}

// scene18_startRace (4219A0)
static void scene18_startRace() {
	scene18_syncPos(g_player);

	if (g_playerReturn) {
		g_player->setStatic(ST_S18_18531);
		g_player->startMovement(MV_S18_2750, 0, -1);
	} else {
		g_player->setStatic(ST_S18_2147);
		g_player->startMovement(MV_S18_2148, 0, -1);
	}

	game_setState(4, 0);
	g_playerRacing = 1;
	g_speedLevel = 0;
	g_strokeCounter = 0;
	g_levelCounter = 0;
}

// scene18_readyToStart (421A40)
static void scene18_readyToStart() {
	if (g_playerReturn) {
		g_player->setStatic(ST_S18_18531);

		if (g_player->pivotX() < g_nFinishXOfs + g_obstacles[4]._object->pivotX())
			g_player->setPos(g_nFinishXOfs + g_obstacles[4]._object->pivotX() + 10, g_player->pivotY());
	} else {
		g_player->setStatic(ST_S18_2147);
	}

	game_setState(2, 0);
}

// scene18_leave (421AE0)
static void scene18_leave() {
	g_ngi->_gameLoader->preloadScene(SC_S18_318, SC_S18_327);
}

// the movements of the first leg and of the way back
static const int kMovementsA[21] = {
	MV_S18_2150, MV_S18_2163, MV_S18_2178, MV_S18_2151, MV_S18_2166, MV_S18_2180, MV_S18_2153,
	MV_S18_2168, MV_S18_2182, MV_S18_2155, MV_S18_2170, MV_S18_2184, MV_S18_2157, MV_S18_2172,
	MV_S18_2186, MV_S18_2159, MV_S18_2174, MV_S18_2188, MV_S18_2161, MV_S18_2176, MV_S18_2190
};

static const int kMovementsB[21] = {
	MV_S18_2252, MV_S18_2256, MV_S18_2257, MV_S18_2258, MV_S18_2262, MV_S18_2263, MV_S18_2264,
	MV_S18_2268, MV_S18_2269, MV_S18_2270, MV_S18_2274, MV_S18_2275, MV_S18_2276, MV_S18_2280,
	MV_S18_2281, MV_S18_2282, MV_S18_2286, MV_S18_2287, MV_S18_2288, MV_S18_2289, MV_S18_2290
};

// scene18_loadMovementsA (421B00)
static void scene18_loadMovementsA() {
	memset(g_movements, 0, sizeof(g_movements));

	for (int i = 0; i < 21; i++)
		g_movements[i] = g_player->getMovement(kMovementsA[i]);
}

// scene18_loadMovementsB (421CD0)
static void scene18_loadMovementsB() {
	memset(g_movements, 0, sizeof(g_movements));

	for (int i = 0; i < 21; i++)
		g_movements[i] = g_player->getMovement(kMovementsB[i]);
}

// scene18_calcTarget (421FE0)
static void scene18_calcTarget() {
	const int target = g_nBoatPosMin + (g_nBoatPosMax - g_nBoatPosMin) * (g_nBoatMaxAmp - g_speedLevel) / g_nBoatMaxAmp;

	if (abs(g_player->pivotX() - target) > 20) {
		g_targetX = target;

		if (target >= g_player->pivotX()) {
			if (g_playerReturn)
				g_screenSpeed = g_nBoatScreenSpeedBack;
			else
				g_screenSpeed = g_nBoatScreenSpeedFwd;
		} else {
			int speed = g_nBoatScreenSpeedBack;

			if (g_playerReturn)
				speed = g_nBoatScreenSpeedFwd;

			g_screenSpeed = -speed;
		}
	}
}

// scene18_onPushClick (421EA0)
static void scene18_onPushClick() {
	scene18_syncPos(g_player);

	Movement *movement = g_player->currMovement();

	if (movement || g_player->currStatics() != scene18_movement(g_speedLevel, 0)->_prevStatic) {
		if (movement && movement == scene18_movement(g_speedLevel, 0)) {
			g_ngi->playSound(SND_S18_3140, 0);

			scene18_switchMovement(g_player, scene18_movement(g_speedLevel, 1), movement->_curFrame, movement->_counter);

			g_strokeCounter = 0;
		}
	} else {
		g_ngi->playSound(SND_S18_3140, 0);

		g_player->setStatic(scene18_movement(g_speedLevel, 1)->_prevStatic->_id);

		g_strokeCounter = 0;
	}
}

// scene18_updateSpeedLevel (422080)
static void scene18_updateSpeedLevel() {
	Movement *movement = g_player->currMovement();

	if (!movement)
		return;

	int level = g_speedLevel;
	const bool variant1 = movement == scene18_movement(level, 1);
	const bool variant2 = movement == scene18_movement(level, 2);
	const int frame = movement->_curFrame;

	if (frame <= g_nMovePeakU || frame > g_nMovePeakD) {
		if (g_speedLevel <= 0) {
			g_strokeDelay = g_nBoatDelayAftergood;
		} else {
			g_speedLevel--;
			level = g_speedLevel;
		}
	} else {
		if (g_speedLevel >= g_nBoatMaxAmp)
			return;

		g_speedLevel++;
		level = g_speedLevel;
	}

	Movement *target;

	if (variant1)
		target = scene18_movement(level, 1);
	else if (variant2)
		target = scene18_movement(level, 2);
	else
		target = scene18_movement(level, 0);

	scene18_switchMovement(g_player, target, movement->_curFrame, movement->_counter);

	g_levelCounter = 0;

	scene18_calcTarget();
}

// scene18_playerFinished (4221C0)
static void scene18_playerFinished() {
	game_setState(1, 0);

	g_player->setStatic(ST_S18_18531);
	g_playerDone = 1;

	profile_addScore(g_profile, 0, g_elapsed);

	g_finished++;

	if (g_finished > 1)
		g_finishCountdown = g_nFinishTimeout;
}

// scene18_rivalFinished (422220)
static void scene18_rivalFinished() {
	g_rival->setStatic(ST_S18_18601);
	g_rivalDone = 1;

	profile_addScore(g_profile, 1, g_elapsed);

	g_finished++;

	if (g_finished > 1)
		g_finishCountdown = g_nFinishTimeout;
}

// scene18_turnPlayer (422270)
static void scene18_turnPlayer() {
	game_setState(1, 0);

	g_playerReturn = 1;
	g_speedLevel = 0;
	g_targetSpeed = 0;
	g_scrollDelta = 0;

	scene18_loadMovementsB();
	scene18_syncPos(g_player);

	g_player->setStatic(ST_S18_2149);

	runQueueByIdWithAni(g_player, QU_S18_2249, 1);

	g_nBoatPosMin = 800 - g_nBoatPosMin;
	g_nBoatPosMax = 800 - g_nBoatPosMax;
}

// scene18_turnRival (422310)
static void scene18_turnRival() {
	g_rivalReturn = 1;
	g_rivalSpeed = 0;

	scene18_syncPos(g_rival);

	g_rival->setStatic(ST_S18_2219);

	runQueueByIdWithAni(g_rival, QU_S18_2250, 1);
}

// scene18_updatePlayerSpeed (422370)
static void scene18_updatePlayerSpeed() {
	int x;
	int y;

	scene18_getPos(g_player, x, y);

	int screenSpeed = g_screenSpeed;
	int speed = g_speed;

	if (g_ngi->_updateTicks % static_cast<uint>(g_nSpeedUpdateDelay) == 0) {
		if (g_speed < g_targetSpeed)
			g_speed++;
		else if (g_speed > g_targetSpeed)
			g_speed--;

		speed = g_speed;
		screenSpeed = g_screenSpeed;

		if (g_screenSpeed != 0 && ((g_screenSpeed < 0 && x < g_targetX) || (g_screenSpeed > 0 && x > g_targetX))) {
			screenSpeed = 0;
			g_screenSpeed = 0;
		}
	}

	int offset;

	if (g_playerReturn)
		offset = screenSpeed - speed;
	else
		offset = speed + screenSpeed;

	g_player->setPos(offset + x, y);
}

// scene18_updatePlayer (422440)
static void scene18_updatePlayer() {
	static const int kSounds[6] = { SND_S18_3139, SND_S18_3142, SND_S18_3143, SND_S18_3144, SND_S18_3145, SND_S18_3146 };

	int level = g_speedLevel;

	if (!g_player->currMovement()) {
		g_ngi->playSound(level >= 0 && level < 6 ? kSounds[level] : SND_S18_3147, 0);

		level = g_speedLevel;

		Statics *statics = g_player->currStatics();
		Movement *variant0 = scene18_movement(level, 0);

		if (statics == variant0->_prevStatic) {
			g_player->startMovement(variant0->_id, 0, -1);
		} else {
			Movement *variant1 = scene18_movement(level, 1);

			if (statics == variant1->_prevStatic) {
				g_player->startMovement(variant1->_id, 0, -1);
			} else {
				Movement *variant2 = scene18_movement(level, 2);

				if (statics == variant2->_prevStatic)
					g_player->startMovement(variant2->_id, 0, -1);
			}
		}

		level = g_speedLevel;
	}

	if (g_playerWave) {
		Movement *movement = g_player->currMovement();

		// guard: the original reads the movement without a test
		if (movement) {
			const int frames = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

			if (movement->_curFrame < frames - 1 && movement->_counter == 0) {
				g_player->update(41);

				level = g_speedLevel;
			}
		}
	}

	Movement *movement = g_player->currMovement();

	if (movement) {
		if (movement == scene18_movement(level, 1)) {
			g_strokeCounter++;

			if (g_strokeCounter > g_nShefDelayA) {
				scene18_switchMovement(g_player, scene18_movement(level, 2), movement->_curFrame, movement->_counter);

				g_strokeCounter = 0;

				g_ngi->playSound(SND_S18_3141, 0);

				if (!g_playerRacing)
					return;

				level = g_speedLevel;
			}
		} else if (movement == scene18_movement(level, 2)) {
			g_strokeCounter++;

			if (g_strokeCounter > g_nShefDelayB) {
				scene18_switchMovement(g_player, scene18_movement(level, 0), movement->_curFrame, movement->_counter);

				g_strokeCounter = 0;

				level = g_speedLevel;
			}
		}
	}

	g_levelCounter++;

	if (g_levelCounter > g_strokeDelay) {
		if (level < g_nBoatNormalAmp) {
			Movement *current = g_player->currMovement();

			// guard: the original reads the movement without a test
			if (current) {
				const int frame = current->_curFrame;
				const int counter = current->_counter;
				const bool variant1 = current == scene18_movement(level, 1);
				const bool variant2 = current == scene18_movement(level, 2);

				level++;
				g_speedLevel = level;

				Movement *target;

				if (variant1)
					target = scene18_movement(level, 1);
				else if (variant2)
					target = scene18_movement(level, 2);
				else
					target = scene18_movement(level, 0);

				scene18_switchMovement(g_player, target, frame, counter);

				scene18_calcTarget();

				level = g_speedLevel;
			}
		}

		g_levelCounter = 0;
		g_strokeDelay = g_nBoatDelayNorm;
	}

	g_targetSpeed = g_nBoatSpeedMin + (g_nBoatMaxAmp - level) * (g_nBoatSpeedMax - g_nBoatSpeedMin) / g_nBoatMaxAmp;

	int x;
	int y;

	scene18_getPos(g_player, x, y);

	if (g_playerReturn) {
		if (x < g_nFinishXOfs + g_obstacles[4]._object->pivotX()) {
			scene18_playerFinished();
			g_playerRacing = 0;
		}
	} else {
		g_scrollDelta = -g_speed;

		if (x > g_nTurnXOfs + g_obstacles[0]._object->pivotX()) {
			scene18_turnPlayer();
			g_playerRacing = 0;
		}
	}
}

// scene18_moveRival (4228C0)
static void scene18_moveRival() {
	g_rivalSpeed = g_nKarbSpeed;

	int x;
	int y;

	scene18_getPos(g_rival, x, y);

	if (g_rivalReturn)
		g_rival->setPos(x - g_nKarbSpeed, y);
	else
		g_rival->setPos(g_nKarbSpeed + x, y);
}

// scene18_updateRival (422940)
static void scene18_updateRival() {
	if (!g_rival->currMovement() && g_rival->currStatics()) {
		switch (g_rival->currStatics()->_id) {
		case ST_S18_2219:
			g_rival->startMovement(MV_S18_2220, 0, -1);
			break;

		case ST_S18_2222:
			g_rival->startMovement(MV_S18_2221, 0, -1);
			break;

		case ST_S18_18603:
			g_rival->startMovement(MV_S18_2294, 0, -1);
			break;

		case ST_S18_18606:
			g_rival->startMovement(MV_S18_2296, 0, -1);
			break;

		default:
			break;
		}
	}

	Movement *movement = g_rival->currMovement();

	// guard: the original reads the movement without a test
	if (movement) {
		const int id = movement->_id;
		bool change;

		if (g_rivalWave)
			change = id == MV_S18_2220 || id == MV_S18_2294;
		else
			change = id == MV_S18_2221 || id == MV_S18_2296;

		if (change) {
			const int frame = movement->_curFrame;
			const int counter = movement->_counter;

			scene18_syncPos(g_rival);

			switch (g_rival->currMovement()->_id) {
			case MV_S18_2220:
				g_rival->setStatic(ST_S18_2222);
				g_rival->startMovement(MV_S18_2221, 0, -1);
				break;

			case MV_S18_2221:
				g_rival->setStatic(ST_S18_2219);
				g_rival->startMovement(MV_S18_2220, 0, -1);
				break;

			case MV_S18_2294:
				g_rival->setStatic(ST_S18_18606);
				g_rival->startMovement(MV_S18_2296, 0, -1);
				break;

			case MV_S18_2296:
				g_rival->setStatic(ST_S18_18603);
				g_rival->startMovement(MV_S18_2294, 0, -1);
				break;

			default:
				break;
			}

			if (Movement *current = g_rival->currMovement()) {
				current->setCurFrame(frame);
				current->_counter = counter;
			}
		}
	}

	int x;
	int y;

	scene18_getPos(g_rival, x, y);

	if (g_rivalReturn) {
		if (x < g_obstacles[4]._object->pivotX() + g_nFinishXOfs) {
			scene18_rivalFinished();
			g_rivalRacing = 0;
		}
	} else if (x > g_obstacles[0]._object->pivotX() + g_nTurnXOfs) {
		scene18_turnRival();
		g_rivalRacing = 0;
	}
}

// scene18_updateScroll (422B40)
static void scene18_updateScroll() {
	AniObject *buoy = static_cast<AniObject *>(g_obstacles[1]._object);
	const int buoyX = buoy->pivotX();
	int x;
	int y;

	if (g_playerReturn) {
		if (buoyX > g_nBuoyX2) {
			scene18_getPos(buoy, x, y);
			buoy->setPos(g_nBuoyX1, y);
		}

		if (g_scrollDelta != 0 && g_ngi->_updateTicks % static_cast<uint>(g_speedLevel + 1) == 0) {
			int stripX = g_strip1->pivotX() + 1;

			if (stripX > 0) {
				PictureObject *strip = g_strip1;

				stripX = g_strip1->pivotX() - 1599;
				g_strip1 = g_strip2;
				g_strip2 = strip;
			}

			if (stripX == -1)
				stripX = -2;

			g_strip1->setPos(stripX, 0);
			g_strip2->setPos(stripX + 1600, 0);
		}
	} else {
		if (buoyX < g_nBuoyX1) {
			scene18_getPos(buoy, x, y);
			buoy->setPos(g_nBuoyX2, y);
		}

		if (g_scrollDelta != 0 && g_ngi->_updateTicks % static_cast<uint>(g_speedLevel + 1) == 0) {
			int stripX = g_strip1->pivotX() - 1;

			if (stripX < -1600) {
				PictureObject *strip = g_strip1;

				stripX += 1600;
				g_strip1 = g_strip2;
				g_strip2 = strip;
			}

			if (stripX == -1)
				stripX = -2;

			g_strip1->setPos(stripX, 0);
			g_strip2->setPos(stripX + 1600, 0);
		}
	}

	for (int i = 0; i < 10; i++) {
		VisibleObject *object = g_obstacles[i]._object;

		if (!object)
			continue;

		int objectX;
		int objectY;

		if (g_obstacles[i]._isAni)
			scene18_getPos(static_cast<AniObject *>(object), objectX, objectY);
		else {
			objectX = object->pivotX();
			objectY = object->pivotY();
		}

		AniObject *ani = static_cast<AniObject *>(object);

		if (objectX < g_nBuoyX2 && objectX > g_nBuoyX1 && g_obstacles[i]._isAni && !ani->currMovement()) {
			if (ani->currStatics() && ani->currStatics()->_id == ST_S18_2237)
				ani->startMovement(MV_S18_2236, 0, -1);
			else if (ani->currStatics() && ani->currStatics()->_id == ST_S18_2239)
				ani->startMovement(MV_S18_2241, 0, -1);

			objectX = ani->pivotX();
			objectY = ani->pivotY();
		}

		int newX = g_scrollDelta + objectX;

		if (newX == -1)
			newX = -2;

		object->setPos(newX, objectY);
	}

	scene18_getPos(g_player, x, y);
	g_player->setPos(g_scrollDelta + x, y);

	scene18_getPos(g_rival, x, y);
	g_rival->setPos(g_scrollDelta + x, y);

	if (g_obstacles[4]._object->pivotX() <= 0) {
		if (g_playerRacing) {
			if (g_playerReturn)
				g_scrollDelta = g_speed;
			else
				g_scrollDelta = -g_speed;
		}
	} else {
		g_obstacles[4]._object->setPos(0, g_obstacles[4]._object->pivotY());
		g_scrollDelta = 0;
	}
}

// scene18_spawnWave (422E70)
static void scene18_spawnWave() {
	g_wave->setCurStatics(g_wave->getStatic(ST_S18_2735));
	g_wave->setCurMovement(nullptr);

	int x;

	if (g_playerReturn)
		x = (g_nWaveX2 - g_nWaveX1) * static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) / 0x7FFF - g_nWaveX1 + 800;
	else
		x = g_nWaveX1 + (g_nWaveX2 - g_nWaveX1) * static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) / 0x7FFF;

	g_wave->setPos(x, g_nWaveY);
	g_wave->_z = g_nWaveZ;
	g_wave->setFlags(g_wave->_flags | 4);
	g_wave->startMovement(MV_S18_2231, 0, -1);
}

// scene18_updateWave (422F50)
static void scene18_updateWave() {
	g_waveCounter++;

	if (g_waveCounter > g_nWaveDelay && static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) < 0x7FFF * g_nWavePercent / 100) {
		scene18_spawnWave();
		g_waveCounter = 0;
	}

	Movement *movement = g_wave->currMovement();

	if (movement) {
		const int x = g_nWaveSpeed + static_cast<int>(movement->_x);

		g_wave->setPos(x, static_cast<int>(movement->_y));

		if (g_playerRacing) {
			int playerX;
			int playerY;

			scene18_getPos(g_player, playerX, playerY);

			if (playerX <= g_nWaveZoneX1 + x) {
				g_playerWave = 0;
			} else {
				g_playerWave = 1;

				if (playerX >= g_nWaveZoneX2 + x)
					g_playerWave = 0;
			}
		}

		if (g_rivalRacing) {
			int rivalX;
			int rivalY;

			scene18_getPos(g_rival, rivalX, rivalY);

			if (rivalX <= x + g_nWaveZoneX1) {
				g_rivalWave = 0;
			} else {
				g_rivalWave = 1;

				if (rivalX >= x + g_nWaveZoneX2)
					g_rivalWave = 0;
			}
		}
	} else {
		g_wave->hide();
		g_playerWave = 0;
		g_rivalWave = 0;
	}
}

// scene18_startRival (423070)
static void scene18_startRival() {
	if (g_rivalReturn) {
		g_rival->setStatic(ST_S18_18603);
		g_rival->startMovement(MV_S18_2294, 0, -1);
	} else {
		g_rival->setStatic(ST_S18_2217);
		g_rival->startMovement(MV_S18_2218, 0, -1);
	}

	g_rivalRacing = 1;
	g_timerRunning = 1;
}

// scene18_drawProgress (4230D0): the overlay of the scene
void scene18_drawProgress() {
	g_progressBar->renderAtPos(178, 16);

	int x = 324 * (g_player->pivotX() - g_nFinishXOfs - g_obstacles[4]._object->pivotX()) / g_courseLength + 237;

	if (x >= 237) {
		if (x > 561)
			x = 561;
	} else {
		x = 237;
	}

	PictureObject *marker = g_markerPlayer;

	if (g_playerReturn)
		marker = g_markerPlayerBack;

	marker->renderAtPos(x, 35);

	x = 324 * (g_rival->pivotX() - g_nFinishXOfs - g_obstacles[4]._object->pivotX()) / g_courseLength + 237;

	if (x >= 237) {
		if (x > 561)
			x = 561;
	} else {
		x = 237;
	}

	marker = g_markerRival;

	if (g_rivalReturn)
		marker = g_markerRivalBack;

	marker->renderAtPos(x, 25);
}

// sceneHandler18 (4231E0)
int sceneHandler18(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_S18_2244:
	case MSG_S18_2251:
		scene18_startRival();
		break;

	case MSG_S18_2749:
		scene18_readyToStart();
		break;

	case kMsgLButtonDown:
		if (g_gameState & 2) {
			scene18_startRace();
		} else if (g_gameState & 4) {
			scene18_onPushClick();
			scene18_updateSpeedLevel();
		}
		break;

	case kMsgUpdate: {
		if (g_playerRacing)
			scene18_updatePlayer();

		if (g_rivalRacing)
			scene18_updateRival();

		scene18_updatePlayerSpeed();
		scene18_moveRival();
		scene18_updateScroll();
		scene18_updateWave();

		if (g_finished > 1) {
			g_nFinishTimeout--;

			if (g_nFinishTimeout <= 0)
				scene18_leave();
		}

		int elapsed = g_elapsed;

		if (g_timerRunning) {
			g_elapsed++;
			elapsed = g_elapsed;
		}

		if (!g_playerDone) {
			InfoPanel_setTimerText(g_infoPanel, 0, 7 * elapsed);
			elapsed = g_elapsed;
		}

		if (!g_rivalDone)
			InfoPanel_setTimerText(g_infoPanel, 1, 7 * elapsed);

		g_ngi->_behaviorManager->update();
		break;
	}

	case MSG_S18_513:
		g_playerRacing = 1;
		break;

	default:
		break;
	}

	return 0;
}

// scene18_setPhaseDelay (423330)
static void scene18_setPhaseDelay(Scene *scene, int aniId) {
	AniObject *ani = scene->findAniObjectById(aniId, -1);

	for (uint i = 0; i < ani->_movements.size(); i++)
		ani->_movements[i]->_loopDelay = g_nPhaseDelay;
}

// scene18_loadSettings (423360)
void scene18_loadSettings(Scene *sc, GameVar *var) {
	g_nShefDelayA = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nShefDelayA"), "value");
	g_nShefDelayB = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nShefDelayB"), "value");
	g_nBoatDelayNorm = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatDelayNorm"), "value");
	g_nBoatDelayAftergood = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatDelayAftergood"), "value");
	g_nPhaseDelay = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nPhaseDelay"), "value");
	g_nBoatNormalAmp = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatNormalAmp"), "value");
	g_nBoatMaxAmp = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatMaxAmp"), "value");
	g_nMovePeakU = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMovePeakU"), "value");
	g_nMovePeakD = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMovePeakD"), "value");
	g_nMovePeakM = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMovePeakM"), "value");
	g_nKarbSpeed = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbSpeed"), "value");
	g_nBoatSpeedMin = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatSpeedMin"), "value");
	g_nBoatSpeedMax = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatSpeedMax"), "value");
	g_nSpeedUpdateDelay = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nSpeedUpdateDelay"), "value");
	g_nBoatScreenSpeedFwd = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatScreenSpeedFwd"), "value");
	g_nBoatScreenSpeedBack = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatScreenSpeedBack"), "value");
	g_nBoatPosMin = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatPosMin"), "value");
	g_nBoatPosMax = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBoatPosMax"), "value");
	g_nTurnX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nTurnX"), "value");
	g_nTurnXOfs = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nTurnXOfs"), "value");
	g_nFinishXOfs = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nFinishXOfs"), "value");
	g_nFinishTimeout = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nFinishTimeout"), "value");
	g_nBuoyX1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBuoyX1"), "value");
	g_nBuoyX2 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBuoyX2"), "value");
	g_nBuoyY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBuoyY"), "value");
	g_nBuoyZ = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nBuoyZ"), "value");
	g_nMineX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMineX"), "value");
	g_nMineY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMineY"), "value");
	g_nSubmarineX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nSubmarineX"), "value");
	g_nWaveDelay = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveDelay"), "value");
	g_nWavePercent = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWavePercent"), "value");
	g_nWaveX1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveX1"), "value");
	g_nWaveX2 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveX2"), "value");
	g_nWaveY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveY"), "value");
	g_nWaveZ = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveZ"), "value");
	g_nWaveSpeed = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveSpeed"), "value");
	g_nWaveZoneX1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveZoneX1"), "value");
	g_nWaveZoneX2 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWaveZoneX2"), "value");

	scene18_setPhaseDelay(sc, ANI_S18_2145);
	scene18_setPhaseDelay(sc, ANI_S18_2215);
}

// scene18_initObstacles (423950)
static void scene18_initObstacles(Scene *sc) {
	memset(g_obstacles, 0, sizeof(g_obstacles));

	PictureObject *turn = sc->findPictureObjectById(PIC_S18_2248, 0);

	turn->setPos(g_nTurnX, turn->pivotY());
	g_obstacles[0]._object = turn;
	g_obstacles[0]._isAni = 0;

	AniObject *buoy = sc->findAniObjectById(ANI_S18_2235, -1);

	buoy->setCurStatics(buoy->getStatic(ST_S18_2237));
	buoy->setCurMovement(nullptr);
	buoy->setPos(g_nBuoyX2, g_nBuoyY);
	buoy->_z = 305;
	buoy->setFlags(4);
	g_obstacles[1]._object = buoy;
	g_obstacles[1]._isAni = 1;

	AniObject *mine = sc->findAniObjectById(ANI_S18_2240, -1);

	mine->setCurStatics(mine->getStatic(ST_S18_2239));
	mine->setCurMovement(nullptr);
	mine->setPos(g_nMineX, g_nMineY);
	mine->_z = 1;
	mine->setFlags(4);
	g_obstacles[2]._object = mine;
	g_obstacles[2]._isAni = 1;

	PictureObject *submarine = sc->findPictureObjectById(PIC_S18_2247, 0);

	submarine->setPos(g_nSubmarineX, submarine->pivotY());
	g_obstacles[3]._object = submarine;
	g_obstacles[3]._isAni = 0;

	g_obstacles[4]._object = sc->findPictureObjectById(PIC_S18_2246, 0);
	g_obstacles[4]._isAni = 0;
}

// scene18_initScene (423AA0)
void scene18_initScene(Scene *sc, int entrance) {
	g_player = sc->findAniObjectById(ANI_S18_2145, -1);
	g_rival = sc->findAniObjectById(ANI_S18_2215, -1);
	g_strip1 = sc->findPictureObjectById(PIC_S18_2245, 0);
	g_strip2 = sc->findPictureObjectById(PIC_S18_2299, 0);
	g_wave = sc->findAniObjectById(ANI_S18_2228, -1);
	g_progressBar = sc->findPictureObjectById(PIC_S18_3691, 0);
	g_markerPlayer = sc->findPictureObjectById(PIC_S18_3692, 0);
	g_markerRival = sc->findPictureObjectById(PIC_S18_3693, 0);
	g_markerPlayerBack = sc->findPictureObjectById(PIC_S18_3694, 0);
	g_markerRivalBack = sc->findPictureObjectById(PIC_S18_3695, 0);

	g_progressBar->setFlags(0);
	g_markerPlayer->setFlags(0);
	g_markerRival->setFlags(0);
	g_markerPlayerBack->setFlags(0);
	g_markerRivalBack->setFlags(0);

	g_playerRacing = 0;
	g_rivalRacing = 0;
	g_playerReturn = 0;
	g_rivalReturn = 0;
	g_playerWave = 0;
	g_rivalWave = 0;
	g_speedLevel = 0;
	g_strokeCounter = 0;
	g_levelCounter = 0;
	g_speed = 0;
	g_targetSpeed = 0;
	g_rivalSpeed = 0;
	g_targetX = 0;
	g_screenSpeed = 0;
	g_scrollDelta = 0;
	g_finished = 0;
	g_finishCountdown = 0;
	g_strokeDelay = g_nBoatDelayNorm;
	g_waveCounter = 0;
	g_elapsed = 0;
	g_timerRunning = 0;
	g_rivalDone = 0;
	g_playerDone = 0;

	scene18_initObstacles(sc);
	scene18_loadMovementsA();

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);

	g_courseLength = g_obstacles[0]._object->pivotX() + g_nTurnXOfs - g_nFinishXOfs - g_obstacles[4]._object->pivotX();
}

int scene18_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
