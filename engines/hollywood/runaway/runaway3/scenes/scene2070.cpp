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

class Scene2070 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void gabboIntroduction(RunawayEngine &vm);
	static void gabboReply(RunawayEngine &vm, uint topic);
	static bool gabboReturnDialogue(RunawayEngine &vm);
	static void gabboDialogue(RunawayEngine &vm);
	static void talkToGabbo(RunawayEngine &vm);
};

static const Scene2070 kGabboScene;

const Room kScene2070 = {kGabbo, 1280, 720, 9, "RESOURCE.B07", 2, 0, 0, kGabboScene};

void Scene2070::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance != kChapterOpening) {
		talkToGabbo(vm);
		return;
	}
	vm.enter(kGabbo, Common::Point(), 0);
	if (!vm._state.flags[kHospitalPhase]) {
		gabboIntroduction(vm);
		return;
	}
	vm.playMovie("DATAVB30.000");
	vm._gabboView = 2;
	vm._npcFrame = 33;
	vm._gabboDelay = 1;
	for (uint i = 0; i <= 5; ++i) {
		vm.say(20, i);
		vm.say(21, i, true);
		if (i == 1)
			vm.say(21, 29, true);
	}
	for (uint i = 6; i <= 12; ++i)
		vm.say(20, i);
	vm.say(21, 13, true);
	vm.say(21, 14, true);
	if (!vm.hasItem(kKurganBody))
		vm._state.items.push_back(kKurganBody);
	gabboDialogue(vm);
}

void Scene2070::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._npcFrame < 33)
		++vm._npcFrame;
	if (!vm._gabboDelay || --vm._gabboDelay)
		return;

	// Bias the cut towards the speaker, alternating with the wide shot.
	byte angle;
	do {
		const uint roll = vm._random.getRandomNumber(99);
		if (vm._speaking)
			angle = roll < 60 ? (vm._npc ? 2 : 1) : roll < 90 ? 0 : (vm._npc ? 1 : 2);
		else
			angle = roll < 50 ? 0 : roll < 75 ? 1 : 2;
	} while (angle == vm._gabboView);
	if (!vm.loadBackground(kScene2070, angle)) {
		vm.fail("Cannot load Gabbo's room");
		return;
	}
	vm._gabboView = angle;
	vm._gabboDelay = vm._random.getRandomNumberRng(15, 24);
}

void Scene2070::draw(RunawayEngine &vm) const {
	// Each camera angle has its own pair of actor tracks.
	if (vm._animation == 3 || vm._animation == 5) {
		vm.drawAnimation(vm._animation, vm._frame);
		vm.drawAnimation(vm._animation + 1, vm._animation == 3 ? 33 : 0);
	} else if (vm._gabboView == 0) {
		vm.drawAnimation(3, vm._speaking && !vm._npc ? vm.mouthFrame() : 0);
		vm.drawAnimation(4, 33 + (vm._speaking && vm._npc ? vm.mouthFrame() : 0));
	} else if (vm._gabboView == 1) {
		vm.drawAnimation(5, vm._speaking && !vm._npc ? vm.mouthFrame() : 0);
		vm.drawAnimation(6, 0);
	} else {
		vm.drawAnimation(7, vm._animation == 7 ? vm._frame : 0);
		vm.drawAnimation(8, vm._npcFrame + (vm._npcFrame == 33 && vm._speaking && vm._npc ? vm.mouthFrame() : 0));
	}
}

