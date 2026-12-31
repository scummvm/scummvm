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
	kClockChunk = 4, kElevatorChunk, kTakeBearChunk, kNoHipFlaskChunk, kTakeHipFlaskChunk, kTakeJuicerChunk, kArmandoChunk,
	kLizChunk, kNoJuicerChunk, kNoBearChunk
};
enum {
	kElevatorSpot = 1, kJuicerSpot, kHipFlaskSpot, kBearSpot, kIceBucketSpot, kArmandoSpot, kClockSpot, kPriceListSpot,
	kBarSpot, kOrchestraSpot
};
enum { kArmandoListens };
enum { kArmando };
enum { kArmandoReads, kArmandoLooksUp = 3, kArmandoTalks, kArmandoLooksDown };
// Liz bends to Armando, and she has a frame where she shows him her card.
enum { kLizShowsCard = 26, kLizGivesCard = 45, kLizBends = 8 };
enum { kArmandoSpeaker = 33 };
// The pieces of the orchestra: a tango, and then the other dances in the order of the menu. The last one is silence.
enum { kTango = 15, kNoPiece = 21 };

class Scene504 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playNoise(0, 59, 0.3f); }
	uint musicChannel() const override { return kOrchestraMusic; }
	uint musicPiece(const NextBigThingEngine &vm) const override;
	bool isInElevator(Common::Point place) const override { return place.x > 1890; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void finishDance(NextBigThingEngine &vm);
	static void showDanceCard(NextBigThingEngine &vm);
	static void iceBucketAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void armandoAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void orchestraAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToArmando(NextBigThingEngine &vm);
	static void setUpArmandoDialogue(NextBigThingEngine &vm);
	static void armandoReply(NextBigThingEngine &vm, uint option);
	static void talkToOrchestra(NextBigThingEngine &vm);
	static void playOrchestra(NextBigThingEngine &vm, uint piece);
};

static const Entrance kEntrances[] = {
	{1, 1976, 959, 5, 7, 1743, 992, 5}, {2, 1485, 831, 1, 0, 1485, 831, 1}, {3, 988, 871, 7, 0, 988, 871, 7}
};

static const Scene504 kBallroomScene;

const Room kScene504 = {kBallroom, 3, {}, {}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kBallroomScene};

void Scene504::init(NextBigThingEngine &vm) const {
	static const AnimationState armandoStates[] = {{0, 0, 0}, {1, 14, 0}, {15, 34, 0}, {41, 45, 4}, {46, 46, 4}, {45, 41, 0}};
	vm.setUpElevator();
	vm._actors[kArmando].setStates(armandoStates);
	vm._map.change(RoomMap::kZone, 3, 0);
	updateRoom(vm);
}

void Scene504::updateRoom(NextBigThingEngine &vm) {
	// Until the orchestra has learned the tango Liz can only try with its instruments, once Armando has seen her card.
	const byte *flags = vm._state.flags;
	vm._room.hotspots[kOrchestraSpot].verbs = flags[kShownDanceCard504] && !flags[kTunedOrchestra504] ? 1 : 2;
	if (flags[kTookJuicer504])
		vm._map.change(RoomMap::kHotspot, kJuicerSpot, 0);
	if (flags[kTookHipFlask504])
		vm._map.change(RoomMap::kHotspot, kHipFlaskSpot, 0);
	if (flags[kTookTeddyBear504])
		vm._map.change(RoomMap::kHotspot, kBearSpot, kIceBucketSpot);
	if (flags[kSeenPriceList504])
		vm._room.hotspots[kPriceListSpot].approaches[kLook] = RoomInfo::kTurn;
}

void Scene504::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	const RoomInfo::Hotspot &orchestra = vm._room.hotspots[kOrchestraSpot];
	if (way == 2 && flags[kTunedOrchestra504] != 1) {
		vm.placePlayer(orchestra.walkPoint, 1);
	} else if (way == 2) {
		finishDance(vm);
	} else if (way == 3) {
		showDanceCard(vm);
	} else {
		vm.comeFromElevator(atOnce);
		if (!flags[kVisitedRoom504]) {
			vm.say(0, 0);
			vm.turnPlayer(vm.facingSpot(kOrchestraSpot));
			vm.say(0, 1);
			vm.walkToSpot(kArmandoSpot);
			flags[kVisitedRoom504] = 1;
			talkToArmando(vm);
		}
	}
}

