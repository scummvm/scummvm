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

class Scene2160 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 2; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static bool mickeyQuiz(RunawayEngine &vm, uint topic);
	static bool mickeyQuestions(RunawayEngine &vm, uint identity);
	static void changeChannels(RunawayEngine &vm);
};

static const Scene2160 kTelevisionScene;

const Room kScene2160 = {kTelevision, 1280, 720, 10, "RESOURCE.B16", 0, 1, 0, kTelevisionScene};

void Scene2160::enter(RunawayEngine &vm, uint) const {
	byte &met = vm._state.flags[kMetMickey];
	vm.animate(5, 0, 10);
	if (met)
		vm.say(91, 0, true);
	else
		vm.playMovieRange("DATAVB11.000", 140, 196);

	while (vm.running()) {
		// Two of the possible introductions change each time Mickey resets.
		static const byte names[] = {0, 5, 10, 13, 16, 20, 22, 25, 27, 30, 33};
		const uint first = vm._random.getRandomNumber(8);
		uint second = vm._random.getRandomNumber(7);
		if (second >= first)
			++second;
		Common::Array<Choice> identities = {{92, 5}};
		identities.push_back({92, names[first ? first + 1 : 0]});
		identities.push_back({92, names[second ? second + 1 : 0]});
		identities.push_back({92, 40});
		identities.push_back({92, 41});
		int name = vm.chooseTopic(identities);
		if (name < 0 || name == 41) {
			if (name == 41)
				vm.say(93, !met || !vm._random.getRandomNumber(3) ? 41 : 42, true);
			break;
		}
		uint identity = 0;
		if (!name) {
			vm.say(93, 0, true);
			vm.say(93, 1, true);
			vm.say(93, 2, true);
		} else if (name != 40) {
			while (identity + 1 < ARRAYSIZE(names) && names[identity] != (uint)name)
				++identity;
			vm.say(93, name, true);
			if (name == 22)
				vm.say(93, 23, true);
			if (identity <= 3 || name == 22)
				vm.say(93, 6, true);
		}
		if (mickeyQuestions(vm, identity))
			break;
		vm.playMovie("DATAVB11.000");
	}
	met = 1;
	vm.animate(5, 123, 131);
}

void Scene2160::draw(RunawayEngine &vm) const {
	uint frame = 11;
	if (vm._animation == 5) {
		frame = vm._frame;
	} else if (vm._speaking && !vm._npc) {
		frame += vm.mouthFrame();
	} else if (!vm._busy) {
		const uint idle = (vm._time / RunawayEngine::kChapter2FrameTime) % 310;
		if (idle < 20)
			frame = 30 + idle;
		else if (idle >= 155 && idle < 174)
			frame = 51 + idle - 155;
	}
	// The cushion compresses as Brian sits down, then springs back as he leaves.
	const uint cushion = frame < 5 ? 0 : frame < 8 ? frame - 4 : frame < 128 ? 3 : 4;
	vm.drawAnimation(6, cushion);
	vm.drawAnimation(5, frame);
	if (vm._state.flags[kHospitalPhase]) {
		vm.drawAnimation(8, 0);
		vm.drawAnimation(7, vm._speaking && vm._npc ? 25 + vm.mouthFrame() : 25);
	} else if (frame < 71 || frame > 121) {
		vm.drawAnimation(9, 0);
	}
}

void Scene2160::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	if (item) {
		if (spot == 1) { // Leave an item in the recreation room.
			static const byte replies[] = {2, 3, 5};
			vm.speak(277000 + 10 * replies[vm._random.getRandomNumber(2)]);
		} else if (item == kWeight || item == kMachete) { // Hit the remote with the weight or machete.
			vm.say(8, vm._random.getRandomBit());
		} else if (item == kFunnel) { // Use the funnel on the remote.
			vm.speak(279000 + 10 * vm._random.getRandomBit());
		} else if (item == kFlower || item == kBox) { // Use the flower or box on the remote.
			// The original calls the inventory description of the hose here.
			if (vm._restoredContent)
				vm.inventoryLine(item == kFlower ? 32 : 33, 0);
			else
				vm.speak(214000);
		} else { // Use another item on the remote.
			vm.refuse();
		}
	} else if (verb == kLook) { // Look at the recreation room or remote.
		vm.say(spot + 1, vm._random.getRandomNumber(2));
	} else if (spot == 1) { // Return to the recreation room.
		vm.animate(5, 123, 131);
		vm.enter(kRecreation, Common::Point(645, 480), 5);
	} else { // Change channels with the remote.
		changeChannels(vm);
	}
}

