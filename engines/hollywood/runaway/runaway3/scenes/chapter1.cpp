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

void RunawayEngine::startChapter1(int boot) {
	if (!boot) {
		// The full game and the demo show the two logos in opposite order.
		playMovie("DATAVZ02.000");
		playMovie("DATAVZ01.000");
	}
	_state.flags[kStoveLit] = 1;
	_state.items.push_back(kSunglasses);
	_state.items.push_back(kCarKey);
	_state.items.push_back(kPhone);

	switch (boot) {
	case kCemeteryPath: enter(kCemeteryPath, Common::Point(340, 555), 4); break;
	case kCryptExterior: enterExterior(); break;
	case kCrypt: enterCrypt(); break;
	case kAngel: enter(kAngel, Common::Point(), 0); break;
	case kBasement: enter(kBasement, Common::Point(1011, 595), 7); break;
	case kUrnChamber: enterChamber(); break;
	case kGallery: enter(kGallery, Common::Point(590, 655), 4); break;
	case kChapel: enter(kChapel, Common::Point(368, 697), 7); break;
	case kWorkshop: enter(kWorkshop, Common::Point(761, 546), 3); break;
	case kCemeteryEntrance: enter(kCemeteryEntrance, Common::Point(681, 555), 7); break;
	case kCrack: enter(kCrack, Common::Point(), 0); break;
	default: enterGrave(boot != kGrave); break;
	}
}

int RunawayEngine::chooseTopic(Common::Array<Choice> &topics) {
	// A conversation consumes its options until the next visit.
	int selected = 0;
	if (topics.size() == 1)
		say(topics[0].row, topics[0].variant);
	else
		selected = choose(topics);
	if (selected < 0)
		return -1;
	const int variant = topics[selected].variant;
	topics.remove_at(selected);
	return variant;
}

void RunawayEngine::describeKilgore(bool painting) {
	// The statue and the painting depict the brothers in different uniforms.
	byte *flags = _state.flags;
	const bool repeat = flags[painting ? kSeenPainting : kSeenStatue];
	const bool other = flags[painting ? kSeenStatue : kSeenPainting];
	const bool history = painting && !repeat ? flags[kSeenBook] : flags[kHeardHistory];
	uint variant = history ? (flags[kHeardMurder] ? 5 : 4) : other ? 3 : 2;
	if (repeat) {
		const uint roll = _random.getRandomNumber(99);
		if (flags[kHeardMurder])
			variant = roll < 20 ? 5 : roll < 50 ? 6 : roll < 80 ? 7 : 8;
		else if (roll < 25)
			variant = 8;
	}
	say(painting ? 5 : 19, variant);
	flags[painting ? kSeenPainting : kSeenStatue] = 1;
}

void RunawayEngine::repeatLine(Flag flag, uint row, uint count, uint first) {
	byte &next = _state.flags[flag];
	say(row, first + (next < count ? next++ : _random.getRandomNumber(count - 1)));
}

