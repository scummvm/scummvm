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

class Scene2200 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm, uint chunk) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 15 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte) const override { return true; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	uint exitCaption(byte spot) const override { return spot == 15 ? 15 : 0; }
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
};

static const Scene2200 kPhotosScene;

const Room kScene2200 = {kPhotos, 1280, 720, 6, "RESOURCE.B20", 0, 3, 0, kPhotosScene};

uint Scene2200::backgroundChunk(const RunawayEngine &vm, uint chunk) const {
	return vm._state.flags[kHospitalPhase] ? 2 : chunk;
}

void Scene2200::enter(RunawayEngine &vm, uint) const {
	vm.enter(kPhotos, Common::Point(), 0);
}

void Scene2200::draw(RunawayEngine &vm) const {
	if (vm._animation == 5)
		vm.drawAnimation(5, vm._frame);
}

void Scene2200::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	if (spot == 15) { // Leave the photo board.
		vm.enter(kCorridor);
		return;
	}
	if (!spot || spot > 14)
		return;
	const uint roll = vm._random.getRandomNumber(99);
	if (item == kMarker) { // Doodle on a portrait with the marker.
		vm._markerActions &= ~(1 << spot);
		if (spot == 4) { // Mark Ernie's portrait while Chuck is distracted.
			if (vm._state.flags[kChuckState] == 1) {
				vm.say(30, 10);
				vm.enter(kCorridor, kMarkPortrait);
			} else if (!vm._state.flags[kChuckState]) {
				vm.say(30, vm._state.flags[kTriedErniePhoto] && roll >= 20);
				vm._state.flags[kTriedErniePhoto] = 1;
			} else if (roll < 60) {
				vm.speak(1014000 + 10 * vm._random.getRandomBit());
			} else {
				vm.say(30, 30);
			}
			return;
		}

		// Several original handlers clear the caption flag before testing it,
		// leaving the portrait-specific replies unreachable.
		static const byte rows[] = {0, 33, 34, 35, 0, 36, 40, 29, 43, 42, 45, 42, 39, 41, 38};
		if (spot == 8 && !vm._restoredContent) { // Mark Marcelo's photo without restored content.
			vm.refuse();
		} else if (((spot <= 3 || spot == 14) && !vm._restoredContent) ||
				((spot == 5 || spot == 7) && roll >= 50) || (spot == 6 && roll < 33)) {
			vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
		} else if (spot == 12 && vm._state.flags[kHospitalPhase]) {
			// Mark Kurgan's photo before or after copying the tattoo.
			vm.say(39, vm._state.flags[kCopiedTattoo] ? 2 : 1);
		} else {
			vm.say(rows[spot], spot == 6 && roll >= 66);
		}
		return;
	}
	if (item == kPen) { // Doodle on a portrait with the artist's pen.
		vm.say(32, vm._random.getRandomBit());
		return;
	}
	if (item) {
		vm.refuse();
		return;
	}
	if (verb == kLook) { // Inspect a portrait in close-up.
		// The close-ups are stored in board order.
		static const byte portraits[] = {0, 0, 1, 6, 2, 7, 10, 9, 11, 12, 5, 4, 3, 8, 13};
		vm._animation = 5;
		vm._frame = portraits[spot];
		if (spot == 4 && vm._state.flags[kChuckState] == 2)
			vm._frame = 14;
		if (vm._state.flags[kHospitalPhase] && (spot == 4 || spot == 12))
			vm._frame = spot == 4 ? 15 : 17;
		uint row = 2 * spot;
		uint variant = 0;
		switch (spot) {
		case 1: // Examine Dr Bennett's photo.
			if (vm._state.flags[kSeenOffice]) {
				variant = !vm._state.flags[kBennettPhoto] || roll >= 60 ? 2 : roll < 35 ? 0 : 1;
				vm._state.flags[kBennettPhoto] = 1;
			} else {
				variant = vm._random.getRandomBit() * (vm._demo ? 2 : 1);
			}
			break;
		case 2: // Examine Miss Palmer's photo.
			if (vm._state.flags[kHospitalPhase] == kMedicated) {
				const bool asked = vm._state.flags[kAskedMickey];
				byte &seen = vm._state.flags[asked ? kPalmerPhotoAfterQuiz : kPalmerPhoto];
				variant = !seen || vm._random.getRandomNumber(99) < 70 ? (asked ? 4 : 3) : 2;
				seen = 1;
			} else {
				variant = !vm.useFullHospitalActions() ? vm._random.getRandomBit() * 2 : roll < 40 ? 0 : roll < 80 ? 1 : 2;
			}
			break;
		case 6: // Examine Brian's photo.
			if (vm._state.flags[kBrianPortrait] < 3)
				variant = vm._state.flags[kBrianPortrait]++;
			else
				variant = roll < 20 ? 0 : roll < 40 ? 1 : roll < 55 ? 2 : roll < 70 ? 3 : roll < 85 ? 4 : 5;
			break;
		case 7: // Examine Gabbo's photo.
			variant = vm._random.getRandomNumber(vm._demo ? 2 : 3);
			if (vm._demo && variant)
				++variant;
			break;
		case 9: // Examine Hollister's photo.
		case 10: // Examine Mr Nice's photo.
			variant = vm._random.getRandomBit();
			if (vm.useFullHospitalActions() && vm._random.getRandomNumber(99) < 40) {
				if (spot == 9 ? vm._state.flags[kGaveMint] : vm._state.flags[kBoardState] == 3) {
					row = 18;
					variant = 3;
				} else {
					variant = 2;
				}
			}
			break;
		case 12: // Examine Kurgan's photo.
			if (vm._state.flags[kHospitalPhase])
				variant = vm._state.flags[kHospitalPhase] == kMedicated ? 4 : 2 + vm._random.getRandomBit();
			else
				variant = (vm._demo ? 10 : 0) + vm._random.getRandomBit();
			break;
		case 14: // Examine Quickle's photo.
			if (vm._demo && (!vm._restoredContent || !vm._state.flags[kQuickleState]))
				variant = vm._random.getRandomBit() ? 2 : 10;
			else
				variant = vm._random.getRandomNumber(2);
			break;
		default:
			variant = vm._random.getRandomNumber(2);
		}
		vm.say(row, variant);
		vm._animation = -1;
	} else {
		// The same response can apply to several portraits. Row zero
		// selects one of Brian's standard refusals.
		struct Response {
			byte threshold, row, variant;
		};
		static const Response responses[14][4] = {
			{{35, 3, 0}, {60, 0, 0}, {100, 3, 1}}, // Take Dr Bennett's photo.
			{{15, 3, 0}, {35, 0, 0}, {65, 3, 1}, {100, 5, 0}}, // Take Miss Palmer's photo.
			{{40, 7, 0}, {75, 5, 0}, {90, 3, 0}, {100, 0, 0}}, // Take Miss Bruijnsteijn's photo.
			{{25, 3, 0}, {50, 0, 0}, {100, 9, 0}}, // Take Ernie's photo.
			{{25, 3, 0}, {50, 0, 0}, {100, 11, 0}}, // Take Nuno's photo.
			{{20, 3, 0}, {40, 0, 0}, {60, 9, 0}, {100, 13, 0}}, // Take Brian's photo.
			{{35, 15, 0}, {55, 11, 0}, {100, 9, 0}}, // Take Gabbo's photo.
			{{35, 17, 0}, {70, 17, 1}, {85, 3, 0}, {100, 0, 0}}, // Take Marcelo's photo.
			{{25, 3, 0}, {50, 0, 0}, {100, 19, 0}}, // Take Hollister's photo.
			{{25, 3, 0}, {50, 0, 0}, {100, 19, 0}}, // Take Mr Nice's photo.
			{{50, 23, 0}, {75, 11, 0}, {100, 0, 0}}, // Take Mickey's photo.
			{{33, 25, 0}, {66, 25, 1}, {100, 0, 0}}, // Take Kurgan's photo.
			// Junior's second reply (27, 1) is missing from the speech bank.
			{{75, 27, 0}, {100, 0, 0}}, // Take Junior's photo.
			{{50, 29, 0}, {75, 3, 0}, {100, 0, 0}} // Take Quickle's photo.
		};
		if (spot == 4 && vm._state.flags[kChuckState] == 2) { // Take Ernie's altered photo.
			if (roll < 20)
				vm.say(3, 0);
			else if (roll < 35)
				vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
			else
				vm.say(9, roll >= 65);
			return;
		}
		for (const Response &response : responses[spot - 1]) {
			if (roll >= response.threshold)
				continue;
			if (response.row && !(vm._demo && response.row == 25 && response.variant))
				vm.say(response.row, response.variant);
			else
				vm.speak(1011000 + vm._random.getRandomNumber(3) * 10);
			break;
		}
	}
}

uint Scene2200::exitDirection(const RunawayEngine &, byte, bool left, bool &turn) const {
	turn = true;
	return left ? 2 : 14;
}

void Scene2200::updateCommands(RunawayEngine &vm) const {
	if (!vm._demo) {
		vm._markerActions ^= 0x7fff;
	}
}

ItemCaption Scene2200::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	if (vm._demo || spot > 14)
		return custom;
	if (item == kMarker && spot != 6) {
		// The three staff portraits and Quickle start with their own captions.
		static const byte captions[] = {0, 17, 18, 19, 16, 16, 6, 16, 23, 24, 25, 22, 16, 21, 20};
		const bool alternate = (vm._markerActions & (1 << spot)) != 0;
		const bool specific = spot <= 3 || spot == 14;
		const byte id = specific != alternate ? captions[spot] : 16;
		custom = vm._strings.caption(3, roomNumber(kPhotos), id, kMarker);
	} else if (item == kPen) {
		custom = vm._strings.caption(3, roomNumber(kPhotos), 1, kPen);
	}
	return custom;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
