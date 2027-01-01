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


#include "hollywood/tnbt/scenes/scene506.h"

namespace Hollywood {
namespace NextBigThing {

enum { kElevatorChunk = 4, kTakeTomTomChunk, kDanChunk = 8, kGiveTicketsChunk, kTobbyChunk, kNoTomTomChunk };
enum { kElevatorSpot = 1, kDanSpot, kTomTomSpot, kMenhirSpot, kTreeSpot };
// They have the same numbers as in the other jungle.
enum { kJungleDan, kTobby };
// Dan follows Liz with his eyes until she speaks to him.
enum { kDanWatchesLiz, kDanTurnsToLiz, kDanTalksToLiz, kDanTurnsAway };
// He climbs a rope to talk with his friend, while Liz gives him the tickets and waits below.
enum { kDanClimbs = 66, kDanIsBack = 177 };
enum { kFirstLook = 4, kLastLook = 40 };
// The menus of the dialogue: the first one, the witch doctor and the crocodile.
enum { kWitchDoctorMenu = 1, kCrocodileMenu };

class Scene516 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 879; }
	bool isCovered(byte cover, Common::Point position, byte) const override { return cover != 7 || position.y < 907; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;
	uint musicChannel() const override { return kJungleMusic; }
	uint musicPiece(const NextBigThingEngine &) const override { return 97; }
	bool isInElevator(Common::Point place) const override { return place.y < 879; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void jungleDanAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void callJungleDan(NextBigThingEngine &vm, uint row, uint variant);
	static void giveTicketsToWitchDoctor(NextBigThingEngine &vm);
	static void talkToJungleDan(NextBigThingEngine &vm);
	static void setUpJungleDanDialogue(NextBigThingEngine &vm);
	static void jungleDanReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 1502, 842, 5, 7, 1382, 945, 5}, {2, 972, 939, 7, 0, 972, 939, 7}
};

static const Scene516 kOtherJungleScene;

const Room kScene516 = {kOtherJungle, 2, {}, {6, 7}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kOtherJungleScene};

void Scene516::init(NextBigThingEngine &vm) const {
	static const AnimationState danStates[] = {{4, 4, 0}, {42, 45, 2}, {46, 46, 2}, {46, 42, 0}};
	vm.setUpElevator();
	Scene506::setUpTobby(vm);
	vm._actors[kJungleDan].setStates(danStates);
	vm._map.change(RoomMap::kZone, 2, 0);
	updateRoom(vm);
}

void Scene516::updateRoom(NextBigThingEngine &vm) {
	// Liz goes to him only when there is something to do there.
	const byte *flags = vm._state.flags;
	RoomInfo::Hotspot &dan = vm._room.hotspots[kDanSpot];
	if (flags[kVisitedRoom512] == 2)
		dan.itemApproaches[kApple] = RoomInfo::kTurn;
	if (flags[kAsked516_94_0])
		dan.itemApproaches[kDreamTickets] = RoomInfo::kWalk;
	dan.itemApproaches[kTomTom] = flags[kUsedTomTomWithDan516] ? RoomInfo::kTurn : RoomInfo::kWalk;
	if (flags[kTalkedToDan516])
		dan.approaches[kTalk] = RoomInfo::kWalk;
	if (flags[kTookTomTom516])
		vm._map.change(RoomMap::kHotspot, kTomTomSpot, 0);
}

void Scene516::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	if (way == 1) {
		vm.comeFromElevator(atOnce);
		flags[kVisitedRoom516] = 1;
		return;
	}
	// She has thrown the knife.
	vm._actors[kJungleDan].set(kDanTalksToLiz);
	vm.comeIn(2, true);
	if (flags[kVisitedRoom512] == 2) {
		vm.say(93, 35);
		vm.say(92, 35);
		vm.say(93, 36);
		vm.addItem(kKnife);
		vm.showItem(kKnife, 92, 36, -1, -1, vm._room.id);
		vm.showGoal(30, TextStore::textId(vm._room.id, 93, 40));
	} else {
		vm.say(93, 22);
		vm.say(92, 23);
		if (!flags[kVisitedRoom512]) {
			vm.say(93, 23);
			vm.addItem(kApple);
			vm.showItem(kApple, 93, 24, -1, -1, vm._room.id);
			flags[kVisitedRoom512] = 1;
			vm.showGoal(30, TextStore::textId(vm._room.id, 93, 25));
		}
	}
	vm._actors[kJungleDan].set(kDanTurnsAway);
}