void Scene504::finishDance(NextBigThingEngine &vm) {
	vm.placePlayer(vm._room.hotspots[kArmandoSpot].walkPoint, 7);
	vm._actors[kArmando].set(kArmandoTalks);
	vm._sceneValues[kArmandoListens] = 1;
	vm._state.flags[kTunedOrchestra504] = 2;
	if (vm._state.flags[kWentToMouth503]) {
		// Now Liz has both halves of the last button.
		vm.speak(TextStore::textId(kJungle, 90, 0));
		vm.enter(kElevatorPanel, 2);
		return;
	}
	vm.take(kThirdButton, 3, 5, kCrocodile);
	vm.say(62, 41);
	vm.say(63, 42);
	vm._sceneValues[kArmandoListens] = 0;
}

void Scene504::showDanceCard(NextBigThingEngine &vm) {
	vm.placePlayer(vm._room.hotspots[kArmandoSpot].walkPoint, 7);
	vm._actors[kArmando].set(kArmandoTalks);
	vm._sceneValues[kArmandoListens] = 1;
	vm.hold(kLizChunk, kLizShowsCard, -1, true);
	vm.say(0, 10);
	vm.say(0, 11);
	// They say the same words together.
	vm.sayTogether(0, 12, 0, 13);
	for (uint i = 14; i <= 16; ++i)
		vm.say(0, i);
	vm.animate(kLizChunk, kLizGivesCard, 57);
	vm.hold(kLizChunk, kLizBends, -1, true);
	for (uint i = 17; i <= 20; ++i)
		vm.say(0, i);
	vm._sceneValues[kArmandoListens] = 0;
	vm.endGesture();
	vm._state.flags[kShownDanceCard504] = 1;
	updateRoom(vm);
}

void Scene504::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const Actor &armando = vm._actors[kArmando];
	const bool talks = vm._speaking && vm._speaker == kArmandoSpeaker;
	if (flags[kTookHipFlask504])
		vm.drawAnimation(kNoHipFlaskChunk, 0);
	if (flags[kTookJuicer504])
		vm.drawAnimation(kNoJuicerChunk, 0);
	if (flags[kTookTeddyBear504])
		vm.drawAnimation(kNoBearChunk, 0);
	vm.drawAnimation(kClockChunk, vm._time / NextBigThingEngine::kFrameTime % 145);
	vm.drawAnimation(kArmandoChunk, armando.frame() + (armando.state() == kArmandoTalks ? vm.face(talks) : 0));
	vm.drawActor(1);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawActor(0);
}

uint Scene504::isBehind(const NextBigThingEngine &, Common::Point position, byte zone) const {
	return position.x > 1890 && zone == 3;
}

void Scene504::advance(NextBigThingEngine &vm) const {
	Actor &armando = vm._actors[kArmando];
	const bool listens = vm._sceneValues[kArmandoListens];
	vm.advanceElevator();
	switch (armando.state()) {
	case kArmandoReads:
		// Now and then he turns some pages.
		if (listens)
			armando.set(kArmandoLooksUp);
		else if (!vm._random.getRandomNumber(39))
			armando.set(1 + vm._random.getRandomBit());
		break;
	case 1:
	case 2:
		if (armando.isAtEnd() && !listens && !vm._random.getRandomNumber(2))
			armando.set(armando.state());
		else
			armando.advance();
		break;
	case kArmandoTalks:
		if (!listens)
			armando.set(kArmandoLooksDown);
		break;
	default:
		armando.advance();
		if (armando.state() == kArmandoLooksUp && armando.frame() == 43)
			vm.playEffect(85, 0.47f);
		break;
	}
}

