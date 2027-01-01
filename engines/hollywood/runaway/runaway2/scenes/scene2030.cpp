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

class Scene2030 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	void startAnimation(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;

private:
	static void advanceBear(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TOWER-TOP CABIN", {1206, 210}, {1160, 140}, 301, 302, 0, -1, 4, 4, nullptr},
	{"PROFESSOR SIMON'S HOUSE", {1328, 208}, {1665, 65}, 303, 304, 0, 3, 4, 4, nullptr},
	{"MOUNTAINSIDE", {1726, 579}, {1726, 579}, 305, 306, 0, 3, 4, 4, nullptr},
	{"TREE TRUNK", {627, 365}, {470, 380}, 307, 308, 0, 0, 1, 2, "CLIMB ONTO TREE TRUNK"},
	{"BEAR", {0, 0}, {470, 360}, 309, 310, 0, 0, 1, 2, "SCARE AWAY THE BEAR"},
	{"HOLE", {0, 0}, {465, 420}, 311, 312, 0, 0, 1, 2, "PUT YOUR HAND IN THE HOLE"},
	{"BEAR CLAW", {819, 435}, {700, 550}, 313, 314, 0, 0, 1, 2, nullptr},
	{"FROZEN RIVER", {0, 0}, {900, 3000}, 315, 316, 0, 0, 1, 4, nullptr},
};

const ItemAction kItems[] = {
	{kSalmon, 5, 1, "THROW # AT @"}, // Throw the salmon at the bear.
	{kSalmon, 6, 322, "THROW SALMON BACK INTO THE RIVER"}, // Throw the salmon back into the river.
	{kClaw, 5, 1, "THROW # AT @"}, // Throw the claw at the bear.
	{kClaw, 6, 330, nullptr}, // Use the bear claw in the hole.
	{kStick, 6, 320, "FISH WITH #"}, // Fish through the ice with the hockey stick.
	{kStick, 7, 328, "TAKE @ WITH THE #"}, // Reach the claw with the hockey stick.
	{kStick, 8, 327, "PLAY HOCKEY"}, // Play hockey on the ice.
	{kChainsaw, 8, 318, "MAKE A HOLE IN THE ICE"}, // Cut a hole in the ice with the chainsaw.
	{kGasTank, 8, 319, "BREAK ICE WITH #"}, // Break the ice with the gas tank.
	{kMooseHead, 8, 319, "BREAK ICE WITH #"}, // Break the ice with the moose head.
	{kAntlers, 6, 321, nullptr}, // Fish through the ice with the antlers.
	{kAntlers, 7, 329, "TAKE @ WITH THE #"}, // Reach the claw with the antlers.
	{kLeaf, 5, 1, "THROW # AT @"}, // Throw the leaf at the bear.
	{kBottle, 5, 331, nullptr}, // Use the bottle on the bear.
	{kOilCan, 6, 323, "POUR OIL INTO THE @"}, // Pour oil into the hole.
	{kWhistle, 5, 325, "CALL @ WITH THE #"}, // Call the bear with the whistle.
	{kPlasticTube, 6, 324, nullptr}, // Use the plastic tube in the hole.
	{kFirewood, 8, 319, "BREAK ICE WITH #"}, // Break the ice with the firewood.
	{kBleach, 6, 323, "POUR # INTO THE @"}, // Pour bleach into the hole.
	{kNoItem, 5, 317, "THROW # AT @"}, // Throw an item at the bear.
	{kNoItem, 6, 326, "THROW # DOWN THE @"}, // Throw an item down the hole.
};

const Response kResponses[] = {
	{313, 12}, // Look at the bear claw.
	{322, 23}, // Throw the salmon back into the river.
	{325, 26}, // Call the bear with the whistle.
	{331, 32}, // Use the bottle on the bear.
};

void leaveLog(RunawayEngine &vm) {
	vm.animate(10, 0, 49);
	vm.setPosition(627, 365, 1);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kMask}, {8, RoomGraphic::kMask},
	{14, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation}, {20, RoomGraphic::kAnimation},
	{24, RoomGraphic::kAnimation}, {33, RoomGraphic::kAnimation}, {37, RoomGraphic::kAnimation},
	{29, RoomGraphic::kPatch}, {30, RoomGraphic::kPatch}, {31, RoomGraphic::kPatch},
	{39, RoomGraphic::kAnimation}
};

