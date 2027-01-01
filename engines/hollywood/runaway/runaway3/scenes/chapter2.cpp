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
	enter(kGabbo, kChapterOpening);
}

bool RunawayEngine::hasTakenMarker() const {
	return hasItem(kMarker) || _state.flags[kChuckState] == 2;
}

RunawayEngine::Hint RunawayEngine::demoHint() const {
	// The demo includes the voices but no illustrations. Both parts of
	// the braces are in the bedroom and either gift can come first.
	const byte *flags = _state.flags;
	if (!flags[kBedroomState])
		return Hint(295400);
	if (!flags[kTriedHatch])
		return Hint(295410);
	if (!hasItem(kBox) || flags[kMarceloState] == kOffendedMarcelo)
		return Hint(295420);
	if (!flags[kOfferedBox])
		return Hint(295430);
	if (!hasItem(kMachete))
		return Hint(295440);
	if (!flags[kCutElastics])
		return Hint(295540);
	if (!hasItem(kClips))
		return Hint(295550);
	if (!flags[kMadeBraces])
		return Hint(2050020);
	return Hint(295560);
}

RunawayEngine::Hint RunawayEngine::chapter2Hint() {
	byte *flags = _state.flags;
	byte &image = flags[kHintImage];
	auto hint = [&](byte step, uint32 speech, int first, int repeat) {
		return Hint(speech, repeatedHint(step) ? repeat : first);
	};
	if (!flags[kBedroomState])
		return hint(2, 295400, 0, 0);
	if (!flags[kTriedHatch])
		return hint(3, 295410, -1, 1);
	if (!hasItem(kBox) && !flags[kCasinoUnlocked])
		return hint(4, 295420, 2, 2);
	if (!flags[kOfferedBox])
		return Hint(295430, alternateHint(5) ? 2 : 3, 2050000);
	if (!hasItem(kMachete))
		return hint(6, 295440, -1, -1);
	if (!flags[kGaveMint])
		return Hint(295450, repeatImage(7, 4, 5));
	if (!flags[kBoardState])
		return hint(8, 295460, -1, 6);
	if (!hasTakenMarker())
		return hint(9, 295470, -1, 6);
	if (!flags[kSeenHollister])
		return hint(10, 295480, -1, 4);
	if (flags[kBoardState] == 1)
		return Hint(2050500, repeatedHint(11) ? 8 : 7, 2050510);
	if (flags[kBoardState] == 2) {
		image = repeatedHint(12) ? MIN<int>(2, image + 1) : 0;
		return Hint(image == 2 ? 295530 : 2050520, image ? 10 : 9);
	}
	if (!flags[kCutElastics])
		return hint(13, 295540, -1, 11);
	if (!hasItem(kClips))
		return hint(14, 295550, 6, 6);
	if (!flags[kMadeBraces])
		return hint(15, 2050020, -1, -1);
	if (!flags[kCasinoUnlocked])
		return hint(16, 295560, 2, 2);
	if (!flags[kCasinoHatch])
		return Hint(2001010, 12);
	if (!hasItem(kWeight))
		return hint(17, 295570, -1, 12);
	if (!flags[kChuckState]) {
		// Chuck's three clues play in order, then at random.
		const bool repeat = repeatedHint(18);
		const bool random = repeat && image == 2;
		image = repeat ? MIN<int>(2, image + 1) : 0;
		const byte reply = random ? _random.getRandomNumber(2) : image;
		return reply == 2 ? Hint(295600) : Hint(295580, reply ? 13 : 0);
	}
	if (flags[kChuckState] == 1)
		return alternateHint(19) ? Hint(295610, 14) : Hint(295620, 8);
	return hint(20, 295630, -1, 15);
}

void RunawayEngine::radiatorAction(bool look) {
	const bool repaired = _state.flags[kChuckState] != 0;
	byte &seen = _state.flags[repaired ? kSeenRepairedRadiator : kSeenRadiator];
	byte &tried = _state.flags[repaired ? kTriedRepairedRadiator : kTriedRadiator];
	if (look) { // Inspect the radiator before or after repairs.
		const uint roll = _random.getRandomNumber(99);
		if (!seen || roll < 20)
			inventoryLine(70, repaired);
		else if (roll < 85)
			inventoryLine(70, roll < 35 ? 2 : roll < 45 ? 3 : roll < 55 ? 4 : roll < 70 ? 5 : 6);
		else if (roll < 90)
			speak(1004000);
		else
			speak(1005000 + 10 * _random.getRandomNumber(2));
		seen = 1;
	} else { // Try to damage, switch off or take the radiator.
		inventoryLine(71, tried && _radiatorAction ? _radiatorAction + 1 : (uint)repaired);
		tried = 1;
	}
}

