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

enum { kGrassChunk = 4, kCarChunk, kDanChunk, kHeadlightChunk, kTakeChunk, kTicketsChunk, kTrunkChunk, kTrunkLidChunk, kTalkChunk };
enum { kMansionSpot = 1, kDanSpot, kTrunkSpot, kHipFlaskSpot, kHoodSpot, kHeadlightSpot };
enum { kDanActor };
enum DanState { kDanAway, kDanWaits, kDanGestures, kDanLooksUp, kDanDrinks, kDanTurns, kDanListens, kDanTurnsBack };

class Scene101 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isDanStill(vm); }
	void runDialogueEvent(NextBigThingEngine &vm, byte event) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point, byte zone) const override { return zone == 6; }
	bool isCovered(byte, Common::Point, byte zone) const override { return zone >= 6; }
	bool adjustWalkTarget(const NextBigThingEngine &vm, Common::Point &target) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.resumeMusic(kNightMusic, kMusicVolume); }
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override { vm.keepNightMusic(elapsed); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static bool isDanStill(const NextBigThingEngine &vm);
	static void danAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void giveTicketsToDan(NextBigThingEngine &vm);
	static void quarrelWithDan(NextBigThingEngine &vm);
	static void leanOnCar(NextBigThingEngine &vm, bool closer);
	static void talkToDan(NextBigThingEngine &vm);
	static void setUpDanDialogue(NextBigThingEngine &vm);
	static void danReply(NextBigThingEngine &vm, uint menu, uint option);
	static void trunkAction(NextBigThingEngine &vm, Verb verb);
	static void hipFlaskAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void hoodAction(NextBigThingEngine &vm, Verb verb, byte item);
};

static const Entrance kEntrances[] = {
	{1, 1973, 942, 7, 0, 1797, 926, 5}, {2, 1267, 957, 7, 0, 1267, 957, 7}
};

static const Exit kExits[] = {{kMansionSpot, kMansion, 1}};

static const Scene101 kParkingLotScene;

const Room kScene101 = {
	kParkingLot, 3, {471, 0, 2019, 0}, {5}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kParkingLotScene
};

void Scene101::adjustRoom(const NextBigThingEngine &, RoomInfo &room) const {
	static const RoomInfo::Turn turns[] = {
		{1, 1, 3, 7}, {2, 2, 1, 5}, {3, 3, 3, 7}, {4, 4, 3, 7}, {5, 5, 3, 7}, {6, 6, 1, 5}, {1, 2, 7, 7}, {2, 1, 1, 1},
		{2, 3, 5, 5}, {3, 4, 7, 7}, {4, 3, 3, 3}, {4, 5, 7, 7}, {5, 4, 3, 3}, {5, 6, 7, 7}, {6, 5, 5, 5}
	};
	room.followsZones = true;
	room.turns = Common::Array<RoomInfo::Turn>(turns, ARRAYSIZE(turns));
}

void Scene101::init(NextBigThingEngine &vm) const {
	static const AnimationState danStates[] = {
		{0, 0, kDanAway}, {24, 24, kDanWaits}, {1, 24, kDanWaits}, {43, 69, kDanWaits}, {71, 99, kDanWaits},
		{101, 104, kDanListens}, {105, 105, kDanListens}, {104, 101, kDanWaits}
	};
	Actor &dan = vm._actors[kDanActor];
	dan.setStates(danStates);
	updateRoom(vm);
	if (vm._state.flags[kChapter1Phase]) {
		dan.set(kDanAway);
	} else {
		static const DanState states[] = {kDanGestures, kDanLooksUp, kDanDrinks};
		dan.set(states[vm._random.getRandomNumber(2)]);
		dan.setFrame(dan.frame() + vm._random.getRandomNumber(23));
	}
}

void Scene101::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way == 2)
		quarrelWithDan(vm);
	else
		vm.comeIn(way, atOnce);
}

void Scene101::updateRoom(NextBigThingEngine &vm) {
	// Dan leaves his hip flask on the car. He does not let anybody go to the trunk.
	const bool away = vm._state.flags[kChapter1Phase] != 0;
	const bool flask = away && !vm._state.flags[kTakenHipFlask];
	vm._map.change(RoomMap::kZone, 4, 0);
	vm._map.change(RoomMap::kHotspot, kDanSpot, away ? 0 : kDanSpot);
	vm._map.change(RoomMap::kHotspot, kHipFlaskSpot, flask ? kHipFlaskSpot : 0);
	vm._map.change(RoomMap::kHotspot, kHeadlightSpot, flask ? kHipFlaskSpot : kHoodSpot);
	vm._room.hotspots[kTrunkSpot].approaches[kUse] = away ? RoomInfo::kWalk : RoomInfo::kTurn;
}

