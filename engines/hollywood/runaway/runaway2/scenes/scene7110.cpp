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

class Scene7110 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override { return 80; }
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}
};

static const Scene7110 kMonitorScene;

const Room kScene7110 = {
	kMonitor, 1224, 600, 14, {100, 0, 100, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kMonitorScene
};

void Scene7110::enter(RunawayEngine &vm, uint) const {
	vm.setPosition(612, 400, 1);
	vm.animate(10, 46, 73);
	vm.reply(0, 0, 42);
	vm.reply(0, 1, 24);
	vm.reply(0, 2, 42);
	vm.animate(10, 84, 184, true);
	vm.reply(0, 8, 22);
	vm.reply(0, 4, 24);
	vm.animate(10, 185, 196);
	vm.reply(0, 5, 42);
	vm.animate(10, 172, 184);
	vm.reply(0, 6, 24);
	vm.animate(10, 185, 196);
	vm.reply(0, 7, 42);
	vm.animate(10, 207, 228);
	vm.goTo(7024);
}

void Scene7110::advance(RunawayEngine &vm) const {
	// The monitor shows one of four sequences, each returning to frame 1.
	if (!vm._npcFrame) {
		static const byte starts[] = {1, 64, 89, 141, 141, 141};
		vm._npcFrame = starts[vm.randomVariant(ARRAYSIZE(starts))];
	} else if (vm._npcFrame == 62 || vm._npcFrame == 88 || vm._npcFrame == 140 || vm._npcFrame == 165) {
		vm._npcFrame = 0;
	} else {
		++vm._npcFrame;
	}
	if ((vm._npcFrame == 6 || vm._npcFrame == 19 || vm._npcFrame == 58 || vm._npcFrame == 110) &&
			vm._backgroundLine < 0 && vm._speechIndex < 0 && !vm.randomVariant(2)) {
		// The monitor shows Aolani. The script requests her remarks in this
		// room, but the French release only has them in the beach bar.
		const uint line = 9120 + 10 * vm.randomVariant(7);
		const bool useBar = vm._restoredContent && vm._audio.findLine(71100000 + line) < 0;
		vm.startBackgroundDialogue((useBar ? 30300000 : 71100000) + line, 1);
	}
	vm._npcBlink = !vm._animation && vm._heldFrame == 73 && !vm._npcBlink && !vm.randomVariant(15);
}

void Scene7110::draw(RunawayEngine &vm) const {
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 && !vm._animation ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	vm.drawGraphic(6, vm._roomTime / 60);
	vm.drawGraphic(8, vm._npcFrame ? vm._npcFrame : 1);
	vm.drawGraphic(4, vm._roomTime / 40);
	vm.drawGraphic(10, frame + (vm._speechColor == 24 && frame != 184 ? mouth : 0));
	if (vm._npcBlink && frame == 73)
		vm.drawGraphic(10, 82);
	vm.drawGraphic(12, frame + (vm._speechColor == 42 ? mouth : 0));
}

int Scene7110::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, 415 + (p.y - 510) * 40 / 43);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
