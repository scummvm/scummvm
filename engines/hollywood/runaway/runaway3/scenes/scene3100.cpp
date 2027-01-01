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

class Scene3100 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	void beforeWalk(RunawayEngine &vm, const RunawayWalkMap &map, Common::Point target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 || spot == 3 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void useWell(RunawayEngine &vm, Verb verb, byte item);
};

static const Scene3100 kBackPorchScene;

const Room kScene3100 = {kBackPorch, 1380, 720, 32, "RESOURCE.C10", 0, 1, 3, kBackPorchScene};

void Scene3100::enter(RunawayEngine &vm, uint entrance) const {
	byte *flags = vm._state.flags;
	flags[kSeenBackPorch] = 1;
	if (entrance == 3101) {
		vm.enter(kBackPorch, Common::Point(751, 340), 5);
		vm.animate(12);
	} else if (entrance == 3102) {
		vm.enter(kBackPorch, Common::Point(1379, 381), 5);
		vm.walkTo(1080, 411, 5);
	} else if (entrance == 3103) {
		vm.enter(kBackPorch, Common::Point(560, 347), 5);
		vm.walkTo(391, 380, 3);
	} else {
		vm.enter(kBackPorch, Common::Point(220, 515), 3);
	}
}

void Scene3100::draw(RunawayEngine &vm) const {
	if (vm._animation == 30 || vm._animation == 31) {
		vm.drawAnimation(vm._animation, vm.mouthFrame());
		return;
	}
	const byte *flags = vm._state.flags;
	const byte zone = vm.walkZone();
	if (vm._animation == 12)
		vm.drawAnimation(12, vm._frame);
	else
		vm.drawAnimation(11, vm._animation == 13 ? vm._frame : 0);
	if (vm._animation != 15)
		vm.drawAnimation(16, flags[kTakenHook] ? 40 : 0);

	// Gina finishes stepping out before the door has swung shut.
	if (vm._animation == 12)
		vm.drawAnimation(14, MIN<uint>(vm._frame, 3));
	else
		vm.drawActor();
	if (vm._animation == 15)
		vm.drawAnimation(16, vm._frame);
	if (zone == 1 || zone == 7)
		vm.drawAnimation(7, 0, true);
	if (vm._state.position.y < 526)
		vm.drawAnimation(6, 0, true);
	if (vm._animation == 18)
		vm.drawAnimation(17, vm._frame < 7 ? 0 : vm._frame - 7);
	else if (vm._animation == 19)
		vm.drawAnimation(17, vm._frame > 20 ? 0 : MAX<uint>(24, 23 + vm._frame));
	else
		vm.drawAnimation(17, flags[kWellLid] == 2 ? 24 : 0);
	if (vm._animation == 21)
		vm.drawAnimation(22, vm._frame);
	else if (flags[kWellLid] != 2)
		vm.drawAnimation(22, flags[kWellLid] ? 48 : 0);

	vm.drawAnimation(4, 0, false, 100 - vm._camera.x);
	vm.drawAnimation(5, 0, false, vm._camera.x);
}

float Scene3100::playerScale(const RunawayEngine &vm, Common::Point pos) const {
	float scale;
	if (findRunawayLight(pos, vm._background.w, vm._mask, vm._maps) == 24)
		scale = pos.x < 751 ? 320 + (pos.x - 533) * 30.0f / 218 : 350 + (pos.x - 751) * 150.0f / 334;
	else
		scale = (pos.y < 515 ? 400 + (pos.y - 392) * 350.0f / 123 : 750 + (pos.y - 515) * 206.0f / 184) +
			(pos.x - 673) * 0.175f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene3100::adjustWalkTarget(RunawayEngine &, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 150, 1080);
	return true;
}

void Scene3100::beforeWalk(RunawayEngine &vm, const RunawayWalkMap &map, Common::Point target) const {
	if (target.x >= 0 && target.x < vm._background.w && target.y >= 0 && target.y < vm._background.h) {
		// The steps separate the raised porch from the yard. The two
		// landing points have their own animations in each direction.
		const bool up = vm._maps[vm._mask[target.y * vm._background.w + target.x]] == 1;
		if (up != (vm.walkZone() == 1)) {
			const Common::Point porch(709, 344), yard(673, 392);
			const Common::Point landing = up ? yard : porch;
			if (vm._state.position != landing)
				vm.walkSegment(map, landing, up ? 1 : 5, 0);
			vm.animate(up ? 8 : 10);
			vm._state.position = up ? porch : yard;
			vm._state.facing = up ? 1 : 5;
		}
	}
}

byte Scene3100::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 8)
		return flags[kTakenHook] ? 0 : 5;
	return spot;
}

