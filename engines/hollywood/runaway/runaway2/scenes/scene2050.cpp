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

class Scene2050 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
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
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"LADDER", {360, 563}, {495, 600}, 301, 302, 0, -1, 4, 4, "GO DOWN THE LADDER"},
	{"DOOR", {648, 469}, {720, 450}, 303, 304, 0, -1, 4, 4, "GO OUT"},
	{"GUITAR", {594, 452}, {560, 440}, 305, 306, 0, 0, 1, 2, "PLAY THE #"},
	{"SIGN HANGING ON DOOR", {648, 469}, {720, 450}, 307, 308, 0, 0, 1, 2, nullptr},
	{"FIREWOOD", {465, 464}, {465, 435}, 309, 310, 0, 0, 1, 2, nullptr},
	{"HOCKEY STICK", {540, 457}, {540, 420}, 311, 312, 0, 1, 1, 2, nullptr},
	{"CHAINSAW", {385, 471}, {345, 440}, 313, 314, 0, 0, 1, 2, nullptr},
	{"BOTTLES", {675, 560}, {780, 590}, 315, 316, 0, 1, 1, 2, nullptr},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BOOTS", {}, {530, 420}, 319, 320, 0, 0, 1, 2, nullptr},
	{"BED", {}, {160, 485}, 321, 322, 0, 0, 1, 2, "USE #"},
	{"BOOK", {289, 565}, {239, 540}, 323, 324, 0, 0, 1, 2, nullptr},
	{"TRUNK", {646, 580}, {765, 590}, 325, 326, 0, 0, 1, 2, "OPEN #"},
	{"TEA KETTLE", {}, {350, 465}, 327, 328, 0, 0, 1, 2, nullptr},
	{"HEATER", {}, {350, 465}, 329, 330, 0, 0, 1, 2, "WARM UP HANDS BY THE HEATER"},
	{"COOKING UTENSILS", {}, {350, 465}, 331, 332, 0, 0, 1, 2, nullptr},
	{"FIREWOOD SHOVEL", {}, {465, 440}, 333, 334, 0, 0, 1, 2, nullptr},
};

const ItemAction kItems[] = {
	{kSalmon, 15, 338, "COOK # IN THE @"}, // Cook the salmon on the heater.
	{kStick, 15, 337, nullptr}, // Fuel the heater with the hockey stick.
	{kChopsticks, 15, 337, nullptr}, // Fuel the heater with the chopsticks.
	{kBambooMat, 15, 337, nullptr}, // Fuel the heater with the bamboo mat.
	{kOilCan, 15, 337, nullptr}, // Pour oil into the heater.
	{kFirewood, 5, 200, nullptr}, // Put the firewood back.
	{kFirewood, 10, 335, nullptr}, // Use the firewood on the boots.
	{kFirewood, 15, 337, nullptr}, // Put firewood in the heater.
	{kBottle, 3, 339, nullptr}, // Use the bottle on the guitar.
	{kBottle, 8, 340, "LEAVE THE BOTTLE WHERE IT IS"}, // Put the bottle back with the others.
	{kClaw, 13, 336, nullptr}, // Open the trunk with the bear claw.
	{kStick, 13, 336, nullptr}, // Open the trunk with the hockey stick.
	{kChainsaw, 13, 336, nullptr}, // Open the trunk with the chainsaw.
	{kChopsticks, 13, 336, nullptr}, // Open the trunk with the chopsticks.
	{kKnife, 13, 336, nullptr}, // Open the trunk with the knife.
};

const Response kResponses[] = {
	{325, 25}, // Look at the trunk.
	{329, 29}, // Look at the heater.
	{331, 31}, // Look at the cooking utensils.
	{333, 33}, // Look at the firewood shovel.
	{334, 34}, // Take the shovel.
	{337, 37}, // Try to fuel the heater.
	{338, 38}, // Cook the salmon on the heater.
};

