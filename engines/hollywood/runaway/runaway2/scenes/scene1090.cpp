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

#include "hollywood/runaway/runaway2/cutscene.h"

namespace Hollywood {
namespace Runaway2 {

class Scene1090 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override { advanceBridge(vm, true); }
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override { advanceBridge(vm, false); }
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override { return 270; }
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 4; }
	bool performAction(RunawayEngine &vm, uint action) const override;

private:
	static void advanceBridge(RunawayEngine &vm, bool entering);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"SIGN", {936, 383}, {1110, 160}, 301, 302, 1, 0, 1, 2, "REMOVE #"},
	{"END OF THE BRIDGE", {}, {1600, 220}, 303, 304, -1, -1, 1, 4, "CROSS BRIDGE"},
	{"BRIDGE", {906, 390}, {1600, 220}, 305, 304, 0, 0, 1, 4, "CROSS #"},
	{"JUNGLE", {20, 480}, {0, 390}, 306, 307, 0, 3, 4, 4, "RETURN TO THE JUNGLE"},
	{"GORGE", {953, 408}, {1250, 600}, 308, 309, 1, 1, 1, 4, "GO DOWN TO THE #"}
};

const ItemAction kItems[] = {
	{kLicense, 2, 1, "THROW # AT THE OTHER @"}, // Throw Otto's license across the bridge.
	{kMonkey, 4, 69, nullptr}, // Use the monkey on the jungle path.
	{kSlingshot, 2, 310, "USE THE # TO SHOOT AT THE OTHER @"}, // Shoot at the far end of the bridge with the slingshot.
	{kSpray, 3, 312, nullptr}, // Spray the bridge with anti-slip spray.
	{kSnowshoes, 3, 313, "CROSS THE @ WITH THE # ON"}, // Cross the bridge in snowshoes.
	{kBinoculars, 2, 314, "LOOK AT @ WITH THE #"}, // Look across the bridge with the binoculars.
	{0, 2, 311, "THROW # AT THE OTHER @"} // Throw an item across the bridge.
};

void readSign(RunawayEngine &vm) {
	vm.movie(9);
	vm.setPosition(936, 383, 5);
	vm.say(1, vm.flag(kReadSign) ? 2 : 1);
	vm.setFlag(kReadSign);
}

void lookIntoGorge(RunawayEngine &vm, uint row, uint variant) {
	vm.animate(16, 0, 11);
	vm.delay(360);
	vm.animate(16, 12, 17);
	vm.delay(300);
	vm.animate(16, 18, 23);
	vm.say(row, variant);
	vm.animate(16, 34, 40);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation},
	{20, RoomGraphic::kPatch}
};

static const Scene1090 kBridgeScene;

const Room kScene1090 = {
	kBridge, 1648, 600, 23, {100, 0, 624, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kBridgeScene
};

void Scene1090::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(35, 430);
	vm._facing = 5;
	if (!vm.flag(kEnteredBridge))
		vm.say(0);
	vm.approach(200, 430, 3);
	if (!vm.flag(kEnteredBridge)) {
		vm.say(0, 1);
		vm.approach(953, 408, 3);
		lookIntoGorge(vm, 0, 2);
		vm.approach(953, 408, 4);
		vm.say(0, 3);
		vm.setFlag(kEnteredBridge);
	}
}

void Scene1090::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light)
		memset(params.light, 90, 3);
}

int Scene1090::speechPose(uint animation, uint frame) const {
	if (animation == 16 && frame == 23)
		return frame;
	return -1;
}

void Scene1090::draw(RunawayEngine &vm) const {
	if (vm._animation == 20 || vm._heldAnimation == 20) {
		vm._screen.fillRect(Common::Rect(0, kRunawayViewportTop, kRunawayScreenWidth, kRunawayViewportTop + kRunawayViewportHeight), 0);
		vm.drawGraphic(20, 0, vm._camera.x, vm._camera.y);
		return;
	}
	for (int i = ARRAYSIZE(vm._bridgeFrames) - 1; i >= 0; --i)
		vm.drawGraphic(8 + 2 * i, vm._bridgeFrames[i]);
	const uint tick = vm._roomTime / 80 % 95;
	vm.drawGraphic(6, tick <= 48 ? tick : 95 - tick);
	vm.drawActor();
	vm.drawGraphic(4);
	vm.drawGraphic(5, 0, 50 - vm._camera.x / 2);
}

