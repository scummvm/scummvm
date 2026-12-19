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
#include "common/array.h"
#include "common/debug.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0568.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;

// The table of the places of the village: the values for every x, for the model
void testPlaces() {
	uint hash = 0;

	for (int x = -20; x <= 1700; x += 3) {
		const int down = Scene568::placeNextTo(x, 0);
		const int up = Scene568::placeNextTo(x, 1);

		hash = hash * 31 + down * 7 + up;

		if (x % 99 == 0)
			debug("DT nb568 place %d %d %d", x, down, up);
	}

	debug("DT nb568 places hash %u", hash);
}

// The stage runs 1200 ticks; the mouse goes over the view and clicks in turn
void playStage(Game &game, int stage, int ticks) {
	const Common::Point places[6] = {
		Common::Point(700, 300), Common::Point(100, 300), Common::Point(400, 150), Common::Point(400, 430), Common::Point(550, 380), Common::Point(250, 380)
	};
	uint failed = 0;
	int minSlot = 0;
	int maxSlot = 0;
	int moved = 0;
	int lastHero = -1;

	game.changeStage(stage);

	// the unload at the end gives back what the stage took, by the step that runs the stage
	game._prevStep = game.stepOfStage(stage);

	for (int frame = 0; frame < ticks; frame++) {
		game._mouse = places[(frame / 60) % 6];

		if (frame % 60 == 30)
			game.sendWindowInput(1001, game._mouse.x, game._mouse.y);

		game.tick();

		if (!game._scene || !game._hero) {
			failed++;

			break;
		}

		if (game._stage != stage) {
			debug("DT nb568 play frame %d the stage ended: stage %d", frame + 1, game._stage);

			break;
		}

		if (lastHero != game._hero->pivotX())
			moved++;

		lastHero = game._hero->pivotX();

		const Scene568::Snapshot state = Scene568::snapshot();

		for (int i = 0; i < 12; i++) {
			minSlot = MIN(minSlot, state._slots[i]);
			maxSlot = MAX(maxSlot, state._slots[i]);
		}

		if (frame % 200 == 199) {
			debug("DT nb568 play stage %d frame %d hero %d,%d view %d,%d tush %d hero mode %d critter %d leave %d input %d robber %d", stage, frame + 1,
				game._hero->pivotX(), game._hero->pivotY(), g_ngi->_sceneRect.left, g_ngi->_sceneRect.top, state._tushMode, state._heroMode,
				state._critterState, state._leaveStep, state._inputEnabled, state._robberActive);
		}
	}

	debug("DT nb568 play stage %d ticks %d failed %u slots %d..%d hero moved %d times", stage, ticks, failed, minSlot, maxSlot, moved);
}

void selfTestNb568(int stage) {
	Game *game = activeGame();

	if (!game) {
		debug("DT nb568 FAILED: no game");

		return;
	}

	if (!stage)
		testPlaces();
	else
		playStage(*game, stage, 1200);

	debug("DT nb568 done");
}

} // End of anonymous namespace

bool selfTestNbScenes1(const Common::String &tool) {
	if (tool == "nb568")
		selfTestNb568(0);
	else if (tool == "nb568play11")
		selfTestNb568(11);
	else if (tool == "nb568play14")
		selfTestNb568(14);
	else if (tool == "nb568play20")
		selfTestNb568(20);
	else if (tool == "nb568play22")
		selfTestNb568(22);
	else if (tool == "nb568play23")
		selfTestNb568(23);
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
