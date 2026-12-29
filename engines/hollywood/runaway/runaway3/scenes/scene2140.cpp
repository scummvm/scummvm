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

const Room kScene2140 = {kGrille, 1280, 720, 7, "RESOURCE.B14", 0, 1, 3};

void RunawayEngine::enterGrille() {
	enter(kGrille, Common::Point(1111, 635), 5);
	animate(4, 0, 12);
	if (!_state.flags[kBentBars]) {
		_state.flags[kBentBars] = 1;
		walkTo(268, 500, 7);
		// Brian can see the grounds once the camera pulls back from the tower.
		playNarratedMovie("DATAVB14.000", 121, 0, 0);
	}
}

void RunawayEngine::drawGrille() {
	drawActor();
	drawAnimation(5, 0, true);
}

void RunawayEngine::lookAtCable() {
	byte *flags = _state.flags;
	if (!flags[kSeenCable])
		say(7, 0);
	walkTo(1007, 253, 7);
	animate(6);
	if (flags[kRiggedCable])
		say(7, _random.getRandomNumber(3) ? 4 : 3);
	// Brian starts on frame 20. Hold the billboard at frame 120 until he finishes.
	playMovie("DATAVB07.000", 1, lineId(7, 1), 119, 119, 19);
	if (!flags[kRiggedCable])
		say(7, flags[kSeenCable] ? 3 : 2);
	flags[kSeenCable] = 1;
}

void RunawayEngine::grilleAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (spot == 3 && item == kForceps) {
		if (flags[kRiggedCable])
			say(8, 3);
		else if (!flags[kSeenCable])
			lookAtCable();
		else
			say(9, 1);
		walkInView(_state.position, 4);
		playMovie("DATAVB26.000");
		if (flags[kRiggedCable])
			return;
		flags[kRiggedCable] = 1;
		checkKurgan();
		if (flags[kHospitalPhase] == kPlanningEscape)
			say(9, 2);
	} else if (spot == 3 && item == kMachete) {
		speak(1021000);
	} else if (item && spot <= 2 && item != kKey) {
		speak(_random.getRandomBit() ? 1017000 : 1011000 + 10 * _random.getRandomNumber(3));
	} else if (item) {
		refuse();
	} else if (spot == 1) {
		if (look)
			say(4, _random.getRandomBit());
		else if (_random.getRandomBit())
			say(5, 0);
		else
			speak(1012000 + 10 * _random.getRandomNumber(3));
	} else if (spot == 2) {
		if (look) {
			say(2, _random.getRandomBit());
		} else {
			walkTo(1111, 635, 1);
			animate(4, 14, 33);
			enterKurgan(true);
		}
	} else if (look) {
		lookAtCable();
	} else if (flags[kRiggedCable]) {
		say(8, 3);
		// The Spanish release lacks the follow-up requested by the game.
		if (_audio.findLine(lineId(8, 4)) >= 0)
			say(8, 4);
	} else {
		const bool first = !flags[kSeenCable];
		if (first) {
			lookAtCable();
			walkInView(_state.position, 4);
		}
		say(8, 0);
		say(8, first ? 1 : 2);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
