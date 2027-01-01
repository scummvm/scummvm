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

enum { kMonstersChunk = 4, kGlassChunk = 7, kButtonChunk = 9, kFlyChunk, kGiveChunk, kBraceletChunk, kRobotHeadChunk };
enum { kLaboratorySpot = 1, kFlySpot, kImmaterialManSpot, kPoetSpot, kBigAlbertSpot, kBoxSpot };
enum { kFlyCalled, kOnShelf };
enum { kPoet, kImmaterialMan, kBigAlbert, kMonsterCount, kGlass = kMonsterCount, kFly };

// Behind the glass each monster looks to one side, and then to the other one. Later they have their tea.
enum { kMonsterRests, kMonsterLooksAside, kMonsterTurns, kMonsterTurnsBack, kMonsterHasTea };
enum { kGlassIsDown, kGlassIsUp, kGlassGoesUp, kGlassGoesDown };
// Fly works in the back of the cave, and comes when Dan calls him.
enum {
	kFlyWorks, kFlyComes, kFlyListens, kFlyLeaves, kFlyTakesHead, kFlyTakesBracelet, kFlyScratches, kFlyRubsHands,
	kFlyShakesWings
};

class Scene602 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void drawMonster(NextBigThingEngine &vm, uint number);
	static void advanceIceCaveFly(NextBigThingEngine &vm);
	static void moveIceCaveFly(NextBigThingEngine &vm, byte state);
	static void iceCaveFlyAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void giveToFly(NextBigThingEngine &vm, byte item);
	static void monsterAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item);
	static void openGlass(NextBigThingEngine &vm);
	static void listenToMonsters(NextBigThingEngine &vm);
	static void cleanImmaterialMan(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 1320, 1079, 0, 7, 1317, 934, 0}, {2, 389, 736, 1, 0, 389, 736, 1}
};

static const Scene602 kIceCaveScene;

const Room kScene602 = {
	kIceCave, 0, {0, 500, 2940, 0}, {8}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kIceCaveScene
};

void Scene602::init(NextBigThingEngine &vm) const {
	static const AnimationState monsterStates[][5] = {
		{{0, 0, 0}, {24, 24, 1}, {19, 23, 1}, {23, 19, 0}, {43, 43, 4}},
		{{0, 0, 0}, {23, 23, 1}, {19, 22, 1}, {22, 19, 0}, {70, 70, 4}},
		{{0, 0, 0}, {23, 23, 1}, {19, 22, 1}, {22, 19, 0}, {42, 42, 4}}
	};
	static const AnimationState glassStates[] = {{0, 0, 0}, {10, 10, 1}, {1, 9, 1}, {9, 1, 0}};
	static const AnimationState flyStates[] = {
		{0, 0, 0}, {1, 17, 2}, {18, 18, 2}, {74, 80, 0}, {85, 98, 0}, {103, 115, 0}, {37, 45, 2}, {47, 58, 2}, {60, 72, 2}
	};
	for (uint i = 0; i < kMonsterCount; ++i) {
		vm._actors[i].setStates(monsterStates[i]);
		vm._actors[i].set(vm._state.flags[kChapter6Phase600] == 3 ? kMonsterHasTea : kMonsterRests);
		vm._actors[i].pause(30 + vm._random.getRandomNumber(49));
	}
	vm._actors[kGlass].setStates(glassStates);
	vm._actors[kFly].setStates(flyStates);
}

void Scene602::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	vm._state.flags[kTalkedToMonsters602] = 0;
	if (way != 2) {
		vm.comeIn(way, atOnce);
		return;
	}
	// The second part of the chapter starts here.
	const RoomInfo::Hotspot &fly = vm._room.hotspots[kFlySpot];
	vm._state.flags[kVisitedRoom602] = 1;
	vm.playMovie("VF06");
	vm.playMusic(kLaboratoryMusic, 6, kMusicVolume);
	vm._actors[kFly].set(kFlyListens);
	vm._sceneValues[kFlyCalled] = 1;
	vm.placePlayer(fly.walkPoint, fly.facing);
	for (uint i = 10; i <= 14; ++i)
		vm.say(0, i);
	vm.showGoal(32, TextStore::textId(vm._room.id, 0, 20));
	vm.showGoal(33, TextStore::textId(vm._room.id, 0, 21));
	for (uint i = 30; i <= 33; ++i)
		vm.say(0, i);
	vm.say(1, 34);
	vm.say(0, 35);
	vm._sceneValues[kFlyCalled] = 0;
}

