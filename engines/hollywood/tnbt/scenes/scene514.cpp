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
	kElevatorChunk = 4, kZelssiusChunk, kCutZelssiusChunk, kLizChunk, kNearRobotChunk, kFarRobotChunk, kUseMagnetChunk,
	kScratchRecordChunk, kCarsChunk, kEmptyCarsChunk, kMotorcycleChunk, kRecordChunk, kLeftSparkChunk, kRightSparkChunk,
	kTakeParachuteChunk, kSpeakersChunk, kMalletChunk
};
enum { kElevatorSpot = 1, kZelssiusSpot, kGramophoneSpot, kSpeakerSpot, kCarSpot, kOtherSpeakerSpot };
// Everything here goes round and round. The robots march while Zelssius beats his drums.
enum { kDrummer, kCars, kMotorcycle, kRecord, kLeftSpark, kRightSpark };
enum { kCarsComeNearer, kCarIsNear, kCarsGoAway };
// The record says one of its two lines after some steps of the robots. Now and then one hears some notes with the drums.
enum { kRecordPause, kRecordLine, kRecordEnd, kSpeakersFrame, kDrumNote, kDrumRounds };
enum { kRobotFrames = 14, kFirstNote = 102, kLastNote = 110, kLoudestSpeakers = 3, kRecordEffect = 4 };

class Scene514 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playNoise(0, 99, 0.7f); }
	// Nobody ever plays anything here: one hears only strange sounds.
	uint musicChannel() const override { return kOrchestraMusic; }
	bool isInElevator(Common::Point place) const override { return place.x < 130; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void advanceDrums(NextBigThingEngine &vm, uint beat);
	static void drummerAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToDrummer(NextBigThingEngine &vm);
	static void gramophoneAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void scratchRecord(NextBigThingEngine &vm);
	static void carAction(NextBigThingEngine &vm, Verb verb, byte item);
};

static const Entrance kEntrances[] = {{1, 44, 951, 3, 0, 203, 986, 3}};

static const Scene514 kMachineHallScene;

const Room kScene514 = {
	kMachineHall, 2, {203, 0, 0, 0}, {}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kMachineHallScene
};

void Scene514::init(NextBigThingEngine &vm) const {
	static const AnimationState drummerStates[] = {{0, 27, 0}}, turnStates[] = {{0, 47, 0}}, sparkStates[] = {{0, 23, 0}};
	static const AnimationState carStates[] = {{0, 35, 1}, {36, 36, 2}, {37, 47, 0}};
	vm.setUpElevator();
	vm._actors[kDrummer].setStates(drummerStates);
	vm._actors[kDrummer].setFrame(vm._random.getRandomNumber(13));
	vm._actors[kCars].setStates(carStates);
	vm._actors[kCars].setFrame(vm._random.getRandomNumber(35));
	vm._actors[kMotorcycle].setStates(turnStates);
	vm._actors[kMotorcycle].setFrame(vm._random.getRandomNumber(47));
	vm._actors[kRecord].setStates(turnStates);
	vm._actors[kRecord].setFrame(vm._random.getRandomNumber(47));
	for (uint spark = kLeftSpark; spark <= kRightSpark; ++spark) {
		vm._actors[spark].setStates(sparkStates);
		vm._actors[spark].setFrame(vm._random.getRandomNumber(23));
	}
	vm._sceneValues[kRecordPause] = 1 + vm._random.getRandomNumber(9);
	vm._sceneValues[kRecordLine] = vm._random.getRandomBit();
	vm._map.change(RoomMap::kZone, 2, 0);
	vm._room.hotspots[kOtherSpeakerSpot].name = kSpeakerSpot;
	updateRoom(vm);
}

void Scene514::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	if (flags[kSeenGramophone514])
		vm._room.hotspots[kGramophoneSpot].approaches[kLook] = RoomInfo::kTurn;
	if (flags[kTookParachute514]) {
		vm._room.hotspots[kCarSpot].approaches[kUse] = RoomInfo::kTurn;
		vm._room.hotspots[kCarSpot].arrow = 1;
	}
}

void Scene514::enter(NextBigThingEngine &vm, uint, bool atOnce) const {
	byte &visited = vm._state.flags[kVisitedRoom514];
	if (!visited)
		vm._sceneValues[kRecordPause] = 100;
	vm.comeFromElevator(atOnce);
	if (!visited) {
		vm.say(0, 0);
		vm.say(0, 10);
		vm.say(0, 1);
		vm.say(0, 11);
		vm._sceneValues[kRecordPause] = 10;
		vm._sceneValues[kRecordLine] = 0;
		visited = 1;
	}
}

