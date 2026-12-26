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

const Room kScene2150 = {kPalmer, 1280, 720, 9, "RESOURCE.B15", 0, 0, 0};

void RunawayEngine::drawPalmer() {
	if (_state.flags[kHospitalPhase] == kMedicated)
		drawAnimation(7, _speaking && _npc ? mouthFrame() : 0);
	else
		drawAnimation(5, _speaking && _npc ? mouthFrame() : 0);
	drawAnimation(4, _speaking && !_npc ? mouthFrame() : 0);
}

void RunawayEngine::talkToPalmer() {
	enter(kPalmer, Common::Point(), 0);
	byte *flags = _state.flags;
	if (flags[kHospitalPhase] == kMedicated) {
		palmerReturnDialogue();
		return;
	}
	say(90, flags[kMetPalmer]);
	say(91, flags[kMetPalmer], true);
	flags[kMetPalmer] = 1;
	Common::Array<Choice> topics = {{92, 0}, {92, 1}, {92, 3}, {92, flags[kCasinoUnlocked] ? 5u : 10u},
		{92, 20 + _random.getRandomBit()}};
	while (running()) {
		const int choice = choose(topics);
		if (choice < 0) {
			say(98, 0);
			say(99, 0, true);
			break;
		}
		const uint topic = topics.remove_at(choice).variant;
		say(93, topic, true);
		if (topic >= 20)
			break;
		if (topic == 1) {
			say(93, 2, true);
			continue;
		}
		Common::Array<Choice> options;
		switch (topic) {
		case 0: options = {{94, 0}, {94, 1}, {94, 2}}; break;
		case 3: options = {{94, 10}, {94, 11}, {94, 12}, {94, 13}}; break;
		case 5: options = {{94, 20}, {94, 21}, {94, 22}, {94, 23}, {94, 25}}; break;
		case 10: options = {{94, 30}, {94, 32}, {94, 33}}; break;
		}
		while (running() && !options.empty()) {
			int next = choose(options);
			if (next < 0)
				break;
			const uint variant = options.remove_at(next).variant;
			if (variant == 25 || variant == 33)
				break;
			if (variant == 23) {
				say(94, 24);
				say(95, 23, true);
				topics.clear();
				break;
			}
			say(95, variant, true);
			if (variant == 2 || variant == 13)
				break;
			if (variant == 12) {
				Common::Array<Choice> accident = {{96, 0}, {96, 1}, {96, 2}, {96, 4}};
				while (running() && !accident.empty()) {
					next = choose(accident);
					if (next < 0)
						break;
					const uint reply = accident.remove_at(next).variant;
					if (reply == 4)
						break;
					say(97, reply, true);
				}
			}
		}
		if (topics.empty())
			break;
	}
	enter(kRecreation, Common::Point(922, 505), 1);
	_palmerWindow = 48;
	_palmerFrame = 45;
}

void RunawayEngine::giveChips() {
	enter(kPalmer, Common::Point(), 0);
	for (uint i = 0; i <= 5; ++i)
		say(1, i, i % 2);
	playMovie("DATAVB27.000");
	if (running())
		startChapter5();
}

void RunawayEngine::palmerReturnDialogue() {
	byte *flags = _state.flags;
	if (!flags[kMetGuard])
		playMovie("DATAVB25.000");

	Common::Array<Choice> topics = {{82, 0}, {82, !flags[kKnowsPill] ? 10u : flags[kCanGiveChips] ? 30u : 20u},
		{82, flags[kAskedAboutErnie] ? 50u : 40u}, {82, 90}};
	while (running() && !topics.empty()) {
		int variant = chooseTopic(topics);
		if (variant < 0) {
			say(82, 90);
			variant = 90;
		}
		if (variant == 50) {
			byte &story = flags[kAskedElvis];
			say(83, 50 + (story < 4 ? story++ : _random.getRandomNumber(3)), true);
		} else {
			say(83, variant, true);
			if (variant == 20) {
				say(82, 21);
				say(83, 31, true);
				flags[kCanGiveChips] = 1;
			} else if (variant == 30) {
				if (flags[kAskedPayment])
					say(83, 31, true);
				flags[kAskedPayment] = 1;
			} else if (variant == 40) {
				say(82, 41);
				say(83, 41, true);
				flags[kAskedAboutErnie] = 1;
			} else if (variant == 90) {
				break;
			}
		}
	}
	enter(kRecreation, Common::Point(922, 505), 1);
	if (!flags[kMetGuard]) {
		flags[kMetGuard] = 1;
		say(0, 31);
		say(0, 32);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
