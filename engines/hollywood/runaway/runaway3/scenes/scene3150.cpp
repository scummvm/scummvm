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

class Scene3150 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	void changeView(RunawayEngine &vm) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 5 || spot == 23; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 2 : spot == 3 ? 7 : spot == 28 ? 6 : 0; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void turnInCabin(RunawayEngine &vm, bool kitchen);
	static void searchCabin(RunawayEngine &vm);
	static void readNewspaper(RunawayEngine &vm);
};

static const Scene3150 kCabinInteriorScene;

const Room kScene3150 = {kCabinInterior, 1280, 1440, 33, "RESOURCE.C15", 0, 1, 3, kCabinInteriorScene};

void Scene3150::enter(RunawayEngine &vm, uint entrance) const {
	byte *flags = vm._state.flags;
	switch (entrance) {
	case 3151:
	case 3158:
		vm.enter(kCabinInterior, Common::Point(573, 273), 5);
		vm.walkTo(527, 339, 5);
		if (entrance == 3158) {
			vm.say(92, 60);
			vm.say(92, 61);
		}
		break;
	case 3152:
		vm.enter(kCabinInterior, Common::Point(619, 1152), 4);
		vm.animate(26, 0, 10);
		break;
	case 3153:
		vm.enter(kCabinInterior, Common::Point(152, 340), 1);
		vm.animate(16);
		break;
	case 3154:
		vm.enter(kCabinInterior, Common::Point(152, 340), 3);
		if (!flags[kEnteredCabin]) {
			vm.playMovie("DATAVC01.000");
			vm.say(0, 50);
		}
		vm.animate(28);
		if (!flags[kEnteredCabin]) {
			flags[kEnteredCabin] = 1;
			vm.walkTo(310, 362, 3);
			vm.say(0, 51);
			vm.say(0, 52);
			vm.say(0, 53);
		}
		break;
	case 3155:
	case 3157:
		vm.enter(kCabinInterior, Common::Point(712, 1196), 3);
		vm.animate(11, 10, 0);
		if (entrance == 3157) {
			vm.walkTo(718, 1295, 5);
			vm._camera.y = 0;
			vm._state.position = Common::Point(574, 574);
			vm.walkTo(644, 511, 5);
			vm.say(92, 30);
			vm.say(93, 4, true);
			vm.say(92, 31);
			vm.say(93, 31, true);
			vm.say(92, 32);
			vm.walkInView(vm._state.position, 4);
			vm.say(92, 33);
		}
		break;
	case 3156:
		vm.enter(kCabinInterior, Common::Point(644, 511), 4);
		vm.animate(13, 15, 26);
		break;
	default:
		vm.enter(kCabinInterior, Common::Point(710, 403), 1);
		break;
	}
	flags[kEnteredCabin] = 1;
}

void Scene3150::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	const byte zone = vm.walkZone();
	const int x = vm._state.position.x;
	const int y = vm._state.position.y;
	const bool behind = zone == 1 || zone == 3 || zone == 8;
	const bool middle = zone == 2 || zone == 4 || zone == 5 || zone == 9 ||
		(zone == 7 && x > 710 && x < 730) || (y > 720 && y < 1220);

	// Gabbo takes the bat when he leaves the bathroom. Both props share a patch.
	if (!vm._camera.y) {
		if (flags[kTakenGloves] || flags[kGabboAtBridge])
			vm.drawAnimation(15, flags[kGabboAtBridge] ? (flags[kTakenGloves] ? 2 : 1) : 0);
		if (vm._animation == 27)
			vm.drawAnimation(25, vm._frame);
		else if (vm._animation == 28)
			vm.drawAnimation(25, vm._frame < 5 ? 15 + vm._frame : 0);
		if (vm._animation != 32)
			vm.drawAnimation(31, 0);
	} else if (vm._animation == 26 || vm._animation == 30) {
		vm.drawAnimation(26, vm._animation == 26 ? vm._frame : 11 + vm._frame);
	}

	if (vm._animation == 26)
		vm.drawAnimation(29, MIN<uint>(vm._frame, 4));
	else
		vm.drawActor();
	if (vm._animation == 32)
		vm.drawAnimation(31, vm._frame);
	if (vm._camera.y) {
		if (behind || middle)
			vm.drawAnimation(9, 0, true);
		if (behind)
			vm.drawAnimation(10, 0, true);
	} else {
		if (behind) {
			vm.drawAnimation(6, 0, true);
			vm.drawAnimation(8, 0, true);
		}
		if (behind || middle) {
			vm.drawAnimation(5, 0, true);
			vm.drawAnimation(7, 0, true);
		}
	}
	vm.drawAnimation(4, 0, true);
}

