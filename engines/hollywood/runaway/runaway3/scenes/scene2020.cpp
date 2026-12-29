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

const Room kScene2020 = {kCorridor, 2048, 720, 50, "RESOURCE.B02", 0, 1, 3};

void RunawayEngine::advanceCorridor() {
	if (_quicklePhase != kQuiet)
		advanceQuickle();
	if (_steamFrame && ++_steamFrame > 48)
		_steamFrame = 25;
	if (_state.flags[kHospitalPhase] == kMedicated)
		return;
	if (!_state.flags[kHospitalPhase] && _state.flags[kChuckState] == 2) {
		advanceFight();
	} else {
		advanceErnie();
		if (_state.flags[kChuckState] == 1)
			advanceChuck();
	}
}

void RunawayEngine::advanceErnie() {
	// Ernie alternates between playing Elvis Braining and looking up at Brian.
	if (!_busy && _corridorDelay)
		--_corridorDelay;
	switch (_npcFrame) {
	case 0:
		if (_busy || (_quicklePhase == kQuiet && _ambientLine >= 0))
			return;
		if (!_corridorDelay) {
			_npcFrame = 63;
			_corridorDelay = _random.getRandomNumberRng(36, 74) * 3;
			break;
		}
		if (_random.getRandomNumber(9))
			return;
		_npcFrame = _random.getRandomBit() ? 32 : 1;
		break;
	case 6: {
		const uint roll = _random.getRandomNumber(99);
		_npcFrame = _busy || roll < 60 ? 0 : roll < 75 ? 8 : roll < 90 ? 43 : 127;
		break;
	}
	case 30:
	case 62:
	case 100:
	case 144:
		_npcFrame = 0;
		break;
	case 32:
		if (_npcReverse) {
			_npcReverse = false;
			_npcFrame = 0;
		} else {
			++_npcFrame;
		}
		break;
	case 37:
		if (!_busy && _random.getRandomNumber(5))
			return;
		_npcReverse = true;
		--_npcFrame;
		break;
	case 102:
		if (_npcReverse) {
			_npcReverse = false;
			_npcFrame = 0;
			if (!_busy && _quicklePhase == kQuiet && _ambientLine < 0)
				startAmbientSpeech(99, 51 + _random.getRandomNumber(2));
		} else {
			++_npcFrame;
		}
		break;
	case 106:
		if (_npcReverse) {
			--_npcFrame;
		} else {
			_npcFrame = 107;
			if (!_busy && _quicklePhase == kQuiet && _ambientLine < 0)
				startAmbientSpeech(99, 50);
		}
		break;
	case 107:
		if (_ambientLine < 0 || _quicklePhase != kQuiet) {
			_npcReverse = true;
			--_npcFrame;
		}
		break;
	case 163:
		if (_npcReverse) {
			_npcFrame = 0;
			_npcReverse = false;
		} else {
			++_npcFrame;
		}
		break;
	case 170:
		return;
	case 208:
		_npcFrame = 170;
		break;
	default:
		if (_npcReverse)
			--_npcFrame;
		else
			++_npcFrame;
	}
	if (_npcFrame == 6)
		playEffect(76);
	else if (_npcFrame == 8 || _npcFrame == 43)
		playEffect(74);
	else if (_npcFrame == 127)
		playEffect(75);

	int variant = -1;
	if (_npcFrame == 12)
		variant = 1;
	else if (_npcFrame == 32)
		variant = 5;
	else if (_npcFrame == 46)
		variant = _random.getRandomBit();
	else if (_npcFrame == 128)
		variant = 2 + _random.getRandomBit();
	if (variant >= 0 && !_busy && _ambientLine < 0 && _quicklePhase == kQuiet) {
		const int index = _audio.findLine(lineId(57, variant));
		if (index >= 0)
			_audio.play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _ambientVoice, 190);
	}
}

void RunawayEngine::turnErnie(bool facingBrian) {
	const uint target = facingBrian ? 170 : 0;
	if (_npcFrame == target)
		return;
	_npcFrame = facingBrian ? 163 : 169;
	_npcReverse = !facingBrian;
	while (running() && _npcFrame != target && !poll(false))
		tick();
	_npcFrame = target;
	_npcReverse = false;
}

