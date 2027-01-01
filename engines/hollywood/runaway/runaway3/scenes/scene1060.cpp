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

class Scene1060 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 2; }
	uint exitDirection(const RunawayEngine &, byte, bool, bool &) const override { return 4; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;
};

static const Scene1060 kUrnChamberScene;

const Room kScene1060 = {kUrnChamber, 1280, 720, 8, "RESOURCE.A06", 0, 1, 3, kUrnChamberScene};

void Scene1060::enter(RunawayEngine &vm, uint) const {
	vm.enter(kUrnChamber, Common::Point(664, 719), 7);
	vm.walkTo(572, 660, 0);
	if (!vm._state.flags[kVisitedChamber]) {
		for (uint i = 0; i <= 2; ++i)
			vm.say(0, i);
		vm.playPlayerFrames(61, 65);
		vm._playerFrame = 65;
		vm.say(0, 3);
		vm.playPlayerFrames(65, 61);
		vm.say(0, 4);
		vm._state.flags[kVisitedChamber] = 1;
	} else if (vm._state.flags[kAngelFell] && !vm._state.flags[kSeenBrickWall]) {
		vm.say(0, 10);
		vm.say(0, 11);
		vm._state.flags[kSeenBrickWall] = 1;
	}
}

void Scene1060::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	// Each modification of the masonry has a pair of views, with and without the urn.
	if (flags[kFiledStone]) {
		const uint pair = flags[kAngelFell] ? 3 : flags[kRiggedStone] ? (flags[kRiggedAngel] ? 2 : 1) : 0;
		vm.drawAnimation(4, pair * 2 + flags[kTakenUrn]);
	} else if (flags[kTakenUrn]) {
		vm.drawAnimation(4, 8);
	}
	uint painting = flags[kMovedPainting] ? 56 : 0;
	if (vm._animation == 6 && vm._frame >= 10)
		painting = MIN<uint>(vm._frame, 56);
	vm.drawAnimation(5, painting);
	vm.drawActor();
}

float Scene1060::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 0.91743f * pos.y + 340.367f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene1060::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	// The painting, the straps and the urn overlap on the same mask.
	if (spot == 2 || spot == 14) {
		if (!flags[kTakenUrn])
			return 2;
		return spot == 14 && flags[kRiggedStone] && !flags[kRiggedAngel] ? 10 : 0;
	}
	if (!flags[kMovedPainting]) {
		if (spot == 1 || spot == 7 || spot == 9)
			return spot;
		if (spot == 3 || spot == 5 || spot == 8 || spot == 12 || spot == 15 || spot == 16)
			return 3;
		return 0;
	}
	if (spot == 3)
		return 0;
	if (spot == 4)
		return 4;
	if (flags[kRiggedStone] && !flags[kRiggedAngel] && (spot == 10 || spot == 12 || spot == 13))
		return 10;
	if (flags[kRiggedStone] && flags[kRiggedAngel] && !flags[kAngelFell] && (spot == 11 || spot >= 15))
		return 11;
	if (spot == 5 || spot == 6 || spot == 12 || spot == 15 || (spot == 8 && flags[kAngelFell]))
		return flags[kAngelFell] ? 6 : 5;
	if (spot >= 10)
		return 0;
	return spot;
}

