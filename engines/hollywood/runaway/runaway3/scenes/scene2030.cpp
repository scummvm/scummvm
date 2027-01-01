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

class Scene2030 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 5 || spot == 9; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 6 : 0; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	int musicTrack(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void playCasinoSequence(RunawayEngine &vm);
	static void advanceRepairs(RunawayEngine &vm);
	static void watchRepairs(RunawayEngine &vm);
	static void tryCasinoHatch(RunawayEngine &vm);
	static void copyTattoo(RunawayEngine &vm);
};

static const Scene2030 kCasinoScene;

const Room kScene2030 = {kCasino, 1280, 720, 20, "RESOURCE.B03", 0, 1, 3, kCasinoScene};

void Scene2030::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kOpenCasino)
		playCasinoSequence(vm);
	else if (entrance == kWatchRepairs)
		watchRepairs(vm);
	else
		vm.enter(kCasino, Common::Point(199, 581), 3);
}

void Scene2030::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._animation == 15 && vm._speaking && vm._npc && !vm._blackout)
		advanceRepairs(vm);
}

void Scene2030::draw(RunawayEngine &vm) const {
	if (vm.hasItem(kTube) || vm._state.flags[kVacuumState])
		vm.drawAnimation(6, 0);
	if (vm.hasItem(kWeight))
		vm.drawAnimation(7, 0);
	uint door = 0;
	if (vm._animation == 11)
		door = vm._frame;
	else if (vm._animation == 12)
		door = vm._frame + 34;
	else if (vm._animation == 15 && vm._frame < 10)
		door = 47 + CLIP<int>((int)vm._frame - 4, 0, 4);
	vm.drawAnimation(8, door);
	uint hatch = 0;
	if (vm._animation == 13)
		hatch = vm._frame > 29 ? MIN<uint>(10, vm._frame - 29) : 0;
	else if (vm._animation == 14 && vm._frame < 5)
		hatch = 5 - vm._frame;
	vm.drawAnimation(9, hatch);
	if (vm._animation == 16 || vm._animation == 18 || vm._animation == 19)
		vm.drawAnimation(10, vm._animation == 16 ? MIN<uint>(vm._frame, 21) : 21);
	if (vm._animation == 18 || vm._animation == 19) {
		// Brian imagines a curtain in front of the copier.
		vm.drawAnimation(16, 46);
		vm.drawAnimation(18, vm._animation == 18 ? vm._frame : 24);
		if (vm._animation == 19)
			vm.drawAnimation(19, vm._frame);
	} else if (vm._animation == 16 && vm._frame == 46 && vm._speaking)
		vm.drawAnimation(16, 46 + vm.mouthFrame());
	else if (vm._animation == 15 && vm._frame == 42 && vm._speaking && !vm._npc)
		vm.drawAnimation(15, 42 + vm.mouthFrame());
	else
		vm.drawActor();
	vm.drawAnimation(5, 0, true);
}

float Scene2030::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < 581)
		scale = 2.64151f * pos.y - 674.717f;
	else if (pos.y < 613)
		scale = 4.375f * pos.y - 1681.875f;
	else
		scale = 1.14943f * pos.y + 295.402f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene2030::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 9 && (!vm._state.flags[kSeenScales] || vm.hasItem(kWeight)))
		return 4;
	if (spot == 5 && (vm.hasItem(kTube) || vm._state.flags[kVacuumState]))
		return 8;
	return spot;
}

