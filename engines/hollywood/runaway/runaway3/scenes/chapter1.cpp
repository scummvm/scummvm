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

bool RunawayEngine::lookingForSwede() const {
	const byte *flags = _state.flags;
	return (flags[kAskedManual] || flags[kAskedManualOutside]) && !flags[kKnowsHolmgren];
}

void RunawayEngine::updateCemeteryCommands() {
	byte *flags = _state.flags;
	CemeteryCommands &actions = _cemeteryCommands;
	const SceneId room = _state.room;
	const bool crypt = room == kCrypt || room == kAngel || room == kBasement;
	if (_time - _commandTime < (crypt || room == kUrnChamber ? 4000u : 3000u))
		return;
	_commandTime = _time;
	if (crypt) {
		// In the original the cable action stops changing as soon as Gina learns its name.
		if (!flags[kAskedCable] || _restoredContent)
			flags[kCableAction] = (flags[kCableAction] + 1 + _random.getRandomNumber(2)) % 4;
	}
	switch (room) {
	case kCryptExterior:
		if (flags[kSeenAtlas])
			flags[kBallAction] = _random.getRandomBit();
		flags[kAtlasAction] = _random.getRandomNumber(2);
		flags[kMachineAction] = flags[kAgathaOutside] || _random.getRandomBit();
		flags[kOutsideCableAction] = flags[kAskedCable] && _random.getRandomNumber(2) != 0;
		break;
	case kCrypt:
		flags[kTombAction] ^= 1;
		break;
	case kAngel:
		flags[kStatueAction] ^= 1;
		break;
	case kBasement:
		if (!flags[kAngelFell] && flags[kRiggedAngel] && !flags[kRiggedStone])
			actions.angel = actions.angel == 2 ? 3 : 2;
		else if (!flags[kRiggedAngel] && flags[kRiggedStone])
			actions.angel = 1;
		else
			actions.angel = !actions.angel;
		if (actions.vase)
			actions.vase = 3 - actions.vase;
		actions.statue = (actions.statue + 1 + _random.getRandomNumber(2)) % 4;
		if (actions.triedBook)
			actions.book = (actions.book + 1 + _random.getRandomNumber(2)) % 4;
		break;
	case kUrnChamber:
		actions.painting = (actions.painting + 1 + _random.getRandomBit()) % 3;
		break;
	case kWorkshop:
		if (flags[kAskedCoffins])
			actions.coffins = _random.getRandomBit();
		break;
	case kGrave:
		// These verbs and the ones at the gate stay fixed under the pointer.
		if (_spot != 5)
			actions.slab = _random.getRandomBit();
		if (_spot != 6) {
			static const byte variants[] = {0, 0, 1, 2, 3};
			actions.graves = variants[_random.getRandomNumber(ARRAYSIZE(variants) - 1)];
		}
		break;
	case kCemeteryEntrance:
		if (_spot != 3 && flags[kTakenProp])
			actions.scaffold = _random.getRandomNumber(2);
		if (_spot != 6)
			actions.motorcycle = _random.getRandomBit();
		break;
	default:
		break;
	}
}