bool Scene101::isDanStill(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kDanActor].state();
	return state == kDanWaits || state == kDanListens;
}

void Scene101::advance(NextBigThingEngine &vm) const {
	Actor &dan = vm._actors[kDanActor];
	if (dan.state() != kDanWaits) {
		dan.advance();
		return;
	}
	const uint roll = vm._inConversation ? 0 : vm._random.getRandomNumber(99);
	if (roll == 1 || roll == 2)
		dan.set(kDanDrinks);
	else if (roll >= 3 && roll <= 5)
		dan.set(kDanGestures);
	else if (roll == 6)
		dan.set(kDanLooksUp);
}

void Scene101::runDialogueEvent(NextBigThingEngine &vm, byte event) const {
	vm._actors[kDanActor].set(event == 1 ? kDanTurns : kDanDrinks);
}

void Scene101::draw(NextBigThingEngine &vm) const {
	if (vm._state.flags[kChapter1Phase])
		vm.drawAnimation(kHeadlightChunk, vm._state.flags[kTakenHipFlask] ? 0 : 1);
	// Behind the car the player is also behind Dan.
	vm.drawActor(true);
	if (!vm._state.flags[kChapter1Phase]) {
		vm.drawAnimation(kDanChunk, vm._actors[kDanActor].frame() +
			(isDanStill(vm) ? vm.face(vm._speaking && vm._speaker == TextStore::kDanSpeaker) : 0));
	}
	vm.drawActor(false);
	vm.drawAnimation(kGrassChunk, 0);
}

bool Scene101::adjustWalkTarget(const NextBigThingEngine &, Common::Point &target) const {
	// The player does not stop in front of Dan.
	if (target.x > 739 && target.x < 808)
		target.x = target.x > 773 ? 808 : 739;
	return true;
}

void Scene101::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kDanSpot:
		danAction(vm, verb, item);
		break;
	case kTrunkSpot:
		trunkAction(vm, verb);
		break;
	case kHipFlaskSpot:
		hipFlaskAction(vm, verb, item);
		break;
	case kHoodSpot:
		hoodAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene101::danAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(2, vm._state.flags[kVisitedHall] ? 1 : 0);
		else
			talkToDan(vm);
		break;
	case kTapeRecorder:
	case kPressPass:
		vm.say(4, 0);
		break;
	case kGlasses:
	case kVest:
	case kPigment:
		vm.say(5, 0);
		break;
	case kJacket:
		vm.say(6, 0);
		break;
	case kTickets:
		vm._state.flags[kTriedTickets] = 1;
		if (vm._state.flags[kVisitedHall])
			giveTicketsToDan(vm);
		else
			vm.say(7, 0);
		break;
	default:
		break;
	}
}

void Scene101::giveTicketsToDan(NextBigThingEngine &vm) {
	const RoomInfo::Hotspot &hotspot = vm._room.hotspots[kDanSpot];
	vm._held = 0;
	vm.walkInView(hotspot.walkPoint, hotspot.facing);
	vm._inConversation = true;
	vm.say(7, 1);
	vm.waitForActor(kDanActor, kDanWaits);
	vm._actors[kDanActor].set(kDanTurns);
	vm.waitForActor(kDanActor, kDanListens);
	vm.say(7, 2);
	vm.say(7, 3);
	vm._inConversation = false;
	vm.animate(kTicketsChunk, 1, 12);

	// Dan goes to the party, and the owner of the office leaves his place to follow him.
	const uint kFade = 4000;
	vm._musics[kNightMusic].leave();
	vm.playMovie("VA07");
	vm._musics[kPartyMusic].fadeTo(0, kFade);
	vm._noises[kPartyNoise].fadeOut(kFade);
	vm.playNoise(kNightNoise, 0, kNoiseVolume, 0.5f, kFade);
	vm.resumeMusic(kNightMusic, kMusicVolume, 0.5f, kFade);
	vm._state.flags[kChapter1Phase] = 1;
	vm._actors[kDanActor].set(kDanAway);
	updateRoom(vm);
	vm.showGoal(2, TextStore::textId(vm._room.id, 7, 40));
}

void Scene101::quarrelWithDan(NextBigThingEngine &vm) {
	// The player has seen the hall, and cannot get to the office without some help.
	const RoomInfo::Hotspot &hotspot = vm._room.hotspots[kDanSpot];
	vm.placePlayer(hotspot.walkPoint, hotspot.facing);
	vm.hold(kTalkChunk, 34, -1, true);
	vm._actors[kDanActor].set(kDanListens);
	vm._inConversation = true;
	for (uint i = 80; i <= 90; ++i)
		vm.say(0, i);
	vm._inConversation = false;
	vm._actors[kDanActor].set(kDanTurnsBack);
	vm._state.flags[kQuarrelled] = 1;
	vm.showGoal(2, TextStore::textId(vm._room.id, 0, 91));
	vm._animation = -1;
}

