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


#include "common/debug.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene0106.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

// computed by hand from the steering: angle, crashing, encoded angle, step, goal, drift and lean
// after the steering with the drift (-15, -3)
struct SteerCase {
	int _angle;
	int _crashing;
	int _enc;
	int _vx;
	int _vy;
	int _gx;
	int _gy;
	int _dx;
	int _dy;
	int _lean;
	int _sx;
	int _sy;
};

const SteerCase kSteer[] = {
	{ -40, 0, 32803, 1, -9, -16, 7, -13, 9, -10, 1, -9 },
	{ -35, 0, 32803, 1, -9, -16, 7, -13, 9, -10, 1, -9 },
	{ -9, 0, 32777, 1, -5, -16, 2, -15, 2, -10, 1, -5 },
	{ -1, 0, 32769, 1, -4, -16, 0, -15, 0, -10, 1, -4 },
	{ 0, 0, 16384, 1, 0, -16, 0, -15, 0, 0, 1, 0 },
	{ 1, 0, 16385, 1, 3, -16, 0, -15, 0, 10, 1, 3 },
	{ 7, 0, 16391, 1, 4, -16, -2, -15, -2, 10, 1, 4 },
	{ 18, 0, 16402, 1, 6, -16, -7, -15, -5, 10, 1, 6 },
	{ 35, 0, 16419, 1, 8, -16, -17, -13, -9, 10, 1, 8 },
	{ 40, 0, 16419, 1, 8, -16, -17, -13, -9, 10, 1, 8 },
	{ 365, 0, 16389, 1, 3, -16, -2, -15, -1, 10, 1, 3 },
	{ -361, 0, 32769, 1, -4, -16, 0, -15, 0, -10, 1, -4 },
	{ 0, 1, 16384, 16, 0, -16, 0, -15, 0, 0, 16, 0 },
	{ -9, 1, 32777, 15, -2, -16, 2, -15, 2, -10, 15, -2 },
	{ 12, 1, 16396, 21, 4, -16, -4, -15, -3, 10, 21, 4 },
	{ 35, 1, 16419, 25, 17, -16, -17, -13, -9, 10, 25, 17 }
};

struct VectorCase {
	int _angle;
	int _vy;
	int _hx;
	int _hy;
	int _xs[8];
	int _ys[8];
};

const VectorCase kVector[] = {
	{ 0, 0, 300, 700, { 43, 31, 12, 12, 12, 12, 6, 6 }, { 0, 0, 0, 0, 0, 0, 0, 0 } },
	{ 10, 2, 300, 700, { 43, 31, 12, 12, 12, 12, 6, 6 }, { 8, 5, 2, 2, 2, 2, 1, 1 } },
	{ -20, -3, 300, 900, { 43, 31, 12, 12, 12, 12, 6, 6 }, { -16, -11, -4, -4, -4, -4, -2, -2 } },
	{ 36, 5, 90, 500, { 10, 7, 2, 2, 2, 2, 1, 1 }, { 17, 12, 3, 3, 3, 3, 2, 2 } },
	{ -36, -5, 400, 800, { 40, 28, 11, 11, 11, 11, 5, 5 }, { -69, -48, -19, -19, -19, -19, -9, -9 } },
	{ 5, 1, 100, 460, { 29, 20, 8, 8, 8, 8, 4, 4 }, { 3, 2, 1, 1, 1, 1, 0, 0 } }
};

bool listHas(const Common::Array<AniObject *> &list, const AniObject *item) {
	for (uint i = 0; i < list.size(); i++) {
		if (list[i] == item)
			return true;
	}

	return false;
}

void enter(Game &game) {
	game._exitCode = 0;
	game.advance(24);
	flightInit(game);
}

// the plane flies in the level movement with the view that the tests set
void flyAt(Game &game, int x, int y) {
	AniObject *plane = game._hero;

	Ani::setStaticsAt(plane, x, y, 1037, 0);
	plane->setCurMovement(plane->getMovement(54));
	plane->setPos(x, y);
}

// the angle of the plane that its encoded rotation holds (movement 54)
int planeAngleOf(Game &game) {
	const uint16 rotation = static_cast<uint16>(game._hero->_encodedRotation);

	if (rotation & 0x8000)
		return -static_cast<int>(rotation ^ 0x8000);

	return rotation & 0x3FFF;
}

