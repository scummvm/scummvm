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

const Room kScene6070 = {kConstruction, 1280, 720, 16, "RESOURCE.D07", 0, 1, 3};

void RunawayEngine::enterConstruction() {
	byte *flags = _state.flags;
	enter(kConstruction, Common::Point(1046, 472), 5);
	if (flags[kPlateRaised]) {
		walkTo(946, 480, 5);
		if (!flags[kCrossedTrench]) {
			animate(13, 1, 51);
			flags[kCrossedTrench] = 1;
		} else {
			animate(13, 101, 114);
			animate(13, 28, 51);
		}
		_state.position = Common::Point(766, 466);
		_walk.reset(_state.position);
	} else {
		walkTo(850, 500, 5);
		if (!flags[kVisitedConstruction])
			say(0, 0);
	}
	flags[kVisitedConstruction] = 1;
}

void RunawayEngine::drawConstruction() {
	const byte *flags = _state.flags;
	drawAnimation(10, (flags[kChapter6Phase] < 2 ? 0 : 2) + flags[kPlateRaised]);
	if (!flags[kTakenHammer])
		drawAnimation(11, 0);
	if (!flags[kTakenRubble])
		drawAnimation(12, 0);
	if (flags[kChapter6Phase] < 2)
		drawAnimation(15, 0);
	// In zone 8 Brian walks in front of the cab. From the far side the
	// crane and its door both cover him, with the door above the cab.
	const byte zone = walkZone();
	const uint door = _animation == 8 ? _frame : flags[kCraneOpen] ? 84 : 0;
	if (zone == 8)
		drawAnimation(9, door);
	drawActor();
	if (zone == 5 || zone == 6)
		drawAnimation(6, 0, true);
	if (zone != 8) {
		drawAnimation(5, 0, true);
		drawAnimation(9, door);
	}
	drawAnimation(4, 0, true);
}

void RunawayEngine::operateCrane() {
	byte *flags = _state.flags;
	const bool first = !flags[kCraneOpen];
	walkTo(390, 581, 7);
	if (first) {
		animate(8, 32, 84);
		flags[kCraneOpen] = 1;
		say(11, 2);
	}
	animate(8, 86, 130);
	if (first) {
		_animation = 8;
		_frame = 130;
		say(11, 3);
	}
	animate(8, 149, 166);
	const bool raise = !flags[kPlateRaised];
	flags[kPlateRaised] = raise;
	const uint firstFrame = (flags[kChapter6Phase] < 2 ? 303 : 1) + (raise ? 0 : 152);
	playMovieRange("DATAVD14.000", firstFrame, firstFrame + (raise ? 151 : 149));
	playEffect(31);
	if (first) {
		_animation = 8;
		_frame = 130;
		say(11, 4);
	}
	animate(8, 130, 86);
}

void RunawayEngine::constructionAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kTray) {
			inventoryLine(64, _random.getRandomNumber(2));
		} else if (spot == 1) {
			inventoryLine(60, _random.getRandomNumber(2));
		} else if (spot == 3 && item == kIronHook && !flags[kCraneOpen]) {
			say(11, flags[kTriedCrane]);
			operateCrane();
		} else if (spot == 3 && item == kBlowtorch && !flags[kCraneOpen]) {
			say(12, 0);
		} else if (spot == 3 && (item == kHammer || item == kRubble)) {
			say(13, flags[kTriedCraneGlass] ? _random.getRandomBit() : 0);
			flags[kTriedCraneGlass] = 1;
		} else if (spot == 3 && item != kIronHook && item != kBlowtorch) {
			inventoryLine(60, _random.getRandomNumber(2));
		} else if (spot == 2 && item == kSpray) {
			say(8, 0);
		} else if (spot == 2) {
			const bool valuable = item == kBills || item == kTenMillion || item == kSuit || item == kTrophy;
			if (_random.getRandomNumber(9) < 7)
				say(valuable ? 7 : 6, 0);
			else
				say(6, 1);
		} else if (spot == 4 || spot == 5) {
			if (item == kIronHook || item == kBlowtorch || item == kTrophy || item == kSpray || item == kRubble || item == kGasMask)
				inventoryLine(60, 3 + _random.getRandomBit());
			else
				say(18, 0);
		} else if (spot == 6 && item == kRubble) {
			say(25, 0);
		} else if (spot == 6) {
			inventoryLine(62, _random.getRandomBit());
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, _random.getRandomBit());
			break;
		}
		if (flags[kPlateRaised]) {
			// The lower crossing is selected below the line (0, 602) to (1279, 443).
			if (1279 * (_state.position.y - 602) + 159 * _state.position.x >= 0) {
				walkTo(958, 531, 7);
				animate(14, 0, 26);
			} else {
				walkTo(766, 466, 3);
				animate(13, 56, 96);
			}
			_state.position = Common::Point(946, 480);
			_walk.reset(_state.position);
		}
		walkTo(1046, 472, 1);
		enter(kScaffold, Common::Point(708, 496), 3);
		animate(5, 0, 22);
		break;
	case 2:
		if (!flags[kTakenCase])
			walkTo(674, 519, 1);
		if (look) {
			say(4, flags[kTakenCase]);
		} else {
			const bool repeat = flags[kTakenCase];
			const bool dismiss = repeat && _random.getRandomBit();
			if (dismiss)
				refuse();
			else
				say(5, repeat ? 2 : 0);
			if (repeat)
				walkTo(674, 519, 1);
			animate(7, 0, 27);
			_animation = 7;
			_frame = 28;
			if (repeat) {
				say(5, dismiss ? 4 : 3);
			} else {
				flags[kTakenCase] = 1;
				take(kBriefcase, lineId(5, 1));
			}
			animate(7, 28, 89);
		}
		break;
	case 3:
		if (look) {
			say(9, flags[kCraneOpen] ? 2 : flags[kTriedCrane]);
		} else if (flags[kCraneOpen]) {
			operateCrane();
		} else {
			walkTo(390, 581, 7);
			animate(8, 0, 30);
			say(10, flags[kTriedCrane]);
			flags[kTriedCrane] = 1;
		}
		break;
	case 4:
	case 5:
		if (look) {
			say(spot == 4 ? 15 : 19, flags[kCraneOpen] ? _random.getRandomBit() : 0);
		} else {
			say(16, (_time / (4 * kFrameTime)) % 3);
		}
		break;
	case 6:
		if (flags[kTakenRubble]) {
			if (look)
				say(23, 3);
			else
				say(24, flags[kTestedRubble] == 2 ? 3 : 1 + _random.getRandomBit());
			break;
		}
		if (look || !flags[kSeenRubble]) {
			say(23, 0);
			walkTo(962, 595, 3);
			say(23, 1);
			say(23, 2);
			flags[kSeenRubble] = 1;
		}
		if (!look) {
			walkTo(962, 595, 3);
			reachForItem(false);
			flags[kTakenRubble] = 1;
			take(kRubble, lineId(24, 0));
			reachForItem(true);
		}
		break;
	case 7:
		if (look || !flags[kSeenHammer]) {
			say(27, 0);
			flags[kSeenHammer] = 1;
		}
		if (!look) {
			walkTo(700, 688, 5);
			reachForItem(false);
			flags[kTakenHammer] = 1;
			take(kHammer, lineId(28, 0));
			reachForItem(true);
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
