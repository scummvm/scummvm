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

const Room kScene1030 = {kCrypt, 1280, 720, 13, "RESOURCE.A03", 0, 1, 3};

void RunawayEngine::enterCrypt() {
	byte *flags = _state.flags;
	if (_state.room == kBasement || _state.room == kAngel) {
		const bool stairs = _state.room == kBasement;
		enter(kCrypt, stairs ? Common::Point(1028, 431) : Common::Point(721, 450), stairs ? 5 : 0);
		if (stairs)
			animate(9);
		else
			animate(7, 3, 0);
		if (stairs && flags[kAgathaLeft]) {
			say(0, 1);
			flags[kAgathaLeft] = 0;
		}
		if (flags[kAngelFell] && !hasItem(kBollard)) {
			say(0, 10);
			walkTo(650, 495, 5);
			reachForItem(false);
			take(kBollard, lineId(0, 11));
			reachForItem(true);
		}
		return;
	}
	enter(kCrypt, Common::Point(650, 719), 0);
	if (flags[kMetAgatha] && !flags[kTalkedAgatha] && !flags[kAgathaOutside]) {
		walkTo(477, 592, 7);
		talkToAgatha();
	} else {
		walkTo(668, 585, 0);
		if (!flags[kVisitedCrypt] && !flags[kMetAgatha]) {
			say(0, 0);
			say(0, 2);
			say(0, 3);
			flags[kVisitedCrypt] = 1;
			enterExterior();
			return;
		}
	}
	flags[kVisitedCrypt] = 1;
}

void RunawayEngine::drawCrypt() {
	const byte *flags = _state.flags;
	const bool agatha = flags[kMetAgatha] && !flags[kAgathaOutside];
	if (flags[kAngelFell])
		drawAnimation(10, hasItem(kBollard) ? 1 : 0);
	if (flags[kTakenTorch])
		drawAnimation(6, 0);
	drawActor();
	if (agatha)
		drawAgatha();
	drawAnimation(4, 0, true);
	drawAnimation(5, 0, true);
}

void RunawayEngine::drawAgatha() {
	const bool outside = _state.room == kCryptExterior;
	const int chunk = outside ? 18 : 11;
	uint frame = _npcFrame;
	if (_animation == chunk)
		frame = _frame;
	else if (_animation == (outside ? 20 : 12)) {
		// Agatha leans in as Gina holds up the manual.
		if (outside)
			frame = _frame < 9 ? 112 : 156 + _frame - 9;
		else
			frame = 250 + MAX<int>(0, (int)_frame - 10);
	}
	drawAnimation(chunk, frame + (_speaking && _npc ? mouthFrame() : 0));
}

void RunawayEngine::advanceAgatha() {
	if (!_state.flags[kMetAgatha] || (_state.room == kCryptExterior) != (bool)_state.flags[kAgathaOutside])
		return;

	// Each search animation returns to one of two resting poses.
	if (_state.room == kCryptExterior) {
		switch (_npcFrame) {
		case 0: _npcFrame = _random.getRandomBit() ? 1 : (_random.getRandomBit() ? 26 : 46); break;
		case 24:
		case 44: _npcFrame = 0; break;
		case 49: _npcFrame = _random.getRandomBit() ? 50 : (_random.getRandomBit() ? 54 : 74); break;
		case 52:
		case 72:
		case 92: _npcFrame = 0; break;
		default: ++_npcFrame; break;
		}
	} else {
		switch (_npcFrame) {
		case 0: _npcFrame = _random.getRandomBit() ? 86 : 1; break;
		case 16: _npcFrame = _random.getRandomBit() ? 72 : 17; break;
		case 45:
		case 124:
			if (!_random.getRandomNumber(4))
				_npcFrame = _npcFrame == 45 ? 56 : 130;
			break;
		case 70: _npcFrame = 16; break;
		case 84:
		case 143: _npcFrame = 0; break;
		default: ++_npcFrame; break;
		}
	}
}

