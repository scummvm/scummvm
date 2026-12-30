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

enum { kTakePigmentChunk = 5, kTakeVestChunk, kTakenThingsChunk };
enum { kVestibuleSpot = 1, kBookshelvesSpot, kVestSpot, kStaircaseSpot, kArmchairSpot, kOtherArmchairSpot };

class Scene110 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void advanceRoomSound(NextBigThingEngine &vm, uint) const override { vm.keepPartyMusic(); }

private:
	static void updateRoom(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 1739, 629, 5, 3, 1500, 802, 5}};

static const Exit kExits[] = {{kVestibuleSpot, kVestibule, 5}};

static const Scene110 kReadingRoomScene;

const Room kScene110 = {
	kReadingRoom, 1, {302, 0, 1536, 0}, {4}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kReadingRoomScene
};

void Scene110::init(NextBigThingEngine &vm) const {
	vm._map.change(RoomMap::kZone, 1, 0);
	updateRoom(vm);
}

void Scene110::updateRoom(NextBigThingEngine &vm) {
	if (vm._state.flags[kTakenPigment])
		vm._room.hotspots[kBookshelvesSpot].approaches[kUse] = RoomInfo::kStay;
	// The vest was on the staircase.
	if (vm._state.flags[kTakenVest])
		vm._map.change(RoomMap::kHotspot, kVestSpot, kStaircaseSpot);
}

void Scene110::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (vm._state.flags[kVisitedReadingRoom]) {
		vm.comeIn(way, atOnce);
		return;
	}
	// The player asks itself something, and answers.
	vm.comeIn(way, atOnce);
	vm.leanPlayer(true);
	vm.say(0, 0);
	vm.leanPlayer(false);
	vm.say(0, 1);
	vm.leanPlayer(true);
	vm.say(0, 2);
	vm.restPlayer();
	vm.say(0, 3);
	vm._state.flags[kVisitedReadingRoom] = 1;
}

void Scene110::draw(NextBigThingEngine &vm) const {
	if (vm._state.flags[kTakenVest])
		vm.drawAnimation(kTakenThingsChunk, 0);
	if (vm._state.flags[kTakenPigment])
		vm.drawAnimation(kTakenThingsChunk, 1);
	vm.drawActor(false);
}

void Scene110::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte) const {
	byte *flags = vm._state.flags;
	const bool first = !flags[spot == kVestSpot ? kSeenVest : kSeenBookshelves];
	const uint half = vm._random.getRandomBit();
	switch (spot) {
	case kBookshelvesSpot:
		if (verb == kUse && flags[kTakenPigment]) {
			vm.say(3, flags[kTakenJacket] ? 1 + half : 1);
			break;
		}
		if (verb == kLook || first)
			vm.say(2, first ? 0 : vm._random.getRandomNumber(2));
		flags[kSeenBookshelves] = 1;
		if (verb == kUse) {
			vm.animate(kTakePigmentChunk, 1, 6);
			flags[kTakenPigment] = 1;
			updateRoom(vm);
			vm.take(kPigment, 3, 0);
		}
		break;
	case kVestSpot:
		if (verb == kLook || first)
			vm.say(6, 0);
		flags[kSeenVest] = 1;
		if (verb == kUse) {
			vm.animate(kTakeVestChunk, 1, 6);
			flags[kTakenVest] = 1;
			updateRoom(vm);
			vm.take(kVest, 4, 0, vm.chapter() * 100);
		}
		break;
	case kStaircaseSpot:
		if (verb == kLook)
			vm.say(8, half);
		else
			vm.say(9, 0);
		break;
	case kArmchairSpot:
		vm.say(verb == kLook ? 10 : 11, half);
		break;
	case kOtherArmchairSpot:
		vm.say(verb == kLook ? 12 : 13, half);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
