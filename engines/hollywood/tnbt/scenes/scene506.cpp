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

enum { kElevatorChunk = 4, kDanChunk = 7, kTobbyChunk };
enum { kTobbyPause, kTobbyTurns };
enum { kJungleDan, kTobby };
enum { kDanSeesLiz, kDanTalks = 2, kDanGrabs, kDanHasGrabbed };
// Tobby lives in the trees. It comes down, looks around for a while and goes away.
enum { kTobbyIsAway, kTobbyComes, kTobbyLooksAround, kTobbyLeaves };

static const Scene506 kJungleScene;

const Room kScene506 = {kJungle, 3, {}, {5, 6}, nullptr, 0, nullptr, 0, kJungleScene};

void Scene506::init(NextBigThingEngine &vm) const {
	static const AnimationState danStates[] = {{0, 10, 1}, {43, 45, 2}, {46, 46, 2}, {64, 68, 4}, {68, 68, 4}};
	vm.setUpElevator();
	vm._actors[kJungleDan].setStates(danStates);
	setUpTobby(vm);
}

void Scene506::enter(NextBigThingEngine &vm, uint, bool) const {
	// Here is the one true wish of Liz, and it is the end of the first part of her dream.
	Music &music = vm._musics[kJungleMusic];
	vm._state.flags[kFoundWish506] = 1;
	vm._actors[kJungleDan].set(kDanSeesLiz);
	vm._actors[kElevator].set(kElevatorCloses);
	vm.playTheme(96, 0.3f, 0, 0, kJungleMusic);
	vm.placePlayer(Common::Point(418, 842), 3, 7);
	vm.walkTo(538, 945, 3);
	vm.walkTo(947, 939, 1);
	vm.say(90, 1);
	vm.waitForActor(kJungleDan, kDanTalks);
	talkToWish(vm);

	vm.showGoal(23, TextStore::textId(vm._room.id, 93, 40));
	for (uint i = 50; i <= 52; ++i) {
		vm.say(92, i);
		if (i == 52)
			music.fadeTo(1, 2000);
		vm.say(93, i);
	}
	vm._actors[kJungleDan].set(kDanGrabs);
	vm.waitForActor(kJungleDan, kDanHasGrabbed);
	vm._ownEffects[3].fadeOut(1000);
	vm.playMovie("VE17");
	music.fadeOut(3000);
	vm.wait(3200);
	vm.stopSounds();
	vm.startChapter6();
}

void Scene506::draw(NextBigThingEngine &vm) const {
	const Actor &dan = vm._actors[kJungleDan];
	vm.drawActor(true);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(kTobbyChunk, vm._actors[kTobby].frame());
	vm.drawAnimation(kDanChunk, dan.frame() + (dan.state() == kDanTalks ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	vm.drawActor(false);
}

void Scene506::advance(NextBigThingEngine &vm) const {
	vm.advanceElevator();
	vm._actors[kJungleDan].advance();
	advanceTobby(vm);
}

void Scene506::setUpTobby(NextBigThingEngine &vm) {
	// It is in the jungle of the second part of the dream too.
	static const AnimationState tobbyStates[] = {{29, 29, 0}, {32, 38, 2}, {0, 19, 2}, {21, 29, 0}};
	vm._actors[kTobby].setStates(tobbyStates);
	vm._sceneValues[kTobbyPause] = vm.gameTime() + vm._random.getRandomNumber(9999);
}

void Scene506::advanceTobby(NextBigThingEngine &vm) {
	const bool first = vm._state.room == kJungle;
	const float side = first ? 0.7f : 0.3f;
	Actor &tobby = vm._actors[kTobby];
	Effect &voice = vm._ownEffects[3];
	int &pause = vm._sceneValues[kTobbyPause], &turns = vm._sceneValues[kTobbyTurns];
	if (tobby.state() == kTobbyIsAway && pause < (int)vm.gameTime())
		tobby.set(kTobbyComes);
	else if (tobby.state() == kTobbyLooksAround && tobby.isAtEnd())
		tobby.set(turns-- ? kTobbyLooksAround : kTobbyLeaves);
	else
		tobby.advance();

	switch (tobby.state()) {
	case kTobbyComes:
		if (tobby.frame() == 34)
			vm.playEffect(vm._ownEffects[2], 141, side, 1);
		else if (tobby.frame() == 35)
			vm.playEffect(voice, 140, side, 1, GameAudio::kLoop);
		turns = 3 + vm._random.getRandomNumber(3);
		break;
	case kTobbyLeaves:
		if (tobby.frame() == (first ? 27u : 23u))
			voice.fadeOut(1000);
		else if (tobby.frame() == 27)
			vm.playEffect(vm._ownEffects[2], 144, side, 0.5f);
		pause = vm.gameTime() + 5000 + vm._random.getRandomNumber(9999);
		break;
	default:
		break;
	}
}

void Scene506::talkToWish(NextBigThingEngine &vm) {
	// Dan does not know many words: he has the same answer for whatever Liz says.
	vm._dialogue.clear();
	for (uint menu = 0; menu < 3; ++menu) {
		const uint line = 10 * (menu + 1), next = menu < 2 ? menu + 1 : (uint)Dialogue::kEnd;
		for (uint i = 0; i < 3; ++i)
			vm._dialogue.setOption(menu, i, true, next, 92, line + i, 93, line + 2);
	}
	vm._inConversation = true;
	while (vm.running()) {
		vm.choose();
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
