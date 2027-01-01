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

class Scene3110 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 2 || spot == 3; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 3 ? 5 : 4; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
};

static const Scene3110 kShedScene;

const Room kScene3110 = {kShed, 1280, 720, 7, "RESOURCE.C11", 0, 1, 3, kShedScene};

void Scene3110::enter(RunawayEngine &vm, uint entrance) const {
	byte *flags = vm._state.flags;
	vm.enter(kShed, Common::Point(), 0);
	if (!flags[kVisitedShed] && entrance == 3111) {
		vm.playMovieRange("DATAVC12.000", 1, 175);
		vm.say(0, 0);
	} else {
		vm.animate(4, 0, 17);
		vm.animate(4, 18, 30);
		if (flags[kSeenRaincoat] && !flags[kAskedConference]) {
			byte &visits = flags[kRaincoatVisits];
			if (!visits || visits == 2 || visits == 5)
				vm.say(0, !visits ? 10 : visits == 2 ? 11 : 12);
			if (++visits == 6)
				visits = 3;
		}
	}
	flags[kVisitedShed] = 1;
}

void Scene3110::draw(RunawayEngine &vm) const {
	if (vm._state.flags[kTakenMask])
		vm.drawAnimation(5, 0);
	if (vm._state.flags[kTakenRope])
		vm.drawAnimation(6, 0);

	// There is no walking sprite in the overhead view. Each direction has
	// a turn, a neutral frame and a set of talking frames in the same reel.
	uint frame = vm._animation == 4 ? vm._frame : vm._npcFrame ? vm._npcFrame : 41;
	if (vm._animation < 0 && vm._speaking)
		frame += vm.mouthFrame();
	vm.drawAnimation(4, frame);
}

byte Scene3110::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 2 && flags[kTakenMask])
		return 0;
	if (spot == 3 && flags[kTakenRope])
		return 12;
	return spot;
}

uint Scene3110::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	return spot == 10 && vm._state.flags[kSeenRodHolder] ? 16 : spot;
}

