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
	kElevatorChunk = 4, kFirstCageChunk, kEyeChunk = 9, kTreeChunk, kPlaceShowerheadChunk, kFaceFearChunk, kCardChunk,
	kPickCardChunk, kShowerheadChunk, kRunAwayChunk
};
// After the first ones there are the places where the tree and the fire extinguisher are before the tree grows, and then.
enum {
	kElevatorSpot = 1, kMouthSpot, kTreeSpot, kExtinguisherSpot, kParakeetsSpot, kShowerheadSpot, kThinTreeSpot, kThickTreeSpot,
	kThinTreeExtinguisherSpot, kThickTreeExtinguisherSpot
};
enum { kEyeFrame };
enum { kArrivalX = 839, kArrivalY = 985 };

class Scene503 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point, byte zone) const override { return isBehindDoors(vm, zone); }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playNoise(0, 58, 0.5f); }
	uint musicChannel() const override { return kCrocodileMusic; }
	uint musicPiece(const NextBigThingEngine &vm) const override { return vm._state.flags[kVisitedRoom503] ? 1 : 0; }
	bool isInElevator(Common::Point place) const override { return place.y < 913; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void runFromCrocodile(NextBigThingEngine &vm);
	static bool isBehindDoors(const NextBigThingEngine &vm, byte zone);
	static void mouthAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void faceFear(NextBigThingEngine &vm);
	static void cardTreeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void extinguisherAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void parakeetsAction(NextBigThingEngine &vm, Verb verb, byte item);
};

static const Entrance kEntrances[] = {{1, 739, 885, 3, 7, 839, 985, 3}};

static const Scene503 kCrocodileScene;

const Room kScene503 = {kCrocodile, 3, {}, {}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kCrocodileScene};

void Scene503::init(NextBigThingEngine &vm) const {
	vm.setUpElevator();
	vm._sceneValues[kEyeFrame] = vm._random.getRandomNumber(8);
	vm._map.change(RoomMap::kZone, 5, 0);
	if (vm._state.flags[kUsedPaintWithQueenie505]) {
		// Now Liz has the courage to go in.
		vm._room.hotspots[kMouthSpot].verb = kGo;
		vm._room.hotspots[kMouthSpot].nameVariant = 1;
	}
	updateRoom(vm);
}

void Scene503::updateRoom(NextBigThingEngine &vm) {
	// The tree comes out of the dark when Liz has to find a dance card. It becomes thicker when somebody waters it.
	const byte *flags = vm._state.flags;
	const bool found = flags[kVisitedRoom504], thick = flags[kUsedShowerheadWithCardTree503] && flags[kWateredCardTree502];
	vm._map.change(RoomMap::kHotspot, kTreeSpot, found ? kTreeSpot : 0);
	vm._map.change(RoomMap::kHotspot, kExtinguisherSpot, found ? kExtinguisherSpot : 0);
	vm._map.change(RoomMap::kHotspot, kThinTreeSpot, found && !thick ? kTreeSpot : 0);
	vm._map.change(RoomMap::kHotspot, kThickTreeSpot, found && thick ? kTreeSpot : 0);
	vm._map.change(RoomMap::kHotspot, kThinTreeExtinguisherSpot, found && !thick ? kExtinguisherSpot : 0);
	vm._map.change(RoomMap::kHotspot, kThickTreeExtinguisherSpot, found && thick ? kExtinguisherSpot : 0);
	vm._map.change(RoomMap::kHotspot, kShowerheadSpot, flags[kUsedShowerheadWithCardTree503] ? kShowerheadSpot : 0);
	if (thick)
		vm._room.hotspots[kTreeSpot].turnPoint = Common::Point(421, 848);
}

void Scene503::enter(NextBigThingEngine &vm, uint, bool atOnce) const {
	if (vm._state.flags[kVisitedRoom503])
		vm.comeFromElevator(atOnce);
	else
		runFromCrocodile(vm);
}

