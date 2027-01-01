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

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

class Scene2080 final : public RunawayScene {
public:
	bool loadExtraGraphics(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void advance(RunawayEngine &vm) const override;
	void afterCommands(RunawayEngine &vm, uint elapsed) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	bool readyForAnimation(RunawayEngine &vm) const override;
	void startAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const override { animationCues(vm, first, last); }
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	void adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point target) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;

private:
	static void sendWazowskiFishing(RunawayEngine &vm);
	static void advanceWazowski(RunawayEngine &vm);
};

static const Hotspot kDemoBottle = {"BOTTLE", {350, 495}, {365, 455}, 303, 304, 0, 0, 1, 2, nullptr};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOWNHILL", {0, 540}, {130, 540}, 301, 302, 0, -1, 4, 4, "GO DOWNHILL"},
	{"PROFESSOR SIMON'S HOUSE", {288, 545}, {140, 40}, 303, 304, 0, 3, 4, 4, nullptr},
	{"SHELTER", {1465, 749}, {1580, 310}, 305, 306, 0, -1, 4, 4, nullptr},
	{"PLANT", {596, 538}, {550, 495}, 307, 308, 0, 0, 1, 2, nullptr},
	{"BACKPACK", {433, 493}, {390, 475}, 309, 310, 0, 0, 1, 2, nullptr},
	{"SURVEILLANCE KIT", {418, 531}, {230, 535}, 311, 312, 0, 0, 1, 2, nullptr},
	{"WAZOWSKI", {418, 531}, {295, 505}, 313, 314, 0, 1, 1, 3, nullptr},
	{"BEAR CLAWS", {433, 493}, {390, 475}, 315, 316, 0, 0, 1, 2, nullptr},
	{"BOTTLE", {451, 499}, {390, 475}, 317, 318, 0, 0, 1, 2, nullptr},
	{"MOOSE HEAD", {0, 0}, {390, 475}, 319, 320, 0, 0, 1, 2, nullptr},
	{"JOSHUA", {}, {1265, 340}, 321, 322, 0, 0, 1, 3, nullptr},
};

const ItemAction kItems[] = {
	{kMooseHead, 5, 323, "PUT THE MOOSE HEAD IN THE BACKPACK"}, // Put the moose head in the backpack.
	{kMooseHead, 7, 326, "GIVE # TO WAZOWSKI"}, // Give Wazowski the moose head.
	{kBottle, 7, 327, "GIVE # TO WAZOWSKI"}, // Give Wazowski the bottle.
	{kBottle, 9, 324, "TRADE BOTTLES"}, // Swap the bottles.
	{kNoItem, 5, 325, "PUT # IN THE BACKPACK"}, // Put another item in the backpack.
	{kNoItem, 7, 328, "GIVE # TO WAZOWSKI"}, // Give Wazowski another item.
};

const Response kResponses[] = {
	{320, 20}, // Take the moose head.
	{323, 23}, // Put the moose head in the backpack.
	{330, 27}, // Give Wazowski the hockey stick in the demo.
};

