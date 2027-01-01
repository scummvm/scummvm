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

class Scene3070 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &vm, byte spot) const override;
	uint exitDirection(const RunawayEngine &, byte, bool, bool &) const override { return 2; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void enterBathroom(RunawayEngine &vm);
};

static const Scene3070 kCabinBathroomScene;

const Room kScene3070 = {kCabinBathroom, 1380, 720, 14, "RESOURCE.C07", 0, 1, 3, kCabinBathroomScene};

void Scene3070::enter(RunawayEngine &vm, uint entrance) const {
	switch (entrance) {
	case 3070:
		vm.enter(kCabinBathroom, Common::Point(868, 455), 3);
		break;
	case 3071:
		vm.enter(kCabinBathroom, Common::Point(1345, 575), 5);
		vm.walkTo(1065, 535, 7);
		break;
	case 3072:
		enterBathroom(vm);
		break;
	}
}

void Scene3070::draw(RunawayEngine &vm) const {
	if (vm._state.flags[kGabboAtBridge])
		vm.drawAnimation(11, 0);
	else
		vm.drawAnimation(5, 0);
	vm.drawAnimation(7, vm._animation == 6 ? vm._frame : 0);
	if (vm._animation == 12) {
		vm.drawAnimation(13, 58);
		vm.drawAnimation(12, vm._frame);
	} else if (vm._animation == 13) {
		const bool talking = vm._speaking && !vm._npc && (vm._frame == 5 || vm._frame == 63);
		vm.drawAnimation(13, vm._frame + (talking ? vm.mouthFrame() : 0));
		if (vm._frame <= 49)
			vm.drawAnimation(12, vm._speaking && vm._npc ? vm.mouthFrame() : 0);
	} else if (vm._animation == 9 && vm._frame == 9 && vm._speaking && !vm._npc) {
		vm.drawAnimation(9, 9 + vm.mouthFrame());
	} else {
		vm.drawActor();
	}
	vm.drawAnimation(4, 0, true);
}

float Scene3070::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 0.2607f * pos.x + 3.26537f * pos.y - 950.94251f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene3070::adjustWalkTarget(RunawayEngine &, Common::Point &target) const {
	target.x = MAX<int>(target.x, 146);
	return true;
}

byte Scene3070::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (!flags[kGabboAtBridge] && (spot == 2 || spot == 5 || spot == 10))
		return 0;
	return spot;
}

