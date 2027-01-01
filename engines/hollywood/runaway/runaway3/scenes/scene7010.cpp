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

class Scene7010 final : public RunawayScene {
public:
	uint maskHeight(uint) const override { return RunawayEngine::kHeight; }
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 14 && frame == 93; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return (spot >= 3 && spot <= 9) || spot == 12 || spot == 13; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	int musicTrack(RunawayEngine &) const override { return 5; }
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void returnToIroningRoom(RunawayEngine &vm);
	static void useCommunicator(RunawayEngine &vm);
	static void lookOutside(RunawayEngine &vm);
	static void tryWindow(RunawayEngine &vm, byte item);
	static void takeFromShelf(RunawayEngine &vm, byte item, uint32 speech, Flag taken = kFlagCount);
	static void tryEmptyShelf(RunawayEngine &vm, byte action);
	static void openLaundryChute(RunawayEngine &vm);
	static void finishChapter5(RunawayEngine &vm);
};

static const Scene7010 kIroningRoomScene;

const Room kScene7010 = {kIroningRoom, 1280, 1440, 36, "RESOURCE.E01", 0, 1, 3, kIroningRoomScene};

void Scene7010::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == 7013) {
		returnToIroningRoom(vm);
		return;
	}
	vm.enter(kIroningRoom, Common::Point(356, 428), 3);
	vm._state.items.push_back(kCuffs);
	vm._state.items.push_back(kTiePin);
	vm.playMovie("DATAVD30.000");
	vm.animate(10, 14, 11);
	vm.animate(10, 1, 9);
	vm.animate(10, 1, 9);
	vm.playMovie("DATAVD17.000");
	vm.animate(10, 17, 41);
	vm.say(0, 0);
	vm.playMovie("DATAVE00.000", 1231, vm.lineId(0, 1));
	vm.playMovie("DATAVE00.000", 1329, vm.lineId(0, 2));
	vm.say(0, 3);
	vm.say(0, 4);
	vm.say(0, 5);
}

void Scene7010::draw(RunawayEngine &vm) const {
	if (vm._animation == 29) {
		const uint frame = vm._frame + (vm._speaking && !vm._npc ? vm.mouthFrame() : 0);
		vm.drawAnimation(30, frame);
		vm.drawAnimation(29, frame);
		return;
	}
	// The lower half is the view from the window and has no walk mask.
	if (vm._camera.y) {
		vm.drawAnimation(26, 0);
		vm.drawAnimation(vm._state.flags[kChapter6Phase] ? 34 : 28, 0);
		vm.drawAnimation(27, vm._animation == 27 ? vm._frame : 8 + (vm._speaking ? vm.mouthFrame() : 0));
		return;
	}
	// The shelf is painted into the background. These patches erase objects.
	if (vm.hasItem(kIron) || vm._state.flags[kMarkedScarf])
		vm.drawAnimation(5, 0);
	if (vm.hasItem(kBucket) || vm._state.flags[kBucketOnWindow])
		vm.drawAnimation(6, 0);
	const bool secondVisit = vm._state.flags[kChapter6Phase] != 0;
	// Gina puts the empty cans back on the shelf as she finishes pouring the juice.
	const bool emptyShelf = vm._state.flags[kTakenCans] || (vm._animation == 12 && vm._frame < 28);
	vm.drawAnimation(7, emptyShelf ? 3 : vm._state.flags[kFullBucket] ? 2 : vm.hasItem(kJuice) ? 1 : 0);
	if (secondVisit) {
		if (!vm._state.flags[kTakenCord])
			vm.drawAnimation(8, 1);
		if (!vm._state.flags[kTakenFunnel])
			vm.drawAnimation(9, 1);
	}
	vm.drawAnimation(18, vm._animation == 17 && vm._frame <= 21 ? vm._frame : vm._state.flags[kWindowOpen] ? 21 : 0);
	if (vm._state.flags[kBucketOnWindow] && !secondVisit)
		vm.drawAnimation(24, 1);
	if (vm._state.flags[kMarkedScarf] && !vm.hasItem(kIron))
		vm.drawAnimation(25, 1);
	if (vm._animation == 32) {
		vm.drawAnimation(10, 11 + MIN<uint>(vm._frame, 3));
		vm.drawAnimation(33, MIN<uint>(vm._frame, 13));
		vm.drawAnimation(32, vm._frame);
		vm.drawAnimation(31, vm._frame + (vm._npc && vm._speaking && vm._frame == 16 ? vm.mouthFrame() : 0));
	} else {
		if (vm._animation == 14)
			vm.drawAnimation(16, vm._frame > 16 && vm._frame < 62 ? vm._frame - 17 : 0);
		vm.drawActor();
	}
	if (vm._animation == 21)
		vm.drawAnimation(23, 0, true);
	vm.drawAnimation(4, 0, true);
}

