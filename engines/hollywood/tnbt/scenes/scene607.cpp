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
	kReaperChunk = 6, kEvaChunk, kSearchJacketChunk, kTalkChunk, kTakeNoteChunk, kSearchPurseChunk, kPurseChunk, kNoteChunk,
	kGoThroughDoorChunk, kDoorChunk
};
enum { kHallwaySpot = 1, kPurseSpot, kChairSpot, kReaperSpot, kEvaSpot, kJacketSpot };
enum { kEvaCalled, kReaperCalled, kSearchStep };
enum { kEva, kReaper, kTalkingDan };
enum { kReaperSpeaker = 16, kEvaSpeaker = 38 };
// The last option of the dialogue.
enum { kLeave = 6 };

// Eva Morte looks at herself in a mirror, and turns to who talks to her. When she blinks there it is another frame.
enum {
	kEvaAdmiresHerself, kEvaLicksHerLips, kEvaTurnsToDan, kEvaLooksAtDan, kEvaTurnsToMirror, kEvaTurnsToReaper,
	kEvaLooksAtReaper, kEvaTurnsBackToDan
};
enum { kEvaBlinks = 16 };
enum {
	kReaperRests, kReaperIsBored, kReaperTurnsToDan, kReaperLooksAtDan, kReaperTurnsFromDan, kReaperTurnsToEva,
	kReaperLooksAtEva, kReaperTurnsFromEva
};
enum { kDanIsSilent, kDanGetsNearer, kDanLooksAtEva, kDanDrawsBack, kDanTurnsToReaper, kDanLooksAtReaper, kDanTurnsToEva };

class Scene607 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte) const override { return cover != 5 || position.x > 1744; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void purseAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void openPurse(NextBigThingEngine &vm);
	static void closePurse(NextBigThingEngine &vm, uint frame);
	static void findBigThing(NextBigThingEngine &vm);
	static void chairAction(NextBigThingEngine &vm, Verb verb);
	static void reaperAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void evaAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToEva(NextBigThingEngine &vm, bool first);
	static void meetEva(NextBigThingEngine &vm);
	static void turnEva(NextBigThingEngine &vm, byte state);
	static void turnDan(NextBigThingEngine &vm, bool toReaper);
	static void callReaper(NextBigThingEngine &vm, byte state);
	static void leaveReaper(NextBigThingEngine &vm);
	static void quarrel(NextBigThingEngine &vm);
	static void setUpEvaDialogue(NextBigThingEngine &vm);
	static void evaReply(NextBigThingEngine &vm, uint option);
};

static const Entrance kEntrances[] = {{1, 1732, 817, 5, 0, 1732, 817, 5}};

static const Scene607 kStudioScene;

const Room kScene607 = {
	kStudio, 0, {0, 0, 1733, 0}, {4, 5}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kStudioScene
};

void Scene607::init(NextBigThingEngine &vm) const {
	static const AnimationState evaStates[] = {
		{0, 0, 0}, {1, 15, 0}, {17, 20, 3}, {21, 21, 3}, {20, 17, 0}, {40, 43, 6}, {44, 44, 6}, {43, 40, 3}
	};
	static const AnimationState reaperStates[] = {
		{0, 0, 0}, {1, 30, 0}, {57, 60, 3}, {61, 61, 3}, {60, 57, 0}, {31, 35, 6}, {36, 36, 6}, {35, 31, 0}
	};
	static const AnimationState danStates[] = {
		{0, 0, 0}, {1, 7, 2}, {8, 8, 2}, {7, 1, 0}, {27, 32, 5}, {33, 33, 5}, {32, 27, 2}
	};
	vm._actors[kEva].setStates(evaStates);
	vm._actors[kEva].pause(36 + vm._random.getRandomNumber(36));
	vm._actors[kReaper].setStates(reaperStates);
	vm._actors[kTalkingDan].setStates(danStates);
}

void Scene607::enter(NextBigThingEngine &vm, uint, bool atOnce) const {
	if (!atOnce) {
		vm.animate(kGoThroughDoorChunk, 26, 28);
		vm.playStep(0.9f);
		vm.animate(kGoThroughDoorChunk, 29, 31);
		vm.playEffect(62, 0.9f);
		vm.animate(kGoThroughDoorChunk, 32, 33);
	}
	vm.placePlayer(vm._room.hotspots[kHallwaySpot].walkPoint, 5);
	if (!vm._state.flags[kVisitedRoom607]) {
		vm.say(90, 0);
		vm.walkToSpot(kEvaSpot);
		talkToEva(vm, true);
		vm._state.flags[kVisitedRoom607] = 1;
	}
}

