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
	kPondChunk = 5, kFountainChunk, kTheaterDoorChunk, kOtherTheaterDoorChunk, kGoToGuardChunk, kCloseUpChunk, kCloseUpGuardChunk,
	kCloseUpFaceChunk, kTalkToGuardChunk, kGuardChunk, kFreeBeetleChunk = 18, kTorchesChunk
};
enum {
	kOraclesDoorSpot = 2, kCryptDoorSpot, kTheaterSpot, kAltarDoorSpot, kTerraceSpot, kEyeSpot, kSnakeSpot, kStatueSpot, kPondSpot,
	kGuardSpot, kOtherSnakeSpot, kOtherOraclesDoorSpot, kOtherTheaterSpot
};
enum { kGuardCalled, kCloseUp };
enum { kTempleGuard };

class Scene303 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void eyeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void snakeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void pondAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void templeGuardAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToTempleGuard(NextBigThingEngine &vm);
	static void visitTempleGuard(NextBigThingEngine &vm);
	static void leaveTempleGuard(NextBigThingEngine &vm, bool walksBack = true);
};

static const Entrance kEntrances[] = {
	{1, 89, 989, 3, 0, 89, 989, 3}, {2, 705, 665, 3, 0, 705, 665, 3}, {3, 1747, 652, 5, 7, 1700, 677, 5},
	{4, 1974, 661, 4, 3, 1974, 662, 4}, {5, 2360, 800, 5, 7, 2143, 796, 5}, {6, 2578, 980, 5, 7, 2356, 1008, 5},
	{7, 1062, 614, 3, 7, 1071, 620, 3}, {8, 1974, 661, 4, 3, 1974, 662, 4}
};

static const Exit kExits[] = {
	{1, kBedroom, 2}, {kOraclesDoorSpot, kOraclesRoom, 2}, {kCryptDoorSpot, kCrypt, 1}, {kAltarDoorSpot, kAltarRoom, 1},
	{kOtherOraclesDoorSpot, kOraclesRoom, 1}
};

static const Scene303 kCourtyardScene;

const Room kScene303 = {
	kCourtyard, 0, {14, 0, 2356, 0}, {4, 15, 16, 17}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kCourtyardScene
};

void Scene303::init(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	// The guard rests, looks to a side or to the other, or turns to Dan.
	static const AnimationState guardStates[] = {
		{0, 0, 0}, {1, 2, 2}, {3, 3, 2}, {2, 1, 0}, {7, 8, 5}, {9, 9, 5}, {8, 7, 0}, {13, 24, 8}, {25, 25, 8}, {24, 13, 0}
	};
	vm._actors[kTempleGuard].setStates(guardStates);
	static const byte closed[] = {1, 7, 9, 12};
	for (byte zone : closed)
		vm._map.change(RoomMap::kZone, zone, 0);
	// The places that one can reach from two sides, and the names that change when Dan knows what is behind a door.
	vm._room.hotspots[kOtherSnakeSpot].name = kSnakeSpot;
	vm._room.hotspots[kOtherOraclesDoorSpot].name = kOraclesDoorSpot;
	vm._room.hotspots[kOtherTheaterSpot].name = kTheaterSpot;
	vm._room.hotspots[kOraclesDoorSpot].nameVariant = vm._room.hotspots[kOtherOraclesDoorSpot].nameVariant = flags[kVisitedRoom302];
	vm._room.hotspots[kCryptDoorSpot].nameVariant = flags[kVisitedRoom304];
	if (flags[kVisitedRoom309])
		vm._room.hotspots[kAltarDoorSpot].nameVariant = !flags[kUsedTopHatWithPyramid309] ? 1 :
			!flags[kUsedSpinningTopHat309] ? 2 : 3;
	updateRoom(vm);
}

void Scene303::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	if (flags[kTalkedToGuard303]) {
		vm._room.hotspots[kGuardSpot].itemApproaches[kTempleBat] = RoomInfo::kWalk;
		vm._room.hotspots[kGuardSpot].itemApproaches[kBookOfTheDead] = flags[kShownBook303] ? RoomInfo::kTurn : RoomInfo::kWalk;
	}
	if (flags[kTookBookOfTheDead303]) {
		vm._room.hotspots[kPondSpot].nameVariant = 1;
		vm._room.hotspots[kPondSpot].verbs = 4;
		vm._room.hotspots[kPondSpot].itemApproaches.clear();
	}
}

