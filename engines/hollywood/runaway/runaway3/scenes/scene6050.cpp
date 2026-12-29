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

const Room kScene6050 = {kLaundry, 1280, 1440, 29, "RESOURCE.D05", 0, 1, 3};

void RunawayEngine::enterLaundry(bool intro) {
	_state.flags[kFreightLiftUp] = !intro;
	if (!intro) {
		enter(kLaundry, Common::Point(805, 280), 3);
		if (_state.flags[kBullLaundry] == 1) {
			say(0, 70);
			_state.facing = 4;
			say(0, 71);
			_state.flags[kBullLaundry] = 2;
			enterAwning();
			return;
		}
		if (!_state.flags[kEnteredLaundry]) {
			say(0, 60);
			_state.flags[kEnteredLaundry] = 1;
		}
		return;
	}

	enter(kLaundry, Common::Point(333, 1203), 4);
	playMovie("DATAVD11.000");
	showLaundryChute(true);
	say(0, 3);
	animate(26, 43, 47, 27);
	say(0, 4, true);
	say(0, 5, true);
	playMovieRange("DATAVD31.000", 1, 639);
	say(0, 10);
	listenToGina(0, 11);
	say(0, 12);
	showLaundryChute(false);
	walkTo(417, 1220, 4);
	for (uint i = 20; i <= 23; ++i)
		say(0, i);
	_state.items.push_back(kPlan);
	showPlan(true);
	say(0, 40);
	say(0, 41);
}

void RunawayEngine::showLaundryChute(bool show) {
	if (!running())
		return;
	if (!show)
		animate(26, 121, 139, 27);
	Room room = kScene6050;
	if (show)
		room.height = kHeight;
	if (!loadBackground(room, show ? 28 : room.backgroundChunk)) {
		fail("Cannot load the Runaway 3 laundry chute");
		return;
	}
	_camera.y = show ? 0 : kHeight;
	if (!show)
		animate(6, 0, 8);
}

void RunawayEngine::turnInLaundry() {
	if (_state.flags[kUsingLaundryWindow])
		return;
	const bool toChutes = !_camera.y;
	if (toChutes && _state.flags[kFreightLiftUp])
		rideFreightLift(false);
	walkInView(toChutes ? Common::Point(421, 639) : Common::Point(487, 1252), 4);
	_camera.y = toChutes ? kHeight : 0;
	_state.position = toChutes ? Common::Point(487, 1252) : Common::Point(421, 639);
	_state.facing = 0;
	_walk.reset(_state.position);
	_hotspotForceRedraw = true;
}

void RunawayEngine::rideFreightLift(bool up) {
	const Common::Point bottom(1180, 572);
	const Common::Point top(944, 272);
	// The platform is in zone 2 upstairs and zone 10 at floor level.
	const RunawayWalkMap map(_background.w, _background.h, _mask, _maps, &_routes, 51);
	walkSegment(map, up ? bottom : top, up ? 7 : 3, 0);
	if (up)
		animate(15);
	animate(12, up ? 0 : 52, up ? 52 : 0);
	_state.flags[kFreightLiftUp] = up;
	if (!up)
		animate(14);
	_state.position = up ? top : bottom;
	_state.facing = up ? 7 : 3;
	_walk.reset(_state.position);
	_hotspotForceRedraw = true;
}

void RunawayEngine::drawLaundry() {
	const byte *flags = _state.flags;
	if (_background.h == kHeight) {
		uint frame = _animation == 26 ? _frame : _npc && _speaking ? 47 : 24;
		if (_speaking && !_npc && (frame == 24 || frame == 88))
			frame += mouthFrame();
		drawAnimation(26, frame);
		drawAnimation(27, frame);
	} else if (flags[kUsingLaundryWindow]) {
		uint frame = _animation == 11 ? _frame : 8;
		if (_speaking && (frame == 8 || frame == 30))
			frame += mouthFrame();
		drawAnimation(11, frame);
		drawAnimation(4, flags[kFoundScarf] ? 1 : 0);
	} else if (_camera.y) {
		drawActor();
	} else {
		if (_animation == 12) {
			drawAnimation(12, _frame);
		} else {
			drawAnimation(12, flags[kFreightLiftUp] ? 52 : 0);
			if (flags[kLaundryUnlocked] && _animation != 16)
				drawAnimation(17, 62);
			if (flags[kIronedSuit])
				drawAnimation(18, 0);
			if (flags[kFoundScarf])
				drawAnimation(19, 0);
			if (flags[kTakenFlyers])
				drawAnimation(20, 0);
			drawActor();
		}
		drawAnimation(13, 0, true);
	}
}

