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

class Scene1110 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override { return 200; }
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override { walk.facing = id == 5 ? 5 : 7; }
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;

private:
	static void setQuicksandLevel(RunawayEngine &vm, bool upper);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ROCK", {317, 867}, {317, 867}, 304, 301, 0, -1, 1, 2, "CLIMB #"},
	{"QUICKSAND", {670, 945}, {720, 870}, 305, 303, 0, 0, 1, 2, "TOUCH THE #"},
	{"JUNGLE", {30, 925}, {0, 870}, 306, 307, 0, 3, 4, 4, "GO TO THE HYDROPLANE AREA"},
	{"END OF THE JUNGLE", {1635, 437}, {1640, 395}, 308, 309, 0, 3, 4, 4, "LEAVE THE JUNGLE"},
	{"ROCK", {796, 451}, {550, 550}, 310, 302, 0, 1, 4, 4, "GO DOWN TO THE QUICKSAND AREA"},
	{"GOGGLES", {887, 937}, {827, 893}, 311, 312, 0, 1, 1, 2, nullptr},
	{"AREA WHERE THE LEMUR WAS", {348, 895}, {348, 895}, 313, 323, 0, -1, 1, 2, "INSPECT #"},
	{"FALLEN TREE", {}, {568, 708}, 316, 317, 0, 0, 1, 2, "CLIMB ONTO THE #"},
	{"LEDGE", {}, {950, 700}, 318, 319, 0, 0, 1, 2, "CLIMB ONTO #"}
};

const ItemAction kItems[] = {
	{kSpray, 1, 322, "USE # ON @"}, // Spray the rock with anti-slip spray.
	{kMonkey, 3, 69, nullptr}, // Use the monkey on the path back to the plane.
	{kMonkey, 4, 69, nullptr}, // Use the monkey at the edge of the jungle.
	{kPuppy, 7, 329, "PUT # IN @"}, // Put Capote where the lemur was.
	{kGoggles, 2, 328, "THROW # INTO THE QUICKSAND"}, // Throw the goggles into the quicksand from below.
	{kGoggles, 5, 328, "THROW # INTO THE QUICKSAND"}, // Throw the goggles into the quicksand from the rock.
	{0, 2, 327, "THROW # INTO THE QUICKSAND"}, // Throw another item into the quicksand from below.
	{0, 5, 327, "THROW # INTO THE QUICKSAND"} // Throw another item into the quicksand from the rock.
};

void climbRock(RunawayEngine &vm) {
	if (!vm.flag(kSprayed)) {
		if (!vm.flag(kSlipped))
			vm.say(1);
		vm.approach(317, 867, 0);
		vm.say(1, vm.flag(kSlipped) ? 2 : 1);
		vm.animate(8, 0, 8);
		vm.effect(96);
		vm.animate(8, 9, 70);
		vm.setPosition(317, 867, 3);
		vm.say(1, 3 + vm.randomVariant(2));
		vm.setFlag(kSlipped);
		return;
	}
	vm.approach(317, 867, 0);
	if (!vm.flag(kCaughtMonkey))
		vm.say(1, !vm.flag(kAttacked) ? 5 : vm.flag(kAttackedAgain) ? 12 : 11);
	else if (!vm.flag(kCrossed))
		vm.say(1, 13);
	vm.animate(8, 0, 8);
	vm.effect(97);
	vm.animate(8, 9, 36);
	if (!vm.flag(kCaughtMonkey)) {
		vm.movie(2);
		vm.setPosition(396, 892, 5);
		vm.say(1, vm.flag(kAttacked) ? 10 : 8);
		vm.changeFlag(vm.flag(kAttacked) ? kAttackedAgain : kAttacked);
	} else {
		vm.movie(1);
		vm.setPosition(805, 451, 3);
		vm.changeFlag(kUpperLevel);
		vm.animate(24, 0, 18);
		if (!vm.flag(kCrossed))
			vm.say(1, 15);
		vm.setFlag(kCrossed);
	}
}

void climbDown(RunawayEngine &vm) {
	const byte jumps = vm.flag(kJumped);
	vm.moveHead(RunawayHeadMovement::kDown, 1);
	if (!jumps)
		vm.moveHead(RunawayHeadMovement::kDown, 1);
	vm.say(8, jumps);
	vm.animate(10, 0, 48);
	vm.animate(10, 49, 61, true);
	vm.say(8, 3);
	vm.delay(120);
	// The camera stays on the ledge until Brian jumps out of view.
	vm.effect(jumps ? 99 : 98);
	vm.animate(jumps ? 12 : 30, 0, 0, true);
	vm.panTo(100, 400, 200);
	if (!jumps) {
		vm.say(8, 4);
		vm.animate(30, 10, 51);
	} else {
		vm.delay(340);
		vm.animate(12, 1, 15);
	}
	vm.changeFlag(kUpperLevel, 0);
	vm.changeFlag(kJumped, MIN<int>(jumps + 1, 2));
	vm.setPosition(348, 903, 5);
	if (jumps == 1)
		vm.say(8, 5);
}

