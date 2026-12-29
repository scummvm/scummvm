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

// Palmer remembers the first two times Brian asks each question.
// Store the two sets of topics in the existing dialogue flags.
enum PalmerTopic {
	kPalmerPayment = 1 << 0,
	kPalmerClamp = 1 << 1,
	kPalmerCarrington = 1 << 2,
	kPalmerTherapy = 1 << 3,
	kPalmerWork = 1 << 4,
	kPalmerTherapyReason = 1 << 5,
	kPalmerAccident = 1 << 6,
	kPalmerInnocence = 1 << 7
};

void RunawayEngine::advancePalmerDialogue() {
	// The background track runs at twice the speed of the two actors.
	if (_palmerBackgroundTime && _time - _palmerBackgroundTime >= 59 * 40)
		_palmerBackgroundTime = 0;
	if (!_palmerBackgroundTime && !_random.getRandomNumber(49))
		_palmerBackgroundTime = _time;

	if (_state.flags[kHospitalPhase] == kMedicated)
		return;
	if (_npcFrame == 66) {
		_palmerWait = _palmerWait < 4 ? _palmerWait + 1 : 4 + (_palmerWait + 1) % 14;
		return;
	}
	if (_choices.empty())
		return;
	if (_palmerDelay) {
		--_palmerDelay;
	} else if (!_npcFrame) {
		_npcFrame = 93 + _random.getRandomNumber(3);
		_palmerWait = 3;
	} else if (!--_palmerWait) {
		_npcFrame = 0;
		_palmerDelay = _random.getRandomNumberRng(26, 64);
	}
}

void RunawayEngine::drawPalmer() {
	const bool guard = _state.flags[kHospitalPhase] == kMedicated;
	const uint mouth = _speaking ? mouthFrame() : 0;
	const uint actor = guard ? 7 : 5;
	drawAnimation(actor, _animation == (int)actor ? _frame : _npcFrame + (_npc ? mouth : 0));
	if (!guard && _npcFrame == 66)
		drawAnimation(6, _palmerWait);
	if (_palmerBackgroundTime)
		drawAnimation(8, MIN<uint>(58, (_time - _palmerBackgroundTime) / 40));

	if (!guard && _palmerGestureTime && _time - _palmerGestureTime < 21 * kChapter2FrameTime) {
		drawAnimation(4, 41 + (_time - _palmerGestureTime) / kChapter2FrameTime);
		return;
	}
	uint brian = 0;
	if (!guard && _animation == 5 && _frame >= 53 && _frame <= 65)
		brian = MIN<uint>(21, 19 + _frame - 53);
	else if (!guard && _npcFrame == 66)
		brian = 21;
	drawAnimation(4, brian + (!_npc ? mouth : 0));
}

void RunawayEngine::palmerDismissal(bool timedOut) {
	animate(5, 52, 65);
	_npcFrame = 66;
	_palmerWait = 0;
	playEffect(65);
	if (timedOut)
		say(99, 1 + _random.getRandomNumber(2), true);
	say(94, 24);
	_effect.stop();
	if (!timedOut && _restoredContent)
		say(95, 23, true);
}

