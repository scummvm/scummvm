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

class Scene1040 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &, byte, bool, bool &) const override { return 4; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;

private:
	static void advanceAngel(RunawayEngine &vm);
};

static const Scene1040 kAngelScene;

const Room kScene1040 = {kAngel, 1280, 720, 6, "RESOURCE.A04", 0, 1, 0, kAngelScene};

void Scene1040::enter(RunawayEngine &vm, uint) const {
	vm.enter(kAngel, Common::Point(), 0);
}

void Scene1040::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._animation < 0 && !vm._speaking)
		advanceAngel(vm);
}

void Scene1040::draw(RunawayEngine &vm) const {
	if (!vm._state.flags[kAngelFell])
		vm.drawAnimation(4, vm._state.flags[kRiggedAngel] ? 1 : 0);
	vm.drawAnimation(5, (vm._time / 100) % 20);
	if (vm._animation == 3)
		vm.drawAnimation(3, vm._frame);
	else if (vm._speaking)
		vm.drawAnimation(3, 60 + vm.mouthFrame());
	else
		vm.drawAnimation(3, vm._npcFrame ? vm._npcFrame : 11);
}

byte Scene1040::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 7)
		return flags[kAngelFell] ? 7 : 3;
	if (spot == 8 || spot == 9)
		return flags[kAngelFell] ? 7 : spot == 8 ? 2 : 5;
	if (flags[kAngelFell] && spot >= 3 && spot <= 5)
		return 2;
	return spot;
}

uint Scene1040::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	if (vm._state.flags[kAskedCable] && spot == 6)
		return 10;
	return spot;
}

void Scene1040::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	const uint roll = vm._random.getRandomNumber(99);
	if (item) {
		if (spot == 2) { // Throw an item into the basement.
			vm.speak(13000 + vm._random.getRandomNumber(2) * 10);
		} else if (spot == 3 && (item == kStrap || item == kOtherStrap)) { // Tie a strap to the angel.
			if (flags[kRiggedAngel]) {
				vm.say(16, 1 + vm.chapter1Variant(kTriedRiggedAngel, 2, roll < 25 ? 0 : 1));
				return;
			}
			if (flags[kRiggedStone])
				vm.speak(7010);
			else
				vm.say(16, 0);
			vm.playMovie("DATAVA05.000");
			vm.removeItem(item);
			flags[kRiggedAngel] = 1;
			if (flags[kRiggedStone]) {
				vm.say(16, 3);
				vm.enter(kBasement, kJoinStraps);
			} else {
				vm.speak(6010);
			}
		} else if (item == kRibbon && spot == 3) { // Tie the ribbon to the angel.
			vm.say(15, flags[kRiggedAngel]);
		} else if (item == kGrinder && spot >= 3 && spot <= 6) { // Try the short saw on the angel or cables.
			vm.say(17, vm._random.getRandomBit());
		} else if (item == kLongGrinder && spot == 3) { // Cut the angel with the extended saw.
			vm.say(18, 0);
		} else if (item == kLongGrinder && (spot == 4 || spot == 5)) { // Cut a steel cable with the extended saw.
			if (spot == 4 && flags[kRiggedStone] && flags[kRiggedAngel]) {
				// The movie's dialogue begins after the crash.
				if (vm._restoredContent) {
					vm.say(22, 10);
					vm.say(22, 11);
					vm.say(22, 12);
				}
				vm.playMovie("DATAVA10.000");
				flags[kAngelFell] = 1;
				vm.enter(kBasement);
			} else {
				const bool front = spot == 4;
				const uint row = front ? 22 : 21;
				const uint last = front ? 2 : 3;
				const bool brief = vm.chapter1Variant(front ? kTriedFrontSteel : kTriedRearSteel, 2, roll < 25 ? 0 : 1);
				vm.say(row, brief ? last : 0);
				if (vm._restoredContent && !brief) {
					for (uint i = 1; i < last; ++i)
						vm.say(row, i);
				}
			}
		} else if (item == kLongGrinder && spot == 6) { // Cut the scanner cable with the extended saw.
			vm.speak(20000);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Stop looking through the skylight.
		vm.animate(3, 10, 0);
		vm.enter(kCrypt);
		break;
	case 2: // Look at the floor or jump into the basement.
		if (look)
			vm.say(3, vm._random.getRandomBit());
		else if (roll < (flags[kVisitedBasement] ? 25U : 50U))
			vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
		else
			vm.say(4, flags[kVisitedBasement] && roll >= 50);
		break;
	case 3: // Inspect or climb onto the angel.
		if (look)
			vm.say(5, !flags[kVisitedBasement] || roll < 40 ? 0 : roll < 70 ? 1 : 2);
		else if (roll < 66)
			vm.say(6, roll < 33 ? 0 : 1);
		else
			vm.speak(13000 + vm._random.getRandomNumber(2) * 10);
		break;
	case 4: // Examine or break the front steel cable.
	case 5: // Examine or break the rear steel cable.
		if (!look) {
			if (roll < (flags[kVisitedWorkshop] ? 33U : 50U))
				vm.say(8, 0);
			else if (!flags[kVisitedWorkshop] || roll < 66)
				vm.speak(12010);
			else
				vm.say(8, 1);
		} else if (!flags[kVisitedBasement]) {
			vm.say(7, 1);
		} else {
			const uint variant = vm.chapter1Variant(spot == 4 ? kSeenSteel : kSeenRearSteel, 4,
					roll < 30 ? 0 : roll < 50 ? 1 : roll < 70 ? 2 : 3);
			if (spot == 5 && (variant == 0 || variant == 3))
				vm.say(9, variant / 3);
			else
				vm.say(7, variant);
		}
		break;
	case 6: // Inspect, grab or climb the scanner cable.
		vm.cableAction(verb);
		break;
	case 7: // Inspect, greet or take the statue.
		vm.say(look ? 13 : 14, look ? vm._random.getRandomBit() : flags[kStatueAction]);
		break;
	}
}

Verb Scene1040::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (spot == 1)
		return kGo;
	if (verb == kLook && spot == 2)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

void Scene1040::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	flags[kStatueAction] ^= 1;
}

ActionCaption Scene1040::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (verb == kUse && spot == 5)
		return ActionCaption(4, verb);
	if (verb == kUse && (spot == 6 || spot == 7))
		return ActionCaption(spot == 6 ? 30 + vm.cableCommand() : 33 + flags[kStatueAction], verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1040::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const bool strap = item == kStrap || item == kOtherStrap;
	uint target = spot;
	uint action = item;
	if (spot == 2)
		action = 20;
	else if (spot == 3 && strap)
		action = kStrap;
	else if (item == kGrinder && spot >= 3 && spot <= 6)
		target = 3;
	else if (item == kLongGrinder && spot == 5)
		target = 4;
	return vm._strings.caption(3, roomNumber(kAngel), target, action);
}

void Scene1040::advanceAngel(RunawayEngine &vm) {
	if (!vm._npcFrame || vm._npcFrame == 11)
		vm._npcFrame = vm._random.getRandomNumber(2) ? 36 : 12;
	else if (vm._npcFrame == 59)
		vm._npcFrame = vm._random.getRandomNumber(2) ? 36 : 11;
	else if (++vm._npcFrame == 35)
		vm._npcFrame = 36;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