void playGuitarTune(RunawayEngine &vm, uint sound) {
	vm.approach(594, 452, 7);
	vm.effect(sound);
	vm.animate(27, 0, 25);
	if (sound == 82) {
		vm.animate(27, 189, 272);
		vm.animate(27, 25, 18);
		vm.animate(27, 17, 0);
	} else if (sound == 85) {
		vm.animate(27, 86, 188);
		vm.animate(27, 25, 0);
	} else {
		vm.animate(27, 26, 70);
		vm.animate(27, 23, 23);
		vm.animate(27, 71, 84);
		vm.animate(27, 25, 24);
		vm.animate(27, 22, 0);
	}
	vm.setPosition(594, 452, 7);
}

void playGuitar(RunawayEngine &vm, bool bottle) {
	const byte played = vm.flag(kPlayedGuitar);
	if (bottle) {
		if (played < 2) {
			vm.say(39, 2);
			playGuitarTune(vm, 81);
			vm.approach(594, 452, 4);
			vm.say(6, 1);
			vm.say(6, 2);
			playGuitarTune(vm, 82);
			vm.say(39, 3);
			playGuitarTune(vm, 85);
			vm.say(6, 4);
			vm.approach(594, 452, 4);
			vm.say(6, 11);
			vm.setFlag(kPlayedGuitar, 3);
		} else if (!vm.flag(kTriedSlide)) {
			vm.say(39);
			playGuitarTune(vm, 85);
			vm.approach(594, 452, 4);
			vm.say(39, 1);
			vm.setFlag(kTriedSlide);
		} else {
			playGuitarTune(vm, 85);
		}
		return;
	}
	if (vm.flag(kAskedGuitar) && !vm.flag(kMetArchibald)) {
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.getIdea();
		vm.say(6, 7);
		vm.approach(594, 452, 7);
		vm.say(6, played ? 8 : 12);
		vm.animate(22, 0, 43);
		vm.effect(63);
		vm.effect(86);
		vm.animate(vm.has(kBambooMat) || vm.flag(kDeliveredMat) ? 20 : 6, 19, 0);
		if (!vm.flag(kTriedLamp))
			vm.effect(87);
		vm.delay(1400);
		if (!vm.flag(kTriedLamp)) {
			vm.say(6, 13);
			vm.effect(88);
			vm.delay(1650);
			vm.changeFlag(kTriedLamp);
		}
		vm.say(6, 14);
		vm.movie(23);
		vm.setFlag(kPlayedGuitar, MAX<byte>(3, played));
		vm.goTo(2044);
		return;
	}
	if (played >= 4) {
		const uint song = 83 + vm.randomVariant(2);
		if (song == 84 && vm.restoredContentEnabled())
			vm.say(6, 9);
		playGuitarTune(vm, song);
		if (song == 84) {
			vm.approach(594, 452, 4);
			vm.say(6, 10);
		}
		return;
	}
	if (played != 2)
		vm.say(6, played == 3 ? 5 : 2 * played);
	playGuitarTune(vm, 81 + played);
	if (played == 2)
		vm.say(6, 4);
	vm.approach(594, 452, 4);
	static const byte comments[] = {1, 3, 11, 6};
	vm.say(6, comments[played]);
	vm.setFlag(kPlayedGuitar, played + 1);
}

} // End of anonymous namespace

static const Hotspot kRoofDoor = {"DOOR", {648, 469}, {720, 450}, 303, 304, 0, -1, 1, 4, "OPEN DOOR"};

static const SceneGraphic kGraphics[] = {
	{6, RoomGraphic::kAnimation}, {15, RoomGraphic::kMask}, {16, RoomGraphic::kPatch}, {17, RoomGraphic::kPatch},
	{18, RoomGraphic::kPatch}, {19, RoomGraphic::kMask}, {20, RoomGraphic::kAnimation}, {24, RoomGraphic::kPatch},
	{25, RoomGraphic::kPatch}, {26, RoomGraphic::kMask}, {29, RoomGraphic::kAnimation}, {31, RoomGraphic::kPatch}
};

static const Scene2050 kTowerCabinScene;

const Room kScene2050 = {
	kTowerCabin, 1024, 600, 32, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kTowerCabinScene
};

