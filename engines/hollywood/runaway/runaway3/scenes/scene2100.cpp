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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

// The demo loads B90 for Marcelo's room, but its captions and dialogue still use room 10.
const Room kScene2100 = {kBedroom, 1280, 1440, 31, "RESOURCE.B10", 0, 1, 3};
const Room kDemoBedroom = {kBedroom, 1280, 1440, 20, "RESOURCE.B90", 0, 1, 3};

static const byte kMimeFrames[] = {26, 26, 21, 21, 38, 15, 24, 21, 18, 25, 30};
static const byte kMimePoses[] = {14, 15, 8, 12, 12, 7, 10, 11, 9, 13, 13};

void RunawayEngine::nextMime() {
	byte &mime = _state.flags[kMime];
	animate(18 + mime, _npcFrame);
	if (mime == 10)
		_state.flags[kPlayedMimes] = 1;
	mime = _state.flags[kPlayedMimes] ? _random.getRandomNumber(10) : mime + 1;
	_npcFrame = 0;
}

void RunawayEngine::guessMovie() {
	static const byte answers[] = {3, 0, 1, 4, 6, 0, 3, 1, 2, 2, 0};
	while (running()) {
		const uint mime = _state.flags[kMime];
		const byte answer = answers[mime];
		const uint row = 80 + mime / 10;
		const uint first = 10 * (mime % 10);
		Common::Array<Choice> guesses;
		for (uint i = 0; i < 8; ++i) {
			if (i != answer)
				guesses.push_back({row, first + i});
		}
		while (guesses.size() > 4)
			guesses.remove_at(_random.getRandomNumber(guesses.size() - 1));
		uint index = 0;
		while (index < guesses.size() && guesses[index].variant < first + answer)
			++index;
		guesses.insert_at(index, {row, first + answer});
		guesses.push_back({row, first + 8});
		bool correct = false;
		while (running() && !correct) {
			const int guess = chooseTopic(guesses);
			if (guess < 0 || (uint)guess == first + 8)
				return;
			correct = (uint)guess == first + answer;
		}
		nextMime();
	}
}

