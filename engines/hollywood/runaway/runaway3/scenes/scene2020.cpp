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

const Room kScene2020 = {kCorridor, 2048, 720, 50, "RESOURCE.B02", 0, 1, 3};

void RunawayEngine::drawCorridor() {
	if (_companion != 5 && _companion != 7)
		drawAnimation(5, 0);
	if (_companion != 9)
		drawAnimation(9, 0);
	drawAnimation(19, 0);
	drawAnimation(48, 0);
	drawAnimation(12, _speaking && _npc ? 145 + mouthFrame() : 0);
	drawActor();
}

void RunawayEngine::corridorAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	if (item) {
		if (item == kFunnel)
			speak((spot == 5 ? 280000 : 279000) + 10 * _random.getRandomNumber(1));
		else
			refuse();
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			say(2, _random.getRandomNumber(2));
		else
			talkToGabbo();
		break;
	case 2:
		if (look) {
			say(4, _random.getRandomNumber(1));
			break;
		}
		walkTo(324, 520, 7);
		animate(4, 0, 22, 5);
		if (!_state.flags[kEnteredBedroom]) {
			_state.flags[kEnteredBedroom] = 1;
			enter(kBedroom, Common::Point(523, 535), 7);
			playMovie("DATAVB04.000");
			animate(12);
			take(kFlower, lineId(90, 4));
			say(90, 5);
			say(91, 5, true);
		} else {
			enter(kBedroom, Common::Point(727, 1262), 4);
			animate(8);
		}
		break;
	case 3:
	case 16:
		// The recreation room is excluded from the demo.
		say(6, 0);
		break;
	case 4:
		if (!look)
			walkTo(798, 496, 1);
		say(look ? 8 : 7, 10);
		break;
	case 5:
		if (look)
			say(9, 1 + _random.getRandomNumber(2));
		else
			talkToErnie();
		break;
	case 8:
	case 11:
		if (look)
			speak(270000 + _random.getRandomNumber(4) * 10);
		else
			say(21, 0);
		break;
	case 10:
		if (look) {
			walkTo(1081, 546, 1);
			enter(kPhotos, Common::Point(), 0);
			if (!_state.flags[kSeenPhotos]) {
				_state.flags[kSeenPhotos] = 1;
				say(0, 0);
			}
		} else {
			say(24, 2 + _random.getRandomNumber(1));
		}
		break;
	case 12:
		say(look ? 28 : 29, look ? 2 + _random.getRandomNumber(1) : _random.getRandomNumber(2));
		break;
	case 13:
		if (look) {
			say(30, _random.getRandomNumber(2));
		} else {
			walkTo(1727, 469, 0);
			if (!_state.flags[kTriedKeypad])
				say(31, 0);
			animate(45);
			say(31, _state.flags[kTriedKeypad] ? 1 + _random.getRandomNumber(2) : 1, true);
			_state.flags[kTriedKeypad] = 1;
		}
		break;
	case 14:
		say(look ? 32 : 33, look ? 0 : 1);
		break;
	case 15:
		say(look ? 34 : 35, look ? _random.getRandomNumber(2) : 2);
		break;
	case 17:
		say(look ? 17 : 18, look ? 10 + _random.getRandomNumber(1) : 10);
		break;
	default:
		refuse();
	}
}

void RunawayEngine::talkToErnie() {
	walkTo(1581, 522, 7);
	say(80, 0);
	say(81, _state.flags[kMetErnie] ? 5 : 3, true);
	_state.flags[kMetErnie] = 1;
	while (running()) {
		const Common::Array<Choice> options = {
			{82, 0}, {82, _state.flags[kAskedGame] ? 12u : 10u}, {82, 20},
			{82, _random.getRandomNumber(1) ? 32u : 30u}, {82, 40}
		};
		const int choice = choose(options);
		if (choice < 0)
			return;
		const uint variant = options[choice].variant;
		switch (variant) {
		case 0:
			say(83, 0, true);
			askAboutPatients();
			break;
		case 10:
			say(83, 10, true);
			say(83, 11, true);
			_state.flags[kAskedGame] = 1;
			break;
		case 12:
			say(83, 12 + _random.getRandomNumber(2), true);
			break;
		case 20:
			say(83, 20, true);
			say(82, 21);
			say(83, 21, true);
			break;
		case 30:
		case 32:
			say(83, variant, true);
			say(83, variant + 1, true);
			break;
		case 40:
			say(83, 40, true);
			return;
		default:
			say(83, variant, true);
		}
	}
}

void RunawayEngine::askAboutPatients() {
	int group = choose({{84, 0}, {84, 1}, {84, 2}});
	if (group < 0 || group == 2)
		return;
	say(85, 0, true);
	while (running()) {
		Common::Array<Choice> topics;
		if (group == 0) {
			topics.push_back({86, 0});
			for (uint i = 3; i <= 7; ++i)
				topics.push_back({86, i});
		} else {
			for (uint i = 20; i <= 28; ++i)
				topics.push_back({86, i});
		}
		topics.push_back({86, 8});
		const int choice = choose(topics);
		if (choice < 0)
			return;
		const uint variant = topics[choice].variant;
		say(87, variant == 0 ? 1 + _random.getRandomNumber(1) : variant, true);
		if (variant == 8)
			return;
		if (variant == 7 || variant == 28)
			group = 1 - group;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
