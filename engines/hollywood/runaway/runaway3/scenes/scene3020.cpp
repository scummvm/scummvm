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

class Scene3020 final : public RunawayScene {
public:
	bool loadExtraGraphics(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 9 && frame == 29; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	bool canWalkToZone(const RunawayEngine &, byte zone) const override { return zone != 3 && zone != 6; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 || spot == 3 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &vm, byte spot) const override;
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 3 ? 5 : 4; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static bool placeCabinLaptop(RunawayEngine &vm);
	static void useCabinLaptop(RunawayEngine &vm, bool connect);
	static uint bedroomItemCommand(byte spot, byte item);
};

static const Scene3020 kCabinBedroomScene;

const Room kScene3020 = {kCabinBedroom, 1380, 720, 18, "RESOURCE.C02", 0, 1, 3, kCabinBedroomScene};

bool Scene3020::loadExtraGraphics(RunawayEngine &vm) const {
	return !vm._state.flags[kLaptopConnected] || placeCabinLaptop(vm);
}

void Scene3020::enter(RunawayEngine &vm, uint entrance) const {
	byte *flags = vm._state.flags;
	flags[kEnteredCabinBedroom] = 1;
	switch (entrance) {
	case 3021:
		vm.enter(kCabinBedroom, Common::Point(220, 245), 7);
		vm.animate(9, 0, 28);
		vm._animation = 9;
		vm._frame = 29;
		vm.say(0, 0);
		vm.animate(9, 47, 55);
		vm.walkInView(vm._state.position, 4);
		vm.say(0, 1);
		vm.say(0, 2);
		break;
	case 3022:
		vm.enter(kCabinBedroom, Common::Point(1231, 400), 0);
		vm.animate(8, 16);
		break;
	case 3023:
		vm.enter(kCabinBedroom, Common::Point(35, 268), 3);
		vm.walkTo(155, 280, 3);
		break;
	case 3024:
		vm.enter(kCabinBedroom, Common::Point(780, 585), 0);
		vm.walkTo(765, 550, 0);
		break;
	case 3025:
		vm.enter(kCabinBedroom, Common::Point(537, 565), 5);
		break;
	case 3020:
		vm.enter(kCabinBedroom, Common::Point(650, 545), 4);
		break;
	}
}

void Scene3020::draw(RunawayEngine &vm) const {
	const bool laptop = vm._state.flags[kLaptopConnected];
	if (vm._state.flags[kTakenPendant])
		vm.drawAnimation(13, 0);

	const bool atDesk = vm._animation == 10;
	const bool sitting = atDesk && vm._frame >= 26 && vm._frame <= 119;
	const bool calling = atDesk && vm._frame >= 120;
	if (!sitting)
		vm.drawAnimation(11, 26);
	vm.drawActor();
	if (sitting)
		vm.drawAnimation(11, vm._frame);
	if (!atDesk || calling)
		vm.drawAnimation(laptop ? 16 : 4, 0, true);
	uint phone = 5;
	if (calling) {
		if (vm._frame <= 144)
			phone = MAX<uint>(126, vm._frame) - 121;
		else
			phone = vm._frame < 158 ? 30 + vm._frame - 149 : 5;
	}
	vm.drawAnimation(12, phone);
	vm.drawAnimation(5, 0, true);
	vm.drawAnimation(6, 0, false, vm._camera.x);
}

float Scene3020::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 1.50376f * pos.y + (pos.x < 871 ? 0.05976f * pos.x + 54.39815f : -0.02187f * pos.x + 125.41708f);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene3020::adjustWalkTarget(RunawayEngine &, Common::Point &target) const {
	target.x = MIN<int>(target.x, 1285);
	return true;
}

byte Scene3020::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if ((spot == 4 && !flags[kLaptopConnected]) || (spot == 6 && flags[kLaptopConnected]))
		return 0;
	return spot;
}

