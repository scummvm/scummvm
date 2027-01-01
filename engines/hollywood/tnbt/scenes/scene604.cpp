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
	kMachineChunk = 5, kMachineShadowChunk, kPressButtonsChunk, kStudioDoorChunk, kGoThroughStudioDoorChunk,
	kForceMachineChunk, kFilmRoomDoorChunk, kKeyholeChunk, kAtFilmRoomChunk, kFitzAtDoorChunk, kGoToOfficeChunk,
	kOfficeDoorChunk, kFitzGoesToOfficeChunk, kPosterChunk = 19
};
enum {
	kMachineSpot = 1, kStudioSpot, kOfficeSpot, kFilmRoomSpot, kPosterSpot, kZombieSpot, kOtherZombieSpot, kNearPosterSpot,
	kLastPosterSpot = 11
};
enum { kPosterIsNear };
enum { kMachine, kOfficeDoor, kFilmRoomDoor, kFitz };
// The vending machine is the door of an elevator.
enum { kMachineIsClosed, kMachineOpens, kMachineIsOpen, kMachineCloses };
enum { kOfficeIsClosed, kOfficeDoorSwings };
enum { kFilmRoomIsClosed, kFilmRoomOpens, kFilmRoomIsOpen, kFilmRoomCloses, kFilmRoomExplodes, kFilmRoomIsBroken };
enum { kFitzIsInside, kFitzComesToDoor, kFitzIsAtDoor, kFitzGoesBack, kFitzGoesToOffice };
// Frames of Dan in front of the film room, where he can talk.
enum { kDanPeeps = 50, kDanTalksToFitz = 76, kDanHasNote = 105, kDanLiftsBat = 148 };
enum { kFitzSpeaker = 5 };

static const uint kPanTime = 800;

class Scene604 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void machineAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void pushMachine(NextBigThingEngine &vm);
	static void pressButtons(NextBigThingEngine &vm, uint way);
	static void dialCode(NextBigThingEngine &vm);
	static void goDownToLaboratory(NextBigThingEngine &vm);
	static void enterElevator(NextBigThingEngine &vm);
	static void hearFromFar(NextBigThingEngine &vm, bool fromRight);
	static void filmRoomAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void peepIntoFilmRoom(NextBigThingEngine &vm);
	static void leaveKeyhole(NextBigThingEngine &vm);
	static void knock(NextBigThingEngine &vm);
	static void tryFilmRoomDoor(NextBigThingEngine &vm);
	static void blowUpDoor(NextBigThingEngine &vm);
	static void sayBehindDoor(NextBigThingEngine &vm, uint row, uint variant);
	static void talkAtDoor(NextBigThingEngine &vm);
	static void setUpDoorDialogue(NextBigThingEngine &vm);
	static void doorReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 2170, 270, 5, 0, 2037, 378, 5}, {2, 314, 582, 3, 0, 314, 582, 3}, {3, 659, 353, 4, 7, 658, 367, 4}
};

static const Scene604 kCorridorScene;

const Room kScene604 = {
	kCorridor, 0, {314, 0, 2272, 0}, {4}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kCorridorScene
};

void Scene604::init(NextBigThingEngine &vm) const {
	static const AnimationState machineStates[] = {{0, 0, 0}, {0, 24, 2}, {24, 24, 2}, {24, 1, 0}};
	static const AnimationState officeStates[] = {{0, 0, 0}, {1, 42, 0}};
	static const AnimationState filmRoomStates[] = {{0, 0, 0}, {1, 2, 2}, {2, 2, 2}, {1, 0, 0}, {3, 5, 5}, {5, 5, 5}};
	static const AnimationState fitzStates[] = {{0, 0, 0}, {1, 7, 2}, {8, 8, 2}, {7, 1, 0}, {0, 25, 0}};
	vm._actors[kMachine].setStates(machineStates);
	vm._actors[kOfficeDoor].setStates(officeStates);
	vm._actors[kFilmRoomDoor].setStates(filmRoomStates);
	vm._actors[kFitz].setStates(fitzStates);
	if (vm._state.flags[kTookSteamGun604])
		vm._actors[kFilmRoomDoor].set(kFilmRoomIsBroken);
	vm._map.change(RoomMap::kZone, 6, 0);
	vm._room.hotspots[kOtherZombieSpot].name = kZombieSpot;
	for (uint spot = kNearPosterSpot; spot <= kLastPosterSpot; ++spot)
		vm._room.hotspots[spot].name = kPosterSpot;
	updateRoom(vm);
}

