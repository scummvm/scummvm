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

enum {
	kElevatorChunk = 6, kStairsChunk, kGoIntoElevatorChunk, kLeaveElevatorChunk, kChairChunk, kTiedDanChunk, kStrapsChunk,
	kLeverChunk, kCageChunk, kCagedFlyChunk, kSpitChunk, kSleepingLizChunk, kZelssiusChunk, kTableChunk, kDoorChunk,
	kGoOutChunk, kComeInChunk, kPressSwitchChunk
};
enum {
	kZelssiusPlaceSpot = 1, kDoorSpot, kElevatorSpot, kCageSpot, kLeverSpot, kSwitchSpot, kLegSpot, kLizSpot,
	kLoweredCageSpot, kFeetSpot
};
enum { kDanCalled, kFlyCalled, kZelssiusCalled };
enum { kTiedDan, kCagedFly, kZelssius, kSleepingLiz, kLaboratoryDoor, kElevatorDoor };
enum { kZelssiusSpeaker = 10, kFlySpeaker };

// On the chair he struggles in two ways. Once he has a foot free he hides it from Zelssius.
enum {
	kDanIsTied, kDanStruggles, kDanFreesFoot = 3, kDanHasFootFree, kDanHidesFoot, kDanPullsLever, kDanFreesHand,
	kDanHasHandFree
};
// He listens to Dan when he calls him. Below he does the same things as near the ceiling.
enum {
	kFlyListens, kFlySpits, kFlyWaits, kFlyScratches, kFlyRubsHands, kFlyTurnsAway, kFlyTurns, kBelow,
	kCageGoesDown = 2 * kBelow, kCageGoesUp
};
// In the end he is the one that sits in the cage.
enum { kZelssiusIsAway, kZelssiusComes, kZelssiusTalks, kZelssiusLeaves, kZelssiusPullsLever, kZelssiusSits };
enum { kLizSleeps, kLizSleepsOnSide, kLizTurns, kLizTurnsBack, kLizDreams };
enum { kDoorIsClosed, kDoorOpens, kDoorIsOpen, kDoorCloses };

// What Dan can ask Zelssius. The last question comes when he has thought of the leg.
static const struct {
	Flag asked;
	byte variant;
} zelssiusQuestions[] = {
	{kAsked601_92_0, 0}, {kAsked601_92_1, 1}, {kAsked601_92_3, 3}, {kAsked601_92_4, 4}, {kAsked601_92_5, 5}
};
enum { kLegQuestion = 4, kSendAway, kBetrayFly };

// Later in the chapter there are two other lines: one after the other, and then one of them by chance.
static uint laterLine(byte &count, byte first, Common::RandomSource &random) {
	count = MAX(count, first);
	return count < first + 2 ? count++ - first : random.getRandomBit();
}

static const Entrance kEntrances[] = {
	{2, 571, 721, 3, 7, 1370, 920, 3}, {3, 1587, 939, 5, 0, 1587, 939, 5}, {4, 1215, 854, 1, 0, 1215, 854, 1}
};

static const Exit kExits[] = {{kZelssiusPlaceSpot, kIceCave, 1}};

static const Scene601 kLaboratoryScene;

const Room kScene601 = {
	kLaboratory, 0, {730, 0, 0, 0}, {4, 5}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kLaboratoryScene
};

void Scene601::init(NextBigThingEngine &vm) const {
	static const AnimationState danStates[] = {
		{0, 0, 0}, {19, 26, 0}, {29, 43, 0}, {46, 63, 4}, {108, 108, 4}, {100, 104, 0}, {66, 84, 4}, {87, 98, 8}, {98, 98, 8}
	};
	static const AnimationState flyStates[] = {
		{0, 0, 0}, {49, 58, 0}, {22, 22, 2}, {23, 31, 2}, {33, 44, 2}, {19, 21, 2}, {21, 19, 0},
		{73, 73, 7}, {122, 131, 7}, {95, 95, 9}, {96, 104, 9}, {106, 117, 9}, {92, 94, 9}, {94, 92, 7}, {61, 70, 9}, {70, 61, 2}
	};
	static const AnimationState doorStates[] = {{3, 3, 0}, {4, 25, 2}, {25, 25, 2}, {24, 3, 0}};
	static const AnimationState elevatorStates[] = {{0, 0, 0}, {1, 25, 2}, {25, 25, 2}, {24, 0, 0}};
	vm._actors[kTiedDan].setStates(danStates);
	vm._actors[kCagedFly].setStates(flyStates);
	vm._actors[kLaboratoryDoor].setStates(doorStates);
	vm._actors[kLaboratoryDoor].set(kDoorIsClosed);
	vm._actors[kElevatorDoor].setStates(elevatorStates);
	restInLaboratory(vm, kTiedDan);
	restInLaboratory(vm, kCagedFly);
	setUpSleepers(vm);

	const byte *flags = vm._state.flags;
	const byte part = flags[kChapter6Phase600];
	RoomInfo::Hotspot *hotspots = vm._room.hotspots;
	// In the first part Dan is tied to the chair, and nobody walks here.
	vm._room.hasPlayer = part > 0;
	if (!part) {
		vm._actors[kTiedDan].set(flags[kAsked601_82_5] ? kDanHasFootFree : kDanIsTied);
		vm._actors[kCagedFly].set(flags[kLoweredCage601] ? kBelow + kFlyWaits : kFlyWaits);
		hotspots[kDoorSpot].leavesAtOnce = hotspots[kElevatorSpot].leavesAtOnce = false;
	} else {
		static const byte closed[] = {1, 3, 5};
		for (byte zone : closed)
			vm._map.change(RoomMap::kZone, zone, 0);
		// Now he only goes through the exits.
		for (uint spot = kZelssiusPlaceSpot; spot <= kElevatorSpot; ++spot) {
			hotspots[spot].verbs = 0;
			hotspots[spot].verb = kGo;
		}
		hotspots[kDoorSpot].nameVariant = flags[kVisitedRoom603];
		hotspots[kCageSpot].nameVariant = 1;
		vm._map.change(RoomMap::kHotspot, kLegSpot, part == 1 ? kLizSpot : 0);
	}
	// In the second part Liz is on the chair, with her feet in front of the lever.
	vm._map.change(RoomMap::kHotspot, kLizSpot, part == 1 ? kLizSpot : 0);
	vm._map.change(RoomMap::kHotspot, kFeetSpot, part == 1 ? kLizSpot : kLeverSpot);
	updateRoom(vm);
}