float Scene3150::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < RunawayEngine::kHeight)
		scale = 0.05453f * pos.x + 0.39353f * pos.y + 307.91033f;
	else
		scale = MIN(1000.0f, 0.00106f * pos.x + 3.88919f * pos.y - 4041.00268f);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene3150::adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const {
	target.x = vm._camera.y ? CLIP<int>(target.x, 12, 1203) : MIN<int>(target.x, 947);
	return true;
}

byte Scene3150::resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const {
	if (zone == (vm._camera.y ? 18 : 17) ||
			(!spot && pos.y - vm._camera.y >= RunawayEngine::kHeight - 38))
		return RunawayEngine::kTurnAround;
	const byte *flags = vm._state.flags;
	if (((spot == 2 || spot == 29) && !flags[kAskedForKeys]) || (spot == 5 && flags[kTakenGloves]) ||
			(spot == 7 && flags[kGabboAtBridge]))
		return 0;
	return spot;
}

void Scene3150::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (spot == 20) { // Walk into the kitchen.
		if (item) // Try cooking with an item.
			vm.repeatLine(kTriedCooking, 60, 2);
		else {
			vm.walkTo(93, 500, 5);
			vm._camera.y = RunawayEngine::kHeight;
			vm._state.position = Common::Point(1140, 1265);
			vm.walkTo(1121, 1228, 0);
		}
		return;
	}
	if (spot == 2 || spot == 29) { // Look or reach under the kitchen cabinets.
		const bool hook = item == kHook && !flags[kTakenCabinKeys];
		const bool paddle = item == kPaddle && !flags[kTakenEnvelope];
		if (hook || paddle || (!item && look)) { // Look underneath or reach for the keys or envelope with a tool.
			vm.walkTo(712, 1196, 3);
			if (item)
				vm.say(5, 0);
			vm.animate(11);
			vm.enterChapter3(hook ? 3062 : paddle ? 3063 : 3061);
		} else if (!item) { // Feel under the cabinets by hand.
			vm.say(4, vm._random.getRandomBit());
		} else if (item == kArrow || item == kRope || item == kBow || item == kWireCutters) {
			// Probe under the cabinets with the arrow, rope, bow or cutters.
			vm.say(7, 0);
		} else {
			vm.refuseInsert();
		}
		return;
	}

	const bool furniture = isCabinFurniture(spot);
	if (item) {
		// The command to put the paddle back has a recorded reply (action
		// 359), but the original binds it to the generic paddle action.
		if (vm._restoredContent && spot == 23 && item == kPaddle) // Return the spatula to the kitchen utensils.
			vm.say(59, 0);
		else if (furniture) // Put an item in the furniture.
			vm.refuseInsert();
		else if (spot == 1 || spot == 3 || spot == 22 || spot == 28)
			// Throw an item outside, upstairs, onto the porch or into the bathroom.
			vm.refuseDiscard();
		else if (spot == 15 || spot == 16 || spot == 30) // Leave an item on the couch or armchair.
			vm.refusePlacement();
		else
			vm.useCabinItem(item);
		return;
	}
	if (furniture && !look) { // Search the furniture in both views of the cabin.
		// The first search covers every piece of furniture in both views.
		if (!flags[kSearchedCabin]) {
			searchCabin(vm);
		} else if (spot == 24) { // Search the refrigerator again.
			byte &index = flags[kTriedCabinFridge];
			vm.say(47, index < 2 ? index++ : vm._random.getRandomNumber(9) >= 4);
		} else if (spot == 25) { // Search the kitchen cupboard again.
			byte &index = flags[kTriedKitchenCabinet];
			if (index < 3)
				vm.say(49, index++);
			else if (vm._random.getRandomNumber(9) < 4)
				vm.say(49, 2);
			else
				vm.say(47, vm._random.getRandomBit());
		} else {
			const Flag counter = spot == 4 ? kSearchedDresser : spot == 8 ? kSearchedShelves :
				spot <= 10 ? kSearchedBooks : spot == 11 ? kSearchedCupboards : kSearchedDrawers;
			byte &index = flags[counter];
			const uint variant = index < 3 ? index++ : vm._random.getRandomNumber(9) < 4 ? 3 : vm._random.getRandomNumber(2);
			if (spot == 4 || variant >= 2)
				vm.say(13, variant);
			else if ((spot == 9 || spot == 10) && variant == 1)
				vm.say(21, 0);
			else
				vm.say(spot == 8 ? 21 : spot <= 10 ? 23 : spot == 11 ? 25 : 27, variant);
		}
		return;
	}

	switch (spot) {
	case 1: // Look outside or leave the cabin.
		if (look)
			vm.say(2, vm._random.getRandomBit());
		else {
			vm.walkTo(573, 273, 1);
			vm.enterChapter3(3011);
		}
		break;
	case 3: // Go upstairs or talk to Bennett first.
		if (look) {
			vm.repeatLine(kSeenCabinStairs, 11, 2);
		} else if (!flags[kBennettAway]) {
			if (!flags[kCabinStairs]) {
				vm.say(9, 0);
				vm.say(9, 1);
				if (vm.hasRestoredLines(vm.lineId(90, 0)) && vm.hasRestoredLines(vm.lineId(91, 0))) {
					vm.say(90, 0);
					vm.say(91, 0, true);
				}
				vm.walkTo(644, 511, 4);
				vm.animate(13, 0, 14);
				vm.enter(kBennett);
			} else {
				vm.say(9, vm._random.getRandomBit() * 2);
			}
		} else {
			vm.walkTo(152, 340, 5);
			const bool first = flags[kCabinStairs] < 2;
			if (first)
				vm.say(9, 3);
			vm.animate(17);
			if (first)
				vm.playMovie("DATAVC09.000");
			flags[kCabinStairs] = 2;
			vm.enterChapter3(first ? 3021 : 3022);
		}
		break;
	case 4: // Inspect or search the cabinet.
		vm.say(12, vm._random.getRandomBit());
		break;
	case 5: // Inspect or take the boxing gloves.
		if (look) {
			vm.say(14, 0);
		} else {
			vm.walkTo(410, 350, 0);
			vm.animate(24);
			flags[kTakenGloves] = 1;
			vm.take(kBoxingGloves, vm.lineId(15, 0));
		}
		break;
	case 6: // Inspect or draw a moustache on Brian's photo.
		if (look) {
			vm.walkTo(410, 350, 0);
			vm.animate(14);
			byte &seen = flags[kSeenBoxingPhoto];
			const byte variant = seen < 3 ? seen++ : vm._random.getRandomNumber(2);
			vm.playMovie("DATAVC14.000", flags[kTakenGloves] + 1, vm.lineId(16, variant), 0, 0);
			vm.animate(14, 7, 0);
		} else if (flags[kTriedBoxingPhoto] && vm._random.getRandomBit()) {
			vm.refuse();
		} else {
			vm.say(17, 0);
			flags[kTriedBoxingPhoto] = 1;
		}
		break;
	case 7: // Inspect or take the baseball bat.
		if (look) {
			vm.say(18, flags[kSeenBat] && vm._random.getRandomBit());
			flags[kSeenBat] = 1;
		} else {
			vm.repeatLine(kTriedBat, 19, 2);
		}
		break;
	case 8: // Inspect or search the shelves.
		if (!flags[kSearchedCabin] || !vm._random.getRandomNumber(4))
			vm.say(20, 0);
		else
			vm.say(20, 1 + vm._random.getRandomBit());
		break;
	case 9: // Search the first set of bookshelves.
	case 10: // Search the second set of bookshelves.
		if (flags[kSearchedCabin] && !vm._random.getRandomNumber(4))
			vm.say(20, 0);
		else
			vm.say(22, flags[kSearchedCabin] && vm._random.getRandomBit());
		break;
	case 11: // Inspect or search the cupboards.
		if (!flags[kSearchedCabin]) {
			vm.say(24, 0);
		} else {
			vm.say(24, flags[kSeenCupboards] && vm._random.getRandomBit() ? 2 + vm._random.getRandomBit() : 1);
			flags[kSeenCupboards] = 1;
		}
		break;
	case 12: // Search the first set of drawers.
	case 13: // Search the second set of drawers.
		if (!flags[kSearchedCabin])
			vm.say(24, 0);
		else if (flags[kSeenDrawers] == 2 && !vm._random.getRandomNumber(4))
			vm.say(24, 2);
		else
			vm.repeatLine(kSeenDrawers, 26, 2);
		break;
	case 14: // Inspect or sit in the rocking chair.
		if (look) {
			vm.repeatLine(kSeenRocker, 28, 2);
		} else if (flags[kUsedRocker] && vm._random.getRandomNumber(3)) {
			vm.say(29, vm._random.getRandomBit());
		} else {
			vm.say(29, 2);
			vm.walkTo(710, 403, 1);
			vm.animate(32);
			vm._state.facing = 5;
			vm.say(29, 3);
			flags[kUsedRocker] = 1;
		}
		break;
	case 15: // Inspect the couch or take a nap.
	case 30: // Inspect the couch or nap on it from the other view.
		if (look) {
			byte &seen = flags[kSeenSofa];
			if (!flags[kSearchedCabin]) {
				vm.say(30, 0);
				seen = 1;
			} else if (seen < 2) {
				vm.say(30, seen);
				seen = 2;
			} else {
				vm.say(30, vm._random.getRandomBit() ? 2 : vm._random.getRandomBit());
			}
		} else {
			const uint roll = vm._random.getRandomNumber(99);
			if (roll < (flags[kEnteredCabinBedroom] ? 33 : 50))
				vm.say(31, 0);
			else if (flags[kEnteredCabinBedroom] && roll < 66)
				vm.say(31, 1);
			else
				vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		}
		break;
	case 16: // Sit in the armchair or talk to Bennett.
		if (look) {
			byte &seen = flags[kSeenArmchair];
			const uint variant = seen < 2 ? seen++ : vm._random.getRandomBit();
			vm.say(32, flags[kCabinStairs] && !variant ? 2 : variant);
		} else if (flags[kBennettAway]) {
			vm.say(33, 2);
		} else if (!flags[kCabinStairs]) {
			vm.say(33, 0);
		} else {
			if (!flags[kTriedArmchair])
				vm.say(33, 1);
			flags[kTriedArmchair] = 1;
			vm.walkTo(644, 511, 4);
			vm.animate(13, 0, 14);
			vm.enter(kBennett);
		}
		break;
	case 17: // Inspect or take the newspaper or solve the sudoku.
	case 18: // Use the newspaper from the other view.
		if (look) {
			readNewspaper(vm);
		} else if (!flags[kSearchedCabin]) {
			if (!flags[kReadNewspaper])
				readNewspaper(vm);
			vm.say(35, 0);
		} else {
			// The command changes from taking the paper to doing the
			// sudoku or drawing a moustache on Brian's photograph.
			static const byte replies[] = {1, 0, 2, 3};
			byte &attempt = flags[kTriedPaper];
			vm.say(35, replies[attempt]);
			if (!flags[kPaperAlternatives]) {
				if (attempt == 3)
					flags[kPaperAlternatives] = 1;
				else
					++attempt;
			}
		}
		break;
	case 19: // Inspect or light the stove.
		if (look) {
			byte &seen = flags[kSeenCabinStove];
			if (!flags[kSearchedCabin])
				vm.say(38, 0);
			else if (seen < 3)
				vm.say(38, ++seen % 3);
			else
				vm.say(38, vm._random.getRandomNumber(9) < 4 ? 1 : 2 * vm._random.getRandomBit());
		} else if (vm._random.getRandomBit()) {
			vm.say(39, 0);
		} else {
			vm.speak(13010 + vm._random.getRandomBit() * 10);
		}
		break;
	case 22: // Look or go out onto the back porch.
		if (look) {
			vm.say(43, 0);
		} else {
			vm.walkTo(619, 1152, 0);
			vm.animate(30);
			vm.enterChapter3(3101);
		}
		break;
	case 23: // Search the kitchen utensils for the spatula.
		if (look) {
			byte &seen = flags[kSeenUtensils];
			if (!flags[kTakenPaddle])
				vm.say(44, 0);
			else
				vm.say(44, seen < 2 ? 1 - seen++ : vm._random.getRandomBit());
		} else if (flags[kTakenPaddle]) {
			vm.repeatLine(kTriedUtensils, 45, 2, 2);
		} else {
			vm.walkTo(951, 1154, 0);
			vm.say(45, 0);
			vm._music.stop();
			vm.playMusicCue(12);
			vm.animate(12);
			flags[kTakenPaddle] = 1;
			vm.take(kPaddle, vm.lineId(45, 1));
		}
		break;
	case 24: // Inspect or search the refrigerator.
		vm.repeatLine(kSeenCabinFridge, 46, 2);
		break;
	case 25: // Inspect or search the kitchen cupboard.
		vm.repeatLine(kSeenKitchenCabinet, 48, 3);
		break;
	case 26: // Inspect the coffee maker or make coffee.
		if (!flags[kOfferedCoffee] && (look || !flags[kBennettAway])) {
			vm.say(50, 0);
			flags[kSeenCoffeeMaker] = 1;
		} else if (look) {
			vm.repeatLine(kAskedCoffee, 50, 2, 1);
		} else {
			byte &attempt = flags[flags[kBennettAway] ? kTriedMakingCoffee : kTriedCoffee];
			vm.say(51, actionCaption(vm, spot, verb).object == 36 ? 0 : flags[kBennettAway] ? 2 : 1);
			if (attempt < 2)
				++attempt;
		}
		break;
	case 28: // Look into or enter the bathroom.
		if (look) {
			// The original checks an unset sheriff flag for Gabbo's handiwork.
			if (vm._restoredContent && flags[kGabboAtBridge]) {
				vm.say(37, !flags[kSeenBathroom] || vm._random.getRandomNumber(9) < 6 ? 2 : 1);
				flags[kSeenBathroom] = 1;
			} else {
				vm.say(37, vm._random.getRandomNumber(9) >= 6);
			}
		} else {
			vm.walkTo(152, 340, 7);
			vm.animate(27);
			vm.enterChapter3(3071);
		}
		break;
	default:
		vm.refuse();
		break;
	}
}

