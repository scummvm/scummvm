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

class Scene1050 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1 || id == 3; }
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"INSIDE OF THE HYDROPLANE", {699, 408}, {699, 408}, 304, 301, 0, 1, 4, 4, "GET INTO THE HYDROPLANE"},
	{"JUNGLE", {30, 459}, {30, 459}, 305, 306, 0, 0, 4, 4, "GO TOWARDS THIS PART OF THE JUNGLE"},
	{"JUNGLE", {1890, 450}, {1890, 450}, 307, 308, 0, 3, 4, 4, "GO TOWARDS THIS PART OF THE JUNGLE"},
	{"TREETOP", {590, 435}, {590, 435}, 311, 312, 1, -1, 1, 4, "CLIMB TO THE TREETOP"},
	{"HYDROPLANE WING", {}, {276, 290}, 313, 314, 0, 0, 1, 2, "PUSH #"},
	{"HATCH", {954, 327}, {954, 330}, 315, 316, 0, 0, 1, 2, "OPEN #"},
	{"RAY OF LIGHT", {}, {}, 318, 319, -1, -1, 1, 2, "CATCH SOME RAYS"},
	{"MAGNIFYING GLASS STUCK INTO THE GROUND", {1428, 417}, {1392, 391}, 320, 321, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kMonkey, 2, 69, nullptr}, // Use the monkey on the left jungle path.
	{kMonkey, 3, 69, nullptr}, // Use the monkey on the right jungle path.
	{kMonkey, 4, 302, nullptr}, // Use the monkey on the treetop.
	{kAmber, 4, 309, nullptr}, // Use the amber on the treetop.
	{kAmber, 6, 35, nullptr}, // Use the amber on the hatch.
	{kWhiskey, 4, 309, nullptr}, // Use the whiskey on the treetop.
	{kKey, 7, 322, nullptr}, // Hold the key in the sunbeam.
	{kBinoculars, 4, 323, "LOOK AT @ THROUGH #"}, // Inspect the treetop with the binoculars.
	{kSlingshot, 4, 324, "SHOOT AT @ WITH #"}, // Shoot at the treetop with the slingshot.
	{kKey, 8, 325, "WELD # WITH @"}, // Weld the key with the magnifying glass.
	{kMagnifier, 7, 327, "PUT # IN @"}, // Place the magnifying glass in the sunbeam.
	{kBinoculars, 7, 328, nullptr} // Use the binoculars in the sunbeam.
};

const Response kResponses[] = {
	{302, 1}, // Use the monkey on the treetop.
	{304, 2}, // Look inside the hydroplane.
	{309, 6}, // Use the amber or whiskey on the treetop.
	{314, 11}, // Push the wing.
	{318, 14}, // Look at the sunbeam.
	{319, 15} // Catch some rays.
};

void closeHatch(RunawayEngine &vm) {
	vm.effect(42);
	vm.animate(28, 0, 7);
	vm.changeFlag(kLeverOpen, 0);
}

void searchHatch(RunawayEngine &vm) {
	if (!vm.flag(kLeverOpen)) {
		vm.say(12, 13);
		return;
	}
	if (!vm.flag(kLeverFixed)) {
		vm.say(12);
		vm.approach(954, 327, 3);
		closeHatch(vm);
		vm.say(12, 1);
		vm.setFlag(kLeverSlips);
		return;
	}
	if (!vm.flag(kSearchedHatch))
		vm.say(12, 2);
	else
		vm.say(12, vm.restoredContentEnabled() ? 3 + vm.randomVariant(3) : 3);
	vm.approach(954, 327, 3);
	vm.animate(14, 0, 17);
	if (!vm.has(kWater)) {
		vm.say(12, 6);
		vm.showItem(kWater);
		vm.say(12, 7);
		vm.hideItem();
		vm.say(12, 8);
		vm.showItem(kTool);
		vm.say(12, 9);
		vm.hideItem();
	}
	if (vm.flag(kSlipped) && !vm.has(kSpray)) {
		vm.say(12, 10);
		vm.showItem(kSpray);
		vm.say(12, 11);
		vm.hideItem();
	}
	vm.say(12, 12);
	vm.animate(14, 18, 28);
	vm.setFlag(kSearchedHatch);
}

void shootBag(RunawayEngine &vm) {
	if (!vm.flag(kSawBag) || vm.has(kBag)) {
		vm.say(20, vm.has(kBag) ? 5 : 0);
		return;
	}
	vm.say(20, 1);
	vm.approach(590, 435, 7);
	vm.animate(16, 0, 26);
	vm.animate(16, 27, 130, true);
	vm.say(20, 2);
	vm.animate(16, 131, 142, true);
	vm.say(20, 3);
	vm.showItem(kBag);
	vm.say(20, 4);
	vm.hideItem();
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kPatch},
	{8, RoomGraphic::kPatch}, {9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation},
	{13, RoomGraphic::kMask}, {14, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation},
	{22, RoomGraphic::kAnimation}, {26, RoomGraphic::kAnimation}, {28, RoomGraphic::kAnimation}
};

