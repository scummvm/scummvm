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

const Room kScene2080 = {kRecreation, 1852, 1440, 28, "RESOURCE.B08", 0, 1, 3};

void RunawayEngine::enterRecreation(bool left) {
	enter(kRecreation, left ? Common::Point(1424, 510) : Common::Point(1560, 615), 5);
	walkTo(left ? 1414 : 1500, left ? 514 : 615, 5);
	if (_state.flags[kRecreationState])
		return;

	_state.flags[kRecreationState] = kSeenRecreation;
	_palmerFrame = 1;
	_palmerTalking = true;
	walkTo(650, 625, 1);
	waitForPalmer();
	say(0, 0, true);
	walkTo(922, 505, 1);
	say(0, 1);
	say(0, 2, true);
	playMovie("DATAVB12.000");
	animate(20);
	say(0, 7, true);
	say(0, 8);
	_palmerTalking = false;
	_palmerFrame = 45;
	walkTo(1416, 513);
	enter(kCorridor, Common::Point(578, 475), 3);
	say(0, 60);
	animate(41);
	take(kPill, lineId(0, 62));
}

void RunawayEngine::turnInRecreation() {
	const bool reverse = _camera.y != 0;
	const int x = CLIP<int>(_state.position.x, 170, 1635);
	walkInView(Common::Point(x, reverse ? 1360 : 652), 4);
	_state.position = Common::Point(1851 - _state.position.x, reverse ? 626 : 1290);
	_camera.y = reverse ? 0 : kHeight;
	_camera.x = CLIP<int>(_state.position.x - kWidth / 2, 0, _background.w - kWidth);
	_state.facing = 0;
	_walk.reset(_state.position);
}

static bool nearSuitcase(Common::Point pos) {
	// Mr. Nice reacts as soon as Brian crosses any edge of this octagon.
	static const Common::Point area[] = {
		{895, 1105}, {756, 1127}, {727, 1171}, {781, 1217},
		{895, 1238}, {1025, 1236}, {1052, 1176}, {993, 1130}
	};
	Common::Point prev = area[ARRAYSIZE(area) - 1];
	for (const Common::Point &point : area) {
		const Common::Point edge = point - prev;
		const Common::Point offset = pos - prev;
		if (edge.x * offset.y > edge.y * offset.x)
			return false;
		prev = point;
	}
	return true;
}

void RunawayEngine::initRecreation() {
	_palmerDelay = 35000 / kChapter2FrameTime;
	_palmerLookDelay = _niceDelay = _hollisterDelay = 40000 / kChapter2FrameTime;
	_palmerFrame = 0;
	if (_state.flags[kHospitalPhase] == kMedicated) {
		_palmerWindow = 48;
		advanceGuard(true);
		return;
	}
	_palmerWindow = 7;
	_palmerTalking = _palmerReverse = false;
	_hollisterFrame = _state.flags[kGaveMint] ? 235 : 0;
	_hollisterWait = _steeringStep = 0;
	_hollisterReverse = _hollisterGesture = false;
	if (_state.flags[kBoardState] == 3 && _state.flags[kGaveMint]) {
		_npcFrame = 235;
	} else if (nearSuitcase(_state.position)) {
		_npcFrame = 54;
		_audio.play(soundBank(), 128, Audio::Mixer::kSFXSoundType, _ambience[1], 120, true);
	}
}

void RunawayEngine::waitForPalmer() {
	_palmerTalking = true;
	while (running() && _palmerFrame != 25 && !poll(false))
		tick();
	_palmerFrame = 25;
	_palmerWindow = 48;
}

void RunawayEngine::advanceGuard(bool init) {
	// Ernie has three resting poses at the window. Several transitions
	// between them reuse the same frames in opposite directions.
	static const struct {
		byte first, last, next;
	} actions[] = {
		{0, 0, 0}, {0, 0, 0}, {91, 91, 0}, {88, 88, 0},
		{4, 19, 8}, {25, 65, 1}, {67, 84, 1}, {1, 4, 4}, {20, 24, 1},
		{96, 92, 2}, {85, 87, 3}, {91, 88, 3}, {88, 91, 2}, {92, 96, 1}, {87, 85, 1}
	};
	if (init) {
		_guardAction = _random.getRandomNumberRng(1, ARRAYSIZE(actions) - 1);
	} else if (_guardAction == 1) {
		static const byte choices[] = {7, 7, 7, 7, 7, 7, 7, 5, 5, 6, 6, 9, 9, 10, 10};
		const uint roll = _random.getRandomNumber(99);
		if (roll >= ARRAYSIZE(choices))
			return;
		_guardAction = choices[roll];
	} else if (_guardAction == 2 || _guardAction == 3) {
		const uint roll = _random.getRandomNumber(99);
		if (roll >= 5)
			return;
		if (_guardAction == 2)
			_guardAction = roll < 3 ? 13 : 11;
		else
			_guardAction = roll < 3 ? 14 : 12;
	} else if (_palmerFrame != actions[_guardAction].last) {
		_palmerFrame += _palmerFrame < actions[_guardAction].last ? 1 : -1;
		return;
	} else if (_guardAction != 4 || _random.getRandomNumber(4)) {
		_guardAction = actions[_guardAction].next;
	}
	_palmerFrame = actions[_guardAction].first;
}

