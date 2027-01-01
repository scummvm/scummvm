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

class Scene3010 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm, uint chunk) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void updateCamera(RunawayEngine &vm, bool initial) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 17 && frame == 11; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	bool canWalkToZone(const RunawayEngine &vm, byte zone) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void advanceBridge(RunawayEngine &vm);
	static void approachGabbo(RunawayEngine &vm);
	static void lookUnderBridge(RunawayEngine &vm);
};

static const Scene3010 kCabinExteriorScene;

const Room kScene3010 = {kCabinExterior, 1824, 720, 23, "RESOURCE.C01", 0, 1, 3, kCabinExteriorScene};

uint Scene3010::backgroundChunk(const RunawayEngine &vm, uint chunk) const {
	return vm._state.flags[kGabboAtBridge] ? 20 : chunk;
}

void Scene3010::enter(RunawayEngine &vm, uint entrance) const {
	byte *flags = vm._state.flags;
	switch (entrance) {
	case 3012:
	case 3013:
		flags[kSeenBackPorch] = 1;
		if (entrance == 3012) {
			vm.enter(kCabinExterior, Common::Point(1160, 264), 3);
			vm.walkTo(1219, 282, 4);
		} else {
			vm.enter(kCabinExterior, Common::Point(1500, 231), 3);
			vm.walkTo(1547, 236, 3);
		}
		break;
	case 3014:
		vm.enter(kCabinExterior, Common::Point(1596, 230), 5);
		vm.walkTo(1582, 233, 5);
		break;
	case 3010:
	case 3011:
		vm.enter(kCabinExterior, Common::Point(1434, 268), entrance == 3010 ? 7 : 3);
		if (entrance == 3011) {
			vm.animate(16);
			vm.walkTo(1462, 278, 3);
		}
		break;
	}
}

void Scene3010::updateCamera(RunawayEngine &vm, bool) const {
	const int x = vm._state.position.x;
	vm.setCameraX(((x - 200) * 544 + 712) / 1424);
}

void Scene3010::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._npcFrame)
		advanceBridge(vm);
}

void Scene3010::draw(RunawayEngine &vm) const {
	const bool gabbo = vm._state.flags[kGabboAtBridge];
	if (!gabbo)
		vm.drawAnimation(12, 0);
	if (!vm._state.flags[kBennettAway])
		vm.drawAnimation(13, 0);
	if (vm._state.flags[kVisitedShed])
		vm.drawAnimation(14, 0);

	const int y = vm._state.position.y;
	const byte zone = vm.walkZone();
	vm.drawActor();
	if (zone == 25 || (zone == 23 && vm._state.flags[kVisitedShed]) || (zone == 22 && y < 237))
		vm.drawAnimation(gabbo ? 22 : 8, 0, true);
	if (y < 313)
		vm.drawAnimation(gabbo ? 21 : 7, 0, true);
	if (y < 442 && vm._animation != 17)
		vm.drawAnimation(6, 0, true);
	vm.drawAnimation(5, 0, true);
	// The leaves in front of the camera scroll independently of the bridge.
	vm.drawAnimation(9, 0, false, 240 - vm._camera.x);
	vm.drawAnimation(10, 0, false, -2 * vm._camera.x);
	vm.drawAnimation(11, 0, false, 3 * (544 - vm._camera.x));
	vm.drawAnimation(4, 0, false, vm._camera.x);
	if (vm._npcFrame)
		vm.drawAnimation(18, vm._npcFrame + (vm._npcFrame == 32 && vm._speaking && vm._npc ? vm.mouthFrame() : 0));
}

float Scene3010::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < 250)
		scale = 3.0f * pos.y - 630;
	else if (pos.y < 386)
		scale = 1.04286f * pos.y - 140.71428f;
	else
		scale = 1.55814f * pos.y - 341.67441f;
	return CLIP(scale, 60.0f, 1000.0f) / 1000;
}

