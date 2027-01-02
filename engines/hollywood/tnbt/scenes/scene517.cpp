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

enum { kElevatorChunk = 4, kOtherLizChunk, kLizChunk, kSearchToolsChunk, kSearchBagChunk, kBagChunk };
// After the last box there is the moment when the other Liz comes back, that is an action too.
enum {
	kElevatorSpot = 1, kOtherLizSpot, kCactusSpot, kTableSpot, kFirstBoxSpot, kSilentBoxSpot = 9, kToolsSpot = 14, kBagSpot,
	kPaperBoxSpot, kStreetlightBoxSpot = 20, kLastBoxSpot = 30, kOtherLizReturns
};
enum { kOtherLizCalled, kOtherLizGesture, kStepsToReturn };
enum { kOtherLiz, kTalkingLiz };
enum { kOtherLizSpeaker = 35 };

// The other Liz reads her script, turns to Liz when she speaks to her, and goes away to look for some makeup.
enum {
	kHoldsScript, kReads, kTurnsPage, kLooksUp, kLooksAhead, kLooksDown, kTurnsToLiz, kLooksAtLiz, kTurnsToScript, kGoesAway,
	kIsAway, kComesBack
};
// While they talk Liz stands in three ways.
enum {
	kLizIsSilent, kLizComesNearer, kLizStands, kLizDrawsBack, kLizRaisesHand, kLizHasHandOnHip, kLizLowersHand,
	kLizTurnsAside, kLizStandsAside, kLizTurnsAhead
};
enum { kClosedBag = 8 };

class Scene517 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 785; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	uint musicChannel() const override { return kFilmSetMusic; }
	uint musicPiece(const NextBigThingEngine &) const override { return 3; }
	bool isInElevator(Common::Point place) const override { return place.y < 785; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void waitForOtherLiz(NextBigThingEngine &vm);
	static void advanceOtherLiz(NextBigThingEngine &vm);
	static void advanceTalkingLiz(NextBigThingEngine &vm);
	static void meetOtherLiz(NextBigThingEngine &vm);
	static void askOtherLiz(NextBigThingEngine &vm, uint row, uint variant);
	static void leaveOtherLiz(NextBigThingEngine &vm);
	static void welcomeOtherLiz(NextBigThingEngine &vm);
	static void otherLizAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void toolsAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void otherLizsBagAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToOtherLiz(NextBigThingEngine &vm);
	static void setUpOtherLizDialogue(NextBigThingEngine &vm);
	static void otherLizReply(NextBigThingEngine &vm, uint menu, uint option);
	static void sendOtherLizAway(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 1832, 777, 5, 0, 1717, 814, 5}};

static const Scene517 kOtherFilmSetScene;

const Room kScene517 = {
	kOtherFilmSet, 2, {0, 0, 1776, 0}, {10}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kOtherFilmSetScene
};

void Scene517::init(NextBigThingEngine &vm) const {
	static const AnimationState otherLizStates[] = {
		{0, 0, 0}, {1, 43, 0}, {45, 54, 0}, {55, 58, 4}, {59, 59, 4}, {58, 55, 0}, {79, 82, 7}, {83, 83, 7}, {82, 79, 0},
		{103, 140, 10}, {140, 140, 10}, {142, 181, 0}
	};
	static const AnimationState lizStates[] = {
		{0, 0, 0}, {0, 2, 2}, {3, 3, 2}, {2, 0, 0}, {22, 24, 5}, {25, 25, 5}, {63, 65, 2}, {67, 72, 8}, {73, 73, 8}, {111, 113, 2}
	};
	vm.setUpElevator();
	vm._actors[kOtherLiz].setStates(otherLizStates);
	vm._actors[kTalkingLiz].setStates(lizStates);
	if (vm._state.flags[kOtherLizIsOut517])
		waitForOtherLiz(vm);
	vm._map.change(RoomMap::kZone, 4, 0);
	vm._map.change(RoomMap::kZone, 5, 0);
	// The names are in another order.
	RoomInfo::Hotspot *hotspots = vm._room.hotspots;
	hotspots[kToolsSpot].name = kCactusSpot;
	hotspots[kBagSpot].name = kTableSpot;
	hotspots[kCactusSpot].name = kFirstBoxSpot;
	hotspots[kTableSpot].name = kFirstBoxSpot + 1;
	for (uint spot = kFirstBoxSpot; spot < kLastBoxSpot; ++spot) {
		if (spot != kToolsSpot && spot != kBagSpot)
			hotspots[spot].name = spot + 12;
	}
	updateRoom(vm);
}

