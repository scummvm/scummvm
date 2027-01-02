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

enum { kFitzChunk = 5, kFitzShadowChunk, kPlayerChunk, kPlayerShadowChunk, kTakeChunk, kNoCrankChunk };
enum { kVestibuleSpot = 1, kArmchairSpot, kSofaSpot, kJarSpot, kHallwaySpot, kOtherVestibuleSpot };
enum { kGuest, kFitz };
// FitzRandolph smokes his pipe, and stops when the player sits down next to him.
enum HostState {
	kHostSmokes, kHostTakesPipe, kHostPutsPipeBack, kHostListens, kHostLeansForward, kHostIsNear, kHostLeansBack, kHostDrawsBack,
	kHostIsPuzzled, kHostRelaxes
};
enum GuestState { kGuestRises, kGuestSitsDown, kGuestSits, kGuestLeansOver, kGuestLeans, kGuestStraightens, kGuestIsUp };

class Scene103 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isHostStill(vm) && isGuestStill(vm); }
	void runDialogueEvent(NextBigThingEngine &vm, byte event) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte) const override { return cover != 11 || position.y < 767; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void advanceRoomSound(NextBigThingEngine &vm, uint) const override { vm.keepPartyMusic(); }

private:
	static bool isHostStill(const NextBigThingEngine &vm);
	static bool isGuestStill(const NextBigThingEngine &vm);
	static void talkToFitz(NextBigThingEngine &vm);
	static void leaveFitz(NextBigThingEngine &vm);
	static void moveFitz(NextBigThingEngine &vm, byte state);
	static void setUpFitzDialogue(NextBigThingEngine &vm);
	static void fitzReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {{1, 1919, 867, 5, 3, 1571, 847, 5}};

static const Exit kExits[] = {{kVestibuleSpot, kVestibule, 3}, {kOtherVestibuleSpot, kVestibule, 6}};

static const Scene103 kHallScene;

const Room kScene103 = {
	kHall, 1, {478, 0, 1571, 0}, {4, 11}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kHallScene
};

void Scene103::init(NextBigThingEngine &vm) const {
	static const AnimationState hostStates[] = {
		{0, 0, kHostSmokes}, {1, 15, kHostListens}, {15, 1, kHostSmokes}, {16, 16, kHostListens}, {35, 39, kHostIsNear},
		{40, 40, kHostIsNear}, {59, 67, kHostListens}, {71, 72, kHostIsPuzzled}, {73, 73, kHostIsPuzzled}, {72, 71, kHostListens}
	};
	static const AnimationState guestStates[] = {
		{11, 0, kGuestIsUp}, {0, 11, kGuestSits}, {12, 12, kGuestSits}, {31, 33, kGuestLeans}, {34, 34, kGuestLeans},
		{33, 31, kGuestSits}, {0, 0, kGuestIsUp}
	};
	for (byte zone = 3; zone < 7; ++zone)
		vm._map.change(RoomMap::kZone, zone, 0);
	vm._room.hotspots[kOtherVestibuleSpot].name = kVestibuleSpot;
	if (vm._state.flags[kTriedHallway] == 3) {
		vm._room.hotspots[kHallwaySpot].exit = kHallway * 10 + 1;
		vm._room.hotspots[kHallwaySpot].approaches[kGo] = RoomInfo::kWalkAway;
	}
	vm._actors[kFitz].setStates(hostStates);
	vm._actors[kFitz].set(kHostSmokes);
	vm._actors[kGuest].setStates(guestStates);
	vm._actors[kGuest].set(kGuestSitsDown);
}

void Scene103::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	// While FitzRandolph is there the player can only talk to him.
	Actor &fitz = vm._actors[kFitz];
	if (vm._state.flags[kChapter1Phase]) {
		vm.comeIn(way, atOnce);
		return;
	}
	fitz.set(kHostTakesPipe);
	vm.waitForActor(kFitz, kHostListens);
	if (!vm._state.flags[kVisitedHall]) {
		vm.say(91, 0);
		vm.say(90, 1);
		vm.say(91, 1);
		vm.say(90, 2);
		vm.say(91, 2);
		vm.say(90, 3);
	}
	fitz.set(kHostDrawsBack);
	vm.waitForActor(kFitz, kHostIsPuzzled);
	vm.say(91, vm._state.flags[kVisitedHall] ? 10 : 4);
	fitz.set(kHostRelaxes);
	if (!vm._state.flags[kVisitedHall])
		vm.say(90, 4);
	vm._state.flags[kVisitedHall] = 1;
	talkToFitz(vm);
	vm._actors[kGuest].set(kGuestRises);
	vm.waitForActor(kGuest, kGuestIsUp);
	vm.enter(kVestibule, 3);
}

