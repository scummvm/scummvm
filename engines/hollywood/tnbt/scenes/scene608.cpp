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

enum { kDanChunk = 4, kLizChunk, kReaperChunk, kEvaChunk };
enum { kReaperSpot = 1, kEvaSpot, kLizSpot };
enum { kDanCalled };
enum { kStandingDan };
// Dan breathes until he has something to say. In the end he gives them his tickets.
enum { kDanRests, kDanBreathes, kDanRaisesHead, kDanTalks, kDanLowersHead, kDanGivesTickets, kDanHasGivenTickets };
enum { kReaperSpeaker = 16, kEvaSpeaker = 38 };

class Scene608 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void giveTicketsAway(NextBigThingEngine &vm);
};

static const Scene608 kEndingScene;

const Room kScene608 = {kLastScene, -1, {}, {}, nullptr, 0, nullptr, 0, kEndingScene};

void Scene608::init(NextBigThingEngine &vm) const {
	static const AnimationState danStates[] = {
		{0, 0, 0}, {1, 19, 0}, {21, 24, 3}, {25, 25, 3}, {24, 21, 0}, {44, 56, 6}, {56, 56, 6}
	};
	vm._actors[kStandingDan].setStates(danStates);
	// When a game is loaded the theme goes on.
	if (!vm._way)
		vm.playTheme(11, 1, 0, 0, kThoughtMusic);
}

void Scene608::enter(NextBigThingEngine &vm, uint, bool) const {
	// Nobody moves from here until Dan has done something that he will hate himself for.
	byte &visited = vm._state.flags[kVisitedRoom608];
	visited = 1;
	vm.playMovie("VF09");
	vm.showGoal(35, TextStore::textId(vm._room.id, 0, 40));
	vm.playMovie("VF10");
	visited = 2;
	vm.showGoal(34, TextStore::textId(vm._room.id, 0, 85));
	vm._sceneValues[kDanCalled] = 1;
	vm._actors[kStandingDan].set(kDanTalks);
	vm.playTheme(11, 1, 0, 0, kThoughtMusic);
	for (uint i = 90; i <= 92; ++i)
		vm.say(0, i);
	vm._actors[kStandingDan].set(kDanLowersHead);
	vm._sceneValues[kDanCalled] = 0;
}

void Scene608::draw(NextBigThingEngine &vm) const {
	const Actor &dan = vm._actors[kStandingDan];
	vm.drawAnimation(kDanChunk, dan.frame() + (dan.state() == kDanTalks ? vm.face(vm.isPlayerTalking()) : 0));
	vm.drawAnimation(kEvaChunk, vm.face(vm._speaking && vm._speaker == kEvaSpeaker));
	vm.drawAnimation(kReaperChunk, vm.face(vm._speaking && vm._speaker == kReaperSpeaker));
	vm.drawAnimation(kLizChunk, vm.face(vm._speaking && vm._speaker == TextStore::kLizSpeaker));
}

void Scene608::advance(NextBigThingEngine &vm) const {
	Actor &dan = vm._actors[kStandingDan];
	if (dan.state() == kDanRests && !vm._sceneValues[kDanCalled])
		dan.set(kDanBreathes);
	else
		dan.advance();
}

void Scene608::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	Actor &dan = vm._actors[kStandingDan];
	vm._sceneValues[kDanCalled] = 1;
	vm.waitForActor(kStandingDan, kDanRests);
	dan.set(kDanRaisesHead);
	vm.waitForActor(kStandingDan, kDanTalks);
	switch (item) {
	case kNoItem:
		if (verb == kLook && spot == kLizSpot) {
			vm.say(5, vm.nextLine(kSeenLiz608, 2));
		} else if (verb == kLook) {
			vm.say(spot, vm.nextLine(spot == kEvaSpot ? kSeenEvaMorte608 : kSeenGrimReaper608, 2));
		} else if (spot == kLizSpot) {
			const uint pair = vm.nextLine(kTalkedToLiz608, 2);
			vm.say(6, 2 * pair);
			vm.say(6, 2 * pair + 1);
		} else {
			// What he says to one of them he says to both.
			const uint count = flags[kTalkedToGrimReaper608];
			vm.say(3, vm.nextLine(kTalkedToGrimReaper608, 3));
			if (spot == kEvaSpot)
				vm.say(4, vm.nextLine(kTalkedToEvaMorte608, 2));
			else
				vm.say(3, 3 + (count < 2 ? count : vm._random.getRandomBit()));
		}
		break;
	case kReallyBigThing:
		if (spot != kLizSpot) {
			giveTicketsAway(vm);
			return;
		}
		vm.say(7, 0);
		break;
	case kNote:
		vm.say(8, 0);
		break;
	case kChipExtractor:
		vm.say(spot == kLizSpot ? 9 : 10, 0);
		break;
	case kRoboticBat:
		if (spot == kEvaSpot)
			vm.say(11, 0);
		else
			vm.say(12, 1);
		break;
	default:
		break;
	}
	dan.set(kDanLowersHead);
	vm._sceneValues[kDanCalled] = 0;
}

void Scene608::giveTicketsAway(NextBigThingEngine &vm) {
	vm.removeItem(kReallyBigThing);
	vm._state.flags[kChapter6Phase600] = 3;
	vm._musics[kThoughtMusic].fadeOut(4000);
	vm.playMusic(kGreatMomentMusic, 12, kMusicVolume);
	vm.say(13, 0);
	vm.wait(160);
	for (uint i = 1; i <= 4; ++i)
		vm.say(13, i);
	vm.wait(160);
	vm.say(13, 5);
	vm._actors[kStandingDan].set(kDanGivesTickets);
	vm.waitForActor(kStandingDan, kDanHasGivenTickets);
	vm.showGoal(34, TextStore::textId(vm._room.id, 13, 10));
	vm._musics[kGreatMomentMusic].fadeOut(1000);
	vm.playMovie("VF12");
	vm._musics[kThoughtMusic].stop();
	vm.enter(kCorridor, 2);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
