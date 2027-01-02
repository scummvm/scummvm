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
	kLoweredBoxChunk = 4, kHangingBoxChunk, kNoDartsChunk, kNoPenKnifeChunk, kNoSkiPoleChunk, kNoPistolChunk,
	kTakePistolChunk = 13, kTakeDartsChunk, kTakeSkiPoleChunk, kCrankChunk, kTurnCrankChunk, kGrowlChunk, kTakeStrapChunk,
	kLookAtBoxChunk, kShootChunk
};
enum {
	kExitSpot = 1, kPistolsSpot, kRiflesSpot, kTargetSpot, kHangingBoxSpot, kPulleySpot, kLoweredBoxSpot, kShelfSpot,
	kBearSpot, kFishHeadSpot, kDragonHeadSpot
};
// While the box hangs it is at frame 0.
enum { kBoxFrame };
enum { kOnFloorFrame = 45, kWithoutStrapFrame };
enum { kParakeet };

class Scene405 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point, byte zone) const override { return isBehindBox(vm, zone); }
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static bool isBehindBox(const NextBigThingEngine &vm, byte zone);
	static void pistolsAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void targetAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void hangingBoxAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void lookAtHangingBox(NextBigThingEngine &vm);
	static void shootParakeet(NextBigThingEngine &vm);
	static void lookAtPulley(NextBigThingEngine &vm);
	static void lowerBox(NextBigThingEngine &vm);
	static void loweredBoxAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void bearAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void lookAtFishHead(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 929, 783, 5, 3, 916, 785, 5}};

static const Exit kExits[] = {{kExitSpot, kLounge, 3}};

static const Scene405 kTrophyRoomScene;

const Room kScene405 = {
	kTrophyRoom, 1, {324, 0, 1465, 0}, {12, 11, 10}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kTrophyRoomScene
};

void Scene405::init(NextBigThingEngine &vm) const {
	// The parakeet is quiet, or shakes its box a little or a lot.
	static const AnimationState parakeetStates[] = {{0, 0, 0}, {5, 13, 0}, {20, 34, 0}};
	vm._actors[kParakeet].setStates(parakeetStates);
	vm._state.flags[kVisitedRoom405] = 1;
	vm._map.change(RoomMap::kZone, 1, 0);
	if (vm._state.flags[kSeenPhotograph406])
		vm._room.hotspots[kExitSpot].nameVariant = 1;
	vm._room.hotspots[kLoweredBoxSpot].name = kHangingBoxSpot;
	vm._room.hotspots[kLoweredBoxSpot].nameVariant = 1;
	updateRoom(vm);
}

void Scene405::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool lowered = flags[kUsedPulley405];
	vm._sceneValues[kBoxFrame] = flags[kTookStrap405] ? kWithoutStrapFrame : lowered ? kOnFloorFrame : 0;
	vm._map.change(RoomMap::kHotspot, kHangingBoxSpot, lowered ? 0 : kHangingBoxSpot);
	vm._map.change(RoomMap::kHotspot, kPulleySpot, flags[kSeenBox405] && !lowered ? kPulleySpot : 0);
	vm._map.change(RoomMap::kHotspot, kLoweredBoxSpot, lowered ? kLoweredBoxSpot : 0);
	vm._room.hotspots[kHangingBoxSpot].nameVariant = flags[kSeenBox405] > 0;
	vm._room.hotspots[kTargetSpot].nameVariant = flags[kSeenTarget405] > 0;
	vm._room.hotspots[kTargetSpot].arrow = flags[kTookDarts405] > 0;
	vm._room.hotspots[kFishHeadSpot].nameVariant = flags[kSeenFishHead405] > 0;
	vm._room.hotspots[kDragonHeadSpot].nameVariant = flags[kSeenDragonHead405] > 0;
}

