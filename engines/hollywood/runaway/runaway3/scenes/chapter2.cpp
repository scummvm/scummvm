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
	if ((_held == kMarker && item == kBoard) || (_held == kBoard && item == kMarker)) {
		if (_state.flags[kBoardState] == 1)
			writeBoard();
		else
			refuse();
	} else if ((_held == kElastics && item == kClips) || (_held == kClips && item == kElastics)) {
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
	case kPlans: first = 3363; break;
	case kFlashlight: first = 1373; break;
	case kCandles: first = 2059; break;
	case kTube: first = 2555; break;
	case kChips: first = 2971; break;
	case kPill: first = 3069; break;
	case kFunnel: first = 3167; break;
	case kKey: first = 3265; break;
	default: return;
	}
	playMovie("DATAVB00.000", first, speech);
}

void RunawayEngine::examineChapter2(byte item) {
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
	case kPill:
		showItem(item, 200000 + 1000 * item + _random.getRandomNumber(2) * 10);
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
	animate(8, 0, 47, 9);
	playCasinoSequence();
	if (_demo) {
		playMovie("DATAVZ04.000");
		enter(kEnd, Common::Point(), 0);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