void Scene516::draw(NextBigThingEngine &vm) const {
	const Actor &dan = vm._actors[kJungleDan];
	if (vm._state.flags[kTookTomTom516])
		vm.drawAnimation(kNoTomTomChunk, 0);
	vm.drawActor(true);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(kTobbyChunk, vm._actors[kTobby].frame());
	// What they give to each other goes from one hand to the other.
	if (vm._animation == kGiveTicketsChunk)
		vm.drawAnimation(kDanChunk, MIN<uint>(kDanClimbs + vm._frame, kDanIsBack));
	else
		vm.drawAnimation(kDanChunk,
			dan.frame() + (dan.state() == kDanTalksToLiz ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	vm.drawActor(false);
}

void Scene516::advance(NextBigThingEngine &vm) const {
	Actor &dan = vm._actors[kJungleDan];
	vm.advanceElevator(0.7f);
	Scene506::advanceTobby(vm);
	dan.advance();
	if (dan.state() == kDanWatchesLiz) {
		// From his left to his right there are 37 frames.
		const Common::Point way = vm._state.position - Common::Point(825, 850);
		uint frame = way.x < 0 ? kLastLook : kFirstLook;
		if (way.y >= 0 && (way.x || way.y))
			frame = MIN<uint>(kFirstLook + acos(way.x / sqrt((float)way.sqrDist(Common::Point()))) / M_PI * 37, kLastLook);
		dan.setFrame(frame);
	}
}

void Scene516::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kElevatorSpot:
		vm.takeElevator();
		break;
	case kDanSpot:
		jungleDanAction(vm, verb, item);
		break;
	case kTomTomSpot:
		if (verb == kLook) {
			vm.say(9, 0);
		} else {
			vm.animate(kTakeTomTomChunk, 1, 4);
			vm.playStep(0.22f, -1, true);
			vm.animate(kTakeTomTomChunk, 5, 10);
			flags[kTookTomTom516] = 1;
			updateRoom(vm);
			vm.take(kTomTom, 10, 0);
		}
		break;
	case kMenhirSpot:
		if (verb == kLook)
			vm.say(11, vm.nextLine(kSeenMenhir516, 2));
		else
			vm.say(12, vm.nextLine(kUsedMenhir516, 2));
		break;
	case kTreeSpot:
		if (item) {
			vm.say(item == kApple ? 15 : 16, 0);
		} else if (verb == kLook) {
			vm.say(13, vm.nextLine(kSeenTree516, 2));
		} else {
			// The first time she remembers what they told her when she was a child.
			byte &used = flags[kUsedTree516];
			const uint line = used < 2 ? 2 * used : !vm._random.getRandomNumber(3) ? 1 : 2 * vm._random.getRandomBit();
			vm.say(14, line);
			if (!used)
				vm.say(14, 1);
			used = MIN(used + 1, 2);
		}
		break;
	default:
		break;
	}
}

void Scene516::jungleDanAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(2, vm.nextLine(kSeenDan516, 3));
		else
			talkToJungleDan(vm);
		break;
	case kApple:
		if (flags[kVisitedRoom512] == 2) {
			vm.say(4, 0);
		} else {
			vm.say(92, 30);
			vm.enter(kTreeRings, 0);
		}
		break;
	case kDreamTickets:
		if (flags[kAsked516_94_0])
			giveTicketsToWitchDoctor(vm);
		else
			vm.say(5, 0);
		break;
	case kTomTom:
		if (flags[kUsedTomTomWithDan516]) {
			vm.say(6, 2);
			break;
		}
		callJungleDan(vm, 6, 0);
		vm.say(6, 1);
		flags[kUsedTomTomWithDan516] = 1;
		updateRoom(vm);
		vm._actors[kJungleDan].set(kDanTurnsAway);
		break;
	case kKnife:
		vm.say(7, 0);
		break;
	case kDoll:
		vm.say(8, 0);
		break;
	default:
		break;
	}
}