void RunawayEngine::advanceChuck() {
	// Two short hammering loops and a longer gesture with two resting poses.
	switch (_chuckFrame) {
	case 0:
		if (!_random.getRandomNumber(14)) {
			_chuckFrame = 1 + 8 * _random.getRandomNumber(2);
			_gestureRepeats = _random.getRandomNumber(4);
		}
		break;
	case 8:
	case 16:
		if (_gestureRepeats) {
			--_gestureRepeats;
			_chuckFrame -= 7;
		} else {
			_chuckFrame = 0;
		}
		break;
	case 21:
	case 25:
		if (!_chuckReverse) {
			if (_random.getRandomNumber(14))
				return;
			_chuckReverse = _chuckFrame == 25 || _random.getRandomBit();
		}
		_chuckFrame += _chuckReverse ? -1 : 1;
		break;
	default:
		if (_chuckReverse && _chuckFrame == 17) {
			_chuckFrame = 0;
			_chuckReverse = false;
		} else {
			_chuckFrame += _chuckReverse ? -1 : 1;
		}
	}
	if (_chuckFrame == 2 || _chuckFrame == 10)
		playEffect(85 + _random.getRandomBit());
}

void RunawayEngine::stopFightDialogue() {
	if (!_fightLine)
		return;
	_audio.stopSpeech();
	_subtitle.clear();
	_speaking = false;
	_fightLine = 0;
	_corridorDelay = _random.getRandomNumberRng(40, 59) * 1000 / kChapter2FrameTime;
}

void RunawayEngine::advanceFight() {
	// The argument continues in the background while Brian is free to move.
	if (_corridorDelay)
		--_corridorDelay;
	if (_fightLine && _time - _speechStart < _audio.lineDuration())
		return;
	if (_fightLine == 3) {
		stopFightDialogue();
		return;
	}
	if (!_corridorDelay && !_npcFrame && (!_busy || _fightLine) && _quicklePhase == kQuiet) {
		const int index = _audio.findLine(lineId(56, _fightLine * 10 + _random.getRandomNumber(3)));
		++_fightLine;
		if (index < 0 || !_audio.playLine(index, _subtitle)) {
			stopFightDialogue();
			return;
		}
		_speaking = _npc = true;
		_speechStart = _time;
		return;
	}
	switch (_npcFrame) {
	case 0:
		if (!_random.getRandomNumber(14)) {
			static const byte gestures[] = {1, 48, 15, 0};
			_npcFrame = gestures[_random.getRandomNumber(3)];
			_gestureRepeats = _random.getRandomNumber(4);
		}
		break;
	case 14:
	case 47:
	case 52:
		_npcFrame = 0;
		break;
	case 39:
		if (_gestureRepeats && _corridorDelay) {
			--_gestureRepeats;
			_npcFrame = 20;
		} else {
			_npcFrame = 40;
		}
		break;
	default:
		++_npcFrame;
	}
}

void RunawayEngine::drawCorridor() {
	// The background has open doorways. Each entrance has its own door track.
	if (_companion != 16 && _companion != 18)
		drawAnimation(16, 0);
	if (_companion != 5 && _companion != 7)
		drawAnimation(5, 0);
	if (_animation == 8)
		drawAnimation(9, _frame == 16 ? 17 : MAX<uint>(14, _frame));
	else if (_companion != 11 && _companion != 24)
		drawAnimation(11, 14);
	drawAnimation(19, 0);
	static const byte shaking[] = {0, 1, 1, 0, 1, 0, 1, 0};
	drawAnimation(48, shaking[_quickleFrame % ARRAYSIZE(shaking)]);
	const uint blink = (_time % 3000) / kChapter2FrameTime;
	drawAnimation(13, blink < 3 ? blink : 0);
	drawAnimation(14, blink < 3 ? blink : 0);

	if (_steamFrame)
		drawAnimation(27, _steamFrame);
	const byte phase = _state.flags[kHospitalPhase];
	const byte chuck = phase ? 0 : _state.flags[kChuckState];
	drawAnimation(25, phase ? 2 : chuck && !hasItem(kMarker) ? 1 : 0);
	if (chuck == 2 || phase == kMedicated) {
		drawAnimation(42, 0);
	} else {
		uint frame = _npcFrame;
		if (_quicklePhase == kQuiet && _ambientLine >= 0)
			frame = (frame == 107 ? 107 : 145) + mouthFrame(true);
		else if (_speaking && _npc && (_state.position.x > 1300 || _animation == 23 || frame == 170) && frame < 189)
			frame = (frame == 170 ? 170 : 145) + mouthFrame();
		drawAnimation(12, frame);
	}

	const bool inFront = _state.position.y >= (chuck == 2 ? 562 : 534);
	if (!inFront)
		drawActor();
	if (chuck) {
		if (chuck == 1)
			drawAnimation(38, _chuckFrame);
		else
			drawAnimation(39, _fightLine ? (_fightLine == 2 ? 71 : 53) + mouthFrame() : _npcFrame);
		const uint toolbox = _animation == 46 && _frame >= 9 && _frame <= 37 ? _frame : 36;
		drawAnimation(47, toolbox);
	}
	if (inFront)
		drawActor();
}