void RunawayEngine::turnAgatha(bool talking) {
	if (_state.room == kCryptExterior) {
		animate(18, talking ? 97 : 111, talking ? 111 : 97);
		_npcFrame = talking ? 112 : 0;
		return;
	}
	// The crypt has a different turn for each side of the sarcophagus.
	if (talking)
		_npcReverse = _npcFrame >= 16 && _npcFrame <= 70;
	const uint first = _npcReverse ? 220 : 145;
	animate(11, talking ? first : first + 28, talking ? first + 28 : first);
	_npcFrame = talking ? 174 : (_npcReverse ? 16 : 0);
}

uint RunawayEngine::manualQuestion() const {
	const byte *flags = _state.flags;
	if (!flags[kAskedManual] && !flags[kAskedManualOutside])
		return 16;
	if (!flags[kKnowsHolmgren])
		return 30;
	if (flags[kAgathaOutside])
		return flags[kAskedManual] ? 40 : 25;
	return flags[kDiscussedHolmgren] ? 30 : 25;
}

void RunawayEngine::askAboutManual(bool usingItem) {
	byte *flags = _state.flags;
	const bool outside = _state.room == kCryptExterior;
	if (flags[kTranslatedManual]) {
		speak(14000);
		return;
	}
	if (usingItem) {
		if (outside)
			walkTo(909, 1162, 1);
		else
			walkTo(477, 592, 7);
		turnAgatha(true);
		inventoryLine(92, manualQuestion());
	}
	const uint question = manualQuestion();
	if (!outside && flags[kDiscussedHolmgren]) {
		inventoryLine(93, 20, true);
		if (usingItem)
			turnAgatha(false);
		return;
	}
	if (question == 16) {
		const uint chunk = outside ? 20 : 12;
		animate(chunk, 0, 14);
		_animation = chunk;
		_frame = 14;
		inventoryLine(93, 16, true);
		inventoryLine(92, 17);
		inventoryLine(93, 17, true);
		animate(chunk, 14, 0);
		flags[outside ? kAskedManualOutside : kAskedManual] = 1;
	}
	if (question == 16 || question == 30)
		inventoryLine(93, 18, true);
	if (flags[kKnowsHolmgren]) {
		if (question == 16)
			inventoryLine(92, 25);
		inventoryLine(93, question == 40 ? 40 : 25, true);
		if (outside) {
			translateManual();
			return;
		}
		flags[kDiscussedHolmgren] = 1;
	}
	if (!outside) {
		inventoryLine(93, 19, true);
		inventoryLine(93, 20, true);
	}
	if (usingItem)
		turnAgatha(false);
}

bool RunawayEngine::talkAboutCable() {
	byte *flags = _state.flags;
	flags[kAskedCable] = 1;
	say(93, 2, true);
	while (running()) {
		Common::Array<Choice> options;
		if (!flags[kAskedGhost])
			options.push_back({94, 20});
		if (!flags[kAskedMachine])
			options.push_back({94, 21});
		if (!flags[kAskedSpirits])
			options.push_back({94, 23});
		options.push_back({94, 24});
		const int choice = choose(options);
		if (choice < 0 || options[choice].variant == 24)
			return choice >= 0;
		const uint question = options[choice].variant;
		say(95, question, true);
		if (question == 20)
			flags[kAskedGhost] = 1;
		else if (question == 21)
			flags[kAskedMachine] = 1;
		else
			flags[kAskedSpirits] = 1;
	}
	return false;
}

