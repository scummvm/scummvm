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
	kLeftPumpkinsChunk = 6, kRightPumpkinsChunk, kPumpkinChunk, kPumpkinWithGlassesChunk, kGuardChunk, kTakeChunk = 12, kTalkChunk,
	kPartyLightsChunk = 15, kWaiterChunk, kFitzChunk, kGardenerChunk
};
enum {
	kExitSpot = 1, kCoatCheckSpot, kSeatsSpot, kHallwaySpot, kReadingRoomSpot, kPumpkinSpot, kRightGuardSpot, kBallroomSpot, kLeftGuardSpot
};
enum { kLeftGuard, kRightGuard, kWaiter, kFitz, kGardener };
// The two robots that guard the stairs look around, and turn to the player when it talks to them.
enum GuardState {
	kGuardRests, kGuardTurnsAside, kGuardLooksAside, kGuardTurnsBack, kGuardStartles, kGuardTurnsAhead, kGuardLooksAhead, kGuardReturns,
	kGuardBounces, kGuardBoxes, kGuardTurns, kGuardListens, kGuardLeaves, kGuardRaisesFists, kGuardThreatens, kGuardLowersFists
};
enum FitzState { kFitzIsAway, kFitzWaits, kFitzSmokes, kFitzTakesPipe, kFitzListens, kFitzPutsPipeBack };

class Scene104 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override;
	void runDialogueEvent(NextBigThingEngine &vm, byte event) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 850; }
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm._musics[kNightMusic].leave(); }
	void advanceRoomSound(NextBigThingEngine &vm, uint) const override { vm.keepPartyMusic(); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void advanceGuard(NextBigThingEngine &vm, uint number);
	static void moveGuard(NextBigThingEngine &vm, uint number, byte state);
	static void pumpkinAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void ballroomAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void guardAction(NextBigThingEngine &vm, uint number, Verb verb, byte item);
	static void callGuard(NextBigThingEngine &vm, uint number, uint row, uint variant);
	static void leaveGuard(NextBigThingEngine &vm);
	static void talkToGuard(NextBigThingEngine &vm, uint number);
	static void setUpGuardDialogue(NextBigThingEngine &vm);
	static void guardReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 1004, 1119, 0, 2, 1004, 1000, 0}, {2, 467, 766, 3, 3, 837, 793, 3}, {3, 1292, 749, 5, 3, 1130, 761, 5},
	{4, 1552, 772, 5, 3, 1240, 820, 5}, {5, 711, 747, 3, 3, 899, 750, 3}, {6, 1289, 775, 5, 3, 1202, 797, 5}
};

static const Exit kExits[] = {
	{kExitSpot, kMansion, 2}, {kCoatCheckSpot, kCoatCheck, 1}, {kSeatsSpot, kHall, 1}, {kReadingRoomSpot, kReadingRoom, 1}
};

static const Scene104 kVestibuleScene;

const Room kScene104 = {
	kVestibule, 1, {397, 0, 1760, 0}, {4, 5}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kVestibuleScene
};

void Scene104::init(NextBigThingEngine &vm) const {
	static const AnimationState guardStates[] = {
		{0, 0, kGuardRests}, {1, 3, kGuardLooksAside}, {4, 4, kGuardTurnsBack}, {3, 1, kGuardRests}, {9, 9, kGuardRests},
		{11, 13, kGuardLooksAhead}, {14, 14, kGuardReturns}, {19, 21, kGuardRests}, {23, 38, kGuardRests}, {40, 72, kGuardRests},
		{74, 76, kGuardListens}, {77, 77, kGuardLeaves}, {76, 74, kGuardRests}, {96, 97, kGuardThreatens},
		{98, 98, kGuardLowersFists}, {97, 96, kGuardListens}
	};
	static const AnimationState waiterStates[] = {{0, 0, 4}, {1, 31, 2}, {32, 32, 3}, {33, 59, 0}, {61, 95, 5}, {96, 96, 6}, {97, 119, 2}};
	static const AnimationState fitzStates[] = {
		{0, 0, kFitzIsAway}, {0, 0, kFitzSmokes}, {1, 24, kFitzSmokes}, {25, 36, kFitzListens}, {37, 37, kFitzPutsPipeBack}, {36, 25, kFitzWaits}
	};
	for (byte zone = 2; zone < 8; ++zone)
		vm._map.change(RoomMap::kZone, zone, 0);
	for (uint i = 0; i < ARRAYSIZE(vm._guardWanted); ++i) {
		vm._actors[kLeftGuard + i].setStates(guardStates);
		vm._actors[kLeftGuard + i].set(vm._random.getRandomNumber(kGuardBoxes));
		vm._guardWanted[i] = kGuardRests;
	}
	vm._actors[kWaiter].setStates(waiterStates);
	vm._actors[kWaiter].set(vm._random.getRandomNumber(ARRAYSIZE(waiterStates) - 1));
	vm._actors[kFitz].setStates(fitzStates);
	vm._actors[kFitz].set(vm._state.flags[kChapter1Phase] ? kFitzIsAway : kFitzSmokes);
	vm._fitzCalled = false;
	updateRoom(vm);
}