uint32 RunawayEngine::chapter1Hint(int &image) {
	byte *flags = _state.flags;
	const byte previous = flags[kLastHint];
	auto hint = [&](byte step, uint variant, int first, int repeat) {
		flags[kLastHint] = step;
		image = previous == step ? repeat : first;
		return 194000 + variant * 10;
	};
	// Some steps alternate pictures or replies on successive visits.
	auto alternate = [&](byte step, uint variant, int first, int second) {
		flags[kHintImage] = previous == step ? flags[kHintImage] ^ 1 : 0;
		const int frame = flags[kHintImage] ? second : first;
		return hint(step, variant, frame, frame);
	};

	auto reply = [&](byte step, uint first, uint second, int frame) {
		flags[kHintImage] = previous == step ? flags[kHintImage] ^ 1 : 0;
		return hint(step, flags[kHintImage] ? second : first, frame, frame);
	};

	if (!flags[kVisitedBasement])
		return hint(1, 0, 0, 0);
	if (!flags[kMovedPainting])
		return alternate(2, 1, 1, 2);
	if (!flags[kMatLifted])
		return alternate(3, 2, 4, 3);
	if (!flags[kOpenedTrapdoor])
		return hint(4, 3, 5, 5);
	if (!flags[kTakenBox])
		return reply(5, 4, 5, 6);
	if (!flags[kBoxState])
		return hint(6, 6, -1, 7);
	if (!flags[kTriedLatticeKey])
		return reply(7, 10, 11, 8);
	if (!flags[kRangBell])
		return reply(8, 13, 12, -1);
	if (!flags[kTookFile])
		return hint(9, 14, 9, 10);
	if (!flags[kFiledStone])
		return hint(10, 15, 11, 11);
	if (!flags[kTookHearseStrap])
		return alternate(11, 16, -1, 12);
	if (!flags[kAtlasPropped]) {
		if (!flags[kTriedStrap])
			return hint(12, 20, -1, 13);
		if (!flags[kTakenProp])
			return alternate(13, 21, 13, 14);
		return hint(14, 21, 13, 13);
	}
	if (!flags[kRiggedStone])
		return alternate(flags[kRiggedAngel] ? 16 : 15, 22, 15, 11);
	if (!flags[kRiggedAngel])
		return alternate(16, 23, -1, 16);
	if (!flags[kGotManual])
		return hint(17, 24, 17, 17);
	if (!flags[kTakenTorch])
		return hint(18, 25, -1, 25);
	if (!flags[kReadRegister])
		return hint(19, 26, -1, 19);
	if (!flags[kTakenGlove])
		return hint(20, 30, -1, 5);
	if (!flags[kGloveState])
		return hint(21, 31, -1, flags[kUrnState] == 2 ? 20 : 9);
	if (flags[kGloveState] == 1)
		return alternate(22, 32, 21, -1);
	if (flags[kGloveState] == 2) {
		if (!flags[kTakenUrn])
			return hint(23, 33, -1, 22);
		if (flags[kBoxState] < 2)
			return alternate(24, 34, 7, 20);
		return alternate(25, 35, 23, 20);
	}
	if (!flags[kAgathaOutside]) {
		if (!flags[kAskedCable])
			return hint(26, 36, -1, -1);
		return alternate(27, 40, 20, 24);
	}
	if (!flags[kTranslatedManual])
		return hint(28, 41, -1, 25);
	if (!flags[kLuanneLeft])
		return hint(29, 42, 17, 17);
	if (!flags[kTookGrinder])
		return flags[kGateOpen] ? alternate(31, 44, -1, 27) : alternate(30, 44, -1, 26);
	if (!flags[kTakenBasket])
		return hint(32, 45, 28, 28);
	if (!flags[kTookRibbon])
		return hint(33, 46, 29, 29);
	if (!hasItem(kLongGrinder)) {
		if (previous != 34) {
			flags[kHintImage] = 1;
			return hint(34, 50, -1, -1);
		}
		return alternate(34, 50, 30, 31);
	}
	if (!flags[kAngelFell])
		return alternate(35, 51, 16, 31);
	if (!hasItem(kBollard))
		return hint(36, 53, -1, -1);
	return alternate(37, 54, 32, 33);
}

