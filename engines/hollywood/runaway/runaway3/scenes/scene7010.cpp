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

const Room kScene7010 = {kIroningRoom, 1280, 1440, 36, "RESOURCE.E01", 0, 1, 3};

void RunawayEngine::enterIroningRoom() {
	enter(kIroningRoom, Common::Point(356, 428), 3);
	_state.items.push_back(kCuffs);
	_state.items.push_back(kTiePin);
	playMovie("DATAVD30.000");
	animate(10, 14, 11);
	animate(10, 1, 9);
	animate(10, 1, 9);
	playMovie("DATAVD17.000");
	animate(10, 17, 41);
	say(0, 0);
	playMovie("DATAVE00.000", 1231, lineId(0, 1));
	playMovie("DATAVE00.000", 1329, lineId(0, 2));
	say(0, 3);
	say(0, 4);
	say(0, 5);
}

void RunawayEngine::returnToIroningRoom() {
	// Brian dropped the funnel in the ironing room. His other items stay downstairs.
	_state.flags[kSeenStreet] = 0;
	_state.flags[kSwitchAction] = 1;
	_state.brianItems = Common::move(_state.items);
	_state.items.clear();
	_state.items.push_back(kCuffs);
	_state.items.push_back(kTiePin);
	_music.stop();
	enter(kIroningRoom, Common::Point(356, 428), 3);
	playMovie("DATAVD08.000");
	animate(32, 0, 16, 31);
	_animation = 32;
	_companion = 31;
	_frame = 16;
	say(0, 10, true);
	animate(32, 35, 42, 31);
	playMovie("DATAVD20.000");
	animate(32, 38, 35, 31);
	animate(32, 16, 0, 31);
	animate(10, 13, 11);
	animate(10, 17, 41);
	say(0, 13);
	walkTo(773, 401, 1);
	animate(14, 10, 67, 15);
	animate(14, 67, 17, 15);
	animate(14, 69, 93, 15);
	_animation = 14;
	_companion = 15;
	_frame = 93;
	say(0, 20);
	say(0, 21);
	playMovie("DATAVD10.000");
	animate(21, 26, 0, 22);
	_state.position = Common::Point(890, 574);
	_state.facing = 1;
	_walk.reset(_state.position);
	say(0, 29);
	say(0, 31);
}

void RunawayEngine::useCommunicator() {
	say(47, 0);
	walkTo(890, 574, 1);
	animate(21, 0, 26, 22);
	if (!running())
		return;
	_state.items = Common::move(_state.brianItems);
	_state.brianItems.clear();
	enterLaundry(true);
}

void RunawayEngine::drawIroningRoom() {
	if (_animation == 29) {
		const uint frame = _frame + (_speaking && !_npc ? mouthFrame() : 0);
		drawAnimation(30, frame);
		drawAnimation(29, frame);
		return;
	}
	// The lower half is the view from the window and has no walk mask.
	if (_camera.y) {
		drawAnimation(26, 0);
		drawAnimation(_state.flags[kChapter6Phase] ? 34 : 28, 0);
		drawAnimation(27, _animation == 27 ? _frame : 8 + (_speaking ? mouthFrame() : 0));
		return;
	}
	// The shelf is painted into the background. These patches erase objects.
	if (hasItem(kIron) || _state.flags[kMarkedScarf])
		drawAnimation(5, 0);
	if (hasItem(kBucket) || _state.flags[kBucketOnWindow])
		drawAnimation(6, 0);
	const bool secondVisit = _state.flags[kChapter6Phase] != 0;
	// Gina puts the empty cans back on the shelf as she finishes pouring the juice.
	const bool emptyShelf = _state.flags[kTakenCans] || (_animation == 12 && _frame < 28);
	drawAnimation(7, emptyShelf ? 3 : _state.flags[kFullBucket] ? 2 : hasItem(kJuice) ? 1 : 0);
	if (secondVisit) {
		if (!_state.flags[kTakenCord])
			drawAnimation(8, 1);
		if (!_state.flags[kTakenFunnel])
			drawAnimation(9, 1);
	}
	drawAnimation(18, _animation == 17 && _frame <= 21 ? _frame : _state.flags[kWindowOpen] ? 21 : 0);
	if (_state.flags[kBucketOnWindow] && !secondVisit)
		drawAnimation(24, 1);
	if (_state.flags[kMarkedScarf] && !hasItem(kIron))
		drawAnimation(25, 1);
	if (_animation == 32) {
		drawAnimation(10, 11 + MIN<uint>(_frame, 3));
		drawAnimation(33, MIN<uint>(_frame, 13));
		drawAnimation(32, _frame);
		drawAnimation(31, _frame + (_npc && _speaking && _frame == 16 ? mouthFrame() : 0));
	} else {
		if (_animation == 14)
			drawAnimation(16, _frame > 16 && _frame < 62 ? _frame - 17 : 0);
		drawActor();
	}
	if (_animation == 21)
		drawAnimation(23, 0, true);
	drawAnimation(4, 0, true);
}