void Scene303::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way == 1 || way == 2) {
		// Out of the theater.
		const uint chunk = way == 1 ? kTheaterDoorChunk : kOtherTheaterDoorChunk;
		vm.placePlayer(vm._room.hotspots[way == 1 ? kTheaterSpot : kOtherTheaterSpot].walkPoint, 3);
		if (!atOnce) {
			vm.animate(chunk, 1, 5);
			vm.playStep(0.02f);
			vm.animate(chunk, 6, 11);
			vm.playStep(0.03f);
			vm.animate(chunk, 12, 16);
			vm.playStep(0.03f);
			vm.animate(chunk, 17, 17);
		}
		return;
	}
	if (way == 8) {
		// After the test of the Oracle.
		vm.comeIn(way, false);
		vm.say(0, 0);
	} else {
		vm.comeIn(way, atOnce);
	}
}

void Scene303::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	if (vm._sceneValues[kCloseUp]) {
		vm.drawAnimation(kCloseUpChunk, 0);
		vm.drawAnimation(kCloseUpGuardChunk, flags[kTookStaff303]);
		vm.drawAnimation(kCloseUpFaceChunk, (flags[kTookStaff303] ? 18 : 0) + vm.face(vm._speaking && !vm.isPlayerTalking()));
		return;
	}
	if (!flags[kTookBookOfTheDead303])
		vm.drawAnimation(kPondChunk, vm._time / NextBigThingEngine::kFrameTime % 96);
	// Without the staff the guard has other pictures.
	vm.drawAnimation(kGuardChunk, vm._actors[kTempleGuard].frame() + (flags[kTookStaff303] ? 44 : 0));
	vm.drawAnimation(kTorchesChunk, vm._time / NextBigThingEngine::kFrameTime % 37);
	if (!flags[kTookBookOfTheDead303])
		vm.drawAnimation(kFountainChunk, vm._time / 40 % 48);
	vm.drawActor(false);
}

bool Scene303::isCovered(byte cover, Common::Point position, byte zone) const {
	switch (cover) {
	case 15: return position.y < (position.x < 940 ? 936 : 819);
	case 16: return position.y < 747;
	case 17: return zone == 17 || (position.x > 1800 && position.y < 857);
	default: return true;
	}
}

void Scene303::advance(NextBigThingEngine &vm) const {
	Actor &actor = vm._actors[kTempleGuard];
	const byte state = actor.state();
	const bool called = vm._sceneValues[kGuardCalled];
	if (state == 0) {
		if (!called && !vm._random.getRandomNumber(19))
			actor.set(vm._random.getRandomBit() ? 1 : 4);
	} else if (state == 2 || state == 5) {
		if (called || !vm._random.getRandomNumber(19))
			actor.set(state + 1);
	} else {
		actor.advance();
	}
}

void Scene303::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kTheaterSpot:
	case kOtherTheaterSpot:
		if (!vm._atOnce) {
			const uint chunk = spot == kTheaterSpot ? kTheaterDoorChunk : kOtherTheaterDoorChunk;
			vm.animate(chunk, 21, 23);
			vm.playStep(0.02f);
			vm.animate(chunk, 24, 29);
			vm.playStep(0.01f);
			vm.animate(chunk, 30, 35);
			vm.playStep(0.01f);
			vm.animate(chunk, 36, 36);
		}
		vm.enter(kTheater, spot == kTheaterSpot ? 2 : 1, vm._atOnce);
		break;
	case kTerraceSpot:
		if (item) {
			if (vm._random.getRandomNumber(99) < 40)
				vm.say(7, 0);
			else if (vm._random.getRandomNumber(2) < 2)
				vm.say(7, 1);
			else
				vm.speak(TextStore::textId(0, 56, 0));
		} else {
			vm.say(6, vm._random.getRandomBit());
		}
		break;
	case kEyeSpot:
		eyeAction(vm, verb, item);
		break;
	case kSnakeSpot:
	case kOtherSnakeSpot:
		snakeAction(vm, verb, item);
		break;
	case kStatueSpot:
		if (item)
			vm.say(19, 0);
		else if (verb == kLook)
			vm.say(17, vm.nextLine(kSeenStatue303, 3));
		else
			vm.say(18, 0);
		break;
	case kPondSpot:
		pondAction(vm, verb, item);
		break;
	case kGuardSpot:
		templeGuardAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene303::eyeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kUse) {
			vm.say(9, 0);
		} else if (!flags[kVisitedRoom302]) {
			vm.say(8, 0);
		} else {
			// There is another line when Dan has seen the Oracle, and another one after he has given him the staff.
			const uint line = flags[kGaveStaff302] ? 2 : 1;
			byte &seen = flags[flags[kGaveStaff302] ? kSeenEye303_2 : kSeenEye303];
			vm.say(8, !seen || vm._random.getRandomBit() ? line : 0);
			seen = 1;
		}
		break;
	case kStaff:
		vm.say(10, 0);
		break;
	case kDagger:
		vm.say(12, 0);
		break;
	default:
		vm.say(11, 0);
		break;
	}
}