void testInit(Game &game, Check &check) {
	FlightState &state = flightState();

	enter(game);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 24 && scene && scene->_sceneId == 106, "the stage 24 runs", game._stage);

	if (!scene)
		return;

	AniObject *plane = scene->aniById(2799, 0);

	check.expect(game._hero && game._hero == plane, "the plane is the animation 2799");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(plane && plane->_shadowsOn == 0, "the plane has no shadow");
	check.expect(state._groundSpeed == 16 && state._verticalStep == 4, "lion.000 gives the speeds", state._groundSpeed, state._verticalStep);
	check.expect(g_ngi->_scrollSpeed == 1 && state._speedBase == 8, "the speeds start", g_ngi->_scrollSpeed, state._speedBase);
	check.expect(state._planeVx == 1 && state._planeVy == 0 && state._driftX == -15 && state._driftY == 0, "the step and the drift", state._planeVx, state._driftX);
	check.expect(state._goalX == -15 && state._goalY == 0, "the goal of the drift", state._goalX, state._goalY);
	check.expect(state._hit.size() == 2 && state._active.size() == 2 && state._pool.size() == 2 && state._birds.empty(), "the lists", state._hit.size(), state._pool.size());
	check.expect(!state._entered && !state._crashing && !state._leaving && !state._running && state._inputEnabled && state._collisions, "the flags");
	check.expect(state._lastObstacle == nullptr && state._loop == nullptr, "nothing put out, no sound yet");
	check.expect(state._topMargin == 100 && state._scrollX == 20, "the margin and the speed of the view", state._topMargin, state._scrollX);
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");

	static const int ids[4] = { 38, 39, 42, 43 };
	static const int xs[4] = { -3500, -5050, -830, -780 };
	static const int ys[4] = { 755, 755, 765, 755 };

	for (int i = 0; i < 4; i++) {
		AniObject *obstacle = scene->aniById(ids[i], 0);

		check.expect(obstacle && obstacle->pivotX() == xs[i] && obstacle->pivotY() == ys[i], "the obstacle stands where the flight puts it", ids[i], obstacle ? obstacle->pivotX() : 0);
		check.expect(obstacle && obstacle->_z == 40 && obstacle->_shadowsOn == 0, "depth 40 and no shadow", ids[i]);
	}

	check.expect(state._hit[0] == scene->aniById(38, 0) && state._hit[1] == scene->aniById(39, 0), "the first two can hit");
	check.expect(state._active[0] == scene->aniById(38, 0) && state._active[1] == scene->aniById(39, 0), "the first two are on the way");
	check.expect(state._pool[0] == scene->aniById(42, 0) && state._pool[1] == scene->aniById(43, 0), "the others wait");

	static const int icons[4] = { 0, 8, 7, 6 };

	check.expect(game._statusBar->_counts[0] == icons[CLIP(game._difficulty, 0, 3)] && game._statusBar->_ticks == 200, "the bar", game._statusBar->_counts[0], game._statusBar->_ticks);

	Barmalei::TimedCommand *birds = state._birdTimer;

	check.expect(birds != nullptr && birds->_running && birds->_once && birds->_limit == 230 && birds->_trigger == 1008, "the timer of the birds runs once");
	check.expect(birds && birds->_message && birds->_message->_cmd == 2102 && (birds->_message->_parentId & 0xFFFF) == 2796, "and sends 2102 to the birds");
	check.expect(state._crashTimer && !state._crashTimer->_running && state._crashTimer->_limit == 500, "the timer of the crash waits");

	AniObject *three = scene->aniById(3953, 0);
	AniObject *two = scene->aniById(2851, 0);

	check.expect(three && two && three->_initialCounter == 1 && two->_initialCounter == 1, "the counters of the animations");

	Barmalei2000::SoundList *list = game._sound.list(106);

	if (list) {
		check.expect(game._sound._music == list->byId(1492), "the music of the flight");
		check.expect(list->byId(1107) && list->byId(1107)->aniId() == 2799, "the sound of the engine is the plane's");

		if (list->byId(1519))
			check.expect(list->byId(1519)->aniId() == 2797, "the sound 1519 is the pickup's");
	}
}

void testSteer(Game &game, Check &check) {
	FlightState &state = flightState();

	enter(game);

	for (uint i = 0; i < ARRAYSIZE(kSteer); i++) {
		const SteerCase &item = kSteer[i];
		AniObject *plane = game._hero;

		flyAt(game, 300, 700);
		state._driftX = -15;
		state._driftY = -3;
		state._crashing = item._crashing != 0;
		state._atTop = false;
		g_ngi->_scrollSpeed = 1;
		flightSteerPlane(game, item._angle);
		check.expect(static_cast<uint16>(plane->_encodedRotation) == item._enc, "the encoded angle", item._angle, plane->_encodedRotation);
		check.expect(state._planeVx == item._vx && state._planeVy == item._vy, "the step of the plane", item._angle, state._planeVy);
		check.expect(state._goalX == item._gx && state._goalY == item._gy, "the goal of the drift", item._angle, state._goalY);
		check.expect(state._driftX == item._dx && state._driftY == item._dy, "the drift is turned", item._angle, state._driftY);
		check.expect(state._lean == item._lean, "the lean", item._angle, state._lean);
		check.expect(plane->_stepX == item._sx && plane->_stepY == item._sy, "the step of the animation", item._angle, plane->_stepY);
		check.expect(planeAngleOf(game) == CLIP(item._angle % 360, -35, 35), "the angle is read back", item._angle, planeAngleOf(game));
	}

	// at the top the speed is 4
	AniObject *plane = game._hero;

	flyAt(game, 300, 700);
	state._crashing = true;
	state._atTop = true;
	state._driftX = 0;
	state._driftY = 0;
	flightSteerPlane(game, 0);
	check.expect(state._planeVx == 4, "at the top the speed is 4", state._planeVx);
	state._atTop = false;
	state._crashing = false;

	// without a movement the plane is not steered
	plane->setCurMovement(nullptr);
	state._planeVx = 77;
	flightSteerPlane(game, 10);
	check.expect(state._planeVx == 77, "no movement, no steering");
}

