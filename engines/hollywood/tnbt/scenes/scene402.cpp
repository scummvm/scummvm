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
	kRailingChunk = 4, kDomeChunk, kRingChunk, kTurnRingChunk, kLookThroughGlassChunk, kLeanOnRailingChunk, kLookDownChunk,
	kLookUpChunk, kOpenDomeChunk
};
enum { kExitSpot = 1, kCurtainRingSpot, kFootbridgeSpot, kGroundSpot };
// How far the dome is while it opens, up to the last frame.
enum { kDomeFrame };
enum { kOpenFrame = 70 };
static const uint kPanTime = 800;

class Scene402 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playNoise(0, 0, 0.3f); }
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override;

private:
	static void curtainRingAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void useSkiPoleWithCurtainRing(NextBigThingEngine &vm);
	static void openDome(NextBigThingEngine &vm);
	static void turnCurtainRing(NextBigThingEngine &vm);
	static void lookAtFootbridge(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 829, 796, 3, 3, 904, 821, 3}};

static const Exit kExits[] = {{kExitSpot, kDiningRoom, 1}};

static const Scene402 kBalconyScene;

const Room kScene402 = {
	kBalcony, 1, {904, 0, 1034, 0}, {}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kBalconyScene
};

void Scene402::init(NextBigThingEngine &vm) const {
	vm._map.change(RoomMap::kZone, 2, 0);
	// Through the glass Liz does not look so far.
	if (!vm._state.flags[kUsedSkiPoleWithCurtainRing402])
		vm._map.change(RoomMap::kHotspot, kGroundSpot, 0);
}

void Scene402::draw(NextBigThingEngine &vm) const {
	vm.drawActor(false);
	vm.drawAnimation(kRailingChunk, 0);
	// The ring turns with the pole.
	vm.drawAnimation(kRingChunk, vm._animation == kTurnRingChunk && vm._frame > 18 ? vm._frame - 18 : 0);
	if (vm._sceneValues[kDomeFrame])
		vm.drawAnimation(kOpenDomeChunk, vm._sceneValues[kDomeFrame]);
	else
		vm.drawAnimation(kDomeChunk, vm._state.flags[kUsedSkiPoleWithCurtainRing402]);
}

void Scene402::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	const bool opened = vm._state.flags[kUsedSkiPoleWithCurtainRing402];
	switch (spot) {
	case kCurtainRingSpot:
		if (item == kSkiPole)
			useSkiPoleWithCurtainRing(vm);
		else
			curtainRingAction(vm, verb, item);
		break;
	case kFootbridgeSpot:
		if (item)
			vm.say(9, opened);
		else if (verb == kLook)
			lookAtFootbridge(vm);
		else
			vm.say(8, opened);
		break;
	case kGroundSpot:
		if (item == kParachute) {
			vm.say(12, 1);
		} else if (item) {
			vm.say(13, vm._random.getRandomBit());
		} else if (verb == kLook) {
			vm.startGesture(kLookDownChunk, 8);
			vm.say(10, vm.nextLine(kSeenGround402, 2));
			vm.endGesture();
		} else {
			vm.say(11, vm._random.getRandomBit());
		}
		break;
	default:
		break;
	}
}

void Scene402::curtainRingAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool opened = flags[kUsedSkiPoleWithCurtainRing402];
	if (item && opened) {
		vm.refuse();
		return;
	}
	vm.walkToSpot(kCurtainRingSpot);
	vm.startGesture(kLookUpChunk, 4);
	if (item) {
		vm.say(item == kPenKnife ? 5 : 6, 0);
	} else if (verb == kUse) {
		vm.say(3, opened ? 2 : vm.nextLine(kUsedCurtainRing402, 2));
	} else if (opened) {
		vm.say(2, 2 + vm.nextLine(kSeenCurtainRing402, 2));
	} else {
		vm.say(2, 0);
		vm.wait(160);
		vm.say(2, 1);
		flags[kExplainedCurtainRing402] = 1;
	}
	vm.endGesture();
}