void Scene2050::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(594, 452);
	vm._facing = 7;
	if (entry == 2051) {
		vm._position = Common::Point(360, 563);
		vm._facing = 3;
		vm.animate(8, 0, 25);
		if (!vm.flag(kEnteredTower)) {
			vm.say(0);
			vm.approach(594, 452, 7);
			vm.say(0, 1);
			vm.setFlag(kEnteredTower);
		}
	} else if (entry == 2052) {
		static const byte steps[] = {3, 15, 16, 0, 0, 0, 0};
		vm._position = Common::Point(648, 469);
		vm._facing = 5;
		vm._overlayFrame = 20;
		vm._audio.playEffect(64);
		vm._walk.startInPlace(vm._position, vm._facing, steps, ARRAYSIZE(steps));
		vm.waitForWalk();
	}
}

void Scene2050::advance(RunawayEngine &vm) const {
	// The door closes on the room timer while Brian finishes his stride.
	if (vm._overlayFrame)
		vm._overlayFrame = (vm._overlayFrame + 1) % 27;
}

void Scene2050::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light)
		memset(params.light, 70, 3);
}

void Scene2050::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool mat = vm.has(kBambooMat) || vm.flag(kDeliveredMat);
	if (vm.flag(kTookSaw)) vm.drawGraphic(17);
	if (vm.flag(kTookStick)) vm.drawGraphic(18);
	const bool closing = anim == 6 || anim == 20;
	uint door = vm._overlayFrame;
	if (anim == 12)
		door = frame > 9 ? frame - 9 : 0;
	else if (closing)
		door = frame;
	else if (anim == 22 && frame > 20)
		door = MIN<uint>(19, frame - 20);
	vm.drawGraphic(mat ? 20 : 6, door);

	if (anim == 27) {
		// During tuning the guitar changes pose independently of Brian's hands.
		uint guitar = frame + 2;
		if (frame >= 257 && frame < 260) {
			static const byte tuning[] = {20, 22, 21};
			guitar = tuning[frame - 257];
		} else if (frame >= 260) {
			guitar = frame - 1;
		} else if (vm._animationLast == 18 && frame >= 18 && frame <= 25) {
			static const uint16 lowering[] = {23, 24, 25, 26, 27, 273, 273, 272};
			guitar = lowering[frame - 18];
		}
		vm.drawGraphic(27, frame);
		vm.drawGraphic(29, guitar);
		if (frame <= (vm._reverseAnimation ? 12U : 13U))
			vm.drawGraphic(24);
	} else if (anim == 22 || closing) {
		if (!closing)
			vm.drawGraphic(22, frame);
		vm.drawGraphic(29, 0);
		if (anim == 22 && frame >= 34)
			vm.drawGraphic(25);
		vm.drawGraphic(24);
	} else {
		vm.drawGraphic(29, 1);
		vm.drawGraphic(24);
		vm.drawActor();
	}
	const bool ladder = anim == 8 || anim == 10;
	if (!ladder)
		vm.drawGraphic(31);
	if (anim == 27 || anim == 22 || closing)
		vm.drawGraphic(26);
	// The trunk mask also restores the bottle shelf from the background.
	vm.drawGraphic(19);
	if (vm.flag(kTookBottle))
		vm.drawGraphic(16);
	if (!ladder)
		vm.drawGraphic(15);
}

uint Scene2050::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 6 || vm._animation == 20)
		return 40;
	if (vm._animation == 27)
		return 80;
	return kAnimationFrameTime;
}

void Scene2050::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{8, 4, 363, 0, {11, 23}},
		{12, 4, 648, 0, {18, 26}},
		{22, 4, -1, 0, {6, 21, 30, 35, 40}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{10, 9, 80, 1}, {12, 14, 62, 1},
		{22, 20, 62, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene2050::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, 340 + (p.y - 470) * 115 / 110);
}

void Scene2050::adjustApproach(const RunawayEngine &, byte, uint action, HotspotApproach &walk) const {
	if (action == 339)
		walk.mode = 1;
}

