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

#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene6020 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	uint frameTime(const RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 6 : spot == 2 ? 2 : spot == 3 ? 1 : 0; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void playAlleyEnding(RunawayEngine &vm);
	static void chapter6AlleyAction(RunawayEngine &vm, byte spot, Verb verb, byte item);
};

static const Scene6020 kAlleyScene;

const Room kScene6020 = {kAlley, 2048, 720, 25, "RESOURCE.D02", 0, 1, 3, kAlleyScene};

void Scene6020::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kAlleyEnding) {
		playAlleyEnding(vm);
		return;
	}
	switch (vm._state.room) {
	case kScaffold:
		vm.enter(kAlley, Common::Point(0, 453), 3);
		vm.walkTo(184, 519, 3);
		break;
	case kLadder:
		vm.enter(kAlley, Common::Point(2047, 460), 5);
		vm.walkTo(1740, 565, 5);
		break;
	case kGoldenChicken:
		vm.enter(kAlley, Common::Point(265, 476), 1);
		break;
	case kLaundry:
		vm.enter(kAlley, Common::Point(1566, 488), 3);
		break;
	case kAwning:
		vm.enter(kAlley, Common::Point(826, 379), 4);
		vm.walkTo(822, 415, 4);
		break;
	default:
		vm.enter(kAlley, Common::Point(989, 442), 4);
		break;
	}
}

uint Scene6020::frameTime(const RunawayEngine &vm) const {
	return vm._animation == 18 ? 80 : RunawayEngine::kFrameTime;
}

void Scene6020::draw(RunawayEngine &vm) const {
	if (vm._animation == 18 && vm._frame >= 49) {
		vm._screen.clear(0);
		return;
	}
	vm.drawAnimation(7, vm._state.flags[kLaundryUnlocked] ? 46 : 0);
	vm.drawAnimation(6, (vm._time / RunawayEngine::kFrameTime) % 48);
	if (vm._animation == 15) {
		vm.drawAnimation(14, MIN<uint>(vm._frame, 20));
		vm.drawAnimation(15, vm._frame, false, -340);
	} else if (vm._animation == 18) {
		vm.drawAnimation(18, vm._frame + (vm._npc && vm._speaking ? vm.mouthFrame() : 0));
		vm.drawPlayer();
	} else {
		vm.drawActor();
	}
	vm.drawAnimation(4, 0);
	vm.drawAnimation(5, 0);
	if (vm._animation == 18 && vm._frame >= 45)
		dimRunawaySurface(*vm._screen.surfacePtr(), 49 - vm._frame, 4);
}

bool Scene6020::speechPose(int animation, uint frame) const {
	return (animation == 17 && frame == 9) || (animation == 13 && frame == 14);
}

float Scene6020::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < 436)
		scale = 4.84127f * pos.y - 1690.794f;
	else if (pos.y < 486)
		scale = 4 * pos.y - 1324;
	else
		scale = 2.06522f * pos.y - 383.696f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