const Topic kTopics[] = {
	{0, 0, 10, 0, 0, true, true},
	{0, 1, 15, 1, 1, false, true},
	{0, 2, 11, 2, 2, true, true},
	{0, 3, 11, 3, 3, false, true},
	{0, 4, 12, 4, 4, true, true},
	{0, 5, 22, 5, 5, false, true},
	{0, 6, 13, 6, 6, false, true},
	{0, 7, 14, 7, 7, false, true},
	{0, 8, 30, 8, 8, false, true},
	{0, 9, 255, 9, 9, true, false},
	{10, 0, 10, 10, 10, true, true},
	{10, 1, 10, 11, 11, true, true},
	{10, 2, 20, 13, 13, true, true},
	{10, 3, 21, 14, 14, true, true},
	{10, 4, 22, 15, 15, true, true},
	{10, 5, 0, 16, 16, true, false},
	{11, 0, 11, 17, 17, true, true},
	{11, 1, 11, 18, 18, true, true},
	{11, 2, 11, 19, 19, true, true},
	{11, 3, 11, 20, 20, true, true},
	{11, 4, 0, 21, 21, true, false},
	{12, 0, 12, 22, 22, true, true},
	{12, 1, 12, 23, 23, true, true},
	{12, 2, 0, 24, 24, true, false},
	{13, 0, 13, 25, 25, true, true},
	{13, 1, 13, 26, 26, true, true},
	{13, 2, 13, 27, 27, true, true},
	{13, 3, 13, 28, 28, true, true},
	{13, 4, 0, 29, 29, true, false},
	{14, 0, 14, 30, 30, true, true},
	{14, 1, 40, 31, 31, true, false},
	{15, 0, 255, 55, 55, true, true},
	{15, 1, 255, 58, 58, true, true},
	{15, 2, 255, 62, 62, true, true},
	{15, 3, 0, 65, 65, true, false},
	{20, 0, 20, 32, 32, true, true},
	{20, 1, 20, 33, 33, true, true},
	{20, 2, 20, 34, 34, true, true},
	{20, 3, 10, 35, 35, true, false},
	{21, 0, 21, 36, 36, true, true},
	{21, 1, 21, 37, 37, true, true},
	{21, 2, 21, 38, 38, true, true},
	{21, 3, 21, 39, 39, true, true},
	{21, 4, 21, 40, 40, true, true},
	{21, 5, 10, 41, 41, true, false},
	{22, 0, 22, 42, 42, true, true},
	{22, 1, 22, 43, 43, true, true},
	{22, 2, 10, 44, 44, true, false},
	{30, 0, 30, 49, 49, true, true},
	{30, 1, 30, 50, 50, true, true},
	{30, 2, 30, 51, 51, true, true},
	{30, 3, 30, 52, 52, true, true},
	{30, 4, 0, 53, 53, true, false},
	{40, 0, 40, 45, 45, true, true},
	{40, 1, 40, 46, 46, true, true},
	{40, 2, 40, 48, 48, true, true},
};

static byte lookoutWalkFacing(byte fromZone, byte toZone) {
	// On both slopes Brian approaches the camera as screen Y decreases.
	if (fromZone == 13 && toZone == 12)
		return 4;
	if (fromZone == 15 && toZone == 14)
		return 5;
	if (fromZone == 13 && toZone == 13)
		return 0;
	if (fromZone == 15 && toZone == 15)
		return 1;
	return 0xff;
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kMask},
	{10, RoomGraphic::kMask}, {11, RoomGraphic::kMask}, {12, RoomGraphic::kMask}, {13, RoomGraphic::kMask},
	{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation},
	{30, RoomGraphic::kAnimation}, {32, RoomGraphic::kAnimation}, {34, RoomGraphic::kAnimation},
	{36, RoomGraphic::kAnimation}, {38, RoomGraphic::kAnimation}, {40, RoomGraphic::kPackedAnimation},
	{41, RoomGraphic::kPackedAnimation}, {42, RoomGraphic::kPackedAnimation}, {43, RoomGraphic::kPackedAnimation},
	{44, RoomGraphic::kPackedAnimation}, {45, RoomGraphic::kAnimation}, {49, RoomGraphic::kPackedAnimation},
	{50, RoomGraphic::kPackedAnimation}
};

static const Scene2080 kLookoutScene;

