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

const Room kScene1050 = {kBasement, 1280, 720, 20, "RESOURCE.A05", 0, 4, 6};

void RunawayEngine::enterBasement() {
	byte *flags = _state.flags;
	if (_state.room == kUrnChamber) {
		if (flags[kAngelFell]) {
			enter(kBasement, Common::Point(312, 533), 3);
			walkTo(559, 560, 3);
		} else {
			enter(kBasement, Common::Point(326, 533), 3);
			walkTo(468, 569, 3);
		}
		return;
	}
	enter(kBasement, Common::Point(1011, 595), 5);
	animate(flags[kAngelFell] ? 16 : 15);
	if (!flags[kVisitedBasement]) {
		flags[kVisitedBasement] = 1;
		say(0, 0);
		say(0, 1);
		walkTo(301, 532, 7);
		enterChamber();
	}
}

void RunawayEngine::endRigging() {
	// Both routes finish with Gina joining the two straps in the basement.
	playMovieRange("DATAVA09.000", 54, 228);
	enter(kBasement, Common::Point(326, 533), 3);
	walkTo(468, 569, 4);
	say(0, 20);
}

void RunawayEngine::drawBasement() {
	drawActor();
	const byte zone = walkZone();
	if (zone == 3 || zone == 4 || zone == 6 || zone == 7)
		drawAnimation(11, 0, true);
	if (zone == 8)
		drawAnimation(12, 0, true);
	if (_state.flags[kAngelFell]) {
		if (zone == 2 || (zone == 9 && _state.position.y < 641))
			drawAnimation(13, 0, true);
		drawAnimation(14, 0, true);
	}
	drawAnimation(10, 0, true);
}

void RunawayEngine::basementAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const bool fallen = flags[kAngelFell];
	const bool tomb = spot == 10 || (spot >= 16 && spot <= 18);
	if (item) {
		if (spot == 1) {
			say(47, 0);
		} else if (spot == 6) {
			if (_random.getRandomNumber(99) < 75)
				say(39, 0);
			else
				speak(17000);
		} else if (spot == 3 && (item == kUrn || item == kGlove)) {
			if (flags[kUrnState] != 3) {
				speak(15000 + _random.getRandomBit() * 10);
				return;
			}
			if (flags[kAgathaOutside]) {
				speak(14000 + _random.getRandomBit() * 10);
				return;
			}
			walkTo(712, 665, 1);
			speak(7000);
			say(42, 0);
			animate(19);
			playMovie("DATAVA15.000");
			playEffect(148);
			say(42, 2, true);
			say(42, 3);
			flags[kAgathaOutside] = 1;
			flags[kAgathaLeft] = 1;
		} else if (spot == 4 && (item == kStrap || item == kOtherStrap))
			say(31, flags[kRiggedAngel] ? 1 : 0);
		else if (spot == 4 && item == kRibbon)
			say(33, flags[kRiggedAngel]);
		else if (spot == 8 && item == kRibbon)
			say(34, 0);
		else if ((spot == 4 || spot == 8) && item == kGlove)
			say(45, 0);
		else if ((spot == 12 || spot == 13) && (item == kGrinder || item == kLongGrinder))
			say(35, 0);
		else if (tomb && item == kFile)
			say(36, 0);
		else if (tomb && (item == kCarKey || item == kCryptKey))
			say(41, 0);
		else if (spot == 7 && (item == kUrn || item == kWoodenBox))
			say(40, 0);
		else
			refuse();
		return;
	}
	CemeteryCommands &actions = _cemeteryCommands;
	switch (spot) {
	case 1:
		if (look)
			say(2, 0);
		else {
			walkTo(1011, 595, 1);
			animate(fallen ? 18 : 17);
			enterCrypt();
		}
		break;
	case 2:
		if (look)
			say(4, fallen ? 2 : _random.getRandomBit());
		else {
			walkTo(301, 532, 7);
			enterChamber();
		}
		break;
	case 3:
		cableAction(verb);
		break;
	case 4:
		if (!look) {
			if (fallen) {
				if (actions.angel)
					say(10, 0);
				else
					speak(12000 + _random.getRandomNumber(3) * 10);
			} else if (actions.angel == 1) {
				speak(24000);
			} else if (actions.angel == 3) {
				speak(11000 + _random.getRandomNumber(3) * 10);
			} else {
				say(8, actions.angel == 2);
			}
		} else if (fallen)
			say(9, _random.getRandomBit());
		else if (flags[kRiggedAngel])
			say(7, flags[kRiggedStone] ? 4 : 3);
		else
			say(7, _random.getRandomNumber(2));
		break;
	case 5:
		walkTo(976, 616, 3);
		say(look ? 11 : 12, look && flags[kSeenFragment] ? 1 : 0);
		flags[kSeenFragment] = 1;
		break;
	case 6:
		say(look ? 13 : 14, look ? _random.getRandomBit() : 0);
		break;
	case 7:
		if (look) {
			say(15, flags[kSeenVase] ? 2 : 0);
			if (!flags[kSeenVase])
				say(15, 1);
			flags[kSeenVase] = 1;
		} else {
			say(16, actions.vase == 2);
			if (!actions.vase)
				actions.vase = 1;
		}
		break;
	case 8:
		if (!look) {
			if (actions.statue == 1 || actions.statue == 3)
				speak(actions.statue == 1 ? 27000 : 16000);
			else
				say(20, actions.statue == 2);
		} else {
			if (!flags[kSeenStatue]) {
				say(19, 0);
				walkTo(599, 591, 3);
				say(19, 1);
			}
			describeKilgore(false);
		}
		break;
	case 9: {
		const byte action = actions.book;
		walkTo(424, 544, 1);
		if (!look) {
			say(22, action);
			actions.triedBook = true;
		} else if (!flags[kSeenBook]) {
			say(21, 0);
			walkTo(462, 570, 1);
			say(21, 1);
			flags[kSeenBook] = 1;
		} else
			say(21, 2);
		break;
	}
	case 10:
	case 16:
	case 17:
	case 18:
		if (spot == 10 || spot == 17)
			walkTo(690, 538, 1);
		else
			walkTo(938, 546, 0);
		if (look) {
			const uint inscription = spot == 10 ? 2 : spot == 16 ? 0 : spot == 17 ? 4 : 6;
			say(23, inscription);
			say(23, inscription + 1);
		} else
			say(24, _random.getRandomNumber(2));
		break;
	case 11:
	case 15:
		say(look ? 25 : 26, _random.getRandomNumber(2));
		break;
	case 12:
	case 13:
		say((spot == 12 ? 27 : 29) + (look ? 0 : 1), _random.getRandomBit());
		break;
	case 14:
		say(look ? 17 : 18, look ? _random.getRandomBit() : 0);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
