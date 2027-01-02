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
	kElevatorChunk = 4, kEnterPaintingChunk, kCrankChunk, kTurnCrankChunk, kAnneMarieChunk, kTomTomChunk, kGiveTomTomChunk,
	kPianoChunk, kSnailChunk, kTakeJacketChunk, kShamanChunk, kNoDollChunk
};
// The snail that holds the coats has two more areas: one is for when it goes down, and the other one for when it goes up.
// When Anne-Marie has played for the first time Liz thanks her: that is an action too.
enum {
	kElevatorSpot = 1, kAnneMarieSpot, kRitualSpot, kTomTomSpot, kLosAngelesSpot, kBusinessDiplomaSpot, kMusicDiplomaSpot,
	kCrankSpot, kCoatRackSpot, kLowerSnailSpot, kUpperSnailSpot, kAnneMarieHasPlayed = 31
};
enum { kAnneMarieCalled, kRounds, kIsInPainting, kShamanFrame, kPianoAlpha, kSnailSteps };
enum { kAnneMarie };
enum {
	kPlaysPiano, kTurnsToLiz, kListensToLiz, kTurnsToPiano, kTakesTomTom, kPlaysTomTom, kPutsTomTomDown
};
// The tom-tom in its place, and the moment when Anne-Marie moves it and the piano goes away.
enum { kTomTomRests = 15, kTomTomMoves = 76, kPianoMoves = 80 };
enum { kLizHasTomTom = 7, kPlayedRounds = 10, kSnailTime = 125, kLowestSnail = 170, kHighestSnail = 70 };