const Room kScene2080 = {
	kLookout, 1672, 750, 51, {110, 10, 638, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kLookoutScene
};

bool Scene2080::loadExtraGraphics(RunawayEngine &vm) const {
	static const SceneGraphic lookoutFull[] = {
		{8, RoomGraphic::kAnimation}, {14, RoomGraphic::kMask}, {18, RoomGraphic::kPatch}
	};

	if (vm._demo)
		return true;
	if (!vm.loadBanks(lookoutFull, ARRAYSIZE(lookoutFull)))
		return false;
	// The foreground mask reads back the plant from the room background.
	if (vm.flag(kTookLeaf))
		vm._graphics[18].draw(vm._background, Common::Point());
	return true;
}

void Scene2080::enter(RunawayEngine &vm, uint entry) const {
	if (!vm._demo && entry != 2080)
		vm.setFlag(kWazowskiAway, 0);
	if (!vm._demo && entry == 2082) {
		vm._position = Common::Point(288, 545);
		vm._facing = 4;
		vm.approach(170, 450, 3);
		return;
	}
	vm._position = entry == 2080 ? Common::Point(418, 531) : entry == 2081 ? Common::Point(0, 540) : Common::Point(1465, 749);
	vm._facing = entry == 2080 ? 7 : entry == 2081 ? 3 : 5;
	if (entry == 2081) {
		vm.approach(200, 590, 3);
	} else if (entry != 2080 && !vm.flag(kMetWazowski)) {
		vm.approach(418, 531, 7);
		vm.perform(314);
	} else if (entry != 2080) {
		vm.approach(1345, 595, 5);
	}
}

void Scene2080::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kTookLeaf)
		vm._graphics[18].draw(vm._background, Common::Point());
}

void Scene2080::advance(RunawayEngine &vm) const {
	if (!vm.flag(kWazowskiAway) && vm._animation != 45 && vm._animation != 47 && vm._heldAnimation != 47 &&
			!(vm._heldAnimation == 45 && vm._heldFrame == 220))
		advanceWazowski(vm);
}

void Scene2080::afterCommands(RunawayEngine &vm, uint elapsed) const {
	if (vm.canSaveGameStateCurrently() && !vm._inventory && vm.flag(kWazowskiAway) && !vm.flag(kBearGone)) {
		if (elapsed >= vm._roomTimer) {
			vm._npcFrame = 0;
			vm._npcTalking = false;
			vm.animate(47, 198, 297, true);
			vm.reply(23, 14 + vm.randomVariant(3));
			vm.setFlag(kWazowskiAway, 0);
		} else {
			vm._roomTimer -= elapsed;
		}
	}
}

void Scene2080::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	RunawayScene::setupActor(vm, params, light);
	if (light == 1) {
		params.light[1] = 66;
		params.light[2] = 75;
	}
}

void Scene2080::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint tick = vm._roomTime / 80;
	const byte zone = vm.walkZone(vm._position);
	// The trail to Professor Simon's house runs behind the entire lookout.
	const bool behindPack = zone == 13 || vm._position.y < 460;
	const bool behindCamera = zone == 13 || vm._position.y < 496;

	const auto drawBrian = [&vm, anim]() {
		if (anim == 45 || anim == 47)
			vm.drawBrian();
		else
			vm.drawActor();
	};

	vm.drawGraphic(6);
	vm.drawGraphic(38, tick % 8);
	vm.drawGraphic(36, tick);
	if (!vm._demo && vm.flag(kAteSushi))
		vm.drawGraphic(8, tick);
	vm.drawFootprints();
	if (behindPack) {
		drawBrian();
		if (zone == 13)
			vm.drawGraphic(7);
	}

	vm.drawGraphic(12);
	if (anim == 26 && frame >= 10 && frame < 31)
		vm.drawGraphic(34, frame - 9);
	else
		vm.drawGraphic(30, (vm.flag(kGaveDisguise) && !vm.flag(kWazowskiAway)) || (anim == 26 && frame >= 31));
	vm.drawGraphic(24, anim == 28 && frame >= 39 && frame <= 48 ? 0 : 1);
	vm.drawGraphic(32, !vm.flag(kWazowskiAway));
	if (vm._demo)
		vm.drawGraphic(20, !vm.flag(kTookBottle));
	if (!behindPack && behindCamera)
		drawBrian();
	if (vm._position.y < 495 || zone == 13)
		vm.drawGraphic(vm.flag(kTookLeaf) ? 14 : 13);

	// The camera masks Wazowski even when Brian is in front of both of them.
	if (anim == 47 || vm._animation == 45 || (anim == 45 && frame == 220))
		vm.drawGraphic(anim, frame);
	else if (!vm.flag(kWazowskiAway)) {
		const bool speaking = vm._npcFrame == 170 && vm._speechIndex >= 0 && vm._npcSpeaking;
		vm.drawGraphic(45, speaking ? 248 + vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : vm._npcFrame);
		if (vm._npcFrame == 170 && vm._npcBlink && !speaking)
			vm.drawGraphic(45, 257);
	}
	vm.drawGraphic(22, vm._npcFrame >= 58 && vm._npcFrame <= 126 ? 0 : 1);
	vm.drawGraphic(11);
	if (!behindCamera)
		drawBrian();
	if (zone == 15)
		vm.drawGraphic(10);
	vm.drawGraphic(4, 0, 5 - vm._camera.x / 4);
	vm.drawGraphic(5, 0, 25 - vm._camera.x / 4);
}

