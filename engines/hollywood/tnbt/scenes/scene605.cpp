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

enum { kDanChunk = 3, kFitzChunk, kChairChunk };
// Frames of Dan when he sits at the desk, and when he looks at the man on the other side of the room.
enum { kDanSits = 10, kDanLooksAside = 65 };
enum { kFitzSpeaker = 5 };
enum {
	kFitzPutsPipeDown, kFitzTalks, kFitzGivesPipe, kFitzHasGivenPipe, kFitzTurnsAside, kFitzLooksAside, kFitzTurnsToDan
};
enum { kFitz };

class Scene605 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override { vm._actors[kFitz].advance(); }
	void draw(NextBigThingEngine &vm) const override;
	bool canSave() const override { return false; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void setUpProducerDialogue(NextBigThingEngine &vm);
	static void producerReply(NextBigThingEngine &vm, uint option);
	static void askAboutMasseur(NextBigThingEngine &vm);
};

static const Scene605 kProducersOfficeScene;

const Room kScene605 = {kProducersOffice, -1, {}, {}, nullptr, 0, nullptr, 0, kProducersOfficeScene};

void Scene605::init(NextBigThingEngine &vm) const {
	updateRoom(vm);
	vm._actors[kFitz].set(vm._state.flags[kTookPipe605] ? kFitzTalks : kFitzPutsPipeDown);
}

void Scene605::updateRoom(NextBigThingEngine &vm) {
	// Fitz with his pipe, and without it.
	static const AnimationState fitzStates[][7] = {
		{{19, 43, 1}, {0, 0, 1}, {46, 57, 3}, {57, 57, 3}, {90, 97, 5}, {98, 98, 5}, {97, 90, 1}},
		{{59, 59, 1}, {59, 59, 1}, {57, 57, 3}, {57, 57, 3}, {78, 85, 5}, {86, 86, 5}, {85, 78, 1}}
	};
	vm._actors[kFitz].setStates(fitzStates[vm._state.flags[kTookPipe605]]);
}

void Scene605::enter(NextBigThingEngine &vm, uint, bool) const {
	byte &visited = vm._state.flags[kVisitedRoom605];
	vm.animate(kDanChunk, 0, 5);
	vm.playEffect(80, 0.5f, 0.5f);
	vm.animate(kDanChunk, 6, 9);
	vm.hold(kDanChunk, kDanSits, -1, true);
	if (visited) {
		vm.say(90, 10);
	} else {
		vm.say(90, 0);
		vm.waitForActor(kFitz, kFitzTalks);
		vm.say(91, 0);
		vm.say(90, 1);
		visited = 1;
	}
	vm.waitForActor(kFitz, kFitzTalks);
	setUpProducerDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 30);
			break;
		}
		if (!menu)
			producerReply(vm, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm.animate(kDanChunk, 9, 8);
	vm.playEffect(81, 0.5f, 0.5f);
	vm.animate(kDanChunk, 7, 0);
	vm.enter(kCorridor, 3);
}

void Scene605::draw(NextBigThingEngine &vm) const {
	const Actor &fitz = vm._actors[kFitz];
	vm.drawAnimation(kFitzChunk,
		fitz.frame() + (fitz.state() == kFitzTalks ? vm.face(vm._speaking && vm._speaker == kFitzSpeaker) : 0));
	vm.drawAnimation(kChairChunk, vm._animation == kDanChunk ? MIN<uint>(vm._frame, kDanSits) : 0);
	vm.drawActor(false);
}

