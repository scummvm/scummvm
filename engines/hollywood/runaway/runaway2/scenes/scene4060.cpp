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

class Scene4060 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override { return 80; }
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kPatch},
	{15, RoomGraphic::kPatch}, {16, RoomGraphic::kPatch}
};

static const Scene4060 kFlashbackScene;

const Room kScene4060 = {
	kFlashback, 1024, 600, 17, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kFlashbackScene
};

void Scene4060::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(512, 400);
	vm.movie(56);
	vm.animate(12, 0, 19, true);
	vm.reply(70, 0, 29);
	vm.animate(12, 20, 52, true);
	vm.say(80);
	vm.animate(12, 0, 0);
	vm.reply(70, 1, 29);
	vm.animate(6, 1, 36);
	vm.animate(6, 37, 64, true);
	vm.reply(70, 2, 29);
	vm.animate(8, 73, 84, true);
	vm.say(80, 2);
	vm.animate(4, 0, 25);
	vm.animate(8, 43, 50);
	vm.reply(90, 3, 35);
	vm.say(80, 3);
	vm.animate(6, 65, 69);
	vm.animate(6, 70, 85, true);
	vm.reply(90, 4, 35);
	vm.animate(6, 86, 102);
	vm.say(80, 4);
	vm.animate(4, 50, 72, true);
	vm.reply(90, 5, 35);
	vm.animate(4, 26, 26);
	vm.say(80, 5);

	// The background animation runs independently of the rest of the dialogue.
	vm.animate(10, 0, 0);
	for (uint line = 6; line <= 8; line += 2) {
		vm.animate(6, 102, 85, true);
		vm.reply(90, line, 35);
		vm.animate(4, 37, 44, true);
		vm.reply(70, line, 29);
		vm.animate(4, 45, 49);
		vm.animate(6, 86, 102);
		if (line == 6)
			vm.say(80, 6);
		vm.reply(90, line + 1, 35);
		vm.say(80, line + 1);
	}
	vm.animate(6, 102, 85, true);
	vm.reply(90, 10, 35);
	vm.fadeRoom(500, false);
	vm.goTo(vm.flag(kMetRutger) ? 4114 : 4113);
}

void Scene4060::advance(RunawayEngine &vm) const {
	if ((vm._animation == 10 || vm._overlayFrame) && vm._overlayFrame < 340) {
		switch (++vm._overlayFrame) {
		case 1: vm._audio.playEffect(40); break;
		case 122: vm._audio.playEffect(44); break;
		case 230: vm._audio.playEffect(41); break;
		case 339:
			vm._audio.playEffect(43);
			vm._audio.playEffect(42);
			break;
		}
	}
}

void Scene4060::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	uint joshua = 0, rutger = vm._roomTime / 80 % 37, brian = 0;
	if (anim == 6 && frame <= 64) {
		joshua = frame;
	} else if (anim == 8 && frame >= 73) {
		rutger = frame;
	} else if (anim == 4 && frame <= 25) {
		// Rutger sits up while Brian runs in from the left.
		rutger = frame < 20 ? 85 + frame : 37 + frame - 20;
		brian = frame;
	} else if (anim && anim != 12) {
		rutger = anim == 8 ? frame : 50;
		if (rutger == 50 && vm._npcSpeaking && vm._speechColor == 35)
			rutger += mouth;
		brian = anim == 4 ? frame : 26;
		if (brian == 26 && !vm._npcSpeaking)
			brian += mouth;
		if (anim == 6)
			joshua = frame;
		else if (anim == 4 && frame >= 37 && frame <= 49)
			joshua = 85 + (vm._npcSpeaking && vm._speechColor == 29 ? mouth : 0);
		else if (anim != 8)
			joshua = 102;
	}
	vm.drawGraphic(6, joshua);
	vm.drawGraphic(8, rutger);
	vm.drawGraphic(4, brian);
	vm.drawGraphic(10, vm._overlayFrame);
	vm.drawGraphic(14);
	if (anim == 12)
		vm.drawGraphic(12, frame);
	vm.drawGraphic(15);
	vm.drawGraphic(16);
}

void Scene4060::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{4, 9, 0, 0, {1, 7, 13, 20}},
		{6, 9, 0, 100, {2, 6, 9, 12, 15, 19, 23, 26, 30, 33, 37, 40, 43, 47, 51, 54, 58, 62}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