void Scene604::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool lastPart = flags[kChapter6Phase600] == 3;
	RoomInfo::Hotspot &machine = vm._room.hotspots[kMachineSpot], &studio = vm._room.hotspots[kStudioSpot];
	RoomInfo::Hotspot &office = vm._room.hotspots[kOfficeSpot], &filmRoom = vm._room.hotspots[kFilmRoomSpot];
	// In the last part Dan does not go back to the studio, and before it he does not go to the office.
	studio.leavesAtOnce = !lastPart;
	studio.approaches[kGo] = lastPart ? RoomInfo::kTurn : RoomInfo::kWalk;
	studio.nameVariant = flags[kVisitedRoom607];
	office.leavesAtOnce = lastPart && flags[kWentToOffice604];
	office.approaches[kGo] = lastPart ? RoomInfo::kWalk : RoomInfo::kTurn;

	if (flags[kUsedNoteWithHiddenElevator604]) {
		const bool goes = flags[lastPart ? kVisitedRoom605 : kConvincedFitz604];
		machine.verbs = 6;
		machine.verb = kGo;
		machine.leavesAtOnce = goes;
		machine.approaches[kGo] = goes ? RoomInfo::kWalk : RoomInfo::kTurn;
	}
	if (flags[kUsedNoteWithHiddenElevator604] || flags[kUsedRoboticBatWithHiddenElevator604])
		machine.itemApproaches.erase(kRoboticBat);
	// He pushes it from a side, and presses its buttons from the other one.
	const bool presses = flags[kPressesButtons604] || flags[kUsedNoteWithHiddenElevator604];
	machine.walkPoint = presses ? Common::Point(2124, 362) : Common::Point(2272, 359);
	machine.facing = presses ? 1 : 7;

	filmRoom.verbs = flags[kSeenDoor604] && !flags[kTookSteamGun604] ? 1 : 4;
	if (flags[kKnockedOnDoor604]) {
		filmRoom.approaches[kLook] = RoomInfo::kTurn;
		filmRoom.nameVariant = 1;
	}
	if (!lastPart || flags[kUsedTeaBagWithDoor604])
		filmRoom.itemApproaches.erase(kRoboticBat);
}

void Scene604::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte &visited = vm._state.flags[kVisitedRoom604];
	const RoomInfo::Hotspot &studio = vm._room.hotspots[kStudioSpot];
	if (way == 1) {
		atOnce = atOnce && visited;
		vm._actors[kMachine].set(atOnce ? kMachineCloses : kMachineIsOpen);
		vm.comeIn(1, atOnce);
		vm._actors[kMachine].set(kMachineCloses);
		if (!visited) {
			vm.turnPlayer(1);
			vm.say(0, 0);
			visited = 1;
		}
	} else if (way == 2) {
		const bool alone = visited != 1 || vm._state.flags[kChapter6Phase600] != 3;
		if (!alone)
			vm._actors[kFitz].set(kFitzGoesToOffice);
		if (!alone || !atOnce) {
			vm.animate(kGoThroughStudioDoorChunk, 19, 22);
			vm.playEffect(62, 0.15f);
			vm.animate(kGoThroughStudioDoorChunk, 23, 24);
			vm.playStep(0.15f);
			vm.animate(kGoThroughStudioDoorChunk, 25, 28);
		}
		if (!alone) {
			// Dan sees who goes into the office.
			vm.hold(kGoThroughStudioDoorChunk, 28);
			vm.waitForActor(kFitz, kFitzIsInside);
			vm.waitForActor(kOfficeDoor, kOfficeIsClosed);
			vm._animation = -1;
		}
		vm.placePlayer(studio.walkPoint, 3);
		if (!alone) {
			vm.say(0, 10);
			vm.walkToSpot(kFilmRoomSpot);
			peepIntoFilmRoom(vm);
			vm.say(0, 11);
			leaveKeyhole(vm);
			tryFilmRoomDoor(vm);
			vm.say(0, 12);
			visited = 2;
		}
	} else {
		// The door swings behind him.
		vm._actors[kOfficeDoor].set(kOfficeDoorSwings);
		vm._actors[kOfficeDoor].setFrame(24);
		vm.comeIn(3, false);
	}
}