void Scene103::draw(NextBigThingEngine &vm) const {
	if (vm._state.flags[kTakenCrank])
		vm.drawAnimation(kNoCrankChunk, 0);
	if (vm._state.flags[kChapter1Phase]) {
		vm.drawActor(false);
		return;
	}
	const Actor &fitz = vm._actors[kFitz], &guest = vm._actors[kGuest];
	const uint kShadowFrames = 16;
	vm.drawAnimation(kFitzShadowChunk, MIN<uint>(fitz.frame(), kShadowFrames - 1));
	vm.drawAnimation(kPlayerShadowChunk, guest.frame());
	vm.drawAnimation(kPlayerChunk, guest.frame() + (isGuestStill(vm) ? vm.face(vm.isPlayerTalking()) : 0));
	vm.drawAnimation(kFitzChunk,
		fitz.frame() + (isHostStill(vm) ? vm.face(vm._speaking && (vm._together || !vm.isPlayerTalking())) : 0));
}

void Scene103::advance(NextBigThingEngine &vm) const {
	Actor &guest = vm._actors[kGuest];
	const byte state = guest.state();
	const uint frame = guest.frame();
	if (vm._state.flags[kChapter1Phase])
		return;
	if (state == kGuestSitsDown && frame == 6)
		vm.playEffect(65, 0.35f, 0.8f);
	else if (state == kGuestRises && frame == 10)
		vm.playEffect(66, 0.35f, 0.6f);
	else if (state == kGuestRises && frame == 2)
		vm.playStep(0.37f);
	guest.advance();
	if (guest.state() != state)
		guest.pause(11000 / NextBigThingEngine::kFrameTime);
	else if (vm._inConversation && isGuestStill(vm) && !guest.isPaused() && !vm.isPlayerTalking())
		guest.set(state == kGuestSits ? kGuestLeansOver : kGuestStraightens);
	vm._actors[kFitz].advance();
}

void Scene103::runDialogueEvent(NextBigThingEngine &vm, byte event) const {
	vm._actors[kFitz].set(event == 1 ? kHostLeansForward : kHostDrawsBack);
}

bool Scene103::isHostStill(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kFitz].state();
	return state == kHostListens || state == kHostIsNear || state == kHostIsPuzzled;
}

bool Scene103::isGuestStill(const NextBigThingEngine &vm) {
	return vm._actors[kGuest].state() == kGuestSits || vm._actors[kGuest].state() == kGuestLeans;
}