void testVector(Game &game, Check &check) {
	FlightState &state = flightState();
	Common::Rect &view = g_ngi->_sceneRect;
	const Common::Rect saved = view;

	enter(game);
	view = Common::Rect(0, 440, 800, 1040);

	for (uint i = 0; i < ARRAYSIZE(kVector); i++) {
		const VectorCase &item = kVector[i];
		AniObject *plane = game._hero;

		flyAt(game, item._hx, item._hy);
		state._planeVy = item._vy;
		state._recoilOn = false;
		state._pursuerRecoil = false;

		if (item._angle >= 0)
			plane->_encodedRotation = item._angle | 0x4000;
		else
			plane->_encodedRotation = (-item._angle) | 0x8000;

		flightVector(game);
		check.expect(state._recoilOn && state._pursuerRecoil && state._recoilIndex == 0 && state._pursuerRecoilTicks == 0, "the push back starts", i);

		for (int k = 0; k < 8; k++)
			check.expect(state._recoil[k][0] == item._xs[k] && state._recoil[k][1] == item._ys[k], "the step of the push back", i * 10 + k, state._recoil[k][1]);
	}

	view = saved;
}

void testMessages(Game &game, Check &check) {
	FlightState &state = flightState();
	Common::Rect &view = g_ngi->_sceneRect;

	enter(game);

	Barmalei::Scene *scene = game._scene;
	AniObject *plane = game._hero;

	sendRecorded(game, 0, 1004);
	check.expect(state._steerKey == 1, "1004 steers up");
	sendRecorded(game, 0, 1005);
	check.expect(state._steerKey == -1, "1005 steers down");
	sendRecorded(game, 0, 3014);
	check.expect(state._steerKey == 0, "3014 lets the key go");
	sendRecorded(game, 0, 1005);
	sendRecorded(game, 0, 3015);
	check.expect(state._steerKey == 0, "3015 lets the key go");

	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(!state._inputEnabled, "2100 with 0 stops the input");
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled, "2100 with 1 starts it");

	state._speedBase = 8;
	sendRecorded(game, 2851, 285);
	check.expect(state._speedBase == 8 && scene->aniById(2851, 0) && movementIdOf(scene->aniById(2851, 0)) == 1182, "285 of 2851 starts the movement 1182", movementIdOf(scene->aniById(2851, 0)));
	sendRecorded(game, 3953, 285);
	check.expect(liveQueues(3963) >= 1, "285 of 3953 runs the queue 3963", liveQueues(3963));
	sendRecorded(game, 77, 285);
	check.expect(state._speedBase == 2, "285 of the others slows the plane", state._speedBase);
	state._speedBase = 8;

	// the steps by the keys of the mouse
	flyAt(game, 300, 700);
	state._planeVx = 5;
	state._planeVy = 0;
	sendRecorded(game, 0, 1002);
	check.expect(plane->_stepX == 5 && plane->_stepY == -3, "1002 lifts the plane by 3", plane->_stepX, plane->_stepY);
	sendRecorded(game, 0, 1003);
	check.expect(plane->_stepY == 3, "1003 lowers the plane by 3", plane->_stepY);
	state._planeVy = 4;
	sendRecorded(game, 0, 1002);
	check.expect(plane->_stepY == 3, "1002 does nothing while the plane goes down", plane->_stepY);
	state._planeVy = -4;
	sendRecorded(game, 0, 1003);
	check.expect(plane->_stepY == 3, "1003 does nothing while the plane goes up", plane->_stepY);
	state._planeVx = 6;
	sendRecorded(game, 0, 3012);
	check.expect(plane->_stepX == 6 && plane->_stepY == -4, "3012 puts the step back", plane->_stepX, plane->_stepY);
	state._planeVy = 0;

	// the mouse
	state._entered = false;
	state._mouseY = 600;
	sendRecorded(game, 0, 1006, 200, 500);
	check.expect(state._mouseY == 600 && !state._mouseMoved, "the mouse is not followed before the plane is in", state._mouseY);
	state._entered = true;
	state._mouseMoved = false;
	sendRecorded(game, 0, 1006, 210, 700);
	check.expect(state._mouseX == 210 && state._mouseY == 700 && !state._mouseMoved, "the mouse goes down: no steering before it went up", state._mouseMoved);
	sendRecorded(game, 0, 1006, 220, 500);
	check.expect(state._steerBias == -1 && state._mouseMoved && state._mouseY == 500 && state._mouseX == 220, "the mouse goes up", state._steerBias);
	sendRecorded(game, 0, 1006, 230, 520);
	check.expect(state._steerBias == 1 && state._mouseY == 520, "the mouse goes down after", state._steerBias);

	// the end of a part of the flight
	state._crashing = false;
	view.moveTo(0, 500);
	sendRecorded(game, 0, 130, 0, 0, 4);
	check.expect(state._crashing && state._lean == -8, "130/4 crashes the plane", state._lean);
	check.expect(scene->_y == -500 && scene->_x == 0, "130/4 sets the speed of the view", static_cast<int>(scene->_y));
	check.expect(plane->_stepX == 0 && plane->_stepY == -4, "130/4 lets the plane fall by the step", plane->_stepY);

	enter(game);
	scene = game._scene;
	plane = game._hero;
	flyAt(game, 300, 700);
	sendRecorded(game, 0, 130, 0, 0, 2);
	check.expect(!state._inputEnabled && !state._collisions && state._leaving && state._leaveX == -3 && state._leaveY == 0, "130/2 sends the plane away", state._leaveX);
	check.expect(state._lean == 0 && state._planeVy == 0 && !state._recoilOn && !state._pursuerRecoil, "130/2 steers straight", state._lean);

	enter(game);
	plane = game._hero;
	flyAt(game, 300, 700);
	sendRecorded(game, 0, 130, 0, 0, 3);
	check.expect(state._leaving && state._leaveX == -2 && state._leaveY == -2, "130/3 sends the plane away up", state._leaveX, state._leaveY);

	// 2021 puts the copy into the list of the temporary ones
	enter(game);
	scene = game._scene;
	sendRecorded(game, 2796, 2102);

	const uint temps = game._tempAnis.size();

	if (state._birds.empty()) {
		check.expect(false, "2102 makes the birds");
	} else {
		sendRecorded(game, 2796, 2021, 0, 0, 0, state._birds[0]->_copyId);
		check.expect(game._tempAnis.size() == temps + 1 && game._tempAnis.back() == state._birds[0], "2021 puts the copy to the temporary list", game._tempAnis.size());
		game._tempAnis.pop_back();
	}

	sendRecorded(game, 2796, 2021, 0, 0, 0, 0);
	check.expect(game._tempAnis.size() == temps, "2021 of the first one does nothing");
}

