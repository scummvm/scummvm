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

class Scene1100 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1 || id == 2; }
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"OUTSIDE OF THE HYDROPLANE", {948, 448}, {949, 447}, 301, 302, 0, 1, 4, 4, "GET OUT OF THE HYDROPLANE"},
	{"PILOT'S CABIN", {228, 281}, {228, 281}, 303, 304, 0, 1, 4, 4, "ENTER THE PILOT'S CABIN"},
	{"COMPARTMENT", {514, 482}, {600, 450}, 305, 306, 0, 1, 1, 2, "OPEN #"},
	{"BOXES", {1113, 523}, {1228, 482}, 307, 308, 0, 1, 1, 2, "GRAB SOMETHING FROM THE BOXES"},
	{"SHARD OF GLASS", {1046, 497}, {1105, 431}, 309, 310, 1, 1, 1, 2, nullptr},
	{"ITEMS THROWN ONTO THE FLOOR", {408, 409}, {}, 311, 312, -1, -1, 1, 2, nullptr},
	{"TAIL OF THE HYDROPLANE", {1687, 546}, {1687, 590}, 313, 314, 0, 0, 1, 4, nullptr}
};

const ItemAction kItems[] = {
	{kKey, 3, 315, "PUT # IN @"}, // Unlock the compartment with the key.
	{kTool, 3, 316, "FORCE OPEN COMPARTMENT"}, // Force the compartment open with the tool.
	{kBranch, 3, 318, "FORCE OPEN COMPARTMENT"}, // Pry open the compartment with the branch.
	{kSnowshoes, 3, 319, nullptr}, // Put the snowshoes back in the compartment.
	{kMonkey, 4, 70, nullptr} // Put the monkey in the boxes.
};

const Response kResponses[] = {
	{318, 16} // Pry open the compartment with the branch.
};

void examineBoxes(RunawayEngine &vm) {
	if (vm.flag(kSawBoxes)) {
		vm.say(5, vm.restoredContentEnabled() && vm.flag(kSearchedBoxes) ? 2 + vm.randomVariant(2) : 2);
		return;
	}
	vm.moveHead(RunawayHeadMovement::kDown, 1);
	vm.say(5);
	vm.approach(1113, 523, 3);
	vm.say(5, 1);
	vm.setFlag(kSawBoxes);
}

void useKey(RunawayEngine &vm) {
	if (!vm.flag(kWeldedKey)) {
		vm.say(13, vm.flag(kTriedKey));
		vm.setFlag(kTriedKey);
		return;
	}
	if (!vm.flag(kFiledKey)) {
		if (vm.flag(kTriedWeld)) {
			vm.say(13, 4);
			return;
		}
		vm.say(13, 2);
		vm.animate(26, 0, 27);
		vm.effect(83);
		vm.animate(26, 28, 35);
		vm.animate(26, 24, 48);
		vm.approach(514, 482, 3);
		vm.say(13, 3);
		vm.setFlag(kTriedWeld);
		return;
	}
	vm.say(13, 5);
	vm.animate(20, 0, 27);
	vm.effect(81);
	vm.animate(20, 28, 29);
	vm.effect(82);
	vm.moveDoor(18, true);
	vm.animate(20, 30, 35);
	vm.animate(20, 36, 70, true);
	vm.say(13, 6);
	vm.waitForDoor();
	vm.changeFlag(kUnlocked);
	vm.queueTake(kKey);
	vm.setPosition(514, 482, 1);
	vm.say(13, 7);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{18, RoomGraphic::kAnimation}, {24, RoomGraphic::kPatch}, {25, RoomGraphic::kPatch},
	{28, RoomGraphic::kAnimation}
};

static const Scene1100 kPlaneScene;