void Scene514::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const uint beat = vm._actors[kDrummer].frame(), step = beat % kRobotFrames;
	vm.drawActor(1);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(flags[kTookPieceOfApron514] ? kCutZelssiusChunk : kZelssiusChunk, beat);
	vm.drawAnimation(kFarRobotChunk, step);
	vm.drawAnimation(flags[kTookParachute514] ? kEmptyCarsChunk : kCarsChunk, vm._actors[kCars].frame());
	vm.drawAnimation(kMotorcycleChunk, vm._actors[kMotorcycle].frame());
	vm.drawAnimation(kLeftSparkChunk, vm._actors[kLeftSpark].frame());
	vm.drawAnimation(kRightSparkChunk, vm._actors[kRightSpark].frame());
	vm.drawAnimation(kMalletChunk, beat);
	vm.drawAnimation(kRecordChunk, vm._actors[kRecord].frame());
	vm.drawAnimation(kSpeakersChunk, vm._sceneValues[kSpeakersFrame]);
	vm.drawAnimation(kNearRobotChunk, step);
	vm.drawActor(0);
}

uint Scene514::isBehind(const NextBigThingEngine &, Common::Point position, byte) const {
	return position.y < 948 && position.x < 200;
}

void Scene514::advance(NextBigThingEngine &vm) const {
	vm.advanceElevator(0.2f);
	for (uint i = kDrummer; i <= kRightSpark; ++i)
		vm._actors[i].advance();
	const uint beat = vm._actors[kDrummer].frame();
	int &pause = vm._sceneValues[kRecordPause], &line = vm._sceneValues[kRecordLine], &speakers = vm._sceneValues[kSpeakersFrame];
	if (beat % kRobotFrames == 0 && --pause <= 0) {
		vm._sceneValues[kRecordEnd] = vm.gameTime() +
			vm._audio.playVoice(TextStore::textId(vm._room.id, 0, line), vm._ownEffects[kRecordEffect], GameAudio::kRecorded);
		pause = 10;
		line = !line;
	}
	// The speakers shake with the voice.
	if ((int)vm.gameTime() > vm._sceneValues[kRecordEnd] && !(vm._speaking && !vm.isPlayerTalking()))
		speakers = 0;
	else if (!speakers || (speakers < kLoudestSpeakers && vm._random.getRandomBit()))
		speakers = MIN<int>(speakers + 1 + vm._random.getRandomBit(), kLoudestSpeakers);
	else
		speakers = MAX<int>(speakers - 1 - vm._random.getRandomBit(), 0);
	advanceDrums(vm, beat);
}

void Scene514::advanceDrums(NextBigThingEngine &vm, uint beat) {
	int &note = vm._sceneValues[kDrumNote], &rounds = vm._sceneValues[kDrumRounds];
	if (!note && vm._random.getRandomNumber(149) == 1) {
		rounds = 2 + vm._random.getRandomNumber(5);
		note = kFirstNote;
	}
	const bool strong = !beat, weak = beat == kRobotFrames;
	if (strong || weak)
		vm.playEffect(vm._ownEffects[strong ? 2 : 3], strong ? 101 : 100, 0.8f, 1);
	// The first note comes with the weaker beat, and the last one goes before it.
	if ((weak && note) || (strong && note > kFirstNote)) {
		vm.playEffect(note++);
	} else if (note == kLastNote && beat == 7) {
		vm.playEffect(note);
		note = rounds-- > 0 ? kFirstNote : 0;
	}
}

void Scene514::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kElevatorSpot:
		vm.takeElevator();
		break;
	case kZelssiusSpot:
		drummerAction(vm, verb, item);
		break;
	case kGramophoneSpot:
		gramophoneAction(vm, verb, item);
		break;
	case kSpeakerSpot:
	case kOtherSpeakerSpot:
		if (item)
			vm.say(21, vm._state.flags[kUsedMagnetWithGramophone514]);
		else if (verb == kLook)
			vm.say(19, vm.nextLine(kSeenLoudspeaker514, 2));
		else
			vm.say(20, vm.nextLine(kUsedLoudspeaker514, 2));
		break;
	case kCarSpot:
		carAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene514::drummerAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kTalk)
			talkToDrummer(vm);
		else if (!flags[kTalkedToDrZelssius514])
			vm.say(2, 0);
		else if (!flags[kUsedCrankWithDrZelssius514])
			vm.say(2, flags[kSeenDrZelssius514] ? vm._random.getRandomBit() : 1);
		else
			vm.say(2, flags[kFeltNothing514] ? vm._random.getRandomNumber(2) : 2);
		if (verb == kLook && flags[kTalkedToDrZelssius514])
			flags[flags[kUsedCrankWithDrZelssius514] ? kFeltNothing514 : kSeenDrZelssius514] = 1;
		break;
	case kDreamTickets:
		vm.say(4, 0);
		break;
	case kDreamBracelet:
		vm.say(5, 0);
		break;
	case kClamp:
		vm.say(6, 0);
		break;
	case kMagnet:
		vm.animate(kLizChunk, 70, 111);
		vm.say(7, 0);
		break;
	case kTomTom:
		vm.say(8, 0);
		break;
	case kApple:
		vm.say(9, 0);
		break;
	case kKnife:
		if (flags[kTookPieceOfApron514]) {
			vm.say(10, 3);
			break;
		}
		vm.say(10, 0);
		vm.animate(kLizChunk, 114, 129);
		flags[kTookPieceOfApron514] = 1;
		vm.take(kPieceOfApron, 10, 1);
		vm.say(10, 2);
		break;
	case kDoll:
		// A real voodoo doll needs something of him and something that he likes.
		vm.say(11, (flags[kTookPieceOfApron514] > 0) + (flags[kTookTickets517] > 0));
		break;
	case kDreamCrank: {
		byte &used = flags[kUsedCrankWithDrZelssius514];
		if (!used)
			vm.say(12, 0);
		if (used == 1) {
			vm.say(12, 2);
		} else {
			vm.animate(kLizChunk, 38, 67);
			vm.say(12, 1);
		}
		used = MIN(used + 1, 2);
		break;
	}
	default:
		break;
	}
}