void Scene405::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	if (flags[kTookDarts405])
		vm.drawAnimation(kNoDartsChunk, 0);
	// Through the door one sees where the knife was, in the lounge.
	if (flags[kTookPenKnife406])
		vm.drawAnimation(kNoPenKnifeChunk, 0);
	if (flags[kTookSkiPole405])
		vm.drawAnimation(kNoSkiPoleChunk, 0);
	if (flags[kTookPistol405])
		vm.drawAnimation(kNoPistolChunk, 0);
	vm.drawActor(true);
	vm.drawAnimation(kCrankChunk, vm._animation == kTurnCrankChunk ? vm._frame : 0);
	if (vm._sceneValues[kBoxFrame])
		vm.drawAnimation(kLoweredBoxChunk, vm._sceneValues[kBoxFrame]);
	else
		vm.drawAnimation(kHangingBoxChunk, vm._actors[kParakeet].frame());
	vm.drawActor(false);
}

bool Scene405::isCovered(byte cover, Common::Point, byte zone) const {
	switch (cover) {
	case 10: return zone == 1;
	case 11: return zone == 4;
	default: return true;
	}
}

bool Scene405::isBehindBox(const NextBigThingEngine &vm, byte zone) {
	// To take the strap she puts her hands on the box.
	return zone == 4 && vm._animation != kTakeStrapChunk;
}

void Scene405::advance(NextBigThingEngine &vm) const {
	Actor &parakeet = vm._actors[kParakeet];
	const uint roll = vm._random.getRandomNumber(39);
	if (!parakeet.state() && roll < 2 && !vm._state.flags[kUsedPistolWithBox405])
		parakeet.set(1 + roll);
	else
		parakeet.advance();
}

void Scene405::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kPistolsSpot:
		pistolsAction(vm, verb, item);
		break;
	case kRiflesSpot:
		if (item)
			vm.say(4, 0);
		else if (verb == kLook)
			vm.say(5, vm.nextLine(kSeenRifles405, 2));
		else
			vm.say(6, vm.nextLine(kUsedRifles405, 2));
		break;
	case kTargetSpot:
		targetAction(vm, verb, item);
		break;
	case kHangingBoxSpot:
		hangingBoxAction(vm, verb, item);
		break;
	case kPulleySpot:
		if (verb == kLook)
			lookAtPulley(vm);
		else if (flags[kUsedPistolWithBox405])
			lowerBox(vm);
		else
			vm.say(19, 0);
		break;
	case kLoweredBoxSpot:
		loweredBoxAction(vm, verb, item);
		break;
	case kShelfSpot: {
		byte &taken = flags[kTookSkiPole405];
		if (verb == kLook) {
			vm.say(23, vm.nextLine(kSeenShelf405, 2));
		} else if (!taken) {
			vm.walkToSpot(kShelfSpot);
			vm.animate(kTakeSkiPoleChunk, 1, 7);
			taken = 1;
			vm.take(kSkiPole, 24, 0);
		} else if (taken < 4) {
			vm.say(24, taken++);
		} else {
			const uint roll = vm._random.getRandomNumber(99);
			vm.say(24, roll < 20 ? 1 : roll < 50 ? 2 : 3);
		}
		break;
	}
	case kBearSpot:
		bearAction(vm, verb, item);
		break;
	case kFishHeadSpot:
	case kDragonHeadSpot:
		if (verb == kUse) {
			vm.say(31, 0);
			break;
		}
		if (spot == kFishHeadSpot)
			lookAtFishHead(vm);
		else
			vm.say(32, vm.nextLine(kSeenDragonHead405, 3));
		// From now on each head has its name.
		updateRoom(vm);
		break;
	default:
		break;
	}
}

void Scene405::pistolsAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	if (item) {
		vm.say(4, 0);
	} else if (verb == kUse) {
		if (!flags[kTookPistol405]) {
			vm.walkToSpot(kPistolsSpot);
			vm.animate(kTakePistolChunk, 1, 5);
			vm.playStep(0.27f);
			vm.animate(kTakePistolChunk, 6, 7);
			flags[kTookPistol405] = 1;
			vm.take(kPistol, 3, 0);
		} else {
			vm.say(3, 1 + vm.nextLine(kUsedPistols405, 2));
		}
	} else if (!flags[kTookPistol405]) {
		vm.say(2, 0);
	} else {
		byte &seen = flags[kSeenPistols405];
		const uint line = seen < 3 ? seen++ : vm._random.getRandomNumber(99) < 20 ? 1 : vm._random.getRandomBit() * 2;
		if (line == 1) {
			// Liz interviews herself.
			vm.leanPlayer(true);
			vm.say(2, 2);
			vm.leanPlayer(false);
			vm.say(2, 3);
			vm.leanPlayer(true);
			vm.say(2, 4);
			vm.restPlayer();
			vm.say(2, 5);
		} else {
			vm.say(2, line ? 6 : 1);
		}
	}
}