void Scene503::runFromCrocodile(NextBigThingEngine &vm) {
	// Liz sees the crocodile, runs back into the elevator, and comes out again when she has calmed down.
	static const struct {
		byte frame;
		float side;
	} steps[] = {{6, 0.37f}, {12, 0.4f}, {18, 0.43f}, {22, 0.44f}, {37, 0.39f}, {41, 0.34f}};
	Actor &doors = vm._actors[kElevator];
	vm.placePlayer(Common::Point(kArrivalX, kArrivalY), 3);
	vm.hold(kRunAwayChunk, 0);
	doors.set(kElevatorOpens);
	vm.playMusic(kMomentMusic, 160, 1);
	while (vm.running() && doors.frame() <= 26) {
		vm.poll(false);
		vm.tick();
	}
	uint frame = 1;
	for (const auto &step : steps) {
		if (step.frame == 37) {
			vm.animate(kRunAwayChunk, frame, 29);
			vm.playEffect(61, 0.43f);
			frame = 30;
		}
		vm.animate(kRunAwayChunk, frame, step.frame);
		vm.playStep(step.side, -1, step.frame == 22);
		frame = step.frame + 1;
	}
	vm.animate(kRunAwayChunk, frame, 43);
	vm.hold(kRunAwayChunk, 46);
	vm.playMusic(kCrocodileMusic, 1, kMusicVolume);
	doors.set(kElevatorCloses);
	vm.waitForActor(kElevator, kElevatorIsClosed);
	vm.wait(2000);
	doors.set(kElevatorOpens);
	vm.animate(kRunAwayChunk, 46, 110);
	vm.playStep(0.38f);
	vm.animate(kRunAwayChunk, 111, 116);
	vm.playStep(0.4f);
	vm.animate(kRunAwayChunk, 117, 119);
	doors.set(kElevatorCloses);
	vm.animate(kRunAwayChunk, 120, 121);
	vm.playStep(0.43f);
	vm.animate(kRunAwayChunk, 122, 126);
	vm.playStep(0.44f, -1, true);
	vm.animate(kRunAwayChunk, 127, 128);
	vm.placePlayer(Common::Point(kArrivalX, kArrivalY), 3);
	vm._state.flags[kVisitedRoom503] = 1;
}

bool Scene503::isBehindDoors(const NextBigThingEngine &vm, byte zone) {
	if (vm._animation == kRunAwayChunk)
		return vm._frame < 5 || (vm._frame > 45 && vm._frame < 65);
	return (vm._state.position.y < 913 && zone == 5) || (vm._state.position.y < 975 && zone == 2);
}

void Scene503::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const bool hasShowerhead = flags[kUsedShowerheadWithCardTree503], thick = hasShowerhead && flags[kWateredCardTree502];
	const bool juiced = flags[kUsedJuicerWithFireExtinguisher503];
	// The four boxes of the parakeets, from the nearest one.
	for (uint i = 0; i < 4; ++i)
		vm.drawAnimation(kFirstCageChunk + i, (vm._time / NextBigThingEngine::kFrameTime + 9 * i) % 35);
	vm.drawAnimation(kEyeChunk, vm._sceneValues[kEyeFrame]);
	if (flags[kVisitedRoom504])
		vm.drawAnimation(kTreeChunk, (thick ? 2 : 0) + juiced);
	if (thick && !flags[kTookDanceCard503])
		vm.drawAnimation(kCardChunk, vm._animation == kPickCardChunk && vm._frame > 29 ? vm._frame - 29 : juiced);
	if (hasShowerhead)
		vm.drawAnimation(kShowerheadChunk, 0);
	vm.drawActor(1);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawActor(0);
}

void Scene503::advance(NextBigThingEngine &vm) const {
	// The eye follows Liz, when she is not in the middle of a gesture.
	int &eye = vm._sceneValues[kEyeFrame];
	const int wanted = vm._animation < 0 ? vm._state.position.x / 240 : eye;
	eye += wanted > eye ? 1 : wanted < eye ? -1 : 0;
	vm.advanceElevator();
}

void Scene503::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kElevatorSpot:
		vm.takeElevator();
		break;
	case kMouthSpot:
		mouthAction(vm, verb, item);
		break;
	case kTreeSpot:
		cardTreeAction(vm, verb, item);
		break;
	case kExtinguisherSpot:
		extinguisherAction(vm, verb, item);
		break;
	case kParakeetsSpot:
		parakeetsAction(vm, verb, item);
		break;
	case kShowerheadSpot:
		if (verb == kLook)
			vm.say(24, vm.nextLine(kSeenShowerhead503, 2));
		else
			vm.say(25, 0);
		break;
	default:
		break;
	}
}

void Scene503::mouthAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
	case kCourage:
		if (verb == kLook)
			vm.say(2, flags[kWentToMouth503] ? 3 : vm.nextLine(kSeenMouth503, 3));
		else if (!flags[kUsedPaintWithQueenie505])
			vm.say(3, vm._random.getRandomNumber(2));
		else if (flags[kWentToMouth503])
			vm.say(3, 6);
		else
			faceFear(vm);
		break;
	case kSewingKit:
		vm.say(4, 0);
		break;
	case kDreamHipFlask:
		vm.say(5, 0);
		break;
	case kJuicer:
		if (flags[kUsedJuicerWithMouth503]) {
			vm.say(7, 0);
			break;
		}
		// Liz talks with herself.
		for (uint i = 0; i < 4; ++i) {
			vm.leanPlayer(i % 2);
			vm.say(7, i);
		}
		vm.restPlayer();
		flags[kUsedJuicerWithMouth503] = 1;
		break;
	default:
		break;
	}
}