void Scene514::talkToDrummer(NextBigThingEngine &vm) {
	const RoomInfo::Hotspot &zelssius = vm._room.hotspots[kZelssiusSpot];
	byte &talked = vm._state.flags[kTalkedToDrZelssius514];
	if (!talked) {
		vm.say(3, 0);
		vm.walkInView(zelssius.walkPoint, zelssius.facing);
		vm.say(3, 1);
		vm.wait(2000);
		vm.say(3, 2);
		vm.animate(kLizChunk, 2, 35);
		talked = 1;
		vm.say(3, 3);
	} else if (talked == 1 || vm._random.getRandomNumber(9) < 8) {
		vm.say(3, 4);
		vm.wait(160);
		vm.say(3, 5);
		talked = 2;
	} else {
		vm.walkInView(zelssius.walkPoint, zelssius.facing);
		vm.animate(kLizChunk, 2, 35);
		vm.say(3, 4);
	}
}

void Scene514::gramophoneAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(13, vm.nextLine(kSeenGramophone514, 2));
			updateRoom(vm);
		} else {
			vm.say(14, vm.nextLine(kUsedGramophone514, 2));
		}
		break;
	case kMagnet:
		vm.walkTo(854, 894, vm._room.hotspots[kZelssiusSpot].facing);
		vm.animate(kUseMagnetChunk, 2, 26);
		vm.playEffect(120, 0.43f);
		vm.animate(kUseMagnetChunk, 27, 38);
		vm.playEffect(121, 0.43f);
		vm.animate(kUseMagnetChunk, 39, 51);
		vm.say(15, 0);
		flags[kUsedMagnetWithGramophone514] = 1;
		break;
	case kClamp:
		vm.say(16, 0);
		break;
	case kKnife:
		if (!flags[kUsedKnifeWithGramophone514])
			vm.say(17, 0);
		scratchRecord(vm);
		flags[kUsedKnifeWithGramophone514] = 1;
		vm.say(17, 1);
		break;
	case kDreamCrank:
		vm.say(18, 0);
		break;
	default:
		break;
	}
}

void Scene514::scratchRecord(NextBigThingEngine &vm) {
	vm.animate(kScratchRecordChunk, 2, 3);
	vm.playStep(0.47f);
	vm.animate(kScratchRecordChunk, 4, 13);
	vm.playEffect(122, 0.48f);
	vm.animate(kScratchRecordChunk, 14, 17);
	vm.hold(kScratchRecordChunk, 17);
	vm.wait(1000);
	const int line = vm._sceneValues[kRecordLine];
	vm.animate(kScratchRecordChunk, 16, 2);
	vm.playStep(0.47f);
	vm.animate(kScratchRecordChunk, 1, 1);
	// Then she listens to what it says.
	if (line == vm._sceneValues[kRecordLine])
		vm._sceneValues[kRecordPause] = 1;
	while (vm.running() && (line == vm._sceneValues[kRecordLine] || (int)vm.gameTime() < vm._sceneValues[kRecordEnd]) &&
			!vm.poll(false))
		vm.tick();
}

void Scene514::carAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &took = vm._state.flags[kTookParachute514];
	if (item) {
		vm.say(item == kDreamCrank ? 24 : 25, 0);
	} else if (verb == kLook) {
		vm.say(22, took ? 1 + vm.nextLine(kSeenCar514, 2) : 0);
	} else if (!took) {
		vm.waitForActor(kCars, kCarIsNear);
		vm.animate(kTakeParachuteChunk, 2, 8);
		took = 1;
		updateRoom(vm);
		vm.take(kDreamParachute, 23, 0);
	} else {
		vm.say(23, took == 1 ? 1 : 1 + vm._random.getRandomBit());
		took = 2;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
