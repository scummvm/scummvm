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

void RunawayEngine::startChapter2() {
	showChapterTitle(2);
	_state.items.push_back(kChips);
	_state.items.push_back(kFunnel);
	enter(kGabbo, Common::Point(), 0);
	gabboIntroduction();
}

uint32 RunawayEngine::chapter2Hint(int &image) {
	byte *flags = _state.flags;
	auto hint = [&](byte step, uint32 speech, int frame, bool immediate) {
		if (immediate || flags[kLastHint] == step)
			image = frame;
		flags[kLastHint] = step;
		return speech;
	};
	if (!flags[kEnteredBedroom])
		return hint(2, 295400, 0, true);
	if (!flags[kTriedHatch])
		return hint(3, 295410, 1, false);
	if (!hasItem(kBox) && !flags[kCasinoUnlocked])
		return hint(4, 295420, 2, true);
	if (!flags[kOfferedBox])
		return hint(5, 295430, 3, true);
	if (!hasItem(kMachete))
		return hint(6, 295440, -1, false);
	if (!flags[kGaveMint])
		return hint(7, 295450, 5, false);
	if (!flags[kBoardState])
		return hint(8, 295460, 6, false);
	if (!hasItem(kMarker) && !flags[kChuckState])
		return hint(9, 295470, 6, false);
	if (!flags[kSeenHollister])
		return hint(10, 295480, 4, false);
	if (flags[kBoardState] == 1)
		return hint(11, 2050500, 7, true);
	if (flags[kBoardState] == 2)
		return hint(12, flags[kLastHint] == 12 ? 295530 : 2050520, 10, true);
	if (!flags[kCutElastics])
		return hint(13, 295540, 11, false);
	if (!hasItem(kClips))
		return hint(14, 295550, 6, true);
	if (!flags[kMadeBraces])
		return hint(15, 2050020, -1, false);
	if (!flags[kCasinoUnlocked])
		return hint(16, 295560, 2, true);
	if (!flags[kCasinoHatch])
		return hint(16, 2001010, 12, true);
	if (!hasItem(kWeight))
		return hint(17, 295570, 12, false);
	if (!flags[kChuckState])
		return hint(18, flags[kLastHint] == 18 ? 295600 : 295580, 13, false);
	if (flags[kChuckState] == 1)
		return hint(19, flags[kLastHint] == 19 ? 295620 : 295610, 8, false);
	return hint(20, 295630, 14, false);
}

void RunawayEngine::radiatorAction(bool look) {
	const Flag flag = look ? kSeenRadiator : kTriedRadiator;
	if (!_state.flags[flag]) {
		speak(look ? 270000 : 271000);
		_state.flags[flag] = 1;
	} else if (look) {
		static const uint32 lines[] = {270000, 270020, 270030, 270040, 270050, 270060, 1004000};
		speak(lines[_random.getRandomNumber(ARRAYSIZE(lines) - 1)]);
	} else {
		const uint variant = _random.getRandomNumber(10);
		speak(271000 + 10 * (variant ? variant + 1 : 0));
	}
}

void RunawayEngine::combineChapter2(byte item) {
	auto pair = [&](Item a, Item b) {
		return (_held == a && item == b) || (_held == b && item == a);
	};
	if (pair(kCandles, kBowl)) {
		_held = 0;
		_state.flags[kBowlState] = 1;
		removeItem(kCandles);
		showItem(kBowl, 1006000 + 10 * _random.getRandomBit());
	} else if (pair(kVacuum, kTube)) {
		inventoryLine(28, 0);
		_held = 0;
		_state.flags[kVacuumState] = 1;
		removeItem(kTube);
		showItem(kVacuum, 228010);
	} else if (pair(kMarker, kPen)) {
		inventoryLine(45, 0);
	} else if (pair(kBowl, kForceps)) {
		speak(1011000 + 10 * _random.getRandomNumber(3));
	} else if (pair(kBoard, kPen)) {
		inventoryLine(34, 0);
	} else if (pair(kMints, kPill)) {
		inventoryLine(42, 0);
	} else if (pair(kPen, kPlans) || pair(kPen, kPhotocopy) || pair(kMarker, kPlans) || pair(kMarker, kPhotocopy)) {
		inventoryLine(35, 0);
	} else if (pair(kMarker, kBoard)) {
		if (_state.flags[kBoardState] == 1)
			writeBoard();
		else
			refuse();
	} else if (pair(kElastics, kClips)) {
		if (_state.flags[kMadeBraces]) {
			speak(226000);
		} else {
			_state.flags[kMadeBraces] = 1;
			_held = 0;
			showItem(kElastics, 1006000 + _random.getRandomNumber(1) * 10);
		}
	} else if (_held == kFunnel || item == kFunnel) {
		speak(244000);
	} else {
		refuse();
	}
}

