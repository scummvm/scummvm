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

class Scene4170 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	SceneId speechRoom(const RunawayEngine &vm) const override { return kTank; }
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kPackedAnimation},
	{7, RoomGraphic::kPackedAnimation}, {8, RoomGraphic::kPackedAnimation}, {10, RoomGraphic::kPatch},
	{11, RoomGraphic::kPatch}, {12, RoomGraphic::kPackedAnimation}, {13, RoomGraphic::kPackedAnimation},
	{14, RoomGraphic::kPackedAnimation}, {16, RoomGraphic::kPackedAnimation}, {17, RoomGraphic::kPackedAnimation},
	{18, RoomGraphic::kPackedAnimation}, {21, RoomGraphic::kPackedAnimation}
};

static const Scene4170 kLaunchScene;

const Room kScene4170 = {
	kLaunch, 1560, 600, 22, {0, 0, 180, 0}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kLaunchScene
};

void Scene4170::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(552, 400);
	vm.background(15);
	vm.fadeRoom(500, true);
	vm.reply(50, 0, 48);
	vm.say(50, 1);
	vm.animate(16, 10, 29);
	vm.animate(16, 30, 84, true);
	vm.reply(50, 2, 48);
	vm.fadeRoom(500, false, true);
	vm.reply(50, 3, 48);
	vm.background(19);
	vm.fadeRoom(500, true);
	vm.say(51);
	vm.animate(18, 1, 8);
	vm.animate(18, 9, 44, true);
	vm.reply(51, 1, 48);
	vm.animate(18, 45, 64, true);
	vm.reply(51, 2, 48);
	vm.fadeRoom(500, false, true);
	vm.effect(99);
	vm.delay(1000);
	vm.effect(97);
	vm.say(51, 3);
	vm.setPosition(512, 400, 4);
	vm.background(20);
	vm.fadeRoom(500, true);
	vm.delay(2000);
	vm.say(57);
	vm.delay(2000);
	vm.reply(57, 1, 48);
	vm.animate(21, 11, 47);
	vm.animate(21, 15, 11);
	vm.say(57, 2);
	vm.fadeRoom(500, false);
	vm.background(0);
	vm.setPosition(1002, 471, 5);
	vm.animate(7, 0, 0, true);
	vm.fadeRoom(500, true);
	vm.animate(7, 1, 13);
	vm.reply(52, 0, 48);
	vm.say(52, 1);
	vm.approach(1002, 471, 1);
	vm.animate(8, 0, 9);
	vm.say(52, 2);
	vm.animate(8, 8, 8);
	vm.animate(8, 35, 41);
	vm.effect(118);
	vm.background(9);
	vm.setPosition(1002, 471, 1);
	vm.reply(52, 3, 30);
	vm.approach(1002, 471, 7);
	vm.animate(13, 13, 13);
	vm.reply(52, 4, 48);
	vm.animate(13, 24, 38);
	vm.animate(14, 0, 100);
	vm.movie(57);
	vm.setFlag(kSawToolbox);
	vm.goTo(4094);
}

void Scene4170::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	if (vm._backgroundChunk == 9)
		memset(params.light, 15, 3);
}

void Scene4170::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (vm._backgroundChunk == 20) {
		vm.drawGraphic(21, vm._animation ? frame : vm._npcSpeaking ? 0 : mouth);
		return;
	}
	vm.drawGraphic(vm._backgroundChunk == 9 ? 12 : 6, vm._roomTime / 40);
	if (vm._backgroundChunk == 15) {
		vm.drawGraphic(17, anim == 16 ? frame : vm._npcSpeaking ? mouth : 0);
		vm.drawGraphic(16, anim == 16 ? frame : vm._npcSpeaking ? 0 : mouth);
	} else if (vm._backgroundChunk == 19) {
		vm.drawGraphic(18, anim == 18 ? frame : 0);
	} else {
		const bool launched = vm._backgroundChunk == 9;
		const uint saturn = launched ? 13 : 7;
		uint pose = anim == saturn ? frame : anim == 14 ? 38 : 13;
		if (pose == 13 && vm._npcSpeaking && vm._speechColor == 48)
			pose += mouth;
		vm.drawGraphic(saturn, pose);
		if (launched)
			vm.drawGraphic(14, anim == 14 ? frame : 0);
		if (anim == 8)
			vm.drawGraphic(8, frame == 9 && !vm._npcSpeaking ? 9 + mouth : frame);
		else
			vm.drawBrian();
	}
	vm.drawGraphic(vm._backgroundChunk == 9 ? 10 : 4, 0, -vm._camera.x);
	vm.drawGraphic(vm._backgroundChunk == 9 ? 11 : 5, 0, 536 - vm._camera.x);
}

uint Scene4170::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 7 || vm._animation == 13 || vm._animation == 14 || vm._animation == 16 || vm._animation == 18)
		return 80;
	return kAnimationFrameTime;
}

void Scene4170::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{8, 6, 88, 1}, {8, 37, 89, 1}, {13, 34, 95, 1},
		{14, 12, 96, 1}, {14, 12, 100, 1},
		{14, 32, 101, 1}, {14, 36, 102, 1},
		{16, 28, 92, 1}, {21, 17, 93, 1}, {21, 46, 98, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene4170::actorHeight(const RunawayEngine &vm, Common::Point p) const {
	return vm.flag(kUpperWalkway) ? 171 : MIN(455, (int)(0.7265047f * p.y + 0.0844773f * p.x - 187.54277f));
}

} // End of namespace Runaway2
} // End of namespace Hollywood
