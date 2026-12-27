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

const Room kScene1070 = {kGallery, 1624, 880, 22, "RESOURCE.A07", 0, 1, 3};

void RunawayEngine::enterGallery(bool bell) {
	byte *flags = _state.flags;
	switch (_state.room) {
	case kChapel:
		enter(kGallery, Common::Point(1333, 680), 5);
		walkTo(1044, 749, 5);
		if (bell) {
			playEffect(86);
			animate(20);
			say(0, 10);
		}
		break;
	case kWorkshop:
		enter(kGallery, Common::Point(193, 704), 3);
		walkTo(313, 723, 3);
		break;
	case kCrack:
		enter(kGallery, Common::Point(320, 724), 7);
		break;
	default:
		enter(kGallery, Common::Point(901, 633), 5);
		animate(12);
		walkTo(840, 658, 5);
		if (!flags[kVisitedGallery])
			say(0, 0);
		break;
	}
	flags[kVisitedGallery] = 1;
}

void RunawayEngine::drawGallery() {
	const byte zone = walkZone();
	if (_state.flags[kRangBell])
		drawAnimation(18, 0);
	drawAnimation(4, (_time / 60) % 48);
	if (_animation == 15)
		drawAnimation(14, CLIP<int>(_frame, 6, 13));
	else if (zone != 5 || _animation == 7)
		drawAnimation(7, _animation == 7 ? _frame : 0);

	if (_animation == 20) {
		drawAnimation(20, _frame);
		drawPlayer();
	} else if (_animation != 7) {
		drawActor();
	}
	if (zone == 5 && _animation != 7 && _animation != 15)
		drawAnimation(7, 0);
	if (zone == 1 || zone == 2 || zone == 6 || zone == 7)
		drawAnimation(8, 0, true);
	if (_animation == 20)
		drawAnimation(21, 0, true);
	drawAnimation(9, 0, true);
	const int offset = (344 - _camera.x) / 2;
	drawAnimation(5, 0, false, offset);
	drawAnimation(6, 0, false, offset);
}

