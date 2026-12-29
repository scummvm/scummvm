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

// The close-up shares its conversations with the bedroom.
const Room kScene3030 = {kPhoneCall, 1280, 720, 6, "RESOURCE.C03", 0, 0, 0};

void RunawayEngine::drawPhoneCall() {
	uint frame = _animation == 4 ? _frame : _npcFrame;
	if (_animation < 0 && _speaking && !_npc)
		frame = (_npcFrame == 146 ? 198 : _npcFrame) + mouthFrame();
	drawAnimation(4, frame);
	if (_state.flags[kLaptopConnected])
		drawAnimation(5, 0);
}

void RunawayEngine::dialPhone(bool redial) {
	animate(4, redial ? 189 : 147, redial ? 197 : 187);
	animate(4, 217, 226);
	_npcFrame = 226;
	playEffect(70);
	waitMovie(3000 + _random.getRandomNumber(2999));
	_effect.stop();
}

void RunawayEngine::hangUpPhone() {
	if (_npcFrame == 248)
		animate(4, 247, 245);
	else if (_npcFrame == 274)
		animate(4, 273, 271);
	animate(4, 225, 217);
	_npcFrame = 146;
}

void RunawayEngine::phoneCall() {
	enter(kPhoneCall, Common::Point(), 0);
	_npcFrame = 146;
	byte *flags = _state.flags;
	if (flags[kCallsMade] < 3 || _random.getRandomNumber(3) == 0)
		say(90, 0);

	Common::Array<Choice> numbers;
	if (!flags[kGabboAtBridge]) {
		numbers.push_back(Choice(93, flags[kAskedJudge] ? 2 : 0));
		numbers.push_back(Choice(93, flags[kCalledBarry] ? 11 : 10));
	}
	numbers.push_back(Choice(93, flags[kCalledPhoneCompany] ? 30 : 20));
	if (flags[kGabboAtBridge]) {
		static const byte contacts[] = {43, 50, 51, 52};
		byte &index = flags[kNextCall];
		const uint contact = index < 4 ? index++ : _random.getRandomNumber(9) < 6 ? 1 : 2 + _random.getRandomBit();
		numbers.push_back(Choice(93, contacts[contact]));
	} else {
		numbers.push_back(Choice(93, flags[kCalledGabbo] ? 43 : 40));
		flags[kCalledGabbo] ^= 1;
	}
	numbers.push_back(Choice(92, 53));

	while (running() && numbers.size() > 1) {
		const int selected = choose(numbers, false, false);
		if (selected < 0 || numbers[selected].row == 92)
			break;
		const uint number = numbers[selected].variant;
		numbers.remove_at(selected);
		switch (number) {
		case 0:
		case 2:
			if (!flags[kAskedJudge] || !_random.getRandomNumber(3)) {
				if (!flags[kAskedJudge])
					say(92, 0);
				dialPhone(true);
				say(93, 1, true);
				hangUpPhone();
				animate(4, 189, 197);
				say(92, 1);
			} else {
				say(92, 2);
			}
			flags[kAskedJudge] = 1;
			break;
		case 10:
		case 11:
			callBarry();
			break;
		case 20:
			callBennett();
			break;
		case 30:
			callPhoneCompany();
			break;
		case 40:
			dialPhone(false);
			_audio.play(soundBank(), 71, Audio::Mixer::kSFXSoundType, _ambientVoice, 190, true, _random.getRandomNumber(19999));
			say(93, 41, true);
			say(92, 41);
			say(93, 42, true);
			_ambientVoice.stop();
			playEffect(65);
			hangUpPhone();
			say(92, 42);
			break;
		case 43:
			say(92, 43);
			break;
		case 50:
			callFather();
			break;
		case 51:
		case 52:
			say(92, number);
			break;
		}
		if (_npcFrame != 146)
			hangUpPhone();
	}

	enter(kCabinBedroom, Common::Point(537, 565), 5);
	animate(10, 149, 166);
}

void RunawayEngine::callBarry() {
	byte *flags = _state.flags;
	if (!flags[kCalledBarry]) {
		say(92, 10);
		dialPhone(true);
		say(95, 0, true);
		say(94, 0);
		say(95, 1, true);
		say(94, 2, true);
		say(95, 2);
		say(94, 3, true);
		say(95, 3);
		say(94, 4, true);
		flags[kCalledBarry] = 1;
	} else {
		dialPhone(false);
		say(95, 5, true);
	}

	Common::Array<Choice> topics;
	topics.push_back(Choice(94, 6));
	topics.push_back(Choice(94, flags[kAskedBarry] ? 9 : 8));
	if (flags[kAskedIdentity])
		topics.push_back(Choice(94, 10));
	if (flags[kAskedVisitors]) {
		topics.push_back(Choice(94, 11));
		topics.push_back(Choice(94, 12));
	}
	topics.push_back(Choice(94, 14));
	while (running()) {
		const int topic = chooseTopic(topics);
		if (topic < 0)
			return;
		say(95, topic == 9 ? 8 : topic, true);
		switch (topic) {
		case 6:
			topics.insert_at(0, Choice(94, 7));
			break;
		case 8:
			flags[kAskedBarry] = 1;
			break;
		case 9:
			if (!flags[kAskedIdentity])
				topics.insert_at(topics.size() - 1, Choice(94, 10));
			flags[kAskedIdentity] = 1;
			break;
		case 10:
			if (!flags[kAskedVisitors]) {
				topics.insert_at(topics.size() - 1, Choice(94, 11));
				topics.insert_at(topics.size() - 1, Choice(94, 12));
				flags[kAskedVisitors] = 1;
			}
			break;
		case 12:
			if (!flags[kToldPolice]) {
				say(95, 13, true);
				flags[kToldPolice] = 1;
			}
			break;
		case 14:
			say(95, 15 + _random.getRandomBit(), true);
			return;
		}
	}
}

