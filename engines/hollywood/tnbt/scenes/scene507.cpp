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
	kElevatorChunk = 4, kTakeButtonChunk, kTakeNotebookChunk, kKnockChunk, kOtherLizChunk = 9, kNoNotebookChunk, kNoButtonChunk,
	kGlassChunk
};
enum { kElevatorSpot = 1, kOtherLizSpot, kCactusSpot, kTableSpot, kFirstBoxSpot, kLastBoxSpot = 30 };
// The lines of each box have the number of its own name.
enum { kFirstBoxRow = 17 };
enum { kOtherLizGesture };
enum { kOtherLiz };
enum { kReads = 1, kTurnsPage, kLooksUp, kLooksAhead };

class Scene507 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 785; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	uint musicChannel() const override { return kFilmSetMusic; }
	uint musicPiece(const NextBigThingEngine &vm) const override { return vm._state.flags[kVisitedRoom507] ? 3 : 0; }
	bool isInElevator(Common::Point place) const override { return place.y < 785; }

private:
	static void cactusAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void filmSetTableAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void boxAction(NextBigThingEngine &vm, byte spot, Verb verb);
	static void nameBox(NextBigThingEngine &vm, byte spot);
};

static const Entrance kEntrances[] = {{1, 87, 777, 3, 0, 202, 814, 3}};

static const Scene507 kFilmSetScene;

const Room kScene507 = {
	kFilmSet, 3, {143, 0, 1132, 0}, {8}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kFilmSetScene
};

void Scene507::init(NextBigThingEngine &vm) const {
	static const AnimationState otherLizStates[] = {
		{0, 0, 0}, {1, 44, 0}, {46, 54, 0}, {56, 59, kLooksAhead}, {60, 60, 5}, {59, 56, 0}
	};
	vm.setUpElevator();
	vm._actors[kOtherLiz].setStates(otherLizStates);
	for (byte zone = 2; zone <= 4; ++zone)
		vm._map.change(RoomMap::kZone, zone, 0);
	vm._room.hotspots[kOtherLizSpot].nameVariant = vm._state.flags[kTookCactusButton507];
	for (byte spot = kFirstBoxSpot; spot <= kLastBoxSpot; ++spot)
		nameBox(vm, spot);
}

void Scene507::enter(NextBigThingEngine &vm, uint, bool atOnce) const {
	vm.comeFromElevator(atOnce);
	if (vm._state.flags[kVisitedRoom507])
		return;
	vm.playMusic(kFilmSetMusic, 3, kMusicVolume);
	vm.say(0, 0);
	vm.wait(160);
	vm.say(0, 1);
	vm.walkTo(1142, 945, 1);
	vm.animate(kKnockChunk, 1, 9);
	vm.playMovie("VE18");
	vm.placePlayer(vm._room.hotspots[kOtherLizSpot].walkPoint, vm._room.hotspots[kOtherLizSpot].facing);
	vm.say(0, 3);
	vm._state.flags[kVisitedRoom507] = 1;
}

void Scene507::draw(NextBigThingEngine &vm) const {
	Actor &liz = vm._actors[kOtherLiz];
	if (vm._state.flags[kTookNotebook507])
		vm.drawAnimation(kNoNotebookChunk, 0);
	if (vm._state.flags[kTookCactusButton507])
		vm.drawAnimation(kNoButtonChunk, 0);
	vm.drawActor(true);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(kOtherLizChunk, liz.frame() + (liz.state() == kLooksAhead && vm.isBlinking()));
	vm.drawAnimation(kGlassChunk, 0);
	vm.drawActor(false);
}

void Scene507::advance(NextBigThingEngine &vm) const {
	Actor &liz = vm._actors[kOtherLiz];
	if (!liz.state()) {
		// She reads, looks up, and once in ten times she turns the page.
		const uint gesture = vm._sceneValues[kOtherLizGesture] = (vm._sceneValues[kOtherLizGesture] + 1) % 10;
		liz.set(gesture == 8 ? kTurnsPage : gesture % 2 ? kReads : kLooksUp);
		liz.pause(30 + vm._random.getRandomNumber(39));
	} else if (liz.state() != kLooksAhead || !liz.isPaused()) {
		liz.advance();
	}
	vm.advanceElevator();
}

