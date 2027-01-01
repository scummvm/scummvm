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

class Scene3060 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
};

static const Scene3060 kUnderCabinetScene;

const Room kScene3060 = {kUnderCabinet, 1280, 720, 6, "RESOURCE.C06", 0, 1, 0, kUnderCabinetScene};

void Scene3060::enter(RunawayEngine &vm, uint entrance) const {
	byte *flags = vm._state.flags;
	vm.enter(kUnderCabinet, Common::Point(), 0);
	if (entrance == 3061 && !flags[kAskedForKeys]) {
		flags[kAskedForKeys] = 1;
		vm.playMusicCue(11);
		vm.animate(5, 0, 22);
		vm._animation = 5;
		vm._frame = 23;
		vm.say(0, 0);
		vm.animate(5, 27);
		vm.playMovieRange("DATAVC02.000", 1, 99);
		vm.say(0, 1);
		vm.animate(5, 10, 0);
		vm.enter(kCabinInterior, 3157);
	} else if (entrance != 3060) {
		vm.animate(5, 0, 10);
		if (entrance == 3062 || entrance == 3063)
			vm._held = entrance == 3062 ? kHook : kPaddle;
	}
}

void Scene3060::draw(RunawayEngine &vm) const {
	if (vm._state.flags[kTakenEnvelope])
		vm.drawAnimation(4, 0);
	vm.drawAnimation(5, vm._animation == 5 ? vm._frame : 10);
}

byte Scene3060::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 3 && flags[kTakenEnvelope])
		return 0;
	return spot;
}

void Scene3060::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool keys = flags[kTakenCabinKeys];
	if (spot == 1) { // Look out through the crack or stand up.
		if (item) { // Throw an item onto the floor.
			vm.refuseDiscard();
		} else if (verb == kLook) {
			vm.say(2, vm._random.getRandomBit());
		} else {
			vm.animate(5, 10, 0);
			vm.enterChapter3(3155);
		}
		return;
	}

	if (spot == 2 && item == kHook && !keys) { // Fish the keys out of the hole with the hook.
		vm.speak(7000 + vm._random.getRandomBit() * 10);
		if (flags[kTakenEnvelope])
			vm.playMovieRange("DATAVC02.000", 187, 273);
		else
			vm.playMovieRange("DATAVC02.000", 100, 186);
		flags[kTakenCabinKeys] = 1;
		vm.take(kCabinKeys, vm.lineId(6, 1));
		vm.enterChapter3(3155);
		return;
	}
	if (spot == 3 && item == kPaddle) { // Retrieve the envelope with the spatula.
		vm.say(12, 0);
		vm.playMovieRange("DATAVC02.000", 274, 363);
		flags[kTakenEnvelope] = 1;
		vm._state.items.push_back(kEnvelope);
		vm.enterChapter3(3155);
		return;
	}
	if (item && (spot != 2 || item != kHook)) {
		if (spot == 2) { // Probe the hole with another item.
			if (keys)
				vm.say(7, 1);
			else
				vm.say(item == kPaddle ? 7 : item == kNote ? 8 : 9, 0);
		} else if (item == kNote) { // Reach for the envelope with the note.
			vm.say(13, 0);
		} else if (item == kArrow || item == kBow) { // Reach for the envelope with the arrow or bow.
			vm.say(14, 0);
		} else { // Reach for the envelope with another thin item.
			if (flags[kTriedThinItem] && vm._random.getRandomBit())
				vm.say(5, 2);
			else
				vm.say(15, 0);
			flags[kTriedThinItem] = 1;
		}
		return;
	}

	vm.animate(5, 11, 22);
	vm._animation = 5;
	vm._frame = 23;
	if (spot == 3) { // Examine or reach for the envelope.
		if (item) {
			vm.refuseDiscard();
		} else if (verb == kLook) {
			vm.say(10, flags[kSeenEnvelope]);
			flags[kSeenEnvelope] = 1;
		} else {
			vm.say(5, flags[kTriedEnvelope] && vm._random.getRandomBit());
			flags[kTriedEnvelope] = 1;
		}
	} else if (item == kHook) { // Try the hook again after taking the keys.
		vm.say(6, 2);
	} else if (verb == kLook) { // Look inside the hole.
		if (keys) {
			byte &seen = flags[kSeenEmptyHole];
			vm.say(4, (seen < 2 ? seen++ == 0 : vm._random.getRandomBit()) ? 3 : 1);
		} else {
			byte &seen = flags[kSeenCabinetHole];
			if (!seen || (seen > 1 && vm._random.getRandomBit())) {
				vm.say(4, 0);
				if (!seen || vm._random.getRandomBit())
					vm.say(4, 1);
			} else {
				vm.say(4, 2);
			}
			if (seen < 2)
				++seen;
		}
	} else if (!keys) { // Reach into the hole for the keys.
		vm.repeatLine(kTriedCabinetHole, 5, 2);
	} else {
		vm.say(5, 2);
	}
	vm.animate(5, 27);
}

uint Scene3060::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	turn = true;
	return spot == 3 ? 5 : 4;
}

ActionCaption Scene3060::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (spot == 2 && verb == kUse && flags[kTakenCabinKeys])
		return ActionCaption(10, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene3060::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	const uint room = roomNumber(kUnderCabinet);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;
	if (spot == 2)
		return vm._strings.caption(3, room, spot, flags[kTakenCabinKeys] ? 21 : item == kPaddle ? 20 : 22);
	return vm._strings.caption(3, room, spot, 20);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