bool Scene2080::readyForAnimation(RunawayEngine &vm) const {
	const RunawayEngine::Command &cmd = vm._commands.front();
	if (cmd.value == 45 && cmd.x == 206)
		return vm._npcFrame == 170;
	return true;
}

void Scene2080::startAnimation(RunawayEngine &vm) const {
	if (vm._animation == 45 && vm._animationFrame == 221)
		vm._npcHold = 10 + vm.randomVariant(5);
}

uint Scene2080::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 45 || vm._animation == 47)
		return 80;
	return kAnimationFrameTime;
}

void Scene2080::animationCues(RunawayEngine &vm, uint first, uint last) const {
	if (vm._animation != 47) {
		static const AnimationCue cues[] = {
			{26, 12, 113, 1}, {28, 43, 111, 1},
			{28, 45, 119, 1}, {28, 47, 111, 1}
		};
		vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
		return;
	}
	static const uint16 footsteps[] = {3, 11, 148, 154, 160, 165, 173, 180, 187, 194,
		203, 210, 217, 224, 231, 238, 245, 250, 278, 284, 290, 295};
	for (uint frame : footsteps) {
		if (first <= frame && frame <= last)
			vm.animationFootstep(3, 47, frame);
	}
	if (first <= 28 && last >= 28)
		vm._audio.playEffect(117);
	if (first <= 1 && last >= 1)
		vm.startFootprints(49, 80);
	if (first <= 216 && last >= 216)
		vm.startFootprints(50, 80);
}

bool Scene2080::turnToSpeak(RunawayEngine &vm) const {
	if (vm.flag(kWazowskiAway) || vm._animation == 47 || vm._heldAnimation == 47)
		return true;
	vm._npcTalking = true;
	if (vm._npcFrame < 151)
		vm._npcHold = 0;
	return vm._npcFrame == 170;
}

int Scene2080::actorHeight(const RunawayEngine &vm, Common::Point p) const {
	const byte zone = vm.walkZone(p);
	if (zone < 12)
		return 172.6667f + p.y * 0.2280702f;
	return zone < 14 ? 441.8759f - p.y * 0.4413793f : 506.0976f - p.y * 0.3414634f;
}

bool Scene2080::canWalkToZone(const RunawayEngine &vm, byte zone) const {
	return zone <= 11 && (vm.flag(kWazowskiAway) || (zone != 5 && zone != 6));
}

void Scene2080::adjustWaypoint(RunawayWalkWaypoint &point, Common::Point, Common::Point) const {
	point.facing = lookoutWalkFacing(point.fromZone, point.toZone);
}

void Scene2080::adjustApproach(const RunawayEngine &vm, byte, uint action, HotspotApproach &walk) const {
	if ((action == 302 && (!vm.flag(kVisitedRiver) || (vm.flag(kWazowskiAway) && !vm.flag(kBearGone)))) ||
			(action == 306 && !vm.flag(kLeftLookout)))
		walk.mode = 0;
}

const Hotspot *Scene2080::hotspot(const RunawayEngine &vm, byte id) const {
	if (vm._demo && id == 2)
		return &kDemoBottle;
	return RunawayScene::hotspot(vm, id);
}

