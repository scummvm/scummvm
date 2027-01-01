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

class Scene3110 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 2 || id == 3; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BACK SIDE OF PANEL", {1068, 403}, {1050, 300}, 301, 302, 1, 1, 1, 4, "GO BEHIND THE PHOTO STAND"},
	{"END OF THE BEACH", {0, 650}, {210, 535}, 303, 304, 0, 3, 4, 4, "GO TOWARDS THE END OF THE BEACH"},
	{"BEACH", {1220, 400}, {1068, 403}, 305, 306, 0, 3, 4, 4, "GO TOWARDS THE BEACH"},
	{"PANEL", {0, 0}, {800, 190}, 307, 308, 0, 0, 1, 2, "PUSH PANEL"},
	{"DUMMY WITH CAMERA", {0, 0}, {308, 456}, 309, 310, 0, 0, 1, 2, "TAKE CAMERA FROM DUMMY"},
	{"PLATFORM", {1092, 420}, {580, 320}, 311, 312, -1, 0, 1, 2, "MOVE PLATFORM"},
	{"COIN SLOT", {0, 0}, {0, 0}, 332, 333, -1, -1, 1, 2, "PUT A FINGER IN THE SLOT"},
	{"PHOTO HOLDER", {0, 0}, {0, 0}, 334, 335, -1, -1, 1, 2, "PUT YOUR HAND INSIDE THE MACHINE"},
	{"INSTRUCTIONS", {0, 0}, {0, 0}, 336, 337, -1, -1, 1, 2, nullptr},
	{"LEAVE", {}, {}, 340, 340, -1, -1, 4, 4, "#"}
};

const ItemAction kItems[] = {
	{kLittleDemon, 4, 315, "TAKE A PICTURE OF # SURFING WITH THE HEADLESS GIRL"}, // Take a surfing photo of Little Demon.
	{kPhotoToken, 4, 316, nullptr}, // Use the photo token on the panel.
	{kAolani, 4, 317, "TAKE A PICTURE OF AOLANI"}, // Take a photo of Aolani.
	{kToolBox, 4, 318, nullptr}, // Use the toolbox on the panel.
	{kChalk, 4, 319, "WRITE ON THE PANEL"}, // Write on the panel with chalk.
	{kTalc, 4, 320, "FILL THE PANEL WITH TALCUM POWDER"}, // Cover the panel with talcum powder.
	{kSteelCable, 5, 322, "HOOK # UP TO @"}, // Hook the steel cable to the dummy.
	{kRope, 5, 324, "TIE @ USING THE #"}, // Tie the dummy with the rope.
	{kToolBox, 5, 325, "FIX @"}, // Fix the dummy with the toolbox.
	{kLittleDemon, 6, 326, "USE LITTLE DEMON WITH THE PLATFORM"}, // Send Little Demon under the platform.
	{kMetalDetector, 6, 327, nullptr}, // Search the platform with the metal detector.
	{kSteelCable, 6, 328, "HOOK THE STEEL CABLE TO THE PLATFORM"}, // Hook the steel cable to the platform.
	{kPhotoToken, 6, 329, "LEAVE THE TOKEN WHERE IT IS"}, // Put the token back under the platform.
	{kBogusLeg, 6, 314, nullptr}, // Use the bogus leg on the platform.
	{kToolBox, 6, 331, "FIX THE PLATFORM"}, // Fix the platform with the toolbox.
	{kSteelCable, 7, 339, "USE THE HOOK WITH THE SLOT"}, // Probe the slot with the cable hook.
	{kPhotoToken, 7, 338, "PUT THE TOKEN INTO THE SLOT"}, // Insert the photo token.
	{kBeerBottle, 6, 330, nullptr} // Use the beer bottle at the platform.
};

const Response kResponses[] = {
	{303, 3}, // Look towards the end of the beach.
	{305, 5}, // Look towards the beach.
	{315, 15}, // Take a surfing photo of Little Demon.
	{316, 16}, // Use the photo token on the panel.
	{318, 18}, // Use the toolbox on the panel.
	{319, 19}, // Write on the panel with chalk.
	{320, 20}, // Cover the panel with talcum powder.
	{324, 24}, // Tie the dummy with the rope.
	{325, 25}, // Fix the dummy with the toolbox.
	{329, 29}, // Put the token back under the platform.
	{331, 32}, // Fix the platform with the toolbox.
	{339, 40} // Probe the slot with the cable hook.
};