uint Scene2160::exitDirection(const RunawayEngine &, byte, bool left, bool &turn) const {
	turn = true;
	return left ? 14 : 2;
}

void Scene2160::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{5, 4, 38}, {5, 124, 39}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

// Mickey forgets the entire conversation on a wrong or late answer.
// Each missing word has its own prompt, including the follow-up questions.
bool Scene2160::mickeyQuiz(RunawayEngine &vm, uint topic) {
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
		vm.say(q.row + 1, q.prompt, true);
		const int choice = vm.choose(options, false, true, 10000);
		if (choice < 0)
			return false;
		if (options[choice].variant == 16) {
			vm.say(97, 16, true);
			return true;
		}
		if (options[choice].variant != q.answer)
			return false;
		vm.say(q.row + 1, q.row == 96 && q.answer == 31 ? 32 : q.answer, true);
		if (topic == 51 && q.row == 96) {
			vm.playMovie("DATAVB17.000");
			vm.say(97, 97, true);
			vm._state.flags[kAskedMickey] = 1;
		}
	}
	if (topic == 51) {
		vm.say(98, 4);
		vm.say(99, 4, true);
		vm._state.flags[kKnowsPill] = 1;
	} else if (topic != 6) {
		vm.say(97, 85, true);
	}
	return true;
}