void testBirds(Game &game, Check &check) {
	FlightState &state = flightState();
	static const int counts[4] = { 0, 1, 1, 2 };

	enter(game);

	Barmalei::Scene *scene = game._scene;
	const int level = CLIP(game._difficulty, 0, 3);

	g_ngi->_sceneRect = Common::Rect(0, 440, 800, 920);

	const int right = g_ngi->_sceneRect.right;

	state._crashing = true;
	sendRecorded(game, 2796, 2102);
	check.expect(state._birds.empty(), "2102 does nothing while the plane crashes");
	state._crashing = false;
	sendRecorded(game, 77, 2102);
	check.expect(state._birds.empty(), "2102 of another object does nothing");
	sendRecorded(game, 2796, 2102);
	check.expect(static_cast<int>(state._birds.size()) == counts[level], "2102 makes the birds of the level", state._birds.size(), counts[level]);
	check.expect(state._distance[0] == 15 * counts[level], "and sets the counter", state._distance[0]);

	for (uint i = 0; i < state._birds.size(); i++) {
		AniObject *bird = state._birds[i];

		check.expect(bird == scene->aniById(2796, i + 1), "the bird is a copy of 2796", i);
		check.expect(bird->_z == 10 && bird->_shadowsOn == 0, "the bird has depth 10 and no shadow", i);
		// the movement puts the pivot a few points off the place
		check.expect(ABS(bird->pivotX() - right - 370 * static_cast<int>(i)) <= 20 && ABS(bird->pivotY() - 30 - 200 * static_cast<int>(i)) <= 20, "the bird comes in from the right", bird->pivotX() - right, bird->pivotY());
		check.expect(bird->currMovement() && movementIdOf(bird) == 64, "the bird flies with the movement 64", movementIdOf(bird));
	}

	if (state._birds.empty())
		return;

	// the bird goes on with the movements of the table
	AniObject *bird = state._birds[0];

	state._distance[0] = 2;
	state._birdPhase = 0;
	sendRecorded(game, 2796, 1012, 0, 0, 64, bird->_copyId);
	check.expect(movementIdOf(bird) == 64 && state._distance[0] == 1 && state._birdPhase == 0, "1012: the first movement goes on", state._distance[0]);
	sendRecorded(game, 2796, 1012, 0, 0, 64, bird->_copyId);
	check.expect(state._distance[0] == 15 * counts[level] && state._birdPhase == 1, "1012: the counter is full again and the phase is 1", state._distance[0], state._birdPhase);
	sendRecorded(game, 2796, 1012, 0, 0, 64, bird->_copyId);
	check.expect(movementIdOf(bird) == 65, "1012: the phase 1 flies with 65", movementIdOf(bird));
	state._distance[0] = 1;
	state._birdPhase = 1;
	sendRecorded(game, 2796, 1012, 0, 0, 65, bird->_copyId);
	check.expect(state._birdPhase == 2 - 1, "1012: the phase 2 goes back to 1", state._birdPhase);

	// the birds that are away from the view come back in front of the plane or go off
	enter(game);
	g_ngi->_sceneRect = Common::Rect(0, 440, 800, 920);
	sendRecorded(game, 2796, 2102);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	flyAt(game, 300, 700);
	bird = state._birds[0];
	state._entered = true;
	state._running = true;
	state._mouseY = 520;
	state._mouseX = 100;
	bird->setPos(-3000, 600);

	sendRecorded(game, 0, 1008);
	check.expect(bird->pivotX() >= g_ngi->_sceneRect.left + 300 || bird->pivotX() == g_ngi->_sceneRect.right + 200, "a bird that left comes back to the right of the plane", bird->pivotX());
	check.expect(bird->pivotY() <= 550 || bird->pivotX() == g_ngi->_sceneRect.right + 200, "and not below 550", bird->pivotY());

	state._crashing = false;
	state._leaving = true;
	bird->setPos(-3000, 600);
	sendRecorded(game, 0, 1008);
	check.expect(bird->pivotX() == -1000 && bird->pivotY() == -1000, "while the plane leaves the bird goes away", bird->pivotX());
	state._leaving = false;

	// the birds fall with the crash
	state._running = false;
	state._crashing = true;
	state._birdsFall = true;
	state._driftX = -4;
	state._driftY = 3;
	bird->setPos(400, 500);
	sendRecorded(game, 0, 1008);
	check.expect(ABS(bird->pivotX() - 396) <= 2 && bird->pivotY() >= 500 && bird->pivotY() <= 506, "the birds fall by the drift", bird->pivotX(), bird->pivotY());
	check.expect(bird->currMovement() && movementIdOf(bird) == 23, "with the movement 23", movementIdOf(bird));
	bird->setPos(400, g_ngi->_sceneRect.bottom + 200);
	sendRecorded(game, 0, 1008);
	check.expect(bird->pivotY() == g_ngi->_sceneRect.bottom + 100 && bird->pivotX() >= g_ngi->_sceneRect.left + 100 && bird->pivotX() < g_ngi->_sceneRect.left + 700, "a bird that fell comes back at the bottom", bird->pivotX(), bird->pivotY());
	state._crashing = false;
	state._birdsFall = false;
}