void Scene101::leanOnCar(NextBigThingEngine &vm, bool closer) {
	if (closer) {
		vm.animate(kTalkChunk, 27, 32);
		vm.playStep(0.63f);
		vm.playEffect(41, 0.57f);
	} else {
		vm.animate(kTalkChunk, 33, 28);
		vm.playEffect(40, 0.62f, 0.6f);
	}
	vm.hold(kTalkChunk, closer ? 34 : 8, -1, true);
}

void Scene101::talkToDan(NextBigThingEngine &vm) {
	vm.animate(kTalkChunk, 1, 7);
	vm.playEffect(40, 0.62f, 0.6f);
	vm.hold(kTalkChunk, 8, -1, true);
	vm._inConversation = true;
	vm.say(90, 0);
	vm.waitForActor(kDanActor, kDanWaits);
	vm._actors[kDanActor].set(kDanTurns);
	vm.waitForActors();
	vm.say(91, 0);
	vm._actors[kDanActor].set(kDanTurnsBack);
	vm.waitForActors();

	setUpDanDialogue(vm);
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			if (vm._frame == 34)
				leanOnCar(vm, false);
			vm.say(92, 40);
			if (vm._random.getRandomBit())
				vm.say(93, 40);
			break;
		}
		danReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm.animate(kTalkChunk, 7, 1);
	vm.playStep(0.63f);
}

void Scene101::setUpDanDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	// What to talk about. The question about the punishment comes out when Dan knows who writes the interviews.
	if (!flags[kThreatenedDan])
		vm._dialogue.setOption(0, 0, true, 0, 92, 0, 93, 0);
	vm._dialogue.setOption(0, 1, flags[kThreatenedDan], 1, 92, 3);
	if (!flags[kVisitedVestibule])
		vm._dialogue.setOption(0, 2, true, 2, 92, 10);
	else if (!flags[kAskedForHelp])
		vm._dialogue.setOption(0, 6, true, 4, 92, 30, 93, 30);
	else
		vm._dialogue.setOption(0, 7, true, 4, 92, 32);
	if (!flags[kAccusedDan] && flags[kToldStory])
		vm._dialogue.setOption(0, 3, true, 3, 92, 15, 93, 15, true, false, 2, 1);
	else if (!flags[kAskedAntifreeze])
		vm._dialogue.setOption(0, 4, true, 0, 92, 16, 93, 16);
	else
		vm._dialogue.setOption(0, 5, true, 0, 92, 20, 93, 20);
	if (vm._random.getRandomBit())
		vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 40, 93, 40);
	else
		vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 40);

	// Why has Dan been punished? There are three guesses each time.
	vm._dialogue.setOption(1, 0, false, 1, 94, 0, 95, 0);
	vm._dialogue.setOption(1, 1, false, 1, 94, 1, 95, 1);
	vm._dialogue.setOption(1, 2, false, 1, 94, 3, 95, 3);
	vm._dialogue.setOption(1, 3, false, 1, 94, 10, 95, 10);
	vm._dialogue.setOption(1, 4, false, 1, 94, 11, 95, 11);
	vm._dialogue.setOption(1, 5, false, 1, 94, 12, 95, 12, true, false, 2, 1);
	vm._dialogue.setOption(1, 6, false, 1, 94, 13, 95, 13);
	vm._dialogue.setOption(1, 7, false, 1, 94, 14, 95, 14);
	vm._dialogue.setOption(1, 8, false, 1, 94, 4, 0, 0, true, true);
	vm._dialogue.showOptions(1, 3, flags[kAskedFault] ? 9 : 8, vm._random);
	vm._dialogue.setOption(1, 19, true, 0, 94, 20, 95, 20);

	// Big Albert.
	vm._dialogue.setOption(2, 0, true, 2, 94, 30, 95, 30);
	vm._dialogue.setOption(2, 1, true, 2, 94, 32);
	vm._dialogue.setOption(2, 2, true, 2, 94, 40, 95, 40);
	vm._dialogue.setOption(2, 3, true, 2, 94, 42, 95, 42);
	vm._dialogue.setOption(2, 19, true, 0, 94, 44);

	// Dan has to apologize.
	vm._dialogue.setOption(3, 0, true, 3, 96, 0, 97, 0, true, false, 2, 2);
	vm._dialogue.setOption(3, 1, true, 3, 96, 1, 97, 1);
	vm._dialogue.setOption(3, 2, true, 3, 96, 2, 97, 2);
	vm._dialogue.setOption(3, 19, true, 0, 96, 3, 97, 3);

	// The boxing match.
	vm._dialogue.setOption(4, 0, true, 4, 96, 10, 97, 10);
	if (!flags[kAskedPunishment])
		vm._dialogue.setOption(4, 1, true, 4, 96, 11, 97, 11);
	else
		vm._dialogue.setOption(4, 2, true, 4, 96, 14, 97, 14, true, false, 2, 1);
	if (flags[kMetEdgar])
		vm._dialogue.setOption(4, 3, true, 4, 96, 20);
	vm._dialogue.setOption(4, 19, true, 0, 96, 22);
}

