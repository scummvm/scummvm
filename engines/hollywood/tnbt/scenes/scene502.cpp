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
	kMobileChunk = 5, kSpencerChunk, kElevatorChunk, kShowerheadChunk, kTakeHelmetChunk, kTakeShowerheadChunk, kFaucetChunk,
	kTurnFaucetChunk, kSafeChunk, kUseSafeChunk, kWaterChunk, kNoHelmetChunk
};
enum {
	kElevatorSpot = 1, kSafeSpot, kPaintingSpot, kBogeymanSpot, kShowerheadSpot, kFaucetSpot, kBrokenFaucetSpot, kBathtubSpot,
	kMobileSpot, kHelmetSpot
};
enum { kWaterStart };
enum { kSpencerSpeaker = 32 };
enum { kWaterTime = 40, kWaterLength = 121 };

class Scene502 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override { vm.advanceElevator(); }
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 744; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;
	bool isInElevator(Common::Point place) const override { return place.y < 744; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void bathroomSafeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void turnSafeDial(NextBigThingEngine &vm);
	static void trySafe(NextBigThingEngine &vm);
	static void meetSpencer(NextBigThingEngine &vm);
	static void bathroomPaintingAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void bogeymanAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void faucetAction(NextBigThingEngine &vm, Verb verb);
	static void turnFaucet(NextBigThingEngine &vm, bool water);
	static void closeFaucet(NextBigThingEngine &vm);
	static void brokenFaucetAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void bathtubAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToSpencer(NextBigThingEngine &vm);
	static void setUpSpencerDialogue(NextBigThingEngine &vm);
	static void spencerReply(NextBigThingEngine &vm, uint menu, uint option);
	static void playPaintingTheme(NextBigThingEngine &vm);
	static void leavePaintingTheme(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 1095, 724, 5, 7, 977, 788, 5}, {2, 460, 812, 7, 0, 264, 936, 7}
};

static const Scene502 kBathroomScene;

const Room kScene502 = {
	kBathroom, 3, {264, 0, 1635, 0}, {4}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kBathroomScene
};

void Scene502::init(NextBigThingEngine &vm) const {
	vm.setUpElevator();
	vm._map.change(RoomMap::kZone, 3, 0);
	updateRoom(vm);
}

void Scene502::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	RoomInfo::Hotspot *spots = vm._room.hotspots;
	// Once Spencer has spoken Liz can talk to him.
	if (flags[kUsedSafe502]) {
		spots[kPaintingSpot].nameVariant = flags[kUsedPaintWithQueenie505] ? 2 : 1;
		spots[kPaintingSpot].verbs = 2;
	}
	if (flags[kUsedSafe502] > 3)
		spots[kSafeSpot].approaches[kUse] = RoomInfo::kTurn;
	if (flags[kTookHelmet502])
		spots[kBogeymanSpot].approaches[kUse] = RoomInfo::kTurn;
	vm._map.change(RoomMap::kHotspot, kHelmetSpot, flags[kTookHelmet502] ? 0 : kBogeymanSpot);
	if (flags[kTookShowerhead502])
		vm._map.change(RoomMap::kHotspot, kShowerheadSpot, 0);
}

void Scene502::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way != 2) {
		vm.comeFromElevator(atOnce);
		return;
	}
	// Queenie has painted a body for Spencer, and he tells the combination.
	vm.playMovie("VE15", false, 1, 416);
	vm.placePlayer(vm._room.hotspots[kPaintingSpot].walkPoint, vm._room.hotspots[kPaintingSpot].facing);
	for (uint i = 10; i <= 17; ++i)
		vm.say(0, i);
	leavePaintingTheme(vm);
	vm.showGoal(27, TextStore::textId(vm._room.id, 0, 20));
	vm.walkInView(vm._room.hotspots[kSafeSpot].walkPoint, 7);
	turnSafeDial(vm);
	vm.animate(kUseSafeChunk, 11, 15);
	vm.playStep(0.15f);
	vm.animate(kUseSafeChunk, 16, 27);
	vm.placePlayer(vm._room.hotspots[kSafeSpot].walkPoint, vm._room.hotspots[kSafeSpot].facing);
	vm.take(kCourage, 0, 30);
	vm.say(0, 31);
}

