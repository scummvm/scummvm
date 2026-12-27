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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene2160 = {kTelevision, 1280, 720, 10, "RESOURCE.B16", 0, 1, 0};

void RunawayEngine::drawTelevision() {
	uint frame = 11;
	if (_animation == 5) {
		frame = _frame;
	} else if (_speaking && !_npc) {
		frame += mouthFrame();
	} else if (!_busy) {
		const uint idle = (_time / kChapter2FrameTime) % 310;
		if (idle < 20)
			frame = 30 + idle;
		else if (idle >= 155 && idle < 174)
			frame = 51 + idle - 155;
	}
	// The cushion compresses as Brian sits down, then springs back as he leaves.
	const uint cushion = frame < 5 ? 0 : frame < 8 ? frame - 4 : frame < 128 ? 3 : 4;
	drawAnimation(6, cushion);
	drawAnimation(5, frame);
	if (_state.flags[kHospitalPhase]) {
		drawAnimation(8, 0);
		drawAnimation(7, _speaking && _npc ? 25 + mouthFrame() : 25);
	} else if (frame < 71 || frame > 121) {
		drawAnimation(9, 0);
	}
}

void RunawayEngine::televisionAction(byte spot, Verb verb, byte item) {
	if (item) {
		if (spot == 1) {
			static const byte replies[] = {2, 3, 5};
			speak(277000 + 10 * replies[_random.getRandomNumber(2)]);
		} else if (item == kWeight || item == kMachete) {
			say(8, _random.getRandomBit());
		} else if (item == kFunnel) {
			speak(279000 + 10 * _random.getRandomBit());
		} else if (item == kFlower || item == kBox) {
			// The original calls the inventory description of the hose here.
			if (_restoredContent)
				inventoryLine(item == kFlower ? 32 : 33, 0);
			else
				speak(214000);
		} else {
			refuse();
		}
	} else if (verb == kLook) {
		say(spot + 1, _random.getRandomNumber(2));
	} else if (spot == 1) {
		animate(5, 123, 131);
		enter(kRecreation, Common::Point(645, 480), 5);
	} else {
		changeChannels();
	}
}

// Mickey forgets the entire conversation on a wrong or late answer.
// Each missing word has its own prompt, including the follow-up questions.
bool RunawayEngine::mickeyQuiz(uint topic) {
	struct Question {
		uint topic, row, prompt, answer;
		uint choices[5];
	};
	static const Question questions[] = {
		{6, 96, 10, 14, {11, 12, 13, 14, 15}},
		{6, 96, 20, 23, {21, 22, 23, 24, 25}},
		{6, 96, 30, 31, {31, 33, 34, 35, 36}},
		{50, 96, 70, 73, {71, 72, 73, 74}},
		{50, 96, 80, 84, {81, 82, 83, 84}},
		{51, 96, 90, 92, {91, 92, 98, 99}},
		{51, 98, 0, 3, {1, 2, 3, 5}},
		{55, 98, 10, 14, {11, 12, 13, 14}},
		{56, 98, 20, 22, {20, 21, 22, 24}},
		{57, 98, 30, 31, {31, 32, 33, 34}},
		{63, 98, 40, 43, {41, 42, 43, 44}}
	};
	for (const Question &q : questions) {
		if (q.topic != topic)
			continue;

		Common::Array<Choice> options;
		for (uint v : q.choices) {
			if (v)
				options.push_back({q.row, v});
		}
		if (q.answer != 31 || q.row != 96)
			options.push_back({96, 16});
		say(q.row + 1, q.prompt, true);
		const int choice = choose(options, false, true, 10000);
		if (choice < 0)
			return false;
		if (options[choice].variant == 16) {
			say(97, 16, true);
			return true;
		}
		if (options[choice].variant != q.answer)
			return false;
		say(q.row + 1, q.row == 96 && q.answer == 31 ? 32 : q.answer, true);
		if (topic == 51 && q.row == 96) {
			playMovie("DATAVB17.000");
			say(97, 97, true);
			_state.flags[kAskedMickey] = 1;
		}
	}
	if (topic == 51) {
		say(98, 4);
		say(99, 4, true);
		_state.flags[kKnowsPill] = 1;
	} else if (topic != 6) {
		say(97, 85, true);
	}
	return true;
}

