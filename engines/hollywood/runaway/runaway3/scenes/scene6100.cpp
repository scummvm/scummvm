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

class Scene6100 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 1 : 0; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void distractBull(RunawayEngine &vm);
};

static const Scene6100 kAwningScene;

const Room kScene6100 = {kAwning, 1280, 720, 5, "RESOURCE.D10", 0, 1, 0, kAwningScene};

void Scene6100::enter(RunawayEngine &vm, uint) const {
	vm.enter(kAwning, Common::Point(), 0);
	vm.animate(3, 0, 14);
	if (!vm._state.flags[kVisitedAwning]) {
		vm.say(0, 0);
		vm.say(0, 1);
		vm._state.flags[kVisitedAwning] = 1;
	}
}

void Scene6100::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	// Bull alternates between two stances, each with its own gestures.
	if (vm._animation == 3 && vm._frame >= 72)
		return;
	if (vm._npcReverse) {
		--vm._npcFrame;
		if (vm._npcFrame == 28 || vm._npcFrame == 37) {
			vm._npcFrame = vm._npcFrame == 28 ? 0 : 32;
			vm._npcReverse = false;
		}
		return;
	}
	switch (vm._npcFrame) {
	case 0: {
		const uint roll = vm._random.getRandomNumber(99);
		vm._npcFrame = roll < 35 ? 1 : roll < 60 ? 13 : roll < 80 ? 28 : 0;
		break;
	}
	case 12:
	case 27:
		vm._npcFrame = 0;
		break;
	case 32: {
		const uint roll = vm._random.getRandomNumber(99);
		if (roll < 20) {
			vm._npcFrame = 31;
			vm._npcReverse = true;
		} else if (roll < 65) {
			vm._npcFrame = roll < 35 ? 37 : roll < 50 ? 42 : 51;
		}
		break;
	}
	case 39:
		if (!vm._random.getRandomNumber(19))
			vm._npcReverse = true;
		break;
	case 46:
		if (!vm._random.getRandomNumber(19))
			++vm._npcFrame;
		break;
	case 50:
	case 70:
		vm._npcFrame = 32;
		break;
	case 55:
		if (!vm._random.getRandomNumber(9))
			vm._npcFrame = 67;
		else if (vm._random.getRandomBit())
			++vm._npcFrame;
		break;
	case 66:
		vm._npcFrame = 55;
		break;
	default:
		++vm._npcFrame;
		break;
	}
	if (vm._npcFrame == 3 || vm._npcFrame == 21)
		vm.playEffect(97);
	else if (vm._npcFrame == 22 || vm._npcFrame == 62)
		vm.playEffect(98);
	else if (vm._npcFrame == 19)
		vm.playEffect(99 + vm._random.getRandomBit());
}

void Scene6100::draw(RunawayEngine &vm) const {
	uint brian = vm._animation == 3 ? vm._frame : 15;
	if (vm._speaking && (brian == 15 || brian == 81))
		brian += vm.mouthFrame();
	vm.drawAnimation(3, brian);
	if (vm._animation == 3 && vm._frame >= 100)
		vm.drawAnimation(4, MIN<uint>(98, 83 + vm._frame - 100));
	else if (vm._animation == 3 && vm._frame >= 72)
		vm.drawAnimation(4, 73 + vm._frame - 72);
	else
		vm.drawAnimation(4, vm._npcFrame);
}