void RunawayEngine::callBennett() {
	byte *flags = _state.flags;
	if (flags[kGabboAtBridge]) {
		say(92, 21);
		flags[kCalledPhoneCompany] = 1;
		return;
	}
	if (!flags[kCalledBennett])
		say(92, 20);
	dialPhone(false);
	say(95, 20, true);
	if (!flags[kCalledBennett]) {
		say(94, 20);
		say(95, 21, true);
		say(94, 21);
		if (flags[kSheriffTopic] == 4)
			say(95, 22, true);
		flags[kCalledBennett] = 1;
	}

	Common::Array<Choice> topics;
	topics.push_back(Choice(94, 23));
	topics.push_back(Choice(94, 25));
	// The phone checks a different flag from the one set by looking at
	// the raincoat. Let Gina remember the movie title in restored mode.
	const bool raincoat = _restoredContent && flags[kSeenRaincoat] && !flags[kAskedConference];
	topics.push_back(Choice(94, raincoat ? 27 : 30));
	if (flags[kSheriffTopic] == 4 && (flags[kReadGloves] || flags[kCalledBarry] || flags[kReadPendant]))
		topics.push_back(Choice(94, 31));
	topics.push_back(Choice(94, 32));
	while (running()) {
		const int topic = chooseTopic(topics);
		if (topic < 0)
			return;
		switch (topic) {
		case 23:
		case 25:
			say(95, topic, true);
			say(94, topic + 1);
			say(95, topic + 1, true);
			break;
		case 27:
			animate(4, 271, 274);
			_npcFrame = 274;
			say(95, 28, true);
			say(94, 28);
			animate(4, 273, 271);
			_npcFrame = 226;
			flags[kAskedConference] = 1;
			break;
		case 30:
			animate(4, 245, 248);
			_npcFrame = 248;
			playMovie("DATAVC18.000");
			say(95, 30, true);
			animate(4, 247, 245);
			_npcFrame = 226;
			break;
		case 31: {
			say(95, 31, true);
			Common::Array<Choice> names;
			if (flags[kReadGloves])
				names.push_back(Choice(94, 33));
			if (flags[kCalledBarry])
				names.push_back(Choice(94, 35));
			if (flags[kReadPendant])
				names.push_back(Choice(94, 36));
			const int name = chooseTopic(names);
			if (name < 0)
				return;
			byte &reported = flags[name == 36 ? kReportedNickname : name == 33 ? kTriedHurricane : kTriedNickname];
			say(95, reported ? 34 : 33, true);
			reported = 1;
			break;
		}
		case 32:
			say(95, 32, true);
			return;
		}
	}
}

void RunawayEngine::callPhoneCompany() {
	dialPhone(false);
	say(95, 40, true);
	// The keypad is live while WinquiPhone reads out the options.
	const Common::Array<Choice> prompts[] = {
		{{95, 41}, {95, 42}, {95, 43}, {95, 44}, {95, 45}},
		{{95, 60}, {95, 61}, {95, 62}, {95, 63}},
		{{95, 65}, {95, 66}, {95, 63}},
		{{95, 67}, {95, 68}, {95, 63}},
		{{95, 70}, {95, 71}, {95, 63}},
		{{95, 72}, {95, 73}, {95, 63}}
	};
	for (uint level = 0; level < ARRAYSIZE(prompts) && running(); ++level) {
		Common::Array<Choice> keys;
		for (uint i = 0; i < (level ? 3U : 5U); ++i)
			keys.push_back(Choice(94, 50 + i));
		const int key = choose(keys, false, false, 0, prompts[level]);
		if (key < 0)
			return;
		animate(4, 225, 217);
		animate(4, 189, 197);
		animate(4, 217, 225);
		if (!level && key < 3) {
			say(95, 46 + key, true);
			if (key < 2) {
				hangUpPhone();
				say(94, 46 + key);
				return;
			}
			break;
		}
		if (key == (level ? 2 : 4))
			break;
		if (level == 1 && key == 0) {
			say(95, 64, true);
			break;
		}
		if (level == 5) {
			say(95, 74, true);
			waitMovie(5000);
			say(95, 75, true);
		}
	}
	say(95, 49, true);
}

void RunawayEngine::callFather() {
	byte &calls = _state.flags[kCalledFather];
	if (!calls)
		say(92, 50);
	dialPhone(false);
	if (!calls) {
		say(95, 80, true);
		say(94, 80);
		say(95, 81, true);
		hangUpPhone();
		say(94, 81);
		say(94, 82);
		calls = 1;
		return;
	}
	if (calls == 1) {
		say(95, 82, true);
		calls = 2;
	}
	say(95, 83, true);
	Common::Array<Choice> topics;
	for (uint i = 85; i <= 89; ++i)
		topics.push_back(Choice(94, i));
	while (running()) {
		const int topic = chooseTopic(topics);
		if (topic < 0)
			return;
		say(95, topic, true);
		if (topic == 89)
			return;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
