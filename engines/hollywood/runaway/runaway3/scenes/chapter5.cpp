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

void RunawayEngine::startChapter5() {
	clearChapterState();
	showChapterTitle(5);
	_state.items.push_back(kAlleyFunnel);
	enter(kAlley, Common::Point(989, 442), 4);
	updateMusic();
	playMovie("DATAVD01.000");
	playEffect(44);
	animate(20, 0, 45);
	animate(17, 0, 9);
	_animation = 17;
	_frame = 9;
	say(0, 0);
	say(0, 1);
	animate(17, 28);
	say(0, 2);
}

void RunawayEngine::useAlleyItem(byte spot, byte item) {
	const bool ladder = _state.room == kLadder;
	// In the ladder view the exit, dumpster and street override the
	// funnel response. The paint can has its own set of targets.
	if (item == kAlleyFunnel && (!ladder || spot == 2 || spot == 4 || spot == 5)) {
		inventoryLine(51, 0);
	} else if (item == kSpray && (ladder ? (spot == 2 || spot == 4 || spot == 6) : (spot == 6 || spot == 8))) {
		if (_random.getRandomBit())
			inventoryLine(55, _random.getRandomBit());
		else
			speak(1010000 + 10 * _random.getRandomBit());
	} else if (ladder && spot == 5) {
		refuse();
	} else if (ladder && spot == 3) {
		const uint roll = _random.getRandomNumber(99);
		if (roll < 10)
			speak(1017000);
		else if (roll < 35)
			inventoryLine(60, roll < 25 ? 3 : 4);
		else if (roll < 45)
			inventoryLine(61, 1);
		else if (roll < 75)
			inventoryLine(62, roll >= 60);
		else if (roll < 85)
			speak(1011000 + 10 * _random.getRandomNumber(3));
		else
			speak(1010010);
	} else if (!ladder && spot == 4) {
		if (_random.getRandomBit())
			say(12, 0);
		else
			inventoryLine(60, _random.getRandomBit() ? 4 : 1);
	} else if (!ladder && spot == 7) {
		if (_random.getRandomBit())
			say(28, 0);
		else
			speak(1017000);
	} else {
		// Throwing an item away.
		const uint roll = _random.getRandomNumber(44);
		if (roll < 5)
			speak(1017000);
		else if (roll < 15)
			inventoryLine(60, _random.getRandomBit());
		else if (roll < 30)
			inventoryLine(60, roll < 20 ? 2 : 3);
		else if (roll < 35)
			inventoryLine(60, 4 + _random.getRandomBit());
		else
			speak(1011000 + 10 * _random.getRandomNumber(3));
	}
}

RunawayEngine::Hint RunawayEngine::chapter5Hint() {
	// Mr Pendulo illustrates some clues only on a repeat call.
	const byte *flags = _state.flags;
	auto hint = [&](byte step, uint32 line, int picture, bool alternate) {
		if (alternate)
			return Hint(line, repeatImage(step, picture, picture + 1));
		return Hint(line, repeatedHint(step) ? picture : -1);
	};

	if (_bank == 6)
		return Hint(497000, 0);
	if (_bank == 7) {
		if (!flags[kWindowOpen])
			return 2050010;
		if (!hasItem(kScarf))
			return 598000;
		if (!flags[kMarkedScarf]) {
			if (!hasItem(kIron))
				return 598010;
			return hint(14, 598020, 9, false);
		}
		if (!flags[kFullBucket]) {
			if (!hasItem(kJuice) || !hasItem(kBucket))
				return 598010;
			return hint(17, 2050020, 10, true);
		}
		return 598040;
	}
	if (!flags[kOpenedCapsule])
		return 699030;
	if (!flags[kSeenCamp])
		return 2050010;
	if (!hasItem(kCoconut) && !flags[kGaveCoconut])
		return hint(3, 699050, 2, false);
	if (flags[kCoconutState] == 0)
		return hint(4, 699060, 3, true);
	if (flags[kCoconutState] == 1)
		return hint(5, 699100, 3, false);
	if (!flags[kAskedMission] || !flags[kAskedGlue])
		return Hint(flags[kAskedMission] ? 699120 : 699110, 5);
	if (flags[kCoconutState] == 2)
		return hint(8, 699130, 6, false);
	if (!flags[kGaveCoconut])
		return Hint(699140, repeatedHint(9) ? 3 : 5, 2050000);
	if (!flags[kGrenadeUSB])
		return hint(10, 699150, 7, false);
	if (!flags[kEvidence])
		return hint(11, 699160, 7, true);
	return 699200;
}

