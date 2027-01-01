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

class Scene7030 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 18; }

private:
	static void startRadioReply(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"PATH", {}, {}, 301, 301, 0, 0, 4, 4, "GO TO THE #"},
	{"DOOR", {467, 329}, {465, 295}, 302, 303, 0, 3, 4, 4, "ENTER THE TEMPLE"},
	{"O'CONNOR", {648, 405}, {725, 335}, 304, 305, 0, 1, 3, 3, "TALK TO #"},
	{"BOXES", {392, 340}, {290, 305}, 306, 307, 1, 1, 1, 2, "OPEN #"},
	{"BOXES", {595, 340}, {620, 305}, 306, 307, 1, 1, 1, 2, "OPEN #"},
	{"HUMMER", {}, {795, 335}, 308, 309, 0, 0, 1, 2, "STEAL #"},
	{"HUMMER", {}, {75, 550}, 308, 309, 0, 0, 1, 2, "STEAL #"},
};

const ItemAction kItems[] = {
	{kCatalyzingGlove, 3, 324, "SLAP @ WITH THE GLOVE"}, // Slap O'Connor with the catalyzing glove.
	{kNeuralizer, 3, 320, nullptr}, // Use the neuralizer on O'Connor.
	{kDuctTape, 3, 322, nullptr}, // Use duct tape on O'Connor.
	{kWhip, 3, 323, nullptr}, // Whip O'Connor.
	{kWorkGlove, 3, 324, "SLAP @ WITH THE GLOVE"}, // Slap O'Connor with the work glove.
	{kSocketCam, 3, 1, nullptr}, // Give O'Connor the socket cam.
	{kNoItem, 3, 321, "GIVE # TO @"}, // Give O'Connor another item.
};

void callOConnor(RunawayEngine &vm, uint entry) {
	vm.reply(90, vm.randomVariant(2) ? 5 : 10);
	vm.goTo(entry);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}
};

static const Scene7030 kHummersScene;

const Room kScene7030 = {
	kHummers, 1564, 600, 13, {0, 0, 540, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kHummersScene
};

void Scene7030::init(RunawayEngine &vm, bool) const {
	vm._radioLine = 0;
	vm._npcFrame = 17;
	vm._templeActions.crates = vm.randomVariant(3);
}

void Scene7030::enter(RunawayEngine &vm, uint entry) const {
	if (entry <= 7031) {
		vm._position = Common::Point(467, 329);
		vm._facing = 3;
		if (entry == 7030)
			return;
		if (!vm.flag(kMetOConnor)) {
			vm.approach(500, 345, 3);
			vm.say(80);
			vm.startWalk(648, 405, 1);
			for (uint i = 0; i < 5; ++i) {
				if (i)
					vm.delay(1000 + vm.randomVariant(2000));
				vm.reply(90, i);
			}
			vm.waitForWalk();
			vm.say(80, 5);
			vm.reply(90, 5);
			vm.goTo(7039);
		} else {
			vm.approach(580, 380, 3);
		}
	} else {
		if (entry == 7032)
			vm.setPosition(648, 405, 1);
		else
			vm.setPosition(646, 453, 4);
		if (entry == 7033)
			vm.say(80, 35);
		if (entry == 7034) {
			vm.say(20, 16);
			vm.receive(kMarbles, 20, 17);
		}
	}
}

void Scene7030::advance(RunawayEngine &vm) const {
	if (vm._overlayFrame || !vm.randomVariant(10))
		vm._overlayFrame = (vm._overlayFrame + 1) % 19;

	// O'Connor listens at frame 17. He moves the radio to his mouth
	// at 205-214 and back to his ear at 11-16.
	const bool called = !vm._commands.empty() && vm._commands.front().type == RunawayEngine::kReply;
	if (vm._npcFrame <= 10) {
		if (vm._speechIndex >= 0 && vm._npcSpeaking)
			vm._npcFrame = vm._audio.mouth(vm._lastTick - vm._speechStart);
		else if (vm._backgroundLine >= 0)
			vm._npcFrame = vm._audio.mouth(vm._roomTime - vm._backgroundStart, true);
		else if (!called)
			vm._npcFrame = 11;
	} else if (vm._npcFrame == 16 || vm._npcFrame == 43 || vm._npcFrame == 73) {
		vm._npcFrame = 17;
	} else if (vm._npcFrame == 17) {
		if (called) {
			if (vm._commandDelay <= 800)
				vm._npcFrame = 205;
		} else if (vm._npcHold) {
			--vm._npcHold;
			vm._npcFrame = 18;
		} else if (vm._radioLine) {
			vm._npcFrame = 205;
		} else if (!vm._commands.empty() || vm._speechIndex >= 0) {
			if (!vm.randomVariant(5))
				vm._npcFrame = 18;
		} else {
			const uint choice = vm.randomVariant(100);
			if (choice < 5)
				vm._npcFrame = 205;
			else if (choice < 15)
				vm._npcFrame = 44;
			else if (choice < 40)
				vm._npcFrame = 18;
			else if (choice < 43)
				vm._npcFrame = 74;
			else if (choice < 46)
				vm._npcFrame = 122;
		}
	} else if (vm._npcFrame == 121 || vm._npcFrame == 170) {
		vm._npcFrame = !called && vm.randomVariant(2) ? 171 : 195;
	} else if (vm._npcFrame == 204) {
		if (!called)
			vm._radioLine = 70331000 + vm.randomVariant(3) * 10;
		vm._npcFrame = 17;
	} else if (vm._npcFrame == 214) {
		vm._npcFrame = 0;
		if (!called)
			startRadioReply(vm);
	} else {
		++vm._npcFrame;
	}
	vm._audio.updateRadio(vm._npcFrame);
	if (vm._npcFrame == 50)
		vm._audio.playEffect(85);
	if (vm._npcFrame == 99)
		vm._audio.playEffect(83 + vm.randomVariant(2));
}

void Scene7030::adjustCamera(RunawayEngine &vm) const {
	vm._camera = Common::Point(CLIP<int>(vm._position.x - 440, 0, 480) * vm._room->cameraLimits.right / 480, 0);
}

void Scene7030::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light) {
		memset(params.light, 75, 3);
		params.shadowStrength = 70;
	}
}

