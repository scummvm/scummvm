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


#ifndef NGI_TESTMODE_H
#define NGI_TESTMODE_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

namespace NGI {

/**
 * Troubleshooting aids of the Android game, all switched on from the command line (docs/test-mode.md):
 *  --debugflags=imgui    the ImGui debugger (debugger/debugtools.cpp), with the Info window: the state of the game
 *  --debugflags=info     the state of Dude is logged as INFO lines (with -d1) whenever his movement or phase changes, no ImGui needed
 *  --debugflags=fast     the game runs six times faster (six updates of 42 ms per frame, no waiting), for test runs
 *  --boot-param=N        N = scene + 100 * spot: the scene N % 100, and Dude is moved to the spot (see testmode.cpp) as soon as he stands
 *                        after the entrance queue, with the camera on the spot: the walk to a place that is tested is skipped
 * In the test mode (the fast flag or a spot) the Info window of the ImGui debugger is open from the start.
 */
struct TestInfo {
	int frame = 0;
	uint32 step = 0;
	bool fast = false;
	Common::String pendingSpot;

	int sceneId = 0;
	Common::String sceneName;
	Common::Point camera;
	Common::Point mouse;
	Common::Point mouseInScene;

	bool hero = false;
	Common::Point heroPos;
	int heroZ = 0;
	uint heroFlags = 0;
	bool heroMirror = false;
	bool heroMoving = false; // a movement, else statics
	Common::String heroAction; // the name of the statics or the movement
	int phase = 0;
	int phases = 0;
	int loopDelay = 0;
	Common::Point size;
	Common::Point anchor;
	Common::Point movementPos;
	Common::Rect quad;

	Common::Array<Common::String> queues;
};

/** the fast flag or a spot: the Info window opens by itself */
bool testmode_active();
/** the number of updates that are simulated for one frame (1 when the fast mode is off) */
int testmode_updatesPerFrame();
/** the spot of the boot parameter, 0: none */
void testmode_setSpot(int spot);
/** every update of the scene logic */
void testmode_update(uint32 elapsed);
/** the state for the Info window */
void testmode_getInfo(TestInfo &info);

} // End of namespace NGI

#endif