void Scene405::targetAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &taken = vm._state.flags[kTookDarts405];
	if (item && item != kDarts) {
		vm.say(11, 0);
	} else if (!item && verb == kLook) {
		vm.say(8, vm.nextLine(kSeenTarget405, 3));
		updateRoom(vm);
	} else if (taken) {
		vm.say(9, taken < 3 ? ++taken : 2 + vm._random.getRandomBit());
	} else {
		vm.walkToSpot(kTargetSpot);
		vm.say(9, 0);
		vm.animate(kTakeDartsChunk, 1, 5);
		vm.playStep(0.56f, 6);
		vm.animate(kTakeDartsChunk, 6, 7);
		taken = 1;
		vm.addItem(kDarts);
		vm.showItem(kDarts, 9, 1, -1, -1, vm._room.id);
		updateRoom(vm);
	}
}

void Scene405::hangingBoxAction(NextBigThingEngine &vm, Verb verb, byte item) {
	const byte *flags = vm._state.flags;
	const bool seen = flags[kSeenBox405], asleep = flags[kUsedPistolWithBox405];
	switch (item) {
	case kNoItem:
		if (verb == kLook || !seen)
			lookAtHangingBox(vm);
		if (verb == kUse)
			vm.say(13, !seen ? 0 : asleep ? 2 : 1);
		break;
	case kPistol:
		if (asleep) {
			vm.say(14, 11);
			break;
		}
		if (!seen)
			lookAtHangingBox(vm);
		if (!flags[kLoadedPistol400]) {
			vm.say(14, 1);
			vm.wait(160);
			vm.say(14, 0);
			break;
		}
		if (!seen) {
			vm.say(14, 2);
			vm.wait(160);
		}
		shootParakeet(vm);
		break;
	case kDarts:
		if (!seen) {
			vm.refuse();
		} else if (asleep) {
			vm.say(14, 11);
		} else {
			vm.say(15, 0);
			vm.wait(160);
			vm.say(15, 1);
		}
		break;
	case kSyringe:
		if (!seen)
			vm.refuse();
		else if (flags[kFilledSyringe400] != 1)
			vm.say(16, 0);
		else if (asleep)
			vm.say(14, 11);
		else
			vm.say(16, 1);
		break;
	case kPenKnife:
		vm.say(17, 0);
		if (!asleep) {
			vm.wait(160);
			vm.say(17, 2);
		}
		break;
	default:
		break;
	}
}

void Scene405::lookAtHangingBox(NextBigThingEngine &vm) {
	byte &seen = vm._state.flags[kSeenBox405];
	if (!seen) {
		vm.say(12, 0);
		seen = 1;
		updateRoom(vm);
		vm.showGoal(17, TextStore::textId(vm._room.id, 12, 2));
	} else if (vm._state.flags[kUsedPistolWithBox405]) {
		vm.say(12, 5);
	} else {
		vm.say(12, seen < 3 ? 2 + seen++ : 3 + vm._random.getRandomBit());
	}
}

void Scene405::shootParakeet(NextBigThingEngine &vm) {
	vm.say(14, 3);
	vm.walkToSpot(kHangingBoxSpot);
	vm._held = 0;
	vm._musics[kTrophyRoomMusic].fadeTo(0, 2000);
	vm.playMusic(kBoxMusic, 17, 0.7f);
	vm.animate(kShootChunk, 1, 25);
	vm.playStep(0.3f);
	vm.animate(kShootChunk, 26, 32);
	vm.playStep(0.33f);
	vm.animate(kShootChunk, 33, 39);
	vm.playStep(0.41f);
	vm.animate(kShootChunk, 40, 41);
	vm._noises[0].fadeOut(1000);
	vm.playMovie("VD05");
	vm._musics[kTrophyRoomMusic].fadeTo(kMusicVolume, 4000);
	vm._state.flags[kUsedPistolWithBox405] = 1;
	vm._state.flags[kLoadedPistol400] = 0;
	vm._actors[kParakeet].set(0);
	vm.showGoal(17, TextStore::textId(vm._room.id, 14, 10));
}

