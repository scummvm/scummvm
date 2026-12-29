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

enum { kPumpkinChunk = 5, kEdgarWithJacketChunk, kEdgarChunk, kPointChunk };
enum { kVestibuleSpot = 1, kEdgarSpot, kPosterSpot, kBookSpot, kSignSpot };
enum { kEdgar };
// Edgar rehearses in front of the window of the coat check, and comes to the counter to talk.
enum EdgarState {
	kEdgarRests, kEdgarActs, kEdgarStopsActing, kEdgarTurnsHead, kEdgarAsks, kEdgarComes, kEdgarBreaksOff, kEdgarTurns,
	kEdgarListens, kEdgarGetsShy, kEdgarIsShy, kEdgarRecovers, kEdgarGoesBack
};

class Scene105 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void advanceRoomSound(NextBigThingEngine &vm, uint) const override { vm.keepPartyMusic(); }

private:
	static bool isEdgarStill(const NextBigThingEngine &vm);
	static void edgarAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void dressEdgar(NextBigThingEngine &vm);
	static void posterAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void bookAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToEdgar(NextBigThingEngine &vm);
	static void setUpEdgarDialogue(NextBigThingEngine &vm);
	static void edgarReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {{1, 1883, 1076, 7, 3, 1572, 980, 7}};

static const Exit kExits[] = {{kVestibuleSpot, kVestibule, 2}};

static const Scene105 kCoatCheckScene;

const Room kScene105 = {
	kCoatCheck, 1, {995, 0, 0, 0}, {4}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kCoatCheckScene
};

void Scene105::init(NextBigThingEngine &vm) const {
	static const AnimationState edgarStates[] = {
		{0, 0, kEdgarActs}, {1, 53, kEdgarStopsActing}, {53, 1, kEdgarRests}, {54, 121, kEdgarAsks}, {121, 121, kEdgarAsks},
		{140, 189, kEdgarListens}, {295, 305, kEdgarComes}, {310, 320, kEdgarComes}, {190, 190, kEdgarGoesBack},
		{264, 261, kEdgarIsShy}, {242, 242, kEdgarRecovers}, {261, 264, kEdgarListens}, {266, 290, kEdgarRests}
	};
	const uint kActingFrames = 52;
	Actor &edgar = vm._actors[kEdgar];
	edgar.setStates(edgarStates);
	if (vm._state.flags[kVisitedCoatCheck]) {
		edgar.set(kEdgarActs);
		edgar.setFrame(1 + vm._random.getRandomNumber(kActingFrames - 1));
	} else {
		edgar.set(kEdgarTurnsHead);
	}
	vm._edgarWanted = kEdgarRests;
	vm._room.hotspots[kEdgarSpot].nameVariant = vm._state.flags[kTakenJacket] ? 1 : 0;
}

void Scene105::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	const RoomInfo::Hotspot &edgar = vm._room.hotspots[kEdgarSpot];
	if (vm._state.flags[kVisitedCoatCheck]) {
		vm.comeIn(way, atOnce);
		return;
	}
	vm.placePlayer(Common::Point(1883, 1076), 7, 3);
	vm.walkInView(edgar.walkPoint, edgar.facing);
	talkToEdgar(vm);
	vm._state.flags[kVisitedCoatCheck] = 1;
}

void Scene105::draw(NextBigThingEngine &vm) const {
	const Actor &edgar = vm._actors[kEdgar];
	vm.drawAnimation(kPumpkinChunk, vm._time / NextBigThingEngine::kFrameTime % 49);
	vm.drawAnimation(vm._state.flags[kTakenJacket] ? kEdgarChunk : kEdgarWithJacketChunk,
		edgar.frame() + (isEdgarStill(vm) ? vm.face(vm._speaking && (vm._together || !vm.isPlayerTalking())) : 0));
	vm.drawActor(false);
}