void Scene502::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const bool talks = vm._speaking && vm._speaker == kSpencerSpeaker;
	const uint water = vm._sceneValues[kWaterStart] ? (vm._time - vm._sceneValues[kWaterStart]) / kWaterTime : (uint)kWaterLength;
	if (flags[kTookHelmet502])
		vm.drawAnimation(kNoHelmetChunk, 0);
	vm.drawActor(1);
	vm.drawAnimation(kMobileChunk, vm._time / NextBigThingEngine::kFrameTime % 30);
	// At first he has his head in his hands.
	vm.drawAnimation(kSpencerChunk, (flags[kUsedPaintWithQueenie505] ? 18 : 0) + vm.face(talks));
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(kSafeChunk, vm._animation == kUseSafeChunk && vm._frame > 10 ? vm._frame - 10 : 0);
	// The showerhead comes off in the hands of Liz.
	const bool unscrews = vm._animation == kTakeShowerheadChunk && vm._frame > 5;
	if (unscrews)
		vm.drawAnimation(kShowerheadChunk, vm._frame - 6);
	vm.drawActor(0);
	if (!flags[kTookShowerhead502] && !unscrews)
		vm.drawAnimation(kShowerheadChunk, 0);
	vm.drawAnimation(kFaucetChunk, vm._animation == kTurnFaucetChunk && vm._frame > 4 ? vm._frame - 4 : 0);
	if (water < kWaterLength)
		vm.drawAnimation(kWaterChunk, water);
}

void Scene502::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kElevatorSpot:
		vm.takeElevator();
		break;
	case kSafeSpot:
		bathroomSafeAction(vm, verb, item);
		break;
	case kPaintingSpot:
		bathroomPaintingAction(vm, verb, item);
		break;
	case kBogeymanSpot:
		bogeymanAction(vm, verb, item);
		break;
	case kShowerheadSpot:
		if (verb == kLook) {
			vm.say(18, 0);
			break;
		}
		if (!flags[kUsedFaucet502]) {
			vm.say(19, 0);
			turnFaucet(vm, true);
			vm.say(19, 1);
			vm.wait(160);
			vm.say(19, 2);
		}
		vm.animate(kTakeShowerheadChunk, 1, 9);
		vm.playEffect(72, 0.73f);
		vm.animate(kTakeShowerheadChunk, 10, 16);
		vm.playEffect(73, 0.73f);
		vm.animate(kTakeShowerheadChunk, 17, 19);
		flags[kTookShowerhead502] = 1;
		updateRoom(vm);
		vm.take(kShowerhead, 19, 3);
		break;
	case kFaucetSpot:
		faucetAction(vm, verb);
		break;
	case kBrokenFaucetSpot:
		brokenFaucetAction(vm, verb, item);
		break;
	case kBathtubSpot:
		bathtubAction(vm, verb, item);
		break;
	case kMobileSpot:
		if (item)
			vm.say(30, 0);
		else if (verb == kLook)
			vm.say(28, vm.nextLine(kSeenMobile502, 2));
		else
			vm.say(29, vm.nextLine(kUsedMobile502, 2));
		break;
	default:
		break;
	}
}