float Scene7010::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 0.04901f * pos.x + 2.12633f * pos.y - 384.557f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene7010::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	// The cord and funnel appear on the second visit in chapter 6.
	if (spot == 8 && (!vm._state.flags[kChapter6Phase] || vm._state.flags[kTakenCord]))
		return 0;
	if (spot == 9 && (!vm._state.flags[kChapter6Phase] || vm._state.flags[kTakenFunnel]))
		return 0;
	if (spot == 4 && (!vm._state.flags[kMarkedScarf] || vm.hasItem(kIron)))
		return 0;
	if (spot == 6 && (!vm._state.flags[kBucketOnWindow] || vm._state.flags[kChapter6Phase]))
		return 1;
	return spot;
}

uint Scene7010::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	return spot == 11 ? (vm._state.flags[kSeenChute] ? 21 : 20) : spot;
}

void Scene7010::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	const bool secondVisit = flags[kChapter6Phase] != 0;
	if (item) {
		if (spot == 1) { // Use an item at the window.
			tryWindow(vm, item);
		} else if (spot == 11 && item == kCommunicator) { // Talk to Brian through the chute with the walkie-talkie.
			useCommunicator(vm);
		} else if (spot == 11 && (item == kCord || item == kCans)) { // Toss string or bottles down to Brian.
			vm.say(item == kCord ? 45 : 46, 0);
		} else if (spot == 11 && secondVisit) { // Throw another item down the open chute.
			vm.say(48, 1);
		} else if (spot == 10 && item == kCommunicator) { // Listen at the door with the walkie-talkie.
			vm.say(39, 1);
		} else if (spot == 10 && (item == kCuffs || item == kCord)) { // Block the door with the cuffs or string.
			vm.say(41, 0);
		} else if (spot == 6) { // Put an item in the bucket at the window.
			vm.say(22, 0);
		} else if (spot == 8 && item == kCans) { // Attach the empty bottles to the string.
			vm.say(30, 0);
		} else if (spot == 8 || spot == 9 || spot == 14) { // Use an item on the string, funnel or switches.
			tryEmptyShelf(vm, 2);
		} else if ((spot == 2 || spot == 13) && item == kIron && secondVisit) {
			// Iron a message to Brian onto the laundry.
			vm.say(58, 0);
			if (!flags[kTriedIronMessage] || !vm._random.getRandomNumber(3))
				vm.say(58, vm._restoredContent ? 1 : 0);
			flags[kTriedIronMessage] = 1;
		} else if (spot == 13 && item == kIron) { // Iron the clothes on the shelf.
			vm.say(53, 0);
		} else if (vm._restoredContent && spot == 13 && item == kScarf && flags[kMarkedScarf]) {
			// Use the marked scarf on the clothes.
			// The original checks for the iron here, but marking the scarf removes it.
			vm.say(53, 1);
		} else if (spot == 10 || (spot == 3 && item == kIron) || (spot == 5 && item == kBucket) ||
				(spot == 7 && (item == kJuice || item == kCans))) {
			// Throw an item against the door or return supplies to a shelf.
			tryEmptyShelf(vm, 0);
		} else if (spot == 2 || spot == 3 || spot == 5 || spot == 7 || spot == 11) {
			// Leave an item in the hamper, on the shelves or in the chute.
			const uint roll = vm._random.getRandomNumber(3);
			if (roll < 2)
				vm.say(spot == 2 ? 9 : spot == 11 ? 48 : 13, 0);
			else if (roll == 2)
				vm.speak(17000);
			else
				tryEmptyShelf(vm, 0);
		} else {
			vm.refuse();
		}
		return;
	}

	switch (spot) {
	case 1: // Look through, open or jump out of the window.
		if (verb == kGo) {
			const uint roll = flags[kTriedJump] ? vm._random.getRandomNumber(99) : 0;
			if (roll < 35)
				vm.say(0, 4);
			else
				vm.say(2, roll >= 65);
			flags[kTriedJump] = 1;
		} else {
			lookOutside(vm);
		}
		break;
	case 2: // Search the hamper for the scarf.
		if (!look && !secondVisit && !vm.hasItem(kScarf))
			vm.walkTo(795, 480, 1);
		if (look || !flags[kSeenBasket]) {
			vm.say(7, flags[kSeenBasket] ? vm._random.getRandomBit() : 0);
			flags[kSeenBasket] = 1;
		}
		if (!look) {
			if (secondVisit || vm.hasItem(kScarf)) {
				vm.say(8, 2 + vm._random.getRandomBit());
			} else {
				vm.say(8, 0);
				vm.animate(11);
				vm.take(kScarf, vm.lineId(8, 1));
			}
		}
		break;
	case 3: // Take the iron or inspect the empty shelf.
		if (look) {
			vm.say(10, vm.hasItem(kIron) || flags[kMarkedScarf] ? 1 + vm._random.getRandomBit() : 0);
		} else if (vm.hasItem(kIron) || flags[kMarkedScarf]) {
			tryEmptyShelf(vm, flags[kIronAction]);
		} else {
			vm.walkTo(367, 542, 7);
			takeFromShelf(vm, kIron, vm.lineId(11, 0));
			flags[kIronAction] = vm._random.getRandomNumber(3);
		}
		break;
	case 4: // Inspect or take the hot iron.
		if (look) {
			vm.say(flags[kSeenHotIron] && vm._random.getRandomBit() ? 11 : 14, 0);
			flags[kSeenHotIron] = 1;
		} else if (secondVisit) {
			vm.walkTo(818, 503, 1);
			takeFromShelf(vm, kIron, vm.lineId(15, 1));
		} else {
			vm.say(15, 0);
		}
		break;
	case 5: // Take the bucket or inspect the empty shelf.
		if (look) {
			if (!vm.hasItem(kBucket) && !flags[kBucketOnWindow])
				vm.say(16, 0);
			else if (vm._random.getRandomBit())
				vm.say(16, 1);
			else
				vm.say(10, 2);
		} else if (vm.hasItem(kBucket) || flags[kBucketOnWindow]) {
			tryEmptyShelf(vm, flags[kBucketAction]);
		} else {
			vm.walkTo(367, 542, 7);
			takeFromShelf(vm, kBucket, vm.lineId(17, 0));
			flags[kBucketAction] = vm._random.getRandomNumber(3);
		}
		break;
	case 6: // Inspect or empty the bucket at the window.
		if (look) {
			if (flags[kSeenWindowBucket] && vm._random.getRandomBit())
				vm.inventoryLine(5, 2);
			else
				vm.say(20, 0);
			flags[kSeenWindowBucket] = 1;
		} else if (flags[kMarkedScarf]) {
			vm.say(3, 2);
			tryWindow(vm, kScarf);
		} else {
			vm.say(21, 0);
		}
		break;
	case 7: // Collect juice or empty bottles from the shelves.
		if (look) {
			vm.say(23, flags[kFullBucket] ? 2 : vm.hasItem(kJuice) ? 1 : 0);
		} else if (secondVisit && !flags[kTakenCans]) {
			vm.walkTo(367, 542, 7);
			vm.say(24, 3);
			takeFromShelf(vm, kCans, vm.lineId(24, 4), kTakenCans);
		} else if (flags[kFullBucket]) {
			vm.speak((secondVisit ? 14000 : 19000) + 10 * vm._random.getRandomBit());
		} else if (vm.hasItem(kJuice)) {
			vm.say(24, 2);
		} else {
			vm.walkTo(367, 542, 7);
			vm.say(24, 0);
			takeFromShelf(vm, kJuice, vm.lineId(24, 1));
		}
		break;
	case 8: // Inspect or take the string.
	case 9: // Inspect or take the funnel.
		if (look) {
			vm.say(spot == 8 ? 28 : 32, 0);
		} else if (spot == 8) {
			vm.walkTo(396, 451, 5);
			takeFromShelf(vm, kCord, vm.lineId(29, 0), kTakenCord);
		} else {
			vm.walkTo(655, 360, 1);
			takeFromShelf(vm, kLaundryFunnel, vm.lineId(33, 0), kTakenFunnel);
		}
		break;
	case 10: // Listen at the door or enter the hallway.
		if (look) {
			const byte seen = secondVisit ? 2 : 1;
			vm.say(37, (secondVisit ? 2 : 0) + (flags[kSeenIroningDoor] == seen && vm._random.getRandomBit()));
			flags[kSeenIroningDoor] = seen;
		} else if (secondVisit) {
			vm.say(39, vm._random.getRandomBit());
		} else {
			if (!flags[kListened] || !vm._random.getRandomNumber(3)) {
				vm.walkTo(773, 401, 1);
				vm.animate(14, 0, 8, 15);
				const uint32 start = vm._system->getMillis();
				const uint duration = 800 + vm._random.getRandomNumber(49) * 10;
				vm._animation = 14;
				vm._companion = 15;
				vm._frame = 8;
				while (vm.running() && vm._system->getMillis() - start < duration && !vm.poll(false))
					vm.tick();
				vm.animate(14, 8, 0, 15);
				flags[kListened] = 1;
			}
			vm.say(38, 0);
		}
		break;
	case 11: // Inspect or open the laundry chute.
		if (look) {
			vm.say(43, secondVisit ? 3 + vm._random.getRandomBit() : flags[kSeenChute] ? 1 + vm._random.getRandomBit() : 0);
		} else {
			openLaundryChute(vm);
		}
		break;
	case 12: // Inspect or take cleaning products.
		if (look)
			vm.say(49, secondVisit && vm._random.getRandomBit() ? 2 : vm._random.getRandomBit());
		else if (secondVisit && vm._random.getRandomBit())
			vm.say(50, 1);
		else if (vm._random.getRandomBit())
			vm.say(50, 0);
		else
			vm.speak(16000);
		break;
	case 13: // Inspect or take clothes from the shelves.
		if (look) {
			vm.say(51, vm._random.getRandomBit());
		} else if (!flags[kMarkedScarf]) {
			vm.say(52, flags[kTriedClothes] && vm._random.getRandomBit());
			flags[kTriedClothes] = 1;
		} else {
			const uint roll = flags[kTriedClothes] < 2 ? 0 : vm._random.getRandomNumber(3);
			if (roll == 3)
				tryEmptyShelf(vm, 0);
			else
				vm.say(52, (roll + 2) % 3);
			flags[kTriedClothes] = 2;
		}
		break;
	case 14: // Inspect or flip the light switches.
		if (look) {
			if (flags[kSwitchAction]) {
				vm.say(59, 2);
				flags[kSeenSwitchJoke] = 1;
			} else {
				vm.say(59, 0);
				vm.say(59, 1);
			}
		} else {
			const uint roll = flags[kTriedSwitch] ? vm._random.getRandomNumber(99) : 0;
			if (roll < 75)
				vm.say(60, roll >= 25);
			else
				vm.speak(11000 + 10 * vm._random.getRandomNumber(3));
			flags[kTriedSwitch] = 1;
		}
		break;
	}
}