void RunawayEngine::faceCorridorSpot(byte spot) {
	// Brian must approach the middle of the hall to see objects at the
	// far end. Otherwise he just turns to look at the selected object.
	const bool left = spot == 3 || spot == 16 || spot == 4 || spot == 10;
	const Common::Point pos = _state.position;
	if (left && pos.x >= 1335) {
		walkTo(1280, 612, 7);
		return;
	}
	if (!left && spot != 7 && _maps[_mask[pos.y * _background.w + pos.x]] == 1) {
		walkTo(1280, 592, 1);
		return;
	}
	Common::Point target;
	switch (spot) {
	case 3:
	case 16: target = Common::Point(590, 475); break;
	case 4: target = Common::Point(800, 300); break;
	case 5: target = Common::Point(1485, 500); break;
	case 7: target = Common::Point(445, 365); break;
	case 10: target = Common::Point(1120, 520); break;
	case 11: target = Common::Point(1365, 520); break;
	case 12: target = Common::Point(1648, 470); break;
	default: return;
	}
	walkInView(pos, runawayFacingTo(pos, target));
}

void RunawayEngine::corridorAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	if (item) {
		if (spot == 10 && (item == kPhotocopy || item == kPen)) {
			faceCorridorSpot(spot);
			say(item == kPen ? 52 : 55, 0);
		} else if (spot == 12 && item == kIronBar) {
			faceCorridorSpot(spot);
			say(54, 0);
		} else if ((spot == 8 || spot == 11) && (item == kBowl || item == kCandles) && flags[kHospitalPhase]) {
			inventoryLine(73, flags[kTriedMeltingWax]);
			flags[kTriedMeltingWax] = 1;
		} else if (item == kWeight && spot == 8) {
			damageRadiator();
		} else if (item == kWeight && spot == 11) {
			faceCorridorSpot(spot);
			speak(flags[kChuckState] ? 272010 : 272000);
		} else if (item == kMarker && spot == 10) {
			faceCorridorSpot(spot);
			if (flags[kChuckState] == 1) {
				say(25, 10);
				walkTo(1081, 546, 1);
				enter(kPhotos, Common::Point(), 0);
				_held = kMarker;
			} else if (!flags[kChuckState] && _random.getRandomBit()) {
				speak(1012000);
			} else {
				say(25, flags[kChuckState] ? 30 : 0);
			}
		} else if (spot == 5 || spot == 6) {
			switch (item) {
			case kChips: inventoryLine(78, _random.getRandomBit()); break;
			case kFunnel: inventoryLine(80, _random.getRandomBit()); break;
			case kMachete:
				if (_demo)
					speak(274100);
				else
					refuseWeapon();
				break;
			case kTube:
			case kElastics: inventoryLine(74, _demo ? 20 : _random.getRandomBit()); break;
			default: speak(1022000); break;
			}
		} else if (spot <= 4 || (spot >= 14 && spot <= 16)) {
			speak(_random.getRandomBit() ? 1017000 : 1010000 + 10 * _random.getRandomBit());
		} else if (item == kChips || item == kFunnel) {
			inventoryLine(item == kChips ? 78 : 79, _random.getRandomBit());
		} else if (spot == 7) {
			say(53, 0);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			const uint roll = _random.getRandomNumber(3);
			say(2, !flags[kSeenRoom303] || roll == 0 ? 0 : roll == 3 ? 2 : 1);
			flags[kSeenRoom303] = 1;
		} else {
			talkToGabbo();
		}
		break;
	case 2:
		if (look) {
			if (flags[kCasinoUnlocked]) {
				const uint roll = _random.getRandomNumber(9);
				say(4, roll < 4 ? roll / 2 : roll < 7 ? 2 : 3);
			} else {
				say(4, _random.getRandomBit());
			}
			break;
		}
		walkTo(324, 520, 7);
		animate(4, 0, 22, 5);
		if (!flags[kBedroomState]) {
			flags[kBedroomState] = kEnteredBedroom;
			enter(kBedroom, Common::Point(523, 535), 7);
			playMovie("DATAVB04.000");
			animate(12);
			take(kFlower, lineId(90, 4));
			say(90, 5);
			say(91, 5, true);
		} else {
			enter(kBedroom, Common::Point(727, 1262), 4);
			if (!flags[kCasinoUnlocked]) {
				static const byte poses[] = {10, 20, 81, 91, 116, 120, 118};
				_npcFrame = poses[_random.getRandomNumber(ARRAYSIZE(poses) - 1)];
			}
			animate(8);
			if (flags[kHospitalPhase] && flags[kBedroomState] == kEnteredBedroom) {
				walkTo(570, 1356, 7);
				say(0, 0);
				flags[kBedroomState] = kIntroducedMime;
			}
		}
		break;
	case 3:
	case 16:
		if (_demo || look) {
			faceCorridorSpot(spot);
			const bool describe = _demo ? look : flags[kRecreationState] != 0;
			const uint variant = _restoredContent && describe ? _random.getRandomNumber(3) : 0;
			// The group therapy remark continues the description of the room.
			if (variant == 1)
				say(6, 0);
			say(6, variant);
		} else {
			walkTo(690, 454, 7);
			enterRecreation(spot == 16);
		}
		break;
	case 4: {
		if (!look && flags[kCasinoUnlocked]) {
			walkTo(798, 496, 1);
			animate(8);
			enter(kCasino, Common::Point(199, 581), 3);
			animate(12);
			break;
		}
		const Flag flag = look ? kSeenCasino : kTriedCasino;
		if (_demo) {
			say(look ? 8 : 7, flags[flag] && _random.getRandomBit() ? 2 : 10);
		} else if (look) {
			walkTo(798, 496, 1);
			animate(40);
			const uint variant = flags[flag] < 2 ? flags[flag] : _random.getRandomNumber(3);
			if (flags[flag] < 2)
				++flags[flag];
			playMovie("DATAVB13.000", 0, lineId(8, variant));
			animate(40, 7, 0);
			break;
		} else {
			faceCorridorSpot(spot);
			say(7, flags[flag] ? _random.getRandomNumber(2) : 0);
		}
		flags[flag] = 1;
		break;
	}
	case 5:
		if (look) {
			faceCorridorSpot(spot);
			say(9, _random.getRandomNumber(3));
		} else {
			talkToErnie();
		}
		break;
	case 6:
		if (look)
			say(13, _random.getRandomBit());
		else
			talkToChuck();
		break;
	case 7:
		if (look) {
			say(26, flags[kToolboxState] ? _random.getRandomBit() : 0);
			if (!flags[kToolboxState])
				flags[kToolboxState] = 1;
		} else {
			takeTools();
		}
		break;
	case 9:
		if (look)
			say(17, _random.getRandomNumber(2));
		else
			talkToQuickle();
		break;
	case 8:
		if (look && flags[kChuckState] == 2 && !flags[kHospitalPhase]) {
			const uint roll = _random.getRandomNumber(99);
			if (!flags[kSeenChucksRadiator] || roll < 50)
				say(20, 0);
			else
				inventoryLine(70, roll < 70 ? 1 : roll < 85 ? 3 : 4);
			flags[kSeenChucksRadiator] = 1;
		} else if (look) {
			inventoryLine(70, flags[kChuckState] != 0);
		} else if (flags[kChuckState] == 1) {
			say(21, 2);
		} else if (flags[kChuckState] || _radiatorAction) {
			radiatorAction(false);
		} else {
			if (_quicklePhase == kComplaint || _quicklePhase == kChant)
				say(21, 1);
			say(21, 0);
		}
		break;
	case 11:
		faceCorridorSpot(spot);
		radiatorAction(look);
		break;
	case 10:
		if (look) {
			walkTo(1081, 546, 1);
			enter(kPhotos, Common::Point(), 0);
			if (!flags[kSeenPhotos]) {
				flags[kSeenPhotos] = 1;
				say(0, 0);
			}
		} else {
			faceCorridorSpot(spot);
			if (_demo) {
				// Moving the board in the full game reveals who took the key.
				if (_restoredContent)
					say(24, _photoBoardAction ? 1 + _random.getRandomBit() : 3);
				else
					say(24, 2 + _random.getRandomBit());
			} else if (!flags[kCasinoUnlocked] && flags[kUsedPhotoBoard] < 2) {
				say(24, flags[kUsedPhotoBoard]);
				++flags[kUsedPhotoBoard];
				_photoBoardAction = 1;
			} else if (!_photoBoardAction) {
				say(24, flags[kCasinoUnlocked] ? 3 : 0);
			} else {
				say(24, _random.getRandomNumber(3) ? 2 : 1);
			}
		}
		break;
	case 12:
		faceCorridorSpot(spot);
		if (!look) {
			say(29, _random.getRandomNumber(2));
		} else if (!useFullHospitalActions()) {
			say(28, 2 + _random.getRandomBit());
		} else if (flags[kSeenSecurityDoor] < 4) {
			say(28, flags[kSeenSecurityDoor]);
			++flags[kSeenSecurityDoor];
		} else {
			say(28, MIN<uint>(3, _random.getRandomNumber(9)));
		}
		break;
	case 13:
		if (look) {
			say(30, flags[kSeenKeypad] && _random.getRandomBit() ? 1 + _random.getRandomBit() : 0);
			flags[kSeenKeypad] = 1;
		} else {
			walkTo(1727, 469, 0);
			if (!flags[kTriedKeypad])
				say(31, 0);
			animate(45);
			say(31, 1 + _random.getRandomNumber(2), true);
			flags[kTriedKeypad] = 1;
		}
		break;
	case 14:
		if (!flags[kSeenRoom301]) {
			say(32, 0);
			say(32, 1);
			flags[kSeenRoom301] = 1;
			if (!look) {
				walkInView(_state.position, 4);
				say(33, 0);
			}
		} else if (look) {
			say(32, 2 * _random.getRandomBit());
		} else {
			say(33, 1 + _random.getRandomBit());
		}
		break;
	case 15:
		if (!flags[kSeenRoom302]) {
			say(look ? 34 : 35, 0);
			say(34, 1);
			flags[kSeenRoom302] = 1;
		} else if (look) {
			const uint roll = _random.getRandomNumber(54);
			say(34, roll < 25 ? 0 : roll < 44 ? 1 : 2);
		} else {
			const uint roll = _random.getRandomNumber(9);
			if (roll < 3)
				say(33, 1);
			else
				say(35, roll < 7 ? 2 : 3);
		}
		break;
	case 17:
		// In the released demo room 305 stays empty. The questions,
		// protests and door animation are all still in the archives.
		if (!useFullHospitalActions()) {
			say(look ? 17 : 18, look ? 10 + _random.getRandomBit() : 10);
		} else if (look) {
			say(17, _random.getRandomNumber(2));
		} else {
			say(18, 0);
			if (!flags[kQuickleState])
				flags[kQuickleState] = 1;
		}
		break;
	default:
		refuse();
	}
}