static const Scene1050 kJungleScene;

const Room kScene1050 = {
	kJungle, 1924, 600, 32, {100, 0, 800, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kJungleScene
};

void Scene1050::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 1052) {
		vm._position = Common::Point(1890, 450);
		vm._facing = 5;
		vm.approach(1690, 450, 5);
		return;
	}
	vm._position = Common::Point(699, 408);
	vm._facing = 5;
	vm.animate(11, 0, 14);
	Common::Point target = vm._position;
	if (!vm.flag(kEnteredJungle)) {
		vm.say(0);
		target = Common::Point(689, 438);
		vm.approach(target.x, target.y, 4);
		vm.lookAround();
		vm.approach(target.x, target.y, 0);
		vm.lookAround();
		vm.approach(target.x, target.y, 4);
		vm.say(0, 1);
		vm.changeFlag(kEnteredJungle);
	} else if (!vm.has(kLicense)) {
		vm.animate(22, 0, 24);
		vm.changeFlag(kEnteredJungle, 2);
		vm.say(0, 2);
		target = Common::Point(600, 424);
		vm.approach(target.x, target.y, 5);
		vm.reach(4, 0);
		vm.showItem(kLicense);
		vm.say(0, 3);
		vm.hideItem();
		if (vm._restoredContent && !vm.flag(kSawBag))
			vm.say(0, 4);
	}
	if (vm.flag(kLeverOpen) && vm.flag(kLeverSlips) == 1 && !vm.flag(kLeverFixed)) {
		closeHatch(vm);
		vm.approach(target.x, target.y, 1);
		vm.say(0, 5);
	}
}

void Scene1050::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {80, 90, 90}, {70, 80, 80}, {60, 70, 70}, {55, 65, 65}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
}

void Scene1050::draw(RunawayEngine &vm) const {
	const uint animation = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (animation == 22)
		vm.drawGraphic(22, frame);
	else if (vm.flag(kEnteredJungle) == 2 && !vm.has(kLicense))
		vm.drawGraphic(22, 24);
	if (vm.flag(kPlacedLens) && animation != 20)
		vm.drawGraphic(18, 86);
	if (animation == 16 && frame >= 107)
		vm.drawGraphic(26, MIN<uint>(21, frame - 106));
	if (animation == 22 || animation == 28)
		vm.drawBrian();
	else
		vm.drawActor();
	vm.drawGraphic(vm._position.y < 390 && vm._position.x > 930 ? 13 : 4);
	vm.drawGraphic(28, animation == 28 ? frame : vm.flag(kLeverOpen) ? 0 : 7);
	vm.drawGraphic(5, 0, 25 - vm._camera.x / 4);
	vm.drawGraphic(6, 0, 200 - vm._camera.x / 4);
	vm.drawGraphic(7, 0, 100 - vm._camera.x / 8);
	vm.drawGraphic(8, 0, 400 - vm._camera.x / 2);
}

uint Scene1050::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 28)
		return 40;
	return kAnimationFrameTime;
}

void Scene1050::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{11, 1, -1, 0, {7}},
		{16, 1, -1, 0, {18, 96, 110, 113, 138}},
		{18, 1, -1, 0, {41, 54}},
		{20, 1, -1, 0, {25, 34, 118, 122}},
		{24, 1, -1, 0, {20, 42}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{16, 28, 22, 1}, {16, 93, 46, 1},
		{16, 99, 40, 1}, {16, 116, 41, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene1050::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y > 408 ? 111 + (p.y - 408) * 59 / 64 : 111 + (p.y - 408) * 36 / 83;
}

void Scene1050::adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const {
	if (action == 323 || (action == 325 && !vm.flag(kWeldedKey)))
		walk.mode = 1;
	else if (action == 322 || action == 324 || action == 327 || action == 328)
		walk.mode = -1;
	if (id == 4 || id == 8)
		walk.facing = 7;
}

byte Scene1050::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 10)
		return vm.has(kLicense) ? 4 : 7;
	if ((id == 4 && !vm.has(kLicense)) || (id == 6 && !vm.flag(kLeverPulls)) ||
			(id == 8 && !vm.flag(kPlacedLens)))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

Combination Scene1050::itemAction(const RunawayEngine &vm, byte id) const {
	const Combination result = RunawayScene::itemAction(vm, id);
	if (result.action != 1 || result.caption)
		return result;

	if (id == 8 && vm._selected == kLicense) {
		return {vm.restoredAction(29), nullptr};
	}
	return result;
}