void Scene3150::changeView(RunawayEngine &vm) const {
	turnInCabin(vm, !vm._camera.y);
}

Verb Scene3150::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 5 || spot == 6)
		return kUse;
	return spot == 1 || spot == 3 || spot == 20 || spot == 22 || spot == 28 ? kGo : kLook;
}

void Scene3150::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (flags[kPaperAlternatives]) {
		static const byte alternatives[] = {0, 1, 1, 2, 3};
		flags[kTriedPaper] = alternatives[vm._random.getRandomNumber(4)];
	}
	flags[kCoffeeAction] = vm._random.getRandomNumber(2);
}

ActionCaption Scene3150::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	// Later searches use the individual furniture captions under verb 3.
	if (verb == kUse && isCabinFurniture(spot))
		return flags[kSearchedCabin] ? ActionCaption(spot, 3) : ActionCaption(40, 1);
	if (verb == kUse) {
		if (spot == 16)
			return ActionCaption(!flags[kBennettAway] && flags[kCabinStairs] ? 31 : 40, verb);
		if (spot == 17 || spot == 18) {
			static const byte commands[] = {39, 39, 32, 33};
			return ActionCaption(commands[flags[kTriedPaper]], verb);
		}
		if (spot == 23 && flags[kTakenPaddle])
			return ActionCaption(34, verb);
		if (spot == 26) {
			if (!flags[kBennettAway] && !flags[kOfferedCoffee])
				return ActionCaption(38, verb);
			const bool away = flags[kBennettAway];
			const byte tried = flags[away ? kTriedMakingCoffee : kTriedCoffee];
			if (tried == 1 || (tried == 2 && flags[kCoffeeAction] != (away ? 2 : 0)))
				return ActionCaption(36, verb);
			return ActionCaption(away ? 37 : 35, verb);
		}
	}
	return ActionCaption(spot, verb);
}