void Scene6020::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (flags[kChapter6Phase] && (item || spot == 1 || spot == 3 || (spot == 5 && flags[kLaundryUnlocked]) ||
			(spot == 6 && vm.hasItem(kGasMask)))) {
		chapter6AlleyAction(vm, spot, verb, item);
		return;
	}
	if (item) { // Use an item in the alley on the first visit.
		vm.useAlleyItem(spot, item);
		return;
	}

	switch (spot) {
	case 1: // Look or walk down the alley.
		vm.say(look ? 2 : 1, 0);
		break;
	case 2: // Look or walk up towards the ladder.
		if (look) {
			vm.say(5, 0);
		} else {
			vm.walkTo(2047, 460, 1);
			vm.enter(kLadder);
		}
		break;
	case 3: // Inspect or try to enter the window.
		vm.say(look ? 8 : 7, 0);
		break;
	case 4: // Look towards the avenue or approach the awning.
		if (look) {
			vm.say(11, MIN<uint>(2, vm._random.getRandomNumber(3)));
		} else if (flags[kChapter6Phase] == 3) {
			vm.walkTo(826, 379, 0);
			vm.enter(kAwning);
		} else {
			vm.say(10, vm._random.getRandomNumber(2));
			flags[kTriedAvenue] = 1;
		}
		break;
	case 5: // Inspect or try to open the laundry doors.
		if (look || !flags[kSeenDoors]) {
			vm.say(15, vm._random.getRandomBit());
			flags[kSeenDoors] = 1;
		}
		if (look)
			break;
		if (flags[kTriedDoors] && vm._random.getRandomNumber(3)) {
			vm.say(13, 1 + vm._random.getRandomBit());
		} else {
			vm.walkTo(1481, 492, 7);
			vm.animate(9, 0, 23);
			vm.say(13, 0);
			flags[kTriedDoors] = 1;
		}
		break;
	case 6: // Inspect or open the sewer.
		if (look) {
			vm.say(20, flags[kSewer]);
			if (flags[kSewer] && !vm._random.getRandomNumber(3))
				vm.say(20, 2);
		} else if (flags[kSewer] && vm._random.getRandomNumber(3)) {
			vm.say(21, 1);
		} else {
			vm.walkTo(1725, 579, 3);
			if (!flags[kSewer])
				vm.say(21, 0);
			vm.animate(11, 0, 36, 10);
			vm.say(20, 1);
			vm.say(20, 2);
			flags[kSewer] = 1;
		}
		break;
	case 7: // Search the dumpster for the silver spray paint.
		if (look) {
			const uint roll = flags[kDumpster] ? vm._random.getRandomNumber(9) : 9;
			vm.say(26, roll < 4 ? 1 : (roll < 7 ? 2 : 0));
		} else if (flags[kDumpster]) {
			if (vm._random.getRandomBit())
				vm.say(27, 2);
			else
				vm.speak(1014000 + 10 * vm._random.getRandomBit());
		} else {
			vm.walkTo(941, 424, 1);
			vm.animate(13, 0, 14, 12);
			vm._animation = 13;
			vm._companion = 12;
			vm._frame = 14;
			vm.say(27, 0);
			vm.animate(13, 33, 37, 12);
			vm.take(kSpray, vm.lineId(27, 1));
			vm.animate(13, 13, 1, 12);
			flags[kDumpster] = 1;
		}
		break;
	case 8: // Inspect or take the posters.
		if (!look) {
			vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
		} else if (flags[kPosters]) {
			vm.say(29, 1 + vm._random.getRandomBit());
		} else {
			vm.say(29, 0);
			vm.say(29, 1);
			vm.say(29, 2);
			flags[kPosters] = 1;
		}
		break;
	case 9: // Inspect, open or break the other window.
		if (look && flags[kAlleyWindow] && flags[kTestedRubble] == 2) {
			if (vm._random.getRandomBit()) {
				vm.say(8, 3);
				if (flags[kTakenBills])
					vm.say(8, 4);
			} else {
				vm.say(41, 4);
			}
		} else if (look) {
			if (!flags[kAlleyWindow] || !flags[kKnowsWinner])
				vm.say(41, 0);
			if (!flags[kAlleyWindow])
				vm.say(41, 1);
			vm.say(41, 2);
			if (flags[kKnowsWinner] && flags[kTestedRubble] != 2)
				vm.say(41, 3);
			flags[kAlleyWindow] = 1;
		} else {
			vm.say(42, flags[kTriedAlleyWindow]);
			flags[kTriedAlleyWindow] = 1;
		}
		break;
	}
}

Verb Scene6020::defaultVerb(const RunawayEngine &vm, byte spot) const {
	if (spot == 4 && vm._state.flags[kTriedAvenue] && vm._state.flags[kChapter6Phase] < 3)
		return kLook;
	return spot >= 1 && spot <= (vm._state.flags[kLaundryUnlocked] ? 5 : 4) ? kGo : kLook;
}

Verb Scene6020::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && spot == 4)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

ActionCaption Scene6020::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse && spot == 9)
		id = 20 + flags[kTriedAlleyWindow];
	return ActionCaption(id, verb);
}

ItemCaption Scene6020::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kAlley);
	if (spot == 6 && item == kIronHook && vm.hasItem(kGasMask))
		return vm._strings.caption(2, room, 6, kUse);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	const bool money = item == kBills || item == kTenMillion;
	if (item == kAlleyFunnel || item == kPlan || item == kTray)
		return Common::U32String();
	if (spot == 5 && item == kHammer)
		return vm._strings.caption(3, room, 5, kRubble);
	if (spot == 6 && (item == kBlowtorch || item == kSpray || money))
		return Common::U32String();
	if (spot == 9 && (item == kBriefcase || item == kTrophy || item == kGasMask || item == kRubble || item == kHammer))
		return vm._strings.caption(3, room, 9, kBlowtorch);
	return vm._strings.caption(3, room, spot, 0);
}