void RunawayEngine::advancePalmer() {
	// The glass and Palmer's arm move together on two separate tracks.
	if (_palmerFrame == 25)
		return;
	if (_palmerDelay)
		--_palmerDelay;
	if (_palmerLookDelay)
		--_palmerLookDelay;
	switch (_palmerFrame) {
	case 0:
		_palmerReverse = false;
		if (_palmerTalking || !_palmerDelay) {
			if (_palmerWindow == 7)
				_palmerFrame = 1;
			else
				_palmerFrame = _palmerTalking ? 131 : 133;
			_palmerDelay = _random.getRandomNumberRng(21, 49) * 1000 / kChapter2FrameTime;
		} else if (!_palmerLookDelay) {
			_palmerLookDelay = _random.getRandomNumberRng(21, 59) * 1000 / kChapter2FrameTime;
			_palmerReverse = _random.getRandomBit();
			_palmerFrame = _palmerReverse ? 119 : 107;
			_palmerWait = 2000 / kChapter2FrameTime;
		} else {
			const uint roll = _random.getRandomNumber(4);
			_palmerFrame = roll < 3 ? 68 : roll == 3 ? 89 : 121;
		}
		break;
	case 24:
		_palmerWindow = 48;
		_palmerFrame = _palmerTalking ? 25 : 130;
		break;
	case 66:
		_palmerWindow = 7;
		_palmerFrame = 0;
		break;
	case 87:
	case 105:
	case 132:
		_palmerFrame = 0;
		break;
	case 111:
	case 115:
		if (_palmerWait && !_palmerTalking) {
			--_palmerWait;
		} else if (_palmerFrame == 111) {
			_palmerReverse = _palmerReverse || _palmerTalking;
			_palmerFrame = _palmerReverse ? 110 : 112;
		} else {
			_palmerReverse = _palmerReverse && !_palmerTalking;
			_palmerFrame = _palmerReverse ? 114 : 116;
		}
		break;
	case 107:
	case 121:
		_palmerFrame = _palmerReverse ? 0 : _palmerFrame + 1;
		break;
	case 119:
		_palmerFrame = _palmerReverse ? 118 : 0;
		break;
	case 127:
		if (_palmerTalking || !_random.getRandomNumber(24))
			_palmerReverse = true;
		if (_palmerReverse)
			--_palmerFrame;
		break;
	case 130:
	case 131:
		if (_palmerTalking)
			_palmerFrame = _palmerFrame == 131 ? 130 : 24;
		else
			++_palmerFrame;
		break;
	case 133:
		_palmerFrame = 46;
		break;
	default:
		_palmerFrame += _palmerReverse ? -1 : 1;
	}
	if ((_palmerFrame >= 7 && _palmerFrame <= 18) || (_palmerFrame >= 48 && _palmerFrame <= 58))
		_palmerWindow = _palmerFrame;
	if (_palmerFrame == 8 || _palmerFrame == 49)
		playEffect(_palmerFrame == 8 ? 110 : 111);
}

