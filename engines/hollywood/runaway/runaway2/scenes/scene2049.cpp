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

class Scene2049 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override { updateTowerRoofBackground(vm); }
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point target) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override { walk.facing = id == 6 ? 3 : 1; }
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	SceneId speechRoom(const RunawayEngine &vm) const override { return kTower; }

private:
	static void advanceTowerRoof(RunawayEngine &vm);
	static void updateTowerRoofBackground(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {381, 465}, {415, 425}, 301, 302, 0, 1, 4, 4, "GO INTO THE CABIN"},
	{"LAMP", {487, 428}, {486, 475}, 303, 304, 0, -1, 1, 2, "TURN ON THE #"},
	{"ANEMOMETER", {}, {785, 475}, 305, 306, 0, -1, 1, 2, nullptr},
	{"BARREL", {597, 444}, {640, 475}, 307, 308, 0, 0, 1, 2, nullptr},
	{"PLASTIC TUBE", {597, 444}, {640, 475}, 309, 310, 1, 0, 1, 2, nullptr},
	{"BLEACH", {532, 435}, {544, 475}, 313, 314, 0, 1, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kPlasticTube, 4, 312, "LEAVE # ON THE @"}, // Put the plastic tube back on the barrel.
	{kNoItem, 4, 311, "LEAVE # ON THE @"}, // Leave an item on the barrel.
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{12, RoomGraphic::kMask}, {13, RoomGraphic::kPatch}, {16, RoomGraphic::kPatch}, {17, RoomGraphic::kPatch},
	{18, RoomGraphic::kPatch}, {19, RoomGraphic::kMask}, {20, RoomGraphic::kPatch}, {21, RoomGraphic::kPatch}
};

static const Scene2049 kTowerRoofScene;

const Room kScene2049 = {
	kTowerRoof, 1044, 620, 22, {10, 10, 10, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kTowerRoofScene
};

void Scene2049::enter(RunawayEngine &vm, uint) const {
	vm.setFlag(kVisitedTower);
	static const byte steps[] = {1, 2, 3, 15, 16, 0, 0, 0, 0};
	vm.setFlag(kVisitedRoof);
	vm._position = Common::Point(381, 465);
	vm._facing = 5;
	vm._npcFrame = 66;
	vm._overlayFrame = 21;
	vm._audio.playEffect(64);
	vm._walk.startInPlace(vm._position, vm._facing, steps, ARRAYSIZE(steps));
	vm.waitForWalk();
}

void Scene2049::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kTriedLamp || id == kTookTube || id == kTookBleach)
		updateTowerRoofBackground(vm);
}

void Scene2049::advance(RunawayEngine &vm) const {
	advanceTowerRoof(vm);
	if (vm._overlayFrame)
		vm._overlayFrame = (vm._overlayFrame + 1) % 30;
}

void Scene2049::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {56, 46, 60}, {70, 58, 75}, {85, 69, 90}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
	else
		RunawayScene::setupActor(vm, params, light);
}

void Scene2049::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint door = anim == 10 ? MAX<int>(0, (int)frame - 5) : vm._overlayFrame;
	vm.drawGraphic(8, door);
	vm.drawGraphic(6, vm._npcFrame);
	vm.drawActor();
	if (anim == 10 && frame >= 8)
		vm.drawGraphic(12);
	vm.drawGraphic(5);
	if (anim != 10 && anim != 14 && !vm.flag(kTookBleach))
		vm.drawGraphic(19);
}

void Scene2049::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{10, 4, 381, 0, {11, 17, 22}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{10, 6, 62, 1}, {14, 19, 75, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene2049::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(265, 195 + (p.x - 300) * 70 / 171);
}

void Scene2049::adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point) const {
	if (point.fromZone == 1) {
		// Brian walks towards the camera from the door despite moving up on screen.
		if (point.toZone != 1 || point.position.x > from.x)
			point.facing = 3;
		else if (point.position.x < from.x)
			point.facing = 7;
	}
}

byte Scene2049::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm.flag(kTookTube)) return 4;
	if (id == 6 && vm.flag(kTookBleach)) return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene2049::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 2 && vm.flag(kTriedLamp))
		return "TURN OFF THE #";
	return nullptr;
}