void RunawayEngine::refuseWeapon() {
	inventoryLine(74, 0);
	if (!_state.flags[kTriedWeapon] || !_random.getRandomNumber(3))
		inventoryLine(74, 1);
	_state.flags[kTriedWeapon] = 1;
}

void RunawayEngine::refuseVacuum() {
	inventoryLine(76, 0);
	if (!_state.flags[kOfferedVacuum] || !_random.getRandomNumber(3)) {
		if (_state.room != kOffice)
			walkInView(_state.position, 4);
		inventoryLine(76, 1);
	}
	_state.flags[kOfferedVacuum] = 1;
}

// Inventory caption templates shared by the two hospital visits. The
// order of the objects determines both the verb and Brian's reply.
enum HospitalVerb {
	kUsePair = 0,
	kIlluminate = 31,
	kTieWithTube = 32,
	kTieUsingTube = 33,
	kHandcuff = 34,
	kTieToTool = 35,
	kTieTool = 36,
	kVacuumUp = 37,
	kPutInBowl = 38,
	kFillBowl = 39,
	kStab = 40
};

static HospitalVerb hospitalVerb(byte held, byte item) {
	if (held == kFlower || held == kBox)
		return kUsePair;
	if (held == kFlashlight)
		return kIlluminate;
	if (held == kBowl)
		return item == kForceps || item == kCandles ? kUsePair : kFillBowl;
	if (item == kBowl && held != kForceps && held != kCandles && held != kVacuum)
		return kPutInBowl;
	if (held == kMachete && item != kFunnel)
		return kStab;
	if (held == kHose && (item == kForceps || item == kIronBar || item == kVacuum))
		return kTieToTool;
	if (item == kHose && (held == kForceps || held == kIronBar || held == kVacuum))
		return kTieTool;
	if (held == kShackles && item != kTube)
		return kHandcuff;
	if (held == kTube && item != kFunnel && item != kVacuum)
		return item == kForceps || item == kIronBar ? kTieToTool : kTieWithTube;
	if (item == kTube && held != kFunnel && held != kVacuum)
		return held == kForceps || held == kIronBar ? kTieTool : kTieUsingTube;
	if (held == kVacuum && item != kTube && item != kFunnel)
		return kVacuumUp;
	return kUsePair;
}

