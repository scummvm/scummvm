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

const Room kScene3100 = {kBackPorch, 1380, 720, 32, "RESOURCE.C10", 0, 1, 3};

void RunawayEngine::drawBackPorch() {
	if (_animation == 30 || _animation == 31) {
		drawAnimation(_animation, mouthFrame());
		return;
	}
	const byte *flags = _state.flags;
	const byte zone = walkZone();
	if (_animation == 12)
		drawAnimation(12, _frame);
	else
		drawAnimation(11, _animation == 13 ? _frame : 0);
	if (_animation != 15)
		drawAnimation(16, flags[kTakenHook] ? 40 : 0);

	// Gina finishes stepping out before the door has swung shut.
	if (_animation == 12)
		drawAnimation(14, MIN<uint>(_frame, 3));
	else
		drawActor();
	if (_animation == 15)
		drawAnimation(16, _frame);
	if (zone == 1 || zone == 7)
		drawAnimation(7, 0, true);
	if (_state.position.y < 526)
		drawAnimation(6, 0, true);
	if (_animation == 18)
		drawAnimation(17, _frame < 7 ? 0 : _frame - 7);
	else if (_animation == 19)
		drawAnimation(17, _frame > 20 ? 0 : MAX<uint>(24, 23 + _frame));
	else
		drawAnimation(17, flags[kWellLid] == 2 ? 24 : 0);
	if (_animation == 21)
		drawAnimation(22, _frame);
	else if (flags[kWellLid] != 2)
		drawAnimation(22, flags[kWellLid] ? 48 : 0);

	drawAnimation(4, 0, false, 100 - _camera.x);
	drawAnimation(5, 0, false, _camera.x);
}

void RunawayEngine::useWell(Verb verb, byte item) {
	byte *flags = _state.flags;
	byte &lid = flags[kWellLid]; // Locked, unlocked, open.
	const bool lit = flags[kLitWell];
	const bool empty = flags[kRetrievedBoot];
	bool firstLook = false;
	// Using the keys on a locked lid and opening it with the keys in
	// the inventory start the same sequence, regardless of the cursor.
	if ((item == kCabinKeys && !lid) || (!item && verb == kUse)) {
		if (!flags[kTakenCabinKeys]) {
			say(flags[kAskedForKeys] ? 8 : 7, flags[kAskedForKeys] ? 0 : 1);
			flags[kSeenWellLock] = 1;
			return;
		}
		walkTo(220, 515, 3);
		if (lid == 2) {
			animate(19);
			lid = 1;
			return;
		}
		if (!lid) {
			say(8, 1);
			animate(21);
			lid = 1;
			firstLook = true;
		}
		animate(18);
		lid = 2;
		if (!firstLook)
			return;
	}

	if (!item || firstLook) {
		if (lid != 2) {
			if (!lid && (!flags[kSeenWellLock] || _random.getRandomBit())) {
				if (!flags[kSeenWell])
					say(7, 0);
				say(7, 1);
				flags[kSeenWellLock] = 1;
			} else {
				say(7, 0);
			}
			flags[kSeenWell] = 1;
			return;
		}

		walkTo(220, 515, 3);
		animate(20);
		if (!loadBackground(kScene3100, !lit ? 27 : empty ? 29 : 28)) {
			fail("Cannot load the Runaway 3 well");
			return;
		}
		_animation = lit ? 31 : 30;
		if (firstLook) {
			say(8, 2);
		} else if (!lit) {
			say(7, 2 + _random.getRandomBit());
		} else if (empty) {
			repeatLine(kSeenWellBottom, 7, 2, 6);
		} else if (!flags[kSeenBoot] && hasRestoredLines(lineId(9, 2)) && _random.getRandomBit()) {
			say(9, 2);
			flags[kSeenBoot] = 1;
		} else {
			repeatLine(kSeenBoot, 7, 2, 4);
		}
		_animation = -1;
		if (!loadBackground(kScene3100, 0)) {
			fail("Cannot restore the Runaway 3 back porch");
			return;
		}
		animate(20, 8, 0);
		return;
	}

	switch (item) {
	case kCabinKeys:
		if (lid == 1) {
			say(13, 0);
			walkTo(220, 515, 3);
			animate(18);
			lid = 2;
			say(13, 1);
		} else {
			refuseDiscard();
		}
		break;
	case kGlowStick:
		if (lid == 2) {
			speak(7000);
			walkTo(220, 515, 3);
			animate(23, 0, 33, 24);
			playMovieRange("DATAVC05.000", 1, 111);
			removeItem(kGlowStick);
			flags[kLitWell] = 1;
		} else {
			say(9, 0);
		}
		break;
	case kArrow:
		if (lid != 2)
			say(10, 0);
		else if (!lit)
			say(10, 1);
		else if (!flags[kTakenBow])
			say(10, 2);
		else if (!flags[kTiedArrow])
			say(10, 3);
		else if (!empty) {
			say(10, 4);
			walkTo(220, 515, 3);
			animate(25, 0, 51, 26);
			playMovieRange("DATAVC05.000", 112, 384);
			animate(25, 52, 67, 26);
			removeItem(kArrow);
			flags[kTiedArrow] = 0;
			flags[kRetrievedBoot] = 1;
			take(kBoot, lineId(10, 5));
		} else {
			refuseDiscard();
		}
		break;
	case kHook:
		if (lid != 2)
			say(11, 0);
		else if (lit && !empty)
			say(11, 1);
		else
			refuseDiscard();
		break;
	case kRope:
		if (lid != 2)
			refuse();
		else if (!lit || empty)
			refuseDiscard();
		else if (!flags[kTriedWellRope]) {
			for (uint i = 0; i < 4; ++i)
				say(12, i);
			flags[kTriedWellRope] = 1;
		} else {
			say(12, 2 + _random.getRandomBit());
		}
		break;
	case kDivingMask:
		say(14, lid != 2 ? 0 : lit ? 2 : 1);
		break;
	default:
		if (!lid && (item == kWireCutters || item == kPaddle))
			say(item == kWireCutters ? 15 : 17, 0);
		else if (lid == 2)
			refuseDiscard();
		else
			useCabinItem(item);
		break;
	}
}