void Scene504::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kElevatorSpot:
		vm.takeElevator();
		break;
	case kJuicerSpot:
		if (verb == kLook) {
			vm.say(2, 0);
		} else {
			vm.animate(kTakeJuicerChunk, 1, 5);
			vm.playStep(0.4f);
			vm.animate(kTakeJuicerChunk, 6, 7);
			flags[kTookJuicer504] = 1;
			updateRoom(vm);
			vm.take(kJuicer, 3, 0);
		}
		break;
	case kHipFlaskSpot:
		if (verb == kLook) {
			vm.say(4, 0);
		} else {
			vm.animate(kTakeHipFlaskChunk, 1, 3);
			vm.playStep(0.32f, -1, true);
			vm.animate(kTakeHipFlaskChunk, 4, 8);
			flags[kTookHipFlask504] = 1;
			updateRoom(vm);
			vm.take(kDreamHipFlask, 5, 0);
		}
		break;
	case kBearSpot:
		if (verb == kLook) {
			vm.say(6, 0);
		} else {
			vm.animate(kTakeBearChunk, 1, 7);
			flags[kTookTeddyBear504] = 1;
			updateRoom(vm);
			vm.take(kTeddyBear, 7, 0);
		}
		break;
	case kIceBucketSpot:
		iceBucketAction(vm, verb, item);
		break;
	case kArmandoSpot:
		armandoAction(vm, verb, item);
		break;
	case kClockSpot:
		if (item)
			vm.say(item == kSewingKit ? 24 : 25, 0);
		else if (verb == kLook)
			vm.say(22, vm.nextLine(kSeenClock504, 3));
		else
			vm.say(23, vm.nextLine(kUsedClock504, 3));
		break;
	case kPriceListSpot:
		if (verb == kLook) {
			vm.say(26, vm.nextLine(kSeenPriceList504, 3));
			updateRoom(vm);
		} else {
			vm.say(27, vm.nextLine(kUsedPriceList504, 2));
		}
		break;
	case kBarSpot:
		if (item == kDreamHipFlask) {
			vm.say(30, 0);
		} else if (item) {
			vm.say(31, vm.nextLine(kUsedItemWithBar504, 3));
		} else if (verb == kLook) {
			vm.say(28, vm.nextLine(kSeenBar504, 3));
		} else if (flags[kUsedBar504]) {
			vm.say(29, vm._random.getRandomNumber(3));
		} else {
			flags[kUsedBar504] = 1;
			for (uint i = 0; i < 4; ++i) {
				if (i)
					vm.wait(160);
				vm.say(29, i);
			}
		}
		break;
	case kOrchestraSpot:
		orchestraAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene504::iceBucketAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &seen = vm._state.flags[kSeenIceBucket504];
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			// The first two thoughts go on for a second line.
			const bool longer = seen < 2;
			const uint thought = vm.nextLine(kSeenIceBucket504, 3);
			vm.say(8, thought * 2);
			if (longer) {
				vm.wait(160);
				vm.say(8, thought * 2 + 1);
			}
		} else {
			vm.say(9, vm.nextLine(kUsedIceBucket504, 2));
		}
		break;
	case kTeddyBear:
		vm.say(10, 0);
		break;
	case kShowerhead:
		vm.say(11, 0);
		break;
	case kDreamHipFlask:
		vm.say(12, 0);
		break;
	default:
		break;
	}
}

void Scene504::armandoAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(13, vm.nextLine(kSeenArmando504, 3));
		else
			talkToArmando(vm);
		break;
	case kShowerhead:
		vm.say(15, 0);
		break;
	case kDreamHipFlask:
		vm.say(16, 0);
		break;
	case kDreamNotebook:
		vm.say(17, 0);
		break;
	case kTeddyBear:
		vm.say(18, 0);
		break;
	case kHelmet:
		vm.say(19, 0);
		break;
	case kPaint:
		vm.say(20, 0);
		break;
	case kCourage:
		vm.say(21, 0);
		break;
	default:
		break;
	}
}

void Scene504::orchestraAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kTalk) {
			talkToOrchestra(vm);
		} else if (verb == kUse) {
			vm._musics[kOrchestraMusic].fadeOut(500);
			vm.enter(kFlowerpot, 1);
		} else if (!flags[kShownDanceCard504]) {
			vm.say(32, vm.nextLine(kSeenOrchestra504, 2));
		} else if (!flags[kTunedOrchestra504]) {
			vm.say(32, 2 + vm.nextLine(kSeenSilentOrchestra504, 2));
		} else {
			const uint line = vm._random.getRandomNumber(2);
			vm.say(32, !flags[kSeenTunedOrchestra504] || line == 2 ? 4 : line);
			flags[kSeenTunedOrchestra504] = 1;
		}
		break;
	case kSewingKit:
		vm.say(35, 0);
		break;
	case kShowerhead:
		vm.say(36, 0);
		break;
	case kDanceCard:
		vm.say(37, 0);
		break;
	case kDreamHipFlask:
		vm.say(38, 0);
		break;
	default:
		break;
	}
}

