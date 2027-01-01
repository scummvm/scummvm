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

class Scene2070 final : public RunawayScene {
public:
	bool loadExtraGraphics(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void advance(RunawayEngine &vm) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	void startAnimation(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;

private:
	static void drawTruck(RunawayEngine &vm, uint animation);
};

static const Hotspot kDemoBleach = {"BOTTLE", {579, 533}, {580, 500}, 353, 354, 1, 0, 1, 2, nullptr};
static const Hotspot kDemoSaw = {"CHAINSAW", {693, 561}, {730, 535}, 351, 352, 0, 1, 1, 2, nullptr};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"SHELTER DOOR", {640, 524}, {678, 510}, 301, 302, 0, 1, 4, 4, "GO INTO THE SHELTER"},
	{"HOOD", {1217, 522}, {1300, 440}, 303, 304, 0, 1, 1, 2, "OPEN #"},
	{"DOOR", {1495, 523}, {1455, 490}, 305, 306, 0, 0, 1, 2, "TURN ON PICK-UP TRUCK"},
	{"PATH", {585, 609}, {585, 609}, 307, 308, 0, -1, 4, 4, "GO TO THE #"},
	{"SHORE OF LAKE", {221, 494}, {40, 494}, 309, 310, 0, -1, 4, 4, "GO TO THE FROZEN LAKE"},
	{"MOOSE", {1588, 503}, {1425, 480}, 311, 312, 0, 0, 1, 3, nullptr},
	{"ROLLED WIRE", {1217, 522}, {1235, 505}, 313, 314, 0, 0, 1, 2, nullptr},
	{"GAS TANK", {579, 533}, {580, 500}, 315, 316, 0, 0, 1, 2, nullptr},
	{"ENGINE", {1217, 522}, {1300, 440}, 317, 318, 0, 0, 1, 2, "FIX ENGINE"},
	{"PICK-UP TRUCK", {0, 0}, {1440, 480}, 319, 306, 0, 0, 1, 2, nullptr},
	{"FIREWOOD", {693, 561}, {730, 535}, 321, 322, 0, -1, 1, 2, nullptr},
	{"BENCH", {0, 0}, {1035, 530}, 323, 324, 0, 0, 1, 2, "SIT ON THE #"},
	{"TREES IN THE BACKGROUND", {0, 0}, {880, 10}, 325, 326, 0, 0, 1, 4, "GO TOWARDS #"},
	{"WINCH", {0, 0}, {0, 0}, 0, 0, 0, 0, 0, 2, nullptr},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BEHEADED MOOSE", {0, 0}, {0, 0}, 0, 0, 0, 0, 0, 2, nullptr},
	{"BLEACH", {0, 0}, {0, 0}, 0, 0, 0, 0, 0, 2, nullptr},
};

const char kRemoveGasoline[] = "REMOVE GASOLINE FROM THE PICK-UP TRUCK'S TANK";

const ItemAction kItems[] = {
	{kStick, 2, 330, nullptr}, // Prop up the hood with the hockey stick.
	{kStick, 7, 335, nullptr}, // Use the hockey stick on the winch.
	{kChainsaw, 2, 336, "CUT @ WITH THE #"}, // Cut the hood with the chainsaw.
	{kGasTank, 2, 339, kRemoveGasoline}, // Collect gasoline in the tank at the hood.
	{kGasTank, 3, 339, kRemoveGasoline}, // Collect gasoline in the tank at the door.
	{kGasTank, 9, 339, kRemoveGasoline}, // Collect gasoline in the tank at the engine.
	{kGasTank, 10, 339, kRemoveGasoline}, // Collect gasoline in the tank at the truck.
	{kPlasticTube, 2, 339, kRemoveGasoline}, // Siphon gasoline with the tube at the hood.
	{kPlasticTube, 3, 339, kRemoveGasoline}, // Siphon gasoline with the tube at the door.
	{kPlasticTube, 9, 339, kRemoveGasoline}, // Siphon gasoline with the tube at the engine.
	{kPlasticTube, 10, 339, kRemoveGasoline}, // Siphon gasoline with the tube at the truck.
	{kSparkPlug, 9, 338, "PUT THE SPARK PLUG IN THE ENGINE"}, // Fit the spark plug in the engine.
	{kOilCan, 2, 201, nullptr}, // Oil the hood.
	{kChainsaw, 6, 331, nullptr}, // Cut off the moose's head with the chainsaw.
	{kMooseHead, 6, 333, "PUT # IN THE @"}, // Put the head back on the moose.
	{kAntlers, 7, 334, nullptr}, // Use the antlers on the winch.
	{kKnife, 6, 332, nullptr}, // Try to cut off the moose's head with the knife.
	{kKnife, 12, 340, "CARVE NAME INTO BENCH USING KNIFE"}, // Carve a name into the bench with the knife.
	{kOilCan, 3, 201, nullptr}, // Oil the truck door.
	{kFirewood, 11, 200, nullptr}, // Put the firewood back.
};