void Scene103::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const RoomInfo::Hotspot &target = vm._room.hotspots[spot];
	switch (spot) {
	case kArmchairSpot:
		if (flags[kTakenCrank]) {
			if (verb == kLook)
				vm.say(2, 1 + vm.nextLine(kSeenArmchair, 2));
			else
				vm.say(3, 1 + vm.nextLine(kTriedArmchair, 2));
			break;
		}
		vm.say(2, 0);
		if (verb == kUse) {
			vm.walkInView(target.walkPoint, target.facing);
			vm.animate(kTakeChunk, 1, 6);
			vm.take(kCrank, 3, 0);
			flags[kTakenCrank] = 1;
		}
		break;
	case kSofaSpot:
		if (verb == kLook)
			vm.say(4, vm.nextLine(kSeenSofa, 2));
		else
			vm.say(5, vm.nextLine(kTriedSofa, 2));
		break;
	case kJarSpot:
		if (item) {
			vm.say(item == kCaviar ? 9 : 8, 0);
		} else if (verb == kLook) {
			vm.say(6, vm.nextLine(kSeenJar, 3));
		} else if (flags[kTriedJar] > 3) {
			vm.say(7, vm._random.getRandomBit() ? 3 : 0);
		} else {
			if (flags[kTriedJar] == 2) {
				// The player goes to see them from near.
				vm.say(7, 1);
				vm.walkInView(target.walkPoint, target.facing);
			}
			vm.say(7, flags[kTriedJar]++);
		}
		break;
	case kHallwaySpot:
		vm.speak(TextStore::textId(kVestibule, 7, 2));
		vm.walkInView(target.walkPoint, 0xff);
		flags[kTriedHallway] = 3;
		vm.enter(kHallway, 1);
		break;
	default:
		break;
	}
}

void Scene103::talkToFitz(NextBigThingEngine &vm) {
	setUpFitzDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 20);
			leaveFitz(vm);
			break;
		}
		fitzReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
}

void Scene103::leaveFitz(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	Actor &guest = vm._actors[kGuest];
	const bool worried = !flags[kWorriedFitz] && (flags[kToldAboutAlbert] || flags[kDiscussedSoup]);
	if (worried) {
		vm.say(93, 21);
		vm.say(92, 21);
		moveFitz(vm, kHostDrawsBack);
		vm.say(93, 22);
		vm.say(92, 22);
		vm.say(93, 23);
		vm.say(92, 23);
	}
	if (guest.state() == kGuestLeans)
		guest.set(kGuestStraightens);
	vm.say(93, worried ? 24 : 20);
	vm._actors[kFitz].set(worried ? kHostRelaxes : kHostPutsPipeBack);
	if (worried)
		flags[kWorriedFitz] = 1;
}

void Scene103::moveFitz(NextBigThingEngine &vm, byte state) {
	vm._actors[kFitz].set(state);
	vm.waitForActors();
}

void Scene103::setUpFitzDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const uint kReproaches = 4;
	const uint reproach = flags[kReproachedFitz] < kReproaches ? flags[kReproachedFitz] :
		vm._random.getRandomNumber(kReproaches - 1);
	vm._dialogue.clear();
	// The player says every time something else about him, that is there alone.
	vm._dialogue.setOption(0, 0, reproach == 0, 0, 92, 0, 93, 0);
	vm._dialogue.setOption(0, 1, reproach == 1, 0, 92, 1);
	vm._dialogue.setOption(0, 2, reproach == 2, 0, 92, 4, 93, 4, true, false, 3, 2);
	vm._dialogue.setOption(0, 3, reproach == 3, 0, 92, 5, 93, 5, true, false, 2, 2);
	vm._dialogue.setOption(0, 4, true, 1, 92, 10);
	if (!flags[kDeniedIntern])
		vm._dialogue.setOption(0, 5, true, 2, 92, 11, 93, 11, true, false, 2, 1);
	else
		vm._dialogue.setOption(0, 6, true, 2, 92, 12);
	vm._dialogue.setOption(0, 7, true, 3, 92, 13, 93, 13);
	vm._dialogue.setOption(0, 8, !flags[kTakenTickets] && flags[kAskedPunishment], 0, 92, 14, 93, 14 + flags[kAskedFitzTickets]);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 20);

	// The interview.
	vm._dialogue.setOption(1, 0, true, 1, 94, 30, 95, 30);
	vm._dialogue.setOption(1, 1, !flags[kToldAboutAlbert], 1, 94, 31, 0, 0, true, true);
	vm._dialogue.setOption(1, 2, true, 1, 94, 35, 95, 35);
	vm._dialogue.setOption(1, 3, true, 1, 94, 40, 95, 40);
	vm._dialogue.setOption(1, 4, true, 1, 94, 44, 95, 44);
	vm._dialogue.setOption(1, 19, true, 0, 94, 45);

	// Dan.
	vm._dialogue.setOption(2, 0, true, 2, 94, 50, 95, 50);
	vm._dialogue.setOption(2, 1, true, 2, 94, 53, 95, 53, true, false, 2, 1);
	vm._dialogue.setOption(2, 2, flags[kToldStory], 2, 94, 54, 95, 54, true, false, 2, 2);
	vm._dialogue.setOption(2, 3, !flags[kInsultedDan], 2, 94, 60, 95, 60, true, false, 2, 1);
	vm._dialogue.setOption(2, 19, true, 0, 94, 62);

	// How the player dances.
	vm._dialogue.setOption(3, 0, true, 3, 96, 70, 97, 70, true, false, 2, 1);
	vm._dialogue.setOption(3, 1, true, 3, 96, 71, 97, 71);
	vm._dialogue.setOption(3, 2, !flags[kDiscussedSoup], 3, 96, 73, 97, 73, true, false, 1, 2);
	vm._dialogue.setOption(3, 3, true, 0, 96, 76);
}