void RunawayEngine::talkToPalmer() {
	enter(kPalmer, Common::Point(), 0);
	_palmerBackgroundTime = _palmerGestureTime = 0;
	byte *flags = _state.flags;
	if (flags[kHospitalPhase] == kMedicated) {
		palmerReturnDialogue();
		return;
	}
	const uint greeting = _random.getRandomBit();
	animate(5, 85, 91, -1, lineId(90, greeting));
	say(91, greeting, true);

	byte &asked = flags[kPalmerTopics];
	byte &repeated = flags[kPalmerRepeats];
	auto reply = [&](uint row, uint variant, byte question, bool lean) {
		if (question && (asked & question)) {
			const uint chance = question == kPalmerClamp ? 50 : 75;
			if (!(repeated & question) || _random.getRandomNumber(99) < chance) {
				++variant;
				lean = question != kPalmerClamp;
			}
			repeated |= question;
		}
		asked |= question;
		if (lean) {
			animate(5, 19, 26);
			_npcFrame = 27;
		}
		say(row, variant, true);
		if (lean) {
			animate(5, 46, 50);
			_npcFrame = 0;
		}
	};

	Common::Array<Choice> topics;
	if (!flags[kHospitalPhase]) {
		topics = {{92, 0}, {92, 1}, {92, 3}, {92, flags[kCasinoUnlocked] ? 5u : 10u}};
	} else {
		if (!flags[kSeenOffice]) {
			topics = {{92, 3}, {92, 5}};
		} else {
			static const byte earlier[] = {0, 1, 3, 5, 10};
			topics.push_back({92, earlier[_random.getRandomNumber(ARRAYSIZE(earlier) - 1)]});
		}
		topics.push_back({92, 12});
		if (asked & kPalmerInnocence)
			topics.push_back({92, 13});
		topics.push_back({92, 14});
		if (flags[kSeenOffice])
			topics.push_back({92, 15});
	}
	topics.push_back({92, 20 + _random.getRandomBit()});
	Common::Array<Choice> questions, accident;
	while (running() && !topics.empty()) {
		Common::Array<Choice> &options = !accident.empty() ? accident : !questions.empty() ? questions : topics;
		_palmerDelay = _random.getRandomNumberRng(26, 64);
		const uint32 start = _system->getMillis();
		_palmerGestureTime = _random.getRandomBit() ? start + 9000 : 0;
		const uint timeout = 16000;
		const int selected = options.size() == 1 ? 0 : choose(options, false, false, timeout);
		_palmerGestureTime = 0;
		_npcFrame = 0;
		if (selected < 0) {
			if (_system->getMillis() - start >= timeout) {
				palmerDismissal(true);
			} else {
				say(98, 0);
				say(99, 0, true);
			}
			break;
		}

		const Choice choice = options.remove_at(selected);
		const uint topic = choice.variant;
		if (choice.row == 94 && topic == 40)
			_palmerGestureTime = _system->getMillis() + 4000;
		say(choice.row, topic);
		if (choice.row == 96) {
			if (topic == 4)
				accident.clear();
			else
				reply(97, topic, topic == 2 ? kPalmerAccident : 0, false);
			continue;
		}
		if (choice.row == 94) {
			if (topic == 23) {
				palmerDismissal(false);
				break;
			}
			if (topic == 25 || topic == 33 || topic == 43) {
				questions.clear();
				continue;
			}
			reply(95, topic, topic == 30 ? kPalmerTherapyReason : 0, topic == 0 || topic == 20);
			if (topic == 2 || topic == 13 || topic == 42)
				questions.clear();
			else if (topic == 12)
				accident = {{96, 0}, {96, 1}, {96, 2}, {96, 4}};
			else if (topic == 40)
				asked |= kPalmerInnocence;
			continue;
		}

		byte question = 0;
		switch (topic) {
		case 0:
			questions = {{94, 0}, {94, 1}, {94, 2}};
			break;
		case 1:
			question = kPalmerClamp;
			break;
		case 3:
			question = kPalmerCarrington;
			questions = {{94, 10}, {94, 11}, {94, 12}, {94, 13}};
			break;
		case 5:
			questions = {{94, 20}, {94, 21}, {94, 22}, {94, 23}, {94, 25}};
			break;
		case 10:
			question = kPalmerTherapy;
			questions = {{94, 30}, {94, 32}, {94, 33}};
			break;
		case 12:
			questions = {{94, 40}, {94, 41}, {94, 42}};
			if (_restoredContent)
				questions.push_back({94, 43});
			break;
		case 15:
			question = kPalmerWork;
			break;
		}
		reply(93, topic, question, topic == 21);
		if (topic >= 20)
			break;
	}
	enter(kRecreation, Common::Point(922, 505), 1);
	_palmerWindow = 48;
	_palmerFrame = 45;
}

void RunawayEngine::giveChips() {
	enter(kPalmer, Common::Point(), 0);
	_palmerBackgroundTime = _palmerGestureTime = 0;
	animate(7, 1, 3, -1, lineId(1, 0));
	_npcFrame = 4;
	for (uint i = 1; i <= 3; ++i)
		say(1, i, i % 2);
	animate(7, 23, 26, -1, lineId(1, 4));
	animate(7, 28, 35);
	_npcFrame = 36;
	say(1, 5, true);
	// The narrator asks where Basco is just before he runs into view.
	playNarratedMovie("DATAVB27.000", 2041, 50, 50);
	if (running())
		startChapter5();
}

void RunawayEngine::palmerReturnDialogue() {
	byte *flags = _state.flags;
	if (!flags[kMetGuard])
		playMovie("DATAVB25.000");
	animate(7, 1, 3);
	_npcFrame = 4;
	if (!flags[kMetGuard] && hasRestoredLines(lineId(0, 50), 4)) {
		// Ernie confirms that Palmer gave Brian two identical pills.
		for (uint i = 50; i <= 53; ++i)
			say(0, i, i % 2 == 0);
	}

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
				say(83, _restoredContent ? 21 : 31, true);
				flags[kCanGiveChips] = 1;
			} else if (variant == 30) {
				if (flags[kPalmerTopics] & kPalmerPayment)
					say(83, 31, true);
				flags[kPalmerTopics] |= kPalmerPayment;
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