void Scene503::faceFear(NextBigThingEngine &vm) {
	const bool last = vm._state.flags[kTunedOrchestra504];
	vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, 3, 3)));
	vm.walkInView(vm._room.hotspots[kMouthSpot].walkPoint, 1);
	vm.finishSpeech();
	vm.animate(kFaceFearChunk, 1, 25);
	vm.hold(kFaceFearChunk, 26);
	vm._state.flags[kWentToMouth503] = 1;
	vm.playMovie("VE19");
	vm.showGoal(24, TextStore::textId(vm._room.id, 3, 4));
	if (!last)
		vm.take(kThirdButton, 3, 5);
	vm.animate(kFaceFearChunk, 27, 28);
	vm.playStep(0.58f);
	vm.animate(kFaceFearChunk, 29, 33);
	vm.playStep(0.57f);
	vm.animate(kFaceFearChunk, 34, 34);
	vm.placePlayer(vm._state.position, 5);
	if (last) {
		// Now Liz has both halves of the last button.
		vm.speak(TextStore::textId(kJungle, 90, 0));
		vm.enter(kElevatorPanel, 2);
	}
}

void Scene503::cardTreeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool thick = flags[kWateredCardTree502];
	flags[kFoundCardTree503] = 1;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(8, thick ? 2 + vm.nextLine(kSeenThickTree503, 2) : vm.nextLine(kSeenCardTree503, 2));
		} else if (!thick) {
			byte &uses = flags[kUsedCardTree503];
			vm.say(9, uses < 2 ? uses++ : !vm._random.getRandomNumber(3));
		} else if (flags[kTookDanceCard503]) {
			vm.say(9, 4 + vm._random.getRandomBit());
		} else {
			vm.walkInView(vm._room.hotspots[kTreeSpot].walkPoint, 7);
			vm.say(9, 2);
			vm.animate(kPickCardChunk, 1, 45);
			vm.playEffect(83, 0.35f);
			vm.animate(kPickCardChunk, 46, 52);
			flags[kTookDanceCard503] = 1;
			vm.take(kDanceCard, 9, 3);
			vm.enter(kBallroom, 3);
		}
		break;
	case kShowerhead:
		vm.removeItem(kShowerhead);
		vm.say(10, 0);
		vm.walkTo(192, 889, 7);
		vm.animate(kPlaceShowerheadChunk, 1, 20);
		vm.playMovie(flags[kUsedJuicerWithFireExtinguisher503] ? "VE20" : "VE05");
		flags[kUsedShowerheadWithCardTree503] = 1;
		updateRoom(vm);
		vm.say(10, 1);
		break;
	case kDreamHipFlask:
		vm.say(11, 0);
		break;
	default:
		break;
	}
}

void Scene503::extinguisherAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenExtinguisher503];
	const bool juiced = flags[kUsedJuicerWithFireExtinguisher503];
	if (item) {
		if (juiced) {
			vm.say(15, 3);
			return;
		}
		// Queenie needs its color, but Liz does not always know it yet.
		const bool wanted = flags[kPaintings505] == 5;
		if (!wanted)
			vm.say(15, 0);
		vm.playMovie("VE14");
		vm.take(kPaint, 15, wanted ? 2 : 1);
		flags[kUsedJuicerWithFireExtinguisher503] = 1;
	} else if (verb != kLook) {
		vm.say(14, vm.nextLine(kUsedExtinguisher503, 3));
	} else if (juiced) {
		vm.say(13, 3);
	} else if (seen == 1 || (seen && vm._random.getRandomBit())) {
		vm.say(13, 2);
		seen = 2;
	} else {
		vm.say(13, 0);
		if (!seen || vm._random.getRandomBit()) {
			vm.wait(160);
			vm.say(13, 1);
		}
		seen = MAX<byte>(seen, 1);
	}
}

void Scene503::parakeetsAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			byte &seen = flags[kSeenParakeets503];
			vm.say(16, seen < 2 ? seen : vm._random.getRandomNumber(2));
			if (seen == 1) {
				vm.wait(160);
				vm.say(16, 2);
			}
			seen = MIN(seen + 1, 2);
		} else {
			static const byte lines[] = {0, 1, 1, 2};
			byte &uses = flags[kUsedParakeets503];
			vm.say(17, uses < 3 ? uses++ : lines[vm._random.getRandomNumber(3)]);
		}
		break;
	case kSewingKit:
		vm.say(18, 0);
		break;
	case kShowerhead:
		vm.say(19, 0);
		break;
	case kDreamHipFlask:
		vm.say(20, 0);
		break;
	case kTeddyBear:
		vm.say(21, 0);
		break;
	case kHelmet:
		vm.say(22, 0);
		break;
	case kCourage:
		vm.say(23, 0);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
