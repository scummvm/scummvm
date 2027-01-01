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

class Scene4140 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm) const override;
	bool loadMap(RunawayEngine &vm) const override;
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {1384, 515}, {1221, 472}, 301, 302, 0, 0, 1, 2, "OPEN DOOR"},
	{"RED BUTTON", {1384, 515}, {1452, 506}, 303, 304, 0, 0, 1, 2, "PRESS RED BUTTON"},
	{"HATCHES", {}, {470, 408}, 305, 306, 0, 0, 1, 2, "OPEN HATCHES"},
	{"WATER TANK", {}, {705, 469}, 308, 309, 0, 0, 1, 2, nullptr},
	{"TOOL BOX", {404, 475}, {385, 460}, 310, 311, 0, 0, 1, 2, nullptr},
	{"PANEL", {976, 466}, {993, 452}, 312, 313, 0, 0, 1, 2, "USE PANEL"},
	{"INTERCOM", {1002, 471}, {1022, 450}, 314, 315, 0, 0, 1, 2, "USE INTERCOM"},
	{"DOOR", {159, 255}, {159, 254}, 316, 317, 0, 0, 1, 2, "OPEN DOOR"},
	{"PANEL", {159, 255}, {200, 222}, 318, 319, 0, 0, 1, 2, "ENTER PASSWORD"},
	{"STAIRS", {159, 255}, {278, 462}, 320, 321, -1, 0, 4, 4, "GO DOWN THE STAIRS"},
	{"LADDER", {590, 511}, {626, 504}, 322, 323, 0, -1, 1, 2, "GO UP LADDER"},
	{nullptr, {}, {}, 324, 325, 0, 1, 1, 2, nullptr}, // Unused hotspot 12 keeps the broom and valve at IDs 13 and 14.
	{"DOOR-BLOCKING BROOM", {1384, 515}, {1361, 482}, 326, 327, 0, 0, 1, 2, "REMOVE DOOR-BLOCKING BROOM"},
	{"SHUT-OFF VALVE", {451, 433}, {470, 418}, 328, 329, 0, 0, 1, 2, "OPEN SHUT-OFF VALVE"}
};

const ItemAction kItems[] = {
	{kBroom, 1, 330, "BRUSH THE DOOR OFF"}, // Brush or block the door with the broom.
	{kTube, 1, 331, nullptr}, // Use one diving tube on the door.
	{kTubes, 1, 331, nullptr}, // Use the diving tubes on the door.
	{kHose, 1, 331, nullptr}, // Use the makeshift hose on the door.
	{kMagnets, 3, 333, "CLIMB ON DECK USING THE ELECTRO-MAGNETS"}, // Climb onto the deck with the electromagnets.
	{kHelmet, 4, 336, nullptr}, // Use the telepathic helmet on the tank.
	{kSaw, 13, 335, "CUT DOOR-BLOCKING BROOM"} // Saw through the broom blocking the door.
};

const Response kResponses[] = {
	{310, 10}, // Look at the toolbox.
	{318, 18}, // Look at the upper door panel.
	{322, 22}, // Look at the ladder.
	{336, 36} // Use the telepathic helmet on the tank.
};

void pressButton(RunawayEngine &vm) {
	// On subsequent attempts Brian steps back sooner.
	vm.animate(26, 0, 48);
	vm.animate(26, 71, 85);
	vm.setPosition(1384, 515, 1);
}

void openHatches(RunawayEngine &vm) {
	vm.approach(976, 466, 1);
	vm.animate(30, 0, 29);
	vm.movie(59);
	vm.changeFlag(kHatchesOpen);
	vm.background(vm.flag(kNeedMagnets) ? 42 : 38);
	vm.animate(30, 30, 40);
	vm.setPosition(976, 466, 1);
}