bool RunawayEngine::talkAboutCrypt() {
	byte *flags = _state.flags;
	say(93, flags[kAskedAgatha] ? 1 : 0, true);
	flags[kAskedAgatha] = 1;
	while (running()) {
		Common::Array<Choice> options;
		if (!flags[kAskedHistory])
			options.push_back({94, 0});
		options.push_back({94, flags[kAskedBrothers] ? 5U : 3U});
		if (flags[kAskedBrothers])
			options.push_back({94, 10});
		options.push_back({94, 15});
		options.push_back({94, 16});
		const int selected = choose(options);
		if (selected < 0)
			return false;
		switch (options[selected].variant) {
		case 0:
			say(95, 0, true);
			say(95, 1, true);
			say(94, 2);
			say(95, 2, true);
			flags[kAskedHistory] = 1;
			break;
		case 3:
		case 5: {
			if (!flags[kAskedBrothers])
				say(95, 3, true);
			say(95, 4, true);
			flags[kAskedBrothers] = 1;
			// Gina can interrupt the story of the Kilgore brothers at each pause.
			static const Choice questions[][2] = {
				{{96, 0}, {96, 2}}, {{96, 10}, {90, 13}}, {{96, 20}, {96, 21}}, {{96, 25}, {96, 26}},
				{{96, 30}, {96, 31}}, {{96, 35}, {96, 36}}, {{96, 40}, {96, 41}}, {{90, 45}, {96, 46}}
			};
			static const Choice answers[] = {
				{97, 0}, {97, 11}, {97, 20}, {97, 25}, {97, 30}, {91, 35}, {97, 40}, {97, 45}
			};
			for (uint i = 0; i < ARRAYSIZE(questions) && running(); ++i) {
				Common::Array<Choice> replies;
				replies.push_back(questions[i][0]);
				replies.push_back(questions[i][1]);
				const int choice = choose(replies);
				if (choice < 0)
					return false;
				if (choice == 1) {
					if (i == 7) {
						say(97, 46, true);
						say(96, 47);
					}
					break;
				}
				say(answers[i].row, answers[i].variant, true);
				if (i == 0) {
					say(97, 1, true);
					flags[kHeardHistory] = 1;
				} else if (i == 1) {
					playMusicCue(141);
					say(97, 12, true);
				} else if (i == 2) {
					flags[kHeardMurder] = 1;
				} else if (i == 3) {
					playMusicCue(145);
				}
			}
			break;
		}
		case 10:
			say(95, 10, true);
			say(95, 11, true);
			break;
		case 15:
			say(95, 15, true);
			break;
		default:
			return true;
		}
	}
	return false;
}

void RunawayEngine::talkToAgatha() {
	byte *flags = _state.flags;
	const uint greeting = flags[kTalkedAgatha] ? 10 + _random.getRandomBit() : 0;
	say(90, greeting);
	turnAgatha(true);
	say(91, greeting, true);
	if (!flags[kTalkedAgatha]) {
		animate(11, 193, 197, -1, lineId(90, 1));
		_npcFrame = 198;
		say(91, 1, true);
		animate(11, 197, 193, -1, lineId(90, 2));
		_npcFrame = 174;
		say(91, 2, true);
	}
	while (running()) {
		Common::Array<Choice> options;
		options.push_back({92, 0});
		options.push_back({92, 2});
		if (flags[kTalkedAgatha])
			options.push_back({92, flags[kAskedResults] ? 5U : 3U});
		if (hasItem(kManual) && !flags[kTranslatedManual])
			options.push_back({92, manualQuestion(), true});
		options.push_back({92, 35});
		const int selected = choose(options);
		if (selected < 0) {
			sayGoodbyeToAgatha();
			break;
		}
		if (selected < 2) {
			const bool back = selected == 0 ? talkAboutCrypt() : talkAboutCable();
			if (!back) {
				sayGoodbyeToAgatha();
				break;
			}
		} else if (options[selected].inventory) {
			askAboutManual(false);
		} else if (options[selected].variant != 35) {
			if (!flags[kAskedResults]) {
				say(93, 3, true);
				say(92, 4);
				say(93, 4, true);
				flags[kAskedResults] = 1;
			} else {
				const uint response = flags[kAskedResults] == 1 ? 5 : 5 + _random.getRandomNumber(3);
				say(93, response, true);
				if (response == 8) {
					say(92, 15);
					say(93, 15, true);
				}
				flags[kAskedResults] = 2;
			}
		} else {
			say(93, 35, true);
			break;
		}
	}
	flags[kTalkedAgatha] = 1;
	turnAgatha(false);
}

