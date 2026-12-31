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

enum { kFitzChunk = 2, kLizChunk };
// Each of them has a shot, with the background of the same number.
enum { kFitzActor, kLizActor };
// The face that each of them has to show, and whether Liz is whistling.
enum { kFitzFace, kLizFace, kWhistling };
enum { kUsualFace, kLizFrowns = 3, kLizWhistles = 5, kLizListens = 8 };
enum { kFitzSquints = 3, kFitzStares = 5 };
enum { kDinnerMenu = 4 };

class Scene421 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isFitzStill(vm) && isLizStill(vm); }
	void draw(NextBigThingEngine &vm) const override;
	void showSpeaker(NextBigThingEngine &vm, uint row, uint variant) const override;
	bool canSave() const override { return false; }

private:
	static bool isFitzStill(const NextBigThingEngine &vm);
	static bool isLizStill(const NextBigThingEngine &vm);
	static void advanceLiz(NextBigThingEngine &vm);
	static void moveLiz(NextBigThingEngine &vm, byte state);
	static void setUpArmchairDialogue(NextBigThingEngine &vm);
	static void armchairReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Scene421 kArmchairScene;

const Room kScene421 = {kArmchair, -1, {}, {}, nullptr, 0, nullptr, 0, kArmchairScene};

void Scene421::adjustRoom(const NextBigThingEngine &, RoomInfo &room) const {
	// A close-up is a part of another room, and has its lines. This one has only a picture.
	room.texts = kDiningRoom;
	room.maps = 0;
}

void Scene421::init(NextBigThingEngine &vm) const {
	// Between two faces there are the states where one becomes the other.
	static const AnimationState fitzStates[] = {
		{0, 0, kUsualFace}, {43, 45, kFitzSquints}, {19, 20, kFitzStares}, {46, 46, kFitzSquints}, {45, 43, kUsualFace},
		{21, 21, kFitzStares}, {20, 19, kUsualFace}
	};
	// While she thinks of what to say Liz listens to the music. Now and then she whistles, or she sways her head.
	static const AnimationState lizStates[] = {
		{19, 19, kUsualFace}, {38, 39, kLizFrowns}, {99, 97, kLizListens}, {40, 40, kLizFrowns}, {39, 38, kUsualFace},
		{78, 95, 6}, {77, 77, kLizListens}, {61, 75, kLizListens}, {61, 61, kLizListens}, {97, 99, kUsualFace},
		{77, 77, kLizWhistles}
	};
	vm._actors[kFitzActor].setStates(fitzStates);
	vm._actors[kLizActor].setStates(lizStates);
	moveLiz(vm, kUsualFace);
	vm.changeBackground(kLizActor);
}

void Scene421::enter(NextBigThingEngine &vm, uint, bool) const {
	byte *flags = vm._state.flags;
	if (!flags[kVisitedRoom421]) {
		vm.playMovie("VD02");
		if (!vm._musics[kArmchairMusic].isPlaying())
			vm.playArmchairMusic();
		vm.say(91, 0);
		vm.say(90, 0);
		vm.say(91, 1);
		for (uint i = 1; i < 5; ++i)
			vm.say(90, i);
		vm.wait(160);
		vm.say(90, 5);
		vm.wait(160);
		vm.say(90, 6);
		vm.wait(2000);
		vm.say(90, 7);
		vm.say(91, 10);
		vm.showGoal(15, TextStore::textId(vm._room.texts, 91, 11));
		vm.showGoal(14, TextStore::textId(vm._room.texts, 91, 12));
		vm.showGoal(13, TextStore::textId(vm._room.texts, 91, 13));
		vm.say(91, 20);
		vm.say(90, 20);
		vm.say(91, 21);
		vm.say(90, 21);
	}
	setUpArmchairDialogue(vm);
	vm._inConversation = true;
	bool ordered = false;
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0)
			break;
		armchairReply(vm, menu, option);
		// For this dinner the cook has to go to the cold room.
		ordered = menu == kDinnerMenu && option == 0;
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	flags[kVisitedRoom421] = 1;
	vm.enter(kDiningRoom, ordered ? 4 : 5);
}