void RunawayEngine::lookOutside() {
	walkTo(537, 366, 0);
	if (!_state.flags[kWindowOpen]) {
		animate(17, 0, 21);
		_state.flags[kWindowOpen] = 1;
		updateAmbience();
	}
	animate(17, 23, 28);
	_camera.y = kHeight;
	animate(27, 0, 8);
	if (_state.flags[kChapter6Phase]) {
		say(1, _state.flags[kSeenStreet] ? 6 + _random.getRandomBit() : 5);
		_state.flags[kSeenStreet] = 1;
	} else if (!_state.flags[kSeenStreet]) {
		say(1, 0);
		say(1, 1);
		say(1, 2);
		_state.flags[kSeenStreet] = 1;
	} else if (_state.flags[kSeenStreet] == 1 || _random.getRandomBit()) {
		say(1, 3);
		_state.flags[kSeenStreet] = 2;
	} else {
		say(1, _random.getRandomBit() ? 1 : 4);
	}
	animate(27, 8, 0);
	_camera.y = 0;
	animate(17, 28, 23);
}

void RunawayEngine::tryWindow(byte item) {
	byte *flags = _state.flags;
	const bool heavy = item == kBucket || item == kJuice || item == kIron || item == kCuffs;
	if (!flags[kWindowOpen]) {
		say(heavy ? 3 : 4, 0);
		return;
	}
	if (flags[kChapter6Phase]) {
		tryEmptyShelf(0);
	} else if (heavy) {
		if (item != kBucket || !flags[kFullBucket]) {
			say(3, 1);
			return;
		}
		speak(7000);
		say(3, 2);
		removeItem(kBucket);
		walkTo(537, 366, 0);
		animate(17, 31, 41);
		_camera.y = kHeight;
		animate(27, 30, 46);
		flags[kBucketOnWindow] = 1;
		if (flags[kMarkedScarf]) {
			finishChapter5();
			return;
		}
		say(3, 3);
		animate(27, 8, 0);
		_camera.y = 0;
		animate(17, 28, 23);
		walkInView(_state.position, 4);
		say(3, 4);
	} else if (item == kScarf) {
		if (!flags[kMarkedScarf] && flags[kScarfAction]) {
			say(4, 3);
		} else if (!flags[kMarkedScarf]) {
			say(4, 1);
			if (!flags[kTriedScarf] || !_random.getRandomNumber(3))
				say(4, 2);
			flags[kTriedScarf] = 1;
		} else if (!flags[kBucketOnWindow]) {
			say(4, 4);
		} else {
			speak(7000);
			walkTo(537, 366, 0);
			animate(17, 23, 28);
			_camera.y = kHeight;
			animate(27, 0, 8);
			finishChapter5();
		}
	} else {
		say(6, 0);
	}
}

void RunawayEngine::takeFromShelf(byte item, uint32 speech, Flag taken) {
	// Gina reaches up for the cans and bends down for the lower shelf.
	const bool high = item == kJuice || item == kCans;
	playPlayerFrames(high ? 104 : 84, high ? 107 : 88);
	take(item, speech);
	if (taken != kFlagCount)
		_state.flags[taken] = 1;
	playPlayerFrames(high ? 104 : 85, high ? 104 : 84);
}

void RunawayEngine::tryEmptyShelf(byte action) {
	switch (action) {
	case 0: speak(11000 + 10 * _random.getRandomNumber(3)); break;
	case 1: speak(12000 + 10 * _random.getRandomNumber(3)); break;
	case 2: speak(10000 + 10 * _random.getRandomBit()); break;
	case 3: speak(16000); break;
	}
}