bool Scene3010::adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const {
	if (vm._state.flags[kGabboAtBridge]) {
		if (target.x < 987) {
			approachGabbo(vm);
			return false;
		}
		target.x = MAX<int>(target.x, 1339);
	}
	return true;
}

bool Scene3010::canWalkToZone(const RunawayEngine &vm, byte zone) const {
	return zone != 8 && zone != 9 && zone <= 29 && (!vm._state.flags[kGabboAtBridge] || zone > 2);
}

byte Scene3010::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	const bool gabbo = flags[kGabboAtBridge];
	switch (spot) {
	case 2: return flags[kSeenPadlock] && !flags[kTakenCabinKeys] ? 11 : 2;
	case 3:
	case 4: return flags[kSeenBackPorch] ? spot : 0;
	case 5: return gabbo ? 12 : 5;
	case 6: return gabbo ? 6 : flags[kSeenBackPorch] ? 4 : 0;
	case 7: return flags[kBennettAway] ? 0 : 7;
	case 9: return 0;
	case 13: return gabbo ? 13 : 0;
	case 14: return gabbo ? 6 : 1;
	case 15: return flags[kBennettAway] ? 2 : 7;
	}
	return spot;
}

void Scene3010::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	const byte sinkholeAction = vm._sinkholeAction;
	static const Common::Point targets[] = {
		{1368, 238}, {1596, 230}, {1158, 252}, {1500, 231}, {892, 720}, {1515, 263}, {1643, 234},
		{10, 563}, {0, 0}, {0, 0}, {1596, 230}, {892, 720}, {1706, 273}
	};
	if (spot && spot <= ARRAYSIZE(targets) && (item || verb != kGo))
		vm.walkInView(vm._state.position, runawayFacingTo(vm._state.position, targets[spot - 1]));

	byte *flags = vm._state.flags;
	if (item) {
		if (spot == 2 || spot == 11) {
			if (item == kCabinKeys && flags[kVisitedShed]) { // Lock the shed with the keys.
				vm.say(7, 1);
			} else if (item == kCabinKeys) { // Unlock and enter the shed.
				vm.speak(5000 + vm._random.getRandomNumber(2) * 10);
				vm.walkTo(1596, 230, 1);
				vm.enterChapter3(3111);
			} else if (flags[kVisitedShed]) { // Store an item in the shed.
				if (item != kWireCutters && vm._random.getRandomBit())
					vm.inventoryLine(62, 1);
				else
					vm.inventoryLine(63, 0);
			} else if (item == kWireCutters) { // Cut the padlock with the wire cutters.
				vm.say(8, 0);
			} else { // Throw an item at the shed door.
				vm.repeatLine(kTriedPadlockItem, 9, 2);
			}
		} else if ((spot == 5 || spot == 12) && flags[kTalkedUnderBridge]) { // Give an item to Gabbo under the bridge.
			vm.say(16, 0);
		} else if (spot == 1) { // Store an item in the cabin.
			if (vm._random.getRandomBit())
				vm.inventoryLine(62, 1);
			else
				vm.inventoryLine(63, 0);
		} else if (spot == 6 || spot == 7) { // Put an item in either car.
			vm.refuseInsert();
		} else { // Throw an item towards the porch, bridge, path or hole.
			vm.refuseDiscard();
		}
		return;
	}

	const bool look = verb == kLook;
	switch (spot) {
	case 1: // Inspect or enter the cabin.
		if (look) {
			vm.repeatLine(kSeenCabin, 2, 3);
		} else {
			vm.walkTo(1434, 268, 7);
			vm.animate(15);
			vm.enterChapter3(3151);
		}
		break;
	case 2: // Inspect or enter the shed.
	case 11: // Examine or open the padlocked shed.
		if (look) {
			if (flags[kVisitedShed])
				vm.say(5, 2 + vm._random.getRandomBit());
			else
				vm.say(5, (flags[kSeenPadlock] || flags[kTakenCabinKeys]) && vm._random.getRandomNumber(4) < 3);
		} else if (spot == 11) {
			vm.repeatLine(kTriedPadlock, 6, 2);
		} else {
			vm.walkTo(1596, 230, 1);
			if (flags[kTakenCabinKeys]) {
				if (!flags[kVisitedShed])
					vm.say(4, 1);
				vm.enterChapter3(3111);
			} else {
				vm.say(4, 0);
				flags[kSeenPadlock] = 1;
			}
		}
		break;
	case 3: // Look or go to the back porch.
	case 4: // Approach the back porch from the other side.
		if (look) {
			vm.repeatLine(kSeenPorch, 11, 3);
		} else {
			vm.walkTo(spot == 3 ? 1160 : 1500, spot == 3 ? 264 : 231, 7);
			vm.enterChapter3(spot == 3 ? 3102 : 3103);
		}
		break;
	case 5: // Look or go under the bridge.
	case 12: // Look under the bridge or talk to Gabbo.
		if (look) {
			lookUnderBridge(vm);
		} else if (spot == 5) {
			if (!flags[kTakenCutters])
				lookUnderBridge(vm);
			else
				vm.repeatLine(kTriedBridge, 14, 2);
		} else if (!flags[kTalkedUnderBridge]) {
			lookUnderBridge(vm);
			for (uint i = 0; i <= 4; ++i)
				vm.say(15, i, i % 2);
			flags[kTalkedUnderBridge] = 1;
		} else {
			vm.say(15, 5 + vm._random.getRandomBit());
		}
		break;
	case 6: // Inspect or start Gina's car.
		vm.repeatLine(look ? kSeenGinaCar : kTriedGinaCar, look ? 17 : 18, 2);
		break;
	case 7: // Inspect or start Bennett's car.
		if (look) {
			vm.repeatLine(kSeenBennettCar, 19, 2);
		} else {
			byte &attempt = flags[kTriedBennettCar];
			const bool first = attempt < 2 ? attempt++ == 0 : vm._random.getRandomBit();
			vm.say(first ? 20 : 18, first ? 1 : 0);
		}
		break;
	case 8: // Look or walk down the path.
		vm.repeatLine(look ? kSeenRoad : kTriedRoad, look ? 22 : 23, 2);
		break;
	case 13: // Inspect, fill or climb into the sinkhole.
		if (look) {
			vm.say(32, vm._random.getRandomBit());
		} else if (sinkholeAction) {
			vm.say(33, 2);
		} else {
			vm.say(33, 0);
			vm.walkInView(vm._state.position, 4);
			vm.say(33, 1);
		}
		break;
	}
}

