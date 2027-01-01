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

class Scene3140 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 3; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"CONTAINER", {231, 435}, {300, 370}, 301, 302, 0, 0, 1, 2, "OPEN #"},
	{"BASEMENT DOORS", {514, 506}, {660, 320}, 303, 304, 0, 0, 1, 2, "OPEN #"},
	{"BEACH", {190, 699}, {100, 700}, 305, 306, 0, 3, 4, 4, nullptr},
	{"BOARD", {514, 506}, {620, 345}, 307, 308, 0, 0, 1, 2, "BREAK #"},
	{"STEEL CABLE", {514, 506}, {595, 420}, 309, 310, 0, 0, 1, 2, "PULL ON #"},
	{"BASEMENT ENTRANCE", {514, 506}, {640, 400}, 311, 312, 0, 1, 4, 4, "ENTER THE BASEMENT"}
};

const ItemAction kItems[] = {
	{kLittleDemon, 4, 317, nullptr}, // Put Little Demon to work on the board.
	{kSteelCable, 4, 313, "HOOK # TO THE @"}, // Hook the steel cable to the board.
	{kRope, 4, 314, "TIE # TO THE @"}, // Tie the rope to the board.
	{kToolBox, 4, 315, nullptr}, // Use the toolbox on the board.
	{0, 1, 318, "THROW # AT THE CONTAINER"} // Throw an item at the container.
};

const Response kResponses[] = {
	{309, 9}, // Look at the steel cable.
	{315, 15} // Use the toolbox on the board.
};

void searchContainer(RunawayEngine &vm) {
	const bool again = vm.flag(kSearchedBin);
	vm.say(2, again ? 5 + vm.randomVariant(2) : 0);
	vm.approach(231, 435, 1);
	if (!again)
		vm.say(2, 1);
	vm.animate(5, 0, 37);
	if (again) {
		vm.say(2, 7 + vm.randomVariant(2));
	} else {
		vm.say(2, 2);
		vm.receive(kButter, 2, 3);
		vm.say(2, 4);
		vm.changeFlag(kSearchedBin);
	}
	vm.animate(5, 48, 68);
}

void openBasement(RunawayEngine &vm) {
	if (vm.flag(kBasementOpen)) {
		vm.say(4, 5);
		vm.say(4, 6);
	} else if (!vm.flag(kBrokeBoard)) {
		vm.say(4);
	} else {
		vm.approach(514, 506, 1);
		vm.say(4, 1);
		vm.animate(26, 0, 40);
		vm.animate(26, 41, 138, true);
		vm.say(4, 2);
		vm.animate(26, 139, 179, true);
		vm.say(4, 3);
		vm.animate(26, 190, 208, true);
		vm.say(4, 4);
		vm.say(12);
		vm.animate(26, 209, 217);
		vm.changeFlag(kBasementOpen);
		vm.goTo(3121);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kMask},
	{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation},
	{26, RoomGraphic::kAnimation}
};

static const Scene3140 kBasementDoorsScene;

const Room kScene3140 = {
	kBasementDoors, 1024, 700, 28, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kBasementDoorsScene
};

void Scene3140::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3143) {
		vm._position = Common::Point(514, 506);
		vm._facing = 5;
		vm.animate(15, 0, 33);
		vm.setPosition(514, 506, 5);
		byte power = vm.breakers();
		const bool lit = power & kHousePower;
		if (!lit) {
			// Brian restores Lokelani's lights, switching off a spare circuit if needed.
			power |= kHousePower;
			if (breakersOverloaded(power)) {
				if (power & kRestaurantPower)
					power &= ~kRestaurantPower;
				else if (power & kShopPower)
					power &= ~kShopPower;
				else
					power &= ~kPhotoPower;
			}
			vm.changeFlag(kBreakerSwitches, power);
		}
		vm.say(0, lit);
		vm.approach(494, 526, 5);
		vm.goTo(3033);
	} else if (entry == 3142) {
		vm._position = Common::Point(514, 506);
		vm._facing = 5;
		vm.setFlag(kBrokeBoard);
		vm.setFlag(kBasementOpen);
		vm.animate(15, 0, 33);
	} else {
		vm._position = Common::Point(190, 699);
		vm._facing = 1;
		vm.approach(430, 550, 1);
	}
}

void Scene3140::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool open = vm.flag(kBasementOpen);
	// The lid and each half of the door move on separate tracks.
	uint lid = 0;
	if (bank == 5 && frame > 12 && frame < 58)
		lid = frame - 12;
	vm.drawGraphic(7, lid);
	if (open || bank == 26)
		vm.drawGraphic(13, 1);
	vm.drawGraphic(9, bank == 26 ? CLIP<int>((int)frame - 67, 0, 35) : open ? 35 : 0);
	vm.drawGraphic(11, bank == 26 ? CLIP<int>((int)frame - 13, 0, 41) : open ? 41 : 0);
	if (!open && bank != 26)
		vm.drawGraphic(13, vm.flag(kBrokeBoard));
	if (bank != 22 && bank != 24)
		vm.drawGraphic(20, vm.flag(kCableOnBoard));
	if (bank) {
		vm.drawGraphic(bank, frame);
		if (vm._position.x < 250)
			vm.drawGraphic(19);
	} else {
		vm.drawBrian();
	}
	vm.drawGraphic(4);
}