void RunawayEngine::openLaundryChute() {
	byte *flags = _state.flags;
	walkTo(890, 574, 1);
	animate(21, 0, 26, 22);
	// The view from inside the chute has its own background and two synchronized tracks.
	Common::Array<byte> pixels;
	Graphics::ManagedSurface inside;
	if (!_archive.readVariableChunk(35, pixels) || !decodeRunawaySurface(pixels, kWidth, kHeight, inside)) {
		fail("Cannot load the Runaway 3 laundry chute");
		return;
	}
	Graphics::ManagedSurface room = Common::move(_background);
	_background = Common::move(inside);
	animate(29, 0, 9);
	_animation = 29;
	_frame = 9;
	if (!flags[kSeenChute]) {
		say(44, 0);
	} else if (flags[kChapter6Phase]) {
		say(44, 4);
	} else {
		say(44, flags[kCheckedChute] && _random.getRandomBit() ? 3 : 2);
		flags[kCheckedChute] = 1;
	}
	animate(29, 9, 0);
	_background = Common::move(room);
	animate(21, 26, 0, 22);
	if (!flags[kSeenChute]) {
		say(44, 1);
		flags[kSeenChute] = 1;
	} else if (flags[kChapter6Phase]) {
		say(44, flags[kCheckedChute] == 2 && _random.getRandomNumber(3) ? 6 : 5);
		flags[kCheckedChute] = 2;
	}
}

