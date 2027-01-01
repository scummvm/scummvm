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

class Scene4120 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;

private:
	static void returnToHallway(RunawayEngine &vm, bool wine);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ELEVATOR", {253, 510}, {100, 500}, 301, 302, 0, 1, 1, 2, "GO TO CYLINDRICAL TUBE"},
	{"ROOM", {535, 445}, {535, 300}, 303, 304, 0, -1, 4, 4, nullptr},
	{"DOOR", {1438, 433}, {1410, 365}, 305, 306, 0, 1, 1, 2, "OPEN #"},
	{"NUMBERED PANEL", {1438, 433}, {1470, 420}, 307, 308, 0, 1, 1, 2, "USE #"},
	{"HALLWAY", {1022, 382}, {1150, 320}, 309, 310, 0, 3, 4, 4, "RETURN TO STATE ROOM"},
	{"DIVING SUIT", {360, 485}, {250, 440}, 311, 312, 0, 0, 1, 2, "MOVE #"},
	{"PAINTING", {940, 450}, {930, 405}, 313, 314, 0, 0, 1, 2, "GET PAINTING"}
};

const ItemAction kItems[] = {
	{kTrident, 3, 319, "FORCE THE DOOR USING THE TRIDENT"}, // Force or block the door with the trident.
	{kJugs, 5, 328, "STORE WINE JUGS IN THE STATE ROOM"}, // Store the wine jugs in the stateroom.
	{kHelmet, 6, 321, "PLACE TELEPATHIC HELMET ONTO DIVING SUIT"}, // Put the telepathic helmet on the diving suit.
	{kTube, 6, 322, nullptr}, // Use one diving tube on the suit.
	{kTubes, 6, 322, nullptr}, // Use the diving tubes on the suit.
	{kHose, 6, 322, nullptr}, // Use the makeshift hose on the suit.
	{kSaw, 6, 325, "DRAW AND QUARTER THE DIVING SUIT"}, // Cut up the diving suit with the saw.
	{kMarker, 7, 327, "SIGN PAINTING"} // Sign the painting with the marker.
};

const Response kResponses[] = {
	{321, 21}, // Put the telepathic helmet on the diving suit.
	{322, 22}, // Use the diving tubes or hose on the diving suit.
	{325, 25}, // Cut up the diving suit with the saw.
	{327, 27} // Sign the painting with the marker.
};

void listenAtDoor(RunawayEngine &vm) {
	if (!vm.flag(kHeardJoshua)) {
		vm.effect(145);
		vm.setFlag(kHeardJoshua);
	}
}

} // End of anonymous namespace

static const Hotspot kHallwayElevator = {"ELEVATOR", {253, 510}, {100, 500}, 301, 302, 0, 1, 4, 4, "GO UP IN THE ELEVATOR"};

static const Hotspot kOpenHallDoor = {"DOOR", {1438, 433}, {1410, 365}, 305, 306, 0, 1, 4, 4, "GO THROUGH DOOR"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kMask}, {18, RoomGraphic::kAnimation},
	{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation},
	{26, RoomGraphic::kPatch}, {27, RoomGraphic::kPatch}, {28, RoomGraphic::kAnimation},
	{30, RoomGraphic::kAnimation}, {32, RoomGraphic::kAnimation}
};

static const Scene4120 kHallwayScene;

const Room kScene4120 = {
	kHallway, 1560, 600, 34, {0, 0, 536, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kHallwayScene
};

void Scene4120::init(RunawayEngine &vm, bool restore) const {
	if (!restore)
		vm.setFlag(kSuitVerb, vm.randomVariant(3));
}

void Scene4120::enter(RunawayEngine &vm, uint entry) const {
	switch (entry) {
	case 4121:
		vm._position = Common::Point(253, 510);
		vm._facing = 3;
		vm.animate(15, 0, 16);
		vm.moveDoor(11, false);
		break;
	case 4122:
		vm._position = Common::Point(1335, 418);
		vm._facing = 5;
		if (vm.flag(kSawHose) && !vm.flag(kSawJoshuaAtLift)) {
			vm.setFlag(kSawJoshuaAtLift);
			vm.setPosition(512, 418, 5);
			vm.animate(28, 0, 65, true);
			vm.fadeRoom(250, true);
			vm.reply(60, 0, 29);
			vm.moveDoor(11, false);
			vm.animate(28, 76, 87);
			vm.setPosition(1335, 418, 5);
		}
		vm.animate(20, 0, 17);
		vm.moveDoor(18, false);
		break;
	case 4123:
		vm._position = Common::Point(528, 408);
		vm._facing = 4;
		if (vm.flag(kAskedPad) == 2 && !vm.flag(kSawJoshuaAtDoor)) {
			vm.setFlag(kSawJoshuaAtDoor);
			vm.setPosition(1048, 408, 4);
			vm.animate(30, 0, 43, true);
			vm.fadeRoom(250, true);
			vm.reply(60, 1, 29);
			vm.delay(3500, true);
			vm.moveDoor(18, false);
			vm.waitForDoor();
			vm.setPosition(528, 408, 4);
		}
		vm._npcFrame = 20;
		vm.approach(530, 540, 4);
		break;
	default:
		vm._position = Common::Point(1022, 382);
		vm._facing = 3;
		returnToHallway(vm, false);
		break;
	}
}

void Scene4120::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 4000 < elapsed)
		vm.setFlag(kSuitVerb, vm.randomVariant(3));
}

