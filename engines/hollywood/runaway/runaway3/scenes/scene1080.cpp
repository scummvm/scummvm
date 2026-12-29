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

const Room kScene1080 = {kChapel, 1280, 720, 18, "RESOURCE.A08", 0, 1, 3};

void RunawayEngine::enterChapel() {
	enter(kChapel, Common::Point(737, 899), 0);
	walkTo(674, 719, 0);
	if (!_state.flags[kVisitedChapel]) {
		say(0, 0);
		_state.flags[kVisitedChapel] = 1;
	}
}

void RunawayEngine::drawChapel() {
	const byte *flags = _state.flags;
	// Gina and the trapdoor share a frame counter, but the glove has its own layer.
	uint mat = flags[kMatLifted] ? (flags[kTakenGlove] ? 6 : 5) : 4;
	uint frame = flags[kMatLifted] ? (flags[kTrapdoorOpen] ? 43 : 63) : 9;
	if (_animation == 7) {
		if (_frame <= 19)
			frame = CLIP<uint>(_frame, 9, 17);
		else if (_frame >= 33 && _frame <= 46)
			frame = MIN<uint>(_frame, 43);
		else if (_frame >= 56 && _frame <= 64)
			frame = MIN<uint>(_frame, 63);
	}
	drawAnimation(mat, frame);
	if (flags[kTakenBox])
		drawAnimation(11, 0);
	if (flags[kTakenBasket])
		drawAnimation(15, 0);
	uint lattice = flags[kLatticeOpen] ? 71 : 0;
	if (_animation == 16 && ((_frame > 40 && _frame <= 70) || (_frame >= 72 && _frame < 95)))
		lattice = _frame;
	drawAnimation(17, lattice);
	drawActor();
}

void RunawayEngine::closeTrapdoor() {
	if (_state.flags[kTrapdoorOpen]) {
		walkTo(879, 652, 1);
		animate(7, 48, 64);
		_state.flags[kTrapdoorOpen] = 0;
	}
	walkTo(970, 665, 1);
}

void RunawayEngine::readNotices() {
	walkTo(368, 697, 7);
	byte &seen = _state.flags[kReadNotices];
	if (seen == 0xff)
		seen = 0;
	uint notice;
	do {
		notice = _random.getRandomNumber(7);
	} while (seen & (1 << notice));
	seen |= 1 << notice;

	// Each group of notices has a different aim for the torch.
	static const byte poses[] = {35, 11, 59, 11, 59, 11, 35, 35};
	const uint pose = poses[notice];
	animate(14, 0, 6, 13);
	animate(14, pose - 4, pose, 13);
	_animation = 14;
	_companion = 13;
	_frame = pose;
	say(47, notice);
	animate(14, pose, pose - 4, 13);
	animate(14, 6, 0, 13);
}