void RunawayEngine::advanceQuickle() {
	// Quickle bangs on the door in two groups of four, with a chant between them.
	// During the successful action Brian's blows drive the knocks instead.
	if (_quicklePhase == kStriking) {
		if (_quickleFrame && ++_quickleFrame == 8)
			_quickleFrame = 0;
		return;
	}
	if (_ambientLine >= 0)
		return;
	if (_quicklePhase == kComplaint) {
		if (_busy && _state.position == Common::Point(248, 543))
			return;
		_quicklePhase = kFirstKnocks;
	} else if (_quicklePhase == kChant) {
		_quicklePhase = kLastKnocks;
	}
	if (_quickleFrame % 8 == 0)
		playEffect(45 + _random.getRandomBit());
	if (++_quickleFrame < 32)
		return;
	_quickleFrame = 0;
	if (_quicklePhase == kFirstKnocks) {
		_quicklePhase = kChant;
		// 95.47 has no speech record.
		_quickleChant = 40 + _random.getRandomNumber(6);
		startAmbientSpeech(95, _quickleChant);
	} else {
		_quicklePhase = kQuiet;
		if (!_busy && _state.flags[kHospitalPhase] != kMedicated &&
				(_state.flags[kHospitalPhase] || !_state.flags[kChuckState]) && _random.getRandomBit()) {
			_npcFrame = 102;
			_npcReverse = false;
		}
	}
}