static const Scene2030 kRiverScene;

const Room kScene2030 = {
	kRiver, 1756, 620, 41, {10, 10, 722, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kRiverScene
};

void Scene2030::init(RunawayEngine &vm, bool) const {
	if (vm.flag(kMadeHole))
		vm._npcFrame = 61;
}

void Scene2030::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 2030) {
		vm._position = Common::Point(819, 435);
		vm._facing = 5;
	} else if (vm._demo || entry == 2033) {
		vm._position = Common::Point(1726, 579);
		vm._facing = 7;
		vm.approach(1621, 537, 7);
	} else {
		vm._position = entry == 2031 ? Common::Point(1207, 211) : Common::Point(1327, 208);
		vm._facing = entry == 2031 ? 3 : 5;
		vm.approach(1240, 390, 5);
	}
	if (!vm.flag(kVisitedRiver))
		vm.say(0);
	vm.setFlag(kVisitedRiver);
}

void Scene2030::advance(RunawayEngine &vm) const {
	if (vm._riverFrame || !vm.randomVariant(10)) {
		if (vm._riverFrame == 75 && vm.randomVariant(10))
			vm._riverFrame = 61;
		else
			vm._riverFrame = (vm._riverFrame + 1) % 136;
	}
	if (vm._splashFrame)
		vm._splashFrame = (vm._splashFrame + 1) % 16;
	if (vm.flag(kMadeHole) && !vm.flag(kBearGone))
		advanceBear(vm);
	// The salmon lands on the ice and keeps flopping while Brian climbs down.
	if (vm._overlayFrame && !vm.flag(kCaughtSalmon)) {
		switch (vm._overlayFrame) {
		case 12: case 16: case 20: case 22: case 26: case 32: case 37: case 42: case 46: case 50:
			vm._audio.playEffect(47 + vm.randomVariant(3));
			break;
		default:
			break;
		}
		vm._overlayFrame = vm._overlayFrame == 84 ? 69 : vm._overlayFrame + 1;
	}
}

int Scene2030::speechPose(uint animation, uint frame) const {
	if ((animation == 12 && frame == 48) ||
			(animation == 18 && frame == 93) || (animation == 22 && (frame == 257 || frame == 281)) ||
			(animation == 35 && frame == 108))
		return frame;
	return -1;
}

void Scene2030::draw(RunawayEngine &vm) const {
	vm.drawGraphic(4, vm._riverFrame);
	vm.drawGraphic(20, vm.flag(kMadeHole));
	vm.drawGraphic(24, vm.flag(kBearGone) && !vm.flag(kTookClaw));
	vm.drawActor();
	if (vm.flag(kMadeHole) && !vm.flag(kBearGone))
		vm.drawGraphic(39, vm._npcFrame);
	if (vm._animation == 18 || vm._animation == 35) {
		const uint start = vm._animation == 18 ? 48 : 49;
		if (vm._animationFrame >= start && vm._animationFrame < start + 15)
			vm.drawGraphic(33, vm._animationFrame - start + 1);
	} else if (vm._splashFrame) {
		vm.drawGraphic(33, vm._splashFrame);
	}
	const bool salmon = vm._overlayFrame && !vm.flag(kCaughtSalmon);
	if (salmon)
		vm.drawGraphic(37, vm._overlayFrame);
	if (vm._position.y < 350 || salmon)
		vm.drawGraphic(6);
	if (vm._position.y < 300)
		vm.drawGraphic(7);
	if (vm._position.y < 400)
		vm.drawGraphic(8);
	vm.drawGraphic(29, 0, 400 - vm._camera.x / 2);
	vm.drawGraphic(30, 0, 120 - vm._camera.x / 6);
	vm.drawGraphic(31, 0, 20 - vm._camera.x / 6);
}