void Scene3020::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	static const Common::Point targets[] = {
		{1230, 590}, {765, 715}, {170, 300}, {375, 410}, {457, 605}, {265, 430}, {1030, 320},
		{1125, 335}, {1090, 335}, {450, 245}, {865, 295}, {220, 170}, {1063, 340}, {925, 303},
		{775, 265}, {375, 600}
	};
	if (spot && spot <= ARRAYSIZE(targets) && (item || verb != kGo))
		vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, targets[spot - 1]));

	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		const uint command = bedroomItemCommand(spot, item);
		if (spot == 4 && (item == kBoxingGloves || item == kCabinKeys)) // Punch the laptop or try the keys on it.
			vm.say(item == kBoxingGloves ? 9 : 10, 0);
		else if (spot == 5 && (item == kLaptop || item == kMobile)) // Connect the laptop or cell phone to the telephone.
			vm.say(item == kLaptop ? 13 : 14, 0);
		else if (spot == 6 && item == kLaptop) // Connect the laptop to the transformer.
			useCabinLaptop(vm, true);
		else if (spot == 6 && item == kMobile) // Charge the cell phone.
			vm.say(18, 0);
		else if (spot == 7 && item == kPendant) // Return the locket to the trophy.
			vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		else if (spot == 10 && item == kWireCutters) // Cut the sheets with the wire cutters.
			vm.bedroomItemAction(32);
		else if (spot == 10 && (item == kRope || item == kDivingMask))
			// Tie the rope to the bed or examine it with the goggles.
			vm.say(item == kRope ? 30 : 31, 0);
		else if (spot == 11 && !flags[kTriedWindowItem]) { // Throw an item through the window for the first time.
			vm.say(36, 0);
			flags[kTriedWindowItem] = 1;
		} else if ((spot == 12 || spot == 14) && item == kCabinKeys) // Lock the closet or boxes with the keys.
			vm.say(39, 0);
		else if (spot == 15 && item == kBoot) // Kick the football with the boot.
			vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
		else if (spot == 15 && (item == kPaddle || item == kBow))
			// Hit the football with the spatula or shoot it with the bow.
			vm.say(item == kPaddle ? 50 : 52, 0);
		else if (spot == 16 && (item == kMobile || item == kLaptop))
			// Connect the cell phone or laptop to the wireless router.
			vm.say(item == kMobile ? 65 : 66, 0);
		else if (spot <= 3 || spot == 11) // Throw an item down the stairs, into the corridor or through the window.
			vm.refuseDiscard();
		else if (command == 30 && item == kEnvelope) // Put a bedroom object in the envelope.
			vm.inventoryLine(54, 0);
		else if (command >= 30 || (command == 25 && item == kPaddle))
			// Try the spatula or another tool on a bedroom object.
			vm.bedroomItemAction(command);
		else if (spot == 9 || spot == 13 || spot == 14) // Put an item in the box, dresser or packing boxes.
			vm.refuseInsert();
		else if (spot == 7 || spot == 10 || spot == 12) // Leave an item on the trophy, bed or in the closet.
			vm.refusePlacement();
		else
			vm.refuse();
		return;
	}

	switch (spot) {
	case 1: // Look or go downstairs.
		if (!look) {
			vm.walkTo(1231, 400, 4);
			vm.animate(7);
			vm.enterChapter3(3153);
		} else if (!flags[kSeenStairs]) {
			vm.say(2, 0);
			vm.say(2, 1);
			flags[kSeenStairs] = 1;
		} else {
			vm.say(2, 2 + vm._random.getRandomBit());
		}
		break;
	case 2: // Enter the corridor on the right.
	case 3: // Enter the corridor on the left.
		if (look) {
			vm.say(5, vm._random.getRandomNumber(2));
		} else {
			vm.walkTo(spot == 2 ? 773 : 0, spot == 2 ? 621 : 293, spot == 2 ? 4 : 5);
			vm.enterChapter3(spot == 2 ? 3091 : 3092);
		}
		break;
	case 4: // Inspect the laptop or enter the password.
		if (look)
			vm.say(7, 0);
		else
			useCabinLaptop(vm, false);
		break;
	case 5: // Inspect the telephone or make a call.
		if (look) {
			vm.say(11, flags[kCallsMade] ? vm._random.getRandomNumber(2) : 0);
			flags[kSeenBedsidePhone] = 1;
		} else {
			vm.walkTo(537, 565, 5);
			if (!flags[kCallsMade]) {
				if (!flags[kSeenBedsidePhone])
					vm.say(11, 0);
				flags[kSeenBedsidePhone] = 1;
				vm.say(12, 0);
			}
			vm.animate(10, 120, 144);
			if (flags[kCallsMade] < 3)
				++flags[kCallsMade];
			vm.enter(kPhoneCall);
		}
		break;
	case 6: // Inspect or connect the transformer.
		if (!look) {
			vm.say(16, flags[kFoundLaptop] ? vm._random.getRandomBit() : 0);
		} else if (!flags[kSeenTransformer]) {
			vm.say(15, 0);
			if (!flags[kFoundLaptop])
				vm.say(15, 1);
			flags[kSeenTransformer] = 1;
		} else {
			vm.say(15, vm._random.getRandomBit() ? 2 : 0);
		}
		break;
	case 7: // Inspect the trophy or take the locket.
		if (flags[kTakenPendant]) {
			if (!look) {
				vm.say(20, 3 + vm._random.getRandomBit());
			} else if (!flags[kReadTrophy]) {
				vm.say(19, 1);
				vm.walkInView(vm._state.position, 4);
				vm.say(19, 2);
				flags[kReadTrophy] = 1;
			} else {
				vm.say(19, 3 + vm._random.getRandomBit());
			}
		} else if (look) {
			vm.say(19, 0);
			flags[kNoticedPendant] = 1;
		} else if (!flags[kNoticedPendant]) {
			vm.say(20, 0);
			vm.walkTo(1017, 338, 0);
			vm.say(20, 1);
			flags[kNoticedPendant] = 1;
		} else {
			vm.walkTo(1017, 338, 0);
			vm.playPlayerFrames(94, 96);
			flags[kTakenPendant] = 1;
			vm.take(kPendant, vm.lineId(20, 2));
			vm.playPlayerFrames(96, 94);
		}
		break;
	case 8: // Inspect or take the photo.
		if (!look && flags[kTriedBedroomPhoto] == 2 && vm._random.getRandomNumber(4) < 2)
			vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		else
			vm.repeatLine(look ? kSeenBedroomPhoto : kTriedBedroomPhoto, look ? 23 : 24, look ? 3 : 2);
		break;
	case 9: // Inspect or steal from the little box.
		if (look) {
			vm.repeatLine(kSeenSmallBox, 25, 2);
		} else if (!flags[kTriedSmallBox]) {
			vm.say(26, 0);
			vm.say(26, 1);
			flags[kTriedSmallBox] = 1;
		} else if (flags[kTriedSmallBox] == 1) {
			vm.say(41, 2);
			flags[kTriedSmallBox] = 2;
		} else {
			const uint roll = vm._random.getRandomNumber(9);
			if (roll < 3)
				vm.say(26, 2);
			else if (roll < 6)
				vm.speak(15000 + vm._random.getRandomBit() * 10);
			else
				vm.say(26, 0);
		}
		break;
	case 10: // Inspect, make or get into the bed.
		if (look) {
			const bool repeat = flags[kSeenCabinBed];
			vm.say(28, repeat ? 1 : 0);
			if (repeat)
				vm.say(28, 2);
			flags[kSeenCabinBed] = 1;
		} else {
			if (flags[kCabinBedAction])
				vm.say(29, 1);
			else
				vm.say(29, flags[kTriedMakingBed] == 2 && vm._random.getRandomNumber(9) >= 6 ? 2 : 0);
			vm.advanceCabinCommand(kTriedMakingBed, kCabinBedAction, 2);
		}
		break;
	case 11: // Look through, open or close the window.
		if (look && !flags[kCabinWindowAction]) {
			vm.say(34, 0);
			if (!flags[kSeenCabinWindow] || vm._random.getRandomBit())
				vm.say(34, 1);
			if (!flags[kSeenCabinWindow]) {
				flags[kSeenCabinWindow] = 1;
				vm._commandTime = vm._time;
			}
		} else if (look) {
			vm.say(34, 2 + vm._random.getRandomBit());
		} else if (flags[kTriedWindowItem] && !flags[kTriedCabinWindow]) {
			vm.say(35, 0);
			flags[kTriedCabinWindow] = 1;
		} else {
			vm.tryCabinWindow();
		}
		break;
	case 12: // Search the closet for clothes or sheets.
		if (look) {
			vm.repeatLine(kSeenCabinWardrobe, 37, 3);
		} else {
			byte &attempt = flags[kTriedCabinWardrobe];
			if (flags[kCabinWardrobeAction])
				vm.say(38, 2);
			else
				vm.say(38, attempt < 2 ? attempt : vm._random.getRandomNumber(9) >= 6);
			if (attempt < 3) {
				++attempt;
				flags[kCabinWardrobeAction] = attempt == 2;
			}
		}
		break;
	case 13: // Search the dresser drawers.
		if (!flags[kSeenDresser]) {
			vm.say(41, 0);
			vm.say(41, 1);
			flags[kSeenDresser] = 1;
			vm._commandTime = vm._time;
			if (!look)
				vm.say(42, 0);
		} else if (look) {
			vm.say(41, flags[kSeenDresser] == 1 ? 2 : 1 + vm._random.getRandomBit());
			flags[kSeenDresser] = 2;
		} else {
			vm.say(42, flags[kDresserAction] + 1);
			vm.advanceCabinCommand(kTriedDresser, kDresserAction, 5);
		}
		break;
	case 14: // Inspect or search the boxes.
		if (look) {
			vm.say(44, vm._random.getRandomNumber(2));
		} else {
			if (!flags[kBoxesAction] && flags[kTriedBoxes] == 2 && vm._random.getRandomNumber(9) >= 6)
				vm.speak(15000 + vm._random.getRandomBit() * 10);
			else
				vm.say(45, flags[kBoxesAction]);
			vm.advanceCabinCommand(kTriedBoxes, kBoxesAction, 2);
		}
		break;
	case 15: // Inspect or take the football.
		vm.repeatLine(look ? kSeenFootball : kTriedBall, look ? 48 : 49, look ? 3 : 2);
		break;
	case 16: // Inspect or take the router.
		vm.say(look ? 63 : 64, look ? vm._random.getRandomBit() : 0);
		break;
	}
}

