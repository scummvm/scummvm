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

class Scene2200 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void draw(RunawayEngine &vm) const override;
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}
};

static const Scene2200 kGhostTownScene;

const Room kScene2200 = {
	kGhostTown, 1024, 600, 8, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kGhostTownScene
};

void Scene2200::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(605, 590);
	vm._facing = 1;
	vm.movie(64);
	vm.animate(4, 0, 7);
	vm.reply(0, 5, 30);
	vm.animate(6, 0, 11);
	vm.reply(0, 6, 48);
	vm.animate(6, 22, 27, true);
	vm.reply(0, 7, 35);
	vm.animate(4, 22, 18);
	vm.animate(4, 7, 7);
	vm.reply(0, 8, 30);
	vm.reply(0, 9, 48);
	vm.delay(300);
	vm.animate(4, 18, 22, true);
	vm.reply(0, 10, 35);
	vm.goTo(4000);
}

void Scene2200::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (anim == 6 && frame >= 22) {
		vm.drawGraphic(4, MIN<uint>(22, frame - 4));
		vm.drawGraphic(6, frame);
	} else {
		vm.drawGraphic(4, (anim == 4 ? frame : 7) + (vm._speechColor == 30 ? mouth : 0));
		vm.drawGraphic(6, (anim == 6 ? frame : 0) + (vm._speechColor == 48 ? mouth : 0));
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