void Scene105::advance(NextBigThingEngine &vm) const {
	// He plays his part in front of the window until the player calls him. Now and then he does not hear it at once.
	const uint kLastToCome = 84, kHalfWay = 172;
	Actor &edgar = vm._actors[kEdgar];
	const bool wanted = vm._edgarWanted != kEdgarRests, asks = vm._edgarWanted == kEdgarAsks;
	const bool sometimes = vm._random.getRandomNumber(99) < 10;
	switch (edgar.state()) {
	case kEdgarRests:
		if (wanted)
			edgar.set(asks ? kEdgarActs : kEdgarTurns);
		else if (sometimes)
			edgar.set(kEdgarActs);
		break;
	case kEdgarActs:
		if (wanted && edgar.isAtEnd())
			edgar.set(asks ? kEdgarTurnsHead : kEdgarBreaksOff);
		else
			edgar.advance();
		break;
	case kEdgarTurnsHead:
		if (wanted && !asks && edgar.frame() == kLastToCome)
			edgar.set(kEdgarBreaksOff);
		else
			edgar.advance();
		break;
	case kEdgarAsks:
		if (wanted && !asks)
			edgar.set(kEdgarComes);
		break;
	case kEdgarBreaksOff:
	case kEdgarTurns:
		if (edgar.isAtEnd()) {
			edgar.set(kEdgarComes);
			edgar.setFrame(kHalfWay);
		} else {
			edgar.advance();
		}
		break;
	case kEdgarListens:
		if (vm._edgarWanted == kEdgarIsShy)
			edgar.set(kEdgarGetsShy);
		else if (!wanted || asks)
			edgar.set(kEdgarGoesBack);
		break;
	case kEdgarIsShy:
		if (wanted ? vm._edgarWanted != kEdgarIsShy : sometimes)
			edgar.set(kEdgarRecovers);
		break;
	default:
		edgar.advance();
		break;
	}
}

bool Scene105::areActorsStill(const NextBigThingEngine &vm) const {
	return !vm._edgarWanted || vm._actors[kEdgar].state() == vm._edgarWanted;
}

bool Scene105::isEdgarStill(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kEdgar].state();
	return state == kEdgarAsks || state == kEdgarListens || state == kEdgarIsShy;
}

void Scene105::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kEdgarSpot:
		edgarAction(vm, verb, item);
		break;
	case kPosterSpot:
		posterAction(vm, verb, item);
		break;
	case kBookSpot:
		bookAction(vm, verb, item);
		break;
	case kSignSpot:
		vm.say(item ? 23 : verb == kLook ? 20 : 21, 0);
		break;
	default:
		break;
	}
}

void Scene105::edgarAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kTalk) {
			talkToEdgar(vm);
		} else if (!flags[kTakenKit]) {
			vm.say(2, 0);
		} else if (!flags[kTakenJacket]) {
			vm.say(2, 3);
		} else {
			vm.say(2, flags[kSeenEdgar] ? 4 + vm._random.getRandomNumber(2) : 0);
			flags[kSeenEdgar] = 1;
		}
		break;
	case kGlasses:
	case kPigment:
	case kVest:
		if (flags[kTakenKit]) {
			vm.say(4, 0);
			vm.addToKit(item == kGlasses ? kAddedGlasses : item == kPigment ? kAddedPigment : kAddedVest);
		} else {
			vm.say(4, 10);
		}
		break;
	case kAlienKit:
		if (vm.isKitComplete())
			dressEdgar(vm);
		else
			vm.say(7, 40);
		break;
	case kJacket:
		vm.say(9, 0);
		break;
	default:
		vm.inventoryLine(50, vm._random.getRandomBit());
		break;
	}
}

void Scene105::dressEdgar(NextBigThingEngine &vm) {
	const RoomInfo::Hotspot &edgar = vm._room.hotspots[kEdgarSpot];
	vm.removeItem(kAlienKit);
	vm._edgarWanted = kEdgarAsks;
	vm.say(7, 0);
	vm.walkInView(edgar.walkPoint, edgar.facing);
	vm.say(90, 10);
	vm.waitForActor(kEdgar, kEdgarAsks);
	vm.say(91, 10);
	vm._edgarWanted = kEdgarListens;
	vm.say(7, 1);
	vm.waitForActor(kEdgar, kEdgarListens);
	vm.say(7, 2);
	vm.say(7, 3);
	vm.playMovie("VA04");

	vm._state.flags[kTakenJacket] = 1;
	vm._room.hotspots[kEdgarSpot].nameVariant = 1;
	vm.say(7, 4);
	vm.showGoal(3, TextStore::textId(vm._room.id, 7, 30));
	vm.say(7, 5);
	vm.say(7, 6);
	vm.take(kJacket, 7, 10);
	vm.say(7, 11);
	vm.say(7, 12);
	vm.say(7, 13);
	vm.sayTogether(7, 15, 7, 14);
	vm.say(7, 16);
	vm.sayTogether(7, 21, 7, 20);
	vm.say(7, 22);
	vm.say(93, 51);
	vm._edgarWanted = kEdgarRests;
	vm.say(7, 23);
}