void Scene104::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	RoomInfo::Hotspot *spots = vm._room.hotspots;
	// The player finds out what some of the things are.
	spots[kCoatCheckSpot].nameVariant = flags[kVisitedCoatCheck] ? 1 : 0;
	spots[kReadingRoomSpot].nameVariant = flags[kVisitedReadingRoom] ? 1 : 0;
	spots[kLeftGuardSpot].name = kRightGuardSpot;
	spots[kLeftGuardSpot].nameVariant = spots[kRightGuardSpot].nameVariant = flags[kMetGuards] ? 1 : 0;
	if (flags[kChapter1Phase])
		spots[kSeatsSpot].itemApproaches.clear();
	if (flags[kTakenGlasses])
		spots[kPumpkinSpot].itemApproaches.erase(kAlienKit);
	if (flags[kTriedHallway] == 3) {
		spots[kHallwaySpot].exit = kHallway * 10 + 1;
		spots[kHallwaySpot].approaches[kGo] = RoomInfo::kWalkAway;
		spots[kHallwaySpot].leavesAtOnce = true;
	}
}

void Scene104::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	static const AnimationState gardenerStates[] = {{0, 31, 0}};
	byte &visited = vm._state.flags[kVisitedVestibule];
	if (way == 1 && !visited) {
		// FitzRandolph stops the player, that is going away.
		const Common::Point door = vm._room.hotspots[kExitSpot].walkPoint;
		visited = 1;
		vm._fitzCalled = true;
		vm.placePlayer(door, 0, 2);
		vm.startWalk(Common::Point(door.x, 790), 1);
		for (bool called = false; vm.running() && (vm._walk.active() || !called);) {
			if (vm.poll(false)) {
				vm._walk.finish(vm._state.position, vm._state.facing);
				vm._actors[kFitz].set(kFitzListens);
			}
			vm.tick();
			if (!called && vm._state.position.y < 830 && vm._actors[kFitz].state() == kFitzListens) {
				called = true;
				vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, 0, 10)));
			}
		}
		vm.updatePlace();
		vm.finishSpeech();
		vm.say(0, 11);
		vm.say(0, 12);
		vm.walkInView(vm._room.hotspots[kSeatsSpot].walkPoint, 0xff);
		vm._fitzCalled = false;
		vm.enter(kHall, 1);
		return;
	}
	if (way == 3 && visited == 1) {
		visited = 2;
		vm.placePlayer(Common::Point(1292, 749), 5, 3);
		vm.walkTo(1073, 815, 5);
		vm.say(0, 20);
		vm.enter(kParkingLot, 2);
		return;
	}
	if (way == 4 && vm._state.flags[kChapter1Phase] == 2 && visited < 3) {
		visited = 3;
		vm._actors[kGardener].setStates(gardenerStates);
		vm._actors[kGardener].set(0);
		atOnce = false;
	}
	vm.comeIn(way, atOnce);
}