void Scene4120::advance(RunawayEngine &vm) const {
	// The workshop door responds to Brian's proximity on either side.
	const int dx = vm._position.x - 535, dy = vm._position.y - 400;
	const int distance = dx * dx + dy * dy;
	if (vm._animation == 28 || vm._heldAnimation == 28) {
		if (vm._animation == 28 && vm._animationFrame >= 76)
			vm._camera.x = MIN<int>(536, vm._camera.x + 60);
		return;
	}
	if (vm._animation == 30 || vm._heldAnimation == 30) {
		if (vm._doorDirection < 0 && vm._overlay == 18)
			vm._camera.x = MAX<int>(16, vm._camera.x - 50);
		return;
	}
	if (!vm._npcFrame || vm._npcFrame == 20) {
		if (!vm._npcFrame ? distance >= 15000 : distance <= 18000)
			return;
		vm._audio.playAt(30, 541, 100, 442, 102);
		vm._npcDirection = vm._npcFrame ? -1 : 1;
	}
	vm._npcFrame += vm._npcDirection;
}

void Scene4120::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const byte zone = vm.walkZone(vm._position);
	if (!vm.flag(kTookTrident))
		vm.drawGraphic(27);
	if (vm.flag(kJugContents))
		vm.drawGraphic(26);
	if (zone != 6)
		vm.drawGraphic(7, vm._npcFrame);
	uint panel = 0;
	if (anim == 22 && frame < 34)
		panel = (frame >= 8) + (frame >= 14) + (frame >= 20) + (frame >= 26);
	vm.drawGraphic(9, panel);
	vm.drawGraphic(18, anim == 20 || (anim == 30 && vm._overlay != 18) ? 129 : vm.doorFrame(18));
	const uint lift = anim == 15 || (anim == 28 && frame <= 65) ? 20 : vm.doorFrame(11);
	const bool behindDoor = (anim == 13 && frame < 26) || (anim == 28 && frame >= 80);
	if (!behindDoor)
		vm.drawGraphic(11, lift);
	if (!vm._animation && vm._speechIndex >= 0 && ((anim == 24 && frame == 272) || (anim == 28 && frame == 65))) {
		vm.drawGraphic(anim, frame + vm._audio.mouth(vm._system->getMillis() - vm._speechStart));
	} else if (!vm._animation && vm._speechIndex >= 0 && anim == 24 && (frame == 91 || frame == 212)) {
		const int range = frame == 91 ? 6 : 3;
		const int step = (vm._system->getMillis() - vm._speechStart) / 60 % (range * 2);
		vm.drawGraphic(24, frame - range + ABS(range - step));
	} else {
		vm.drawActor();
	}
	if (behindDoor)
		vm.drawGraphic(11, lift);
	if (zone == 6)
		vm.drawGraphic(7, vm._npcFrame);
	if (zone == 5)
		vm.drawGraphic(6);
	if (anim == 13 && frame >= 26)
		vm.drawGraphic(17);
	vm.drawGraphic(4, 0, 67 - vm._camera.x / 8);
	vm.drawGraphic(5, 0, -vm._camera.x / 2);
}

uint Scene4120::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 24 || vm._animation == 28 || vm._animation == 30)
		return 80;
	return kAnimationFrameTime;
}