byte RunawayEngine::recreationSpot(byte spot) const {
	const bool empty = _state.flags[kHospitalPhase] == kMedicated;
	const bool driving = _npcFrame >= 235;
	// The patients overlap the chairs and the ping-pong table. Expose
	// the furniture underneath as each patient moves away.
	switch (spot) {
	case 3: return empty ? 4 : 3;
	case 7:
	case 22: return hasItem(kClips) ? 0 : spot;
	case 16: return empty || driving ? 0 : 16;
	case 17: return !empty && driving ? 17 : 0;
	case 18:
	case 20: return empty ? 0 : spot;
	case 33: return empty || driving ? 27 : 16;
	case 34: return !empty && driving ? 17 : 28;
	case 36: return empty ? 28 : 18;
	case 19:
	case 21:
	case 35: break;
	default: return spot;
	}

	// Hotspot 35 is shared by the suitcase and the board on the floor.
	if (empty || driving)
		return 0;
	const bool board = (_npcFrame >= 49 && _npcFrame <= 57) || (_npcFrame >= 144 && _npcFrame <= 152);
	const bool suitcase = _npcFrame < 41 || (_npcFrame >= 70 && _npcFrame < 136) || _npcFrame >= 162;
	if (board && spot != 19)
		return 21;
	if (suitcase && spot != 21)
		return 19;
	return 0;
}

void RunawayEngine::advanceNice() {
	if (_npcFrame >= 235) {
		// In the imaginary car, he glances in either direction and blinks.
		if (_npcReverse) {
			if (_npcFrame == 236 || _npcFrame == 247) {
				_npcReverse = false;
				_npcFrame = 235;
			} else {
				--_npcFrame;
			}
			return;
		}
		switch (_npcFrame) {
		case 235:
		case 242:
		case 253:
			if (!_random.getRandomNumber(99)) {
				if (_npcFrame == 235) {
					_npcFrame = _random.getRandomBit() ? 236 : 247;
				} else {
					_npcReverse = true;
					--_npcFrame;
				}
			} else if (!_random.getRandomNumber(24)) {
				_npcFrame = _npcFrame == 235 ? 246 : _npcFrame + 1;
			}
			break;
		case 246: _npcFrame = 235; break;
		case 243:
		case 254: --_npcFrame; break;
		default: ++_npcFrame;
		}
		return;
	}

	// Each standing pose has its own sequence for dropping and retrieving the board.
	const bool second = _npcFrame >= 99;
	const uint first = second ? 136 : 41;
	const uint hold = second ? 149 : 54;
	const uint rise = second ? 153 : 61;
	const bool guarding = _npcFrame >= first && _npcFrame <= hold + 3;
	if (nearSuitcase(_state.position)) {
		if (!guarding) {
			_npcReverse = false;
			_npcFrame = first;
			if (_state.flags[kNiceApproaches] < 2)
				++_state.flags[kNiceApproaches];
		} else {
			_npcFrame = _npcFrame == hold + 3 ? hold : _npcFrame + 1;
		}
	} else if (guarding) {
		_npcFrame = rise;
	} else if (_npcFrame >= 83 && _npcFrame <= 98) {
		if (_npcFrame == 83 && _npcReverse) {
			_npcReverse = false;
			_npcFrame = 1;
		} else if (_npcFrame == 98 && !_npcReverse) {
			_npcFrame = 101;
		} else {
			_npcFrame += _npcReverse ? -1 : 1;
		}
	} else {
		if (_niceDelay)
			--_niceDelay;
		switch (_npcFrame) {
		case 0:
		case 99:
			if (!_niceDelay) {
				_npcReverse = second;
				_npcFrame = second ? 98 : 83;
				_niceDelay = _random.getRandomNumberRng(21, 59) * 1000 / kChapter2FrameTime;
			} else if (!_random.getRandomNumber(199)) {
				_npcFrame = second ? 101 : 1;
			} else if (!_random.getRandomNumber(24)) {
				_npcFrame = second ? 135 : 36;
			}
			break;
		case 10:
		case 110:
			if (!_random.getRandomNumber(19))
				_npcFrame += 3;
			else if (!_random.getRandomNumber(24))
				++_npcFrame;
			break;
		case 11:
		case 111: --_npcFrame; break;
		case 29:
		case 129:
			if (!_random.getRandomNumber(6))
				++_npcFrame;
			break;
		case 34:
		case 36:
		case 78: _npcFrame = 0; break;
		case 134:
		case 135:
		case 170: _npcFrame = 99; break;
		default: ++_npcFrame;
		}
	}

	if (_npcFrame == 52 || _npcFrame == 147)
		_audio.play(soundBank(), 128, Audio::Mixer::kSFXSoundType, _ambience[1], 120, true);
	else if (_npcFrame == 62 || _npcFrame == 156)
		_ambience[1].stop();
	animationSound(11, _npcFrame, false);
}