void Scene2030::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	const bool look = verb == kLook;
	byte *flags = vm._state.flags;
	const uint roll = vm._random.getRandomNumber(99);
	if (item) {
		if (spot == 3 && (item == kWeight || item == kForceps || item == kIronBar || item == kShackles)) {
			// Hit the photocopier with a heavy tool.
			vm.say(27, 0);
		} else if (!vm._restoredContent) {
			// The original registers the remaining item actions but never assigns them to hotspots.
			vm.refuse();
		} else if (spot == 1) { // Throw an item into the hallway.
			if (roll < 30) {
				vm.inventoryLine(77, 0);
				if (item == kFlower || item == kBox) // Throw the flower or box into the hallway.
					vm.inventoryLine(77, 1);
			} else {
				vm.inventoryLine(77, roll < 60 ? 4 : 5);
			}
		} else if (spot == 2 && item == kFlashlight) { // Shine the flashlight into the air ducts.
			vm.say(29, vm.hasItem(kPlans));
		} else if (spot == 2) { // Throw an item into the air ducts.
			vm.inventoryLine(77, 2 + vm._random.getRandomBit());
		} else if (spot == 3 && item == kPlans) { // Photocopy the layout maps.
			vm.say(24, 0);
		} else if (spot == 3 && item == kPhotocopy) { // Make another copy of the tattoo.
			vm.say(25, 0);
		} else if (spot == 4 && item == kWeight) { // Put the weight back on the scale.
			vm.say(30, 0);
		} else if (spot == 6 && item == kMachete) { // Slash the poster with the machete.
			vm.say(28, 0);
		} else if (spot == 8 && item == kBowl) { // Fill the bowl at the beverage cart.
			vm.say(26, 0);
		} else if (item == kVacuum) { // Vacuum an object in the casino.
			vm.inventoryLine(83, 0);
		} else if (item == kChips || item == kFunnel) { // Use the chips or funnel in the casino.
			vm.inventoryLine(item == kChips ? 78 : 79, vm._random.getRandomBit());
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Look into or return to the hallway.
		if (look) {
			vm.say(2, flags[kSeenCasinoExit] && roll >= 40);
			flags[kSeenCasinoExit] = 1;
		} else {
			vm.walkTo(199, 581, 7);
			vm.animate(11);
			vm.enter(kCorridor, Common::Point(798, 496), 5);
			vm.animate(10, 0, 13, 11);
		}
		break;
	case 2: // Inspect, open or enter the air vent.
		if (!look) {
			tryCasinoHatch(vm);
		} else if (flags[kCasinoHatch]) {
			vm.say(4, 1);
			vm.say(4, 0);
			vm.say(4, 2);
		} else {
			vm.say(4, 0);
		}
		break;
	case 3: // Inspect the photocopier or copy the tattoo.
		if (look) {
			if (!vm.hasItem(kPhotocopy)) {
				vm.say(5, !flags[kSeenCopier] || roll < 50 ? 0 : roll < 75 ? 1 : 2);
				flags[kSeenCopier] = 1;
			} else if (!flags[kLookedAtCopy]) {
				vm.say(5, 3);
				flags[kLookedAtCopy] = 1;
			} else {
				vm.say(5, 0);
				vm.say(5, 4);
			}
		} else if (!flags[kHospitalPhase]) {
			if (roll < 50)
				vm.speak(1019000 + 10 * vm._random.getRandomBit());
			else
				vm.say(6, 0);
		} else if (vm.hasItem(kPhotocopy)) {
			vm.say(6, 2);
		} else {
			copyTattoo(vm);
		}
		break;
	case 4: // Check or repair the scale.
		if (!flags[kSeenScales]) {
			vm.say(7, 0);
			vm.say(7, 1);
			flags[kSeenScales] = 1;
		} else if (look) {
			vm.say(7, roll < 30 ? 0 : roll < 65 ? 2 : 3);
		} else if (vm._scalesAction) {
			vm.say(8, 0);
		} else {
			vm.say(7, 1);
		}
		break;
	case 5: // Inspect or take the plastic tube.
	case 9: // Inspect or take the scale weight.
		if (look) {
			vm.say(spot == 5 ? 11 : 9, 0);
		} else {
			if (spot == 5)
				vm.walkTo(820, 602, 3);
			else {
				vm.speak(1005000 + 10 * vm._random.getRandomNumber(2));
				vm.walkTo(783, 558, 0);
			}
			vm.reachForItem(false);
			vm.take(spot == 5 ? kTube : kWeight, vm.lineId(spot == 5 ? 12 : 10, 0));
			vm.reachForItem(true);
		}
		break;
	case 6: // Inspect or tear down the poster.
		if (look) {
			vm.say(13, roll < 25 ? 0 : roll < 60 ? 1 : 2);
		} else if (!flags[kTriedCasinoPoster] || roll < 50) {
			vm.say(14, 0);
			if (!flags[kTriedCasinoPoster] || roll < 25)
				vm.say(14, 1);
			flags[kTriedCasinoPoster] = 1;
		} else {
			vm.say(14, 2);
		}
		break;
	case 7: // Inspect, move or climb onto the poker table.
		if (look) {
			vm.say(15, vm._random.getRandomNumber(3));
		} else {
			// The original picks a reply but never displays the matching table command.
			const uint action = vm._restoredContent && !flags[kHospitalPhase] ? vm._pokerTableAction : vm._random.getRandomNumber(2);
			if (action < 2)
				vm.say(16, action);
			else
				vm.speak(1024000);
		}
		break;
	case 8: // Inspect the beverage cart or take a drink.
		if (look)
			vm.say(17, vm._random.getRandomNumber(2));
		else if (roll < 80)
			vm.say(18, roll >= 40);
		else
			vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
		break;
	}
}

