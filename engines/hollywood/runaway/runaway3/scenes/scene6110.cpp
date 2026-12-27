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

const Room kScene6110 = {kRooftop, 1380, 1200, 11, "RESOURCE.D11", 0, 1, 3};

void RunawayEngine::enterRooftop() {
	byte *flags = _state.flags;
	enter(kRooftop, Common::Point(0, 923), 2);
	setCameraX(100);
	animate(5, 0, 18);
	if (flags[kBullRoof] == 1) {
		flags[kBullRoof] = 2;
		walkTo(490, 885, 3);
		say(0, 10);
		_state.facing = 4;
		say(0, 11);
	} else {
		walkTo(203, 903, 3);
		if (!flags[kVisitedRoof])
			say(0, 0);
	}
	flags[kVisitedRoof] = 1;
}

void RunawayEngine::drawRooftop() {
	if (!_camera.y) {
		drawAnimation(7, _state.flags[kChapter6Phase] >= 2 ? 1 : 0);
		return;
	}
	drawAnimation(5, _animation == 5 ? _frame : _animation == 10 ? 0 : 18);
	if (_animation != 5)
		drawActor();
	drawAnimation(4, (_time / kFrameTime) % 24);
	drawAnimation(6, 0, true);
}

void RunawayEngine::rooftopAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const bool damaged = flags[kChapter6Phase] >= 2;
	if (item) {
		if (spot == 2 && item == kBlowtorch && flags[kStruckSign]) {
			removeItem(kAlleyFunnel);
			say(6, 0);
			walkTo(846, 851, 3);
			say(6, 1);
			animate(9, 0, 19);
			playMovie("DATAVD07.000");
			if (!running())
				return;
			flags[kChapter6Phase] = 2;
			if (!loadBackground(kScene6110, 8)) {
				fail("Cannot load the damaged Golden Chicken sign");
				return;
			}
			_state.position = Common::Point(815, 810);
			_state.facing = 0;
			_walk.reset(_state.position);
			say(6, 10);
			walkTo(0, 923);
			animate(5, 18, 0);
			_animation = 5;
			_frame = 0;
			say(6, 13);
			say(6, 11);
			animate(10, 0, 11);
			playMovie("DATAVD18.000");
			if (running())
				returnToIroningRoom();
		} else if (item == kAlleyFunnel) {
			inventoryLine(51, _random.getRandomBit());
		} else if (item == kPlan) {
			inventoryLine(57, _random.getRandomBit());
		} else if (item == kTray) {
			inventoryLine(64, _random.getRandomNumber(2));
		} else if (spot == 1) {
			inventoryLine(61, 1);
		} else if (spot == 3 && item == kBlowtorch) {
			say(13, 0);
		} else if (spot == 3 && item == kBriefcase) {
			say(15, 0);
		} else if ((spot == 2 || spot == 3) && item == kTrophy) {
			say(16, 0);
		} else if ((spot == 2 || spot == 3) && (item == kGasMask || item == kSuit)) {
			say(10, 0);
		} else if (spot == 4 && item == kBlowtorch) {
			speak(1013020);
		} else if (spot == 5) {
			if (item == kIronHook)
				say(23, 2);
			else
				inventoryLine(60, _random.getRandomNumber(2));
		} else if (spot >= 6) {
			if (item == kIronHook)
				say(32, 0);
			else
				inventoryLine(61, 1);
		} else if (item == kSpray) {
			inventoryLine(55, _random.getRandomBit());
		} else if (item == kRubble) {
			inventoryLine(56, _random.getRandomNumber(2));
		} else if (item == kBills || item == kTenMillion) {
			inventoryLine(58, _random.getRandomBit());
		} else if (item == kHammer) {
			inventoryLine(59, _random.getRandomBit());
		} else if (spot == 4) {
			inventoryLine(60, 3);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			if (_random.getRandomBit())
				say(2, 0);
			else
				inventoryLine(40, 0);
		} else {
			walkTo(0, 923, 6);
			animate(5, 18, 0);
			enter(kLadder, Common::Point(314, 640), 1);
			animate(17, 34, 0);
		}
		break;
	case 2:
	case 3:
		if (!look) {
			if (_random.getRandomNumber(9) < 6) {
				if (!flags[kAskedHunger]) {
					say(4, 1);
					say(5, 0);
				} else if (!damaged) {
					say(4, 3);
				} else if (flags[kChapter6Phase] == 3) {
					say(5, 4);
					say(4, 2);
				} else {
					say(5, !flags[kTakenBills] ? 1 : flags[kCaseContents] < 2 && !hasItem(kTenMillion) ? 2 : 3);
				}
			} else {
				const uint variant = 5 + _random.getRandomBit();
				say(5, variant);
				if (variant == 6)
					say(5, 7);
			}
		} else if (!flags[kStruckSign]) {
			say(4, 0);
			flags[kStruckSign] = 1;
			playMovie("DATAVD16.000");
			say(4, flags[kAskedHunger] ? 3 : 1);
			if (!flags[kAskedHunger])
				say(4, 2);
		} else {
			const Common::Point camera = _camera;
			_camera = Common::Point();
			if (damaged) {
				say(11, _random.getRandomBit());
			} else {
				say(4, flags[kSeenBrokenJoint] ? 5 : 4);
				flags[kSeenBrokenJoint] = 1;
			}
			_camera = camera;
		}
		break;
	case 4:
		if (look) {
			say(18, _random.getRandomBit());
		} else {
			if (!flags[kTriedSlide])
				say(19, 0);
			say(19, flags[kTriedSlide] ? 2 : 1);
			flags[kTriedSlide] = 1;
		}
		break;
	case 5:
		if (look) {
			if (!damaged && !flags[kSeenBennettRoof]) {
				say(22, 0);
				say(22, 1);
			} else {
				say(22, damaged ? 2 + _random.getRandomBit() : 2);
			}
			flags[kSeenBennettRoof] = 1;
		} else {
			say(23, damaged ? 2 : flags[kTriedBennettRoof]);
			flags[kTriedBennettRoof] = 1;
		}
		break;
	case 6:
	case 7:
	case 8:
		walkTo(spot == 6 ? 815 : spot == 7 ? 590 : 365, spot == 6 ? 810 : spot == 7 ? 827 : 849, 0);
		if (look) {
			if (damaged && spot == 6) {
				say(26, 6 + _random.getRandomBit());
			} else if (!_random.getRandomNumber(3)) {
				say(28, 0);
			} else {
				const uint variant = _random.getRandomNumber(5);
				say(26, variant);
				if (variant == 2)
					say(26, 3);
			}
		} else {
			byte &attempt = flags[spot == 6 ? kTriedGinaWindow : kTriedRoofWindow];
			say(27, attempt ? attempt : damaged && spot == 6 ? 0 : 3);
			if (attempt < 2)
				++attempt;
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
