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

const Room kScene1090 = {kWorkshop, 1280, 720, 20, "RESOURCE.A09", 0, 1, 3};

void RunawayEngine::enterWorkshop() {
	byte *flags = _state.flags;
	enter(kWorkshop, Common::Point(515, 719), 0);
	if (!flags[kVisitedWorkshop] && !flags[kLuanneLeft]) {
		flags[kVisitedWorkshop] = 1;
		walkTo(442, 520, 1);
		say(90, 0);
		playMovie("DATAVA13.000");
		_npcFrame = 114;
		talkToLuanne();
	} else {
		walkTo(515, 565, 0);
	}
}

void RunawayEngine::resetLuanneDelay() {
	// The original varies the interval by up to four seconds either side of twenty.
	const int offset = _random.getRandomNumber(4);
	_luanneDelay = (20 + (_random.getRandomBit() ? offset : -offset)) * 1000;
}

void RunawayEngine::advanceWorkshop() {
	const bool lit = _state.flags[kStoveLit];
	if (lit) {
		_stoveFrame = MIN<uint>(_stoveFrame + 1, 40);
	} else if (_stoveFrame) {
		_stoveFrame -= MIN<uint>(_stoveFrame, 2);
		if (!_stoveFrame)
			_luanneCold = true;
	}

	if (_state.flags[kLuanneLeft] || _npcFrame >= 104 || _animation == 14)
		return;
	const bool canSpeak = !_busy && _ambientLine < 0;
	// Luanne mutters to herself while working. Her remarks depend on which
	// part of the animation is playing when the timer expires.
	if (canSpeak && !_luanneCold && !_luanneShivered && (_npcFrame < 40 || (_npcFrame >= 47 && _npcFrame < 65))) {
		if (_luanneDelay > kFrameTime) {
			_luanneDelay -= kFrameTime;
		} else {
			if (!_npcFrame) {
				static const byte variants[] = {0, 1, 2, 3, 3, 4, 4, 5, 5, 5, 6, 6, 6, 7, 7, 7, 7};
				const uint roll = _random.getRandomNumber(19);
				if (roll < 3)
					startAmbientSpeech(35, roll);
				else
					startAmbientSpeech(36, variants[roll - 3]);
			} else if (_npcFrame >= 47 && _npcFrame <= 49) {
				startAmbientSpeech(35, _random.getRandomNumber(2));
			} else {
				startAmbientSpeech(36, _random.getRandomNumber(7));
			}
			resetLuanneDelay();
		}
	}

	switch (_npcFrame) {
	case 0: {
		if (_busy)
			break;
		if (_luanneShivered && _random.getRandomNumber(2)) {
			_luanneShivered = false;
			_npcFrame = 86;
			break;
		}
		const uint roll = _random.getRandomNumber(99);
		if (_luanneCold || roll < (lit ? 5U : 20U)) {
			if (_ambientLine < 0) {
				_luanneCold = false;
				_npcFrame = 65;
			}
		} else if (roll < (lit ? 10U : 25U)) {
			_npcFrame = 86;
		} else if (roll < 40 && _ambientLine < 0) {
			_npcFrame = 40;
		} else if (roll < 70) {
			static const byte work[] = {1, 12, 26};
			_npcFrame = work[_random.getRandomNumber(2)];
		} else {
			_npcFrame = 51;
		}
		break;
	}
	case 10:
	case 24:
	case 38:
	case 49:
	case 63:
	case 102:
		_npcFrame = 0;
		break;
	case 43:
		if (_busy || _luanneCold || !_random.getRandomNumber(lit ? 49 : 9))
			_npcFrame = 47;
		break;
	case 74:
		playEffect(108 + _random.getRandomBit());
		++_npcFrame;
		break;
	case 84:
		if (canSpeak)
			startAmbientSpeech(34, 1 + _random.getRandomNumber(5));
		_luanneShivered = true;
		_luanneDelay = (_luanneDelay + 20000) / 2;
		_npcFrame = 0;
		break;
	default:
		++_npcFrame;
		break;
	}
}

