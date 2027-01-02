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
	kMexicanChunk = 4, kNearRobotChunk, kFarRobotChunk, kCharangoteChunk, kTakeCharangoteChunk, kCallTobbyChunk = 11, kTobbyChunk,
	kBreakClawChunk, kClawChunk
};
enum { kPierSpot = 2, kTobbySpot = 5, kCharangoteSpot, kElChupacabrasSpot, kDoorSpot, kMansionSpot };
enum { kMexicanFrame, kTobbyCalled };
// The two robots work in front of the mansion.
enum { kFarRobot, kNearRobot, kTobby };

class Scene202 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point, byte zone) const override { return cover != 10 || zone == 26; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playDayNoises(); }
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override { vm.keepMusic(kDayMusic, 16, kMusicVolume, elapsed); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void setRobot(NextBigThingEngine &vm, uint number, byte state);
	static void advanceRobotByDay(NextBigThingEngine &vm, uint number);
	static void advanceTobby(NextBigThingEngine &vm);
	static void tobbyAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void elChupacabrasAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void doorAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void frontAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void lookAtClaw(NextBigThingEngine &vm);
	static void callTobby(NextBigThingEngine &vm);
	static void pullClaw(NextBigThingEngine &vm);
	static void leaveTobby(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 0, 1078, 3, 2, 107, 1075, 3}, {2, 2918, 1079, 7, 2, 2635, 1022, 7}, {3, 2887, 837, 5, 2, 2732, 880, 5}
};

static const Exit kExits[] = {{1, kParkingLotByDay, 1}, {4, kBackyard, 1}};

static const Scene202 kMansionByDayScene;

const Room kScene202 = {
	kMansionByDay, 1, {}, {9, 10}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kMansionByDayScene
};

void Scene202::init(NextBigThingEngine &vm) const {
	static const AnimationState robotStates[] = {
		{0, 0, 9}, {1, 3, 2}, {4, 4, 3}, {3, 1, 0}, {9, 9, 0}, {11, 13, 6}, {14, 14, 7}, {19, 21, 0}, {23, 38, 0},
		{40, 72, 0}
	};
	// Tobby is away, until Dan calls it.
	static const AnimationState tobbyStates[] = {{0, 0, 0}, {1, 50, 2}, {51, 51, 2}, {52, 59, 3}, {60, 95, 0}};
	static const byte closed[] = {1, 2, 17, 18, 19, 20, 21, 22, 26};
	for (byte zone : closed)
		vm._map.change(RoomMap::kZone, zone, 0);
	for (uint i = kFarRobot; i <= kNearRobot; ++i) {
		vm._actors[i].setStates(robotStates);
		setRobot(vm, i, vm._random.getRandomNumber(8));
	}
	vm._actors[kTobby].setStates(tobbyStates);
	vm._actors[kTobby].set(0);
	vm._sceneValues[kMexicanFrame] = vm._random.getRandomNumber(35);
	updateRoom(vm);
}

void Scene202::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	if (flags[kUsedBeltWithTobby202] == 1)
		vm._room.hotspots[kTobbySpot].itemApproaches[kBelt] = RoomInfo::kTurn;
	if (flags[kTookSaltOrLemon202])
		vm._map.change(RoomMap::kHotspot, 6, 0);
	if (flags[kSeenDoor202] == 1 && !flags[kTookClaw202])
		vm._room.hotspots[kDoorSpot].nameVariant = 1;
	else
		vm._room.hotspots[kDoorSpot].nameVariant = 0;
	if (flags[kTookClaw202] == 1)
		vm._room.hotspots[kDoorSpot].itemApproaches[kBat] = RoomInfo::kTurn;
}

void Scene202::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	vm.drawAnimation(kMexicanChunk, vm._sceneValues[kMexicanFrame]);
	vm.drawAnimation(kFarRobotChunk, vm._actors[kFarRobot].frame());
	vm.drawAnimation(kCharangoteChunk, flags[kTookSaltOrLemon202] ? 0 : 1);
	vm.drawAnimation(kTobbyChunk, vm._actors[kTobby].frame());
	// Something else shows the claw while it breaks.
	if (!flags[kTookClaw202] && vm._companion != kClawChunk)
		vm.drawAnimation(kClawChunk, 49);
	vm.drawAnimation(kNearRobotChunk, vm._actors[kNearRobot].frame());
	vm.drawActor(false);
}