const Response kResponses[] = {
	{301, 1}, // Look at the shelter door.
	{306, 6}, // Start the pickup truck.
	{313, 13}, // Inspect the coiled wire on the winch.
	{314, 14}, // Take the wire or operate the winch.
	{333, 33}, // Put the head back on the moose.
	{335, 35}, // Use the hockey stick on the winch.
	{351, 51}, // Look at the chainsaw in the demo.
};

void examineWire(RunawayEngine &vm) {
	if (!vm.flag(kCheckedWire)) {
		vm.approach(1217, 522, 1);
		vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(13);
		vm.setFlag(kCheckedWire);
		if (!vm.flag(kAteSushi))
			return;
		vm.delay(500);
	}
	if (!vm.flag(kAteSushi)) {
		vm.say(13, 1);
	} else if (vm.flag(kCheckedWire) == 1) {
		vm.getIdea();
		vm.say(13, 2);
		vm.setFlag(kCheckedWire, 2);
	} else {
		vm.say(13, 3);
	}
}

void startTruck(RunawayEngine &vm) {
	if (!vm.flag(kAteSushi) || !vm.flag(kTriedWinch)) {
		vm.say(6);
		return;
	}
	vm.approach(1495, 523, 7);
	if (vm.flag(kFixedTruck))
		vm.say(6, 4);
	else if (!vm.flag(kTriedTruck))
		vm.say(6, 1);
	vm.animate(18, 0, 53);
	if (!vm.flag(kTriedTruck))
		vm.say(6, 12);
	vm.animate(18, 63, 66);
	if (vm.flag(kFixedTruck)) {
		vm.effect(98);
		vm.animate(18, 67, 67);
		vm.delay(600);
	} else {
		// Brian tries the starter twice before giving up.
		for (int i = 0; i < 2; ++i) {
			const bool longAttempt = vm.randomVariant(2);
			vm.effect(longAttempt ? 97 : 96);
			vm.animate(18, 67, 67);
			vm.delay(longAttempt ? 1960 : 730);
		}
	}
	vm.animate(18, 66, 63);
	vm.animate(18, 53, 53);
	if (vm.flag(kFixedTruck))
		vm.effect(99);
	vm.say(6, vm.flag(kFixedTruck) ? 5 : vm.flag(kTriedTruck) ? 3 : 2);
	vm.animate(16, 0, 40);
	vm.setPosition(1495, 523, 3);
	if (vm.flag(kFixedTruck)) {
		vm.say(6, 6);
		vm.approach(1217, 522, 1);
		vm.animate(52, 0, 24);
		vm.animate(52, 25, 92, true);
		vm.say(6, 7);
		vm.goTo(2091);
	} else if (!vm.flag(kTriedTruck)) {
		vm.setFlag(kTriedTruck);
		vm.say(6, 13);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kMask}, {11, RoomGraphic::kMask}, {14, RoomGraphic::kAnimation}, {24, RoomGraphic::kMask},
	{28, RoomGraphic::kMask}, {34, RoomGraphic::kMask}, {39, RoomGraphic::kPatch}, {40, RoomGraphic::kPatch},
	{41, RoomGraphic::kPatch}, {42, RoomGraphic::kPatch}, {43, RoomGraphic::kMask},
	{48, RoomGraphic::kPackedAnimation}, {49, RoomGraphic::kPackedAnimation}
};

