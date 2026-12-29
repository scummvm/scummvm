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

const Room kScene2070 = {kGabbo, 1280, 720, 9, "RESOURCE.B07", 2, 0, 0};

void RunawayEngine::advanceGabbo() {
	if (_npcFrame < 33)
		++_npcFrame;
	if (!_gabboDelay || --_gabboDelay)
		return;

	// Bias the cut towards the speaker, alternating with the wide shot.
	byte angle;
	do {
		const uint roll = _random.getRandomNumber(99);
		if (_speaking)
			angle = roll < 60 ? (_npc ? 2 : 1) : roll < 90 ? 0 : (_npc ? 1 : 2);
		else
			angle = roll < 50 ? 0 : roll < 75 ? 1 : 2;
	} while (angle == _gabboView);
	if (!loadBackground(kScene2070, angle)) {
		fail("Cannot load Gabbo's room");
		return;
	}
	_gabboView = angle;
	_gabboDelay = _random.getRandomNumberRng(15, 24);
}

void RunawayEngine::drawGabbo() {
	// Each camera angle has its own pair of actor tracks.
	if (_animation == 3 || _animation == 5) {
		drawAnimation(_animation, _frame);
		drawAnimation(_animation + 1, _animation == 3 ? 33 : 0);
	} else if (_gabboView == 0) {
		drawAnimation(3, _speaking && !_npc ? mouthFrame() : 0);
		drawAnimation(4, 33 + (_speaking && _npc ? mouthFrame() : 0));
	} else if (_gabboView == 1) {
		drawAnimation(5, _speaking && !_npc ? mouthFrame() : 0);
		drawAnimation(6, 0);
	} else {
		drawAnimation(7, _animation == 7 ? _frame : 0);
		drawAnimation(8, _npcFrame + (_npcFrame == 33 && _speaking && _npc ? mouthFrame() : 0));
	}
}

void RunawayEngine::gabboIntroduction() {
	playMovie("DATAVB28.000");
	_npcFrame = 33;
	say(0, 32);
	say(0, 33, true);
	say(0, 34);
	say(0, 42, true);
	say(0, 43, true);
	say(0, 44);
	say(0, 45, true);
	say(0, 46);
	playMovie("DATAVB31.000");
	say(0, 80);
	say(0, 81, true);
	_gabboDelay = 1;
	say(0, 82);
	say(0, 83, true);
	gabboDialogue();
}

void RunawayEngine::gabboReply(uint topic) {
	byte &state = _state.flags[kGabboState];
	if (topic == 35) {
		say(11, state == kAskedEscapeCount && _random.getRandomNumber(99) >= 25 ? 36 : 35, true);
		// Only the first hospital chapter sets the flag and adds Gabbo's afterthought.
		if (_state.flags[kHospitalPhase] == kFirstVisit) {
			state = kAskedEscapeCount;
			if (!_random.getRandomNumber(2))
				say(11, 37, true);
		}
	} else {
		say(11, topic, true);
		if (topic == 60)
			say(11, 61, true);
	}
}

bool RunawayEngine::gabboReturnDialogue() {
	byte *flags = _state.flags;
	Common::Array<Choice> topics;
	if (flags[kHospitalPhase] == kPlanningEscape) {
		topics = {{20, 15}, {20, 16}, {20, 17}, {20, 21}};
	} else {
		if (!flags[kGabboReturn]) {
			say(30, 0);
			say(31, 0, true);
			say(30, 1);
			flags[kGabboReturn] = 1;
		}
		topics.push_back({30, 10});
		topics.push_back({30, flags[kKnowsPill] ? 14u : flags[kAskedAboutPill] ? 13u : 12u});
		topics.push_back({10, 30 + 5 * _random.getRandomNumber(5)});
	}
	topics.push_back({10, _random.getRandomBit() ? 60u : 65u});
	while (running() && !topics.empty()) {
		const int choice = choose(topics);
		if (choice < 0)
			return false;
		const Choice topic = topics.remove_at(choice);
		const uint variant = topic.variant;
		if (topic.row == 10) {
			gabboReply(variant);
			if (variant >= 60)
				break;
		} else if (topic.row == 30) {
			if (variant == 10) {
				const uint answer = _random.getRandomBit();
				say(31, 10 + answer, true);
				if (choose({{30, 20 + answer}, {30, 22 + answer}}) < 0)
					return false;
			} else {
				say(31, variant, true);
				flags[kAskedAboutPill] = 1;
			}
		} else if (variant == 15) {
			Common::Array<Choice> tattoo = {{20, flags[kAskedPen] ? 32u : 30u},
				{20, hasItem(kPen) ? 40u : 33u}, {20, 41}};
			while (running() && !tattoo.empty()) {
				const int next = choose(tattoo);
				if (next < 0)
					return false;
				const uint offer = tattoo.remove_at(next).variant;
				say(21, offer == 32 ? 31 : offer, true);
				if (offer == 41)
					break;
				if (offer == 33) {
					say(20, 34);
					say(21, 34, true);
					take(kPen, lineId(20, 35));
					tattoo.insert_at(0, {20, 40});
				} else if (offer == 30 || offer == 32) {
					flags[kAskedPen] = 1;
					if (offer == 30) {
						say(20, 31);
						say(21, 31, true);
					}
					const int bribe = choose({{20, 50}, {20, 52}, {20, 54}, {20, 55}, {20, 56}, {20, 57}, {20, 60}});
					if (bribe < 0)
						return false;
					static const byte replies[] = {50, 52, 54, 55, 56, 57, 60};
					say(21, replies[bribe], true);
					if (bribe == 5) {
						say(20, 58);
						say(21, 58, true);
						say(20, 59);
					} else if (bribe == 0 || bribe == 4) {
						say(20, 51);
					} else if (bribe == 1 || bribe == 3) {
						say(20, 53);
					}
				}
			}
		} else if (variant == 17) {
			say(21, 17, true);
			if (!flags[kAskedAboutKurgan]) {
				say(21, 18, true);
				say(21, 19, true);
			} else {
				say(21, 20, true);
			}
			flags[kAskedAboutKurgan] = 1;
		} else if (variant == 21) {
			say(21, flags[kAskedAboutEscape] ? 23 : 21, true);
			if (!flags[kAskedAboutEscape])
				say(21, 22, true);
			flags[kAskedAboutEscape] = 1;
		} else {
			say(21, variant, true);
		}
	}
	return true;
}

