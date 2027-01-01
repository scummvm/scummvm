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

class Scene1080 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const override { animationCues(vm, first, last); }
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;

private:
	static void lookInCockpit(RunawayEngine &vm, uint pose);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR TO PILOT'S CABIN", {}, {}, 301, 302, -1, -1, 4, 4, "EXIT THE PILOT'S CABIN"},
	{"CENTRAL GLOVE COMPARTMENT", {}, {}, 303, 304, -1, -1, 1, 2, "OPEN #"},
	{"CO-PILOT'S CONTROLS", {}, {}, 307, 325, -1, -1, 1, 2, "USE CONTROLS"},
	{"PILOT'S CONTROLS", {}, {}, 305, 306, -1, -1, 1, 2, "USE CONTROLS"},
	{"RADIO", {}, {}, 308, 309, -1, -1, 1, 2, "USE #"},
	{"LEVER", {}, {}, 310, 311, -1, -1, 1, 2, "ACTIVATE THE LEVER"},
	{"CEILING LEVERS", {}, {}, 312, 313, -1, -1, 1, 2, "ACTIVATE #"},
	{"BOTTLE OF WHISKEY", {}, {}, 314, 315, -1, -1, 1, 2, nullptr},
	{"BINOCULARS", {}, {}, 316, 317, -1, -1, 1, 2, nullptr},
	{"ELVIS TOY", {}, {}, 318, 319, -1, -1, 1, 2, nullptr},
	{"GLOVE COMPARTMENT", {}, {}, 320, 321, -1, -1, 1, 2, "SEARCH INSIDE OF THE GLOVE COMPARTMENT"},
	{"CO-PILOT'S GLOVE COMPARTMENT", {}, {}, 322, 323, -1, -1, 1, 2, "SEARCH INSIDE OF THE #"}
};

const ItemAction kItems[] = {
	{kHairClip, 6, 324, "PLACE GINA'S # ON THE LEVER"} // Block the hatch lever with Gina's hair clip.
};

void moveLever(RunawayEngine &vm) {
	if (vm.flag(kLeverFixed)) {
		vm.say(10, 3);
		return;
	}
	if (vm.flag(kLeverOpen)) {
		vm.animate(22, 1, 7);
		vm.effect(54);
		vm.effect(51);
		vm.animate(22, 8, 9);
		vm.delay(240);
		vm.animate(22, 10, 12);
		vm.changeFlag(kLeverOpen, 0);
		vm.delay(240);
		vm.animate(22, 16, 13);
		vm.animate(22, 6, 1);
		if (!vm.flag(kClosedLever) && !vm.flag(kLeverSlips))
			vm.say(10, 1);
		vm.setFlag(kClosedLever);
	} else {
		vm.animate(22, 1, 6);
		vm.animate(22, 13, 16);
		vm.animate(22, 12, 12);
		vm.delay(120);
		vm.effect(55);
		vm.delay(120);
		vm.animate(22, 11, 9);
		vm.effect(50);
		vm.delay(240);
		vm.animate(22, 8, 1);
		vm.changeFlag(kLeverOpen);
		// Each pull shortens the time the lever holds, down to five seconds.
		const byte pulls = vm.flag(kLeverPulls);
		vm.setRoomTimer((30 - 5 * pulls) * 1000);
		vm.changeFlag(kLeverPulls, MIN<int>(5, pulls + 1));
		if (!pulls || vm.flag(kLeverSlips))
			vm.say(10, vm.flag(kLeverSlips) ? 2 : 0);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation}, {20, RoomGraphic::kAnimation},
	{26, RoomGraphic::kAnimation}, {30, RoomGraphic::kAnimation}, {34, RoomGraphic::kAnimation},
	{36, RoomGraphic::kAnimation}, {38, RoomGraphic::kAnimation}
};

static const Scene1080 kCockpitScene;

const Room kScene1080 = {
	kCockpit, 1024, 600, 40, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), -1, 60, kCockpitScene
};

void Scene1080::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(512, 450);
	vm._facing = 0;
	if (entry == 1081) {
		vm.animate(32, 0, 39);
		vm.animate(32, 40, 65, true);
		vm.say(0);
		vm.goTo(1102);
		return;
	}
	vm.animate(4, 0, 17);
	if (!vm.flag(kEnteredCockpit)) {
		vm.animate(6, 9, 6, true);
		vm.say(0, 1);
		// Brian pauses at either end of his first look around the cockpit.
		for (uint i = 0; i < 5; ++i)
			vm.continueAnimation(6, 6, 6);
		vm.continueAnimation(6, 7, 17);
		for (uint i = 0; i < 5; ++i)
			vm.continueAnimation(6, 17, 17);
		vm.continueAnimation(6, 16, 10);
		vm.say(0, 2);
		vm.setFlag(kEnteredCockpit);
	} else if (!vm.randomVariant(4)) {
		vm.say(0, 3 + vm.randomVariant(2));
	}
}