const Hotspot *Scene2050::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 2 && !vm.flag(kVisitedRoof))
		return &kRoofDoor;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene2050::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 4 && vm.flag(kReadTowerSign))
		return vm._strings.translate("ORIENTAL SIGN");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene2050::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 4 && (vm.has(kBambooMat) || vm.flag(kDeliveredMat))) return 2;
	if (id == 6 && vm.flag(kTookStick)) return 0;
	if (id == 7 && vm.flag(kTookSaw)) return 0;
	if (id == 18) return vm.flag(kTookSaw) ? 15 : 7;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene2050::canSkipExit(const RunawayEngine &vm, byte id) const {
	return id == 1 || (id == 2 && vm.flag(kVisitedRoof));
}

const char *Scene2050::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && id == 1)
		return "LOOK DOWN";
	if (use && id == 3 && vm.flag(kPlayedGuitar) == 1 && !vm.flag(kAskedGuitar))
		return "TUNE THE GUITAR";
	if (use && id == 8 && vm.flag(kTookBottle))
		return "TAKE ANOTHER BOTTLE";
	return nullptr;
}

const char *Scene2050::itemCaption(const RunawayEngine &vm, byte id) const {

	if (id == 8 && vm._selected == kBottle && vm.flag(kSwitchedBottles))
		return "LEAVE THE BOTTLE WITH THE OTHER BOTTLES";
	return nullptr;
}

