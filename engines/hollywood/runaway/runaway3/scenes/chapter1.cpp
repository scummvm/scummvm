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
	case kCryptExterior: enter(kCryptExterior); break;
	case kCrypt: enter(kCrypt); break;
	case kAngel: enter(kAngel); break;
	case kBasement: enter(kBasement, Common::Point(1011, 595), 7); break;
	case kUrnChamber: enter(kUrnChamber); break;
	case kGallery: enter(kGallery, Common::Point(590, 655), 4); break;
	case kChapel: enter(kChapel, Common::Point(368, 697), 7); break;
	case kWorkshop: enter(kWorkshop, Common::Point(761, 546), 3); break;
	case kCemeteryEntrance: enter(kCemeteryEntrance, Common::Point(681, 555), 7); break;
	case kCrack: enter(kCrack); break;
	default: enter(kGrave, boot == kGrave ? kDefaultEntry : kChapterOpening); break;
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

// Some actions have a fixed sequence of first replies, then weighted repeats.
uint RunawayEngine::chapter1Variant(Flag flag, uint count, uint repeat) {
	byte &next = _state.flags[flag];
	return next < count ? next++ : repeat;
}

void RunawayEngine::repeatLine(Flag flag, uint row, uint count, uint first) {
	byte &next = _state.flags[flag];
	say(row, first + (next < count ? next++ : _random.getRandomNumber(count - 1)));
}

RunawayEngine::Hint RunawayEngine::chapter1Hint() {
	const byte *flags = _state.flags;
	auto hint = [&](byte step, uint variant, int first, int repeat) {
		return Hint(194000 + variant * 10, repeatedHint(step) ? repeat : first);
	};
	auto alternate = [&](byte step, uint variant, int first, int second) {
		return Hint(194000 + variant * 10, alternateHint(step) ? second : first);
	};
	auto reply = [&](byte step, uint first, uint second, int frame) {
		return Hint(194000 + (alternateHint(step) ? second : first) * 10, frame);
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
		const int frame = repeatImage(27, 20, 24);
		return Hint(194400, frame < 0 ? 20 : frame);
	}
	if (!flags[kTranslatedManual])
		return hint(28, 41, -1, 25);
	if (!flags[kLuanneLeft])
		return Hint(194420, 17, 2050000);
	if (!flags[kTookGrinder])
		return flags[kGateOpen] ? alternate(31, 44, -1, 27) : alternate(30, 44, -1, 26);
	if (!flags[kTakenBasket])
		return hint(32, 45, 28, 28);
	if (!flags[kTookRibbon])
		return hint(33, 46, 29, 29);
	if (!hasItem(kLongGrinder))
		return Hint(194500, repeatImage(34, 30, 31));
	if (!flags[kAngelFell]) {
		const bool repeat = flags[kLastHint] == 35;
		return Hint(194510, alternateHint(35) ? 31 : 16, repeat ? 194520 : 0);
	}
	if (!hasItem(kBollard))
		return hint(36, 53, -1, -1);
	return alternate(37, 54, 32, 33);
}

// The same cable can be reached from three rooms.
uint RunawayEngine::cableCommand() const {
	const byte *flags = _state.flags;
	return !flags[kAskedCable] ? 0 : flags[kCableAction] < 2 ? 1 : flags[kCableAction] == 2 ? 0 : 2;
}

bool RunawayEngine::lookingForSwede() const {
	const byte *flags = _state.flags;
	return (flags[kAskedManual] || flags[kAskedManualOutside]) && !flags[kKnowsHolmgren];
}

bool RunawayEngine::canAskForDonation(byte spot, byte item) const {
	if (!_restoredContent || item != kBasket)
		return false;
	return ((_state.room == kCrypt || _state.room == kCryptExterior) && spot == 4) ||
			((_state.room == kWorkshop || _state.room == kCemeteryEntrance) && spot == 2);
}

