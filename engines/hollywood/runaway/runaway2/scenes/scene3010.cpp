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

#include "hollywood/runaway/runaway2/cutscene.h"

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

class Scene3010 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
};

namespace {

const Topic kTopics[] = {
	{0, 0, 10, 11, 11, true, true},
	{0, 1, 11, 13, 13, true, true},
	{0, 2, 12, 15, 15, true, true},
	{0, 3, 13, 17, 17, false, true},
	{0, 4, 14, 19, 19, false, true},
	{0, 5, 15, 21, 21, false, true},
	{0, 6, 255, 23, 23, true, false},
	{0, 7, 255, 27, 27, false, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 10, 31, 31, true, true},
	{10, 2, 10, 32, 32, true, true},
	{10, 3, 10, 33, 33, true, true},
	{10, 4, 0, 34, 34, true, false},
	{11, 0, 11, 40, 40, true, true},
	{11, 1, 20, 41, 41, true, true},
	{11, 2, 11, 42, 42, true, true},
	{11, 3, 0, 43, 43, true, false},
	{12, 0, 12, 45, 45, true, true},
	{12, 1, 12, 46, 46, true, true},
	{12, 2, 21, 47, 47, true, true},
	{12, 3, 0, 48, 255, true, false},
	{13, 0, 13, 50, 50, true, true},
	{13, 1, 13, 51, 51, true, true},
	{13, 2, 13, 52, 52, true, true},
	{13, 3, 13, 53, 53, true, true},
	{13, 4, 0, 55, 255, true, false},
	{14, 0, 14, 60, 60, true, true},
	{14, 1, 22, 61, 61, true, true},
	{14, 2, 14, 62, 62, true, true},
	{14, 3, 0, 63, 63, true, false},
	{15, 0, 23, 65, 65, true, true},
	{15, 1, 15, 67, 67, true, true},
	{15, 2, 0, 68, 68, true, false},
	{20, 0, 20, 70, 70, true, true},
	{20, 1, 20, 71, 71, true, true},
	{20, 2, 20, 72, 72, true, true},
	{20, 3, 20, 73, 73, true, true},
	{20, 4, 11, 74, 255, true, false},
	{21, 0, 21, 80, 80, true, true},
	{21, 1, 21, 81, 81, true, true},
	{21, 2, 21, 82, 82, true, true},
	{21, 3, 12, 83, 83, true, false},
	{22, 0, 22, 85, 85, true, true},
	{22, 1, 22, 88, 88, true, true},
	{22, 2, 14, 89, 89, true, false},
	{23, 0, 23, 90, 90, true, true},
	{23, 1, 23, 91, 91, true, true},
	{23, 2, 0, 92, 92, true, false}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kPatch}, {8, RoomGraphic::kAnimation}
};

static const Scene3010 kColonelScene;

const Room kScene3010 = {
	kColonel, 1024, 600, 10, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kColonelScene
};

void Scene3010::enter(RunawayEngine &vm, uint) const {
	vm._npcFrame = 20;
	vm._position = Common::Point(550, 370);
	vm._facing = 4;
	vm.approach(640, 500, 4);
	if (!vm.flag(kMetColonel)) {
		vm.reply(90, 0, 36);
		for (uint i = 0; i < 4; ++i) {
			vm.say(80, i);
			vm.reply(90, i + 1, 36);
		}
		vm.animate(5, 19, 0);
		vm.say(80, 4);
		vm.reply(90, 5, 36);
		vm.reply(90, 6, 36);
	} else {
		const uint greeting = 7 + 2 * vm.randomVariant(2);
		vm.reply(90, greeting, 36);
		vm.animate(5, 19, 0);
		vm.reply(90, greeting + 1, 36);
	}
	vm.converse();
}

void Scene3010::advance(RunawayEngine &vm) const {
	if (vm._animation == 5)
		vm._npcFrame = vm._animationLast;
}

void Scene3010::draw(RunawayEngine &vm) const {
	vm.drawGraphic(8, vm._roomTime / 60);
	if (vm._position.y >= 450)
		vm.drawGraphic(7);
	if (vm._position != Common::Point(438, 513))
		vm.drawBrian();
	if (vm._position.y < 450)
		vm.drawGraphic(7);
	vm.drawGraphic(4);
	const bool talking = vm._npcSpeaking && vm._speechIndex >= 0 && vm._speechColor == 36;
	const uint mouth = talking && vm._npcFrame == 20 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	vm.drawGraphic(5, vm._animation == 5 ? vm._animationFrame : vm._npcFrame + mouth);
}

int Scene3010::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 265 + (p.y - 370) * 150 / 130;
}

void Scene3010::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(15, vm.flag(kAskedGina) < 2);
	vm.enableQuestion(17, vm.flag(kAskedGina) == 2);
	vm.enableQuestion(19, vm.flag(kMetLokelani));
	vm.enableQuestion(21, vm.has(kPignonPhoto));
	vm.enableQuestion(23, !vm.flag(kMetColonel));
	vm.enableQuestion(27, vm.flag(kMetColonel));
}

void Scene3010::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	if (topic.page >= 10 && topic.page < 20 && topic.answer != 255)
		vm.movie(9000 + topic.answer);
	else if (topic.answer != 255)
		vm.reply(90, topic.answer, 36);
	if (topic.page == 0 && topic.slot < 6) {
		vm.movie(9000 + topic.answer + 1);
		if (topic.question == 15)
			vm.setFlag(kAskedGina, MIN<int>(2, vm.flag(kAskedGina) + 1));
	}
	switch (topic.question) {
	case 53:
		vm.say(80, 54);
		break;
	case 65:
		vm.say(80, 66);
		vm.reply(90, 66, 36);
		break;
	case 85:
		vm.reply(90, 86, 36);
		vm.reply(90, 87, 36);
		break;
	case 23:
		if (!vm._npcFrame)
			vm.animate(5, 1, 20);
		vm.say(80, 24);
		vm.reply(90, 24, 36);
		vm.animate(5, 30, 67, true);
		vm.reply(70, 24, 37);
		vm.reply(90, 25, 36);
		vm.movie(9026);
		break;
	case 27:
		vm.movie(9028 + vm.randomVariant(2));
		break;
	default:
		break;
	}
	if (vm._page == 255) {
		vm.approach(550, 370, 0);
		if (!vm.flag(kMetColonel)) {
			vm.setPosition(438, 513, 4);
			vm.movie(9095);
			vm.animate(5, 67, 30);
			vm.animate(5, 19, 0);
			vm.movie(9096);
		}
		vm.goTo(3022);
	}
}

#ifdef USE_BINK
bool RunawayEngine::Cutscene::colonelReply(uint line) {
	_scene = kColonel;
	_effectsBank = "RESOURCE.S02";
	if (!openColonelMovie())
		return false;
	if (line >= 9012 && line <= 9022) {
		const uint start = 11 + _vm.randomVariant(6);
		_vm._npcFrame = 20;
		if (!play(2 * start, 39))
			return false;
	} else if (line == 9028 || line == 9029) {
		_vm._npcFrame = 67;
		if (!play(79, 151))
			return false;
	}
	if (_vm._npcFrame == 67)
		return closeUp(151, line, 2);
	return _vm._npcFrame == 20 ? closeUp(39, line, 1) : closeUp(78, line, 0);
}
#endif

} // End of namespace Runaway2
} // End of namespace Hollywood
