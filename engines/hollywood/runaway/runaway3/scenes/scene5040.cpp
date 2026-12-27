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

const Room kScene5040 = {kCamp, 2048, 720, 12, "RESOURCE.F04", 0, 1, 3};

void RunawayEngine::enterCamp() {
	if (!_state.flags[kSeenCamp]) {
		enter(kCamp, Common::Point(729, 624), 7);
		playMovie("DATAVD22.000");
		talkToOConnor();
	} else {
		enter(kCamp, Common::Point(1419, 545), 3);
		walkTo(1520, 603, 3);
	}
}

void RunawayEngine::drawCamp() {
	drawAnimation(9, (_time / kFrameTime) % 97);
	const bool behindHummer = _state.position.x <= 783 && _state.position.y <= 534;
	if (_animation == 11)
		drawAnimation(11, _frame);
	else if (behindHummer)
		drawActor();
	drawAnimation(7, 0, true);
	if (_animation == 10 && _frame < 175)
		drawAnimation(8, _frame);
	else if (_speaking && _npc)
		drawAnimation(8, 134 + mouthFrame());
	else
		drawAnimation(8, _busy ? 56 : 67 + (_time / 400) % 5);
	if (!behindHummer && _animation != 11)
		drawActor();
	drawAnimation(6, 0, true);
	drawAnimation(4, 0, true);
	drawAnimation(5, 0);
}

void RunawayEngine::campAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	const bool stone = item == kTrantonite || (item == kCoconut && flags[kCoconutState] >= 2);
	if (item && spot != 2) {
		if (stone) {
			if (spot == 6)
				inventoryLine(50, 36);
			else
				say(spot == 1 ? 3 : spot == 3 ? 15 : 19, 0);
		} else if (item == kCoconut && spot >= 4) {
			say(20, 0);
		} else if (item == kGrenade && spot == 6 && !flags[kGrenadeUSB]) {
			say(29, 0);
		} else if (item == kGlue) {
			inventoryLine(13, _random.getRandomBit());
		} else if (item == kArmyMachete || item == kKnife) {
			say(39, 0);
		} else {
			inventoryLine(50, 3);
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, _random.getRandomBit());
		} else {
			walkTo(1419, 545, 7);
			enter(kTent, Common::Point(140, 606), 3);
		}
		break;
	case 2:
		walkTo(729, 624, 7);
		if (item == kCoconut) {
			giveCoconut();
		} else if (item == kTrantonite) {
			if (!flags[kOfferedStone]) {
				say(8, 0);
				say(8, 1);
				say(8, 2);
				flags[kOfferedStone] = 1;
			} else {
				say(8, 3);
			}
		} else if (item == kCigar) {
			say(90, 10);
			say(42, 0);
			say(42, 1, true);
			say(42, 2);
			animate(10, 175, 185);
			removeItem(kCigar);
			playMovie("DATAVD29.000");
			say(42, 5);
			say(42, 6, true);
			walkTo(800, 690, 4);
			say(42, 7);
		} else if (item == kGrenade) {
			say(11, flags[kGrenadeUSB]);
			if (flags[kGrenadeUSB] && !flags[kTriedGrenade]) {
				say(11, 2);
				flags[kTriedGrenade] = 1;
			}
		} else if (item == kGlue) {
			say(12, 0);
		} else if (item) {
			inventoryLine(50, 15);
		} else if (look) {
			if (flags[kGaveCoconut])
				say(6, 3);
			else if (flags[kOfferedStone] && flags[kCoconutState] < 3)
				say(6, 2);
			else
				say(6, _random.getRandomBit());
		} else {
			talkToOConnor();
		}
		break;
	case 3:
		if (look) {
			say(13, flags[kSeenHummer] ? _random.getRandomNumber(2) : 0);
			flags[kSeenHummer] = 1;
		} else {
			say(14, _random.getRandomBit());
		}
		break;
	case 4:
	case 5: {
		const bool large = spot == 4;
		byte &seen = flags[large ? kSeenCoconuts : kSeenCigars];
		const bool taken = large ? (hasItem(kCoconut) || flags[kGaveCoconut]) : flags[kTakenCigar];
		if (look || !seen) {
			// O'Connor identifies the cigars during the briefing.
			const bool known = large ? taken : flags[kMissionTopic] >= 2;
			say(large ? 17 : 21, known && (seen < 2 || _random.getRandomBit()));
			seen = known ? 2 : 1;
		}
		if (look)
			break;
		if (taken) {
			if (large)
				inventoryLine(50, 0);
			else
				say(22, 2);
			break;
		}
		say(large ? 18 : 22, 0);
		walkTo(666, 518, 5);
		animate(11, large ? 1 : 33, large ? 28 : 62);
		take(large ? kCoconut : kCigar, lineId(large ? 18 : 22, 1));
		if (!large)
			flags[kTakenCigar] = 1;
		break;
	}
	case 6:
		if (look) {
			if (!flags[kSeenRuins]) {
				say(25, 0);
				say(25, 1);
				flags[kSeenRuins] = 1;
			} else {
				say(25, _random.getRandomBit() * 2);
			}
		} else {
			say(26, _random.getRandomBit());
		}
		break;
	}
}