void Scene3070::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	static const Common::Point targets[] = {
		{1340, 550}, {895, 450}, {580, 290}, {1120, 465}, {515, 460}, {220, 465}, {1078, 480},
		{850, 250}, {160, 585}, {805, 410}
	};
	if (spot && spot <= ARRAYSIZE(targets) && (item || verb != kGo))
		vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, targets[spot - 1]));

	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		const bool tool = item == kArrow || item == kHook || item == kWireCutters;
		const bool mask = item == kDivingMask;
		switch (spot) {
		case 1: // Throw an item out of the bathroom.
			vm.refuseDiscard();
			return;
		case 2: // Put an item in the military chest.
		case 7: // Use an item as fuel for the stove.
			vm.refuseInsert();
			return;
		case 3: // Put an item in the bathtub.
			if (item == kHook || mask || item == kPaddle) // Fish, dive or swat flies in the bathtub.
				vm.say(item == kHook ? 10 : mask ? 11 : 12, 0);
			else
				vm.say(13, vm._random.getRandomBit());
			return;
		case 4: // Use an item on Gina's suitcase.
			if (mask || item == kCabinKeys) // Inspect the suitcase with goggles or try the keys.
				vm.say(mask ? 16 : 17, 0);
			else if (tool || item == kBoot || item == kBoxingGloves) { // Pierce, kick or punch the suitcase.
				if (vm._random.getRandomNumber(4))
					vm.say(18, vm._random.getRandomBit());
				else
					vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
			} else if (item == kGlowStick || item == kRope) // Light up the suitcase or tie it with the rope.
				vm.say(item == kGlowStick ? 22 : 23, 0);
			else
				vm.refuseInsert();
			return;
		case 5: // Throw an item through the hole by the tub.
		case 10: // Throw an item through the other hole.
			if (item == kWireCutters) // Cut the blue cable with the wire cutters.
				vm.say(28, 0);
			else if (tool) // Probe a hole with the arrow or fish hook.
				vm.say(spot == 5 ? 27 : 54, 0);
			else if (mask || item == kGlowStick) // Examine a hole with the goggles or light stick.
				vm.say(29, 0);
			else
				vm.refuseDiscard();
			return;
		case 6: // Store an item in the shower.
			if (mask) // Look into the shower with the goggles.
				vm.say(34, 0);
			else
				vm.refuseInsert();
			return;
		case 8: // Use an item on the paintings.
			if (mask || item == kGlowStick) // Inspect the paintings with the goggles or light stick.
				vm.say(41, 0);
			else if (tool || item == kBoot || item == kBoxingGloves) { // Slash, kick or punch the paintings.
				if (vm._random.getRandomNumber(29) < 14)
					vm.say(43, 0);
				else
					vm.speak(15000 + vm._random.getRandomBit() * 10);
			} else if (vm._random.getRandomNumber(29) < 14)
				vm.speak(13000 + vm._random.getRandomNumber(2) * 10);
			else
				vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
			return;
		case 9: // Drop an item into the toilet.
			if (!flags[kSeenToilet]) {
				vm.say(47, 0);
				flags[kSeenToilet] = 1;
				if (!mask) {
					vm.refuseDiscard();
					return;
				}
			}
			if (mask) { // Inspect the toilet with the diving goggles.
				vm.say(49, 0);
			} else {
				if (flags[kDiscardAction] && flags[kTriedDiscarding] == 2 && vm._random.getRandomBit())
					vm.refuseDiscard();
				else
					vm.say(50, flags[kDiscardAction]);
				if (flags[kTriedDiscarding] < 2) {
					++flags[kTriedDiscarding];
					flags[kDiscardAction] = 1;
				}
			}
			return;
		}
		vm.refuse();
		return;
	}

	switch (spot) {
	case 1: // Look out, close the bathroom door or leave.
		if (verb == kGo) {
			vm.walkTo(1366, 578, 3);
			vm.enterChapter3(3154);
		} else if (look) {
			// The fly is gone once Gina has used the kitchen paddle.
			byte &seen = flags[kSeenBathDoor];
			if (flags[kTakenPaddle]) {
				vm.say(2, 1);
			} else if (seen < 2) {
				vm.say(2, 0);
				++seen;
			} else {
				vm.say(2, vm._random.getRandomBit());
			}
		} else {
			vm.say(3, vm._random.getRandomBit());
		}
		break;
	case 2: // Search the military chest for the light stick.
		if (!look && flags[kTakenLight]) {
			const byte attempt = flags[kArmyChestAction];
			if (attempt == 2)
				vm.speak(11000);
			else
				vm.say(6, 2 + attempt);
			vm.advanceCabinCommand(kTriedArmyChest, kArmyChestAction, 3);
			break;
		}
		vm.walkTo(868, 455, 1);
		vm.animate(8);
		if (look) {
			byte &seen = flags[kSeenArmyChest];
			const uint variant = seen < 2 ? seen++ : vm._random.getRandomBit();
			vm.playMovie("DATAVC13.000", 1, vm.lineId(5, variant), 0, 0);
		} else {
			vm.playMovie("DATAVC13.000", 1, vm.lineId(6, 0), 0, 0);
			flags[kTakenLight] = 1;
			vm.take(kGlowStick, vm.lineId(6, 1));
		}
		vm.animate(8, 12, 0);
		break;
	case 3: // Inspect the bathtub or take a bath.
	case 6: // Inspect or use the shower.
		if (!look) {
			byte &attempt = flags[kTriedShower];
			const uint answer = attempt < 2 ? attempt++ : MIN<uint>(2, vm._random.getRandomNumber(10) / 3);
			if (answer == 0) {
				vm.say(9, 0);
			} else if (answer == 1) {
				vm.say(9, 1);
				vm.say(9, 2);
			} else if (spot == 3) {
				vm.say(9, 3);
			} else {
				vm.say(33, 0);
			}
		} else if (spot == 3) {
			vm.say(8, flags[kSeenBathtub] ? vm._random.getRandomNumber(3) : 0);
			flags[kSeenBathtub] = 1;
		} else {
			vm.walkTo(254, 470, 0);
			vm.animate(6);
			vm._animation = 6;
			vm._frame = 20;
			byte &seen = flags[kSeenShower];
			const uint variant = seen < 3 ? seen++ : vm._random.getRandomBit() ? 0 : 1 + vm._random.getRandomBit();
			vm.say(32, variant == 2 ? 3 : variant);
			vm.animate(6, 20, 0);
			if (seen == 2) {
				vm._state.facing = 4;
				vm.say(32, 2);
			}
		}
		break;
	case 4: // Inspect or search Gina's suitcase.
		if (!look) {
			const byte attempt = flags[kGinaSuitcaseAction];
			if (attempt == 2)
				vm.speak(15000 + vm._random.getRandomBit() * 10);
			else
				vm.say(15, attempt);
			vm.advanceCabinCommand(kTriedGinaSuitcase, kGinaSuitcaseAction, 2);
		} else if (!flags[kSeenGinaSuitcase]) {
			for (uint i = 0; i <= 2; ++i)
				vm.say(14, i);
			flags[kSeenGinaSuitcase] = 1;
		} else {
			vm.say(14, vm._random.getRandomBit());
		}
		break;
	case 5: // Inspect or search the hole by the bathtub.
	case 10: // Look through or search the other hole.
		if (!look) {
			byte &tried = flags[kSearchedHoles];
			if (tried < 3)
				vm.say(26, tried++);
			else
				vm.say(26, vm._random.getRandomNumber(9) < 6 ? 0 : 1 + vm._random.getRandomBit());
		} else if (spot == 5) {
			byte &seen = flags[kSeenBathHole];
			vm.say(25, seen < 2 ? seen++ : vm._random.getRandomNumber(9) >= 6);
		} else if (!flags[kLookedInHole]) {
			vm.walkTo(774, 446, 0);
			vm.animate(10);
			vm._animation = 10;
			vm._frame = 12;
			vm.say(52, 0);
			vm.say(52, 1);
			vm.animate(10, 12, 0);
			flags[kLookedInHole] = 1;
		} else if (flags[kLookedInHole] == 1) {
			vm.say(53, 0);
			flags[kLookedInHole] = 2;
		} else if (vm._random.getRandomNumber(9) < 4) {
			if (vm._restoredContent && vm._random.getRandomBit())
				vm.say(52, 2);
			else
				vm.say(53, 0);
		} else {
			vm.say(26, vm._random.getRandomNumber(2));
		}
		break;
	case 7: // Inspect or light the stove.
		if (look) {
			vm.repeatLine(kSeenBathStove, 36, 3);
		} else {
			vm.say(37, flags[kTriedBathStove] && vm._random.getRandomBit());
			flags[kTriedBathStove] = 1;
		}
		break;
	case 8: // Examine or critique the paintings.
		if (look) {
			vm.say(39, flags[kPicturesAction]);
			vm.advanceCabinCommand(kSeenPictures, kPicturesAction, 4);
		} else if (vm._random.getRandomBit()) {
			vm.say(40, vm._random.getRandomBit());
		} else {
			vm.speak(15000 + vm._random.getRandomBit() * 10);
		}
		break;
	case 9: // Inspect the toilet or lift the lid.
		if (!flags[kSeenToilet]) {
			vm.say(47, 0);
			flags[kSeenToilet] = 1;
			if (look) {
				vm.say(47, 1);
				break;
			}
		}
		if (look && flags[kSeenToilet] == 1) {
			for (uint i = 2; i <= 4; ++i)
				vm.say(47, i);
			flags[kSeenToilet] = 2;
		} else if (look) {
			if (vm._random.getRandomBit()) {
				vm.say(47, 5 + vm._random.getRandomBit());
			} else {
				vm.say(47, 2);
				if (vm._random.getRandomBit()) {
					vm.say(47, 3);
					vm.say(47, 4);
				}
			}
		} else if (flags[kSeenToilet] == 2) {
			vm.say(48, (flags[kToiletAction] + 2) % 3);
			vm.advanceCabinCommand(kTriedToilet, kToiletAction, 3);
		} else {
			vm.say(48, flags[kTriedToiletLid] && vm._random.getRandomBit());
			flags[kTriedToiletLid] = 1;
		}
		break;
	}
}