void Scene517::updateRoom(NextBigThingEngine &vm) {
	// Liz does not leave while the other one is out.
	const bool alone = vm._state.flags[kOtherLizIsOut517];
	RoomInfo::Hotspot &elevator = vm._room.hotspots[kElevatorSpot];
	vm._map.change(RoomMap::kHotspot, kOtherLizSpot, alone ? 0 : kOtherLizSpot);
	elevator.leavesAtOnce = !alone;
	elevator.approaches[kGo] = alone ? RoomInfo::kTurn : RoomInfo::kWalk;
}

void Scene517::waitForOtherLiz(NextBigThingEngine &vm) {
	// She comes back after ten seconds.
	vm._actors[kOtherLiz].set(kIsAway);
	vm._sceneValues[kStepsToReturn] = 10000 / NextBigThingEngine::kFrameTime;
}

void Scene517::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	// They look at each other for a while before they find something to say.
	static const uint16 pauses[][2] = {
		{500, 1000}, {1000, 1000}, {1000, 1500}, {1000, 1000}, {500, 500}, {0, 500}, {500, 500}, {0, 0}
	};
	Actor &otherLiz = vm._actors[kOtherLiz];
	if (way == 1) {
		vm.comeFromElevator(atOnce);
		return;
	}
	// The second part of the dream starts here.
	vm._state.flags[kVisitedRoom517] = 1;
	vm.playMovie("VE51");
	vm.placePlayer(Common::Point(915, 945), 7);
	vm.say(0, 3);
	vm.wait(160);
	vm.say(0, 4);
	vm.walkToSpot(kOtherLizSpot);
	meetOtherLiz(vm);
	for (uint i = 0; i < ARRAYSIZE(pauses); ++i) {
		vm.say(90, i);
		vm.wait(pauses[i][0]);
		if (i < 2)
			vm.waitForActor(kOtherLiz, i ? kLooksAtLiz : kHoldsScript);
		vm.say(91, i);
		if (!i)
			otherLiz.set(kTurnsToLiz);
		vm.wait(pauses[i][1]);
	}
	vm.showGoal(28, TextStore::textId(vm._room.id, 91, 10));
	vm._actors[kTalkingLiz].set(kLizIsSilent);
	vm._animation = -1;
	otherLiz.set(kHoldsScript);
	vm._sceneValues[kOtherLizCalled] = 0;
}

void Scene517::draw(NextBigThingEngine &vm) const {
	const Actor &otherLiz = vm._actors[kOtherLiz];
	const bool talks = vm._speaking && vm._speaker == kOtherLizSpeaker;
	uint frame = otherLiz.frame();
	if (otherLiz.state() == kHoldsScript)
		frame = 60 + vm.face(talks);
	else if (otherLiz.state() == kLooksAtLiz)
		frame += vm.face(talks);
	else if (otherLiz.state() == kLooksAhead && vm.isBlinking())
		frame = 78;
	vm.drawActor(true);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(kOtherLizChunk, frame);
	vm.drawAnimation(kBagChunk, vm._animation == kSearchBagChunk ? MAX<uint>(vm._frame, kClosedBag) : (uint)kClosedBag);
	vm.drawActor(false);
}

void Scene517::advance(NextBigThingEngine &vm) const {
	vm.advanceElevator(0.82f);
	advanceOtherLiz(vm);
	advanceTalkingLiz(vm);
	if (vm._state.flags[kOtherLizIsOut517] && !vm._busy && !vm._action.spot && --vm._sceneValues[kStepsToReturn] <= 0)
		vm._action.spot = kOtherLizReturns;
}

