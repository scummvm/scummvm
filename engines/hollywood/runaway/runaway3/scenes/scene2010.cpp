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

const Room kScene2010 = {kTreatment, 1784, 1080, 31, "RESOURCE.B01", 0, 1, 3};

void RunawayEngine::enterTreatment(bool first) {
	if (first) {
		enter(kTreatment, Common::Point(535, 234), 4, false);
		playMovie("DATAVB23.000");
		// Skipping the movie can bypass or interrupt the fade-in.
		if (_ambience[0].isPlaying())
			_ambience[0].setVolume(kTreatmentVolume);
		else
			updateAmbience();
		say(0, 11);
		say(0, 12);
	} else {
		enter(kTreatment, Common::Point(509, 246), 3);
		setCameraX(86);
		animate(14);
	}
}

void RunawayEngine::drawTreatment() {
	const byte *flags = _state.flags;
	if (flags[kPoolState] == 1) {
		if (hasItem(kForceps))
			drawAnimation(26, 0);
		if (hasItem(kHose) || flags[kPoolDrawer] == 2)
			drawAnimation(27, 0);
		if (_animation != 21)
			drawAnimation(22, flags[kPoolDrawer] == 2 ? 205 : flags[kPoolDrawer] ? 87 : 0);
		if (_animation != 19 && !hasItem(kIronBar))
			drawAnimation(20, 38);
		if (_speaking && ((_animation == 23 && _frame == 5) || (_animation == 24 && _frame == 40)))
			drawAnimation(_animation, _frame + mouthFrame());
		else
			drawActor();
		return;
	}

	drawAnimation(8, hasItem(kVacuum) ? 1 : 0);
	drawAnimation(11, hasItem(kBowl) ? 1 : 0);
	if (flags[kTakenShackles])
		drawAnimation(25, 0);
	if (flags[kPoolState])
		drawAnimation(29, 0);
	else if (_animation != 16)
		drawAnimation(17, 27);
	drawActor();
	if (walkZone() <= 15)
		drawAnimation(9, 0);
	drawAnimation(7, 0, true);
}