void Scene607::draw(NextBigThingEngine &vm) const {
	const Actor &eva = vm._actors[kEva], &reaper = vm._actors[kReaper];
	// The purse and the door move together with Dan.
	uint door = 0;
	if (vm._animation == kGoThroughDoorChunk && vm._frame < 32)
		door = vm._frame > 25 ? vm._frame - 17 : CLIP<int>(vm._frame - 5, 0, 7);
	uint evaFrame = eva.frame(), reaperFrame = reaper.frame();
	if (eva.state() == kEvaLooksAtDan || eva.state() == kEvaLooksAtReaper)
		evaFrame += vm.face(vm._speaking && vm._speaker == kEvaSpeaker);
	else if (eva.state() == kEvaAdmiresHerself && vm.isBlinking())
		evaFrame = kEvaBlinks;
	if (reaper.state() == kReaperLooksAtDan || reaper.state() == kReaperLooksAtEva)
		reaperFrame += vm.face(vm._speaking && vm._speaker == kReaperSpeaker);
	vm.drawAnimation(kPurseChunk, vm._animation == kSearchPurseChunk && vm._frame > 15 ? vm._frame - 15 : 0);
	if (!vm._state.flags[kTookNote607])
		vm.drawAnimation(kNoteChunk, 0);
	vm.drawAnimation(kDoorChunk, door);
	vm.drawAnimation(kEvaChunk, evaFrame);
	vm.drawAnimation(kReaperChunk, reaperFrame);
	vm.drawActor(false);
}

void Scene607::advance(NextBigThingEngine &vm) const {
	Actor &eva = vm._actors[kEva], &reaper = vm._actors[kReaper], &dan = vm._actors[kTalkingDan];
	if (eva.state() != kEvaAdmiresHerself) {
		eva.advance();
		if (eva.state() == kEvaAdmiresHerself)
			eva.pause(36 + vm._random.getRandomNumber(36));
	} else if (!vm._sceneValues[kEvaCalled] && !eva.isPaused()) {
		eva.set(kEvaLicksHerLips);
	}
	if (reaper.state() == kReaperRests && !vm._sceneValues[kReaperCalled])
		reaper.set(kReaperIsBored);
	else
		reaper.advance();

	if (dan.state() != kDanIsSilent) {
		dan.advance();
		vm.hold(kTalkChunk, dan.frame(), -1, dan.state() == kDanLooksAtEva || dan.state() == kDanLooksAtReaper);
		if (dan.state() == kDanIsSilent)
			vm._animation = -1;
	}
	// While he talks he goes on looking for something in the purse.
	int &step = vm._sceneValues[kSearchStep];
	if (step) {
		if (vm._frame == 24 || vm._frame == 32)
			step = vm._frame == 24 ? 1 : -1;
		vm.hold(kSearchPurseChunk, vm._frame + step);
	}
}

void Scene607::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kHallwaySpot:
		if (!vm._atOnce) {
			vm.animate(kGoThroughDoorChunk, 1, 5);
			vm.playEffect(61, 0.91f);
			vm.animate(kGoThroughDoorChunk, 6, 17);
			vm.playStep(0.9f);
			vm.animate(kGoThroughDoorChunk, 18, 23);
		}
		vm.enter(kCorridor, 2, vm._atOnce);
		break;
	case kPurseSpot:
		purseAction(vm, verb, item);
		break;
	case kChairSpot:
		chairAction(vm, verb);
		break;
	case kReaperSpot:
		reaperAction(vm, verb, item);
		break;
	case kEvaSpot:
		evaAction(vm, verb, item);
		break;
	case kJacketSpot:
		if (verb == kLook) {
			vm.say(20, vm.nextLine(kSeenJacket607, 2));
		} else {
			byte &used = flags[kUsedJacket607];
			if (!used) {
				vm.animate(kSearchJacketChunk, 1, 4);
				vm.playEffect(63, 0.8f);
				vm.animate(kSearchJacketChunk, 5, 26);
			}
			if (!used || (used > 1 && vm._random.getRandomBit()))
				vm.say(0, 0);
			else
				vm.say(21, 1);
			used = MIN(used + 1, 2);
		}
		break;
	default:
		break;
	}
}