void Scene4120::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{13, 10, 541, 100, {5, 10, 23}},
		{15, 10, 541, 100, {6, 12, 16}},
		{20, 10, 1453, 100, {5, 10, 15}},
		{22, 10, 1453, 100, {38, 55, 61}},
		{24, 10, -1, 0, {2, 15, 32, 142, 149, 186, 285}},
		{28, 10, -1, 0, {8, 15, 20, 26, 31, 36, 43}},
		{28, 2, -1, 0, {49, 56, 62}},
		{30, 10, 1400, 100, {1, 8}},
		{30, 2, 1400, 100, {14, 21, 28, 36}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{13, 14, 32, 1},
		{13, 19, 33, 1}, {13, 33, 34, 1},
		{13, 41, 35, 1}, {13, 46, 34, 1},
		{22, 8, 25, 1},
		{22, 14, 26, 1}, {22, 20, 27, 1}, {22, 26, 28, 1},
		{22, 32, 29, 1},
		{24, 54, 140, 1}, {24, 68, 144, 1}, {24, 112, 141, 1},
		{24, 135, 142, 1},
		{24, 165, 143, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene4120::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, p.y * 15 / 17 - 85 - MAX(0, p.x - 850) / 25);
}

const Hotspot *Scene4120::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm.flag(kUsedLift))
		return &kHallwayElevator;
	if (id == 3 && vm.flag(kOpenedHallDoor))
		return &kOpenHallDoor;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene4120::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 1 && !vm.flag(kUsedLift)) return vm._strings.translate("CYLINDRICAL TUBE");
	if (id == 2 && !vm.flag(kMetSaturn)) return vm._strings.translate("NEPTUNE SUITE");
	return RunawayScene::hotspotName(vm, id);
}

bool Scene4120::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 2 && vm.flag(kMetSaturn)) || (id == 3 && vm.flag(kOpenedHallDoor));
}

Combination Scene4120::itemAction(const RunawayEngine &vm, byte id) const {
	if (id == 3 && vm._selected == kTrident && vm.flag(kPassword))
		return {319, "BLOCK THE DOOR SHUT USING THE TRIDENT"};
	return RunawayScene::itemAction(vm, id);
}

const char *Scene4120::actionCaption(const RunawayEngine &vm, byte id, bool use) const {

	if (use && id == 4 && vm.flag(kPassword))
		return "ENTER PASSWORD";
	if (use && id == 6) {
		static const char *const verbs[] = {"MOVE DIVING SUIT", "PUT ON DIVING SUIT", "GET DIVING SUIT"};
		return verbs[vm.flag(kSuitVerb)];
	}
	return nullptr;
}