void RunawayEngine::treatmentAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item == kFlashlight && spot != 16) {
		inventoryLine(89, _random.getRandomBit());
		return;
	}
	if (item && (spot == 1 || spot == 10 || spot == 11 || (spot == 16 && item != kHose))) {
		if (_random.getRandomNumber(4))
			inventoryLine(77, 2 + _random.getRandomNumber(3));
		else
			speak(1017000);
		return;
	}
	if (flags[kPoolState] == 1) {
		poolAction(spot, verb, item);
		return;
	}
	if (item) {
		if (spot == 7 && item == kBowl)
			say(37, 0);
		else if (spot == 5 && item == kVacuum)
			say(38, 0);
		else if (spot == 3 || spot == 4)
			speak(1017000);
		else if (spot == 5)
			speak(1012000 + 10 * _random.getRandomNumber(3));
		else if (spot == 8)
			say(36, 0);
		else
			refuse();
		return;
	}

	switch (spot) {
	case 1:
		if (look) {
			say(2, flags[kSeenTreatmentVent] && _random.getRandomNumber(2) != 0);
			flags[kSeenTreatmentVent] = 1;
		} else {
			walkTo(509, 246, 7);
			animate(15);
			enterDucts(0);
		}
		break;
	case 2:
		if (look) {
			say(45, 0);
		} else {
			walkTo(843, 308, 7);
			reachForItem(false);
			flags[kTakenShackles] = 1;
			take(kShackles, lineId(46, 0));
			say(46, 1);
			reachForItem(true);
		}
		break;
	case 3:
	case 4:
		if (!look) {
			if (_random.getRandomNumber(4))
				say(53, _random.getRandomBit());
			else
				speak(1012000 + 10 * _random.getRandomNumber(3));
		} else if (spot == 4 && !flags[kTakenShackles]) {
			say(52, 0);
		} else if (!_restoredContent || flags[kSeenTable]) {
			say(54, _random.getRandomNumber(2));
		} else {
			// The original increments the counter before testing it for zero.
			say(54, 0);
			say(54, 1);
			say(54, 2);
			flags[kSeenTable] = 1;
		}
		break;
	case 5:
		if (look) {
			if (!hasItem(kVacuum)) {
				say(18, 0);
			} else {
				static const byte variants[] = {1, 0, 2};
				byte &seen = flags[kSeenCart];
				const uint roll = _random.getRandomNumber(49);
				say(18, seen < ARRAYSIZE(variants) ? variants[seen++] : roll < 25 ? 1 : roll < 35 ? 0 : 2);
			}
		} else if (hasItem(kVacuum)) {
			say(19, 2 + _random.getRandomBit());
		} else {
			walkTo(848, 402, 1);
			say(19, 0);
			reachForItem(false);
			take(kVacuum, lineId(19, 1));
			reachForItem(true);
		}
		break;
	case 6:
		if (look) {
			say(24, 0);
		} else {
			walkTo(467, 329, 5);
			speak(1005000 + 10 * _random.getRandomNumber(2));
			reachForItem(false);
			take(kBowl, lineId(25, 0));
			reachForItem(true);
		}
		break;
	case 7:
		say(look ? 7 : 8, look ? hasItem(kBowl) : flags[kPoolState] && _random.getRandomBit());
		break;
	case 8:
		if (look) {
			byte &seen = flags[kSeenTreatmentBed];
			const uint variant = seen < 3 ? seen + 1 : _random.getRandomNumber(3);
			if (variant == 1)
				say(22, 0);
			say(22, variant);
			if (seen < 3)
				++seen;
		} else if (flags[kTableAction]) {
			speak(1010000 + 10 * _random.getRandomBit());
		} else {
			say(23, 0);
			if (!flags[kTriedTreatmentTable])
				say(23, 1);
			flags[kTriedTreatmentTable] = 1;
		}
		break;
	case 9:
		if (look)
			say(20, _random.getRandomBit());
		else {
			say(21, flags[kTriedControls] && _random.getRandomBit());
			flags[kTriedControls] = 1;
		}
		break;
	case 10:
		if (look) {
			if (flags[kPoolState]) {
				say(4, 1 + _random.getRandomBit());
			} else {
				if (!flags[kSeenPool]) {
					const byte zone = walkZone();
					if (zone == 17 || zone == 18)
						walkTo(1362, 774, 1);
					else if (zone == 20)
						walkTo(1629, 449, 5);
					else
						walkTo(1288, 521, 3);
				}
				say(4, 0);
				flags[kSeenPool] = 1;
			}
		} else if (flags[kPoolState]) {
			say(3, 1 + _random.getRandomBit());
		} else {
			walkTo(1463, 813, 1);
			_camera.y = 360;
			animate(16, 0, 47, 17);
			// Stay on the broken ladder while Brian calls out from below.
			animate(16, 48, 48, 17, 1029030);
			flags[kPoolState] = 1;
			enter(kTreatment, Common::Point(1212, 1043), 0);
			animate(18, 0, -1, -1, lineId(3, 0));
			say(3, 10);
		}
		break;
	case 11:
		repeatLine(look ? kSeenTubs : kTriedTubs, look ? 28 : 29, 2);
		break;
	}
}

void RunawayEngine::jumpFromPool() {
	walkTo(1134, 827, 5);
	animate(23, 0, 5);
	_animation = 23;
	_frame = 5;
	say(11, 4);
	animate(23, 24, 34);
}

