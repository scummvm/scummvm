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

#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

// The red button is the last one that Liz has sewn on. The number of its floor is the other way round now: 73 is 37.
enum { kFilmSetButtonChunk = 3, kPianoRoomButtonChunk, kMachineHallButtonChunk, kRedButtonChunk, kNumberChunk };
enum { kRedButtonSpot = 1, kFilmSetSpot, kPianoRoomSpot, kMachineHallSpot };

enum { kRedFloor };

class Scene511 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
};

static const Scene511 kOtherElevatorPanelScene;

const Room kScene511 = {kOtherElevatorPanel, -1, {}, {}, nullptr, 0, nullptr, 0, kOtherElevatorPanelScene};

void Scene511::init(NextBigThingEngine &vm) const {
	uint floor = 0;
	while (floor < 2 && vm._state.flags[kHole501 + floor] != kThirdButton)
		++floor;
	vm._sceneValues[kRedFloor] = floor;
	// The names are in another order.
	vm._room.hotspots[kRedButtonSpot].name = floor + 1;
	vm._room.hotspots[kRedButtonSpot].nameVariant = floor;
	vm._room.hotspots[kFilmSetSpot].name = 4;
	vm._room.hotspots[kPianoRoomSpot].name = 2;
	vm._room.hotspots[kMachineHallSpot].name = 3;
}

void Scene511::enter(NextBigThingEngine &vm, uint, bool) const {
	if (!vm._state.flags[kVisitedRoom511]) {
		vm.say(0, 0);
		vm._state.flags[kVisitedRoom511] = 1;
	}
}

void Scene511::draw(NextBigThingEngine &vm) const {
	vm.drawAnimation(kNumberChunk + vm._sceneValues[kRedFloor], 0);
	if (vm._animation >= 0)
		vm.drawAnimation(vm._animation, vm._frame);
}

void Scene511::performAction(NextBigThingEngine &vm, byte spot, Verb, byte) const {
	switch (spot) {
	case kRedButtonSpot:
		vm.pressElevatorButton(kRedButtonChunk);
		vm.enter(kOtherJungle, 1);
		break;
	case kFilmSetSpot:
		vm.pressElevatorButton(kFilmSetButtonChunk);
		vm.enter(kOtherFilmSet, 1);
		break;
	case kPianoRoomSpot:
		vm.pressElevatorButton(kPianoRoomButtonChunk);
		vm.enter(kPianoRoom, 1);
		break;
	case kMachineHallSpot:
		vm.pressElevatorButton(kMachineHallButtonChunk);
		vm.enter(kMachineHall, 1);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