class Scene515 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 643; }
	bool isCovered(byte cover, Common::Point position, byte) const override { return cover != 16 || position.y < 643; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;
	uint musicChannel() const override { return kStudioMusic; }
	bool isInElevator(Common::Point place) const override { return place.y < 648; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void placeSnail(NextBigThingEngine &vm);
	static void startPiano(NextBigThingEngine &vm, uint fadeIn);
	static void playTomTom(NextBigThingEngine &vm);
	static bool playsTomTom(const NextBigThingEngine &vm);
	static void advanceAnneMarie(NextBigThingEngine &vm);
	static void callAnneMarie(NextBigThingEngine &vm, uint row, uint variant);
	static void anneMarieAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void giveTomTom(NextBigThingEngine &vm);
	static void lookAtRitual(NextBigThingEngine &vm);
	static void enterRitual(NextBigThingEngine &vm);
	static void listenFromPainting(NextBigThingEngine &vm);
	static void coatRackAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToAnneMarie(NextBigThingEngine &vm);
	static void setUpAnneMarieDialogue(NextBigThingEngine &vm);
	static void anneMarieReply(NextBigThingEngine &vm, uint option);
};

static const Entrance kEntrances[] = {{1, 1589, 631, 3, 7, 1716, 664, 3}};

static const Scene515 kPianoRoomScene;

const Room kScene515 = {
	kPianoRoom, 2, {210, 0, 2323, 0}, {16, 17}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kPianoRoomScene
};

void Scene515::init(NextBigThingEngine &vm) const {
	static const AnimationState anneMarieStates[] = {
		{0, 46, 0}, {47, 50, 2}, {51, 51, 2}, {50, 47, 0}, {70, 89, 5}, {90, 112, 5}, {89, 70, 2}
	};
	vm.setUpElevator();
	vm._actors[kAnneMarie].setStates(anneMarieStates);
	vm._map.change(RoomMap::kZone, 7, 0);
	vm._sceneValues[kPianoAlpha] = 255;
	vm._sceneValues[kSnailSteps] = kSnailTime;
	if (vm._state.flags[kUsedTomTomWithAnneMarie515] == 2) {
		// In a saved game she can be playing for the first time.
		vm._musics[kStudioMusic].stop();
		vm._sceneValues[kPianoAlpha] = 0;
		playTomTom(vm);
	}
	if (vm._state.flags[kSnailHeight515])
		updateRoom(vm);
	else
		placeSnail(vm);
}

void Scene515::updateRoom(NextBigThingEngine &vm) {
	const byte state = vm._actors[kAnneMarie].state();
	const bool hasTomTom = vm._state.flags[kUsedTomTomWithAnneMarie515] > 1 && (state < kTakesTomTom ||
		(state == kPutsTomTomDown && vm._actors[kAnneMarie].frame() < kTomTomMoves));
	const bool rises = vm._state.flags[kSnailRises515];
	vm._map.change(RoomMap::kHotspot, kTomTomSpot, hasTomTom ? kTomTomSpot : kLosAngelesSpot);
	vm._map.change(RoomMap::kHotspot, kLowerSnailSpot, rises ? 0 : kCoatRackSpot);
	vm._map.change(RoomMap::kHotspot, kUpperSnailSpot, rises ? kCoatRackSpot : 0);
	if (vm._state.flags[kTookCrank515])
		vm._map.change(RoomMap::kHotspot, kCrankSpot, 0);
}

void Scene515::placeSnail(NextBigThingEngine &vm) {
	// It goes up or down the wall, very slowly. Each time that Liz comes back it is somewhere else.
	const bool rises = vm._random.getRandomBit();
	vm._state.flags[kSnailRises515] = rises;
	vm._state.flags[kSnailHeight515] = rises ? 110 - vm._random.getRandomNumber(39) : 140 + vm._random.getRandomNumber(29);
	updateRoom(vm);
}

void Scene515::enter(NextBigThingEngine &vm, uint, bool atOnce) const {
	byte &visited = vm._state.flags[kVisitedRoom515];
	placeSnail(vm);
	vm.comeFromElevator(atOnce && visited);
	if (!visited) {
		vm.turnPlayer(vm.facingSpot(kAnneMarieSpot));
		vm.say(0, 0);
		visited = 1;
		vm.showGoal(29, TextStore::textId(vm._room.id, 0, 1));
	}
}

void Scene515::startPiano(NextBigThingEngine &vm, uint fadeIn) {
	// This piece has no end.
	vm.playTheme(115, kMusicVolume, fadeIn, 0, kStudioMusic);
	vm._musics[kStudioMusic].setPiece(115, 0, 0);
}

void Scene515::playTomTom(NextBigThingEngine &vm) {
	vm._actors[kAnneMarie].set(kPlaysTomTom);
	vm._sceneValues[kRounds] = kPlayedRounds + 1;
	vm.playTheme(116, 1, 0, 0, kMomentMusic);
}

bool Scene515::playsTomTom(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kAnneMarie].state();
	return state == kTakesTomTom || state == kPlaysTomTom;
}

