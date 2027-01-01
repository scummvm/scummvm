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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene3090 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &, byte spot) const override { return spot == 4 || spot == 5 ? 15 : spot; }
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 || spot == 3 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 6 || spot == 7; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 6 : spot == 2 ? 2 : 4; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
};

static const Scene3090 kCabinHallwayScene;

const Room kScene3090 = {kCabinHallway, 1612, 720, 14, "RESOURCE.C09", 0, 1, 3, kCabinHallwayScene};

void Scene3090::enter(RunawayEngine &vm, uint entrance) const {
	switch (entrance) {
	case 3090:
		vm.enter(kCabinHallway, Common::Point(900, 540), 0);
		break;
	case 3091:
		vm.enter(kCabinHallway, Common::Point(88, 574), 1);
		vm.walkTo(395, 522, 3);
		break;
	case 3092:
		vm.enter(kCabinHallway, Common::Point(1528, 585), 7);
		vm.walkTo(1362, 554, 5);
		break;
	}
}

void Scene3090::draw(RunawayEngine &vm) const {
	if (vm._animation == 8 || vm._animation == 9) {
		// The close-ups have one cel per mouth shape, without blink variants.
		vm.drawAnimation(vm._animation, vm._frame + (vm._speaking ? vm.mouthFrame() / 2 : 0));
		return;
	}
	if (vm._state.flags[kTakenBow])
		vm.drawAnimation(6, 0);
	vm.drawAnimation(7, vm._state.flags[kTakenArrows]);
	vm.drawActor();
	vm.drawAnimation(4, 0, true);
	vm.drawAnimation(5, 0, false, vm._camera.x);
}

float Scene3090::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = -0.01092f * pos.x + 2.38121f * pos.y - 541.12507f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene3090::adjustWalkTarget(RunawayEngine &, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 341, 1466);
	return true;
}

byte Scene3090::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 9 || (spot == 6 && flags[kTakenBow]))
		return 0;
	return spot;
}

void Scene3090::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot <= 5) { // Throw an item down the corridor or through a window.
			if (spot == 3)
				vm.walkInView(vm._state.position, 4);
			vm.refuseDiscard();
		} else if (spot == 6) { // Use an item on the bow.
			vm.refuse();
		} else if (spot == 7) { // Put an item in the quiver.
			if (item == kArrow) // Exchange the arrow for another one.
				vm.say(14, 0);
			else if (item == kLaptop || item == kBoot || item == kDivingMask || item == kBoxingGloves)
				// Try fitting a bulky item into the quiver.
				vm.say(16, 0);
			else if (item == kBow) // Try putting the bow into the quiver.
				vm.refuse();
			else
				vm.refuseInsert();
		} else if (spot == 8 && (item == kArrow || item == kHook || item == kWireCutters)) {
			// Tear the rug with the arrow, hook or wire cutters.
			vm.say(19, 0);
		} else if (spot == 8 && item == kBoot) { // Stuff the rug into the boot.
			if (vm._random.getRandomBit())
				vm.inventoryLine(62, 2);
			else
				vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		} else {
			vm.useCabinItem(item);
		}
		return;
	}

	switch (spot) {
	case 1: // Return to the bedroom through the left end of the corridor.
	case 2: // Return to the bedroom through the right end.
		if (look) {
			vm.repeatLine(kSeenHallway, 2, 4);
		} else {
			if (spot == 1)
				vm.walkTo(4, 588, 7);
			else
				vm.walkTo(1528, 585, 1);
			vm.enterChapter3(spot == 1 ? 3024 : 3023);
		}
		break;
	case 3: // Look or go downstairs.
		if (look) {
			vm.walkInView(vm._state.position, 4);
			vm.repeatLine(kSeenDownstairs, 5, 3);
		} else {
			if (vm._state.position.x < 848)
				vm.walkTo(4, 588, 7);
			else
				vm.walkTo(1528, 585, 1);
			vm.enterChapter3(3153);
		}
		break;
	case 4: // Look through or open the right window.
	case 5: { // Look through or open the left window.
		if (!look) {
			vm.tryCabinWindow();
			break;
		}
		const bool left = spot == 5;
		vm.walkTo(left ? 694 : 1174, left ? 505 : 535, 0);
		vm.animate(left ? 10 : 11);
		const int scroll = vm._camera.x;
		vm._camera.x = 0;
		Room view = kScene3090;
		view.width = RunawayEngine::kWidth;
		if (!vm.loadBackground(view, left ? 12 : 13)) {
			vm.fail("Cannot load the Runaway 3 cabin window");
			return;
		}
		const uint roll = vm._random.getRandomNumber(8);
		const int frame = roll < 4 ? 15 : roll < 7 ? 31 : 0;
		const int chunk = left ? 9 : 8;
		const int start = frame == 15 ? 10 : 26;
		if (frame)
			vm.animate(chunk, start, frame);
		vm._animation = chunk;
		vm._frame = frame;
		if (frame == 15)
			vm.repeatLine(flags[kGabboAtBridge] ? kSeenBridgeWindow : kSeenHallWindow, 7, 2, flags[kGabboAtBridge] ? 2 : 0);
		else
			vm.repeatLine(frame ? kSeenForestWindow : kSeenRiverWindow, 7, 2, frame ? 6 : 4);
		if (frame)
			vm.animate(chunk, frame, start);
		vm._animation = -1;
		vm._camera.x = scroll;
		if (!vm.loadBackground(kScene3090, 0)) {
			vm.fail("Cannot restore the Runaway 3 hallway");
			return;
		}
		vm.animate(left ? 10 : 11, 6, 0);
		break;
	}
	case 6: // Inspect or take the bow.
		if (look) {
			vm.inventoryLine(kBow, 1);
		} else {
			vm.walkTo(465, 519, 0);
			vm.reachForItem(false);
			flags[kTakenBow] = 1;
			vm.take(kBow, vm.lineId(11, 0));
			vm.reachForItem(true);
		}
		break;
	case 7: // Inspect the quiver or take an arrow.
		if (look) {
			vm.repeatLine(kSeenQuiver, 12, 2);
		} else if (flags[kTakenArrows] && (!flags[kRetrievedBoot] || flags[kTakenArrows] == 2)) {
			vm.say(13, 1);
		} else {
			vm.walkTo(1350, 550, 0);
			if (flags[kTakenArrows])
				vm.speak(5000);
			vm.reachForItem(false);
			++flags[kTakenArrows];
			vm.take(kArrow, vm.lineId(13, flags[kRetrievedBoot] ? 2 : 0));
			vm.reachForItem(true);
		}
		break;
	case 8: // Inspect or take the rug.
		if (look)
			vm.repeatLine(kSeenTapestry, 17, 2);
		else
			vm.speak(vm._random.getRandomBit() ? 11010 : 13010);
		break;
	}
}

ActionCaption Scene3090::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if ((spot == 1 || spot == 2) && verb == kGo)
		return ActionCaption(15, verb);
	if (spot == 4 || spot == 5)
		return ActionCaption(verb == kLook ? 18 : 16, verb);
	if (spot == 7 && verb == kUse && flags[kTakenArrows])
		return ActionCaption(17, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene3090::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kCabinHallway);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;
	uint command = 0;
	if (spot <= 3)
		command = 15;
	else if (spot == 4 || spot == 5)
		command = 16;
	else if (spot == 7 && item != kBow)
		command = 17;
	else if (spot == 8 && (item == kArrow || item == kHook || item == kWireCutters))
		command = 8;
	return command ? vm._strings.caption(3, room, command, 25) : Common::U32String();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