void Scene604::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const Actor &machine = vm._actors[kMachine], &fitz = vm._actors[kFitz];
	const bool goesThroughDoor = vm._animation == kGoThroughStudioDoorChunk && vm._frame > 5 && vm._frame < 25;
	vm.drawAnimation(kMachineShadowChunk, machine.frame());
	vm.drawAnimation(kStudioDoorChunk, goesThroughDoor ? vm._frame - 5 : 0);
	vm.drawAnimation(kFilmRoomDoorChunk, vm._actors[kFilmRoomDoor].frame());
	vm.drawAnimation(kOfficeDoorChunk, vm._actors[kOfficeDoor].frame());
	vm.drawAnimation(kMachineChunk, machine.frame());
	if (flags[kUsedTeaBagWithDoor604] && !flags[kTookSteamGun604])
		vm.drawAnimation(kKeyholeChunk, 0);
	if (fitz.state() == kFitzGoesToOffice)
		vm.drawAnimation(kFitzGoesToOfficeChunk, fitz.frame());
	else
		vm.drawAnimation(kFitzAtDoorChunk,
			fitz.frame() + (fitz.state() == kFitzIsAtDoor ? vm.face(vm._speaking && vm._speaker == kFitzSpeaker) : 0));
	vm.drawActor(false);
	if (vm._sceneValues[kPosterIsNear])
		vm.drawAnimation(kPosterChunk, 0, 255, vm._camera);
}

void Scene604::advance(NextBigThingEngine &vm) const {
	static const struct {
		byte actor, state, frame, sample;
		float side, volume;
	} noises[] = {
		{kMachine, kMachineOpens, 1, 58, 0.72f, 1}, {kMachine, kMachineCloses, 23, 58, 0.7f, 1},
		{kOfficeDoor, kOfficeDoorSwings, 25, 72, 0.3f, 1}, {kOfficeDoor, kOfficeDoorSwings, 34, 73, 0.3f, 0.5f},
		{kOfficeDoor, kOfficeDoorSwings, 39, 72, 0.3f, 1}, {kOfficeDoor, kOfficeDoorSwings, 42, 74, 0.3f, 1}
	};
	// He goes away: one hears him less and less.
	static const struct {
		byte frame, surface;
		float volume;
	} steps[] = {{1, 2, 1}, {7, 2, 0.8f}, {13, 0, 0.6f}, {20, 0, 0.4f}, {25, 0, 0.2f}};
	Actor &fitz = vm._actors[kFitz];
	fitz.advance();
	if (fitz.state() == kFitzComesToDoor && fitz.frame() == 4)
		vm.playStep(0.29f);
	if (fitz.state() == kFitzGoesToOffice) {
		if (fitz.frame() == 6) {
			vm._actors[kOfficeDoor].set(kOfficeDoorSwings);
			vm.playEffect(71, 0.3f);
		}
		for (const auto &step : steps) {
			if (step.frame == fitz.frame())
				vm.playStep(0.3f, step.surface, false, step.volume);
		}
	}
	for (uint i = kMachine; i <= kFilmRoomDoor; ++i)
		vm._actors[i].advance();
	for (const auto &noise : noises) {
		if (vm._actors[noise.actor].state() == noise.state && vm._actors[noise.actor].frame() == noise.frame)
			vm.playEffect(noise.sample, noise.side, noise.volume);
	}
}