void Scene517::advanceOtherLiz(NextBigThingEngine &vm) {
	static const struct {
		byte frame, sample;
		float side;
	} steps[] = {
		{110, 0, 0.2f}, {111, 151, 0.2f}, {120, 0, 0.15f}, {127, 0, 0.1f}, {133, 0, 0.05f}, {139, 0, 0}, {149, 0, 0}, {155, 0, 0.1f},
		{161, 0, 0.15f}, {167, 0, 0.2f}, {175, 150, 0.21f}
	};
	Actor &liz = vm._actors[kOtherLiz];
	const bool called = vm._sceneValues[kOtherLizCalled];
	switch (liz.state()) {
	case kHoldsScript:
		if (!called) {
			// She does the same things as on the other film set.
			const uint gesture = vm._sceneValues[kOtherLizGesture] = (vm._sceneValues[kOtherLizGesture] + 1) % 10;
			liz.set(gesture == 8 ? kTurnsPage : gesture % 2 ? kReads : kLooksUp);
			liz.pause(30 + vm._random.getRandomNumber(39));
		}
		return;
	case kLooksAhead:
		if (called || !liz.isPaused())
			liz.set(kLooksDown);
		return;
	default:
		liz.advance();
		break;
	}
	for (const auto &step : steps) {
		if (step.frame != liz.frame())
			continue;
		if (step.sample)
			vm.playEffect(step.sample, step.side);
		else
			vm.playStep(step.side, 2);
	}
}

void Scene517::advanceTalkingLiz(NextBigThingEngine &vm) {
	Actor &liz = vm._actors[kTalkingLiz];
	const byte state = liz.state();
	if (state == kLizIsSilent)
		return;
	const bool aside = state == kLizHasHandOnHip || state == kLizStandsAside;
	if (state == kLizStands || aside) {
		// She changes only while somebody talks, and in the end she stands as before.
		if (!vm._inConversation && aside)
			liz.set(state + 1);
		else if (vm._inConversation && !vm.isPlayerTalking() && !liz.isPaused())
			liz.set(aside ? state + 1 : vm._random.getRandomBit() ? kLizRaisesHand : kLizTurnsAside);
	} else {
		liz.advance();
		liz.pause(40 + vm._random.getRandomNumber(19));
	}
	const byte now = liz.state();
	vm.hold(kLizChunk, liz.frame(), -1, now == kLizStands || now == kLizHasHandOnHip || now == kLizStandsAside);
	if (now == kLizIsSilent)
		vm._animation = -1;
}

void Scene517::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kElevatorSpot:
		if (vm._state.flags[kOtherLizIsOut517])
			vm.say(1, vm.nextLine(kWentToElevator517, 2));
		else
			vm.takeElevator();
		break;
	case kOtherLizSpot:
		otherLizAction(vm, verb, item);
		break;
	case kCactusSpot:
		if (item)
			vm.say(49, 0);
		else if (verb == kLook)
			vm.speak(TextStore::textId(kFilmSet, 5, vm.nextLine(kSeenCactus517, 2)));
		else
			vm.speak(TextStore::textId(kFilmSet, 6, 3 + vm._random.getRandomBit()));
		break;
	case kTableSpot:
		if (item) {
			byte &used = vm._state.flags[kUsedItemWithTable517];
			if (!used || vm._random.getRandomNumber(99) < 25)
				vm.speak(TextStore::textId(kFilmSet, 14, 0));
			else
				vm.refuseAloud();
			used = 1;
		} else if (verb == kLook) {
			vm.speak(TextStore::textId(kFilmSet, 12, vm.nextLine(kSeenTable517, 3)));
		} else {
			vm.speak(TextStore::textId(kFilmSet, 13, 3 + vm._random.getRandomNumber(2)));
		}
		break;
	case kToolsSpot:
		toolsAction(vm, verb, item);
		break;
	case kBagSpot:
		otherLizsBagAction(vm, verb, item);
		break;
	case kOtherLizReturns:
		welcomeOtherLiz(vm);
		break;
	default:
		// The boxes of the other film set are here too.
		if (verb == kLook && spot == kPaperBoxSpot) {
			vm.speak(TextStore::textId(kFilmSet, 28, 1));
		} else if (verb == kLook) {
			// One of them has no line, and the line of another one is not the first of its group: the original does not find it.
			if (spot != kSilentBoxSpot)
				vm.say(spot + 12, spot == kStreetlightBoxSpot ? 1 : 0);
		} else {
			const uint line = vm.nextLine(kUsedBoxes517, 10);
			vm.speak(line < 9 ? TextStore::textId(kFilmSet, 16, line) : TextStore::textId(0, 5, 1));
		}
		break;
	}
}

