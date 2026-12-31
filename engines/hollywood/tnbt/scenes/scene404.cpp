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

enum { kLizChunk = 4, kDoorChunk, kDoorLightChunk, kRefrigeratorLightsChunk, kIndicatorsChunk };
enum {
	kExitSpot = 1, kSkierSpot, kLobsterSpot, kKingCrabSpot, kCaviarSpot, kBlueBagSpot, kCrabetchupSpot, kSeaWaterSpot,
	kCubanCrabsSpot, kSurimiSpot, kFoodSpot
};
enum { kWantedPose, kPoseTime };
// Liz stays at the door, and only looks.
enum { kLizActor };
enum { kLizIsAway, kLizComesIn, kLizLeaves, kLooksAtFloor, kLooksAtCrabs, kLooksAtSkier, kLooksAtRefrigerator };

class Scene404 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playNoise(0, 1, 1); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void nameSkier(NextBigThingEngine &vm);
	static bool isLookingInside(const NextBigThingEngine &vm);
	static void lookInside(NextBigThingEngine &vm, byte pose);
	static void skierAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void foodAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item);
};

static const Scene404 kColdRoomScene;

const Room kScene404 = {kColdRoom, -1, {}, {}, nullptr, 0, nullptr, 0, kColdRoomScene};

void Scene404::init(NextBigThingEngine &vm) const {
	static const AnimationState lizStates[] = {
		{0, 0, 0}, {0, 24, 3}, {134, 157, 0},
		// The four things that she looks at.
		{24, 24, 3}, {46, 46, 4}, {69, 69, 5}, {90, 90, 6},
		// From each one she turns to the other ones, or to the door.
		{43, 45, 4}, {126, 128, 5}, {130, 131, 6}, {114, 115, 2},
		{45, 43, 3}, {65, 68, 5}, {159, 161, 6}, {117, 119, 2},
		{128, 126, 3}, {68, 65, 4}, {88, 90, 6}, {122, 123, 2},
		{131, 130, 3}, {161, 159, 4}, {90, 88, 5}, {109, 111, 2}
	};
	vm._actors[kLizActor].setStates(lizStates);
	vm._actors[kLizActor].set(kLooksAtFloor);
	vm._sceneValues[kWantedPose] = kLooksAtFloor;
	vm._room.hotspots[kFoodSpot].name = 40;
	// Liz still thinks of the photograph that she has seen in the lounge.
	if (vm._state.flags[kSeenPhotograph406])
		vm._room.hotspots[kExitSpot].nameVariant = 1;
	nameSkier(vm);
	updateRoom(vm);
}

void Scene404::updateRoom(NextBigThingEngine &vm) {
	// Until Liz has looked at all the food it is a single thing.
	const byte *flags = vm._state.flags;
	for (byte spot = kLobsterSpot; spot <= kSurimiSpot; ++spot)
		vm._map.change(RoomMap::kHotspot, spot, flags[kSeenShelves404] ? spot : (uint)kFoodSpot);
	vm._room.hotspots[kLobsterSpot].nameVariant = flags[kSeenLobster404] > 0;
	vm._room.hotspots[kBlueBagSpot].nameVariant = flags[kSeenBlueBag404];
}

void Scene404::nameSkier(NextBigThingEngine &vm) {
	const byte seen = vm._state.flags[kSeenSkier404];
	vm._room.hotspots[kSkierSpot].nameVariant = seen == 3 ? 2 : seen ? vm._random.getRandomBit() : 0;
}

void Scene404::enter(NextBigThingEngine &vm, uint, bool) const {
	byte &visited = vm._state.flags[kVisitedRoom404];
	if (visited)
		vm.playEffect(48, 0.3f);
	vm._actors[kLizActor].set(kLizComesIn);
	vm.waitForActor(kLizActor, kLooksAtFloor);
	if (!visited)
		vm.say(0, 0);
	visited = 1;
}

void Scene404::draw(NextBigThingEngine &vm) const {
	const Actor &liz = vm._actors[kLizActor];
	// The door moves with her hands: it opens until frame 13, and closes from frame 149.
	const uint door = liz.state() == kLizLeaves && liz.frame() > 148 ? liz.frame() : MIN<uint>(liz.frame(), 13);
	vm.drawAnimation(kDoorChunk, door);
	vm.drawAnimation(kDoorLightChunk, door);
	vm.drawAnimation(kRefrigeratorLightsChunk, vm._time / NextBigThingEngine::kFrameTime % 49);
	vm.drawAnimation(kIndicatorsChunk, vm._time / NextBigThingEngine::kFrameTime % 49);
	vm.drawAnimation(kLizChunk, liz.frame() + (isLookingInside(vm) ? vm.face(vm.isPlayerTalking()) : 0));
}

bool Scene404::isLookingInside(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kLizActor].state();
	return state >= kLooksAtFloor && state <= kLooksAtRefrigerator;
}

void Scene404::lookInside(NextBigThingEngine &vm, byte pose) {
	vm._sceneValues[kWantedPose] = pose;
	vm.waitForActor(kLizActor, pose);
}