void Scene421::showSpeaker(NextBigThingEngine &vm, uint row, uint variant) const {
	// One sees who speaks, with the usual face. These lines are different: the last two digits are the variant.
	static const struct {
		byte actor, face;
		uint16 lines[13];
	} shots[] = {
		{kLizActor, kLizFrowns, {9000, 9001, 9007, 9020, 9021, 9225, 9423, 9425, 9428, 9603, 9622}},
		{kFitzActor, kFitzSquints, {9101, 9121, 9301, 9310, 9311, 9321, 9324, 9506, 9514, 9515, 9521, 9527, 9705}},
		{kFitzActor, kFitzStares, {9120, 9325, 9504, 9524, 9722}},
		// Here one sees who listens.
		{kLizActor, kUsualFace, {9100, 9300, 9303}},
		{kFitzActor, kUsualFace, {9411, 9413}}
	};
	const int line = vm._texts.find(TextStore::textId(vm._room.texts, row, variant));
	if (line < 0 || vm._texts.speaker(line) == TextStore::kNarrator)
		return;
	byte actor = vm._texts.speaker(line) == TextStore::kLizSpeaker ? kLizActor : kFitzActor, face = kUsualFace;
	for (const auto &shot : shots) {
		for (uint16 one : shot.lines) {
			if (one == row * 100 + variant) {
				actor = shot.actor;
				face = shot.face;
			}
		}
	}
	vm._sceneValues[kFitzFace + actor] = face;
	if (vm._room.background == actor) {
		vm.waitForActor(actor, face);
		return;
	}
	vm.changeBackground(actor);
	if (actor == kLizActor)
		moveLiz(vm, face);
	else
		vm._actors[kFitzActor].set(face);
}

void Scene421::draw(NextBigThingEngine &vm) const {
	if (vm._room.background == kLizActor)
		vm.drawAnimation(kLizChunk, vm._actors[kLizActor].frame() + (isLizStill(vm) ? vm.face(vm.isPlayerTalking()) : 0));
	else
		vm.drawAnimation(kFitzChunk,
			vm._actors[kFitzActor].frame() + (isFitzStill(vm) ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
}

bool Scene421::isFitzStill(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kFitzActor].state();
	return state == kUsualFace || state == kFitzSquints || state == kFitzStares;
}

bool Scene421::isLizStill(const NextBigThingEngine &vm) {
	return vm._actors[kLizActor].state() == kUsualFace || vm._actors[kLizActor].state() == kLizFrowns;
}

void Scene421::advance(NextBigThingEngine &vm) const {
	Actor &fitz = vm._actors[kFitzActor];
	const byte state = fitz.state();
	// From a face to another one he goes through the usual one.
	if (!isFitzStill(vm) || state == vm._sceneValues[kFitzFace])
		fitz.advance();
	else
		fitz.set(state != kUsualFace ? state + 1 : vm._sceneValues[kFitzFace] == kFitzSquints ? 1 : 2);
	advanceLiz(vm);
}

void Scene421::advanceLiz(NextBigThingEngine &vm) {
	Actor &liz = vm._actors[kLizActor];
	const byte state = liz.state();
	switch (state) {
	case kUsualFace:
	case kLizFrowns:
		if (state != vm._sceneValues[kLizFace]) {
			moveLiz(vm, state + 1);
		} else if (!vm._speaking && !liz.isPaused()) {
			// When nobody has spoken for some time one sees her again. She stops frowning, and later she begins to listen.
			vm._sceneValues[kLizFace] = kUsualFace;
			if (vm._room.background == kLizActor) {
				moveLiz(vm, state == kLizFrowns ? 4 : 2);
			} else {
				vm.changeBackground(kLizActor);
				moveLiz(vm, state == kLizFrowns ? kUsualFace : kLizListens);
			}
		}
		break;
	case kLizListens:
		if (vm._choices.empty())
			moveLiz(vm, 9);
		else if (!liz.isPaused())
			moveLiz(vm, vm._random.getRandomBit() ? 10 : 7);
		break;
	default:
		liz.advance();
		if (liz.state() != state)
			moveLiz(vm, liz.state());
		break;
	}
	// One hears her in the music only while she whistles.
	const bool whistles = liz.state() == kLizWhistles;
	if (whistles != (bool)vm._sceneValues[kWhistling])
		vm._musics[kWhistleMusic].fadeTo(whistles, 150);
	vm._sceneValues[kWhistling] = whistles;
}

void Scene421::moveLiz(NextBigThingEngine &vm, byte state) {
	Actor &liz = vm._actors[kLizActor];
	liz.set(state);
	// After some time in silence she does something else.
	liz.pause(state == kUsualFace ? 30 : 30 + vm._random.getRandomNumber(69));
}

void Scene421::setUpArmchairDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool ordered = flags[kVisitedRoom401_2];
	vm._dialogue.clear();
	if (!ordered)
		vm._dialogue.setOption(0, 0, true, 0, 92, 0, 93, flags[kAsked401_92_0]);
	else
		vm._dialogue.setOption(0, 1, flags[kAsked401_92_0] && !flags[kAsked401_92_3], 0, 92, 3, 93, 3);
	if (!flags[kAsked401_94_4])
		vm._dialogue.setOption(0, 2, true, 1, 92, 10, 93, 10);
	else
		vm._dialogue.setOption(0, 3, true, 1, 92, 12, 93, 12);
	vm._dialogue.setOption(0, 4, true, 2, 92, 20);
	if (!flags[kAsked401_92_21])
		vm._dialogue.setOption(0, 5, true, 3, 92, 21, 93, 21);
	else
		vm._dialogue.setOption(0, 5, true, 3, 92, 21);
	if (ordered)
		vm._dialogue.setOption(0, 8, !flags[kAsked401_92_24], 0, 92, 24, 93, 24);
	else if (!flags[kAsked401_92_22])
		vm._dialogue.setOption(0, 6, true, 0, 92, 22, 93, 22);
	else
		vm._dialogue.setOption(0, 7, true, kDinnerMenu, 92, 23);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 26, 0, 0, true, true);

	// What he wants from her.
	for (uint i = 0; i < 5; ++i)
		vm._dialogue.setOption(1, i, true, 1, 94, i, 95, i);
	vm._dialogue.setOption(1, 19, true, 0, 94, 7);

	// His things.
	vm._dialogue.setOption(2, 0, true, 0, 94, 10, 95, 10);
	vm._dialogue.setOption(2, 1, true, 0, 94, 13, 95, 13);
	vm._dialogue.setOption(2, 2, flags[kAsked401_94_24], 0, 94, 20, 95, 20);
	vm._dialogue.setOption(2, 3, true, 0, 94, 22, 95, 22);
	vm._dialogue.setOption(2, 4, !flags[kAsked401_94_24], 0, 94, 24, 95, 24);
	vm._dialogue.setOption(2, 5, true, 0, 94, 27, 95, 27);
	vm._dialogue.setOption(2, 19, true, 0, 94, 28);

	// Big Albert.
	vm._dialogue.setOption(3, 0, true, 3, 96, 0, 97, 1);
	for (uint i = 1; i < 5; ++i)
		vm._dialogue.setOption(3, i, true, 3, 96, 1 + i, 97, 1 + i);
	vm._dialogue.setOption(3, 19, true, 0, 96, 6);

	vm._dialogue.setOption(kDinnerMenu, 0, flags[kSeenShelves404] && flags[kAsked406_92_20], Dialogue::kEnd, 96, 10);
	for (uint i = 0; i < 3; ++i)
		vm._dialogue.setOption(kDinnerMenu, 1 + i, true, kDinnerMenu, 96, 20 + i, 97, 20 + i);
	vm._dialogue.setOption(kDinnerMenu, 19, true, 0, 96, 23, 97, 23);
}