void Scene602::draw(NextBigThingEngine &vm) const {
	const Actor &fly = vm._actors[kFly];
	drawMonster(vm, kBigAlbert);
	vm.drawAnimation(kFlyChunk, fly.frame() + (fly.state() == kFlyListens ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	drawMonster(vm, kPoet);
	drawMonster(vm, kImmaterialMan);
	if (const uint thing = vm._sceneValues[kOnShelf]) {
		// It does not move until Fly takes it.
		const bool head = thing == kRobotHeadChunk;
		const bool taken = fly.state() == (head ? kFlyTakesHead : kFlyTakesBracelet) && fly.frame() > (head ? 87u : 106u);
		vm.drawAnimation(thing, taken ? fly.frame() : head ? 17 : 44);
	}
	vm.drawAnimation(kGlassChunk, vm._actors[kGlass].frame());
	vm.drawActor(false);
}

void Scene602::drawMonster(NextBigThingEngine &vm, uint number) {
	static const byte speakers[] = {15, 13, 12};
	const Actor &monster = vm._actors[number];
	const bool moves = monster.state() == kMonsterTurns || monster.state() == kMonsterTurnsBack;
	vm.drawAnimation(kMonstersChunk + number,
		monster.frame() + (moves ? 0 : vm.face(vm._speaking && vm._speaker == speakers[number])));
}

void Scene602::advance(NextBigThingEngine &vm) const {
	Actor &glass = vm._actors[kGlass];
	if (glass.state() == kGlassGoesDown && glass.isAtEnd())
		vm.playEffect(41, 0.75f);
	glass.advance();
	for (uint i = 0; i < kMonsterCount; ++i) {
		Actor &monster = vm._actors[i];
		const byte state = monster.state();
		if (state == kMonsterTurns || state == kMonsterTurnsBack) {
			monster.advance();
			if (monster.state() != state)
				monster.pause(30 + vm._random.getRandomNumber(49));
		} else if (state != kMonsterHasTea && !(vm._speaking && !vm.isPlayerTalking()) && !monster.isPaused()) {
			monster.set(state == kMonsterRests ? kMonsterTurns : kMonsterTurnsBack);
		}
	}
	advanceIceCaveFly(vm);
}

void Scene602::advanceIceCaveFly(NextBigThingEngine &vm) {
	Actor &fly = vm._actors[kFly];
	const byte state = fly.state();
	const bool called = vm._sceneValues[kFlyCalled];
	if (state == kFlyWorks) {
		if (called)
			moveIceCaveFly(vm, kFlyComes);
	} else if (state == kFlyListens) {
		if (!called) {
			moveIceCaveFly(vm, kFlyLeaves);
		} else if (!(vm._speaking && !vm.isPlayerTalking()) && !fly.isPaused()) {
			const uint chance = vm._random.getRandomNumber(99);
			if (chance < 20)
				moveIceCaveFly(vm, chance < 5 ? kFlyScratches : chance < 10 ? kFlyRubsHands : kFlyShakesWings);
		}
	} else {
		fly.advance();
		if (fly.state() == kFlyListens)
			moveIceCaveFly(vm, kFlyListens);
		else if (fly.state() == kFlyComes && fly.frame() == 11)
			vm.playEffect(44, 0.35f);
	}
}

void Scene602::moveIceCaveFly(NextBigThingEngine &vm, byte state) {
	static const byte sounds[] = {0, 45, 0, 46, 46, 46, 26, 27, 47};
	vm._actors[kFly].set(state);
	if (state == kFlyListens)
		vm._actors[kFly].pause(12 + vm._random.getRandomNumber(49));
	else
		vm.playEffect(sounds[state], 0.35f);
}

void Scene602::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kLaboratorySpot:
		if (!vm._atOnce)
			vm.walkInView(Common::Point((vm._state.position.x + 1320) / 2, 1199), 0xff, false);
		vm.enter(kLaboratory, 2, vm._atOnce);
		break;
	case kFlySpot:
		iceCaveFlyAction(vm, verb, item);
		break;
	case kImmaterialManSpot:
	case kPoetSpot:
	case kBigAlbertSpot:
		monsterAction(vm, spot, verb, item);
		break;
	case kBoxSpot:
		if (verb == kLook || (!flags[kTookTeaBag602] && !flags[kSeenBox602])) {
			flags[kSeenBox602] = 1;
			vm.say(21, 0);
		}
		if (verb == kLook)
			break;
		if (flags[kTookTeaBag602]) {
			vm.refuse();
		} else {
			vm.animate(kGiveChunk, 51, 57);
			flags[kTookTeaBag602] = 1;
			vm.take(kTeaBag, 22, 0);
		}
		break;
	default:
		break;
	}
}