void lookAtPlatform(RunawayEngine &vm) {
	if (!vm.flag(kKnowsToken) || vm.flag(kGotToken)) {
		vm.say(11, vm.randomVariant(2));
		return;
	}
	vm.approach(1092, 420, 7);
	if (!vm.flag(kDemonOnStand))
		vm.say(11, vm.flag(kTestedPlatform) ? 5 : 2);
	vm.animate(29, 0, 18);
	if (vm.flag(kDemonOnStand)) {
		vm.effect(85);
		const bool repeat = vm.restoredContentEnabled() && vm.flag(kDemonOnStand) == 2 && !vm.has(kBeerBottle);
		vm.say(11, repeat ? 8 : 7);
		vm.setFlag(kDemonOnStand, 2);
	} else {
		vm.say(11, vm.flag(kTestedPlatform) ? 6 : 3);
	}
	vm.animate(29, 49, 66);
	if (!vm.flag(kTestedPlatform)) {
		vm.setPosition(1092, 420, 4);
		vm.say(11, 4);
		vm.setFlag(kTestedPlatform);
	}
}

void sendLittleDemon(RunawayEngine &vm) {
	if (!vm.flag(kKnowsToken)) {
		vm.say(26);
	} else if (vm.flag(kGotToken)) {
		vm.say(26, 14);
	} else {
		vm.say(26, 1);
		vm.approach(1092, 420, 7);
		vm.animate(25, 0, 28);
		vm.animate(25, 29, 99, true);
		vm.say(26, 2);
		vm.say(26, 3);
		vm.animate(25, 100, 139);
		vm.animate(25, 140, 158, true);
		vm.say(26, 4);
		vm.movie(320);
		vm.animate(25, 159, 178);
		vm.setPosition(1092, 420, 4);
		vm.say(26, 13);
		vm.queueTake(kLittleDemon);
		vm.changeFlag(kDemonOnStand);
	}
}

void retrieveToken(RunawayEngine &vm) {
	vm.approach(1092, 420, 7);
	vm.animate(29, 0, 18);
	vm.say(30);
	vm.animate(29, 19, 48);
	vm.movie(321);
	vm.queueTake(kBeerBottle);
	vm.animate(31, 0, 35);
	vm.receive(kPhotoToken, 30, 4);
	vm.changeFlag(kGotToken);
	vm.say(30, 5);
	vm.animate(31, 36, 112);
	vm.animate(31, 113, 132, true);
	vm.say(30, 6);
	vm.receive(kLittleDemon, 30, 7);
	vm.changeFlag(kDemonOnStand, 0);
}

void takePicture(RunawayEngine &vm) {
	if (!(vm.breakers() & kPhotoPower)) {
		if (vm.flag(kTriedToken)) {
			vm.say(39, 1 + vm.randomVariant(2));
		} else {
			vm.say(39);
			vm.say(39, 1);
			vm.setFlag(kTriedToken);
		}
		return;
	}
	vm.say(39, 3);
	vm.reply(39, 4, 24);
	vm.say(39, 5);
	vm.say(39, 6);
	vm.animate(23, 0, 32);
	vm.effect(201);
	vm.say(39, 7);
	vm.animate(19, 0, 25);
	vm.movie(290);
	vm.effect(204);
	vm.animate(21, 0, 15);
	vm.delay(500);
	vm.effect(205);
	vm.delay(1000);
	vm.effect(206);
	vm.animate(8, 10, 0);
	vm.movie(291);
	vm.animate(23, 33, 141);
	vm.say(39, 10);
	vm.animate(23, 142, 163);
	vm.say(39, 11);
	vm.queueTake(kPhotoToken);
	vm.receive(kSouvenir, 39, 12);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kPatch}, {14, RoomGraphic::kPatch}, {15, RoomGraphic::kAnimation},
	{17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation}, {21, RoomGraphic::kAnimation},
	{23, RoomGraphic::kAnimation}, {25, RoomGraphic::kAnimation}, {27, RoomGraphic::kAnimation},
	{29, RoomGraphic::kAnimation}, {31, RoomGraphic::kAnimation}, {33, RoomGraphic::kAnimation}
};

