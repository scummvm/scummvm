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

const Room kScene2200 = {kPhotos, 1280, 720, 6, "RESOURCE.B20", 0, 3, 0};

void RunawayEngine::drawPhotos() {
	if (_animation == 5)
		drawAnimation(5, _frame);
}

void RunawayEngine::photoAction(byte spot, Verb verb, byte item) {
	if (spot == 15) {
		enter(kCorridor, Common::Point(1081, 546), 1);
		return;
	}
	if (!spot || spot > 14)
		return;
	const uint roll = _random.getRandomNumber(99);
	if (item == kMarker) {
		_markerActions &= ~(1 << spot);
		if (spot == 4) {
			if (_state.flags[kChuckState] == 1) {
				say(30, 10);
				markPortrait();
			} else if (!_state.flags[kChuckState]) {
				say(30, _state.flags[kTriedErniePhoto] && roll >= 20);
				_state.flags[kTriedErniePhoto] = 1;
			} else if (roll < 60) {
				speak(1014000 + 10 * _random.getRandomBit());
			} else {
				say(30, 30);
			}
			return;
		}

		// Several original handlers clear the caption flag before testing it,
		// leaving the portrait-specific replies unreachable.
		static const byte rows[] = {0, 33, 34, 35, 0, 36, 40, 29, 43, 42, 45, 42, 39, 41, 38};
		if (spot == 8 && !_restoredContent) {
			refuse();
		} else if (((spot <= 3 || spot == 14) && !_restoredContent) ||
				((spot == 5 || spot == 7) && roll >= 50) || (spot == 6 && roll < 33)) {
			speak(1011000 + 10 * _random.getRandomNumber(3));
		} else if (spot == 12 && _state.flags[kHospitalPhase]) {
			say(39, _state.flags[kCopiedTattoo] ? 2 : 1);
		} else {
			say(rows[spot], spot == 6 && roll >= 66);
		}
		return;
	}
	if (item == kPen) {
		say(32, _random.getRandomBit());
		return;
	}
	if (item) {
		refuse();
		return;
	}
	if (verb == kLook) {
		// The close-ups are stored in board order.
		static const byte portraits[] = {0, 0, 1, 6, 2, 7, 10, 9, 11, 12, 5, 4, 3, 8, 13};
		_animation = 5;
		_frame = portraits[spot];
		if (spot == 4 && _state.flags[kChuckState] == 2)
			_frame = 14;
		if (_state.flags[kHospitalPhase] && (spot == 4 || spot == 12))
			_frame = spot == 4 ? 15 : 17;
		uint row = 2 * spot;
		uint variant = 0;
		switch (spot) {
		case 1:
			if (_state.flags[kSeenOffice]) {
				variant = !_state.flags[kBennettPhoto] || roll >= 60 ? 2 : roll < 35 ? 0 : 1;
				_state.flags[kBennettPhoto] = 1;
			} else {
				variant = _random.getRandomBit() * (_demo ? 2 : 1);
			}
			break;
		case 2:
			if (_state.flags[kHospitalPhase] == kMedicated) {
				const bool asked = _state.flags[kAskedMickey];
				byte &seen = _state.flags[asked ? kPalmerPhotoAfterQuiz : kPalmerPhoto];
				variant = !seen || _random.getRandomNumber(99) < 70 ? (asked ? 4 : 3) : 2;
				seen = 1;
			} else {
				variant = !useFullHospitalActions() ? _random.getRandomBit() * 2 : roll < 40 ? 0 : roll < 80 ? 1 : 2;
			}
			break;
		case 6:
			if (_state.flags[kBrianPortrait] < 3)
				variant = _state.flags[kBrianPortrait]++;
			else
				variant = roll < 20 ? 0 : roll < 40 ? 1 : roll < 55 ? 2 : roll < 70 ? 3 : roll < 85 ? 4 : 5;
			break;
		case 7:
			variant = _random.getRandomNumber(_demo ? 2 : 3);
			if (_demo && variant)
				++variant;
			break;
		case 9:
		case 10:
			variant = _random.getRandomBit();
			if (useFullHospitalActions() && _random.getRandomNumber(99) < 40) {
				if (spot == 9 ? _state.flags[kGaveMint] : _state.flags[kBoardState] == 3) {
					row = 18;
					variant = 3;
				} else {
					variant = 2;
				}
			}
			break;
		case 12:
			if (_state.flags[kHospitalPhase])
				variant = _state.flags[kHospitalPhase] == kMedicated ? 4 : 2 + _random.getRandomBit();
			else
				variant = (_demo ? 10 : 0) + _random.getRandomBit();
			break;
		case 14:
			if (_demo && (!_restoredContent || !_state.flags[kQuickleState]))
				variant = _random.getRandomBit() ? 2 : 10;
			else
				variant = _random.getRandomNumber(2);
			break;
		default:
			variant = _random.getRandomNumber(2);
		}
		say(row, variant);
		_animation = -1;
	} else {
		// The same response can apply to several portraits. Row zero
		// selects one of Brian's standard refusals.
		struct Response {
			byte threshold, row, variant;
		};
		static const Response responses[14][4] = {
			{{35, 3, 0}, {60, 0, 0}, {100, 3, 1}},
			{{15, 3, 0}, {35, 0, 0}, {65, 3, 1}, {100, 5, 0}},
			{{40, 7, 0}, {75, 5, 0}, {90, 3, 0}, {100, 0, 0}},
			{{25, 3, 0}, {50, 0, 0}, {100, 9, 0}},
			{{25, 3, 0}, {50, 0, 0}, {100, 11, 0}},
			{{20, 3, 0}, {40, 0, 0}, {60, 9, 0}, {100, 13, 0}},
			{{35, 15, 0}, {55, 11, 0}, {100, 9, 0}},
			{{35, 17, 0}, {70, 17, 1}, {85, 3, 0}, {100, 0, 0}},
			{{25, 3, 0}, {50, 0, 0}, {100, 19, 0}},
			{{25, 3, 0}, {50, 0, 0}, {100, 19, 0}},
			{{50, 23, 0}, {75, 11, 0}, {100, 0, 0}},
			{{33, 25, 0}, {66, 25, 1}, {100, 0, 0}},
			// Junior's second reply (27, 1) is missing from the speech bank.
			{{75, 27, 0}, {100, 0, 0}},
			{{50, 29, 0}, {75, 3, 0}, {100, 0, 0}}
		};
		if (spot == 4 && _state.flags[kChuckState] == 2) {
			if (roll < 20)
				say(3, 0);
			else if (roll < 35)
				speak(1011000 + 10 * _random.getRandomNumber(3));
			else
				say(9, roll >= 65);
			return;
		}
		for (const Response &response : responses[spot - 1]) {
			if (roll >= response.threshold)
				continue;
			if (response.row && !(_demo && response.row == 25 && response.variant))
				say(response.row, response.variant);
			else
				speak(1011000 + _random.getRandomNumber(3) * 10);
			break;
		}
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