void Scene602::iceCaveFlyAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenProfessorFly602];
	const bool hasHead = flags[kUsedRobotHeadWithProfessorFly602], hasBracelet = flags[kUsedBraceletWithProfessorFly602];
	const bool lastPart = flags[kChapter6Phase600] == 3;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!lastPart)
				vm.say(2, vm.nextLine(kSeenProfessorFly602, 2));
			else if (!flags[kTalkedToProfessorFly602])
				vm.say(2, 3);
			else
				vm.say(2, seen < 3 || vm._random.getRandomBit() ? 4 : 1);
			if (lastPart && flags[kTalkedToProfessorFly602])
				seen = 3;
			break;
		}
		vm._sceneValues[kFlyCalled] = 1;
		vm.say(3, 0);
		vm.waitForActor(kFly, kFlyListens);
		vm.say(3, hasHead && hasBracelet ? 4 : hasHead ? 2 : hasBracelet ? 3 : 1);
		if (lastPart)
			flags[kTalkedToProfessorFly602] = 1;
		break;
	case kRobotHead:
	case kBracelet:
		giveToFly(vm, item);
		break;
	case kRoboticBat:
	case kChipExtractor: {
		const uint row = item == kRoboticBat ? 6 : 8;
		vm._sceneValues[kFlyCalled] = 1;
		vm.say(row, 0);
		vm.waitForActor(kFly, kFlyListens);
		vm.say(row, 1);
		if (item == kChipExtractor && !flags[kUsedChipExtractorWithProfessorFly602]) {
			vm.say(8, 2);
			flags[kUsedChipExtractorWithProfessorFly602] = 1;
		}
		break;
	}
	case kReallyBigThing:
		vm.say(7, 0);
		break;
	case kPipe:
		vm.say(9, 0);
		break;
	case kTeaBag:
		vm.say(10, 0);
		break;
	default:
		break;
	}
	vm._sceneValues[kFlyCalled] = 0;
}

void Scene602::giveToFly(NextBigThingEngine &vm, byte item) {
	// He needs both the chip in the robot head and the glass in the bracelet.
	static const struct {
		byte first, shows, gives, leaves, last;
	} frames[] = {{22, 34, 40, 45, 47}, {2, 6, 11, 18, 18}};
	const bool head = item == kRobotHead;
	const uint chunk = head ? kRobotHeadChunk : kBraceletChunk;
	const auto &frame = frames[head];
	byte *flags = vm._state.flags;
	vm.animate(kGiveChunk, frame.first, frame.shows - 1);
	vm.animate(kGiveChunk, frame.shows, frame.gives - 1, chunk);
	vm.playEffect(head ? 42 : 43, 0.35f);
	vm.animate(kGiveChunk, frame.gives, frame.leaves - 1, chunk);
	vm._sceneValues[kOnShelf] = chunk;
	vm.animate(kGiveChunk, frame.leaves, frame.last);
	vm._sceneValues[kFlyCalled] = 1;
	vm.say(4, 0);
	vm.waitForActor(kFly, kFlyListens);
	vm.say(head ? 4 : 5, head);
	vm.removeItem(item);
	flags[head ? kUsedRobotHeadWithProfessorFly602 : kUsedBraceletWithProfessorFly602] = 1;
	if (flags[kUsedRobotHeadWithProfessorFly602] && flags[kUsedBraceletWithProfessorFly602]) {
		vm.say(5, 1);
		vm.say(5, 2);
		vm._musics[kLaboratoryMusic].fadeOut(2500);
		flags[kChapter6Phase600] = 2;
		vm.showGoal(32, TextStore::textId(vm._room.id, 5, 10));
		vm.playMovie("VF08");
		vm.stopSounds();
		vm.startChapter5(true);
		return;
	}
	vm.say(4, 2);
	vm.waitForActor(kFly, kFlyListens);
	vm._sceneValues[kFlyCalled] = 0;
	moveIceCaveFly(vm, head ? kFlyTakesHead : kFlyTakesBracelet);
	vm.waitForActor(kFly, kFlyWorks);
	vm._sceneValues[kOnShelf] = 0;
}