Common::U32String RunawayEngine::hospitalInventoryCommand(byte item) const {
	const HospitalVerb verb = hospitalVerb(_held, item);
	if (verb != kUsePair)
		return _strings.caption(6, 0, verb, 30);
	if (_held == kFlower || _held == kBox || _held == kKurganBody)
		return _strings.caption(6, 0, 30, 30);
	return _strings.caption(6, 0, _held, item);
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
		speak(1012010);
	} else if (pair(kMarker, kBoard)) {
		if (_state.flags[kBoardState] == 1) {
			speak(1005000 + 10 * _random.getRandomNumber(2));
			enter(kBlackboard);
		} else {
			speak(1014000 + 10 * _random.getRandomBit());
		}
	} else if (pair(kElastics, kClips)) {
		if (_state.flags[kMadeBraces]) {
			speak(226000);
		} else {
			if (useFullHospitalActions())
				speak(1005000 + 10 * _random.getRandomNumber(2));
			_state.flags[kMadeBraces] = 1;
			_held = 0;
			showItem(kElastics, 1006000 + _random.getRandomNumber(1) * 10);
		}
	} else if (useFullHospitalActions() && _held == kFlower) {
		// The imaginary objects only have special replies when selected first.
		byte &tried = _state.flags[kTriedFlower];
		if (tried < 2)
			++tried;
		inventoryLine(32, 0);
		if (tried == 2 && !_random.getRandomNumber(3))
			inventoryLine(32, 1);
	} else if (useFullHospitalActions() && _held == kBox) {
		inventoryLine(33, 0);
	} else {
		switch (useFullHospitalActions() ? hospitalVerb(_held, item) : kUsePair) {
		case kIlluminate:
			inventoryLine(35, 0);
			break;
		case kTieWithTube:
		case kTieUsingTube:
			speak(1010000 + 10 * _random.getRandomBit());
			break;
		case kHandcuff:
			speak(1012000 + 10 * _random.getRandomNumber(3));
			break;
		case kTieToTool:
		case kTieTool:
			inventoryLine(39, 0);
			if (_held == kTube || item == kTube)
				inventoryLine(40, 0);
			else
				inventoryLine(39, 1);
			break;
		case kVacuumUp:
			speak(1012030);
			break;
		case kPutInBowl:
		case kFillBowl:
			speak(1012020);
			break;
		case kStab:
			speak(1013020);
			break;
		case kUsePair:
			if (_held == kKurganBody)
				inventoryLine(88, 1 + _random.getRandomBit());
			else if (_held == kFunnel || item == kFunnel)
				inventoryLine(!useFullHospitalActions() || _random.getRandomBit() ? 44 : 79, 0);
			else
				refuse();
			break;
		}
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
	const uint roll = _random.getRandomNumber(99);
	switch (item) {
	case kFlower:
		if (flags[kHospitalPhase])
			showItem(item, 200000 + 10 * (roll < 60 ? roll / 20 : 3));
		else
			showItem(item, roll < 40 ? 200000 : roll < 70 ? 200010 : 200020);
		break;
	case kBox:
		if (!flags[kOfferedBox]) {
			showItem(item, 201000);
		} else {
			showItem(item, flags[kExaminedImaginaryBox] && roll < 30 ? 201000 : 201010);
			flags[kExaminedImaginaryBox] = 1;
		}
		break;
	case kMachete:
		if (_demo)
			showItem(item, 203100);
		else if (!flags[kRecreationState])
			showItem(item, 203030);
		else if (!flags[kCasinoUnlocked])
			showItem(item, 203000);
		else {
			showItem(item, flags[kExaminedMachete] && !flags[kAskedMickey] && roll < 50 ? 203000 : 203010);
			flags[kExaminedMachete] = 1;
		}
		break;
	case kMints:
		if (flags[kGaveMint])
			showItem(item, roll < 20 ? 204010 : roll < 70 ? 204020 : 204030);
		else
			showItem(item, roll < 30 ? 204000 : roll < 50 ? 204010 : 204020);
		break;
	case kBoard: {
		byte &seen = flags[kExaminedBoard];
		if (flags[kBoardState] == 1) {
			showItem(item, 205000);
		} else if (flags[kBoardState] == 2) {
			showItem(item, seen < 2 || (seen == 3 && roll < 50) ? 205010 : 205020);
			if (seen < 3)
				++seen;
		} else {
			// Brian reads Mr Nice's board after the switch. The fourth reply
			// has a punchline after the close-up the first time through.
			showItem(item, 205030 + 10 * (seen < 4 ? seen : roll / 25));
			if (seen == 3)
				inventoryLine(5, 7);
			if (seen < 4)
				++seen;
		}
		break;
	}
	case kMarker:
		showItem(item, roll < 33 ? 206000 : flags[kChuckState] < 2 || roll < 66 ? 206010 : 206020);
		break;
	case kWeight:
		if (!flags[kChuckState]) {
			showItem(item, 209000);
		} else {
			showItem(item, !flags[kExaminedWeight] ? 209010 : roll < 40 ? 209000 : roll < 70 ? 209010 : 209020);
			flags[kExaminedWeight] = 1;
		}
		break;
	case kTube:
		showItem(item, !flags[kExaminedTube] || roll < 25 ? 218000 : roll < 75 ? 218010 : 218020);
		flags[kExaminedTube] = 1;
		break;
	case kPlans:
	case kFlashlight:
	case kCandles:
	case kChips:
		showItem(item, 200000 + 1000 * item + _random.getRandomNumber(2) * 10);
		break;
	case kKey:
		showItem(item, roll < 30 ? 230000 : roll < 70 ? 230010 : 230020);
		break;
	case kPill:
		if (flags[kHospitalPhase] == kMedicated)
			showItem(item, 223030 + 10 * flags[kKnowsPill]);
		else
			showItem(item, roll < 20 ? 223000 : roll < 60 ? 223010 : 223020);
		break;
	case kKurganBody: showKurgan(-1); break;
	case kForceps:
		if (!hasItem(kIronBar)) {
			showItem(item, 212000);
		} else if (!flags[kRiggedCable]) {
			showItem(item, !flags[kExaminedForceps] || roll < 60 ? 212010 : 212000);
			flags[kExaminedForceps] = 1;
		} else {
			// The first look after testing the cable plays an extra close-up.
			if (flags[kExaminedForceps] != 2) {
				showItem(item, 212020);
				flags[kExaminedForceps] = 2;
			}
			showItem(item, roll < 60 ? 212020 : roll < 85 ? 212010 : 212000);
		}
		break;
	case kIronBar:
		if (!flags[kPoolDrawer]) {
			showItem(item, 213000);
		} else {
			showItem(item, !flags[kExaminedIronBar] || roll < 60 ? 213010 : 213000);
			flags[kExaminedIronBar] = 1;
		}
		break;
	case kHose: showItem(item, 214000); break;
	case kBowl: showItem(item, 215000 + 10 * flags[kBowlState]); break;
	case kVacuum: {
		byte &seen = flags[kExaminedVacuum];
		if (!flags[kVacuumState]) {
			showItem(item, 217000 + 10 * (seen < 2 ? seen : roll >= 50));
			if (seen < 2)
				++seen;
		} else if (flags[kVacuumState] == 1) {
			showItem(item, roll < 50 ? 217020 : 217030);
		} else {
			// The original tests the first-look flag backwards for the coffee.
			showItem(item, (_restoredContent && seen != 3) || roll < 50 ? 217040 : roll < 75 ? 217000 : 217010);
			seen = 3;
		}
		break;
	}
	case kShackles: showItem(item, 219000 + 10 * _random.getRandomBit()); break;
	case kPen:
		if (!flags[kCopiedTattoo]) {
			showItem(item, flags[kExaminedPen] ? 220010 : 220000);
			flags[kExaminedPen] = 1;
		} else {
			showItem(item, flags[kExaminedPen] != 2 || roll < 60 ? 220020 : 220000);
			flags[kExaminedPen] = 2;
		}
		break;
	case kPhotocopy: {
		byte &seen = flags[kExaminedCopy];
		if (!flags[kCopiedTattoo]) {
			// The released game never advances past the second description.
			showItem(item, !seen || (_restoredContent && seen == 2 && roll >= 50) ? 221010 : 221000);
			if (seen < 2)
				++seen;
		} else {
			showItem(item, seen != 3 || roll < 50 ? 221020 : roll < 75 ? 221000 : 221010);
			seen = 3;
		}
		break;
	}
	case kClips:
		if (_demo && _restoredContent && roll < 33)
			showItem(item, 208020);
		else if (_demo)
			showItem(item, flags[kMadeBraces] ? 208010 : 208000);
		else if (!flags[kMadeBraces])
			showItem(item, roll < 50 ? 208000 : 208020);
		else
			showItem(item, roll < 33 ? 208000 : roll < 66 ? 208010 : 208020);
		break;
	case kElastics: showItem(item, flags[kMadeBraces] ? 207020 : 207000 + 10 * _random.getRandomBit()); break;
	case kFunnel: showItem(item, 229000 + 10 * _random.getRandomNumber(2)); break;
	default: break;
	}
}

void RunawayEngine::finishChapter2() {
	enter(kCasino, Common::Point(363, 544), 0);
	animate(13);
	enter(kIncinerator, Common::Point(), 0);
	playMovie("DATAVB10.000");
	animate(14, 0, 67);
	_animation = 14;
	_frame = 67;
	say(0, 10);
	animate(14, 86);
	_state.position = Common::Point(1260, 760);
	_state.facing = 7;
	walkInView(Common::Point(451, 629), 7, lineId(0, 11));
	enter(kKurgan, kFindKurgan);
	enter(kIncinerator, Common::Point(), 0);
	animate(15);
	_animation = 15;
	_frame = 11;
	say(0, 20);
	_animation = -1;
	playMovieRange("DATAVB16.000", 1, 142);
	animate(16, 0, 22, 17);
	playMovieRange("DATAVB16.000", 143, 342);
	// Hold the last frame for Gina's question before Bennett answers
	// over the next chapter's title.
	if (_speaking) {
		const uint elapsed = _system->getMillis() - _speechStart;
		if (elapsed < _audio.lineDuration())
			waitMovie(_audio.lineDuration() - elapsed);
		_audio.stopSpeech();
		_speaking = false;
		_subtitle.clear();
	}
	if (running())
		startChapter3(3);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