void Scene101::danReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
		vm._actors[kDanActor].set(kDanTurns);
		vm.say(92, 1);
		vm.say(93, 1);
		vm.say(92, 2);
		vm._actors[kDanActor].set(kDanTurnsBack);
		vm.waitForActors();
		vm._dialogue.showOption(0, 1);
		flags[kThreatenedDan] = 1;
		break;
	case 1:
		if (!flags[kAskedFault]) {
			vm.say(93, 3);
			vm.say(92, 4);
		} else {
			vm.say(93, flags[kAskedFault] == 1 ? 5 : 6);
		}
		if (flags[kAskedFault] < 2)
			++flags[kAskedFault];
		break;
	case 2: {
		const bool needlepoint = flags[kAskedOffice] == 1 || (flags[kAskedOffice] && vm._random.getRandomBit());
		if (needlepoint) {
			vm.say(93, 12);
		} else {
			vm._actors[kDanActor].set(kDanTurns);
			vm.waitForActors();
			vm.say(93, 10);
			if (!flags[kAskedOffice])
				vm.say(93, 11);
			vm._actors[kDanActor].set(kDanTurnsBack);
			vm.waitForActors();
		}
		if (flags[kAskedOffice] < 2)
			++flags[kAskedOffice];
		break;
	}
	case 3:
		vm._actors[kDanActor].set(kDanTurnsBack);
		leanOnCar(vm, true);
		vm.waitForActors();
		flags[kAccusedDan] = 1;
		break;
	case 4:
		vm.say(92, 17);
		flags[kAskedAntifreeze] = 1;
		break;
	case 6:
		leanOnCar(vm, true);
		vm.say(92, 31);
		vm.say(93, 31);
		leanOnCar(vm, false);
		flags[kAskedForHelp] = 1;
		break;
	case 101:
		vm._actors[kDanActor].set(kDanLooksUp);
		vm.waitForActors();
		vm._actors[kDanActor].set(kDanTurns);
		vm.waitForActors();
		vm.say(95, 2);
		vm._actors[kDanActor].set(kDanTurnsBack);
		vm.waitForActors();
		break;
	case 105:
	case 402:
		vm._actors[kDanActor].set(kDanTurnsBack);
		vm.waitForActors();
		if (menu == 4)
			vm.say(97, 13);
		break;
	case 107:
		leanOnCar(vm, true);
		vm.say(94, 15);
		vm._actors[kDanActor].set(kDanTurns);
		vm.waitForActors();
		vm.say(95, 15);
		vm.say(95, 16);
		vm._actors[kDanActor].set(kDanTurnsBack);
		leanOnCar(vm, false);
		vm.waitForActors();
		break;
	case 108:
		vm.say(94, 5);
		vm._actors[kDanActor].set(kDanTurns);
		vm.waitForActors();
		vm.say(95, 5);
		vm.say(94, 6);
		vm.say(95, 6);
		vm._actors[kDanActor].set(kDanTurnsBack);
		vm.waitForActors();
		break;
	case 119:
		if (flags[kStoppedGuessing] == 1 || (flags[kStoppedGuessing] == 2 && vm._random.getRandomNumber(99) < 25))
			vm.say(95, 21);
		if (flags[kStoppedGuessing] < 2)
			++flags[kStoppedGuessing];
		break;
	case 200:
		vm.say(94, 31);
		break;
	case 201: {
		const uint variant = 32 + (flags[kDiscussedMonsters] < 3 ? flags[kDiscussedMonsters]++ : vm._random.getRandomNumber(2));
		vm.say(95, variant);
		if (variant == 34)
			vm.say(94, 35);
		break;
	}
	case 202:
		vm.say(95, 41);
		break;
	case 203:
		leanOnCar(vm, true);
		vm.say(94, 43);
		vm.say(95, 43);
		leanOnCar(vm, false);
		break;
	case 319:
		leanOnCar(vm, false);
		break;
	case 401:
		vm.say(97, 12);
		vm.say(97, 13);
		flags[kAskedPunishment] = 1;
		break;
	case 403:
		if (!flags[kTakenTickets]) {
			vm.say(97, 20);
			vm.say(96, 21);
		} else {
			vm._actors[kDanActor].set(kDanTurns);
			vm.waitForActors();
			vm.say(97, 21);
			vm._actors[kDanActor].set(kDanTurnsBack);
			vm.waitForActors();
		}
		break;
	default:
		break;
	}
}