void Scene517::meetOtherLiz(NextBigThingEngine &vm) {
	vm._sceneValues[kOtherLizCalled] = 1;
	vm._actors[kTalkingLiz].set(kLizComesNearer);
	vm.waitForActor(kTalkingLiz, kLizStands);
}

void Scene517::askOtherLiz(NextBigThingEngine &vm, uint row, uint variant) {
	// She turns to Liz after the first line.
	vm.walkToSpot(kOtherLizSpot);
	meetOtherLiz(vm);
	vm.waitForActor(kOtherLiz, kHoldsScript);
	vm.say(row, variant);
	vm._actors[kOtherLiz].set(kTurnsToLiz);
	vm.waitForActor(kOtherLiz, kLooksAtLiz);
}

void Scene517::leaveOtherLiz(NextBigThingEngine &vm) {
	const bool stays = !vm._state.flags[kOtherLizIsOut517];
	if (stays)
		vm._actors[kOtherLiz].set(kTurnsToScript);
	vm.waitForActor(kTalkingLiz, kLizStands);
	vm._actors[kTalkingLiz].set(kLizDrawsBack);
	vm.waitForActor(kTalkingLiz, kLizIsSilent);
	if (stays)
		vm.waitForActor(kOtherLiz, kHoldsScript);
	vm._animation = -1;
	vm._sceneValues[kOtherLizCalled] = 0;
}

void Scene517::welcomeOtherLiz(NextBigThingEngine &vm) {
	Actor &otherLiz = vm._actors[kOtherLiz];
	vm.playEffect(156, 0);
	vm.wait(1800);
	otherLiz.set(kComesBack);
	vm.walkToSpot(kOtherLizSpot);
	meetOtherLiz(vm);
	vm.waitForActor(kOtherLiz, kHoldsScript);
	otherLiz.set(kTurnsToLiz);
	vm.waitForActor(kOtherLiz, kLooksAtLiz);
	vm.say(92, 31);
	vm.say(93, 31);
	vm._state.flags[kOtherLizIsOut517] = 0;
	leaveOtherLiz(vm);
	updateRoom(vm);
}

void Scene517::otherLizAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(2, vm.nextLine(kSeenMe517, 3));
		else
			talkToOtherLiz(vm);
		break;
	case kDreamTickets:
	case kDreamBracelet:
		if (flags[kUsedTicketsWithMe517]) {
			vm.say(4, 4);
			break;
		}
		askOtherLiz(vm, 4, 0);
		if (flags[kAsked517_92_5])
			vm.say(4, 1);
		vm.say(4, 2);
		vm.say(4, 3);
		leaveOtherLiz(vm);
		flags[kUsedTicketsWithMe517] = 1;
		break;
	case kTomTom: {
		byte &used = flags[kUsedTomTomWithMe517];
		if (!used && !flags[kAsked517_92_32]) {
			vm.say(5, 0);
			vm.wait(160);
			vm.say(5, 1);
			used = 1;
		} else {
			vm.say(5, 2);
			if (used < 2) {
				vm.wait(160);
				vm.say(5, 3);
			}
			used = 2;
		}
		break;
	}
	case kApple:
		if (flags[kUsedAppleWithMe517]) {
			vm.say(6, 6);
			break;
		}
		askOtherLiz(vm, 6, 0);
		vm.say(6, 1);
		vm.say(6, 2);
		if (flags[kMagnetizedApple510]) {
			vm.wait(160);
			vm.say(6, 3);
		}
		vm.say(6, 4);
		vm.say(6, 5);
		leaveOtherLiz(vm);
		flags[kUsedAppleWithMe517] = 1;
		break;
	case kKnife:
		vm.say(7, 0);
		break;
	case kSheetMusic:
		if (flags[kUsedSheetMusicWithMe517]) {
			vm.say(8, 5);
			break;
		}
		askOtherLiz(vm, 8, 0);
		for (uint i = 1; i < 5; ++i)
			vm.say(8, i);
		leaveOtherLiz(vm);
		flags[kUsedSheetMusicWithMe517] = 1;
		break;
	default:
		break;
	}
}

