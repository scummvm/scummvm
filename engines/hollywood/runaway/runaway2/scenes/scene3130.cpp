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

class Scene3130 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"SURFER COVE", {1070, 440}, {850, 580}, 301, 302, 0, 3, 4, 4, "RETURN TO THE COVE"},
	{"MOTORBOAT", {910, 357}, {859, 324}, 303, 304, 0, 0, 1, 2, "JUMP INTO THE MOTORBOAT"},
	{"TOOL BOX", {910, 357}, {927, 325}, 305, 306, 0, 0, 1, 2, nullptr},
	{"OPEN SEA", {0, 0}, {151, 142}, 307, 308, 0, 0, 1, 4, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 2, 309, "PUT LITTLE DEMON IN THE MOTORBOAT"}, // Put Little Demon in the motorboat.
	{kSteelCable, 2, 310, "TIE UP THE MOTORBOAT"}, // Tie up the motorboat with the steel cable.
	{kBeerBottle, 2, 311, "CHRISTEN THE MOTORBOAT"}, // Christen the motorboat with the beer bottle.
	{kRope, 2, 310, "TIE UP THE MOTORBOAT"}, // Tie up the motorboat with the rope.
	{kToolBox, 2, 312, "FIX THE MOTORBOAT"} // Fix the motorboat with the toolbox.
};

const Response kResponses[] = {
	{310, 10}, // Tie up the motorboat.
	{311, 11}, // Christen the motorboat with the beer bottle.
	{312, 12} // Fix the motorboat with the toolbox.
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kPatch}
};

static const Scene3130 kMotorboatScene;

const Room kScene3130 = {
	kMotorboat, 1124, 600, 13, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kMotorboatScene
};

void Scene3130::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(1070, 440);
	vm._facing = 7;
	vm.setFlag(kVisitedBoat);
	vm.animate(6, 0, 83);
	vm.setPosition(1070, 440, 7);
	vm.approach(961, 392, 7);
}

void Scene3130::draw(RunawayEngine &vm) const {
	vm.drawGraphic(10, vm._roomTime / 60);
	if (!vm.flag(kTookToolBox))
		vm.drawGraphic(12);
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	if (bank == 6 || bank == 8)
		vm.drawGraphic(bank, vm._animation ? vm._animationFrame : vm._heldFrame);
	else
		vm.drawBrian();
	vm.drawGraphic(4);
	vm.drawGraphic(5);
}

void Scene3130::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{6, 1, 870, 530, {12, 17, 22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 73, 77, 82}},
		{8, 1, 870, 530, {14, 20, 27, 33, 37, 43, 48, 52, 57, 63, 67, 72, 77, 82, 87}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

int Scene3130::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 160 + (p.y - 350) * 14 / 55;
}

byte Scene3130::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 5)
		return vm.flag(kTookToolBox) ? 2 : 3;
	if (id == 3 && vm.flag(kTookToolBox))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene3130::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && id == 1)
		return "LOOK TOWARDS THE COVE";
	if (id == 4) {
		if (vm.flag(kSawOpenSea))
			return use ? "SET OFF INTO THE OPEN SEA" : "LOOK TOWARDS THE OPEN SEA";
		return use ? "LOOK TOWARDS THE GAP IN THE ROCK" : "LOOK AT THE GAP IN THE ROCK";
	}
	return nullptr;
}

bool Scene3130::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look towards the cove.
		vm.say(1, vm.randomVariant(2));
		break;
	case 302: // Return to the cove.
		vm.approach(1070, 440, 3);
		vm.animate(8, 0, 90);
		vm.goTo(3052);
		break;
	case 303: // Look at the motorboat.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Jump into the motorboat.
		vm.say(4, vm.flag(kKnifeRiding) ? 2 : vm.randomVariant(2));
		break;
	case 305: // Look at the toolbox.
		vm.say(5);
		vm.setFlag(kSawToolBox);
		break;
	case 306: // Take the toolbox.
		if (!vm.flag(kSawToolBox))
			vm.say(5);
		vm.approach(910, 357, 1);
		vm.say(6);
		vm.reach(4, 2);
		vm.changeFlag(kTookToolBox);
		vm.receive(kToolBox, 6, 1);
		break;
	case 307: // Look through the gap towards the open sea.
		vm.say(7, vm.flag(kSawOpenSea));
		vm.setFlag(kSawOpenSea);
		break;
	case 308: // Explore the gap or head out to sea.
		if (!vm.flag(kSawOpenSea))
			vm.say(7);
		vm.say(8, vm.flag(kSawOpenSea) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawOpenSea);
		break;
	case 309: // Put Little Demon in the motorboat.
		vm.say(9);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