void Scene515::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const Actor &anne = vm._actors[kAnneMarie];
	const byte state = anne.state();
	const uint frame = anne.frame();
	const bool gives = vm._animation == kGiveTomTomChunk && vm._frame >= kLizHasTomTom && state != kTakesTomTom;
	// Between these two moments the piano is in front, and it is not solid any more.
	const bool goesAway = (state == kTakesTomTom && frame >= kPianoMoves) || state == kPlaysTomTom ||
		(state == kPutsTomTomDown && frame > kPianoMoves);
	const bool moves = state >= kTakesTomTom && frame >= kTomTomMoves;
	vm.drawActor(1);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(kShamanChunk, vm._sceneValues[kShamanFrame]);
	if (flags[kTookDoll515])
		vm.drawAnimation(kNoDollChunk, 0);
	if (!flags[kTookCrank515] && vm._animation != kTurnCrankChunk)
		vm.drawAnimation(kCrankChunk, 9);
	vm.drawAnimation(kSnailChunk, 2 * (flags[kTookJacket515] > 0) + flags[kSnailRises515], 255,
		Common::Point(0, flags[kSnailHeight515]));
	vm.drawAnimation(kAnneMarieChunk, frame + (state == kListensToLiz ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	if (!goesAway)
		vm.drawAnimation(kPianoChunk, 0, vm._sceneValues[kPianoAlpha]);
	if (flags[kUsedTomTomWithAnneMarie515] > 1 || gives || state >= kTakesTomTom)
		vm.drawAnimation(kTomTomChunk, gives ? MIN<uint>(vm._frame, kTomTomRests) : moves ? frame : (uint)kTomTomRests);
	if (goesAway)
		vm.drawAnimation(kPianoChunk, 0, vm._sceneValues[kPianoAlpha]);
	vm.drawActor(0);
}

void Scene515::advance(NextBigThingEngine &vm) const {
	const Actor &anne = vm._actors[kAnneMarie];
	int &alpha = vm._sceneValues[kPianoAlpha], &shaman = vm._sceneValues[kShamanFrame];
	byte *flags = vm._state.flags, &snail = flags[kSnailHeight515];
	vm.advanceElevator(0.6f);
	advanceAnneMarie(vm);
	const bool goesAway = anne.state() == kPlaysTomTom || (anne.state() == kTakesTomTom && anne.frame() >= kPianoMoves);
	alpha = goesAway ? MAX(alpha - 16, 0) : MIN(alpha + 16, 255);
	// In the painting there is a shaman, who dances with the tom-tom.
	if (anne.state() == kPlaysTomTom)
		shaman = (shaman + 1) % 45;
	if (vm._sceneValues[kSnailSteps]-- <= 0) {
		snail = flags[kSnailRises515] ? MAX(snail - 1, (int)kHighestSnail) : MIN(snail + 1, (int)kLowestSnail);
		vm._sceneValues[kSnailSteps] = kSnailTime;
	}
	if (flags[kUsedTomTomWithAnneMarie515] == 3 && !vm._busy && !vm._action.spot)
		vm._action.spot = kAnneMarieHasPlayed;
}

void Scene515::advanceAnneMarie(NextBigThingEngine &vm) {
	Actor &anne = vm._actors[kAnneMarie];
	const byte state = anne.state();
	const bool called = vm._sceneValues[kAnneMarieCalled];
	byte &played = vm._state.flags[kUsedTomTomWithAnneMarie515];
	int &rounds = vm._sceneValues[kRounds];
	if (state == kPlaysPiano && called && !anne.frame())
		// She goes on until the end of a measure.
		anne.set(kTurnsToLiz);
	else if (state == kListensToLiz && !called)
		anne.set(kTurnsToPiano);
	else if (state == kPlaysTomTom && anne.isAtEnd() && (rounds > 0 || vm._sceneValues[kIsInPainting]))
		anne.setFrame(91);
	else if (state == kPlaysTomTom && anne.isAtEnd())
		anne.set(kPutsTomTomDown);
	else
		anne.advance();

	if (state == kPlaysTomTom && anne.frame() == 91)
		rounds = rounds > 0 ? rounds - 1 : (int)kPlayedRounds;
	if (state == kPutsTomTomDown && anne.frame() == 77)
		vm.playEffect(126, 0.42f);
	if (anne.state() == state) {
		if (state == kPutsTomTomDown)
			updateRoom(vm);
		return;
	}
	if (state == kTurnsToLiz) {
		vm._musics[kStudioMusic].fadeOut(100);
	} else if (state == kTurnsToPiano) {
		startPiano(vm, 100);
	} else if (anne.state() == kPlaysTomTom) {
		playTomTom(vm);
	} else if (state == kPlaysTomTom) {
		vm._musics[kMomentMusic].fadeOut(100);
		played = MAX<byte>(played, 3);
	}
}

void Scene515::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kElevatorSpot:
		if (playsTomTom(vm)) {
			vm.turnPlayer(vm.facingSpot(kAnneMarieSpot));
			vm.say(1, vm.nextLine(kWentToElevator515, 2));
			break;
		}
		if (!vm._atOnce)
			vm.walkToSpot(kElevatorSpot);
		vm.takeElevator();
		break;
	case kAnneMarieSpot:
		anneMarieAction(vm, verb, item);
		break;
	case kRitualSpot:
		if (item)
			vm.say(11, 0);
		else if (verb == kLook)
			lookAtRitual(vm);
		else
			enterRitual(vm);
		break;
	case kTomTomSpot:
		if (item == kDoll)
			vm.say(14, 0);
		else if (item)
			vm.speak(TextStore::textId(500, 72, 0));
		else if (verb == kLook)
			vm.say(12, vm.nextLine(kSeenTomTom515, 2));
		else
			vm.say(13, 0);
		break;
	case kLosAngelesSpot:
		if (item)
			vm.say(18, vm.nextLine(kUsedItemWithLosAngeles515, 2));
		else if (verb == kLook)
			vm.say(16, vm.nextLine(kSeenLosAngeles515, 3));
		else
			vm.say(17, vm.nextLine(kWentToLosAngeles515, 2));
		break;
	case kBusinessDiplomaSpot:
	case kMusicDiplomaSpot: {
		// After the first one that she reads she thinks of both.
		const bool business = spot == kBusinessDiplomaSpot;
		const uint row = business ? 19 : 21;
		byte &seen = flags[business ? kSeenDiploma515 : kSeenDiploma515_2], &other = flags[business ? kSeenDiploma515_2 : kSeenDiploma515];
		if (verb == kUse) {
			vm.say(row + 1, 0);
			break;
		}
		if (!seen) {
			vm.say(row, 0);
			if (!other)
				vm.say(19, 1);
		} else {
			vm.say(row, business ? 2 : seen == 1 ? 1 : vm._random.getRandomBit());
		}
		seen = MIN(seen + 1, 2);
		break;
	}
	case kCrankSpot:
		if (verb == kLook || !flags[kSeenCrank515]) {
			vm.say(23, 0);
			flags[kSeenCrank515] = 1;
		}
		if (verb == kLook)
			break;
		vm.walkToSpot(kCrankSpot);
		vm.animate(kTurnCrankChunk, 1, 8, kCrankChunk);
		vm.playEffect(125, 0.91f);
		vm.animate(kTurnCrankChunk, 9, 30, kCrankChunk);
		flags[kTookCrank515] = 1;
		updateRoom(vm);
		vm.take(kDreamCrank, 24, 0);
		break;
	case kCoatRackSpot:
		coatRackAction(vm, verb, item);
		break;
	case kAnneMarieHasPlayed:
		vm.walkToSpot(kAnneMarieSpot);
		callAnneMarie(vm, 4, 30);
		vm.say(4, 31);
		vm._sceneValues[kAnneMarieCalled] = 0;
		flags[kUsedTomTomWithAnneMarie515] = 4;
		vm.showGoal(29, TextStore::textId(vm._room.id, 4, 40));
		break;
	default:
		break;
	}
}