void Scene516::callJungleDan(NextBigThingEngine &vm, uint row, uint variant) {
	// He turns to her while she speaks.
	vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, row, variant)));
	vm._actors[kJungleDan].set(kDanTurnsToLiz);
	vm.finishSpeech();
	vm.waitForActor(kJungleDan, kDanTalksToLiz);
}

void Scene516::giveTicketsToWitchDoctor(NextBigThingEngine &vm) {
	const RoomInfo::Hotspot &dan = vm._room.hotspots[kDanSpot];
	vm.say(5, 1);
	vm.walkInView(dan.walkPoint, dan.facing);
	vm._actors[kJungleDan].set(kDanTurnsToLiz);
	vm.waitForActor(kJungleDan, kDanTalksToLiz);
	for (uint i = 2; i < 8; ++i)
		vm.say(5, i);
	vm.animate(kGiveTicketsChunk, 0, 16);
	vm.playEffect(142, 0.43f);
	vm.animate(kGiveTicketsChunk, 17, 38);
	vm.playEffect(143, 0.45f);
	vm.animate(kGiveTicketsChunk, 39, 96);
	vm.playStep(0.44f);
	vm.animate(kGiveTicketsChunk, 97, 97);
	vm.playStep(0.44f);
	vm.animate(kGiveTicketsChunk, 98, 102);
	vm.playEffect(142, 0.45f);
	vm.animate(kGiveTicketsChunk, 103, 112);
	vm.removeItem(kDreamTickets);
	vm.take(kSheetMusic, 5, 8);
	vm._state.flags[kTookSheetMusic516] = 1;
	vm._actors[kJungleDan].set(kDanTurnsAway);
}

void Scene516::talkToJungleDan(NextBigThingEngine &vm) {
	byte &talked = vm._state.flags[kTalkedToDan516];
	const RoomInfo::Hotspot &dan = vm._room.hotspots[kDanSpot];
	if (!talked) {
		vm.say(90, 0);
		vm.walkInView(dan.walkPoint, dan.facing);
		callJungleDan(vm, 90, 1);
		vm.say(91, 1);
		talked = 1;
		updateRoom(vm);
	} else {
		vm.say(90, 2);
		vm._actors[kJungleDan].set(kDanTurnsToLiz);
		vm.waitForActor(kJungleDan, kDanTalksToLiz);
		vm.say(91, 2);
	}
	setUpJungleDanDialogue(vm);
	vm._inConversation = true;
	bool throwsKnife = false;
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 60);
			vm.say(93, 60);
			break;
		}
		jungleDanReply(vm, menu, option);
		throwsKnife = !menu && (option == 6 || option == 7);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	if (throwsKnife)
		vm.enter(kTreeRings, 0);
	else
		vm._actors[kJungleDan].set(kDanTurnsAway);
}