void useIntercom(RunawayEngine &vm) {
	const bool trapped = vm.flag(kLockedIn) == 2;
	const bool called = vm.flag(kCalledIntercom);
	const bool repeat = trapped && vm.flag(kExplainedLock);
	if (!trapped && (called || vm.flag(kReturnedFromTank))) {
		vm.say(15, 4 + vm.randomVariant(2));
		return;
	}

	if (!repeat)
		vm.say(15, called ? 14 : 0);
	vm.approach(1002, 471, 1);
	vm.animate(29, 0, 9);
	vm.say(15, repeat ? 17 : called ? 15 : 1);
	vm.animate(29, 20, 26, true);
	vm.reply(15, repeat ? 18 + vm.randomVariant(2) : called ? 16 : 2, 30);
	vm.animate(29, 27, 34);
	vm.animate(29, 9, 9);
	if (trapped && !repeat) {
		vm.say(15, 6);
		vm.animate(29, 20, 26, true);
		for (uint i = 7; i <= 12; ++i)
			vm.reply(15, i, i & 1 ? 29 : 30);
		vm.animate(29, 27, 34);
		vm.animate(29, 9, 9);
		vm.say(15, 20);
	} else {
		vm.say(15, trapped ? 21 : 3);
	}
	vm.animate(29, 35, 42);
	vm.setPosition(1002, 471, 1);
	if (trapped && !repeat) {
		vm.approach(1002, 471, 4);
		vm.say(15, 13);
		vm.setFlag(kExplainedLock);
	}
	vm.setFlag(kCalledIntercom);
}

} // End of anonymous namespace

static const Hotspot kOpenHatches = {"HATCHES", {}, {470, 408}, 305, 307, 0, 0, 4, 4, "GO OUT ONTO DECK"};
static const Hotspot kBlockedTankDoor = {"DOOR", {}, {1221, 472}, 301, 338, 0, 0, 4, 4, "GO TO CARGO HOLD 2"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kMask},
	{8, RoomGraphic::kPatch}, {9, RoomGraphic::kPatch}, {10, RoomGraphic::kPatch},
	{11, RoomGraphic::kPackedAnimation}, {12, RoomGraphic::kPackedAnimation}, {13, RoomGraphic::kPackedAnimation},
	{14, RoomGraphic::kPackedAnimation}, {15, RoomGraphic::kPackedAnimation}, {16, RoomGraphic::kPackedAnimation},
	{17, RoomGraphic::kPatch}, {18, RoomGraphic::kPackedAnimation}, {19, RoomGraphic::kPackedAnimation},
	{20, RoomGraphic::kMask}, {21, RoomGraphic::kPackedAnimation}, {22, RoomGraphic::kPackedAnimation},
	{23, RoomGraphic::kPackedAnimation}, {24, RoomGraphic::kPackedAnimation}, {25, RoomGraphic::kPackedAnimation},
	{26, RoomGraphic::kPackedAnimation}, {27, RoomGraphic::kPackedAnimation}, {28, RoomGraphic::kPackedAnimation},
	{29, RoomGraphic::kPackedAnimation}, {30, RoomGraphic::kPackedAnimation}, {31, RoomGraphic::kPackedAnimation},
	{32, RoomGraphic::kPackedAnimation}, {33, RoomGraphic::kPackedAnimation}, {34, RoomGraphic::kGlass},
	{46, RoomGraphic::kPackedAnimation}, {47, RoomGraphic::kPackedAnimation}, {48, RoomGraphic::kPackedAnimation},
	{49, RoomGraphic::kPackedAnimation}, {50, RoomGraphic::kPackedAnimation}, {51, RoomGraphic::kPackedAnimation},
	{52, RoomGraphic::kPackedAnimation}
};

static const Scene4140 kTankScene;

const Room kScene4140 = {
	kTank, 1560, 600, 53, {0, 0, 536, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kTankScene
};

uint Scene4140::backgroundChunk(const RunawayEngine &vm) const {
	if (vm.flag(kNeedMagnets))
		return vm.flag(kHatchesOpen) ? 42 : 41;
	if (vm.flag(kHatchesOpen))
		return 38;
	if (vm.flag(kCleaning))
		return 40;
	return vm.flag(kTankDrained) ? 39 : 0;
}

bool Scene4140::loadMap(RunawayEngine &vm) const {
	// The ladder has been removed.
	return vm.loadWalkMap(vm._archive, vm.flag(kNeedMagnets) ? 43 : 1);
}

void Scene4140::init(RunawayEngine &vm, bool restore) const {
	if (!restore)
		vm.setFlag(kUpperWalkway, vm._entry == 4140);
}

void Scene4140::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 4141) {
		// Looking through the hatch from the deck after the ladder is gone.
		vm._position = Common::Point(450, 130);
		vm._facing = 5;
		vm.animate(50, 0, 55);
		vm.say(0, 10);
		vm.animate(50, 66, 105);
		vm.goTo(4112);
		return;
	}
	vm._position = Common::Point(159, 255);
	vm._facing = 4;
	vm.moveDoor(14, false);
	vm.animate(22, 0, 7);
	vm.setPosition(159, 255, 4);
	if (!vm.flag(kEnteredTank)) {
		vm.say(0);
		vm.approach(159, 255, 3);
		vm.say(0, 1);
		vm.setFlag(kEnteredTank);
	} else if (vm.flag(kNeedMagnets) && vm.flag(kMagnetRequest) == 1) {
		vm.approach(159, 255, 3);
		vm.say(0, 20);
	}
}