void Scene3100::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	if (spot == 4) { // Inspect, open or use the well.
		useWell(vm, verb, item);
		return;
	}
	if (item && spot != 5) { // Throw an item at the door, around the cabin or into the woods.
		if (item == kArrow && spot == 6) // Throw the arrow into the woods.
			vm.say(27, flags[kRetrievedBoot]);
		else
			vm.refuseDiscard();
		return;
	}
	const bool look = verb == kLook;
	switch (spot) {
	case 1: // Look at the door or enter the cabin.
		if (look) {
			if (flags[kSeenBackDoor] && vm._random.getRandomBit())
				vm.speak(4000);
			else
				vm.say(2, 0);
			flags[kSeenBackDoor] = 1;
		} else {
			vm.walkTo(751, 340, 1);
			vm.animate(13);
			vm.enterChapter3(3152);
		}
		break;
	case 2: // Go around to the front of the cabin.
	case 3: // Take the other route to the front.
		if (look) {
			if (flags[kSeenFrontPath] && vm._random.getRandomBit())
				vm.refuse();
			else
				vm.say(5, 0);
			flags[kSeenFrontPath] = 1;
		} else {
			if (spot == 2)
				vm.walkTo(560, 347, 1);
			else
				vm.walkTo(1379, 381, 3);
			vm.enterChapter3(spot == 2 ? 3013 : 3012);
		}
		break;
	case 5: // Inspect or take a fish bone.
		if (item == kWireCutters) { // Cut the fishing line to retrieve the hook.
			if (!flags[kTakenHook]) {
				vm.say(21, 0);
				vm.walkTo(533, 356, 5);
				vm.animate(15);
				flags[kTakenHook] = 1;
				vm.take(kHook, vm.lineId(21, 1));
			} else {
				vm.say(21, 2);
			}
		} else if (item == kPaddle) { // Swat flies around the fish bones with the spatula.
			vm.say(22, 0);
		} else if (item == kEnvelope) { // Put the fish bones in the envelope.
			vm.inventoryLine(54, 0);
		} else if (item) { // Use another item on the fish bones.
			vm.useCabinItem(item);
		} else if (look) {
			vm.say(19, vm._random.getRandomNumber(flags[kAskedAboutFishing] ? 2 : 1));
			flags[kSeenFish] = 1;
		} else if (flags[kTakenHook]) {
			vm.say(20, 1 + vm._random.getRandomBit());
		} else {
			vm.walkTo(533, 356, 5);
			if (!flags[kSeenFish]) {
				vm.say(19, 0);
				flags[kSeenFish] = 1;
			}
			vm.say(20, 0);
		}
		break;
	case 6: // Look or go into the woods.
		if (look)
			vm.say(28, vm._random.getRandomBit());
		else
			vm.repeatLine(kTriedForest, 29, 3);
		break;
	}
}

Verb Scene3100::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && spot == 6)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene3100::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	turn = spot == 2 || spot == 3;
	return spot == 2 ? 7 : spot == 3 ? 9 : spot == 6 ? 5 : 1;
}

ActionCaption Scene3100::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (spot == 4)
		return ActionCaption(flags[kWellLid] == 2 ? 11 : 10, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene3100::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	const uint room = roomNumber(kBackPorch);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;
	uint action = 20;
	if (spot == 4) {
		const bool open = flags[kWellLid] == 2;
		if (item == kGlowStick && open)
			action = 21;
		else if (item == kArrow || item == kHook)
			action = open ? (item == kArrow ? 23 : 24) : 22;
		else if (item == kCabinKeys)
			action = open ? 26 : 25;
		else if (item == kDivingMask)
			action = open ? 28 : 27;
		else if (!flags[kWellLid] && item == kWireCutters)
			action = 29;
		else if (!open && item == kBoxingGloves)
			action = 30;
		else if (!open && item == kPaddle)
			action = 31;
		else if (open)
			action = 24;
	}
	return vm._strings.caption(3, room, spot == 3 ? 2 : spot, action);
}

