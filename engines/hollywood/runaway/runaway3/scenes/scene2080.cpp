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

const Room kScene2080 = {kRecreation, 1852, 1440, 28, "RESOURCE.B08", 0, 1, 3};

void RunawayEngine::enterRecreation(bool left) {
	enter(kRecreation, left ? Common::Point(1424, 510) : Common::Point(1560, 615), 5);
	walkTo(left ? 1414 : 1500, left ? 514 : 615, 5);
	if (_state.flags[kSeenRecreation])
		return;

	_state.flags[kSeenRecreation] = 1;
	walkTo(650, 625, 1);
	say(0, 0, true);
	walkTo(922, 505, 1);
	say(0, 1);
	say(0, 2, true);
	playMovie("DATAVB12.000");
	animate(20);
	say(0, 7, true);
	say(0, 8);
	walkTo(1416, 513);
	enter(kCorridor, Common::Point(578, 475), 3);
	say(0, 60);
	animate(41);
	take(kPill, lineId(0, 62));
}

void RunawayEngine::turnInRecreation() {
	const bool reverse = _camera.y != 0;
	const int x = CLIP<int>(_state.position.x, 170, 1635);
	walkInView(Common::Point(x, reverse ? 1360 : 652), 4);
	_state.position = Common::Point(1851 - _state.position.x, reverse ? 626 : 1290);
	_camera.y = reverse ? 0 : kHeight;
	_camera.x = CLIP<int>(_state.position.x - kWidth / 2, 0, _background.w - kWidth);
	_state.facing = 0;
	_walk.reset(_state.position);
}

void RunawayEngine::advanceNice() {
	if (_animation == 11 || _animation == 23 || (_state.flags[kBoardState] == 3 && _state.flags[kGaveMint]))
		return;

	// The two standing poses have separate blinks and a gap between the gestures.
	switch (_npcFrame) {
	case 0:
		if (!_random.getRandomNumber(199))
			_npcFrame = 1;
		else if (!_random.getRandomNumber(24))
			_npcFrame = 36;
		break;
	case 10:
		if (!_random.getRandomNumber(19))
			_npcFrame = 13;
		else if (!_random.getRandomNumber(24))
			_npcFrame = 11;
		break;
	case 11:
		_npcFrame = 10;
		break;
	case 29:
		if (!_random.getRandomNumber(6))
			_npcFrame = 30;
		break;
	case 34:
	case 36:
		_npcFrame = 0;
		break;
	default:
		++_npcFrame;
	}
}

void RunawayEngine::drawRecreation() {
	const byte *flags = _state.flags;
	if (!_camera.y) {
		drawAnimation(7, hasItem(kClips) ? 1 : 0);
		if (flags[kBoardState])
			drawAnimation(9, 0);
		drawAnimation(18, _speaking && _npc ? mouthFrame() : 0);
		drawActor();
		drawAnimation(8, 0, true);
	} else {
		const bool travelling = flags[kBoardState] == 3 && flags[kGaveMint];
		if (hasItem(kClips))
			drawAnimation(10, 0);
		const uint frame = (_time / kFrameTime) % 40;
		if (_animation == 23) {
			// While Brian swaps the signs, Mr. Nice has three cels without a board.
			const uint pose = 54 + _frame % 4;
			drawAnimation(11, _frame >= 13 && _frame <= 15 ? pose + 201 : pose);
			if (_frame > 15)
				drawAnimation(13, pose);
		} else if (!travelling || _animation == 11) {
			const uint pose = _animation == 11 ? _frame : _npcFrame;
			drawAnimation(11, pose);
			if (flags[kBoardState] == 3)
				drawAnimation(13, pose);
		} else {
			drawAnimation(11, frame == 0 ? 246 : 235);
			drawAnimation(14, flags[kCutElastics] ? 1 : 0);
		}
		drawAnimation(12, flags[kGaveMint] ? 235 + frame : frame);
		if (_animation == 11)
			drawPlayer();
		else
			drawActor();
		drawAnimation(15, 0);
	}
}