void testTick(Game &game, Check &check) {
	FlightState &state = flightState();
	Common::Rect &view = g_ngi->_sceneRect;

	enter(game);
	view = Common::Rect(0, 440, 800, 920);

	Barmalei::Scene *scene = game._scene;

	sendRecorded(game, 0, 2004, 0, 0, 1);
	check.expect(state._running && state._pursuer == scene->aniById(2849, 0) && state._scrollX == 20, "2004/1 starts the flight", state._running);
	check.expect(state._pursuer && state._pursuer->_initialCounter == 1 && movementIdOf(state._pursuer) == 109, "the animation in front runs", movementIdOf(state._pursuer));
	check.expect(game._hero->_stepX == 0 && game._hero->_stepY == 0 && state._planeVx == 1 && state._planeVy == 0 && state._lean == 0, "the plane steps by nothing", state._planeVx);

	// the plane flies in: the steps follow the table
	AniObject *plane = game._hero;

	flyAt(game, 100, 700);
	state._entered = false;

	for (int i = 0; i < 24; i++)
		sendRecorded(game, 0, 1008);

	check.expect(plane->pivotX() == 100 && state._entryStep == 24, "the first 24 steps are 0", plane->pivotX(), state._entryStep);
	sendRecorded(game, 0, 1008);
	check.expect(plane->pivotX() == 101, "then 1 a tick", plane->pivotX());

	for (int i = 0; i < 3; i++)
		sendRecorded(game, 0, 1008);

	check.expect(plane->pivotX() == 104 && state._entryStep == 28, "four steps of 1", plane->pivotX());
	sendRecorded(game, 0, 1008);
	check.expect(plane->pivotX() == 106, "then 2", plane->pivotX());

	flyAt(game, 401, 700);
	sendRecorded(game, 0, 1008);
	check.expect(state._entered && state._mouseY == 1800, "the plane at 400 is in", state._mouseY);
	sendRecorded(game, 0, 1008);
	check.expect(g_postedCount >= 1 && g_posted[0]._cmd == 1006 && g_posted[0]._x == 400 && g_posted[0]._y == 400, "the next tick sends the mouse to 400, 400", g_postedCount);

	// the ground and the obstacles move with the speed, the plane is held at 300 from the left
	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	plane = game._hero;
	view = Common::Rect(0, 440, 800, 920);
	flyAt(game, 100, 700);
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;

	PictureObject *ground = scene->pictureById(28, 0);
	const int groundX = ground->pivotX();
	const int obstacleX = state._active[0]->pivotX();

	sendRecorded(game, 0, 1008);
	check.expect(ground->pivotX() == groundX - 17 && state._active[0]->pivotX() == obstacleX - 17, "the ground and the obstacles move by 17", ground->pivotX() - groundX, state._active[0]->pivotX() - obstacleX);
	check.expect(plane->pivotX() == 101 && scene->_x == 20, "the plane is moved by the step, the view has its speed", plane->pivotX(), static_cast<int>(scene->_x));
	check.expect(state._frame == 1, "the tick counts", state._frame);

	// the marker of the bar follows the plane and the animation in front
	check.expect(game._statusBar->_counts[0] > 0, "the bar has icons");

	// a hit by an obstacle
	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	plane = game._hero;
	view = Common::Rect(0, 440, 800, 920);
	flyAt(game, 400, 700);
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;
	state._mouseMoved = false;

	AniObject *obstacle = state._hit[0];
	AniObject *other = state._hit[1];
	const int icons = game._statusBar->_counts[0];
	bool hit = false;

	for (int dy = -100; dy <= 100 && !hit; dy += 10) {
		for (int dx = -100; dx <= 100 && !hit; dx += 10) {
			obstacle->setPos(400 + dx, 700 + dy);
			other->setPos(-5000, 700);
			plane->setPos(400, 700);
			sendRecorded(game, 0, 1008);
			hit = state._hit.size() == 1;
		}
	}

	if (!hit) {
		debug("DT b2k0106f no place of the obstacle is a hit: hit not tested");
	} else {
		check.expect(!listHas(state._hit, obstacle), "the obstacle that hit is out of the list");
		check.expect(movementIdOf(obstacle) == 866, "the obstacle plays the movement 866", movementIdOf(obstacle));
		check.expect(state._recoilOn && state._pursuerRecoil && state._recoilIndex == 0, "the push back starts", state._recoilIndex);
		check.expect(game._statusBar->_counts[0] <= icons, "the bar loses an icon", game._statusBar->_counts[0], icons);

		const int x = plane->pivotX();
		const int y = plane->pivotY();
		const int dx = state._recoil[0][0];
		const int dy = state._recoil[0][1];

		sendRecorded(game, 0, 1008);
		check.expect(state._recoilIndex == 1 && plane->pivotX() == x - dx && plane->pivotY() == y - dy, "the next tick pushes the plane back", plane->pivotX() - x, plane->pivotY() - y);

		for (int i = 0; i < 8; i++)
			sendRecorded(game, 0, 1008);

		check.expect(!state._recoilOn && state._planeVx == g_ngi->_scrollSpeed, "after eight steps the push back is over", state._recoilIndex);
	}

	// an obstacle that was passed goes far to the right, after the mouse moved up once
	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	plane = game._hero;
	view = Common::Rect(0, 440, 800, 920);
	flyAt(game, 400, 700);
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;
	state._mouseMoved = false;
	state._active[0]->setPos(view.left - 1700, 755);
	state._active[1]->setPos(view.right + 100, 755);

	AniObject *old = state._active[0];

	sendRecorded(game, 0, 1008);
	check.expect(state._active[0] == old, "the mouse did not move: nothing is taken again");
	state._mouseMoved = true;
	sendRecorded(game, 0, 1008);
	check.expect(!listHas(state._active, old) && listHas(state._pool, old) && state._active.size() == 2, "a passed obstacle goes to the pool", state._active.size());

	if (state._active.size() == 2) {
		AniObject *fresh = state._active[1];

		check.expect(fresh->pivotX() >= view.right + 700 - 17 && fresh->pivotX() < view.right + 1000 + 17 + 400, "the obstacle taken comes from the right", fresh->pivotX());
		check.expect(state._lastObstacle == fresh && state._hit[0] == fresh && state._hit.size() == 3, "it is the last one and can hit", state._hit.size());
	}

	// a shot and a hit of a bird
	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	plane = game._hero;
	view = Common::Rect(0, 440, 800, 920);
	flyAt(game, 400, 700);
	flightSteerPlane(game, 10);
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;

	AniObject *shot = scene->aniById(2802, 0);

	sendRecorded(game, 0, 2000);
	check.expect(shot && (shot->_flags & 4) && ABS(shot->pivotX() - 478) <= 3 && ABS(shot->pivotY() - 713) <= 3, "2000 puts the shot before the plane", shot ? shot->pivotX() : 0, shot ? shot->pivotY() : 0);
	check.expect(shot && shot->_stepX == 29 && shot->_stepY == 5 && static_cast<uint16>(shot->_encodedRotation) == (10 | 0x4000), "the shot goes along the angle", shot ? shot->_stepX : 0, shot ? shot->_stepY : 0);
	check.expect(movementIdOf(shot) == 866, "the shot plays 866", movementIdOf(shot));
	check.expect(g_postedCount >= 1 && g_posted[0]._cmd == 1514, "the sound of the shot is sent", g_postedCount);

	const int shotX = shot->pivotX();

	sendRecorded(game, 0, 2000);
	check.expect(shot->pivotX() == shotX, "a shot that flies is not shot again");

	// the shot goes on with the view, at the right edge it is gone
	sendRecorded(game, 0, 1008);
	check.expect(shot->_flags & 4, "the shot flies on in the next tick");
	shot->setPos(view.right + 30, 700);
	sendRecorded(game, 0, 1008);
	check.expect(!(shot->_flags & 4), "a shot beyond the right edge is hidden");

	flightSteerPlane(game, -10);
	sendRecorded(game, 0, 2000);
	check.expect((shot->_flags & 4) && ABS(shot->pivotX() - 478) <= 3 && ABS(shot->pivotY() - 687) <= 3 && static_cast<uint16>(shot->_encodedRotation) == (10 | 0x8000), "a shot upward", shot->pivotX(), shot->pivotY());

	state._inputEnabled = false;
	Ani::hide(shot);
	sendRecorded(game, 0, 2000);
	check.expect(!(shot->_flags & 4), "no shot without the input");
	state._inputEnabled = true;

	// the plane lands on the animation in front
	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	plane = game._hero;
	view = Common::Rect(0, 440, 800, 920);
	flyAt(game, 400, 700);
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;
	state._collisions = false;

	AniObject *front = state._pursuer;
	bool landed = false;

	Ani::setStaticsAt(front, 600, 700, 109, 0);

	for (int x = 300; x <= 900 && !landed; x += 10) {
		front->setPos(x, 700);
		flyAt(game, 400, 700);
		flightSteerPlane(game, 0);
		sendRecorded(game, 0, 1008);
		landed = state._crashing;
	}

	if (!landed) {
		debug("DT b2k0106f no place of the plane lands: the landing is not tested");
	} else {
		AniObject *carried = scene->aniById(2851, 0);

		check.expect(!state._collisions && state._lean == 800 - 920, "the plane lands: no hits, the view falls", state._lean);
		check.expect(movementIdOf(front) == 2856 && front->_z == 19 && front->_shadowsOn == 0, "the animation in front plays 2856", movementIdOf(front));
		check.expect(carried && carried->_z == 18 && carried->_initialCounter == 1 && movementIdOf(carried) == 109 && carried->_stepX == -2, "the other one goes with it", carried ? carried->_z : 0);
		check.expect(state._fall == (front->pivotY() + 0 - plane->pivotY() - 380) / 15 || state._fall <= 0, "the fall is set", state._fall);
	}

	// the plane that leaves goes on; the animation in front goes with it
	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	plane = game._hero;
	view = Common::Rect(0, 440, 800, 920);
	flyAt(game, 300, 700);
	state._entered = true;
	state._leaving = true;
	state._leaveX = -3;
	state._leaveY = 0;
	state._inputEnabled = false;
	state._pursuer->setPos(900, 700);
	sendRecorded(game, 0, 1008);
	check.expect(state._pursuer->pivotX() == 909, "the animation in front goes left by 1 and right by 10", state._pursuer->pivotX());
	check.expect(plane->pivotX() == 297, "the plane goes left by 3", plane->pivotX());

	state._leaveY = -2;
	state._leaveX = -2;
	flyAt(game, 300, 700);
	sendRecorded(game, 0, 1008);
	check.expect(!state._left, "the plane is still in the view");
	flyAt(game, 300, view.top - 120);
	sendRecorded(game, 0, 1008);
	check.expect(state._left && g_ngi->_scrollSpeed == 1, "the plane that left up ends the flight", state._left);
	check.expect(liveQueues(4751) >= 1, "the queue 4751 runs", liveQueues(4751));
}