void Scene6020::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (chunk == 13 && frame == 9)
		vm.playEffect(reverse ? 46 : 45);
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{9, 35, 54}, {9, 69, 0}, {9, 74, 0}, {9, 79, 55}, {9, 98, 0},
		{11, 53, 48}, {11, 65, 0}, {11, 78, 49}, {11, 90, 51},
		{11, 134, 50}, {11, 139, 51}, {11, 142, 0}, {11, 146, 0},
		{15, 6, 0}, {15, 15, 56},
		{9, 8, 52}, {9, 13, 53}, {11, 8, 47},
		{17, 4, 0}, {17, 35, 0}, {17, 44, 0},
		{17, 49, 0}, {17, 54, 0}, {17, 58, 0},
		{17, 81, 0}, {17, 84, 0},
		{18, 25, 0}, {18, 51, 0}, {18, 59, 0}, {18, 65, 0}, {18, 71, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6020::playAlleyEnding(RunawayEngine &vm) {
	vm.enter(kAlley, Common::Point(1084, 640), 7);
	if (!vm.running())
		return;
	vm._animation = 18;
	vm._frame = 26;
	vm.say(0, 20, true);
	vm.say(0, 21);
	vm.say(0, 22, true);
	// Jonah's last line and footsteps carry on over black.
	vm.animate(18, 45, 51);
	vm.animate(18, 52, 75, -1, vm.lineId(0, 23));
}

void Scene6020::chapter6AlleyAction(RunawayEngine &vm, byte spot, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item == kPlan || item == kTray || item == kAlleyFunnel) { // Use the plan, tray or funnel in the alley.
		vm.rejectChapter6Item(item);
		return;
	}
	if (item && spot != 5 && spot != 6) {
		if (spot == 8) { // Use an item on the posters.
			vm.rejectChapter6Item(item);
		} else if (spot == 9) { // Throw an item at the other window.
			if (item == kBlowtorch || item == kBriefcase || item == kTrophy || item == kGasMask || item == kRubble || item == kHammer)
				// Break the window with a heavy object.
				vm.say(42, 1);
			else
				vm.rejectThrow();
		} else {
			vm.useAlleyItem(spot, item);
		}
		return;
	}

	switch (spot) {
	case 1: // Go down to the scaffolding.
		if (look || !flags[kSeenUpperAlley]) {
			vm.say(2, flags[kSeenUpperAlley] ? 2 + vm._random.getRandomBit() : 1);
			flags[kSeenUpperAlley] = 1;
		}
		if (!look) {
			vm.walkTo(0, 453, 7);
			vm.enter(kScaffold);
		}
		break;
	case 3: // Climb through the bar window.
		if (!flags[kMetJonah] || !flags[kKnowsWinner]) {
			vm.say(look ? 8 : 7, flags[kMetJonah] ? vm._random.getRandomBit() : 0);
		} else if (look) {
			const uint variant = flags[kVisitedBar] ? 1 + 2 * vm._random.getRandomBit() : 2;
			vm.say(8, variant);
			if (variant == 3 && flags[kTakenBills])
				vm.say(8, 4);
		} else if (flags[kTakenBills]) {
			vm.say(7, 3 + vm._random.getRandomBit());
		} else {
			if (!flags[kVisitedBar])
				vm.say(7, 2);
			vm.walkTo(265, 476, 1);
			vm.animate(15, flags[kVisitedBar] ? 31 : 1, 40);
			vm.enter(kGoldenChicken);
		}
		break;
	case 5: // Open the doors or enter the laundry.
		if (item && item != kIronHook && item != kBlowtorch && item != kHammer && item != kRubble) {
			// Throw an item against the laundry doors.
			vm.rejectThrow();
		} else if (item && flags[kChapter6Phase] >= 2) { // Try a tool on the doors after the sign breaks.
			vm.say(16, 2);
		} else if (item == kIronHook) { // Pry the laundry doors open with the iron hook.
			if (!flags[kTriedHookOnDoors]) {
				vm.say(16, 0);
				vm.walkTo(1481, 492, 7);
				vm.animate(9, 24, 64);
				vm._state.facing = 4;
				flags[kTriedHookOnDoors] = 1;
			}
			vm.say(16, 1);
		} else if (item) { // Cut the doors with the torch or hit them with the hammer or rubble.
			vm.say(item == kBlowtorch ? 17 : 18, 0);
		} else if (look) {
			vm.say(15, 1 + vm._random.getRandomNumber(2));
		} else {
			vm.walkTo(1481, 492, 7);
			if (!flags[kEnteredLaundry])
				vm.say(14, 0);
			vm.animate(9, 65, 99);
			vm.enter(kLaundry);
		}
		break;
	case 6: // Inspect or open the manhole.
		if (item == kBlowtorch || item == kSpray || item == kRubble || item == kBills || item == kTenMillion) {
			// Try the blowtorch, paint, rubble or money on the manhole.
			vm.rejectChapter6Item(item);
		} else if (vm.hasItem(kGasMask) && (!item || item == kIronHook)) { // Revisit the sewer after taking the mask.
			vm.say(look ? 20 : 21, look ? 3 * vm._random.getRandomBit() : 2);
		} else if (item == kIronHook) { // Lift the manhole cover with the hook to retrieve the gas mask.
			vm.speak(1007000 + 10 * vm._random.getRandomBit());
			vm.walkTo(1725, 579, 3);
			vm.animate(11, 39, 117, 10);
			vm.say(22, 0);
			vm.animate(11, 118, 125, 10);
			vm.take(kGasMask, vm.lineId(22, 1));
			vm.animate(11, 130, 147, 10);
		} else {
			if (item == kHammer) { // Smash the cover with the hammer.
				vm.say(24, 0);
			} else {
				vm.say(25, flags[kTriedSewerItem] ? vm._random.getRandomBit() : 0);
				flags[kTriedSewerItem] = 1;
			}
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
