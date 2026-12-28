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
	const bool movingHatch = (_animation == 14 && _frame >= 52) || _animation == 7;
	if (!behind)
		drawAnimation(7, movingHatch ? _frame : 0);
	if (_animation == 7)
		drawAnimation(14, 162);
	else if (_animation == 10)
		drawAnimation(10, _frame + (_speaking && _frame == 23 ? mouthFrame() : 0));
	else if (_animation >= 0 || _state.flags[kHospitalPhase])
		drawActor();
	if (behind)
		drawAnimation(7, movingHatch ? _frame : 0);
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

void RunawayEngine::panToLadder(int targetY) {
	// Both ladder close-ups move the camera six pixels per 10 ms tick.
	const int from = _camera.y;
	const uint32 start = _system->getMillis();
	while (running() && _camera.y != targetY) {
		const int distance = 6 * ((_system->getMillis() - start) / 10);
		_camera.y = targetY < from ? MAX(targetY, from - distance) : MIN(targetY, from + distance);
		if (poll(false))
			break;
		tick();
	}
	_camera.y = targetY;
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
			animate(14, 34, 49);
			animate(14, 50, 144, -1, 1029020);
			_animation = 14;
			_frame = 144;
			say(29, 1);
			animate(14, 146, 162);
			_ambientVoice.stop();
			// The hatch keeps moving for six frames after Brian stops.
			animate(7, 163, 168);
			flags[kOpenedHatch] = 1;
			walkInView(_state.position, 4);
			say(29, 2);
			say(27, 2);
			say(29, 3);
			showKurgan(4);
			checkKurgan();
		} else if (spot == 7 && (item == kWeight || item == kFlashlight || item == kVacuum)) {
			say(30, 0);
		} else if (spot == 7 && (item == kMachete || item == kForceps || item == kShackles || item == kPen)) {
			speak(1013000 + 10 * _random.getRandomNumber(2));
		} else if (spot == 5 && (item == kMachete || item == kForceps || item == kIronBar || item == kTube || item == kShackles)) {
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
				if (!flags[kTriedTattooWithoutPen] || !_random.getRandomNumber(3))
					say(16, 1);
				flags[kTriedTattooWithoutPen] = 1;
			} else if (!nail && !hasItem(kPhotocopy)) {
				say(16, !flags[kTriedTattooWithoutCopy] || !_random.getRandomNumber(3) ? 2 : 3);
				flags[kTriedTattooWithoutCopy] = 1;
			} else if (flags[nail ? kCutNail : kCopiedTattoo]) {
				say(nail ? 15 : 16, nail ? 2 : 6);
			} else {
				say(nail ? 15 : 16, nail ? 0 : 4);
				walkTo(573, 745, 0);
				// Unused comments for the manicure and the tattoo checklist.
				if (_restoredContent && nail)
					say(15, 10);
				animate(13, nail ? 0 : 19, nail ? 17 : 44);
				flags[nail ? kCutNail : kCopiedTattoo] = 1;
				if (_restoredContent && !nail) {
					_animation = 13;
					_frame = 44;
					say(16, 5);
				}
				showKurgan(nail ? 1 : 2);
				animate(13, 55, 75);
				_state.facing = 4;
				if (_restoredContent && nail)
					say(15, 1);
				checkKurgan();
			}
		} else if (item == kTube || item == kShackles) {
			say(18, flags[kTriedTyingKurgan] && _random.getRandomBit());
			flags[kTriedTyingKurgan] = 1;
		} else if (item == kVacuum) {
			refuseVacuum();
		} else if (item == kFlashlight) {
			say(19, 0);
		} else if (item == kMints || item == kPill) {
			say(20, 0);
		} else {
			byte &tried = flags[kOfferedKurgan];
			const uint roll = _random.getRandomNumber(99);
			const uint variant = tried < 3 ? tried++ : roll < 40 ? 0 : roll < 75 ? 1 : 2;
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
			panToLadder(0);
			if (spot == 5) {
				byte &seen = flags[kSeenBrokenLadder];
				const uint roll = _random.getRandomNumber(3);
				say(11, seen < 3 ? seen++ : roll < 2 ? 0 : roll - 1);
			} else if (!flags[kSeenBars] || flags[kBentBars]) {
				say(2, flags[kBentBars] ? 3 : 0);
			} else {
				repeatLine(kSeenLadder, 2, 2, 1);
			}
			panToLadder(240);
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
			byte &tried = flags[kTriedMovingKurgan];
			if (!flags[kOpenedHatch]) {
				if (!tried || !_random.getRandomNumber(3))
					say(14, 0);
				say(14, 1);
				tried = 1;
			} else {
				say(14, 2);
				if (tried != 2 || !_random.getRandomNumber(3))
					say(14, 3);
				tried = 2;
			}
		}
		break;
	case 6:
		if (look) {
			const uint roll = flags[kSeenKurganDoor] ? _random.getRandomNumber(3) : 0;
			say(roll == 3 ? 4 : 25, roll != 0);
			flags[kSeenKurganDoor] = 1;
		} else {
			byte &tried = flags[kTriedKurganDoor];
			say(26, tried);
			tried = (tried + 1) % 3;
		}
		break;
	case 7:
		if (look) {
			say(27, flags[kOpenedHatch] ? 2 : flags[kTriedKurganHatch]);
		} else if (flags[kOpenedHatch]) {
			say(28, 3);
			say(27, 2);
		} else {
			if (flags[kTriedKurganHatch])
				say(28, 2);
			else
				speak(1005000);
			walkTo(607, 861, 0);
			animate(14, 0, 6);
			animate(14, 7, 32, -1, 1029020);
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
