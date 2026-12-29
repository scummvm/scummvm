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

const Room kScene1110 = {kCemeteryEntrance, 1988, 720, 14, "RESOURCE.A11", 0, 1, 3};

void RunawayEngine::enterCemeteryEntrance() {
	enter(kCemeteryEntrance, Common::Point(1987, 719), 7);
	walkTo(1630, 640, 7);
	_state.flags[kVisitedEntrance] = 1;
	if (_state.flags[kRangBell] && !_state.flags[kMetErnie] && !_state.flags[kLuanneLeft]) {
		walkTo(631, 503, 7);
		playMovie("DATAVA01.000");
		animate(11, 142, 157);
		_npcFrame = 157;
		finishSpeech();
		_state.flags[kMetErnie] = 1;
		talkToBiker();
	}
}

void RunawayEngine::advanceBiker() {
	if (_npcFrame >= 138 && _npcFrame <= 157) {
		if (_npcFrame < 157)
			++_npcFrame;
		return;
	}
	if (_busy || _npcFrame >= 105)
		return;
	switch (_npcFrame) {
	case 0: {
		static const byte poses[] = {1, 22, 61, 73};
		if (!_random.getRandomNumber(24))
			_npcFrame = poses[_random.getRandomNumber(ARRAYSIZE(poses) - 1)];
		break;
	}
	case 20:
	case 59:
	case 72:
	case 84:
		_npcFrame = 0;
		break;
	default:
		++_npcFrame;
		break;
	}
}

void RunawayEngine::drawCemeteryEntrance() {
	const bool biker = !_state.flags[kLuanneLeft];
	if (biker)
		drawAnimation(10, 0);
	if (_state.flags[kTakenProp])
		drawAnimation(12, 0);
	if (_animation == 11)
		drawPlayer();
	else
		drawActor();
	if (biker) {
		uint frame = _animation == 11 ? _frame : _npcFrame;
		if (_speaking && _npc && _animation != 11 && (_npcFrame < 138 || _npcFrame > 157))
			frame = (_npcFrame ? _npcFrame : 84) + mouthFrame();
		drawAnimation(11, frame);
	}
	drawAnimation(7, 0, true);
	drawAnimation(9, (_time / 60) % 48);
	drawAnimation(8, 0, false, (608 - _camera.x) / 2);
}