static const Scene2070 kOutsideScene;

const Room kScene2070 = {
	kOutside, 1838, 620, 58, {10, 10, 714, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kOutsideScene
};

const Room kDemoOutside = {
	kOutside, 1838, 620, 53, {10, 10, 714, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kOutsideScene
};

bool Scene2070::loadExtraGraphics(RunawayEngine &vm) const {
	static const SceneGraphic truck[] = {
		{12, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation},
		{20, RoomGraphic::kAnimation}, {29, RoomGraphic::kAnimation}, {31, RoomGraphic::kAnimation},
		{33, RoomGraphic::kMask}, {44, RoomGraphic::kPackedAnimation}, {45, RoomGraphic::kPackedAnimation},
		{46, RoomGraphic::kPackedAnimation}, {47, RoomGraphic::kPackedAnimation}, {50, RoomGraphic::kPackedAnimation},
		{51, RoomGraphic::kPackedAnimation}, {52, RoomGraphic::kPackedAnimation}, {53, RoomGraphic::kPackedAnimation},
		{54, RoomGraphic::kPackedAnimation}, {55, RoomGraphic::kPackedAnimation}, {56, RoomGraphic::kPackedAnimation},
		{57, RoomGraphic::kPackedAnimation}
	};

	// The mask behind the pickup reads the moose from the background.
	if (vm.flag(kCutHead))
		vm._graphics[39].draw(vm._background, Common::Point());
	return vm._demo ? vm._graphics[38].load(vm._archive, 38, RoomGraphic::kPatch) : vm.loadBanks(truck, ARRAYSIZE(truck));
}

void Scene2070::enter(RunawayEngine &vm, uint entry) const {
	switch (entry) {
	case 2070:
		vm._position = vm._demo ? Common::Point(600, 568) : Common::Point(1490, 470);
		vm._facing = vm._demo ? 1 : 5;
		break;
	case 2071:
		vm._position = Common::Point(585, 609);
		vm._facing = 1;
		if (vm._demo && !vm.flag(kBearGone))
			vm.setFlag(kWazowskiAway, 0);
		vm.approach(640, 570, 1);
		break;
	case 2072: case 2073: case 2074:
		if (!vm._demo && entry == 2072) {
			vm._position = Common::Point(221, 494);
			vm._facing = 7;
			vm.animate(37, 0, 36);
			break;
		}
		vm._position = Common::Point(640, 524);
		vm._facing = 5;
		vm.effect(95);
		vm.animate(25, 0, 31);
		if (entry == 2074) {
			vm.setPosition(640, 524, 5);
			vm.say(0);
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.say(0, 1);
			vm.approach(590, 540, 5);
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.say(0, 2);
		}
		break;
	case 2075:
		vm._position = Common::Point(1217, 522);
		vm._facing = 1;
		vm._overlayFrame = 33;
		vm.say(6, 8);
		vm.animate(56, 0, 80);
		vm.movie(25);
		vm.setPosition(1217, 522, 5);
		vm.say(6, 9);
		vm.delay(1000);
		vm.say(6, 10);
		vm.approach(550, 600, 0xff);
		vm.delay(2500);
		vm.say(6, 11);
		vm.goTo(2092);
		break;
	}
}

void Scene2070::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kCutHead)
		vm._graphics[39].draw(vm._background, Common::Point());
}

void Scene2070::advance(RunawayEngine &vm) const {
	if (vm._overlayFrame && ++vm._overlayFrame >= 40)
		vm._overlayFrame = 33;
}

int Scene2070::speechPose(uint animation, uint frame) const {
	if (animation == 18 && frame == 53)
		return 54;
	if (animation == 48 && frame == 64)
		return frame;
	return -1;
}