void Scene4140::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 1000 >= elapsed || vm.randomVariant(5))
		return;
	if (vm.flag(kCleaning))
		vm.setFlag(kDetectorVerb, !vm.flag(kDetectorVerb));
	else if (vm.flag(kTankDrained))
		vm.setFlag(kDrainedTankVerb, !vm.flag(kDrainedTankVerb));
	else
		vm.setFlag(kTankVerb, (vm.flag(kTankVerb) + 1) % 3);
}

void Scene4140::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const byte zone = vm.walkZone(vm._position);
	const bool roomAnimation = anim && anim != RunawayEngine::kReachAnimation;
	const bool behindTank = zone == 8 || zone == 9;
	const bool behindDoor = zone >= 10;
	const bool behindEquipment = !roomAnimation && (behindTank || behindDoor);
	const uint mouth = !vm._animation && !vm._npcSpeaking && vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	vm.drawGraphic(11, vm._roomTime / 40);
	vm.drawGraphic(14, anim == 23 && frame >= 6 && frame < 18 ? 126 : vm.doorFrame(14));
	uint panel = 0;
	if (anim == 24 && frame < 35)
		panel = (frame >= 9) + (frame >= 13) + (frame >= 18) + (frame >= 23);
	vm.drawGraphic(15, panel);

	if (behindEquipment)
		vm.drawActor();
	else if (anim == 52)
		vm.drawGraphic(52, frame == 39 ? frame + mouth : frame);

	// The loading door and the broom are separate from Brian's animation.
	if (anim == 52) {
		vm.drawGraphic(12, frame < 55 ? MIN(34U, frame + 1) : frame < 60 ? frame - 20 : 0);
	} else if (anim == 28 && frame >= 83) {
		vm.drawGraphic(16, MIN(6U, frame - 82));
	} else if (anim == 47) {
		vm.drawGraphic(16, 7);
	} else if (vm.flag(kBlockedDoor)) {
		vm.drawGraphic(16, vm.flag(kBlockedDoor) == 1 ? 6 : 7);
		vm.drawGraphic(13, vm.flag(kBlockedDoor) == 2);
	} else if (anim == 28) {
		vm.drawGraphic(12, frame < 34 ? 0 : MIN(35U, frame - 33));
	} else {
		const uint button = anim == 26 && frame >= 71 ? frame - 22 : frame;
		vm.drawGraphic(12, anim == 26 && button >= 15 && button <= 53 ? button - 14 : 0);
	}
	if (anim == 48 || anim == 49) {
		// The valve, Brian, the hose and the water level have separate banks.
		const uint water = anim == 49 ? frame : frame >= 115 ? 120 : 0;
		const uint brian = anim == 49 ? MIN(104U, 98 + frame) : frame;
		vm.drawGraphic(49, water);
		vm.drawGraphic(18, water < 120 ? water % 19 : 0);
		vm.drawGraphic(19, brian);
		vm.drawGraphic(48, brian + mouth);
	} else {
		vm.drawGraphic(18);
		vm.drawGraphic(19, 177);
		if ((anim == 29 && frame == 9) || (anim == 50 && frame == 55))
			vm.drawGraphic(anim, frame + mouth);
		else if (!behindEquipment && anim != 52)
			vm.drawActor();
	}
	if (!roomAnimation && behindDoor)
		vm.drawGraphic(7);
	else if (!roomAnimation && (behindTank || vm._position.y <= 454))
		vm.drawGraphic(20);
	// Brian walks behind the glass to place the magnets after the ladder is gone.
	if (behindTank && vm._backgroundChunk == 42)
		vm.drawGraphic(34);
	if (vm.flag(kUpperWalkway))
		vm.drawGraphic(4);
	vm.drawGraphic(5, 0, -vm._camera.x);
	vm.drawGraphic(6, 0, 536 - vm._camera.x);
}

uint Scene4140::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 49)
		return 80;
	return kAnimationFrameTime;
}

