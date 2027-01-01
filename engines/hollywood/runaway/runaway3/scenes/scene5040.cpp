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

class Scene5040 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 4 || spot == 5; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;

private:
	static void startCampSound(RunawayEngine &vm);
	static void giveCoconut(RunawayEngine &vm);
	static void talkToOConnor(RunawayEngine &vm);
	static bool askOConnor(RunawayEngine &vm, uint topic);
};

static const Scene5040 kCampScene;

const Room kScene5040 = {kCamp, 2048, 720, 12, "RESOURCE.F04", 0, 1, 3, kCampScene};

void Scene5040::enter(RunawayEngine &vm, uint) const {
	if (!vm._state.flags[kSeenCamp]) {
		vm.enter(kCamp, Common::Point(729, 624), 7);
		vm.playMovie("DATAVD22.000");
		talkToOConnor(vm);
	} else {
		vm.enter(kCamp, Common::Point(1419, 545), 3);
		startCampSound(vm);
		vm.walkTo(1577, 590, 3);
	}
}

void Scene5040::init(RunawayEngine &vm) const {
	vm._npcFrame = 56;
}

void Scene5040::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	// O'Connor stops when the colonel comes within 250 pixels of him.
	const int x = vm._state.position.x - 643;
	const int y = vm._state.position.y - 602;
	const bool near = x * x + y * y < 250 * 250;
	if (vm._animation == 10 || (vm._speaking && vm._npc) || vm._playerFrame >= 94) {
		vm._ambientVoice.stop();
		vm._npcFrame = 56;
		return;
	}
	switch (vm._npcFrame) {
	case 56:
		if (vm._random.getRandomNumber(99) < 30)
			vm._npcFrame = 110;
		else if (!near && vm._random.getRandomNumber(99) < 30)
			vm._npcFrame = 57;
		break;
	case 66:
	case 87:
		startCampSound(vm);
		break;
	case 67:
	case 68:
	case 69:
	case 70:
	case 71:
		if (near) {
			vm._ambientVoice.stop();
			vm._npcFrame = 88;
		} else if (!vm._ambientVoice.isPlaying()) {
			vm._audio.play(vm.soundBank(), 56, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 102);
			vm._npcFrame = 73;
		} else if (!--vm._campWait) {
			vm._npcFrame = 67 + (vm._npcFrame - 67 + 1 + vm._random.getRandomNumber(3)) % 5;
			vm._campWait = 2 + vm._random.getRandomNumber(7);
		}
		break;
	case 82:
		vm._npcFrame = near ? 176 : 83;
		break;
	case 94:
	case 132:
	case 181:
		vm._npcFrame = 56;
		break;
	default:
		++vm._npcFrame;
	}
}

void Scene5040::draw(RunawayEngine &vm) const {
	vm.drawAnimation(9, (vm._time / RunawayEngine::kFrameTime) % 97);
	const bool behindHummer = vm._state.position.x <= 783 && vm._state.position.y <= 534;
	if (vm._animation == 11)
		vm.drawAnimation(11, vm._frame);
	else if (behindHummer)
		vm.drawActor();
	vm.drawAnimation(7, 0, true);
	if (vm._animation == 10 && vm._frame < 175)
		vm.drawAnimation(8, vm._frame);
	else if (vm._playerFrame >= 94 && vm._playerFrame <= 103)
		vm.drawAnimation(8, MIN<uint>(102, 96 + vm._playerFrame - 94));
	else
		vm.drawAnimation(8, vm._speaking && vm._npc ? 134 + vm.mouthFrame() : vm._npcFrame);
	if (!behindHummer && vm._animation != 11)
		vm.drawActor();
	vm.drawAnimation(6, 0, true);
	vm.drawAnimation(4, 0, true);
	vm.drawAnimation(5, 0);
}

float Scene5040::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 1.23457f * pos.y - 270.370f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