void Scene2070::draw(RunawayEngine &vm) const {
	const uint tick = vm._roomTime / 80;
	const uint animation = vm._animation ? vm._animation : vm._heldAnimation;
	const bool roomAnimation = animation && animation != RunawayEngine::kReachAnimation;
	const bool behindTruck = vm._position.y < (roomAnimation ? 470 : 471);
	const bool usingDoor = !vm._demo && (animation == 16 || animation == 18);
	if (behindTruck && !roomAnimation) {
		// The moose mask also restores the bare truck beneath the hood and winch.
		vm.drawActor();
		vm.drawGraphic(vm.flag(kCutHead) ? 43 : 34);
	}
	vm.drawGraphic(6, tick);
	vm.drawGraphic(4, tick);
	if (vm._animation == 22)
		vm.drawGraphic(8, CLIP<int>(vm._animationFrame - 8, 0, 26));
	else if (vm._animation == 25)
		vm.drawGraphic(8, MAX<int>(0, 26 - vm._animationFrame));
	else
		vm.drawGraphic(8);
	if (vm._demo && vm.flag(kTookSaw)) vm.drawGraphic(38);
	if (vm.flag(vm._demo ? kTookBleach : kTookGasTank)) vm.drawGraphic(42);
	if (!vm._demo)
		drawTruck(vm, animation);
	uint doorFrame = 0;
	if (usingDoor) {
		const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
		vm.drawActor();
		vm.drawGraphic(33);
		doorFrame = animation == 18 ? frame + 1 : 69 + frame;
	} else if (behindTruck && roomAnimation) {
		// The chainsaw cels include the moose. Only the truck is in front of them.
		vm.drawActor();
		vm.drawGraphic(11);
	}
	vm.drawGraphic(14, doorFrame);
	vm.drawGraphic(28);
	if (!behindTruck && !usingDoor && animation != 56)
		vm.drawActor();
	if (vm._position.y < 550) vm.drawGraphic(10);
	if (vm._position.x < 641 && vm._position.y < 526) vm.drawGraphic(24);
	vm.drawGraphic(40, 0, -25 - vm._camera.x / 2);
	vm.drawGraphic(41, 0, 140 - vm._camera.x / 5);
}

void Scene2070::startAnimation(RunawayEngine &vm) const {
	if (!vm._demo && vm._animation == 18 && vm._animationFrame == 0)
		vm.startFootprints(29, 60);
	else if (!vm._demo && vm._animation == 16)
		vm.startFootprints(31, 60);
	else if (vm._animation == 18 && vm.flag(kFixedTruck) && vm._animationFrame == 67)
		vm._overlayFrame = 1;
}

