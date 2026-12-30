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

#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

enum { kPhonographChunk = 7, kCrankChunk, kArmchairChunk = 10 };
enum {
	kBeverleysSpot = 1, kDoorSpot, kPhonographSpot, kWindowSpot, kLastWindowSpot, kSculptureSpot, kPaintingSpot, kArmchairSpot,
	kSecondSculptureSpot = 11, kThirdSculptureSpot
};
enum { kPhonograph };

class Scene107 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.resumeOfficeRecord(); }
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override { vm.keepOfficeRecord(elapsed); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void leaveWindow(NextBigThingEngine &vm);
	static void phonographAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void turnWall(NextBigThingEngine &vm);
	static void paintingAction(NextBigThingEngine &vm, Verb verb);
	static void sitInOffice(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 541, 707, 4, 0, 722, 882, 3}};

static const Exit kExits[] = {{kBeverleysSpot, kBeverleysOffice, 2}};

static const Scene107 kOfficeScene;

const Room kScene107 = {
	kOffice, 3, {541, 0, 2134, 0}, {4, 5, 9}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kOfficeScene
};

void Scene107::adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const {
	room.background = vm._state.flags[kChangedRecord] ? 6 : 0;
}

void Scene107::init(NextBigThingEngine &vm) const {
	vm._map.change(RoomMap::kZone, 7, 0);
	vm._map.change(RoomMap::kZone, 8, 0);
	vm._room.hotspots[kSecondSculptureSpot].name = vm._room.hotspots[kThirdSculptureSpot].name = kSculptureSpot;
	updateRoom(vm);
}

void Scene107::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const byte sculptures[] = {kSculptureSpot, kSecondSculptureSpot, kThirdSculptureSpot};
	vm._actors[kPhonograph].setFrame(flags[kPlayedMusic] ? 19 : 0);
	if (flags[kPlayedMusic])
		vm._room.hotspots[kPhonographSpot].approaches[kUse] = RoomInfo::kWalk;
	if (flags[kTriedOfficeArmchair])
		vm._room.hotspots[kArmchairSpot].approaches[kUse] = RoomInfo::kWalk;
	// Sooner or later the player has had enough of them.
	for (byte sculpture : sculptures) {
		if (flags[kSeenSculpture] == 4)
			vm._map.change(RoomMap::kHotspot, sculpture, 0);
	}
}

void Scene107::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (vm._state.flags[kVisitedOffice]) {
		vm.comeIn(way, atOnce);
		return;
	}
	// Big Albert goes away through the window, with a note.
	vm._state.flags[kVisitedOffice] = 1;
	vm._quiet = true;
	vm.playMovie("VA11");
	vm.showGoal(1, TextStore::textId(vm._room.id, 0, 20));
	vm.showGoal(5, TextStore::textId(vm._room.id, 0, 22));
	vm._quiet = false;
	vm.playMusic(kOldRecord, 20, kMusicVolume);
	leaveWindow(vm);
}

void Scene107::leaveWindow(NextBigThingEngine &vm) {
	vm.placePlayer(vm._room.hotspots[kWindowSpot].walkPoint, 1, 3);
	vm.walkTo(702, 964, 1);
}

void Scene107::draw(NextBigThingEngine &vm) const {
	// The crank moves together with the player, and stays where it is when the player leaves it for a moment.
	if (vm._companion == kPhonographChunk)
		vm._actors[kPhonograph].setFrame(vm._frame);
	else
		vm.drawAnimation(kPhonographChunk, vm._actors[kPhonograph].frame());
	vm.drawActor(false);
}

bool Scene107::isCovered(byte cover, Common::Point position, byte) const {
	switch (cover) {
	case 5: return position.y < 860;
	case 9: return position.y < 648;
	default: return true;
	}
}

void Scene107::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kDoorSpot:
		// The original looks for these two lines in the wrong room, and says nothing.
		if (item)
			vm.inventoryLine(item == kPressPass ? 52 : 53, 0);
		else if (verb == kLook)
			vm.say(2, vm.nextLine(kSeenOfficeDoor, 2));
		else
			vm.say(3, vm.nextLine(kTriedOfficeDoor, 2));
		break;
	case kPhonographSpot:
		phonographAction(vm, verb, item);
		break;
	case kWindowSpot:
		if (verb == kLook) {
			vm.setNoise(kNightNoise, 0, kNoiseVolume, 0.5f);
			vm.playMovie("VA12");
			vm.updateSounds();
			leaveWindow(vm);
			vm.say(14, vm.nextLine(kSeenOfficeWindow, 3));
		} else {
			vm.say(15, 0);
			if (!flags[kTriedOfficeWindow] || vm._random.getRandomNumber(99) < 25) {
				flags[kTriedOfficeWindow] = 1;
				vm.wait(160);
				vm.say(15, 1);
			}
		}
		break;
	case kLastWindowSpot:
		if (item)
			vm.say(item == kCrank ? 19 : 20, 0);
		else if (verb == kLook)
			vm.say(17, vm.nextLine(kSeenLastWindow, 2));
		else
			vm.say(18, vm.nextLine(kTriedLastWindow, 2));
		break;
	case kSculptureSpot:
	case kSecondSculptureSpot:
	case kThirdSculptureSpot:
		if (item) {
			vm.say(item == kJacket ? 23 : item == kHipFlask ? 24 : 25, 0);
		} else if (verb == kUse) {
			vm.say(22, vm.nextLine(kTriedSculpture, 3));
		} else if (flags[kSeenSculpture] < 4) {
			vm.say(21, flags[kSeenSculpture]++);
		} else {
			vm.say(21, 5);
			vm.say(21, 6);
			updateRoom(vm);
		}
		break;
	case kPaintingSpot:
		paintingAction(vm, verb);
		break;
	case kArmchairSpot:
		if (verb == kUse) {
			sitInOffice(vm);
		} else {
			vm.say(28, !flags[kTriedOfficeArmchair] ? 0 : !flags[kSeenOfficeArmchair] ? 1 : vm._random.getRandomBit());
			flags[kSeenOfficeArmchair] = flags[kTriedOfficeArmchair];
		}
		break;
	default:
		break;
	}
}

