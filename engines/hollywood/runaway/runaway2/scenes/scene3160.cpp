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

class Scene3160 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void draw(RunawayEngine &vm) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BEACH", {0, 0}, {0, 0}, 301, 301, 0, -1, 4, 4, nullptr},
	{"MILITARY CAMP", {0, 0}, {0, 0}, 302, 302, 0, -1, 4, 4, nullptr},
	{"SURFER COVE", {0, 0}, {0, 0}, 303, 303, 0, -1, 4, 4, nullptr},
	{"RITUAL HUT", {0, 0}, {0, 0}, 304, 304, 0, -1, 4, 4, nullptr},
	{"CRASHED HYDRO-PLANE", {0, 0}, {0, 0}, 305, 305, 0, -1, 4, 4, nullptr}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{3, RoomGraphic::kPatch}, {4, RoomGraphic::kPatch}
};

static const Scene3160 kIslandMapScene;

const Room kScene3160 = {
	kIslandMap, 1024, 600, 5, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), nullptr, 0, nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), -1, 60, kIslandMapScene
};

bool Scene3160::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene3160::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(512, 300);
	vm.setFlag(kBeachEvents, vm.flag(kBeachEvents) & ~kTriedHydroplane);
	if (entry == 3161) {
		vm.sayGlobal(172, 3);
		vm.goTo(3200);
	} else if (vm.flag(kAskedSurfers) && !vm.flag(kVisitedSurfers)) {
		vm.say(0);
		vm.goTo(3051);
	}
}

void Scene3160::draw(RunawayEngine &vm) const {
	for (byte id = 3; id <= 4; ++id) {
		if (resolveHotspot(vm, id))
			vm.drawGraphic(id);
	}
}

byte Scene3160::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if ((id == 3 && !vm.flag(kVisitedSurfers)) || (id == 4 && !vm.flag(kVisitedGraves)))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene3160::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Travel to the beach.
		vm.goTo(3150);
		break;
	case 302: // Travel to the military camp.
		vm.goTo(3021);
		break;
	case 303: // Travel to the surfer cove.
		vm.goTo(3051);
		break;
	case 304: // Travel to the ritual hut.
		vm.goTo(3200);
		break;
	case 305: { // Select the crashed hydroplane.
		const byte events = vm.flag(kBeachEvents);
		if (!(events & kTriedHydroplane)) {
			vm.say(5);
			vm.delay(300);
			vm.say(5, 1);
			vm.setFlag(kBeachEvents, events | kTriedHydroplane);
			break;
		}
		const uint pick = vm.randomVariant(10);
		if (pick < 4)
			vm.sayGlobal(pick < 2 ? 4 : 11);
		else if (pick < 8)
			vm.say(5, pick < 6 ? 0 : pick - 5);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	}
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