void RunawayEngine::advanceHollister() {
	uint &frame = _hollisterFrame;
	if (!_state.flags[kGaveMint]) {
		if (_hollisterDelay)
			--_hollisterDelay;
		switch (frame) {
		case 0: {
			if (!_hollisterDelay) {
				frame = 164;
				_hollisterWait = 5;
				_hollisterGesture = true;
				_hollisterDelay = _random.getRandomNumberRng(31, 49) * 1000 / kChapter2FrameTime;
				break;
			}
			const uint roll = _random.getRandomNumber(74);
			if (roll < 70) {
				frame = roll < 35 ? 59 : roll < 60 ? 51 : 1;
			} else if (_hollisterGesture) {
				frame = 82;
				_hollisterGesture = false;
			}
			break;
		}
		case 49:
		case 58:
		case 81:
		case 162:
		case 229: frame = 0; break;
		case 180:
		case 181:
			if (_hollisterWait) {
				--_hollisterWait;
				frame = frame == 180 ? 181 : 180;
			} else {
				frame = 182;
			}
			break;
		default: ++frame;
		}
		animationSound(12, frame, false);
		return;
	}

	// Once driving, Hollister follows a fixed sequence of left and right turns.
	static const byte turns[] = {1, 0, 1, 1, 0, 1, 0, 0, 1, 0};
	if (_hollisterReverse) {
		if (frame == 244 || frame == 250 || frame == 256 || frame == 276) {
			_steeringStep = (_steeringStep + 1) % ARRAYSIZE(turns);
			_hollisterReverse = false;
			frame = 235;
		} else {
			--frame;
		}
		return;
	}
	switch (frame) {
	case 235:
		if (_random.getRandomBit()) {
			frame = 236;
		} else {
			const bool left = turns[_steeringStep];
			const bool longTurn = !_hollisterGesture && _random.getRandomNumber(4) < 2;
			frame = longTurn ? (left ? 256 : 276) : (left ? 244 : 250);
			_hollisterGesture = longTurn || left;
		}
		break;
	case 242: frame = 235; break;
	case 248:
	case 254:
		if (!_random.getRandomNumber(4)) {
			_hollisterReverse = true;
			--frame;
		}
		break;
	case 264:
	case 284:
		if (!_random.getRandomNumber(2)) {
			_hollisterReverse = true;
			--frame;
		} else {
			++frame;
		}
		break;
	case 271:
	case 291: frame -= 7; break;
	default: ++frame;
	}
}

void RunawayEngine::drawRecreation() {
	const byte *flags = _state.flags;
	if (!_camera.y) {
		const uint blink = (_time % 3000) / kChapter2FrameTime;
		drawAnimation(16, blink < 3 ? blink : 0);
		drawAnimation(7, hasItem(kClips) ? 1 : 0);
		if (flags[kBoardState])
			drawAnimation(9, 0);
		if (flags[kHospitalPhase] == kMedicated)
			drawAnimation(27, _palmerFrame);
		else
			drawAnimation(18, _speaking && _npc ? 26 + mouthFrame() : _palmerFrame);
		drawAnimation(19, _palmerWindow);
		drawActor();
		drawAnimation(8, 0, true);
	} else {
		if (hasItem(kClips))
			drawAnimation(10, 0);
		if (flags[kHospitalPhase] != kMedicated) {
			const bool swapping = _animation == 23;
			if (swapping && _frame >= 13 && _frame <= 15) {
				// These frames omit the board that Brian is holding.
				drawAnimation(11, _npcFrame + (_npcFrame < 99 ? 201 : 110));
			} else {
				drawAnimation(11, _npcFrame);
				if (_npcFrame >= 235)
					drawAnimation(14, flags[kCutElastics] ? 1 : 0);
				else if (flags[kBoardState] == 3 || (swapping && _frame > 15))
					drawAnimation(13, _npcFrame);
			}
			drawAnimation(12, _hollisterFrame);
		}
		drawActor();
		drawAnimation(15, 0);
	}
}

void RunawayEngine::approachNice() {
	if (_state.position.x < 866)
		walkTo(797, 1187, 1);
	else
		walkTo(1029, 1203, 7);
}