void Scene2030::startAnimation(RunawayEngine &vm) const {
	if (vm._animation == 12)
		vm.startFootprints(16, 60);
	else if (vm._animation == 10)
		vm.startFootprints(14, 60);
	else if (vm._animation == 35 && vm._animationFrame == 50)
		vm._overlayFrame = 1;
}

void Scene2030::animationCues(RunawayEngine &vm, uint first, uint last) const {
	if (vm._demo)
		return;

	static const AnimationCue cues[] = {
		{12, 9, 56, 4}, {12, 17, 56, 4}, {12, 24, 56, 4},
		{12, 32, 56, 4}, {12, 39, 56, 4},
		{10, 7, 56, 4}, {10, 12, 56, 4}, {10, 18, 56, 4}, {10, 32, 56, 4}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene2030::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y > 358 ? (p.y * 62 - 7814) / 94 : (p.y * 63 - 4959) / 115;
}

void Scene2030::adjustApproach(const RunawayEngine &vm, byte, uint action, HotspotApproach &walk) const {
	if (action == 302 && !vm.flag(kVisitedTower))
		walk.mode = 0;
}

Common::U32String Scene2030::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm.flag(kSawTower))
		return vm._strings.translate("WAZOWSKI'S CABIN");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene2030::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (vm._demo && (id == 1 || id == 2)) return 0;
	if (id == 6 && !vm.flag(kMadeHole)) return 8;
	if (id == 7 && (!vm.flag(kBearGone) || vm.flag(kTookClaw))) return 8;
	if (id == 5 || id == 9) return vm.flag(kMadeHole) && !vm.flag(kBearGone) ? 5 : id == 9 ? 4 : 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene2030::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && vm.flag(kVisitedTower)) || id == 2 || id == 3;
}

const char *Scene2030::itemCaption(const RunawayEngine &vm, byte id) const {

	if (id == 8 && vm._selected == kChainsaw && vm.flag(kMadeHole))
		return "MAKE ANOTHER HOLE IN THE ICE";
	return nullptr;
}