static const Scene3110 kPhotoStandScene;

const Room kScene3110 = {
	kPhotoStand, 1224, 700, 35, {100, 0, 100, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kPhotoStandScene
};

bool Scene3110::loadMap(RunawayEngine &vm) const {
	if (vm.flag(kBehindPanel))
		return vm.loadWalkMap(vm._archive, 12, false);
	return RunawayScene::loadMap(vm);
}

void Scene3110::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3111) {
		vm._position = Common::Point(0, 650);
		vm._facing = 3;
		vm.approach(225, 545, 1);
	} else {
		vm._position = Common::Point(1220, 400);
		vm._facing = 5;
		vm.approach(920, 490, 5);
	}
	if (!vm.flag(kVisitedStand)) {
		vm.say(0);
		vm.setFlag(kVisitedStand);
	}
}

void Scene3110::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kBehindPanel && !loadMap(vm))
		vm._error = Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 photo stand");
}

void Scene3110::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (bank == 21 || bank == 8) {
		// The dummy raises its camera as Brian poses and lowers it after the shutter.
		vm.drawGraphic(21, bank == 21 ? frame : 15);
		vm.drawGraphic(8, bank == 21 ? MIN<uint>(10, frame) : frame);
		return;
	}
	if (vm.flag(kBehindPanel) && bank != 19) {
		vm.drawGraphic(10);
		if (vm.breakers() & kPhotoPower) {
			vm.drawGraphic(14);
			const uint light = (vm._roomTime / 100) % 18;
			vm.drawGraphic(17, light > 9 ? 18 - light : light);
		} else {
			vm.drawGraphic(17);
		}
		vm.drawGraphic(15, bank == 23 && frame >= 11 && frame <= 32 ? 9 : 0);
		if (bank == 23)
			vm.drawGraphic(23, frame);
	} else if (bank == 25 || bank == 31) {
		// Brian holds his pose while Little Demon moves independently.
		const uint hold = bank == 25 ? 28 : 35;
		const uint end = bank == 25 ? 100 : 82;
		vm.drawGraphic(bank + 2, frame);
		vm.drawGraphic(bank, frame > hold && frame < end ? hold : frame);
	} else if (bank) {
		vm.drawGraphic(bank, frame);
	} else {
		vm.drawBrian();
	}
	vm.drawGraphic(8);
}

void Scene3110::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{4, 4, 1068, 403, {8, 17}},
		{6, 4, 1068, 403, {6, 13}},
		{6, 1, 1068, 403, {20, 26}},
		{19, 4, 1068, 403, {2, 7, 11, 17, 23}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{23, 10, 200, 1}, {23, 34, 202, 1},
		{23, 74, 207, 1}, {23, 142, 203, 1},
		{25, 18, 82, 1}, {25, 110, 83, 1},
		{29, 38, 213, 1}, {31, 11, 246, 1},
		{31, 42, 150, 3}, {31, 54, 150, 3}, {31, 64, 150, 3},
		{31, 67, 83, 1}, {31, 124, 250, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene3110::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y > 510 ? 410 + (p.y - 510) * 45 / 190 : 410 + (p.y - 510) * 95 / 150;
}

bool Scene3110::canWalkInRoom(const RunawayEngine &vm) const {
	return !vm.flag(kBehindPanel);
}

Common::U32String Scene3110::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm.flag(kSawPhotographer))
		return vm._strings.translate("ABORIGINAL PHOTOGRAPHER");
	return RunawayScene::hotspotName(vm, id);
}

const char *Scene3110::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && id == 2)
		return "LOOK TOWARDS THE END OF THE BEACH";
	if (!use && id == 3)
		return "LOOK TOWARDS THE BEACH";
	if (use && id == 5 && vm.flag(kSawPhotographer))
		return "TAKE THE CAMERA FROM THE NATIVE PHOTOGRAPHER";
	if (id == 6 && vm.flag(kKnowsToken))
		return use ? "LIFT PLATFORM" : "GO UNDER THE PLATFORM";
	if (id == 9)
		return use ? "REMOVE INSTRUCTIONS STICKER" : "READ INSTRUCTIONS";
	return nullptr;
}