uint RunawayEngine::chapter5ItemFrame(byte item) const {
	if (_bank == 7) {
		static const byte frames[] = {0, 0, 1, 3, 5, 6, 7, 8, 10, 11, 12};
		if (item == kCans && _state.flags[kPiercedCans])
			return 2 * 6;
		if (item == kBucket && _state.flags[kFullBucket])
			return 4 * 6;
		if (item == kScarf && _state.flags[kMarkedScarf])
			return 9 * 6;
		return frames[item] * 6;
	}
	static const byte frames[] = {0, 0, 1, 2, 3, 5, 6, 7, 8, 9};
	if (item == kGlue && _state.flags[kCoconutState] == 3)
		return 4 * 6;
	return frames[item] * 6;
}

void RunawayEngine::showChapter5Item(byte item, uint row, uint variant) {
	const uint32 line = dialogueBank(_state.room) * 100000 + row * 1000 + variant * 10;
	if (_bank == 6) {
		playMovie("DATAVD00.000", item == kSpray ? 1517 : 1, line);
	} else if (_bank == 5) {
		static const byte shots[] = {0, 0, 1, 5, 6, 8, 10, 11, 12, 13};
		uint shot = shots[item];
		if (item == kCoconut)
			shot += _state.flags[kCoconutState];
		if (item == kGlue && _state.flags[kCoconutState] == 3)
			shot++;
		if (item == kGrenade && _state.flags[kGrenadeUSB])
			shot++;
		playMovie("DATAVF00.000", 1 + shot * 98, line);
	} else {
		const uint shot = chapter5ItemFrame(item) / 6;
		if (shot == 9)
			playMovie("DATAVE00.000", 883, line, 124, 249);
		else
			playMovie("DATAVE00.000", 1 + shot * 98 + (shot > 9 ? 152 : 0), line);
	}
}

void RunawayEngine::examineChapter5(byte item) {
	byte *flags = _state.flags;
	if (_bank == 6) {
		if (item == kSpray) {
			byte &seen = flags[kExaminedSpray];
			showChapter5Item(item, 5, seen < 2 ? seen : _random.getRandomBit());
			if (seen == 1)
				inventoryLine(5, 2);
			if (seen < 2)
				++seen;
		} else {
			showChapter5Item(item, 1, _random.getRandomBit());
		}
	} else if (_bank == 7) {
		static const byte rows[] = {0, 6, 7, 5, 8, 9, 10, 4, 3, 2, 1};
		uint variant = 0;
		if (item == kTiePin || item == kCuffs || item == kIron)
			variant = _random.getRandomBit();
		if (item == kTiePin && flags[kPiercedCans] && _random.getRandomBit())
			variant = 2;
		if (item == kCans)
			variant = flags[kPiercedCans];
		if (item == kBucket)
			variant = flags[kFullBucket] ? 2 : _random.getRandomBit();
		if (item == kScarf)
			variant = flags[kMarkedScarf];
		showChapter5Item(item, rows[item], variant);
		if (item == kScarf && flags[kMarkedScarf] && !flags[kExaminedMessage]) {
			inventoryLine(4, 2);
			flags[kExaminedMessage] = 1;
		}
	} else {
		uint variant = 0;
		switch (item) {
		case kCoconut:
			variant = flags[kCoconutState];
			if (variant == 3) {
				byte &seen = flags[kExaminedCoconut];
				variant += seen < 2 ? seen++ : _random.getRandomBit();
			}
			break;
		case kGrenade:
			variant = flags[kEvidence] ? 2 + (flags[kExaminedEvidence] && _random.getRandomBit()) : flags[kGrenadeUSB];
			break;
		case kKnife:
			variant = flags[kExaminedKnife];
			flags[kExaminedKnife] = 1;
			break;
		case kGlue:
			if (flags[kCoconutState] == 3) {
				variant = !flags[kExaminedGlue] || _random.getRandomBit();
				flags[kExaminedGlue] = 1;
			}
			break;
		case kBeltGun:
		case kBootGun:
			if (!_random.getRandomNumber(3)) {
				showChapter5Item(item, 7, 0);
				return;
			}
			variant = item == kBeltGun;
			break;
		default:
			variant = _random.getRandomBit();
		}
		showChapter5Item(item, item, variant);
		if (item == kGrenade && flags[kEvidence] && !flags[kExaminedEvidence]) {
			inventoryLine(5, 3);
			flags[kExaminedEvidence] = 1;
		}
	}
}