void getGoggles(RunawayEngine &vm) {
	if (!vm.flag(kSawGoggles))
		vm.say(9, 1);
	vm.say(10);
	vm.lockCamera(true);
	vm.approach(160, 928, 5);
	vm.effect(93);
	vm.showItem(kBranch);
	vm.say(10, 1);
	vm.hideItem();
	vm.approach(887, 937, 7);
	vm.lockCamera(false);
	vm.animate(18, 0, 133);
	vm.changeFlag(kTookGoggles);
	vm.showItem(kGoggles);
	vm.say(10, 2);
	vm.hideItem();
	vm.setFlag(kSawGoggles);
}

void trapLemur(RunawayEngine &vm) {
	if (!vm.flag(kAttacked)) {
		vm.sayGlobal(1);
		return;
	}
	if (vm.flag(kCaughtMonkey)) {
		vm.say(20, 12);
		return;
	}
	const bool water = vm.flag(kPuppyWater), whiskey = vm.flag(kPuppyWhiskey);
	if (!vm.flag(kUsedPuppy))
		vm.say(20);
	else if (whiskey)
		vm.say(20, 8);
	else
		vm.say(20, water && !vm.flag(kTriedWater) ? 4 : 6);
	vm.approach(159, 893, 3);
	if (!vm.flag(kUsedPuppy))
		vm.say(20, 1);
	vm.animate(22, 0, 39);
	vm.movie(whiskey ? 5 : water ? 4 : 3);
	vm.setPosition(45, 915, 3);
	vm.queueTake(kPuppy);
	vm.changeFlag(kPuppyWater, 0);
	if (whiskey) {
		vm.say(20, 9);
		vm.approach(390, 925, 0xff, false);
		vm.approach(390, 910, 0);
		vm.say(20, 10);
		vm.reach(4, 0);
		vm.changeFlag(kCaughtMonkey);
		vm.showItem(kMonkey);
		vm.say(20, 11);
		vm.hideItem();
		vm.approach(390, 910, 7);
		vm.say(20, 13);
		vm.reach(4, 0);
		vm.changeFlag(kPuppyWhiskey, 0);
		vm.showItem(kPuppy, 2);
		vm.say(20, 14);
		vm.hideItem();
	} else {
		vm.approach(190, 915, 3);
		vm.say(20, !vm.flag(kUsedPuppy) ? 3 : water && !vm.flag(kTriedWater) ? 5 : 7);
		if (water)
			vm.setFlag(kTriedWater);
	}
	vm.setFlag(kUsedPuppy);
}

} // End of anonymous namespace

static const Hotspot kClimbedRock = {"ROCK", {317, 867}, {317, 867}, 304, 301, 0, -1, 4, 4, "CLIMB TO THE LEDGE"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kPatch},
	{8, RoomGraphic::kAnimation}, {10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation},
	{14, RoomGraphic::kPatch}, {15, RoomGraphic::kMask}, {18, RoomGraphic::kAnimation},
	{26, RoomGraphic::kAnimation}, {32, RoomGraphic::kPatch}, {33, RoomGraphic::kPatch}
};

static const Scene1110 kQuicksandScene;

const Room kScene1110 = {
	kQuicksand, 1644, 1000, 34, {100, 0, 520, 400},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kQuicksandScene
};

void Scene1110::init(RunawayEngine &vm, bool restore) const {
	memcpy(vm._quicksandZones, vm._maps.data(), sizeof(vm._quicksandZones));
	setQuicksandLevel(vm, restore ? vm.flag(kUpperLevel) != 0 : vm._entry == 1112);
}