void Scene7030::draw(RunawayEngine &vm) const {
	vm.drawGraphic(11, vm._roomTime / 80);
	vm.drawGraphic(9, vm._overlayFrame);
	vm.drawGraphic(7, vm._npcFrame);
	vm.drawActor();
	vm.drawGraphic(4, 0, vm._camera.x / 4);
	vm.drawGraphic(5, 0, 50 - vm._camera.x / 8);
	vm.drawGraphic(6, 0, 135 - vm._camera.x / 4);
}

bool Scene7030::turnToSpeak(RunawayEngine &vm) const {
	if (vm._npcFrame > 10)
		return false;
	if (vm._backgroundLine >= 0)
		vm.stopBackgroundDialogue();
	vm._radioLine = vm._npcHold = vm._npcFrame = 0;
	return true;
}

int Scene7030::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y < 430 ? 95 + (p.y - 335) * 31 / 95 : 126 + (p.y - 430) * 279 / 270;
}

void Scene7030::adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const {
	if (!vm.walkZone(target))
		target.x = CLIP<int>(target.x, 450, 1050);
}

void Scene7030::adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const {
	if (action == 301) {
		// Brian refuses to go any farther along the path.
		walk.mode = 1;
		if (vm._position.x < 1085) {
			walk.target = Common::Point(1085, MAX<int>(421, vm._mouse.y - kRunawayViewportTop));
			walk.facing = 0xff;
		} else {
			walk.target = vm._position;
			walk.facing = 4;
		}
		return;
	}
	if (action == 303 && vm.flag(kChallenged) && !vm.flag(kErasedMemory))
		walk.mode = 0;
	if (id == 4 || id == 5) {
		walk.facing = 0;
		if (vm.flag(kSearchedCrates))
			walk.mode = 0;
	}
}

bool Scene7030::canSkipExit(const RunawayEngine &vm, byte id) const {
	return id == 2 && (!vm.flag(kChallenged) || vm.flag(kErasedMemory));
}