bool Scene2160::mickeyQuestions(RunawayEngine &vm, uint identity) {
	static const byte future[] = {30, 30, 34, 33, 30, 30, 32, 30, 31, 30, 35};
	static const byte location[] = {0, 21, 22, 23, 24, 25, 0, 26, 0, 0, 0};
	byte *flags = vm._state.flags;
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
	topics.push_back({94, 50 + 10 * vm._random.getRandomBit()});
	while (vm.running() && !topics.empty()) {
		int topic = vm.chooseTopic(topics);
		if (topic < 0) {
			vm.say(94, 50);
			return true;
		}
		if (topic == 0 || topic == 5) {
			vm.say(95, flags[kAskedShow] == 2 ? 4 : topic, true);
			if (topic == 0 && (identity == 1 || identity == 4 || identity == 5))
				vm.say(95, identity == 1 ? 1 : identity - 2, true);
			if (topic == 5 && identity == 4)
				vm.say(95, 6, true);
			if (!flags[kAskedShow])
				addExam();
			if (flags[kAskedShow] < 3)
				++flags[kAskedShow];
		} else if (topic == 10) {
			vm.say(95, identity == 4 ? 11 : 10, true);
			Common::Array<Choice> show = {{96, 0}, {96, 1}, {96, 2}, {96, 6}, {96, 7}, {96, 8}};
			while (vm.running() && !show.empty()) {
				int question = vm.chooseTopic(show);
				if (question < 0)
					return true;
				vm.say(97, question, true);
				if (question == 8)
					break;
				if (question == 2)
					vm.say(97, 3 + vm._random.getRandomNumber(2), true);
				if (question == 6 && !mickeyQuiz(vm, 6))
					return false;
			}
		} else if (topic >= 15 && topic <= 17) {
			vm.say(95, 15, true);
			if (topic == 15) {
				Common::Array<Choice> intro = {{96, 40}, {96, 42}, {96, 43}};
				const int choice = vm.chooseTopic(intro);
				if (choice < 0)
					return true;
				if (choice == 43) {
					vm.say(97, 43, true);
					continue;
				}
				if (choice == 40)
					vm.say(97, 40, true);
				vm.say(97, 41, true);
			}
			const bool medicated = flags[kHospitalPhase] == kMedicated;
			Common::Array<Choice> drugs = {{96, medicated ? 51u : 50u}, {96, 55 + vm._random.getRandomNumber(2)}};
			if (flags[kAskedExam])
				drugs.push_back({96, vm._random.getRandomBit() ? 60u : 62u});
			else
				drugs.push_back({96, 63});
			flags[kAskedExam] = 1;
			drugs.push_back({96, 43});
			while (vm.running() && !drugs.empty()) {
				const int drug = vm.chooseTopic(drugs);
				if (drug < 0)
					return true;
				vm.say(97, drug == 60 ? 61 : drug, true);
				if (drug == 43)
					break;
				if (drug == 60 || drug == 62)
					continue;
				if (!mickeyQuiz(vm, drug))
					return false;
				if (drug == 51 && flags[kKnowsPill])
					return true;
			}
		} else if (topic == 20 || topic == 21) {
			if (topic == 20 || location[identity])
				vm.say(95, topic == 20 ? 20 : location[identity], true);
			if (topic == 21)
				vm.say(95, 27, true);
			flags[kAskedFuture] = topic == 20 ? 1 : 2;
		} else if (topic == 30) {
			vm.say(95, future[identity], true);
			flags[kAskedFuture] = vm._random.getRandomBit();
			Common::Array<Choice> predictions = {{98, 50}, {98, 56}, {96, 58}, {98, 60}};
			while (vm.running() && !predictions.empty()) {
				const int choice = vm.chooseTopic(predictions);
				if (choice < 0)
					return true;
				if (choice == 60)
					break;
				vm.say(99, choice == 57 ? 56 : choice, true);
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
			vm.say(95, topic, true);
			if (topic == 46)
				return false;
			if (topic >= 42)
				topics.insert_at(0, {94, (uint)topic + 1});
		} else {
			vm.say(95, !identity ? 59 : identity == 10 ? 58 : 49 + identity, true);
			return true;
		}
	}
	return true;
}

void Scene2160::changeChannels(RunawayEngine &vm) {
	vm.speak(1005000 + 10 * vm._random.getRandomNumber(2));
	vm.animate(5, 71, 82);
	byte &channel = vm._state.flags[kTVChannel];
	// The remote alternates between stations with speech and instrumental clips.
	for (int left = vm._random.getRandomNumberRng(2, 9); vm.running() && left > 0; --left) {
		vm.animate(5, 102, 109);
		vm._ambientVoice.stop();
		vm._effect.stop();
		channel = channel ? 0 : vm._random.getRandomNumberRng(1, 8);
		if (left == 1)
			break;

		uint duration = vm._random.getRandomNumberRng(500, 2499);
		if (!channel) {
			vm.playEffect(30 + vm._random.getRandomNumber(6));
		} else {
			uint variant;
			switch (channel) {
			case 1:
				variant = vm._state.flags[kTVDocumentary];
				vm._state.flags[kTVDocumentary] = (variant + 1) % 8;
				vm.playEffect(37);
				duration = vm._random.getRandomNumberRng(3000, 5999);
				break;
			case 2:
				variant = 10 + vm._state.flags[kTVFilm];
				duration = vm._state.flags[kTVFilm] ? vm._random.getRandomNumberRng(100, 2099) : 12500;
				vm._state.flags[kTVFilm] = 1;
				break;
			case 3: variant = 30; break;
			case 4: variant = 31 + vm._random.getRandomBit(); break;
			case 5: variant = 33; break;
			case 6: variant = 34; break;
			case 7:
				variant = 35 + vm._random.getRandomBit();
				duration = vm._random.getRandomNumberRng(500, 1499);
				break;
			default:
				variant = 20;
				duration = vm._random.getRandomNumberRng(7000, 11999);
				break;
			}
			const int index = vm._audio.findLine(295000 + 10 * variant);
			if (index >= 0)
				vm._audio.play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, vm._ambientVoice, 190);
		}
		vm._animation = 5;
		vm._frame = 83;
		const uint32 start = vm._system->getMillis();
		while (vm.running() && vm._system->getMillis() - start < duration && !vm.poll(false))
			vm.tick();
		vm._animation = -1;
	}
	vm.animate(5, 111, 121);
	vm.say(4, vm._random.getRandomNumber(3));
}

} // End of namespace Runaway3
} // End of namespace Hollywood