byte RunawayEngine::chapter1Spot(byte spot) const {
	const byte *flags = _state.flags;
	switch (_state.room) {
	case kGallery:
		if (spot == 3 && flags[kRangBell])
			return 4;
		if (spot == 8 && flags[kSearchedStorage])
			return 9;
		break;
	case kChapel:
		// The tilted mat, both trapdoor positions and the glove share a mask.
		if (!flags[kMatLifted]) {
			if (spot == 3 || spot == 5)
				return 0;
			if (spot == 4 || spot == 6 || (spot >= 19 && spot <= 21))
				return 2;
		} else {
			if (spot == 2)
				return 0;
			if (spot == 21)
				return 3;
			if (spot == 19 || spot == 20)
				return flags[kTrapdoorOpen] ? 5 : 4;
			if (spot == 4 && flags[kTrapdoorOpen])
				return 0;
			if (spot == 5 && !flags[kTrapdoorOpen])
				return 3;
			if (spot == 6 && (!flags[kTrapdoorOpen] || flags[kTakenGlove]))
				return flags[kTrapdoorOpen] ? 0 : 4;
		}
		if (spot == 7 && flags[kTakenBox])
			return 0;
		if (!flags[kLatticeOpen]) {
			if (spot == 9 || spot == 10 || spot == 22)
				return 8;
			if (spot == 23 || spot == 24)
				return spot == 24 ? 13 : 0;
		} else {
			if (spot == 22 || (spot == 9 && flags[kTakenBasket]))
				return 0;
			if (spot == 23 || spot == 24)
				return 8;
		}
		break;
	case kWorkshop:
		if (spot == 2 && flags[kLuanneLeft])
			return 0;
		if (spot == 5 || spot == 6 || spot == 7)
			return !flags[kGateOpen] ? 5 : spot == 5 ? 6 : 7;
		if (spot == 11 || spot == 12)
			return (spot == 12) == (bool)flags[kLuanneLeft] ? 11 : 0;
		break;
	case kCemeteryEntrance:
		if (flags[kLuanneLeft] && (spot == 2 || spot == 6))
			return 0;
		break;
	case kGrave:
		if (spot == 7)
			return flags[kRavenFrame] >= 55 && flags[kRavenFrame] <= 118 ? 7 : 6;
		if (spot == 8 || spot == 9) {
			if (flags[kRavenFrame] >= 130 && flags[kRavenFrame] <= 176)
				return 8;
			return spot == 9 ? 5 : 0;
		}
		break;
	case kCemeteryPath:
		if (spot == 6 && !flags[kKnowsHolmgren])
			return 0;
		break;
	case kCryptExterior:
		if (spot == 4 && !flags[kAgathaOutside])
			return 3;
		if (spot == 18)
			return flags[kAgathaOutside] ? 4 : 0;
		if (spot == 8 && !flags[kAtlasPropped])
			return 7;
		if (spot == 14)
			return flags[kAtlasPropped] ? 0 : 5;
		if (spot == 15)
			return flags[kAtlasPropped] ? 7 : 6;
		if (spot == 16 || spot == 17)
			return 7;
		if (spot == 6 && flags[kAtlasPropped])
			return 5;
		break;
	case kCrypt:
		if (flags[kMetAgatha] && !flags[kAgathaOutside]) {
			if (spot == 12 || spot == 13)
				return 4;
			if (spot == 7)
				return 0;
		} else {
			if (spot == 4)
				return 0;
			if (spot == 12 || spot == 13)
				return spot == 12 ? 7 : 8;
		}
		break;
	case kAngel:
		if (spot == 7)
			return flags[kAngelFell] ? 7 : 3;
		if (spot == 8 || spot == 9)
			return flags[kAngelFell] ? 7 : spot == 8 ? 2 : 5;
		if (flags[kAngelFell] && spot >= 3 && spot <= 5)
			return 2;
		break;
	case kBasement:
		if (spot == 19 || spot == 20)
			return !flags[kRiggedAngel] ? (spot == 19 ? 10 : 17) : flags[kRiggedStone] ? 0 : 12;
		if (spot == 12 && (!flags[kRiggedAngel] || flags[kRiggedStone]))
			return 0;
		if (spot == 13 && !(flags[kRiggedAngel] && flags[kRiggedStone]))
			return 0;
		break;
	case kUrnChamber:
		// The painting, the straps and the urn overlap on the same mask.
		if (spot == 2 || spot == 14) {
			if (!flags[kTakenUrn])
				return 2;
			return spot == 14 && flags[kRiggedStone] && !flags[kRiggedAngel] ? 10 : 0;
		}
		if (!flags[kMovedPainting]) {
			if (spot == 1 || spot == 7 || spot == 9)
				return spot;
			if (spot == 3 || spot == 5 || spot == 8 || spot == 12 || spot == 15 || spot == 16)
				return 3;
			return 0;
		}
		if (spot == 3)
			return 0;
		if (spot == 4)
			return 4;
		if (flags[kRiggedStone] && !flags[kRiggedAngel] && (spot == 10 || spot == 12 || spot == 13))
			return 10;
		if (flags[kRiggedStone] && flags[kRiggedAngel] && !flags[kAngelFell] && (spot == 11 || spot >= 15))
			return 11;
		if (spot == 5 || spot == 6 || spot == 12 || spot == 15 || (spot == 8 && flags[kAngelFell]))
			return flags[kAngelFell] ? 6 : 5;
		if (spot >= 10)
			return 0;
		break;
	default:
		break;
	}
	return spot;
}

uint RunawayEngine::chapter1Label(byte spot) const {
	// Both exits return to the gallery, but their arrows face opposite ways.
	if (_state.room == kCrack && spot == 4)
		return 1;
	if (_state.room == kChapel) {
		if (spot == 7 && !_state.flags[kSeenBox])
			return 19;
		if (spot == 11 && _state.flags[kReadRegister])
			return 21;
		if (spot == 13 && _state.flags[kSeenMailbox])
			return 20;
	}
	if (_state.room == kWorkshop && _state.flags[kAskedCoffins]) {
		if (spot == 8)
			return 21;
		if (spot == 11)
			return 20;
	}
	if (_state.room == kBasement) {
		if (spot >= 16 && spot <= 18)
			return 10;
		if (spot == 15)
			return 11;
	}
	if (_state.flags[kAskedMachine] && _state.room == kCryptExterior && spot == 11)
		return 21;
	if (_state.flags[kAskedCable]) {
		if (_state.room == kCryptExterior && spot == 13)
			return 20;
		if (_state.room == kCrypt && spot == 11)
			return 12;
		if (_state.room == kAngel && spot == 6)
			return 10;
		if (_state.room == kBasement && spot == 3)
			return 30;
	}
	return spot;
}