void Scene104::draw(NextBigThingEngine &vm) const {
	const uint turn = vm._time / NextBigThingEngine::kFrameTime;
	const Actor &fitz = vm._actors[kFitz];
	vm.drawAnimation(kPartyLightsChunk, turn % 37);
	vm.drawAnimation(kLeftPumpkinsChunk, turn % 37);
	vm.drawAnimation(kRightPumpkinsChunk, turn % 49);
	vm.drawAnimation(vm._state.flags[kTakenGlasses] ? kPumpkinChunk : kPumpkinWithGlassesChunk, turn % 49);
	vm.drawAnimation(kWaiterChunk, vm._actors[kWaiter].frame());
	if (fitz.state() != kFitzIsAway)
		vm.drawAnimation(kFitzChunk,
			fitz.frame() + (fitz.state() == kFitzListens ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	vm.drawActor(true);
	for (uint i = 0; i < ARRAYSIZE(vm._guardWanted); ++i) {
		const Actor &guard = vm._actors[kLeftGuard + i];
		const bool still = guard.state() == kGuardListens || guard.state() == kGuardThreatens;
		vm.drawAnimation(kGuardChunk + i,
			guard.frame() + (still ? vm.face(vm._speaking && (vm._together || !vm.isPlayerTalking())) : 0));
	}
	if (!vm._actors[kGardener].isAtEnd())
		vm.drawAnimation(kGardenerChunk, vm._actors[kGardener].frame());
	vm.drawActor(false);
}

bool Scene104::isCovered(byte cover, Common::Point position, byte) const {
	switch (cover) {
	case 4: return position.y < 850;
	case 5: return position.y < 760;
	default: return true;
	}
}

void Scene104::advance(NextBigThingEngine &vm) const {
	for (uint i = 0; i < ARRAYSIZE(vm._guardWanted); ++i)
		advanceGuard(vm, i);

	// The robot that serves the drinks stops for a while, here and there.
	static const uint chances[] = {8, 100, 4, 100, 100, 5, 100};
	Actor &waiter = vm._actors[kWaiter];
	const uint roll = vm._random.getRandomNumber(99);
	if (waiter.state() == 0 && roll < 4)
		waiter.set(1);
	else if (roll < chances[waiter.state()])
		waiter.advance();

	Actor &fitz = vm._actors[kFitz];
	if (vm._fitzCalled && fitz.state() == kFitzWaits)
		fitz.set(kFitzTakesPipe);
	else if (vm._fitzCalled && fitz.state() == kFitzSmokes && fitz.isAtEnd())
		fitz.set(kFitzWaits);
	else if (!vm._fitzCalled || fitz.state() != kFitzListens)
		fitz.advance();

	Actor &gardener = vm._actors[kGardener];
	if (!gardener.isAtEnd()) {
		gardener.advance();
		if (gardener.frame() == 1)
			vm.playEffect(70);
	}
}

void Scene104::runDialogueEvent(NextBigThingEngine &vm, byte event) const {
	vm._guardWanted[vm._guard] = event == 1 ? kGuardListens : kGuardThreatens;
}

void Scene104::advanceGuard(NextBigThingEngine &vm, uint number) {
	// When it trains it squeaks at each punch.
	static const byte squeaks[][2] = {{40, 44}, {45, 48}, {49, 53}, {55, 59}, {60, 62}, {63, 66}, {68, 72}};
	Actor &guard = vm._actors[kLeftGuard + number];
	const byte state = guard.state(), wanted = vm._guardWanted[number];
	const uint frame = guard.frame();
	switch (state) {
	case kGuardRests:
		if (wanted) {
			moveGuard(vm, number, kGuardTurns);
			vm.playEffect(74 + number, number ? 0.72f : 0.28f, 0.6f);
		} else if (!guard.isPaused()) {
			const Common::Point eyes = vm._room.hotspots[number ? kRightGuardSpot : kLeftGuardSpot].turnPoint;
			const uint roll = vm._random.getRandomNumber(99);
			if (roll < 60)
				moveGuard(vm, number, roll < 20 ? kGuardTurnsAhead : roll < 40 ? kGuardTurnsAside : kGuardBounces);
			else if (ABS(vm._state.position.x - eyes.x) + ABS(vm._state.position.y - eyes.y) < 300)
				moveGuard(vm, number, kGuardBoxes);
		}
		break;
	case kGuardLooksAside:
		if (wanted)
			moveGuard(vm, number, kGuardStartles);
		else if (!guard.isPaused())
			moveGuard(vm, number, kGuardTurnsBack);
		break;
	case kGuardLooksAhead:
		if (wanted || !guard.isPaused())
			moveGuard(vm, number, kGuardReturns);
		break;
	case kGuardListens:
		if (wanted != kGuardListens)
			moveGuard(vm, number, wanted ? kGuardRaisesFists : kGuardLeaves);
		break;
	case kGuardThreatens:
		if (wanted != kGuardThreatens)
			moveGuard(vm, number, kGuardLowersFists);
		break;
	case kGuardBounces:
		if (frame == 23 || frame == 32)
			vm.playEffect(vm._ownEffects[number], 73, number ? 0.72f : 0.28f, 0.6f);
		if (guard.isAtEnd() && !wanted && vm._random.getRandomBit()) {
			guard.set(kGuardBounces);
			break;
		}
		// fall through
	default:
		if (state == kGuardBoxes) {
			for (const auto &squeak : squeaks) {
				if (frame == squeak[0])
					vm.playEffect(vm._ownEffects[number], 71 + number, number ? 0.72f : 0.28f, 0.6f);
				else if (frame == squeak[1])
					vm._ownEffects[number].stop();
			}
		}
		guard.advance();
		if (guard.state() != state)
			moveGuard(vm, number, guard.state());
		break;
	}
}

void Scene104::moveGuard(NextBigThingEngine &vm, uint number, byte state) {
	Actor &guard = vm._actors[kLeftGuard + number];
	guard.set(state);
	switch (state) {
	case kGuardRests:
	case kGuardLooksAside:
		guard.pause(30 + vm._random.getRandomNumber(89));
		// fall through
	case kGuardListens:
	case kGuardThreatens:
		vm._ownEffects[number].stop();
		break;
	case kGuardStartles:
	case kGuardBounces:
	case kGuardBoxes:
		break;
	default:
		vm.playEffect(vm._ownEffects[number], 71 + number, number ? 0.72f : 0.28f, 0.6f);
		break;
	}
}

bool Scene104::areActorsStill(const NextBigThingEngine &vm) const {
	return vm._actors[kLeftGuard + vm._guard].state() == vm._guardWanted[vm._guard];
}

void Scene104::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kSeatsSpot:
		vm.say(item == kTapeRecorder ? 4 : item == kPressPass ? 5 : 6, 0);
		break;
	case kHallwaySpot:
		if (!vm._state.flags[kChapter1Phase]) {
			vm.say(7, vm.nextLine(kTriedHallway, 2));
		} else {
			vm.say(7, 2);
			vm.walkInView(vm._room.hotspots[spot].walkPoint, 0xff);
			vm._state.flags[kTriedHallway] = 3;
			vm.enter(kHallway, 1);
		}
		break;
	case kPumpkinSpot:
		pumpkinAction(vm, verb, item);
		break;
	case kLeftGuardSpot:
	case kRightGuardSpot:
		guardAction(vm, spot == kRightGuardSpot ? 1 : 0, verb, item);
		break;
	case kBallroomSpot:
		ballroomAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene104::pumpkinAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const RoomInfo::Hotspot &pumpkin = vm._room.hotspots[kPumpkinSpot];
	const bool half = vm._random.getRandomBit();
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kTakenGlasses]) {
				vm.say(9, 0);
			} else if (flags[kTakenJacket] && (!flags[kSeenPumpkin] || half)) {
				flags[kSeenPumpkin] = 1;
				vm.say(9, 1);
			} else {
				vm.say(9, 2);
			}
		} else if (!flags[kTakenGlasses]) {
			vm.walkInView(pumpkin.walkPoint, pumpkin.facing);
			vm.animate(kTakeChunk, 1, 6);
			vm.take(kGlasses, 10, 0);
			flags[kTakenGlasses] = 1;
			updateRoom(vm);
		} else {
			vm.turnPlayer(vm.facingSpot(kPumpkinSpot));
			if (flags[kTakenHipFlask] && (!flags[kTriedPumpkin] || half)) {
				flags[kTriedPumpkin] = 1;
				vm.say(10, 2);
			} else {
				vm.say(10, 1);
			}
		}
		break;
	case kAlienKit:
		vm.say(33, 0);
		vm.walkInView(pumpkin.walkPoint, pumpkin.facing);
		vm.animate(kTakeChunk, 1, 6);
		vm.take(kGlasses, 33, 1);
		vm.addToKit(kAddedGlasses);
		flags[kTakenGlasses] = 1;
		updateRoom(vm);
		break;
	case kTapeRecorder:
		vm.say(11, 0);
		break;
	case kGlasses:
		vm.say(12, 0);
		break;
	case kVest:
	case kJacket:
		vm.say(13, 0);
		break;
	case kCaviar:
		vm.say(15, 0);
		break;
	default:
		vm.say(14, 0);
		break;
	}
}