void Scene5040::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	const bool look = verb == kLook;
	byte *flags = vm._state.flags;
	const bool stone = item == kTrantonite || (item == kCoconut && flags[kCoconutState] >= 2);
	if (item && spot != 2) {
		if (spot == 1) { // Hide or leave an item in the tent.
			if (stone)
				vm.say(3, 0);
			else
				vm.inventoryLine(50, 26);
		} else if (spot == 6) { // Throw an item towards the ruins.
			if (item == kTrantonite) // Throw the trantonite towards the ruins.
				vm.inventoryLine(50, 0);
			else if (stone) // Throw the disguised coconut towards the ruins.
				vm.inventoryLine(50, 36);
			else if (item == kCoconut) // Throw the ordinary coconut towards the ruins.
				vm.say(20, 0);
			else if (item == kGrenade && !flags[kGrenadeUSB]) // Throw the grenade towards the ruins.
				vm.say(29, 0);
			else if (item == kGrenade) // Throw the USB grenade towards the ruins.
				vm.inventoryLine(16, 0);
			else
				vm.inventoryLine(50, vm._random.getRandomBit() ? 3 : 35);
		} else if (stone) { // Hide the trantonite or imitation in the Hummer or a box.
			vm.say(spot == 3 ? 15 : 19, 0);
		} else if (item == kCoconut && spot == 3) { // Put the coconut in the Hummer.
			vm.inventoryLine(50, 35);
		} else if (item == kCoconut || (item == kCigar && spot == 5)) { // Return the coconut or cigar to a box.
			vm.say(20, 0);
		} else if (item == kGlue) { // Use glue on the Hummer or a box.
			vm.inventoryLine(13, vm._random.getRandomBit());
		} else if (item == kGrenade) { // Throw the grenade at the Hummer or a box.
			vm.inventoryLine(16, vm._random.getRandomBit());
		} else if (item == kBeltGun || item == kBootGun) { // Shoot at the Hummer or a box.
			vm.inventoryLine(14, vm._random.getRandomBit());
		} else if (item == kArmyMachete || item == kKnife) { // Slash the Hummer or a box.
			if (vm._random.getRandomBit())
				vm.say(39, 0);
			else
				vm.inventoryLine(50, 3);
		} else if (vm._restoredContent) {
			// The three consecutive 25% tests in the cigar action use the same threshold.
			vm.refuse();
		} else {
			vm.inventoryLine(50, vm._random.getRandomNumber(3) ? 3 : 0);
		}
		return;
	}
	switch (spot) {
	case 1: // Look at or enter the tent.
		if (look) {
			vm.say(2, flags[kSeenTent] && vm._random.getRandomNumber(3));
			flags[kSeenTent] = 1;
		} else {
			vm.walkTo(1419, 545, 7);
			vm.enter(kTent);
		}
		break;
	case 2: // Look at or talk to O'Connor.
		if (item == kCoconut) { // Give O'Connor the coconut.
			giveCoconut(vm);
		} else if (item == kTrantonite) { // Offer O'Connor the trantonite.
			if (!flags[kOfferedStone]) {
				vm.say(8, 0);
				vm.say(8, 1);
				vm.say(8, 2);
				flags[kOfferedStone] = 1;
			} else {
				vm.say(8, 3);
			}
		} else if (item == kCigar) { // Give O'Connor the cigar.
			vm.walkTo(729, 624, 7);
			vm.say(90, 10);
			vm.say(42, 0);
			vm.say(42, 1, true);
			vm.say(42, 2);
			vm.animate(10, 175, 185);
			vm.removeItem(kCigar);
			vm.playMovie("DATAVD29.000");
			vm.say(42, 5);
			vm.say(42, 6, true);
			vm.walkTo(800, 690, 4);
			vm.say(42, 7);
		} else if (item == kGrenade) { // Throw the grenade at O'Connor.
			vm.say(11, flags[kGrenadeUSB]);
			if (flags[kGrenadeUSB] && !flags[kTriedGrenade]) {
				vm.say(11, 2);
				flags[kTriedGrenade] = 1;
			}
		} else if (item == kGlue) { // Return the glue to O'Connor.
			vm.say(12, 0);
		} else if (item) { // Use another item on O'Connor.
			vm.inventoryLine(50, vm._random.getRandomBit() ? 15 : 30);
		} else if (look) {
			if (flags[kGaveCoconut])
				vm.say(6, 3);
			else if (flags[kOfferedStone])
				vm.say(6, flags[kCoconutState] < 3 ? 2 : 1);
			else {
				vm.say(6, flags[kSeenOConnor] && vm._random.getRandomBit());
				flags[kSeenOConnor] = 1;
			}
		} else {
			vm.walkTo(729, 624, 7);
			talkToOConnor(vm);
		}
		break;
	case 3: // Inspect or drive the Hummer.
		if (!look) {
			vm.say(14, flags[kTriedHummer] && vm._random.getRandomBit());
			flags[kTriedHummer] = 1;
		} else if (!vm.hasItem(kCoconut) && !flags[kGaveCoconut]) {
			vm.say(13, 0);
		} else {
			vm.say(13, flags[kSeenHummer] && vm._random.getRandomBit() ? 2 * vm._random.getRandomBit() : 1);
			flags[kSeenHummer] = 1;
		}
		break;
	case 4: // Search the large box for a coconut.
	case 5: { // Search the small box for a cigar.
		const bool large = spot == 4;
		byte &seen = flags[large ? kSeenCoconuts : kSeenCigars];
		const bool taken = large ? (vm.hasItem(kCoconut) || flags[kGaveCoconut]) : flags[kTakenCigar];
		if (look || !seen) {
			// O'Connor identifies the cigars during the briefing.
			const bool known = large ? taken : flags[kMissionTopic] >= 2;
			vm.say(large ? 17 : 21, known && (seen < 2 || vm._random.getRandomBit()));
			seen = known ? 2 : 1;
		}
		if (look)
			break;
		if (taken) {
			if (large)
				vm.inventoryLine(50, 0);
			else
				vm.say(22, 2);
			break;
		}
		vm.say(large ? 18 : 22, 0);
		vm.walkTo(666, 518, 5);
		vm.animate(11, large ? 1 : 33, large ? 28 : 62);
		vm.take(large ? kCoconut : kCigar, vm.lineId(large ? 18 : 22, 1));
		if (!large)
			flags[kTakenCigar] = 1;
		break;
	}
	case 6: // Inspect or enter the ruins.
		if (look) {
			if (!flags[kSeenRuins]) {
				vm.say(25, 0);
				vm.say(25, 1);
				flags[kSeenRuins] = 1;
			} else {
				vm.say(25, vm._random.getRandomBit() * 2);
			}
		} else {
			vm.say(26, vm._random.getRandomBit());
		}
		break;
	}
}