void Scene402::useSkiPoleWithCurtainRing(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	if (flags[kUsedSkiPoleWithCurtainRing402]) {
		vm.say(4, 20);
		return;
	}
	// The pole needs a hook, and Liz does not leave before she has what she came for.
	const bool hook = flags[kUsedSkiPoleWithMold400], speech = flags[kTookSpeech401], ready = hook && speech;
	byte &explained = flags[kExplainedCurtainRing402];
	if (!explained || !ready) {
		vm.walkToSpot(kCurtainRingSpot);
		vm.startGesture(kLookUpChunk, 4);
		if (!explained) {
			explained = 1;
			vm.say(2, 0);
			if (!ready)
				vm.wait(160);
		}
		if (!ready)
			vm.say(4, hook ? 2 : 0);
		if (!speech) {
			vm.wait(160);
			vm.say(4, 1);
		}
		vm.endGesture();
	}
	if (ready)
		openDome(vm);
}

void Scene402::openDome(NextBigThingEngine &vm) {
	const RoomInfo::Hotspot &footbridge = vm._room.hotspots[kFootbridgeSpot];
	vm._held = 0;
	vm.say(4, 2);
	vm.walkTo(904, 821, 7);
	vm.say(4, 3);
	turnCurtainRing(vm);
	vm._state.flags[kUsedSkiPoleWithCurtainRing402] = 1;
	vm._sceneValues[kDomeFrame] = 0;
	vm._map.change(RoomMap::kHotspot, kGroundSpot, kGroundSpot);
	vm.say(4, 4);
	// She looks in her bag for something that is not there.
	vm.toggleInventory();
	vm.wait(500);
	vm.say(4, 5);
	vm.wait(500);
	vm.toggleInventory();
	vm.placePlayer(footbridge.walkPoint, footbridge.facing);
	vm.say(4, 6);
	vm.startGesture(kLeanOnRailingChunk, 5);
	vm.panCamera(Common::Point(0, vm._room.scrolling.bottom), kPanTime);
	vm.say(4, 7);
	vm.showGoal(13, TextStore::textId(vm._room.id, 4, 10));
	vm.panCamera(Common::Point(), kPanTime);
	vm.endGesture();
	vm.say(4, 11);
	vm.wait(160);
	vm.say(4, 12);
	vm.wait(160);
	vm.say(4, 13);
	vm.startGesture(kLookDownChunk, 8);
	vm.say(4, 14);
	vm.wait(160);
	vm.say(4, 15);
	vm.endGesture();
	vm.say(4, 16);
}

void Scene402::turnCurtainRing(NextBigThingEngine &vm) {
	// The dome is a very large animation: Liz starts when it is ready.
	vm.loadGraphic(kOpenDomeChunk);
	vm.animate(kTurnRingChunk, 1, 4);
	vm.playStep(0.48f);
	vm.animate(kTurnRingChunk, 5, 18);
	vm.playEffect(37, 0.48f);
	vm.animate(kTurnRingChunk, 19, 19);
	vm.playEffect(vm._ownEffects[9], 38, 0.48f, 1, GameAudio::kLoop);
	// The ring turns ten times.
	for (uint frame = 1; vm.running() && frame <= kOpenFrame; ++frame) {
		vm._sceneValues[kDomeFrame] = frame;
		vm.hold(kTurnRingChunk, frame < kOpenFrame ? 20 + frame % 7 : 19);
		vm.wait(NextBigThingEngine::kFrameTime);
	}
	vm._ownEffects[9].fadeOut(200);
	vm.animate(kTurnRingChunk, 18, 1);
	vm.playStep(0.48f);
	vm.animate(kTurnRingChunk, 0, 0);
}

void Scene402::lookAtFootbridge(NextBigThingEngine &vm) {
	byte &seen = vm._state.flags[kSeenFootbridge402];
	if (vm._state.flags[kUsedSkiPoleWithCurtainRing402])
		vm.startGesture(kLeanOnRailingChunk, 5);
	else
		vm.startGesture(kLookThroughGlassChunk, 7);
	vm.panCamera(Common::Point(0, vm._room.scrolling.bottom), kPanTime);
	vm.say(7, seen && vm._random.getRandomBit());
	seen = 1;
	vm.panCamera(Common::Point(), kPanTime);
	vm.endGesture();
}

void Scene402::advanceRoomSound(NextBigThingEngine &vm, uint) const {
	// The wind.
	if (!vm._random.getRandomNumber(79))
		vm.playEffect(4 + vm._random.getRandomBit(), vm._random.getRandomNumber(7) / 10.0f, vm._random.getRandomNumber(4) / 10.0f);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
