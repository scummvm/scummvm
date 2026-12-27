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

const Room kScene6010 = {kScaffold, 1508, 1540, 16, "RESOURCE.D01", 0, 1, 3};

void RunawayEngine::drawScaffold() {
	if (_camera.y) {
		// The door conversation occupies the lower screen in D01.
		drawAnimation(11, _animation == 11 ? _frame : 12);
		if (_animation == 13) {
			drawAnimation(12, _frame < 33 ? MIN<uint>(_frame, 26) : 125 + _frame - 33);
			drawAnimation(13, _frame);
		} else if (_animation != 11) {
			drawAnimation(12, _npcFrame + (_npc && _speaking ? mouthFrame() : 0));
			drawPlayer();
		}
		return;
	}
	drawAnimation(7, (_time / kFrameTime) % 19);
	drawAnimation(8, (_time / kFrameTime) % 6);
	if (_state.flags[kTakenIronHook])
		drawAnimation(10, 0);
	drawActor();
	drawAnimation(4, 0, true);
}

void RunawayEngine::scaffoldAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 6) {
			if (item == kIronHook) {
				say(18, 0);
				say(18, 1);
			} else {
				say(item == kBlowtorch ? 16 : item == kFlyers ? 19 : item == kRubble ? 17 : 20, 0);
			}
		} else if (spot == 7) {
			say(item == kBlowtorch ? 23 : item == kTrophy || item == kBills ? 24 : 25, 0);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, flags[kSeenUpperAlley] ? _random.getRandomBit() : 0);
			flags[kSeenUpperAlley] = 1;
		} else {
			walkTo(1033, 719, 3);
			enter(kAlley, Common::Point(0, 453), 3);
			walkTo(184, 519, 3);
		}
		break;
	case 2:
		if (look) {
			say(5, 0);
		} else {
			walkTo(708, 496, 7);
			animate(6, 0, 25);
			enterConstruction();
		}
		break;
	case 3:
		if (look)
			say(7, !flags[kMetJonah] ? 0 : flags[kNeedsScript] ? 3 : 2);
		else
			ringDoorbell();
		break;
	case 4:
		if (look) {
			say(34, 0);
			flags[kSeenIronHook] = 1;
		} else {
			walkTo(820, 353, 1);
			reachForItem(false);
			flags[kTakenIronHook] = 1;
			take(kIronHook, lineId(13, 0, true));
			reachForItem(true);
		}
		break;
	case 5:
		if (look) {
			say(10, flags[kTakenIronHook] ? 1 + _random.getRandomBit() : 0);
		} else {
			say(11, 0);
			if (!flags[kSeenShutter])
				say(11, 1);
			flags[kSeenShutter] = 1;
		}
		break;
	case 6:
		if (look) {
			say(14, _random.getRandomBit());
		} else {
			say(15, flags[kSeenScaffold] ? MIN<int>(flags[kChapter6Phase], 2) : 0);
			flags[kSeenScaffold] = 1;
		}
		break;
	case 7:
		if (look) {
			say(21, flags[kSeenAlleyEnd] ? _random.getRandomBit() : 0);
			flags[kSeenAlleyEnd] = 1;
		} else {
			say(22, flags[kTriedAlleyEnd] % 3);
			flags[kTriedAlleyEnd] = flags[kTriedAlleyEnd] % 3 + 1;
		}
		break;
	}
}

void RunawayEngine::ringDoorbell() {
	byte *flags = _state.flags;
	const bool first = !flags[kMetJonah];
	const bool hadJob = flags[kNeedsScript];
	if (first)
		say(8, 0);
	walkTo(1032, 556, 1);
	animate(9, 0, 20);
	if (first)
		playMovie("DATAVD09.000");
	const Common::Point alley = _camera;
	const Common::Point door = _state.position;
	_camera = Common::Point(0, 820);
	_state.position = Common::Point(899, 1489);
	_state.facing = 5;
	_npcFrame = 27;
	animate(11, 0, 7);
	animate(13, 0, 33);
	if (first) {
		flags[kMetJonah] = 1;
		say(91, 10, true);
		say(90, 14);
		say(91, 14, true);
	} else {
		say(91, 20 + _random.getRandomNumber(9), true);
	}
	talkToJonah();
	animate(13, 33, 52);
	_camera = alley;
	_npcFrame = 0;
	_state.position = door;
	_state.facing = 4;
	if (flags[kNeedsScript] && !hadJob)
		say(94, 24);
}

void RunawayEngine::talkToJonah() {
	byte *flags = _state.flags;
	bool askedJob = false;
	uint smallTalk = 0;
	while (running()) {
		Common::Array<Choice> options;
		if (smallTalk <= 10)
			options.push_back({92, smallTalk});
		if (!flags[kAskedChicken])
			options.push_back({92, 15});
		else
			options.push_back({92, flags[kGotScript] ? 19U : flags[kKnowsWinner] ? 18U : 17U});
		if (!flags[kAskedActing])
			options.push_back({94, 0});
		else if (!flags[kImitatedBrian])
			options.push_back({94, 5});
		else if (flags[kChapter6Phase] == 2) {
			if (!flags[kNeedsScript])
				options.push_back({94, 20});
			else if (flags[kGotScript])
				options.push_back({94, 42});
			else {
				options.push_back({94, askedJob ? 40U : 30U});
				options.push_back({94, 60});
			}
		}
		if (!flags[kAskedHunger])
			options.push_back({94, 45});
		options.push_back({94, 47});
		options.push_back({94, 49});
		options.push_back({94, 70});
		const int answer = choose(options);
		if (answer < 0) {
			say(98, 0);
			say(99, _random.getRandomNumber(3), true);
			break;
		}
		const Choice &choice = options[answer];
		const uint topic = choice.variant;
		if (choice.row == 92) {
			if (topic <= 10)
				smallTalk += 5;
			if (topic == 5) {
				say(93, 1, true);
				say(93, 2, true);
			} else {
				say(93, topic, true);
				if (topic == 15) {
					say(93, 16, true);
					flags[kAskedChicken] = 1;
				}
			}
			continue;
		}
		if (topic == 70) {
			say(95, 70 + _random.getRandomNumber(9), true);
			break;
		}
		_npcFrame = topic == 5 ? 52 : topic == 20 ? 81 : 27;
		say(95, topic == 60 ? 22 : topic, true);
		switch (topic) {
		case 0:
			say(94, 1);
			say(95, 1, true);
			flags[kAskedActing] = 1;
			break;
		case 5:
			for (uint i = 6; i <= 11; ++i) {
				say(94, i);
				say(95, i, true);
			}
			flags[kImitatedBrian] = 1;
			break;
		case 20:
			say(94, 21);
			say(95, 21, true);
			say(95, 22, true);
			say(94, 23);
			say(95, 23, true);
			flags[kNeedsScript] = 1;
			break;
		case 30:
			say(94, 31);
			say(95, 31, true);
			say(94, 32);
			say(95, 32, true);
			say(94, 33);
			askedJob = true;
			break;
		case 40:
			say(95, 41, true);
			break;
		case 45:
			say(94, 46);
			say(95, 46, true);
			flags[kAskedHunger] = 1;
			break;
		case 60:
			say(94, 61);
			break;
		}
		_npcFrame = 27;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