bool Scene2030::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the tower cabin.
		vm.say(2, vm.flag(kVisitedTower) ? 2 + vm.randomVariant(2) : vm.flag(kSawTower));
		vm.setFlag(kSawTower);
		break;
	case 302: // Go to the tower.
		if (!vm.flag(kVisitedTower)) {
			if (!vm.flag(kSawTower)) {
				vm.say(2);
				vm.setFlag(kSawTower);
			}
			vm.say(1);
		}
		vm.approach(1206, 210, 0xff, false);
		vm.goTo(2043);
		break;
	case 303: // Look at Professor Simon's house.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Return to Professor Simon's house.
		vm.goTo(2012);
		break;
	case 305: // Look towards the mountainside.
		vm.say(5, vm.flag(kWazowskiAway));
		break;
	case 306: // Go to the mountainside.
		vm.goTo(2081);
		break;
	case 307: // Look at the tree trunk.
		vm.say(6, vm.flag(kBearGone) ? 4 : vm.flag(kMadeHole) ? 2 + vm.randomVariant(2) : vm.flag(kSawLog));
		vm.setFlag(kSawLog);
		break;
	case 308: // Climb onto the trunk.
		if (vm.flag(kMadeHole) && !vm.flag(kBearGone)) {
			vm.say(7, 2 + vm.randomVariant(3));
			break;
		}
		vm.approach(627, 365, 5);
		if (!vm.flag(kMadeHole)) {
			vm.say(7, vm.flag(kTriedLog) ? 7 : 0);
			if (!vm.flag(kTriedLog))
				vm.say(7, 1);
		}
		vm.animate(12, 0, 48);
		if (vm.flag(kMadeHole))
			vm.say(7, vm.flag(kCaughtSalmon) ? 9 : vm.randomVariant(2) ? 5 : 10);
		else
			vm.say(7, vm.flag(kTriedLog) ? 8 : 6);
		leaveLog(vm);
		vm.setFlag(kTriedLog);
		break;
	case 309: // Look at the bear.
		vm.say(8, vm.flag(kSawBear) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kSawBear);
		break;
	case 310: // Scare the bear away.
		if (!vm.flag(kTriedScaringBear)) {
			vm.say(9, 1);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(9, 2);
			vm.setFlag(kTriedScaringBear);
		} else {
			vm.say(9, 3);
		}
		break;
	case 311: // Look into the hole in the ice.
		vm.say(10, vm.flag(kCaughtSalmon) ? 3 + vm.randomVariant(2) : vm.flag(kSawIceHole) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawIceHole);
		break;
	case 312: // Reach into the hole.
		if (vm.flag(kCaughtSalmon)) {
			vm.say(11, 3 + vm.randomVariant(2));
		} else if (vm.randomVariant(2)) {
			vm.say(11);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(11, 1);
		} else {
			vm.say(11, 2);
		}
		break;
	case 314: // Take the bear claw.
		vm.say(13, vm.randomVariant(2));
		break;
	case 315: // Look at the frozen river.
		vm.say(14, vm.flag(kMadeHole) ? 2 : vm.randomVariant(2));
		break;
	case 316: // Walk out onto the ice.
		vm.say(15, vm.randomVariant(3));
		break;
	case 317: // Throw an item at the bear.
		vm.say(16, vm.randomVariant(4));
		break;
	case 318: // Cut a hole in the ice with the chainsaw.
		if (vm.flag(kMadeHole)) {
			vm.say(17, vm.flag(kBearGone) ? 8 : 7);
		} else if (!vm.isDemo() && !vm.flag(kFueledSaw)) {
			if (!vm.flag(kTriedSaw)) {
				vm.say(17);
				vm.approach(627, 365, 5);
				vm.say(17, 1);
				vm.animate(12, 0, 48);
				vm.say(17, 2);
				leaveLog(vm);
				vm.setFlag(kTriedSaw);
			} else {
				vm.say(17, 3);
			}
			vm.setFlag(kCheckedSaw);
		} else {
			if (!vm.flag(kTriedSaw))
				vm.say(17);
			vm.approach(627, 365, 5);
			vm.say(17, vm.flag(kTriedSaw) ? 4 : 1);
			vm.animate(12, 0, 48);
			vm.effect(50);
			vm.animate(22, 0, 50);
			vm.effect(51);
			vm.animate(22, 51, 233);
			vm.effect(52);
			vm.animate(22, 234, 257);
			vm.changeFlag(kMadeHole);
			vm.say(17, 5);
			vm.animate(22, 267, 272);
			vm.effect(15);
			vm.animate(22, 273, 281);
			vm.say(17, 9);
			vm.animate(22, 291, 323);
			vm.setPosition(627, 365, 1);
			if (!vm.isDemo())
				vm.approach(756, 315, 5);
			vm.say(17, 6);
		}
		break;
	case 319: // Try to break the ice with a heavy object.
		vm.say(18, vm.flag(kMadeHole) ? 2 : vm.randomVariant(2));
		break;
	case 320: // Fish through the ice with the hockey stick.
		if (!vm.flag(kBearGone)) {
			vm.say(19, 6 + vm.randomVariant(2));
		} else if (vm.flag(kCaughtSalmon)) {
			vm.say(19, vm.flag(kAteSushi) ? 5 : 4);
		} else if (!vm.flag(kClawOnStick)) {
			if (!vm.flag(kTriedFishing)) {
				vm.approach(vm.position().x, vm.position().y, 4);
				vm.say(21);
			}
			vm.approach(627, 365, 5);
			vm.say(21, vm.flag(kTriedFishing) ? 3 : 1);
			vm.animate(12, 0, 48);
			vm.animate(18, 0, 47);
			vm.effect(53);
			vm.animate(18, 48, 93);
			vm.say(21, vm.flag(kTriedFishing) && vm.randomVariant(10) < 7 ? 4 : 2);
			vm.animate(18, 104, 130);
			leaveLog(vm);
			vm.setFlag(kTriedFishing);
		} else {
			vm.approach(627, 365, 5);
			vm.say(19, 1);
			vm.animate(12, 0, 48);
			vm.animate(35, 0, 49);
			vm.effect(53);
			vm.animate(35, 50, 108);
			vm.say(19, 2);
			vm.animate(35, 119, 145);
			leaveLog(vm);
			vm.approach(685, 346, 3);
			vm.reach(4, 3);
			vm.changeFlag(kCaughtSalmon);
			vm.showItem(kSalmon, 3);
			vm.say(19, 3);
			vm.hideItem();
			if (vm.isDemo()) {
				vm.say(50);
				vm.goTo(2063);
			}
		}
		break;
	case 321: // Fish through the ice with the antlers.
		vm.say(22, vm.flag(kCaughtSalmon) ? 2 : vm.flag(kTriedAntlers));
		vm.setFlag(kTriedAntlers);
		break;
	case 323: // Pour oil or bleach into the hole.
	case 326: // Throw an item down the hole.
	case 329: // Reach the claw with the antlers.
	case 330: // Use the bear claw in the hole.
		vm.say(action - 299, vm.randomVariant(2));
		break;
	case 324: // Use the plastic tube in the hole.
		if (vm.flag(kCaughtSalmon))
			vm.sayGlobal(25);
		else
			vm.say(25);
		break;
	case 327: // Play hockey on the ice.
		if (vm.flag(kClawOnStick))
			vm.sayGlobal(14);
		else
			vm.say(28, vm.randomVariant(2));
		break;
	case 328: // Reach the claw with the hockey stick.
		vm.say(29);
		vm.approach(819, 435, 5);
		vm.say(29, 1);
		vm.animate(26, 0, 47);
		vm.effect(54);
		vm.animate(26, 48, 84);
		vm.changeFlag(kTookClaw);
		vm.showItem(kClaw);
		vm.say(29, 2);
		vm.hideItem();
		vm.animate(26, 85, 97);
		break;
	default:
		return false;
	}
	return true;
}

