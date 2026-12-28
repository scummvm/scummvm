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

const Room kScene2110 = {kOffice, 1280, 720, 10, "RESOURCE.B11", 0, 1, 0};

void RunawayEngine::enterOffice() {
	enter(kOffice, Common::Point(), 0);
	if (!_state.flags[kSeenOffice]) {
		playMovie("DATAVB22.000");
		_state.flags[kSeenOffice] = 1;
	}
}

void RunawayEngine::advanceOffice() {
	if (_animation >= 0)
		return;
	// The cup is off the desk from frame 56 until Bennett puts it back
	// at frame 75. He can only reach for it from the forward-facing pose.
	if (_npcFrame < 48)
		_officeCoffee -= MIN<uint>(_officeCoffee, kChapter2FrameTime);
	if (_npcFrame < 19 || (_npcFrame >= 26 && _npcFrame < 42) || _npcFrame >= 48)
		_officeTurn -= MIN<uint>(_officeTurn, kChapter2FrameTime);
	if (_npcFrame < 65 || _npcFrame > 81)
		_officeIdle += kChapter2FrameTime;
	if (!_busy && _officeIdle >= 46000) {
		_officeIdle = 0;
		_busy = true;
		officeCloseup(40, 0);
		_busy = false;
		return;
	}
	if (_officePause) {
		--_officePause;
		return;
	}

	// The two poses each have two patterns of small movements. Only
	// count steps while Bennett is at rest, between the gestures.
	if (_npcFrame == 0 || _npcFrame == 26) {
		const bool turned = _npcFrame == 26;
		if (!turned && !_officeCoffee) {
			_npcFrame = 48;
			_officeCoffee = _random.getRandomNumberRng(21, 49) * 1000;
		} else if (!_officeTurn) {
			_npcFrame = turned ? 42 : 19;
			_officeTurn = _random.getRandomNumberRng(16, 74) * 1000;
			_officeSequence = (turned ? 0 : 2) + _random.getRandomBit();
			_officeStep = 0;
		} else {
			static const byte lengths[] = {121, 63, 17, 18};
			if (++_officeStep >= lengths[_officeSequence]) {
				_officeSequence = (turned ? 2 : 0) + _random.getRandomBit();
				_officeStep = 0;
			}
			static const struct {
				byte sequence, step, frame;
			} gestures[] = {
				{0, 2, 1}, {0, 15, 16}, {0, 22, 16}, {0, 29, 16}, {0, 45, 1}, {0, 61, 16},
				{0, 68, 16}, {0, 81, 1}, {0, 94, 16}, {0, 101, 16}, {0, 108, 1},
				{1, 1, 1}, {1, 14, 1}, {1, 27, 16}, {1, 34, 16}, {1, 50, 1},
				{2, 1, 27}, {2, 2, 27}, {2, 3, 27}, {2, 4, 27}, {2, 5, 39}, {2, 10, 27},
				{2, 11, 27}, {2, 12, 39}, {2, 13, 27}, {2, 14, 27}, {2, 15, 27},
				{3, 1, 39}, {3, 2, 27}, {3, 3, 27}, {3, 6, 27}, {3, 7, 27}, {3, 10, 39},
				{3, 11, 27}, {3, 12, 27}, {3, 13, 27}, {3, 16, 27}, {3, 17, 27}
			};
			for (const auto &gesture : gestures) {
				if (_officeSequence == gesture.sequence && _officeStep == gesture.step) {
					_npcFrame = gesture.frame;
					break;
				}
			}
		}
		animationSound(6, _npcFrame, false);
		return;
	}

	switch (_npcFrame) {
	case 14:
	case 17:
	case 46:
	case 81:
		_npcFrame = 0;
		break;
	case 38:
		_npcFrame = 26;
		break;
	case 40:
		if (!_random.getRandomNumber(24))
			_npcFrame = 26;
		break;
	case 64:
		_npcFrame = 65;
		_officePause = 3;
		break;
	case 65:
		_npcFrame = 68;
		break;
	default:
		++_npcFrame;
		break;
	}
	animationSound(6, _npcFrame, false);
}

void RunawayEngine::drawOffice() {
	drawAnimation(4, _animation == 9 ? 24 - _frame : _animation == 8 ? 24 : 0);
	if (_animation == 8) {
		drawAnimation(8, _frame);
	} else if (_animation == 9) {
		drawAnimation(9, _frame);
	} else if (_animation == 6) {
		drawAnimation(6, _frame + (_frame == 92 && _speaking ? mouthFrame() : 0));
	} else {
		drawAnimation(6, _npcFrame);
		if (_animation == 5)
			drawAnimation(_animation, _frame);
	}
}