void Scene1060::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	const bool strap = item == kStrap || item == kOtherStrap;
	if (item) {
		if (spot == 5 && item == kFile) { // File down the stone block.
			if (flags[kFiledStone]) {
				vm.say(15, 10);
				return;
			}
			vm.walkTo(556, 612, 0);
			vm.say(15, 0);
			vm.say(15, 1);
			vm.say(15, 2);
			vm.animate(7, 0, 26);
			vm.playMovie("DATAVA12.000");
			flags[kFiledStone] = 1;
			vm.animate(7, 30, 47);
			vm.say(15, 6);
		} else if ((spot == 5 || spot == 8) && strap) { // Attach a strap to the block or its ring.
			if (!flags[kFiledStone]) {
				vm.repeatLine(kTriedUnfiledStone, 16, 2);
				return;
			}
			if (flags[kRiggedStone]) {
				vm.repeatLine(kTriedRiggedStone, 16, 2, 3);
				return;
			}
			vm.walkTo(556, 612, 0);
			if (!flags[kRiggedAngel])
				vm.say(16, 2);
			vm.animate(7, 49, 69);
			vm.playMovieRange("DATAVA09.000", 1, 53);
			vm.removeItem(item);
			flags[kRiggedStone] = 1;
			if (flags[kRiggedAngel]) {
				vm.say(16, 5);
				vm.walkTo(640, 719, 4);
				vm.enter(kBasement, kJoinStraps);
			} else {
				vm.speak(6010);
			}
		} else if (spot == 6 && item == kBollard) { // Break through the brick wall with the bollard.
			vm.walkTo(556, 612, 0);
			vm.say(17, 0);
			vm.animate(7, 76, 84);
			vm._animation = 7;
			vm._frame = 84;
			vm.say(17, 1);
			vm._animation = -1;
			vm.say(17, 2);
			vm.stopRoomAudio();
			vm.playMovie("DATAVA16.000");
			if (vm.running()) {
				vm.clearChapterState();
				vm.startChapter2();
			}
		} else if ((spot == 5 || spot == 8) && item == kRibbon) // Tie the ribbon to the block or its ring.
			vm.say(18, 0);
		else if ((spot == 7 || spot == 9) && (strap || item == kRibbon)) // Tie a strap or ribbon to another ring.
			vm.repeatLine(kTriedRingStrap, 19, 2);
		else if (spot == 5 && item == kBollard) // Break the block with the bollard.
			vm.say(25, 0);
		else if (spot == 5 && (item == kGrinder || item == kLongGrinder)) // Cut the block with the saw.
			vm.say(26, 0);
		else if (spot == 10 && strap) // Join the two straps.
			vm.say(34, 0);
		else if ((spot == 10 || spot == 11) && item == kRibbon) // Tie the ribbon to the strap.
			vm.say(35, 0);
		else if (spot == 11 && (item == kGrinder || item == kLongGrinder)) // Cut the strap with the saw.
			vm.say(37, 0);
		else
			vm.refuse();
		return;
	}
	switch (spot) {
	case 1: // Look or return to the adjacent room.
		if (look)
			vm.say(2, flags[kAngelFell] ? 2 : vm._random.getRandomBit());
		else {
			vm.walkTo(640, 719, 4);
			vm.enter(kBasement);
		}
		break;
	case 2: // Inspect or take the urn.
		vm.walkTo(556, 612, 0);
		if (look) {
			vm.say(3, 0);
		} else {
			vm.say(4, 0);
			vm.reachForItem(false);
			flags[kTakenUrn] = 1;
			vm.take(kUrn, vm.lineId(4, 1));
			vm.reachForItem(true);
		}
		break;
	case 3: // Examine or move the painting.
	case 4: // Examine, rehang or take the displaced painting.
		if (look) {
			if (!flags[kSeenPainting]) {
				vm.say(5, 0);
				if (spot == 3)
					vm.walkTo(556, 612, 0);
				else
					vm.walkTo(299, 649, 7);
				vm.say(5, 1);
			}
			vm.describeKilgore(true);
		} else if (spot == 3) {
			vm.walkTo(556, 612, 0);
			vm.say(6, 0);
			vm.animate(6);
			flags[kMovedPainting] = 1;
			vm.say(6, 1);
			vm.say(6, 2);
		} else if (vm._cemeteryCommands.painting == 0) {
			vm.say(8, 0);
		} else {
			vm.speak(vm._cemeteryCommands.painting == 1 ? 19010 : 24000);
		}
		break;
	case 5: // Inspect or move the stone block.
		if (look) {
			const uint roll = vm._random.getRandomNumber(4);
			vm.say(9, flags[kFiledStone] && roll >= 2 ? 2 : vm._random.getRandomBit());
		} else if (flags[kFiledStone] && !flags[kTriedStone]) {
			vm.say(10, 3);
			flags[kTriedStone] = 1;
		} else {
			vm.say(10, vm._random.getRandomNumber(flags[kFiledStone] ? 3 : 2));
		}
		break;
	case 6: // Inspect or break through the brick wall.
		if (look) {
			if (!flags[kExaminedWall])
				vm.say(11, 0);
			else
				vm.say(9, 1);
			flags[kExaminedWall] = 1;
		} else {
			vm.say(12, flags[kTriedBrickWall]);
			flags[kTriedBrickWall] = 1;
		}
		break;
	case 7: // Inspect or pull the first metal ring.
	case 8: // Inspect or pull the ring on the block.
	case 9: // Inspect or pull the third metal ring.
		if (look) {
			vm.say(20, vm._random.getRandomNumber(flags[kAskedBrothers] ? 3 : 2));
		} else {
			vm.say(21, flags[kTriedRing] ? vm._random.getRandomNumber(3) : 2);
			flags[kTriedRing] = 1;
		}
		break;
	case 10: // Inspect or pull the strap.
		if (look)
			vm.say(30, 0);
		else {
			vm.say(31, flags[kPulledStrap] ? vm._random.getRandomBit() : 0);
			flags[kPulledStrap] = 1;
		}
		break;
	case 11: { // Inspect or release the joined straps.
		byte &tried = flags[look ? kSeenRigging : kTriedRigging];
		vm.say(look ? 32 : 33, tried ? vm._random.getRandomBit() : 0);
		tried = 1;
		break;
	}
	}
}

void Scene1060::updateCommands(RunawayEngine &vm) const {
	RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	actions.painting = (actions.painting + 1 + vm._random.getRandomBit()) % 3;
}

ActionCaption Scene1060::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (verb == kUse && spot == 4)
		return ActionCaption(actions.painting == 2 ? 21 : 20, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1060::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const bool strap = item == kStrap || item == kOtherStrap;
	const bool grinder = item == kGrinder || item == kLongGrinder;
	uint target = spot;
	uint action = item;
	if (strap && (spot == 5 || spot == 8 || spot == 10)) {
		target = spot == 8 ? 5 : spot;
		action = kStrap;
	} else if (item == kRibbon && (spot == 8 || spot == 11)) {
		target = spot == 8 ? 5 : 10;
	} else if ((strap || item == kRibbon) && (spot == 7 || spot == 9)) {
		target = 7;
		action = kRibbon;
	} else if (grinder && (spot == 5 || spot == 11)) {
		action = kGrinder;
	}
	return vm._strings.caption(3, roomNumber(kUrnChamber), target, action);
}

void Scene1060::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{6, 3, 0}, {6, 14, 120}, {6, 20, 0},
		{6, 33, 0}, {6, 43, 0}, {6, 50, 0},
		{6, 54, 0}, {6, 55, 121}, {6, 65, 0},
		{6, 75, 0}, {6, 81, 0}, {6, 84, 0},
		{7, 5, 0}, {7, 12, 124}, {7, 15, 122},
		{7, 31, 123}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