void RunawayEngine::backPorchAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	if (spot == 4) {
		useWell(verb, item);
		return;
	}
	if (item && spot != 5) {
		if (item == kArrow && spot == 6)
			say(27, flags[kRetrievedBoot]);
		else
			refuseDiscard();
		return;
	}
	const bool look = verb == kLook;
	switch (spot) {
	case 1:
		if (look) {
			if (flags[kSeenBackDoor] && _random.getRandomBit())
				speak(4000);
			else
				say(2, 0);
			flags[kSeenBackDoor] = 1;
		} else {
			walkTo(751, 340, 1);
			animate(13);
			enterChapter3(3152);
		}
		break;
	case 2:
	case 3:
		if (look) {
			if (flags[kSeenFrontPath] && _random.getRandomBit())
				refuse();
			else
				say(5, 0);
			flags[kSeenFrontPath] = 1;
		} else {
			if (spot == 2)
				walkTo(560, 347, 1);
			else
				walkTo(1379, 381, 3);
			enterChapter3(spot == 2 ? 3013 : 3012);
		}
		break;
	case 5:
		if (item == kWireCutters) {
			if (!flags[kTakenHook]) {
				say(21, 0);
				walkTo(533, 356, 5);
				animate(15);
				flags[kTakenHook] = 1;
				take(kHook, lineId(21, 1));
			} else {
				say(21, 2);
			}
		} else if (item == kPaddle) {
			say(22, 0);
		} else if (item == kEnvelope) {
			inventoryLine(54, 0);
		} else if (item) {
			useCabinItem(item);
		} else if (look) {
			say(19, _random.getRandomNumber(flags[kAskedAboutFishing] ? 2 : 1));
			flags[kSeenFish] = 1;
		} else if (flags[kTakenHook]) {
			say(20, 1 + _random.getRandomBit());
		} else {
			walkTo(533, 356, 5);
			if (!flags[kSeenFish]) {
				say(19, 0);
				flags[kSeenFish] = 1;
			}
			say(20, 0);
		}
		break;
	case 6:
		if (look)
			say(28, _random.getRandomBit());
		else
			repeatLine(kTriedForest, 29, 3);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