void Scene515::callAnneMarie(NextBigThingEngine &vm, uint row, uint variant) {
	vm._sceneValues[kAnneMarieCalled] = 1;
	vm.say(row, variant);
	vm.waitForActor(kAnneMarie, kListensToLiz);
}

void Scene515::anneMarieAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &played = flags[kUsedTomTomWithAnneMarie515], &seen = flags[kSeenAnneMarie515];
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			// Some of what she thinks of her is the same as in the studio of Queenie.
			if (seen < 2)
				vm.say(2, seen++);
			else
				vm.speak(TextStore::textId(kQueeniesStudio, 2, vm._random.getRandomBit()));
		} else if (playsTomTom(vm)) {
			vm.turnPlayer(vm.facingSpot(kAnneMarieSpot));
			vm.say(3, 0);
		} else {
			vm.walkToSpot(kAnneMarieSpot);
			talkToAnneMarie(vm);
		}
		break;
	case kTomTom:
	case kSheetMusic:
		if (vm.hasItem(kSheetMusic)) {
			callAnneMarie(vm, 4, 20);
			vm.say(4, 21);
			giveTomTom(vm);
		} else if (played) {
			vm.say(4, 10);
		} else {
			callAnneMarie(vm, 4, 0);
			for (uint i = 1; i < 4; ++i)
				vm.say(4, i);
			played = 1;
			vm._held = 0;
		}
		vm._sceneValues[kAnneMarieCalled] = 0;
		break;
	case kDreamTickets:
		if (flags[kUsedTicketsWithAnneMarie515]) {
			vm.say(6, 5);
		} else {
			for (uint i = 0; i < 5; ++i)
				vm.say(6, i);
			flags[kUsedTicketsWithAnneMarie515] = 1;
		}
		break;
	case kDreamBracelet:
		vm.say(7, 0);
		break;
	case kDoll:
		vm.say(8, 0);
		break;
	default:
		break;
	}
}