void RunawayEngine::guardSuitcase(bool machete) {
	const uint row = machete ? 25 : 24;
	say(row, 0);
	animate(11, 41, 54);
	_animation = 11;
	_frame = 54;
	say(row, 1);
	animate(11, 61, 78);
	_npcFrame = 0;
	if (machete)
		say(row, 2);
}

void RunawayEngine::moveNice() {
	if (!_state.flags[kGaveMint] || _state.flags[kBoardState] != 3)
		return;
	say(22, 3);
	playMovie("DATAVB01.000");
	if (!loadWalkMap(kScene2080)) {
		fail("Cannot load the second recreation room map");
		return;
	}
	_state.position = Common::Point(1661, 1239);
	_state.facing = 7;
	_walk.reset(_state.position);
	updateCamera();
}

void RunawayEngine::recreationAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	if (item) {
		if (spot == 18 && item == kMints) {
			if (flags[kGaveMint]) {
				say(31, _random.getRandomBit());
				return;
			}
			walkTo(1580, 1176, 7);
			playMovie("DATAVB02.000");
			flags[kGaveMint] = 1;
			updateAmbience();
			moveNice();
		} else if (spot == 21 && item == kBoard) {
			if (flags[kBoardState] != 2) {
				say(22, flags[kBoardState] == 1 ? 0 : 10);
				return;
			}
			walkTo(797, 1187, 1);
			say(22, 1);
			animate(11, 41, 54);
			animate(23, 0, 25, 22);
			flags[kBoardState] = 3;
			animate(11, 61, 78);
			_npcFrame = 0;
			say(22, 2);
			moveNice();
		} else if (item == kMachete && spot == 20) {
			if (flags[kCutElastics]) {
				say(28, 2);
				return;
			}
			walkTo(1635, 1152, 0);
			say(28, 0);
			playMovieRange("DATAVB03.000", 1, 174);
			flags[kCutElastics] = 1;
			take(kElastics, lineId(28, 1));
			playMovieRange("DATAVB03.000", 175, 199);
			_state.position = Common::Point(1590, 1205);
			_state.facing = 4;
			_walk.reset(_state.position);
		} else if (item == kMachete && (spot == 16 || spot == 19)) {
			if (flags[kTriedSuitcase]) {
				say(25, 3 + _random.getRandomNumber(2));
			} else {
				guardSuitcase(true);
				flags[kTriedSuitcase] = 1;
			}
		} else if (item == kMarker && spot == 21) {
			say(82, flags[kBoardState] < 2 ? _random.getRandomBit() : 2);
		} else if (item == kBoard && (spot == 16 || spot == 17)) {
			say(spot == 16 ? 69 : 70, 0);
		} else if (item == kCandles && spot == 18) {
			say(76, 0);
		} else if (item == kMarker && (spot == 32 || spot == 14 || spot == 23)) {
			say(spot == 32 ? 77 : 79, 0);
		} else {
			refuse();
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look) {
			speak(1005000 + 10 * _random.getRandomNumber(2));
		} else {
			walkTo(1560, 615, 1);
			enter(kCorridor, Common::Point(578, 490), 4);
		}
		break;
	case 2:
		if (look) {
			say(3, _random.getRandomBit());
		} else {
			walkTo(645, 480, 5);
			if (!flags[kSeenTV]) {
				say(4, 0);
				flags[kSeenTV] = 1;
			}
			enter(kTelevision, Common::Point(), 0);
			animate(5, 0, 10);
		}
		break;
	case 3:
		if (look)
			say(6, _random.getRandomNumber(4));
		else {
			walkTo(922, 505, 1);
			talkToPalmer();
		}
		break;
	case 5:
		if (look) {
			say(10, hasItem(kCandles) ? 3 : _random.getRandomNumber(2));
		} else if (!hasItem(kCandles)) {
			walkTo(890, 504, 0);
			say(11, 0);
			reachForItem(false);
			take(kCandles, lineId(11, 1));
			reachForItem(true);
		} else {
			say(11, 2);
		}
		break;
	case 6:
		if (look) {
			say(12, flags[kSeenBoards] ? _random.getRandomNumber(2) : 0);
			flags[kSeenBoards] = 1;
		} else if (!flags[kBoardState]) {
			walkTo(1361, 512, 0);
			say(13, 0);
			reachForItem(false);
			flags[kBoardState] = 1;
			take(kBoard, lineId(13, 1));
			reachForItem(true);
		} else {
			say(13, 2 + _random.getRandomBit());
		}
		break;
	case 7:
	case 22:
		if (look) {
			say(14, 0);
		} else {
			if (spot == 22)
				walkTo(167, 1273, 7);
			else
				walkTo(1468, 555, 1);
			say(15, 0);
			reachForItem(false);
			take(kClips, lineId(15, 1));
			reachForItem(true);
		}
		break;
	case 10:
		if (look) {
			say(35, _random.getRandomNumber(2));
		} else {
			walkTo(680, 480, 0);
			animate(25, 0, 59, 26);
			say(34, 6 + _random.getRandomBit());
		}
		break;
	case 11: say(look ? 36 : 37, look ? _random.getRandomNumber(2) : _random.getRandomBit()); break;
	case 12: say(look ? 38 : 39, _random.getRandomNumber(2)); break;
	case 13: say(look ? 40 : 41, _random.getRandomNumber(look ? 5 : 2)); break;
	case 14:
	case 23: say(look ? 42 : 43, _random.getRandomNumber(look ? 3 : 2)); break;
	case 16:
	case 17:
		if (look) {
			if (spot == 17)
				say(18, _random.getRandomBit());
			else
				say(16, flags[kBoardState] == 3 ? 3 : _random.getRandomNumber(2));
		} else {
			say(spot == 17 ? 19 : 17, flags[kTalkedToNice] && spot == 16 ? 1 : 0);
			flags[kTalkedToNice] = 1;
		}
		break;
	case 18:
		if (look) {
			if (!flags[kSeenHollister]) {
				say(29, 0);
				flags[kSeenHollister] = 1;
			} else if (!flags[kGaveMint]) {
				say(29, 1);
				say(29, 2);
			} else {
				say(29, flags[kBoardState] == 3 ? 5 : 3 + _random.getRandomBit());
			}
		} else {
			const Flag talked = flags[kGaveMint] ? kTalkedToDriver : kTalkedToHollister;
			const uint reasons = flags[kGaveMint] ? 4 : 3;
			if (!flags[talked]) {
				for (uint i = 0; i < reasons * 2; ++i)
					say(30, i);
				flags[talked] = 1;
			} else {
				say(30, 1 + 2 * _random.getRandomNumber(reasons - 1));
			}
		}
		break;
	case 19:
		if (look) {
			say(23, flags[kTriedSuitcase] ? 3 : _random.getRandomBit());
		} else {
			guardSuitcase(false);
		}
		break;
	case 20: say(look ? 26 : 27, flags[kCutElastics] ? (look ? 2 : 1) : 0); break;
	case 21:
		if (look) {
			say(20, flags[kBoardState] == 3 ? 4 : flags[kSeenNiceBoard] ? 2 : 0);
			flags[kSeenNiceBoard] = 1;
		} else {
			say(21, _random.getRandomBit());
		}
		break;
	case 25: say(look ? 44 : 45, look ? _random.getRandomNumber(2) : _random.getRandomBit()); break;
	case 26: say(look ? 46 : 48, _random.getRandomBit()); break;
	case 27: say(look ? 49 : 50, _random.getRandomNumber(look ? 4 : 2)); break;
	case 28: say(look ? 51 : 52, _random.getRandomNumber(look ? 6 : 3)); break;
	case 31: say(look ? 33 : 32, _random.getRandomNumber(2)); break;
	case 32:
		if (look) {
			say(53, flags[kSeenMarker] ? _random.getRandomNumber(2) : 0);
			flags[kSeenMarker] = 1;
		} else if (!hasItem(kMarker) && flags[kChuckState] != 2) {
			walkTo(1445, 537, 1);
			reachForItem(false);
			take(kMarker, lineId(54, 0));
			reachForItem(true);
		} else {
			say(54, 1);
		}
		break;
	default:
		radiatorAction(look);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