void Scene2070::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{3, 97, 0}, {3, 107, 0}, {3, 114, 0},
		{5, 104, 0}, {5, 109, 0}, {5, 115, 0}, {7, 122, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene2070::gabboIntroduction(RunawayEngine &vm) {
	vm.playMovie("DATAVB28.000");
	vm._npcFrame = 33;
	vm.say(0, 32);
	vm.say(0, 33, true);
	vm.say(0, 34);
	vm.say(0, 42, true);
	vm.say(0, 43, true);
	vm.say(0, 44);
	vm.say(0, 45, true);
	vm.say(0, 46);
	vm.playMovie("DATAVB31.000");
	vm.say(0, 80);
	vm.say(0, 81, true);
	vm._gabboDelay = 1;
	vm.say(0, 82);
	vm.say(0, 83, true);
	gabboDialogue(vm);
}

void Scene2070::gabboReply(RunawayEngine &vm, uint topic) {
	byte &state = vm._state.flags[kGabboState];
	if (topic == 35) {
		vm.say(11, state == kAskedEscapeCount && vm._random.getRandomNumber(99) >= 25 ? 36 : 35, true);
		// Only the first hospital chapter sets the flag and adds Gabbo's afterthought.
		if (vm._state.flags[kHospitalPhase] == kFirstVisit) {
			state = kAskedEscapeCount;
			if (!vm._random.getRandomNumber(2))
				vm.say(11, 37, true);
		}
	} else {
		vm.say(11, topic, true);
		if (topic == 60)
			vm.say(11, 61, true);
	}
}

bool Scene2070::gabboReturnDialogue(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	Common::Array<Choice> topics;
	if (flags[kHospitalPhase] == kPlanningEscape) {
		topics = {{20, 15}, {20, 16}, {20, 17}, {20, 21}};
	} else {
		if (!flags[kGabboReturn]) {
			vm.say(30, 0);
			vm.say(31, 0, true);
			vm.say(30, 1);
			flags[kGabboReturn] = 1;
		}
		topics.push_back({30, 10});
		topics.push_back({30, flags[kKnowsPill] ? 14u : flags[kAskedAboutPill] ? 13u : 12u});
		topics.push_back({10, 30 + 5 * vm._random.getRandomNumber(5)});
	}
	topics.push_back({10, vm._random.getRandomBit() ? 60u : 65u});
	while (vm.running() && !topics.empty()) {
		const int choice = vm.choose(topics);
		if (choice < 0)
			return false;
		const Choice topic = topics.remove_at(choice);
		const uint variant = topic.variant;
		if (topic.row == 10) {
			gabboReply(vm, variant);
			if (variant >= 60)
				break;
		} else if (topic.row == 30) {
			if (variant == 10) {
				const uint answer = vm._random.getRandomBit();
				vm.say(31, 10 + answer, true);
				if (vm.choose({{30, 20 + answer}, {30, 22 + answer}}) < 0)
					return false;
			} else {
				vm.say(31, variant, true);
				flags[kAskedAboutPill] = 1;
			}
		} else if (variant == 15) {
			Common::Array<Choice> tattoo = {{20, flags[kAskedPen] ? 32u : 30u},
				{20, vm.hasItem(kPen) ? 40u : 33u}, {20, 41}};
			while (vm.running() && !tattoo.empty()) {
				const int next = vm.choose(tattoo);
				if (next < 0)
					return false;
				const uint offer = tattoo.remove_at(next).variant;
				vm.say(21, offer == 32 ? 31 : offer, true);
				if (offer == 41)
					break;
				if (offer == 33) {
					vm.say(20, 34);
					vm.say(21, 34, true);
					vm.take(kPen, vm.lineId(20, 35));
					tattoo.insert_at(0, {20, 40});
				} else if (offer == 30 || offer == 32) {
					flags[kAskedPen] = 1;
					if (offer == 30) {
						vm.say(20, 31);
						vm.say(21, 31, true);
					}
					const int bribe = vm.choose({{20, 50}, {20, 52}, {20, 54}, {20, 55}, {20, 56}, {20, 57}, {20, 60}});
					if (bribe < 0)
						return false;
					static const byte replies[] = {50, 52, 54, 55, 56, 57, 60};
					vm.say(21, replies[bribe], true);
					if (bribe == 5) {
						vm.say(20, 58);
						vm.say(21, 58, true);
						vm.say(20, 59);
					} else if (bribe == 0 || bribe == 4) {
						vm.say(20, 51);
					} else if (bribe == 1 || bribe == 3) {
						vm.say(20, 53);
					}
				}
			}
		} else if (variant == 17) {
			vm.say(21, 17, true);
			if (!flags[kAskedAboutKurgan]) {
				vm.say(21, 18, true);
				vm.say(21, 19, true);
			} else {
				vm.say(21, 20, true);
			}
			flags[kAskedAboutKurgan] = 1;
		} else if (variant == 21) {
			vm.say(21, flags[kAskedAboutEscape] ? 23 : 21, true);
			if (!flags[kAskedAboutEscape])
				vm.say(21, 22, true);
			flags[kAskedAboutEscape] = 1;
		} else {
			vm.say(21, variant, true);
		}
	}
	return true;
}

void Scene2070::gabboDialogue(RunawayEngine &vm) {
	const bool first = !vm._state.flags[kHospitalPhase] && !vm._state.flags[kGabboState];
	bool cancelled = false;
	Common::Array<Choice> options;
	if (vm._state.flags[kHospitalPhase]) {
		cancelled = !gabboReturnDialogue(vm);
	} else {
		options.push_back({10, vm._state.flags[kCasinoUnlocked] ? 1u : 0u});
		if (!vm._state.flags[kCasinoUnlocked])
			options.push_back({10, 10});
		if (vm._state.flags[kCasinoHatch])
			options.push_back({10, 20});
		// In the demo Gabbo never gives Brian the casino chips (topic 30).
		options.push_back({10, 30 + 5 * vm._random.getRandomNumberRng(vm._demo ? 1 : 0, 5)});
		options.push_back({10, vm._random.getRandomBit() ? 60u : 65u});
	}
	while (vm.running() && !options.empty()) {
		const int choice = vm.choose(options);
		if (choice < 0) {
			cancelled = true;
			break;
		}
		const uint topic = options.remove_at(choice).variant;
		if (vm._demo && topic == 0) {
			// Keep Gabbo's demo reply when asked for the whole escape plan.
			vm.say(50, 7, true);
			break;
		}
		gabboReply(vm, topic);
		if (topic <= 1) {
			if (!topic)
				vm.say(11, 1, true);
			vm.say(11, vm._state.flags[kCasinoHatch] ? 3 : 2, true);
			vm.say(11, 4, true);
			vm.say(11, 5, true);
		} else if (topic == 10) {
			vm._state.flags[kAskedGabboHatch] = 1;
			vm.say(11, 11, true);
			vm.say(11, 12, true);
		} else if (topic >= 60) {
			break;
		}
	}
	if (first) {
		vm.say(0, 91);
		vm.say(0, 92, true);
		const int choice = vm.choose({{0, 93}, {0, 96}});
		if (choice < 0) {
			vm.say(0, 96);
		} else if (choice == 0) {
			vm.say(0, 94);
			vm.playMovie("DATAVB29.000");
			vm.say(0, 95, true);
		}
	} else if (cancelled) {
		const uint variant = 70 + vm._random.getRandomBit();
		vm.say(10, variant);
		vm.say(11, variant, true);
	}
	if (!vm._state.flags[kGabboState])
		vm._state.flags[kGabboState] = kMetGabbo;
	vm._gabboDelay = 0;
	vm._gabboView = 2;
	if (vm.running() && !vm.loadBackground(kScene2070, 1)) {
		vm.fail("Cannot load Gabbo's room");
		return;
	}
	vm.animate(5, 91, 116);
	vm.enter(kCorridor, Common::Point(127, 587), 3);
	vm.animate(17, 0, 13, 18);
	if (first)
		vm.say(0, 0);
}

void Scene2070::talkToGabbo(RunawayEngine &vm) {
	vm.walkTo(127, 587, 7);
	vm.animate(15, 0, 29, 16);
	vm.enter(kGabbo, Common::Point(), 0);
	vm.animate(7, 117, 124);
	// The first visit has its own introduction in the demo.
	if (!vm._demo || (vm._restoredContent && vm._state.flags[kGabboState])) {
		vm._npcFrame = 33;
		vm._gabboDelay = 1;
		vm.say(0, 89 + vm._random.getRandomBit());
		gabboDialogue(vm);
		return;
	}
	vm.say(50, 0);
	while (vm.running() && vm._npcFrame < 33 && !vm.poll(false))
		vm.tick();
	vm._npcFrame = 33;
	if (!vm._state.flags[kGabboState] || !vm._random.getRandomNumber(3)) {
		vm.say(50, 1, true);
		vm.say(50, 2);
		vm.say(50, 3, true);
		vm.say(50, 5, true);
		vm.say(50, 6);
	} else {
		vm.say(50, 7, true);
	}
	const uint angle = vm._random.getRandomNumber(1);
	if (vm.running() && !vm.loadBackground(kScene2070, angle)) {
		vm.fail("Cannot load Gabbo's room");
		return;
	}
	vm.animate(3 + 2 * angle, 91, 116);
	vm.enter(kCorridor, Common::Point(127, 587), 3);
	vm.animate(17, 0, 13, 18);
	if (!vm._state.flags[kGabboState])
		vm.say(0, 0);
	vm._state.flags[kGabboState] = kMetGabbo;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