void Scene2030::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (!vm._demo) {
		if (flags[kSeenScales])
			vm._scalesAction = vm._random.getRandomBit();
		if (vm._restoredContent && !flags[kHospitalPhase])
			vm._pokerTableAction = vm._random.getRandomNumber(2);
	}
}

ActionCaption Scene2030::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint action = verb;
	uint id = spot;
	if (verb == kUse) {
		if (flags[kHospitalPhase] && spot == 5)
			return ActionCaption(spot, verb, 2);
		if (spot == 4)
			id = vm._scalesAction ? 10 : 11;
		if (spot == 7 && vm._restoredContent && !flags[kHospitalPhase])
			id = 12 + vm._pokerTableAction;
	}
	if (spot == 2 && verb == kGo && vm._restoredContent && !flags[kHospitalPhase] && !flags[kCasinoHatch])
		action = kUse;
	return ActionCaption(id, action);
}

ItemCaption Scene2030::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	if (spot == 3 && (item == kWeight || item == kForceps || item == kIronBar || item == kShackles))
		custom = vm._strings.caption(3, roomNumber(kCasino), 3, 30);
	else if (vm._restoredContent && spot <= 2 && custom.empty())
		custom = vm._strings.caption(3, roomNumber(kCasino), 10, 29 + spot);
	else if (vm._restoredContent && custom.empty() && (item == kVacuum || item == kChips || item == kFunnel))
		custom = vm._strings.caption(3, roomNumber(kCasino), 10, item);
	return custom;
}

int Scene2030::musicTrack(RunawayEngine &vm) const {
	return vm._demo ? -1 : 11;
}