void Scene1080::update(RunawayEngine &vm, uint elapsed) const {
	// The lever timer runs during other actions, but the reaction waits for Brian.
	if (vm.flag(kLeverOpen) && !vm.flag(kLeverFixed)) {
		vm._roomTimer -= MIN<uint32>(vm._roomTimer, elapsed);
		if (!vm._roomTimer && vm.canSaveGameStateCurrently()) {
			vm.effect(54);
			vm.effect(51);
			vm.animate(20, 2, 0);
			vm.changeFlag(kLeverOpen, 0);
			vm.setFlag(kClosedLever);
			lookInCockpit(vm, 7);
			const byte slips = vm.flag(kLeverSlips);
			// The outside hatch sequence already counts a slip, making take 0 unreachable.
			if (vm._restoredContent && slips == 2 && vm.randomVariant(2))
				vm.say(22);
			else
				vm.say(22, slips ? slips : 3);
			vm.setFlag(kLeverSlips, MIN<int>(2, slips + 1));
			return;
		}
	}

	if (!vm.canSaveGameStateCurrently() || vm._roomAnimTick + elapsed < 60)
		return;

	// The overhead view uses seated gestures instead of Brian's walking sprites.
	if (!vm._overlay) {
		if (!vm.randomVariant(160)) {
			vm._overlay = 6;
			vm._overlayFrame = 11;
			vm._npcHold = 16 + vm.randomVariant(5);
		} else if (!vm.randomVariant(160)) {
			vm._overlay = 6;
			vm._overlayFrame = 9;
			vm._npcHold = 4 - vm.randomVariant(5);
		} else if (!vm.randomVariant(240)) {
			vm._overlay = 8;
			vm._overlayFrame = 0;
			vm._npcHold = 1 + vm.randomVariant(3);
		}
	} else if (vm._overlay == 6) {
		if (vm._overlayFrame != vm._npcHold)
			vm._overlayFrame += vm._overlayFrame < vm._npcHold ? 1 : -1;
		else if (vm._npcHold == 10)
			vm._overlay = 0;
		else if (!vm.randomVariant(25))
			vm._npcHold = 10;
	} else if (!vm._npcHold) {
		if (!vm._overlayFrame)
			vm._overlay = 0;
		else
			--vm._overlayFrame;
	} else if (++vm._overlayFrame == 20) {
		vm._overlayFrame = 7;
		--vm._npcHold;
	}
}

void Scene1080::draw(RunawayEngine &vm) const {
	const uint animation = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (animation != 18 || frame < 12)
		vm.drawGraphic(16);
	if (animation != 28 || frame < 15) {
		uint lever = vm.flag(kLeverFixed) ? 4 : vm.flag(kLeverOpen) ? 3 : 0;
		if (animation == 22 && frame >= 9 && frame <= 12)
			lever = 12 - frame;
		vm.drawGraphic(20, animation == 20 ? frame : lever);
	}
	if (animation != 12)
		vm.drawGraphic(10);
	const uint compartment = vm.flag(kTookWhiskey) ? (vm.flag(kTookBinoculars) ? 26 : 36) : (vm.flag(kTookBinoculars) ? 38 : 34);
	uint lid = vm.flag(kGloveOpen) ? 8 : 0;
	if (animation == 24 && frame >= 10 && frame <= 17)
		lid = frame - 9;
	else if (animation == 24 && frame >= 22)
		lid = frame <= 23 ? frame - 13 : 0;
	vm.drawGraphic(compartment, lid);
	if (animation && animation != 20)
		vm.drawGraphic(animation, frame);
	else if (vm._overlay)
		vm.drawGraphic(vm._overlay, vm._overlayFrame);
	else
		vm.drawGraphic(6, 10);
}

uint Scene1080::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 20)
		return 40;
	// The switches move faster once Brian's hand reaches them.
	if (vm._animation == 18 && (vm._animationLast == 11 || vm._animationLast == 16))
		return 40;
	return kAnimationFrameTime;
}

