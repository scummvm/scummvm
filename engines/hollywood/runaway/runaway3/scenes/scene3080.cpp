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

// The conversation uses two views of the cabin and the C15 dialogue bank.
const Room kScene3080 = {kBennett, 1280, 1440, 9, "RESOURCE.C08", 0, 0, 0};

void RunawayEngine::drawBennett() {
	if (_camera.y) {
		if (_state.flags[kTakenGloves])
			drawAnimation(7, 0);
		if (_animation == 8)
			drawAnimation(8, _frame + (_speaking && _frame == 41 ? mouthFrame() : 0));
		else
			drawAnimation(4, _npcFrame + (_speaking ? mouthFrame() : 0));
	} else {
		const uint frame = _animation == 5 ? _frame : _speaking ? mouthFrame() : 0;
		drawAnimation(5, frame);
		drawAnimation(6, frame);
	}
}

void RunawayEngine::talkToBennett() {
	enter(kBennett, Common::Point(), 0);
	byte *flags = _state.flags;
	if (!flags[kCabinStairs])
		flags[kSeenArmchair] = 0;
	flags[kCabinStairs] = 1;
	_npcFrame = 34;
	const uint greeting = flags[kBennettGreeting] < 2 ? flags[kBennettGreeting]++ : _random.getRandomBit();
	say(91, greeting ? 11 : 1, true);
	if (flags[kSeenCoffeeMaker] && !flags[kOfferedCoffee]) {
		say(90, 20);
		say(91, 20, true);
		say(90, 21);
		say(91, 21, true);
		say(90, 22);
		flags[kOfferedCoffee] = 1;
	}

	Common::Array<Choice> topics;
	topics.push_back(Choice(92, 0));
	topics.push_back(Choice(92, 1));
	// Either padlock is enough to ask for the keys. The envelope topic
	// replaces the question about Brian once Gina identifies the hairs.
	if (!flags[kAskedForKeys] && (flags[kSeenPadlock] || flags[kSeenWellLock]))
		topics.push_back(Choice(92, flags[kSeenPadlock] ? 2 : 3));
	else if (flags[kAskedForKeys] && !flags[kTakenCabinKeys])
		topics.push_back(Choice(92, 4));
	else if (flags[kOpenedEnvelope])
		topics.push_back(Choice(92, 6));
	else
		topics.push_back(Choice(92, 7));
	topics.push_back(Choice(92, 8));
	topics.push_back(Choice(92, flags[kBennettGoodbye] && _random.getRandomBit() ? 10 : 9));

	const bool knowsPalmer = flags[kAskedAboutGabbo];
	while (running() && !topics.empty()) {
		const int topic = chooseTopic(topics);
		switch (topic) {
		case 2:
		case 3:
			say(92, 20);
			say(93, 20, true);
			animate(5, 74, 87);
			say(93, 21, true);
			animate(5, 51, 72);
			animate(8, 0, 40);
			_animation = 8;
			_frame = 41;
			say(92, 21);
			animate(8, 60, 85);
			enterChapter3(3061);
			return;
		case 4:
			say(93, 4, true);
			say(92, 5);
			say(93, 5, true);
			break;
		case 6:
			removeItem(kEnvelope);
			say(93, 40, true);
			say(92, 40);
			say(93, 41, true);
			say(92, 41);
			playMovie("DATAVC03.000");
			flags[kBennettAway] = 1;
			enterCabin(3158);
			return;
		case 9:
		case 10:
			say(93, 9, true);
			flags[kBennettGoodbye] = 1;
			animate(5, 74, 87);
			enterCabin(3156);
			return;
		default:
			if (topic >= 0 && askBennett(topic, knowsPalmer))
				break;
			if (_random.getRandomBit())
				say(98, 0);
			else
				say(92, 9);
			enterCabin(3156);
			return;
		}
	}
	enterCabin(3156);
}