void Scene601::setUpSleepers(NextBigThingEngine &vm) {
	// From the bridge in the cave one sees them too.
	static const AnimationState zelssiusStates[] = {
		{0, 0, 0}, {18, 40, 2}, {41, 41, 2}, {60, 85, 0}, {101, 132, 0}, {136, 136, 5}, {137, 142, 5}, {145, 168, 5}
	};
	static const AnimationState lizStates[] = {{0, 0, 0}, {5, 5, 1}, {1, 4, 1}, {11, 14, 0}, {16, 43, 0}};
	vm._actors[kZelssius].setStates(zelssiusStates);
	vm._actors[kSleepingLiz].setStates(lizStates);
	if (vm._state.flags[kChapter6Phase600])
		vm._actors[kZelssius].set(kZelssiusSits);
	restInLaboratory(vm, kZelssius);
	restInLaboratory(vm, kSleepingLiz);
}

void Scene601::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool below = !vm._room.hasPlayer && flags[kLoweredCage601];
	vm._map.change(RoomMap::kHotspot, kCageSpot, below ? 0 : kCageSpot);
	vm._map.change(RoomMap::kHotspot, kLoweredCageSpot, below ? kCageSpot : 0);
	vm._room.hotspots[kCageSpot].markerPoint.y = below ? 448 : 138;
	vm._room.hotspots[kZelssiusPlaceSpot].nameVariant = vm._room.hasPlayer ? 2 : flags[kTalkedToZelssius601];
}

void Scene601::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way == 1) {
		vm._state.flags[kVisitedRoom601] = 1;
		// Nobody is there, but the steps are as loud as from that place.
		vm.placePlayer(Common::Point(752, 903), 3);
		vm._actors[kZelssius].set(kZelssiusTalks);
		vm._sceneValues[kZelssiusCalled] = 1;
		vm.playMovie("VF01");
		// The music of the zeppelin ends, also when the player does not want to see the movie.
		vm._musics[kLastMusic].fadeOut(3000);
		vm.playNoise(0, 1, 0.5f);
		vm.say(0, 50);
		vm._sceneValues[kDanCalled] = 1;
		vm.waitForActors();
		vm.say(0, 51);
		vm._sceneValues[kDanCalled] = 0;
		vm.showGoal(31, TextStore::textId(vm._room.id, 0, 52));
		vm.say(0, 53);
		vm._sceneValues[kZelssiusCalled] = 0;
		vm.waitForActor(kZelssius, kZelssiusIsAway);
		vm._sceneValues[kFlyCalled] = 1;
		vm.waitForActors();
		vm.say(0, 54);
		vm._sceneValues[kDanCalled] = 1;
		vm.waitForActors();
		vm.say(0, 55);
		return;
	}
	if (way == 2 || atOnce) {
		vm.comeIn(way, atOnce);
		return;
	}
	vm.comeIn(way, true);
	if (way == 4) {
		comeDownStairs(vm);
		return;
	}
	// The door opens before one sees Dan.
	vm.hold(kComeInChunk, 0);
	vm._actors[kLaboratoryDoor].set(kDoorOpens);
	vm.wait(9 * NextBigThingEngine::kFrameTime);
	vm.animate(kComeInChunk, 1, 10);
	vm.playStep(0.88f);
	vm.animate(kComeInChunk, 11, 17);
	vm.playStep(0.85f);
	vm.animate(kComeInChunk, 18, 27);
	vm._actors[kLaboratoryDoor].set(kDoorCloses);
	vm.animate(kComeInChunk, 28, 28);
	vm.playStep(0.89f);
	vm.animate(kComeInChunk, 29, 29);
	vm.waitForActor(kLaboratoryDoor, kDoorIsClosed);
}

