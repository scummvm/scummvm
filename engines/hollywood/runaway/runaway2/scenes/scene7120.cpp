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

#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene7120 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	byte replyColor(uint row) const override { return 29; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override { leaveCove(vm, true); }

private:
	static void leaveCove(RunawayEngine &vm, bool cancelled);
};

namespace {

const Topic kTopics[] = {
	{0, 0, 0, 40, 40, true, true},
	{0, 1, 255, 41, 41, true, false},
	{0, 2, 0, 44, 44, true, true},
	{0, 3, 255, 50, 50, true, false},
	{0, 4, 255, 53, 53, true, false},
	{0, 5, 10, 56, 56, false, true},
	{0, 6, 10, 58, 56, false, true},
	{10, 0, 10, 60, 60, true, true},
	{10, 1, 10, 62, 62, true, true},
	{10, 2, 255, 63, 63, true, false},
	{10, 3, 10, 66, 66, true, true},
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{3, RoomGraphic::kAnimation}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation},
	{21, RoomGraphic::kAnimation}
};

static const Scene7120 kCoveScene;

const Room kScene7120 = {
	kCove, 1024, 600, 23, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 0, 80, kCoveScene
};

bool Scene7120::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene7120::enter(RunawayEngine &vm, uint) const {
	switch (vm.flag(kCoveVisits)) {
	case 0:
		vm._npcFrame = 71;
		vm.movie(44);
		vm.effect(100);
		vm.animate(7, 12, 12);
		vm.reply(90, 2);
		vm.delay(500);
		vm.animate(7, 13, 61);
		vm.animate(7, 62, 92, true);
		vm.say(80, 3);
		vm.animate(9, 83, 86);
		vm.animate(9, 87, 100, true);
		vm.reply(90, 3);
		vm.animate(9, 101, 127, true);
		vm.reply(90, 4);
		vm.say(80, 4);
		for (uint i = 5; i <= 8; ++i) {
			vm.reply(90, i);
			vm.say(80, i);
		}
		break;
	case 1:
		vm.animate(21, 12, 12);
		vm.delay(500);
		vm.effect(101);
		vm.animate(21, 116, 141);
		vm.say(80, 10);
		vm.animate(11, 28, 35, true);
		vm.reply(90, 10);
		for (uint i = 11; i <= 12; ++i) {
			vm.say(80, i);
			vm.reply(90, i);
		}
		vm.animate(11, 34, 28);
		vm.delay(250);
		vm.animate(21, 153, 158);
		vm.changeFlag(kCoveVisits, 2);
		vm.goTo(7062);
		return;
	default:
		if (vm.flag(kCoveQuestion)) {
			vm._npcFrame = 128;
			vm.animate(7, 116, 130, true);
			vm.reply(90, 13 + 2 * vm.flag(kCoveQuestion));
			vm.reply(90, 14 + 2 * vm.flag(kCoveQuestion));
			for (uint i = 25; i <= 26; ++i) {
				vm.say(80, i);
				vm.reply(90, i);
			}
			vm.setFlag(kCoveQuestion, 0);
		} else {
			vm._npcFrame = 71;
			vm.animate(7, 13, 92);
			vm.say(80, 4);
			vm.animate(9, 83, 100);
			vm.animate(9, 101, 127, true);
			vm.reply(90, 30);
			vm.reply(90, 31);
		}
		break;
	}
	vm.converse();
}

void Scene7120::advance(RunawayEngine &vm) const {
	// Joshua turns from his patient to Brian, then returns to work.
	if (vm._animation == 9 || vm._animation == 11)
		return;
	if (vm.flag(kCoveVisits) == 1) {
		if (vm._npcFrame < 28) {
			vm._npcFrame = (vm._npcFrame + 1) % 28;
		} else {
			vm._npcFrame += vm._npcDirection;
			if (vm._npcFrame == 35 || vm._npcFrame == 45)
				vm._npcDirection = -vm._npcDirection;
		}
	} else if (vm._npcFrame >= 128) {
		if (vm._speechIndex >= 0 && vm._npcSpeaking)
			vm._npcFrame = 128;
		else
			vm._npcFrame = vm._npcFrame == 128 || vm._npcFrame == 153 ? 139 : vm._npcFrame + 1;
	}
}