bool RunawayEngine::askBennett(uint topic, bool knowsPalmer) {
	byte *flags = _state.flags;
	Common::Array<Choice> questions;
	switch (topic) {
	case 0:
		questions.push_back(Choice(94, 0));
		questions.push_back(Choice(94, flags[kChapmanHistory] ? 12 : 10));
		if (!flags[kVisitedShed] || flags[kAskedAboutCleaning] == 1)
			questions.push_back(Choice(94, 13));
		else
			questions.push_back(Choice(94, flags[kAskedAboutCleaning] == 2 && _random.getRandomBit() ? 13 : 14));
		questions.push_back(Choice(94, 18));
		break;
	case 1:
		questions.push_back(Choice(94, 20));
		questions.push_back(Choice(94, 21));
		questions.push_back(Choice(94, 25));
		questions.push_back(Choice(94, 28));
		break;
	case 7:
		questions.push_back(Choice(94, 50));
		questions.push_back(Choice(94, 52));
		questions.push_back(Choice(94, 53));
		if (knowsPalmer)
			questions.push_back(Choice(94, 54));
		questions.push_back(Choice(94, 55));
		questions.push_back(Choice(94, 43));
		break;
	case 8:
		if (!flags[kAskedAboutGabbo])
			questions.push_back(Choice(94, 30));
		else {
			questions.push_back(Choice(94, 37));
			questions.push_back(Choice(94, 38));
			questions.push_back(Choice(94, 40));
			questions.push_back(Choice(94, 41));
		}
		questions.push_back(Choice(94, 42));
		questions.push_back(Choice(94, 43));
		break;
	}

	while (running() && !questions.empty()) {
		const int question = chooseTopic(questions);
		if (question < 0)
			return false;
		if (question == 28 || (question == 43 && topic == 7))
			return true;
		switch (question) {
		case 0:
		case 1:
		case 2:
		case 3:
			say(95, question, true);
			questions.insert_at(0, Choice(94, question + 1));
			if (!question)
				flags[kAskedAboutFishing] = 1;
			if (question == 2)
				flags[kKnowsKeySource] = 1;
			break;
		case 10:
			say(95, 10, true);
			say(95, 11, true);
			flags[kChapmanHistory] = 1;
			break;
		case 12:
			if (flags[kChapmanHistory] == 1)
				say(95, 12, true);
			else
				say(95, _random.getRandomNumber(99) < 30 ? 10 : 11 + _random.getRandomBit(), true);
			flags[kChapmanHistory] = 2;
			break;
		case 13:
			say(95, 13, true);
			if (flags[kAskedAboutCleaning] == 1)
				flags[kAskedAboutCleaning] = 2;
			break;
		case 14:
			for (uint i = 14; i <= 16; ++i)
				say(95, i, true);
			say(94, 17);
			say(95, 17, true);
			if (!flags[kAskedAboutCleaning])
				flags[kAskedAboutCleaning] = 1;
			break;
		case 18:
		case 43:
			say(95, question, true);
			return true;
		case 21:
			if (flags[kAskedAboutClues]) {
				say(95, 24, true);
			} else {
				say(95, 21, true);
				say(94, 22);
				say(95, 22, true);
				say(94, 23);
				say(95, 23, true);
				flags[kAskedAboutClues] = 1;
			}
			break;
		case 25:
			flags[kKnowsKeySource] = 1;
			if (!flags[kAskedAboutFBI] || !_random.getRandomNumber(3)) {
				say(95, 25, true);
				say(95, 26, true);
				say(95, 27, true);
				flags[kAskedAboutFBI] = 1;
			} else {
				say(95, 26, true);
			}
			break;
		case 30:
			say(95, 31, true);
			say(95, 32, true);
			playMovieRange("DATAVC10.000", 1, 516);
			say(94, 35);
			say(95, 33, true);
			questions.insert_at(0, Choice(94, 41));
			questions.insert_at(0, Choice(94, 40));
			questions.insert_at(0, Choice(94, 38));
			flags[kAskedAboutGabbo] = 1;
			break;
		case 37:
			say(95, 32, true);
			playMovieRange("DATAVC10.000", 1, 516);
			break;
		case 38:
			say(95, 34, true);
			break;
		case 50:
		case 53:
			say(95, question, true);
			if (question == 50) {
				say(94, 51);
				say(95, 51, true);
			}
			// Either answer reopens the Palmer question in its original slot.
			for (uint i = 0; i < questions.size(); ++i) {
				if (questions[i].variant == 54)
					break;
				if (questions[i].variant == 55 || questions[i].variant == 43) {
					questions.insert_at(i, Choice(94, 54));
					break;
				}
			}
			break;
		default:
			say(95, question, true);
			break;
		}
	}
	return true;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