bool Scene4120::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Inspect the cylindrical elevator.
	case 302: // Take the elevator up.
		if (!vm.flag(kUsedLift)) {
			if (action == 301)
				vm.approach(253, 510, 6);
			vm.say(1);
			vm.setFlag(kUsedLift);
		} else if (action == 301) {
			vm.say(1, 1);
			vm.say(1, 2 + vm.randomVariant(2));
			break;
		} else {
			vm.say(2, vm.randomVariant(2));
		}
		vm.animate(13, 0, 18);
		vm.moveDoor(11, true);
		vm.animate(13, 19, 25);
		vm.waitForDoor();
		vm.animate(13, 26, 51);
		vm.goTo(4091);
		break;
	case 303: // Look into the Neptune Suite.
		vm.say(3, vm.flag(kMetSaturn));
		break;
	case 304: // Enter Saturn's room.
		if (!vm.flag(kMetSaturn))
			vm.say(4);
		vm.approach(535, 445, 0);
		vm.approach(528, 408, 0);
		vm.goTo(4101);
		break;
	case 305: // Look at the door.
		vm.say(5);
		listenAtDoor(vm);
		break;
	case 306: // Open or go through the door.
	case 308: // Use the panel or enter the password.
		if (vm.flag(kPassword)) {
			if (!vm.flag(kOpenedHallDoor))
				vm.say(8, 2);
			vm.animate(22, 0, 33);
			vm.moveDoor(18, true);
			vm.animate(22, 34, 37);
			if (!vm.flag(kOpenedHallDoor))
				vm.say(8, 3);
			vm.animate(22, 38, 39, !vm.flag(kOpenedHallDoor));
			vm.waitForDoor();
			vm.animate(22, 40, 65);
			vm.setFlag(kOpenedHallDoor);
			vm.goTo(4130);
		} else if (action == 306) {
			vm.say(6);
			listenAtDoor(vm);
		} else {
			vm.say(8, vm.flag(kTriedPassword));
			listenAtDoor(vm);
			vm.setFlag(kTriedPassword);
		}
		break;
	case 307: // Look at the numbered panel.
		vm.say(7, vm.flag(kOpenedHallDoor));
		break;
	case 309: // Look down the hallway.
		vm.say(9, vm.flag(kUsedLift));
		break;
	case 310: // Return to the stateroom.
		vm.say(10, vm.randomVariant(3));
		break;
	case 311: // Look at the diving suit.
		if (!vm.flag(kSawSuit)) {
			vm.approach(360, 485, 7);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(11);
			vm.setFlag(kSawSuit);
			if (!vm.flag(kJugContents))
				break;
		}
		if (vm.flag(kJugContents)) {
			vm.say(11, vm.flag(kSawSuit) == 2 ? 1 + vm.randomVariant(2) : 2);
			vm.setFlag(kSawSuit, 2);
		} else {
			vm.say(11, 1);
		}
		break;
	case 312: // Move, wear or take the diving suit.
		if (!vm.flag(kSuitVerb)) {
			vm.sayGlobal(7);
		} else if (vm.flag(kSuitVerb) == 1) {
			vm.say(12);
			if (vm.randomVariant(2))
				vm.say(12, 1);
		} else {
			vm.sayGlobal(6, vm.randomVariant(2));
		}
		break;
	case 313: // Look at the painting.
		if (!vm.flag(kSawPainting)) {
			vm.approach(940, 450, 0);
			vm.say(13);
			vm.approach(1075, 445, 0);
			vm.say(13, 1);
			vm.approach(1075, 445, 4);
			vm.setFlag(kSawPainting);
			vm.say(13, 2);
		} else if (vm.restoredContentEnabled() && !vm.randomVariant(3)) {
			vm.say(13, 3);
		} else {
			vm.say(13, vm.randomVariant(2));
		}
		break;
	case 314: // Take the painting.
		switch (vm.flag(kTriedPainting) ? vm.randomVariant(3) : 0) {
		case 0: vm.say(14); break;
		case 1: vm.sayGlobal(3); break;
		case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
		}
		vm.setFlag(kTriedPainting);
		break;
	case 319: // Force or block the door with the trident.
		vm.say(19, vm.flag(kPassword));
		break;
	case 328: // Store the wine jugs in the stateroom.
		if (vm.flag(kJugContents)) {
			vm.sayGlobal(26);
			break;
		}
		vm.say(28);
		vm.approach(1022, 382, 7);
		vm.say(28, 1);
		// Brian continues down the corridor, out of sight, while he talks.
		vm.delay(300, true);
		for (int y = 400; y <= 900; y += 100) {
			vm.footstep(10, 1148, y, true);
			vm.delay(400, true);
		}
		vm.effect(36, true);
		vm.say(28, 2);
		vm.effect(37, true);
		vm.effect(38, true);
		vm.say(28, 3);
		vm.delay(800);
		vm.say(28, 4);
		vm.effect(39);
		vm.fadeRoom(220, false);
		vm.setPosition(1022, 382, 3);
		returnToHallway(vm, true);
		break;
	default: return false;
	}
	return true;
}

void Scene4120::returnToHallway(RunawayEngine &vm, bool wine) {
	if (wine) {
		vm.delay(2000);
		vm.say(0);
		vm.fadeRoom(1000, true);
		vm.say(0, 1);
	} else {
		vm.movie(58);
	}
	vm.animate(24, 0, 84);
	vm.animate(24, 85, 91, true);
	vm.say(0, 2);
	vm.animate(24, 92, 120);
	vm.say(0, 3);
	vm.animate(24, 121, 178);
	vm.animate(24, 179, 208, true);
	vm.say(0, 4);
	vm.animate(24, 209, 212, true);
	vm.say(0, 5);
	vm.animate(24, 213, 272);
	vm.say(0, 6);
	vm.say(0, wine ? 15 : 7);
	if (wine) {
		vm.changeFlag(kJugContents);
		vm.showItem(kJugs);
		vm.say(0, 16);
		vm.hideItem();
	} else {
		vm.animate(24, 283, 286);
	}
	vm.setPosition(1210, 420, 4);
	vm.say(0, wine ? 17 : 8);
	if (wine) {
		vm.delay(1000);
		vm.moveHead(RunawayHeadMovement::kLeft, 4, true);
		vm.reply(60, 2, 29);
		vm.reach(2, 0);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