void RunawayEngine::talkToBiker() {
	byte *flags = _state.flags;
	_npcFrame = 117;
	Common::Array<Choice> topics;
	topics.push_back({92, !flags[kAskedErnie] ? 0U : flags[kAskedLuanne] ? 5U : 3U});
	topics.push_back({92, flags[kAskedBrian] && _random.getRandomNumber(3) ? 11U : 10U});
	if (!flags[kGotPhoto])
		topics.push_back({92, flags[kAskedFuneral] ? 20U : 13U});
	else if (_random.getRandomNumber(9) < 3)
		topics.push_back({92, 12});
	static const byte personal[] = {21, 23, 25, 27};
	topics.push_back({92, personal[flags[kErnieTopic] == 4 ? _random.getRandomNumber(3) : flags[kErnieTopic]]});
	topics.push_back({92, 30 + _random.getRandomNumber(flags[kAskedLuanne] ? 2 : 1)});

	auto laugh = [&]() {
		_npcFrame = 138;
		say(93, 99, true);
		_npcFrame = 117;
	};
	auto gesture = [&](uint row, uint variant) {
		animate(11, 159, 166);
		_npcFrame = 166;
		say(row, variant, true);
		animate(11, 187, 192);
		_npcFrame = 117;
	};
	bool cancelled = false;
	while (running() && !topics.empty()) {
		const int topic = chooseTopic(topics);
		if (topic < 0) {
			cancelled = true;
			break;
		}
		if (topic)
			say(93, topic, true);
		Common::Array<Choice> options;
		if (topic == 0) {
			if (!flags[kErnieGreeting] || !_random.getRandomNumber(3))
				say(92, 1);
			say(93, flags[kErnieGreeting] < 2 ? 1 + flags[kErnieGreeting] : 1 + _random.getRandomBit(), true);
			if (flags[kErnieGreeting] < 2)
				++flags[kErnieGreeting];
			laugh();
		} else if (topic == 3 || topic == 5) {
			if (topic == 3) {
				say(92, 4);
				flags[kAskedLuanne] = 1;
			} else {
				if (!flags[kAskedBowling] || !_random.getRandomNumber(3))
					say(93, 6, true);
				flags[kAskedBowling] = 1;
				laugh();
				gesture(93, 7);
			}
			for (uint variant : {0, 1, 2, 3, 5})
				options.push_back({94, variant});
		} else if (topic == 10 || topic == 11) {
			flags[kAskedBrian] = 1;
			for (uint variant : {10, 11, 12, 13, 15})
				options.push_back({94, variant});
		} else if (topic == 12) {
			options.push_back({94, flags[kAskedPhoto] ? 31U : 30U});
			for (uint variant : {32, 34, 36})
				options.push_back({94, variant});
		} else if (topic == 13 || topic == 20) {
			if (topic == 13) {
				say(93, 14, true);
				gesture(93, 15);
			}
			flags[kAskedFuneral] = 1;
			for (uint variant : {40, 41, 42, 43, 44})
				options.push_back({94, variant});
		} else if (topic >= 30) {
			if (topic == 32 && (!flags[kErnieGoodbye] || _random.getRandomBit())) {
				say(93, 33, true);
				flags[kErnieGoodbye] = 1;
			}
			break;
		} else {
			if (topic == 27)
				laugh();
			else
				gesture(93, topic + 1);
			if (flags[kErnieTopic] < 4)
				++flags[kErnieTopic];
			if (topic == 21) {
				for (uint variant : {50, 51, 53, 54})
					options.push_back({94, variant});
			}
		}

		while (running() && !options.empty()) {
			const int question = chooseTopic(options);
			if (question < 0) {
				cancelled = true;
				break;
			}
			if (question == 36 || question == 44)
				break;
			say(95, question == 31 ? 30 : question, true);
			if (question == 13) {
				say(94, 14);
				say(95, 14, true);
			}
			// Ernie hands over the photo before Gina can ask a follow-up.
			if ((topic == 10 || topic == 11) && !flags[kGotPhoto]) {
				say(95, 20, true);
				animate(11, 194, 210);
				playMovie("DATAVA06.000");
				take(kPhoto, lineId(94, 23));
				say(95, 24, true);
				flags[kGotPhoto] = 1;
			}
			switch (question) {
			case 1:
				if (_random.getRandomBit())
					laugh();
				break;
			case 3:
				gesture(95, 4);
				break;
			case 5:
				if (!flags[kAskedLuanneAgain] || !_random.getRandomNumber(2)) {
					gesture(95, 6);
					laugh();
				}
				flags[kAskedLuanneAgain] = 1;
				break;
			case 10:
			case 12: {
				Common::Array<Choice> followup;
				const uint last = question == 10 ? 63 : 72;
				for (uint i = question == 10 ? 60 : 70; i <= last; ++i)
					followup.push_back({96, i});
				while (running() && !followup.empty()) {
					const int reply = chooseTopic(followup);
					if (reply < 0) {
						cancelled = true;
						break;
					}
					if (reply == (int)last)
						break;
					say(97, reply, true);
				}
				break;
			}
			case 30:
				flags[kAskedPhoto] = 1;
				break;
			case 32:
				gesture(95, 33);
				break;
			case 34:
				say(94, 35);
				break;
			case 40:
				say(93, 14, true);
				break;
			case 51:
				say(94, 52);
				say(95, 52, true);
				break;
			}
			if (cancelled || question == 5 || question == 15 || question == 54)
				break;
		}
		if (cancelled)
			break;
	}
	if (cancelled) {
		const uint farewell = _random.getRandomBit();
		say(98, farewell);
		say(99, farewell, true);
	}
	animate(11, 116, 105);
	_npcFrame = 0;
}