void RunawayEngine::drawWorkshop() {
	const byte *flags = _state.flags;
	drawAnimation(4, _animation == 5 ? _frame : flags[kGateOpen] ? 28 : 0);
	if (flags[kTookGrinder])
		drawAnimation(6, 0);
	drawAnimation(9, flags[kLuanneLeft]);

	if (!flags[kLuanneLeft]) {
		uint frame = _npcFrame;
		if (_animation == 14)
			frame = _frame;
		else if (_speaking && _npc && (_npcFrame == 154 || _npcFrame == 114))
			frame += mouthFrame();
		drawAnimation(15, MIN<uint>(frame, 113));
		drawAnimation(14, frame);
	}

	if (_stoveFrame)
		drawAnimation(8, _stoveFrame);
	drawAnimation(7, _stoveFrame);
	if (_companion != 17)
		drawAnimation(17, flags[kGloveState] == 2 ? 61 : 0);
	if (_animation == 14 && _frame >= 177)
		// Gina starts reaching for the manual ten frames after Luanne.
		drawAnimation(18, _frame > 187 ? _frame - 187 : 0);
	else if (_animation == 14)
		drawPlayer();
	else
		drawActor();
	drawAnimation(11, 0, true);
}

void RunawayEngine::takeManual() {
	animate(14, 177, 198);
	_npcFrame = 114;
	take(kManual, lineId(93, 4));
	say(93, 5, true);
	_state.flags[kGotManual] = 1;
}

void RunawayEngine::giveManual() {
	animate(19, 0, 9);
	removeItem(kManual);
	_state.flags[kLuanneLeft] = 1;
	stopRoomAudio();
	playMovie("DATAVA08.000");
	enter(kWorkshop, Common::Point(515, 719), 0);
	walkTo(515, 565, 0);
	say(0, 0);
}