void Scene517::toolsAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &took = vm._state.flags[kTookMagnet517];
	if (item) {
		vm.say(11, vm.nextLine(kUsedItemWithTools517, 2));
	} else if (verb == kLook) {
		vm.say(9, vm.nextLine(kSeenTools517, 3));
	} else if (!took) {
		vm.walkToSpot(kToolsSpot);
		vm.animate(kSearchToolsChunk, 1, 4);
		vm.hold(kSearchToolsChunk, 4, -1, true);
		vm.say(10, 0);
		vm.animate(kSearchToolsChunk, 24, 31);
		vm.playEffect(157, 0.33f);
		vm.take(kClamp, 10, 1);
		vm.playEffect(158, 0.33f);
		vm.take(kMagnet, 10, 2);
		took = 1;
		vm.say(10, 3);
	} else if (took == 1 || vm._random.getRandomBit()) {
		took = 2;
		vm.say(10, 4);
	} else {
		vm.speak(TextStore::textId(0, 5, 1));
	}
}

void Scene517::otherLizsBagAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenBag517], &used = flags[kUsedItemWithBag517];
	const bool alone = flags[kOtherLizIsOut517];
	if (item) {
		if (!used || vm._random.getRandomBit())
			vm.say(14, 0);
		else
			vm.speak(TextStore::textId(0, 5, 0));
		used = 1;
	} else if (verb == kLook) {
		// The other Liz hears her, and answers when she can.
		vm._sceneValues[kOtherLizCalled] = 1;
		if (!seen) {
			vm.say(12, 0);
			vm.wait(160);
			vm.say(12, 1);
		} else {
			vm.say(12, 3);
		}
		if (!alone)
			vm.waitForActor(kOtherLiz, kHoldsScript);
		if (seen && !alone)
			vm.sayTogether(12, 4, 12, 2);
		else if (seen)
			vm.say(12, 4);
		else if (!alone)
			vm.say(12, 2);
		seen = 1;
		vm._sceneValues[kOtherLizCalled] = 0;
	} else if (!alone) {
		vm.say(13, vm.nextLine(kUsedBag517, 2));
	} else if (!flags[kTookTickets517]) {
		vm.walkToSpot(kBagSpot);
		vm.say(13, 2);
		vm.animate(kSearchBagChunk, 1, 3);
		vm.playStep(0.2f);
		vm.animate(kSearchBagChunk, 4, 10);
		vm.playEffect(159, 0.3f);
		vm.animate(kSearchBagChunk, 11, 25);
		vm.addItem(kDreamBracelet);
		vm.showItem(kDreamBracelet, 13, 3, -1, -1, vm._room.id);
		vm.addItem(kDreamTickets);
		vm.showItem(kDreamTickets, 13, 4, -1, -1, vm._room.id);
		flags[kTookTickets517] = 1;
	} else {
		vm.speak(TextStore::textId(0, 5, 1));
	}
}

void Scene517::talkToOtherLiz(NextBigThingEngine &vm) {
	meetOtherLiz(vm);
	vm.say(90, 0);
	vm.waitForActor(kOtherLiz, kHoldsScript);
	vm.say(91, 0);
	vm._actors[kOtherLiz].set(kTurnsToLiz);
	setUpOtherLizDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 40);
			vm.say(93, 40);
			break;
		}
		otherLizReply(vm, menu, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	leaveOtherLiz(vm);
	if (vm._state.flags[kOtherLizIsOut517]) {
		waitForOtherLiz(vm);
		updateRoom(vm);
	}
}