Verb Scene3010::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 12)
		return kTalk;
	return spot >= 1 && spot <= 4 ? kGo : kLook;
}

Verb Scene3010::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && (spot == 5 || spot == 8))
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene3010::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	static const byte arrows[] = {0, 7, 2, 7, 9, 5, 0, 0, 6};
	turn = spot == 3 || spot == 4;
	return spot < ARRAYSIZE(arrows) ? arrows[spot] : 0;
}

void Scene3010::updateCommands(RunawayEngine &vm) const {
	vm._sinkholeAction = vm._random.getRandomBit();
}

ActionCaption Scene3010::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kUse && (spot == 6 || spot == 7))
		return ActionCaption(20, verb);
	if (verb == kUse && spot == 13)
		return ActionCaption(21 + vm._sinkholeAction, verb);
	if (spot == 4 && verb == kGo)
		return ActionCaption(3, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene3010::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	const uint room = roomNumber(kCabinExterior);
	Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;
	uint command = 0;
	switch (spot) {
	case 2: // Use the shed door or store an item inside.
	case 11: // Open the shed, cut the padlock or hit the door.
		if (item == kWireCutters && !flags[kVisitedShed])
			return vm._strings.caption(3, room, 20, item);
		return vm._strings.caption(3, room, 2, (item == kCabinKeys ? 27 : 25) + flags[kVisitedShed]);
	case 3: // Throw an item onto the back porch.
	case 4: // Throw an item onto the porch from the other side.
		command = 26;
		break;
	case 5: // Throw an item under the bridge.
	case 12: // Throw an item under the bridge or offer it to Gabbo.
		command = flags[kTalkedUnderBridge] ? 28 : 27;
		break;
	case 6: // Put an item in Gina's car.
	case 7: // Put an item in Bennett's car.
		command = 25;
		break;
	default: command = spot; break;
	}
	return command ? vm._strings.caption(3, room, command, 25) : Common::U32String();
}