void Scene507::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kElevatorSpot:
		vm.takeElevator();
		break;
	case kOtherLizSpot:
		if (item)
			vm.say(4, vm.nextLine(kUsedItemWithMe507, 3));
		else if (verb == kLook)
			vm.say(2, vm._state.flags[kTookCactusButton507] ? 1 + vm.nextLine(kSeenMe507, 3) : 0);
		else
			vm.say(3, vm.nextLine(kTalkedToMe507, 2));
		break;
	case kCactusSpot:
		cactusAction(vm, verb, item);
		break;
	case kTableSpot:
		filmSetTableAction(vm, verb, item);
		break;
	default:
		boxAction(vm, spot, verb);
		break;
	}
}

void Scene507::cactusAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(5, vm.nextLine(kSeenCactus507, 2));
		} else if (!flags[kTookCactusButton507]) {
			vm.say(6, 0);
			vm.walkToSpot(kCactusSpot);
			vm.animate(kTakeButtonChunk, 1, 8);
			flags[kTookCactusButton507] = 1;
			vm._room.hotspots[kOtherLizSpot].nameVariant = 1;
			vm.take(kCactusButton, 6, 1);
			vm.turnPlayer(3);
			vm.say(6, 2);
		} else {
			vm.say(6, 3 + vm.nextLine(kUsedCactus507, 2));
		}
		break;
	case kSewingKit:
		vm.say(7, 0);
		break;
	case kShowerhead:
		vm.say(9, 0);
		break;
	case kHelmet:
		vm.say(10, 0);
		break;
	case kJuicer:
		vm.say(11, 0);
		break;
	default:
		vm.say(8, 0);
		break;
	}
}

void Scene507::filmSetTableAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	if (item) {
		if (!flags[kUsedItemWithTable507] || vm._random.getRandomNumber(99) < 25)
			vm.say(14, 0);
		else
			vm.refuseAloud();
		flags[kUsedItemWithTable507] = 1;
	} else if (verb == kLook) {
		vm.say(12, vm.nextLine(kSeenTable507, 3));
	} else if (!flags[kTookNotebook507]) {
		vm.say(13, 0);
		vm.walkToSpot(kTableSpot);
		vm.say(13, 1);
		vm.animate(kTakeNotebookChunk, 1, 8);
		flags[kTookNotebook507] = 1;
		vm.take(kDreamNotebook, 13, 2);
	} else {
		vm.say(13, 3 + vm.nextLine(kUsedTable507, 3));
	}
}

void Scene507::boxAction(NextBigThingEngine &vm, byte spot, Verb verb) {
	// Liz knows what there is in every box, and each time she thinks of something else. The box takes its name from that.
	byte *flags = vm._state.flags, &thought = flags[kBox507 + spot - kFirstBoxSpot];
	const bool first = !flags[kExplainedBoxes507];
	flags[kExplainedBoxes507] = 1;
	if (first) {
		vm.say(15, 0);
		vm.wait(160);
		vm.say(15, verb == kLook ? 1 : 2);
	}
	if (verb == kLook) {
		vm.say(kFirstBoxRow + spot - kFirstBoxSpot, thought);
		thought = (thought + 1) % 6;
		nameBox(vm, spot);
	} else if (!first) {
		const uint line = vm.nextLine(kUsedBoxes507, 10);
		if (line < 9)
			vm.say(16, line);
		else
			vm.speak(TextStore::textId(0, 5, 1));
	}
}

void Scene507::nameBox(NextBigThingEngine &vm, byte spot) {
	const byte thought = vm._state.flags[kBox507 + spot - kFirstBoxSpot];
	vm._room.hotspots[spot].name = thought ? kFirstBoxRow + spot - kFirstBoxSpot : (uint)kFirstBoxSpot;
	vm._room.hotspots[spot].nameVariant = thought ? thought - 1 : 0;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