void Scene105::posterAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const RoomInfo::Hotspot &edgar = vm._room.hotspots[kEdgarSpot];
	const uint parts = flags[kAddedGlasses] + flags[kAddedPigment] + flags[kAddedVest];
	switch (item) {
	case kNoItem:
		break;
	case kAlienKit:
		// The more things are in the kit, the more it is like the one of the poster.
		vm.say(13, parts);
		return;
	case kTapeRecorder:
		vm.say(14, 0);
		return;
	default:
		vm.say(12, 0);
		return;
	}
	if (verb == kUse) {
		vm.say(15, flags[kTriedPoster] ? vm._random.getRandomBit() : 0);
		flags[kTriedPoster] = 1;
	} else if (flags[kTakenJacket]) {
		vm.say(11, 11 + vm._random.getRandomBit());
	} else if (flags[kTakenKit]) {
		vm.say(11, 10);
	} else {
		// Edgar could take the place of the star of the poster.
		flags[kTakenKit] = 1;
		vm._edgarWanted = kEdgarListens;
		vm.say(11, 0);
		vm.say(11, 1);
		vm.walkInView(edgar.walkPoint, edgar.facing);
		vm.animate(kPointChunk, 1, 5);
		vm.playStep(0.61f, -1, true);
		vm.animate(kPointChunk, 6, 36);
		vm.playStep(0.61f, -1, true);
		vm.animate(kPointChunk, 37, 38);
		vm.say(11, 2);
		vm.waitForActor(kEdgar, kEdgarListens);
		vm.say(11, 3);
		vm.say(11, 4);
		vm.say(11, 5);
		vm._edgarWanted = kEdgarRests;
		vm.showGoal(3, TextStore::textId(vm._room.id, 11, 6));
		vm.take(kAlienKit, 11, 7);
	}
}

void Scene105::bookAction(NextBigThingEngine &vm, Verb verb, byte item) {
	const uint roll = vm._random.getRandomNumber(99);
	if (item)
		vm.say(item == kPigment ? 18 : 19, 0);
	else if (!vm._state.flags[kAskedBook])
		vm.say(verb == kLook ? 16 : 17, 0);
	else if (verb == kLook)
		vm.say(16, roll < 65 ? 1 : 2);
	else
		vm.say(17, roll < 50 ? 1 : 2);
}

void Scene105::talkToEdgar(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	setUpEdgarDialogue(vm);
	if (!flags[kMetEdgar]) {
		vm._edgarWanted = kEdgarAsks;
		vm.say(90, 0);
		vm.waitForActor(kEdgar, kEdgarAsks);
		vm.say(91, 0);
		vm._edgarWanted = kEdgarListens;
		vm.say(90, 1);
		vm.waitForActor(kEdgar, kEdgarListens);
		vm.say(91, 1);
		vm.say(90, 2);
		vm.say(91, 2);
		vm.say(90, 3);
		vm._edgarWanted = kEdgarIsShy;
		vm.waitForActor(kEdgar, kEdgarIsShy);
		vm.say(91, 3);
	} else {
		vm._edgarWanted = vm._random.getRandomNumber(99) < 20 ? kEdgarAsks : kEdgarListens;
		vm.say(90, 10);
		if (vm._edgarWanted == kEdgarAsks) {
			vm.waitForActor(kEdgar, kEdgarAsks);
			vm.say(91, 10);
		}
	}
	vm._edgarWanted = kEdgarListens;
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 51);
			break;
		}
		edgarReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	flags[kMetEdgar] = 1;
	vm._edgarWanted = kEdgarRests;
}