void RunawayEngine::officeCloseup(uint row, uint variant) {
	// Brian continues speaking over the cut to the office.
	const int index = _audio.findLine(lineId(row, variant));
	_npc = false;
	_speaking = index >= 0 && _audio.playLine(index, _subtitle);
	_speechStart = _system->getMillis();
	const uint delay = row == 4 || row == 5 ? 1000 + 1000 * _random.getRandomBit() : 0;
	while (running() && _speaking && _system->getMillis() - _speechStart < delay) {
		if (poll(false)) {
			_audio.stopSpeech();
			_speaking = false;
			_subtitle.clear();
			return;
		}
		tick();
	}
	playMovieRange("DATAVB20.000", 186, 234);
	finishSpeech();
}

void RunawayEngine::takeCoffee() {
	byte &vacuum = _state.flags[kVacuumState];
	if (!vacuum) {
		say(22, _random.getRandomBit());
		return;
	}
	if (vacuum == 2) {
		if (_random.getRandomBit())
			say(22, 10);
		else
			speak(1014000 + 10 * _random.getRandomBit());
		return;
	}

	playEffect(181);
	speak(1007000 + 10 * _random.getRandomBit());
	say(22, 2);
	_npcFrame = _officePause = _officeSequence = _officeStep = 0;
	playMovieRange("DATAVB20.000", 1, 82);
	playEffect(184);
	animate(5, 30, 45);
	playMovieRange("DATAVB20.000", 531, 642);
	animate(5, 56, 56);
	animate(5, 61, 107);
	// The empty cup has its own reaction instead of the usual sip.
	animate(6, 48, 65);
	animate(6, 84, 91);
	playEffect(183);
	_animation = 6;
	_frame = 92;
	say(22, 50, true);
	animate(6, 111, 120);
	animate(6, 121, -1, -1, lineId(22, 51));
	playEffect(78);
	playMovieRange("DATAVB20.000", 84, 185);
	animate(8);
	playMovieRange("DATAVB20.000", 235, 376);
	playMovieRange("DATAVB20.000", 235, 530);
	// The two layers run in opposite directions as Brian closes the drawer.
	animate(9, 0, 24);
	officeCloseup(22, 52);
	_officeCoffee = _random.getRandomNumberRng(21, 49) * 1000;
	vacuum = 2;
	showKurgan(0);
	checkKurgan();
}