void Scene502::bathroomSafeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenSafe502], &tries = flags[kUsedSafe502];
	const bool opened = flags[kUsedPaintWithQueenie505];
	if (item) {
		if (item == kShowerhead)
			vm.say(5, vm.nextLine(kUsedShowerheadWithSafe502, 2));
		else if (opened)
			vm.refuse();
		else
			vm.say(item == kSewingKit ? 4 : 6, 0);
	} else if (verb == kLook) {
		if (opened) {
			vm.say(2, 4);
		} else if (!seen) {
			vm.say(2, 0);
			vm.wait(160);
			vm.say(2, 1);
			seen = 1;
		} else {
			const uint line = seen < 3 ? ++seen : vm._random.getRandomNumber(2);
			vm.say(2, line == 1 ? 3 : line);
		}
	} else if (opened) {
		vm.say(3, 40);
	} else if (!tries) {
		meetSpencer(vm);
	} else {
		if (tries < 4) {
			trySafe(vm);
			++tries;
			vm.say(3, 28 + tries);
		} else {
			vm.say(3, 30 + vm._random.getRandomNumber(2));
		}
		updateRoom(vm);
	}
}

void Scene502::turnSafeDial(NextBigThingEngine &vm) {
	vm.animate(kUseSafeChunk, 1, 3);
	vm.playStep(0.13f, -1, true);
	vm.animate(kUseSafeChunk, 4, 10);
	vm.hold(kUseSafeChunk, 10);
	vm.turnDial(74, 1, 0);
}

void Scene502::trySafe(NextBigThingEngine &vm) {
	turnSafeDial(vm);
	vm.animate(kUseSafeChunk, 9, 2);
	vm.playStep(0.15f);
	vm.animate(kUseSafeChunk, 1, 0);
	vm.placePlayer(vm._room.hotspots[kSafeSpot].walkPoint, vm._room.hotspots[kSafeSpot].facing);
}

void Scene502::meetSpencer(NextBigThingEngine &vm) {
	// The painting knows the combination, but Liz has never done anything for him.
	vm.say(3, 0);
	trySafe(vm);
	vm.playTheme(0, 0.45f, 3000, 0, kPaintingMusic);
	vm.say(3, 1);
	vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, 3, 2)));
	vm.walkInView(vm._room.hotspots[kPaintingSpot].walkPoint, 7);
	vm.finishSpeech();
	for (uint i = 3; i <= 13; ++i) {
		if (i <= 6 || i >= 10)
			vm.say(3, i);
	}
	leavePaintingTheme(vm);
	vm._state.flags[kUsedSafe502] = 1;
	vm.showGoal(27, TextStore::textId(vm._room.id, 3, 20));
	updateRoom(vm);
}

void Scene502::bathroomPaintingAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool met = flags[kUsedSafe502], helped = flags[kUsedPaintWithQueenie505];
	if (item && !met) {
		vm.say(9, 0);
		return;
	}
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(7, !met ? 0 : helped ? 3 : 1 + vm._random.getRandomBit());
		else if (verb == kUse)
			vm.say(8, 0);
		else
			talkToSpencer(vm);
		break;
	case kPaint:
		if (helped) {
			vm.say(14, 4);
		} else {
			for (uint i = 0; i < 4; ++i)
				vm.say(14, i);
		}
		break;
	case kSewingKit:
	case kDreamHipFlask: {
		const uint row = item == kSewingKit ? 10 : 13;
		if (helped) {
			vm.refuse();
		} else {
			vm.say(row, 0);
			vm.say(row, 1);
		}
		break;
	}
	case kShowerhead:
	case kDanceCard: {
		const uint row = item == kShowerhead ? 11 : 12;
		vm.say(row, 0);
		vm.say(row, 1);
		break;
	}
	default:
		break;
	}
}

void Scene502::bogeymanAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &uses = flags[kUsedBogeyman502];
	if (item) {
		// Sometimes the original looks for a line that is not there.
		const uint line = vm._random.getRandomNumber(2);
		if (line)
			vm.say(17, line - 1);
	} else if (verb == kLook) {
		vm.say(15, vm.nextLine(kSeenBogeyman502, 3));
	} else if (!flags[kTookHelmet502]) {
		vm.say(16, 0);
		vm.animate(kTakeHelmetChunk, 1, 7);
		flags[kTookHelmet502] = 1;
		updateRoom(vm);
		vm.take(kHelmet, 16, 1);
	} else {
		vm.say(16, uses == 0 || (uses > 1 && vm._random.getRandomBit()) ? 2 : 4);
		if (!uses && flags[kWentToMouth503]) {
			vm.wait(160);
			vm.say(16, 3);
		}
		uses = MIN(uses + 1, 2);
	}
}

