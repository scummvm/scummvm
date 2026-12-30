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

class Scene3060 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override { return 80; }
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override { return 365; }
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	SceneId speechRoom(const RunawayEngine &vm) const override { return kSurferCove; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
};

namespace {

const Topic kTopics[] = {
	{0, 0, 0, 15, 15, true, true},
	{0, 1, 10, 17, 17, true, true},
	{0, 2, 0, 18, 18, true, true},
	{0, 3, 0, 19, 19, false, true},
	{0, 4, 0, 20, 20, false, true},
	{0, 5, 11, 22, 22, true, true},
	{0, 6, 255, 23, 23, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 20, 31, 31, true, true},
	{10, 2, 10, 32, 32, false, true},
	{10, 3, 0, 34, 34, true, false},
	{11, 0, 11, 40, 40, true, true},
	{11, 1, 11, 41, 41, true, true},
	{11, 2, 11, 42, 42, true, true},
	{11, 3, 11, 43, 43, true, true},
	{11, 4, 0, 44, 44, true, false},
	{20, 0, 20, 50, 50, true, true},
	{20, 1, 20, 53, 53, true, true},
	{20, 2, 20, 55, 55, true, true},
	{20, 3, 10, 56, 56, true, false}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{3, RoomGraphic::kPatch}, {4, RoomGraphic::kPatch}, {5, RoomGraphic::kAnimation},
	{7, RoomGraphic::kAnimation}
};

static const Scene3060 kKnifeTalkScene;

const Room kScene3060 = {
	kKnifeTalk, 1024, 600, 9, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 0, 80, kKnifeTalkScene
};

bool Scene3060::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene3060::enter(RunawayEngine &vm, uint) const {
	vm.setFlag(kVisitedSurfers);
	vm._position = Common::Point(283, 490);
	vm._facing = 1;
	vm.animate(7, 0, 11);
	if (vm.flag(kMetKnife)) {
		vm.reply(90, 10, 31);
	} else {
		vm.reply(90, 0, 31);
		for (uint i = 1; i <= 9; ++i) {
			vm.say(80, i);
			if (i == 3)
				vm.reply(70, 3, 33);
			vm.reply(90, i, 31);
		}
	}
	vm.converse();
}

void Scene3060::advance(RunawayEngine &vm) const {
	vm._npcBlink = !vm._animation && !vm._npcBlink && !vm.randomVariant(25);
}

void Scene3060::draw(RunawayEngine &vm) const {
	if (vm.flag(kTookRope))
		vm.drawGraphic(3);
	if (vm.flag(kTookTalc))
		vm.drawGraphic(4);
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	vm.drawGraphic(5);
	if (vm._animation == 7)
		vm.drawGraphic(7, vm._animationFrame);
	else
		vm.drawTalkingPose(7, 11, vm._speechColor == 31 ? mouth : 0, vm._npcBlink);
	vm.drawBrian();
}

void Scene3060::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(19, vm.flag(kAskedMotorboat) && !vm.flag(kHeardBroncoTrick));
	vm.enableQuestion(20, vm.flag(kKnowsTrap));
	vm.enableQuestion(32, vm.flag(kVisitedBoat));
}

void Scene3060::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	const bool repeat = topic.question == 15 && vm.flag(kAskedKnife) && vm.randomVariant(4);
	vm.reply(90, repeat ? 16 : topic.answer, 31);
	switch (topic.question) {
	case 15:
		vm.setFlag(kAskedKnife);
		break;
	case 20:
		if (vm.flag(kBroncoFixed)) {
			vm.say(80, 57);
			vm._page = 255;
			vm.goTo(3103);
			return;
		}
		vm.say(80, 21);
		vm.reply(90, 21, 31);
		break;
	case 32: case 53:
		vm.say(80, topic.question + 1);
		vm.reply(90, topic.answer + 1, 31);
		break;
	case 50:
		vm.setFlag(kAskedMotorboat);
		if (vm.flag(kHeardBroncoTrick) && !vm.flag(kKnowsTrap)) {
			vm.say(80, 51);
			vm.reply(90, 51, 31);
			vm._page = 255;
		}
		break;
	default:
		break;
	}
	if (vm._page == 255) {
		if (!vm.flag(kMetKnife))
			vm.reply(90, 24, 31);
		vm.animate(7, 22, 33);
		vm.changeFlag(kMetKnife);
		vm.goTo(3054);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
