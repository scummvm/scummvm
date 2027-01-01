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

class Scene6070 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 8 && frame == 130; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 6 || spot == 7; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 1 : 0; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void operateCrane(RunawayEngine &vm);
};

static const Scene6070 kConstructionScene;

const Room kScene6070 = {kConstruction, 1280, 720, 16, "RESOURCE.D07", 0, 1, 3, kConstructionScene};

void Scene6070::enter(RunawayEngine &vm, uint) const {
	byte *flags = vm._state.flags;
	vm.enter(kConstruction, Common::Point(1046, 472), 5);
	if (flags[kPlateRaised]) {
		vm.walkTo(946, 480, 5);
		if (!flags[kCrossedTrench]) {
			vm.animate(13, 1, 51);
			flags[kCrossedTrench] = 1;
		} else {
			vm.animate(13, 101, 114);
			vm.animate(13, 28, 51);
		}
		vm._state.position = Common::Point(766, 466);
		vm._walk.reset(vm._state.position);
	} else {
		vm.walkTo(850, 500, 5);
		if (!flags[kVisitedConstruction])
			vm.say(0, 0);
	}
	flags[kVisitedConstruction] = 1;
}

void Scene6070::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	vm.drawAnimation(10, (flags[kChapter6Phase] < 2 ? 0 : 2) + flags[kPlateRaised]);
	if (!flags[kTakenHammer])
		vm.drawAnimation(11, 0);
	if (!flags[kTakenRubble])
		vm.drawAnimation(12, 0);
	if (flags[kChapter6Phase] < 2)
		vm.drawAnimation(15, 0);
	// In zone 8 Brian walks in front of the cab. From the far side the
	// crane and its door both cover him, with the door above the cab.
	const byte zone = vm.walkZone();
	const uint door = vm._animation == 8 ? vm._frame : flags[kCraneOpen] ? 84 : 0;
	if (zone == 8)
		vm.drawAnimation(9, door);
	vm.drawActor();
	if (zone == 5 || zone == 6)
		vm.drawAnimation(6, 0, true);
	if (zone != 8) {
		vm.drawAnimation(5, 0, true);
		vm.drawAnimation(9, door);
	}
	vm.drawAnimation(4, 0, true);
}

float Scene6070::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.x >= 887 && pos.y <= 484)
		scale = -0.22619f * pos.x + 518.631f;
	else
		scale = MIN(1000.0f, 0.072072f * pos.x + 2.029279f * pos.y - 727.119f);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene6070::canWalkToZone(const RunawayEngine &vm, byte zone) const {
	return zone < 2 || zone > 6 || (zone == 4 && !vm._state.flags[kPlateRaised]);
}

byte Scene6070::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 2 && !vm._state.flags[kPlateRaised])
		return 0;
	if (spot == 4 || spot == 5)
		return vm._state.flags[kPlateRaised] ? 5 : spot == 4 ? 4 : 0;
	if (spot == 7 && vm._state.flags[kTakenHammer])
		return 0;
	if (spot == 8)
		return vm._state.flags[kTakenRubble] ? 0 : 6;
	return spot;
}