void Scene515::giveTomTom(NextBigThingEngine &vm) {
	vm.animate(kGiveTomTomChunk, 1, 8);
	vm.playStep(0.38f);
	vm.animate(kGiveTomTomChunk, 9, 13);
	vm.playEffect(126, 0.38f);
	vm.animate(kGiveTomTomChunk, 14, 14);
	vm._actors[kAnneMarie].set(kTakesTomTom);
	vm.animate(kGiveTomTomChunk, 15, 21);
	vm.playStep(0.37f);
	vm.animate(kGiveTomTomChunk, 22, 23);
	vm.removeItem(kTomTom);
	vm.removeItem(kSheetMusic);
	vm._state.flags[kUsedTomTomWithAnneMarie515] = 2;
}

void Scene515::lookAtRitual(NextBigThingEngine &vm) {
	byte &seen = vm._state.flags[kSeenRitual515];
	if (vm._state.flags[kUsedTomTomWithAnneMarie515] < 2) {
		vm.say(9, vm.nextLine(kSeenRitual515, 2));
	} else if (!vm.hasItem(kDoll)) {
		// Then it moves, and it has something that she could take.
		vm.say(9, seen < 3 ? 2 : seen < 4 ? 1 : 1 + vm._random.getRandomBit());
		seen = CLIP<byte>(seen + 1, 3, 4);
	} else {
		vm.say(9, seen < 5 || vm._random.getRandomBit() ? 3 : 0);
		seen = 5;
	}
}

void Scene515::enterRitual(NextBigThingEngine &vm) {
	byte &took = vm._state.flags[kTookDoll515];
	if (!playsTomTom(vm)) {
		vm.turnPlayer(vm.facingSpot(kRitualSpot));
		vm.say(10, vm.nextLine(kUsedRitual515, 2));
		return;
	}
	if (took) {
		vm.say(10, 22);
		return;
	}
	vm._sceneValues[kIsInPainting] = 1;
	vm.walkToSpot(kRitualSpot);
	vm.animate(kEnterPaintingChunk, 1, 9);
	vm.playMovie("VE52", true, 1, 293);
	listenFromPainting(vm);
	vm.playEffect(135);
	vm.playMovie("VE52", true, 294);
	vm._closeup.free();
	took = 1;
	vm._sceneValues[kIsInPainting] = 0;
	vm.animate(kEnterPaintingChunk, 11, 12);
	vm.playStep(0.31f);
	vm.animate(kEnterPaintingChunk, 13, 14);
	vm.playStep(0.3f);
	vm.animate(kEnterPaintingChunk, 15, 20);
	vm.placePlayer(vm._room.hotspots[kRitualSpot].walkPoint, 5);
	if (vm._state.flags[kUsedTomTomWithAnneMarie515] > 3) {
		vm._sceneValues[kAnneMarieCalled] = 1;
		vm.walkToSpot(kAnneMarieSpot);
		vm.waitForActor(kAnneMarie, kListensToLiz);
		vm.say(4, 30);
		vm.say(10, 20);
		vm._sceneValues[kAnneMarieCalled] = 0;
	}
	vm.take(kDoll, 10, 21);
}