void Scene604::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool lastPart = flags[kChapter6Phase600] == 3;
	switch (spot) {
	case kMachineSpot:
		machineAction(vm, verb, item);
		break;
	case kStudioSpot:
		if (lastPart) {
			vm.say(6, vm.nextLine(kWentToStudio604, 3));
			break;
		}
		if (!vm._atOnce) {
			vm.animate(kGoThroughStudioDoorChunk, 1, 4);
			vm.playStep(0.15f);
			vm.animate(kGoThroughStudioDoorChunk, 5, 5);
			vm.playEffect(61, 0.15f);
			vm.animate(kGoThroughStudioDoorChunk, 6, 11);
			vm.playStep(0.15f);
			vm.animate(kGoThroughStudioDoorChunk, 12, 17);
		}
		vm.enter(kStudio, 1, vm._atOnce);
		break;
	case kOfficeSpot:
		if (!lastPart) {
			vm.say(7, vm.nextLine(kUsedOfficeDoor604, 3));
			break;
		}
		if (!flags[kWentToOffice604]) {
			vm.say(7, 3);
			flags[kWentToOffice604] = 1;
			vm._atOnce = false;
		}
		if (!vm._atOnce) {
			vm.animate(kGoToOfficeChunk, 1, 3);
			vm.playStep(0.23f, 2);
			vm.animate(kGoToOfficeChunk, 4, 5);
			vm._actors[kOfficeDoor].set(kOfficeDoorSwings);
			vm.playEffect(71, 0.22f);
			vm.animate(kGoToOfficeChunk, 6, 12);
			vm.playStep(0.22f, 0);
			vm.animate(kGoToOfficeChunk, 13, 18);
			vm.playStep(0.22f, 0);
			vm.animate(kGoToOfficeChunk, 19, 19);
		}
		vm.enter(kProducersOffice, 0, vm._atOnce);
		break;
	case kFilmRoomSpot:
		filmRoomAction(vm, verb, item);
		break;
	case kZombieSpot:
	case kOtherZombieSpot:
		if (item == kRoboticBat)
			vm.say(17, 0);
		else if (item == kBracelet)
			vm.say(18, 0);
		else if (verb == kLook)
			vm.say(15, vm.nextLine(kSeenZombie604, 3));
		else
			vm.say(16, vm.nextLine(kUsedZombie604, 2));
		break;
	default:
		if (item) {
			vm.say(14, 0);
		} else if (verb == kLook) {
			// This one is seen from near.
			vm._sceneValues[kPosterIsNear] = spot == kNearPosterSpot;
			vm.say(12, vm.nextLine(kSeenPoster604, 7));
			vm._sceneValues[kPosterIsNear] = 0;
		} else {
			// Two of the lines are for every chapter.
			byte &used = flags[kUsedPoster604];
			const uint line = used < 5 ? used++ : vm._random.getRandomNumber(6);
			if (line < 5)
				vm.say(13, line);
			else
				vm.speak(TextStore::textId(0, line == 5 ? 52 : 56, 0));
		}
		break;
	}
}