void RunawayEngine::drawAgatha() {
	const bool outside = _state.room == kCryptExterior;
	const int chunk = outside ? 18 : 11;
	uint frame = _npcFrame;
	if (_animation == chunk)
		frame = _frame;
	else if (_animation == (outside ? 20 : 12)) {
		// Agatha leans in as Gina holds up the manual.
		if (outside)
			frame = _frame < 9 ? 112 : 156 + _frame - 9;
		else
			frame = 250 + MAX<int>(0, (int)_frame - 10);
	}
	drawAnimation(chunk, frame + (_speaking && _npc ? mouthFrame() : 0));
}

void RunawayEngine::advanceAgatha() {
	if (!_state.flags[kMetAgatha] || (_state.room == kCryptExterior) != (bool)_state.flags[kAgathaOutside])
		return;

	// Each search animation returns to one of two resting poses.
	if (_state.room == kCryptExterior) {
		switch (_npcFrame) {
		case 0: _npcFrame = _random.getRandomBit() ? 1 : (_random.getRandomBit() ? 26 : 46); break;
		case 24:
		case 44: _npcFrame = 0; break;
		case 49: _npcFrame = _random.getRandomBit() ? 50 : (_random.getRandomBit() ? 54 : 74); break;
		case 52:
		case 72:
		case 92: _npcFrame = 0; break;
		default: ++_npcFrame; break;
		}
	} else {
		switch (_npcFrame) {
		case 0: _npcFrame = _random.getRandomBit() ? 86 : 1; break;
		case 16: _npcFrame = _random.getRandomBit() ? 72 : 17; break;
		case 45:
		case 124:
			if (!_random.getRandomNumber(4))
				_npcFrame = _npcFrame == 45 ? 56 : 130;
			break;
		case 70: _npcFrame = 16; break;
		case 84:
		case 143: _npcFrame = 0; break;
		default: ++_npcFrame; break;
		}
	}
}

void RunawayEngine::turnAgatha(bool talking) {
	if (_state.room == kCryptExterior) {
		animate(18, talking ? 97 : 111, talking ? 111 : 97);
		_npcFrame = talking ? 112 : 0;
		return;
	}
	// The crypt has a different turn for each side of the sarcophagus.
	if (talking)
		_npcReverse = _npcFrame >= 16 && _npcFrame <= 70;
	const uint first = _npcReverse ? 220 : 145;
	animate(11, talking ? first : first + 28, talking ? first + 28 : first);
	_npcFrame = talking ? 174 : (_npcReverse ? 16 : 0);
}

uint RunawayEngine::manualQuestion() const {
	const byte *flags = _state.flags;
	if (!flags[kAskedManual] && !flags[kAskedManualOutside])
		return 16;
	if (!flags[kKnowsHolmgren])
		return 30;
	if (flags[kAgathaOutside])
		return flags[kAskedManual] ? 40 : 25;
	return flags[kDiscussedHolmgren] ? 30 : 25;
}

void RunawayEngine::askAboutManual(bool usingItem) {
	byte *flags = _state.flags;
	const bool outside = _state.room == kCryptExterior;
	if (flags[kTranslatedManual]) {
		speak(14000);
		return;
	}
	if (usingItem) {
		if (outside)
			walkTo(909, 1162, 1);
		else
			walkTo(477, 592, 7);
		turnAgatha(true);
		inventoryLine(92, manualQuestion());
	}
	const uint question = manualQuestion();
	if (!outside && flags[kDiscussedHolmgren]) {
		inventoryLine(93, 20, true);
		if (usingItem)
			turnAgatha(false);
		return;
	}
	if (question == 16) {
		const uint chunk = outside ? 20 : 12;
		animate(chunk, 0, 14);
		_animation = chunk;
		_frame = 14;
		inventoryLine(93, 16, true);
		inventoryLine(92, 17);
		inventoryLine(93, 17, true);
		animate(chunk, 14, 0);
		flags[outside ? kAskedManualOutside : kAskedManual] = 1;
	}
	if (question == 16 || question == 30)
		inventoryLine(93, 18, true);
	if (flags[kKnowsHolmgren]) {
		if (question == 16)
			inventoryLine(92, 25);
		inventoryLine(93, question == 40 ? 40 : 25, true);
		if (outside) {
			enter(kGrave, kTranslateManual);
			return;
		}
		flags[kDiscussedHolmgren] = 1;
	}
	if (!outside) {
		inventoryLine(93, 19, true);
		inventoryLine(93, 20, true);
	}
	if (usingItem)
		turnAgatha(false);
}