void Scene1110::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 1112) {
		vm._position = Common::Point(1635, 437);
		vm._facing = 5;
		vm.approach(1480, 438, 5);
		return;
	}
	vm._position = Common::Point(30, 925);
	vm._facing = 1;
	if (!vm.flag(kCaughtMonkey)) {
		vm.startWalk(210, 925, 1);
		vm.effect(90);
		vm.animate(16, 0, 31);
		vm.animate(16, 32, 90, true);
		vm.say(0, !vm.flag(kEnteredQuicksand) ? 0 : vm.flag(kAttacked) ? 6 : 4);
		vm.waitForWalk();
	} else {
		vm.approach(210, 925, 1);
	}
	if (!vm.flag(kEnteredQuicksand)) {
		vm.say(0, 1);
		vm.approach(400, 925, 1);
		vm.moveHead(RunawayHeadMovement::kUp, 1);
		vm.say(0, 2);
		vm.approach(670, 945, 0);
		vm.animate(20, 0, 38);
		vm.effect(94);
		vm.animate(20, 39, 69);
		vm.effect(95);
		vm.animate(20, 70, 93);
		vm.approach(670, 945, 4);
		vm.say(0, 3);
	} else if (vm.flag(kAttacked) && !vm.flag(kCaughtMonkey)) {
		vm.say(0, 7);
	} else if (vm._restoredContent && !vm.flag(kCaughtMonkey)) {
		vm.say(0, 5);
	}
}

void Scene1110::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kUpperLevel)
		setQuicksandLevel(vm, vm.flag(kUpperLevel) != 0);
}

void Scene1110::adjustCamera(RunawayEngine &vm) const {
	vm._camera.y = vm.flag(kUpperLevel) ? 0 : 400;
}

void Scene1110::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {60, 65, 65}, {70, 75, 75}, {72, 76, 76}, {74, 77, 77},
		{76, 78, 78}, {78, 80, 80}, {83, 84, 84}, {87, 87, 87}, {90, 90, 90}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
}

int Scene1110::speechPose(uint animation, uint frame) const {
	if (animation == 30 && !frame)
		return frame;
	return -1;
}

void Scene1110::draw(RunawayEngine &vm) const {
	const uint animation = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (!vm.flag(kTookGoggles) && animation != 18)
		vm.drawGraphic(18);
	if (vm.flag(kPuppyWhiskey) && !vm.has(kPuppy))
		vm.drawGraphic(vm.flag(kCaughtMonkey) ? 33 : 32);
	if (animation == 16) {
		vm.drawBrian();
		vm.drawGraphic(16, frame);
	} else {
		vm.drawActor();
	}
	if (animation == 28 && frame >= 40 && frame <= 90)
		vm.drawGraphic(26, frame - 39);
	vm.drawGraphic(4);
	vm.drawGraphic(15);
	vm.drawGraphic(5, 0, 55 - vm._camera.x / 8);
	vm.drawGraphic(6, 0, 130 - vm._camera.x / 4, 200 - vm._camera.y / 2);
	vm.drawGraphic(14, 0, -vm._camera.x / 3);
	vm.drawGraphic(7, 0, 210 - vm._camera.x / 2);
}

void Scene1110::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{8, 1, -1, 0, {45, 47, 62, 70}},
		{10, 1, -1, 0, {4, 10, 15, 17, 32, 40, 45}},
		{12, 1, -1, 0, {0}},
		{18, 1, -1, 0, {38, 41, 50, 53, 120, 132}},
		{20, 1, 670, 0, {6, 16}},
		{22, 1, -1, 0, {6, 14}},
		{24, 1, -1, 0, {13}},
		{28, 1, -1, 0, {50}},
		{30, 1, -1, 0, {25, 38, 40, 49}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	if (vm._animation == 16) {
		static const struct {
			byte frame, sample, volume;
		} calls[] = {
			{6, 23, 77}, {32, 22, 77}, {53, 23, 77}, {58, 24, 77}, {74, 23, 51}, {82, 22, 26}
		};
		for (const auto &call : calls) {
			if (first <= call.frame && call.frame <= last)
				vm._audio.playAt(call.sample, 460, 912, 0, call.volume);
		}
	}
}

const Hotspot *Scene1110::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm.flag(kCrossed))
		return &kClimbedRock;
	return RunawayScene::hotspot(vm, id);
}

byte Scene1110::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (vm.flag(kUpperLevel)) {
		if (id == 1 || id == 11)
			return 5;
		if (id == 8 || id == 9)
			return 0;
	} else {
		if (id == 5)
			return 0;
		if (id == 11)
			return 8;
	}
	if (id == 6 && vm.flag(kTookGoggles))
		return 2;
	if (id == 7 && vm.flag(kCaughtMonkey) && !(vm._restoredContent && vm._selected == kPuppy))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene1110::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && vm.flag(kCrossed)) || id == 3 || id == 4 || (id == 5 && vm.flag(kJumped) == 2);
}

const char *Scene1110::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 5 && !use)
		return "LOOK DOWN";
	if (id == 6 && !vm.flag(kSawGoggles))
		return use ? "GRAB FLOATING OBJECT FROM THE QUICKSAND" : "LOOK AT FLOATING OBJECT IN QUICKSAND";
	if (id == 6)
		return use ? "GET OTTO'S GOGGLES" : "LOOK AT OTTO'S GOGGLES";
	return nullptr;
}