void RunawayEngine::poolAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	byte &drawer = flags[kPoolDrawer];
	const bool look = verb == kLook;
	auto pullDrawer = [&]() {
		walkTo(1273, 983, 1);
		animate(21, 0, 6, 22);
		animate(21, 7, 29, 22, 1029020);
	};
	if (item) {
		if (spot == 15 && item == kForceps && !hasItem(kIronBar)) {
			walkTo(1201, 847, 1);
			say(51, flags[kTriedHole] ? 2 : 0);
			animate(19, 24, 98, 20);
			take(kIronBar, lineId(51, 1));
		} else if (spot == 14 && item == kForceps) {
			if (drawer) {
				say(12, 4);
			} else if (!flags[kTriedPoolDrawer]) {
				say(12, 0);
				pullDrawer();
				say(11, 1);
				say(12, 1);
			} else {
				say(12, 3);
			}
			flags[kTriedForceps] = 1;
		} else if (spot == 14 && item == kIronBar) {
			if (!drawer) {
				walkTo(1273, 983, 1);
				speak(1005000);
				animate(21, 30, 95, 22);
				drawer = 1;
				say(13, 0);
			} else {
				say(13, 1);
			}
		} else if (spot == 14 && item == kHose) {
			if (!drawer) {
				say(17, flags[kTriedPoolDrawer] || flags[kTriedForceps] ? 1 : 0);
				return;
			}
			walkTo(1273, 983, 1);
			removeItem(kHose);
			say(17, 2);
			animate(21, 96, 135, 22);
			// Both lines use the pose just before Brian starts pulling.
			_animation = 21;
			_companion = 22;
			_frame = 135;
			say(17, 3);
			say(11, 6);
			animate(21, 136, 205, 22);
			drawer = 2;
			_state.position = Common::Point(814, 1078);
			jumpFromPool();
			playEffect(167);
			animate(24, 12, 40, -1, 1029010);
			_animation = 24;
			_frame = 40;
			say(11, 5);
			animate(24, 59, 77);
			fadeMovie(750, false);
			flags[kPoolState] = 2;
			enter(kTreatment, Common::Point(1237, 726), 1);
			setCameraX(364);
			drawRoom();
			fadeMovie(750, true);
		} else if (spot == 15 || (spot >= 17 && spot <= 19)) {
			speak(1017000);
		} else if (spot == 16 && item == kHose) {
			say(43, 0);
		} else if (spot == 13 && (item == kIronBar || item == kForceps)) {
			say(16, 0);
		} else {
			refuse();
		}
		return;
	}

	switch (spot) {
	case 12:
	case 13:
		if (spot == 13 && (look || !flags[kSeenHose])) {
			if (flags[kSeenHose])
				speak(1004000);
			else
				say(14, 0);
			flags[kSeenHose] = 1;
		}
		if (look) {
			if (spot == 12)
				say(5, 0);
		} else {
			if (spot == 12)
				walkTo(1087, 858, 7);
			else
				walkTo(992, 967, 7);
			reachForItem(false);
			if (spot == 12)
				take(kForceps, 212000);
			else
				take(kHose, lineId(15, 0));
			reachForItem(true);
		}
		break;
	case 14:
		if (look) {
			say(10, drawer ? 2 : (flags[kTriedPoolDrawer] || flags[kTriedForceps]));
		} else if (drawer) {
			say(11, 3);
		} else {
			byte &tried = flags[kTriedPoolDrawer];
			const bool pull = !tried || (tried == 2 && _random.getRandomBit());
			if (pull)
				pullDrawer();
			say(11, pull ? 1 : 2);
			if (tried < 2)
				++tried;
		}
		break;
	case 15:
		if (hasItem(kIronBar)) {
			say(look ? 49 : 50, 2);
		} else {
			walkTo(1201, 847, 1);
			if (look || !flags[kSeenHole])
				say(49, flags[kTriedHole]);
			flags[kSeenHole] = 1;
			if (!look) {
				if (flags[kTriedHole])
					speak(1005000 + 10 * _random.getRandomNumber(2));
				animate(19, 0, 23, 20);
				say(50, flags[kTriedHole]);
				flags[kTriedHole] = 1;
			}
		}
		break;
	case 16:
		if (look) {
			repeatLine(kSeenPoolExit, 41, 2);
		} else {
			byte &tried = flags[kTriedClimb];
			if (!tried)
				say(40, 0);
			jumpFromPool();
			// Without the drawer Brian falls back out of sight at the near edge.
			animate(24, 0, 5, -1, 1029010);
			_state.position = Common::Point(814, 1078);
			playEffect(152);
			walkTo(1154, 906, 4);
			say(40, tried < 3 ? (tried == 1 ? 1 : 2) : 1 + _random.getRandomBit());
			if (tried < 3)
				++tried;
		}
		break;
	case 17:
	case 18:
	case 19:
		say(look ? 47 : 48, _random.getRandomBit());
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