void RunawayEngine::sayGoodbyeToAgatha() {
	const uint variant = _random.getRandomBit();
	say(98, variant);
	say(99, variant, true);
}

void RunawayEngine::cableAction(Verb verb) {
	const byte *flags = _state.flags;
	if (verb == kLook) { // Inspect the cable.
		const bool seen = flags[_state.room == kCrypt ? kTakenTorch : kSeenMachine];
		const uint roll = _random.getRandomNumber(_state.room == kCryptExterior ? 69 : 99);
		const bool first = roll < (_state.room == kCryptExterior ? 40U : 60U);
		if (flags[kAgathaOutside])
			inventoryLine(25, first ? 3 : 4);
		else if (!flags[kAskedCable])
			inventoryLine(25, 0);
		else if (!seen || first)
			inventoryLine(25, 1);
		else if (_state.room == kBasement)
			say(5, roll < 80 ? 0 : 1);
		else
			inventoryLine(25, 2);
	} else if (_state.room == kCryptExterior && flags[kAskedCable] && flags[kOutsideCableAction]) {
		// Try the cable outside the crypt.
		if (!_random.getRandomNumber(2))
			inventoryLine(72, 1);
		else
			speak(13000 + _random.getRandomNumber(2) * 10);
	} else if (!flags[kAskedCable]) { // Try the cable before asking Agatha about it.
		inventoryLine(72, 0);
	} else if (_state.room == kCryptExterior) {
		inventoryLine(72, 2);
	} else if (flags[kCableAction] == 1) {
		speak(13000 + _random.getRandomNumber(2) * 10);
	} else {
		inventoryLine(72, flags[kCableAction] ? flags[kCableAction] : 1);
	}
}

void RunawayEngine::playChapter1Item(byte item, uint32 speech) {
	// Each object has a turntable shot with its own pause and end frames.
	struct Shot {
		uint16 first, pause, last;
	};
	static const Shot shots[] = {
		{0, 0, 0}, {1, 49, 98}, {440, 488, 537}, {684, 732, 781},
		{782, 878, 975}, {976, 1024, 1073}, {1074, 1170, 1267}, {1462, 1510, 1559},
		{1560, 1608, 1657}, {1658, 1706, 1755}, {1756, 1804, 1853}, {1854, 1902, 1951},
		{1952, 2000, 2049}, {2050, 2098, 2147}, {2148, 2248, 2349}, {2350, 2398, 2447},
		{2546, 2594, 2643}, {2840, 2887, 2935}, {2936, 2984, 3033}, {3034, 3082, 3131}
	};
	Shot shot = shots[item];
	const byte *flags = _state.flags;
	if (item == kUrn) {
		if (flags[kUrnState] == 1)
			shot = {99, 147, 196};
		else if (flags[kUrnState] == 2)
			shot = {197, 292, 341};
		else if (flags[kUrnState] == 3)
			shot = {342, 390, 439};
	} else if (item == kGlove && flags[kGloveState]) {
		shot = {538, 610, 683};
	} else if (item == kManual && flags[kTranslatedManual]) {
		shot = {1268, 1364, 1461};
	} else if (item == kWoodenBox && flags[kBoxState]) {
		shot = flags[kBoxState] == 1 ? Shot{2644, 2692, 2741} : Shot{2742, 2790, 2839};
	}
	playMovie("DATAVA00.000", shot.first, speech, shot.pause - shot.first, shot.last - shot.first);
}