void Scene202::setRobot(NextBigThingEngine &vm, uint number, byte state) {
	Actor &robot = vm._actors[number];
	robot.set(state);
	if (state == 0 || state == 2 || state == 6)
		robot.pause(30 + vm._random.getRandomNumber(89));
}

void Scene202::advanceRobotByDay(NextBigThingEngine &vm, uint number) {
	Actor &robot = vm._actors[number];
	Effect &noise = vm._ownEffects[8 + number];
	const byte state = robot.state();
	const uint frame = robot.frame();
	// They are at the beginning of the road.
	const float volume = MAX(0.4f * (1 - vm._camera.x / 1000.0f), 0.0f);
	const float side = vm._camera.x > 500 ? 0 : (number == kFarRobot ? 0.5f : 0.6f) - vm._camera.x / 1000.0f;
	bool moves = false, stops = false;
	switch (state) {
	case 0: {
		if (robot.isPaused())
			return;
		const uint roll = vm._random.getRandomNumber(99);
		if (roll >= 60)
			return;
		setRobot(vm, number, roll < 20 ? 8 : roll < 40 ? 9 : roll < 50 ? 1 : 5);
		if (roll >= 20)
			vm.playEffect(noise, 40 + number, side, volume);
		return;
	}
	case 2:
	case 6:
		if (robot.isPaused())
			return;
		setRobot(vm, number, state + 1);
		vm.playEffect(noise, 40 + number, side, volume);
		return;
	case 8:
		if (frame == 23 || frame == 32)
			vm.playEffect(noise, 42, side, volume);
		break;
	case 9:
		moves = frame == 40 || frame == 45 || frame == 49 || frame == 55 || frame == 60 || frame == 63 || frame == 68;
		stops = frame == 44 || frame == 48 || frame == 53 || frame == 59 || frame == 62 || frame == 66 || robot.isAtEnd();
		break;
	default:
		stops = state != 4 && robot.isAtEnd();
		break;
	}
	if (moves)
		vm.playEffect(noise, 40 + number, side, volume);
	else if (stops)
		noise.stop();
	robot.advance();
	if (robot.state() != state)
		setRobot(vm, number, robot.state());
}

void Scene202::advanceTobby(NextBigThingEngine &vm) {
	Actor &tobby = vm._actors[kTobby];
	if (tobby.state() == 3) {
		// It listens until Dan goes back.
		if (!tobby.isAtEnd()) {
			tobby.advance();
		} else if (vm._sceneValues[kTobbyCalled]) {
			vm._sceneValues[kTobbyCalled] = 0;
			tobby.set(4);
		} else {
			tobby.setFrame(52);
		}
		return;
	}
	tobby.advance();
	if (tobby.state() != 4)
		return;
	static const struct {
		byte frame, sample;
		float side;
	} steps[] = {{65, 47, 0.34f}, {70, 48, 0.33f}, {75, 47, 0.32f}, {78, 48, 0.31f}, {82, 47, 0.31f}, {86, 48, 0.3f}, {90, 47, 0.31f}};
	for (const auto &step : steps) {
		if (step.frame == tobby.frame())
			vm.playEffect(step.sample, step.side, 0.5f);
	}
	if (tobby.frame() == 93)
		vm._ownEffects[7].fadeOut(1000);
}

void Scene202::advance(NextBigThingEngine &vm) const {
	advanceRobotByDay(vm, kFarRobot);
	advanceRobotByDay(vm, kNearRobot);
	advanceTobby(vm);
	// The mexican plays at the end of the road.
	int &frame = vm._sceneValues[kMexicanFrame];
	frame = (frame + 1) % 36;
	if (frame == 1 || frame == 19)
		vm.playEffect((frame == 1 ? 43 : 45) + vm._random.getRandomBit(), 1.8f - vm._camera.x / 1000.0f,
			0.35f * vm._camera.x / 1000.0f);
}