bool Scene1110::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Climb the rock to the ledge.
	case 302: // Climb back down to the quicksand.
		if (vm.skippingExit()) {
			vm.changeFlag(kUpperLevel, action == 301);
			if (action == 301)
				vm.setPosition(805, 451, 3);
			else
				vm.setPosition(348, 903, 5);
		} else if (action == 301) {
			climbRock(vm);
		} else {
			climbDown(vm);
		}
		break;
	case 303: // Touch the quicksand.
		vm.say(4, vm.randomVariant(2));
		break;
	case 304: // Look at the rock from below.
		vm.say(2, !vm.flag(kSlipped) ? 0 : !vm.flag(kSprayed) ? 1 : vm.flag(kAttacked) ? 3 : 2);
		break;
	case 305: // Look at the quicksand.
	case 311: // Identify the floating goggles.
		if (vm.flag(kTookGoggles)) {
			vm.say(3, 2 + vm.randomVariant(2));
		} else if (!vm.flag(kSawGoggles)) {
			vm.say(action == 305 ? 3 : 9);
			vm.approach(887, 937, 7);
			vm.say(9, 1);
			vm.setFlag(kSawGoggles);
		} else if (action == 305) {
			vm.say(3, 1);
		} else {
			vm.say(9, 2 + vm.randomVariant(2));
		}
		break;
	case 306: // Look back towards the hydroplane.
		vm.say(5);
		break;
	case 307: // Return to the hydroplane.
		vm.setFlag(kEnteredQuicksand);
		vm.goTo(1052);
		break;
	case 308: // Look towards the end of the jungle.
		vm.say(6, vm.flag(kEnteredBridge));
		break;
	case 309: // Leave the jungle.
		vm.setFlag(kEnteredQuicksand);
		vm.goTo(1091);
		break;
	case 310: // Look down from the rock.
		vm.say(7, vm.flag(kJumped) != 0);
		break;
	case 312: // Take Otto's goggles.
		getGoggles(vm);
		break;
	case 313: // Look where the lemur was.
		vm.say(11, vm.flag(kEnteredQuicksand));
		break;
	case 316: // Look at the fallen tree.
		vm.say(13, vm.flag(kCrossed));
		break;
	case 317: // Climb onto the fallen tree.
		vm.say(14);
		break;
	case 318: // Look at the ledge.
		vm.say(15, vm.flag(kCrossed));
		break;
	case 319: // Climb onto the ledge.
		if (vm.flag(kCrossed)) {
			vm.say(16, 2);
			break;
		}
		if (!vm.flag(kSawLedge)) {
			vm.approach(933, 935, 0);
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.approach(933, 935, 3);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
		}
		vm.say(16, vm.flag(kSawLedge));
		vm.setFlag(kSawLedge);
		break;
	case 322: // Spray the rock with anti-slip spray.
		if (!vm.flag(kSlipped) || vm.flag(kSprayed)) {
			vm.say(17, vm.flag(kSprayed) ? 3 : 0);
		} else {
			vm.say(17, 1);
			vm.approach(317, 867, 0);
			vm.animate(28, 0, 14);
			vm.effect(91);
			vm.animate(28, 15, 26);
			vm.effect(100);
			vm.animate(28, 27, 36);
			vm.effect(92);
			vm.animate(28, 37, 78);
			vm.effect(101);
			vm.animate(28, 79, 100);
			vm.say(17, 2);
			vm.setFlag(kSprayed);
		}
		break;
	case 323: // Inspect the lemur's hiding place.
		vm.approach(348, 895, 0xff);
		vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(12);
		if (vm.flag(kEnteredQuicksand)) {
			vm.delay(1000);
			vm.say(12, 1);
		}
		break;
	case 327: // Throw an item into the quicksand.
	case 328: // Throw the goggles into the quicksand.
		if (vm.randomVariant(100) < (action == 327 ? 50 : 30))
			vm.sayGlobal(4);
		else
			vm.say(action == 327 ? 18 : 19);
		break;
	case 329: // Put Capote where the lemur was.
		trapLemur(vm);
		break;
	default:
		return false;
	}
	return true;
}

void Scene1110::setQuicksandLevel(RunawayEngine &vm, bool upper) {
	// The two paths overlap on screen. Only the current level participates in pathfinding.
	vm.setFlag(kUpperLevel, upper);
	for (uint i = 0; i < ARRAYSIZE(vm._quicksandZones); ++i) {
		const byte zone = vm._quicksandZones[i];
		vm._maps[i] = (zone >= 4) == upper ? zone : 0;
	}
	vm._camera = upper ? Common::Point(256, 0) : Common::Point(100, 400);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
