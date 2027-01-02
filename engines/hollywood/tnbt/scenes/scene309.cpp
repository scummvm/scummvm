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

enum {
	kPyramidChunk = 5, kTopHatChunk, kRabbitChunk, kLookPyramidChunk, kPushPyramidChunk, kHitPyramidChunk, kPutTopHatChunk,
	kUseMagicWandChunk, kRightFireChunk, kLeftFireChunk
};
// The pyramid, the top hat over it and the rabbit that comes out of it are in the same place.
enum { kPyramidSpot = 2, kTopHatSpot, kRabbitSpot };
enum { kLeansOver, kSpinStart, kHeldFrame };

class Scene309 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point, byte) const override { return !isOverPyramid(vm); }
	bool isCovered(byte, Common::Point position, byte) const override { return position.y < 688; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static byte altarThing(const NextBigThingEngine &vm);
	static uint spinFrame(const NextBigThingEngine &vm);
	static bool isOverPyramid(const NextBigThingEngine &vm);
	static void pyramidAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void spinningTopHatAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void lookAtPyramid(NextBigThingEngine &vm);
	static void pushPyramid(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 540, 576, 3, 3, 698, 678, 3}};

static const Exit kExits[] = {{1, kCourtyard, 6}};

static const Scene309 kAltarRoomScene;

const Room kScene309 = {
	kAltarRoom, 0, {534, 0, 1139, 0}, {4}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kAltarRoomScene
};

void Scene309::init(NextBigThingEngine &vm) const {
	vm._state.flags[kVisitedRoom309] = 1;
	vm._map.change(RoomMap::kZone, 2, 0);
	updateRoom(vm);
}

void Scene309::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._map.change(RoomMap::kHotspot, kPyramidSpot, altarThing(vm));
	if (flags[kUsedBatWithPyramid309])
		vm._room.hotspots[kPyramidSpot].itemApproaches[kTempleBat] = RoomInfo::kTurn;
	if (flags[kUsedMagicWandWithSpinningTopHat309]) {
		vm._room.hotspots[kTopHatSpot].approaches[kUse] = RoomInfo::kWalk;
		vm._room.hotspots[kTopHatSpot].itemApproaches[kMagicWand] = RoomInfo::kTurn;
	}
}

byte Scene309::altarThing(const NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	return flags[kUsedSpinningTopHat309] ? kRabbitSpot : flags[kUsedTopHatWithPyramid309] ? kTopHatSpot : kPyramidSpot;
}

uint Scene309::spinFrame(const NextBigThingEngine &vm) {
	return vm._sceneValues[kHeldFrame] ? vm._sceneValues[kHeldFrame] : (vm._time / 40 + vm._sceneValues[kSpinStart]) % 96;
}

bool Scene309::isOverPyramid(const NextBigThingEngine &vm) {
	return vm._sceneValues[kLeansOver];
}

void Scene309::draw(NextBigThingEngine &vm) const {
	vm.drawActor(true);
	vm.drawAnimation(kPyramidChunk + altarThing(vm) - kPyramidSpot, spinFrame(vm));
	vm.drawAnimation(kRightFireChunk, vm._time / NextBigThingEngine::kFrameTime % 48);
	vm.drawAnimation(kLeftFireChunk, vm._time / NextBigThingEngine::kFrameTime % 48);
	vm.drawActor(false);
}

void Scene309::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kPyramidSpot:
		pyramidAction(vm, verb, item);
		break;
	case kTopHatSpot:
		spinningTopHatAction(vm, verb, item);
		break;
	case kRabbitSpot:
		switch (item) {
		case kNoItem:
			if (verb == kLook)
				vm.say(13, vm.nextLine(kSeenSpinningRabbit309, 2));
			else
				vm.say(14, vm.nextLine(kUsedSpinningRabbit309, 2));
			break;
		case kPyramid:
			vm.say(16, 0);
			break;
		default:
			vm.say(12, 0);
			break;
		}
		break;
	default:
		break;
	}
}