void RunawayEngine::examineChapter1(byte item) {
	// Each object has a turntable shot with its own pause and end frames.
	struct Shot {
		uint16 first, pause, last;
		byte row;
	};
	static const Shot shots[] = {
		{0, 0, 0, 0}, {1, 49, 98, 16}, {440, 488, 537, 15}, {684, 732, 781, 7},
		{782, 878, 975, 13}, {976, 1024, 1073, 9}, {1074, 1170, 1267, 11}, {1462, 1510, 1559, 12},
		{1560, 1608, 1657, 17}, {1658, 1706, 1755, 25}, {1756, 1804, 1853, 10}, {1854, 1902, 1951, 14},
		{1952, 2000, 2049, 4}, {2050, 2098, 2147, 5}, {2148, 2248, 2349, 6}, {2350, 2398, 2447, 3},
		{2546, 2594, 2643, 8}, {2840, 2887, 2935, 2}, {2936, 2984, 3033, 36}, {3034, 3082, 3131, 1}
	};
	Shot shot = shots[item];
	byte *flags = _state.flags;
	uint variant = 0;
	switch (item) {
	case kUrn:
		if (flags[kUrnState] == 1) {
			shot = {99, 147, 196, 16};
			variant = 1;
		} else if (flags[kUrnState] == 2) {
			shot = {197, 292, 341, 16};
			variant = 3;
		} else if (flags[kUrnState] == 3) {
			shot = {342, 390, 439, 16};
			variant = 4;
		}
		break;
	case kGlove:
		if (flags[kGloveState])
			shot = {538, 610, 683, 15};
		else
			variant = 2;
		break;
	case kManual:
		if (flags[kTranslatedManual]) {
			shot = {1268, 1364, 1461, 11};
			variant = 3;
		}
		break;
	case kWoodenBox:
		if (!flags[kBoxState]) {
			inventoryLine(8, 0);
			flags[kBoxState] = 1;
			take(kCryptKey, 108010);
			inventoryLine(8, 2);
			return;
		}
		shot = flags[kBoxState] == 1 ? Shot{2644, 2692, 2741, 8} : Shot{2742, 2790, 2839, 8};
		variant = flags[kBoxState] == 1 ? 3 : 5;
		break;
	case kPhone:
	case kRibbon: {
		byte &next = flags[item == kPhone ? kPhoneDescription : kRibbonDescription];
		variant = next;
		next = (next + 1) % 4;
		break;
	}
	case kCarKey:
		variant = flags[kCarKeyDescription] ? 1 + _random.getRandomBit() : 0;
		flags[kCarKeyDescription] = 1;
		break;
	case kSunglasses:
	case kTorch:
	case kFile:
	case kOtherStrap:
	case kBasket:
	case kGrinder:
		variant = _random.getRandomBit();
		break;
	default:
		break;
	}
	playMovie("DATAVA00.000", shot.first, 100000 + shot.row * 1000 + variant * 10, shot.pause - shot.first, shot.last - shot.first);
}

void RunawayEngine::combineChapter1(byte item) {
	const byte a = MIN(_held, item);
	const byte b = MAX(_held, item);
	byte *flags = _state.flags;
	if (a == kUrn && b == kWoodenBox && !flags[kUrnState]) {
		if (!flags[kBoxState]) {
			inventoryLine(18, 0);
			return;
		}
		inventoryLine(18, 1);
		flags[kUrnState] = 1;
		flags[kBoxState] = 2;
		inventoryLine(18, 2);
	} else if (a == kUrn && b == kGlove && flags[kUrnState] == 2) {
		if (flags[kGloveState]) {
			inventoryLine(19, 0);
		} else {
			flags[kGloveState] = 1;
			flags[kUrnState] = 1;
			speak(6010);
		}
	} else if (a == kBasket && b == kGrinder) {
		inventoryLine(20, 0);
		if (!hasItem(kRibbon)) {
			inventoryLine(20, hasItem(kStrap) || hasItem(kOtherStrap) ? 1 : 2);
			return;
		}
		inventoryLine(20, 3);
		inventoryLine(20, 4);
		removeItem(kBasket);
		removeItem(kGrinder);
		removeItem(kRibbon);
		take(kLongGrinder, 120050);
	} else if (a == kStrap && b == kOtherStrap) {
		inventoryLine(26, 0);
	} else if (a == kRibbon && (b == kStrap || b == kOtherStrap)) {
		inventoryLine(27, 0);
	} else {
		refuse();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
