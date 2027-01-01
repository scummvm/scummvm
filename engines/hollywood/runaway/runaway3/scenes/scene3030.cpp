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

class Scene3030 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void dialPhone(RunawayEngine &vm, bool redial);
	static void hangUpPhone(RunawayEngine &vm);
	static void callBarry(RunawayEngine &vm);
	static void callBennett(RunawayEngine &vm);
	static void callPhoneCompany(RunawayEngine &vm);
	static void callFather(RunawayEngine &vm);
};

static const Scene3030 kPhoneCallScene;

// The close-up shares its conversations with the bedroom.
const Room kScene3030 = {kPhoneCall, 1280, 720, 6, "RESOURCE.C03", 0, 0, 0, kPhoneCallScene};

void Scene3030::enter(RunawayEngine &vm, uint) const {
	vm.enter(kPhoneCall, Common::Point(), 0);
	vm._npcFrame = 146;
	byte *flags = vm._state.flags;
	if (flags[kCallsMade] < 3 || vm._random.getRandomNumber(3) == 0)
		vm.say(90, 0);

	Common::Array<Choice> numbers;
	if (!flags[kGabboAtBridge]) {
		numbers.push_back(Choice(93, flags[kAskedJudge] ? 2 : 0));
		numbers.push_back(Choice(93, flags[kCalledBarry] ? 11 : 10));
	}
	numbers.push_back(Choice(93, flags[kCalledPhoneCompany] ? 30 : 20));
	if (flags[kGabboAtBridge]) {
		static const byte contacts[] = {43, 50, 51, 52};
		byte &index = flags[kNextCall];
		const uint contact = index < 4 ? index++ : vm._random.getRandomNumber(9) < 6 ? 1 : 2 + vm._random.getRandomBit();
		numbers.push_back(Choice(93, contacts[contact]));
	} else {
		numbers.push_back(Choice(93, flags[kCalledGabbo] ? 43 : 40));
		flags[kCalledGabbo] ^= 1;
	}
	numbers.push_back(Choice(92, 53)); // Hang up without calling anyone.

	while (vm.running() && numbers.size() > 1) {
		const int selected = vm.choose(numbers, false, false);
		if (selected < 0 || numbers[selected].row == 92)
			break;
		const uint number = numbers[selected].variant;
		numbers.remove_at(selected);
		switch (number) {
		case 0: // Redial the last outgoing number.
		case 2: // Call Judge Whitley's office.
			if (!flags[kAskedJudge] || !vm._random.getRandomNumber(3)) {
				if (!flags[kAskedJudge])
					vm.say(92, 0);
				dialPhone(vm, true);
				vm.say(93, 1, true);
				hangUpPhone(vm);
				vm.animate(4, 189, 197);
				vm.say(92, 1);
			} else {
				vm.say(92, 2);
			}
			flags[kAskedJudge] = 1;
			break;
		case 10: // Return the last incoming call.
		case 11: // Call Barry.
			callBarry(vm);
			break;
		case 20: // Call Bennett.
			callBennett(vm);
			break;
		case 30: // Call the telephone company.
			callPhoneCompany(vm);
			break;
		case 40: // Call Gabbo.
			dialPhone(vm, false);
			vm._audio.play(vm.soundBank(), 71, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 190, true, vm._random.getRandomNumber(19999));
			vm.say(93, 41, true);
			vm.say(92, 41);
			vm.say(93, 42, true);
			vm._ambientVoice.stop();
			vm.playEffect(65);
			hangUpPhone(vm);
			vm.say(92, 42);
			break;
		case 43: // Try to call Brian.
			vm.say(92, 43);
			break;
		case 50: // Call George Timmins.
			callFather(vm);
			break;
		case 51: // Call the pizza place.
		case 52: // Call Gina's own number.
			vm.say(92, number);
			break;
		}
		if (vm._npcFrame != 146)
			hangUpPhone(vm);
	}

	vm.enter(kCabinBedroom, Common::Point(537, 565), 5);
	vm.animate(10, 149, 166);
}