void Scene6070::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kTray) { // Use the tray at the construction site.
			vm.rejectChapter6Item(item);
		} else if (spot == 1) { // Throw an item into the alley.
			vm.rejectThrow();
		} else if (spot == 3 && item == kIronHook && !flags[kCraneOpen]) {
			// Force the crane door with the hook and operate the crane.
			vm.say(11, flags[kTriedCrane]);
			operateCrane(vm);
		} else if (spot == 3 && item == kBlowtorch) { // Unweld the crane door.
			if (flags[kCraneOpen])
				vm.speak(1014000 + 10 * vm._random.getRandomBit());
			else
				vm.say(12, 0);
		} else if (spot == 3 && (item == kHammer || item == kRubble)) {
			// Break the crane window with the hammer or rubble.
			vm.say(13, flags[kTriedCraneGlass] ? vm._random.getRandomBit() : 0);
			flags[kTriedCraneGlass] = 1;
		} else if (spot == 3 && item != kIronHook && item != kBlowtorch) { // Throw another item at the crane.
			vm.rejectThrow();
		} else if (spot == 2 && item == kSpray) { // Paint the ditch silver.
			vm.say(8, 0);
		} else if (spot == 2) { // Leave an item in the ditch as a time capsule.
			const bool valuable = item == kBills || item == kTenMillion || item == kSuit || item == kTrophy;
			if (vm._random.getRandomNumber(9) < 7)
				vm.say(valuable ? 7 : 6, 0);
			else
				vm.say(6, 1);
		} else if (spot == 4 || spot == 5) { // Hang an item from the magnet or iron sheet.
			if (item == kIronHook || item == kBlowtorch || item == kTrophy || item == kSpray || item == kRubble || item == kGasMask)
				// Try hanging a heavy item or the gas mask.
				vm.inventoryLine(60, 3 + vm._random.getRandomBit());
			else
				vm.say(18, 0);
		} else if (spot == 6 && item == kRubble) { // Return the rubble to the pile.
			vm.say(25, 0);
		} else if (spot == 6) { // Leave an item on the rubble.
			vm.rejectPlacement(false);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Return to the alley.
		if (look) {
			vm.say(2, vm._random.getRandomBit());
			break;
		}
		if (flags[kPlateRaised]) {
			// The lower crossing is selected below the line (0, 602) to (1279, 443).
			if (1279 * (vm._state.position.y - 602) + 159 * vm._state.position.x >= 0) {
				vm.walkTo(958, 531, 7);
				vm.animate(14, 0, 26);
			} else {
				vm.walkTo(766, 466, 3);
				vm.animate(13, 56, 96);
			}
			vm._state.position = Common::Point(946, 480);
			vm._walk.reset(vm._state.position);
		}
		vm.walkTo(1046, 472, 1);
		vm.enter(kScaffold);
		break;
	case 2: // Inspect the ditch or climb down for the briefcase.
		if (!flags[kTakenCase])
			vm.walkTo(674, 519, 1);
		if (look) {
			vm.say(4, flags[kTakenCase]);
		} else {
			const bool repeat = flags[kTakenCase];
			const bool dismiss = repeat && vm._random.getRandomBit();
			if (dismiss)
				vm.refuse();
			else
				vm.say(5, repeat ? 2 : 0);
			if (repeat)
				vm.walkTo(674, 519, 1);
			vm.animate(7, 0, 27);
			vm._animation = 7;
			vm._frame = 28;
			if (repeat) {
				vm.say(5, dismiss ? 4 : 3);
			} else {
				flags[kTakenCase] = 1;
				vm.take(kBriefcase, vm.lineId(5, 1));
			}
			vm.animate(7, 28, 89);
		}
		break;
	case 3: // Inspect, open or operate the crane.
		if (look) {
			vm.say(9, flags[kCraneOpen] ? 2 : flags[kTriedCrane]);
		} else if (flags[kCraneOpen]) {
			operateCrane(vm);
		} else {
			vm.walkTo(390, 581, 7);
			vm.animate(8, 0, 30);
			vm.say(10, flags[kTriedCrane]);
			flags[kTriedCrane] = 1;
		}
		break;
	case 4: // Inspect or climb up to the magnet.
	case 5: // Inspect or climb up to the magnetized iron sheet.
		if (look) {
			vm.say(spot == 4 ? 15 : 19, flags[kCraneOpen] ? vm._random.getRandomBit() : 0);
		} else {
			vm.say(16, (vm._time / (4 * RunawayEngine::kFrameTime)) % 3);
		}
		break;
	case 6: // Inspect or take rubble.
		if (flags[kTakenRubble]) {
			if (look) {
				vm.say(23, 3);
				vm.say(23, 1);
			} else {
				vm.say(24, flags[kTestedRubble] == 2 ? 3 : 1 + vm._random.getRandomBit());
			}
			break;
		}
		if (look || !flags[kSeenRubble]) {
			vm.say(23, 0);
			vm.walkTo(962, 595, 3);
			vm.say(23, 1);
			vm.say(23, 2);
			flags[kSeenRubble] = 1;
		}
		if (!look) {
			vm.walkTo(962, 595, 3);
			vm.reachForItem(false);
			flags[kTakenRubble] = 1;
			vm.take(kRubble, vm.lineId(24, 0));
			vm.reachForItem(true);
		}
		break;
	case 7: // Inspect or take the hammer.
		if (look || !flags[kSeenHammer]) {
			vm.say(27, 0);
			flags[kSeenHammer] = 1;
		}
		if (!look) {
			vm.walkTo(700, 688, 5);
			vm.reachForItem(false);
			flags[kTakenHammer] = 1;
			vm.take(kHammer, vm.lineId(28, 0));
			vm.reachForItem(true);
		}
		break;
	}
}