void Scene601::draw(NextBigThingEngine &vm) const {
	const Actor &dan = vm._actors[kTiedDan], &fly = vm._actors[kCagedFly], &zelssius = vm._actors[kZelssius];
	const bool below = !vm._room.hasPlayer && vm._state.flags[kLoweredCage601], moves = fly.state() >= kCageGoesDown;
	// The lever moves with whoever pulls it.
	uint lever = below || fly.state() == kCageGoesDown ? 76 : 72;
	if (dan.state() == kDanPullsLever)
		lever = CLIP<uint>(dan.frame(), 72, 76);
	else if (zelssius.state() == kZelssiusPullsLever)
		lever = MIN<uint>(zelssius.frame(), 105);
	// The leg is not on the table any more. The original has this picture too, but it never gets on the screen.
	if (vm._room.hasPlayer)
		vm.drawAnimation(kTableChunk, 0);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevatorDoor].frame());
	vm.drawAnimation(kLeverChunk, lever);
	vm.drawAnimation(kCageChunk, moves ? fly.frame() : below ? 71 : 60);
	vm.drawAnimation(kDoorChunk, vm._actors[kLaboratoryDoor].frame());
	vm.drawAnimation(kChairChunk, vm._room.hasPlayer ? 2 : 0);
	if (!vm._room.hasPlayer)
		drawCaptives(vm);
	else if (vm._state.flags[kChapter6Phase600] == 1)
		vm.drawAnimation(kSleepingLizChunk, vm._actors[kSleepingLiz].frame());
	vm.drawActor(false);
	vm.drawAnimation(kZelssiusChunk,
		zelssius.frame() + (zelssius.state() == kZelssiusTalks ? vm.face(vm._speaking && vm._speaker == kZelssiusSpeaker) : 0));
}

bool Scene601::isCovered(byte cover, Common::Point position, byte zone) const {
	switch (cover) {
	case 4: return zone == 1 || zone == 5 || (zone == 3 && position.y < 890);
	case 5: return zone == 1 || zone == 5;
	default: return true;
	}
}

void Scene601::drawCaptives(NextBigThingEngine &vm) {
	const Actor &dan = vm._actors[kTiedDan], &fly = vm._actors[kCagedFly];
	const byte pose = dan.state();
	const bool listens = fly.state() == kFlyListens || fly.state() == kBelow + kFlyListens;
	vm.drawAnimation(kCagedFlyChunk, fly.frame() + (listens ? vm.face(vm._speaking && vm._speaker == kFlySpeaker) : 0));
	// The strap of a foot opens, and in the end the one of a hand too.
	uint straps = vm._state.flags[kAsked601_82_5] ? 50 : 45;
	if (pose >= kDanFreesHand)
		straps = dan.frame();
	else if (pose == kDanFreesFoot || pose == kDanHasFootFree)
		straps = CLIP<uint>(dan.frame(), straps, 50);
	vm.drawAnimation(kStrapsChunk, straps);
	// The saliva of Fly flies there, and the last time it stays.
	if ((fly.state() == kFlySpits && fly.frame() > 53) || (fly.state() == kBelow + kFlySpits && fly.frame() > 126))
		vm.drawAnimation(kSpitChunk, fly.frame());
	else if (pose >= kDanFreesHand)
		vm.drawAnimation(kSpitChunk, 131);
	vm.drawAnimation(kTiedDanChunk,
		dan.frame() + (pose == kDanIsTied || pose == kDanHasFootFree ? vm.face(vm.isPlayerTalking()) : 0));
}

bool Scene601::areActorsStill(const NextBigThingEngine &vm) const {
	// Whoever has been called is ready to talk, and nobody is at the lever.
	const byte dan = vm._actors[kTiedDan].state(), fly = vm._actors[kCagedFly].state(), zelssius = vm._actors[kZelssius].state();
	return (!isCalled(vm, kDanCalled) || dan == kDanIsTied || dan == kDanHasFootFree || dan == kDanHasHandFree) &&
		(!isCalled(vm, kFlyCalled) || fly == kFlyListens || fly == kBelow + kFlyListens) &&
		(!isCalled(vm, kZelssiusCalled) || zelssius == kZelssiusTalks) && zelssius != kZelssiusPullsLever;
}

void Scene601::restInLaboratory(NextBigThingEngine &vm, uint who) {
	// For how long each one stays as it is, before it moves by itself.
	static const byte least[] = {30, 50, 30, 30}, more[] = {49, 124, 99, 149};
	vm._actors[who].pause(least[who] + vm._random.getRandomNumber(more[who]));
}