void RunawayEngine::officeAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const bool swapped = flags[kVacuumState] == 2;
	if (item) {
		if (spot == 3 && item == kVacuum)
			takeCoffee();
		else if (spot == 3 && item == kTube)
			say(39, 0);
		else if (spot == 3 && item == kPill)
			say(24, flags[kAskedMickey]);
		else if (spot == 2) {
			switch (item) {
			case kMachete: say(25, 0); break;
			case kShackles: say(26, 0); break;
			case kIronBar: say(7, 2 * _random.getRandomBit()); break;
			case kWeight: say(28, 0); break;
			case kKurganBody: say(36, 0); break;
			case kTube: inventoryLine(74, _random.getRandomBit()); break;
			case kFunnel: inventoryLine(80, _random.getRandomBit()); break;
			case kPhotocopy: inventoryLine(82, _random.getRandomBit()); break;
			case kVacuum: refuseVacuum(); break;
			default: speak(1022000); break;
			}
		} else if (item == kFlashlight) {
			inventoryLine(89, _random.getRandomBit());
		} else if (item == kVacuum) {
			inventoryLine(83, 0);
		} else if (item == kFunnel) {
			inventoryLine(79, _random.getRandomBit());
		} else if (spot == 1) {
			inventoryLine(77, 2 + _random.getRandomBit());
		} else {
			say(0, 90 + _random.getRandomNumber(4));
		}
		return;
	}
	auto tryObject = [&](Flag flag, uint row) {
		if (!flags[flag] || _random.getRandomBit())
			say(row, 0);
		else
			say(0, 90 + _random.getRandomNumber(4));
		flags[flag] = 1;
	};

	switch (spot) {
	case 1:
		if (look)
			say(2, _random.getRandomBit());
		else
			enterDucts(3);
		break;
	case 2:
		if (look) {
			byte &seen = flags[kSeenOfficeBennett];
			if (swapped) {
				const uint roll = seen == 5 ? _random.getRandomNumber(5) : 0;
				say(5, roll < 2 ? 5 : roll == 2 ? 0 : roll == 3 ? 3 : 4);
				seen = 5;
			} else if (seen < 4) {
				if (!seen)
					say(5, 0);
				++seen;
				if (seen <= 2)
					officeCloseup(5, seen);
				else
					say(5, seen);
			} else {
				const uint roll = _random.getRandomNumber(49);
				if (roll < 12) {
					say(5, 0);
					if (_random.getRandomBit())
						officeCloseup(5, 1);
				} else if (roll < 25) {
					officeCloseup(5, 2);
				} else {
					say(5, roll < 38 ? 3 : 4);
				}
			}
		} else if (verb == kTalk) {
			if (!swapped) {
				say(6, _random.getRandomBit());
			} else {
				const uint roll = flags[kTalkedAfterSwap] ? _random.getRandomNumber(3) : 2;
				say(6, MIN<uint>(roll, 2));
				flags[kTalkedAfterSwap] = 1;
			}
		} else {
			say(7, flags[kBennettAction]);
			flags[kTriedBennett] = 1;
		}
		break;
	case 3:
		if (swapped) {
			if (look || !flags[kTriedEmptyCup] || !_random.getRandomNumber(3))
				say(look ? 3 : 4, 3);
			else
				say(0, 90 + _random.getRandomNumber(4));
			if (!look)
				flags[kTriedEmptyCup] = 1;
		} else if (look) {
			byte &seen = flags[kSeenCoffee];
			const uint variant = seen < 2 ? seen : _random.getRandomBit();
			say(3, variant);
			if (variant && (seen < 2 || _random.getRandomBit()))
				say(3, 2);
			if (seen < 2)
				++seen;
		} else {
			byte &tried = flags[kTriedCoffeeCup];
			if (!tried || (tried == 2 && _random.getRandomBit())) {
				say(4, 0);
				if (!tried || _random.getRandomBit())
					officeCloseup(4, 1);
			} else {
				say(4, 2);
			}
			if (tried < 2)
				++tried;
		}
		break;
	case 4:
		if (!look) {
			tryObject(kTriedDiplomas, 9);
		} else if (swapped) {
			say(8, flags[kSeenDiplomas] != 3 || _random.getRandomNumber(4) < 3 ? 3 : 2);
			flags[kSeenDiplomas] = 3;
		} else if (flags[kSeenDiplomas] < 2) {
			say(8, flags[kSeenDiplomas]++);
		} else {
			const uint roll = _random.getRandomNumber(59);
			say(8, roll < 18 ? 0 : roll < 35 ? 1 : 2);
		}
		break;
	case 5:
		if (look) {
			const uint variant = swapped ? 3 + _random.getRandomBit() : (flags[kSeenFilingCabinet] && _random.getRandomBit());
			say(10, variant);
			flags[kSeenFilingCabinet] = 1;
		} else if (swapped) {
			speak(1014000 + 10 * _random.getRandomBit());
		} else {
			tryObject(kTriedCabinet, 11);
		}
		break;
	case 6:
		if (look) {
			repeatLine(kSeenOfficePainting, 14, 3);
		} else if (!flags[kPaintingAction]) {
			say(15, 0);
			flags[kTriedPainting] = 1;
		} else if (_random.getRandomBit()) {
			say(0, 90 + _random.getRandomNumber(4));
		} else {
			speak(1024000);
		}
		break;
	case 7:
		if (look) {
			say(16, _random.getRandomBit());
		} else {
			const uint roll = flags[kTriedCouch] ? _random.getRandomNumber(69) : 20;
			if (roll < 20)
				speak(1024000);
			else if (roll < 45)
				say(17, 0);
			else
				say(0, 90 + _random.getRandomNumber(4));
			flags[kTriedCouch] = 1;
		}
		break;
	case 8:
		if (!look) {
			tryObject(kTriedCamera, 19);
		} else if (!flags[kSeenCamera] || _random.getRandomBit()) {
			say(18, 0);
			if (!flags[kSeenCamera] || _random.getRandomBit())
				say(18, 1);
			flags[kSeenCamera] = 1;
		} else {
			say(18, 2 + _random.getRandomBit());
		}
		break;
	case 9:
		if (look) {
			byte &seen = flags[kSeenBust];
			const uint variant = seen < 3 ? seen : 1 + _random.getRandomBit();
			say(20, variant);
			if (variant == 2 && (seen < 3 || _random.getRandomBit()))
				say(20, 3);
			if (seen < 3)
				++seen;
		} else {
			tryObject(kTriedBust, 21);
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