bool RunawayEngine::mickeyQuestions(uint identity) {
	static const byte future[] = {30, 30, 34, 33, 30, 30, 32, 30, 31, 30, 35};
	static const byte location[] = {0, 21, 22, 23, 24, 25, 0, 26, 0, 0, 0};
	byte *flags = _state.flags;
	Common::Array<Choice> topics;
	auto addExam = [&]() {
		topics.push_back({94, 10});
		topics.push_back({94, !flags[kAskedExam] ? 15u : flags[kHospitalPhase] == kPlanningEscape ? 16u : 17u});
	};
	topics.push_back({94, flags[kAskedShow] == 1 ? 5u : 0u});
	if (flags[kAskedShow])
		addExam();
	topics.push_back({94, flags[kAskedFuture] == 2 ? 30u : 20u + flags[kAskedFuture]});
	if (identity >= 2 && identity <= 4)
		topics.push_back({94, 38 + identity});
	topics.push_back({94, 50 + 10 * _random.getRandomBit()});
	while (running() && !topics.empty()) {
		int topic = chooseTopic(topics);
		if (topic < 0) {
			say(94, 50);
			return true;
		}
		if (topic == 0 || topic == 5) {
			say(95, flags[kAskedShow] == 2 ? 4 : topic, true);
			if (topic == 0 && (identity == 1 || identity == 4 || identity == 5))
				say(95, identity == 1 ? 1 : identity - 2, true);
			if (topic == 5 && identity == 4)
				say(95, 6, true);
			if (!flags[kAskedShow])
				addExam();
			if (flags[kAskedShow] < 3)
				++flags[kAskedShow];
		} else if (topic == 10) {
			say(95, identity == 4 ? 11 : 10, true);
			Common::Array<Choice> show = {{96, 0}, {96, 1}, {96, 2}, {96, 6}, {96, 7}, {96, 8}};
			while (running() && !show.empty()) {
				int question = chooseTopic(show);
				if (question < 0)
					return true;
				say(97, question, true);
				if (question == 8)
					break;
				if (question == 2)
					say(97, 3 + _random.getRandomNumber(2), true);
				if (question == 6 && !mickeyQuiz(6))
					return false;
			}
		} else if (topic >= 15 && topic <= 17) {
			say(95, 15, true);
			if (topic == 15) {
				Common::Array<Choice> intro = {{96, 40}, {96, 42}, {96, 43}};
				const int choice = chooseTopic(intro);
				if (choice < 0)
					return true;
				if (choice == 43) {
					say(97, 43, true);
					continue;
				}
				if (choice == 40)
					say(97, 40, true);
				say(97, 41, true);
			}
			const bool medicated = flags[kHospitalPhase] == kMedicated;
			Common::Array<Choice> drugs = {{96, medicated ? 51u : 50u}, {96, 55 + _random.getRandomNumber(2)}};
			if (flags[kAskedExam])
				drugs.push_back({96, _random.getRandomBit() ? 60u : 62u});
			else
				drugs.push_back({96, 63});
			flags[kAskedExam] = 1;
			drugs.push_back({96, 43});
			while (running() && !drugs.empty()) {
				const int drug = chooseTopic(drugs);
				if (drug < 0)
					return true;
				say(97, drug == 60 ? 61 : drug, true);
				if (drug == 43)
					break;
				if (drug == 60 || drug == 62)
					continue;
				if (!mickeyQuiz(drug))
					return false;
				if (drug == 51 && flags[kKnowsPill])
					return true;
			}
		} else if (topic == 20 || topic == 21) {
			if (topic == 20 || location[identity])
				say(95, topic == 20 ? 20 : location[identity], true);
			if (topic == 21)
				say(95, 27, true);
			flags[kAskedFuture] = topic == 20 ? 1 : 2;
		} else if (topic == 30) {
			say(95, future[identity], true);
			flags[kAskedFuture] = _random.getRandomBit();
			Common::Array<Choice> predictions = {{98, 50}, {98, 56}, {96, 58}, {98, 60}};
			while (running() && !predictions.empty()) {
				const int choice = chooseTopic(predictions);
				if (choice < 0)
					return true;
				if (choice == 60)
					break;
				say(99, choice == 57 ? 56 : choice, true);
				if (choice == 55)
					return false;
				if (choice == 56 || choice == 57)
					break;
				if (choice < 55) {
					if (choice == 50)
						predictions[0].variant = 57;
					predictions.insert_at(0, {98, (uint)choice + 1});
				}
			}
		} else if (topic < 50) {
			say(95, topic, true);
			if (topic == 46)
				return false;
			if (topic >= 42)
				topics.insert_at(0, {94, (uint)topic + 1});
		} else {
			say(95, !identity ? 59 : identity == 10 ? 58 : 49 + identity, true);
			return true;
		}
	}
	return true;
}