void Scene601::advanceCagedFly(NextBigThingEngine &vm) {
	Actor &fly = vm._actors[kCagedFly];
	const byte state = fly.state(), place = state < kBelow ? 0 : kBelow;
	const bool called = isCalled(vm, kFlyCalled);
	if (state == place + kFlyListens) {
		if (!called)
			fly.set(place + kFlyTurnsAway);
		return;
	}
	if (state == place + kFlyWaits) {
		if (called)
			fly.set(place + kFlyTurns);
		else if (!fly.isPaused())
			fly.set(place + kFlyScratches + vm._random.getRandomBit());
		return;
	}
	fly.advance();
	if (fly.state() == kFlyWaits || fly.state() == kBelow + kFlyWaits)
		restInLaboratory(vm, kCagedFly);
	if (state >= kCageGoesDown && fly.state() != state) {
		vm._state.flags[kLoweredCage601] = state == kCageGoesDown;
		updateRoom(vm);
	}
}

void Scene601::advanceTiedDan(NextBigThingEngine &vm) {
	Actor &dan = vm._actors[kTiedDan];
	if (dan.state() == kDanIsTied) {
		if (vm.isPlayerTalking() || isCalled(vm, kDanCalled))
			return;
		if (!vm._state.flags[kAsked601_82_5]) {
			if (!dan.isPaused())
				dan.set(kDanStruggles + vm._random.getRandomBit());
		} else if (vm._actors[kZelssius].state() == kZelssiusIsAway) {
			dan.set(kDanFreesFoot);
		}
		return;
	}
	if (dan.state() == kDanHidesFoot && dan.isAtEnd())
		vm.playStep(0.35f, 2);
	dan.advance();
	if (dan.state() == kDanIsTied)
		restInLaboratory(vm, kTiedDan);
	else if (dan.state() == kDanPullsLever && dan.frame() == 77)
		vm._actors[kCagedFly].set(kCageGoesDown);
}

void Scene601::advanceZelssius(NextBigThingEngine &vm) {
	static const struct {
		byte frame;
		float side;
	} steps[] = {
		{25, 0.33f}, {31, 0.35f}, {37, 0.36f}, {65, 0.37f}, {70, 0.37f}, {75, 0.35f}, {80, 0.34f}, {85, 0.34f}, {114, 0.36f},
		{119, 0.36f}, {124, 0.34f}, {129, 0.33f}
	};
	Actor &zelssius = vm._actors[kZelssius];
	switch (zelssius.state()) {
	case kZelssiusIsAway:
		if (isCalled(vm, kZelssiusCalled))
			zelssius.set(kZelssiusComes);
		return;
	case kZelssiusTalks:
		if (!isCalled(vm, kZelssiusCalled))
			zelssius.set(kZelssiusLeaves);
		return;
	case kZelssiusSits:
		if (!zelssius.isPaused())
			zelssius.set(kZelssiusSits + (vm._random.getRandomNumber(99) < 10 ? 1 : 2));
		return;
	default:
		break;
	}
	zelssius.advance();
	if (zelssius.state() == kZelssiusSits)
		restInLaboratory(vm, kZelssius);
	else if (zelssius.state() == kZelssiusPullsLever && zelssius.frame() == 106)
		vm._actors[kCagedFly].set(kCageGoesUp);
	for (const auto &step : steps) {
		if (zelssius.frame() == step.frame)
			vm.playStep(step.side, 0);
	}
}

void Scene601::advanceSleepingLiz(NextBigThingEngine &vm) {
	Actor &liz = vm._actors[kSleepingLiz];
	if (liz.state() == kLizSleeps) {
		if (!liz.isPaused())
			liz.set(vm._random.getRandomBit() ? kLizTurns : kLizDreams);
	} else if (liz.state() == kLizSleepsOnSide) {
		if (!liz.isPaused())
			liz.set(kLizTurnsBack);
	} else {
		liz.advance();
		if (liz.state() == kLizSleeps || liz.state() == kLizSleepsOnSide)
			restInLaboratory(vm, kSleepingLiz);
	}
}

void Scene601::advance(NextBigThingEngine &vm) const {
	static const struct {
		byte actor, state, frame, sample;
		float side;
	} noises[] = {
		{kTiedDan, kDanStruggles, 20, 24, 0.23f}, {kTiedDan, kDanStruggles + 1, 30, 25, 0.23f},
		{kTiedDan, kDanPullsLever, 72, 23, 0.35f}, {kTiedDan, kDanFreesHand, 88, 31, 0.35f},
		{kCagedFly, kFlySpits, 52, 30, 0.45f}, {kCagedFly, kFlyScratches, 25, 26, 0.35f},
		{kCagedFly, kFlyRubsHands, 35, 27, 0.35f},
		{kCagedFly, kBelow + kFlySpits, 123, 30, 0.45f}, {kCagedFly, kBelow + kFlySpits, 131, 32, 0.45f},
		{kCagedFly, kBelow + kFlyScratches, 98, 26, 0.35f}, {kCagedFly, kBelow + kFlyRubsHands, 108, 27, 0.35f},
		{kCagedFly, kCageGoesDown, 62, 28, 0.35f}, {kCagedFly, kCageGoesUp, 68, 29, 0.35f},
		{kZelssius, kZelssiusPullsLever, 102, 23, 0.23f},
		{kLaboratoryDoor, kDoorOpens, 5, 34, 0.9f}, {kLaboratoryDoor, kDoorCloses, 16, 35, 0.9f},
		{kLaboratoryDoor, kDoorCloses, 13, 34, 0.9f}, {kElevatorDoor, kDoorOpens, 2, 33, 0.72f},
		{kElevatorDoor, kDoorCloses, 23, 33, 0.72f}
	};
	if (vm._room.hasPlayer) {
		advanceSleepingLiz(vm);
	} else {
		advanceTiedDan(vm);
		advanceCagedFly(vm);
	}
	advanceZelssius(vm);
	vm._actors[kLaboratoryDoor].advance();
	vm._actors[kElevatorDoor].advance();
	for (const auto &noise : noises) {
		if (vm._actors[noise.actor].state() == noise.state && vm._actors[noise.actor].frame() == noise.frame)
			vm.playEffect(noise.sample, noise.side);
	}
}