byte Scene2080::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (vm._demo && id == 2 && vm.flag(kTookBottle)) return 0;
	if (vm._demo && id == 4) return 0;
	if (id == 11 && !vm.flag(kAteSushi)) return 0;
	if (id == 7 && vm.flag(kWazowskiAway)) return 0;
	if (id == 14) return vm.flag(kWazowskiAway) ? 5 : 7;
	if (id == 15 || id == 10) return vm.flag(kGaveDisguise) && !vm.flag(kWazowskiAway) ? 10 : id == 15 ? 5 : 0;
	if (id == 8 && vm.flag(kWazowskiAway)) return 5;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene2080::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && vm.flag(kVisitedRiver) && (vm._demo || !vm.flag(kWazowskiAway) || vm.flag(kBearGone))) ||
			(id == 2 && !vm._demo) || (id == 3 && vm.flag(kLeftLookout));
}

Combination Scene2080::itemAction(const RunawayEngine &vm, byte id) const {
	if (vm._demo) {
		if (vm._selected == kStick && id == 7)
			return {330, "GIVE # TO WAZOWSKI"};
		if (vm._selected == kBottle && id == 5)
			return {329, "PUT # IN THE BACKPACK"};
	}
	return RunawayScene::itemAction(vm, id);
}

const char *Scene2080::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 4 && vm.flag(kTookLeaf))
		return "TEAR OFF ANOTHER LEAF FROM THE PLANT";
	return nullptr;
}

const char *Scene2080::itemCaption(const RunawayEngine &vm, byte id) const {

	if (id == 9 && vm._selected == kBottle && vm.flag(kSwitchedBottles))
		return "MAKE THE TRADE AGAIN";
	return nullptr;
}

