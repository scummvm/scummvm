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

class Scene7039 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	SceneId speechRoom(const RunawayEngine &vm) const override { return kHummers; }
	byte replyColor(uint row) const override { return 18; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;

private:
	static void oConnorCues(RunawayEngine &vm, uint first, uint last);
};

namespace {

const Topic kTopics[] = {
	{0, 0, 0, 40, 40, true, true},
	{0, 1, 10, 41, 41, false, true},
	{0, 2, 0, 42, 42, false, true},
	{0, 3, 0, 43, 43, false, true},
	{0, 4, 11, 44, 44, true, true},
	{0, 5, 12, 45, 45, false, true},
	{0, 6, 0, 46, 46, true, true},
	{0, 7, 255, 47, 47, true, false},
	{10, 0, 10, 50, 50, true, true},
	{10, 1, 10, 51, 51, true, true},
	{10, 2, 10, 52, 52, true, true},
	{11, 0, 11, 60, 60, true, true},
	{11, 1, 11, 62, 62, true, true},
	{11, 2, 11, 65, 65, true, true},
	{11, 3, 11, 66, 66, true, true},
	{11, 4, 0, 67, 67, true, false},
	{12, 0, 12, 70, 70, true, true},
	{12, 1, 12, 71, 71, true, true},
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{3, RoomGraphic::kAnimation}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation}
};

static const Scene7039 kOConnorScene;

const Room kScene7039 = {
	kOConnor, 1024, 600, 9, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kOConnorScene
};

bool Scene7039::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene7039::enter(RunawayEngine &vm, uint entry) const {
	vm.setPosition(345, 440, 1);
	vm._npcFrame = entry == 7039 && !vm.flag(kMetOConnor) ? 126 : 0;
	if (entry == 7037) {
		vm.reply(23, 1);
		vm.say(23, 2);
		vm.animate(3, 75, 124);
		vm.goTo(7032);
	} else if (entry == 7038) {
		vm.reply(20, 4);
		vm.animate(5, 0, 72);
		vm.say(20, 5);
		vm.animate(5, 83, 110);
		vm.movie(43);
		vm.animate(5, 187, 189);
		vm.animate(5, 190, 241, true);
		vm.say(20, 7);
		vm.setPosition(345, 440, 1);
		for (uint i = 8; i <= 14; i += 2) {
			vm.say(20, i);
			vm.reply(20, i + 1);
		}
		vm.approach(335, 550, 4);
		vm.setFlag(kErasedMemory);
		vm.goTo(7034);
	} else {
		if (!vm.flag(kMetOConnor)) {
			vm.reply(90, 6);
			for (uint i = 7; i <= 9; ++i) {
				vm.say(80, i);
				if (i == 7)
					vm.delay(4000);
				vm.reply(90, i);
			}
		} else {
			vm.reply(90, 11);
		}
		vm.converse();
	}
}

void Scene7039::advance(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	if (anim == 3 || anim == 7 || vm._npcFrame == 124)
		return;

	const bool waiting = vm._speechIndex < 0 && !vm._commandDelay && !vm._commands.empty() && vm._commands.front().type == RunawayEngine::kReply;
	if (vm._npcFrame == 22) {
		// During the challenge and the neuralizer exchange both actors
		// leave together. Otherwise O'Connor can react to Brian's lines.
		if (vm._walk.active())
			vm._npcFrame = 75;
		else if (waiting || (vm._speechIndex >= 0 && vm._npcSpeaking))
			return;
		else if (!vm.randomVariant(5))
			vm._npcFrame = 33;
		else if (vm._dialogue && !vm.randomVariant(10))
			vm._npcFrame = 57;
	} else if (vm._npcFrame == 56 || vm._npcFrame == 74 || vm._npcFrame == 147) {
		vm._npcFrame = 22;
	} else if (vm._npcFrame == 64 && vm._npcHold && !waiting) {
		--vm._npcHold;
	} else {
		++vm._npcFrame;
		if (vm._npcFrame == 64 && !waiting)
			vm._npcHold = 5 + vm.randomVariant(20);
		oConnorCues(vm, vm._npcFrame, vm._npcFrame);
	}
}

void Scene7039::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light) {
		memset(params.light, 75, 3);
		params.shadowStrength = 70;
	}
}

int Scene7039::speechPose(uint animation, uint frame) const {
	if (animation == 5 && frame == 72)
		return frame;
	return -1;
}