void Scene516::setUpJungleDanDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool hasMusic = flags[kTookSheetMusic516], knowsDoctor = flags[kAsked516_92_2];
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, !flags[kAsked516_92_0], 0, 92, 0, 93, 0);
	vm._dialogue.setOption(0, 1, flags[kAsked516_92_0] && !knowsDoctor, kWitchDoctorMenu, 92, 2, 93, 2);
	vm._dialogue.setOption(0, 2, knowsDoctor && !hasMusic, kWitchDoctorMenu, 92, 3);
	// Then she has three more things to tell him, one after the other, and later one of them by chance.
	const uint next = !flags[kAsked516_92_4] ? 0 : !flags[kAsked516_92_5] ? 1 : !flags[kAsked516_92_11] ? 2 :
		vm._random.getRandomNumber(2);
	vm._dialogue.setOption(0, 3, hasMusic && next == 0, kWitchDoctorMenu, 92, 4, 93, 4);
	vm._dialogue.setOption(0, 4, hasMusic && next == 1, kWitchDoctorMenu, 92, 5, 93, 5);
	vm._dialogue.setOption(0, 5, hasMusic && next == 2, kWitchDoctorMenu, 92, 11, 93, 11);
	// The test of the knife.
	const bool hasKnife = flags[kVisitedRoom512] == 2;
	vm._dialogue.setOption(0, 6, !hasKnife && !flags[kAsked516_92_20], Dialogue::kEnd, 92, 20, 93, 20);
	vm._dialogue.setOption(0, 7, !hasKnife && flags[kAsked516_92_20], Dialogue::kEnd, 92, 30);
	vm._dialogue.setOption(0, 8, hasKnife, kCrocodileMenu, 92, 45);
	// The people that she knows.
	vm._dialogue.setOption(0, 9, !flags[kAsked516_92_50], 0, 92, 50, 93, 50);
	vm._dialogue.setOption(0, 10, flags[kAsked516_92_50] == 1, 0, 92, 53, 93, 53);
	vm._dialogue.setOption(0, 11, flags[kAsked516_92_50] == 2, 0, 92, 54, 93, 54);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 60, 93, 60);

	const bool needsMusic = flags[kUsedTomTomWithAnneMarie515], askedMusic = flags[kAsked516_94_0];
	vm._dialogue.setOption(kWitchDoctorMenu, 0, needsMusic && !askedMusic, kWitchDoctorMenu, 94, 0, 95, 0);
	vm._dialogue.setOption(kWitchDoctorMenu, 1, needsMusic && askedMusic, kWitchDoctorMenu, 94, 3, 95, 3);
	vm._dialogue.setOption(kWitchDoctorMenu, 2, true, kWitchDoctorMenu, 94, 4, 95, 4);
	vm._dialogue.setOption(kWitchDoctorMenu, 19, true, 0, 94, 5);
	for (uint i = 0; i < 3; ++i)
		vm._dialogue.setOption(kCrocodileMenu, i, true, kCrocodileMenu, 94, 10 + i, 95, 10 + i);
	vm._dialogue.setOption(kCrocodileMenu, 19, true, 0, 94, 13);
}

void Scene516::jungleDanReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (20 * menu + option) {
	case 0:
		vm.say(92, 1);
		flags[kAsked516_92_0] = 1;
		vm._dialogue.showOption(0, 1);
		break;
	case 1:
		flags[kAsked516_92_2] = 1;
		break;
	case 3:
		flags[kAsked516_92_4] = 1;
		break;
	case 4:
		vm.say(92, 6);
		vm.say(93, 6);
		vm.say(92, 10);
		flags[kAsked516_92_5] = 1;
		break;
	case 5:
		vm.say(92, 12);
		vm.wait(160);
		vm.say(92, 13);
		flags[kAsked516_92_11] = 1;
		break;
	case 6:
		vm.say(92, 21);
		vm.say(93, 21);
		flags[kAsked516_92_20] = 1;
		break;
	case 9:
		if (flags[kAsked516_92_2])
			vm.say(93, 51);
		vm.say(92, 52);
		flags[kAsked516_92_50] = 1;
		break;
	case 10:
		flags[kAsked516_92_50] = 2;
		break;
	case 11:
		if (flags[kAsked516_92_2])
			vm.say(93, 55);
		flags[kAsked516_92_50] = 0;
		break;
	case 20:
		vm.say(94, 1);
		vm.say(95, 1);
		if (flags[kTookTickets517])
			vm.say(94, 2);
		vm._dialogue.showOption(kWitchDoctorMenu, 1);
		flags[kAsked516_94_0] = 1;
		updateRoom(vm);
		break;
	default:
		break;
	}
}

void Scene516::startRoomSound(NextBigThingEngine &vm) const {
	// The first time there are only its strange sounds for a while.
	if (!vm._state.flags[kVisitedRoom516])
		vm._musics[kJungleMusic].startWithSilence();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