void RunawayEngine::laundryAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		const bool tool = item == kHammer || item == kIronHook || item == kRubble;
		const bool money = item == kBills || item == kTenMillion;
		if (item == kPlan || item == kTray) {
			rejectChapter6Item(item);
		} else if (spot == 1 && item == kSilkScarf) {
			say(4, 0);
			walkTo(805, 280, 7);
			animate(16, 11, 41, 17);
			removeItem(kSilkScarf);
			flags[kLaundryUnlocked] = 1;
			enter(kAlley, Common::Point(1566, 488), 3);
		} else if (spot == 1 && item == kBlowtorch) {
			if (flags[kTriedLaundryExit] && !flags[kLaundryUnlocked])
				say(5, 0);
			else
				inventoryLine(52, 1);
		} else if (spot == 1 && tool) {
			say(6, flags[kTriedLaundryExit] && !flags[kLaundryUnlocked] ? 1 : 0);
		} else if (spot == 2 && item == kSilkScarf) {
			say(9, 0);
		} else if (spot == 2 && item == kSuit) {
			speak(1017000);
		} else if (spot == 3 && item == kFlyers) {
			say(14, hasItem(kTenMillion) || flags[kCaseContents] >= 2 ? 1 : 0);
		} else if (spot == 4 && item == kBlowtorch && !flags[kLaundryUnlocked]) {
			say(15, 0);
		} else if ((spot == 1 || spot == 5 || spot == 10) && (money || item == kSpray || item == kBlowtorch)) {
			rejectChapter6Item(item);
		} else if (spot == 5 && (item == kHammer || item == kRubble)) {
			rejectChapter6Item(item);
		} else if (spot == 5) {
			rejectPlacement(false);
		} else if (spot == 7) {
			if (item == kBriefcase)
				rejectChapter6Item(item);
			else if (item == kSilkScarf || item == kSuit)
				say(item == kSilkScarf ? 28 : 29, 0);
			else if (item == kBlowtorch)
				refuse();
			else
				say(money || item == kFlyers || item == kScript ? 30 : 31, 0);
		} else if (spot == 8 && (item == kSilkScarf || item == kSuit || money)) {
			say(item == kSilkScarf ? 34 : item == kSuit ? 35 : 36, item == kSuit && flags[kIronedSuit] ? 1 : 0);
		} else if (spot == 9 && item == kBriefcase && flags[kPaintedCase]) {
			say(40, 0);
		} else if (spot == 8 || spot == 9) {
			speak(1010000 + 10 * _random.getRandomBit());
		} else if (spot == 10 && tool) {
			say(44, 0);
			if (!flags[kTriedLaundryDoor])
				say(43, 2);
			flags[kTriedLaundryDoor] = 1;
		} else if (spot == 11) {
			if (item == kSuit)
				say(76, flags[kIronedSuit]);
			else
				say(47, item == kGasMask && flags[kOpenedCans] ? 1 : 0);
		} else if (spot == 12 || (spot == 15 && item == kSpray)) {
			speak(1012000 + 10 * _random.getRandomNumber(3));
		} else if (spot == 15) {
			if (item == kBriefcase || money)
				rejectChapter6Item(item);
			else if (tool || item == kBlowtorch || item == kAlleyFunnel)
				say(item == kAlleyFunnel ? 57 : 59, 0);
			else
				speak(1011000 + 10 * _random.getRandomNumber(3));
		} else if (spot == 16) {
			say(62, 0);
		} else if (spot == 1 || spot == 4 || spot == 10 || spot == 17) {
			rejectThrow();
		} else {
			rejectPlacement(true);
		}
		return;
	}

	switch (spot) {
	case 1:
		if (look) {
			say(1, flags[kLaundryUnlocked] ? 2 : 0);
			if (flags[kTriedLaundryExit])
				say(1, flags[kLaundryUnlocked] ? 3 : 1);
		} else if (!flags[kLaundryUnlocked]) {
			if (!flags[kTriedLaundryExit]) {
				walkTo(805, 280, 7);
				animate(16, 0, 10);
				say(2, 0);
				animate(16, 10, 0);
				flags[kTriedLaundryExit] = 1;
			}
			say(2, 1);
		} else {
			walkTo(805, 280, 7);
			animate(16, 0, 10);
			enter(kAlley, Common::Point(1566, 488), 3);
		}
		break;
	case 2:
		if (flags[kTakenSuit]) {
			say(look ? 7 : 8, look ? 2 : 3);
		} else {
			walkTo(776, 510, 1);
			animate(8, 1, 11);
			say(look ? 7 : 8, 0);
			animate(8, 11, 8);
			say(look ? 7 : 8, 1);
			animate(8, 16, 20);
			if (!look) {
				flags[kTakenSuit] = 1;
				take(kSuit, lineId(8, 2));
			}
		}
		break;
	case 3:
		if (look) {
			say(12, flags[kTakenFlyers] ? _random.getRandomBit() : 0);
		} else if (flags[kTakenFlyers]) {
			say(13, 2);
		} else {
			walkTo(699, 507, 7);
			say(13, 0);
			reachForItem(false);
			flags[kTakenFlyers] = 1;
			take(kFlyers, lineId(13, 1));
			reachForItem(true);
		}
		break;
	case 4:
		if (look) {
			say(16, _random.getRandomBit());
		} else {
			walkTo(499, 541, 7);
			animate(7, 1, 26);
			flags[kUsingLaundryWindow] = 1;
			_camera.y = kHeight;
			animate(11, 1, 8);
		}
		break;
	case 5:
		if (look)
			refuse();
		else if (flags[kFreightLiftUp])
			walkTo(782, 560, 7);
		else
			walkTo(944, 272, 7);
		break;
	case 6:
		if (!flags[kSeenBuckets] || (look && !_random.getRandomNumber(3))) {
			walkTo(499, 541, 7);
			animate(7, 28, 54);
			say(23, 0);
			animate(7, 37, 28);
			flags[kSeenBuckets] = 1;
			if (!look)
				say(24, 0);
		} else if (look) {
			say(23, _random.getRandomBit());
		} else if (_random.getRandomBit()) {
			say(24, 1);
		} else {
			speak(1011000);
		}
		break;
	case 7:
		if (look) {
			const uint roll = flags[kSeenLaundryIron] ? _random.getRandomNumber(3) : 0;
			if (roll < 2) {
				say(26, 0);
				if (!roll)
					say(26, 1);
				flags[kSeenLaundryIron] = 1;
			} else {
				say(26, 2);
			}
		} else {
			say(27, flags[kTriedLaundryIron] ? _random.getRandomBit() : 0);
			flags[kTriedLaundryIron] = 1;
		}
		break;
	case 8:
	case 9:
		say((spot == 8 ? 32 : 38) + (look ? 0 : 1), look ? _random.getRandomBit() : 0);
		break;
	case 10:
		if (look) {
			say(42, flags[kOpenedLaundryDoor] && (!flags[kSeenLaundryDoor] || _random.getRandomBit()) ? 1 : 0);
			flags[kSeenLaundryDoor] = flags[kOpenedLaundryDoor];
		} else if (!flags[kOpenedLaundryDoor] || !_random.getRandomNumber(3)) {
			walkTo(887, 1183, 1);
			animate(9, 0, 27);
			say(flags[kOpenedLaundryDoor] ? 43 : 42, 0);
			flags[kOpenedLaundryDoor] = 1;
		} else {
			say(43, 1);
			if (!flags[kTriedLaundryDoor])
				say(43, 2);
			flags[kTriedLaundryDoor] = 1;
		}
		break;
	case 11:
		if (look) {
			say(45, flags[kSeenLaundryChute] ? _random.getRandomBit() : 0);
			flags[kSeenLaundryChute] = 1;
		} else {
			walkTo(333, 1203, 0);
			animate(5);
			showLaundryChute(true);
			animate(26, 0, 24, 27);
			talkThroughChute();
			if (checkPlan())
				return;
			if (_background.h == kHeight) {
				showLaundryChute(false);
				_state.facing = 4;
			}
		}
		break;
	case 12:
		say(look ? 49 : 50, _random.getRandomBit());
		break;
	case 13:
	case 14:
		if (look) {
			if (_random.getRandomNumber(9) < 4)
				say(spot == 13 ? 51 : 53, spot == 13 ? 2 : 0);
			else
				say(51, _random.getRandomBit());
		} else if (spot == 13 && !flags[kCheckedLaundryTankA]) {
			say(52, 0);
			flags[kCheckedLaundryTankA] = 1;
		} else if (spot == 13 || flags[kCheckedLaundryTank] == 2) {
			speak(1015000 + 10 * _random.getRandomBit());
		} else {
			walkTo(606, 1170, 0);
			animate(10, 1, 31);
			say(54, flags[kCheckedLaundryTank] ? 1 : 0);
			animate(10, 32, 45);
			if (!flags[kCheckedLaundryTank])
				flags[kCheckedLaundryTank] = _random.getRandomNumber(3) ? 2 : 1;
		}
		break;
	case 15:
		say(look ? 55 : 56, _random.getRandomBit());
		break;
	case 16:
		animate(11, 27, 30);
		if (look) {
			_animation = 11;
			_frame = 30;
			say(60, 0);
			animate(11, 30, 27);
		} else {
			animate(11, 49, 55);
			flags[kFoundScarf] = 1;
			take(kSilkScarf, lineId(61, 0));
		}
		break;
	case 17:
		if (look) {
			say(63, 0);
		} else {
			animate(11, 60, 65);
			flags[kUsingLaundryWindow] = 0;
			_camera.y = 0;
			animate(7, 16, 1);
		}
		break;
	}
}