void Scene7039::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (anim == 3) {
		vm.drawGraphic(3, frame);
		if (frame >= 149)
			vm.drawGraphic(7, 0);
		else
			vm.drawBrian();
		return;
	}
	if (anim == 7) {
		// Brian takes the envelope at 60 ms per frame, O'Connor at 80 ms.
		vm.drawGraphic(3, MIN<uint>(158, 154 + frame * 60 / 80));
	} else {
		const uint mouth = vm._speechIndex >= 0 && vm._npcSpeaking ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
		vm.drawGraphic(3, vm._npcFrame == 22 ? 22 + mouth : vm._npcFrame);
	}
	vm.drawActor();
}

uint Scene7039::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 3)
		return 80;
	return kAnimationFrameTime;
}

void Scene7039::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{5, 38, 93, 1}, {5, 87, 86, 1}, {5, 100, 87, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);

	if (vm._animation == 3)
		oConnorCues(vm, first, last);
}

void Scene7039::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 3 && vm._animationLast == 124)
		vm._npcFrame = 124;
}

bool Scene7039::turnToSpeak(RunawayEngine &vm) const {
	vm._npcHold = 0;
	return vm._npcFrame == 22;
}

int Scene7039::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 270 + (p.y - 440) * 75 / 110;
}

void Scene7039::beginDialogue(RunawayEngine &vm, uint) const {
	const bool met = vm.flag(kMetOConnor);
	vm.enableQuestion(40, !vm.flag(kChallenged));
	vm.enableQuestion(41, vm.flag(kErasedMemory));
	vm.enableQuestion(42, met && !vm.flag(kChallenged));
	vm.enableQuestion(43, vm.flag(kErasedMemory));
	vm.enableQuestion(44, !vm.flag(kChallenged) || vm.flag(kErasedMemory));
	vm.enableQuestion(45, vm.flag(kChallenged) && !vm.flag(kErasedMemory));
	vm.enableQuestion(46, !vm.flag(kChallenged) || vm.flag(kErasedMemory));
}

void Scene7039::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	if (topic.question == 47 && !vm.flag(kMetOConnor)) {
		vm.say(80, 20);
		vm.reply(90, 20);
		vm.reply(90, 28);
		vm.say(80, 21);
		vm.reply(90, 21);
		vm.animate(3, 149, 153);
		vm.animate(7, 0, 11);
		vm.receive(kEnvelope, 80, 22);
		vm.setPosition(345, 440, 1);
		for (uint i = 23; i <= 27; ++i) {
			vm.say(80, i);
			vm.reply(90, i);
		}
		vm.animate(3, 75, 124);
		vm.setFlag(kMetOConnor);
		vm.goTo(7032);
		return;
	}
	vm.say(80, topic.question);
	vm.reply(90, topic.answer);
	switch (topic.question) {
	case 52: case 62:
		for (uint i = topic.question + 1; i <= topic.question + 2U; ++i) {
			vm.say(80, i);
			vm.reply(90, i);
		}
		break;
	case 60:
		vm.say(80, 61);
		vm.setFlag(kAskedCIA);
		break;
	case 71:
		vm.delay(3000);
		vm.reply(90, 72);
		break;
	default:
		break;
	}
	if (topic.next != 255) {
		vm._page = topic.next;
		vm.converse(255);
	} else if (vm.has(kNeuralizer) && !vm.flag(kChallenged)) {
		vm.reply(90, 30);
		vm.say(80, 30);
		vm.reply(90, 31);
		vm.say(80, 31);
		vm.reply(90, 32);
		if (vm.flag(kAskedCIA))
			vm.reply(90, 33);
		vm.say(80, 33);
		vm.reply(90, 34);
		vm.say(80, 34);
		vm.reply(90, 35);
		vm.approach(335, 550, 4);
		vm.setFlag(kChallenged);
		vm.goTo(7033);
	} else {
		vm.animate(3, 75, 124);
		vm.goTo(7032);
	}
}

void Scene7039::oConnorCues(RunawayEngine &vm, uint first, uint last) {
	static const byte steps[] = {3, 4, 13, 82, 129, 130, 139};
	for (byte frame : steps) {
		if (first <= frame && frame <= last)
			vm._audio.playFootstepSample(vm.randomVariant(4), 345, 440);
	}
	if ((first <= 92 && last >= 92) || (first <= 101 && last >= 101))
		vm._audio.playEffect(80 + vm.randomVariant(2));
}

} // End of namespace Runaway2
} // End of namespace Hollywood