void RunawayEngine::gabboDialogue() {
	const bool first = !_state.flags[kHospitalPhase] && !_state.flags[kGabboState];
	bool cancelled = false;
	Common::Array<Choice> options;
	if (_state.flags[kHospitalPhase]) {
		cancelled = !gabboReturnDialogue();
	} else {
		options.push_back({10, _state.flags[kCasinoUnlocked] ? 1u : 0u});
		if (!_state.flags[kCasinoUnlocked])
			options.push_back({10, 10});
		if (_state.flags[kCasinoHatch])
			options.push_back({10, 20});
		// In the demo Gabbo never gives Brian the casino chips (topic 30).
		options.push_back({10, 30 + 5 * _random.getRandomNumberRng(_demo ? 1 : 0, 5)});
		options.push_back({10, _random.getRandomBit() ? 60u : 65u});
	}
	while (running() && !options.empty()) {
		const int choice = choose(options);
		if (choice < 0) {
			cancelled = true;
			break;
		}
		const uint topic = options.remove_at(choice).variant;
		if (_demo && topic == 0) {
			// Keep Gabbo's demo reply when asked for the whole escape plan.
			say(50, 7, true);
			break;
		}
		gabboReply(topic);
		if (topic <= 1) {
			if (!topic)
				say(11, 1, true);
			say(11, _state.flags[kCasinoHatch] ? 3 : 2, true);
			say(11, 4, true);
			say(11, 5, true);
		} else if (topic == 10) {
			_state.flags[kAskedGabboHatch] = 1;
			say(11, 11, true);
			say(11, 12, true);
		} else if (topic >= 60) {
			break;
		}
	}
	if (first) {
		say(0, 91);
		say(0, 92, true);
		const int choice = choose({{0, 93}, {0, 96}});
		if (choice < 0) {
			say(0, 96);
		} else if (choice == 0) {
			say(0, 94);
			playMovie("DATAVB29.000");
			say(0, 95, true);
		}
	} else if (cancelled) {
		const uint variant = 70 + _random.getRandomBit();
		say(10, variant);
		say(11, variant, true);
	}
	if (!_state.flags[kGabboState])
		_state.flags[kGabboState] = kMetGabbo;
	_gabboDelay = 0;
	_gabboView = 2;
	if (running() && !loadBackground(kScene2070, 1)) {
		fail("Cannot load Gabbo's room");
		return;
	}
	animate(5, 91, 116);
	enter(kCorridor, Common::Point(127, 587), 3);
	animate(17, 0, 13, 18);
	if (first)
		say(0, 0);
}

void RunawayEngine::talkToGabbo() {
	walkTo(127, 587, 7);
	animate(15, 0, 29, 16);
	enter(kGabbo, Common::Point(), 0);
	animate(7, 117, 124);
	// The first visit has its own introduction in the demo.
	if (!_demo || (_restoredContent && _state.flags[kGabboState])) {
		_npcFrame = 33;
		_gabboDelay = 1;
		say(0, 89 + _random.getRandomBit());
		gabboDialogue();
		return;
	}
	say(50, 0);
	while (running() && _npcFrame < 33 && !poll(false))
		tick();
	_npcFrame = 33;
	if (!_state.flags[kGabboState] || !_random.getRandomNumber(3)) {
		say(50, 1, true);
		say(50, 2);
		say(50, 3, true);
		say(50, 5, true);
		say(50, 6);
	} else {
		say(50, 7, true);
	}
	const uint angle = _random.getRandomNumber(1);
	if (running() && !loadBackground(kScene2070, angle)) {
		fail("Cannot load Gabbo's room");
		return;
	}
	animate(3 + 2 * angle, 91, 116);
	enter(kCorridor, Common::Point(127, 587), 3);
	animate(17, 0, 13, 18);
	if (!_state.flags[kGabboState])
		say(0, 0);
	_state.flags[kGabboState] = kMetGabbo;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