void Scene3030::draw(RunawayEngine &vm) const {
	uint frame = vm._animation == 4 ? vm._frame : vm._npcFrame;
	if (vm._animation < 0 && vm._speaking && !vm._npc)
		frame = (vm._npcFrame == 146 ? 198 : vm._npcFrame) + vm.mouthFrame();
	vm.drawAnimation(4, frame);
	if (vm._state.flags[kLaptopConnected])
		vm.drawAnimation(5, 0);
}

void Scene3030::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool) const {
	if (chunk == 4) {
		if (frame == 192)
			vm.playEffect(65);
		else if (frame == 148 || (frame >= 153 && frame <= 185 && (frame - 153) % 4 == 0))
			vm.playEffect(66 + vm._random.getRandomNumber(3));
	}
}

void Scene3030::dialPhone(RunawayEngine &vm, bool redial) {
	vm.animate(4, redial ? 189 : 147, redial ? 197 : 187);
	vm.animate(4, 217, 226);
	vm._npcFrame = 226;
	vm.playEffect(70);
	vm.waitMovie(3000 + vm._random.getRandomNumber(2999));
	vm._effect.stop();
}

void Scene3030::hangUpPhone(RunawayEngine &vm) {
	if (vm._npcFrame == 248)
		vm.animate(4, 247, 245);
	else if (vm._npcFrame == 274)
		vm.animate(4, 273, 271);
	vm.animate(4, 225, 217);
	vm._npcFrame = 146;
}

void Scene3030::callBarry(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kCalledBarry]) {
		vm.say(92, 10);
		dialPhone(vm, true);
		vm.say(95, 0, true);
		vm.say(94, 0);
		vm.say(95, 1, true);
		vm.say(94, 2, true);
		vm.say(95, 2);
		vm.say(94, 3, true);
		vm.say(95, 3);
		vm.say(94, 4, true);
		flags[kCalledBarry] = 1;
	} else {
		dialPhone(vm, false);
		vm.say(95, 5, true);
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
	while (vm.running()) {
		const int topic = vm.chooseTopic(topics);
		if (topic < 0)
			return;
		vm.say(95, topic == 9 ? 8 : topic, true);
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
				vm.say(95, 13, true);
				flags[kToldPolice] = 1;
			}
			break;
		case 14:
			vm.say(95, 15 + vm._random.getRandomBit(), true);
			return;
		}
	}
}

void Scene3030::callBennett(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (flags[kGabboAtBridge]) {
		vm.say(92, 21);
		flags[kCalledPhoneCompany] = 1;
		return;
	}
	if (!flags[kCalledBennett])
		vm.say(92, 20);
	dialPhone(vm, false);
	vm.say(95, 20, true);
	if (!flags[kCalledBennett]) {
		vm.say(94, 20);
		vm.say(95, 21, true);
		vm.say(94, 21);
		if (flags[kSheriffTopic] == 4)
			vm.say(95, 22, true);
		flags[kCalledBennett] = 1;
	}

	Common::Array<Choice> topics;
	topics.push_back(Choice(94, 23));
	topics.push_back(Choice(94, 25));
	// The phone checks a different flag from the one set by looking at
	// the raincoat. Let Gina remember the movie title in restored mode.
	const bool raincoat = vm._restoredContent && flags[kSeenRaincoat] && !flags[kAskedConference];
	topics.push_back(Choice(94, raincoat ? 27 : 30));
	if (flags[kSheriffTopic] == 4 && (flags[kReadGloves] || flags[kCalledBarry] || flags[kReadPendant]))
		topics.push_back(Choice(94, 31));
	topics.push_back(Choice(94, 32));
	while (vm.running()) {
		const int topic = vm.chooseTopic(topics);
		if (topic < 0)
			return;
		switch (topic) {
		case 23:
		case 25:
			vm.say(95, topic, true);
			vm.say(94, topic + 1);
			vm.say(95, topic + 1, true);
			break;
		case 27:
			vm.animate(4, 271, 274);
			vm._npcFrame = 274;
			vm.say(95, 28, true);
			vm.say(94, 28);
			vm.animate(4, 273, 271);
			vm._npcFrame = 226;
			flags[kAskedConference] = 1;
			break;
		case 30:
			vm.animate(4, 245, 248);
			vm._npcFrame = 248;
			vm.playMovie("DATAVC18.000");
			vm.say(95, 30, true);
			vm.animate(4, 247, 245);
			vm._npcFrame = 226;
			break;
		case 31: {
			vm.say(95, 31, true);
			Common::Array<Choice> names;
			if (flags[kReadGloves])
				names.push_back(Choice(94, 33));
			if (flags[kCalledBarry])
				names.push_back(Choice(94, 35));
			if (flags[kReadPendant])
				names.push_back(Choice(94, 36));
			const int name = vm.chooseTopic(names);
			if (name < 0)
				return;
			byte &reported = flags[name == 36 ? kReportedNickname : name == 33 ? kTriedHurricane : kTriedNickname];
			vm.say(95, reported ? 34 : 33, true);
			reported = 1;
			break;
		}
		case 32:
			vm.say(95, 32, true);
			return;
		}
	}
}