void RunawayEngine::advanceMarcelo() {
	if (_state.flags[kHospitalPhase]) {
		const byte mime = _state.flags[kMime];
		if (_npcFrame < kMimePoses[mime] || mime == 2 || mime == 3 || mime == 4 || mime == 7 || mime == 9)
			_npcFrame = (_npcFrame + 1) % kMimeFrames[mime];
		return;
	}
	if (!_demo && _state.flags[kCasinoUnlocked]) {
		if (_npcFrame == 0 && _random.getRandomNumber(24))
			return;
		if (_npcFrame == 20 && _ambientVoice.isPlaying())
			return;
		if (_npcFrame == 12)
			_audio.play(soundBank(), 190 + _random.getRandomNumber(4), Audio::Mixer::kSFXSoundType, _ambientVoice, _camera.y ? 80 : 160);
		if (_npcFrame == 21)
			playEffect(195 + _random.getRandomNumber(3));
		_npcFrame = (_npcFrame + 1) % 35;
		return;
	}

	// Both views use the same timeline. End each gesture at a pose from
	// which Marcelo can start another gesture or return to the poster.
	switch (_npcFrame) {
	case 0:
		if (_state.flags[kMarceloState] == kOffendedMarcelo)
			_npcFrame = 178;
		else if (!_choices.empty())
			_npcFrame = 155;
		else if (!_busy)
			_npcFrame = 1;
		break;
	case 10: {
		const uint roll = _random.getRandomNumber(99);
		if (_busy || roll >= 45)
			_npcFrame = 278;
		else if (roll < 16)
			_npcFrame = roll < 8 ? 11 : 40;
		else if (roll < 20)
			_npcFrame = 48;
		else
			_npcFrame = roll < 35 ? 75 : 107;
		break;
	}
	case 20:
		if (_busy || !_random.getRandomNumber(4))
			++_npcFrame;
		break;
	case 38:
	case 73:
	case 105:
		_npcFrame = 10;
		break;
	case 45:
		_npcFrame = 20;
		break;
	case 81: {
		const uint roll = _random.getRandomNumber(99);
		if (_busy || roll < 10)
			_npcFrame = 103;
		else if (roll < 25)
			_npcFrame = 82;
		break;
	}
	case 91: {
		const uint roll = _random.getRandomNumber(99);
		if (_busy || roll < 20)
			_npcFrame = 100;
		else if (roll < 25)
			_npcFrame = 92;
		break;
	}
	case 98:
		_npcFrame = 91;
		break;
	case 101:
		_npcFrame = 81;
		break;
	case 107:
		_npcFrame = _npcReverse ? 10 : 108;
		_npcReverse = false;
		break;
	case 116: {
		const uint roll = _random.getRandomNumber(99);
		if (_busy) {
			_npcFrame = 123;
		} else if (roll < 10) {
			_npcReverse = true;
			_npcFrame = 115;
		} else if (roll < 14) {
			_npcFrame = roll < 12 ? 117 : 121;
		}
		break;
	}
	case 117:
	case 121:
		_npcFrame = _npcReverse ? 116 : _npcFrame == 117 ? 118 : 120;
		_npcReverse = false;
		break;
	case 118:
	case 120: {
		const uint roll = _random.getRandomNumber(99);
		if (_busy || roll < 4) {
			_npcReverse = true;
			_npcFrame = _npcFrame == 118 ? 117 : 121;
		} else if (roll < 6) {
			_npcReverse = _npcFrame == 120;
			_npcFrame = 119;
		}
		break;
	}
	case 119:
		_npcFrame = _npcReverse ? 118 : 120;
		_npcReverse = false;
		break;
	case 155:
		if (_npcReverse) {
			_npcReverse = false;
			_npcFrame = 0;
		} else {
			++_npcFrame;
		}
		break;
	case 176:
		if (_state.flags[kMarceloState] == kOffendedMarcelo) {
			_npcFrame = 178;
		} else if (!_choices.empty()) {
			_npcFrame = 162;
		} else {
			_npcReverse = true;
			_npcFrame = 161;
		}
		break;
	case 185:
		if (_state.flags[kMarceloState] != kOffendedMarcelo)
			_npcFrame = 233;
		else
			_npcFrame = _speaking && _npc ? 186 : 205;
		break;
	case 203:
	case 224:
		_npcFrame = 185;
		break;
	case 137:
	case 240:
	case 284:
		_npcFrame = 0;
		break;
	default:
		if (_npcReverse)
			--_npcFrame;
		else
			++_npcFrame;
	}
}

void RunawayEngine::drawBedroom() {
	if (_camera.y)
		drawAnimation(6, _animation == 7 ? MIN<uint>(_frame, 22) : _animation == 8 ? 23 + MIN<uint>(_frame, 20) : 43);
	uint frame = _npcFrame;
	if (_speaking && _npc && _state.flags[kMarceloState] != kOffendedMarcelo) {
		const uint mouth = mouthFrame();
		frame = mouth == 0 ? 0 : mouth == 1 ? 286 : 136 + mouth;
	}
	const bool miming = _state.flags[kHospitalPhase] != kFirstVisit;
	const bool asleep = !miming && !_demo && _state.flags[kCasinoUnlocked];
	if (miming) {
		if (_camera.y)
			drawAnimation(18 + _state.flags[kMime], _animation >= 18 ? _frame : _npcFrame);
	} else if (asleep) {
		if (!_camera.y)
			drawAnimation(29, frame);
	} else {
		drawAnimation(_camera.y ? 10 : 9, frame);
	}
	if (_demo && !_camera.y && hasItem(kClips))
		drawAnimation(17, 0);
	if (miming && _animation >= 18)
		drawPlayer();
	else
		drawActor();
	drawAnimation(_camera.y ? 4 : 5, 0, true);
	if (asleep && _camera.y)
		drawAnimation(30, 0);
	if (_demo && !_camera.y)
		drawAnimation(18, _companion == 18 ? _frame : _state.flags[kCutElastics] ? 45 : 0);
}

