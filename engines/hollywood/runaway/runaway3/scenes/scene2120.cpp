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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene2120 = {kDucts, 1280, 720, 11, "RESOURCE.B12", 0, 4, 0};

void RunawayEngine::enterDucts(byte entrance) {
	_state.flags[kDuctEntrance] = entrance;
	enter(kDucts, Common::Point(), 0);
	if (!_state.flags[kSeenDucts]) {
		say(0, 10);
		for (uint i = 0; i < 3; ++i) {
			_npcFrame = i + 1;
			animate(7 + i, 0, 5, -1, lineId(0, 11 + i));
		}
		say(0, 14);
		_state.flags[kSeenDucts] = 1;
		_npcFrame = 0;
	}
}

void RunawayEngine::drawDucts() {
	for (uint i = 1; i <= 4; ++i) {
		if (!_state.flags[kSeenDucts] && i > _npcFrame)
			break;
		if (i == 4 && !_state.flags[kFoundTreatment])
			break;
		const uint frame = _animation == (int)i + 6 ? _frame : (!_inventory && _spot == i ? 5 : 0);
		drawAnimation(6 + i, frame);
	}
}

void RunawayEngine::ductsAction(byte spot, Verb verb, byte item) {
	if (item) {
		refuse();
		return;
	}
	switch (spot) {
	case 1:
		enter(kCasino, Common::Point(363, 544), 4);
		animate(14);
		break;
	case 2:
		enter(kIncinerator, Common::Point(1260, 760), 7);
		animate(12);
		walkTo(918, 638, 7);
		break;
	case 3: {
		// The first shortcut to Bennett drops Brian into the morgue.
		byte &visits = _state.flags[kFoundTreatment];
		if (!visits) {
			say(3, 0);
			visits = 1;
			enterTreatment(true);
		} else {
			if (visits == 1) {
				say(3, 20);
				visits = 2;
			}
			enterOffice();
		}
		break;
	}
	case 4:
		enterTreatment(false);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