void RunawayEngine::combineChapter5(byte item) {
	const byte held = _held;
	const byte a = MIN(_held, item);
	const byte b = MAX(_held, item);
	_held = 0;
	byte *flags = _state.flags;
	if (_bank == 7) {
		if (a == kCans && b == kTiePin) {
			if (flags[kPiercedCans]) {
				inventoryLine(12, 1);
			} else {
				inventoryLine(12, 0);
				flags[kPiercedCans] = 1;
				playMovie("DATAVE00.000", 197, 6010);
			}
		} else if (a == kCans && b == kCord) {
			if (!flags[kPiercedCans]) {
				inventoryLine(13, 0);
			} else {
				inventoryLine(13, 1);
				removeItem(kCans);
				removeItem(kCord);
				showChapter5Item(kCommunicator, 13, 2);
				take(kCommunicator, 0);
			}
		} else if (a == kJuice && b == kBucket) {
			inventoryLine(11, 0);
			_inventory = false;
			walkTo(367, 542, 7);
			removeItem(kJuice);
			flags[kFullBucket] = 1;
			animate(12, 0, 19, 13);
			showChapter5Item(kBucket, 11, 1);
			animate(12, 24, 40, 13);
		} else if (a == kScarf && b == kIron) {
			if (!flags[kWindowOpen]) {
				speak(19000 + 10 * _random.getRandomBit());
				return;
			}
			inventoryLine(14, 0);
			_inventory = false;
			walkTo(931, 614, 1);
			animate(19, 0, 14, 20);
			animate(19, 18, 54, 20);
			flags[kMarkedScarf] = 1;
			showChapter5Item(kScarf, 14, 1);
			removeItem(kIron);
			animate(19, 14, 0, 20);
			inventoryLine(14, 2);
		} else if (held == kBucket) {
			inventoryLine(19, 0);
		} else if (held == kIron) {
			inventoryLine(18, 0);
		} else if (held == kCuffs) {
			speak(12000 + 10 * _random.getRandomNumber(3));
		} else if (held == kTiePin) {
			speak(10000 + 10 * _random.getRandomBit());
		} else if (held == kCord || held == kScarf) {
			speak(13000 + 10 * _random.getRandomNumber(2));
		} else {
			refuse();
		}
		return;
	}
	if (_bank != 5) {
		refuse();
		return;
	}

	// The coconut has four descriptions and four different inventory close-ups.
	byte &coconut = flags[kCoconutState];
	if (a == kCoconut && (b == kArmyMachete || b == kKnife)) {
		if (!coconut) {
			inventoryLine(10, 0);
			coconut = 1;
			showChapter5Item(kCoconut, 10, 1);
		} else if (coconut < 3) {
			inventoryLine(10, 2);
		} else {
			inventoryLine(50, 2);
		}
	} else if (a == kTrantonite && b == kCoconut) {
		if (!coconut) {
			inventoryLine(11, 0);
		} else {
			coconut = 2;
			removeItem(kTrantonite);
			showChapter5Item(kCoconut, 11, 1);
		}
	} else if (a == kCoconut && b == kGlue) {
		if (coconut == 2) {
			coconut = 3;
			showChapter5Item(kCoconut, 12, 2);
		} else {
			inventoryLine(12, coconut);
		}
	} else if (held == kGlue) {
		inventoryLine(13, _random.getRandomBit());
	} else if (held == kBeltGun || held == kBootGun) {
		inventoryLine(14, _random.getRandomBit());
	} else if (held == kArmyMachete || held == kKnife) {
		inventoryLine(50, _random.getRandomBit() * 2);
	} else if (held == kGrenade) {
		if (flags[kGrenadeUSB]) {
			inventoryLine(50, 3);
		} else {
			byte &tried = flags[kTriedCampGrenade];
			inventoryLine(16, tried < 2 ? tried++ : _random.getRandomBit());
		}
	} else {
		refuse();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