void RunawayEngine::listenToGina(uint row, uint variant) {
	// Brian raises the can to his ear, then brings it back to his mouth.
	animate(26, 43, 47, 27);
	say(row, variant, true);
	animate(26, 46, 43, 27);
}

void RunawayEngine::talkThroughChute() {
	byte *flags = _state.flags;
	flags[kTalkedToGina] = 1;
	say(90, 0);
	listenToGina(91, 0);
	while (running()) {
		Common::Array<Choice> options;
		if (flags[kTakenSuit])
			options.push_back({92, flags[kIronedSuit] ? 7U : 2U});
		else
			options.push_back({92, flags[kAskedGinaSuit] ? 1U : 0U});
		if (!flags[kTakenBills])
			options.push_back({92, 15});
		else if (!hasItem(kTenMillion) && flags[kCaseContents] < 2)
			options.push_back({92, 18});
		else
			options.push_back({92, flags[kOpenedCans] ? 32U : 30U});
		options.push_back({92, 40});
		options.push_back({92, flags[kExaminedIronHook] && !flags[kAskedGinaMovie] ? 41U : 43U});
		options.push_back({92, 50});
		const int answer = choose(options);
		if (answer < 0) {
			say(92, 50);
			listenToGina(93, 50);
			break;
		}
		const uint topic = options[answer].variant;
		if (topic != 7 && topic != 41)
			listenToGina(93, topic);
		switch (topic) {
		case 0:
			flags[kAskedGinaSuit] = 1;
			break;
		case 2:
			say(92, 3);
			say(92, 4);
			animate(26, 43, 47, 27);
			waitMovie(3000);
			animate(26, 46, 43, 27);
			say(92, 5);
			waitMovie(500);
			say(92, 6);
			animate(26, 43, 47, 27);
			playEffect(91);
			waitMovie(5000);
			animate(26, 51, 88, 27);
			_animation = 26;
			_frame = 88;
			say(92, 10);
			animate(26, 106, 115, 27);
			// Gina sends the suit down on the line outside the window.
			if (!loadBackground(kScene6050, 0)) {
				fail("Cannot return to the Runaway 3 laundry");
				return;
			}
			removeItem(kSuit);
			animate(22, 0, 40, 23, _restoredContent ? lineId(0, 50) : 0);
			flags[kIronedSuit] = 1;
			_animation = 22;
			_companion = 23;
			_frame = 40;
			take(kSuit, lineId(0, 51));
			if (!flags[kPaintedCase])
				say(0, 52);
			else if (flags[kCaseContents] < 3 || !flags[kGotScript])
				say(0, 53);
			animate(24, 0, 8, 25);
			_state.position = Common::Point(679, 511);
			_state.facing = 7;
			_walk.reset(_state.position);
			return;
		case 7:
			say(92, 8);
			break;
		case 15:
		case 18:
			say(92, topic + 1);
			listenToGina(93, topic + 1);
			say(92, topic + 2);
			break;
		case 30:
			say(92, 31);
			break;
		case 32:
			if (!flags[kAskedGinaTrap]) {
				say(92, 33);
				listenToGina(93, 34);
				flags[kAskedGinaTrap] = 1;
			}
			say(92, 34);
			break;
		case 40:
			while (running()) {
				Common::Array<Choice> memories;
				for (uint i = 0; i <= 4; ++i)
					memories.push_back({94, i});
				memories.push_back({94, 6});
				const int memory = choose(memories);
				if (memory < 0 || memory == 5)
					break;
				listenToGina(95, memory);
				if (memory == 0)
					playMovieRange("DATAVD31.000", 1, 642);
				else if (memory == 4)
					say(94, 5);
			}
			break;
		case 41:
			animate(26, 43, 47, 27);
			say(93, 41, true);
			say(93, 42, true);
			animate(26, 46, 43, 27);
			flags[kAskedGinaMovie] = 1;
			break;
		case 50:
			return;
		}
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