void Scene421::armchairReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
		if (!flags[kAsked401_92_0]) {
			vm.say(92, 1);
			vm.say(93, 1);
			flags[kAsked401_92_0] = 1;
		}
		vm.say(92, 2);
		break;
	case 1:
		vm.say(92, 4);
		flags[kAsked401_92_3] = 1;
		break;
	case 2:
		if (!flags[kAsked401_92_10])
			vm.say(93, 11);
		flags[kAsked401_92_10] = 1;
		break;
	case 3: {
		// She answers in two ways, then in one of them or not at all.
		const uint answer = flags[kAsked401_92_12] < 2 ? flags[kAsked401_92_12]++ : vm._random.getRandomNumber(3);
		if (answer == 0) {
			vm.say(92, 13);
			vm.say(93, 13);
			vm.say(92, 14);
		} else if (answer == 1) {
			vm.say(92, 15);
			vm.say(93, 15);
		}
		break;
	}
	case 5:
		flags[kAsked401_92_21] = 1;
		break;
	case 6:
		flags[kAsked401_92_22] = 1;
		break;
	case 8:
		vm.say(92, 25);
		vm.say(93, 25);
		flags[kAsked401_92_24] = 1;
		break;
	case 104:
		vm.say(94, 5);
		vm.say(95, 5);
		vm.say(94, 6);
		vm.say(95, 6);
		flags[kAsked401_94_4] = 1;
		break;
	case 200:
		if (!flags[kAsked401_94_10]) {
			vm.say(94, 11);
			vm.say(95, 11);
			if (flags[kAsked401_94_4])
				vm.say(94, 12);
			flags[kAsked401_94_10] = 1;
		}
		break;
	case 201:
		if (!flags[kAsked401_94_13]) {
			vm.say(95, 14);
			vm.say(94, 15);
			vm.say(95, 15);
			flags[kAsked401_94_13] = 1;
		}
		break;
	case 202:
		vm.say(94, 21);
		vm.say(95, 21);
		break;
	case 203:
		if (!flags[kAsked401_94_22] || vm._random.getRandomNumber(99) < 25) {
			vm.say(94, 23);
			vm.say(95, 23);
			flags[kAsked401_94_22] = 1;
		}
		break;
	case 204:
		vm.say(94, 25);
		vm.say(95, 25);
		vm.say(94, 26);
		flags[kAsked401_94_24] = 1;
		break;
	case 303:
		vm.say(96, 7);
		vm.say(97, 7);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