void RunawayEngine::chapelAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kCryptKey && spot == 8 && !flags[kLatticeOpen]) {
			closeTrapdoor();
			if (!flags[kTriedLatticeKey])
				say(35, 0);
			animate(16, 33, 70);
			if (!flags[kTriedLatticeKey])
				say(35, 1);
			flags[kTriedLatticeKey] = flags[kTriedLatticeKey] ? 2 : 1;
			flags[kLatticeOpen] = 1;
		} else if (_restoredContent && item == kCarKey && (spot == 8 || spot == 13 || spot == 14 || spot == 15)) {
			inventoryLine(70, _random.getRandomBit() ? 10 : 0);
		} else if (item == kTorch && spot == 11) {
			walkTo(350, 644, 1);
			byte &read = flags[kReadRegister];
			if (read == 3 && _random.getRandomBit()) {
				say(36, 3);
				return;
			}
			if (!read)
				say(36, 0);
			animate(10, 0, 12, 12);
			_animation = 10;
			_companion = 12;
			_frame = 12;
			if (!read)
				say(36, 4);
			else
				say(36, read == 1 ? 1 : 2);
			animate(10, 12, 0, 12);
			if (!read)
				say(36, 1);
			if (read < 3)
				++read;
		} else if (item == kManual && spot == 11) {
			if (!flags[kReadRegister]) {
				say(37, 0);
			} else if (!flags[kKnowsHolmgren]) {
				say(37, 1);
				walkTo(350, 644, 1);
				playMovie("DATAVA03.000");
				flags[kKnowsHolmgren] = 1;
				enter(kCemeteryPath, Common::Point(1315, 422), 1);
				finishSpeech();
			} else {
				refuse();
			}
		} else if (item == kCryptKey && spot == 11) {
			say(38, flags[kReadRegister] ? 1 : 0);
		} else if (item == kCryptKey && spot == 13) {
			say(39, 0);
		} else if (item == kCryptKey && (spot == 14 || spot == 15)) {
			walkTo(634, 605, 0);
			if (!flags[kTriedKey])
				say(40, 0);
			animate(8, 0, 25);
			say(40, flags[kTriedKey] ? 2 + _random.getRandomBit() : 1);
			flags[kTriedKey] = 1;
		} else if (item == kFile && (spot == 11 || spot == 13 || spot == 8)) {
			say(spot == 8 ? 48 : 41, 0);
		} else if (spot == 4 || spot == 5) {
			say(42, 0);
		} else if (item == kTorch && spot == 18) {
			readNotices();
		} else {
			refuse();
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look)
			say(2, flags[kVisitedWorkshop] ? _random.getRandomBit() : 0);
		else {
			walkTo(640, 899, 4);
			enterGallery();
		}
		break;
	case 2:
		walkTo(879, 652, 1);
		if (look) {
			say(3, _random.getRandomBit() * 2);
		} else {
			say(4, 0);
			animate(7, 0, 19);
			flags[kMatLifted] = 1;
			say(4, 1);
		}
		break;
	case 3:
		if (!look)
			say(6, _restoredContent && _random.getRandomBit());
		else if (_random.getRandomNumber(2) == 0)
			say(3, 1);
		else
			say(5, _random.getRandomBit());
		break;
	case 4:
		walkTo(879, 652, 1);
		if (look) {
			say(7, flags[kOpenedTrapdoor] ? 1 + _random.getRandomNumber(2) : 0);
		} else {
			if (!flags[kOpenedTrapdoor] || _random.getRandomBit())
				say(8, flags[kOpenedTrapdoor]);
			animate(7, 21, 46);
			flags[kOpenedTrapdoor] = flags[kTrapdoorOpen] = 1;
		}
		break;
	case 5:
		walkTo(879, 652, 1);
		if (look) {
			if (flags[kTakenGlove] && !flags[kSeenEmptyTrapdoor]) {
				say(9, 1);
				flags[kSeenEmptyTrapdoor] = 1;
			} else if (_random.getRandomBit()) {
				say(7, 2);
			} else {
				say(9, flags[kTakenGlove] ? _random.getRandomBit() : 0);
			}
		} else {
			if (!flags[kClosedTrapdoor] || _random.getRandomBit())
				say(10, 1);
			animate(7, 48, 64);
			flags[kTrapdoorOpen] = 0;
			flags[kClosedTrapdoor] = 1;
		}
		break;
	case 6:
		walkTo(879, 652, 1);
		if (look) {
			say(11, 0);
		} else {
			reachForItem(false);
			flags[kTakenGlove] = 1;
			take(kGlove, lineId(12, 0));
			reachForItem(true);
		}
		break;
	case 7:
		walkTo(879, 652, 1);
		if (look) {
			say(13, flags[kSeenBox] ? 1 + _random.getRandomBit() : 0);
			flags[kSeenBox] = 1;
		} else if (!flags[kTrapdoorOpen]) {
			repeatLine(kTriedBox, 14, 3);
		} else {
			say(14, 3);
			animate(7, 66, 76);
			flags[kTakenBox] = 1;
			take(kWoodenBox, lineId(14, 4));
		}
		break;
	case 8:
		if (look) {
			if (flags[kLatticeOpen])
				say(45, _random.getRandomBit());
			else if (flags[kTriedLatticeKey])
				repeatLine(kSeenLattice, 43, 2, 1);
			else
				say(43, 0);
			break;
		}
		closeTrapdoor();
		if (flags[kLatticeOpen]) {
			if (!flags[kTriedClosingLattice])
				say(46, 0);
			flags[kTriedClosingLattice] = 1;
			animate(16, 72, 94);
			flags[kLatticeOpen] = 0;
		} else if (flags[kTriedLatticeKey]) {
			if (flags[kTriedLatticeKey] == 1)
				say(44, 5);
			flags[kTriedLatticeKey] = 2;
			animate(16, 33, 70);
			flags[kLatticeOpen] = 1;
		} else if (flags[kTriedLattice] == 2 && _random.getRandomBit()) {
			say(44, 4);
		} else {
			const uint variant = flags[kTriedLattice] ? 2 : 0;
			say(44, variant);
			animate(16, 0, 31);
			say(44, variant + 1);
			if (flags[kTriedLattice] < 2)
				++flags[kTriedLattice];
		}
		break;
	case 9:
		if (look) {
			say(15, 0);
		} else {
			say(16, 0);
			closeTrapdoor();
			reachForItem(false);
			flags[kTakenBasket] = 1;
			take(kBasket, lineId(16, 1));
			reachForItem(true);
		}
		break;
	case 10:
		if (look) {
			say(17, flags[kRangBell]);
		} else if (flags[kRangBell]) {
			if (flags[kTriedBell] && _random.getRandomBit())
				refuse();
			else
				say(18, 10);
			flags[kTriedBell] = 1;
		} else {
			closeTrapdoor();
			animate(16, 96, 127);
			playMovieRange("DATAVA07.000", 1, 415);
			flags[kRangBell] = 1;
			enterGallery(true);
		}
		break;
	case 11:
		if (look) {
			if (!flags[kReadRegister])
				repeatLine(kSeenRegister, 19, 2);
			else
				repeatLine(kSeenNames, 19, 2, flags[kKnowsHolmgren] ? 4 : 2);
		} else {
			say(20, !flags[kReadRegister] ? _random.getRandomBit() : !flags[kKnowsHolmgren] ? 2 : 3 + _random.getRandomBit());
		}
		break;
	case 12:
		if (look) {
			say(21, flags[kTriedLamp] ? 1 + _random.getRandomBit() : 0);
		} else if (flags[kTriedLamp] && _random.getRandomBit()) {
			say(22, 2);
		} else {
			walkTo(350, 644, 1);
			say(22, flags[kTriedLamp] ? 3 : 0);
			animate(10, 33, 58);
			walkTo(350, 644, 4);
			say(22, flags[kTriedLamp] ? 4 : 1);
			flags[kTriedLamp] = 1;
		}
		break;
	case 13:
		if (look) {
			say(23, flags[kSeenMailbox] ? 1 + _random.getRandomBit() : 0);
			flags[kSeenMailbox] = 1;
		} else {
			say(24, _random.getRandomBit());
		}
		break;
	case 14:
		if (!look) {
			repeatLine(kTriedLock, 26, 3);
		} else if (flags[kSeenLock] && _random.getRandomBit()) {
			say(25, 2 + _random.getRandomBit());
		} else {
			walkTo(634, 605, 0);
			animate(8, 27, 37);
			_animation = 8;
			_frame = 37;
			say(25, flags[kSeenLock] ? _random.getRandomBit() : 0);
			animate(8, 37, 27);
			flags[kSeenLock] = 1;
		}
		break;
	case 15:
		if (look) {
			say(27, flags[kTriedDoor] ? _random.getRandomBit() : 0);
		} else if (flags[kTriedDoor] && _random.getRandomBit()) {
			say(28, 3);
		} else {
			walkTo(711, 595, 0);
			animate(9);
			say(28, flags[kTriedDoor] ? 2 : 1);
			flags[kTriedDoor] = 1;
		}
		break;
	case 16:
		if (look)
			repeatLine(kSeenRose, 29, 3);
		else {
			say(30, flags[kTriedRose]);
			if (flags[kTriedRose] < 2)
				++flags[kTriedRose];
		}
		break;
	case 17:
		walkTo(361, 717, 5);
		if (!flags[kSeenPosterInChapel]) {
			say(31, 1);
			say(31, 2);
			flags[kSeenPosterInChapel] = 1;
		} else if (look) {
			say(31, _random.getRandomNumber(3));
		}
		if (!look)
			repeatLine(kTriedPoster, 32, 2);
		break;
	case 18:
		if (look && flags[kReadNotices])
			readNotices();
		else if (look)
			say(33, _random.getRandomBit());
		else if (!flags[kReadNotices])
			repeatLine(kTriedNotices, 34, 2);
		else if ((flags[kAskedManual] || flags[kAskedManualOutside]) && !flags[kKnowsHolmgren])
			say(34, 2);
		else
			say(34, _random.getRandomBit() ? 3 : 4);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