Verb Scene5040::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && spot == 6)
		return kGo;
	if (verb == kLook && spot == 2)
		return kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene5040::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	turn = spot == 1;
	return spot == 1 ? 11 : 1;
}

ActionCaption Scene5040::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse) {
		if (spot == 4)
			id = flags[kSeenCoconuts] ? 20 + (vm.hasItem(kCoconut) || flags[kGaveCoconut]) : 4;
		if (spot == 5)
			id = flags[kSeenCigars] ? 22 + flags[kTakenCigar] : 4;
	}
	return ActionCaption(id, verb);
}

ItemCaption Scene5040::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	uint action = item;
	if (spot == 1) {
		action = item == kTrantonite ? 1 : 2;
	} else if (spot == 2) {
		if (item == kArmyMachete || item == kKnife || item == kBootGun)
			action = 7;
		else if (item == kCoconut || item == kCigar || (item == kGrenade && vm._state.flags[kGrenadeUSB]))
			action = 1;
	} else if (spot == 6) {
		action = 1;
	} else if (item == kCigar) {
		if (spot == 5) {
			spot = 4;
			action = 2;
		}
	} else if (item == kTrantonite || item == kCoconut) {
		action = item == kTrantonite || spot == 5 || vm._state.flags[kCoconutState] >= 2 ? 1 : 2;
		spot = MIN<uint>(spot, 4);
	} else {
		spot = 3;
		if (item == kBootGun)
			action = 7;
		else if (item == kKnife)
			action = 3;
	}
	return vm._strings.caption(3, roomNumber(kCamp), spot, action);
}

void Scene5040::startCampSound(RunawayEngine &vm) {
	if (!vm._campSound || vm._campSound == 54 || vm._campSound == 56)
		vm._campSound = vm._random.getRandomBit() ? 50 : 54;
	vm._audio.play(vm.soundBank(), vm._campSound++, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 77);
	vm._npcFrame = 67 + vm._random.getRandomNumber(4);
	vm._campWait = 2 + vm._random.getRandomNumber(7);
}

void Scene5040::giveCoconut(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (flags[kCoconutState] < 3) {
		vm.say(9, flags[kCoconutState] == 2 ? 1 : 0);
		flags[kTriedCoconut] = 1;
		return;
	}
	vm.say(9, 10);
	if (flags[kTriedCoconut])
		vm.say(9, 11);
	vm.walkTo(729, 624, 7);
	vm.say(90, 10);
	vm.say(91, 10, true);
	for (uint i = 14; i <= 18; ++i)
		vm.say(9, i, i % 2);
	vm.animate(10, 153, 174);
	vm.removeItem(kCoconut);
	flags[kGaveCoconut] = 1;
	for (uint i = 19; i <= 21; ++i)
		vm.say(9, i, i % 2);
	vm.walkTo(940, 660, 4);
	vm.say(9, 22);
	vm.say(6, 3);
}