void Scene502::faucetAction(NextBigThingEngine &vm, Verb verb) {
	byte *flags = vm._state.flags;
	byte &waterings = flags[kWateredCardTree502];
	if (verb == kLook) {
		const bool turned = flags[kUsedFaucet502] || waterings;
		vm.say(20, !turned ? 0 : !flags[kSeenFaucet502] ? 1 : vm._random.getRandomBit());
		flags[kSeenFaucet502] = turned;
	} else if (!flags[kTookShowerhead502]) {
		const bool first = !flags[kUsedFaucet502];
		if (first)
			vm.say(19, 0);
		turnFaucet(vm, true);
		if (first)
			vm.say(19, 1);
		flags[kUsedFaucet502] = 1;
	} else if (!flags[kUsedShowerheadWithCardTree503]) {
		vm.say(21, 0);
	} else if (!waterings) {
		// The water comes out in another room.
		turnFaucet(vm, false);
		vm._noises[0].fadeOut(500);
		vm._noises[1].fadeOut(500);
		vm.playEffect(79, 0.77f);
		vm.playMovie("VE06");
		vm.playNoise(0, 56, 0.8f, 0.5f, 500);
		vm.playNoise(1, 57, 0.8f, 0.5f, 500);
		closeFaucet(vm);
		waterings = 1;
	} else {
		vm.say(21, waterings < 3 ? waterings++ : 1 + vm._random.getRandomBit());
	}
}

void Scene502::turnFaucet(NextBigThingEngine &vm, bool water) {
	vm.animate(kTurnFaucetChunk, 1, 6);
	if (water) {
		vm.playEffect(78, 0.77f);
		vm._sceneValues[kWaterStart] = vm.gameTime();
	}
	vm.animate(kTurnFaucetChunk, 7, 7);
	vm.playEffect(70, 0.7f);
	vm.animate(kTurnFaucetChunk, 8, 13);
	vm.playEffect(71, 0.7f);
	vm.animate(kTurnFaucetChunk, 14, 23);
	vm.hold(kTurnFaucetChunk, 23);
	if (water) {
		vm.wait(1000);
		closeFaucet(vm);
		while (vm.running() && vm.gameTime() - vm._sceneValues[kWaterStart] < kWaterLength * kWaterTime && !vm.poll(false))
			vm.tick();
		vm._sceneValues[kWaterStart] = 0;
	}
}

void Scene502::closeFaucet(NextBigThingEngine &vm) {
	vm.animate(kTurnFaucetChunk, 22, 18);
	vm.playEffect(71, 0.7f);
	vm.animate(kTurnFaucetChunk, 17, 10);
	vm.playEffect(70, 0.7f, 0.6f);
	vm.animate(kTurnFaucetChunk, 9, 0);
}

void Scene502::brokenFaucetAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &seen = vm._state.flags[kSeenBrokenFaucet502];
	if (item) {
		vm.say(item == kSewingKit ? 23 : 24, 0);
	} else if (verb != kLook) {
		vm.say(31, vm.nextLine(kUsedBrokenFaucet502, 2));
	} else {
		vm.say(22, seen < 2 ? seen : vm._random.getRandomBit());
		if (seen == 1) {
			vm.wait(160);
			vm.say(22, 2);
		}
		seen = MIN(seen + 1, 2);
	}
}