void Scene105::setUpEdgarDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const uint phase = flags[kChapter1Phase], kThoughts = 4;
	const uint thought = flags[kEdgarThoughts] < kThoughts ? flags[kEdgarThoughts] : vm._random.getRandomNumber(kThoughts - 1);
	const bool half = vm._random.getRandomBit();
	vm._dialogue.clear();
	if (phase < 2)
		vm._dialogue.setOption(0, 0, true, 1, 92, 0);
	else
		vm._dialogue.setOption(0, 1, true, 0, 92, 1, 93, 1);
	if (!flags[kTakenJacket]) {
		// How the player can get his jacket.
		if (!flags[kAskedBook])
			vm._dialogue.setOption(0, 2, true, 0, 92, 10, 93, 10);
		else if (!flags[kAskedBoxer])
			vm._dialogue.setOption(0, 3, true, 0, 92, 11, 93, 11);
		else
			vm._dialogue.setOption(0, 4, true, 0, 92, 14, 93, 14);
	} else if (phase == 2) {
		vm._dialogue.setOption(0, 8, true, 2, 92, 30, 93, flags[kAskedForWarning] ? 31 : 30);
	} else if (!flags[kTalkedToRobot]) {
		vm._dialogue.setOption(0, 5, true, 0, 92, 20, 93, 20);
	} else if (!flags[kAskedBeverley] || half) {
		vm._dialogue.setOption(0, 6, true, 0, 92, 22, 93, 22);
	} else {
		vm._dialogue.setOption(0, 7, true, 0, 92, 23, 93, 23);
	}
	if (flags[kTakenKit] && !flags[kTakenJacket])
		vm._dialogue.setOption(0, 13, true, 3, 92, 50);
	else
		vm._dialogue.setOption(0, 9 + thought, true, 0, 92, 40 + thought * 2, 93, 40 + thought * 2);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 51, 93, 51);

	// Edgar and his work.
	for (uint i = 0; i < 5; ++i)
		vm._dialogue.setOption(1, i, true, 1, 94, i, 95, i);
	vm._dialogue.setOption(1, 19, true, 0, 94, 20);

	// Dan.
	for (uint i = 0; i < 4; ++i)
		vm._dialogue.setOption(2, i, i < 3, 2, 94, 30 + i, 95, 30 + i);
	vm._dialogue.setOption(2, 4, true, 0, 94, 34);

	// The new Vulkan Flash.
	vm._dialogue.setOption(3, 0, true, 3, 96, 0, 97, 0);
	vm._dialogue.setOption(3, 1, true, 3, 96, 1, 97, 1);
	vm._dialogue.setOption(3, 2, true, 3, 96, 3, 97, 3);
	vm._dialogue.setOption(3, 3, true, 0, 96, 6);
}

void Scene105::edgarReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	const bool sometimes = vm._random.getRandomNumber(99) < 25;
	switch (menu * 100 + option) {
	case 2:
		flags[kAskedBook] = 1;
		break;
	case 3:
		flags[kAskedBoxer] = 1;
		vm.say(92, 12);
		vm.say(93, 12);
		vm.say(92, 13);
		vm.say(93, 13);
		break;
	case 4:
		if (!flags[kAskedJacket] || sometimes) {
			flags[kAskedJacket] = 1;
			vm.say(92, 15);
			vm.say(93, 15);
			vm.say(92, 16);
		}
		break;
	case 5:
		vm.say(92, 21);
		break;
	case 6:
		flags[kAskedBeverley] = 1;
		break;
	case 7:
		if (!flags[kAskedBeverleysOffice] || sometimes) {
			flags[kAskedBeverleysOffice] = 1;
			vm.say(92, 24);
		}
		break;
	case 8:
		flags[kAskedForWarning] = 1;
		vm.say(92, 32);
		vm.say(92, 33);
		break;
	case 9:
	case 10:
	case 11:
	case 12:
		flags[kEdgarThoughts] = MAX<uint>(flags[kEdgarThoughts], option - 8);
		vm.say(92, 41 + (option - 9) * 2);
		break;
	case 19:
		if (!flags[kWatchedEdgar]) {
			flags[kWatchedEdgar] = 1;
			vm._edgarWanted = kEdgarRests;
			vm._actors[kEdgar].set(kEdgarGoesBack);
			vm.waitForActor(kEdgar, kEdgarRests);
			vm._actors[kEdgar].set(kEdgarActs);
			vm.wait(1000);
			vm.say(92, 52);
		}
		break;
	case 104: {
		// When Edgar was a child. Each part of the movie waits for him.
		static const byte parts[] = {1, 25, 49, 63, 1};
		for (uint i = 0; i + 1 < ARRAYSIZE(parts); ++i) {
			if (!vm.playMovie("VA05", true, parts[i], parts[i + 1] - 1))
				break;
			vm.finishSpeech();
		}
		vm._closeup.free();
		vm.say(95, 13);
		break;
	}
	case 202:
		vm._dialogue.showOption(2, 3);
		break;
	case 301:
		if (flags[kAskedHarrelson] < 2 && flags[kAskedHarrelson]++)
			vm.say(96, 2);
		break;
	case 302:
		if (!flags[kAskedProducers]) {
			flags[kAskedProducers] = 1;
			vm.say(96, 4);
			vm.say(97, 4);
			vm.say(96, 5);
		}
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
