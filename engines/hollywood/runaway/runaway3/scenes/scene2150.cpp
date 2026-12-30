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

class Scene2150 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	int musicTrack(RunawayEngine &vm) const override;

private:
	static void palmerDismissal(RunawayEngine &vm, bool timedOut);
	static void giveChips(RunawayEngine &vm);
	static void palmerReturnDialogue(RunawayEngine &vm);
};

static const Scene2150 kPalmerScene;

const Room kScene2150 = {kPalmer, 1280, 720, 9, "RESOURCE.B15", 0, 0, 0, kPalmerScene};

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

void Scene2150::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kGiveChips) {
		giveChips(vm);
		return;
	}
	vm.enter(kPalmer, Common::Point(), 0);
	vm._palmerBackgroundTime = vm._palmerGestureTime = 0;
	byte *flags = vm._state.flags;
	if (flags[kHospitalPhase] == kMedicated) {
		palmerReturnDialogue(vm);
		return;
	}
	const uint greeting = vm._random.getRandomBit();
	vm.animate(5, 85, 91, -1, vm.lineId(90, greeting));
	vm.say(91, greeting, true);

	byte &asked = flags[kPalmerTopics];
	byte &repeated = flags[kPalmerRepeats];
	auto reply = [&](uint row, uint variant, byte question, bool lean) {
		if (question && (asked & question)) {
			const uint chance = question == kPalmerClamp ? 50 : 75;
			if (!(repeated & question) || vm._random.getRandomNumber(99) < chance) {
				++variant;
				lean = question != kPalmerClamp;
			}
			repeated |= question;
		}
		asked |= question;
		if (lean) {
			vm.animate(5, 19, 26);
			vm._npcFrame = 27;
		}
		vm.say(row, variant, true);
		if (lean) {
			vm.animate(5, 46, 50);
			vm._npcFrame = 0;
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
			topics.push_back({92, earlier[vm._random.getRandomNumber(ARRAYSIZE(earlier) - 1)]});
		}
		topics.push_back({92, 12});
		if (asked & kPalmerInnocence)
			topics.push_back({92, 13});
		topics.push_back({92, 14});
		if (flags[kSeenOffice])
			topics.push_back({92, 15});
	}
	topics.push_back({92, 20 + vm._random.getRandomBit()});
	Common::Array<Choice> questions, accident;
	while (vm.running() && !topics.empty()) {
		Common::Array<Choice> &options = !accident.empty() ? accident : !questions.empty() ? questions : topics;
		vm._palmerDelay = vm._random.getRandomNumberRng(26, 64);
		const uint32 start = vm._system->getMillis();
		vm._palmerGestureTime = vm._random.getRandomBit() ? start + 9000 : 0;
		const uint timeout = 16000;
		const int selected = options.size() == 1 ? 0 : vm.choose(options, false, false, timeout);
		vm._palmerGestureTime = 0;
		vm._npcFrame = 0;
		if (selected < 0) {
			if (vm._system->getMillis() - start >= timeout) {
				palmerDismissal(vm, true);
			} else {
				vm.say(98, 0);
				vm.say(99, 0, true);
			}
			break;
		}

		const Choice choice = options.remove_at(selected);
		const uint topic = choice.variant;
		if (choice.row == 94 && topic == 40)
			vm._palmerGestureTime = vm._system->getMillis() + 4000;
		vm.say(choice.row, topic);
		if (choice.row == 96) {
			if (topic == 4)
				accident.clear();
			else
				reply(97, topic, topic == 2 ? kPalmerAccident : 0, false);
			continue;
		}
		if (choice.row == 94) {
			if (topic == 23) {
				palmerDismissal(vm, false);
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
			if (vm._restoredContent)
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
	vm.enter(kRecreation, Common::Point(922, 505), 1);
	vm._palmerWindow = 48;
	vm._palmerFrame = 45;
}

void Scene2150::advance(RunawayEngine &vm, bool) const {
	// The background track runs at twice the speed of the two actors.
	if (vm._palmerBackgroundTime && vm._time - vm._palmerBackgroundTime >= 59 * 40)
		vm._palmerBackgroundTime = 0;
	if (!vm._palmerBackgroundTime && !vm._random.getRandomNumber(49))
		vm._palmerBackgroundTime = vm._time;

	if (vm._state.flags[kHospitalPhase] == kMedicated)
		return;
	if (vm._npcFrame == 66) {
		vm._palmerWait = vm._palmerWait < 4 ? vm._palmerWait + 1 : 4 + (vm._palmerWait + 1) % 14;
		return;
	}
	if (vm._choices.empty())
		return;
	if (vm._palmerDelay) {
		--vm._palmerDelay;
	} else if (!vm._npcFrame) {
		vm._npcFrame = 93 + vm._random.getRandomNumber(3);
		vm._palmerWait = 3;
	} else if (!--vm._palmerWait) {
		vm._npcFrame = 0;
		vm._palmerDelay = vm._random.getRandomNumberRng(26, 64);
	}
}

void Scene2150::draw(RunawayEngine &vm) const {
	const bool guard = vm._state.flags[kHospitalPhase] == kMedicated;
	const uint mouth = vm._speaking ? vm.mouthFrame() : 0;
	const uint actor = guard ? 7 : 5;
	vm.drawAnimation(actor, vm._animation == (int)actor ? vm._frame : vm._npcFrame + (vm._npc ? mouth : 0));
	if (!guard && vm._npcFrame == 66)
		vm.drawAnimation(6, vm._palmerWait);
	if (vm._palmerBackgroundTime)
		vm.drawAnimation(8, MIN<uint>(58, (vm._time - vm._palmerBackgroundTime) / 40));

	if (!guard && vm._palmerGestureTime && vm._time - vm._palmerGestureTime < 21 * RunawayEngine::kChapter2FrameTime) {
		vm.drawAnimation(4, 41 + (vm._time - vm._palmerGestureTime) / RunawayEngine::kChapter2FrameTime);
		return;
	}
	uint brian = 0;
	if (!guard && vm._animation == 5 && vm._frame >= 53 && vm._frame <= 65)
		brian = MIN<uint>(21, 19 + vm._frame - 53);
	else if (!guard && vm._npcFrame == 66)
		brian = 21;
	vm.drawAnimation(4, brian + (!vm._npc ? mouth : 0));
}

int Scene2150::musicTrack(RunawayEngine &vm) const {
	return vm._state.flags[kHospitalPhase] == kMedicated ? 51 : 50;
}

void Scene2150::palmerDismissal(RunawayEngine &vm, bool timedOut) {
	vm.animate(5, 52, 65);
	vm._npcFrame = 66;
	vm._palmerWait = 0;
	vm.playEffect(65);
	if (timedOut)
		vm.say(99, 1 + vm._random.getRandomNumber(2), true);
	vm.say(94, 24);
	vm._effect.stop();
	if (!timedOut && vm._restoredContent)
		vm.say(95, 23, true);
}

void Scene2150::giveChips(RunawayEngine &vm) {
	vm.enter(kPalmer, Common::Point(), 0);
	vm._palmerBackgroundTime = vm._palmerGestureTime = 0;
	vm.animate(7, 1, 3, -1, vm.lineId(1, 0));
	vm._npcFrame = 4;
	for (uint i = 1; i <= 3; ++i)
		vm.say(1, i, i % 2);
	vm.animate(7, 23, 26, -1, vm.lineId(1, 4));
	vm.animate(7, 28, 35);
	vm._npcFrame = 36;
	vm.say(1, 5, true);
	// The narrator asks where Basco is just before he runs into view.
	vm.playNarratedMovie("DATAVB27.000", 2041, 50, 50);
	if (vm.running())
		vm.startChapter5();
}

void Scene2150::palmerReturnDialogue(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kMetGuard])
		vm.playMovie("DATAVB25.000");
	vm.animate(7, 1, 3);
	vm._npcFrame = 4;
	if (!flags[kMetGuard] && vm.hasRestoredLines(vm.lineId(0, 50), 4)) {
		// Ernie confirms that Palmer gave Brian two identical pills.
		for (uint i = 50; i <= 53; ++i)
			vm.say(0, i, i % 2 == 0);
	}

	Common::Array<Choice> topics = {{82, 0}, {82, !flags[kKnowsPill] ? 10u : flags[kCanGiveChips] ? 30u : 20u},
		{82, flags[kAskedAboutErnie] ? 50u : 40u}, {82, 90}};
	while (vm.running() && !topics.empty()) {
		int variant = vm.chooseTopic(topics);
		if (variant < 0) {
			vm.say(82, 90);
			variant = 90;
		}
		if (variant == 50) {
			byte &story = flags[kAskedElvis];
			vm.say(83, 50 + (story < 4 ? story++ : vm._random.getRandomNumber(3)), true);
		} else {
			vm.say(83, variant, true);
			if (variant == 20) {
				vm.say(82, 21);
				vm.say(83, vm._restoredContent ? 21 : 31, true);
				flags[kCanGiveChips] = 1;
			} else if (variant == 30) {
				if (flags[kPalmerTopics] & kPalmerPayment)
					vm.say(83, 31, true);
				flags[kPalmerTopics] |= kPalmerPayment;
			} else if (variant == 40) {
				vm.say(82, 41);
				vm.say(83, 41, true);
				flags[kAskedAboutErnie] = 1;
			} else if (variant == 90) {
				break;
			}
		}
	}
	vm.enter(kRecreation, Common::Point(922, 505), 1);
	if (!flags[kMetGuard]) {
		flags[kMetGuard] = 1;
		vm.say(0, 31);
		vm.say(0, 32);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