void RunawayEngine::galleryAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 3 && item == kCryptKey) {
			say(29, flags[kTriedDoorKey] ? 1 + _random.getRandomBit() : 0);
			if (!flags[kTriedDoorKey])
				say(29, 1);
			flags[kTriedDoorKey] = 1;
		} else if (spot == 5 && item == kCarKey) {
			say(31, 0);
		} else if (spot == 6 && item == kWoodenBox) {
			say(21, 0);
		} else if (spot == 6 && item == kUrn) {
			if (flags[kUrnState] != 1) {
				static const byte variants[] = {0, 3, 2, 1};
				say(22, variants[flags[kUrnState]]);
				return;
			}
			say(22, 3);
			walkTo(466, 546, 1);
			animate(17, 0, 32, 16);
			flags[kUrnState] = 2;
			playMovie("DATAVA00.000", 197, lineId(22, 4), 95, 144);
			animate(17, 4, 0, 16);
		} else if (spot == 6 && item == kGlove) {
			if (flags[kGloveState]) {
				say(23, 2);
				return;
			}
			say(23, 0);
			walkTo(466, 546, 1);
			animate(17, 36, 65, 16);
			flags[kGloveState] = 1;
			removeItem(kGlove);
			take(kGlove, lineId(23, 1));
			animate(17, 4, 0, 16);
		} else if (spot == 6) {
			say(24, 0);
		} else if (spot == 7) {
			if (item == kGlove || item == kManual || item == kRibbon || item == kStrap || item == kOtherStrap) {
				if (_random.getRandomNumber(4) < 3)
					say(28, 0);
				else
					say(27, 1);
			} else if (item == kCarKey || item == kPhoto || item == kSunglasses || item == kLongGrinder) {
				refuse();
			} else {
				const uint roll = _random.getRandomNumber(6);
				say(27, roll < 2 ? 1 : roll < 4 ? 2 : 0);
			}
		} else if (spot == 3) {
			speak(11000 + _random.getRandomNumber(3) * 10);
		} else if (spot == 1 || spot == 2 || spot == 4 || spot == 5 || spot == 8 || spot == 9) {
			speak(17000);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			repeatLine(kSeenGalleryStairs, 2, 2);
		else {
			walkTo(901, 633, 1);
			animate(13);
			enterPath();
		}
		break;
	case 2:
		if (look)
			repeatLine(kSeenChapel, 4, 3);
		else {
			walkTo(1333, 680, 1);
			enterChapel();
		}
		break;
	case 3:
		walkTo(320, 724, 7);
		if (look) {
			enter(kCrack, Common::Point(), 0);
		} else if (flags[kTriedWorkshop] && _random.getRandomBit()) {
			say(6, 3);
		} else {
			if (!flags[kTriedWorkshop])
				say(6, 0);
			animate(11, 0, -1, 10);
			say(6, flags[kTriedWorkshop] ? 2 : 1);
			flags[kTriedWorkshop] = 1;
		}
		break;
	case 4:
		if (look) {
			say(8, !flags[kVisitedWorkshop] ? (flags[kSeenCrack] ? 1 : 3) : flags[kLuanneLeft] ? 2 : 0);
		} else {
			walkTo(193, 704, 7);
			enterWorkshop();
		}
		break;
	case 5:
		if (look) {
			say(9, 1 + _random.getRandomBit());
		} else if (flags[kTookHearseStrap] && _random.getRandomBit()) {
			say(10, flags[kCheckedHearse] ? 7 : 5);
			flags[kCheckedHearse] = 1;
		} else {
			walkTo(702, 591, 1);
			if (!flags[kTookHearseStrap])
				say(9, 0);
			animate(15, 0, 13);
			_animation = 15;
			_frame = 13;
			if (!flags[kTookHearseStrap]) {
				say(10, 1);
				say(10, flags[kAtlasPropped] ? 3 : 2);
				animate(15, 32, 37);
				take(kStrap, lineId(10, 4));
				flags[kTookHearseStrap] = 1;
				animate(15, 34, 32);
			} else {
				say(10, 6);
				flags[kCheckedHearse] = 1;
			}
			animate(15, 13, 0);
		}
		break;
	case 6:
		if (look)
			say(11, _random.getRandomNumber(flags[kUrnState] >= 2 || flags[kGloveState] ? 2 : 1));
		else
			repeatLine(kSeenFountain, 12, 3);
		break;
	case 7:
		if (look) {
			const uint variant = _random.getRandomNumber(2);
			say(13, variant == 2 && flags[kRangBell] ? 3 : variant);
		} else {
			say(14, (flags[kRangBell] ? 2 : 0) + _random.getRandomBit());
		}
		break;
	case 8:
	case 9:
		if (look) {
			say(15, flags[kSearchedStorage] ? _random.getRandomNumber(2) : 0);
		} else if (!flags[kSearchedStorage]) {
			walkTo(839, 538, 3);
			say(16, 1);
			playEffect(80);
			animate(7, 0, 15);
			playEffect(81);
			_animation = 7;
			_frame = 15;
			say(16, 2);
			playEffect(82);
			animate(7, 16, 72);
			_animation = 7;
			_frame = 72;
			say(16, 3);
			playEffect(83);
			animate(7, 73);
			playEffect(81);
			walkTo(612, 568, 5);
			say(16, 4);
			flags[kSearchedStorage] = 1;
		} else if (flags[kSearchedStorage] == 2 && _random.getRandomBit()) {
			say(16, 8);
		} else {
			if (flags[kSearchedStorage] == 2)
				say(16, 7);
			walkTo(839, 538, 3);
			say(16, 5);
			walkTo(612, 568, 5);
			say(16, 6);
			flags[kSearchedStorage] = 2;
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