void Scene502::bathtubAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &seen = vm._state.flags[kSeenBathtub502];
	if (item) {
		vm.say(27, vm.nextLine(kUsedItemWithBathtub502, 2));
	} else if (verb != kLook) {
		vm.say(26, vm.nextLine(kUsedBathtub502, 2));
	} else {
		vm.say(25, seen < 3 ? MIN<uint>(seen, 1) : vm._random.getRandomBit());
		if (seen == 2) {
			vm.wait(160);
			vm.say(25, 2);
		}
		seen = MIN(seen + 1, 3);
	}
}

void Scene502::talkToSpencer(NextBigThingEngine &vm) {
	vm.say(90, 0);
	playPaintingTheme(vm);
	vm.say(91, vm.nextLine(kTalkedToSpencer502, 4));
	setUpSpencerDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 30);
			vm.say(93, 30);
			break;
		}
		spencerReply(vm, menu, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	leavePaintingTheme(vm);
}

void Scene502::setUpSpencerDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool helped = flags[kUsedPaintWithQueenie505];
	vm._dialogue.clear();
	// Liz asks for the combination in three ways, and then he does not let her finish.
	for (uint i = 0; i < 3; ++i)
		vm._dialogue.setOption(0, i, !helped && !i, 0, 92, i, 93, i);
	vm._dialogue.setOption(0, 3, false, 0, 92, 3, 0, 0, false, true);
	vm._dialogue.setOption(0, 4, helped, 0, 92, 10, 93, 10);
	vm._dialogue.setOption(0, 5, !helped, 0, 92, 11);
	vm._dialogue.setOption(0, 6, helped, 0, 92, 15, 93, 15);
	vm._dialogue.setOption(0, 7, !flags[kAsked502_92_20], 0, 92, 20, 93, 20);
	vm._dialogue.setOption(0, 8, flags[kAsked502_92_20], 1, 92, 21);
	// The first dance on her card is a tango, and the orchestra cannot play it.
	const bool tango = flags[kTookDanceCard503] && !flags[kTunedOrchestra504] && !flags[kAsked502_92_22];
	vm._dialogue.setOption(0, 9, tango, 0, 92, 22, 93, 22);
	static const byte farewells[] = {0, 1, 1, 2};
	const uint talks = flags[kLeftSpencer502], line = 30 + (talks < 3 ? talks : farewells[vm._random.getRandomNumber(3)]);
	vm._dialogue.setOption(0, 10, true, Dialogue::kEnd, 92, line, 93, line);

	for (uint i = 0; i < 4; ++i)
		vm._dialogue.setOption(1, i, true, 1, 94, i, 95, i);
	vm._dialogue.setOption(1, 19, true, 0, 94, 4);
}

void Scene502::spencerReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	if (menu)
		return;
	switch (option) {
	case 0:
	case 1:
	case 2:
		vm._dialogue.showOption(0, option + 1);
		break;
	case 3:
		vm.say(92, 4);
		vm.say(93, 4);
		break;
	case 5:
		vm.say(93, 11 + vm.nextLine(kAsked502_92_11, 4));
		break;
	case 7:
		flags[kAsked502_92_20] = 1;
		break;
	case 9:
		vm.say(92, 23);
		vm.say(93, 23);
		flags[kAsked502_92_22] = 1;
		break;
	case 10:
		flags[kLeftSpencer502] = MIN(flags[kLeftSpencer502] + 1, 3);
		break;
	default:
		break;
	}
}

void Scene502::startRoomSound(NextBigThingEngine &vm) const {
	// When Liz comes through the painting they start in the movie.
	if (vm._way == 2)
		return;
	vm.playNoise(0, 56, 0.8f);
	vm.playNoise(1, 57, 0.8f);
}

void Scene502::playPaintingTheme(NextBigThingEngine &vm) {
	if (vm._musics[kPaintingMusic].isPlaying())
		vm._musics[kPaintingMusic].fadeTo(0.45f, 3000);
	else
		vm.playTheme(0, 0.45f, 3000, kAnywhere, kPaintingMusic);
}

void Scene502::leavePaintingTheme(NextBigThingEngine &vm) {
	vm._musics[kPaintingMusic].fadeOut(4000);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
