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

class Scene3120 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void sheriffReply(RunawayEngine &vm, uint row, uint variant);
	static bool guessNickname(RunawayEngine &vm);
};

static const Scene3120 kSheriffScene;

const Room kScene3120 = {kSheriff, 1280, 720, 3, "RESOURCE.C12", 0, 0, 0, kSheriffScene};

void Scene3120::enter(RunawayEngine &vm, uint entrance) const {
	const SceneId room = vm._state.room;
	const Common::Point position = vm._state.position;
	const Common::Point camera = vm._camera;
	const byte facing = vm._state.facing;
	vm.enter(kSheriff, Common::Point(), 0);
	vm._bennettLeaning = false;
	byte *flags = vm._state.flags;
	if (flags[kSheriffVisits] < 3)
		++flags[kSheriffVisits];
	vm.say(91, 20, true);
	if (flags[kSheriffVisits] < 3 || vm._random.getRandomBit())
		vm.say(90, 20);
	if (flags[kSheriffVisits] == 1)
		vm.say(91, 21, true);

	Common::Array<Choice> topics;
	topics.push_back(Choice(92, 0));
	topics.push_back(Choice(92, 10 + flags[kSheriffTopic]));
	topics.push_back(Choice(92, 20));
	topics.push_back(Choice(92, 30));
	topics.push_back(Choice(92, 40));
	bool retry = false;
	while (vm.running() && !topics.empty()) {
		// Bennett changes pose before asking about Chapman's death.
		const int selected = topics.size() == 1 ? 0 : vm.choose(topics, false, false);
		const int topic = selected < 0 ? -1 : topics[selected].variant;
		if (topic >= 10 && topic <= 13 && !vm._bennettLeaning) {
			vm.animate(1, 19, 26);
			vm._bennettLeaning = true;
		}
		if (selected >= 0) {
			vm.say(92, topic);
			topics.remove_at(selected);
		}
		if (topic < 0 || topic == 40) {
			if (flags[kSheriffFarewell] < 3) {
				++flags[kSheriffFarewell];
				vm.animate(1, 59, 66);
				vm.playMovie("DATAVC17.000");
			}
			break;
		}
		switch (topic) {
		case 0:
			sheriffReply(vm, 93, flags[kDeclinedCoffee] && vm._random.getRandomBit());
			flags[kDeclinedCoffee] = 1;
			break;
		case 10:
		case 11:
		case 12:
			vm.say(93, topic, true);
			++flags[kSheriffTopic];
			topics.insert_at(0, Choice(92, topic + 1));
			break;
		case 13:
		case 14:
		case 15:
			if (topic == 13) {
				flags[kSheriffTopic] = 4;
				vm.say(93, 13, true);
			} else if (topic == 14) {
				vm.say(93, 14, true);
			} else {
				vm.say(93, flags[kSheriffAttempts] && vm._random.getRandomBit() ? 16 : 15, true);
				flags[kSheriffAttempts] = 1;
			}
			if (guessNickname(vm)) {
				flags[kGabboAtBridge] = 1;
				vm.playMovie("DATAVC04.000");
				vm.enter(kCabinBathroom, 3072);
				return;
			}
			topics.insert_at(0, Choice(92, retry ? 15 : 14));
			retry = !retry;
			break;
		case 20: {
			byte &asked = flags[kAskedAboutEnvelope];
			vm.say(93, 20 + (asked < 2 ? asked++ : vm._random.getRandomBit()), true);
			Common::Array<Choice> offers;
			for (uint i = 50; i <= 52; ++i)
				offers.push_back(Choice(94, i));
			while (vm.running() && !offers.empty()) {
				const int offer = vm.chooseTopic(offers);
				if (offer < 0 || offer == 52)
					break;
				vm.say(95, offer, true);
			}
			break;
		}
		case 30: {
			byte &asked = flags[kAskedAboutFriend];
			sheriffReply(vm, 93, 30 + (asked < 2 ? asked++ : vm._random.getRandomBit()));
			break;
		}
		}
	}

	// Unlike a room entrance, switching back leaves Gina exactly where
	// she was, even if the player had scrolled away from her.
	vm.enter(room, position, facing);
	vm._camera = camera;
}

void Scene3120::advance(RunawayEngine &vm, bool) const {
	if (vm._animation == 2 || (vm._speaking && vm._npc)) {
		vm._npcFrame = 0;
	} else if (vm._npcFrame) {
		if (++vm._npcFrame == 26)
			vm.playEffect(45);
		if (vm._npcFrame > 32)
			vm._npcFrame = 0;
	} else if (!vm._random.getRandomNumber(24)) {
		vm._npcFrame = 19;
	}
}

void Scene3120::draw(RunawayEngine &vm) const {
	const uint mouth = vm._speaking ? vm.mouthFrame() : 0;
	const uint bennett = vm._animation == 1 ? vm._frame : (vm._bennettLeaning ? 26 : 0) + (vm._npc ? 0 : mouth);
	const uint sheriff = vm._animation == 2 ? vm._frame + (vm._speaking ? mouth : 0) : (vm._npc && vm._speaking ? mouth : vm._npcFrame);
	vm.drawAnimation(1, bennett);
	vm.drawAnimation(2, sheriff);
}

void Scene3120::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{2, 34, 46}, {2, 61, 47}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene3120::sheriffReply(RunawayEngine &vm, uint row, uint variant) {
	// The sheriff leans across the desk for his more pointed replies.
	const bool lean = (row == 93 && (variant == 1 || variant == 31)) || (row == 95 && variant == 23);
	if (lean) {
		vm.animate(2, 33, 38);
		vm._animation = 2;
		vm._frame = 39;
	}
	vm.say(row, variant, true);
	if (lean)
		vm.animate(2, 58, 72);
}

bool Scene3120::guessNickname(RunawayEngine &vm) {
	const byte *flags = vm._state.flags;
	// Four guesses per attempt. The phone conversation replaces random
	// guesses with the names Gina has actually passed on to Bennett.
	byte guesses[] = {20, 21, 22, 23, 24, 25, 27, 28, 29};
	Common::Array<Choice> names;
	if (flags[kTriedHurricane])
		names.push_back(Choice(94, 0));
	if (flags[kTriedNickname])
		names.push_back(Choice(94, 1));
	if (flags[kReportedNickname])
		names.push_back(Choice(94, 10));
	uint remaining = ARRAYSIZE(guesses);
	while (names.size() < 4) {
		const uint pick = vm._random.getRandomNumber(remaining - 1);
		names.push_back(Choice(94, guesses[pick]));
		guesses[pick] = guesses[--remaining];
	}
	names.push_back(Choice(94, 40));
	while (vm.running() && !names.empty()) {
		const int name = vm.chooseTopic(names);
		if (name < 0 || name == 40)
			break;
		if (name == 10)
			return true;
		static const byte replies[] = {20, 22, 23, 24};
		sheriffReply(vm, 95, name < 2 ? name : replies[vm._random.getRandomNumber(ARRAYSIZE(replies) - 1)]);
	}
	return false;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