Verb Scene3070::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (spot == 1 && vm._state.flags[kTriedShower] >= 2)
		return verb == kGo ? kUse : kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

bool Scene3070::takeCursor(const RunawayEngine &vm, byte spot) const {
	return spot == 2 && !vm._state.flags[kTakenLight];
}

void Scene3070::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (flags[kTriedGinaSuitcase] == 2)
		flags[kGinaSuitcaseAction] = (flags[kGinaSuitcaseAction] + 1) % 3;
	if (flags[kSeenPictures] == 4)
		flags[kPicturesAction] = (flags[kPicturesAction] + 1) % 4;
	if (flags[kTriedArmyChest] == 3)
		flags[kArmyChestAction] = (flags[kArmyChestAction] + 1) % 3;
	if (flags[kTriedToilet] == 3)
		flags[kToiletAction] = (flags[kToiletAction] + 1) % 3;
	if (flags[kTriedDiscarding] == 2)
		flags[kDiscardAction] ^= 1;
}

ActionCaption Scene3070::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (spot == 8 && verb == kLook)
		return ActionCaption(23 + flags[kPicturesAction], verb);
	if (verb == kUse) {
		switch (spot) {
		case 2: // Search or close the military chest.
			return ActionCaption(32 + flags[kArmyChestAction], verb);
		case 4: // Take, search or empty Gina's suitcase.
			return ActionCaption(20 + flags[kGinaSuitcaseAction], verb);
		case 9: // Inspect the toilet, lift the lid or open the tank.
			return ActionCaption(flags[kSeenToilet] == 2 ? 29 + flags[kToiletAction] : 27 + flags[kSeenToilet], verb);
		}
	}
	return ActionCaption(spot, verb);
}