void Scene104::ballroomAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const uint phase = flags[kChapter1Phase], roll = vm._random.getRandomNumber(99);
	switch (item) {
	case kPressPass:
		vm.say(30, 0);
		return;
	case kHipFlask:
		vm.say(31, 0);
		return;
	case kTapeRecorder:
		vm.say(32, 0);
		return;
	default:
		break;
	}
	if (verb == kLook) {
		byte &seen = flags[kSeenBallroom];
		if (seen < (phase ? 3 : 1)) {
			// The player also says something about who is still there.
			if (!phase || seen < 2)
				vm.say(28, phase ? 2 : 0);
			vm.say(28, phase ? 3 : 1);
			seen = phase ? 3 : 1;
		} else {
			vm.say(28, vm._random.getRandomNumber(phase ? 3 : 1));
		}
	} else if (!flags[kSeenBallroom]) {
		vm.say(28, 0);
		vm.say(29, 0);
	} else if (!phase) {
		vm.say(29, roll < 50 ? 0 : 1);
	} else {
		vm.say(29, !flags[kTriedBallroom] || roll >= 50 ? 2 : roll < 25 ? 0 : 1);
		flags[kTriedBallroom] = 1;
	}
}

void Scene104::guardAction(NextBigThingEngine &vm, uint number, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const RoomInfo::Hotspot &spot = vm._room.hotspots[number ? kRightGuardSpot : kLeftGuardSpot];
	const bool often = vm._random.getRandomNumber(99) < 25;
	switch (item) {
	case kNoItem:
		if (verb == kTalk) {
			talkToGuard(vm, number);
		} else if (!flags[kMetGuards]) {
			vm.say(16, vm.nextLine(kSeenGuards, 2));
		} else if (!flags[kProvokedGuard + number]) {
			vm.say(16, 2);
		} else {
			vm.say(16, 3);
			if (vm._random.getRandomBit())
				vm.say(16, 4);
		}
		break;
	case kTapeRecorder:
		vm.inventoryLine(50, vm._random.getRandomBit());
		break;
	case kPressPass:
		if (!flags[kMetGuards]) {
			vm.speak(TextStore::textId(0, 7, 0));
		} else if (!flags[kShownPass] || often) {
			flags[kShownPass] = 1;
			vm.walkInView(spot.walkPoint, spot.facing);
			callGuard(vm, number, 19, 1);
			// The player already knows the answer.
			vm.sayTogether(19, 0, 19, 2);
			leaveGuard(vm);
		} else {
			vm.say(19, 0);
		}
		break;
	case kCan:
		if (!flags[kOfferedOil] || often) {
			flags[kOfferedOil] = 1;
			vm.walkInView(spot.walkPoint, spot.facing);
			callGuard(vm, number, 20, 0);
			vm.say(19, 2);
			vm.animate(kTalkChunk + number, 28, 30);
			vm.walkInView(vm._state.position, vm._state.facing == 7 ? 3 : 5);
			vm.say(20, 1);
			vm.say(19, 2);
			vm._guardWanted[number] = kGuardRests;
			vm.say(20, 2);
		} else {
			vm.say(19, 0);
		}
		break;
	default:
		callGuard(vm, number, 21, vm.nextLine(kOfferedThings, 3));
		vm.say(19, 2);
		leaveGuard(vm);
		break;
	}
}