void Scene1080::animationCues(RunawayEngine &vm, uint first, uint last) const {
	if (vm._animation == 6) {
		vm._overlay = vm._animationLast == 10 ? 0 : 6;
		vm._overlayFrame = vm._npcHold = vm._animationLast;
		return;
	}
	if (vm._animation == 18) {
		const uint click = vm._animationLast == 17 ? 11 : 12;
		if (!vm._reverseAnimation && first <= click && last >= click)
			vm._audio.playEffect(58);
		else if (vm._reverseAnimation && first <= 15 && last >= 15)
			vm._audio.playEffect(59);
		return;
	}
	static const AnimationCue cues[] = {
		{14, 7, 56, 1}, {14, 11, 57, 1}, {14, 15, 56, 1},
		{14, 17, 57, 1}, {14, 19, 56, 1}, {14, 21, 57, 1},
		{14, 25, 56, 1}, {14, 31, 57, 1}, {14, 34, 56, 1},
		{14, 38, 57, 1}, {24, 10, 52, 1}, {24, 22, 53, 1}
	};
	if (vm._animation == 4) {
		const uint frame = vm._reverseAnimation ? 14 : 1;
		if (first <= frame && last >= frame)
			vm._audio.playEffect(vm._reverseAnimation ? 63 : 61);
	} else {
		vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
	}

	static const FootstepCue steps[] = {
		{4, 2, -1, 0, {13, 15}},
		{32, 2, 512, 0, {6, 59, 65}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

Common::U32String Scene1080::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 6 && vm.flag(kLeverPulls))
		return vm._strings.translate("HATCH LEVER");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene1080::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 13)
		return 6;
	if (id == 8 || id == 9) {
		if (!vm.flag(kGloveOpen))
			return 2;
		if (vm.flag(id == 8 ? kTookWhiskey : kTookBinoculars))
			return 2;
	}
	return RunawayScene::resolveHotspot(vm, id);
}

Combination Scene1080::itemAction(const RunawayEngine &vm, byte id) const {
	if (id == 6 && vm._selected == kHairClip && vm.flag(kLeverSlips))
		return {324, "BLOCK THE LEVER USING GINA'S #"};
	return RunawayScene::itemAction(vm, id);
}

const char *Scene1080::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 1 && !use)
		return "LOOK AT PASSENGER CABIN";
	if (id == 2 && use && vm.flag(kGloveOpen))
		return "CLOSE #";
	if (id == 6 && use && vm.flag(kLeverPulls)) {
		if (vm.flag(kLeverFixed))
			return "REMOVE CLIP FROM LEVER";
		return vm.flag(kLeverOpen) ? "CLOSE FRONT HATCH OF THE HYDROPLANE" : "OPEN FRONT HATCH OF THE HYDROPLANE";
	}
	if (id == 11 && use && vm.flag(kTookMagnifier))
		return "GET THE MAPS";
	if (id == 12 && use && vm.flag(kSawGloveBox))
		return "GET THE THERMOS";
	return nullptr;
}

