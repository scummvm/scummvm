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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene2120 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm, uint chunk) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte) const override { return kGo; }
	Verb nextVerb(const RunawayEngine &, byte, Verb) const override { return kGo; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 0 : spot == 2 ? 4 : spot == 3 ? 6 : 2; }
};

static const Scene2120 kDuctsScene;

const Room kScene2120 = {kDucts, 1280, 720, 11, "RESOURCE.B12", 0, 4, 0, kDuctsScene};

uint Scene2120::backgroundChunk(const RunawayEngine &vm, uint) const {
	return vm._state.flags[kDuctEntrance];
}

void Scene2120::enter(RunawayEngine &vm, uint entrance) const {
	vm._state.flags[kDuctEntrance] = entrance;
	vm.enter(kDucts, Common::Point(), 0);
	if (!vm._state.flags[kSeenDucts]) {
		vm.say(0, 10);
		for (uint i = 0; i < 3; ++i) {
			vm._npcFrame = i + 1;
			vm.animate(7 + i, 0, 5, -1, vm.lineId(0, 11 + i));
		}
		vm.say(0, 14);
		vm._state.flags[kSeenDucts] = 1;
		vm._npcFrame = 0;
	}
}

void Scene2120::draw(RunawayEngine &vm) const {
	for (uint i = 1; i <= 4; ++i) {
		if (!vm._state.flags[kSeenDucts] && i > vm._npcFrame)
			break;
		if (i == 4 && !vm._state.flags[kFoundTreatment])
			break;
		const uint frame = vm._animation == (int)i + 6 ? vm._frame : (!vm._inventory && vm._spot == i ? 5 : 0);
		vm.drawAnimation(6 + i, frame);
	}
}

byte Scene2120::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot > 4)
		return spot == vm._spot + 4 ? vm._spot : 0;
	if (spot == 4 && !vm._state.flags[kFoundTreatment])
		return 0;
	return spot;
}

void Scene2120::performAction(RunawayEngine &vm, byte spot, Verb, byte item) const {
	if (item) { // Use an item in the ventilation ducts.
		vm.refuse();
		return;
	}
	switch (spot) {
	case 1: // Follow the duct to the casino.
		vm.enter(kCasino, Common::Point(363, 544), 4);
		vm.animate(14);
		break;
	case 2: // Follow the duct to the incinerator.
		vm.enter(kIncinerator, kFromDucts);
		break;
	case 3: { // Try to reach Bennett's office or drop into the treatment room.
		// The first shortcut to Bennett drops Brian into the morgue.
		byte &visits = vm._state.flags[kFoundTreatment];
		if (!visits) {
			vm.say(3, 0);
			visits = 1;
			vm.enter(kTreatment, kFirstTreatment);
		} else {
			if (visits == 1) {
				vm.say(3, 20);
				visits = 2;
			}
			vm.enter(kOffice);
		}
		break;
	}
	case 4: // Follow the morgue duct to the treatment room.
		vm.enter(kTreatment);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