void Scene4140::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{21, 2, 305, 100, {8, 14, 21, 27, 34, 39, 46, 52, 57, 61}},
		{26, 2, 1422, 80, {5, 58, 61}},
		{27, 2, 590, 80, {7, 12, 19, 26, 34, 42, 50, 57, 62}},
		{28, 2, 1422, 80, {26, 68, 89, 93}},
		{31, 2, 305, 100, {4, 11, 16, 22, 28, 34, 43, 48, 56, 62, 68, 74, 79, 85, 92}},
		{32, 2, 305, 100, {1, 8, 15, 18}},
		{33, 2, 305, 100, {7, 14, 20, 27, 33, 39, 46}},
		{46, 2, 590, 80, {5, 12, 22, 31, 39, 49, 56, 61, 65, 80, 98, 102, 117}},
		{46, 5, 400, 80, {123, 131, 139, 144}},
		{47, 2, 1422, 80, {13, 19}},
		{51, 2, 620, 80, {43, 50, 73, 74, 92, 102, 122, 170, 171}},
		{51, 5, 620, 80, {102, 126, 134, 141, 146}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{23, 1, 61, 2}, {24, 9, 25, 1},
		{24, 13, 26, 1}, {24, 18, 27, 1}, {24, 23, 28, 1}, {24, 27, 29, 1},
		{26, 15, 83, 1}, {26, 15, 86, 1}, {26, 52, 87, 1},
		{26, 74, 87, 1},
		{28, 34, 83, 1}, {28, 34, 86, 1},
		{28, 73, 84, 1}, {28, 83, 85, 1},
		{29, 6, 88, 1}, {29, 22, 89, 1}, {29, 31, 88, 1}, {29, 37, 89, 1},
		{30, 7, 112, 1}, {30, 17, 113, 1}, {30, 26, 114, 1},
		{47, 25, 94, 1},
		{48, 50, 82, 1}, {48, 72, 80, 1}, {48, 89, 81, 1},
		{48, 126, 81, 1}, {48, 142, 80, 1}, {48, 156, 82, 1}, {49, 6, 91, 1},
		{51, 29, 65, 1}, {51, 35, 66, 1},
		{51, 59, 65, 1}, {51, 66, 66, 1},
		{51, 83, 65, 1}, {51, 95, 66, 1},
		{51, 107, 67, 1}, {51, 114, 67, 1},
		{51, 151, 67, 1}, {51, 155, 67, 1},
		{52, 0, 83, 1}, {52, 0, 86, 1}, {52, 58, 87, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene4140::reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const {
	// Brian uses the same ladder frames in both directions.
	if (vm._animation == 27)
		animationCues(vm, first, last);
}

int Scene4140::actorHeight(const RunawayEngine &vm, Common::Point p) const {
	return vm.flag(kUpperWalkway) ? 171 : MIN(455, (int)(0.7265047f * p.y + 0.0844773f * p.x - 187.54277f));
}

bool Scene4140::canWalkToZone(const RunawayEngine &vm, byte zone) const {
	return vm.flag(kUpperWalkway) ? zone == 1 : zone >= 2 && zone <= 6;
}

const Hotspot *Scene4140::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 3 && vm.flag(kHatchesOpen))
		return &kOpenHatches;
	if (id == 1 && vm.flag(kBlockedDoor) && !vm.flag(kUpperWalkway))
		return &kBlockedTankDoor;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene4140::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm.flag(kBlockedDoor)) return vm._strings.translate("CARGO HOLD");
	if (id == 3 && vm.flag(kSawHatches)) return vm._strings.translate("HATCHES ON DECK");
	if (id == 4 && vm.flag(kCleaning)) return vm._strings.translate("NEUTRANTONITE DETECTOR");
	if (id == 6 && vm.flag(kSawHatches)) return vm._strings.translate("HATCH-OPENING BUTTON");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene4140::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 13 && !vm.flag(kBlockedDoor)) return 1;
	if (id == 15) return vm.flag(kNeedMagnets) ? 0 : 11;
	if (id == 11 && vm.flag(kNeedMagnets)) return 4;
	if (id == 5 && !vm.flag(kSawToolbox)) return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene4140::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 8 && vm.flag(kUpperWalkway) && vm.flag(kOpenedTankDoor) && !vm.flag(kLockedIn)) ||
			(id == 10 && vm.flag(kSawStairsDown));
}