void RunawayEngine::guardSuitcase(bool machete) {
	const uint row = machete ? 25 : 24;
	if (!machete && _state.flags[kNiceApproaches]) {
		walkInView(_state.position, runawayFacingTo(_state.position, Common::Point(900, 1160)));
		if (_random.getRandomNumber(11) < 5)
			speak(1010000 + 10 * _random.getRandomBit());
		else
			say(24, 2 + _random.getRandomBit());
		return;
	}
	walkInView(_state.position, machete ? runawayFacingTo(_state.position, Common::Point(900, 1160)) : 4);
	say(row, 0);
	approachNice();
	if (machete)
		walkInView(_state.position, 4);
	say(row, 1);
	if (_state.position.x == 797)
		walkTo(605, 1200, machete ? 4 : 0xff);
	else
		walkTo(1140, 1280, machete ? 4 : 0xff);
	if (machete)
		say(row, 2);
}

void RunawayEngine::moveNice() {
	if (!_state.flags[kGaveMint] || _state.flags[kBoardState] != 3)
		return;
	if (nearSuitcase(_state.position))
		walkTo(870, 1260, 3);
	walkTo(1661, 1239, 7);
	say(22, 3);
	playMovie("DATAVB01.000");
	_npcFrame = 235;
	_npcReverse = false;
	_ambience[1].stop();
	if (!loadWalkMap(kScene2080))
		fail("Cannot load the second recreation room map");
}

bool RunawayEngine::hasTakenMarker() const {
	return hasItem(kMarker) || _state.flags[kChuckState] == 2;
}

void RunawayEngine::bookmanAction(Verb verb) {
	byte *flags = _state.flags;
	if (verb == kLook) {
		if (flags[kSeenBookman] < 3) {
			say(46, flags[kSeenBookman]++);
		} else {
			const uint roll = _random.getRandomNumber(49);
			say(46, roll < 20 ? 0 : roll < 38 ? 2 : 1);
		}
	} else if (verb == kUse) {
		if (flags[kBookmanAction])
			say(39, _random.getRandomNumber(2));
		else
			say(47, 0);
		flags[kTriedBookman] = 1;
	} else if (flags[kTalkedToBookman] < 2) {
		say(48, flags[kTalkedToBookman]++);
	} else {
		// On the third attempt Brian turns away and answers for Mr. Bookman.
		const uint roll = flags[kTalkedToBookman] == 2 ? 40 : _random.getRandomNumber(49);
		flags[kTalkedToBookman] = 3;
		if (roll < 40) {
			say(46, roll < 20 ? 0 : 1);
			return;
		}
		say(48, 2);
		walkInView(_state.position, 0);
		playPlayerFrames(38, 42);
		_playerFrame = 42;
		say(48, 3);
		playPlayerFrames(42, 38);
		walkInView(_state.position, 4);
		say(48, 4);
	}
}

void RunawayEngine::visitWashroom() {
	byte &state = _state.flags[kRecreationState];
	const bool medicated = _state.flags[kHospitalPhase] == kMedicated;
	const bool first = state == kSeenRecreation;
	const bool repeat = state == kDeclinedWashroom;
	const uint roll = repeat && !medicated ? _random.getRandomNumber(99) : 0;
	if (!medicated && (first || (repeat && roll < 40))) {
		walkTo(680, 480, 1);
		// Frames 6-23 are Brian's mouth shapes as he addresses Palmer.
		animate(26, 0, 5, 25);
		animate(26, 6, 6, 25, lineId(34, 0));
		animate(26, 24, 58, 25);
		const uint remark = first && !_state.flags[kCasinoUnlocked] ? 1 : _random.getRandomNumberRng(2, 5);
		animate(26, 59, 59, 25, lineId(34, remark));
		animate(26, 59, 24, 25);
		animate(26, 6, 0, 25);
		walkTo(737, 505, 4);
		if (first)
			state = kVisitedWashroom;
		return;
	}

	walkInView(_state.position, runawayFacingTo(_state.position, Common::Point(695, 470)));
	const bool later = medicated ? !_random.getRandomBit() : repeat && roll < 70;
	if (later) {
		say(34, 8);
	} else {
		say(34, 6);
		if (roll < 85)
			say(34, 7);
	}
	if (!medicated)
		state = kDeclinedWashroom;
}