void Scene604::machineAction(NextBigThingEngine &vm, Verb verb, byte item) {
	// The lines that tell how many times the elevator has won.
	static const byte scores[] = {1, 2, 4};
	byte *flags = vm._state.flags;
	byte &used = flags[kUsedHiddenElevator604], &presses = flags[kPressesButtons604];
	const bool usedBat = flags[kUsedRoboticBatWithHiddenElevator604];
	vm._held = 0;
	if (item == kRoboticBat) {
		vm.say(4, 1);
		vm.walkTo(2272, 359, 7);
		vm.animate(kForceMachineChunk, 59, 67);
		vm.playEffect(57, 0.7f);
		vm.animate(kForceMachineChunk, 68, 105);
		vm.say(4, 2);
		vm.say(2, scores[used]);
		hearFromFar(vm, false);
		flags[kUsedRoboticBatWithHiddenElevator604] = 1;
		updateRoom(vm);
		vm.say(2, 5);
	} else if (item == kNote && !flags[kUsedNoteWithHiddenElevator604]) {
		vm.walkTo(2124, 362, 1);
		dialCode(vm);
	} else if (item == kNote || verb == kGo) {
		if (item)
			vm.walkTo(2124, 362, 1);
		goDownToLaboratory(vm);
	} else if (verb == kLook) {
		vm.say(1, vm.nextLine(kSeenHiddenElevator604, 2));
	} else {
		// The first time he pushes it, the second one he presses its buttons, and then he does one of the two.
		if (used == 1 || (used && presses))
			pressButtons(vm, used == 1 ? 0 : vm._random.getRandomBit());
		else
			pushMachine(vm);
		if (used == 2) {
			vm.say(2, 5);
		} else {
			vm.say(2, used ? 3 : 0);
			vm.say(2, scores[used + usedBat]);
			++used;
		}
		presses = used == 1 || vm._random.getRandomBit();
		updateRoom(vm);
	}
}

void Scene604::pushMachine(NextBigThingEngine &vm) {
	vm.animate(kForceMachineChunk, 1, 9);
	vm.playStep(0.78f);
	vm.animate(kForceMachineChunk, 10, 12);
	vm.playEffect(55, 0.6f);
	vm.animate(kForceMachineChunk, 13, 29);
	vm.playStep(0.8f);
	vm.animate(kForceMachineChunk, 30, 32);
	vm.playEffect(56, 0.6f);
	vm.animate(kForceMachineChunk, 33, 43);
	vm.playStep(0.78f);
	vm.animate(kForceMachineChunk, 44, 51);
	vm.playStep(0.78f);
	vm.animate(kForceMachineChunk, 52, 57);
}

void Scene604::pressButtons(NextBigThingEngine &vm, uint way) {
	// There are three ways, and four buttons in each of them.
	static const byte buttons[] = {7, 9, 14, 17, 21};
	const uint start = 23 * way;
	uint last = 1;
	for (uint button : buttons) {
		vm.animate(kPressButtonsChunk, start + last + 1, start + button);
		if (button < 21)
			vm.playEffect(51 + vm._random.getRandomNumber(3), 0.7f, 0.3f);
		last = button;
	}
}

void Scene604::dialCode(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	const byte used = flags[kUsedHiddenElevator604];
	vm.say(5, 0);
	pressButtons(vm, 2);
	vm._actors[kMachine].set(kMachineOpens);
	vm.waitForActor(kMachine, kMachineIsOpen);
	if (used || flags[kUsedRoboticBatWithHiddenElevator604]) {
		vm.say(5, 2 + used);
		vm.say(5, 6);
	} else {
		vm.say(5, 1);
		vm.say(5, 5);
	}
	flags[kUsedNoteWithHiddenElevator604] = 1;
	updateRoom(vm);
	if (flags[kChapter6Phase600] == 1 && !flags[kConvincedFitz604]) {
		vm._actors[kMachine].set(kMachineCloses);
		vm.say(5, 7);
	} else {
		enterElevator(vm);
	}
}

void Scene604::goDownToLaboratory(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool lastPart = flags[kChapter6Phase600] == 3;
	if (!flags[lastPart ? kVisitedRoom605 : kConvincedFitz604]) {
		vm.say(3, lastPart);
	} else if (vm._atOnce) {
		vm.enter(kLaboratory, 4, true);
	} else {
		pressButtons(vm, 2);
		vm._actors[kMachine].set(kMachineOpens);
		vm.waitForActor(kMachine, kMachineIsOpen);
		enterElevator(vm);
	}
}

void Scene604::enterElevator(NextBigThingEngine &vm) {
	vm.walkTo(2170, 270, 1);
	vm._actors[kMachine].set(kMachineCloses);
	vm.wait(400);
	vm.enter(kLaboratory, 4);
}