void RunawayEngine::switchView(Common::Point target) {
	// The views are stacked vertically. The two edges of each crossing
	// strip correspond to the opposite ends of the strip in the other view.
	const bool reverse = _camera.y != 0;
	const int zone = reverse ? 5 : 4;
	if (target == Common::Point() || _maps[_mask[target.y * _background.w + target.x]] != zone)
		target = reverse ? Common::Point(710, 1375) : Common::Point(475, 585);
	walkInView(target, reverse ? 4 : 3);
	if (reverse) {
		const int dx = CLIP<int>(_state.position.x - 513, 0, 391);
		_state.position = Common::Point(583 - dx * 61 / 391, 569 - dx * 33 / 391);
		_camera.y = 0;
	} else {
		const int dx = CLIP<int>(_state.position.x - 439, 0, 75);
		_state.position = Common::Point(893 - dx * 334 / 75, 1342 - dx * 22 / 75);
		_camera.y = kHeight;
	}
	static const byte facing[] = {5, 5, 7, 0, 1, 3, 3, 4};
	_state.facing = facing[_state.facing];
	_walk.reset(_state.position);
}

void RunawayEngine::useInBedroom(byte spot, byte item) {
	switch (spot) {
	case 17:
		if (item == kChips)
			inventoryLine(8, _random.getRandomBit());
		else
			refuse();
		break;
	case 1:
	case 22:
		if (_restoredContent && item == kClips && !_state.flags[kMadeBraces] &&
				_state.flags[kMarceloState] != kOffendedMarcelo)
			say(57, 0);
		else if (spot == 1 || item == kBox || item == kElastics)
			useOnMarcelo(item);
		else
			refuse();
		break;
	case 3:
	case 5:
	case 7:
	case 8:
	case 9:
	case 16:
		if ((spot == 7 || spot == 8) && (item == kFlower || item == kBox)) {
			refuse();
		} else if (item == kFlower || item == kBox) {
			speak(277000);
			walkInView(_state.position, 4);
			speak(277010);
		} else {
			speak(_state.flags[kPutDownItem] && _random.getRandomBit() ? 1017000 : 277000);
			_state.flags[kPutDownItem] = 1;
		}
		break;
	case 6:
		speak(277020);
		break;
	case 11:
		if (item == kMachete) {
			say(49, 0);
		} else if (item == kMarker || item == kPen) {
			say(53, 0);
			if (_state.flags[kHospitalPhase])
				say(53, _state.flags[kCopiedTattoo] ? 2 : 1);
		} else {
			refuse();
		}
		break;
	case 12:
		speak(277050);
		break;
	case 15:
		if (_random.getRandomBit())
			say(51, 0);
		else
			speak(1010000);
		break;
	case 18:
	case 19:
		if (_random.getRandomBit())
			say(44, 0);
		else
			speak(277040);
		break;
	case 20:
		if (!canDamageRadiator(item)) {
			refuse();
		} else if (_state.flags[kChuckState]) {
			inventoryLine(72, 1);
		} else if (!_state.flags[kTriedBedroomRadiator] || _random.getRandomNumber(3) == 0) {
			inventoryLine(72, 0);
			say(40, 0);
			_state.flags[kTriedBedroomRadiator] = 1;
		} else {
			say(40, 1);
		}
		break;
	case 26:
		if (_restoredContent)
			say(10, _random.getRandomNumber(2));
		else
			refuse();
		break;
	case 27:
		if (item == kMachete)
			refuseWeapon();
		else
			refuse();
		break;
	case 36:
		if (item != kMachete) {
			refuse();
		} else if (_state.flags[kCutElastics]) {
			speak(1014000 + 10 * _random.getRandomBit());
		} else {
			say(64, 0);
			walkTo(947, 408, 3);
			animate(19, 0, 44, 18);
			_state.flags[kCutElastics] = 1;
			take(kElastics, 1006000);
		}
		break;
	default:
		refuse();
	}
}

