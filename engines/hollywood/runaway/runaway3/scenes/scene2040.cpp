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

const Room kScene2040 = {kKurgan, 1280, 960, 15, "RESOURCE.B04", 0, 1, 3};

void RunawayEngine::drawKurgan() {
	drawAnimation(4, (_time / kChapter2FrameTime) % 94);
	if (_state.flags[kHospitalPhase])
		drawAnimation(12, 0);
	const bool behind = _state.flags[kHospitalPhase] && walkZone() >= 2 && walkZone() <= 4;
	if (!behind)
		drawAnimation(7, _animation == 14 && _frame >= 52 ? _frame : 0);
	if (_animation == 10)
		drawAnimation(10, _frame + (_speaking && _frame == 23 ? mouthFrame() : 0));
	else if (_animation >= 0 || _state.flags[kHospitalPhase])
		drawActor();
	if (behind)
		drawAnimation(7, 0);
	drawAnimation(5, 0, true);
}

void RunawayEngine::enterKurgan(bool ladder) {
	if (ladder) {
		enter(kKurgan, Common::Point(735, 745), 5);
		animate(9);
	} else {
		enter(kKurgan, Common::Point(1279, 819), 5);
		walkTo(1068, 872, 5);
	}
}

void RunawayEngine::kurganAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 7 && item == kIronBar) {
			if (flags[kOpenedHatch]) {
				say(29, 5);
				return;
			}
			say(29, flags[kTriedKurganHatch] ? 4 : 0);
			walkTo(607, 861, 0);
			animate(14, 34, 144);
			_animation = 14;
			_frame = 144;
			say(29, 1);
			animate(14, 146, 162);
			flags[kOpenedHatch] = 1;
			walkInView(_state.position, 4);
			say(29, 2);
			say(27, 2);
			say(29, 3);
			showKurgan(4);
			checkKurgan();
		} else if (spot == 7 && (item == kWeight || item == kFlashlight || item == kVacuum)) {
			say(30, 0);
		} else if (spot == 5) {
			say(23, 0);
		} else if (spot == 2) {
			say(24, 0);
		} else if (spot == 6) {
			inventoryLine(77, 2 + _random.getRandomBit());
		} else if (spot != 4) {
			refuse();
		} else if (item == kMachete || item == kPen || item == kPhotocopy) {
			const bool nail = item == kMachete;
			if (!nail && !hasItem(kPen)) {
				say(16, 0);
				say(16, 1);
			} else if (!nail && !hasItem(kPhotocopy)) {
				say(16, 2 + _random.getRandomBit());
			} else if (flags[nail ? kCutNail : kCopiedTattoo]) {
				say(nail ? 15 : 16, nail ? 2 : 6);
			} else {
				say(nail ? 15 : 16, nail ? 0 : 4);
				walkTo(573, 745, 0);
				animate(13, nail ? 0 : 19, nail ? 17 : 44);
				flags[nail ? kCutNail : kCopiedTattoo] = 1;
				showKurgan(nail ? 1 : 2);
				animate(13, 55, 75);
				_state.facing = 4;
				checkKurgan();
			}
		} else if (item == kTube || item == kShackles) {
			say(18, _random.getRandomBit());
		} else if (item == kFlashlight) {
			say(19, 0);
		} else if (item == kMints || item == kPill) {
			say(20, 0);
		} else {
			const uint variant = _random.getRandomNumber(2);
			say(21 + variant, variant);
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look) {
			say(4, _random.getRandomBit());
		} else {
			walkTo(1279, 819, 1);
			enter(kIncinerator, Common::Point(447, 625), 3);
			walkTo(455, 634, 3);
		}
		break;
	case 2:
	case 5:
		if (look) {
			_camera.y = 0;
			if (spot == 5)
				repeatLine(kSeenBrokenLadder, 11, 3);
			else if (!flags[kSeenBars] || flags[kBentBars])
				say(2, flags[kBentBars] ? 3 : 0);
			else
				repeatLine(kSeenLadder, 2, 2, 1);
			_camera.y = 240;
		} else if (spot == 5) {
			say(12, _random.getRandomNumber(2));
		} else {
			if (!flags[kSeenBars])
				say(1, 0);
			walkTo(735, 745, 1);
			animate(8);
			if (flags[kBentBars]) {
				enterGrille();
			} else {
				enter(kBars, Common::Point(), 0);
				if (!flags[kSeenBars]) {
					playMovie("DATAVB18.000");
					say(0, 0);
					flags[kSeenBars] = 1;
				}
			}
		}
		break;
	case 4:
		if (look) {
			Common::Array<byte> lines = {0, 1};
			if (flags[kBowlState] == 2)
				lines.push_back(2);
			if (flags[kCutNail])
				lines.push_back(3);
			if (flags[kCopiedTattoo])
				lines.push_back(4);
			say(13, lines[_random.getRandomNumber(lines.size() - 1)]);
		} else {
			const byte first = flags[kOpenedHatch] ? 2 : 0;
			say(14, first);
			if (flags[kTriedMovingKurgan] != first / 2 + 1)
				say(14, first + 1);
			flags[kTriedMovingKurgan] = first / 2 + 1;
		}
		break;
	case 6:
		if (look)
			say(25, _random.getRandomBit());
		else
			repeatLine(kTriedKurganDoor, 26, 3);
		break;
	case 7:
		if (look || flags[kOpenedHatch]) {
			say(27, flags[kOpenedHatch] ? 2 : flags[kTriedKurganHatch]);
		} else {
			if (flags[kTriedKurganHatch])
				say(28, 2);
			walkTo(607, 861, 0);
			animate(14, 0, 32);
			walkInView(_state.position, 4);
			say(28, 1);
			flags[kTriedKurganHatch] = 1;
		}
		break;
	default:
		refuse();
		break;
	}
}

void RunawayEngine::findKurgan() {
	enter(kKurgan, Common::Point(1068, 872), 5);
	playMusicCue(25);
	animate(10, 0, 23);
	_animation = 10;
	_frame = 23;
	say(10, 0);
	say(10, 1);
	playMovie("DATAVB19.000");
	animate(10, 41);
	animate(11);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