void Scene2030::advanceBear(RunawayEngine &vm) {
	const uint frame = vm._npcFrame;
	const int x = vm._position.x;
	switch (frame) {
	case 0: case 175: vm._audio.playEffect(19); break;
	case 16: case 27: case 32: case 37: case 45: case 47: case 56:
		vm._audio.playEffect(56 + vm.randomVariant(4));
		break;
	case 258: case 352:
		vm._splashFrame = 1;
		vm._audio.playEffect(53);
		break;
	case 317: vm._audio.playEffect(18); break;
	case 385: vm._audio.playEffect(142); break;
	case 410: vm._audio.playEffect(143 + vm.randomVariant(2)); break;
	default: break;
	}

	switch (frame) {
	case 61: {
		if (x < 750) {
			vm._npcFrame = 126;
			break;
		}
		const uint choice = vm.randomVariant(100);
		if (choice < 45)
			vm._npcFrame = vm.randomVariant(100) < 60 ? 62 : 85;
		else if (choice < 60)
			vm._npcFrame = choice < 54 ? 244 : 338;
		break;
	}
	case 74:
		if (x < 750 || !vm.randomVariant(4))
			++vm._npcFrame;
		break;
	case 84: case 124: case 223: case 243: case 382:
		vm._npcFrame = 61;
		break;
	case 104: vm._npcDirection = 1; ++vm._npcFrame; break;
	case 105:
		if (x < 750 || !vm.randomVariant(4)) {
			vm._npcDirection = 1;
			++vm._npcFrame;
		}
		break;
	case 109:
		if (x < 750 || !vm.randomVariant(5)) {
			vm._npcDirection = 1;
			++vm._npcFrame;
		} else if (!vm.randomVariant(4)) {
			vm._npcDirection = -1;
			--vm._npcFrame;
		}
		break;
	case 106: case 107: case 108:
		vm._npcFrame += vm._npcDirection;
		break;
	case 146: case 456:
		vm._npcFrame = x < 700 ? 147 : x < 751 ? 428 : 235;
		break;
	case 168: case 487:
		vm._npcFrame = x < 680 ? 169 : x < 751 ? 457 : 224;
		break;
	case 195: vm._npcFrame = 384; break;
	case 421: vm._npcFrame = x < 751 ? 384 : 196; break;
	case 337: vm._npcFrame = 61; break;
	default: ++vm._npcFrame; break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