void Scene605::setUpProducerDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	// His pipe.
	vm._dialogue.setOption(0, 0, !flags[kAsked605_92_21], 0, 92, 0, 93, 0);
	vm._dialogue.setOption(0, 1, flags[kAsked605_92_21] && !flags[kTookPipe605], 0, 92, 1, 93, 1);
	vm._dialogue.setOption(0, 2, flags[kAsked605_92_21] && flags[kTookPipe605], 0, 92, 5, 93, 5);
	// The man who looks like a masseur.
	vm._dialogue.setOption(0, 3, !flags[kAsked605_92_10], 0, 92, 10, 0, 0, true, true);
	vm._dialogue.setOption(0, 4, flags[kAsked605_92_10], 0, 92, 15, 0, 0, false, true);
	// The film: one question after the other, and in the end he answers them all again.
	const uint next = flags[kAsked605_92_22] ? 8 : flags[kAsked605_92_21] ? 7 : flags[kAsked605_92_20] ? 6 : 5;
	vm._dialogue.setOption(0, 5, next == 5, 0, 92, 20, 93, 20);
	vm._dialogue.setOption(0, 6, next == 6, 0, 92, 21, 93, 21);
	vm._dialogue.setOption(0, 7, next == 7, 1, 92, 22, 93, 22);
	vm._dialogue.setOption(0, 8, next == 8, 1, 92, 23);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 30);
	vm._dialogue.setOption(1, 0, flags[kAsked605_92_22], 1, 94, 0, 93, 21);
	vm._dialogue.setOption(1, 1, flags[kAsked605_92_22], 1, 94, 1, 93, 22);
	for (uint i = 2; i < 5; ++i)
		vm._dialogue.setOption(1, i, true, 1, 94, i, 95, i);
	vm._dialogue.setOption(1, 19, true, 0, 94, 5);
}

void Scene605::producerReply(NextBigThingEngine &vm, uint option) {
	byte *flags = vm._state.flags;
	switch (option) {
	case 1:
		vm.say(92, 2);
		vm.sayInterrupted(93, 2);
		vm.say(92, 3);
		vm.say(93, 3);
		vm._actors[kFitz].set(kFitzGivesPipe);
		vm.animate(kDanChunk, 46, 57);
		vm.waitForActor(kFitz, kFitzHasGivenPipe);
		flags[kTookPipe605] = 1;
		updateRoom(vm);
		vm._actors[kFitz].set(kFitzTalks);
		vm.hold(kDanChunk, kDanSits, -1, true);
		vm.take(kPipe, 92, 4);
		break;
	case 3:
	case 4:
		askAboutMasseur(vm);
		break;
	case 5:
		vm._dialogue.showOption(0, 6);
		flags[kAsked605_92_20] = 1;
		break;
	case 6:
		vm._dialogue.showOption(0, 7);
		flags[kAsked605_92_21] = 1;
		break;
	case 7:
		vm.say(92, 23);
		flags[kAsked605_92_22] = 1;
		break;
	case 19:
		if (!flags[kAsked605_92_30] || vm._random.getRandomNumber(99) < 25)
			vm.say(93, 31);
		flags[kAsked605_92_30] = 1;
		break;
	default:
		break;
	}
}

void Scene605::askAboutMasseur(NextBigThingEngine &vm) {
	// They look at the man who sits behind Fitz. Once Dan thinks of what he could do when Fitz does not look at him.
	byte &asked = vm._state.flags[kAsked605_92_10];
	Actor &fitz = vm._actors[kFitz];
	vm.animate(kDanChunk, 61, 64);
	vm.hold(kDanChunk, kDanLooksAside, -1, true);
	vm.say(92, asked ? 15 : 10);
	fitz.set(kFitzTurnsAside);
	vm.waitForActor(kFitz, kFitzLooksAside);
	if (asked) {
		vm.say(93, 15 + vm.nextLine(kAsked605_92_15, 2));
		fitz.set(kFitzTurnsToDan);
	} else {
		Music &music = vm._musics[kCorridorMusic], &thought = vm._musics[kThoughtMusic];
		vm.say(93, 10);
		vm.say(92, 11);
		vm.sayInterrupted(93, 11);
		music.fadeTo(0, 500);
		vm.playTheme(11, 1, 0, 0, kThoughtMusic);
		vm.say(93, 12);
		thought.fadeOut(500);
		music.fadeTo(kMusicVolume, 500);
		vm.say(93, 13);
		fitz.set(kFitzTurnsToDan);
		vm.say(92, 14);
		asked = 1;
	}
	vm.animate(kDanChunk, 64, 61);
	vm.hold(kDanChunk, kDanSits, -1, true);
	vm.waitForActor(kFitz, kFitzTalks);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