void Scene601::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	const bool tied = !vm._room.hasPlayer;
	if (tied) {
		// Dan stops moving, and he has not called the others yet.
		vm._sceneValues[kDanCalled] = 1;
		vm._sceneValues[kFlyCalled] = vm._sceneValues[kZelssiusCalled] = 0;
		vm.waitForActors();
	}
	switch (spot) {
	case kZelssiusPlaceSpot:
		if (verb == kLook)
			lookForZelssius(vm);
		else
			talkToZelssius(vm);
		break;
	case kDoorSpot:
		if (tied) {
			// The original forgets the second line, and says the first one for both.
			vm.say(verb == kLook ? 3 : 4, 0);
			break;
		}
		if (!vm._atOnce) {
			vm.animate(kGoOutChunk, 1, 3);
			vm._actors[kLaboratoryDoor].set(kDoorOpens);
			vm.animate(kGoOutChunk, 4, 21);
			vm.playStep(0.88f);
			vm.animate(kGoOutChunk, 22, 27);
			vm.playStep(0.84f);
			vm.animate(kGoOutChunk, 28, 40);
		}
		vm.enter(kCaveBridge, 1, vm._atOnce);
		break;
	case kElevatorSpot:
		if (tied) {
			if (verb == kLook)
				vm.say(5, vm.nextLine(kSeenElevator601, 3));
			else
				vm.say(6, vm.nextLine(kWentToElevator601, 2));
			break;
		}
		if (!vm._atOnce)
			climbStairs(vm);
		vm.enter(kCorridor, 1, vm._atOnce);
		break;
	case kCageSpot:
		cageAction(vm, verb, item);
		break;
	case kLeverSpot:
		leverAction(vm, verb);
		break;
	case kSwitchSpot:
		switchAction(vm, verb);
		break;
	case kLegSpot:
		if (verb == kLook)
			vm.say(13, vm.nextLine(kSeenLeg601, 2));
		else
			vm.say(14, vm.nextLine(kUsedLeg601, 2));
		break;
	case kLizSpot:
		sleepingLizAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene601::climbStairs(NextBigThingEngine &vm) {
	// Dan fades away on the stairs, and comes back near the elevator.
	vm.animate(kStairsChunk, 1, 4);
	vm.playStep(0.62f, 1);
	vm.animate(kStairsChunk, 5, 9);
	vm.playStep(0.6f, 1, false, 0.7f);
	vm.animate(kStairsChunk, 10, 14);
	vm.playStep(0.58f, 1, false, 0.5f);
	vm.animate(kStairsChunk, 15, 19);
	vm.playStep(0.56f, 1, false, 0.3f);
	vm.animate(kStairsChunk, 20, 27);
	vm._actors[kElevatorDoor].set(kDoorOpens);
	vm.playStep(0.6f, 1, false, 0.5f);
	vm.animate(kGoIntoElevatorChunk, 1, 6);
	vm.playStep(0.65f, 1, false, 0.6f);
	vm.animate(kGoIntoElevatorChunk, 7, 12);
	vm.playStep(0.69f, 1, false, 0.7f);
	vm.animate(kGoIntoElevatorChunk, 13, 17);
	vm.playStep(0.72f, 1, false, 0.8f);
	vm.animate(kGoIntoElevatorChunk, 18, 22);
	vm.playStep(0.8f, 1);
	vm.animate(kGoIntoElevatorChunk, 23, 25);
}

void Scene601::comeDownStairs(NextBigThingEngine &vm) {
	vm._actors[kElevatorDoor].set(kDoorCloses);
	vm.animate(kLeaveElevatorChunk, 1, 6);
	vm.playStep(0.71f, 1);
	vm.animate(kLeaveElevatorChunk, 7, 12);
	vm.playStep(0.68f, 1, false, 0.8f);
	vm.animate(kLeaveElevatorChunk, 13, 18);
	vm.playStep(0.64f, 1, false, 0.6f);
	vm.animate(kLeaveElevatorChunk, 19, 23);
	vm.playStep(0.6f, 1, false, 0.4f);
	vm.animate(kLeaveElevatorChunk, 24, 25);
	vm.animate(kStairsChunk, 29, 34);
	vm.playStep(0.54f, 1, false, 0.5f);
	vm.animate(kStairsChunk, 35, 40);
	vm.playStep(0.57f, 1, false, 0.6f);
	vm.animate(kStairsChunk, 41, 46);
	vm.playStep(0.6f, 1, false, 0.7f);
	vm.animate(kStairsChunk, 47, 52);
	vm.playStep(0.63f, 0, false, 0.8f);
	vm.animate(kStairsChunk, 53, 55);
	vm.playStep(0.63f, 0);
	vm.animate(kStairsChunk, 56, 56);
}

void Scene601::cageAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (vm._room.hasPlayer) {
			if (verb == kLook)
				vm.say(7, 3 + laterLine(flags[kSeenProfessorFly601], 3, vm._random));
			else
				vm.say(8, laterLine(flags[kTalkedToProfessorFly601], 1, vm._random));
		} else if (verb == kLook) {
			vm.say(7, vm.nextLineAfter(kSeenProfessorFly601, flags[kAsked601_82_5]));
		} else {
			talkToCagedFly(vm);
		}
		break;
	case kRoboticBat:
		vm.say(16, 0);
		break;
	case kReallyBigThing:
		vm.say(18, 0);
		break;
	case kChipExtractor:
		vm.say(19, 0);
		break;
	default:
		vm.say(17, 0);
		break;
	}
}