bool Scene2080::performAction(RunawayEngine &vm, uint action) const {
	if (!vm.isDemo()) {
		if (action == 329)
			action = 325;
		else if (action == 330)
			action = 328;
	}
	switch (action) {
	case 301: // Look downhill.
		// The full game registers these descriptions but leaves Look unassigned.
		if (vm.isDemo() || vm.restoredContentEnabled())
			vm.say(1, vm.flag(kVisitedRiver));
		break;
	case 302: // Go downhill.
		if (!vm.isDemo() && vm.flag(kWazowskiAway) && !vm.flag(kBearGone)) {
			vm.say(2, 1 + vm.randomVariant(2));
			break;
		}
		if (!vm.flag(kVisitedRiver))
			vm.say(2);
		vm.approach(0, 540, 0xff, false);
		vm.goTo(vm.isDemo() ? 2031 : 2033);
		break;
	case 303: // Look at Professor Simon's house or the bottle in the demo.
		if (vm.isDemo())
			vm.say(52, vm.flag(kKnowsBearScent));
		else
			vm.say(3);
		break;
	case 304: // Go to Simon's house or take the bottle in the demo.
		if (!vm.isDemo()) {
			vm.goTo(2013);
			break;
		}
		if (!vm.flag(kWazowskiAway)) {
			vm.say(18);
			break;
		}
		vm.say(53);
		vm.approach(350, 495, 1);
		vm.reach(5, 4);
		vm.changeFlag(kTookBottle);
		vm.showItem(kBottle, 3);
		vm.say(53, 1);
		vm.say(53, 2);
		vm.hideItem();
		break;
	case 305: { // Look towards the shelter.
		const uint variants = vm.restoredContentEnabled() ? 3 : 2;
		vm.say(5, !vm.isDemo() && vm.flag(kLookedShelter) ? vm.randomVariant(variants) : 0);
		vm.setFlag(kLookedShelter);
		break;
	}
	case 306: // Return to the shelter.
		if (!vm.flag(kLeftLookout)) {
			vm.say(6);
			vm.setFlag(kLeftLookout);
		}
		vm.approach(1465, 749, 0xff, false);
		vm.goTo(2071);
		break;
	case 307: // Look at the plant.
		vm.say(7, vm.flag(kDeliveredLeaf) ? 2 : vm.flag(kAskedSushiRecipe));
		vm.setFlag(kSawLeaf);
		break;
	case 308: // Tear a leaf from the plant.
		if (vm.flag(kTookLeaf)) {
			vm.say(8, 4);
		} else {
			if (!vm.flag(kSawLeaf))
				vm.say(7, vm.flag(kAskedSushiRecipe));
			vm.say(8, vm.flag(kAskedSushiRecipe) ? 2 : 0);
			vm.approach(596, 538, 7);
			vm.animate(20, 0, 66);
			vm.animate(20, 9, 9);
			vm.changeFlag(kTookLeaf);
			vm.receive(kLeaf, 8, vm.flag(kAskedSushiRecipe) ? 3 : 1, 3);
			vm.animate(20, 8, 0);
		}
		break;
	case 309: // Look at the backpack.
	case 321: // Look at Joshua.
	case 325: // Put another item in the backpack.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 322: // Talk to Joshua.
		vm.say(22);
		break;
	case 310: // Take the backpack.
		vm.say(10, (vm.flag(kWazowskiAway) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 311: // Look at the surveillance kit.
		if (!vm.flag(kExaminedKit)) {
			vm.say(11);
			vm.approach(418, 531, 7);
			vm.say(11, 1);
			vm.setFlag(kExaminedKit);
		} else if (!vm.flag(kExaminedKitAgain)) {
			vm.say(11, 2);
			vm.setFlag(kExaminedKitAgain);
		} else {
			vm.say(11, 3);
		}
		break;
	case 312: // Take the surveillance kit.
		vm.say(12, vm.flag(kWazowskiAway) && vm.flag(kBearGone));
		break;
	case 313: // Look at Wazowski.
	case 327: // Give Wazowski the bottle.
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 314: // Talk to Wazowski.
		if (!vm.flag(kMetWazowski)) {
			for (uint i = 0; i < 24; i += 2) {
				vm.say(14, i);
				vm.reply(14, i + 1);
			}
			vm.setFlag(kMetWazowski);
		}
		vm.say(14, 24);
		vm.reply(14, 25);
		vm.converse();
		break;
	case 315: // Look at the bear claws.
		vm.say(15, vm.flag(kExaminedClaws));
		vm.setFlag(kExaminedClaws);
		break;
	case 316: // Take the bear claws.
		vm.say(16, vm.flag(kTriedClaws));
		vm.setFlag(kTriedClaws);
		break;
	case 317: // Look at the bottle.
		vm.say(17, vm.flag(kSwitchedBottles) ? 2 + vm.flag(kWazowskiAway) : vm.flag(kKnowsBearScent));
		break;
	case 318: // Take the bottle.
		if (vm.flag(kSwitchedBottles))
			vm.say(18, 1 + vm.flag(kWazowskiAway));
		else if (vm.restoredContentEnabled() && vm.flag(kKnowsBearScent) && vm.randomVariant(2))
			vm.say(54);
		else
			vm.say(18);
		break;
	case 319: // Look at the moose head.
		vm.say(19, vm.flag(kKnowsBearScent) ? vm.randomVariant(2) : 0);
		break;
	case 324: // Swap the bottles.
		if (vm.flag(kSwitchedBottles)) {
			vm.say(24, 4);
		} else if (!vm.flag(kKnowsBearScent)) {
			vm.say(24);
		} else if (!vm.flag(kWazowskiAway)) {
			vm.say(24, 1);
		} else {
			vm.say(24, 2);
			vm.approach(451, 499, 7);
			vm.animate(28, 0, 61);
			vm.changeFlag(kSwitchedBottles);
			vm.say(24, 3);
		}
		break;
	case 326: // Give Wazowski the moose head.
		if (!vm.flag(kHeadBleached)) {
			vm.say(26);
		} else if (!vm.flag(kHeadCut)) {
			vm.say(26, 1);
		} else {
			vm.say(26, 2);
			vm.approach(398, 493, 0);
			vm.animate(26, 0, 50);
			vm.queueTake(kMooseHead);
			vm.changeFlag(kGaveDisguise);
			vm.say(26, 3);
			vm.approach(418, 531, 7);
			vm.say(23, 1);
			vm.reply(23, 2);
			vm.say(23, 3);
			vm.animate(45, 206, 220);
			vm.reply(23, 4);
			vm.animate(45, 221, 228);
			vm.reply(23, 5);
			vm.say(23, 6);
			vm.reply(23, 7);
			vm.say(23, 8);
			if (vm.flag(kMadeHole)) {
				vm.say(23, 9);
				vm.reply(23, 10);
				sendWazowskiFishing(vm);
			} else {
				vm.reply(23, 17);
			}
		}
		break;
	case 328: // Give Wazowski another item.
		switch (vm.randomVariant(3)) {
		case 0: vm.say(28, 1); break;
		case 1: vm.sayGlobal(10); break;
		default: vm.sayGlobal(32, 1); break;
		}
		break;
	case 329: // Put the bottle in the backpack in the demo.
		vm.sayGlobal(11, 2);
		break;
	default:
		return false;
	}
	return true;
}

void Scene2080::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(0, !vm.flag(kGaveDisguise));
	vm.enableQuestion(1, vm.flag(kGaveDisguise) && vm.flag(kMadeHole) && !vm.flag(kBearGone));
	vm.enableQuestion(5, vm.flag(kSawClaw));
	if (vm._demo) {
		vm.enableQuestion(2, false);
		vm.enableQuestion(13, false);
		return;
	}
	const bool knowsArchibald = vm.flag(kAskedArchibald) && vm.flag(kAskedLocation) && vm.flag(kAskedMusic);
	vm.enableQuestion(2, !vm.flag(kAskedBears));
	vm.enableQuestion(3, vm.flag(kAskedBears));
	vm.enableQuestion(4, !vm.flag(kJoshuaTalks));
	vm.enableQuestion(7, vm.flag(kJoshuaTalks) && !vm.flag(kAskedSushiRecipe));
	vm.enableQuestion(8, knowsArchibald && !vm.flag(kAskedSushiRecipe));
	vm.enableQuestion(6, vm.flag(kAskedSushiRecipe));
	vm.enableQuestion(25, !vm.has(kChopsticks) && !vm.flag(kDeliveredSticks));
	vm.enableQuestion(26, !vm.has(kBambooMat) && !vm.flag(kDeliveredMat));
	vm.enableQuestion(27, !vm.has(kLeaf) && !vm.flag(kDeliveredLeaf));
	vm.enableQuestion(28, !vm.has(kSalmon) && !vm.flag(kDeliveredSalmon));
}

void Scene2080::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	if (vm._page == 0 && topic.slot == 9 && !vm.flag(kDinnerInvitation)) {
		if (vm._demo) {
			vm.reply(90, 71);
			vm.say(80, 71);
			vm.reply(90, 72);
			vm.say(80, 72);
		} else {
			vm.reply(90, 54);
			vm.say(80, 54);
		}
		vm.setFlag(kDinnerInvitation);
	}
	if (vm._page == 0 && topic.slot == 1 && !vm.flag(kKnowsBearScent)) {
		vm.reply(90, 66);
		vm.say(80, 66);
		vm.reply(90, 67);
		sendWazowskiFishing(vm);
		return;
	}
	vm.reply(90, vm.chapterFourAnswer(topic));
	if (!vm._demo) {
		switch (topic.question) {
		case 2: vm.setFlag(kAskedBears); break;
		case 34: vm.setFlag(kAskedStick); break;
		case 45: vm.setFlag(kAskedArchibald); break;
		case 46:
			vm.setFlag(kAskedLocation);
			if (vm._restoredContent)
				vm.say(80, 47);
			break;
		case 48: vm.setFlag(kAskedMusic); break;
		case 50: vm.setFlag(kAskedGuitar); break;
		default: break;
		}
		if (vm._page == 40 && vm.flag(kAskedArchibald) && vm.flag(kAskedLocation) && vm.flag(kAskedMusic))
			vm.enableQuestion(8);
	}
	if (vm._page == 10 && topic.slot == 1) {
		vm.say(80, 12);
		vm.reply(90, 12);
		vm.setFlag(kNeedDisguise);
	}
	if (vm._page == 10 && topic.slot == 4)
		vm.setFlag(kSawClaw);
	if (vm._page == 15 && topic.slot < 3) {
		const byte last[] = {57, 61, 64};
		for (uint j = topic.question + 1; j <= last[topic.slot]; ++j) {
			vm.say(80, j);
			vm.reply(90, j);
		}
		sendWazowskiFishing(vm);
	}
	if (topic.next != 255) {
		vm._page = topic.next;
		vm.converse(255);
	}
}