void RunawayEngine::giveCoconut() {
	byte *flags = _state.flags;
	if (flags[kCoconutState] < 3) {
		say(9, flags[kCoconutState] == 2 ? 1 : 0);
		flags[kTriedCoconut] = 1;
		return;
	}
	say(9, 10);
	if (flags[kTriedCoconut])
		say(9, 11);
	say(90, 10);
	say(91, 10, true);
	for (uint i = 14; i <= 18; ++i)
		say(9, i, i % 2);
	animate(10, 153, 174);
	removeItem(kCoconut);
	flags[kGaveCoconut] = 1;
	for (uint i = 19; i <= 21; ++i)
		say(9, i, i % 2);
	walkTo(940, 660, 4);
	say(9, 22);
	say(6, 3);
}

void RunawayEngine::talkToOConnor() {
	byte *flags = _state.flags;
	if (!flags[kSeenCamp]) {
		for (uint i = 1; i <= 3; ++i) {
			say(90, i);
			say(91, i, true);
		}
		say(90, 4);
	}

	// Questions about the mission persist across conversations. O'Connor
	// reveals the glue when he explains how he fought off the monkeys.
	static const byte mission[] = {20, 21, 22, 25, 26, 27};
	bool asked[41] = {};
	while (running()) {
		Common::Array<Choice> options;
		if (!flags[kAskedMission]) {
			const uint orders = flags[kAskedOrders] ? 2 : 0;
			if (!asked[orders])
				options.push_back({92, orders});
		} else if (!flags[kAskedGlue]) {
			options.push_back({92, 3});
		} else if (flags[kGaveCoconut]) {
			if (!asked[10])
				options.push_back({92, 10});
		} else if (!asked[5] && !asked[8]) {
			options.push_back({92, flags[kAskedSupplies] ? 8u : 5u});
		}
		if (flags[kMissionTopic] < ARRAYSIZE(mission))
			options.push_back({92, mission[flags[kMissionTopic]]});
		if (flags[kSeenCamp] && !asked[30] && !asked[32])
			options.push_back({92, flags[kAskedIntelligence] ? 32u : 30u});
		options.push_back({92, 40});
		const int answer = choose(options);
		if (answer < 0) {
			say(92, 40);
			say(93, 40 + _random.getRandomBit(), true);
			break;
		}
		const uint topic = options[answer].variant;
		asked[topic] = true;
		if (topic == 40) {
			say(93, 40 + _random.getRandomBit(), true);
			break;
		}
		say(93, topic == 8 ? 6 : topic, true);
		if (topic == 0 || topic == 2) {
			flags[kAskedOrders] = topic == 0;
		} else if (topic == 3) {
			flags[kAskedGlue] = 1;
			take(kGlue, lineId(92, 4));
			break;
		} else if (topic == 5 || topic == 8) {
			flags[kAskedSupplies] = 1;
			if (topic == 5)
				say(93, 6, true);
			say(93, 7, true);
			askOConnor(topic);
		} else if (topic == 10) {
			say(92, 11);
			askOConnor(topic);
		} else if (topic == 30 || topic == 32) {
			flags[kAskedIntelligence] = 1;
			if (topic == 30)
				say(93, 31, true);
			askOConnor(topic);
		} else {
			if (topic == 22) {
				say(92, 23);
				say(93, 23, true);
				say(92, 24);
				say(93, 24, true);
			}
			if (topic == 26)
				flags[kAskedMission] = 1;
			++flags[kMissionTopic];
		}
	}
	flags[kSeenCamp] = 1;
}

void RunawayEngine::askOConnor(uint topic) {
	Common::Array<Choice> options;
	if (topic == 10)
		options = {{94, 0}, {94, 1}, {94, 2}, {94, 4}, {94, 5}, {94, 6}};
	else if (topic >= 30)
		options = {{94, 10}, {94, 12}, {94, 13}};
	else
		options = {{94, 20}, {94, 21}, {94, 22}};
	while (running() && !options.empty()) {
		const int choice = choose(options);
		if (choice < 0)
			return;
		const uint variant = options[choice].variant;
		if (variant == 6 || variant == 13 || variant == 22)
			return;
		say(95, variant, true);
		if (variant == 2) {
			say(94, 3);
			return;
		}
		if (variant == 10)
			options[choice].variant = 11;
		else
			options.remove_at(choice);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