void Scene303::snakeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (flags[kSeenSnake303] < 4) {
				vm.say(13, flags[kSeenSnake303]++);
			} else {
				const uint roll = vm._random.getRandomNumber(4);
				vm.say(13, roll < 4 ? roll : 4 + vm._random.getRandomBit());
			}
		} else if (!flags[kUsedSnake303]) {
			flags[kUsedSnake303] = 1;
			vm.say(14, 0);
		} else {
			vm.say(14, vm._random.getRandomNumber(2));
		}
		break;
	case kTempleBat:
	case kStaff:
	case kDagger:
		vm.say(15, 0);
		break;
	default:
		vm.say(16, 0);
		break;
	}
}

void Scene303::pondAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (flags[kTookBookOfTheDead303]) {
				vm.say(20, 5);
			} else if (!flags[kSeenPond303]) {
				vm.say(20, 0);
				vm.wait(160);
				flags[kSeenPond303] = 1;
				vm.say(20, 1);
			} else if (flags[kSeenPond303] < 4) {
				vm.say(20, 1 + flags[kSeenPond303]++);
			} else {
				const uint line = vm._random.getRandomNumber(3);
				vm.say(20, line ? 1 + line : 0);
			}
		} else if (verb == kUse) {
			vm.say(21, vm.nextLine(kUsedPond303, 2));
		} else {
			vm.say(22, 0);
		}
		break;
	case kBeetle:
		vm.removeItem(kBeetle);
		vm.say(23, 0);
		vm.walkInView(vm._room.hotspots[kPondSpot].walkPoint, 1);
		vm.animate(kFreeBeetleChunk, 1, 9);
		vm.playStep(0.25f);
		vm.animate(kFreeBeetleChunk, 10, 18);
		vm.playEffect(25, 0.4f);
		vm.animate(kFreeBeetleChunk, 19, 28);
		vm.playStep(0.23f);
		vm.animate(kFreeBeetleChunk, 29, 34);
		vm.playStep(0.24f);
		vm.animate(kFreeBeetleChunk, 35, 38);
		vm.playEffect(26, 0.4f);
		vm.animate(kFreeBeetleChunk, 39, 54);
		vm._musics[kTempleMusic].leave();
		vm._noises[0].fadeOut(2500);
		vm.playMovie("VC06");
		flags[kTookBookOfTheDead303] = 1;
		updateRoom(vm);
		vm.take(kBookOfTheDead, 23, 10);
		vm.placePlayer(vm._room.hotspots[kPondSpot].walkPoint, 5);
		break;
	case kMagicWand:
	case kTopHat:
		vm.say(24, 0);
		break;
	default:
		vm.say(25, vm.nextLine(kUsedThingsWithPond303, 2));
		break;
	}
}

void Scene303::templeGuardAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	// Until they have met, Dan does not know who he is.
	if (item && !flags[kTalkedToGuard303]) {
		vm.say(27, 50);
		return;
	}
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			const bool first = !flags[kSeenGuard303];
			if (!flags[kTalkedToGuard303] || flags[kTookStaff303]) {
				vm.say(26, flags[kTalkedToGuard303] ? 2 : 0);
			} else {
				flags[kSeenGuard303] = 1;
				vm.say(26, first ? 1 : vm._random.getRandomBit());
			}
		} else {
			talkToTempleGuard(vm);
		}
		break;
	case kTempleBat:
		visitTempleGuard(vm);
		vm.say(27, 20);
		for (uint i = 0; i < 7; ++i)
			vm.say(28, i);
		vm.wait(160);
		vm._musics[kCharacterMusic].fadeOut(1500);
		vm.say(28, 7);
		vm.playMusic(kMovieMusic, 14, kMusicVolume);
		vm.playMovie("VC08");
		vm.playTheme(4, kMusicVolume, 0, 0, kCharacterMusic);
		flags[kTookStaff303] = 1;
		vm.say(28, 10);
		vm.say(28, 11);
		vm.say(28, 12);
		vm.removeItem(kTempleBat);
		vm.take(kStaff, 13, 0);
		leaveTempleGuard(vm, false);
		break;
	case kBookOfTheDead:
		if (flags[kShownBook303]) {
			vm.say(31, 2);
		} else {
			visitTempleGuard(vm);
			vm.say(27, 20);
			vm.say(31, 0);
			vm.say(27, 31);
			vm.say(31, 1);
			flags[kShownBook303] = 1;
			updateRoom(vm);
			leaveTempleGuard(vm);
		}
		break;
	case kCoin:
		vm.say(29, 0);
		break;
	case kStaff:
		vm.say(30, 0);
		break;
	case kMagicWand:
		vm.say(32, 0);
		break;
	case kTopHat:
		vm.say(33, 0);
		break;
	case kDagger:
		vm.say(34, 0);
		break;
	case kRemoteControl:
		vm.say(35, 0);
		break;
	default:
		break;
	}
}