void Scene2080::sendWazowskiFishing(RunawayEngine &vm) {
	vm._roomTimer = (30 + vm.randomVariant(15)) * 1000;
	vm.animate(47, 0, 0);
	vm.changeFlag(kWazowskiAway);
	vm.animate(47, 1, 23, true);
	vm.say(23, 11);
	vm.animate(47, 24, 69, true);
	vm.reply(23, 12);
	vm.animate(47, 70, 197, true);
	vm.reply(23, 13);
	vm.changeFlag(kKnowsBearScent);
	if (vm.flag(kSwitchedBottles)) {
		vm.say(29, 1);
		vm.movie(19);
		vm.say(29);
		vm.changeFlag(kBearGone);
	}
}

void Scene2080::advanceWazowski(RunawayEngine &vm) {
	const uint frame = vm._npcFrame;
	static const byte footprintFrames[] = { 61, 127, 142, 157, 230 };
	for (uint i = 0; i < ARRAYSIZE(footprintFrames); ++i) {
		if (frame == footprintFrames[i])
			vm.startFootprints(40 + i, 80);
	}
	if (frame == 30 || frame == 38 || frame == 66 || frame == 125 || frame == 163 || frame == 168 || frame == 235 || frame == 240)
		vm.animationFootstep(3, 45, frame);
	if (frame == 78)
		vm._audio.playEffect(108 + vm.randomVariant(3));
	switch (frame) {
	case 0: {
		vm._npcDirection = 1;
		if (vm._npcTalking) {
			vm._npcFrame = 151;
			break;
		}
		const uint choice = vm.randomVariant(100);
		vm._npcFrame = choice < 50 ? 1 : choice < 70 ? 20 : choice < 80 ? 39 : choice < 90 ? 58 : choice < 95 ? 127 : 141;
		if (vm._npcFrame >= 127)
			vm._npcHold = 5 + vm.randomVariant(vm._npcFrame == 127 ? 50 : 60);
		break;
	}
	case 19: case 38: case 57: case 126: case 247:
		vm._npcFrame = 0;
		break;
	case 127: case 141:
		vm._npcFrame = vm._npcDirection < 0 ? 0 : frame + 1;
		break;
	case 140: case 150:
		if (vm._npcHold) {
			--vm._npcHold;
		} else {
			vm._npcDirection = -1;
			--vm._npcFrame;
		}
		break;
	case 169: case 205:
		vm._npcFrame = 170;
		vm._npcHold = (frame == 169 ? 5 : 10) + vm.randomVariant(5);
		break;
	case 170:
		vm._npcBlink = !vm._npcBlink && !vm.randomVariant(25);
		if (!vm._npcTalking) {
			vm._npcFrame = 229;
		} else if (vm._roomTime % 1000 < 80) {
			if (vm._npcHold)
				--vm._npcHold;
			else if (vm._speechIndex >= 0 && vm._npcSpeaking)
				vm._npcHold = 5 + vm.randomVariant(5);
			else
				vm._npcFrame = 190;
		}
		break;
	default:
		vm._npcFrame += vm._npcDirection;
		break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