Verb Scene7010::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && ((spot == 1 && vm._state.flags[kWindowOpen]) || (spot == 10 && vm._state.flags[kChapter6Phase])))
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene7010::exitDirection(const RunawayEngine &, byte, bool, bool &turn) const {
	turn = true;
	return 4;
}

void Scene7010::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (vm.hasItem(kIron) || flags[kMarkedScarf])
		flags[kIronAction] = vm._random.getRandomNumber(3);
	if (vm.hasItem(kBucket) || flags[kBucketOnWindow])
		flags[kBucketAction] = vm._random.getRandomNumber(3);
	if (flags[kTriedScarf] && !flags[kMarkedScarf])
		flags[kScarfAction] = vm._random.getRandomBit();
	flags[kSwitchAction] = flags[kChapter6Phase] && (!flags[kSeenSwitchJoke] || !vm._random.getRandomNumber(9));
}

ActionCaption Scene7010::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kLook && spot == 14)
		id = 27 + flags[kSwitchAction];
	if (verb == kUse) {
		if (spot == 3)
			id = vm.hasItem(kIron) || flags[kMarkedScarf] ? 21 + flags[kIronAction] : 20;
		if (spot == 5)
			id = vm.hasItem(kBucket) || flags[kBucketOnWindow] ? 21 + flags[kBucketAction] : 20;
		if (spot == 7)
			id = vm.hasItem(kJuice) || flags[kTakenCans] ? 26 : 25;
	}
	return ActionCaption(id, verb);
}