void RunawayEngine::talkToQuickle() {
	if (_quicklePhase != kQuiet) {
		say(19, 0);
		return;
	}
	walkTo(459, 488, 7);
	_quickleChant = 0;
	// State 1 reveals the door. The following eight visits have different question pools.
	byte &state = _state.flags[kQuickleState];
	if (state < 2)
		state = 2;
	else if (state < 9)
		++state;
	if (state == 2) {
		say(90, 0);
		say(91, 0, true);
		const int choice = choose({{90, 1}, {92, 0}, {92, 1}});
		if (choice < 0) {
			if (hasRestoredLines(lineId(98, 0)))
				say(98, 0);
			return;
		}
		if (choice == 2) {
			say(93, 1, true);
			return;
		}
		if (choice == 1) {
			_quicklePhase = kComplaint;
			startAmbientSpeech(93, 0);
			return;
		}
	} else {
		say(90, 1 + _random.getRandomNumber(2));
	}
	askQuickle(state - 1);
}

void RunawayEngine::askQuickle(uint visit) {
	Common::Array<byte> groups[] = {{0, 1, 2, 3}, {10, 11, 12, 13}, {20, 21, 22}, {25, 26, 27}, {35}, {36}};
	bool enabled[37] = {};
	auto pick = [&](uint group) {
		Common::Array<byte> &pool = groups[group];
		if (!pool.empty())
			enabled[pool.remove_at(_random.getRandomNumber(pool.size() - 1))] = true;
	};
	if (visit <= 2) {
		for (uint i = 0; i < 3; ++i)
			pick(visit - 1);
	} else if (visit == 8) {
		for (uint i = 0; i < 3; ++i)
			pick(_random.getRandomNumber(5));
	} else {
		pick(_random.getRandomBit());
		if (visit != 5)
			pick(_random.getRandomBit());
		if (visit == 3 || visit == 5)
			pick(2);
		if (visit == 4 || visit == 5)
			pick(3);
		if (visit == 6 || visit == 7)
			pick(visit == 6 ? 4 : 5);
	}

	Common::Array<Choice> topics;
	for (uint i = 0; i < ARRAYSIZE(enabled); ++i) {
		if (enabled[i])
			topics.push_back({94, i});
	}
	const uint goodbye = _random.getRandomNumber(2);
	topics.push_back(goodbye == 2 ? Choice(92, 1) : Choice(94, 37 + goodbye));
	while (running()) {
		const int choice = choose(topics);
		if (choice < 0) {
			if (hasRestoredLines(lineId(98, 0)))
				say(98, 0);
			return;
		}
		const Choice topic = topics.remove_at(choice);
		if (topic.row == 92 || topic.variant >= 37) {
			say(93, 1, true);
			return;
		}
		// Quickle agrees with Brian on this one and never raises his voice.
		if (topic.variant == 27) {
			say(95, 27, true);
			say(94, 28);
			say(95, 28, true);
			continue;
		}
		_quicklePhase = kComplaint;
		startAmbientSpeech(95, topic.variant);
		return;
	}
}