void Scene3010::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{15, 6, 0}, {15, 11, 0}, {15, 16, 0}, {15, 23, 0},
		{16, 5, 0}, {16, 12, 0}, {16, 18, 0},
		{17, 129, 0}, {17, 131, 0},
		{19, 44, 0}, {19, 53, 0}, {19, 58, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene3010::advanceBridge(RunawayEngine &vm) {
	// Gabbo has two ways to climb up, a talking pose and a common retreat.
	if (vm._npcFrame == 31 || vm._npcFrame == 82)
		vm._npcFrame = 32;
	else if (vm._npcFrame == 131)
		vm._npcFrame = 0;
	else if (vm._npcFrame != 32)
		++vm._npcFrame;
}

void Scene3010::approachGabbo(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	vm._npcFrame = vm._random.getRandomBit() ? 1 : 52;
	vm.walkTo(892, 384, 3);
	while (vm.running() && vm._npcFrame != 32) {
		if (vm.poll(false))
			vm._npcFrame = 32;
		vm.tick();
	}

	// Walking onto the bridge provokes a different response from calling
	// to Gabbo from the bank. Both routes can start the first conversation.
	byte &warnings = flags[kBridgeWarnings];
	uint response = 0;
	if (flags[kTalkedUnderBridge]) {
		if (warnings < 2)
			response = ++warnings;
		else {
			const uint roll = vm._random.getRandomNumber(99);
			response = roll < 25 ? 0 : roll < 65 ? 2 : 3;
		}
	}
	if (!response)
		vm.say(15, 1, true);
	else
		vm.say(25, response == 2 ? 3 : 0, true);
	vm.animate(17, 1, 10);
	vm._animation = 17;
	vm._frame = 11;
	if (!response) {
		vm.say(15, 2);
		vm.say(15, 3, true);
		flags[kTalkedUnderBridge] = 1;
	} else if (response == 1) {
		vm.say(25, 1);
		vm.say(25, 2, true);
	}
	if (response != 1)
		vm.say(15, 4);
	vm._npcFrame = 84;
	vm.animate(17, 10, 0);
	vm.walkTo(1152, 308, 3);
}

void Scene3010::lookUnderBridge(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (flags[kGabboAtBridge]) {
		if (!flags[kTalkedUnderBridge]) {
			vm.say(13, 4);
		} else {
			const uint roll = flags[kSeenGabboUnderBridge] ? vm._random.getRandomNumber(59) : 0;
			vm.say(13, roll < 30 ? 5 : roll < 44 ? 0 : 3);
			flags[kSeenGabboUnderBridge] = 1;
		}
	} else if (flags[kTakenCutters]) {
		// The unused "nothing else down there" remark belongs to this search.
		static const byte replies[] = {7, 3, 6};
		vm.say(13, replies[vm._random.getRandomNumber(vm._restoredContent ? 2 : 1)]);
	} else {
		vm.walkTo(892, 384, 3);
		vm.animate(17, 1, 10);
		vm._animation = 17;
		vm._frame = 11;
		vm.say(13, 0);
		vm.playMusicCue(13);
		vm.say(13, 1);
		vm.animate(17, 30, 132);
		vm.waitMovie(1000);
		vm.animate(17, 142, 145);
		vm.take(kWireCutters, vm.lineId(13, 2));
		flags[kTakenCutters] = 1;
		vm._state.position = Common::Point(835, 449);
		vm._state.facing = 5;
		vm.animate(19);
		vm.walkTo(596, 442, 1);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