void Scene607::purseAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &took = vm._state.flags[kTookBigThing607];
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(2, took > 0);
		} else if (!took) {
			findBigThing(vm);
		} else if (took == 1) {
			vm.say(3, 20);
			openPurse(vm);
			vm.animate(kSearchPurseChunk, 31, 25);
			vm._ownEffects[9].stop();
			closePurse(vm, 24);
			vm.say(3, 21);
			took = 2;
		} else {
			vm.say(3, took < 4 ? 20 + took++ : 22 + vm._random.getRandomBit());
		}
		break;
	case kBracelet:
		vm.say(4, 0);
		break;
	case kReallyBigThing:
		vm.say(5, 0);
		break;
	default:
		if (took)
			vm.say(6, 0);
		else
			vm.refuse();
		break;
	}
}

void Scene607::openPurse(NextBigThingEngine &vm) {
	vm.walkToSpot(kPurseSpot);
	vm.animate(kSearchPurseChunk, 1, 10);
	vm.playStep(0.2f);
	vm.animate(kSearchPurseChunk, 11, 18);
	vm.playEffect(vm._ownEffects[9], 60, 0.25f, 1, GameAudio::kLoop);
	vm.animate(kSearchPurseChunk, 19, 32);
}

void Scene607::closePurse(NextBigThingEngine &vm, uint frame) {
	vm.animate(kSearchPurseChunk, frame, 2);
	vm.playStep(0.2f);
	vm.animate(kSearchPurseChunk, 1, 0);
}

void Scene607::findBigThing(NextBigThingEngine &vm) {
	// It is the purse of Liz, and in it there is what Dan has been looking for since the first chapter.
	static const byte parts[] = {1, 27, 40, 56};
	Effect &noise = vm._ownEffects[9];
	Music &music = vm._musics[kCorridorMusic];
	int &step = vm._sceneValues[kSearchStep];
	vm.say(3, 0);
	openPurse(vm);
	vm.hold(kSearchPurseChunk, 32);
	step = -1;
	vm.say(3, 1);
	vm.addItem(kBracelet);
	noise.set(0, 0.25f);
	vm.showItem(kBracelet, 3, 2, 3, -1, vm._room.id);
	noise.set(1, 0.25f);
	vm._quiet = true;
	music.fadeTo(0, 3000);
	vm.say(3, 4);
	noise.stop();
	step = 0;

	// What Dan imagines.
	vm.playMusic(kGreatMomentMusic, 10, 1);
	vm.playMovie("VF14", true, parts[0], parts[1] - 1);
	vm.wait(3000);
	vm.playTheme(11, 1, 0, 0, kThoughtMusic);
	for (uint i = 1; i < ARRAYSIZE(parts); ++i) {
		vm.say(3, 9 + i);
		vm.playMovie("VF14", true, parts[i], i + 1 < ARRAYSIZE(parts) ? parts[i + 1] - 1 : 85);
	}
	vm._musics[kThoughtMusic].fadeOut(4000);
	music.fadeTo(kMusicVolume, 3000);
	vm._quiet = false;
	vm.addItem(kReallyBigThing);
	vm.showItem(kReallyBigThing, 3, 13, -1, -1, vm._room.id);
	closePurse(vm, 7);
	vm.placePlayer(vm._room.hotspots[kPurseSpot].walkPoint, vm._room.hotspots[kPurseSpot].facing);
	vm.say(3, 14);
	vm._state.flags[kTookBigThing607] = 1;
}

void Scene607::chairAction(NextBigThingEngine &vm, Verb verb) {
	byte *flags = vm._state.flags;
	byte &took = flags[kTookNote607];
	if (verb == kLook || !flags[kSeenChair607]) {
		vm.say(7, !took ? 0 : flags[kUsedNoteWithHiddenElevator604] ? 2 : 1);
		flags[kSeenChair607] = 1;
	}
	if (verb == kLook)
		return;
	if (took) {
		vm.say(8, took < 3 ? took++ : 1 + vm._random.getRandomBit());
		return;
	}
	vm.animate(kTakeNoteChunk, 1, 3);
	vm.playStep(0.2f, -1, false, 0.7f);
	vm.animate(kTakeNoteChunk, 4, 6);
	took = 1;
	vm.take(kNote, 8, 0);
}