void Scene601::leverAction(NextBigThingEngine &vm, Verb verb) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenLever601], &used = flags[kUsedLever601];
	if (vm._room.hasPlayer) {
		if (verb == kLook) {
			vm.say(9, seen < 4 ? 3 : 1 + 2 * vm._random.getRandomBit());
			seen = 4;
		} else {
			vm.say(10, 6 + laterLine(used, 3, vm._random));
		}
	} else if (verb == kLook) {
		vm.say(9, vm.nextLineAfter(kSeenLever601, flags[kAsked601_82_5]));
	} else if (!flags[kAsked601_82_5]) {
		vm.say(10, vm.nextLine(kUsedLever601, 2));
	} else if (used == 3) {
		vm.say(10, 5);
	} else {
		// Dan can only reach it with his foot.
		vm._sceneValues[kDanCalled] = 0;
		vm.waitForActor(kTiedDan, kDanHasFootFree);
		vm._sceneValues[kDanCalled] = 1;
		vm.say(10, 2);
		vm._actors[kTiedDan].set(kDanPullsLever);
		vm.waitForActors();
		vm._sceneValues[kFlyCalled] = 1;
		vm.waitForActors();
		vm.say(10, 3);
		vm._sceneValues[kFlyCalled] = 0;
		vm.say(10, 4);
		used = 3;
	}
}

void Scene601::switchAction(NextBigThingEngine &vm, Verb verb) {
	byte &used = vm._state.flags[kUsedSwitch601];
	if (verb == kLook) {
		vm.say(11, used < 3 ? vm.nextLine(kSeenSwitch601, 2) : 2);
	} else if (!vm._room.hasPlayer) {
		vm.say(12, vm.nextLine(kUsedSwitch601, 2));
	} else if (used == 3) {
		vm.say(12, 3);
	} else {
		vm.walkToSpot(kSwitchSpot);
		vm._musics[kLaboratoryMusic].fadeTo(0, 2000);
		vm.animate(kPressSwitchChunk, 1, 6);
		vm.playMovie("VF15");
		vm._musics[kLaboratoryMusic].fadeTo(kMusicVolume, 4000);
		vm.placePlayer(vm._room.hotspots[kSwitchSpot].walkPoint, 5);
		used = 3;
		vm.say(12, 2);
	}
}

void Scene601::sleepingLizAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem: {
		// When Dan has the tickets he does not ask for them any more.
		const uint row = verb == kLook ? 20 : 21;
		const Flag flag = verb == kLook ? kSeenLiz601 : kTalkedToLiz601;
		byte &count = vm._state.flags[flag];
		if (!vm.hasItem(kReallyBigThing)) {
			vm.say(row, vm.nextLine(flag, 2));
		} else {
			vm.say(row, count < 3 ? 2 : 1 + vm._random.getRandomBit());
			count = 3;
		}
		break;
	}
	case kRoboticBat:
		vm.say(22, 0);
		break;
	case kBracelet:
		vm.say(23, 0);
		break;
	default:
		vm.say(24, 0);
		break;
	}
}