void Scene3140::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{5, 1, 231, 435, {21, 63}},
		{15, 4, 514, 506, {10}},
		{15, 1, 514, 506, {20, 25, 29}},
		{17, 1, 514, 506, {7}},
		{17, 4, 514, 506, {16, 25}},
		{24, 1, 514, 506, {64, 188, 194}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{5, 9, 102, 1}, {5, 49, 103, 1}, {22, 30, 105, 1},
		{24, 84, 106, 1}, {24, 192, 105, 1}, {26, 12, 107, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene3140::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, 315 + (p.y - 447) * 140 / 133);
}

byte Scene3140::resolveHotspot(const RunawayEngine &vm, byte id) const {
	static const byte closed[] = {0, 1, 2, 3, 4, 2, 6, 0, 1, 0, 1, 4, 1, 0, 0, 4, 4, 2, 0, 4};
	static const byte broken[] = {0, 1, 2, 3, 2, 2, 6, 0, 4, 0, 1, 4, 4, 4, 4, 2, 4, 2, 0, 2};
	static const byte open[] = {0, 1, 6, 3, 6, 6, 6, 0, 4, 2, 2, 2, 2, 2, 4, 2, 4, 2, 2, 6};
	if (id >= ARRAYSIZE(closed))
		return 0;
	if (vm.flag(kCableOnBoard) && (id == 5 || id == 19))
		return 5;
	return vm.flag(kBasementOpen) ? open[id] : vm.flag(kBrokeBoard) ? broken[id] : closed[id];
}

const char *Scene3140::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 2 && vm.flag(kBasementOpen))
		return use ? "CLOSE #" : "LOOK AT THE DOOR";
	if (!use && id == 2)
		return "LOOK AT THE DOORS";
	if (!use && id == 3)
		return "LOOK TOWARDS THE BEACH";
	if (!use && id == 4 && vm.flag(kBrokeBoard))
		return "LOOK AT THE BROKEN BOARD";
	if (!use && id == 6)
		return "LOOK INSIDE THE BASEMENT";
	return nullptr;
}

const char *Scene3140::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 4 && vm._selected == kLittleDemon && !vm.flag(kBrokeBoard))
		return "TRY MAKING LITTLE DEMON SOLVE OUR PROBLEMS";
	return nullptr;
}

bool Scene3140::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the container.
		vm.say(1, vm.randomVariant(2));
		break;
	case 302: // Open the container.
		searchContainer(vm);
		break;
	case 303: // Look at the basement doors.
		vm.say(3, vm.flag(kBasementOpen) ? 2 : vm.flag(kSawDoors));
		vm.setFlag(kSawDoors);
		break;
	case 304: // Open or close the basement doors.
		openBasement(vm);
		break;
	case 305: // Look towards the beach.
		vm.say(5, vm.randomVariant(2));
		break;
	case 306: // Return to the beach.
		vm.approach(190, 699, 5);
		vm.goTo(3156);
		break;
	case 307: // Inspect the board.
		vm.say(7, vm.flag(kBrokeBoard) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 308: // Break the board.
		vm.say(8, vm.flag(kBrokeBoard));
		break;
	case 310: // Pull the steel cable.
		if (!vm.flag(kPulledCable))
			vm.say(10);
		vm.approach(514, 506, 1);
		vm.say(10, vm.flag(kPulledCable) ? 4 : 1);
		vm.animate(24, 57, 184);
		vm.animate(24, 185, 204, true);
		vm.say(10, 2);
		vm.say(10, vm.flag(kPulledCable) ? 5 : 3);
		vm.setFlag(kPulledCable);
		break;
	case 311: // Look inside the basement.
		vm.say(11, vm.flag(kLampOn));
		break;
	case 312: // Enter the basement.
		vm.say(12, 1);
		vm.animate(17, 0, 31);
		vm.goTo(3121);
		break;
	case 313: // Hook the steel cable to the board.
		if (vm.flag(kBrokeBoard)) {
			vm.sayGlobal(2);
		} else {
			vm.say(13);
			vm.approach(514, 506, 1);
			vm.animate(22, 0, 61);
			vm.queueTake(kSteelCable);
			vm.changeFlag(kCableOnBoard);
		}
		break;
	case 314: // Tie the rope to the board.
		if (vm.flag(kBrokeBoard))
			vm.sayGlobal(2);
		else
			vm.say(14, vm.flag(kCableOnBoard));
		break;
	case 317: // Put Little Demon to work on the board.
		vm.sayGlobal(150, vm.randomVariant(2));
		break;
	case 318: // Throw an item at the container.
		vm.sayGlobal(17);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