void RunawayEngine::examineChapter1(byte item) {
	byte *flags = _state.flags;
	const uint roll = _random.getRandomNumber(99);
	uint row, variant = 0;
	switch (item) {
	case kSunglasses:
		row = 1;
		variant = _random.getRandomBit();
		break;
	case kCarKey:
		row = 2;
		variant = chapter1Variant(kCarKeyDescription, 1, roll < 40 ? 0 : roll < 60 ? 1 : 2);
		break;
	case kPhone:
		row = 3;
		variant = chapter1Variant(kPhoneDescription, 4, _random.getRandomNumber(3));
		break;
	case kOtherStrap:
	case kStrap:
		// The two straps share the last description.
		variant = roll < 40 ? 0 : roll < 80 ? 1 : 2;
		row = item == kOtherStrap || variant == 2 ? 4 : 5;
		break;
	case kProp:
		row = 6;
		variant = chapter1Variant(kPropDescription, 3, roll < 25 ? 0 : roll < 50 ? 1 : 2);
		break;
	case kTorch:
		row = 7;
		variant = flags[kKnowsHolmgren] ? (roll < 20 ? 0 : roll < 40 ? 1 : 2) : _random.getRandomBit();
		break;
	case kWoodenBox:
		if (!flags[kBoxState]) {
			inventoryLine(8, 0);
			playChapter1Item(kCryptKey, 108010);
			take(kCryptKey, 108020);
			flags[kBoxState] = 1;
			return;
		}
		row = 8;
		if (flags[kBoxState] == 1) {
			variant = 3 + chapter1Variant(kBoxDescription, 2, roll < 70 ? 0 : 1);
		} else {
			// The original increments the empty box counter instead, leaving two lines unheard.
			variant = 5;
			if (_restoredContent)
				variant += chapter1Variant(kBoxDescription, 3, roll < 40 ? 0 : roll < 70 ? 1 : 2);
		}
		break;
	case kCryptKey:
		row = 9;
		if (flags[kTriedLatticeKey]) {
			variant = !flags[kKeyDescription] || roll < 65;
			flags[kKeyDescription] = 1;
		}
		break;
	case kFile:
		row = 10;
		if (flags[kFiledStone] && (!flags[kFileDescription] || roll < 50)) {
			variant = 2;
			flags[kFileDescription] = 1;
		} else {
			variant = _random.getRandomBit();
		}
		break;
	case kManual:
		row = 11;
		variant = flags[kTranslatedManual] ? 3 : chapter1Variant(kManualDescription, 3, roll < 25 ? 0 : roll < 50 ? 1 : 2);
		break;
	case kGrinder:
		row = 12;
		variant = _random.getRandomBit();
		break;
	case kBasket:
		row = 13;
		variant = chapter1Variant(kBasketDescription, 2, _random.getRandomBit());
		break;
	case kBollard:
		row = 14;
		break;
	case kGlove:
		row = 15;
		variant = flags[kGloveState] ? _random.getRandomBit() : 2 + chapter1Variant(kGloveDescription, 2, _random.getRandomBit());
		break;
	case kUrn:
		row = 16;
		if (flags[kUrnState] == 1)
			variant = 1 + chapter1Variant(kUrnDescription, 2, roll < 40 ? 0 : 1);
		else if (flags[kUrnState] == 2)
			variant = 3;
		else if (flags[kUrnState] == 3)
			variant = !flags[kAgathaOutside] || roll < 25 ? 4 : roll < 60 ? 5 : 6;
		break;
	case kRibbon:
		row = 17;
		variant = chapter1Variant(kRibbonDescription, 4, roll < 15 ? 0 : roll < 30 ? 1 : roll < 65 ? 2 : 3);
		break;
	case kPhoto:
		row = 36;
		// In the original, looking at the prop also advances the photo's counter.
		variant = chapter1Variant(_restoredContent ? kPhotoDescription : kPropDescription, 1, _random.getRandomNumber(3));
		if (variant == 3 && flags[kAskedPhoto])
			variant = 4;
		break;
	case kLongGrinder:
		row = 61;
		break;
	default:
		return;
	}
	playChapter1Item(item, lineId(row, variant, true));
}