void Scene6100::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kPlan || item == kTray) // Use the plan or tray by the awning.
			vm.rejectChapter6Item(item);
		else if (spot == 1) // Throw an item into the alley.
			vm.rejectThrow();
		else if (spot == 4) // Throw an item at the awning.
			vm.say(17, 0);
		else if (spot == 3 || item == kSpray || item == kBlowtorch)
			// Throw an item through the gate or use paint or the blowtorch on the bull.
			vm.say(6, 0);
		else if (item == kBills) { // Bribe the bull with the bills.
			vm.inventoryLine(58, 0);
			vm.say(9, 0);
		} else if (item == kFlyers) // Tempt the bull with Pink Iguana leaflets.
			vm.say(10, 0);
		else if (item == kIronHook || item == kHammer || item == kRubble) // Throw the hook, hammer or rubble at the bull.
			vm.say(8, 0);
		else // Offer the bull another item.
			vm.speak(1022000);
		return;
	}
	switch (spot) {
	case 1: // Return to the alley.
		if (look) {
			vm.say(2, 0);
		} else {
			vm.animate(3, 14, 0);
			vm.enter(kAlley);
		}
		break;
	case 2: // Inspect or distract the bull.
		if (!look)
			distractBull(vm);
		else if (vm._random.getRandomBit())
			vm.say(4, 1);
		else
			vm.say(0, 1);
		break;
	case 3: // Inspect or walk through the entrance gate.
		if (look) {
			vm.say(12, flags[kSeenEntrance] ? vm._random.getRandomNumber(2) : 0);
			if (!flags[kSeenEntrance])
				vm.say(12, 1);
			flags[kSeenEntrance] = 1;
		} else if (!flags[kTriedEntrance]) {
			vm.say(13, 0);
			vm.say(13, 1);
			flags[kTriedEntrance] = 1;
		} else {
			vm.say(13, vm._random.getRandomBit() ? 2 : 0);
		}
		break;
	case 4: // Inspect or climb onto the awning.
		if (look) {
			vm.say(15, 0);
			if (!flags[kSeenAwning])
				vm.say(15, 1);
			flags[kSeenAwning] = 1;
		} else {
			vm.say(16, flags[kTriedAwning] ? vm._random.getRandomBit() : 0);
			flags[kTriedAwning] = 1;
		}
		break;
	}
}

Verb Scene6100::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && (spot == 3 || spot == 4))
		return kGo;
	if (verb == kLook && spot == 2)
		return kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

ActionCaption Scene6100::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kTalk && spot == 2 && flags[kTriedBull])
		id = 5;
	return ActionCaption(id, verb);
}

ItemCaption Scene6100::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kAwning);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	const bool tool = item == kIronHook || item == kRubble || item == kHammer;
	if (item == kPlan || item == kTray)
		return Common::U32String();
	if (spot == 2 && tool)
		return vm._strings.caption(3, room, 2, kIronHook);
	return vm._strings.caption(3, room, spot, 0);
}

void Scene6100::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (chunk == 3 && (frame == 4 || frame == 14 || frame == 40 ||
			frame == 50 || frame == 55 || frame == 61 || frame == 64 || frame == 104 ||
			frame == 109 || frame == 113 || frame == 116))
		vm.playFootstep();
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{3, 41, 95}, {3, 49, 96}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6100::distractBull(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kTriedBull]) {
		vm.say(5, 0);
		flags[kTriedBull] = 1;
	}
	vm.say(5, 1);
	bool tried[4] = {};
	while (vm.running()) {
		Common::Array<Choice> options;
		if (!tried[0] && (flags[kBullOffice] || flags[kBullLaundry] || flags[kBullTrench]))
			options.push_back({91, 0});
		for (uint i = 1; i < 4; ++i) {
			if (!tried[i])
				options.push_back({91, i * 10});
		}
		if (options.empty())
			return;
		const int answer = options.size() == 1 ? 0 : vm.choose(options, false, false);
		if (answer < 0) {
			vm.say(90, 40);
			return;
		}
		const uint choice = options[answer].variant / 10;
		tried[choice] = true;
		switch (choice) {
		case 0:
			vm.say(90, flags[kBullRoof] == 2 ? 1 : 0);
			if (!flags[kBullRoof])
				flags[kBullRoof] = 1;
			break;
		case 1:
			vm.say(90, flags[kAskedTomAboutBull] ? 11 : 10);
			flags[kBullOffice] = 1;
			break;
		case 2:
			vm.say(90, flags[kBullLaundry] == 2 ? 21 : 20);
			if (!flags[kBullLaundry])
				flags[kBullLaundry] = 1;
			break;
		case 3:
			if (!flags[kPlateRaised]) {
				vm.say(90, flags[kBullTrench] ? 31 : 30);
				flags[kBullTrench] = 1;
				break;
			}
			vm.say(90, 32);
			vm._music.stop();
			vm.playMusicCue(14);
			vm.animate(3, 34, 80);
			vm._animation = 3;
			vm._frame = 81;
			vm.say(90, 35);
			vm.playEffect(101);
			vm.animate(3, 100, 117);
			if (vm.running())
				vm.playEnding();
			return;
		}
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
