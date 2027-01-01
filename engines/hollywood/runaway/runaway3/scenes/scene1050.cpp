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

class Scene1050 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm, uint chunk) const override;
	void mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 1 : 6; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void endRigging(RunawayEngine &vm);
};

static const Scene1050 kBasementScene;

const Room kScene1050 = {kBasement, 1280, 720, 20, "RESOURCE.A05", 0, 4, 6, kBasementScene};

uint Scene1050::backgroundChunk(const RunawayEngine &vm, uint) const {
	return vm._state.flags[kAngelFell] ? 3 : vm._state.flags[kRiggedAngel] ? (vm._state.flags[kRiggedStone] ? 2 : 1) : 0;
}

void Scene1050::mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const {
	if (vm._state.flags[kAngelFell]) {
		mask = 7;
		routes = 9;
	}
}

void Scene1050::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kJoinStraps) {
		endRigging(vm);
		return;
	}
	byte *flags = vm._state.flags;
	if (vm._state.room == kUrnChamber) {
		if (flags[kAngelFell]) {
			vm.enter(kBasement, Common::Point(312, 533), 3);
			vm.walkTo(559, 560, 3);
		} else {
			vm.enter(kBasement, Common::Point(326, 533), 3);
			vm.walkTo(468, 569, 3);
		}
		return;
	}
	vm.enter(kBasement, Common::Point(1011, 595), 5);
	vm.animate(flags[kAngelFell] ? 16 : 15);
	if (!flags[kVisitedBasement]) {
		flags[kVisitedBasement] = 1;
		vm.say(0, 0);
		vm.say(0, 1);
		vm.walkTo(301, 532, 7);
		vm.enter(kUrnChamber);
	}
}

void Scene1050::draw(RunawayEngine &vm) const {
	vm.drawActor();
	const byte zone = vm.walkZone();
	if (zone == 3 || zone == 4 || zone == 6 || zone == 7)
		vm.drawAnimation(11, 0, true);
	if (zone == 8)
		vm.drawAnimation(12, 0, true);
	if (vm._state.flags[kAngelFell]) {
		if (zone == 2 || (zone == 9 && vm._state.position.y < 641))
			vm.drawAnimation(13, 0, true);
		vm.drawAnimation(14, 0, true);
	}
	vm.drawAnimation(10, 0, true);
}

float Scene1050::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = MIN(1000.0f, -0.159667f * pos.x + 1.34144f * pos.y - 208.563f);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene1050::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 19 || spot == 20)
		return !flags[kRiggedAngel] ? (spot == 19 ? 10 : 17) : flags[kRiggedStone] ? 0 : 12;
	if (spot == 12 && (!flags[kRiggedAngel] || flags[kRiggedStone]))
		return 0;
	if (spot == 13 && !(flags[kRiggedAngel] && flags[kRiggedStone]))
		return 0;
	return spot;
}

uint Scene1050::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	if (spot >= 16 && spot <= 18)
		return 10;
	if (spot == 15)
		return 11;
	if (vm._state.flags[kAskedCable] && spot == 3)
		return 30;
	return spot;
}