const char *Scene7030::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if ((id == 4 || id == 5) && use && vm.flag(kSearchedCrates))
		return vm._templeActions.crates ? "STACK BOXES" : "HIDE INSIDE OF A BOX";
	return nullptr;
}

bool Scene7030::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Follow the path.
		vm.say(1, vm.randomVariant(3));
		break;
	case 302: // Look at the temple door.
		vm.say(2);
		break;
	case 303: // Enter the temple.
		if (vm.flag(kChallenged) && !vm.flag(kErasedMemory)) {
			vm.say(3, vm.flag(kWarnedOnce) ? 1 + vm.randomVariant(2) : 0);
			vm.setFlag(kWarnedOnce);
		} else {
			vm.goTo(7051);
		}
		break;
	case 304: // Look at O'Connor.
		vm.say(4, vm.flag(kChallenged) + vm.randomVariant(2));
		break;
	case 305: // Talk to O'Connor.
		vm.say(80, 10);
		callOConnor(vm, 7039);
		break;
	case 306: // Inspect the boxes.
	case 307: // Open, hide in or stack the boxes.
		if (!vm.flag(kSearchedCrates)) {
			// Check both stacks, starting with the one Brian approached.
			const bool left = vm.position().x < 595;
			vm.moveHead(RunawayHeadMovement::kDown, 3);
			vm.say(6);
			vm.approach(left ? 595 : 392, 340, 0);
			vm.moveHead(RunawayHeadMovement::kDown, 3);
			vm.say(6, 1);
			if (left)
				vm.approach(595, 354, 0xff);
			else
				vm.approach(468, 334, 0xff);
			vm.setFlag(kSearchedCrates);
		} else if (action == 306) {
			vm.say(6, 2 + vm.randomVariant(3));
		} else {
			vm.say(7, vm.templeActions().crates);
			vm.templeActions().crates = vm.randomVariant(3);
		}
		break;
	case 308: // Look at the Hummer.
	case 309: // Steal the Hummer.
		vm.say(action - 300, vm.mousePosition().x > kRunawayScreenWidth / 2 ? vm.randomVariant(2) : 0);
		break;
	case 320: // Use the neuralizer on O'Connor.
		if (!vm.flag(kChallenged)) {
			vm.say(20);
		} else if (vm.flag(kErasedMemory)) {
			vm.say(21, vm.randomVariant(2));
		} else {
			vm.say(20, 1);
			vm.approach(648, 405, 1);
			vm.approach(648, 405, 4);
			vm.say(20, 2);
			vm.approach(648, 405, 1);
			vm.say(20, 3);
			callOConnor(vm, 7038);
		}
		break;
	case 321: // Give O'Connor another item.
		if (vm.flag(kErasedMemory))
			vm.say(21, vm.randomVariant(2));
		else
			vm.sayGlobal(10);
		break;
	case 322: // Use duct tape on O'Connor.
		vm.say(22);
		break;
	case 323: // Whip O'Connor.
		if (vm.flag(kTriedWhip)) {
			vm.say(23, 3);
		} else {
			vm.approach(648, 405, 1);
			vm.say(23);
			vm.setFlag(kTriedWhip);
			callOConnor(vm, 7037);
		}
		break;
	case 324: // Slap O'Connor with a glove.
		vm.say(24);
		break;
	default:
		return false;
	}
	return true;
}

void Scene7030::startRadioReply(RunawayEngine &vm) {
	if (!vm._radioLine) {
		const uint choice = vm.randomVariant(100);
		if (choice < 16) {
			vm._radioLine = choice < 8 ? 70332000 : 70332200;
		} else {
			static const byte replies[] = {0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 5, 6, 7, 8};
			vm._radioLine = 70330000 + 10 * replies[vm.randomVariant(ARRAYSIZE(replies))];
		}
	}
	vm.startBackgroundDialogue(vm._radioLine, 18);
	// Listen between successive lines of the two longer radio conversations.
	vm._npcHold = (vm._radioLine < 70331000 ? 1 : 2) + vm.randomVariant(3);
	vm._radioLine = vm._radioLine >= 70332000 && vm._radioLine % 100 != 90 ? vm._radioLine + 10 : 0;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