void Scene3110::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (spot == 1) { // Look outside or leave the shed.
		if (item) { // Throw an item out of the shed.
			vm.refuseDiscard();
		} else if (look) {
			if (flags[kSeenShedExit] && vm._random.getRandomBit())
				vm.speak(11010);
			else
				vm.say(2, 0);
			flags[kSeenShedExit] = 1;
		} else {
			vm.animate(4, 174, 199);
			vm.enterChapter3(3014);
		}
		return;
	}

	static const byte turns[] = {0, 0, 60, 128, 0, 84, 84, 106, 60, 60, 60, 106, 128, 106, 128};
	if (spot >= ARRAYSIZE(turns))
		return;
	const int turn = turns[spot];
	if (turn) {
		const int end = turn == 60 ? 63 : turn + 1;
		vm.animate(4, turn, end);
		vm._npcFrame = end + 1;
	}

	switch (spot) {
	case 2: // Inspect or take the diving goggles.
		if (item) { // Use an item on the diving goggles.
			vm.refuse();
		} else if (look) {
			vm.say(4, 0);
		} else {
			vm.animate(4, 157, 161);
			flags[kTakenMask] = 1;
			vm.take(kDivingMask, vm.lineId(kDivingMask, 0, true));
			vm.animate(4, 161, 157);
		}
		break;
	case 3: // Inspect or take the rope.
		if (item) { // Use an item on the rope.
			vm.refuse();
		} else if (look) {
			vm.say(6, 0);
		} else {
			vm.animate(4, 149, 154);
			flags[kTakenRope] = 1;
			vm.take(kRope, vm.lineId(7, 0));
			vm.animate(4, 154, 149);
			vm.say(7, 1);
			if (flags[kAskedAboutCleaning] == 2)
				vm.say(7, 2);
			vm.say(7, 3);
		}
		break;
	case 4: // Rummage through the boxes.
		if (item) { // Put an item in the boxes.
			vm.refuseInsert();
		} else if (look) {
			byte &seen = flags[kSeenCrates];
			if (seen < 3)
				vm.say(8, seen++);
			else
				vm.say(8, vm._random.getRandomNumber(9) < 3 ? 0 : 1 + vm._random.getRandomBit());
		} else {
			vm.say(9, flags[kShedCrate]);
			flags[kTriedCrates] = 1;
		}
		break;
	case 5: // Inspect or run the washing machine.
		if (item == kArrow || item == kHook || item == kBoot || item == kDivingMask || item == kWireCutters) {
			// Wash the arrow, hook, boot, goggles or wire cutters.
			if (flags[kWashedItem] && vm._random.getRandomNumber(9) >= 7)
				vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
			else
				vm.say(13, 0);
			flags[kWashedItem] = 1;
		} else if (item == kShades || item == kMobile || item == kEnvelope || item == kLaptop || item == kNote) {
			// Wash the sunglasses, electronics or papers.
			vm.say(14, 0);
			if (!flags[kWashedPaper] || vm._random.getRandomNumber(9) < 3)
				vm.say(14, 1);
			flags[kWashedPaper] = 1;
		} else if (item) { // Put another item in the washer.
			vm.inventoryLine(62, vm._random.getRandomBit());
		} else if (look) {
			byte &seen = flags[kSeenWasher];
			if ((seen < 2 ? seen++ : vm._random.getRandomBit()) == 0) {
				vm.say(11, 0);
				if (flags[kAskedAboutCleaning] == 2)
					vm.say(11, 1);
			} else {
				vm.say(11, 2);
			}
		} else if (flags[kTriedWasher] && vm._random.getRandomNumber(9) >= 6) {
			vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		} else {
			vm.say(12, 0);
			flags[kTriedWasher] = 1;
		}
		break;
	case 6: // Inspect or start the dryer.
		if (item == kBoot) { // Dry the boot.
			vm.say(18, 0);
		} else if (item) { // Dry another item.
			vm.repeatLine(kDriedItem, 19, 2);
		} else if (look) {
			if (flags[kSeenDryer] == 2 && !vm._random.getRandomNumber(4))
				vm.say(11, 2);
			else
				vm.repeatLine(kSeenDryer, 16, 2);
		} else {
			vm.say(17, 0);
			if (!flags[kTriedDryer] || vm._random.getRandomNumber(9) < 3)
				vm.say(17, 1);
			flags[kTriedDryer] = 1;
		}
		break;
	case 7: // Inspect or take the sheriff's photograph.
		if (item == kWireCutters) { // Use the wire cutters on the photograph.
			vm.refuse();
		} else if (item) { // Use another item on the photograph.
			vm.useCabinItem(item);
		} else if (look) {
			vm.animate(4, 162, 172);
			uint variant;
			if (flags[kBennettAway] && !(vm._restoredContent && flags[kGabboAtBridge])) {
				variant = flags[kSeenSheriffPhoto] ? vm._random.getRandomNumber(2) : 2;
				flags[kSeenSheriffPhoto] = 1;
			} else {
				byte &seen = flags[kSeenShedPhoto];
				variant = seen < 2 ? seen++ : vm._random.getRandomBit();
			}
			vm.playMovie("DATAVC11.000", 1, vm.lineId(20, variant), 13, 27, 13);
			vm.animate(4, 172, 162);
		} else {
			vm.repeatLine(kTriedShedPhoto, 21, 2);
		}
		break;
	case 8: // Inspect or take the wetsuit.
		if (item) // Use an item on the wetsuit.
			vm.useCabinItem(item);
		else if (look && flags[kSeenWetsuit] == 2)
			vm.say(22, vm._random.getRandomNumber(9) >= 7);
		else
			vm.repeatLine(look ? kSeenWetsuit : kTriedWetsuit, look ? 22 : 23, 2);
		break;
	case 9: // Inspect or take the raincoat.
		if (item == kPaddle) { // Shake out the raincoat with the spatula.
			vm.say(26, 0);
		} else if (item) { // Use another item on the raincoat.
			vm.useCabinItem(item);
		} else if (flags[kAskedConference]) {
			vm.say(look ? 24 : 25, look ? 2 : 3);
		} else if (look || !flags[kSeenRaincoat]) {
			byte &seen = flags[kSeenRaincoat];
			vm.say(24, seen < 2 ? seen++ : vm._random.getRandomNumber(9) >= 6);
		} else {
			vm.repeatLine(kTriedRaincoat, 25, 2);
			if (!vm._random.getRandomNumber(3))
				vm.say(25, 2);
		}
		break;
	case 10: // Identify or take the fishing rod rack.
		if (item) { // Hang an item on the fishing rod rack.
			const bool fits = item == kArrow || item == kGlowStick || item == kBow || item == kWireCutters || item == kPaddle;
			const bool identify = fits || item == kShades || item == kHook || item == kCabinKeys ||
				item == kRope || item == kBoxingGloves || item == kPendant;
			if (!flags[kSeenRodHolder] && identify)
				vm.speak(10000 + vm._random.getRandomBit() * 10);
			else if (fits)
				vm.repeatLine(kUsedRodHolder, 29, 2);
			else
				vm.refusePlacement();
		} else if (look || !flags[kSeenRodHolder]) {
			byte &seen = flags[kSeenRodHolder];
			vm.say(27, seen < 3 ? seen++ : 1 + vm._random.getRandomBit());
			if (!look)
				vm.say(28, 0);
		} else if (flags[kTriedRodHolder] && vm._random.getRandomNumber(9) >= 7) {
			vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		} else {
			vm.say(28, 1);
			flags[kTriedRodHolder] = 1;
		}
		break;
	case 11: // Inspect or take something from the table.
		if (item) // Leave an item on the table.
			vm.refusePlacement();
		else if (look && flags[kSeenShedTable] == 2)
			vm.say(32, !vm._random.getRandomNumber(4) ? 1 : 2 * vm._random.getRandomBit());
		else
			vm.repeatLine(look ? kSeenShedTable : kTriedShedTable, look ? 32 : 33, 2);
		break;
	case 12: // Inspect or take the fishing basket.
		if (item) // Put an item in the fishing basket.
			vm.refuseInsert();
		else
			vm.repeatLine(look ? kSeenBasketInShed : kTriedBasketInShed, look ? 35 : 36, 2);
		break;
	case 13: // Inspect or take the tools.
		if (item) { // Leave an item with the tools.
			vm.refusePlacement();
		} else if (look) {
			byte &seen = flags[kSeenShedTools];
			vm.say(38, seen < 2 ? seen++ : vm._random.getRandomNumber(9) >= 6);
		} else {
			byte &tried = flags[kTriedShedTools];
			if (tried < 2 ? tried++ : vm._random.getRandomBit())
				vm.speak(18000);
			else
				vm.say(39, 0);
		}
		break;
	case 14: // Inspect or take the boot.
		if (item == kBoot || item == kLaptop) // Reunite the boots or put the laptop in the boot.
			vm.say(item == kBoot ? 43 : 44, 0);
		else if (item) // Put another item in the boot.
			vm.refuseInsert();
		else if (look && flags[kRetrievedBoot])
			vm.say(41, 2);
		else
			vm.repeatLine(look ? kSeenShedBoot : kTriedShedBoot, look ? 41 : 42, 2);
		break;
	}
	if (turn) {
		vm.animate(4, vm._npcFrame - 1, turn);
		vm._npcFrame = 0;
	}
}

void Scene3110::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (flags[kTriedCrates])
		flags[kShedCrate] = vm._random.getRandomNumber(4);
}

ActionCaption Scene3110::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (spot == 4 && verb == kUse)
		return ActionCaption(20 + flags[kShedCrate], verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene3110::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kShed);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;
	return vm._strings.caption(3, room, spot, 20);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