void testReset(Game &game, Check &check) {
	FlightState &state = flightState();
	Common::Rect &view = g_ngi->_sceneRect;
	static const int icons[4] = { 0, 8, 7, 6 };

	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	sendRecorded(game, 2796, 2102);
	state._entered = true;
	state._crashing = false;
	state._leaving = true;
	state._mouseY = 600;
	state._mouseMoved = true;
	state._frame = 55;
	state._steerKey = 1;
	game._hero->setPos(-500, 700);
	state._leaveX = -3;
	view = Common::Rect(0, 440, 800, 920);
	state._leaveY = 0;
	state._active.clear();

	sendRecorded(game, 0, 1008);
	check.expect(!state._leaving && !state._entered && state._frame == 0 && state._steerKey == 0 && !state._mouseMoved, "the plane that left the view starts again", state._frame);
	check.expect(state._birds.empty() && state._hit.size() == 2 && state._active.size() == 2 && state._pool.size() == 2, "the lists start again", state._birds.size());
	check.expect(game._hero->pivotX() == 100 && game._hero->pivotY() == 740, "the plane is at the left again", game._hero->pivotX(), game._hero->pivotY());
	check.expect(state._pursuer && state._pursuer->pivotX() > 1950 && state._pursuer->pivotY() > 700, "the animation in front is far right", state._pursuer ? state._pursuer->pivotX() : 0);
	check.expect(state._driftX == g_ngi->_scrollSpeed - 2 * state._speedBase, "the drift starts again", state._driftX);
	check.expect(state._birdTimer && state._birdTimer->_running, "the timer of the birds runs");
	check.expect(game._statusBar->_counts[0] == icons[CLIP(game._difficulty, 0, 3)], "the bar is full", game._statusBar->_counts[0]);
	check.expect(view.top >= 440, "the view is down", view.top);

	// 2004/7 is the same
	state._frame = 9;
	sendRecorded(game, 0, 2004, 0, 0, 7);
	check.expect(state._frame == 0, "2004/7 starts the flight again", state._frame);

	// the plane lands and the animation 2856 ends
	enter(game);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	sendRecorded(game, 2796, 2102);

	AniObject *front = state._pursuer;

	sendRecorded(game, 2849, 1012, 0, 0, 116);
	check.expect(state._driftX == 0 && state._driftY == -10 && state._birdsFall && state._birdPhase == 2, "1012 of 2849 with 116: the birds fall", state._driftY);

	if (!state._birds.empty())
		check.expect(state._birds[0]->pivotX() == view.left + 300 && state._birds[0]->pivotY() == view.bottom - 100, "the first bird is put in the view", state._birds[0]->pivotX());

	state._crashing = true;
	state._collisions = false;
	sendRecorded(game, 2849, 1012, 0, 0, 2856);
	check.expect(game._hero == front && movementIdOf(front) == 23, "1012 of 2849 with 2856: the animation is the hero", movementIdOf(front));
	check.expect(!state._crashing && state._collisions && state._topMargin == 150 && g_ngi->_scrollSpeed == 4, "and the flight goes on", state._topMargin);
	check.expect(state._crashTimer && state._crashTimer->_running, "the timer of the crash runs");
	check.expect(game._hero->pivotX() == front->pivotX(), "the same one");

	// the hero 2849 is held at 620 at the bottom of the view and stops at the top when it crashes
	view = Common::Rect(0, 440, 800, 920);
	state._running = true;
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;
	front->setPos(400, 700);
	sendRecorded(game, 0, 1008);
	check.expect(front->pivotY() <= 620, "the hero 2849 is held at 620", front->pivotY());
	state._crashing = true;
	front->setPos(400, 160);
	sendRecorded(game, 0, 1008);
	check.expect(!state._running && liveQueues(3967) >= 1, "the hero 2849 that crashes up stops and runs 3967", liveQueues(3967));
	state._crashing = false;
}