void RunawayEngine::updateBedroomCommands() {
	byte *flags = _state.flags;
	flags[kBedAction] = (flags[kBedAction] + 1 + _random.getRandomBit()) % 3;
	if (!flags[kTriedHatch] || flags[kCasinoUnlocked])
		flags[kWardrobeAction] ^= 1;

	// Both tables initially offer "move". The alternatives depend on
	// whether Brian still needs a way up to the ventilation hatch.
	byte &table = flags[kBedroomTableAction];
	byte &marcelo = flags[kMarceloTableAction];
	if (!flags[kCasinoUnlocked]) {
		if (table)
			table = table == 1 ? 2 : 1;
		if (marcelo)
			marcelo = marcelo == 1 ? 2 : 1;
	} else {
		if (table)
			table = 1 + (table + _random.getRandomNumber(2)) % 4;
		if (!hasItem(kPen)) {
			const uint roll = _random.getRandomNumber(99);
			marcelo = roll < 40 ? 0 : roll < 80 ? 1 : 2;
		} else if (flags[kMarceloBookAction]) {
			flags[kMarceloBookAction] = 1 + (flags[kMarceloBookAction] + _random.getRandomBit()) % 3;
		}
	}
}

byte RunawayEngine::bedroomCommand(byte spot) const {
	const byte *flags = _state.flags;
	switch (spot) {
	case 2: return 31;
	case 3: return flags[kBedAction] == 2 ? 23 : 5;
	case 4: return flags[kTriedPillow] % 3 == 2 ? 21 : 33;
	case 9:
		if (!flags[kCasinoUnlocked]) {
			if (!flags[kTriedHatch])
				return flags[kMarceloTableAction] == 1 ? 25 : 24;
			// The original reverses the captions for moving the table and taking the markers.
			return flags[kMarceloTableAction] == (_restoredContent ? 2 : 1) ? 35 : 24;
		}
		if (hasItem(kPen))
			return !flags[kMarceloBookAction] || flags[kMarceloBookAction] == 3 ? 28 : 25;
		return flags[kMarceloTableAction] ? 23 + flags[kMarceloTableAction] : 35;
	case 16: {
		static const byte commands[] = {34, 24, 25, 25, 34};
		if (flags[kCasinoUnlocked])
			return commands[flags[kBedroomTableAction]];
		return flags[kBedroomTableAction] == 1 ? 25 : 24;
	}
	case 18:
		if (_restoredContent && flags[kTriedHatch] && !flags[kCasinoUnlocked])
			return 29;
		return flags[kWardrobeAction] ? 29 : 30;
	case 19: return flags[kWardrobeAction] ? 30 : 29;
	default: return spot;
	}
}

