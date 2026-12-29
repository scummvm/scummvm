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

const Room kScene1060 = {kUrnChamber, 1280, 720, 8, "RESOURCE.A06", 0, 1, 3};

void RunawayEngine::enterChamber() {
	enter(kUrnChamber, Common::Point(664, 719), 7);
	walkTo(572, 660, 0);
	if (!_state.flags[kVisitedChamber]) {
		for (uint i = 0; i <= 2; ++i)
			say(0, i);
		playPlayerFrames(61, 65);
		_playerFrame = 65;
		say(0, 3);
		playPlayerFrames(65, 61);
		say(0, 4);
		_state.flags[kVisitedChamber] = 1;
	} else if (_state.flags[kAngelFell] && !_state.flags[kSeenBrickWall]) {
		say(0, 10);
		say(0, 11);
		_state.flags[kSeenBrickWall] = 1;
	}
}

void RunawayEngine::drawUrnChamber() {
	const byte *flags = _state.flags;
	// Each modification of the masonry has a pair of views, with and without the urn.
	if (flags[kFiledStone]) {
		const uint pair = flags[kAngelFell] ? 3 : flags[kRiggedStone] ? (flags[kRiggedAngel] ? 2 : 1) : 0;
		drawAnimation(4, pair * 2 + flags[kTakenUrn]);
	} else if (flags[kTakenUrn]) {
		drawAnimation(4, 8);
	}
	uint painting = flags[kMovedPainting] ? 56 : 0;
	if (_animation == 6 && _frame >= 10)
		painting = MIN<uint>(_frame, 56);
	drawAnimation(5, painting);
	drawActor();
}

void RunawayEngine::urnChamberAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const bool strap = item == kStrap || item == kOtherStrap;
	if (item) {
		if (spot == 5 && item == kFile) {
			if (flags[kFiledStone]) {
				say(15, 10);
				return;
			}
			walkTo(556, 612, 0);
			say(15, 0);
			say(15, 1);
			say(15, 2);
			animate(7, 0, 26);
			playMovie("DATAVA12.000");
			flags[kFiledStone] = 1;
			animate(7, 30, 47);
			say(15, 6);
		} else if ((spot == 5 || spot == 8) && strap) {
			if (!flags[kFiledStone]) {
				repeatLine(kTriedUnfiledStone, 16, 2);
				return;
			}
			if (flags[kRiggedStone]) {
				repeatLine(kTriedRiggedStone, 16, 2, 3);
				return;
			}
			walkTo(556, 612, 0);
			if (!flags[kRiggedAngel])
				say(16, 2);
			animate(7, 49, 69);
			playMovieRange("DATAVA09.000", 1, 53);
			removeItem(item);
			flags[kRiggedStone] = 1;
			if (flags[kRiggedAngel]) {
				say(16, 5);
				walkTo(640, 719, 4);
				endRigging();
			} else {
				speak(6010);
			}
		} else if (spot == 6 && item == kBollard) {
			walkTo(556, 612, 0);
			say(17, 0);
			animate(7, 76, 84);
			_animation = 7;
			_frame = 84;
			say(17, 1);
			_animation = -1;
			say(17, 2);
			stopRoomAudio();
			playMovie("DATAVA16.000");
			if (running()) {
				clearChapterState();
				startChapter2();
			}
		} else if ((spot == 5 || spot == 8) && item == kRibbon)
			say(18, 0);
		else if ((spot == 7 || spot == 9) && (strap || item == kRibbon))
			repeatLine(kTriedRingStrap, 19, 2);
		else if (spot == 5 && item == kBollard)
			say(25, 0);
		else if (spot == 5 && (item == kGrinder || item == kLongGrinder))
			say(26, 0);
		else if (spot == 10 && strap)
			say(34, 0);
		else if ((spot == 10 || spot == 11) && item == kRibbon)
			say(35, 0);
		else if (spot == 11 && (item == kGrinder || item == kLongGrinder))
			say(37, 0);
		else
			refuse();
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			say(2, flags[kAngelFell] ? 2 : _random.getRandomBit());
		else {
			walkTo(640, 719, 4);
			enterBasement();
		}
		break;
	case 2:
		walkTo(556, 612, 0);
		if (look) {
			say(3, 0);
		} else {
			say(4, 0);
			reachForItem(false);
			flags[kTakenUrn] = 1;
			take(kUrn, lineId(4, 1));
			reachForItem(true);
		}
		break;
	case 3:
	case 4:
		if (look) {
			if (!flags[kSeenPainting]) {
				say(5, 0);
				if (spot == 3)
					walkTo(556, 612, 0);
				else
					walkTo(299, 649, 7);
				say(5, 1);
			}
			describeKilgore(true);
		} else if (spot == 3) {
			walkTo(556, 612, 0);
			say(6, 0);
			animate(6);
			flags[kMovedPainting] = 1;
			say(6, 1);
			say(6, 2);
		} else if (_cemeteryCommands.painting == 0) {
			say(8, 0);
		} else {
			speak(_cemeteryCommands.painting == 1 ? 19010 : 24000);
		}
		break;
	case 5:
		if (look) {
			const uint roll = _random.getRandomNumber(4);
			say(9, flags[kFiledStone] && roll >= 2 ? 2 : _random.getRandomBit());
		} else if (flags[kFiledStone] && !flags[kTriedStone]) {
			say(10, 3);
			flags[kTriedStone] = 1;
		} else {
			say(10, _random.getRandomNumber(flags[kFiledStone] ? 3 : 2));
		}
		break;
	case 6:
		if (look) {
			if (!flags[kExaminedWall])
				say(11, 0);
			else
				say(9, 1);
			flags[kExaminedWall] = 1;
		} else {
			say(12, flags[kTriedBrickWall]);
			flags[kTriedBrickWall] = 1;
		}
		break;
	case 7:
	case 8:
	case 9:
		if (look) {
			say(20, _random.getRandomNumber(flags[kAskedBrothers] ? 3 : 2));
		} else {
			say(21, flags[kTriedRing] ? _random.getRandomNumber(3) : 2);
			flags[kTriedRing] = 1;
		}
		break;
	case 10:
		if (look)
			say(30, 0);
		else {
			say(31, flags[kPulledStrap] ? _random.getRandomBit() : 0);
			flags[kPulledStrap] = 1;
		}
		break;
	case 11: {
		byte &tried = flags[look ? kSeenRigging : kTriedRigging];
		say(look ? 32 : 33, tried ? _random.getRandomBit() : 0);
		tried = 1;
		break;
	}
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