void Scene3030::callPhoneCompany(RunawayEngine &vm) {
	dialPhone(vm, false);
	vm.say(95, 40, true);
	// The keypad is live while WinquiPhone reads out the options.
	const Common::Array<Choice> prompts[] = {
		{{95, 41}, {95, 42}, {95, 43}, {95, 44}, {95, 45}},
		{{95, 60}, {95, 61}, {95, 62}, {95, 63}},
		{{95, 65}, {95, 66}, {95, 63}},
		{{95, 67}, {95, 68}, {95, 63}},
		{{95, 70}, {95, 71}, {95, 63}},
		{{95, 72}, {95, 73}, {95, 63}}
	};
	for (uint level = 0; level < ARRAYSIZE(prompts) && vm.running(); ++level) {
		Common::Array<Choice> keys;
		for (uint i = 0; i < (level ? 3U : 5U); ++i)
			keys.push_back(Choice(94, 50 + i));
		const int key = vm.choose(keys, false, false, 0, prompts[level]);
		if (key < 0)
			return;
		vm.animate(4, 225, 217);
		vm.animate(4, 189, 197);
		vm.animate(4, 217, 225);
		if (!level && key < 3) {
			vm.say(95, 46 + key, true);
			if (key < 2) {
				hangUpPhone(vm);
				vm.say(94, 46 + key);
				return;
			}
			break;
		}
		if (key == (level ? 2 : 4))
			break;
		if (level == 1 && key == 0) {
			vm.say(95, 64, true);
			break;
		}
		if (level == 5) {
			vm.say(95, 74, true);
			vm.waitMovie(5000);
			vm.say(95, 75, true);
		}
	}
	vm.say(95, 49, true);
}

void Scene3030::callFather(RunawayEngine &vm) {
	byte &calls = vm._state.flags[kCalledFather];
	if (!calls)
		vm.say(92, 50);
	dialPhone(vm, false);
	if (!calls) {
		vm.say(95, 80, true);
		vm.say(94, 80);
		vm.say(95, 81, true);
		hangUpPhone(vm);
		vm.say(94, 81);
		vm.say(94, 82);
		calls = 1;
		return;
	}
	if (calls == 1) {
		vm.say(95, 82, true);
		calls = 2;
	}
	vm.say(95, 83, true);
	Common::Array<Choice> topics;
	for (uint i = 85; i <= 89; ++i)
		topics.push_back(Choice(94, i));
	while (vm.running()) {
		const int topic = vm.chooseTopic(topics);
		if (topic < 0)
			return;
		vm.say(95, topic, true);
		if (topic == 89)
			return;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
