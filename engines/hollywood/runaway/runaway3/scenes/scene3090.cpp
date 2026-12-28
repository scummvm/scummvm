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

const Room kScene3090 = {kCabinHallway, 1612, 720, 14, "RESOURCE.C09", 0, 1, 3};

void RunawayEngine::drawCabinHallway() {
	if (_animation == 8 || _animation == 9) {
		// The close-ups have one cel per mouth shape, without blink variants.
		drawAnimation(_animation, _frame + (_speaking ? mouthFrame() / 2 : 0));
		return;
	}
	if (_state.flags[kTakenBow])
		drawAnimation(6, 0);
	drawAnimation(7, _state.flags[kTakenArrows]);
	drawActor();
	drawAnimation(4, 0, true);
	drawAnimation(5, 0, false, _camera.x);
}

void RunawayEngine::cabinHallwayAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot <= 5) {
			if (spot == 3)
				walkInView(_state.position, 4);
			refuseDiscard();
		} else if (spot == 6) {
			refuse();
		} else if (spot == 7) {
			if (item == kArrow)
				say(14, 0);
			else if (item == kLaptop || item == kBoot || item == kDivingMask || item == kBoxingGloves)
				say(16, 0);
			else if (item == kBow)
				refuse();
			else
				refuseInsert();
		} else if (spot == 8 && (item == kArrow || item == kHook || item == kWireCutters)) {
			say(19, 0);
		} else if (spot == 8 && item == kBoot) {
			if (_random.getRandomBit())
				inventoryLine(62, 2);
			else
				speak(11000 + _random.getRandomNumber(3) * 10);
		} else {
			useCabinItem(item);
		}
		return;
	}

	switch (spot) {
	case 1:
	case 2:
		if (look) {
			repeatLine(kSeenHallway, 2, 4);
		} else {
			if (spot == 1)
				walkTo(4, 588, 7);
			else
				walkTo(1528, 585, 1);
			enterChapter3(spot == 1 ? 3024 : 3023);
		}
		break;
	case 3:
		if (look) {
			walkInView(_state.position, 4);
			repeatLine(kSeenDownstairs, 5, 3);
		} else {
			if (_state.position.x < 848)
				walkTo(4, 588, 7);
			else
				walkTo(1528, 585, 1);
			enterChapter3(3153);
		}
		break;
	case 4:
	case 5: {
		if (!look) {
			tryCabinWindow();
			break;
		}
		const bool left = spot == 5;
		walkTo(left ? 694 : 1174, left ? 505 : 535, 0);
		animate(left ? 10 : 11);
		const int scroll = _camera.x;
		_camera.x = 0;
		Room view = kScene3090;
		view.width = kWidth;
		if (!loadBackground(view, left ? 12 : 13)) {
			fail("Cannot load the Runaway 3 cabin window");
			return;
		}
		const uint roll = _random.getRandomNumber(8);
		const int frame = roll < 4 ? 15 : roll < 7 ? 31 : 0;
		const int chunk = left ? 9 : 8;
		const int start = frame == 15 ? 10 : 26;
		if (frame)
			animate(chunk, start, frame);
		_animation = chunk;
		_frame = frame;
		if (frame == 15)
			repeatLine(flags[kGabboAtBridge] ? kSeenBridgeWindow : kSeenHallWindow, 7, 2, flags[kGabboAtBridge] ? 2 : 0);
		else
			repeatLine(frame ? kSeenForestWindow : kSeenRiverWindow, 7, 2, frame ? 6 : 4);
		if (frame)
			animate(chunk, frame, start);
		_animation = -1;
		_camera.x = scroll;
		if (!loadBackground(kScene3090, 0)) {
			fail("Cannot restore the Runaway 3 hallway");
			return;
		}
		animate(left ? 10 : 11, 6, 0);
		break;
	}
	case 6:
		if (look) {
			inventoryLine(kBow, 1);
		} else {
			walkTo(465, 519, 0);
			reachForItem(false);
			flags[kTakenBow] = 1;
			take(kBow, lineId(11, 0));
			reachForItem(true);
		}
		break;
	case 7:
		if (look) {
			repeatLine(kSeenQuiver, 12, 2);
		} else if (flags[kTakenArrows] && (!flags[kRetrievedBoot] || flags[kTakenArrows] == 2)) {
			say(13, 1);
		} else {
			walkTo(1350, 550, 0);
			if (flags[kTakenArrows])
				speak(5000);
			reachForItem(false);
			++flags[kTakenArrows];
			take(kArrow, lineId(13, flags[kRetrievedBoot] ? 2 : 0));
			reachForItem(true);
		}
		break;
	case 8:
		if (look)
			repeatLine(kSeenTapestry, 17, 2);
		else
			speak(_random.getRandomBit() ? 11010 : 13010);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