void Scene2070::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{48, 2, -1, 0, {10, 22, 29}},
		{49, 3, -1, 0, {23}},
		{56, 3, -1, 0, {25, 33, 40}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	if (vm._demo)
		return;

	if (vm._animation == 56 && first <= 16 && last >= 16)
		vm._audio.playEffect(158);
	if (vm._animation == 56 && last == 80)
		vm._overlay = 40;
	if (vm._animation == 52) {
		static const AnimationCue pull[] = {{52, 16, 155, 1}, {52, 18, 155, 1}};
		static const AnimationCue tow[] = {
			{52, 14, 157, 1}, {52, 22, 159, 1},
			{52, 76, 156, 1}
		};
		if (vm._overlayFrame) {
			static const FootstepCue towSteps[] = {
				{52, 3, -1, 0, {33, 39, 45, 55, 64, 87, 92}},
				{52, 1, -1, 0, {71, 78}}
			};
			vm.playFootstepCues(towSteps, ARRAYSIZE(towSteps), first, last);
			vm.playAnimationCues(tow, ARRAYSIZE(tow), first, last);
		} else {
			vm.playAnimationCues(pull, ARRAYSIZE(pull), first, last);
		}
	}

	static const AnimationCue cues[] = {
		{18, 9, 90, 1}, {18, 52, 91, 1},
		{16, 0, 92, 1}, {16, 30, 93, 1},
		{20, 15, 106, 1}, {20, 112, 100, 1},
		{45, 8, 101, 1}, {46, 26, 103, 1}, {47, 25, 102, 1},
		{56, 16, 155, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene2070::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.y < 475 && p.x < 360)
		return 85 + (p.y - 408) * 83 / 67;
	if (p.y < 522 && p.x < 308)
		return 168 + (p.y - 475) * 12 / 35;
	if (p.y < 522 && p.x < 420)
		return p.y - 307;
	if (p.y < 509)
		return 203 + (p.y - 496) * 4 / 13;
	if (p.y < 522)
		return 207 + (p.y - 509) * 8 / 13;
	return 215 + (p.y - 522) * 31 / 72;
}

void Scene2070::adjustApproach(const RunawayEngine &vm, byte, uint action, HotspotApproach &walk) const {
	if ((action == 308 && !vm.flag(kMetWazowski)) || (action == 310 && !vm.flag(kSeenLake)))
		walk.mode = 0;
}

const Hotspot *Scene2070::hotspot(const RunawayEngine &vm, byte id) const {
	if (vm._demo && id == 8)
		return &kDemoBleach;
	if (vm._demo && id == 9)
		return &kDemoSaw;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene2070::hotspotName(const RunawayEngine &vm, byte id) const {
	if (vm._demo && id == 8 && vm.flag(kSawBleach))
		id = 17;
	else if (id == 6 && vm.flag(kCutHead))
		id = 16;
	else if (id == 7 && vm.flag(kCheckedWire))
		id = 14;
	return RunawayScene::hotspotName(vm, id);
}

byte Scene2070::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 16) return vm.flag(kCutHead) ? 0 : 6;
	if (vm._demo) {
		if (id == 2 || id == 5) return 0;
		if (id == 9 && vm.flag(kTookSaw)) return 11;
		if (id == 8 && vm.flag(kTookBleach)) return 0;
	} else {
		if (id == 8 && vm.flag(kTookGasTank)) return 0;
		if (id == 5 && !vm.flag(kAteSushi)) return 0;
		if (vm.flag(kHoodOpen)) {
			if (id == 2) return 0;
			if (id == 14 || id == 15 || id == 17) return 2;
			if (id == 18) return 10;
		} else {
			if (id == 2 || id == 9 || id == 14 || id == 18) return vm.flag(kTriedTruck) ? 2 : 10;
			if (id == 15) return 0;
			if (id == 17) return 10;
		}
	}
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene2070::canSkipExit(const RunawayEngine &vm, byte id) const {
	return id == 1 || (id == 4 && vm.flag(kMetWazowski)) || id == 5;
}

const char *Scene2070::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 2 && vm.flag(kHoodOpen))
		return "TAKE AWAY HOCKEY STICK";
	if (use && id == 7 && vm.flag(kCheckedWire))
		return "START RUNNING THE WINCH";
	return nullptr;
}

const char *Scene2070::itemCaption(const RunawayEngine &vm, byte id) const {

	if (id == 6 && (vm._selected == kChainsaw || vm._selected == kKnife) &&
			vm.flag(kNeedDisguise) && !vm.flag(kCutHead))
		return "CUT MOOSE HEAD WITH #";
	return nullptr;
}