void RunawayEngine::showItem(byte item, uint32 speech) {
	// DATAVB00 contains two consecutive 49-frame shots of each object.
	// The clips and elastics have separate shots after making the braces.
	uint first;
	switch (item) {
	case kFlower: first = 1; break;
	case kBox: first = 99; break;
	case kMachete: first = 197; break;
	case kElastics: first = _state.flags[kMadeBraces] ? 981 : 883; break;
	case kClips: first = _state.flags[kMadeBraces] ? 1177 : 1079; break;
	case kMints: first = _state.flags[kGaveMint] ? 393 : 295; break;
	case kBoard: first = _state.flags[kBoardState] == 3 ? 589 : _state.flags[kBoardState] == 2 ? 687 : 491; break;
	case kMarker: first = 785; break;
	case kWeight: first = 1275; break;
	case kPlans: playMovie("DATAVB00.000", 3363, speech, 93, 193); return;
	case kFlashlight: first = 1373; break;
	case kForceps: first = 1471; break;
	case kIronBar: first = 1569; break;
	case kHose: first = 1667; break;
	case kBowl: first = 1765 + 98 * _state.flags[kBowlState]; break;
	case kCandles: first = 2059; break;
	case kVacuum:
		if (!_state.flags[kVacuumState]) {
			playMovie("DATAVB00.000", 2157, speech, 100, 201);
			return;
		}
		first = _state.flags[kVacuumState] == 1 ? 2359 : 2457;
		break;
	case kTube: first = 2555; break;
	case kShackles: first = 2653; break;
	case kPen: playMovie("DATAVB00.000", 2751, speech, 60, 121); return;
	case kPhotocopy: first = 2873; break;
	case kChips: first = 2971; break;
	case kPill: first = 3069; break;
	case kFunnel: first = 3167; break;
	case kKey: first = 3265; break;
	default: return;
	}
	playMovie("DATAVB00.000", first, speech);
}

void RunawayEngine::examineChapter2(byte item) {
	byte *flags = _state.flags;
	switch (item) {
	case kFlower: showItem(item, 200000 + 10 * _random.getRandomNumber(2)); break;
	case kBox: showItem(item, _state.flags[kOfferedBox] ? 201010 : 201000); break;
	case kMachete:
		showItem(item, _demo ? 203100 : !_state.flags[kSeenRecreation] ? 203030 : _state.flags[kCasinoUnlocked] ? 203010 : 203000);
		break;
	case kMints: showItem(item, _state.flags[kGaveMint] ? 204030 : 204000 + 10 * _random.getRandomNumber(2)); break;
	case kBoard:
		showItem(item, _state.flags[kBoardState] == 1 ? 205000 : _state.flags[kBoardState] == 2 ? 205010 : 205040);
		break;
	case kMarker: showItem(item, 206000 + _random.getRandomBit() * 10); break;
	case kWeight: showItem(item, _state.flags[kChuckState] ? 209010 : 209000); break;
	case kPlans:
	case kFlashlight:
	case kCandles:
	case kTube:
	case kChips:
	case kKey:
		showItem(item, item == kKey ? 230000 + _random.getRandomNumber(2) * 10 : 200000 + 1000 * item + _random.getRandomNumber(2) * 10);
		break;
	case kPill:
		showItem(item, flags[kHospitalPhase] == kMedicated ? 223030 + 10 * flags[kKnowsPill] : 223000 + _random.getRandomNumber(2) * 10);
		break;
	case kKurganBody: showKurgan(-1); break;
	case kForceps: showItem(item, flags[kRiggedCable] ? 212020 : hasItem(kIronBar) ? 212010 : 212000); break;
	case kIronBar: showItem(item, flags[kPoolDrawer] ? 213010 : 213000); break;
	case kHose: showItem(item, 214000); break;
	case kBowl: showItem(item, 215000 + 10 * flags[kBowlState]); break;
	case kVacuum:
		showItem(item, 217000 + 20 * flags[kVacuumState] + (flags[kVacuumState] == 2 ? 0 : 10 * flags[kExaminedVacuum]));
		flags[kExaminedVacuum] ^= 1;
		break;
	case kShackles: showItem(item, 219000 + 10 * _random.getRandomBit()); break;
	case kPen:
		showItem(item, flags[kCopiedTattoo] ? 220020 : 220000 + 10 * flags[kExaminedPen]);
		flags[kExaminedPen] = 1;
		break;
	case kPhotocopy:
		showItem(item, flags[kCopiedTattoo] ? 221020 : 221010 - 10 * flags[kExaminedCopy]);
		flags[kExaminedCopy] = 1;
		break;
	case kClips: showItem(item, _state.flags[kMadeBraces] ? 208010 : 208000); break;
	case kElastics: showItem(item, _state.flags[kMadeBraces] ? 207020 : 207000 + 10 * _random.getRandomNumber(1)); break;
	case kFunnel: showItem(item, 229000 + 10 * _random.getRandomNumber(2)); break;
	default: break;
	}
}

void RunawayEngine::openCasino(uint row) {
	performAct(row);
	_state.flags[kCasinoUnlocked] = 1;
	_state.flags[kOfferedBox] = _state.flags[kOfferedBraces] = 1;
	removeItem(kBox);
	removeItem(kElastics);
	enter(kCorridor, Common::Point(798, 496), 5);
	take(kKey, lineId(0, _demo ? 90 : 99));
	animate(8);
	playCasinoSequence();
	if (_demo) {
		playMovie("DATAVZ04.000");
		enter(kEnd, Common::Point(), 0);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