void Scene604::hearFromFar(NextBigThingEngine &vm, bool fromRight) {
	// One sees the other end of the corridor, and hears Dan who beats something here.
	const Common::Point corner = vm._camera;
	vm.panCamera(Common::Point(fromRight ? vm._room.scrolling.right : vm._room.scrolling.left, corner.y), kPanTime);
	vm.playEffect(50, fromRight ? 0.05f : 0.95f);
	vm.wait(fromRight ? 3200 : 3400);
	vm.panCamera(corner, kPanTime);
}

void Scene604::filmRoomAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool closed = flags[kChapter6Phase600] == 3, hasBag = flags[kUsedTeaBagWithDoor604];
	switch (item) {
	case kNoItem:
		if (!closed && verb == kUse) {
			knock(vm);
			sayBehindDoor(vm, 10, 0);
			talkAtDoor(vm);
		} else if (verb == kUse) {
			if (!hasBag)
				tryFilmRoomDoor(vm);
			vm.say(10, 1 + hasBag);
		} else if (verb == kGo && flags[kSeenDoor604]) {
			vm.turnPlayer(vm.facingSpot(kFilmRoomSpot));
			vm.say(9, 0);
		} else if (!flags[kKnockedOnDoor604]) {
			peepIntoFilmRoom(vm);
			vm.say(8, 0);
			vm.wait(160);
			vm.say(8, 1 + (flags[kVisitedRoom607] > 0));
			vm.wait(160);
			vm.say(8, 3);
			leaveKeyhole(vm);
			knock(vm);
			sayBehindDoor(vm, 8, 4);
			sayBehindDoor(vm, 8, 5);
			talkAtDoor(vm);
		} else if (!closed) {
			vm.say(8, 20);
		} else if (!hasBag) {
			vm.say(8, 21 + vm.nextLine(kSeenLockedDoor604, 2));
		} else {
			vm.say(8, 23 + flags[kTookSteamGun604]);
		}
		break;
	case kRoboticBat:
		if (flags[kUsedRoboticBatWithDoor604]) {
			vm.say(11, 3);
			break;
		}
		vm._held = 0;
		vm.say(11, 0);
		vm.animate(kAtFilmRoomChunk, 109, 117);
		vm.playEffect(67, 0.4f);
		vm.animate(kAtFilmRoomChunk, 118, 123);
		vm.playEffect(68, 0.4f);
		vm.animate(kAtFilmRoomChunk, 124, 147);
		vm.hold(kAtFilmRoomChunk, kDanLiftsBat, -1, true);
		vm.say(11, 1);
		hearFromFar(vm, true);
		vm._animation = -1;
		vm.say(11, 2);
		flags[kUsedRoboticBatWithDoor604] = 1;
		break;
	case kTeaBag:
		vm._held = 0;
		if (!flags[kFilledTeaBag603]) {
			vm.say(19, 0);
			return;
		}
		vm.say(19, 1);
		vm.walkToSpot(kFilmRoomSpot);
		vm.removeItem(kTeaBag);
		vm.animate(kAtFilmRoomChunk, 170, 177);
		vm.playStep(0.4f);
		vm.animate(kAtFilmRoomChunk, 178, 190);
		flags[kUsedTeaBagWithDoor604] = 1;
		vm.animate(kAtFilmRoomChunk, 191, 199);
		vm.playStep(0.4f);
		vm.animate(kAtFilmRoomChunk, 200, 203);
		updateRoom(vm);
		vm.say(19, 2);
		return;
	case kPipe:
		if (!hasBag)
			vm.say(20, 0);
		else if (flags[kTookSteamGun604])
			vm.speak(TextStore::textId(0, 52, 1));
		else
			blowUpDoor(vm);
		return;
	default:
		return;
	}
	flags[kSeenDoor604] = 1;
	updateRoom(vm);
}