bool Scene2070::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the shelter door.
		if (vm.isDemo())
			return false;
		vm.say(1, vm.flag(kLookedShelterDoor));
		if (vm.flag(kLookedShelterDoor) < 5)
			vm.setFlag(kLookedShelterDoor, vm.flag(kLookedShelterDoor) + 1);
		break;
	case 302: // Enter the shelter.
		vm.animate(22, 0, 9);
		vm.effect(94);
		vm.animate(22, 10, 34);
		vm.goTo(2060);
		break;
	case 303: // Look at the truck hood.
		if (vm.flag(kHoodOpen)) {
			vm.say(3, 3);
			if (vm.flag(kCutHead)) {
				vm.delay(1000);
				vm.say(3, 4);
			}
		} else {
			vm.say(3, vm.flag(kProppedHood) ? 2 : vm.flag(kTriedHood) != 0);
		}
		break;
	case 304: // Open the hood or remove its prop.
		if (vm.flag(kHoodOpen)) {
			if (vm.flag(kFixedTruck)) {
				vm.say(4, 6);
			} else {
				vm.say(4, 5);
				vm.animate(46, 0, 76);
				vm.changeFlag(kHoodOpen, 0);
				vm.setFlag(kProppedHood);
				vm.give(kStick);
			}
		} else {
			vm.animate(20, 0, 118);
			vm.setPosition(1217, 522, 1);
			vm.say(4, vm.flag(kTriedHood));
			if (vm.flag(kTriedHood) < 2)
				vm.setFlag(kTriedHood, vm.flag(kTriedHood) + 1);
		}
		break;
	case 305: // Look at the truck door.
		if (!vm.flag(kSawTruckDoor) && !vm.flag(kTriedTruck)) {
			vm.approach(1495, 523, 7);
			vm.setFlag(kSawTruckDoor);
		}
		vm.say(5, vm.flag(kTriedTruck));
		break;
	case 306: // Start the pickup truck.
		if (vm.isDemo())
			return false;
		startTruck(vm);
		break;
	case 307: // Look at the path.
		if (vm.isDemo() && vm.flag(kMetWazowski) && vm.flag(kWazowskiAway))
			vm.say(50);
		else
			vm.say(7, vm.flag(kMetWazowski) ? 1 + vm.flag(kWazowskiAway) : 0);
		break;
	case 308: // Follow the path.
		if (!vm.flag(kMetWazowski))
			vm.say(8);
		vm.approach(585, 609, 5, false);
		vm.goTo(vm.isDemo() ? 2082 : 2083);
		break;
	case 309: // Look towards the lakeshore.
		vm.say(9, vm.flag(kSawLakePath));
		vm.setFlag(kSawLakePath);
		break;
	case 310: // Go to the frozen lake.
		if (!vm.flag(kSeenLake))
			vm.say(10);
		vm.approach(221, 494, 3);
		vm.animate(35, 0, 30);
		vm.goTo(2090);
		break;
	case 311: // Look at the moose.
		if (vm.flag(kCutHead))
			vm.say(11, 4 + vm.randomVariant(3));
		else if (!vm.flag(kSawMoose)) {
			vm.say(11);
			vm.setFlag(kSawMoose);
		} else
			vm.say(11, vm.randomVariant(vm.flag(kMetWazowski) ? 4 : 3));
		break;
	case 312: // Talk to the moose.
		if (vm.flag(kCutHead)) {
			vm.say(12, 4 + vm.randomVariant(2));
		} else {
			vm.approach(1588, 503, 7);
			if (vm.flag(kMetWazowski) && !vm.randomVariant(3)) {
				vm.say(12);
				vm.approach(1588, 503, 4);
				vm.say(12, 1);
			} else {
				vm.say(12, 2 + vm.randomVariant(2));
			}
		}
		break;
	case 313: // Inspect the coiled wire on the winch.
		if (vm.isDemo())
			return false;
		examineWire(vm);
		break;
	case 314: // Take the wire or operate the winch.
		if (vm.isDemo())
			return false;
		if (!vm.flag(kAteSushi)) {
			vm.say(14, vm.flag(kCheckedWire) ? 0 : 3);
			break;
		}
		if (!vm.flag(kCheckedWire))
			examineWire(vm);
		vm.approach(1217, 522, 1);
		vm.animate(52, 0, 25);
		vm.animate(52, 93, 111);
		vm.setPosition(1217, 522, 1);
		vm.say(14, vm.flag(kTriedWinch) ? 2 : 1);
		vm.setFlag(kTriedWinch);
		break;
	case 315: // Look at the gas tank.
		if (!vm.flag(kSawFuel))
			vm.approach(579, 533, 0);
		vm.say(15, vm.flag(kSawFuel));
		vm.setFlag(kSawFuel);
		break;
	case 316: // Take the gas tank.
		vm.say(16);
		vm.approach(579, 533, 0);
		vm.reach(6, 0);
		vm.changeFlag(kTookGasTank);
		vm.receive(kGasTank, 16, 1);
		break;
	case 317: // Look at the engine.
	case 318: // Repair the engine.
		if (vm.flag(kFixedTruck)) {
			vm.say(18, 2);
		} else {
			if (action == 318 || !vm.flag(kSawEngine))
				vm.say(action == 317 ? 17 : 18, action == 317 ? 2 : 1);
			vm.approach(1217, 522, 1);
			vm.animate(54, 0, 67);
			vm.setPosition(1217, 522, 1);
			vm.say(17, action == 317 && vm.flag(kSawEngine) ? 4 : 3);
			vm.setFlag(kSawEngine);
		}
		break;
	case 319: // Look at the pickup truck.
	case 326: // Walk towards the trees.
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 321: // Look at the firewood.
	case 324: // Sit on the bench.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 322: // Take some firewood.
		if (!vm.has(kFirewood))
			vm.approach(693, 561, 1);
		vm.say(22, vm.has(kFirewood));
		break;
	case 323: // Look at the bench.
		if (vm.position().x < 815 && vm.position().y < 556)
			vm.approach(750, 590, 1);
		vm.say(23, vm.randomVariant(2));
		break;
	case 325: // Look at the trees.
		vm.say(25, vm.flag(kSawTrees) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawTrees);
		break;
	case 330: // Prop up the hood with the hockey stick.
		if (!vm.flag(kTriedHood) || vm.flag(kHoodOpen)) {
			vm.say(30, vm.randomVariant(2));
			break;
		}
		if (!vm.flag(kProppedHood))
			vm.say(30, 2);
		if (vm.flag(kClawOnStick)) {
			vm.say(30, vm.flag(kProppedHood) ? 6 : 5);
			vm.setFlag(kClawOnStick, 0);
			vm.give(kClaw);
		}
		vm.approach(1217, 522, 1);
		vm.animate(45, 0, 69);
		if (!vm.flag(kProppedHood))
			vm.say(30, 3);
		vm.animate(45, 70, 91);
		vm.changeFlag(kHoodOpen);
		vm.queueTake(kStick);
		vm.setPosition(1217, 522, 1);
		if (!vm.flag(kProppedHood))
			vm.say(30, 4);
		vm.setFlag(kProppedHood);
		break;
	case 332: // Try to cut off the moose's head with the knife.
		vm.say(32, vm.flag(kCutHead) || !vm.flag(kNeedDisguise));
		break;
	case 334: // Use the antlers on the winch.
		if (vm.flag(kCheckedWire) != 2) {
			vm.say(34);
		} else {
			if (!vm.flag(kTriedWinchAntlers)) {
				vm.say(34, 1);
				vm.delay(500);
				vm.setFlag(kTriedWinchAntlers);
			}
			vm.say(34, 2);
		}
		break;
	case 336: // Cut the hood with the chainsaw.
		vm.say(36, vm.randomVariant(2));
		break;
	case 338: // Fit the spark plug in the engine.
		vm.say(38);
		vm.approach(1217, 522, 1);
		vm.animate(47, 0, 92);
		vm.queueTake(kSparkPlug);
		vm.changeFlag(kFixedTruck);
		vm.setPosition(1217, 522, 1);
		vm.say(38, 1);
		break;
	case 339: // Siphon gasoline from the truck.
		if (!vm.has(kGasTank)) {
			vm.say(39, vm.flag(kTriedGas));
			vm.setFlag(kTriedGas);
		} else if (!vm.has(kPlasticTube)) {
			vm.say(39, vm.flag(kNeedTube) && vm.randomVariant(5) ? 3 : 2);
			vm.setFlag(kNeedTube);
		} else if (vm.flag(kFuelMix)) {
			vm.say(39, 7);
		} else {
			vm.say(39, 4);
			vm.approach(1490, 470, 5);
			vm.animate(50, 0, 17);
			vm.effect(104);
			vm.delay(4680);
			vm.say(39, 5);
			vm.animate(50, 18, 29);
			vm.changeFlag(kFuelMix, 1);
			vm.receive(kGasTank, 39, 6);
		}
		break;
	case 340: // Carve a name into the bench with the knife.
		vm.say(40, vm.randomVariant(2));
		break;
	case 331: // Cut off the moose's head with the chainsaw.
		if (!vm.flag(kNeedDisguise) || vm.flag(kCutHead)) {
			vm.say(31, vm.flag(kCutHead) ? 5 + vm.randomVariant(2) : 0);
			break;
		}
		if (!vm.isDemo() && !vm.flag(kTriedMoose))
			vm.getIdea();
		if (!vm.isDemo() && !vm.flag(kFueledSaw)) {
			if (!vm.flag(kTriedMoose))
				vm.say(31, 1);
			vm.say(31, vm.flag(kTriedMoose) ? 9 : 7);
			vm.setFlag(kTriedMoose);
			vm.setFlag(kCheckedSaw);
			break;
		}
		vm.say(31, vm.flag(kTriedMoose) ? 8 : 1);
		vm.approach(1600, 465, 5);
		vm.animate(48, 0, 64);
		vm.say(31, 2);
		vm.animate(48, 75, 105);
		vm.effect(105);
		vm.animate(48, 106, 174);
		vm.changeFlag(kCutHead);
		vm.showItem(kMooseHead);
		vm.say(31, 3);
		vm.beginInventoryAction(130, 204, 11);
		vm.hideItem(false);
		vm.showItem(kAntlers, 0, kMooseHead);
		vm.endInventoryAction();
		vm.say(31, 4);
		vm.hideItem();
		vm.setPosition(1600, 506, 5);
		vm.animate(49, 0, 42);
		vm.setPosition(1552, 506, 4);
		break;
	case 352: // Take the chainsaw in the demo.
		vm.say(52);
		vm.reach(4, 5);
		vm.changeFlag(kTookSaw);
		vm.showItem(kChainsaw);
		vm.say(52, 1);
		vm.effect(132);
		vm.say(52, 2);
		vm.hideItem();
		break;
	case 353: // Examine the bleach bottle in the demo.
		vm.say(53, vm.flag(kSawBleach) ? 1 : 0);
		vm.setFlag(kSawBleach);
		break;
	case 354: // Take the bleach in the demo.
		if (!vm.flag(kSawBleach)) {
			vm.approach(579, 533, 1);
			performAction(vm, 353);
			vm.delay(800);
		}
		vm.say(54);
		vm.approach(579, 533, 1);
		vm.reach(6, 3);
		vm.changeFlag(kTookBleach);
		vm.receive(kBleach, 54, 1);
		break;
	default:
		return false;
	}
	return true;
}