void RunawayEngine::cemeteryEntranceAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 6 && (item == kRibbon || item == kStrap || item == kOtherStrap))
			say(23, 0);
		else if ((spot == 5 || spot == 7) && item == kGlove) {
			if (flags[kGloveState])
				speak(10000 + _random.getRandomBit() * 10);
			else
				say(25, flags[spot == 5 ? kSearchedBin : kSearchedLeaves]);
		} else if (spot == 1) {
			const uint variant = _random.getRandomNumber(3);
			if (variant == 3)
				speak(11000 + _random.getRandomNumber(3) * 10);
			else
				say(variant == 2 ? 18 : 19, 0);
		} else if (spot == 2) {
			const uint variant = _random.getRandomNumber(2);
			if (variant == 2)
				say(17, 0);
			else
				speak(variant ? 17000 : 22000);
		} else if (spot == 3) {
			say(24, _random.getRandomBit());
		} else if (spot == 4) {
			say(18, flags[kSeenExit] ? 1 + _random.getRandomBit() : 0);
		} else if (spot == 5) {
			const uint variant = _random.getRandomNumber(2);
			if (variant == 2)
				speak(17000);
			else
				say(20, flags[kSeenBin] ? variant : 1);
		} else if (spot == 7) {
			say(21, _random.getRandomBit());
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			say(2, _random.getRandomNumber(2));
		else {
			walkTo(1987, 719, 3);
			enterPath();
		}
		break;
	case 2:
		if (look) {
			say(3, _random.getRandomNumber(3));
		} else {
			walkTo(631, 503, 7);
			const uint variant = 10 + _random.getRandomBit();
			_npcFrame = 0;
			say(90, variant);
			say(91, variant == 10 ? 10 : 11 + _random.getRandomBit(), true);
			animate(11, 105, 117);
			talkToBiker();
		}
		break;
	case 3:
		if (look) {
			say(5, _random.getRandomNumber(2));
		} else if (flags[kTakenProp]) {
			say(6, 3 + _cemeteryCommands.scaffold);
		} else {
			say(6, 0);
			walkTo(1248, 270, 0);
			speak(2000);
			say(6, 1);
			walkTo(1238, 245, 0);
			reachForItem(false);
			flags[kTakenProp] = 1;
			take(kProp, lineId(6, 2));
			reachForItem(true);
			walkTo(1200, 304, 4);
		}
		break;
	case 4:
		if (look) {
			if (!flags[kSeenExit])
				say(8, 0);
			walkTo(970, 240, 0);
			animate(13, 0, 24);
			if (!flags[kSeenExit]) {
				// The gate movie has its own score. Resume the two
				// synchronized tracks together when Gina turns back.
				_music.pause(true);
				_musicCue.pause(true);
				_ambientVoice.pause(true);
				SoundChannel score;
				_audio.play(soundBank(), 24, Audio::Mixer::kMusicSoundType, score, 190);
				playMovie("DATAVA11.000");
				_music.pause(false);
				_musicCue.pause(false);
				_ambientVoice.pause(false);
			} else {
				_animation = 13;
				_frame = 24;
				say(8, 6 + _random.getRandomNumber(_restoredContent ? 2 : 1));
			}
			animate(13, 24, 0);
			walkTo(987, 246, 4);
			if (!flags[kSeenExit])
				say(8, 1);
			flags[kSeenExit] = 1;
		} else if (flags[kSeenExit]) {
			say(7, _random.getRandomNumber(3));
		} else {
			static const byte replies[] = {0, 2, 3};
			byte &next = flags[kTriedExit];
			say(7, replies[next < 3 ? next++ : _random.getRandomNumber(2)]);
		}
		break;
	case 5:
		walkTo(1300, 370, 3);
		if (look) {
			if (!flags[kSeenBin]) {
				say(11, 0);
				say(11, 1);
				flags[kSeenBin] = 1;
			} else
				say(11, 2 + _random.getRandomBit());
		} else if (!flags[kSearchedBin]) {
			say(12, 0);
			say(14, 1);
			flags[kSearchedBin] = 1;
		} else
			say(12, _random.getRandomNumber(2));
		break;
	case 6:
		if (look)
			say(15, _random.getRandomNumber(2));
		else
			say(16, _cemeteryCommands.motorcycle ? 1 : 2 * _random.getRandomBit());
		break;
	case 7:
		if (look)
			say(13, _random.getRandomNumber(2));
		else if (!flags[kSearchedLeaves]) {
			say(14, 0);
			say(14, 1);
			flags[kSearchedLeaves] = 1;
		} else
			say(14, 2 + _random.getRandomBit());
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