void RunawayEngine::ironingAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	const bool secondVisit = flags[kChapter6Phase] != 0;
	if (item) {
		if (spot == 1) {
			tryWindow(item);
		} else if (spot == 11 && item == kCommunicator) {
			useCommunicator();
		} else if (spot == 11 && (item == kCord || item == kCans)) {
			say(item == kCord ? 45 : 46, 0);
		} else if (spot == 11 && secondVisit) {
			say(48, 1);
		} else if (spot == 10 && item == kCommunicator) {
			say(39, 1);
		} else if (spot == 10 && (item == kCuffs || item == kCord)) {
			say(41, 0);
		} else if (spot == 6) {
			say(22, 0);
		} else if (spot == 8 && item == kCans) {
			say(30, 0);
		} else if (spot == 8 || spot == 9 || spot == 14) {
			tryEmptyShelf(2);
		} else if ((spot == 2 || spot == 13) && item == kIron && secondVisit) {
			say(58, 0);
			if (!flags[kTriedIronMessage] || !_random.getRandomNumber(3))
				say(58, _restoredContent ? 1 : 0);
			flags[kTriedIronMessage] = 1;
		} else if (spot == 13 && item == kIron) {
			say(53, 0);
		} else if (_restoredContent && spot == 13 && item == kScarf && flags[kMarkedScarf]) {
			// The original checks for the iron here, but marking the scarf removes it.
			say(53, 1);
		} else if (spot == 10 || (spot == 3 && item == kIron) || (spot == 5 && item == kBucket) ||
				(spot == 7 && (item == kJuice || item == kCans))) {
			tryEmptyShelf(0);
		} else if (spot == 2 || spot == 3 || spot == 5 || spot == 7 || spot == 11) {
			const uint roll = _random.getRandomNumber(3);
			if (roll < 2)
				say(spot == 2 ? 9 : spot == 11 ? 48 : 13, 0);
			else if (roll == 2)
				speak(17000);
			else
				tryEmptyShelf(0);
		} else {
			refuse();
		}
		return;
	}

	switch (spot) {
	case 1:
		if (verb == kGo) {
			const uint roll = flags[kTriedJump] ? _random.getRandomNumber(99) : 0;
			if (roll < 35)
				say(0, 4);
			else
				say(2, roll >= 65);
			flags[kTriedJump] = 1;
		} else {
			lookOutside();
		}
		break;
	case 2:
		if (!look && !secondVisit && !hasItem(kScarf))
			walkTo(795, 480, 1);
		if (look || !flags[kSeenBasket]) {
			say(7, flags[kSeenBasket] ? _random.getRandomBit() : 0);
			flags[kSeenBasket] = 1;
		}
		if (!look) {
			if (secondVisit || hasItem(kScarf)) {
				say(8, 2 + _random.getRandomBit());
			} else {
				say(8, 0);
				animate(11);
				take(kScarf, lineId(8, 1));
			}
		}
		break;
	case 3:
		if (look) {
			say(10, hasItem(kIron) || flags[kMarkedScarf] ? 1 + _random.getRandomBit() : 0);
		} else if (hasItem(kIron) || flags[kMarkedScarf]) {
			tryEmptyShelf(flags[kIronAction]);
		} else {
			walkTo(367, 542, 7);
			takeFromShelf(kIron, lineId(11, 0));
			flags[kIronAction] = _random.getRandomNumber(3);
		}
		break;
	case 4:
		if (look) {
			say(flags[kSeenHotIron] && _random.getRandomBit() ? 11 : 14, 0);
			flags[kSeenHotIron] = 1;
		} else if (secondVisit) {
			walkTo(818, 503, 1);
			takeFromShelf(kIron, lineId(15, 1));
		} else {
			say(15, 0);
		}
		break;
	case 5:
		if (look) {
			if (!hasItem(kBucket) && !flags[kBucketOnWindow])
				say(16, 0);
			else if (_random.getRandomBit())
				say(16, 1);
			else
				say(10, 2);
		} else if (hasItem(kBucket) || flags[kBucketOnWindow]) {
			tryEmptyShelf(flags[kBucketAction]);
		} else {
			walkTo(367, 542, 7);
			takeFromShelf(kBucket, lineId(17, 0));
			flags[kBucketAction] = _random.getRandomNumber(3);
		}
		break;
	case 6:
		if (look) {
			if (flags[kSeenWindowBucket] && _random.getRandomBit())
				inventoryLine(5, 2);
			else
				say(20, 0);
			flags[kSeenWindowBucket] = 1;
		} else if (flags[kMarkedScarf]) {
			say(3, 2);
			tryWindow(kScarf);
		} else {
			say(21, 0);
		}
		break;
	case 7:
		if (look) {
			say(23, flags[kFullBucket] ? 2 : hasItem(kJuice) ? 1 : 0);
		} else if (secondVisit && !flags[kTakenCans]) {
			walkTo(367, 542, 7);
			say(24, 3);
			takeFromShelf(kCans, lineId(24, 4), kTakenCans);
		} else if (flags[kFullBucket]) {
			speak((secondVisit ? 14000 : 19000) + 10 * _random.getRandomBit());
		} else if (hasItem(kJuice)) {
			say(24, 2);
		} else {
			walkTo(367, 542, 7);
			say(24, 0);
			takeFromShelf(kJuice, lineId(24, 1));
		}
		break;
	case 8:
	case 9:
		if (look) {
			say(spot == 8 ? 28 : 32, 0);
		} else if (spot == 8) {
			walkTo(396, 451, 5);
			takeFromShelf(kCord, lineId(29, 0), kTakenCord);
		} else {
			walkTo(655, 360, 1);
			takeFromShelf(kLaundryFunnel, lineId(33, 0), kTakenFunnel);
		}
		break;
	case 10:
		if (look) {
			const byte seen = secondVisit ? 2 : 1;
			say(37, (secondVisit ? 2 : 0) + (flags[kSeenIroningDoor] == seen && _random.getRandomBit()));
			flags[kSeenIroningDoor] = seen;
		} else if (secondVisit) {
			say(39, _random.getRandomBit());
		} else {
			if (!flags[kListened] || !_random.getRandomNumber(3)) {
				walkTo(773, 401, 1);
				animate(14, 0, 8, 15);
				const uint32 start = _system->getMillis();
				const uint duration = 800 + _random.getRandomNumber(49) * 10;
				_animation = 14;
				_companion = 15;
				_frame = 8;
				while (running() && _system->getMillis() - start < duration && !poll(false))
					tick();
				animate(14, 8, 0, 15);
				flags[kListened] = 1;
			}
			say(38, 0);
		}
		break;
	case 11:
		if (look) {
			say(43, secondVisit ? 3 + _random.getRandomBit() : flags[kSeenChute] ? 1 + _random.getRandomBit() : 0);
		} else {
			openLaundryChute();
		}
		break;
	case 12:
		if (look)
			say(49, secondVisit && _random.getRandomBit() ? 2 : _random.getRandomBit());
		else if (secondVisit && _random.getRandomBit())
			say(50, 1);
		else if (_random.getRandomBit())
			say(50, 0);
		else
			speak(16000);
		break;
	case 13:
		if (look) {
			say(51, _random.getRandomBit());
		} else if (!flags[kMarkedScarf]) {
			say(52, flags[kTriedClothes] && _random.getRandomBit());
			flags[kTriedClothes] = 1;
		} else {
			const uint roll = flags[kTriedClothes] < 2 ? 0 : _random.getRandomNumber(3);
			if (roll == 3)
				tryEmptyShelf(0);
			else
				say(52, (roll + 2) % 3);
			flags[kTriedClothes] = 2;
		}
		break;
	case 14:
		if (look) {
			if (flags[kSwitchAction]) {
				say(59, 2);
				flags[kSeenSwitchJoke] = 1;
			} else {
				say(59, 0);
				say(59, 1);
			}
		} else {
			const uint roll = flags[kTriedSwitch] ? _random.getRandomNumber(99) : 0;
			if (roll < 75)
				say(60, roll >= 25);
			else
				speak(11000 + 10 * _random.getRandomNumber(3));
			flags[kTriedSwitch] = 1;
		}
		break;
	}
}

void RunawayEngine::finishChapter5() {
	removeItem(kScarf);
	say(4, 5);
	_music.stop();
	_ambience[0].stop();
	playMovie("DATAVD05.000");
	if (running())
		startChapter6(6);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