void RunawayEngine::recreationAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	if (spot == 37 && item != kFlashlight) {
		// The same ventilation hatch is visible from both sides of the room.
		const Common::Point hatch = _camera.y ? Common::Point(1050, 1010) : Common::Point(1285, 480);
		walkInView(_state.position, runawayFacingTo(_state.position, hatch));
		if (item) {
			speak(1017000);
		} else {
			byte &tried = flags[look ? kSeenRecreationHatch : kTriedRecreationHatch];
			say(look ? 83 : 84, flags[kCasinoHatch] && (!tried || _random.getRandomBit()));
			tried = flags[kCasinoHatch] != 0;
		}
		return;
	}
	if (item) {
		const bool person = spot == 3 || spot == 4 || (spot >= 16 && spot <= 18);
		if (isRecreationExit(spot)) {
			static const byte replies[] = {0, 2, 3, 4, 5};
			speak(277000 + 10 * replies[_random.getRandomNumber(ARRAYSIZE(replies) - 1)]);
		} else if (isRecreationRadiator(spot) && canDamageRadiator(item)) {
			inventoryLine(72, flags[kChuckState] != 0);
		} else if (isRecreationRadiator(spot) && (item == kBowl || item == kCandles) && flags[kHospitalPhase]) {
			inventoryLine(73, flags[kTriedMeltingWax]);
			flags[kTriedMeltingWax] = 1;
		} else if (person && (item == kMachete || item == kIronBar)) {
			refuseWeapon();
		} else if (item == kElastics && spot == 17) {
			say(71, 0);
		} else if (person && (item == kElastics || item == kTube || item == kShackles)) {
			inventoryLine(74, _random.getRandomBit());
		} else if (person && item == kVacuum) {
			refuseVacuum();
		} else if (person && item == kPhotocopy) {
			inventoryLine(82, _random.getRandomBit());
		} else if (person && spot != 3 && item == kFunnel) {
			inventoryLine(80, _random.getRandomBit());
		} else if ((spot == 19 || spot == 20) && item == kVacuum) {
			inventoryLine(83, 0);
		} else if (spot == 4 && item == kChips) {
			if (!flags[kCanGiveChips]) {
				inventoryLine(78, _random.getRandomBit());
			} else {
				say(75, 0);
				walkTo(922, 505, 1);
				giveChips();
			}
		} else if (spot == 18 && item == kMints) {
			if (flags[kGaveMint]) {
				say(31, _random.getRandomBit());
				return;
			}
			walkTo(1580, 1176, 7);
			playMovie("DATAVB02.000");
			flags[kGaveMint] = 1;
			flags[kPingPongAction] = 2;
			_hollisterFrame = 235;
			_hollisterGesture = false;
			updateAmbience();
			moveNice();
		} else if (spot == 21 && item == kBoard) {
			if (flags[kBoardState] < 2) {
				say(_restoredContent ? 22 : 20, 0);
				return;
			}
			if (flags[kBoardState] == 3) {
				if (!flags[kTriedBoardSwap] || _random.getRandomBit())
					say(22, 10);
				else
					speak(1014000 + 10 * _random.getRandomBit());
				flags[kTriedBoardSwap] = 1;
				return;
			}
			walkTo(797, 1187, 1);
			say(22, 1);
			// A skipped approach can leave Mr. Nice midway through reaching down.
			_npcFrame = _npcFrame < 99 ? 54 : 149;
			animate(23, 0, 25, 22);
			flags[kBoardState] = 3;
			flags[kExaminedBoard] = 0;
			if (_restoredContent)
				say(22, 2);
			moveNice();
		} else if (item == kMachete && spot == 20) {
			if (flags[kCutElastics]) {
				if (!flags[kTriedCutElastics] || _random.getRandomBit())
					say(28, 2);
				else
					speak(1011000 + 10 * _random.getRandomNumber(3));
				flags[kTriedCutElastics] = 1;
				return;
			}
			walkTo(1511, 1237, 0);
			say(28, 0);
			walkTo(1535, 1200);
			playMovieRange("DATAVB03.000", 1, 174);
			flags[kCutElastics] = 1;
			take(kElastics, lineId(28, 1));
			playMovieRange("DATAVB03.000", 175, 199);
			walkTo(1602, 1245, 4);
			_state.position = Common::Point(1590, 1205);
			_state.facing = 4;
			_walk.reset(_state.position);
		} else if (item == kMachete && spot == 19) {
			byte &tried = flags[kTriedSuitcase];
			if (tried < 5)
				++tried;
			if (tried == 1) {
				guardSuitcase(true);
			} else {
				walkInView(_state.position, runawayFacingTo(_state.position, Common::Point(900, 1160)));
				say(25, tried < 5 ? tried + 1 : 3 + _random.getRandomNumber(2));
			}
		} else if (spot == 19 || spot == 20) {
			speak(277040);
		} else if (spot == 11 && (item == kMachete || item == kForceps || item == kIronBar)) {
			say(80, 0);
		} else if (item == kMarker && spot == 21) {
			say(82, flags[kBoardState] < 2 ? _random.getRandomBit() : 2);
		} else if (item == kBoard && (spot == 16 || spot == 17)) {
			say(spot == 16 ? 69 : 70, 0);
		} else if (item == kCandles && spot == 18) {
			say(76, 0);
		} else if ((item == kMarker || item == kPen) && (spot == 32 || spot == 14 || spot == 23)) {
			say(spot != 32 ? 79 : item == kMarker ? 77 : 78, 0);
		} else if (spot == 3) {
			say(73, 0);
		} else if (spot >= 16 && spot <= 18) {
			speak(1022000);
		} else if (item == kFlashlight) {
			inventoryLine(89, _random.getRandomBit());
		} else if (spot == 26) {
			say(74, 0);
		} else if ((item == kChips || item == kFunnel) && spot != 4 && spot < 26) {
			inventoryLine(item == kChips ? 78 : 79, _random.getRandomBit());
		} else {
			refuse();
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look) {
			speak(1005000 + 10 * _random.getRandomNumber(2));
		} else {
			walkTo(1560, 615, 1);
			enter(kCorridor, Common::Point(578, 490), 4);
		}
		break;
	case 2:
		if (flags[kHospitalPhase]) {
			if (look) {
				say(3, flags[kHospitalPhase] == kMedicated ? 5 + flags[kKnowsPill] : !flags[kMetMickey] ? 2 : 3 + _random.getRandomBit());
			} else {
				walkTo(645, 480, 5);
				if (!flags[kMetMickey])
					say(4, 1);
				enter(kTelevision, Common::Point(), 0);
				talkToMickey();
				enter(kRecreation, Common::Point(675, 480), 2);
				walkTo(735, 501, 4);
			}
		} else if (look) {
			say(3, _random.getRandomBit());
		} else {
			walkTo(645, 480, 5);
			if (!flags[kSeenTV]) {
				say(4, 0);
				flags[kSeenTV] = 1;
			}
			enter(kTelevision, Common::Point(), 0);
			animate(5, 0, 10);
		}
		break;
	case 3:
		if (look)
			say(6, _random.getRandomNumber(4));
		else {
			walkTo(922, 505, 1);
			waitForPalmer();
			talkToPalmer();
		}
		break;
	case 4:
		if (look)
			say(8, flags[kCanGiveChips]);
		else {
			walkTo(922, 505, 1);
			talkToPalmer();
		}
		break;
	case 5:
		if (look) {
			say(10, (hasItem(kCandles) || flags[kBowlState]) ? 3 : _random.getRandomNumber(2));
		} else if (!hasItem(kCandles) && !flags[kBowlState]) {
			walkTo(890, 504, 0);
			say(11, 0);
			reachForItem(false);
			take(kCandles, lineId(11, 1));
			reachForItem(true);
		} else {
			say(11, 2);
		}
		break;
	case 6:
		if (look) {
			say(12, flags[kSeenBoards] ? _random.getRandomNumber(2) : 0);
			flags[kSeenBoards] = 1;
		} else if (!flags[kBoardState]) {
			walkTo(1361, 512, 0);
			say(13, 0);
			reachForItem(false);
			flags[kBoardState] = 1;
			take(kBoard, lineId(13, 1));
			reachForItem(true);
		} else {
			say(13, 2 + _random.getRandomBit());
		}
		break;
	case 7:
	case 22:
		if (look) {
			say(14, 0);
		} else {
			if (spot == 22)
				walkTo(167, 1273, 7);
			else
				walkTo(1468, 555, 1);
			say(15, 0);
			reachForItem(false);
			take(kClips, lineId(15, 1));
			reachForItem(true);
		}
		break;
	case 10:
		if (look)
			say(35, _random.getRandomNumber(2));
		else
			visitWashroom();
		break;
	case 11: say(look ? 36 : 37, look ? _random.getRandomNumber(2) : _random.getRandomBit()); break;
	case 12: say(look ? 38 : 39, _random.getRandomNumber(2)); break;
	case 13: say(look ? 40 : 41, _random.getRandomNumber(look ? 5 : 2)); break;
	case 14:
	case 23: say(look ? 42 : 43, _random.getRandomNumber(look ? 3 : 2)); break;
	case 16:
		if (look) {
			if (flags[kNiceApproaches] < 2)
				say(16, _random.getRandomBit());
			else if (flags[kBoardState] < 3)
				say(16, 1 + _random.getRandomBit());
			else
				say(16, _random.getRandomBit() ? 3 : 0);
		} else {
			byte &talked = flags[kTalkedToNice];
			if (talked < 4)
				++talked;
			if (talked == 3) {
				say(17, 2);
				approachNice();
				say(17, 3);
				const uint32 start = _system->getMillis();
				while (running() && _system->getMillis() - start < 2000 && !poll(false))
					tick();
				say(17, 4);
				walkInView(_state.position, 4);
			} else {
				walkInView(_state.position, runawayFacingTo(_state.position, Common::Point(900, 1160)));
				say(17, talked < 3 ? talked - 1 : _random.getRandomBit());
			}
		}
		break;
	case 17:
		say(look ? 18 : 19, look ? _random.getRandomBit() : 0);
		break;
	case 18:
		if (look) {
			if (!flags[kSeenHollister]) {
				say(29, 0);
				flags[kSeenHollister] = 1;
			} else if (!flags[kGaveMint]) {
				say(29, 1);
				say(29, 2);
			} else {
				say(29, flags[kBoardState] == 3 ? 5 : 3 + _random.getRandomBit());
			}
		} else {
			const Flag talked = flags[kGaveMint] ? kTalkedToDriver : kTalkedToHollister;
			const uint reasons = flags[kGaveMint] ? 4 : 3;
			if (!flags[talked]) {
				for (uint i = 0; i < reasons * 2; ++i)
					say(30, i);
				flags[talked] = 1;
			} else {
				say(30, 1 + 2 * _random.getRandomNumber(reasons - 1));
			}
		}
		break;
	case 19:
		if (look) {
			if (!flags[kNiceApproaches])
				say(23, _random.getRandomBit());
			else
				say(23, flags[kTriedSuitcase] ? 3 : 2);
		} else {
			guardSuitcase(false);
		}
		break;
	case 20: say(look ? 26 : 27, flags[kCutElastics] ? (look ? 2 : 1) : 0); break;
	case 21:
		if (look) {
			if (flags[kNiceApproaches] == 1) {
				say(20, 0);
			} else if (flags[kBoardState] < 3) {
				say(20, _random.getRandomNumber(2));
			} else if (_random.getRandomNumber(7) < 5) {
				say(20, 4);
			} else {
				say(20, 0);
				walkInView(_state.position, 4);
				say(20, 3);
			}
		} else {
			say(21, _random.getRandomBit());
		}
		break;
	case 25: say(look ? 44 : 45, look ? _random.getRandomNumber(2) : _random.getRandomBit()); break;
	case 26:
		bookmanAction(verb);
		break;
	case 27:
		if (look) {
			byte &seen = flags[kSeenChairs];
			say(49, seen < 5 ? seen++ : _random.getRandomNumberRng(1, 4));
		} else if (flags[kChairAction] == 1) {
			speak(1011000 + 10 * _random.getRandomNumber(3));
		} else {
			say(50, flags[kChairAction] ? flags[kChairAction] - 1 : 0);
		}
		break;
	case 28:
		if (look) {
			if (flags[kHospitalPhase] == kMedicated)
				say(51, 5 + _random.getRandomBit());
			else if (flags[kGaveMint])
				say(51, 2 + _random.getRandomNumber(2));
			else
				say(51, _random.getRandomBit());
		} else {
			const byte action = flags[kPingPongAction];
			say(52, action);
			// The Spanish release lacks the optional follow-up.
			if (action == 3 && _audio.findLine(lineId(52, 4)) >= 0 && _random.getRandomBit())
				say(52, 4);
		}
		break;
	case 31:
		if (!look && flags[kHospitalPhase] == kMedicated)
			say(32, 3 + (flags[kKnowsPill] && _random.getRandomBit()));
		else
			say(look ? 33 : 32, _random.getRandomNumber(2));
		break;
	case 32:
		if (look) {
			const uint roll = hasTakenMarker() ? _random.getRandomNumber(49) : 0;
			say(53, roll < 20 ? 0 : roll < 40 ? 1 : 2);
		} else if (!hasTakenMarker()) {
			walkTo(1445, 537, 1);
			speak(1005000 + 10 * _random.getRandomNumber(2));
			reachForItem(false);
			take(kMarker, lineId(54, 0));
			reachForItem(true);
		} else if (flags[kHospitalPhase]) {
			speak(1011010);
		} else {
			say(54, 1);
		}
		break;
	default:
		radiatorAction(look);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