bool Scene1080::performAction(RunawayEngine &vm, uint action) const {
	// Looking at the radio for the first time also tries it.
	if (action == 308 && !vm.flag(kTriedRadio))
		action = 309;
	switch (action) {
	case 301: // Look towards the passenger cabin.
		lookInCockpit(vm, 20);
		vm.say(1);
		vm.animate(6, 19, 10);
		vm.say(1, 1);
		break;
	case 302: // Leave the cockpit.
		if (!vm.skippingExit())
			lookInCockpit(vm, 10);
		vm.animate(4, 17, 0);
		vm.goTo(1102);
		break;
	case 303: // Look at the central glove compartment.
		lookInCockpit(vm, 16);
		if (!vm.flag(kGloveOpen))
			vm.say(2, vm.flag(kOpenedGloveBox));
		else
			vm.say(2, vm.flag(kTookWhiskey) && vm.flag(kTookBinoculars) ? 3 + vm.randomVariant(2) : 2);
		break;
	case 304: // Open or close the central glove compartment.
		lookInCockpit(vm, 10);
		if (vm.flag(kGloveOpen)) {
			vm.animate(24, 1, 5);
			vm.animate(24, 18, 26);
		} else {
			vm.animate(24, 1, 17);
		}
		vm.changeFlag(kGloveOpen, !vm.flag(kGloveOpen));
		vm.animate(24, 5, 1);
		if (!vm.flag(kOpenedGloveBox)) {
			vm.animate(6, 11, 16);
			vm.say(3);
			vm.setFlag(kOpenedGloveBox);
		}
		break;
	case 305: // Look at the pilot's controls.
		lookInCockpit(vm, 10);
		vm.say(6, vm.flag(kTriedControls) ? vm.randomVariant(2) : 0);
		break;
	case 306: // Use the pilot's controls.
	case 325: // Use the co-pilot's controls.
		if (action == 325)
			vm.say(5);
		lookInCockpit(vm, 10);
		vm.animate(12, 0, 4);
		vm.effect(62);
		vm.animate(12, 5, 45);
		vm.animate(12, 8, 0);
		vm.say(5, 1 + vm.randomVariant(2));
		vm.setFlag(kTriedControls);
		break;
	case 307: // Look at the co-pilot's controls.
		lookInCockpit(vm, 18);
		vm.say(4);
		break;
	case 308: // Examine the radio.
		lookInCockpit(vm, 14);
		vm.say(7, vm.randomVariant(2));
		break;
	case 309: // Try the radio.
		lookInCockpit(vm, 10);
		if (!vm.flag(kTriedRadio))
			vm.say(8);
		vm.animate(14, 0, 40);
		vm.animate(14, 6, 0);
		vm.say(8, vm.flag(kTriedRadio) ? 2 + vm.randomVariant(2) : 1);
		vm.setFlag(kTriedRadio);
		break;
	case 310: // Examine the hatch lever.
		lookInCockpit(vm, 7);
		vm.say(9, vm.flag(kLeverFixed) ? 2 : vm.flag(kLeverPulls) != 0);
		break;
	case 311: // Operate the hatch lever or remove the clip.
		lookInCockpit(vm, 10);
		moveLever(vm);
		break;
	case 312: // Look at the ceiling levers.
		lookInCockpit(vm, 13);
		vm.say(11, vm.flag(kTriedSwitches));
		break;
	case 313: // Pull the ceiling levers.
		lookInCockpit(vm, 10);
		vm.animate(18, 0, 17);
		vm.animate(18, 16, 11);
		vm.animate(18, 12, 16);
		vm.animate(18, 17, 11, true);
		vm.say(12, vm.flag(kTriedSwitches) ? vm.randomVariant(2) : 0);
		for (uint i = 0; i < 2; ++i) {
			vm.continueAnimation(18, 12, 16);
			vm.continueAnimation(18, 17, 11);
		}
		vm.continueAnimation(18, 12, 16);
		vm.continueAnimation(18, 17, 0);
		vm.setFlag(kTriedSwitches);
		break;
	case 314: // Look at the whiskey.
		lookInCockpit(vm, 16);
		vm.sayGlobal(54, 2);
		break;
	case 315: // Take the whiskey.
	case 317: // Take the binoculars.
		lookInCockpit(vm, 10);
		vm.animate(24, 1, 4);
		vm.changeFlag(action == 315 ? kTookWhiskey : kTookBinoculars);
		vm.animate(6, 16, 16);
		vm.showItem(action == 315 ? kWhiskey : kBinoculars);
		vm.say(action == 315 ? 13 : 14);
		vm.hideItem();
		break;
	case 316: // Look at the binoculars.
		lookInCockpit(vm, 16);
		vm.sayGlobal(60);
		break;
	case 318: // Look at the Elvis toy.
	case 319: // Take the Elvis toy.
		lookInCockpit(vm, 9);
		vm.say(action == 318 ? 15 : 16, vm.randomVariant(2));
		break;
	case 320: // Look at the pilot's glove compartment.
	case 321: // Search for the magnifying glass or take the maps.
		lookInCockpit(vm, 0);
		if (!vm.flag(kTookMagnifier)) {
			vm.say(17);
			vm.animate(30, 1, 3);
			vm.animate(6, 0, 0);
			vm.showItem(kMagnifier);
			vm.say(17, 1);
			vm.hideItem();
			vm.setFlag(kTookMagnifier);
		} else if (action == 320) {
			vm.say(17, 2);
		} else {
			vm.say(18, vm.randomVariant(2));
		}
		break;
	case 322: // Look at the co-pilot's glove compartment.
	case 323: // Search the compartment or take the thermos.
		lookInCockpit(vm, 20);
		if (action == 322 || !vm.flag(kSawGloveBox))
			vm.say(19);
		else
			vm.say(20, vm.randomVariant(2));
		vm.setFlag(kSawGloveBox);
		break;
	case 324: // Block the hatch lever with Gina's hair clip.
		lookInCockpit(vm, 10);
		if (!vm.flag(kLeverSlips)) {
			vm.say(21, 3);
		} else if (!vm.flag(kLeverOpen)) {
			vm.say(21);
		} else {
			vm.say(21, 1);
			vm.animate(28, 1, 16);
			vm.effect(60);
			vm.changeFlag(kLeverFixed);
			vm.animate(28, 17, 20);
			vm.animate(28, 21, 27, true);
			vm.say(21, 2);
			vm.continueAnimation(6, 10, 7);
			vm.queueTake(kHairClip);
		}
		break;
	default:
		return false;
	}
	return true;
}

void Scene1080::lookInCockpit(RunawayEngine &vm, uint pose) {
	if (vm._overlay == 8) {
		// Finish the current seated gesture before turning to a control.
		if (vm._npcHold) {
			vm.animate(8, vm._overlayFrame, 19);
			vm.animate(8, 7, 0);
		} else {
			vm.animate(8, vm._overlayFrame, 0);
		}
		vm._overlay = 0;
	}
	const uint from = vm._overlay == 6 ? vm._overlayFrame : 10;
	if (from != pose)
		vm.animate(6, from < pose ? from + 1 : from - 1, pose);
	else if (vm._overlay == 6)
		vm._npcHold = pose;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
