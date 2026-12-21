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
	drawAnimation(5, _speaking && _npc ? mouthFrame() : 0);
	drawAnimation(4, _speaking && !_npc ? mouthFrame() : 0);
}

void RunawayEngine::talkToPalmer() {
	enter(kPalmer, Common::Point(), 0);
	byte *flags = _state.flags;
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

} // End of namespace Runaway3
} // End of namespace Hollywood