void Scene104::callGuard(NextBigThingEngine &vm, uint number, uint row, uint variant) {
	vm._guard = number;
	vm.animate(kTalkChunk + number, 1, 8);
	vm.hold(kTalkChunk + number, 8, -1, true);
	vm._guardWanted[number] = kGuardListens;
	vm.say(row, variant);
	vm.waitForActor(kLeftGuard + number, kGuardListens);
}

void Scene104::leaveGuard(NextBigThingEngine &vm) {
	vm._guardWanted[vm._guard] = kGuardRests;
	vm.animate(kTalkChunk + vm._guard, 28, 30);
}

void Scene104::talkToGuard(NextBigThingEngine &vm, uint number) {
	byte &met = vm._state.flags[kMetGuards];
	const bool known = met == 3 || met == number + 1;
	setUpGuardDialogue(vm);
	vm._guardWanted[number] = kGuardListens;
	callGuard(vm, number, 90, !met ? 0 : known ? 12 : 10);
	vm._inConversation = true;
	if (!known) {
		vm.say(91, 0);
		vm.say(91, 1);
		vm.say(90, met ? 11 : 1);
	}
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 10);
			vm.say(19, 2);
			break;
		}
		guardReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	met |= number + 1;
	updateRoom(vm);
	leaveGuard(vm);
}

