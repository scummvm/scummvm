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

#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene4160 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void draw(RunawayEngine &vm) const override {}
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation},
	{16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation}, {20, RoomGraphic::kAnimation}
};

static const Scene4160 kDiveScene;

const Room kScene4160 = {
	kDive, 1024, 600, 22, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kDiveScene
};

void Scene4160::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(512, 400);
	vm.movie(entry);
	switch (entry) {
	case 4161: vm.goTo(4095); break;
	case 4162: case 4163: vm.goTo(4096); break;
	case 4164: vm.goTo(4097); break;
	case 4165: vm.goTo(4098); break;
	case 4166: vm.goTo(4099); break;
	case 4167: vm.goTo(5000); break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