void Scene1050::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	const bool fallen = flags[kAngelFell];
	const bool tomb = spot == 10 || (spot >= 16 && spot <= 18);
	if (item) {
		if (spot == 1) { // Throw an item up the stairs.
			vm.say(47, 0);
		} else if (spot == 6) { // Put an item in the vase.
			if (vm._random.getRandomNumber(99) < 75)
				vm.say(39, 0);
			else
				vm.speak(17000);
		} else if (spot == 3 && (item == kUrn || item == kGlove)) { // Cool the cable with the urn or glove.
			if (flags[kUrnState] != 3) {
				vm.speak(15000 + vm._random.getRandomBit() * 10);
				return;
			}
			if (flags[kAgathaOutside]) {
				vm.speak(14000 + vm._random.getRandomBit() * 10);
				return;
			}
			vm.walkTo(712, 665, 1);
			vm.speak(7000);
			vm.say(42, 0);
			vm.animate(19);
			vm.playMovie("DATAVA15.000");
			vm.playEffect(148);
			vm.say(42, 2, true);
			vm.say(42, 3);
			flags[kAgathaOutside] = 1;
			flags[kAgathaLeft] = 1;
		} else if (spot == 4 && (item == kStrap || item == kOtherStrap)) // Attach a strap to the angel.
			vm.say(31, flags[kRiggedAngel] ? 1 : 0);
		else if (spot == 4 && item == kRibbon) // Tie the ribbon to the angel.
			vm.say(33, flags[kRiggedAngel]);
		else if (spot == 8 && item == kRibbon) // Put the ribbon on the statue.
			vm.say(34, 0);
		else if ((spot == 4 || spot == 8) && item == kGlove) // Challenge the angel or statue with the glove.
			vm.say(45, 0);
		else if ((spot == 12 || spot == 13) && (item == kGrinder || item == kLongGrinder)) // Cut the straps with the saw.
			vm.say(35, 0);
		else if (tomb && item == kFile) // Pry a tomb open with the file.
			vm.say(36, 0);
		else if (tomb && (item == kCarKey || item == kCryptKey)) // Try a key on a tomb.
			vm.say(41, 0);
		else if (spot == 7 && (item == kUrn || item == kWoodenBox)) // Collect the vase fragments in the urn or box.
			vm.say(40, 0);
		else
			vm.refuse();
		return;
	}
	RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	switch (spot) {
	case 1: // Look or go up the stairs.
		if (look)
			vm.say(2, 0);
		else {
			vm.walkTo(1011, 595, 1);
			vm.animate(fallen ? 18 : 17);
			vm.enter(kCrypt);
		}
		break;
	case 2: // Look into or enter the underground chamber.
		if (look)
			vm.say(4, fallen ? 2 : vm._random.getRandomBit());
		else {
			vm.walkTo(301, 532, 7);
			vm.enter(kUrnChamber);
		}
		break;
	case 3: // Inspect, grab or climb the cable.
		vm.cableAction(verb);
		break;
	case 4: // Inspect or dislodge the angel.
		if (!look) {
			if (fallen) {
				if (actions.angel)
					vm.say(10, 0);
				else
					vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
			} else if (actions.angel == 1) {
				vm.speak(24000);
			} else if (actions.angel == 3) {
				vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
			} else {
				vm.say(8, actions.angel == 2);
			}
		} else if (fallen)
			vm.say(9, vm._random.getRandomBit());
		else if (flags[kRiggedAngel])
			vm.say(7, flags[kRiggedStone] ? 4 : 3);
		else
			vm.say(7, vm._random.getRandomNumber(2));
		break;
	case 5: // Inspect or take a piece of the angel.
		vm.walkTo(976, 616, 3);
		vm.say(look ? 11 : 12, look && flags[kSeenFragment] ? 1 : 0);
		flags[kSeenFragment] = 1;
		break;
	case 6: // Inspect or take the intact vase.
		vm.say(look ? 13 : 14, look ? vm._random.getRandomBit() : 0);
		break;
	case 7: // Examine the broken vase, repair it or take the pieces.
		if (look) {
			vm.say(15, flags[kSeenVase] ? 2 : 0);
			if (!flags[kSeenVase])
				vm.say(15, 1);
			flags[kSeenVase] = 1;
		} else {
			vm.say(16, actions.vase == 2);
			if (!actions.vase)
				actions.vase = 1;
		}
		break;
	case 8: // Examine the statue, move it, climb onto it or take it.
		if (!look) {
			if (actions.statue == 1 || actions.statue == 3)
				vm.speak(actions.statue == 1 ? 27000 : 16000);
			else
				vm.say(20, actions.statue == 2);
		} else {
			if (!flags[kSeenStatue]) {
				vm.say(19, 0);
				vm.walkTo(599, 591, 3);
				vm.say(19, 1);
			}
			vm.describeKilgore(false);
		}
		break;
	case 9: { // Inspect, take, sign or leaf through the book.
		const byte action = actions.book;
		vm.walkTo(424, 544, 1);
		if (!look) {
			vm.say(22, action);
			actions.triedBook = true;
		} else if (!flags[kSeenBook]) {
			vm.say(21, 0);
			vm.walkTo(462, 570, 1);
			vm.say(21, 1);
			flags[kSeenBook] = 1;
		} else
			vm.say(21, 2);
		break;
	}
	case 10: // Read the inscription or open the tomb.
	case 16: // Read the inscription or open the first tomb on the right.
	case 17: // Read the inscription or open the other tomb on the left.
	case 18: // Read the inscription or open the other tomb on the right.
		if (spot == 10 || spot == 17)
			vm.walkTo(690, 538, 1);
		else
			vm.walkTo(938, 546, 0);
		if (look) {
			const uint inscription = spot == 10 ? 2 : spot == 16 ? 0 : spot == 17 ? 4 : 6;
			vm.say(23, inscription);
			vm.say(23, inscription + 1);
		} else
			vm.say(24, vm._random.getRandomNumber(2));
		break;
	case 11: // Inspect or switch off the lamp.
	case 15: // Inspect or switch off the other lamp.
		vm.say(look ? 25 : 26, vm._random.getRandomNumber(2));
		break;
	case 12: // Inspect or pull the strap.
	case 13: // Inspect or release the straps.
		vm.say((spot == 12 ? 27 : 29) + (look ? 0 : 1), vm._random.getRandomBit());
		break;
	case 14: // Inspect or take the stone block.
		vm.say(look ? 17 : 18, look ? vm._random.getRandomBit() : 0);
		break;
	}
}