void Scene404::advance(NextBigThingEngine &vm) const {
	// From what she looks at to the door, and to the other things.
	static const byte turns[][5] = {{10, 0, 7, 8, 9}, {14, 11, 0, 12, 13}, {18, 15, 16, 0, 17}, {22, 19, 20, 21, 0}};
	Actor &liz = vm._actors[kLizActor];
	const byte state = liz.state();
	int &wanted = vm._sceneValues[kWantedPose], &time = vm._sceneValues[kPoseTime];
	if (isLookingInside(vm)) {
		// With nothing to do she looks at something else after six seconds, or some more.
		if (!vm._busy && ++time >= 75) {
			wanted = kLooksAtFloor + vm._random.getRandomNumber(3);
			time -= 12;
		}
		if (wanted != state) {
			liz.set(turns[state - kLooksAtFloor][wanted - kLizLeaves]);
			time = 0;
		}
	} else {
		liz.advance();
	}
	switch (liz.frame()) {
	case 12:
		vm.playEffect(50, 0.3f);
		break;
	case 19:
		vm.playEffect(51, 0.3f);
		break;
	case 137:
		vm.playStep(0.29f, 0);
		break;
	case 145:
		vm.playStep(0.23f, 0);
		break;
	case 154:
		vm.playStep(0.2f, 0);
		break;
	case 156:
		vm.playEffect(49, 0.3f);
		break;
	default:
		break;
	}
}

void Scene404::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kExitSpot:
		if (!vm._atOnce) {
			vm._sceneValues[kWantedPose] = kLizLeaves;
			vm.waitForActor(kLizActor, kLizIsAway);
		}
		vm.enter(kLounge, 1, vm._atOnce);
		break;
	case kSkierSpot:
		skierAction(vm, verb, item);
		break;
	case kFoodSpot:
		lookInside(vm, kLooksAtRefrigerator);
		vm.say(40, 0);
		lookInside(vm, kLooksAtFloor);
		vm.say(40, 1);
		lookInside(vm, kLooksAtCrabs);
		vm.say(40, 2);
		lookInside(vm, kLooksAtFloor);
		vm.say(40, 3);
		vm._state.flags[kSeenShelves404] = 1;
		updateRoom(vm);
		break;
	default:
		foodAction(vm, spot, verb, item);
		break;
	}
}

void Scene404::skierAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	lookInside(vm, kLooksAtSkier);
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			byte &seen = flags[kSeenSkier404];
			vm.say(2, seen);
			seen = (seen + 1) % 4;
			// The last line is about the name that he has only now and then.
			if (seen == 3 && vm._random.getRandomBit())
				seen = 0;
			nameSkier(vm);
		} else if (!vm.hasItem(kSkiPole)) {
			vm.say(3, 0);
		} else if (flags[kUsedSkier404] < 2) {
			vm.say(3, ++flags[kUsedSkier404]);
		} else {
			vm.say(3, vm._random.getRandomNumber(99) < 25 ? 1 : 2);
		}
		break;
	case kGlove:
		vm.say(4, 0);
		break;
	case kParachute:
		vm.say(6, 0);
		break;
	case kSkiPole:
		vm.say(7, 0);
		break;
	default:
		vm.say(3, 1);
		break;
	}
}

void Scene404::foodAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	lookInside(vm, spot == kSurimiSpot ? kLooksAtFloor : spot == kCubanCrabsSpot ? kLooksAtCrabs : kLooksAtRefrigerator);
	if (item) {
		if (!flags[kUsedSkiPoleWithFood404] || vm._random.getRandomNumber(99) < 25) {
			flags[kUsedSkiPoleWithFood404] = 1;
			vm.say(19, 19);
		} else {
			vm.say(16, vm._random.getRandomNumber(2));
		}
		return;
	}
	if (verb == kUse) {
		if (spot == kSeaWaterSpot)
			vm.say(17, 0);
		else if (spot == kBlueBagSpot)
			vm.say(18, 0);
		else
			vm.say(16, vm.nextLine(kUsedFood404, 8));
		return;
	}
	switch (spot) {
	case kLobsterSpot: {
		byte &seen = flags[kSeenLobster404];
		vm.say(8, !seen ? 0 : seen < 3 ? 1 + seen : 2 + vm._random.getRandomBit());
		seen = MIN(seen + 1, 3);
		updateRoom(vm);
		break;
	}
	case kKingCrabSpot:
		vm.say(9, vm.nextLine(kSeenKingCrab404, 2));
		break;
	case kCaviarSpot:
		vm.say(10, vm.nextLine(kSeenCaviar404, 2));
		break;
	case kBlueBagSpot:
		// Each time she says something else about its color, and it has another name.
		vm.say(11, flags[kSeenBlueBag404]);
		flags[kSeenBlueBag404] = (flags[kSeenBlueBag404] + 1) % 10;
		updateRoom(vm);
		break;
	case kCrabetchupSpot:
		vm.say(12, vm.nextLine(kSeenCrabetchup404, 2));
		break;
	case kSeaWaterSpot:
		vm.say(13, vm.nextLine(kSeenSeaWater404, 2));
		break;
	case kCubanCrabsSpot:
		vm.say(14, vm.nextLine(kSeenCubanCrabs404, 2));
		break;
	case kSurimiSpot:
		vm.say(15, vm.nextLine(kSeenSurimi404, 3));
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
