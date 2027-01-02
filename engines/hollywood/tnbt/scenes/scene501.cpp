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

// There are three buttons, and three holes for the ones that Liz has with her. Each hole has its own pictures for the button
// that she sews on, in three colors, and for the number of the floor.
enum { kFilmSetButtonChunk = 3, kStudioButtonChunk, kBathroomButtonChunk, kSewnButtonChunk, kNumberChunk = 9 };
enum { kFilmSetSpot = 1, kStudioSpot, kBathroomSpot, kHoleSpot };
enum { kHoleCount = 3 };

// The button that appears little by little.
enum { kNewButton, kTransparency };

static uint sewnButtonFrame(byte button) {
	return button == kFirstButton ? 7 : button == kSecondButton ? 0 : 14;
}

class Scene501 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void attachButton(NextBigThingEngine &vm, uint hole, byte button);
	static void sewButton(NextBigThingEngine &vm, uint hole, byte button);
	static void pressSewnButton(NextBigThingEngine &vm, uint hole);
};

static const Scene501 kElevatorPanelScene;

const Room kScene501 = {kElevatorPanel, -1, {}, {}, nullptr, 0, nullptr, 0, kElevatorPanelScene};

void Scene501::init(NextBigThingEngine &vm) const {
	for (uint i = 0; i < kHoleCount; ++i) {
		RoomInfo::Hotspot &hotspot = vm._room.hotspots[kHoleSpot + i];
		if (vm._state.flags[kHole501 + i]) {
			hotspot.itemApproaches.erase(kSewingKit);
			hotspot.itemApproaches.erase(kCactusButton);
		} else {
			// It is only a hole, without the name of a floor.
			hotspot.name = 0;
		}
	}
}

void Scene501::enter(NextBigThingEngine &vm, uint way, bool) const {
	byte *flags = vm._state.flags;
	if (way == 2) {
		// Liz has both halves of the last button.
		vm.playMovie("VE16");
		uint hole = 0;
		while (hole + 1 < kHoleCount && flags[kHole501 + hole])
			++hole;
		attachButton(vm, hole, kThirdButton);
		pressSewnButton(vm, hole);
	} else if (!flags[kVisitedRoom501]) {
		flags[kVisitedRoom501] = 1;
		vm.playMovie("VE01");
		for (uint i = 0; i < 3; ++i) {
			// Around the goals it is dark: the elevator comes with the next movie.
			vm._closeup.create(NextBigThingEngine::kWidth, NextBigThingEngine::kHeight, vm._screen.format);
			vm.showGoal(23 + i, TextStore::textId(kElevatorPanel, 0, 10 + i));
		}
		vm.playMovie("VE02");
	}
}

void Scene501::draw(NextBigThingEngine &vm) const {
	for (int i = 0; i < kHoleCount; ++i) {
		const byte button = vm._state.flags[kHole501 + i];
		if (!button)
			continue;
		const byte alpha = i == vm._sceneValues[kNewButton] ? 255 - vm._sceneValues[kTransparency] : 255;
		vm.drawAnimation(kNumberChunk + i, 0, alpha);
		vm.drawAnimation(kSewnButtonChunk + i, sewnButtonFrame(button), alpha);
	}
	if (vm._animation >= 0)
		vm.drawAnimation(vm._animation, vm._frame);
}

void Scene501::performAction(NextBigThingEngine &vm, byte spot, Verb, byte item) const {
	const int hole = spot - kHoleSpot;
	const bool empty = hole >= 0 && !vm._state.flags[kHole501 + hole];
	switch (item) {
	case kNoItem:
		if (empty) {
			vm.say(1, vm.nextLine(kUsedHole501, 4));
		} else if (hole >= 0) {
			pressSewnButton(vm, hole);
		} else {
			vm.pressElevatorButton(kFilmSetButtonChunk + spot - kFilmSetSpot);
			vm.enter(spot == kFilmSetSpot ? kFilmSet : spot == kStudioSpot ? kQueeniesStudio : kBathroom, 1);
		}
		break;
	case kFirstButton:
	case kSecondButton:
	case kThirdButton:
		if (!empty)
			vm.say(4, vm.nextLine(kUsedButtonWithFloor501, 2));
		else if (item == kThirdButton)
			vm.say(3, 0);
		else
			sewButton(vm, hole, item);
		break;
	case kSewingKit:
		vm.say(5, vm._state.flags[kSewnButtons501] < 2 ? 0 : 1);
		break;
	case kCactusButton:
		vm.say(6, 0);
		break;
	default:
		break;
	}
}

void Scene501::attachButton(NextBigThingEngine &vm, uint hole, byte button) {
	int &transparency = vm._sceneValues[kTransparency];
	vm.playEffect(66);
	vm._state.flags[kHole501 + hole] = button;
	vm._sceneValues[kNewButton] = hole;
	for (transparency = 230; vm.running() && transparency > 0; transparency -= 25)
		vm.wait(NextBigThingEngine::kFrameTime);
	transparency = 0;
}

void Scene501::sewButton(NextBigThingEngine &vm, uint hole, byte button) {
	byte *flags = vm._state.flags;
	if (!flags[kTookSewingKit505]) {
		vm.say(2, vm.nextLine(kTriedButtons501, 2));
		return;
	}
	const bool second = flags[kSewnButtons501];
	vm.removeItem(button);
	vm.say(2, second ? 4 : 2);
	attachButton(vm, hole, button);
	vm.say(2, second ? 5 : 3);
	flags[kFloor501 + hole] = ++flags[kSewnButtons501];
	pressSewnButton(vm, hole);
}

void Scene501::pressSewnButton(NextBigThingEngine &vm, uint hole) {
	const byte button = vm._state.flags[kHole501 + hole];
	vm.pressElevatorButton(kSewnButtonChunk + hole, sewnButtonFrame(button));
	// It does not matter which floor it is: the first button that she sews on takes her to the ballroom, the second one to
	// the crocodile, and the one in two halves to the jungle.
	vm.enter(button == kThirdButton ? kJungle : vm._state.flags[kFloor501 + hole] == 1 ? kBallroom : kCrocodile, 1);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