void Scene1050::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (!flags[kAngelFell] && flags[kRiggedAngel] && !flags[kRiggedStone])
		actions.angel = actions.angel == 2 ? 3 : 2;
	else if (!flags[kRiggedAngel] && flags[kRiggedStone])
		actions.angel = 1;
	else
		actions.angel = !actions.angel;
	if (actions.vase)
		actions.vase = 3 - actions.vase;
	actions.statue = (actions.statue + 1 + vm._random.getRandomNumber(2)) % 4;
	if (actions.triedBook)
		actions.book = (actions.book + 1 + vm._random.getRandomNumber(2)) % 4;
}

ActionCaption Scene1050::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	const RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (verb == kUse) {
		static const byte angel[] = {35, 33, 36, 36};
		static const byte statue[] = {21, 21, 22, 23};
		static const byte book[] = {24, 25, 26, 24};
		switch (spot) {
		case 3: // Grab the cable or climb up or down.
			return ActionCaption(30 + vm.cableCommand(), verb);
		case 4: // Get, dislodge or climb up to the angel.
			return ActionCaption(flags[kAngelFell] ? (actions.angel ? 34 : 33) : angel[actions.angel], verb);
		case 7: // Repair the vase or take the pieces.
			return ActionCaption(actions.vase == 2 ? 20 : 19, verb);
		case 8: // Move, climb onto or take the statue.
			return ActionCaption(statue[actions.statue], verb);
		case 9: // Take, sign or leaf through the book.
			return ActionCaption(book[actions.book], verb);
		default: return ActionCaption(hotspotLabel(vm, spot), verb);
		}
	}
	return ActionCaption(spot, verb);
}

ItemCaption Scene1050::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	const bool strap = item == kStrap || item == kOtherStrap;
	const bool grinder = item == kGrinder || item == kLongGrinder;
	uint target = spot;
	uint action = item;
	if (spot == 1 || spot == 6 || (spot == 3 && (item == kGlove || item == kUrn) && flags[kUrnState] == 3))
		action = 20;
	else if (spot == 4 && strap)
		action = kStrap;
	else if (spot == 8 && item == kGlove)
		target = 4;
	else if (spot == 7 && item == kWoodenBox)
		action = kUrn;
	else if ((spot == 12 || spot == 13) && grinder) {
		target = 12;
		action = kGrinder;
	} else if ((spot == 10 || (spot >= 16 && spot <= 18)) && (item == kCryptKey || item == kCarKey || item == kFile)) {
		target = 10;
		action = item == kFile ? kFile : kCryptKey;
	}
	return vm._strings.caption(3, roomNumber(kBasement), target, action);
}

void Scene1050::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool) const {
	if ((chunk == 15 || chunk == 16) && (frame == 6 || frame == 13 || frame == 21 || frame == 27 || frame == 33 || frame == 36))
		vm.playFootstep();
	if ((chunk == 17 || chunk == 18) && (frame == 6 || frame == 11 || frame == 17 || frame == 23 || frame == 30))
		vm.playFootstep();
}

void Scene1050::endRigging(RunawayEngine &vm) {
	// Both routes finish with Gina joining the two straps in the basement.
	vm.playMovieRange("DATAVA09.000", 54, 228);
	vm.enter(kBasement, Common::Point(326, 533), 3);
	vm.walkTo(468, 569, 4);
	vm.say(0, 20);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