void RunawayEngine::combineChapter1(byte item) {
	const byte a = MIN(_held, item);
	const byte b = MAX(_held, item);
	// For most refusals, the order in which the items were selected matters.
	const bool container = item == kWoodenBox || item == kUrn;
	const byte other = container ? _held : item;
	const bool eitherContainer = container || _held == kWoodenBox || _held == kUrn;
	byte *flags = _state.flags;
	if (a == kUrn && b == kWoodenBox) {
		if (flags[kUrnState]) {
			speak(13000 + _random.getRandomNumber(2) * 10);
			return;
		}
		if (!flags[kBoxState]) {
			inventoryLine(18, 0);
			return;
		}
		inventoryLine(18, 1);
		speak(6010);
		flags[kUrnState] = 1;
		flags[kBoxState] = 2;
		flags[kBoxDescription] = 0;
		playChapter1Item(kWoodenBox, 118020);
	} else if (a == kUrn && b == kGlove) {
		if (flags[kUrnState] != 2) {
			speak(13000 + _random.getRandomNumber(2) * 10);
		} else if (flags[kGloveState]) {
			playChapter1Item(kGlove, 119000);
		} else {
			inventoryLine(19, 1);
			flags[kGloveState] = flags[kUrnState] = 1;
			playChapter1Item(kGlove, 6010);
		}
	} else if (_restoredContent && _held == kUrn && !flags[kUrnState] && item == kBasket) {
		inventoryLine(50, _random.getRandomNumber(3));
	} else if (a == kBasket && b == kGrinder) {
		inventoryLine(20, 0);
		if (!hasItem(kRibbon)) {
			if (hasItem(kStrap) && hasItem(kOtherStrap))
				inventoryLine(20, 2);
			else if (hasItem(kStrap) || hasItem(kOtherStrap))
				inventoryLine(20, 1);
			return;
		}
		playChapter1Item(kRibbon, 120030);
		inventoryLine(20, 4);
		_held = 0;
		removeItem(kBasket);
		removeItem(kGrinder);
		removeItem(kRibbon);
		take(kLongGrinder, 120050);
	} else if (a == kStrap && b == kOtherStrap) {
		inventoryLine(26, 0);
	} else if (a == kRibbon && (b == kStrap || b == kOtherStrap)) {
		inventoryLine(27, 0);
	} else if (eitherContainer && (other == kCryptKey || other == kCarKey)) {
		inventoryLine(30, 0);
	} else if (eitherContainer && other == kManual) {
		inventoryLine(31, 0);
	} else if (item == kTorch || (_held == kTorch && item == kWoodenBox)) {
		const uint roll = _random.getRandomNumber(99);
		if (roll < 70)
			inventoryLine(56, roll < 25 ? 0 : roll < 45 ? 1 : 2);
		else
			speak(13010 + _random.getRandomBit() * 10);
	} else if (container) {
		inventoryLine(32, _random.getRandomBit());
	} else if (item == kRibbon || item == kOtherStrap || (item == kStrap && _held != kLongGrinder)) {
		inventoryLine(28, _random.getRandomBit());
	} else if (item == kProp || item == kBollard) {
		const uint variant = _random.getRandomNumber(4);
		if (variant == 4) {
			speak(21000);
		} else {
			inventoryLine(53, variant);
			if (variant == 3 && flags[kVisitedWorkshop])
				inventoryLine(53, 4);
		}
	} else if (item == kFile) {
		inventoryLine(34, _random.getRandomBit());
	} else if ((item == kGrinder && _held != kLongGrinder) || (item == kLongGrinder && _held != kBasket)) {
		if (_random.getRandomBit())
			inventoryLine(57, 0);
		else
			speak(2000);
	} else {
		refuse();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