void Scene107::phonographAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenPhonograph];
	switch (item) {
	case kNoItem:
		if (verb == kLook && !flags[kPlayedMusic]) {
			vm.say(9, 0);
			if (!seen) {
				seen = 1;
				vm.wait(160);
				vm.say(9, 1);
			}
		} else if (verb == kLook) {
			seen = MAX<byte>(seen, 1);
			vm.say(9, seen < 3 ? ++seen : 2 + vm._random.getRandomBit());
		} else if (!flags[kPlayedMusic]) {
			vm.say(10, vm.nextLine(kTriedPhonograph, 2));
		} else {
			vm.animate(kCrankChunk, 20, 20);
			vm.animate(kCrankChunk, 21, 24, kPhonographChunk);
			vm.animate(kCrankChunk, 12, 12);
			vm.playEffect(92, 0.73f);
			vm.animate(kCrankChunk, 26, 26);
			vm.animate(kCrankChunk, 27, 32, kPhonographChunk);
			vm.playEffect(93, 0.2f, 0.1f);
			vm.animate(kCrankChunk, 13, 13);
			vm.animate(kCrankChunk, 14, 18, kPhonographChunk);
			turnWall(vm);
		}
		break;
	case kCrank:
		vm.animate(kCrankChunk, 1, 12, kPhonographChunk);
		vm.playEffect(92, 0.73f);
		vm.animate(kCrankChunk, 26, 32, kPhonographChunk);
		vm.playEffect(93, 0.2f, 0.1f);
		vm.animate(kCrankChunk, 13, 18, kPhonographChunk);
		vm.removeItem(kCrank);
		flags[kPlayedMusic] = 1;
		turnWall(vm);
		vm.say(11, 0);
		break;
	case kTapeRecorder:
		vm.say(12, 0);
		break;
	default:
		if (flags[kPlayedMusic])
			vm.refuse();
		else
			vm.say(13, 0);
		break;
	}
}

void Scene107::turnWall(NextBigThingEngine &vm) {
	// The wall turns with what is in front of it, on both sides, and another record starts.
	byte &changed = vm._state.flags[kChangedRecord];
	vm._musics[changed ? kNewRecord : kOldRecord].fadeOut(kMusicFade);
	changed = !changed;
	vm.changeBackground(changed ? 6 : 0);
	updateRoom(vm);
	vm.playEffect(93, 0.1f);
	vm.playMusic(changed ? kNewRecord : kOldRecord, changed ? 21 : 20, 0.7f, 0.5f, kMusicFade, kAnywhere);
	vm.wait(2500);
}

void Scene107::paintingAction(NextBigThingEngine &vm, Verb verb) {
	byte &seen = vm._state.flags[kSeenPainting];
	const uint roll = vm._random.getRandomNumber(99);
	if (verb == kUse) {
		// The original looks for the last two lines in the wrong room, and says nothing.
		if (roll < 50)
			vm.say(27, 0);
		else
			vm.inventoryLine(54, roll < 75 ? 0 : 2);
	} else if (!seen) {
		seen = 1;
		vm.say(26, 0);
		vm.wait(160);
		vm.say(26, 1);
	} else {
		vm.say(26, seen == 1 ? 2 : 1 + vm._random.getRandomBit());
		seen = 2;
	}
}

void Scene107::sitInOffice(NextBigThingEngine &vm) {
	const RoomInfo::Hotspot &armchair = vm._room.hotspots[kArmchairSpot];
	const bool first = !vm._state.flags[kTriedOfficeArmchair];
	if (first) {
		vm._state.flags[kTriedOfficeArmchair] = 1;
		updateRoom(vm);
		vm.say(29, 0);
		vm.walkInView(armchair.walkPoint, armchair.facing);
	}
	vm.animate(kArmchairChunk, 1, 9);
	vm.playEffect(90, 0.52f, 0.4f);
	vm.animate(kArmchairChunk, 10, 20);
	vm.hold(kArmchairChunk, 20, -1, true);
	vm.say(29, first ? 1 : 1 + vm._random.getRandomNumber(2));
	vm.animate(kArmchairChunk, 40, 41);
	vm.playEffect(91, 0.52f, 0.1f);
	vm.playStep(0.52f);
	vm.animate(kArmchairChunk, 42, 44);
	vm.playStep(0.52f);
	vm.animate(kArmchairChunk, 45, 49);
	vm.playStep(0.52f);
	vm.animate(kArmchairChunk, 50, 50);
	vm.placePlayer(armchair.walkPoint, 3);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