void Scene607::reaperAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(9, vm.nextLine(kSeenGrimReaper607, 3));
		else
			vm.say(10, vm.nextLine(kTalkedToGrimReaper607, 2));
		break;
	case kRoboticBat:
		vm.say(11, 0);
		break;
	case kBracelet:
		vm.say(12, 0);
		break;
	case kReallyBigThing:
		vm.say(13, 0);
		break;
	default:
		vm.speak(TextStore::textId(0, 54, 3));
		break;
	}
}

void Scene607::evaAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(15, vm.nextLine(kSeenEvaMorte607, 3));
		else
			talkToEva(vm, false);
		break;
	case kRoboticBat:
		vm.say(17, 0);
		break;
	case kBracelet:
		vm.say(18, 0);
		break;
	case kReallyBigThing:
		vm.say(13, 0);
		break;
	default:
		break;
	}
}

void Scene607::talkToEva(NextBigThingEngine &vm, bool first) {
	vm._actors[kTalkingDan].set(kDanGetsNearer);
	vm.waitForActor(kTalkingDan, kDanLooksAtEva);
	vm._sceneValues[kEvaCalled] = 1;
	vm.say(90, first ? 1 : 10);
	vm.waitForActor(kEva, kEvaAdmiresHerself);
	turnEva(vm, kEvaTurnsToDan);
	if (first)
		meetEva(vm);
	setUpEvaDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 70);
			vm.say(93, 70);
			evaReply(vm, kLeave);
			break;
		}
		evaReply(vm, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._sceneValues[kEvaCalled] = 0;
	vm._actors[kEva].set(kEvaTurnsToMirror);
	vm._actors[kTalkingDan].set(kDanDrawsBack);
	vm.waitForActor(kTalkingDan, kDanIsSilent);
	vm._animation = -1;
}

void Scene607::meetEva(NextBigThingEngine &vm) {
	Actor &reaper = vm._actors[kReaper];
	vm.say(91, 1);
	vm.say(90, 2);
	vm.say(91, 2);
	vm.say(90, 3);
	turnEva(vm, kEvaTurnsToReaper);
	vm.say(91, 3);
	turnDan(vm, true);
	callReaper(vm, kReaperTurnsToEva);
	for (uint i = 4; i < 7; ++i) {
		vm.say(91, i);
		turnDan(vm, i == 5);
	}
	reaper.set(kReaperTurnsFromEva);
	vm.say(91, 7);
	leaveReaper(vm);
	turnEva(vm, kEvaTurnsBackToDan);
}

void Scene607::turnEva(NextBigThingEngine &vm, byte state) {
	vm._actors[kEva].set(state);
	vm.waitForActor(kEva, state == kEvaTurnsToReaper ? kEvaLooksAtReaper : kEvaLooksAtDan);
}

void Scene607::turnDan(NextBigThingEngine &vm, bool toReaper) {
	// He can change his mind before he has finished.
	Actor &dan = vm._actors[kTalkingDan];
	const byte state = dan.state(), wanted = toReaper ? kDanTurnsToReaper : kDanTurnsToEva;
	const uint frame = dan.frame();
	if (state == wanted || state == (toReaper ? kDanLooksAtReaper : kDanLooksAtEva))
		return;
	dan.set(wanted);
	if (state == kDanTurnsToReaper || state == kDanTurnsToEva)
		dan.setFrame(frame);
}

void Scene607::callReaper(NextBigThingEngine &vm, byte state) {
	vm._sceneValues[kReaperCalled] = 1;
	vm.waitForActor(kReaper, kReaperRests);
	vm._actors[kReaper].set(state);
	vm.waitForActor(kReaper, state + 1);
}

void Scene607::leaveReaper(NextBigThingEngine &vm) {
	Actor &reaper = vm._actors[kReaper];
	if (reaper.state() == kReaperLooksAtDan || reaper.state() == kReaperLooksAtEva)
		reaper.set(reaper.state() + 1);
	vm.waitForActor(kReaper, kReaperRests);
	vm._sceneValues[kReaperCalled] = 0;
}