ActionCaption Scene6070::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse) {
		if (spot == 3)
			id = flags[kCraneOpen] ? 22 : 21 + flags[kTriedCrane];
		if (spot == 4 || spot == 5)
			id = (spot == 4 ? 23 : 26) + (vm._time / (4 * RunawayEngine::kFrameTime)) % 3;
		if (spot == 6 && flags[kTakenRubble])
			id = 20;
	}
	return ActionCaption(id, verb);
}

ItemCaption Scene6070::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kConstruction);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	const bool tool = item == kIronHook || item == kRubble || item == kHammer;
	if (item == kTray)
		return Common::U32String();
	if (spot == 3 && item != kIronHook)
		return vm._strings.caption(3, room, 3, item == kBlowtorch ? 21 : tool ? 22 : 23);
	return vm._strings.caption(3, room, spot, 20);
}

void Scene6070::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse && chunk == 8) {
		if (frame == 125 || frame == 100)
			vm.playEffect(frame == 125 ? 32 : 33);
		if (frame == 108 || frame == 92 || frame == 89)
			vm.playFootstep();
	}
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{7, 18, 0}, {7, 26, 0}, {7, 40, 0}, {7, 55, 0},
		{7, 72, 0}, {7, 81, 0}, {7, 86, 0},
		{8, 8, 0}, {8, 15, 35}, {8, 25, 0}, {8, 30, 0},
		{8, 46, 36}, {8, 50, 37}, {8, 68, 38}, {8, 71, 39},
		{8, 94, 0}, {8, 99, 32}, {8, 110, 0},
		{8, 117, 34}, {8, 126, 33}, {8, 155, 30},
		{13, 3, 0}, {13, 10, 40}, {13, 21, 0}, {13, 33, 41},
		{13, 34, 0}, {13, 41, 41}, {13, 49, 0}, {13, 50, 41},
		{13, 61, 0}, {13, 62, 41}, {13, 68, 0}, {13, 70, 41},
		{13, 77, 0}, {13, 78, 41}, {13, 88, 0}, {13, 93, 0},
		{13, 102, 0}, {13, 110, 0}, {13, 113, 0},
		{14, 7, 0}, {14, 8, 41}, {14, 16, 41}, {14, 24, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6070::operateCrane(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	const bool first = !flags[kCraneOpen];
	vm.walkTo(390, 581, 7);
	if (first) {
		vm.animate(8, 32, 84);
		flags[kCraneOpen] = 1;
		vm.say(11, 2);
	}
	vm.animate(8, 86, 130);
	if (first) {
		vm._animation = 8;
		vm._frame = 130;
		vm.say(11, 3);
	}
	vm.animate(8, 149, 166);
	const bool raise = !flags[kPlateRaised];
	flags[kPlateRaised] = raise;
	const uint firstFrame = (flags[kChapter6Phase] < 2 ? 303 : 1) + (raise ? 0 : 152);
	vm.playMovieRange("DATAVD14.000", firstFrame, firstFrame + (raise ? 151 : 149));
	vm.playEffect(31);
	if (first) {
		vm._animation = 8;
		vm._frame = 130;
		vm.say(11, 4);
	}
	vm.animate(8, 130, 86);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