void Scene601::setUpCagedFlyDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool dry = flags[kFlyIsDry601];
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, false, 0, 82, 0, 83, 0);
	vm._dialogue.setOption(0, 1, false, 0, 82, 1, 83, 1);
	vm._dialogue.setOption(0, 2, false, 0, 82, 4, 83, 4);
	vm._dialogue.setOption(0, 3, false, Dialogue::kEnd, 82, 5, 83, 5);
	if (!flags[kAsked601_82_0]) {
		vm._dialogue.showOption(0, 0);
	} else if (!flags[kAsked601_82_1]) {
		vm._dialogue.showOption(0, 1);
	} else if (!flags[kAsked601_82_4]) {
		vm._dialogue.showOption(0, 2);
	} else if (!flags[kAsked601_82_5]) {
		vm._dialogue.showOption(0, 3);
	} else {
		// He is too far, until the cage is down. Then he has no more saliva.
		const uint refusals = flags[kAsked601_82_12], excuse = refusals < 2 ? refusals : vm._random.getRandomBit();
		vm._dialogue.setOption(0, 4, true, 0, 82, 12, 83, 12 + (!flags[kLoweredCage601] ? excuse : dry ? 3 : 2));
	}
	vm._dialogue.setOption(0, 5, flags[kAsked601_82_1] && !flags[kAsked601_82_20], 0, 82, 20, 83, 20);
	vm._dialogue.setOption(0, 6, flags[kAsked601_82_20] && dry, 1, 82, 21);
	vm._dialogue.setOption(0, 7, true, 0, 82, 22, 83, 23);
	vm._dialogue.setOption(0, 8, false, 0, 82, 25, 83, 25);
	vm._dialogue.setOption(0, 9, false, 0, 82, 30, 83, 30);
	vm._dialogue.setOption(0, 10, false, 0, 82, 31, 83, 31);
	vm._dialogue.setOption(0, 11, false, 0, 82, 34, 83, 34);
	if (!flags[kAsked601_82_30])
		vm._dialogue.showOption(0, 9);
	else if (!flags[kAsked601_82_31])
		vm._dialogue.showOption(0, 10);
	else
		vm._dialogue.showOption(0, 9 + vm._random.getRandomNumber(flags[kAsked601_82_5] ? 2 : 1));
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 82, dry ? 40 + vm._random.getRandomBit() : 40);
	for (uint i = 0; i < 4; ++i)
		vm._dialogue.setOption(1, i, true, 1, 84, 50 + i, 85, 50 + i);
	vm._dialogue.setOption(1, 19, true, 0, 84, 55);
}

void Scene601::talkToCagedFly(NextBigThingEngine &vm) {
	setUpCagedFlyDialogue(vm);
	vm._sceneValues[kFlyCalled] = 1;
	vm.say(80, 0);
	vm.waitForActors();
	vm.say(81, 0);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(82, vm._state.flags[kFlyIsDry601] ? 40 + vm._random.getRandomBit() : 40);
			break;
		}
		cagedFlyReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._state.flags[kTalkedToProfessorFly601] = 1;
}

void Scene601::cagedFlyReply(NextBigThingEngine &vm, uint menu, uint option) {
	static const Flag insults[] = {kAsked601_84_50, kAsked601_84_51, kAsked601_84_52, kAsked601_84_53};
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
		flags[kAsked601_82_0] = 1;
		vm._dialogue.showOption(0, 1);
		break;
	case 1:
		vm.say(82, 2);
		vm.say(83, 2);
		vm.say(82, 3);
		flags[kAsked601_82_1] = 1;
		vm._dialogue.showOption(0, 2);
		vm._dialogue.showOption(0, 5);
		break;
	case 2:
		flags[kAsked601_82_4] = 1;
		vm._dialogue.showOption(0, 3);
		break;
	case 3:
		// Dan wants a hand free, and gets a foot.
		vm.say(82, 6);
		vm.say(83, 6);
		vm.say(82, 7);
		vm._actors[kCagedFly].set(kFlySpits);
		vm.waitForActors();
		vm.playEffect(32, 0.45f);
		vm.wait(800);
		vm.say(82, 10);
		vm.playEffect(31, 0.35f);
		vm._actors[kTiedDan].set(kDanFreesFoot);
		vm.say(83, 11);
		flags[kAsked601_82_5] = 1;
		break;
	case 4:
		if (!flags[kLoweredCage601]) {
			flags[kAsked601_82_12] = MIN(2, flags[kAsked601_82_12] + 1);
		} else if (!flags[kFlyIsDry601]) {
			vm.say(82, 15);
			vm.say(83, 15);
			flags[kFlyIsDry601] = 1;
		}
		break;
	case 5:
		flags[kAsked601_82_20] = 1;
		break;
	case 7:
		if (!flags[kAsked601_82_22] || vm._random.getRandomNumber(99) < 25) {
			vm.say(82, 24);
			vm.say(83, 24);
			flags[kAsked601_82_22] = 1;
		}
		vm._dialogue.showOption(0, 8);
		break;
	case 9:
		flags[kAsked601_82_30] = 1;
		break;
	case 10:
		if (!flags[kAsked601_82_31] || vm._random.getRandomNumber(99) < 25) {
			vm.say(82, 32);
			vm.say(83, 32);
			flags[kAsked601_82_31] = 1;
		}
		vm.say(82, 33);
		break;
	case 11:
		vm.say(82, 35);
		vm.say(83, 35);
		break;
	case 100:
	case 101:
	case 102:
	case 103: {
		flags[insults[option]] = 1;
		bool all = true;
		for (Flag insult : insults)
			all &= flags[insult] != 0;
		if (!all)
			break;
		// No insult works. Dan gives up, and another time he can start again.
		vm.say(84, 54);
		for (Flag insult : insults)
			flags[insult] = 0;
		vm._dialogue.setOption(1, option, true, 0, 84, 50 + option);
		break;
	}
	default:
		break;
	}
}