ItemCaption Scene7010::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	if (custom.empty()) {
		uint action = 20;
		if (spot == 1 && vm._state.flags[kWindowOpen]) {
			if (item == kBucket && vm._state.flags[kFullBucket])
				action = 21;
			if (item == kScarf)
				action = vm._state.flags[kMarkedScarf] ? 23 : vm._state.flags[kScarfAction] ? 22 : 20;
		} else if ((spot == 2 && vm._state.flags[kChapter6Phase] && item == kIron) || (spot == 13 && item == kIron)) {
			action = 21;
		} else if (spot == 5 || spot == 7) {
			spot = 3;
		}
		custom = vm._strings.caption(3, roomNumber(kIroningRoom), spot, action);
	}
	return custom;
}

void Scene7010::startRoomSound(RunawayEngine &vm) const {
	if (vm._state.flags[kWindowOpen])
		vm._audio.play(vm.soundBank(), 0, Audio::Mixer::kSFXSoundType, vm._ambience[0], 51, true);
}

void Scene7010::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse && chunk == 21 && frame == 17)
		vm.playEffect(11);
	if (reverse && chunk == 32 && frame == 6)
		vm.playEffect(20);
	if (reverse && chunk == 14 && (frame == 62 || frame == 20))
		vm.playEffect(frame == 62 ? 19 : 20);
	if (reverse) {
		if (chunk == 19 && frame == 9)
			vm.playEffect(18);
		return;
	}

	static const AnimationCue cues[] = {
		{10, 19, 0}, {10, 27, 0}, {10, 32, 0},
		{11, 6, 10}, {12, 1, 16}, {12, 29, 17},
		{14, 7, 14}, {14, 18, 19}, {14, 49, 0},
		{14, 55, 0}, {14, 61, 20}, {14, 71, 0},
		{14, 76, 0}, {14, 80, 0}, {21, 8, 11},
		{17, 4, 12}, {19, 13, 0}, {19, 29, 15},
		{27, 32, 13}, {32, 1, 19}, {32, 12, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene7010::returnToIroningRoom(RunawayEngine &vm) {
	// Brian dropped the funnel in the ironing room. His other items stay downstairs.
	vm._state.flags[kSeenStreet] = 0;
	vm._state.flags[kSwitchAction] = 1;
	vm._state.brianItems = Common::move(vm._state.items);
	vm._state.items.clear();
	vm._state.items.push_back(kCuffs);
	vm._state.items.push_back(kTiePin);
	vm._music.stop();
	vm.enter(kIroningRoom, Common::Point(356, 428), 3);
	vm.playMovie("DATAVD08.000");
	vm.animate(32, 0, 16, 31);
	vm._animation = 32;
	vm._companion = 31;
	vm._frame = 16;
	vm.say(0, 10, true);
	vm.animate(32, 35, 42, 31);
	vm.playMovie("DATAVD20.000");
	vm.animate(32, 38, 35, 31);
	vm.animate(32, 16, 0, 31);
	vm.animate(10, 13, 11);
	vm.animate(10, 17, 41);
	vm.say(0, 13);
	vm.walkTo(773, 401, 1);
	vm.animate(14, 10, 67, 15);
	vm.animate(14, 67, 17, 15);
	vm.animate(14, 69, 93, 15);
	vm._animation = 14;
	vm._companion = 15;
	vm._frame = 93;
	vm.say(0, 20);
	vm.say(0, 21);
	vm.playMovie("DATAVD10.000");
	vm.animate(21, 26, 0, 22);
	vm._state.position = Common::Point(890, 574);
	vm._state.facing = 1;
	vm._walk.reset(vm._state.position);
	vm.say(0, 29);
	vm.say(0, 31);
}

void Scene7010::useCommunicator(RunawayEngine &vm) {
	vm.say(47, 0);
	vm.walkTo(890, 574, 1);
	vm.animate(21, 0, 26, 22);
	if (!vm.running())
		return;
	vm._state.items = Common::move(vm._state.brianItems);
	vm._state.brianItems.clear();
	vm.enter(kLaundry, kLaundryIntro);
}

void Scene7010::lookOutside(RunawayEngine &vm) {
	vm.walkTo(537, 366, 0);
	if (!vm._state.flags[kWindowOpen]) {
		vm.animate(17, 0, 21);
		vm._state.flags[kWindowOpen] = 1;
		vm.updateAmbience();
	}
	vm.animate(17, 23, 28);
	vm._camera.y = RunawayEngine::kHeight;
	vm.animate(27, 0, 8);
	if (vm._state.flags[kChapter6Phase]) {
		vm.say(1, vm._state.flags[kSeenStreet] ? 6 + vm._random.getRandomBit() : 5);
		vm._state.flags[kSeenStreet] = 1;
	} else if (!vm._state.flags[kSeenStreet]) {
		vm.say(1, 0);
		vm.say(1, 1);
		vm.say(1, 2);
		vm._state.flags[kSeenStreet] = 1;
	} else if (vm._state.flags[kSeenStreet] == 1 || vm._random.getRandomBit()) {
		vm.say(1, 3);
		vm._state.flags[kSeenStreet] = 2;
	} else {
		vm.say(1, vm._random.getRandomBit() ? 1 : 4);
	}
	vm.animate(27, 8, 0);
	vm._camera.y = 0;
	vm.animate(17, 28, 23);
}

void Scene7010::tryWindow(RunawayEngine &vm, byte item) {
	byte *flags = vm._state.flags;
	const bool heavy = item == kBucket || item == kJuice || item == kIron || item == kCuffs;
	if (!flags[kWindowOpen]) {
		vm.say(heavy ? 3 : 4, 0);
		return;
	}
	if (flags[kChapter6Phase]) {
		tryEmptyShelf(vm, 0);
	} else if (heavy) { // Try throwing a heavy item out of the window.
		if (item != kBucket || !flags[kFullBucket]) {
			vm.say(3, 1);
			return;
		}
		vm.speak(7000); // Place the full bucket at the window.
		vm.say(3, 2);
		vm.removeItem(kBucket);
		vm.walkTo(537, 366, 0);
		vm.animate(17, 31, 41);
		vm._camera.y = RunawayEngine::kHeight;
		vm.animate(27, 30, 46);
		flags[kBucketOnWindow] = 1;
		if (flags[kMarkedScarf]) {
			finishChapter5(vm);
			return;
		}
		vm.say(3, 3);
		vm.animate(27, 8, 0);
		vm._camera.y = 0;
		vm.animate(17, 28, 23);
		vm.walkInView(vm._state.position, 4);
		vm.say(3, 4);
	} else if (item == kScarf) { // Climb out with the scarf or display the message.
		if (!flags[kMarkedScarf] && flags[kScarfAction]) {
			vm.say(4, 3);
		} else if (!flags[kMarkedScarf]) {
			vm.say(4, 1);
			if (!flags[kTriedScarf] || !vm._random.getRandomNumber(3))
				vm.say(4, 2);
			flags[kTriedScarf] = 1;
		} else if (!flags[kBucketOnWindow]) {
			vm.say(4, 4);
		} else {
			vm.speak(7000);
			vm.walkTo(537, 366, 0);
			vm.animate(17, 23, 28);
			vm._camera.y = RunawayEngine::kHeight;
			vm.animate(27, 0, 8);
			finishChapter5(vm);
		}
	} else { // Throw another item out of the window.
		vm.say(6, 0);
	}
}

void Scene7010::takeFromShelf(RunawayEngine &vm, byte item, uint32 speech, Flag taken) {
	// Gina reaches up for the cans and bends down for the lower shelf.
	const bool high = item == kJuice || item == kCans;
	vm.playPlayerFrames(high ? 104 : 84, high ? 107 : 88);
	vm.take(item, speech);
	if (taken != kFlagCount)
		vm._state.flags[taken] = 1;
	vm.playPlayerFrames(high ? 104 : 85, high ? 104 : 84);
}

void Scene7010::tryEmptyShelf(RunawayEngine &vm, byte action) {
	switch (action) {
	case 0: // Rearrange the shelves.
		vm.speak(11000 + 10 * vm._random.getRandomNumber(3));
		break;
	case 1: // Grab at empty air.
		vm.speak(12000 + 10 * vm._random.getRandomNumber(3));
		break;
	case 2: // Move the shelves.
		vm.speak(10000 + 10 * vm._random.getRandomBit());
		break;
	case 3: // Reach for an item that is no longer there.
		vm.speak(16000);
		break;
	}
}

void Scene7010::openLaundryChute(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	vm.walkTo(890, 574, 1);
	vm.animate(21, 0, 26, 22);
	// The view from inside the chute has its own background and two synchronized tracks.
	Common::Array<byte> pixels;
	Graphics::ManagedSurface inside;
	if (!vm._archive.readVariableChunk(35, pixels) || !decodeRunawaySurface(pixels, RunawayEngine::kWidth, RunawayEngine::kHeight, inside)) {
		vm.fail("Cannot load the Runaway 3 laundry chute");
		return;
	}
	Graphics::ManagedSurface room = Common::move(vm._background);
	vm._background = Common::move(inside);
	vm.animate(29, 0, 9);
	vm._animation = 29;
	vm._frame = 9;
	if (!flags[kSeenChute]) {
		vm.say(44, 0);
	} else if (flags[kChapter6Phase]) {
		vm.say(44, 4);
	} else {
		vm.say(44, flags[kCheckedChute] && vm._random.getRandomBit() ? 3 : 2);
		flags[kCheckedChute] = 1;
	}
	vm.animate(29, 9, 0);
	vm._background = Common::move(room);
	vm.animate(21, 26, 0, 22);
	if (!flags[kSeenChute]) {
		vm.say(44, 1);
		flags[kSeenChute] = 1;
	} else if (flags[kChapter6Phase]) {
		vm.say(44, flags[kCheckedChute] == 2 && vm._random.getRandomNumber(3) ? 6 : 5);
		flags[kCheckedChute] = 2;
	}
}

void Scene7010::finishChapter5(RunawayEngine &vm) {
	vm.removeItem(kScarf);
	vm.say(4, 5);
	vm._music.stop();
	vm._ambience[0].stop();
	vm.playMovie("DATAVD05.000");
	if (vm.running())
		vm.startChapter6(6);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