void Scene607::quarrel(NextBigThingEngine &vm) {
	// They call each other names, and then they love each other again.
	for (uint i = 4; i < 10; ++i) {
		turnDan(vm, i % 2);
		vm.say(93, i);
	}
}

void Scene607::setUpEvaDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags, reason = flags[kAsked607_92_60];
	const bool asksAboutFilm = flags[kSeenDoor604] && flags[kAsked607_92_40];
	const bool second = reason == 1 || (reason > 1 && vm._random.getRandomBit());
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, true, 0, 92, 0, 93, 0);
	vm._dialogue.setOption(0, 1, true, 0, 92, 20);
	vm._dialogue.setOption(0, 2, !asksAboutFilm, 0, 92, 40, 93, 40);
	vm._dialogue.setOption(0, 3, asksAboutFilm, 0, 92, 50, 93, 50);
	vm._dialogue.setOption(0, 4, !second, 0, 92, 60, 93, 60);
	vm._dialogue.setOption(0, 5, second, 0, 92, 62, 93, 62);
	vm._dialogue.setOption(0, kLeave, true, Dialogue::kEnd, 92, 70, 93, 70);
}

void Scene607::evaReply(NextBigThingEngine &vm, uint option) {
	byte *flags = vm._state.flags;
	switch (option) {
	case 0:
		callReaper(vm, kReaperTurnsToEva);
		turnDan(vm, true);
		vm.say(93, 1);
		if (!flags[kAsked607_92_0]) {
			vm.say(92, 2);
			turnDan(vm, false);
			turnEva(vm, kEvaTurnsToReaper);
			vm.say(93, 2);
			turnDan(vm, true);
			vm.say(93, 3);
			quarrel(vm);
			vm.say(92, 10);
			vm._actors[kEva].set(kEvaTurnsBackToDan);
			flags[kAsked607_92_0] = 1;
		}
		break;
	case 1: {
		// They like five pairs of things.
		byte &count = flags[kAsked607_92_20];
		const bool isNew = count < 5;
		const uint pair = isNew ? count++ : vm._random.getRandomNumber(4);
		vm.say(93, 20 + 2 * pair);
		callReaper(vm, kReaperTurnsToEva);
		turnDan(vm, true);
		vm.say(93, 21 + 2 * pair);
		if (isNew && (pair == 1 || pair == 4)) {
			turnEva(vm, kEvaTurnsToReaper);
			quarrel(vm);
			vm._actors[kEva].set(kEvaTurnsBackToDan);
		}
		break;
	}
	case 2:
		callReaper(vm, kReaperTurnsToDan);
		turnDan(vm, true);
		vm.say(93, 41);
		if (!flags[kAsked607_92_40]) {
			vm.say(92, 42);
			vm.say(93, 42);
			turnDan(vm, false);
			vm.say(93, 43);
			turnDan(vm, true);
			vm.say(93, 44);
			vm.say(92, 45);
			flags[kAsked607_92_40] = 1;
		}
		break;
	case 3:
		callReaper(vm, kReaperTurnsToDan);
		turnDan(vm, true);
		vm.say(93, 51);
		leaveReaper(vm);
		turnDan(vm, false);
		if (!flags[kAsked607_92_50]) {
			vm.say(93, 52);
			callReaper(vm, kReaperTurnsToEva);
			for (uint i = 53; i <= 58; ++i) {
				if (i == 54)
					turnEva(vm, kEvaTurnsToReaper);
				turnDan(vm, i % 2);
				vm.say(93, i);
			}
			vm._actors[kEva].set(kEvaTurnsBackToDan);
			flags[kAsked607_92_50] = 1;
		}
		break;
	case 4:
	case 5:
		callReaper(vm, kReaperTurnsToDan);
		turnDan(vm, true);
		vm.say(93, option == 4 ? 61 : 63);
		flags[kAsked607_92_60] = MIN(flags[kAsked607_92_60] + 1, 2);
		break;
	case kLeave:
		callReaper(vm, kReaperTurnsToDan);
		vm.say(93, 71);
		break;
	default:
		break;
	}
	leaveReaper(vm);
	turnDan(vm, false);
	vm.waitForActor(kTalkingDan, kDanLooksAtEva);
	vm.waitForActor(kEva, kEvaLooksAtDan);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