void Scene515::listenFromPainting(NextBigThingEngine &vm) {
	// Liz only sees the room from there, and hears Anne-Marie who gets up and answers the telephone, on the right.
	static const struct {
		uint16 sample, time;
	} voices[] = {{131, 600}, {132, 500}, {133, 400}, {134, 300}};
	const uint kStepsTime = 1148;
	Effect &voice = vm._ownEffects[7];
	vm.playEffect(127, 1);
	vm._musics[kMomentMusic].fadeOut(20);
	for (uint i = 0; i < 3; ++i) {
		vm.playEffect(130, 1);
		vm.wait(kStepsTime);
	}
	vm.wait(4000 - 3 * kStepsTime);
	vm.playEffect(128, 1);
	vm.wait(1000);
	vm._voiceSide = 1;
	vm.say(10, 2);
	for (uint i = 0; i < ARRAYSIZE(voices); ++i) {
		vm.playEffect(voice, voices[i].sample, 1, 1);
		vm.wait(voices[i].time);
		voice.stop();
		vm.say(10, 3 + i);
	}
	vm.say(10, 7);
	vm.playEffect(129, 1);
	vm.wait(500);
	vm.playEffect(130, 1);
	vm.wait(kStepsTime);
	vm.playEffect(130, 1);
	vm.wait(2000 - kStepsTime);
	vm.say(10, 8);
	vm.wait(300);
	vm.say(10, 9);
	vm.wait(300);
	vm._voiceSide = 0.5f;
	vm.playTheme(116, 1, 0, 0, kMomentMusic);
}

void Scene515::coatRackAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &took = vm._state.flags[kTookJacket515];
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(25, took ? 1 + vm.nextLine(kSeenCoatRack515, 2) : 0);
		} else if (took) {
			vm.turnPlayer(vm.facingSpot(kCoatRackSpot));
			// The original looks for these lines in another group, and says nothing.
			vm.say(26, took < 3 ? 5 + took++ : 6 + vm._random.getRandomBit());
		} else if (playsTomTom(vm)) {
			vm.turnPlayer(vm.facingSpot(kAnneMarieSpot));
			vm.say(26, 0);
			vm.say(26, 1);
		} else {
			vm.walkToSpot(kAnneMarieSpot);
			callAnneMarie(vm, 26, 2);
			vm.say(26, 3);
			vm._sceneValues[kAnneMarieCalled] = 0;
			vm.say(26, 4);
			vm.walkToSpot(kCoatRackSpot);
			if (vm._state.flags[kSnailRises515])
				vm.animate(kTakeJacketChunk, 2, 6);
			else
				vm.animate(kTakeJacketChunk, 9, 14);
			took = 1;
			vm.take(kDreamJacket, 26, 5);
		}
		break;
	case kClamp:
		vm.say(27, 0);
		break;
	case kDreamBracelet:
		vm.say(28, 1);
		break;
	case kMagnet:
		vm.say(29, 0);
		break;
	case kApple:
		vm.say(30, 0);
		break;
	case kKnife:
		vm.say(31, 0);
		break;
	case kDreamParachute:
		vm.say(32, 0);
		break;
	case kDreamJacket:
		vm.say(33, 0);
		break;
	default:
		break;
	}
}

void Scene515::talkToAnneMarie(NextBigThingEngine &vm) {
	byte &talked = vm._state.flags[kTalkedToAnneMarie515];
	vm._sceneValues[kAnneMarieCalled] = 1;
	setUpAnneMarieDialogue(vm);
	if (talked) {
		vm.say(90, 10);
		vm.say(91, 10);
	} else {
		for (uint i = 0; i < 3; ++i) {
			vm.say(90, i);
			vm.say(91, i);
		}
		talked = 1;
	}
	vm._inConversation = true;
	while (vm.running()) {
		vm.waitForActor(kAnneMarie, kListensToLiz);
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 30);
			vm.say(93, 30);
			break;
		}
		if (!menu)
			anneMarieReply(vm, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._sceneValues[kAnneMarieCalled] = 0;
}