void Scene2030::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse) {
		if (chunk == 15 && frame == 36)
			vm.playFootstep();
		return;
	}

	static const AnimationCue cues[] = {
		{11, 7, 0}, {11, 9, 79}, {11, 20, 0}, {11, 25, 0}, {11, 30, 0},
		{12, 6, 78}, {12, 8, 0}, {13, 11, 96},
		{13, 17, 97}, {13, 22, 96}, {13, 32, 100},
		{13, 39, 0}, {14, 1, 96}, {14, 4, 101}, {14, 10, 97},
		{14, 18, 0}, {14, 19, 0},
		{15, 6, 0}, {15, 7, 78}, {15, 12, 0},
		{16, 10, 102}, {16, 17, 0}, {16, 23, 0}, {18, 12, 105}, {19, 3, 104}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene2030::playCasinoSequence(RunawayEngine &vm) {
	vm.enter(kCasino, Common::Point(199, 581), 3);
	vm.animate(12);
	if (!vm._demo) {
		vm.say(0, 0);
		return;
	}
	vm.walkTo(363, 544, 0);
	vm.animate(13);
	vm.playMovie("DATAVB15.000");
	vm._blackout = true;
	for (uint variant = 71; variant <= 75; ++variant)
		vm.say(3, variant);
	vm._blackout = false;
}

void Scene2030::advanceRepairs(RunawayEngine &vm) {
	// Brian closes the door and then listens to the voices in the corridor.
	if (vm._frame < 42) {
		++vm._frame;
		vm.animationSound(15, vm._frame, false);
	} else if (vm._frame >= 71) {
		vm._frame = vm._frame == 101 ? 77 : vm._frame + 1;
	}
}

void Scene2030::watchRepairs(RunawayEngine &vm) {
	vm.enter(kCasino, Common::Point(199, 581), 3);
	vm._animation = 15;
	vm._frame = 0;
	vm._blackout = true;
	vm.say(22, 50, true);
	vm._blackout = false;
	vm.say(22, 51);
	vm.say(22, 52, true);
	if (vm._frame < 42)
		vm.animate(15, vm._frame + 1, 42);
	vm._animation = 15;
	vm._frame = 42;
	vm.say(22, 53);
	vm.say(22, 54, true);
	for (uint i = 60; i <= 66; ++i) {
		if (i == 63)
			vm._frame = 71;
		vm.say(22, i, true);
	}
	if (vm._frame > 75) {
		vm.animate(15, vm._frame, 101);
		vm._frame = 75;
	}
	vm.animate(15, vm._frame, 71);
	vm._animation = 15;
	vm._frame = 42;
	vm.say(22, 67);
	vm.animate(15, 42, 16);
	vm.animate(15, 61, 70);
}

void Scene2030::tryCasinoHatch(RunawayEngine &vm) {
	if (vm._state.flags[kHospitalPhase] == kPlanningEscape) {
		vm.walkTo(363, 544, 0);
		vm.animate(13);
		vm.enter(kDucts, 1);
		return;
	}
	if (vm._state.flags[kHospitalPhase] == kMedicated) {
		vm.say(3, 7);
		vm.say(3, vm._state.flags[kAskedMickey] ? 9 : 8);
		return;
	}
	byte &hatch = vm._state.flags[kCasinoHatch];
	if (hatch) {
		vm.say(3, hatch == 1 ? 5 : hatch == 2 ? 6 : 5 + vm._random.getRandomBit());
		if (hatch < 3)
			++hatch;
		return;
	}
	vm.say(3, 0);
	vm.say(3, 1, true);
	vm.say(3, 2);
	vm.walkTo(363, 544, 0);
	vm.animate(13);
	vm.playMovie("DATAVB15.000");
	vm.animate(14);
	vm._state.facing = 4;
	hatch = 1;
	vm.say(3, 20);
}

void Scene2030::copyTattoo(RunawayEngine &vm) {
	vm.say(6, 1);
	vm.walkTo(363, 544, 0);
	vm.animate(16, 0, 46);
	vm._animation = 16;
	vm._frame = 46;
	vm.say(6, 10);
	vm.say(6, 11);
	vm.animate(18, 0, 11);
	vm.animate(18, 12, 24, -1, vm.lineId(6, 12));
	vm._animation = 18;
	vm._frame = 24;
	vm.say(6, 13);
	vm.animate(19);
	vm.playEffect(106);
	vm._animation = 18;
	vm._frame = 24;
	vm.say(6, 14);
	vm.take(kPhotocopy, vm.lineId(6, 15));
	vm.playEffect(103);
	vm.say(6, 16);
	vm.say(6, 17);
	vm.say(6, 18);
	vm.animate(17);
	vm._state.facing = 4;
	vm.say(6, 19);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