void Scene2070::drawTruck(RunawayEngine &vm, uint animation) {
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	// Frame zero shows the engine at rest.
	vm.drawGraphic(44, vm._overlayFrame);
	// The hood pauses while Brian changes his grip. Its cels are in a
	// separate bank shared by the three attempts to open or close it.
	uint hood = vm.flag(kHoodOpen) ? 49 : 0;
	if (animation == 20) {
		if (frame < 13 || frame >= 115)
			hood = 0;
		else if (frame < 42)
			hood = MIN<uint>(frame - 11, 11);
		else if (frame < 108)
			hood = MIN<uint>(frame - 30, 14);
		else
			hood = MIN<uint>(frame - 93, 20);
	} else if (animation == 45) {
		if (frame < 31)
			hood = CLIP<int>((int)frame + 11, 21, 33);
		else if (frame < 82)
			hood = CLIP<int>((int)frame - 24, 34, 43);
		else
			hood = MIN<uint>(frame - 38, 49);
	} else if (animation == 46) {
		if (frame < 44)
			hood = CLIP<int>(frame + 24, 50, 61);
		else
			hood = frame < 54 ? frame + 18 : 0;
	}
	vm.drawGraphic(12, hood);
	if (animation == 52) {
		// Brian can still test the winch after repairing the engine, until he starts it.
		if (vm._overlayFrame)
			vm.drawGraphic(53, frame);
		else
			vm.drawGraphic(51, frame < 93 ? frame : frame - 67);
	} else if (animation == 56 || vm._entry == 2075) {
		const uint winch = animation == 56 ? frame : vm._overlay;
		vm.drawGraphic(56, winch);
		vm.drawGraphic(57, winch);
		if (animation == 56)
			vm.drawGraphic(55, MIN<uint>(frame, 49));
	} else {
		vm.drawGraphic(51);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