void RunawayEngine::bedroomAction(byte spot, Verb verb, byte item) {
	if (item) {
		useInBedroom(spot, item);
		return;
	}
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	const uint roll = _random.getRandomNumber(99);
	switch (spot) {
	case 17:
		if (look && flags[kSeenBasketInBedroom]) {
			say(37, _random.getRandomBit());
		} else {
			walkTo(570, 1356, 7);
			animate(17);
			say(38, 0);
			nextMime();
			flags[kSeenBasketInBedroom] = 1;
		}
		break;
	case 26:
		if (look) {
			if (!flags[kSeenMime]) {
				say(8, 0);
				flags[kSeenMime] = 1;
			} else if (_restoredContent && flags[kOfferedBox]) {
				static const byte variants[] = {0, 1, 3, 4};
				say(8, variants[roll / 25]);
			} else {
				say(8, roll < 35 ? 0 : roll < 65 ? 1 : 3);
			}
		} else {
			say(79, !flags[kGuessedMovie] || roll < 35 ? 0 : roll < 65 ? 1 : 2);
			flags[kGuessedMovie] = 1;
			guessMovie();
		}
		break;
	case 27: {
		byte &count = flags[look ? kSeenSleepingMarcelo : kTalkedToSleepingMarcelo];
		say(look ? 58 : 59, count < 2 ? count : _random.getRandomBit());
		if (count < 2)
			++count;
		break;
	}
	case 1:
	case 22:
		if (look) {
			if (flags[kMarceloState] == kOffendedMarcelo)
				say(3, 4);
			else if (flags[kOfferedBox] || flags[kOfferedBraces])
				say(3, flags[kOfferedBox] ? 2 : 3);
			else if (flags[kSeenMarcelo] < 2)
				say(3, flags[kSeenMarcelo]++);
			else
				say(3, _random.getRandomBit());
		} else {
			walkTo(523, 535, 7);
			talkToMarcelo();
		}
		break;
	case 2:
		if (look) {
			if (_demo) {
				say(13, hasItem(kMachete) ? 11 : 10);
			} else if (!hasItem(kMachete) || !flags[kRecreationState]) {
				say(13, hasItem(kMachete));
			} else if (flags[kAskedMickey]) {
				say(13, _restoredContent && flags[kKnowsPill] ? 5 : 3);
			} else {
				say(13, flags[kSeenMachetePillow] && roll >= 60 ? 2 : 1);
				flags[kSeenMachetePillow] = 1;
			}
			flags[kCheckedPillow] = 1;
		} else if (!hasItem(kMachete)) {
			if (!_demo) {
				if (!flags[kCheckedPillow])
					say(13, 0);
				say(14, flags[kCheckedPillow] ? 1 : flags[kRecreationState] ? 5 : 0);
			}
			walkTo(963, 410, 1);
			_music.pause(true);
			if (_demo) {
				playMusicCue(12);
				animate(13, 0, 30);
			} else {
				animate(13, 0, 40);
				playMusicCue(12);
				animate(13, 41, -1, -1, lineId(14, 2));
			}
			take(kMachete, _demo ? lineId(13, 11) : lineId(14, flags[kRecreationState] ? 6 : 3));
			_musicCue.stop();
			_music.pause(false);
			if (!_demo)
				take(kMints, lineId(14, flags[kRecreationState] ? 7 : 4));
		} else {
			say(14, _demo ? 11 + _random.getRandomBit() : roll < 40 ? 10 : roll < 80 ? 11 : 12);
		}
		break;
	case 3:
		if (look)
			say(15, roll < 30 ? 0 : roll < 60 ? 1 : roll < 80 ? 2 : 3);
		else
			say(16, flags[kBedAction]);
		break;
	case 4:
		if (look) {
			if (flags[kSeenPillow] < 2)
				say(17, flags[kSeenPillow]++);
			else
				say(17, roll < 70 ? 0 : 1);
		} else {
			byte &action = flags[kTriedPillow];
			say(18, action % 3);
			action = action < 2 ? action + 1 : roll < 30 ? 3 : roll < 70 ? 4 : 5;
		}
		break;
	case 5:
		if (look)
			say(19, _random.getRandomBit());
		else if (roll < 80)
			say(16, roll < 40 ? 0 : 1);
		else
			say(20, 0);
		break;
	case 6:
		if (look) {
			say(33, !flags[kSeenWindow] || roll < 30 ? 0 : roll < 70 ? 1 : 2);
			flags[kSeenWindow] = 1;
		} else if (!flags[kOpenedWindow]) {
			say(34, 0);
			say(34, 1);
			flags[kOpenedWindow] = 1;
		} else {
			if (roll < 50)
				say(34, 0);
			say(34, 1 + _random.getRandomBit());
		}
		break;
	case 7:
		if (look) {
			if (_demo && _restoredContent)
				say(21, _random.getRandomNumber(2));
			else if (_demo || flags[kHospitalPhase])
				say(21, 1 + _random.getRandomBit());
			else
				say(21, flags[kSeenBedroomShelves] && roll >= 50);
			flags[kSeenBedroomShelves] = 1;
		} else if (_demo && !hasItem(kClips)) {
			say(22, 20);
			walkTo(963, 410, 1);
			reachForItem(false);
			take(kClips, lineId(22, 21));
			reachForItem(true);
		} else if (useFullHospitalActions()) {
			// The original never sets the flag that enables the reply about real boxes.
			say(22, _restoredContent || flags[kHospitalPhase] ? roll / 25 : roll < 40 ? 1 : roll < 70 ? 2 : 3);
		} else {
			say(22, 3);
		}
		break;
	case 8:
		say(look ? 23 : 24, look ? (roll < 30 ? 0 : roll < 60 ? 1 : 2) : _random.getRandomBit());
		break;
	case 9:
	case 16: {
		const bool marcelo = spot == 9;
		byte &action = flags[marcelo ? kMarceloTableAction : kBedroomTableAction];
		if (look) {
			say(marcelo ? 27 : 25, _random.getRandomNumber(2));
		} else if (!flags[kCasinoUnlocked]) {
			if (action == 1 && (!marcelo || !flags[kTriedHatch]))
				speak(flags[kTriedHatch] ? 1024000 : 1023000);
			else if (marcelo && flags[kTriedHatch] && action == 2)
				say(27, 1);
			else
				say(26, flags[kTriedHatch]);
			if (!action)
				action = 1;
		} else if (!marcelo) {
			static const uint32 replies[] = {21026020, 21026000, 1023000, 1024000, 21026020};
			speak(replies[action]);
			if (!action)
				action = 1;
		} else if (!hasItem(kPen)) {
			static const uint32 replies[] = {21027010, 21026000, 1023000};
			speak(replies[action]);
		} else {
			byte &book = flags[kMarceloBookAction];
			if (!book || book == 3)
				say(28, 0);
			else
				speak(book == 1 ? 1023000 : 1024000);
			if (!book)
				book = 1;
		}
		break;
	}
	case 11:
		if (!look) {
			say(36, _random.getRandomNumber(1));
		} else if (!flags[kSeenPoster]) {
			say(35, 0);
			say(35, 1);
			flags[kSeenPoster] = 1;
		} else {
			if (_random.getRandomBit())
				say(35, 0);
			say(35, roll < 50 ? 1 : roll < 75 ? 2 : 3);
		}
		break;
	case 12:
		if (look) {
			say(2, _random.getRandomNumber(1));
		} else {
			walkTo(727, 1262, 0);
			animate(7);
			enter(kCorridor, Common::Point(324, 520), 3);
			animate(6, 0, 13, 7);
		}
		break;
	case 15:
		if (look) {
			if (!flags[kTriedHatch])
				say(11, flags[kSeenHatch]);
			else if (_demo && _restoredContent && !flags[kAskedGabboHatch])
				say(11, 2);
			else if (!flags[kCasinoUnlocked])
				say(11, 2 + _random.getRandomBit());
			else
				say(11, roll < 33 ? 4 : roll < 66 ? 5 : 6);
			flags[kSeenHatch] = 1;
		} else {
			tryHatch();
		}
		break;
	case 18:
		if (!look) {
			say(32, flags[kTriedHatch] && !flags[kCasinoUnlocked] ? 0 : 1 + flags[kWardrobeAction]);
		} else if (roll < 40) {
			say(29, 3);
		} else {
			say(31, 0);
		}
		break;
	case 19:
		if (flags[kTriedHatch] && !flags[kCasinoUnlocked]) {
			if (look) {
				say(29, flags[kSeenWardrobe] ? _random.getRandomBit() : 0);
				flags[kSeenWardrobe] = 1;
			} else {
				say(30, _random.getRandomBit());
			}
		} else if (look) {
			say(29, 2 + _random.getRandomBit());
		} else if (!flags[kWardrobeAction]) {
			speak(1014000 + 10 * _random.getRandomBit());
		} else {
			say(30, 2);
		}
		break;
	case 20:
		radiatorAction(look);
		break;
	case 36:
		if (!look) {
			say(63, 10 + _random.getRandomNumber(1));
		} else if (flags[kCutElastics] || (flags[kSeenSuitcase] && roll >= 50)) {
			say(62, 1);
			walkInView(_state.position, 4);
			say(62, 2);
		} else {
			say(62, 0);
			flags[kSeenSuitcase] = 1;
		}
		break;
	default:
		refuse();
	}
}