ItemCaption Scene3150::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kCabinInterior);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;
	uint command = 0;
	if (spot == 1 || spot == 3 || spot == 22 || spot == 28)
		return vm._strings.caption(3, room, spot, 20);
	if (spot >= 8 && spot <= 10)
		return vm._strings.caption(3, room, 32, 20);
	if (isCabinFurniture(spot) || spot == 19)
		return vm._strings.caption(3, room, 31, 20);
	if (spot == 20 || spot == 21 || spot == 27)
		return Common::U32String();
	if ((spot == 2 || spot == 29) && item != kGlowStick && item != kBoot && item != kDivingMask && item != kBoxingGloves)
		return vm._strings.caption(3, room, spot, 20);
	switch (item) {
	case kPaddle: // Swat a fly with the spatula.
		command = 34;
		break;
	case kBoxingGloves: // Punch with the boxing gloves.
		command = 35;
		break;
	case kBoot: // Kick with the boot.
		command = 36;
		break;
	case kGlowStick: // Illuminate with the light stick.
		command = 37;
		break;
	case kRope: // Tie up with the rope.
		command = 38;
		break;
	case kArrow: // Stick the arrow into the target.
		command = 39;
		break;
	case kHook: // Stick the fish hook into the target.
	case kDivingMask: // Examine through the diving goggles.
		command = 40;
		break;
	default:
		if (spot == 15 || spot == 16 || spot == 30)
			return vm._strings.caption(3, room, 32, 20);
		if (spot == 23)
			return vm._strings.caption(3, room, 33, 20);
		return Common::U32String();
	}
	return vm._strings.caption(3, room, command, item);
}