void Scene7120::draw(RunawayEngine &vm) const {
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	const uint tick = vm._roomTime / 80;
	const bool operation = vm.flag(kCoveVisits) == 1;
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool throwing = anim == 19 || anim == 17;
	const uint opening = vm.flag(kCoveVisits) ? 0 : 39;
	vm.drawGraphic(5, tick < opening ? tick : 39 + vm.oscillatingFrame(tick - opening, 38));
	if (vm._animation == 7 || vm._animation == 17 || vm._animation == 21)
		vm.drawGraphic(vm._animation, frame);
	else if ((anim == 7 && (frame == 12 || frame == 109)) || (anim == 21 && frame == 12))
		vm.drawGraphic(anim, 12);
	else
		vm.drawGraphic(operation ? 21 : 7, (operation ? 142 : 93) + (vm._npcSpeaking ? 0 : mouth));
	vm.drawGraphic(3, vm.oscillatingFrame(tick, 24));
	if (vm.flag(kCoveVisits) >= 2)
		vm.drawGraphic(15, vm.flag(kGotProbes) || anim == 17 || (anim == 19 && frame >= 13) ? 2 : 1);
	if (throwing)
		vm.drawGraphic(19, anim == 19 ? frame : MIN<uint>(40, 24 + frame));
	else if (vm._animation == 9 || vm._animation == 11)
		vm.drawGraphic(vm._animation, frame);
	else if (operation)
		vm.drawGraphic(11, vm._npcFrame);
	else if (vm._npcSpeaking && vm._speechIndex >= 0)
		vm.drawGraphic(9, (vm._npcFrame == 71 ? 71 : 128) + mouth);
	else
		vm.drawGraphic(9, vm._npcFrame);
	if (operation)
		vm.drawGraphic(13, tick % 28);
}

void Scene7120::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{7, 19, 66, 1}, {7, 121, 66, 1}, {17, 10, 71, 1},
		{21, 124, 66, 1}, {21, 154, 67, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene7120::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 9) {
		vm._npcFrame = 128;
	} else if (vm._animation == 11) {
		vm._npcFrame = vm._animationLast == 35 ? 35 : 0;
		vm._npcDirection = 1;
	}
}

void Scene7120::beginDialogue(RunawayEngine &vm, uint) const {
	if (vm.flag(kCoveVisits) >= 2)
		vm.enableQuestion(vm.flag(kAskedDemon) ? 58 : 56);
	vm.enableQuestion(63, !vm.flag(kGotProbes));
}

void Scene7120::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	vm.reply(90, topic.answer);
	switch (topic.question) {
	case 41: case 50: case 53: {
		const byte question = topic.question == 41 ? 1 : topic.question == 50 ? 2 : 3;
		const byte bit = 1 << (question - 1);
		if (!(vm.flag(kCoveReplies) & bit)) {
			vm.reply(90, topic.question + 1);
			vm.animate(7, 104, 109, true);
			vm.reply(90, topic.question + 2);
			vm.setFlag(kCoveQuestion, question);
			vm.setFlag(kCoveReplies, vm.flag(kCoveReplies) | bit);
		}
		break;
	}
	case 44:
		vm.reply(90, 46);
		vm.say(80, 45);
		vm.reply(90, 45);
		break;
	case 56: case 58:
		vm.reply(90, 57);
		vm.setFlag(kAskedDemon);
		break;
	case 60:
		vm.reply(90, 61);
		vm.say(80, 61);
		break;
	case 63:
		vm.say(80, 64);
		vm.reply(90, 64);
		vm.say(80, 65);
		vm.reply(90, 65);
		vm.animate(19, 0, 23);
		vm.animate(17, 0, 22);
		vm.changeFlag(kGotProbes);
		break;
	default:
		break;
	}
	if (topic.next == 255) {
		leaveCove(vm, false);
	} else {
		vm._page = topic.next;
		vm.converse(255);
	}
}

void Scene7120::leaveCove(RunawayEngine &vm, bool cancelled) {
	if (cancelled)
		vm.animate(7, 104, 109);
	vm.changeFlag(kCoveVisits, vm.flag(kCoveVisits) ? 3 : 1);
	vm.goTo(7062);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