void RunawayEngine::cableAction(Verb verb) {
	const byte *flags = _state.flags;
	if (verb == kLook) {
		const bool seen = flags[_state.room == kCrypt ? kTakenTorch : kSeenMachine];
		const uint roll = _random.getRandomNumber(_state.room == kCryptExterior ? 69 : 99);
		const bool first = roll < (_state.room == kCryptExterior ? 40U : 60U);
		if (flags[kAgathaOutside])
			inventoryLine(25, first ? 3 : 4);
		else if (!flags[kAskedCable])
			inventoryLine(25, 0);
		else if (!seen || first)
			inventoryLine(25, 1);
		else if (_state.room == kBasement)
			say(5, roll < 80 ? 0 : 1);
		else
			inventoryLine(25, 2);
	} else if (_state.room == kCryptExterior && flags[kAskedCable] && flags[kOutsideCableAction]) {
		if (!_random.getRandomNumber(2))
			inventoryLine(72, 1);
		else
			speak(13000 + _random.getRandomNumber(2) * 10);
	} else if (!flags[kAskedCable]) {
		inventoryLine(72, 0);
	} else if (_state.room == kCryptExterior) {
		inventoryLine(72, 2);
	} else if (flags[kCableAction] == 1) {
		speak(13000 + _random.getRandomNumber(2) * 10);
	} else {
		inventoryLine(72, flags[kCableAction] ? flags[kCableAction] : 1);
	}
}

void RunawayEngine::cryptAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 4 && item == kTorch)
			say(22, 0);
		else if (spot == 4 && item == kManual)
			askAboutManual(true);
		else if (spot == 4 && (item == kStrap || item == kOtherStrap || item == kGrinder || item == kLongGrinder))
			say(21, 0);
		else if (spot == 4)
			speak(_random.getRandomBit() ? 22010 : 17000);
		else if (_restoredContent && spot == 6 && item == kTorch)
			say(73, 0);
		else if ((spot == 8 || spot == 9) && item == kTorch)
			say(26, 0);
		else if ((spot == 8 || spot == 9) && (item == kBollard || item == kProp)) {
			if (flags[kTombAction])
				say(27, 0);
			else
				speak(21000);
		} else if ((spot == 8 || spot == 9) && (item == kBasket || item == kLongGrinder))
			say(28, 0);
		else if (spot == 11 && item == kUrn && flags[kUrnState] == 3)
			inventoryLine(51, _random.getRandomBit());
		else
			refuse();
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			say(2, flags[kVisitedBasement] ? 1 + _random.getRandomBit() : 0);
		else {
			walkTo(1028, 431, 1);
			animate(8);
			enterBasement();
		}
		break;
	case 2:
		if (look)
			say(4, _random.getRandomBit());
		else {
			walkTo(650, 719, 4);
			enterPath();
		}
		break;
	case 3:
		if (look) {
			say(31, flags[kVisitedBasement] ? _random.getRandomBit() : 0);
		} else {
			walkTo(721, 450, 0);
			animate(7);
			enter(kAngel, Common::Point(), 0);
			animate(3, 0, 10);
			if (!flags[kSeenAngel]) {
				say(0, flags[kVisitedBasement] ? 1 : 0);
				flags[kSeenAngel] = 1;
			}
		}
		break;
	case 4:
		if (look)
			repeatLine(kSeenAgatha, 5, 3);
		else {
			walkTo(477, 592, 7);
			talkToAgatha();
		}
		break;
	case 6:
		if (look) {
			say(9, flags[kTakenTorch] ? 1 : 0);
		} else if (flags[kTakenTorch]) {
			say(10, 4);
		} else {
			say(10, 0);
			if (flags[kMetAgatha] && !flags[kAgathaOutside]) {
				walkTo(477, 592, 7);
				say(10, 2);
				turnAgatha(true);
				say(10, 3, true);
				turnAgatha(false);
			}
			walkTo(392, 636, 7);
			reachForItem(false);
			flags[kTakenTorch] = 1;
			take(kTorch, lineId(10, 1));
			reachForItem(true);
		}
		break;
	case 7:
		walkTo(333, 553, 0);
		if (!look)
			say(14, 0);
		else if (!flags[kSeenInscription]) {
			say(13, 0);
			flags[kSeenInscription] = 1;
		} else {
			say(13, flags[kSeenInscription] == 1 ? 2 : 3 + _random.getRandomBit());
			flags[kSeenInscription] = 2;
		}
		break;
	case 8:
	case 9:
		if (!look)
			say(16, _random.getRandomNumber(2));
		else if (spot == 9 && _random.getRandomBit())
			say(17, _random.getRandomBit());
		else
			say(15, _random.getRandomNumber(2));
		break;
	case 11:
		cableAction(verb);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