void Scene103::fitzReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	Actor &fitz = vm._actors[kFitz];
	if (menu == 0 && option < 4 && flags[kReproachedFitz] < 4)
		++flags[kReproachedFitz];
	switch (menu * 100 + option) {
	case 1:
		moveFitz(vm, kHostLeansForward);
		vm.say(93, 1);
		vm.say(92, 2);
		vm.say(93, 2);
		vm.say(92, 3);
		moveFitz(vm, kHostLeansBack);
		moveFitz(vm, kHostDrawsBack);
		vm.say(93, 3);
		moveFitz(vm, kHostRelaxes);
		break;
	case 2:
		moveFitz(vm, kHostRelaxes);
		break;
	case 3:
		fitz.set(kHostRelaxes);
		vm.say(92, 6);
		break;
	case 5:
		moveFitz(vm, kHostLeansBack);
		flags[kDeniedIntern] = 1;
		break;
	case 8:
		vm.say(93, 16);
		if (!flags[kAskedFitzTickets]) {
			moveFitz(vm, kHostLeansForward);
			vm.say(93, 17);
			moveFitz(vm, kHostLeansBack);
			flags[kAskedFitzTickets] = 1;
		}
		break;
	case 19:
		leaveFitz(vm);
		break;
	case 101:
		vm.say(94, 32);
		vm.say(95, 32);
		vm.say(94, 33);
		vm.say(95, 33);
		vm.say(94, 34);
		moveFitz(vm, kHostDrawsBack);
		vm.say(95, 34);
		moveFitz(vm, kHostRelaxes);
		flags[kToldAboutAlbert] = 1;
		break;
	case 103:
		vm.sayTogether(94, 41, 95, 41);
		moveFitz(vm, kHostDrawsBack);
		vm.say(95, 42);
		vm.say(94, 42);
		vm.say(95, 43);
		moveFitz(vm, kHostRelaxes);
		break;
	case 200:
		vm.say(94, 51);
		moveFitz(vm, kHostLeansForward);
		vm.say(95, 51);
		vm.say(94, 52);
		moveFitz(vm, kHostLeansBack);
		vm.say(95, 52);
		break;
	case 201:
		moveFitz(vm, kHostLeansBack);
		break;
	case 202:
		vm.say(94, 55);
		vm.say(95, 55);
		vm.say(94, 56);
		vm.say(95, 56);
		moveFitz(vm, kHostRelaxes);
		break;
	case 203:
		moveFitz(vm, kHostLeansBack);
		vm._event = 2;
		vm._eventTime = vm.gameTime() + 2500;
		vm.say(94, 61);
		moveFitz(vm, kHostRelaxes);
		flags[kInsultedDan] = 1;
		break;
	case 300:
		fitz.set(kHostLeansBack);
		break;
	case 301:
		vm.say(96, 72);
		break;
	case 302:
		vm.say(96, 74);
		vm.say(97, 74);
		vm.say(96, 75);
		vm.say(97, 75);
		moveFitz(vm, kHostRelaxes);
		flags[kDiscussedSoup] = 1;
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