void Scene101::trunkAction(NextBigThingEngine &vm, Verb verb) {
	if (verb == kLook) {
		if (vm._state.flags[kChapter1Phase]) {
			vm.speak(TextStore::textId(0, 5, 1));
		} else {
			// The player wonders what is in there, until Dan has said that it cannot open it. Then either thing.
			const bool tried = vm._state.flags[kTriedTrunk] && (!vm._state.flags[kSeenTrunk] || vm._random.getRandomBit());
			if (tried)
				vm._state.flags[kSeenTrunk] = 1;
			vm.say(8, tried ? 1 : 0);
		}
	} else if (vm._state.flags[kChapter1Phase]) {
		vm.animate(kTrunkChunk, 1, 5, kTrunkLidChunk);
		vm.playEffect(42, 0.32f, 0.7f);
		vm.animate(kTrunkChunk, 6, 13, kTrunkLidChunk);
		vm.hold(kTrunkChunk, 13, kTrunkLidChunk);
		if (vm._state.flags[kTakenCan]) {
			vm.say(9, 13);
		} else {
			vm.say(9, 10);
			vm.take(kCan, 9, 11);
			if (vm._state.flags[kTriedTrunk])
				vm.say(9, 12);
			vm._state.flags[kTakenCan] = 1;
		}
		vm.animate(kTrunkChunk, 12, 7, kTrunkLidChunk);
		vm.playEffect(43, 0.32f, 0.7f);
		vm.animate(kTrunkChunk, 6, 1, kTrunkLidChunk);
	} else if (vm._state.flags[kTriedTrunk]) {
		vm.say(8, 1);
	} else {
		vm.walkInView(vm._room.hotspots[kDanSpot].walkPoint, vm._room.hotspots[kDanSpot].facing);
		vm._inConversation = true;
		vm.say(9, 0);
		vm.waitForActor(kDanActor, kDanWaits);
		vm._actors[kDanActor].set(kDanTurns);
		vm.waitForActor(kDanActor, kDanListens);
		for (uint i = 1; i < 8; ++i)
			vm.say(9, i);
		vm._actors[kDanActor].set(kDanTurnsBack);
		vm._inConversation = false;
		vm._state.flags[kTriedTrunk] = 1;
	}
}

void Scene101::hipFlaskAction(NextBigThingEngine &vm, Verb verb, byte item) {
	if (verb == kLook && !item) {
		vm.say(11, 0);
		return;
	}
	if (item)
		vm.say(13, 0);
	vm.animate(kTakeChunk, 1, 6);
	vm._state.flags[kTakenHipFlask] = 1;
	updateRoom(vm);
	vm.take(kHipFlask, item ? 13 : 12, item ? 1 : 0);
	if (item) {
		// The punch goes from the flask to the can.
		const NextBigThingEngine::ItemInfo &info = vm.itemInfo(kCan);
		vm.playMovie("VA00", true, info.firstFrame, info.lastFrame);
		vm.say(13, 2);
		vm._closeup.free();
		vm._state.flags[kFilledCan] = 1;
	}
}

void Scene101::hoodAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		break;
	case kCan:
		// The original looks for the second line in another group, and says nothing.
		vm.say(16, vm._state.flags[kFilledCan] ? 1 : 0);
		return;
	case kCrank:
		vm.say(17, 0);
		return;
	case kHipFlask:
		vm.say(16, 1);
		return;
	case kCaviar:
		vm.say(19, 0);
		return;
	default:
		return;
	}
	const uint roll = vm._state.flags[kSeenHood] ? vm._random.getRandomNumber(99) : 0;
	if (verb == kUse) {
		vm.say(15, vm._state.flags[kSeenHood] ? roll % 2 : 0);
	} else if (roll >= 50) {
		vm.say(14, 2);
	} else {
		vm.say(14, 0);
		if (roll < 25) {
			vm.wait(160);
			vm.say(14, 1);
		}
		vm._state.flags[kSeenHood] = 1;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