void RunawayEngine::talkToMickey() {
	byte &met = _state.flags[kMetMickey];
	animate(5, 0, 10);
	if (met)
		say(91, 0, true);
	else
		playMovieRange("DATAVB11.000", 140, 196);

	while (running()) {
		// Two of the possible introductions change each time Mickey resets.
		static const byte names[] = {0, 5, 10, 13, 16, 20, 22, 25, 27, 30, 33};
		const uint first = _random.getRandomNumber(8);
		uint second = _random.getRandomNumber(7);
		if (second >= first)
			++second;
		Common::Array<Choice> identities = {{92, 5}};
		identities.push_back({92, names[first ? first + 1 : 0]});
		identities.push_back({92, names[second ? second + 1 : 0]});
		identities.push_back({92, 40});
		identities.push_back({92, 41});
		int name = chooseTopic(identities);
		if (name < 0 || name == 41) {
			if (name == 41)
				say(93, !met || !_random.getRandomNumber(3) ? 41 : 42, true);
			break;
		}
		uint identity = 0;
		if (!name) {
			say(93, 0, true);
			say(93, 1, true);
			say(93, 2, true);
		} else if (name != 40) {
			while (identity + 1 < ARRAYSIZE(names) && names[identity] != (uint)name)
				++identity;
			say(93, name, true);
			if (name == 22)
				say(93, 23, true);
			if (identity <= 3 || name == 22)
				say(93, 6, true);
		}
		if (mickeyQuestions(identity))
			break;
		playMovie("DATAVB11.000");
	}
	met = 1;
	animate(5, 123, 131);
}

void RunawayEngine::changeChannels() {
	speak(1005000 + 10 * _random.getRandomNumber(2));
	animate(5, 71, 82);
	byte &channel = _state.flags[kTVChannel];
	// The remote alternates between stations with speech and instrumental clips.
	for (int left = _random.getRandomNumberRng(2, 9); running() && left > 0; --left) {
		animate(5, 102, 109);
		_ambientVoice.stop();
		_effect.stop();
		channel = channel ? 0 : _random.getRandomNumberRng(1, 8);
		if (left == 1)
			break;

		uint duration = _random.getRandomNumberRng(500, 2499);
		if (!channel) {
			playEffect(30 + _random.getRandomNumber(6));
		} else {
			uint variant;
			switch (channel) {
			case 1:
				variant = _state.flags[kTVDocumentary];
				_state.flags[kTVDocumentary] = (variant + 1) % 8;
				playEffect(37);
				duration = _random.getRandomNumberRng(3000, 5999);
				break;
			case 2:
				variant = 10 + _state.flags[kTVFilm];
				duration = _state.flags[kTVFilm] ? _random.getRandomNumberRng(100, 2099) : 12500;
				_state.flags[kTVFilm] = 1;
				break;
			case 3: variant = 30; break;
			case 4: variant = 31 + _random.getRandomBit(); break;
			case 5: variant = 33; break;
			case 6: variant = 34; break;
			case 7:
				variant = 35 + _random.getRandomBit();
				duration = _random.getRandomNumberRng(500, 1499);
				break;
			default:
				variant = 20;
				duration = _random.getRandomNumberRng(7000, 11999);
				break;
			}
			const int index = _audio.findLine(295000 + 10 * variant);
			if (index >= 0)
				_audio.play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _ambientVoice, 190);
		}
		_animation = 5;
		_frame = 83;
		const uint32 start = _system->getMillis();
		while (running() && _system->getMillis() - start < duration && !poll(false))
			tick();
		_animation = -1;
	}
	animate(5, 111, 121);
	say(4, _random.getRandomNumber(3));
}

} // End of namespace Runaway3
} // End of namespace Hollywood