void RunawayEngine::tryHatch() {
	if (_state.flags[kCasinoUnlocked]) {
		// The second reply (12, 21) is absent from the speech bank.
		say(12, 20);
		return;
	}
	if (_state.flags[kTriedHatch]) {
		say(12, 4 + _random.getRandomBit());
		return;
	}
	say(12, _demo ? 50 : 1);
	walkTo(481, 1318, 7);
	animate(14, 0, 21);
	animate(14, 22, 58, -1, lineId(12, 2));
	_animation = 14;
	_frame = 59;
	say(12, 3);
	// Frames 60-77 are mouth shapes for the hanging pose.
	animate(14, 78, 90);
	animate(15);
	_state.position = Common::Point(457, 1346);
	_state.facing = 3;
	say(12, 4);
	say(12, 5);
	_state.flags[kTriedHatch] = 1;
	_state.flags[kBedroomTableAction] = _state.flags[kMarceloTableAction] = 0;
	_state.flags[kWardrobeAction] = 0;
}

void RunawayEngine::talkToMarcelo() {
	byte *flags = _state.flags;
	say(90, flags[kMarceloState] == kNotMetMarcelo ? 20 : 20 + _random.getRandomBit());
	if (flags[kMarceloState] == kOffendedMarcelo)
		say(91, 20, true);
	else
		flags[kMarceloState] = kMetMarcelo;
	Common::Array<Choice> options;
	if (flags[kTriedHatch])
		options.push_back({92, !flags[kAskedHatch] ? 0u : flags[kOfferedBox] ? 3u : 1u});
	options.push_back({92, flags[kTriedHatch] || flags[kAskedAct] ? 11u : 10u});
	if (!flags[kOfferedBraces])
		options.push_back({92, flags[kAskedRope] ? 25u : 20u});
	else
		options.push_back({92, 26});
	// Keep the apology available if a restored demo save is loaded
	// with the option disabled. Otherwise Marcelo refuses both gifts.
	if (useFullHospitalActions() || flags[kMarceloState] == kOffendedMarcelo)
		options.push_back({92, flags[kMarceloState] == kOffendedMarcelo ? 33u : 30 + _random.getRandomNumber(2)});
	options.push_back({92, 34});
	while (running()) {
		const int choice = chooseMarcelo(options);
		if (choice < 0)
			return;
		const uint variant = options.remove_at(choice).variant;
		uint reply = variant;
		if (variant == 1 && flags[kAskedHatch] > 1)
			reply = flags[kAskedHatch] == 2 ? 2 : 2 * _random.getRandomBit();
		say(93, reply, true);
		switch (variant) {
		case 0:
		case 1:
			if (flags[kAskedHatch] < 3)
				++flags[kAskedHatch];
			break;
		case 10:
		case 11:
			flags[kAskedAct] = 1;
			if (!askAboutAct())
				return;
			break;
		case 20:
			for (uint i = 21; i <= 23; ++i) {
				say(92, i);
				say(93, i, true);
			}
			say(92, 24);
			flags[kAskedRope] = 1;
			break;
		case 26:
			if (!askAboutFlower())
				return;
			break;
		case 34:
			return;
		}
	}
}