bool Scene2050::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look down the ladder.
		vm.say(1, vm.randomVariant(3));
		break;
	case 302: // Climb down the ladder.
		vm.approach(360, 563, 3);
		vm.animate(10, 0, 31);
		vm.goTo(2042);
		break;
	case 303: // Look at the roof door.
		vm.say(3, vm.flag(kVisitedRoof));
		break;
	case 304: // Open the door or step outside.
		if (!vm.flag(kVisitedRoof))
			vm.say(4);
		vm.approach(648, 469, 1);
		vm.animate(12, 0, 28);
		vm.goTo(2049);
		break;
	case 305: // Look at the guitar.
		if (!vm.flag(kSawGuitar)) {
			vm.say(5);
			vm.approach(594, 452, 7);
			vm.setFlag(kSawGuitar);
		}
		vm.say(5, vm.flag(kPlayedGuitar) ? 2 + vm.randomVariant(2) : 1);
		break;
	case 306: // Play or tune the guitar.
	case 339: // Use the bottle on the guitar.
		playGuitar(vm, action == 339);
		break;
	case 307: // Read the sign on the door.
		vm.say(7, vm.flag(kReadTowerSign));
		vm.setFlag(kReadTowerSign);
		break;
	case 308: // Take the sign.
		vm.say(8, vm.flag(kAskedSushiRecipe));
		vm.approach(648, 469, 1);
		vm.reach(5, 2);
		vm.receive(kBambooMat, 8, 2);
		break;
	case 309: // Look at the firewood.
		if (!vm.flag(kSawCabinWood)) {
			vm.approach(465, 464, 0);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.setFlag(kSawCabinWood);
		}
		vm.say(9);
		break;
	case 310: // Take some firewood.
		if (vm.has(kFirewood)) {
			vm.say(10, 1);
		} else {
			vm.say(10, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 2 : 0);
			vm.approach(465, 464, 0);
			vm.reach(4, 3);
			vm.receive(kFirewood, 10, 3);
		}
		break;
	case 311: // Look at the hockey stick.
		vm.say(11, vm.flag(kAskedStick) ? 2 : vm.flag(kSawStick));
		vm.setFlag(kSawStick);
		break;
	case 312: // Take the hockey stick.
		vm.say(12);
		vm.reach(5, 0);
		vm.changeFlag(kTookStick);
		vm.receive(kStick, 12, 1);
		break;
	case 313: // Look at the chainsaw.
		vm.say(13, vm.flag(kLookedAtSaw));
		vm.setFlag(kLookedAtSaw);
		break;
	case 314: // Take the chainsaw.
		vm.say(14);
		vm.say(14, 1);
		vm.approach(385, 471, 7);
		vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(14, 2);
		vm.say(14, 3);
		vm.reach(4, 0);
		vm.changeFlag(kTookSaw);
		vm.showItem(kChainsaw);
		vm.beginInventoryAction(138, 204, 13);
		vm.endInventoryAction();
		vm.say(14, 4);
		vm.hideItem();
		break;
	case 315: // Look at the bottles.
	case 316: // Take a bottle.
		if (action == 316 && vm.flag(kTookBottle)) {
			vm.say(16, 3);
			break;
		}
		if (!vm.flag(kSawBottles) || (action == 315 && vm.flag(kSawClaw) && vm.flag(kSawBottles) == 1)) {
			vm.say(15);
			vm.approach(675, 560, 3);
			vm.say(15, 1);
			vm.approach(675, 560, 4);
			vm.say(15, vm.flag(kSawClaw) ? 5 : 2);
			vm.setFlag(kSawBottles, vm.flag(kSawClaw) ? 2 : 1);
			if (action == 316)
				vm.approach(675, 560, 3);
		} else if (action == 315) {
			vm.say(15, vm.randomVariant(10) < 8 ? 3 : 4);
		}
		if (action == 316) {
			vm.say(16, !vm.flag(kKnowsBearScent));
			vm.reach(5, 5);
			vm.changeFlag(kTookBottle);
			vm.receive(kBottle, 16, 2, 3);
		}
		break;
	case 319: // Look at the boots.
		vm.say(19, vm.flag(kSawBoots) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawBoots);
		break;
	case 320: // Take the boots.
		vm.say(20, vm.flag(kTriedBoots));
		vm.setFlag(kTriedBoots);
		break;
	case 321: // Look at the bed.
	case 322: // Use the bed.
	case 336: // Try to force the trunk open.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 323: // Read the book.
	case 324: // Take the book.
		if (!vm.flag(kReadBook)) {
			if (vm.position() != kHotspots[12].approach) {
				vm.say(23);
				vm.approach(289, 565, 7);
			}
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(23, 1);
			vm.approach(289, 565, 4);
			vm.say(23, 2);
			vm.setFlag(kReadBook);
		} else if (action == 323) {
			vm.say(23, 3);
		}
		if (action == 324) {
			vm.say(24, vm.flag(kTriedBook) ? vm.randomVariant(2) : 0);
			vm.setFlag(kTriedBook);
		}
		break;
	case 326: // Open the trunk.
		if (!vm.flag(kCheckedTrunk)) {
			// The original checks the book's position for both inspections.
			if (vm.position() != kHotspots[12].approach) {
				vm.say(26);
				vm.approach(646, 580, 3);
			}
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(26, 1);
			vm.setFlag(kCheckedTrunk);
		} else {
			vm.say(26, 2);
		}
		break;
	case 327: // Look at the kettle.
		vm.say(27, vm.flag(kSawKettle));
		vm.setFlag(kSawKettle);
		break;
	case 328: // Take the kettle.
		vm.say(28, vm.flag(kTriedKettle) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedKettle);
		break;
	case 330: // Warm Brian's hands at the heater.
		if (vm.flag(kTriedHeater) < 2) {
			vm.say(30, vm.flag(kTriedHeater));
			vm.setFlag(kTriedHeater, vm.flag(kTriedHeater) + 1);
		} else {
			vm.say(30, vm.randomVariant(2));
		}
		break;
	case 332: // Take the cooking utensils.
		vm.say(32, !vm.flag(kAskedSushiRecipe) ? 1 : vm.flag(kAteSushi) ? 3 : 2);
		break;
	case 335: // Use the firewood on the boots.
		if (vm.flag(kAskedSushiRecipe)) {
			vm.say(35, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 3 : 2);
		} else {
			vm.say(35, vm.flag(kTriedWoodOnBoots));
			vm.setFlag(kTriedWoodOnBoots);
		}
		break;
	case 340: // Put the bottle back with the others.
		vm.say(40, vm.flag(kSwitchedBottles) ? 1 + vm.randomVariant(2) : 0);
		break;
	default:
		return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