void Scene1090::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{16, 1, -1, 0, {4, 38}},
		{18, 1, -1, 0, {147, 155}},
		{18, 4, -1, 0, {167, 189, 213}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

void Scene1090::adjustApproach(const RunawayEngine &, byte id, uint action, HotspotApproach &walk) const {
	if (action == 314)
		walk.mode = -1;
	if (id == 5)
		walk.facing = 3;
}

bool Scene1090::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Read the sign.
		readSign(vm);
		break;
	case 302: // Remove the sign.
		vm.say(2, vm.flag(kReadSign) ? vm.randomVariant(2) : 2);
		break;
	case 303: // Look at the far end of the bridge.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Cross the bridge.
		if (vm.flag(kReadSign)) {
			vm.say(4, 1 + vm.randomVariant(2));
		} else {
			vm.say(4);
			vm.approach(936, 383, 1);
			readSign(vm);
		}
		break;
	case 305: // Look at the bridge.
		vm.say(5, vm.randomVariant(2));
		break;
	case 306: // Look back at the jungle.
		vm.say(6);
		break;
	case 307: // Return to the jungle.
		vm.goTo(1112);
		break;
	case 308: // Look down into the gorge.
	case 309: // Climb down into the gorge.
		lookIntoGorge(vm, action == 308 ? 7 : 8, vm.randomVariant(2));
		break;
	case 310: // Shoot at the far end of the bridge with the slingshot.
	case 311: // Throw an item across the bridge.
	case 312: // Spray the bridge with anti-slip spray.
		vm.say(action - 301);
		break;
	case 313: // Cross the bridge in snowshoes.
		vm.say(12, vm.flag(kReadBeforeShoes) ? 6 : 7);
		vm.delay(200);
		vm.say(12);
		if (vm.position().x < 906)
			vm.approach(906, 390, 1);
		vm.say(12, 1);
		vm.lockCamera(true);
		vm.approach(200, 420, 0xff, false);
		vm.say(12, 2);
		vm.animate(20, 0, 0, true);
		vm.say(12, 3);
		vm.setPosition(200, 420, 5);
		vm.say(12, 4);
		vm.approach(906, 390, 1);
		vm.say(12, 5);
		vm.effect(70);
		vm.animate(18, 0, 213);
		vm.queueTake(kSnowshoes);
		vm.movie(8);
		vm.goTo(9030);
		break;
	case 314: // Look across the bridge with the binoculars.
		vm.say(13);
		vm.approach(906, 390, 1);
		vm.animate(21, 0, 25);
		vm.movie(12);
		vm.animate(21, 26, 43);
		vm.say(13, 1 + vm.randomVariant(2));
		break;
	default:
		return false;
	}
	return true;
}

void Scene1090::advanceBridge(RunawayEngine &vm, bool entering) {
	static const uint chances[] = {180, 240, 100, 160};
	for (uint i = 0; i < ARRAYSIZE(vm._bridgeFrames); ++i) {
		uint &frame = vm._bridgeFrames[i];
		const uint count = vm._graphics[8 + 2 * i].frameCount();
		if (count < 2)
			frame = 0;
		else if (entering)
			frame = vm.randomVariant(chances[i]) ? 0 : vm.randomVariant(count - 1);
		else if (frame || !vm.randomVariant(chances[i]))
			frame = (frame + 1) % count;
	}
}

#ifdef USE_BINK
bool RunawayEngine::Cutscene::bridgeSign() {
	_scene = kBridge;
	// Hold the close-up while Brian reads the sign, then pull back.
	if (!openMovie("A09.001") || !play(10, 10))
		return false;
	say(100);
	return play(10, 165);
}
#endif

} // End of namespace Runaway2
} // End of namespace Hollywood
