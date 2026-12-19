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


#ifndef NGI_BARMALEI2000_SCENE0106_H
#define NGI_BARMALEI2000_SCENE0106_H

#include "common/array.h"

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 22 (scene 106, the savanna); they stay between runs */
struct SavannaState {
	/** dword_4E166C (the first one): the boy may jump */
	bool _jumpEnabled = true;
	/** s22_jumpOffset (4EAA5C): what the jump lifted the boy by and is still to give back */
	int _slideOffset = 0;
	/** s22_ticks (4EAA80): the ticks of the run */
	int _ticks = 0;
	/** s22_lastObstacle (4EAAFC): the obstacle that was put out last */
	AniObject *_lastObstacle = nullptr;
	/** s22_scrollStopped (4EAB0C): the view does not scroll any more */
	bool _stopped = false;
	/** s22_lose (4E1668): how far to the right of the view the boy stands when the robber has him */
	int _lose = 200;
	/** s22_state (4EAB2C): the scene that the next tick shows, 0 for none */
	int _state = 0;
	/** dword_4EAAB0, dword_4EAAB4: the speed of the view */
	int _scrollX = 0;
	int _scrollY = 0;
	/** dword_4E1660, dword_4E1664, dword_4EAAA8 (lion.000): the move of ground, boy and near row */
	int _groundMove = -8;
	int _boyMove = -3;
	int _nearMove = -10;
	/** dword_4EAAAC: lift of the near row; dword_4EAAE8, dword_4EAAEC: move and lift of the far row */
	int _nearLift = 0;
	int _farMove = -2;
	int _farLift = 0;
	/** dword_4EAB14: the robber has the boy, the view stands */
	bool _caught = false;
	/** dword_4EAB08: the last picture is on */
	bool _finale = false;
	/** dword_4EAB10: the parrot has flown ahead */
	bool _parrotAhead = false;
	/** dword_4EAB04: the end of the parrot has been sent */
	bool _parrotEnd = false;
	/** dword_4EAB18: the parrot is held in its flight */
	bool _parrotHeld = false;
	/** byte_4EAB1C: the run is over */
	bool _over = false;
	/** byte_4EAB20: the boy runs off to the right */
	bool _runOff = false;
	/** dword_4EAB30: the movie has been shown */
	bool _movieShown = false;
	/** unk_4EAA24 (hit), unk_4EAA64 (on the way), unk_4EAA8C (waiting): the obstacles */
	Common::Array<AniObject *> _hit;
	Common::Array<AniObject *> _active;
	Common::Array<AniObject *> _pool;
	/** unk_4EAA44 (far), unk_4EAACC (near): the rows of pictures */
	Common::Array<PictureObject *> _far;
	Common::Array<PictureObject *> _near;
};

SavannaState &savannaState();

/** Scene0106_init_stage22 (42B950) */
void savannaInit(Game &game);

/** The variables of the stage 24 (scene 106, the flight); they stay between runs */
struct FlightState {
	/** unk_4EA468 (the hit list), unk_4EA4B0 (on the way), unk_4EA4E0 (waiting): the obstacles */
	Common::Array<AniObject *> _hit;
	Common::Array<AniObject *> _active;
	Common::Array<AniObject *> _pool;
	/** unk_4EA5B0: the birds (the copies of the animation 2796) */
	Common::Array<AniObject *> _birds;
	/** dword_4EA630: the obstacle that was put out last */
	AniObject *_lastObstacle = nullptr;
	/** loopSound1107: the sound of the engine, g_flightPitchBase: its rate when it started */
	Sound *_loop = nullptr;
	int _pitchBase = 0;
	/** g_flightSpeedBase: the speed of the plane before the angle */
	int _speedBase = 8;
	/** dword_4E08D8 (first line of lion.000): the move of the ground */
	int _groundSpeed = 0;
	/** dword_4E08D4 (fourth line of lion.000): the step of the boy up and down */
	int _verticalStep = 0;
	/** g_flightLean: the speed of the view up and down, dword_4EA578: the speed to the right */
	int _lean = 0;
	int _scrollX = 20;
	/** dword_4EA510, dword_4EA514: the step of the plane */
	int _planeVx = 0;
	int _planeVy = 0;
	/** dword_4EA520, dword_4EA524: drift of birds and pickups; dword_4EA4D0, dword_4EA4D4: its goal */
	int _driftX = 0;
	int _driftY = 0;
	int _goalX = 0;
	int _goalY = 0;
	/** dword_4EA538: the push back after a hit, a pair for each of the eight steps */
	int _recoil[8][2] = {};
	/** dword_4EA518: the timer of the birds, dword_4EA50C: the timer of the crash */
	TimedCommand *_birdTimer = nullptr;
	TimedCommand *_crashTimer = nullptr;
	/** dword_4EA51C: the animation that flies in front of the plane */
	AniObject *_pursuer = nullptr;
	/** dword_4E08BC: the counter of the birds [0], the distances after which obstacles go [1..3] */
	int _distance[4] = { 90, 1600, 1000, 550 };
	/** dword_4E08B8: the plane obeys the player */
	bool _inputEnabled = true;
	/** dword_4E08CC: the plane meets the obstacles */
	bool _collisions = true;
	/** dword_4EA5CC: it lands; dword_4EA5E8: the flight is over; dword_4EA5E4: it is in the view */
	bool _crashing = false;
	bool _leaving = false;
	bool _entered = false;
	/** dword_4EA5D0: the flight runs */
	bool _running = false;
	/** dword_4EA614: the plane is pushed back, dword_4EA618: the animation in front is slowed */
	bool _recoilOn = false;
	bool _pursuerRecoil = false;
	/** dword_4EA61C, dword_4EA620: the step of each */
	int _recoilIndex = 0;
	int _pursuerRecoilTicks = 0;
	/** dword_4EA5D4, dword_4EA5D8: at the top; dword_4EA5E0: at the bottom; dword_4EA5DC: steering */
	bool _atTop = false;
	int _atTopWait = 0;
	bool _atBottom = false;
	int _steerBias = 0;
	/** dword_4EA580, dword_4EA584: the mouse, dword_4EA5A4: it moved up once */
	int _mouseX = 0;
	int _mouseY = 0;
	bool _mouseMoved = false;
	/** dword_4EA624: the key that steers, 1 up and -1 down */
	int _steerKey = 0;
	/** dword_4EA62C: the ticks of the flight */
	int _frame = 0;
	/** dword_4EA604, dword_4EA608: a bird carries a canister */
	bool _canisterBird = false;
	bool _canisterNext = false;
	/** dword_4EA5FC: the movement of the birds in word_4CD234 */
	int _birdPhase = 0;
	/** dword_4EA638: the birds fall with the crash */
	bool _birdsFall = false;
	/** dword_4EA484: the step of the plane flying in */
	int _entryStep = 0;
	/** dword_4EA508: the fall of the plane that crashes */
	int _fall = 0;
	/** dword_4EA4A8, dword_4EA4AC: the move of the plane that leaves, byte_4EA5F8: it left */
	int _leaveX = 0;
	int _leaveY = 0;
	bool _left = false;
	/** dword_4E08B0: how far from the top the plane is held */
	int _topMargin = 100;
};

FlightState &flightState();

/** Scene0009_steerPlane (414B40): the plane flies at the angle, in degrees */
void flightSteerPlane(Game &game, int angle);

/** Scene0106_flightVector (415CC0): the push back after a hit */
void flightVector(Game &game);

/** Scene0106_init_stage24 (415FF0) */
void flightInit(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
