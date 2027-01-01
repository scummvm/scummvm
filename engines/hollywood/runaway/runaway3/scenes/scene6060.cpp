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

class Scene6060 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &, byte, bool, bool &) const override { return 4; }
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void swapTrophy(RunawayEngine &vm);
};

static const Scene6060 kGoldenChickenScene;

const Room kScene6060 = {kGoldenChicken, 1280, 720, 9, "RESOURCE.D06", 0, 1, 3, kGoldenChickenScene};

void Scene6060::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kSwapTrophy) {
		swapTrophy(vm);
		return;
	}
	vm.enter(kGoldenChicken, Common::Point(694, 719), 3);
	vm.animate(4, 14, 35);
	if (!vm._state.flags[kVisitedBar]) {
		vm.say(0, 0);
		vm._state.flags[kVisitedBar] = 1;
	}
}

void Scene6060::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	vm._npcFrame = (vm._npcFrame + 1) % 55;
	if (vm._state.flags[kTestedRubble] != 2 && (vm._animation != 4 || vm._frame < 55 || vm._frame > 172)) {
		if (vm._npcFrame == 0 || vm._npcFrame == 27)
			vm.playEffect((vm._npcFrame ? 107 : 105) + vm._random.getRandomBit());
	}
}

void Scene6060::draw(RunawayEngine &vm) const {
	const bool swapped = vm._state.flags[kTestedRubble] == 2;
	uint sleeper = (swapped ? 200 : 0) + vm._npcFrame;
	if (vm._animation == 4 && vm._frame >= 55 && vm._frame <= 172)
		sleeper = MIN<uint>(vm._frame, 165);
	vm.drawAnimation(4, vm._animation == 4 ? vm._frame : 35 + (vm._speaking ? vm.mouthFrame() : 0));
	vm.drawAnimation(8, 0);
	vm.drawAnimation(5, sleeper);
	if (!swapped)
		vm.drawAnimation(7, 0);
	else if (!vm._state.flags[kTakenBills] && (vm._animation != 4 || vm._frame < 205))
		vm.drawAnimation(6, sleeper);
}

byte Scene6060::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 2 && vm._state.flags[kTestedRubble] == 2)
		return 0;
	if (spot == 3 && (vm._state.flags[kTestedRubble] != 2 || vm._state.flags[kTakenBills]))
		return 0;
	return spot;
}

void Scene6060::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item == kPlan || item == kTray) { // Use the plan or tray in the bar.
		vm.rejectChapter6Item(item);
		return;
	}
	switch (spot) {
	case 1: // Inspect the exit or return to the alley.
		if (item) { // Throw an item towards the exit.
			vm.rejectThrow();
		} else if (look) {
			vm.say(2, flags[kSeenBarExit] ? vm._random.getRandomBit() : 0);
			flags[kSeenBarExit] = 1;
		} else {
			vm.animate(4, 175, 199);
			vm.enter(kAlley);
		}
		break;
	case 2: // Inspect or take the Gold Chicken trophy.
		if (item == kRubble) { // Swap the rubble for the trophy.
			if (flags[kTestedRubble]) {
				vm.say(5, 2);
				break;
			}
			vm.say(5, 0);
			vm.animate(4, 55, 172);
			vm.say(5, 1);
			vm.say(5, 2);
			flags[kTestedRubble] = 1;
			if (flags[kLightRubble]) {
				vm.say(5, 3);
				swapTrophy(vm);
			}
		} else if (item == kIronHook) { // Reach for the trophy with the iron hook.
			vm.say(4, 1);
		} else if (item == kSpray) { // Paint the trophy silver.
			vm.say(7, 0);
		} else if (item) { // Try another substitute for the trophy.
			vm.say(8, flags[kTriedSwap] ? vm._random.getRandomBit() : 0);
			flags[kTriedSwap] = 1;
		} else {
			byte &seen = flags[look ? kSeenTrophy : kTriedTrophy];
			vm.say(look ? 3 : 4, seen ? vm._random.getRandomBit() : 0);
			seen = 1;
		}
		break;
	case 3: // Inspect or take the bills from table 23.
		if (item) { // Hook the bills or reach for them with another item.
			vm.say(item == kIronHook ? 17 : 18, 0);
		} else if (look) {
			vm.say(15, 0);
		} else {
			vm.say(16, 0);
			vm.animate(4, 201, 209);
			flags[kTakenBills] = 1;
			vm.take(kBills, vm.lineId(16, 1));
		}
		break;
	}
}

ItemCaption Scene6060::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kGoldenChicken);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	if (item != kPlan && item != kTray)
		return spot == 1 ? vm._strings.caption(3, room, 1, kAlleyFunnel) : vm._strings.caption(3, room, 2, kRubble);
	return Common::U32String();
}

void Scene6060::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (chunk == 4 && (frame == 55 || frame == 95))
		vm.playEffect((frame == 55 ? 105 : 107) + vm._random.getRandomBit());
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{4, 17, 0}, {4, 22, 0}, {4, 30, 0},
		{4, 35, 0}, {4, 107, 109}, {4, 110, 110},
		{4, 120, 111}, {4, 131, 110}, {4, 146, 109},
		{4, 180, 0}, {4, 186, 0}, {4, 191, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6060::swapTrophy(RunawayEngine &vm) {
	if (vm._state.room != kGoldenChicken)
		vm.enter(kGoldenChicken);
	vm.playMovie("DATAVD21.000");
	vm.removeItem(kRubble);
	vm._state.flags[kTestedRubble] = 2;
	vm.enter(kAlley);
	vm.say(0, 40);
	vm.take(kTrophy, vm.lineId(0, 41));
}

} // End of namespace Runaway3
} // End of namespace Hollywood