const Room kScene1100 = {
	kPlane, 1688, 600, 30, {0, 0, 564, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 0, 80, kPlaneScene
};

void Scene1100::enter(RunawayEngine &vm, uint entry) const {
	switch (entry) {
	case 1103:
		vm._position = Common::Point(1687, 546);
		vm._facing = 4;
		vm.movie(10);
		vm.animate(22, 0, 0);
		vm.say(0);
		vm._commands.push({RunawayEngine::kRoomSound, 0});
		vm.animate(22, 1, 114);
		vm.animate(22, 115, 144, true);
		vm.say(0, 1);
		vm.setPosition(969, 513, 4);
		vm.say(0, 2);
		vm.approach(228, 281, 0);
		vm.animate(14, 0, 27);
		vm.goTo(1081);
		break;
	case 1101:
		vm._position = Common::Point(948, 448);
		vm._facing = 5;
		vm.animate(10, 0, 19);
		break;
	case 1102:
		vm._position = Common::Point(228, 281);
		vm._facing = 4;
		vm.animate(16, 0, 45);
		vm.setPosition(228, 281, 4);
		if (!vm.flag(kEnteredPlane)) {
			vm.lookAround();
			vm.say(0, 3);
			vm.approach(348, 397, 3);
			vm.lookAround();
			vm.approach(729, 556, 3);
			vm.lookAround();
			vm.approach(1687, 546, 3);
			vm.moveHead(RunawayHeadMovement::kLeft, 1);
			vm.say(0, 4);
			vm.approach(942, 546, 4);
			vm.say(0, 5);
			vm.changeFlag(kEnteredPlane);
		}
		break;
	case 1104:
		vm._position = Common::Point(942, 546);
		vm._facing = 4;
		vm.say(0, 5);
		vm.setFlag(kEnteredPlane);
		break;
	}
}

void Scene1100::advance(RunawayEngine &vm) const {
	if (vm._doorDirection && ++vm._overlayFrame == 38)
		vm._doorDirection = 0;
}

void Scene1100::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {70, 60, 70}, {65, 55, 65}, {60, 50, 60}, {55, 45, 55}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
}

void Scene1100::draw(RunawayEngine &vm) const {
	const uint animation = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (vm.flag(kTookClip))
		vm.drawGraphic(24);
	if (vm.flag(kTookGlass))
		vm.drawGraphic(25);
	if (vm._position.y >= 356) {
		vm.drawGraphic(6, vm._roomTime / 80);
		vm.drawGraphic(8, vm._roomTime / 80);
	}
	vm.drawGraphic(18, vm.flag(kUnlocked) ? (vm.flag(kTookSnowshoes) ? 39 : 38) : vm._overlayFrame);
	if (animation == 20) {
		// Brian holds frame 44 for six ticks while the compartment opens independently.
		vm.drawGraphic(20, frame <= 44 ? frame : MAX<uint>(44, frame - 5));
	} else {
		vm.drawActor();
	}
	vm.drawGraphic(4);
	vm.drawGraphic(5, 0, 141 - vm._camera.x / 4);
	if (vm._position.y < 356) {
		vm.drawGraphic(6, vm._roomTime / 80);
		vm.drawGraphic(8, vm._roomTime / 80);
	}
}

void Scene1100::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{10, 2, 967, 364, {8}},
		{14, 2, 228, 240, {10, 21, 29, 40, 51}},
		{16, 2, 228, 240, {8, 19, 28, 36}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	if (vm._animation == 22) {
		// Brian moves down the aisle while the camera follows the opening sequence.
		static const byte frames[] = {9, 11, 18, 20, 22, 29, 61, 64, 68, 71, 78, 83, 90, 100};
		for (uint i = 0; i < ARRAYSIZE(frames); ++i) {
			if (first <= frames[i] && frames[i] <= last)
				vm._audio.playFootstep(2, 1482 - 45 * MIN<uint>(i, 12), 546);
		}
	}
}

int Scene1100::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.x > 729 || p.y >= 556)
		return 455;
	if (p.y < 445)
		return 405 + (p.y - 445) * 170 / 145;
	return 405 + (p.y - 445) * 50 / 111;
}

void Scene1100::adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const {
	// The thin strip behind the boxes is used for the scripted walk to the tail.
	if (!vm.walkZone(target))
		target.x = CLIP<int>(target.x, 200, 1130);
}

void Scene1100::adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const {
	if (action == 301 && !vm.flag(kSawDoor))
		walk.mode = -1;
	else if (action == 307 && !vm.flag(kSawBoxes))
		walk.mode = 1;
	else if (action == 308 && vm.flag(kSearchedBoxes))
		walk.mode = 0;
	else if (action == 315)
		walk.mode = 1;
	else if (action == 319)
		walk.mode = -1;
	if (id == 2)
		walk.facing = 0;
}

byte Scene1100::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if ((id == 5 && vm.flag(kTookGlass)) || (id == 6 && vm.flag(kTookClip) && !vm._restoredContent))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

Combination Scene1100::itemAction(const RunawayEngine &vm, byte id) const {
	if (id == 3 && vm.flag(kUnlocked) && vm._selected != kSnowshoes)
		return {vm._selected == kMonkey ? 70u : 317u, "PUT # IN @"};
	return RunawayScene::itemAction(vm, id);
}

const char *Scene1100::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 1 && !use && (vm.flag(kSawDoor) || vm.flag(kEnteredJungle)))
		return "LOOK AT THE JUNGLE";
	if (id == 3 && vm.flag(kUnlocked))
		return use ? "TAKE ITEMS OUT OF THE COMPARTMENT" : "LOOK INSIDE THE COMPARTMENT";
	if (id == 4 && use && vm.flag(kSearchedBoxes))
		return "GET CAPOTE THE PUPPY";
	return nullptr;
}