int RunawayEngine::chooseMarcelo(Common::Array<Choice> &options) {
	byte &state = _state.flags[kMarceloState];
	while (running()) {
		const int choice = choose(options);
		if (choice < 0) {
			if (useFullHospitalActions()) {
				const bool offended = state == kOffendedMarcelo;
				say(98, offended ? 1 : 0);
				if (offended)
					say(91, 20, true);
				else
					say(99, 0, true);
			}
			return -1;
		}
		const Choice &topic = options[choice];
		if (topic.row == 92 && topic.variant == 33) {
			state = kMetMarcelo;
			options.remove_at(choice);
		} else if (state == kOffendedMarcelo) {
			say(91, 20, true);
			if (topic.row == 92 && topic.variant == 34)
				return -1;
			if (topic.row != 94 || (topic.variant != 22 && topic.variant != 36))
				options.remove_at(choice);
		} else if ((topic.row == 92 && topic.variant >= 30 && topic.variant <= 32) ||
				(topic.row == 94 && (topic.variant == 20 || topic.variant == 35))) {
			state = kOffendedMarcelo;
			options[choice] = {92, 33};
		} else {
			return choice;
		}
	}
	return -1;
}

bool RunawayEngine::askAboutAct() {
	Common::Array<Choice> options = {{94, 0}};
	if (_state.flags[kTriedHatch] && !hasItem(kBox) && !_state.flags[kCasinoUnlocked])
		options.push_back({94, 2});
	if (hasItem(kBox))
		options.push_back({94, _state.flags[kAskedRetirement] ? 11u : 10u});
	if (useFullHospitalActions())
		options.push_back({94, 20});
	options.push_back({94, 22});
	while (running()) {
		const int choice = chooseMarcelo(options);
		if (choice < 0)
			return false;
		const Choice topic = options.remove_at(choice);
		const uint variant = topic.variant;
		if (variant == 22)
			return true;
		if (topic.row == 96) {
			say(97, variant, true);
			if (variant < 17)
				options.insert_at(choice, {96, variant + 1});
		} else if (variant == 0) {
			say(95, _state.flags[kAskedBox] || !_random.getRandomNumber(3) ? 1 : 0, true);
			_state.flags[kAskedBox] = 1;
		} else if (variant == 2) {
			say(95, 2, true);
			say(94, 3);
			take(kBox, lineId(94, 4));
			say(95, 5, true);
		} else {
			say(95, 10, true);
			_state.flags[kAskedRetirement] = 1;
			options.insert_at(choice, {96, 12});
		}
	}
	return false;
}

