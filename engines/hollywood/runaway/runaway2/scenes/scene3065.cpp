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

class Scene3065 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	bool readyForAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override { return 80; }
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	SceneId speechRoom(const RunawayEngine &vm) const override { return kSurferCove; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	uint topicRow(const RunawayEngine &vm, const Topic &topic) const override { return 81; }
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;

private:
	static void returnLegToKai(RunawayEngine &vm);
};

namespace {

const Topic kTopics[] = {
	{0, 0, 0, 15, 15, true, true},
	{0, 1, 10, 16, 16, true, true},
	{0, 2, 10, 17, 17, false, true},
	{0, 3, 11, 18, 18, false, true},
	{0, 4, 0, 19, 19, false, true},
	{0, 5, 0, 21, 21, false, true},
	{0, 6, 0, 22, 22, false, true},
	{0, 7, 0, 26, 26, true, true},
	{0, 8, 255, 32, 32, true, false},
	{10, 0, 10, 40, 40, true, true},
	{10, 1, 10, 41, 41, true, true},
	{10, 2, 0, 43, 255, true, false},
	{11, 0, 11, 50, 50, true, true},
	{11, 1, 11, 51, 51, true, true},
	{11, 2, 11, 52, 52, true, true},
	{11, 3, 11, 53, 53, true, true},
	{11, 4, 0, 56, 56, true, false}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{3, RoomGraphic::kPatch}, {4, RoomGraphic::kPatch}, {5, RoomGraphic::kAnimation},
	{7, RoomGraphic::kAnimation}
};

static const Scene3065 kKaiTalkScene;

const Room kScene3065 = {
	kKaiTalk, 1024, 600, 9, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), -1, 80, kKaiTalkScene
};

bool Scene3065::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene3065::enter(RunawayEngine &vm, uint entry) const {
	vm.setFlag(kVisitedSurfers);
	vm._position = Common::Point(890, 469);
	vm._facing = 7;
	vm._npcFrame = 34;
	vm.animate(7, 1, 6);
	if (entry == 3066) {
		returnLegToKai(vm);
	} else if (entry == 3065) {
		vm.say(30, 1);
		vm.reply(30, 2, 33);
		vm.animate(7, 181, 201);
		for (uint i = 3; i <= 7; i += 2) {
			vm.say(30, i);
			vm.reply(30, i + 1, 33);
		}
		vm.reply(30, 9, 33);
		vm.animate(7, 213, 234);
		if (!vm.flag(kAskedHut))
			vm.changeFlag(kAskedHut);
		vm.goTo(3055);
	} else {
		if (!vm.flag(kMetKai)) {
			for (uint i = 0; i <= 6; ++i) {
				vm.say(81, i);
				vm.reply(91, i, 33);
			}
		} else {
			vm.say(81, 7);
			vm.reply(91, 7, 33);
		}
		vm.converse();
	}
}

void Scene3065::advance(RunawayEngine &vm) const {
	if (vm._npcFrame < 48)
		++vm._npcFrame;
	else
		vm._npcBlink = !vm._npcBlink && vm._animation != 5 && !(vm._animation == 7 && vm._animationFrame >= 213) && !vm.randomVariant(25);
}

void Scene3065::draw(RunawayEngine &vm) const {
	if (vm.flag(kTookRope))
		vm.drawGraphic(3);
	if (vm.flag(kTookTalc))
		vm.drawGraphic(4);
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (vm._animation == 5 || (vm._heldAnimation == 5 && vm._heldFrame == 106)) {
		const uint kai = vm._animation ? vm._animationFrame : vm._heldFrame;
		uint brian = vm._npcFrame == 65 ? 1 : 6;
		if (kai >= 81) // Both actors use the same frame numbers for the handover.
			brian = kai;
		else if (vm._animationLast == 34)
			brian = 6 - MIN<uint>(5, 48 - kai);
		vm.drawGraphic(5, kai);
		vm.drawGraphic(7, brian);
	} else {
		// Brian holds Aolani up while Kai explains where to find the hut.
		const bool showingParrot = vm._heldAnimation == 7 && vm._heldFrame == 201;
		const bool leaving = vm._animation == 7 && vm._animationFrame >= 213;
		const uint kai = leaving ? 48 - MIN<uint>(14, vm._animationFrame - 213) : vm._npcFrame;
		const uint brian = showingParrot ? 202 : kai == 170 ? 170 : kai == 65 ? 1 : 6;
		if (kai < 48 || leaving)
			vm.drawGraphic(5, kai);
		else
			vm.drawTalkingPose(5, kai, vm._speechColor == 33 ? mouth : 0, vm._npcBlink);
		vm.drawGraphic(7, vm._animation == 7 ? vm._animationFrame : brian + (!vm._npcSpeaking ? mouth : 0));
	}
}