uint RunawayEngine::chapter1Label(byte spot) const {
	// Both exits return to the gallery, but their arrows face opposite ways.
	if (_state.room == kCrack && spot == 4)
		return 1;
	if (_state.room == kGallery && spot == 4 && !_state.flags[kSeenCrack] && !_state.flags[kVisitedWorkshop])
		return 3;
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

bool RunawayEngine::canAskForDonation(byte spot, byte item) const {
	if (!_restoredContent || item != kBasket)
		return false;
	return ((_state.room == kCrypt || _state.room == kCryptExterior) && spot == 4) ||
			((_state.room == kWorkshop || _state.room == kCemeteryEntrance) && spot == 2);
}

uint RunawayEngine::chapter1Command(byte spot, Verb verb) const {
	const byte *flags = _state.flags;
	const CemeteryCommands &actions = _cemeteryCommands;
	// The same cable can be reached from three rooms.
	const uint cable = !flags[kAskedCable] ? 0 : flags[kCableAction] < 2 ? 1 : flags[kCableAction] == 2 ? 0 : 2;
	switch (_state.room) {
	case kGallery:
		if (spot == 5 && verb == kUse && flags[kTookHearseStrap])
			return 9;
		if (spot == 4 && chapter1Label(spot) == 4 && verb == kLook)
			return 20;
		if (spot == 4 && chapter1Label(spot) == 3 && verb == kGo)
			return 21;
		break;
	case kChapel:
		if (verb == kUse) {
			if (spot == 8)
				return flags[kLatticeOpen] ? 22 : 32;
			if (spot == 10 && flags[kRangBell])
				return 31;
			if (spot == 11 && flags[kReadRegister])
				return flags[kKnowsHolmgren] ? 27 : 26;
			if (spot == 16)
				return 23 + flags[kTriedRose];
			if (spot == 18)
				return flags[kReadNotices] ? 30 : 28 + flags[kTriedNotices] % 2;
		} else if (spot == 17)
			return flags[kSeenPosterInChapel] ? 23 : 22;
		else if (spot == 18 && flags[kReadNotices])
			return 30;
		break;
	case kWorkshop:
		if (verb == kUse && spot == 9)
			return flags[kStoveLit] ? 22 : 21;
		if (verb == kUse && spot == 3)
			return flags[kGloveState] == 2 ? 20 : 25;
		if (spot == 11 && flags[kAskedCoffins])
			return verb == kLook ? 26 : 23 + actions.coffins;
		break;
	case kCemeteryEntrance:
		if (verb == kUse && spot == 3 && flags[kTakenProp])
			return 20 + actions.scaffold;
		if (verb == kUse && spot == 6)
			return 23 + actions.motorcycle;
		break;
	case kGrave:
		if (spot == 2 && verb == kGo)
			return flags[kSeenPath] ? 28 : 29;
		if (spot == 5 && verb == kUse)
			return actions.slab ? 20 : 27;
		if (spot == 6 && verb == kLook && lookingForSwede())
			return 21;
		if (spot == 6 && verb == kUse)
			return actions.graves ? 21 + actions.graves : 25;
		if ((spot == 7 || spot == 8) && verb != kLook)
			return verb == kUse ? 31 : 30;
		break;
	case kCryptExterior:
		if (verb == kUse && spot == 5 && flags[kSeenAtlas])
			return 20 + flags[kBallAction];
		if (verb == kUse && spot == 6)
			return 29;
		if (verb == kUse && spot == 7)
			return 22 + flags[kAtlasAction];
		if (spot == 11) {
			if (verb == kUse)
				return (flags[kAskedMachine] ? 30 : 25) + flags[kMachineAction];
			if (flags[kAskedMachine])
				return 34;
		}
		if (verb == kUse && spot == 13)
			return flags[kAskedCable] ? (flags[kOutsideCableAction] ? 32 : 33) : 28;
		break;
	case kCrypt:
		if (verb == kUse && spot == 11)
			return cable == 1 ? 12 : cable == 2 ? 14 : 13;
		break;
	case kAngel:
		if (verb == kUse && spot == 5)
			return 4;
		if (verb == kUse && (spot == 6 || spot == 7))
			return spot == 6 ? 30 + cable : 33 + flags[kStatueAction];
		break;
	case kBasement:
		if (verb == kUse) {
			static const byte angel[] = {35, 33, 36, 36};
			static const byte statue[] = {21, 21, 22, 23};
			static const byte book[] = {24, 25, 26, 24};
			switch (spot) {
			case 3: return 30 + cable;
			case 4: return flags[kAngelFell] ? (actions.angel ? 34 : 33) : angel[actions.angel];
			case 7: return actions.vase == 2 ? 20 : 19;
			case 8: return statue[actions.statue];
			case 9: return book[actions.book];
			default: return chapter1Label(spot);
			}
		}
		break;
	case kUrnChamber:
		if (verb == kUse && spot == 4)
			return actions.painting == 2 ? 21 : 20;
		break;
	default:
		break;
	}
	return spot;
}

Common::U32String RunawayEngine::chapter1ItemCommand(byte spot, byte item) const {
	if (canAskForDonation(spot, item))
		return _strings.caption(6, 0, kBasket, 20);

	// Many captions are templates shared by several targets or either of the two straps.
	const byte *flags = _state.flags;
	const bool strap = item == kStrap || item == kOtherStrap;
	const bool grinder = item == kGrinder || item == kLongGrinder;
	uint target = spot;
	uint action = item;
	switch (_state.room) {
	case kCemeteryPath:
		if (spot <= 4 || spot == 8) {
			target = 9;
			action = 20;
		} else if (spot == 6 && item != kManual) {
			action = 20;
		}
		break;
	case kCryptExterior:
		if (spot <= 3 || spot == 10) {
			target = 14;
			action = 20;
		} else if (strap && spot == 5 && flags[kAtlasPropped]) {
			target = 15;
			action = 20;
		} else if (item == kUrn && flags[kUrnState] == 3 && (spot == 7 || spot == 11 || spot == 13)) {
			const bool named = flags[kAgathaOutside] || flags[kAskedMachine];
			if (spot == 7)
				target = 16;
			else if (spot == 11)
				target = named ? 19 : 18;
			else
				target = named ? 20 : 17;
			action = 20;
		}
		break;
	case kCrypt:
		if (spot == 4 && item != kManual && item != kTorch)
			action = strap ? kStrap : grinder ? kGrinder : 20;
		if (spot == 8 || spot == 9) {
			if (item == kTorch)
				target = 8;
			else if (item == kProp || item == kBollard) {
				target = flags[kTombAction] ? 13 : 12;
				action = 20;
			}
		}
		break;
	case kAngel:
		if (spot == 2)
			action = 20;
		else if (spot == 3 && strap)
			action = kStrap;
		else if (item == kGrinder && spot >= 3 && spot <= 6)
			target = 3;
		else if (item == kLongGrinder && spot == 5)
			target = 4;
		break;
	case kBasement:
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
		break;
	case kUrnChamber:
		if (strap && (spot == 5 || spot == 8 || spot == 10)) {
			target = spot == 8 ? 5 : spot;
			action = kStrap;
		} else if (item == kRibbon && (spot == 8 || spot == 11)) {
			target = spot == 8 ? 5 : 10;
		} else if ((strap || item == kRibbon) && (spot == 7 || spot == 9)) {
			target = 7;
			action = kRibbon;
		} else if (grinder && (spot == 5 || spot == 11)) {
			action = kGrinder;
		}
		break;
	case kGallery:
		if ((spot == 3 && item == kCryptKey) || (spot == 5 && item == kCarKey))
			break;
		if (spot == 6) {
			if (item == kGlove && flags[kGloveState])
				target = 10;
			else if (item == kUrn && flags[kUrnState] == 2)
				target = 9;
			else if (item == kUrn)
				target = 15;
			else if (item == kGlove || item == kWoodenBox)
				break;
			else
				target = 11;
		} else if (spot == 7) {
			if (item == kCarKey || item == kPhoto || item == kSunglasses || item == kLongGrinder)
				break;
			target = 13;
		} else if (spot == 3) {
			target = 16;
		} else if (spot == 4 && flags[kRangBell] && !flags[kVisitedWorkshop] && !flags[kSeenCrack]) {
			target = 14;
		} else {
			target = 12;
		}
		action = 20;
		break;
	case kChapel:
		if (spot == 4 || spot == 5) {
			target = 19;
			action = 20;
		} else if (spot == 8 && item == kCryptKey) {
			target = 20;
		} else if (spot == 11 && item == kManual) {
			target = 20;
			if (flags[kReadRegister] && !flags[kKnowsHolmgren])
				action = 20;
		}
		break;
	case kWorkshop:
		if (spot == 2)
			target = 20;
		else if (spot == 3 && item == kUrn)
			target = flags[kGloveState] == 2 ? 16 : 15;
		else if (spot == 3 && item != kGlove)
			target = 18;
		else if (spot == 4 || spot == 7)
			target = 17;
		else if (spot == 9 && item != kGlove)
			target = 19;
		else if (spot == 10)
			target = 21;
		else
			break;
		action = 20;
		break;
	case kGrave:
		if (spot <= 3)
			target = item == kCryptKey ? 9 : 8;
		else if ((spot == 7 || spot == 8) && (item == kUrn || item == kTorch || item == kManual || item == kWoodenBox))
			target = 10;
		else
			break;
		action = 20;
		break;
	case kCemeteryEntrance:
		switch (spot) {
		case 1: target = 10; break;
		case 2: target = 8; break;
		case 3: target = 13; break;
		case 4:
		case 8: target = 9; break;
		case 5: target = item == kGlove && !flags[kGloveState] ? 18 : 11; break;
		case 7: target = item == kGlove && !flags[kGloveState] ? 16 : 12; break;
		default: return _strings.caption(3, roomNumber(_state.room), spot, item);
		}
		action = 20;
		break;
	case kCrack:
		if (spot == 2)
			action = 1;
		break;
	default:
		break;
	}
	return _strings.caption(3, roomNumber(_state.room), target, action);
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