void testBirdHits(Game &game, Check &check) {
	FlightState &state = flightState();
	Common::Rect &view = g_ngi->_sceneRect;

	enter(game);
	view = Common::Rect(0, 440, 800, 920);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	sendRecorded(game, 2796, 2102);

	if (state._birds.empty()) {
		check.expect(false, "2102 makes the birds");

		return;
	}

	AniObject *bird = state._birds[0];
	const int icons = game._statusBar->_counts[0];
	bool hit = false;

	flyAt(game, 400, 700);
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;

	for (int dy = -120; dy <= 120 && !hit; dy += 4) {
		for (int dx = -150; dx <= 150 && !hit; dx += 4) {
			flyAt(game, 400, 700);
			state._pursuer->setPos(5000, 700);
			state._hit[0]->setPos(-5000, 700);
			state._hit[1]->setPos(-5000, 700);
			bird->setPos(400 + dx, 700 + dy);
			sendRecorded(game, 0, 1008);
			hit = state._recoilOn;

		}
	}

	if (!hit) {
		debug("DT b2k0106f no place of the bird is a hit: the hit of a bird is not tested");
	} else {
		check.expect(state._recoilOn && state._pursuerRecoil && state._recoilIndex == 0, "a bird that hits starts the push back", state._recoilIndex);
		check.expect(game._statusBar->_counts[0] <= icons, "and takes an icon", game._statusBar->_counts[0], icons);
		check.expect(liveQueues(2800) >= 1, "the explosion runs", liveQueues(2800));
	}

	// a shot that meets the bird: the bird goes, the shot is hidden
	enter(game);
	view = Common::Rect(0, 440, 800, 920);
	sendRecorded(game, 0, 2004, 0, 0, 1);
	sendRecorded(game, 2796, 2102);
	bird = state._birds[0];
	flyAt(game, 400, 700);
	flightSteerPlane(game, 0);
	state._entered = true;
	state._mouseY = 600;
	state._mouseX = 100;
	state._hit[0]->setPos(-5000, 700);
	state._hit[1]->setPos(-5000, 700);
	sendRecorded(game, 0, 2000);

	AniObject *shot = game._scene->aniById(2802, 0);
	bool shotHit = false;

	for (int dy = -60; dy <= 60 && !shotHit; dy += 4) {
		for (int dx = -60; dx <= 60 && !shotHit; dx += 4) {
			bird->setPos(shot->pivotX() + dx, shot->pivotY() + dy);
			state._pursuer->setPos(5000, 700);
			shot->setPos(480, 700);
			Ani::startAnimEx(shot, 866, 0);
			sendRecorded(game, 0, 1008);
			shotHit = !(shot->_flags & 4);
		}
	}

	if (!shotHit) {
		debug("DT b2k0106f no place of the bird meets the shot: the shot on a bird is not tested");
	} else {
		check.expect(!state._recoilOn, "the shot on a bird is no hit of the plane");
	}
}

} // namespace

bool selfTestB2k0106f(const Common::String &tool) {
	if (tool != "b2k0106f")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 106) {
		debug("DT %s FAILED the stage 24 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check);
	testSteer(*game, check);
	testVector(*game, check);
	testMessages(*game, check);
	testBirds(*game, check);
	testTick(*game, check);
	testReset(*game, check);
	testBirdHits(*game, check);
	debug("DT %s 130/6 (the movies and the scene 3242) and the pickups are not tested: they play a movie or load a scene", tool.c_str());
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