bool RunawayEngine::askAboutFlower() {
	Common::Array<Choice> options = {{94, 30}, {94, 31}};
	if (useFullHospitalActions())
		options.push_back({94, 35});
	options.push_back({94, 36});
	while (running()) {
		const int choice = chooseMarcelo(options);
		if (choice < 0)
			return false;
		const uint variant = options.remove_at(choice).variant;
		say(95, variant, true);
		if (variant == 36)
			return true;
		if (variant >= 31 && variant < 34)
			options.insert_at(choice, {94, variant + 1});
	}
	return false;
}

void RunawayEngine::useOnMarcelo(byte item) {
	byte *flags = _state.flags;
	if (item == kElastics && !flags[kMadeBraces]) {
		speak(1019010);
	} else if (flags[kMarceloState] == kOffendedMarcelo && item != kFlower) {
		say(5, 40);
	} else if (item == kBox || item == kElastics) {
		walkTo(523, 535, 7);
		const bool box = item == kBox;
		const Flag offered = box ? kOfferedBox : kOfferedBraces;
		if (flags[box ? kOfferedBraces : kOfferedBox]) {
			openCasino(box ? 5 : 6);
		} else if (flags[offered]) {
			say(box ? 5 : 6, flags[offered] == 1 || !_random.getRandomNumber(3) ? 10 : 11);
			flags[offered] = 2;
		} else {
			for (uint i = 0; i <= (box ? 4u : 6u); ++i)
				say(box ? 5 : 6, i, box ? i == 2 : i % 2 != 0);
			flags[offered] = 1;
		}
	} else if (item == kFlower) {
		say(43, 0);
	} else {
		say(7, 0);
	}
}

void RunawayEngine::performAct(uint row) {
	say(row, 20);
	say(5, 21);
	say(5, 22, true);
	animate(16, 0, 44);
	_animation = 16;
	_frame = 44;
	_music.stop();
	playMusicCue(13);
	say(5, 23);
	say(5, 24, true);
	// Frames 45-61 are the mouth shapes for the first pose.
	animate(16, 62, 68);
	_animation = 16;
	_frame = 68;
	playMusicCue(14);
	say(5, 25);
	_animation = -1;
	playMusicCue(15);
	playMovie("DATAVB05.000");
}

} // End of namespace Runaway3
} // End of namespace Hollywood