Verb Scene3020::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && spot == 5)
		return kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

bool Scene3020::takeCursor(const RunawayEngine &vm, byte spot) const {
	return spot == 7 && !vm._state.flags[kTakenPendant];
}

void Scene3020::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (flags[kTriedMakingBed] == 2)
		flags[kCabinBedAction] ^= 1;
	if (flags[kSeenCabinWindow])
		flags[kCabinWindowAction] ^= 1;
	if (flags[kTriedCabinWardrobe] == 3)
		flags[kCabinWardrobeAction] ^= 1;
	if (flags[kTriedDresser] == 5)
		flags[kDresserAction] = (flags[kDresserAction] + 1) % 5;
	if (flags[kTriedBoxes] == 2)
		flags[kBoxesAction] ^= 1;
}

ActionCaption Scene3020::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if ((spot == 2 || spot == 3) && verb == kGo)
		return ActionCaption(20, verb);
	if (spot == 11 && verb == kLook)
		return ActionCaption(26 + flags[kCabinWindowAction], verb);
	if (verb == kUse) {
		switch (spot) {
		case 6: // Connect the transformer.
		case 16: // Connect the router.
			return ActionCaption(21, verb);
		case 7: // Take the trophy or the locket hanging from it.
			return ActionCaption(flags[kNoticedPendant] && !flags[kTakenPendant] ? 23 : 22, verb);
		case 10: // Get into bed or make it.
			return ActionCaption(24 + flags[kCabinBedAction], verb);
		case 12: // Take clothes or sheets from the closet.
			return ActionCaption(28 + flags[kCabinWardrobeAction], verb);
		case 13: // Take something from a dresser drawer.
			return ActionCaption(32 + (flags[kSeenDresser] != 0) + flags[kDresserAction], verb);
		case 14: // Take or close the boxes.
			return ActionCaption(30 + flags[kBoxesAction], verb);
		}
	}
	return ActionCaption(spot, verb);
}