Combination Scene4140::itemAction(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm._selected == kBroom && vm.flag(kTestedDoor))
		return {330, "BLOCK THE DOOR USING THE BROOM"};
	const Combination result = RunawayScene::itemAction(vm, id);
	if (result.action != 1 || result.caption)
		return result;

	if (id == 1 && vm._selected == kTrident && vm.flag(kTestedDoor) && !vm.flag(kUpperWalkway)) {
		return {vm.restoredAction(334), nullptr};
	}
	if (id == 4) {
		const bool drained = vm.flag(kTankDrained);
		const bool cleaning = vm.flag(kCleaning);
		// The tube captions disappear only between draining the tank and the dive.
		const bool showTubes = !drained || cleaning;
		if (vm._selected == kTube && showTubes)
			return {1, "EMPTY TANK USING THE TUBE"};
		if (vm._selected == kTubes && showTubes)
			return {1, "EMPTY TANK USING THE TUBES"};
		if (vm._selected == kHose)
			return {cleaning ? 1u : vm.restoredAction(332), showTubes ? "EMPTY TANK USING THE MAKESHIFT HOSE" : nullptr};
		if (vm._selected == kJugs) {
			const uint action = cleaning ? 1 : vm.restoredAction(337);
			if (vm.flag(kJugContents))
				return {action, drained ? "USE WINE JUGS WITH TANK" : "FILL UP THE WINE JUGS"};
			return {action, drained ? "EMPTY WINE JUGS INTO THE TANK" : "WATER DOWN THE WINE"};
		}
	}
	return result;
}

const char *Scene4140::actionCaption(const RunawayEngine &vm, byte id, bool use) const {

	if (!use)
		return nullptr;
	if (id == 2 && vm.flag(kTestedDoor) && !vm.flag(kBlockedDoor))
		return "OPEN DOOR TO CARGO HOLD 2";
	if (id == 4) {
		if (vm.flag(kCleaning))
			return vm.flag(kDetectorVerb) ? "TURN ON NEUTRANTONITE DETECTOR" : "DISMANTLE NEUTRANTONITE DETECTOR";
		if (vm.flag(kTankDrained))
			return vm.flag(kDrainedTankVerb) ? "TAKE A SWIM" : "LIFT TANK";
		static const char *const verbs[] = {"LIFT TANK", "TAKE A SWIM", "GET TANK"};
		return verbs[vm.flag(kTankVerb)];
	}
	if (id == 5) return vm.flag(kTookTool) ? "GET MORE TOOLS" : "SEARCH TOOL BOX";
	if (id == 6 && vm.flag(kSawHatches)) return "OPEN HATCHES ON DECK";
	if (id == 7 && vm.flag(kCalledIntercom)) return "SPEAK WITH SUSHI";
	if (id == 8 && vm.flag(kOpenedTankDoor)) return "LEAVE THE CARGO HOLD";
	if (id == 10 && !vm.flag(kUpperWalkway)) return "GO UP THE STAIRS";
	return nullptr;
}