void Scene303::talkToTempleGuard(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	visitTempleGuard(vm);
	if (!flags[kTalkedToGuard303]) {
		for (uint i = 0; i < 15; ++i) {
			if (i == 6)
				vm.wait(160);
			vm.say(27, i);
		}
		flags[kTalkedToGuard303] = 1;
		updateRoom(vm);
	} else if (flags[kTalkedToGuard303] == 1 && !flags[kTookStaff303]) {
		for (uint i = 20; i < 24; ++i)
			vm.say(27, i);
		flags[kTalkedToGuard303] = 2;
	} else {
		static const byte warnings[] = {31, 32, 1, 20, 22}, answers[] = {7, 9, 11, 23};
		vm.say(27, warnings[vm._random.getRandomNumber(ARRAYSIZE(warnings) - 1)]);
		vm.say(27, flags[kTookStaff303] ? 34 + vm._random.getRandomNumber(2) :
			answers[vm._random.getRandomNumber(ARRAYSIZE(answers) - 1)]);
	}
	leaveTempleGuard(vm);
}

void Scene303::visitTempleGuard(NextBigThingEngine &vm) {
	vm._sceneValues[kGuardCalled] = 1;
	vm.animate(kGoToGuardChunk, 2, 7);
	vm.playStep(0.49f);
	vm.animate(kGoToGuardChunk, 8, 14);
	vm.playStep(0.5f);
	vm.animate(kGoToGuardChunk, 15, 19);
	vm.playStep(0.5f);
	vm.animate(kGoToGuardChunk, 20, 21);
	vm._actors[kTempleGuard].set(7);
	vm.animate(kTalkToGuardChunk, 16, 20);
	vm.playStep(0.57f);
	vm.animate(kTalkToGuardChunk, 21, 25);
	vm.playStep(0.57f);
	vm.animate(kTalkToGuardChunk, 26, 31);
	vm.playStep(0.57f);
	vm.animate(kTalkToGuardChunk, 32, 33);
	vm.hold(kTalkToGuardChunk, 33);
	vm.waitForActor(kTempleGuard, 8);
	vm._sceneValues[kCloseUp] = 1;
	vm._camera.x = 0;
	vm._musics[kTempleMusic].leave();
	vm.playTheme(4, kMusicVolume, 0, 0, kCharacterMusic);
	vm._noises[0].stop();
}

void Scene303::leaveTempleGuard(NextBigThingEngine &vm, bool walksBack) {
	vm.placePlayer(vm._room.hotspots[kGuardSpot].walkPoint, 5);
	vm._sceneValues[kCloseUp] = 0;
	vm.resumeMusic(kTempleMusic, kMusicVolume);
	vm._musics[kCharacterMusic].fadeOut(1000);
	if (!vm._state.flags[kTookBookOfTheDead303])
		vm.playNoise(0, 11, kNoiseVolume);
	if (walksBack) {
		vm.animate(kTalkToGuardChunk, 35, 42);
		vm.playStep(0.57f);
		vm.animate(kTalkToGuardChunk, 43, 48);
		vm.playStep(0.57f);
		vm.animate(kTalkToGuardChunk, 49, 53);
		vm.playStep(0.57f);
		vm.animate(kTalkToGuardChunk, 54, 55);
	}
	vm._actors[kTempleGuard].set(9);
	vm.animate(kGoToGuardChunk, 24, 29);
	vm.playStep(0.49f);
	vm.animate(kGoToGuardChunk, 30, 35);
	vm.playStep(0.49f);
	vm.animate(kGoToGuardChunk, 36, 40);
	vm.playStep(0.48f);
	vm.animate(kGoToGuardChunk, 41, 42);
	vm._sceneValues[kGuardCalled] = 0;
}

void Scene303::startRoomSound(NextBigThingEngine &vm) const {
	if (!vm._state.flags[kTookBookOfTheDead303])
		vm.playNoise(0, 11, kNoiseVolume);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