ItemCaption Scene3020::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kCabinBedroom);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty()) {
		if (spot == 15 && item == kBoot)
			custom.replace('#', '@');
		return custom;
	}
	uint command = 0;
	command = bedroomItemCommand(spot, item);
	if (!command)
		return Common::U32String();
	if (command == 25 && item == kPaddle && spot != 11)
		return vm._strings.caption(3, room, command, item);
	custom = vm._strings.caption(3, room, command, command == 30 && item == kBoxingGloves ? item : 25);
	// In these one-argument templates # names the object in the room.
	if (command == 27 || (command == 30 && item == kBoxingGloves) || (command >= 32 && command <= 34))
		custom.replace('#', '@');
	return custom;
}

void Scene3020::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{7, 6, 0}, {7, 12, 0}, {7, 18, 0}, {7, 24, 0},
		{7, 30, 0}, {7, 36, 0}, {7, 42, 0}, {7, 48, 0},
		{7, 54, 0}, {7, 60, 0},
		{8, 16, 0}, {8, 20, 0}, {8, 25, 0}, {8, 30, 0},
		{8, 35, 0}, {8, 43, 0}, {8, 50, 0}, {8, 56, 0},
		{8, 61, 0}, {8, 67, 0}, {8, 72, 0}, {8, 78, 0},
		{10, 16, 75}, {10, 32, 76}, {10, 44, 77}, {10, 96, 78},
		{10, 106, 79}, {10, 127, 72}, {10, 134, 74}, {10, 155, 0},
		{10, 156, 73}, {10, 164, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

bool Scene3020::placeCabinLaptop(RunawayEngine &vm) {
	// The desk mask restores pixels from the background while Gina sits
	// down or picks up the phone. Include the open laptop in those pixels.
	RoomGraphic laptop;
	if (!laptop.load(vm._archive, 15, RoomGraphic::kWideAnimation))
		return false;
	laptop.draw(vm._background, Common::Point());
	return true;
}

void Scene3020::useCabinLaptop(RunawayEngine &vm, bool connect) {
	byte *flags = vm._state.flags;
	vm.walkTo(537, 565, 5);
	if (connect) {
		vm.animate(10, 0, 24, 14);
		if (!placeCabinLaptop(vm)) {
			vm.fail("Cannot draw the Runaway 3 laptop");
			return;
		}
		flags[kLaptopConnected] = 1;
		vm.removeItem(kLaptop);
		vm.say(17, 0);
		vm.playMovieRange("DATAVC06.000", 1, 1267);
	} else {
		vm.animate(10, 26, 55);
	}

	// Each column of guesses advances independently. Reading the gloves
	// replaces the third column with the actual password.
	static const byte guesses[] = {0, 4, 6, 8, 10, 12, 14, 16, 18, 20};
	static const byte lengths[] = {7, 14, 9, 10, 6, 9, 9, 15, 6, 15};
	static const byte replies[] = {0, 4, 6, 8, 10, 6, 14, 16, 18, 20};
	static const byte errors[] = {1, 1, 7, 9, 11, 7, 1, 1, 19, 9};
	static const Flag counters[] = {kTriedLaptopName, kTriedLaptopFamily, kTriedLaptopDate};
	const bool known = flags[kReadGloves];
	if (known)
		flags[kTriedLaptopDate] = 3;
	if (flags[kTriedLaptopName] == 3 && flags[kTriedLaptopFamily] == 3 && flags[kTriedLaptopDate] == 3) {
		vm.say(8, 0);
		flags[kTriedLaptopName] = flags[kTriedLaptopFamily] = 0;
		if (!known)
			flags[kTriedLaptopDate] = 0;
	}

	vm.playMovieRange("DATAVC06.000", 1267, 1267);
	vm._closeup.copyFrom(vm._screen);
	if (!flags[kReadPasswordPrompt]) {
		vm.say(17, 52);
		vm.say(17, 53);
		flags[kReadPasswordPrompt] = 1;
	}
	bool unlocked = false;
	while (vm.running()) {
		Common::Array<Choice> options;
		byte entries[3];
		for (uint column = 0; column < 3; ++column) {
			const byte attempts = flags[counters[column]];
			if (attempts == 3 && !(known && column == 2))
				continue;
			const byte entry = column == 2 ? (known ? 6 : 7 + attempts) : 3 * column + attempts;
			entries[options.size()] = entry;
			options.push_back(Choice(83, guesses[entry]));
		}
		if (options.empty()) {
			vm.say(84, 30 + vm._random.getRandomBit());
			break;
		}
		options.push_back(Choice(83, 22));
		const int selected = vm.choose(options, false, false);
		if (selected < 0 || (uint)selected == options.size() - 1)
			break;
		const byte entry = entries[selected];
		vm.say(82, replies[entry]);
		vm.playMovieRange("DATAVC06.000", 1268, 1267 + lengths[entry]);
		if (entry == 6) {
			unlocked = true;
			break;
		}
		++flags[counters[entry < 6 ? entry / 3 : 2]];
		vm.playEffect(80);
		vm.waitMovie(300);
		vm.playEffect(85);
		vm.playMovieRange("DATAVC06.000", 1292, 1321);
		vm.playMovie("DATAVC06.000", 1322, vm.lineId(82, errors[entry]), 66, 67);
	}
	vm._closeup.free();
	if (unlocked) {
		vm.playMovie("DATAVC07.000");
		vm.finishChapter3();
	} else {
		vm.animate(10, 92, 119);
	}
}

// These commands are shared by several targets. The item overrides the
// target's usual verb, except for combinations with a dedicated action.
uint Scene3020::bedroomItemCommand(byte spot, byte item) {
	if (spot == 1) // Throw an item downstairs.
		return 20;
	if (spot == 2 || spot == 3) // Throw an item into the corridor.
		return 21;
	if (spot == 11) // Throw an item through the window.
		return 25;
	if (spot == 13) // Put an item in the dresser.
		return 23;
	switch (item) {
	case kPaddle: // Swat a fly with the spatula.
		if (spot != 10 && spot != 15)
			return 25;
		break;
	case kBoxingGloves: // Punch the target with the boxing gloves.
		if (spot != 10)
			return 30;
		break;
	case kEnvelope: // Put the target in the envelope.
		if (spot == 6 || spot == 8 || spot == 9 || spot == 16)
			return 30;
		break;
	case kBoot: // Kick the target with the boot.
		if (spot != 15)
			return 31;
		break;
	case kWireCutters: // Cut the target with the wire cutters.
		if (spot == 5 || spot == 6 || spot == 14 || spot == 15 || spot == 16)
			return 32;
		break;
	case kGlowStick: // Illuminate the target with the light stick.
		return 33;
	case kRope: // Tie up the target with the rope.
		if (spot != 10 && spot != 12)
			return 34;
		break;
	case kArrow: // Stick the arrow into the target.
	case kHook: // Stick the fish hook into the target.
		if (spot != 6 && spot != 7 && spot != 16)
			return 35;
		break;
	case kDivingMask: // Examine the target with the diving goggles.
		return 36;
	case kCabinKeys: // Lock the closet or boxes.
		if (spot == 12 || spot == 14)
			return 27;
		break;
	case kLaptop: // Connect the laptop to the router.
	case kMobile: // Connect the cell phone to the router.
		if (spot == 16)
			return 29;
		break;
	default:
		break;
	}
	switch (spot) {
	case 7: // Hang an item on the trophy.
		return 22;
	case 9: // Put an item in the little box.
		return 23;
	case 10: // Leave an item on the bed.
		return 24;
	case 12: // Store an item in the closet.
		return 26;
	case 14: // Pack an item in the boxes.
		return 28;
	default: return 0;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