void Scene104::setUpGuardDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const uint kQuestions = 9, kBlanks = 6;
	bool shown[kQuestions] = {};
	if (!flags[kMetGuards]) {
		shown[0] = shown[1] = shown[2] = true;
	} else {
		uint count = 0;
		if (!flags[kAskedStairs] || !flags[kToldStory]) {
			shown[flags[kAskedStairs] ? kBlanks : 1] = true;
			++count;
		}
		// The other ones come by chance. Later on the same one can come out again, and then there are less of them.
		while (count < 3) {
			const uint question = vm._random.getRandomNumber(kQuestions - 1);
			if (flags[kAskedStairs] || (question != kBlanks && !shown[question])) {
				shown[question] = true;
				++count;
			}
		}
	}
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, shown[0], 0, 92, 0, 91, 0, true, false, 4, 1);
	vm._dialogue.setOption(0, 1, shown[1], 0, 92, 1, 93, 1, true, false, 4, 2);
	vm._dialogue.setOption(0, 2, shown[2], 0, 92, 2, 19, 2, true, false, 4, 1);
	vm._dialogue.setOption(0, 3, shown[3], 0, 92, 3, 91, 0, true, false, 4, 1);
	vm._dialogue.setOption(0, 4, shown[4], 0, 92, 4, 19, 2, true, false, 4, 1);
	vm._dialogue.setOption(0, 5, shown[5], 0, 92, 5, 19, 2, true, false, 4, 1);
	vm._dialogue.setOption(0, kBlanks, shown[kBlanks], 1, 92, 6);
	vm._dialogue.setOption(0, 7, shown[7], 0, 92, 7, 91, 0, true, false, 4, 1);
	vm._dialogue.setOption(0, 8, shown[8], 0, 92, 8, 19, 2, true, false, 4, 1);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 10, 19, 2, true, false, 4, 1);

	// The guard fills in the blanks.
	vm._dialogue.setOption(1, 0, true, 0, 94, 0, 91, 0, true, false, 4, 1);
	vm._dialogue.setOption(1, 1, true, 0, 94, 5, 19, 2, true, false, 4, 1);
	vm._dialogue.setOption(1, 2, true, 0, 94, 11);
}

void Scene104::guardReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 1:
		flags[kAskedStairs] = 1;
		flags[kProvokedGuard + vm._guard] = 1;
		vm._guardWanted[vm._guard] = kGuardListens;
		break;
	case 3:
		flags[kProvokedGuard + vm._guard] = 1;
		break;
	case 8:
		vm.say(92, 9);
		vm.say(93, 9);
		break;
	case 100:
		vm.say(94, 1);
		vm.say(19, 2);
		vm.say(94, 2);
		vm.say(91, 0);
		vm.say(94, 3);
		vm.say(19, 2);
		vm.say(94, 4);
		vm.say(93, 1);
		break;
	case 101:
		vm.say(94, 6);
		vm.say(91, 0);
		vm.say(94, 10);
		vm._guardWanted[vm._guard] = kGuardThreatens;
		vm.waitForActors();
		vm.say(93, 1);
		vm._guardWanted[vm._guard] = kGuardListens;
		flags[kToldStory] = 1;
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