void RunawayEngine::damageRadiator() {
	byte *flags = _state.flags;
	if (flags[kChuckState] == 1) {
		say(22, 70);
		return;
	}
	if (flags[kChuckState] == 2) {
		inventoryLine(72, 1);
		return;
	}
	const bool distracted = _quicklePhase != kQuiet;
	walkTo(248, 543, 7);
	if (!flags[kCasinoHatch]) {
		// The original shares this counter with examining Chuck's toolbox.
		byte &tools = flags[kToolboxState];
		say(22, tools < 2 ? tools : _random.getRandomNumber(3) != 0);
		if (tools < 2)
			++tools;
		return;
	}
	if (_quicklePhase == kQuiet || (_quicklePhase == kComplaint && _ambientLine < 0)) {
		if (distracted) {
			say(22, 10 + _random.getRandomBit());
			if (_quicklePhase == kComplaint)
				_quicklePhase = kFirstKnocks;
		} else if (!flags[kTriedUnmaskedHit]) {
			say(22, 2);
			animate(22, 65, 46);
			animate(22, 47, 53);
			_animation = 22;
			_frame = 53;
			say(22, 3, true);
			animate(22, 54, 65);
			say(22, 4, true);
			walkInView(_state.position, 4);
			say(22, 5);
			flags[kTriedUnmaskedHit] = 1;
		} else {
			say(22, 6);
		}
		return;
	}

	const bool late = _quicklePhase != kComplaint;
	if (!late)
		_quicklePhase = kStriking;
	animate(22, 0, 12);
	_animation = 22;
	_frame = 12;
	if (late) {
		// If he is already finishing the last knocks, Brian asks him to repeat the chant.
		const bool repeat = _quicklePhase == kLastKnocks || _quicklePhase == kQuiet;
		while (running() && _quicklePhase != kQuiet && (repeat || _quicklePhase != kLastKnocks) && !poll(false))
			tick();
		if (repeat) {
			say(22, 20);
			say(95, _quickleChant, true);
		}
	} else if (hasTakenMarker()) {
		while (running() && _ambientLine >= 0 && !poll(false))
			tick();
	}
	_quicklePhase = kStriking;
	_quickleFrame = 0;
	animate(22, 13, 48);
	_steamFrame = 1;
	animate(22, 49);
	say(22, 30);
	stopAmbientSpeech();
	_quicklePhase = kQuiet;
	_quickleFrame = 0;
	walkTo(798, 496, 1);
	animate(23, 0, 13, 24);
	_animation = 23;
	_companion = 24;
	_frame = 13;
	say(22, 31);
	turnErnie(true);
	say(22, 32, true);
	animate(23, 14, 69, 24);
	flags[kChuckState] = 1;
	watchRepairs();
}