void Scene309::pyramidAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			byte &count = flags[kSeenPyramid309];
			if (!count || count % 2) {
				vm.walkToSpot(kPyramidSpot);
				if (!count)
					vm.say(2, 0);
				lookAtPyramid(vm);
				vm.say(2, 1);
			} else {
				vm.say(2, 2);
			}
			count = count < 255 ? count + 1 : 2;
		} else {
			byte &count = flags[kUsedPyramid309];
			vm.say(3, count ? 2 : 0);
			pushPyramid(vm);
			vm.say(3, !count || count % 2 ? 1 : 3);
			count = count < 255 ? count + 1 : 2;
		}
		break;
	case kTopHat:
		vm.say(4, 0);
		vm.wait(160);
		vm.say(4, 1);
		vm.removeItem(kTopHat);
		vm.animate(kPutTopHatChunk, 1, 11);
		flags[kUsedTopHatWithPyramid309] = 1;
		updateRoom(vm);
		vm.playEffect(30, 0.52f);
		vm.animate(kPutTopHatChunk, 12, 18);
		break;
	case kMagicWand:
		vm.say(5, flags[kUsedPyramid309] ? 1 : 0);
		break;
	case kCoin:
		vm.say(6, 0);
		break;
	case kStaff:
		if (!flags[kUsedPyramid309])
			vm.say(5, 0);
		else
			vm.say(7, 0);
		break;
	case kTempleBat:
		if (!flags[kUsedPyramid309]) {
			vm.say(5, 0);
		} else if (!flags[kUsedBatWithPyramid309]) {
			vm.say(8, 0);
			vm._held = 0;
			vm.animate(kHitPyramidChunk, 1, 6);
			vm.playEffect(34, 0.53f);
			vm.animate(kHitPyramidChunk, 7, 17);
			vm.playEffect(35, 0.5f);
			vm.animate(kHitPyramidChunk, 18, 20);
			vm.playEffect(36, 0.5f);
			vm.animate(kHitPyramidChunk, 21, 39);
			vm.playStep(0.5f);
			vm.animate(kHitPyramidChunk, 40, 51);
			vm.playEffect(37, 0.51f);
			vm.animate(kHitPyramidChunk, 52, 75);
			vm.playStep(0.49f);
			vm.animate(kHitPyramidChunk, 76, 81);
			vm.say(8, 1);
			flags[kUsedBatWithPyramid309] = 1;
			updateRoom(vm);
		} else {
			vm.say(8, 1 + vm._random.getRandomNumber(3));
		}
		break;
	case kRemoteControl:
		vm.say(9, 0);
		break;
	default:
		break;
	}
}

void Scene309::spinningTopHatAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(10, flags[kUsedMagicWandWithSpinningTopHat309]);
		} else if (!flags[kUsedMagicWandWithSpinningTopHat309]) {
			vm.say(11, 0);
		} else {
			vm.walkToSpot(kTopHatSpot);
			vm.animate(kPutTopHatChunk, 17, 12);
			flags[kUsedSpinningTopHat309] = 1;
			updateRoom(vm);
			vm.animate(kPutTopHatChunk, 11, 0);
			vm.take(kTopHat, 11, 1);
		}
		break;
	case kMagicWand:
		if (!flags[kUsedMagicWandWithSpinningTopHat309]) {
			vm.say(12, 0);
			vm._held = 0;
			vm.animate(kUseMagicWandChunk, 1, 24);
			vm.playEffect(31, 0.53f);
			vm.animate(kUseMagicWandChunk, 25, 25);
			vm.playEffect(32, 0.53f);
			vm.animate(kUseMagicWandChunk, 26, 45);
			vm.say(12, 1);
			flags[kUsedMagicWandWithSpinningTopHat309] = 1;
			updateRoom(vm);
		} else {
			vm.say(12, 2);
		}
		break;
	default:
		break;
	}
}

void Scene309::lookAtPyramid(NextBigThingEngine &vm) {
	vm._sceneValues[kLeansOver] = 1;
	vm.animate(kLookPyramidChunk, 1, 3);
	vm.playStep(0.51f);
	vm.animate(kLookPyramidChunk, 4, 26);
	vm.playStep(0.48f);
	vm.animate(kLookPyramidChunk, 27, 29);
	vm._sceneValues[kLeansOver] = 0;
}

void Scene309::pushPyramid(NextBigThingEngine &vm) {
	// Dan waits for one of the sides, and keeps it there for a while.
	while (vm.running() && spinFrame(vm) % 12 / 2 != 3) {
		vm.poll(false);
		vm.tick();
	}
	vm._sceneValues[kLeansOver] = 1;
	vm.animate(kPushPyramidChunk, 1, 2);
	vm.playStep(0.54f);
	vm.animate(kPushPyramidChunk, 3, 4);
	vm._sceneValues[kHeldFrame] = spinFrame(vm);
	vm.animate(kPushPyramidChunk, 5, 21);
	vm.playEffect(33, 0.54f);
	vm.animate(kPushPyramidChunk, 22, 27);
	vm._sceneValues[kSpinStart] = 96 + vm._sceneValues[kHeldFrame] - vm._time / 40 % 96;
	vm._sceneValues[kHeldFrame] = 0;
	vm.animate(kPushPyramidChunk, 28, 28);
	vm.playStep(0.55f);
	vm.animate(kPushPyramidChunk, 29, 32);
	vm.playStep(0.49f);
	vm.animate(kPushPyramidChunk, 33, 35);
	vm._sceneValues[kLeansOver] = 0;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