void Scene504::talkToArmando(NextBigThingEngine &vm) {
	byte &talked = vm._state.flags[kTalkedToArmando504];
	vm.startGesture(kLizChunk, kLizBends);
	vm.say(90, talked ? 20 : 0);
	vm._sceneValues[kArmandoListens] = 1;
	vm.waitForActor(kArmando, kArmandoTalks);
	if (talked) {
		vm.say(91, 20);
	} else {
		vm.say(91, 0);
		for (uint i = 1; i < 4; ++i) {
			vm.say(90, i);
			vm.say(91, i);
		}
		for (uint i = 4; i <= 6; ++i) {
			if (i > 4)
				vm.wait(160);
			vm.say(90, i);
		}
		vm.say(91, 6);
		for (uint i = 10; i <= 12; ++i) {
			vm.say(90, i);
			vm.say(91, i);
		}
		talked = 1;
	}
	setUpArmandoDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 20);
			vm.say(93, 20);
			break;
		}
		armandoReply(vm, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._sceneValues[kArmandoListens] = 0;
	vm.endGesture();
}

void Scene504::setUpArmandoDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags, asked = flags[kAsked504_92_10];
	const bool tuned = flags[kTunedOrchestra504], shown = flags[kShownDanceCard504];
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, !shown, 0, 92, 0, 93, 0);
	vm._dialogue.setOption(0, 1, shown && !tuned, 0, 92, 1, 93, 1);
	vm._dialogue.setOption(0, 2, tuned, 0, 92, 2, 93, 2);
	// The dance card, and then the tango.
	const uint step = !flags[kFoundCardTree503] ? 0 : !flags[kTookDanceCard503] ? 1 : !tuned ? 2 : 3;
	vm._dialogue.setOption(0, 3 + step, true, 0, 92, 5 + step, 93, 5 + step);
	const bool second = asked == 1 || (asked == 2 && vm._random.getRandomBit());
	vm._dialogue.setOption(0, 7, !tuned && !second, 0, 92, 10, 93, 10);
	vm._dialogue.setOption(0, 8, !tuned && second, 0, 92, 12, 93, 12);
	vm._dialogue.setOption(0, 9, tuned, 0, 92, 14, 93, 14);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 20, 93, 20);
}

void Scene504::armandoReply(NextBigThingEngine &vm, uint option) {
	byte &asked = vm._state.flags[kAsked504_92_10];
	switch (option) {
	case 7:
		asked = MAX<byte>(asked, 1);
		vm.say(92, 11);
		break;
	case 8:
		asked = 2;
		vm.say(92, 13);
		break;
	case 9:
		vm._musics[kOrchestraMusic].leave();
		vm.playMovie("VE07");
		vm.resumeMusic(kOrchestraMusic, kMusicVolume);
		break;
	default:
		break;
	}
}

void Scene504::talkToOrchestra(NextBigThingEngine &vm) {
	byte &piece = vm._state.flags[kOrchestraPiece504];
	vm.say(50, vm.nextLine(kTalkedToOrchestra504, 4));
	if (piece >= kTango && piece < kNoPiece && vm._musics[kOrchestraMusic].isPlaying()) {
		// They stop all of a sudden.
		vm.playMusic(kMomentMusic, 21 + vm._random.getRandomNumber(2), kMusicVolume);
		vm.wait(300);
		vm._musics[kOrchestraMusic].stop();
	}
	piece = kNoPiece;
	vm.wait(500);
	vm.playEffect(24 + vm._random.getRandomBit());

	// Liz can ask for five dances. When they know the tango too the menu has no room for one of the others.
	const bool tango = vm._state.flags[kTunedOrchestra504];
	vm._dialogue.clear();
	for (uint i = 0; i <= 5; ++i)
		vm._dialogue.setOption(0, i, i || tango, Dialogue::kEnd, 51, i, 52, i, true, true);
	if (tango)
		vm._dialogue.hideOption(0, 1 + vm._random.getRandomNumber(4));
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 51, 6, 52, 6, true, true);
	const int option = vm.choose();
	if (option < 0) {
		vm.say(52, 6);
		return;
	}
	if (option <= 5)
		playOrchestra(vm, kTango + option);
	vm.say(50, 10);
}

uint Scene504::musicPiece(const NextBigThingEngine &vm) const {
	const byte piece = vm._state.flags[kOrchestraPiece504];
	return piece < kNoPiece ? piece : 0;
}

void Scene504::playOrchestra(NextBigThingEngine &vm, uint piece) {
	vm._state.flags[kOrchestraPiece504] = piece;
	if (piece != kNoPiece)
		vm.playMusic(kOrchestraMusic, piece, kMusicVolume);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