void RunawayEngine::talkToChuck() {
	byte &talked = _state.flags[kTalkedToChuck];
	const uint variant = 2 * (talked < 2 ? talked : MIN<uint>(2, _random.getRandomNumber(4)));
	if (talked < 2)
		++talked;
	if (variant == 4) {
		walkInView(_state.position, 4);
		say(14, 4);
		return;
	}
	walkTo(353, 527, 5);
	say(14, variant);
	say(14, variant + 1, true);
}

void RunawayEngine::markPortrait() {
	enter(kCorridor, Common::Point(1081, 547), 1);
	animate(43, 0, 48);
	_animation = 43;
	_frame = 48;
	say(30, 20);
	say(30, 21);
	removeItem(kMarker);
	animate(43, 52);
	playMovie("DATAVB08.000");
	walkTo(1581, 522, 7);
	say(0, 20);
	turnErnie(true);
	say(0, 23, true);
	say(0, 24);
	playMovie("DATAVB09.000");
	_state.flags[kChuckState] = 2;
	_npcFrame = _gestureRepeats = 0;
	_corridorDelay = _random.getRandomNumberRng(1, 30) * 1000 / kChapter2FrameTime;
	if (!loadWalkMap(kScene2020))
		fail("Cannot load the corridor map after the fight");
	_state.position = Common::Point(1493, 496);
	_state.facing = 3;
	_walk.reset(_state.position);
	updateCamera();
	animate(49);
}

void RunawayEngine::takeTools() {
	byte &tools = _state.flags[kToolboxState];
	if (_state.flags[kChuckState] != 2) {
		faceCorridorSpot(7);
		if (!tools)
			say(26, 0);
		if (tools < 3)
			walkInView(_state.position, 4);
		say(27, tools < 3 ? 0 : 10);
		tools = 3;
		return;
	}
	walkTo(288, 588, 7);
	if (!tools)
		say(26, 0);
	animate(46, 0, 30);
	take(kPlans, lineId(27, 20));
	take(kFlashlight, lineId(27, 21));
	animate(46, 33, 64);
	finishChapter2();
}