const char *Scene3110::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 6 && vm._selected == kLittleDemon) {
		if (vm.flag(kGotToken))
			return "PUT # UNDER THE PLATFORM AGAIN";
		if (vm.flag(kKnowsToken))
			return "RELEASE LITTLE DEMON UNDER THE PLATFORM";
	}
	if (id == 6 && vm._selected == kBeerBottle && vm.flag(kDemonOnStand))
		return "GIVE LITTLE DEMON A TASTE OF HIS OWN MEDICINE";
	return nullptr;
}

bool Scene3110::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look behind the panel.
	case 302: // Go behind the photo stand.
		if (!vm.flag(kSawPanel)) {
			vm.say(1);
			vm.setFlag(kSawPanel);
		} else if (action == 301) {
			vm.say(1, 1);
		}
		if (action == 302) {
			vm.animate(4, 0, 19);
			vm.changeFlag(kBehindPanel);
			if (!(vm.breakers() & kPhotoPower) && !vm.flag(kSawUnlitStand)) {
				vm.say(2);
				vm.setFlag(kSawUnlitStand);
			}
		}
		break;
	case 304: // Go to the end of the beach.
		vm.approach(0, 650, 5);
		vm.goTo(3151);
		break;
	case 306: // Return to the beach.
		vm.approach(1220, 400, 1);
		vm.goTo(3152);
		break;
	case 307: // Examine the panel.
		vm.say(7, vm.has(kSouvenir) ? 3 : vm.randomVariant(2) + vm.flag(kKnowsToken));
		break;
	case 308: // Push the panel.
		vm.say(8);
		break;
	case 309: // Inspect the photographer dummy.
		vm.say(9, vm.flag(kSawPhotographer) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawPhotographer);
		break;
	case 310: // Take the dummy's camera.
		vm.say(10, vm.randomVariant(2));
		break;
	case 311: // Look at or under the platform.
		lookAtPlatform(vm);
		break;
	case 312: // Move or lift the platform.
		vm.say(12, vm.randomVariant(3));
		break;
	case 314: // Use the bogus leg on the platform.
		if (vm.flag(kKnowsToken))
			vm.say(14);
		else
			vm.sayGlobal(32, 1);
		break;
	case 317: // Take a photo of Aolani.
		vm.say(17);
		if (vm.restoredContentEnabled())
			vm.say(17, 1);
		break;
	case 322: // Hook the steel cable to the dummy.
		vm.say(22, !vm.flag(kBasementOpen));
		break;
	case 326: // Send Little Demon under the platform.
		sendLittleDemon(vm);
		break;
	case 327: // Search the platform with the metal detector.
		vm.say(27);
		break;
	case 328: // Hook the steel cable to the platform.
		vm.say(22, 1);
		break;
	case 330: // Use the beer bottle at the platform.
		retrieveToken(vm);
		break;
	case 332: // Look at the coin slot.
		vm.say(33);
		if (!vm.flag(kSawCoinSlot))
			vm.say(33, 1);
		vm.setFlag(kSawCoinSlot);
		break;
	case 333: // Put a finger into the slot.
		vm.say(34, vm.randomVariant(2));
		break;
	case 334: // Look in the photo holder.
		vm.say(35, vm.has(kSouvenir));
		break;
	case 335: // Reach into the machine.
		vm.say(36);
		break;
	case 336: // Read the instructions.
		// Brian reads the full instructions on the first look each time he goes behind the panel.
		vm.say(37, vm.flag(kBehindPanel) == 2 && vm.randomVariant(10) >= 2);
		vm.setFlag(kBehindPanel, 2);
		break;
	case 337: // Peel off the instructions.
		if (vm.randomVariant(2))
			vm.sayGlobal(1, 2);
		else
			vm.say(38);
		break;
	case 338: // Insert the photo token.
		takePicture(vm);
		break;
	case 340: // Leave the photo stand close-up.
		vm.changeFlag(kBehindPanel, 0);
		vm.animate(6, 0, 40);
		vm.setPosition(1068, 403, 3);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