void RunawayEngine::talkToLuanne() {
	byte *flags = _state.flags;
	if (flags[kTalkedLuanne]) {
		const uint greeting = flags[kAskedErnie] && _random.getRandomBit() ? 10 : 11;
		say(90, greeting);
		animate(14, 104, 113);
		_npcFrame = 114;
		say(91, greeting, true);
	}
	flags[kTalkedLuanne] = 1;

	Common::Array<Choice> topics;
	topics.push_back({92, flags[kAskedCoffins] ? 2U : 0U});
	if (flags[kAskedInstructions])
		topics.push_back({92, !flags[kGotManual] ? 3U : flags[kTranslatedManual] ? 6U : 22U});
	topics.push_back({92, flags[kAskedErnie] ? 21U : 20U});
	topics.push_back({92, flags[kAskedGate] ? 26U : 24U});
	topics.push_back({92, 30});

	// Luanne rests her hands on her hips during follow-up questions.
	auto changePose = [&](bool handsOnHips) {
		if (handsOnHips && _npcFrame == 114) {
			animate(14, 148, 153);
			_npcFrame = 154;
		} else if (!handsOnHips && _npcFrame == 154) {
			animate(14, 153, 148);
			_npcFrame = 114;
		}
	};
	auto gesture = [&]() {
		animate(14, 133, 146);
		_npcFrame = 114;
	};
	bool cancelled = false;
	while (running() && !topics.empty()) {
		const int topic = chooseTopic(topics);
		if (topic < 0) {
			cancelled = true;
			break;
		}
		if (topic == 30) {
			const bool first = !flags[kLuanneGoodbye] || (flags[kLuanneGoodbye] == 2 && !_random.getRandomNumber(3));
			say(93, first ? 31 : 33, true);
			if (first)
				say(93, 32, true);
			if (flags[kLuanneGoodbye] < 2)
				++flags[kLuanneGoodbye];
			break;
		}
		if (topic == 22) {
			say(93, 22 + flags[kAskedJob], true);
			flags[kAskedJob] = 1;
		} else {
			say(93, topic, true);
		}
		if (topic == 3) {
			takeManual();
			continue;
		}
		if (topic == 6) {
			giveManual();
			return;
		}

		Common::Array<Choice> options;
		if (topic == 0 || topic == 2) {
			if (!topic) {
				gesture();
				say(93, 1, true);
				flags[kAskedCoffins] = 1;
			}
			for (uint variant : {0, 4, 10, 12})
				options.push_back({94, variant});
		} else if (topic == 20 || topic == 21) {
			flags[kAskedErnie] = 1;
			for (uint variant : {20, 22, 23, 24, 26})
				options.push_back({94, variant});
		} else if (topic == 24 || topic == 26) {
			if (topic == 24 && flags[kStoveLit])
				say(93, 25, true);
			flags[kAskedGate] = 1;
			options.push_back({94, 30});
			options.push_back({94, 32U + (flags[kAskedGateTopic] < 3 ? flags[kAskedGateTopic] : _random.getRandomNumber(2))});
			options.push_back({94, 35});
		} else {
			if (!flags[kAskedCareer] || _random.getRandomBit())
				options.push_back({94, 40});
			for (uint variant : {43, 44, 50, 51})
				options.push_back({94, variant});
		}

		changePose(true);
		while (running() && !options.empty()) {
			const int question = chooseTopic(options);
			if (question < 0) {
				cancelled = true;
				break;
			}
			if (question == 3) {
				say(93, 3, true);
				takeManual();
				break;
			}
			if (question == 35)
				break;
			if (question == 50)
				say(93, 22, true);
			else if (question != 0 && question != 44)
				say(95, question == 51 ? 52 : question, true);
			switch (question) {
			case 0:
				if (flags[kAskedToLeave]) {
					say(95, 2, true);
				} else {
					say(95, 0, true);
					say(95, 1, true);
				}
				flags[kAskedToLeave] ^= 1;
				say(94, 3);
				break;
			case 4:
				say(95, 5 + _random.getRandomBit(), true);
				break;
			case 10:
				gesture();
				say(95, 11, true);
				changePose(true);
				flags[kAskedInstructions] = 1;
				if (!flags[kGotManual]) {
					// The same question can already be in the main menu.
					for (uint i = 0; i < topics.size(); ++i) {
						if (topics[i].variant == 3) {
							topics.remove_at(i);
							break;
						}
					}
					options.insert_at(options.size() - 1, Choice(92, 3));
				}
				break;
			case 20:
				say(95, 21, true);
				break;
			case 24:
				gesture();
				say(95, 25, true);
				changePose(true);
				break;
			case 30:
				flags[kAskedTools] = 1;
				say(94, 31);
				say(95, 31, true);
				break;
			case 32:
			case 33:
			case 34:
				if (flags[kAskedGateTopic] < 3)
					++flags[kAskedGateTopic];
				break;
			case 40:
				say(94, 41);
				say(95, 41, true);
				say(94, 42);
				flags[kAskedCareer] = 1;
				break;
			case 43:
				gesture();
				say(95, 55, true);
				changePose(true);
				break;
			case 44:
				if (flags[kAskedErnie]) {
					say(95, 46, true);
				} else {
					say(95, 44, true);
					say(95, 45, true);
				}
				break;
			}
			if (question == 12 || question == 26 || question == 51)
				break;
		}
		changePose(false);
		if (cancelled)
			break;
	}
	if (cancelled) {
		const uint farewell = _random.getRandomBit() * 2;
		say(98, farewell);
		const bool polite = hasRestoredLines(lineId(99, 1)) && !_random.getRandomNumber(2);
		say(99, polite ? 1 : farewell, true);
	}
	animate(14, 113, 104);
	_npcFrame = 0;
}