void RunawayEngine::talkToErnie() {
	walkTo(1581, 522, 7);
	_ambientVoice.stop();
	byte &ernie = _state.flags[kErnieState];
	_npcFrame = 0;
	_npcReverse = false;
	if (!_demo && !ernie) {
		say(80, 0);
		say(81, 0, true);
		turnErnie(true);
		say(81, 1, true);
		say(80, 2);
		turnErnie(false);
		say(81, 2, true);
		say(81, 3, true);
	} else {
		const bool shortGreeting = _random.getRandomBit();
		say(80, shortGreeting && hasRestoredLines(lineId(80, 5)) ? 5 : 0);
		say(81, shortGreeting ? 5 : 3, true);
	}
	if (!ernie)
		ernie = 1;
	byte *flags = _state.flags;
	Common::Array<Choice> options = {{82, 0}};
	if (flags[kHospitalPhase]) {
		if (!flags[kAskedErnieChuck] || !flags[kSeenOffice])
			options.push_back({82, 20});
		if (flags[kSeenOffice] && flags[kVacuumState] != 2)
			options.push_back({82, 22});
		if (flags[kVacuumState] == 2)
			options.push_back({82, flags[kAskedOfficeColor] ? 25u : 24u});
		options.push_back({82, 34 + _random.getRandomBit()});
	} else {
		options.push_back({82, ernie == 2 ? 12u : 10u});
		options.push_back({82, _random.getRandomBit() ? 32u : 30u});
	}
	options.push_back({82, 40 + _random.getRandomBit()});
	while (running()) {
		const int choice = choose(options);
		if (choice < 0) {
			say(88, 0);
			say(89, 0, true);
			break;
		}
		const uint variant = options[choice].variant;
		options.remove_at(choice);
		if (variant != 12 && variant != 20 && variant != 22)
			say(83, variant, true);
		if (variant >= 40)
			break;
		switch (variant) {
		case 0:
			askAboutPatients();
			break;
		case 10:
			turnErnie(false);
			say(83, 11, true);
			ernie = 2;
			break;
		case 12: {
			const uint roll = _random.getRandomNumber(6);
			say(83, roll < 6 ? 12 + roll / 2 : 11, true);
			break;
		}
		case 20:
			if (!flags[kAskedErnieChuck]) {
				say(83, 20, true);
				say(82, 21);
				flags[kAskedErnieChuck] = 1;
			}
			say(83, 21, true);
			break;
		case 22:
			if (!flags[kAskedErnieBennett] || _random.getRandomNumber(9) < 3)
				say(83, 22, true);
			flags[kAskedErnieBennett] = 1;
			say(83, 23, true);
			break;
		case 24:
			flags[kAskedOfficeColor] = 1;
			if (choose({{84, 10}, {84, 11}, {84, 12}, {84, 13}}) >= 0)
				say(85, 13, true);
			break;
		case 30:
		case 32:
			say(83, variant + 1, true);
			break;
		}
	}
	turnErnie(false);
}

void RunawayEngine::askAboutPatients() {
	int group = choose({{84, 0}, {84, 1}, {84, 2}});
	if (group < 0 || group == 2)
		return;
	say(85, 0, true);

	// Only a selection of staff and patients is offered in each conversation.
	Common::Array<Choice> topics[2];
	topics[0] = {{86, 0}, {86, 3}, {86, 4 + _random.getRandomNumber(2)}};
	topics[1] = {{86, 20}, {86, 21}};
	if (_state.flags[kBedroomState])
		topics[1].push_back({86, 22});
	if (_state.flags[kSeenRoom302])
		topics[1].push_back({86, 26});
	topics[group].push_back({86, group ? 28u : 7u});
	for (auto &list : topics)
		list.push_back({86, 8});
	while (running()) {
		const int choice = choose(topics[group]);
		if (choice < 0)
			return;
		const uint variant = topics[group].remove_at(choice).variant;
		if (variant == 0) {
			byte &doctors = _state.flags[kAskedDoctors];
			say(87, doctors < 2 ? ++doctors : 1 + _random.getRandomBit(), true);
		} else {
			say(87, variant, true);
		}
		if (variant == 8)
			return;
		if (variant == 3 || variant == 5) {
			_npcFrame = 189;
			say(83, 26, true);
			turnErnie(false);
		}
		if (variant == 7 || variant == 28)
			group = 1 - group;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