void Scene3150::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if ((chunk == 11 && reverse && frame == 2) || (chunk == 30 && frame == 5))
		vm.playFootstep();
	if (chunk == 32 && frame == 53)
		vm.playEffect(26 + vm._random.getRandomBit());
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{11, 8, 0},
		{12, 81, 30},
		{13, 4, 0}, {13, 9, 0}, {13, 14, 29}, {13, 21, 0},
		{13, 26, 0},
		{16, 6, 0}, {16, 12, 0}, {16, 18, 0}, {16, 22, 0},
		{17, 5, 0}, {17, 11, 0}, {17, 16, 0}, {17, 22, 0},
		{17, 28, 0}, {17, 33, 0}, {17, 40, 0},
		{18, 10, 32}, {18, 20, 39}, {18, 50, 33}, {18, 63, 0},
		{18, 69, 0},
		{20, 3, 34}, {20, 46, 0}, {20, 47, 35}, {20, 56, 0},
		{20, 62, 0}, {20, 68, 0}, {20, 74, 0},
		{21, 2, 36}, {21, 60, 37},
		{23, 0, 38},
		{26, 2, 0}, {26, 5, 23},
		{27, 5, 20}, {27, 10, 0},
		{28, 5, 21},
		{30, 5, 22}, {30, 12, 0},
		{32, 4, 0}, {32, 10, 0}, {32, 16, 0}, {32, 26, 24},
		{32, 39, 25}, {32, 70, 28}, {32, 78, 0}, {32, 82, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene3150::turnInCabin(RunawayEngine &vm, bool kitchen) {
	if (kitchen == (vm._camera.y != 0))
		return;

	// The sitting room and kitchen are opposite views of the same floor.
	if (kitchen) {
		vm.walkInView(Common::Point(396, 563), 5);
		vm._camera.y = RunawayEngine::kHeight;
		vm._state.position = Common::Point(748, 1266);
		vm._state.facing = 0;
	} else {
		vm.walkInView(Common::Point(480, 1265), 4);
		vm._camera.y = 0;
		vm._state.position = Common::Point(590, 560);
		vm._state.facing = 1;
	}
	vm._walk.reset(vm._state.position);
}

void Scene3150::searchCabin(RunawayEngine &vm) {
	vm.say(0, 60);
	vm._camera.y = 0;
	vm.animate(18, 0, 71, 19);
	vm.animate(20);
	vm._camera.y = RunawayEngine::kHeight;
	vm.animate(21, 0, 66, 22);
	vm.animate(23);
	vm._state.position = Common::Point(912, 1152);
	vm._state.facing = 5;
	vm._walk.reset(vm._state.position);
	vm._state.flags[kSearchedCabin] = 1;
	vm.say(0, 61);
	vm.say(0, 62);
}

void Scene3150::readNewspaper(RunawayEngine &vm) {
	vm.walkTo(712, 528, 1);
	if (!vm._state.flags[kReadNewspaper]) {
		vm.say(34, 0);
		vm.playMovie("DATAVC16.000", 1, vm.lineId(34, 1), 0, 0);
		vm.say(34, 2);
		vm._state.flags[kReadNewspaper] = 1;
	} else {
		static const byte variants[] = {1, 3, 4, 5};
		vm.playMovie("DATAVC16.000", 1, vm.lineId(34, variants[vm._random.getRandomNumber(3)]), 0, 0);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
