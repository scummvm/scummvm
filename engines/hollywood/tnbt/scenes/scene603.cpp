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


#include "hollywood/tnbt/scenes/scene601.h"

namespace Hollywood {
namespace NextBigThing {

enum { kHeadChunk = 7, kTakeHeadChunk, kFillBagChunk, kLizChunk, kZelssiusChunk, kShadeChunk };
enum { kHeadSpot = 2, kBarrelSpot, kBridgeSpot, kExitSpot };
// They have the same numbers as in the laboratory.
enum { kZelssius = 2, kSleepingLiz };

class Scene603 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void init(NextBigThingEngine &vm) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void barrelAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void lookAtBarrel(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 1423, 726, 4, 3, 1565, 922, 5}};

static const Exit kExits[] = {{1, kLaboratory, 3}};

static const Scene603 kCaveBridgeScene;

const Room kScene603 = {
	kCaveBridge, 0, {456, 0, 1665, 0}, {4, 5, 6}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kCaveBridgeScene
};

void Scene603::adjustRoom(const NextBigThingEngine &, RoomInfo &room) const {
	static const RoomInfo::Turn turns[] = {
		{1, 1, 0, 0}, {1, 2, 4, 4}, {2, 1, 0, 0}, {2, 3, 4, 4}, {3, 2, 0, 0}, {3, 4, 4, 4}
	};
	room.turns = Common::Array<RoomInfo::Turn>(turns, ARRAYSIZE(turns));
}

void Scene603::init(NextBigThingEngine &vm) const {
	static const byte closed[] = {1, 2, 3, 4};
	for (byte zone : closed)
		vm._map.change(RoomMap::kZone, zone, 0);
	Scene601::setUpSleepers(vm);
	updateRoom(vm);
	vm._state.flags[kVisitedRoom603] = 1;
}

void Scene603::updateRoom(NextBigThingEngine &vm) {
	if (vm._state.flags[kFilledTeaBag603])
		vm._room.hotspots[kBarrelSpot].itemApproaches[kTeaBag] = RoomInfo::kTurn;
	if (vm._state.flags[kTookRobotHead603])
		vm._map.change(RoomMap::kHotspot, kHeadSpot, 0);
}

void Scene603::draw(NextBigThingEngine &vm) const {
	// In the last part Liz is not on the chair any more.
	if (vm._state.flags[kChapter6Phase600] < 3)
		vm.drawAnimation(kLizChunk, vm._actors[kSleepingLiz].frame());
	vm.drawAnimation(kZelssiusChunk, vm._actors[kZelssius].frame());
	vm.drawAnimation(kShadeChunk, 0);
	if (!vm._state.flags[kTookRobotHead603])
		vm.drawAnimation(kHeadChunk, 0);
	vm.drawActor(false);
}

bool Scene603::isCovered(byte cover, Common::Point, byte zone) const {
	switch (cover) {
	case 5: return zone >= 1 && zone <= 3;
	case 6: return zone == 1;
	default: return true;
	}
}

void Scene603::advance(NextBigThingEngine &vm) const {
	Scene601::advanceSleepingLiz(vm);
	Scene601::advanceZelssius(vm);
}

void Scene603::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kHeadSpot:
		if (verb == kLook) {
			vm.say(2, 0);
		} else {
			vm.animate(kTakeHeadChunk, 1, 5);
			vm.playStep(0.25f);
			vm.animate(kTakeHeadChunk, 6, 13);
			vm._state.flags[kTookRobotHead603] = 1;
			updateRoom(vm);
			vm.take(kRobotHead, 3, 0);
		}
		break;
	case kBarrelSpot:
		barrelAction(vm, verb, item);
		break;
	case kBridgeSpot:
		if (verb == kLook)
			vm.say(9, vm.nextLine(kSeenBridge603, 2));
		else
			vm.say(10, vm.nextLine(kWentToBridge603, 2));
		break;
	case kExitSpot:
		if (verb == kLook)
			vm.say(11, vm.nextLine(kSeenExit603, 2));
		else
			vm.say(12, vm.nextLine(kWentToExit603, 2));
		break;
	default:
		break;
	}
}

void Scene603::barrelAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	if (!flags[kSeenBarrel603] && ((item == kTeaBag && !flags[kFilledTeaBag603]) || item == kPipe))
		lookAtBarrel(vm);
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			lookAtBarrel(vm);
		else
			vm.say(5, flags[kFilledTeaBag603] ? 2 : vm.nextLine(kUsedBarrel603, 2));
		break;
	case kTeaBag:
		if (flags[kFilledTeaBag603]) {
			vm.say(6, 4);
			break;
		}
		vm.say(6, flags[kUsedPipeWithBarrel603] ? 3 : 0);
		vm.wait(160);
		vm.say(6, 1);
		vm.animate(kFillBagChunk, 1, 9);
		vm.playStep(0.5f, 3);
		vm.animate(kFillBagChunk, 10, 13);
		vm.playStep(0.5f, 3, true);
		vm.animate(kFillBagChunk, 14, 34);
		vm.playEffect(48, 0.5f, 0.8f);
		vm.animate(kFillBagChunk, 35, 47);
		vm.playEffect(49, 0.5f, 0.8f);
		vm.animate(kFillBagChunk, 48, 53);
		vm._held = 0;
		flags[kFilledTeaBag603] = 1;
		updateRoom(vm);
		vm.showItem(kTeaBag, 6, 2, 3, -1, vm._room.id);
		break;
	case kPipe:
		vm.say(6, 0);
		vm.wait(160);
		flags[kUsedPipeWithBarrel603] = 1;
		vm.say(7, 0);
		break;
	default:
		vm.say(8, flags[kSeenBarrel603] ? 1 + vm.nextLine(kUsedThingsWithBarrel603, 2) : 0);
		break;
	}
}

void Scene603::lookAtBarrel(NextBigThingEngine &vm) {
	// Dan has to be near to smell what is in it.
	byte &seen = vm._state.flags[kSeenBarrel603];
	if (!seen || vm._random.getRandomBit()) {
		vm.walkToSpot(kBarrelSpot);
		vm.say(4, 0);
		seen = 1;
	} else {
		vm.turnPlayer(vm.facingSpot(kBarrelSpot));
		vm.say(4, 1);
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