void Scene3100::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{8, 6, 0}, {8, 11, 0}, {8, 16, 0}, {8, 18, 0},
		{10, 6, 0}, {10, 13, 0}, {10, 18, 0},
		{12, 4, 23},
		{13, 5, 22}, {13, 12, 0}, {13, 17, 0},
		{15, 30, 51}, {15, 39, 50},
		{18, 12, 55},
		{19, 7, 56},
		{21, 14, 52}, {21, 17, 53}, {21, 23, 54}, {21, 38, 51},
		{23, 16, 57},
		{25, 46, 58}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene3100::useWell(RunawayEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &lid = flags[kWellLid]; // Locked, unlocked, open.
	const bool lit = flags[kLitWell];
	const bool empty = flags[kRetrievedBoot];
	bool firstLook = false;
	// Using the keys on a locked lid and opening it with the keys in
	// the inventory start the same sequence, regardless of the cursor.
	if ((item == kCabinKeys && !lid) || (!item && verb == kUse)) {
		if (!flags[kTakenCabinKeys]) {
			vm.say(flags[kAskedForKeys] ? 8 : 7, flags[kAskedForKeys] ? 0 : 1);
			flags[kSeenWellLock] = 1;
			return;
		}
		vm.walkTo(220, 515, 3);
		if (lid == 2) {
			vm.animate(19);
			lid = 1;
			return;
		}
		if (!lid) {
			vm.say(8, 1);
			vm.animate(21);
			lid = 1;
			firstLook = true;
		}
		vm.animate(18);
		lid = 2;
		if (!firstLook)
			return;
	}

	if (!item || firstLook) { // Inspect the lid or peer into the well.
		if (lid != 2) {
			if (!lid && (!flags[kSeenWellLock] || vm._random.getRandomBit())) {
				if (!flags[kSeenWell])
					vm.say(7, 0);
				vm.say(7, 1);
				flags[kSeenWellLock] = 1;
			} else {
				vm.say(7, 0);
			}
			flags[kSeenWell] = 1;
			return;
		}

		vm.walkTo(220, 515, 3);
		vm.animate(20);
		if (!vm.loadBackground(kScene3100, !lit ? 27 : empty ? 29 : 28)) {
			vm.fail("Cannot load the Runaway 3 well");
			return;
		}
		vm._animation = lit ? 31 : 30;
		if (firstLook) {
			vm.say(8, 2);
		} else if (!lit) {
			vm.say(7, 2 + vm._random.getRandomBit());
		} else if (empty) {
			vm.repeatLine(kSeenWellBottom, 7, 2, 6);
		} else if (!flags[kSeenBoot] && vm.hasRestoredLines(vm.lineId(9, 2)) && vm._random.getRandomBit()) {
			vm.say(9, 2);
			flags[kSeenBoot] = 1;
		} else {
			vm.repeatLine(kSeenBoot, 7, 2, 4);
		}
		vm._animation = -1;
		if (!vm.loadBackground(kScene3100, 0)) {
			vm.fail("Cannot restore the Runaway 3 back porch");
			return;
		}
		vm.animate(20, 8, 0);
		return;
	}

	switch (item) {
	case kCabinKeys: // Use the cabin keys on the well cover.
		if (lid == 1) {
			vm.say(13, 0);
			vm.walkTo(220, 515, 3);
			vm.animate(18);
			lid = 2;
			vm.say(13, 1);
		} else {
			vm.refuseDiscard();
		}
		break;
	case kGlowStick: // Drop the light stick into the well.
		if (lid == 2) {
			vm.speak(7000);
			vm.walkTo(220, 515, 3);
			vm.animate(23, 0, 33, 24);
			vm.playMovieRange("DATAVC05.000", 1, 111);
			vm.removeItem(kGlowStick);
			flags[kLitWell] = 1;
		} else {
			vm.say(9, 0);
		}
		break;
	case kArrow: // Shoot the tethered arrow to retrieve the boot.
		if (lid != 2)
			vm.say(10, 0);
		else if (!lit)
			vm.say(10, 1);
		else if (!flags[kTakenBow])
			vm.say(10, 2);
		else if (!flags[kTiedArrow])
			vm.say(10, 3);
		else if (!empty) {
			vm.say(10, 4);
			vm.walkTo(220, 515, 3);
			vm.animate(25, 0, 51, 26);
			vm.playMovieRange("DATAVC05.000", 112, 384);
			vm.animate(25, 52, 67, 26);
			vm.removeItem(kArrow);
			flags[kTiedArrow] = 0;
			flags[kRetrievedBoot] = 1;
			vm.take(kBoot, vm.lineId(10, 5));
		} else {
			vm.refuseDiscard();
		}
		break;
	case kHook: // Fish for the boot with the hook.
		if (lid != 2)
			vm.say(11, 0);
		else if (lit && !empty)
			vm.say(11, 1);
		else
			vm.refuseDiscard();
		break;
	case kRope: // Lower the rope into the well.
		if (lid != 2)
			vm.refuse();
		else if (!lit || empty)
			vm.refuseDiscard();
		else if (!flags[kTriedWellRope]) {
			for (uint i = 0; i < 4; ++i)
				vm.say(12, i);
			flags[kTriedWellRope] = 1;
		} else {
			vm.say(12, 2 + vm._random.getRandomBit());
		}
		break;
	case kDivingMask: // Inspect the well with the diving goggles.
		vm.say(14, lid != 2 ? 0 : lit ? 2 : 1);
		break;
	default:
		if (!lid && (item == kWireCutters || item == kPaddle)) // Cut the lock or pry up the lid with the spatula.
			vm.say(item == kWireCutters ? 15 : 17, 0);
		else if (lid == 2)
			vm.refuseDiscard();
		else
			vm.useCabinItem(item);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