void Scene202::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kPierSpot:
		if (!flags[kVisitedRoom204] && flags[kChapter2Phase] > 0)
			vm.enter(kFlysShip, 1);
		else
			vm.enter(kPier, 1, vm._atOnce);
		break;
	case kTobbySpot:
		tobbyAction(vm, verb, item);
		break;
	case kCharangoteSpot:
		if (verb == kLook) {
			vm.say(15, 0);
		} else {
			vm.animate(kTakeCharangoteChunk, 1, 4);
			vm.playStep(0.7f, -1, true);
			vm.animate(kTakeCharangoteChunk, 5, 6);
			flags[kTookSaltOrLemon202] = 1;
			vm.take(kSaltOrLemon, 16, 0);
			updateRoom(vm);
		}
		break;
	case kElChupacabrasSpot:
		elChupacabrasAction(vm, verb, item);
		break;
	case kDoorSpot:
		doorAction(vm, verb, item);
		break;
	case kMansionSpot:
		frontAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene202::tobbyAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const uint roll = vm._random.getRandomNumber(99);
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kChapter2Phase] || !flags[kUsedLeafWithScale204]) {
				if (!flags[kUsedBeltWithTobby202]) {
					vm.say(5, vm._random.getRandomBit());
				} else if (!flags[kSeenTobby202]) {
					flags[kSeenTobby202] = 1;
					vm.say(5, 2);
				} else {
					vm.say(5, vm._random.getRandomNumber(2));
				}
			} else if (flags[kSeenTobby202] < 2) {
				flags[kSeenTobby202] = 2;
				vm.say(5, 3);
			} else {
				vm.say(5, 1 + vm._random.getRandomNumber(2));
			}
		} else {
			vm.say(6, 0);
			callTobby(vm);
			if (!flags[kUsedBeltWithTobby202]) {
				if (!flags[kUsedTobby202]) {
					vm.say(6, 1);
					vm.say(6, 2);
					vm.say(6, 3);
					leaveTobby(vm);
					vm.say(6, 4);
					++flags[kUsedTobby202];
				} else if (flags[kUsedTobby202] == 1) {
					vm.say(6, 5);
					vm.say(6, 3);
					leaveTobby(vm);
					++flags[kUsedTobby202];
				} else {
					vm.say(6, roll < 33 ? 1 : roll < 66 ? 2 : 5);
					vm.say(6, 3);
					leaveTobby(vm);
				}
			} else {
				if (flags[kUsedTobby202] < 3) {
					flags[kUsedTobby202] = 3;
					vm.say(6, 6);
				} else {
					vm.say(6, roll < 25 ? 1 : roll < 50 ? 2 : roll < 75 ? 5 : 6);
				}
				vm.say(6, 3);
				leaveTobby(vm);
			}
		}
		break;
	case kBelt:
		if (!flags[kChapter2Phase]) {
			if (!flags[kUsedBeltWithTobby202]) {
				flags[kUsedBeltWithTobby202] = 1;
				vm._held = 0;
				vm.say(6, 0);
				callTobby(vm);
				vm.say(7, 0);
				vm.animate(kCallTobbyChunk, 73, 82);
				vm._ownEffects[7].stop();
				vm._musics[kDayMusic].leave();
				vm.playMovie("VB04");
				vm.enter(kStoreroom, 3, vm._atOnce);
			} else {
				vm.say(7, 40);
			}
		} else {
			vm.say(7, 41 + vm._random.getRandomBit());
			if (flags[kUsedLeafWithScale204] != 1 || flags[kUsedBeltWithTobby202_2])
				return;
			flags[kUsedBeltWithTobby202_2] = 1;
			vm.say(7, 43);
		}
		break;
	case kHat:
		vm.say(8, 0);
		break;
	case kLizsRecorder:
		vm.inventoryLine(51, 0);
		break;
	case kClaw:
		vm.say(10, 0);
		break;
	case kLeaf:
		vm.say(11, 0);
		break;
	case kCamera:
		vm.say(12, 0);
		break;
	case kSoulExtractor:
		vm.say(13, 0);
		break;
	case kSaltAndLemon:
		vm.say(14, 0);
		break;
	default:
		break;
	}
}

