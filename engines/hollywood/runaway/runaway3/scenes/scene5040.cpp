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
		startCampSound();
		walkTo(1577, 590, 3);
	}
}

void RunawayEngine::startCampSound() {
	if (!_campSound || _campSound == 54 || _campSound == 56)
		_campSound = _random.getRandomBit() ? 50 : 54;
	_audio.play(soundBank(), _campSound++, Audio::Mixer::kSFXSoundType, _ambientVoice, 77);
	_npcFrame = 67 + _random.getRandomNumber(4);
	_campWait = 2 + _random.getRandomNumber(7);
}

void RunawayEngine::advanceOConnor() {
	// O'Connor stops when the colonel comes within 250 pixels of him.
	const int x = _state.position.x - 643;
	const int y = _state.position.y - 602;
	const bool near = x * x + y * y < 250 * 250;
	if (_animation == 10 || (_speaking && _npc) || _playerFrame >= 94) {
		_ambientVoice.stop();
		_npcFrame = 56;
		return;
	}
	switch (_npcFrame) {
	case 56:
		if (_random.getRandomNumber(99) < 30)
			_npcFrame = 110;
		else if (!near && _random.getRandomNumber(99) < 30)
			_npcFrame = 57;
		break;
	case 66:
	case 87:
		startCampSound();
		break;
	case 67:
	case 68:
	case 69:
	case 70:
	case 71:
		if (near) {
			_ambientVoice.stop();
			_npcFrame = 88;
		} else if (!_ambientVoice.isPlaying()) {
			_audio.play(soundBank(), 56, Audio::Mixer::kSFXSoundType, _ambientVoice, 102);
			_npcFrame = 73;
		} else if (!--_campWait) {
			_npcFrame = 67 + (_npcFrame - 67 + 1 + _random.getRandomNumber(3)) % 5;
			_campWait = 2 + _random.getRandomNumber(7);
		}
		break;
	case 82:
		_npcFrame = near ? 176 : 83;
		break;
	case 94:
	case 132:
	case 181:
		_npcFrame = 56;
		break;
	default:
		++_npcFrame;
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
	else if (_playerFrame >= 94 && _playerFrame <= 103)
		drawAnimation(8, MIN<uint>(102, 96 + _playerFrame - 94));
	else
		drawAnimation(8, _speaking && _npc ? 134 + mouthFrame() : _npcFrame);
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
		if (spot == 1) {
			if (stone)
				say(3, 0);
			else
				inventoryLine(50, 26);
		} else if (spot == 6) {
			if (item == kTrantonite)
				inventoryLine(50, 0);
			else if (stone)
				inventoryLine(50, 36);
			else if (item == kCoconut)
				say(20, 0);
			else if (item == kGrenade && !flags[kGrenadeUSB])
				say(29, 0);
			else if (item == kGrenade)
				inventoryLine(16, 0);
			else
				inventoryLine(50, _random.getRandomBit() ? 3 : 35);
		} else if (stone) {
			say(spot == 3 ? 15 : 19, 0);
		} else if (item == kCoconut && spot == 3) {
			inventoryLine(50, 35);
		} else if (item == kCoconut || (item == kCigar && spot == 5)) {
			say(20, 0);
		} else if (item == kGlue) {
			inventoryLine(13, _random.getRandomBit());
		} else if (item == kGrenade) {
			inventoryLine(16, _random.getRandomBit());
		} else if (item == kBeltGun || item == kBootGun) {
			inventoryLine(14, _random.getRandomBit());
		} else if (item == kArmyMachete || item == kKnife) {
			if (_random.getRandomBit())
				say(39, 0);
			else
				inventoryLine(50, 3);
		} else if (_restoredContent) {
			// The three consecutive 25% tests in the cigar action use the same threshold.
			refuse();
		} else {
			inventoryLine(50, _random.getRandomNumber(3) ? 3 : 0);
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, flags[kSeenTent] && _random.getRandomNumber(3));
			flags[kSeenTent] = 1;
		} else {
			walkTo(1419, 545, 7);
			enter(kTent, Common::Point(62, 606), 3);
			walkTo(140, 606, 3);
		}
		break;
	case 2:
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
			walkTo(729, 624, 7);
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
			inventoryLine(50, _random.getRandomBit() ? 15 : 30);
		} else if (look) {
			if (flags[kGaveCoconut])
				say(6, 3);
			else if (flags[kOfferedStone])
				say(6, flags[kCoconutState] < 3 ? 2 : 1);
			else {
				say(6, flags[kSeenOConnor] && _random.getRandomBit());
				flags[kSeenOConnor] = 1;
			}
		} else {
			walkTo(729, 624, 7);
			talkToOConnor();
		}
		break;
	case 3:
		if (!look) {
			say(14, flags[kTriedHummer] && _random.getRandomBit());
			flags[kTriedHummer] = 1;
		} else if (!hasItem(kCoconut) && !flags[kGaveCoconut]) {
			say(13, 0);
		} else {
			say(13, flags[kSeenHummer] && _random.getRandomBit() ? 2 * _random.getRandomBit() : 1);
			flags[kSeenHummer] = 1;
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
	walkTo(729, 624, 7);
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
	bool orders = flags[kAskedOrders] == 1 || (flags[kAskedOrders] && _random.getRandomBit());
	const bool repeat = flags[kMissionTopic] == ARRAYSIZE(mission);
	// The Windows dialogue table writes the alternate intelligence reply
	// into the mission report slot. Keep it with its own question when restoring.
	const bool intelligenceReply = flags[kAskedIntelligence] == 2 && _random.getRandomBit();
	uint next = repeat ? 1 : flags[kMissionTopic];
	while (running()) {
		Common::Array<Choice> options;
		if (!flags[kAskedMission]) {
			const uint question = orders ? 2 : 0;
			if (!asked[question])
				options.push_back({92, question});
		} else if (!flags[kAskedGlue]) {
			options.push_back({92, 3});
		} else if (flags[kGaveCoconut]) {
			if (!asked[10])
				options.push_back({92, 10});
		} else if (!asked[5] && !asked[8]) {
			options.push_back({92, flags[kAskedSupplies] ? 8u : 5u});
		}
		if (next < ARRAYSIZE(mission))
			options.push_back({92, mission[next]});
		if (flags[kSeenCamp] && !asked[30] && !asked[32])
			options.push_back({92, flags[kAskedIntelligence] ? 32u : 30u});
		options.push_back({92, 40});
		const int answer = options.size() == 1 ? -1 : choose(options, false, false);
		const uint topic = answer < 0 ? 40 : options[answer].variant;
		if (topic == 40)
			break;
		say(92, topic);
		asked[topic] = true;
		uint response = topic;
		if (topic == 8)
			response = 6;
		else if (intelligenceReply && topic == (_restoredContent ? 32U : 22U))
			response = 31;
		else if (topic == 22 && repeat)
			response = 24;
		else if (_restoredContent && topic == 0 && flags[kAskedOrders])
			response = 1;
		say(93, response, true);
		if (topic == 0 || topic == 2) {
			orders = true;
			if (topic == 2)
				flags[kAskedOrders] = 2;
			else if (!flags[kAskedOrders])
				flags[kAskedOrders] = 1;
		} else if (topic == 3) {
			playPlayerFrames(94, 103);
			flags[kAskedGlue] = 1;
			take(kGlue, lineId(92, 4));
			flags[kSeenCamp] = 1;
			return;
		} else if (topic == 5 || topic == 8) {
			flags[kAskedSupplies] = 1;
			if (topic == 5) {
				say(93, 6, true);
				say(93, 7, true);
			}
		} else if (topic == 10) {
			say(92, 11);
		} else if (topic == 30 || topic == 32) {
			flags[kAskedIntelligence] = topic == 30 ? 1 : 2;
			if (topic == 30)
				say(93, 31, true);
		} else {
			if (topic == 22 && !repeat) {
				say(92, 23);
				say(93, 23, true);
				say(92, 24);
				say(93, 24, true);
			}
			if (topic == 26)
				flags[kAskedMission] = 1;
			++next;
			if (!repeat)
				flags[kMissionTopic] = next;
		}
		if ((topic == 5 || topic == 8 || topic == 10 || topic == 30 || topic == 32) && !askOConnor(topic))
			break;
	}
	say(92, 40);
	say(93, 40 + _random.getRandomBit(), true);
	flags[kSeenCamp] = 1;
}

bool RunawayEngine::askOConnor(uint topic) {
	Common::Array<Choice> options;
	if (topic == 10)
		options = {{94, 0}, {94, 1}, {94, 2}, {94, 4}, {94, 5}, {94, 6}};
	else if (topic >= 30)
		options = {{94, 10}, {94, 12}, {94, 13}};
	else
		options = {{94, 20}, {94, 21}, {94, 22}};
	while (running() && options.size() > 1) {
		const int choice = choose(options);
		if (choice < 0)
			return false;
		const uint variant = options[choice].variant;
		if (variant == 6 || variant == 13 || variant == 22)
			return true;
		say(95, variant, true);
		if (variant == 2) {
			say(94, 3);
			return true;
		}
		if (variant == 10)
			options[choice].variant = 11;
		else
			options.remove_at(choice);
	}
	if (running())
		say(94, options[0].variant);
	return true;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