const char *Scene1050::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 3 && use && vm.flag(kTookRightPath))
		return "GO TO THE QUICKSAND AREA";
	if (id == 6 && vm.flag(kLeverOpen))
		return use ? "CLOSE HATCH" : "LOOK INSIDE OF HATCH";
	return nullptr;
}

bool Scene1050::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 29: // Use Otto's license with the planted magnifying glass.
		vm.sayGlobal(vm.randomVariant(5) ? 23 : 14);
		break;
	case 301: // Enter the hydroplane.
		vm.animate(9, 0, 23);
		vm.goTo(1101);
		break;
	case 305: // Look along the left jungle path.
		vm.say(3, vm.flag(kTriedLeftPath));
		break;
	case 306: // Try the left jungle path.
		if (vm.flag(kTriedLeftPath) && vm.randomVariant(100) >= 20) {
			vm.say(4, 2);
			break;
		}
		vm.say(4, vm.flag(kTriedLeftPath) ? 3 : 0);
		vm.approach(30, 459, 6);
		vm.effect(44);
		vm.approach(300, 459, 3);
		vm.say(4, vm.flag(kTriedLeftPath) ? 4 : 1);
		vm.setFlag(kTriedLeftPath);
		break;
	case 307: // Look along the right jungle path.
		vm.say(5, vm.flag(kTookRightPath));
		break;
	case 308: // Follow the right path to the quicksand.
		vm.setFlag(kTookRightPath);
		vm.goTo(1111);
		break;
	case 311: // Search the treetop for Otto's bag.
		vm.animate(30, 0, 6);
		vm.delay(480);
		vm.animate(30, 7, 14);
		vm.delay(600);
		vm.animate(30, 15, 23);
		vm.say(8, vm.flag(kSawBag));
		break;
	case 312: // Climb to the treetop.
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(9);
		break;
	case 313: // Look at the hydroplane wing.
		if (vm.randomVariant(2)) {
			vm.say(10, 2);
		} else {
			vm.say(10);
			if (vm.randomVariant(2)) {
				vm.delay(1000);
				vm.say(10, 1);
			}
		}
		break;
	case 315: // Examine the hatch or look inside it.
		searchHatch(vm);
		break;
	case 316: // Open or close the hatch.
		vm.say(13, vm.flag(kLeverOpen));
		break;
	case 320: // Look at the planted magnifying glass.
	case 321: // Take the planted magnifying glass.
		vm.say(action == 320 ? 16 : 17, vm.flag(kWeldedKey));
		break;
	case 322: // Hold the key in the sunbeam.
		vm.say(18, vm.flag(kWeldedKey) ? 2 : vm.flag(kPlacedLens));
		break;
	case 323: // Inspect the treetop with the binoculars.
		vm.say(19, !vm.flag(kSawBag) ? 0 : vm.has(kBag) ? 6 : 4);
		vm.animate(24, 0, 30);
		if (vm.restoredContentEnabled() && !vm.flag(kSawBag))
			vm.say(19, 1);
		vm.movie(vm.has(kBag) ? 6 : 7);
		vm.animate(24, 31, 50);
		if (!vm.flag(kSawBag)) {
			vm.approach(590, 435, 4);
			vm.say(19, 3);
			vm.changeFlag(kSawBag);
		}
		break;
	case 324: // Shoot at the treetop with the slingshot.
		shootBag(vm);
		break;
	case 325: // Weld the key with the magnifying glass.
		if (vm.flag(kWeldedKey)) {
			vm.say(21, 2);
			break;
		}
		vm.say(21);
		vm.animate(20, 0, 57);
		vm.animate(20, 56, 41);
		vm.animate(20, 58, 74);
		vm.animate(20, 73, 58);
		vm.animate(20, 41, 41);
		vm.animate(20, 75, 91);
		vm.queueTake(kKey);
		vm.changeFlag(kWeldedKey);
		vm.showItem(kKey);
		vm.say(21, 1);
		vm.hideItem();
		vm.animate(20, 92, 137);
		break;
	case 327: // Place the magnifying glass in the sunbeam.
		if (!vm.flag(kExtendedHandle)) {
			vm.say(22);
			vm.setFlag(kNeedHandle);
			break;
		}
		vm.say(22, 1);
		vm.approach(vm.position().x, vm.position().y, 0);
		vm.lookAround();
		vm.approach(1409, 411, 7);
		vm.say(22, 2);
		vm.animate(18, 0, 41);
		vm.effect(43);
		vm.animate(18, 42, 85);
		vm.changeFlag(kPlacedLens);
		vm.queueTake(kMagnifier);
		vm.say(22, 3);
		break;
	case 328: // Use the binoculars in the sunbeam.
		vm.say(23, vm.flag(kPlacedLens));
		break;
	default:
		return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