void Scene5040::talkToOConnor(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kSeenCamp]) {
		for (uint i = 1; i <= 3; ++i) {
			vm.say(90, i);
			vm.say(91, i, true);
		}
		vm.say(90, 4);
	}

	// Questions about the mission persist across conversations. O'Connor
	// reveals the glue when he explains how he fought off the monkeys.
	static const byte mission[] = {20, 21, 22, 25, 26, 27};
	bool asked[41] = {};
	bool orders = flags[kAskedOrders] == 1 || (flags[kAskedOrders] && vm._random.getRandomBit());
	const bool repeat = flags[kMissionTopic] == ARRAYSIZE(mission);
	// The Windows dialogue table writes the alternate intelligence reply
	// into the mission report slot. Keep it with its own question when restoring.
	const bool intelligenceReply = flags[kAskedIntelligence] == 2 && vm._random.getRandomBit();
	uint next = repeat ? 1 : flags[kMissionTopic];
	while (vm.running()) {
		Common::Array<Choice> options;
		if (!flags[kAskedMission]) {
			const uint question = orders ? 2 : 0;
			if (!asked[question])
				options.push_back({92, question});
		} else if (!flags[kAskedGlue]) {
			options.push_back({92, 3});
		} else if (flags[kGaveCoconut]) {
			if (!asked[10])
				options.push_back({92, 10});
		} else if (!asked[5] && !asked[8]) {
			options.push_back({92, flags[kAskedSupplies] ? 8u : 5u});
		}
		if (next < ARRAYSIZE(mission))
			options.push_back({92, mission[next]});
		if (flags[kSeenCamp] && !asked[30] && !asked[32])
			options.push_back({92, flags[kAskedIntelligence] ? 32u : 30u});
		options.push_back({92, 40});
		const int answer = options.size() == 1 ? -1 : vm.choose(options, false, false);
		const uint topic = answer < 0 ? 40 : options[answer].variant;
		if (topic == 40)
			break;
		vm.say(92, topic);
		asked[topic] = true;
		uint response = topic;
		if (topic == 8)
			response = 6;
		else if (intelligenceReply && topic == (vm._restoredContent ? 32U : 22U))
			response = 31;
		else if (topic == 22 && repeat)
			response = 24;
		else if (vm._restoredContent && topic == 0 && flags[kAskedOrders])
			response = 1;
		vm.say(93, response, true);
		if (topic == 0 || topic == 2) {
			orders = true;
			if (topic == 2)
				flags[kAskedOrders] = 2;
			else if (!flags[kAskedOrders])
				flags[kAskedOrders] = 1;
		} else if (topic == 3) {
			vm.playPlayerFrames(94, 103);
			flags[kAskedGlue] = 1;
			vm.take(kGlue, vm.lineId(92, 4));
			flags[kSeenCamp] = 1;
			return;
		} else if (topic == 5 || topic == 8) {
			flags[kAskedSupplies] = 1;
			if (topic == 5) {
				vm.say(93, 6, true);
				vm.say(93, 7, true);
			}
		} else if (topic == 10) {
			vm.say(92, 11);
		} else if (topic == 30 || topic == 32) {
			flags[kAskedIntelligence] = topic == 30 ? 1 : 2;
			if (topic == 30)
				vm.say(93, 31, true);
		} else {
			if (topic == 22 && !repeat) {
				vm.say(92, 23);
				vm.say(93, 23, true);
				vm.say(92, 24);
				vm.say(93, 24, true);
			}
			if (topic == 26)
				flags[kAskedMission] = 1;
			++next;
			if (!repeat)
				flags[kMissionTopic] = next;
		}
		if ((topic == 5 || topic == 8 || topic == 10 || topic == 30 || topic == 32) && !askOConnor(vm, topic))
			break;
	}
	vm.say(92, 40);
	vm.say(93, 40 + vm._random.getRandomBit(), true);
	flags[kSeenCamp] = 1;
}

bool Scene5040::askOConnor(RunawayEngine &vm, uint topic) {
	Common::Array<Choice> options;
	if (topic == 10)
		options = {{94, 0}, {94, 1}, {94, 2}, {94, 4}, {94, 5}, {94, 6}};
	else if (topic >= 30)
		options = {{94, 10}, {94, 12}, {94, 13}};
	else
		options = {{94, 20}, {94, 21}, {94, 22}};
	while (vm.running() && options.size() > 1) {
		const int choice = vm.choose(options);
		if (choice < 0)
			return false;
		const uint variant = options[choice].variant;
		if (variant == 6 || variant == 13 || variant == 22)
			return true;
		vm.say(95, variant, true);
		if (variant == 2) {
			vm.say(94, 3);
			return true;
		}
		if (variant == 10)
			options[choice].variant = 11;
		else
			options.remove_at(choice);
	}
	if (vm.running())
		vm.say(94, options[0].variant);
	return true;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
