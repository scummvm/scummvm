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

enum { kNoCaviarChunk = 12, kMugChunk, kTorchChunk, kTakePencilChunk, kTakeCaviarChunk };
enum { kHallwaySpot = 1, kOfficeSpot, kMugSpot, kBookshelvesSpot, kBedSpot, kArmorSpot, kRadioSpot };

class Scene108 final : public NextBigThingScene {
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
	static void armorAction(NextBigThingEngine &vm, Verb verb, byte item);
};

static const Entrance kEntrances[] = {
	{1, 488, 1063, 0, 3, 488, 1001, 0}, {2, 154, 930, 3, 3, 237, 936, 3}
};

static const Exit kExits[] = {{kHallwaySpot, kHallway, 2}, {kOfficeSpot, kOffice, 1}};

static const Scene108 kBeverleysOfficeScene;

const Room kScene108 = {
	kBeverleysOffice, 2, {237, 0, 1335, 0}, {10, 11, 4}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kBeverleysOfficeScene
};

void Scene108::adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const {
	// The wall between the two offices turns, and there is another room behind it.
	if (!vm._state.flags[kChangedRecord])
		return;
	room.background = 5;
	room.maps = 6;
	room.routes = 8;
	room.sprites = 1;
	room.floor.right = 1293;
	room.covers.back() = 9;
}

void Scene108::init(NextBigThingEngine &vm) const {
	vm._map.change(RoomMap::kZone, 5, 0);
	vm._map.change(RoomMap::kZone, 6, 0);
	updateRoom(vm);
}

void Scene108::updateRoom(NextBigThingEngine &vm) {
	if (vm._state.flags[kTakenPencil] && !vm._state.flags[kChangedRecord])
		vm._room.hotspots[kMugSpot].approaches[kUse] = RoomInfo::kTurn;
}

void Scene108::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte &visited = vm._state.flags[kVisitedBeverleysOffice];
	if (way == 2)
		visited = MAX<byte>(visited, 1);
	if (way != 2 || visited == 2 || !vm._state.flags[kChangedRecord]) {
		vm.comeIn(way, atOnce);
		return;
	}
	// The player finds out what the phonograph does.
	vm.comeIn(way, atOnce);
	vm.leanPlayer(true);
	vm.say(0, 0);
	vm.leanPlayer(false);
	vm.say(0, 1);
	vm.leanPlayer(true);
	vm.say(0, 2);
	vm.restPlayer();
	vm.say(0, 3);
	visited = 2;
}

void Scene108::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	if (flags[kChangedRecord] && flags[kTakenCaviar])
		vm.drawAnimation(kNoCaviarChunk, 0);
	vm.drawAnimation(kTorchChunk, vm._time / NextBigThingEngine::kFrameTime % 37);
	vm.drawActor(false);
	if (!flags[kChangedRecord])
		vm.drawAnimation(kMugChunk, flags[kTakenPencil] ? 1 : 0);
}

bool Scene108::isCovered(byte cover, Common::Point, byte zone) const {
	switch (cover) {
	case 4: return zone == 2 || zone == 3;
	case 9: return zone == 1 || zone == 2;
	case 11: return zone != 5;
	default: return true;
	}
}

void Scene108::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kMugSpot:
		if (item) {
			vm.say(3, 1);
		} else if (verb == kLook) {
			vm.say(3, vm.nextLine(kSeenMug, 2));
		} else if (!flags[kTakenPencil]) {
			vm.animate(kTakePencilChunk, 1, 6);
			vm.take(kPencil, 4, 0);
			flags[kTakenPencil] = 1;
			updateRoom(vm);
		} else {
			vm.say(4, flags[kTakenPencil] < 3 ? flags[kTakenPencil]++ : 1 + vm._random.getRandomBit());
		}
		break;
	case kBookshelvesSpot:
		if (item == kCaviar) {
			vm.speak(TextStore::textId(0, 3, 0));
		} else if (item) {
			vm.say(10, 0);
		} else if (verb == kLook) {
			vm.say(7, vm.nextLine(kSeenBeverleysShelves, 2));
		} else if (!flags[kTakenCaviar]) {
			vm.animate(kTakeCaviarChunk, 1, 6);
			vm.take(kCaviar, 8, 0);
			flags[kTakenCaviar] = 1;
		} else {
			vm.say(8, 1);
		}
		break;
	case kBedSpot:
		if (item)
			vm.say(13, 0);
		else if (verb == kLook)
			vm.say(12, vm.nextLine(kSeenBed, 4));
		else
			vm.say(6, vm.nextLine(kTriedBed, 2));
		break;
	case kArmorSpot:
		armorAction(vm, verb, item);
		break;
	case kRadioSpot:
		if (item)
			vm.say(item == kTapeRecorder ? 23 : 24, 0);
		else if (verb == kLook)
			vm.say(21, vm.nextLine(kSeenRadio, 2));
		else
			vm.say(22, vm.nextLine(kTriedRadio, 2));
		break;
	default:
		break;
	}
}

void Scene108::armorAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kUse) {
			vm.say(15, vm.nextLine(kTriedArmor, 3));
		} else if (!flags[kChangedRecord]) {
			vm.say(14, vm.nextLine(kSeenArmor, 2));
		} else if (!flags[kSeenArmorAndBed] || vm._random.getRandomBit()) {
			flags[kSeenArmorAndBed] = 1;
			vm.say(14, 2);
		} else {
			vm.say(14, vm._random.getRandomBit());
		}
		break;
	case kTapeRecorder:
		vm.inventoryLine(50, vm._random.getRandomBit());
		break;
	case kJacket:
		vm.say(17, 0);
		break;
	case kCan:
		vm.say(19, 0);
		break;
	case kCrank:
		vm.say(20, 0);
		break;
	default:
		vm.say(18, 0);
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