void Scene604::peepIntoFilmRoom(NextBigThingEngine &vm) {
	vm.animate(kAtFilmRoomChunk, 44, 47);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 48, 49);
	vm.hold(kAtFilmRoomChunk, kDanPeeps, -1, true);
}

void Scene604::leaveKeyhole(NextBigThingEngine &vm) {
	vm.animate(kAtFilmRoomChunk, 49, 44);
	vm.playStep(0.4f);
}

void Scene604::knock(NextBigThingEngine &vm) {
	vm.animate(kAtFilmRoomChunk, 28, 31);
	vm.playEffect(65, 0.4f);
	vm.animate(kAtFilmRoomChunk, 32, 41);
}

void Scene604::tryFilmRoomDoor(NextBigThingEngine &vm) {
	vm.animate(kAtFilmRoomChunk, 1, 6);
	vm.playEffect(66, 0.4f);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 7, 25);
	vm.playStep(0.4f);
}

void Scene604::blowUpDoor(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	Effect &fuse = vm._ownEffects[9];
	vm.say(20, 1);
	vm.walkToSpot(kFilmRoomSpot);
	vm.animate(kAtFilmRoomChunk, 206, 213);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 214, 232);
	vm.playEffect(fuse, 70, 0.4f, 1, GameAudio::kLoop);
	vm.animate(kAtFilmRoomChunk, 233, 237);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 238, 242);
	vm.hold(kAtFilmRoomChunk, 243);
	fuse.stop();
	vm.playEffect(69, 0.4f);
	vm._actors[kFilmRoomDoor].set(kFilmRoomExplodes);
	vm.waitForActor(kFilmRoomDoor, kFilmRoomIsBroken);
	flags[kTookSteamGun604] = 1;
	updateRoom(vm);
	vm.animate(kAtFilmRoomChunk, 245, 249);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 250, 251);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 252, 254);
	vm.say(20, 2);
	vm.say(20, 3);
	vm.take(kSteamGun, 20, 4);
	vm.placePlayer(vm._room.hotspots[kFilmRoomSpot].walkPoint, 5);
}

void Scene604::sayBehindDoor(NextBigThingEngine &vm, uint row, uint variant) {
	vm._muffled = true;
	vm.say(row, variant);
	vm._muffled = false;
}

void Scene604::talkAtDoor(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	byte &convinced = flags[kConvincedFitz604];
	vm._actors[kFilmRoomDoor].set(kFilmRoomOpens);
	vm.waitForActor(kFilmRoomDoor, kFilmRoomIsOpen);
	vm._actors[kFitz].set(kFitzComesToDoor);
	vm.animate(kAtFilmRoomChunk, 70, 70);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 71, 71);
	vm.playEffect(61, 0.4f);
	vm.animate(kAtFilmRoomChunk, 72, 74);
	vm.playStep(0.4f);
	vm.animate(kAtFilmRoomChunk, 75, 75);
	vm.hold(kAtFilmRoomChunk, kDanTalksToFitz, -1, true);
	vm.waitForActor(kFitz, kFitzIsAtDoor);
	if (flags[kMetFitz604]) {
		vm.say(91, 5);
	} else {
		for (uint i = 0; i < 4; ++i) {
			vm.say(91, i);
			vm.say(90, i);
		}
		vm.say(91, 4);
		flags[kMetFitz604] = 1;
	}

	setUpDoorDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 24);
			vm.say(93, 24);
			break;
		}
		doorReply(vm, menu, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;

	if (convinced == 1) {
		vm._actors[kFitz].set(kFitzIsInside);
		convinced = 2;
	} else {
		vm._actors[kFitz].set(kFitzGoesBack);
		vm.animate(kAtFilmRoomChunk, 75, 72);
		vm.playStep(0.26f);
		vm.animate(kAtFilmRoomChunk, 71, 70);
		vm.playEffect(62, 0.4f);
	}
	vm._animation = -1;
	vm._actors[kFilmRoomDoor].set(kFilmRoomCloses);
	vm.waitForActor(kFilmRoomDoor, kFilmRoomIsClosed);
	vm.waitForActor(kFitz, kFitzIsInside);
	sayBehindDoor(vm, 8, 10);
	sayBehindDoor(vm, 8, 11);
	flags[kKnockedOnDoor604] = 1;
}