void Scene517::setUpOtherLizDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	// Liz wants to look in her bag for some makeup. Then she talks about what she has found there.
	const bool hasTickets = flags[kTookTickets517];
	const uint bag = !flags[kAsked517_92_20] ? 0 : !hasTickets ? 1 + flags[kAsked517_92_3] : 3 + flags[kAsked517_92_5];
	uint other = 9;
	if (!flags[kAsked517_92_20])
		other = 5;
	else if (!hasTickets)
		other = 6;
	else if (!flags[kAsked517_92_32] && flags[kTookTomTom516] && !flags[kTookDoll515])
		other = 7;
	else if (!flags[kAsked517_92_34] && flags[kVisitedRoom512] == 1)
		other = 8;
	static const byte lines[] = {0, 3, 4, 5, 12, 20, 30, 32, 34, 36}, reasons[] = {0, 1, 2, 4, 5, 10, 12};
	vm._dialogue.clear();
	for (uint i = 0; i < ARRAYSIZE(lines); ++i)
		vm._dialogue.setOption(0, i, i == bag || i == other, i == 6 ? (byte)Dialogue::kEnd : 0, 92, lines[i], 93, lines[i]);
	vm._dialogue.setOption(0, 10, true, 1, 92, 37);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 40, 93, 40);

	// Three of the reasons why FitzRandolph is not fab: first the ones that she has not told her yet.
	uint left = 3;
	for (uint i = 0; i < ARRAYSIZE(reasons); ++i) {
		const bool isNew = left && !flags[kToldOtherLiz517 + i];
		vm._dialogue.setOption(1, i, isNew, 1, 94, reasons[i], 95, reasons[i]);
		left -= isNew;
	}
	vm._dialogue.showOptions(1, left, ARRAYSIZE(reasons), vm._random);
	vm._dialogue.setOption(1, 19, true, 0, 94, 14);
}

void Scene517::otherLizReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	if (menu == 1) {
		// Some of the reasons have something more.
		static const byte more[] = {0, 0, 3, 0, 6, 11, 13};
		if (option < ARRAYSIZE(more)) {
			if (more[option]) {
				vm.say(94, more[option]);
				vm.say(95, more[option]);
			}
			flags[kToldOtherLiz517 + option] = 1;
		} else if (!flags[kAsked517_94_14]) {
			vm.say(95, 14);
			flags[kAsked517_94_14] = 1;
		}
		return;
	}
	switch (option) {
	case 0:
		if (!flags[kAsked517_92_0]) {
			vm.say(92, 1);
			vm.say(93, 1);
			vm.say(92, 2);
			flags[kAsked517_92_0] = 1;
		}
		break;
	case 1:
		flags[kAsked517_92_3] = 1;
		break;
	case 3:
		vm.say(92, 10);
		vm.say(93, 10);
		vm.say(92, 11);
		vm.say(93, 11);
		flags[kAsked517_92_5] = 1;
		break;
	case 4:
		vm.say(92, 13);
		break;
	case 5:
		sendOtherLizAway(vm);
		flags[kAsked517_92_20] = 1;
		break;
	case 6:
		vm._actors[kOtherLiz].set(kGoesAway);
		vm.waitForActor(kOtherLiz, kIsAway);
		vm.playEffect(155, 0);
		flags[kOtherLizIsOut517] = 1;
		break;
	case 7:
		vm.say(92, 33);
		flags[kAsked517_92_32] = 1;
		break;
	case 8:
		vm.say(92, 35);
		flags[kAsked517_92_34] = 1;
		break;
	default:
		break;
	}
}

void Scene517::sendOtherLizAway(NextBigThingEngine &vm) {
	// She looks for the makeup artist, and does not find her. One hears it from the left.
	Actor &otherLiz = vm._actors[kOtherLiz];
	Effect &noise = vm._ownEffects[4];
	for (uint i = 21; i <= 23; ++i) {
		vm.say(92, i);
		vm.say(93, i);
	}
	otherLiz.set(kGoesAway);
	vm.waitForActor(kOtherLiz, kIsAway);
	vm._voiceSide = 0;
	vm.playEffect(noise, 152, 0, 1);
	vm.wait(3000);
	vm.say(93, 24);
	vm.playEffect(noise, 153, 0, 1);
	vm.wait(1300);
	vm.say(93, 25);
	vm.playEffect(noise, 154, 0, 1);
	vm.wait(1400);
	vm._voiceSide = 0.5f;
	otherLiz.set(kComesBack);
	vm.waitForActor(kOtherLiz, kHoldsScript);
	otherLiz.set(kTurnsToLiz);
	vm.waitForActor(kOtherLiz, kLooksAtLiz);
	for (uint i = 26; i <= 27; ++i) {
		vm.say(92, i);
		vm.say(93, i);
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