void Scene602::monsterAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kTalk) {
			// Every third time Dan listens to their game first.
			byte &count = vm._state.flags[kTalkedToMonsters602];
			if (!count)
				listenToMonsters(vm);
			vm.say(12, vm._random.getRandomNumber(3));
			count = (count + 1) % 3;
		} else if (spot == kImmaterialManSpot) {
			vm.say(11, vm._random.getRandomBit());
		} else if (spot == kPoetSpot) {
			vm.say(19, vm.nextLine(kSeenPoet602, 2));
		} else {
			vm.say(20, vm.nextLine(kSeenBigAlbert602, 2));
		}
		break;
	case kSteamGun:
		if (spot == kImmaterialManSpot)
			cleanImmaterialMan(vm);
		else
			vm.say(14, 0);
		break;
	case kRoboticBat:
		vm.say(15, 0);
		break;
	case kChipExtractor:
		vm.say(16, 0);
		break;
	case kTeaBag:
		vm.say(17, 0);
		break;
	case kPipe:
		vm.say(18, 0);
		break;
	default:
		break;
	}
}

void Scene602::openGlass(NextBigThingEngine &vm) {
	// Only a button on the wall lets Dan hear what they say, and be heard.
	vm.walkToSpot(kImmaterialManSpot);
	vm.animate(kButtonChunk, 1, 4);
	vm.playEffect(40, 0.75f);
	vm.animate(kButtonChunk, 5, 7);
	vm._actors[kGlass].set(kGlassGoesUp);
	vm.animate(kButtonChunk, 8, 11);
	vm.hold(kButtonChunk, 11, -1, true);
	vm.waitForActor(kGlass, kGlassIsUp);
}

void Scene602::listenToMonsters(NextBigThingEngine &vm) {
	// They play a game where one says the first letter of something, and the other two guess. Who starts is always another one.
	byte &last = vm._state.flags[kStartedGame602];
	uint who;
	do {
		who = vm._random.getRandomNumber(2);
	} while (who + 1 == last);
	last = who + 1;
	const uint question = 10 * (who + 1), letter = vm._random.getRandomNumber(2), answers = 40 + 18 * who + 6 * letter;
	openGlass(vm);
	for (uint i = 0; i < 5; ++i)
		vm.say(12, question + i);
	vm.say(12, question + 5 + letter);
	vm.say(12, answers + vm._random.getRandomNumber(2));
	vm.say(12, answers + 3 + vm._random.getRandomNumber(2));

	vm.animate(kButtonChunk, 10, 9);
	vm.playEffect(40, 0.75f);
	vm.animate(kButtonChunk, 8, 4);
	vm._actors[kGlass].set(kGlassGoesDown);
	vm.animate(kButtonChunk, 3, 1);
	vm.waitForActor(kGlass, kGlassIsDown);
}

void Scene602::cleanImmaterialMan(NextBigThingEngine &vm) {
	// Without his paint nobody can see him, and this is how the story ends.
	vm._held = 0;
	vm.say(13, 0);
	openGlass(vm);
	vm.say(13, 1);
	vm._musics[kLaboratoryMusic].fadeOut(1000);
	vm.playMovie("VF13");
	vm._state.flags[kUsedSteamGunWithImmaterialMan602] = 1;
	vm.showGoal(35, TextStore::textId(vm._room.id, 13, 30));
	vm.stopSounds();
	vm.playEnding();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