void Scene604::setUpDoorDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags, asked = flags[kAsked604_92_5];
	const bool convinced = flags[kConvincedFitz604], knowsCode = flags[kUsedNoteWithHiddenElevator604];
	const bool again = flags[kAsked604_92_0] && flags[kTookBigThing607],
		asksName = asked == 1 || (asked && vm._random.getRandomBit());
	const bool polite = vm._random.getRandomBit();
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, !convinced && !again, 1, 92, 0);
	vm._dialogue.setOption(0, 1, !convinced && again, 1, 92, 1);
	vm._dialogue.setOption(0, 2, convinced && !knowsCode && !flags[kAsked604_92_2], 0, 92, 2, 93, 2);
	vm._dialogue.setOption(0, 3, convinced && !knowsCode && flags[kAsked604_92_2], 0, 92, 4, 93, 4);
	vm._dialogue.setOption(0, 4, convinced && knowsCode && !asksName, 0, 92, 5, 93, 5);
	vm._dialogue.setOption(0, 5, convinced && knowsCode && asksName, 0, 92, 10, 93, 10);
	vm._dialogue.setOption(0, 6, true, 0, 92, 13, 93, 13 + flags[kAsked604_92_13]);
	vm._dialogue.setOption(0, 7, true, 0, 92, 20, 93, flags[kAsked604_92_20] ? 22 : 20);
	vm._dialogue.setOption(0, 18, polite, Dialogue::kEnd, 92, 23, 93, 24);
	vm._dialogue.setOption(0, 19, !polite, Dialogue::kEnd, 92, 24, 93, 24);
	if (convinced)
		return;
	// The reasons why he should not go down to the laboratory. The good one needs what is in the purse of Liz.
	for (uint i = 0; i < 3; ++i)
		vm._dialogue.setOption(1, i, true, 1, 94, i, 95, i);
	vm._dialogue.setOption(1, 3, flags[kTookBigThing607], Dialogue::kEnd, 94, 3);
	vm._dialogue.setOption(1, 4, true, 0, 94, 31);
}

void Scene604::doorReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (10 * menu + option) {
	case 0:
		flags[kAsked604_92_0] = 1;
		break;
	case 2:
		vm.say(92, 3);
		flags[kAsked604_92_2] = 1;
		break;
	case 4:
		flags[kAsked604_92_5] = MAX<byte>(flags[kAsked604_92_5], 1);
		break;
	case 5:
		vm.say(92, 11);
		vm.say(92, 12);
		vm.say(93, 12);
		flags[kAsked604_92_5] = 2;
		break;
	case 6:
		flags[kAsked604_92_13] = 1;
		break;
	case 7:
		if (!flags[kAsked604_92_20]) {
			vm.say(92, 21);
			vm.say(93, 21);
			vm.wait(160);
			vm.say(93, 22);
			flags[kAsked604_92_20] = 1;
		}
		vm.say(92, 22);
		break;
	case 13:
		// He shows him the note that was with the bracelet. FitzRandolph begins to read it in the movie.
		vm.animate(kAtFilmRoomChunk, 95, 104);
		vm.hold(kAtFilmRoomChunk, kDanHasNote);
		vm.playMovie("VF07");
		vm.finishSpeech();
		vm.say(95, 11);
		vm.say(95, 12);
		vm.hold(kAtFilmRoomChunk, kDanTalksToFitz, -1, true);
		vm.say(95, 20);
		vm.say(94, 21);
		vm.say(95, 21);
		vm.say(94, 22);
		flags[kConvincedFitz604] = 1;
		vm.showGoal(33, TextStore::textId(vm._room.id, 95, 30));
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
