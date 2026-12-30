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

class Scene4150 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void draw(RunawayEngine &vm) const override {}
};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}
};

static const Scene4150 kInterviewScene;

const Room kScene4150 = {
	kInterview, 1024, 600, 8, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kInterviewScene
};

void Scene4150::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(512, 400);
	vm.movie(33);
	vm.goTo(4093);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