ItemCaption Scene3070::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	const uint room = roomNumber(kCabinBathroom);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;
	uint command = 0;
	if (item == kDivingMask && (spot == 4 || spot == 5 || spot == 6 || spot >= 8))
		command = 22;
	else if (item == kGlowStick && (spot == 4 || spot == 5 || spot == 6 || spot == 8 || spot == 10))
		command = 29;
	else if (spot == 4 || spot == 8) {
		switch (item) {
		case kBoot: // Kick the suitcase or paintings.
			command = 26;
			break;
		case kBoxingGloves: // Punch the suitcase or paintings.
			command = 27;
			break;
		case kWireCutters: // Slash the suitcase or paintings with the cutters.
			command = 28;
			break;
		case kHook: // Slash the paintings with the hook.
		case kArrow: // Slash the paintings with the arrow.
			command = 28;
			break;
		case kRope: // Tie the rope to the suitcase.
			command = spot == 4 ? 30 : 0;
			break;
		default: command = spot == 4 ? 24 : 0; break;
		}
	} else {
		static const byte commands[] = {0, 31, 24, 23, 24, 25, 32, 33, 0, 21, 25};
		if (spot < ARRAYSIZE(commands))
			command = commands[spot];
		if (spot == 9 && flags[kSeenToilet])
			command = 20 + flags[kDiscardAction];
	}
	return command ? vm._strings.caption(3, room, command, 25) : Common::U32String();
}

void Scene3070::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse) {
		if (chunk == 6 && frame == 6)
			vm.playEffect(43);
		return;
	}

	static const AnimationCue cues[] = {
		{6, 10, 42},
		{8, 5, 0},
		{10, 5, 0},
		{12, 32, 0}, {12, 41, 0}, {12, 47, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene3070::enterBathroom(RunawayEngine &vm) {
	vm.enter(kCabinBathroom, Common::Point(868, 455), 4);
	vm.playMusicCue(14);
	vm.animate(13, 0, 5);
	vm._animation = 13;
	vm._frame = 5;
	vm.say(0, 0);
	vm.animate(13, 39, 49, -1, vm.lineId(0, 1), true);
	vm.animate(13, 50, 58);
	vm.animate(12, 24, 50);
	vm.animate(13, 60, 63);
	vm._animation = 13;
	vm._frame = 63;
	vm.say(0, 2);
	vm.animate(13, 63, 60, -1, vm.lineId(0, 3), true);
	vm._animation = 13;
	vm._frame = 58;
	vm.say(0, 4);
	vm.animate(13, 82, 98);
	vm.playMovie("DATAVC13.000", 1, vm.lineId(0, 5), 0, 0);
	vm.playEffect(41);
	vm.playMovieRange("DATAVC13.000", 1, 72);
	vm.animate(9, 0, 9);
	vm._animation = 9;
	vm._frame = 9;
	vm.say(0, 6);
	vm.say(0, 7, true);
	vm.animate(9, 28);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