void Scene515::setUpAnneMarieDialogue(NextBigThingEngine &vm) {
	static const struct {
		Flag asked;
		byte variant;
	} voodoo[] = {{kAsked515_92_0, 0}, {kAsked515_92_1, 1}, {kAsked515_92_2, 2}, {kAsked515_92_3, 3}, {kAsked515_92_4, 4}},
		sister[] = {{kAsked515_92_13, 13}, {kAsked515_92_14, 14}, {kAsked515_92_15, 15}, {kAsked515_92_16, 16}};
	const byte *flags = vm._state.flags, played = flags[kUsedTomTomWithAnneMarie515];
	vm._dialogue.clear();
	// What happened with a doll when they were children: one question after the other, and then all of them again.
	uint next = 0;
	while (next < ARRAYSIZE(voodoo) && flags[voodoo[next].asked])
		++next;
	for (uint i = 0; i < ARRAYSIZE(voodoo); ++i)
		vm._dialogue.setOption(0, i, i == next, 0, 92, i, 93, i);
	vm._dialogue.setOption(0, 5, next == ARRAYSIZE(voodoo), 1, 92, 7);
	// The tom-tom.
	vm._dialogue.setOption(0, 6, !played, 0, 92, 10, 93, 10);
	vm._dialogue.setOption(0, 7, played == 1, 0, 92, 11, 93, 11);
	vm._dialogue.setOption(0, 8, played > 1, Dialogue::kEnd, 92, 12, 93, 12);
	next = 0;
	while (next < ARRAYSIZE(sister) && flags[sister[next].asked])
		++next;
	if (next == ARRAYSIZE(sister))
		next = vm._random.getRandomNumber(3);
	for (uint i = 0; i < ARRAYSIZE(sister); ++i)
		vm._dialogue.setOption(0, 9 + i, i == next, 0, 92, sister[i].variant, 93, sister[i].variant);
	// What has just happened to Liz.
	const bool told = flags[kAsked515_92_20], thrilling = told && !flags[kAsked515_92_21] && flags[kTookSheetMusic516];
	vm._dialogue.setOption(0, 13, !told, 0, 92, 20, 93, 20);
	vm._dialogue.setOption(0, 14, thrilling, 0, 92, 21, 93, 21);
	vm._dialogue.setOption(0, 15, told && !thrilling && !flags[kAsked515_92_22] && flags[kTookDoll515], 0, 92, 22, 93, 22);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 30, 93, 30);
	for (uint i = 0; i < 4; ++i)
		vm._dialogue.setOption(1, i, true, 1, 92, 1 + i, 93, 1 + i);
	vm._dialogue.setOption(1, 4, true, 1, 94, 40, 95, 40);
	vm._dialogue.setOption(1, 19, true, 0, 94, 41);
}

void Scene515::anneMarieReply(NextBigThingEngine &vm, uint option) {
	static const struct {
		byte option;
		Flag asked;
	} answers[] = {
		{0, kAsked515_92_0}, {1, kAsked515_92_1}, {2, kAsked515_92_2}, {3, kAsked515_92_3}, {4, kAsked515_92_4},
		{9, kAsked515_92_13}, {10, kAsked515_92_14}, {11, kAsked515_92_15}, {12, kAsked515_92_16}, {13, kAsked515_92_20},
		{14, kAsked515_92_21}, {15, kAsked515_92_22}
	};
	for (const auto &answer : answers) {
		if (answer.option == option)
			vm._state.flags[answer.asked] = 1;
	}
	if (option < 4) {
		vm._dialogue.showOption(0, option + 1);
	} else if (option == 4) {
		vm.say(92, 5);
		vm.say(93, 5);
		vm.say(92, 6);
	} else if (option == 8) {
		vm._actors[kAnneMarie].set(kTakesTomTom);
		updateRoom(vm);
	}
}

void Scene515::startRoomSound(NextBigThingEngine &vm) const {
	// This piece has no end.
	const uint32 start = vm._musics[kStudioMusic].position();
	vm.playTheme(115, kMusicVolume, start ? kMusicFade : 500, start, kStudioMusic);
	vm._musics[kStudioMusic].setPiece(115, start, 0);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