void Scene202::elChupacabrasAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (flags[kSeenDoor202] == 1 && !flags[kTookClaw202]) {
				vm.say(17, 0);
			} else if (!flags[kTookSaltOrLemon202]) {
				vm.say(17, 1 + vm._random.getRandomBit());
			} else if (!flags[kSeenElChupacabras202]) {
				flags[kSeenElChupacabras202] = 1;
				vm.say(17, 3);
			} else {
				vm.say(17, 1 + vm._random.getRandomNumber(2));
			}
		} else {
			vm.say(18, vm._random.getRandomBit());
		}
		break;
	case kSaltOrLemon:
		vm.say(19, 0);
		break;
	case kSoulExtractor:
		vm.say(20, 0);
		break;
	case kLizsRecorder:
		vm.inventoryLine(51, 0);
		break;
	case kCamera:
		vm.say(23, 0);
		break;
	default:
		vm.say(21, 1);
		break;
	}
}

void Scene202::doorAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			lookAtClaw(vm);
		} else if (!flags[kTookClaw202]) {
			if (!flags[kSeenDoor202]) {
				lookAtClaw(vm);
				pullClaw(vm);
				vm.say(24, 3);
			} else {
				vm.walkToSpot(kDoorSpot);
				pullClaw(vm);
			}
			vm.say(25, 0);
		} else if (flags[kVisitedRoom204] == 1 && !flags[kUsedLeafWithScale204] && !flags[kUsedDoor202]) {
			flags[kUsedDoor202] = 1;
			vm.say(25, 3);
		} else if (flags[kUsedDoor202_2] < 2) {
			vm.say(25, ++flags[kUsedDoor202_2]);
		} else {
			vm.say(25, 1 + vm._random.getRandomBit());
		}
		break;
	case kBat:
		if (!flags[kTookClaw202]) {
			if (!flags[kSeenDoor202]) {
				lookAtClaw(vm);
				pullClaw(vm);
				vm.say(24, 3);
				vm.say(26, 0);
			} else {
				vm.say(26, 2);
				vm.walkToSpot(kDoorSpot);
			}
			vm.animate(kBreakClawChunk, 1, 8);
			vm.playStep(0.55f, 2);
			vm.animate(kBreakClawChunk, 9, 13);
			vm.playStep(0.55f, 2);
			vm.animate(kBreakClawChunk, 14, 17);
			vm.animate(kBreakClawChunk, 41, 44);
			vm.playMusic(kThemeMusic, 55, 1);
			vm.animate(kBreakClawChunk, 45, 48);
			vm.playEffect(52, 0.59f);
			vm.animate(kBreakClawChunk, 49, 49);
			vm.animate(kBreakClawChunk, 50, 61, kClawChunk);
			vm.playEffect(53, 0.58f);
			vm.animate(kBreakClawChunk, 62, 62, kClawChunk);
			// From now on the claw is not on the door any more.
			flags[kTookClaw202] = 1;
			vm.animate(kBreakClawChunk, 63, 65);
			vm.playEffect(54, 0.59f);
			vm.animate(kBreakClawChunk, 66, 71);
			vm.playEffect(52, 0.58f);
			vm.animate(kBreakClawChunk, 72, 94);
			vm.playStep(0.55f, 2);
			vm.animate(kBreakClawChunk, 95, 99);
			vm.playStep(0.55f, 1);
			vm.animate(kBreakClawChunk, 100, 104);
			vm.playStep(0.55f, 1, true);
			vm.animate(kBreakClawChunk, 105, 111);
			vm.take(kClaw, 26, 1);
			updateRoom(vm);
		} else {
			vm.say(26, 3);
		}
		break;
	case kClaw:
		vm.say(27, 0);
		break;
	default:
		break;
	}
}