void RunawayEngine::lookAtFridge() {
	byte *flags = _state.flags;
	walkTo(383, 528, 7);
	if (!flags[kSeenFridge] || flags[kGloveState] == 2) {
		animate(16, 0, 14);
		_animation = 16;
		_frame = 14;
		say(5, flags[kSeenFridge] ? 5 : 0);
		animate(16, 14, 0);
		if (!flags[kSeenFridge]) {
			say(5, 1, true);
			walkTo(383, 528, 1);
			say(5, 2);
			say(5, 3, true);
			say(5, 4, true);
			flags[kSeenFridge] = 1;
		}
	} else {
		say(5, flags[kGloveState] < 2 ? 8 : 6 + _random.getRandomBit());
	}
}

void RunawayEngine::workshopAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kManual && spot == 2) {
			walkTo(442, 520, 1);
			if (!flags[kTranslatedManual]) {
				say(31, 0);
				return;
			}
			say(92, 6);
			animate(14, 104, 113);
			_npcFrame = 114;
			say(93, 6, true);
			giveManual();
		} else if (spot == 2) {
			if (item == kPhone || item == kCarKey || item == kPhoto || item == kSunglasses) {
				say(33, 0);
			} else if (flags[kOfferedLuanneItem] < 2) {
				say(32, flags[kOfferedLuanneItem]++);
			} else if (!_random.getRandomNumber(4)) {
				speak(17000);
			} else {
				say(32, _random.getRandomBit());
			}
		} else if (item == kGlove && spot == 3 && !flags[kGloveState]) {
			speak(11000 + _random.getRandomNumber(3) * 10);
		} else if (item == kGlove && spot == 3 && flags[kGloveState] == 1) {
			if (!flags[kSeenFridge])
				lookAtFridge();
			walkTo(383, 528, 7);
			say(7, 0);
			animate(16, 0, 14);
			animate(16, 33, 61, 17);
			removeItem(kGlove);
			flags[kGloveState] = 2;
			animate(16, 13, 0);
			say(7, 1);
			walkTo(383, 528, 1);
			say(7, 2, true);
		} else if (item == kUrn && spot == 3) {
			if (flags[kGloveState] != 2) {
				say(8, flags[kGloveState] < 2 ? 8 : 0);
				return;
			}
			if (!flags[kUrnState]) {
				say(8, 1 + _random.getRandomBit());
				return;
			}
			walkTo(383, 528, 7);
			say(8, 3);
			animate(16, 0, 14);
			_animation = 16;
			_frame = 14;
			say(8, flags[kUrnState] == 2 ? 4 : 7);
			animate(16, 63, 79, 17);
			if (flags[kUrnState] == 2) {
				animate(16, 97, 101, 17);
				animate(16, 102, 135, 17, lineId(8, 5));
				animate(16, 90, 95, 17);
			} else {
				animate(16, 80, 95, 17);
			}
			flags[kGloveState] = flags[kUrnState] = 3;
			playMovie("DATAVA00.000", 342, lineId(8, 6), 48, 97);
			animate(16, 36, 33, 17);
			animate(16, 14, 0);
			walkTo(383, 528, 3);
		} else if (item == kUrn && spot == 9) {
			if (flags[kUrnState] < 3)
				speak(15000 + _random.getRandomBit() * 10);
			else
				say(20, flags[kAgathaOutside] ? 1 : 0);
		} else if ((item == kCryptKey || item == kCarKey) && spot == 5) {
			say(13, 0);
		} else if (spot == 3) {
			if (_random.getRandomBit())
				speak(17000);
			else
				say(28, flags[kUrnState] == 3);
		} else if (spot == 4 || spot == 7) {
			say(item == kGrinder || item == kFile ? 26 : 27, 0);
		} else if (spot == 9) {
			say(29, _random.getRandomBit());
		} else if (spot == 10) {
			if (_random.getRandomBit())
				speak(11000 + _random.getRandomNumber(3) * 10);
			else
				speak(13000 + _random.getRandomNumber(2) * 10);
		} else if (item == kManual && spot == 11) {
			say(25, flags[kTranslatedManual]);
		} else {
			refuse();
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look)
			say(2, _random.getRandomBit());
		else {
			walkTo(640, 719, 4);
			enterGallery();
		}
		break;
	case 2:
		if (look)
			say(3, _random.getRandomBit());
		else {
			walkTo(442, 520, 1);
			talkToLuanne();
		}
		break;
	case 3:
		if (look)
			lookAtFridge();
		else if (flags[kGloveState] == 2)
			repeatLine(kTriedFridge, 6, 2, 3);
		else if (!flags[kSeenFridge]) {
			lookAtFridge();
			say(6, 0);
		} else
			say(6, flags[kGloveState] == 3 ? 2 : _random.getRandomBit());
		break;
	case 4:
		walkTo(904, 582, 3);
		if (flags[kTookFile]) {
			repeatLine(look ? kCheckedTools : kTriedTools, look ? 9 : 10, 3, 2);
		} else if (look) {
			if (!flags[kSeenTools])
				say(9, 0);
			say(9, 1);
			flags[kSeenTools] = 1;
		} else {
			say(flags[kSeenTools] ? 10 : 9, 0);
			if (flags[kLuanneLeft])
				reachForItem(false);
			else
				animate(13, 0, -1, 12);
			take(kFile, lineId(10, 1));
			if (flags[kLuanneLeft])
				reachForItem(true);
			flags[kTookFile] = 1;
			walkTo(740, 530, 5);
		}
		break;
	case 5:
		walkTo(390, 483, 7);
		if (look) {
			say(11, flags[kLuanneLeft] ? 4 : !flags[kAskedGate] ? _random.getRandomBit() : flags[kAskedTools] ? 3 : 2);
		} else if (flags[kLuanneLeft]) {
			say(12, 4);
			animate(5);
			flags[kGateOpen] = 1;
		} else if (!flags[kAskedGate] && !flags[kTriedGate]) {
			speak(5000);
			animate(5, 0, 4);
			say(12, 0, true);
			animate(5, 4, 0);
			say(12, 1);
			flags[kTriedGate] = 1;
		} else {
			say(12, 2 + _random.getRandomBit());
		}
		break;
	case 6:
		say(look ? 11 : 50, look ? 4 : 0);
		break;
	case 7:
		walkTo(390, 483, 7);
		if (look || !flags[kSeenGrinder]) {
			if (flags[kTookGrinder]) {
				say(14, _random.getRandomBit() ? 3 : 1);
			} else if (flags[kAskedTools]) {
				say(14, 0);
			} else {
				say(14, 1);
				say(14, 2);
			}
			flags[kSeenGrinder] = 1;
		}
		if (!look && !flags[kTookGrinder]) {
			reachForItem(false);
			flags[kTookGrinder] = 1;
			take(kGrinder, lineId(15, 0));
			reachForItem(true);
		} else if (!look)
			speak(18000);
		break;
	case 8:
		if (look)
			say(16, flags[kLuanneLeft] ? 3 : flags[kGotManual] ? 2 : flags[kAskedCoffins]);
		else
			say(17, flags[kLuanneLeft] ? 2 : flags[kGotManual]);
		break;
	case 9:
		if (look)
			repeatLine(flags[kStoveLit] ? kSeenStove : kSeenFire, 18, 2, flags[kStoveLit] ? 0 : 2);
		else {
			walkTo(761, 546, 3);
			animate(10, 0, 9);
			flags[kStoveLit] ^= 1;
			animate(10, 10, 18);
		}
		break;
	case 10:
		if (look)
			say(21, _random.getRandomBit());
		else if (flags[kTriedAnvil] == 2) {
			speak(23000);
			flags[kTriedAnvil] = 0;
		} else
			say(22, flags[kTriedAnvil]++);
		break;
	case 11:
		if (look)
			say(23, flags[kLuanneLeft] ? 2 + _random.getRandomBit() : flags[kAskedCoffins]);
		else if (!flags[kAskedCoffins])
			say(24, 0);
		else if (_cemeteryCommands.coffins)
			say(24, flags[kLuanneLeft] || _random.getRandomBit() ? 3 : 0);
		else
			say(24, 1 + _random.getRandomBit());
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