void Scene405::lookAtPulley(NextBigThingEngine &vm) {
	byte &seen = vm._state.flags[kSeenPulley405];
	if (!seen) {
		vm.say(18, 0);
		vm.wait(160);
		vm.say(18, 1);
		seen = 1;
	} else if (seen == 1 || vm._random.getRandomNumber(99) < 25) {
		vm.say(18, 2);
		seen = 2;
	} else {
		vm.say(18, 0);
	}
}

void Scene405::lowerBox(NextBigThingEngine &vm) {
	vm.walkToSpot(kPulleySpot);
	vm.animate(kTurnCrankChunk, 1, 5);
	vm.playStep(0.29f);
	vm.animate(kTurnCrankChunk, 6, 8);
	vm.playEffect(vm._ownEffects[9], 38, 0.3f, 1, GameAudio::kLoop);
	// The box gets to the floor after five turns of the crank.
	for (uint frame = 1; vm.running() && frame <= kOnFloorFrame; ++frame) {
		vm._sceneValues[kBoxFrame] = frame;
		vm.hold(kTurnCrankChunk, 9 + (frame - 1) % 9);
		if (frame == 41)
			vm.playEffect(39, 0.22f);
		else if (frame == kOnFloorFrame)
			vm.playEffect(40, 0.22f);
		vm.wait(NextBigThingEngine::kFrameTime);
	}
	vm._ownEffects[9].fadeOut(200);
	vm.animate(kTurnCrankChunk, 7, 0);
	vm._state.flags[kUsedPulley405] = 1;
	updateRoom(vm);
}

void Scene405::loweredBoxAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &taken = vm._state.flags[kTookStrap405];
	if (item) {
		vm.say(22, vm._random.getRandomBit());
	} else if (verb == kLook) {
		byte &seen = vm._state.flags[kSeenLoweredBox405];
		vm.startGesture(kLookAtBoxChunk, 8);
		vm.say(20, seen < 3 ? seen++ : vm._random.getRandomNumber(99) < 20 ? 2 : vm._random.getRandomBit());
		vm.endGesture();
	} else if (taken) {
		vm.say(21, taken == 1 || vm._random.getRandomBit() ? 3 : 0);
		taken = 2;
	} else {
		vm.say(21, 0);
		vm.wait(160);
		vm.say(21, 1);
		vm.walkToSpot(kLoweredBoxSpot);
		vm.animate(kTakeStrapChunk, 1, 3);
		vm.playStep(0.23f, 6);
		vm.animate(kTakeStrapChunk, 4, 8);
		vm.playStep(0.23f, 6);
		vm.animate(kTakeStrapChunk, 9, 9);
		vm.playEffect(41, 0.23f);
		vm.animate(kTakeStrapChunk, 10, 16);
		taken = 1;
		updateRoom(vm);
		vm.take(kStrap, 21, 2);
	}
}

void Scene405::bearAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(25, vm.nextLine(kSeenBear405, 3));
		} else {
			vm.animate(kGrowlChunk, 1, 8);
			vm.playMovie("VD09");
			vm.animate(kGrowlChunk, 34, 35);
			vm.say(26, vm.nextLine(kUsedBear405, 4));
		}
		break;
	case kSkiPole:
		vm.say(28, 0);
		break;
	case kGlove:
		vm.say(29, 0);
		break;
	default:
		vm.say(27, 0);
		break;
	}
}

void Scene405::lookAtFishHead(NextBigThingEngine &vm) {
	byte &seen = vm._state.flags[kSeenFishHead405];
	const uint line = seen < 3 ? seen++ : 1 + vm._random.getRandomBit();
	vm.say(30, line == 2 ? 3 : line);
	// The second time Liz adds something, and later only now and then.
	if (line == 1 && (seen == 2 || vm._random.getRandomNumber(99) < 15)) {
		vm.wait(160);
		vm.say(30, 2);
	}
}

void Scene405::startRoomSound(NextBigThingEngine &vm) const {
	// The parakeet.
	if (!vm._state.flags[kUsedPistolWithBox405])
		vm.playNoise(0, 2, kNoiseVolume, 0.3f);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