void Scene202::frontAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const uint roll = vm._random.getRandomNumber(99);
	switch (item) {
	case kNoItem:
		switch (flags[kWentToMansion202]) {
		case 0:
			vm.say(28, 0);
			vm.wait(160);
			vm.say(28, 1);
			break;
		case 1:
			++flags[kWentToMansion202];
			vm.say(28, 2);
			break;
		default:
			vm.say(28, roll < 33 ? 0 : roll < 66 ? 2 : 3);
			break;
		}
		break;
	default:
		vm.say(29, vm.nextLine(kUsedBatWithMansion202, 2));
		break;
	}
}

void Scene202::lookAtClaw(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kTookClaw202]) {
		if (!flags[kSeenDoor202]) {
			vm.say(24, 0);
			vm.walkToSpot(kDoorSpot);
			vm.say(24, 1);
			vm.say(24, 2);
			flags[kSeenDoor202] = 1;
			updateRoom(vm);
		} else {
			vm.walkToSpot(kDoorSpot);
			vm.say(24, 3);
		}
	} else {
		vm.say(24, vm._random.getRandomBit() << 2);
	}
}

void Scene202::callTobby(NextBigThingEngine &vm) {
	vm.waitForActor(kTobby, 0);
	vm._sceneValues[kTobbyCalled] = 0;
	// Tobby comes out while Dan calls it.
	vm.animate(kCallTobbyChunk, 1, 1, kTobbyChunk);
	vm.playEffect(vm._ownEffects[7], 49, 0.34f, 0.0f, GameAudio::kLoop);
	vm._ownEffects[7].fadeTo(0.6f, 1000);
	vm.animate(kCallTobbyChunk, 2, 9, kTobbyChunk);
	vm.playStep(0.29f, -1, true);
	vm.animate(kCallTobbyChunk, 10, 13, kTobbyChunk);
	vm.playStep(0.29f);
	vm.animate(kCallTobbyChunk, 14, 18, kTobbyChunk);
	vm.playEffect(47, 0.34f, 0.5f);
	vm.animate(kCallTobbyChunk, 19, 21, kTobbyChunk);
	vm.playEffect(47, 0.32f, 0.5f);
	vm.animate(kCallTobbyChunk, 22, 24, kTobbyChunk);
	vm.playEffect(48, 0.31f, 0.5f);
	vm.animate(kCallTobbyChunk, 25, 26, kTobbyChunk);
	vm.playEffect(47, 0.31f, 0.5f);
	vm.animate(kCallTobbyChunk, 27, 30, kTobbyChunk);
	vm.playEffect(48, 0.3f, 0.5f);
	vm.animate(kCallTobbyChunk, 31, 31, kTobbyChunk);
	vm.playEffect(47, 0.31f, 0.5f);
	vm.animate(kCallTobbyChunk, 32, 34, kTobbyChunk);
	vm.playEffect(50, 0.34f, 0.5f);
	vm.animate(kCallTobbyChunk, 35, 51, kTobbyChunk);
	vm._actors[kTobby].set(3);
	vm.animate(kCallTobbyChunk, 52, 53);
	vm.hold(kCallTobbyChunk, 53, -1, true);
}

void Scene202::pullClaw(NextBigThingEngine &vm) {
	vm.animate(kBreakClawChunk, 1, 8);
	vm.playStep(0.55f, 2);
	vm.animate(kBreakClawChunk, 9, 13);
	vm.playStep(0.55f, 2);
	vm.animate(kBreakClawChunk, 14, 22);
	vm.playEffect(51, 0.59f, 0.8f);
	vm.animate(kBreakClawChunk, 23, 38);
	vm.animate(kBreakClawChunk, 16, 13);
	vm.playStep(0.55f, 2);
	vm.animate(kBreakClawChunk, 12, 8);
	vm.playStep(0.55f, 1);
	vm.animate(kBreakClawChunk, 7, 2);
	vm.playStep(0.55f, 1, true);
	vm.animate(kBreakClawChunk, 1, 0);
}

void Scene202::leaveTobby(NextBigThingEngine &vm) {
	vm._sceneValues[kTobbyCalled] = 1;
	vm.animate(kCallTobbyChunk, 15, 5);
	vm.playStep(0.29f, -1, true);
	vm.animate(kCallTobbyChunk, 4, 0);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