bool Scene4140::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the door to cargo hold 2.
		vm.say(1, !vm.flag(kTestedDoor) ? 0 : vm.flag(kBlockedDoor) ? 2 : 1);
		break;
	case 302: // Open the door to cargo hold 2.
	case 304: // Press the red button to open the door.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
			break;
		}
		if (action == 302 && !vm.flag(kTestedDoor)) {
			vm.say(2);
			break;
		}
		if (vm.flag(kBlockedDoor) && !vm.flag(kMagnetRequest)) {
			switch (vm.randomVariant(3)) {
			case 0: vm.say(4, 7); break;
			case 1: vm.sayGlobal(25); break;
			case 2: vm.sayGlobal(26); break;
			}
			break;
		}
		vm.approach(1384, 515, 1);
		if (vm.flag(kNeedMagnets) && vm.flag(kMagnetRequest) == 1) {
			pressButton(vm);
			vm.approach(1190, 560, 5);
			vm.say(0, 21);
			vm.approach(1150, 580, 5);
			vm.say(0, 22);
			vm.setFlag(kMagnetRequest, 2);
		} else if (!vm.flag(kTestedDoor)) {
			vm.say(4);
			vm.animate(26, 0, 52);
			vm.animate(26, 53, 69, true);
			vm.say(4, 1);
			vm.setPosition(1384, 515, 1);
			vm.say(4, 2);
			vm.say(4, 3);
			vm.setFlag(kTestedDoor);
		} else if (vm.flag(kTestedDoor) == 1) {
			vm.say(4, 4);
			pressButton(vm);
			vm.say(4, 5);
			vm.setFlag(kTestedDoor, 2);
		} else {
			pressButton(vm);
			vm.say(4, 5 + vm.randomVariant(2));
		}
		break;
	case 303: // Look at the red button.
		vm.say(3, vm.flag(kTestedDoor) != 0);
		break;
	case 305: // Look at the deck hatches.
		if (vm.flag(kHatchesOpen)) {
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.say(5, 2 + vm.randomVariant(2));
		} else {
			// Brian learns about the second hold while the broom props the door open.
			const uint variant = vm.restoredContentEnabled() && vm.flag(kBlockedDoor) ? vm.randomVariant(3) : 0;
			if (variant == 2)
				vm.say(2, 2);
			else
				vm.say(5, variant);
		}
		break;
	case 306: // Open the hatches.
	case 313: // Open the deck hatches from the panel.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
		} else if (vm.flag(kHatchesOpen)) {
			vm.say(6, 1);
		} else if (action == 306 && !vm.flag(kSawHatches)) {
			vm.say(6);
		} else if (vm.flag(kNeedMagnets)) {
			if (vm.flag(kMagnetRequest) == 2) {
				openHatches(vm);
				vm.sayGlobal(27);
			} else {
				vm.say(13, 1);
			}
		} else {
			if (!vm.flag(kSawHatches)) {
				vm.approach(976, 466, 0);
				vm.say(12);
				vm.setFlag(kSawHatches);
			}
			if (vm.flag(kLockedIn) == 2) {
				vm.say(13, 1);
				openHatches(vm);
			} else if (action == 313 && vm.restoredContentEnabled() && !vm.randomVariant(3)) {
				vm.say(13, 2);
			} else if (vm.randomVariant(2)) {
				vm.say(13);
			} else {
				vm.sayGlobal(32, vm.randomVariant(2));
			}
		}
		break;
	case 307: // Go out onto the deck.
		vm.say(7, vm.flag(kNeedMagnets));
		break;
	case 308: // Inspect the water tank or neutrantonite detector.
		if (vm.flag(kCleaning))
			vm.say(8, 5);
		else if (vm.flag(kTankDrained))
			vm.say(8, 3 + vm.randomVariant(2));
		else if (vm.flag(kDivePlan)) {
			vm.say(8, vm.flag(kSawDiveTank) ? 1 + vm.randomVariant(2) : 2);
			vm.setFlag(kSawDiveTank);
		} else if (vm.flag(kAskedSub)) {
			vm.say(8, vm.flag(kSawTank) ? vm.randomVariant(2) : 0);
			vm.setFlag(kSawTank);
		} else {
			vm.say(8);
		}
		break;
	case 309: // Use the tank or operate the detector.
		if (vm.flag(kUpperWalkway))
			vm.say(40, vm.randomVariant(2));
		else if (vm.flag(kCleaning))
			vm.say(9, vm.flag(kDetectorVerb) ? 4 : 3);
		else if (vm.flag(kTankDrained) && vm.flag(kDrainedTankVerb))
			vm.sayGlobal(7);
		else if (!vm.flag(kTankDrained) && vm.flag(kTankVerb) == 2) {
			if (vm.randomVariant(2))
				vm.say(9, vm.restoredContentEnabled() ? 2 : 1);
			else
				vm.sayGlobal(7);
		} else if (!vm.flag(kTankDrained) && vm.flag(kTankVerb) == 1) {
			if (vm.randomVariant(2))
				vm.say(9, 1);
			else
				vm.sayGlobal(14, vm.randomVariant(3));
		} else if (vm.randomVariant(2))
			vm.say(9);
		else
			vm.sayGlobal(6, vm.randomVariant(2));
		break;
	case 311: // Search the toolbox.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
		} else if (!vm.flag(kTookTool)) {
			vm.say(11);
			vm.say(11, 1);
			vm.approach(404, 475, 7);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(11, 2);
			vm.reach(4, 0);
			vm.changeFlag(kTookTool);
			vm.receive(kSaw, 11, 3);
		} else {
			vm.say(11, 4);
		}
		break;
	case 312: // Inspect the hatch controls.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
			break;
		}
		vm.approach(976, 466, 0);
		vm.say(12, vm.flag(kSawHatches));
		vm.setFlag(kSawHatches);
		break;
	case 314: // Look at the intercom.
		vm.say(14, vm.flag(kCalledIntercom));
		break;
	case 315: // Use the intercom to call Sushi.
		if (vm.flag(kUpperWalkway))
			vm.say(40, vm.randomVariant(2));
		else
			useIntercom(vm);
		break;
	case 316: // Look at the upper door.
		vm.say(16, vm.randomVariant(2));
		break;
	case 317: // Open the upper door or leave the cargo hold.
	case 319: // Enter the password at the upper door.
		if (!vm.flag(kUpperWalkway)) {
			vm.say(41, vm.randomVariant(2));
		} else if (vm.flag(kLockedIn)) {
			if (vm.flag(kLockedIn) == 1) {
				vm.animate(24, 0, 40);
				vm.setPosition(159, 255, 0);
				vm.delay(1300);
				vm.say(17);
				vm.delay(500);
				vm.animate(24, 0, 40);
				vm.setPosition(159, 255, 0);
				vm.say(17, 1);
				vm.setFlag(kLockedIn, 2);
			} else {
				vm.say(17, 2);
				vm.animate(24, 0, 40);
				vm.setPosition(159, 255, 0);
				vm.delay(500);
				vm.say(17, 3);
			}
		} else if (action == 317 && !vm.flag(kOpenedTankDoor)) {
			vm.tryYachtDoor(23, 25);
			vm.setFlag(kOpenedTankDoor);
		} else {
			vm.setFlag(kOpenedTankDoor);
			vm.animate(24, 0, 34);
			vm.moveDoor(14, true);
			vm.animate(24, 35, 40);
			vm.waitForDoor();
			vm.animate(25, 0, 16);
			vm.goTo(4131);
		}
		break;
	case 320: { // Look at the stairs.
		const byte remark = vm.flag(kStairsRemarks);
		const Common::Point pos = vm.position();
		if (remark < 2)
			vm.approach(pos.x, pos.y, 4);
		vm.say(20, remark);
		if (remark == 1) {
			vm.reach(3, 0);
		} else if (remark == 2) {
			vm.approach(pos.x, pos.y, vm.flag(kUpperWalkway) ? 3 : 7);
			vm.say(20, 3);
		}
		vm.setFlag(kStairsRemarks, (remark + 1) % 3);
		break;
	}
	case 321: // Go up or down the stairs.
		if (vm.flag(kUpperWalkway)) {
			if (!vm.flag(kSawStairsDown))
				vm.say(21);
			vm.setFlag(kSawStairsDown);
			vm.animate(33, 0, 46);
			vm.animate(21, 0, 61);
			vm.changeFlag(kUpperWalkway, 0);
			vm.setPosition(235, 471, 5);
		} else {
			vm.approach(235, 471, 1);
			vm.animate(31, 0, 96);
			vm.animate(32, 0, 19);
			vm.changeFlag(kUpperWalkway);
			vm.setPosition(159, 255, 0);
		}
		break;
	case 323: // Climb the ladder.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
			break;
		}
		vm.approach(590, 511, 1);
		if (vm.flag(kHatchesOpen)) {
			vm.say(23, 4);
			vm.animate(27, 0, 52);
			vm.animate(46, 1, 107);
			vm.animate(46, 108, 146, true);
			vm.say(23, 5);
			vm.setFlag(kLockedIn, 0);
			vm.goTo(4112);
		} else {
			vm.animate(27, 0, 68);
			if (vm.flag(kTriedLadder) && vm.flag(kTankDrained) && !vm.flag(kCleaning)) {
				vm.say(23, 2);
				vm.say(23, 3);
			} else {
				vm.say(23, vm.flag(kTriedLadder));
			}
			vm.setFlag(kTriedLadder);
			vm.animate(27, 68, 0);
			vm.setPosition(590, 511, 5);
		}
		break;
	case 326: // Look at the broom blocking the door.
		vm.say(26);
		vm.say(26, vm.flag(kBlockedDoor));
		break;
	case 327: // Remove the broom from the door.
		if (vm.flag(kUpperWalkway))
			vm.say(40, vm.randomVariant(2));
		else if (vm.randomVariant(2))
			vm.say(27);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 328: // Look at the shut-off valve.
		if (!vm.flag(kTankDrained)) {
			vm.say(28);
		} else if (!vm.flag(kExaminedValve)) {
			vm.say(28, 1);
			vm.say(28, 2);
			vm.setFlag(kExaminedValve);
		} else {
			vm.say(28, 1 + vm.randomVariant(2));
		}
		break;
	case 329: // Open the shut-off valve.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
		} else if (!vm.flag(kDivePlan)) {
			vm.sayGlobal(32, vm.randomVariant(2));
		} else if (vm.flag(kTankDrained)) {
			if (vm.randomVariant(2))
				vm.sayGlobal(1, 2);
			else
				vm.sayGlobal(32, 1);
		} else {
			vm.say(29);
			vm.approach(451, 433, 0);
			vm.animate(48, 0, 13);
			vm.say(29, 1);
			vm.animate(48, 40, 97);
			vm.animate(49, 0, 120);
			vm.say(29, 2);
			vm.animate(48, 115, 176);
			vm.changeFlag(kTankDrained);
			vm.background(39);
			vm.checkDive();
		}
		break;
	case 330: // Brush or block the door with the broom.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
		} else if (!vm.flag(kTestedDoor)) {
			vm.say(30);
		} else {
			vm.say(30, 1);
			vm.approach(1384, 515, 1);
			vm.animate(28, 0, 93);
			vm.queueTake(kBroom);
			vm.changeFlag(kBlockedDoor);
			vm.approach(1384, 515, 7);
			vm.say(30, 2);
			vm.approach(1247, 433, 0);
			vm.say(30, 3);
			vm.reach(4, 0);
			vm.receive(kTies, 30, 4, 2);
			vm.say(30, 5);
			vm.approach(998, 397, 7);
			vm.say(30, 6);
			vm.approach(1484, 443, 1);
			vm.say(30, 7);
			vm.approach(1244, 496, 5);
		}
		break;
	case 331: // Use the diving tubes or hose on the door.
		if (vm.flag(kDivePlan))
			vm.say(31, vm.flag(kTankDrained));
		else
			vm.sayGlobal(1, 2);
		break;
	case 332: // Try draining the tank with the makeshift hose.
		if (!vm.flag(kTankDrained)) {
			vm.say(31);
		} else {
			vm.say(32, vm.flag(kExplainedHose) ? vm.randomVariant(2) : 0);
			vm.setFlag(kExplainedHose);
		}
		break;
	case 333: // Climb onto the deck with the electromagnets.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
			break;
		}
		vm.say(33);
		if (!vm.flag(kHatchesOpen))
			openHatches(vm);
		vm.approach(639, 434, 1);
		vm.say(33, 1);
		vm.animate(51, 0, 133);
		vm.animate(51, 134, 176, true);
		vm.say(33, 2);
		for (uint i = 0; i < 2; ++i) {
			vm.delay(500);
			vm.effect(68);
			vm.delay(i ? 700 : 500);
			vm.effect(69);
			vm.delay(800);
			vm.footstep(2, 320, 200);
		}
		vm.delay(150);
		vm.footstep(2, 320, 200);
		vm.delay(800);
		vm.effect(68);
		vm.delay(1000);
		vm.footstep(12, 300, 200);
		vm.delay(200);
		vm.footstep(12, 300, 200);
		vm.say(33, 3);
		vm.effect(61);
		vm.delay(300);
		vm.effect(60);
		vm.say(33, 4);
		vm.footstep(2, 1000, 200);
		vm.delay(1000);
		vm.footstep(2, 1000, 200);
		vm.setPosition(1150, 455, 4);
		vm.animate(52, 0, 39);
		vm.say(33, 5);
		vm.animate(52, 50, 62);
		vm.fadeRoom(500, false);
		vm.goTo(4085);
		break;
	case 334: // Block the door with the trident.
		vm.say(34, vm.flag(kBlockedDoor) != 0);
		break;
	case 335: // Saw through the broom blocking the door.
		if (vm.flag(kUpperWalkway)) {
			vm.say(40, vm.randomVariant(2));
		} else if (vm.flag(kBlockedDoor) == 1) {
			vm.say(35);
			vm.approach(1384, 515, 1);
			vm.say(35, 1);
			vm.animate(47, 0, 51);
			vm.receive(kBroomPiece, 35, 2);
			vm.animate(47, 56, 61);
			vm.changeFlag(kBlockedDoor, 2);
			vm.setFlag(kLockedIn);
		} else {
			vm.say(35, 3);
		}
		break;
	case 337: // Use the wine jugs with the tank.
		if (!vm.flag(kJugContents))
			vm.sayGlobal(301);
		else if (vm.flag(kTankDrained))
			vm.sayGlobal(25);
		else
			vm.sayGlobal(32, 1);
		break;
	case 338: // Try to enter cargo hold 2.
		vm.say(38);
		if (vm.randomVariant(2))
			vm.approach(998, 397, 7);
		else
			vm.approach(1484, 443, 1);
		vm.say(38, 1 + vm.randomVariant(2));
		vm.approach(1244, 496, 5);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