bool Scene2049::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the cabin door.
		vm.say(14, vm.randomVariant(2));
		break;
	case 302: // Enter the cabin.
		vm.animate(10, 0, 25);
		vm.goTo(2052);
		break;
	case 303: // Look at the lamp.
		vm.say(16, !vm.flag(kSawLamp) ? 0 : vm.flag(kTriedLamp) ? 2 : 1);
		vm.setFlag(kSawLamp);
		break;
	case 304: // Switch the lamp on or off.
		if (!vm.flag(kTriedLamp)) {
			vm.say(17);
			vm.approach(487, 428, 0);
			vm.animate(14, 0, 24);
			vm.changeFlag(kTriedLamp);
			vm.animate(14, 25, 39);
			vm.say(17, 1);
		} else {
			vm.say(17, vm.flag(kTriedLamp) == 1 ? 2 : 3);
			vm.setFlag(kTriedLamp, 2);
		}
		break;
	case 305: // Look at the anemometer.
		vm.moveHead(RunawayHeadMovement::kUp, 1);
		vm.say(18, vm.flag(kSawAnemometer) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawAnemometer);
		break;
	case 306: // Take the anemometer.
		vm.say(19);
		break;
	case 307: // Look at the barrel.
	case 308: // Take the barrel.
		if (!vm.flag(kCheckedBarrel)) {
			vm.approach(597, 444, 1);
			vm.say(20);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(20, 1);
			vm.setFlag(kCheckedBarrel);
		} else if (action == 307) {
			vm.say(20, 2);
		}
		if (action == 308) {
			vm.say(21, vm.flag(kCheckedBarrel) == 2 ? 1 + vm.randomVariant(2) : 0);
			vm.setFlag(kCheckedBarrel, 2);
		}
		break;
	case 309: // Look at the plastic tube.
		vm.say(22, vm.flag(kCheckedBarrel) ? vm.randomVariant(2) : 1);
		break;
	case 310: // Take the plastic tube.
		vm.say(23, vm.flag(kTriedGas));
		vm.approach(597, 444, 1);
		vm.reach(4, 4);
		vm.changeFlag(kTookTube);
		vm.receive(kPlasticTube, 23, 2);
		break;
	case 311: // Leave an item on the barrel.
	case 312: // Put the plastic tube back on the barrel.
		vm.say(action - 287, vm.flag(kFuelMix) != 0);
		break;
	case 313: // Look at the bleach.
		if (!vm.flag(kSawBleach)) {
			vm.say(26);
			vm.approach(532, 435, 3);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(26, 1);
			vm.setFlag(kSawBleach);
		} else {
			vm.say(26, 2);
		}
		break;
	case 314: // Take the bleach.
		vm.say(27);
		vm.reach(4, 0);
		vm.changeFlag(kTookBleach);
		vm.receive(kBleach, 27, 1);
		break;
	default:
		return false;
	}
	return true;
}

void Scene2049::advanceTowerRoof(RunawayEngine &vm) {
	if (!vm._npcFrame) {
		if (!vm.randomVariant(30)) {
			vm._audio.playEffect(65);
			vm._npcFrame = 1;
		}
	} else if (vm._npcFrame == 75 && vm.randomVariant(10)) {
		vm._npcFrame = 61;
	} else {
		if (vm._npcFrame == 120)
			vm._audio.playEffect(66);
		vm._npcFrame = (vm._npcFrame + 1) % 136;
	}
}

void Scene2049::updateTowerRoofBackground(RunawayEngine &vm) {
	// The doorframe and railing masks copy their pixels from the room background.
	if (vm.flag(kTookTube))
		vm._graphics[13].draw(vm._background, Common::Point());
	if (vm.flag(kTriedLamp)) {
		vm._graphics[16].draw(vm._background, Common::Point());
		if (!vm.flag(kTookTube))
			vm._graphics[17].draw(vm._background, Common::Point());
		vm._graphics[vm.flag(kTookBleach) ? 20 : 21].draw(vm._background, Common::Point());
	} else if (vm.flag(kTookBleach)) {
		vm._graphics[18].draw(vm._background, Common::Point());
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