void Scene601::lookForZelssius(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	byte &seen = vm._state.flags[kSeenZelssiusPlace601];
	if (!flags[kTalkedToZelssius601]) {
		vm.say(1, 0);
	} else if (flags[kAsked601_82_5]) {
		vm.say(1, seen < 4 ? 3 : 1 + vm._random.getRandomNumber(2));
		seen = 4;
	} else {
		seen = MAX<byte>(seen, 1);
		vm.say(1, seen < 3 ? seen++ : 1 + vm._random.getRandomBit());
	}
}

void Scene601::setUpZelssiusDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	for (uint i = 0; i < ARRAYSIZE(zelssiusQuestions); ++i)
		vm._dialogue.setOption(0, i, false, Dialogue::kEnd, 92, zelssiusQuestions[i].variant, 93, zelssiusQuestions[i].variant);
	// The next question, the one about the leg, and any others until there are two of them.
	uint next = 0, more = 2;
	while (next < kLegQuestion && flags[zelssiusQuestions[next].asked])
		++next;
	if (next < kLegQuestion) {
		vm._dialogue.showOption(0, next);
		--more;
	}
	const bool leg = flags[kUsedLeg601];
	if (leg && !flags[kAsked601_92_5]) {
		vm._dialogue.showOption(0, kLegQuestion);
		--more;
	}
	vm._dialogue.showOptions(0, more, leg ? kLegQuestion + 1 : kLegQuestion, vm._random);
	if (flags[kLoweredCage601])
		vm._dialogue.setOption(0, kBetrayFly, true, Dialogue::kEnd, 92, 21, 93, 21);
	else
		vm._dialogue.setOption(0, kSendAway, true, Dialogue::kEnd, 92, 20, 93, 20);
}

void Scene601::talkToZelssius(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	setUpZelssiusDialogue(vm);
	if (vm._actors[kTiedDan].state() == kDanHasFootFree) {
		vm._actors[kTiedDan].set(kDanHidesFoot);
		vm.waitForActors();
	}
	const bool first = !flags[kTalkedToZelssius601];
	vm.say(90, first ? 0 : 2);
	vm._sceneValues[kZelssiusCalled] = 1;
	vm.waitForActors();
	if (first) {
		vm.say(91, 0);
		vm.say(90, 1);
		flags[kTalkedToZelssius601] = 1;
		updateRoom(vm);
	}
	vm.say(91, 1);
	// He only answers once.
	const int option = vm.choose();
	if (option < 0) {
		vm.say(92, 20);
		vm.say(93, 20);
	} else if (option <= kLegQuestion) {
		flags[zelssiusQuestions[option].asked] = 1;
		vm.say(95, 10 + vm.nextLine(kZelssiusAnswers601, 3));
	} else if (option == kBetrayFly) {
		escapeFromLaboratory(vm);
	}
}

void Scene601::escapeFromLaboratory(NextBigThingEngine &vm) {
	vm.say(92, 22);
	vm.say(93, 22);
	vm.say(92, 23);
	vm.say(93, 23);
	vm.playMovie("VF03");
	vm._sceneValues[kZelssiusCalled] = 0;
	vm._actors[kZelssius].set(kZelssiusPullsLever);
	vm.waitForActors();
	// Now Fly is angry.
	vm._sceneValues[kFlyCalled] = 1;
	vm.say(92, 30);
	vm._sceneValues[kDanCalled] = 0;
	vm._actors[kTiedDan].set(kDanFreesFoot);
	vm.waitForActors();
	vm.say(93, 30);
	vm._sceneValues[kDanCalled] = 1;
	vm.waitForActors();
	vm.say(92, 31);
	vm.say(93, 31);
	vm._sceneValues[kFlyCalled] = 0;
	vm._actors[kTiedDan].set(kDanPullsLever);
	vm.waitForActors();
	vm._sceneValues[kFlyCalled] = 1;
	vm.say(92, 33);
	vm.waitForActors();
	vm._actors[kCagedFly].set(kBelow + kFlySpits);
	vm.waitForActors();
	vm._actors[kTiedDan].set(kDanFreesHand);
	vm.waitForActors();
	vm._state.flags[kChapter6Phase600] = 1;
	vm.showGoal(31, TextStore::textId(vm._room.id, 93, 40));
	vm._musics[kLaboratoryMusic].fadeOut(2500);
	vm.playMovie("VF05");
	vm.startChapter5(false);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