bool Scene3065::readyForAnimation(RunawayEngine &vm) const {
	const RunawayEngine::Command &cmd = vm._commands.front();
	if (cmd.value == 5)
		return vm._npcFrame >= 48;
	return true;
}

void Scene3065::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{5, 8, 890, 469, {93, 143, 148, 166}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{5, 131, 220, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene3065::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 5) {
		switch (vm._animationLast) {
		case 65: vm._npcFrame = 65; break;
		case 59: vm._npcFrame = 48; break;
		case 169: vm._npcFrame = 170; break;
		}
	}
}

bool Scene3065::turnToSpeak(RunawayEngine &vm) const {
	const uint color = vm._commands.front().x;
	if (color == 33) {
		// Kai finishes turning to Brian even if the opening line was skipped.
		return vm._npcFrame >= 48;
	}
	return true;
}

void Scene3065::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(16, !vm.flag(kAskedKai));
	vm.enableQuestion(17, vm.flag(kAskedKai));
	vm.enableQuestion(18, !vm.flag(kAskedHut) && vm.flag(kAskedAboutKai));
	vm.enableQuestion(19, vm.flag(kAskedHut) && !vm.flag(kVisitedGraves));
	vm.enableQuestion(21, vm.flag(kAskedHut) && !vm.flag(kVisitedGraves));
	vm.enableQuestion(22, vm.flag(kVisitedGraves));
	vm.enableQuestion(26, !vm.flag(kKnifeRiding));
}

void Scene3065::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(81, topic.question);
	if (topic.answer != 255)
		vm.reply(91, topic.answer, 33);
	switch (topic.question) {
	case 16:
		vm.setFlag(kAskedKai);
		break;
	case 18:
		vm.setFlag(kAskedAboutGrandpa);
		break;
	case 19:
		vm.reply(91, 20, 33);
		break;
	case 22:
		vm.say(81, 23);
		vm.reply(91, 23, 33);
		vm.say(81, 24);
		vm.reply(91, 24, 33);
		if (vm.has(kBogusLeg)) {
			vm.say(81, 25);
			returnLegToKai(vm);
			vm._page = 255;
		}
		break;
	case 26:
		// Kai turns to Knife and Brian leans back during their exchange.
		vm.animate(5, 59, 65);
		vm.animate(7, 6, 1, true);
		vm.reply(91, 33, 33);
		for (uint i = 26; i < 30; ++i) {
			vm.reply(71, i, 31);
			vm.reply(91, i + 1, 33);
		}
		vm.reply(71, 30, 31);
		vm.animate(5, 65, 59);
		vm.animate(7, 1, 6, true);
		vm.reply(91, 31, 33);
		break;
	case 32:
		vm.animate(5, 48, 34);
		vm.changeFlag(kMetKai);
		vm.goTo(3055);
		break;
	case 41:
		if (!vm.has(kBogusLeg)) {
			vm.say(81, 42);
			vm.reply(91, 42, 33);
			vm.setFlag(kHeardAboutLeg);
		}
		break;
	case 53:
		vm.say(81, 54);
		vm.reply(91, 54, 33);
		vm.say(81, 55);
		vm.reply(91, 55, 33);
		break;
	default:
		break;
	}
}

void Scene3065::returnLegToKai(RunawayEngine &vm) {
	vm.say(22, 4);
	vm.animate(5, 81, 88);
	vm.animate(5, 89, 106, true);
	vm.reply(22, 5, 33);
	vm.animate(5, 107, 169, true);
	vm.say(22, 6);
	vm.reply(22, 7, 33);
	vm.say(22, 8);
	vm.reply(22, 9, 33);
	vm.say(22, 10);
	vm.queueTake(kBogusLeg);
	vm.goTo(3182);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