bool Scene1100::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look outside the hydroplane.
		if (!vm.flag(kSawDoor) && !vm.flag(kEnteredJungle))
			vm.approach(948, 448, 1);
		vm.say(1, vm.flag(kSawDoor) || vm.flag(kEnteredJungle));
		vm.setFlag(kSawDoor);
		break;
	case 302: // Leave the hydroplane.
		vm.animate(12, 0, 18);
		vm.goTo(1051);
		break;
	case 303: // Look at the cockpit.
		vm.say(2, vm.flag(kSawCockpit));
		vm.setFlag(kSawCockpit);
		break;
	case 304: // Enter the cockpit.
		vm.animate(14, 0, 51);
		vm.goTo(1080);
		break;
	case 305: // Examine the compartment or look inside it.
		vm.say(3, !vm.flag(kUnlocked) ? 0 : vm.flag(kTookSnowshoes) ? 2 : 1);
		break;
	case 306: // Open the compartment or take its contents.
		if (!vm.flag(kUnlocked)) {
			vm.say(4, vm.flag(kTriedKey));
		} else {
			vm.say(4, 2);
			if (!vm.flag(kTookSnowshoes)) {
				vm.delay(200);
				vm.say(4, vm.flag(kReadSign) ? 3 : 5);
				vm.setFlag(kReadBeforeShoes, vm.flag(kReadSign));
				vm.reach(6, 4);
				vm.changeFlag(kTookSnowshoes);
				vm.showItem(kSnowshoes);
				vm.say(4, 4);
				vm.hideItem();
			}
		}
		break;
	case 307: // Look at the boxes.
		examineBoxes(vm);
		break;
	case 308: { // Search the boxes or take Capote.
		if (vm.has(kPuppy)) {
			vm.say(6, 3);
			break;
		}
		if (!vm.flag(kSawBoxes))
			examineBoxes(vm);
		const bool replacement = vm.flag(kSearchedBoxes);
		if (replacement)
			vm.say(6, 4);
		vm.approach(1113, 523, 1);
		if (!replacement)
			vm.say(6);
		vm.reach(5, 5);
		vm.showItem(kPuppy);
		if (replacement) {
			vm.say(6, 5);
		} else {
			vm.say(6, 1);
			vm.say(6, 2);
			vm.setFlag(kSearchedBoxes);
		}
		vm.hideItem();
		break;
	}
	case 309: // Look at the glass shard.
		vm.moveHead(RunawayHeadMovement::kDown, 1);
		vm.say(7);
		break;
	case 310: // Take the glass shard.
		vm.say(8);
		vm.reach(4, 0);
		vm.changeFlag(kTookGlass);
		vm.showItem(kGlass);
		vm.say(8, 1);
		vm.hideItem();
		break;
	case 311: // Examine the items on the floor.
	case 312: // Search the pile for Gina's hair clip.
		if (vm.position().x > 490)
			vm.approach(490, 454, 7);
		else
			vm.approach(vm.position().x, vm.position().y, runawayFacingTo(vm.position(), Common::Point(481, 352)));
		if (action == 311) {
			vm.say(9);
			vm.delay(200);
			vm.say(9, vm.flag(kTookClip) ? 3 : vm.flag(kSawClip) ? 2 : 1);
			vm.setFlag(kSawClip);
			break;
		} else if (vm.flag(kTookClip)) {
			vm.say(10, 2);
			break;
		}
		vm.say(10);
		vm.approach(408, 409, 1);
		vm.reach(4, 0);
		vm.changeFlag(kTookClip);
		vm.showItem(kHairClip);
		vm.say(10, 1);
		vm.hideItem();
		break;
	case 313: // Look at the tail of the hydroplane.
		vm.say(12, vm.randomVariant(2));
		break;
	case 314: // Go to the tail of the hydroplane.
		vm.say(11, vm.flag(kSawTail));
		vm.approach(1687, 546, 1);
		vm.lookAround();
		vm.say(11, 2);
		vm.approach(1130, 550, 4);
		vm.setFlag(kSawTail);
		break;
	case 315: // Unlock the compartment with the key.
		useKey(vm);
		break;
	case 316: // Force the compartment open with the tool.
		vm.say(14);
		break;
	case 317: // Put an item in the unlocked compartment.
		vm.say(15, vm.randomVariant(2));
		break;
	case 319: // Put the snowshoes back in the compartment.
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(17, vm.randomVariant(2));
		break;
	default:
		return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
