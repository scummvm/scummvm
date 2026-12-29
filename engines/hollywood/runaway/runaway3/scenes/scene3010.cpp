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

const Room kScene3010 = {kCabinExterior, 1824, 720, 23, "RESOURCE.C01", 0, 1, 3};

void RunawayEngine::drawCabinExterior() {
	const bool gabbo = _state.flags[kGabboAtBridge];
	if (!gabbo)
		drawAnimation(12, 0);
	if (!_state.flags[kBennettAway])
		drawAnimation(13, 0);
	if (_state.flags[kVisitedShed])
		drawAnimation(14, 0);

	const int y = _state.position.y;
	const byte zone = walkZone();
	drawActor();
	if (zone == 25 || (zone == 23 && _state.flags[kVisitedShed]) || (zone == 22 && y < 237))
		drawAnimation(gabbo ? 22 : 8, 0, true);
	if (y < 313)
		drawAnimation(gabbo ? 21 : 7, 0, true);
	if (y < 442 && _animation != 17)
		drawAnimation(6, 0, true);
	drawAnimation(5, 0, true);
	// The leaves in front of the camera scroll independently of the bridge.
	drawAnimation(9, 0, false, 240 - _camera.x);
	drawAnimation(10, 0, false, -2 * _camera.x);
	drawAnimation(11, 0, false, 3 * (544 - _camera.x));
	drawAnimation(4, 0, false, _camera.x);
	if (_npcFrame)
		drawAnimation(18, _npcFrame + (_npcFrame == 32 && _speaking && _npc ? mouthFrame() : 0));
}

void RunawayEngine::advanceBridge() {
	// Gabbo has two ways to climb up, a talking pose and a common retreat.
	if (_npcFrame == 31 || _npcFrame == 82)
		_npcFrame = 32;
	else if (_npcFrame == 131)
		_npcFrame = 0;
	else if (_npcFrame != 32)
		++_npcFrame;
}

void RunawayEngine::approachGabbo() {
	byte *flags = _state.flags;
	_npcFrame = _random.getRandomBit() ? 1 : 52;
	walkTo(892, 384, 3);
	while (running() && _npcFrame != 32) {
		if (poll(false))
			_npcFrame = 32;
		tick();
	}

	// Walking onto the bridge provokes a different response from calling
	// to Gabbo from the bank. Both routes can start the first conversation.
	byte &warnings = flags[kBridgeWarnings];
	uint response = 0;
	if (flags[kTalkedUnderBridge]) {
		if (warnings < 2)
			response = ++warnings;
		else {
			const uint roll = _random.getRandomNumber(99);
			response = roll < 25 ? 0 : roll < 65 ? 2 : 3;
		}
	}
	if (!response)
		say(15, 1, true);
	else
		say(25, response == 2 ? 3 : 0, true);
	animate(17, 1, 10);
	_animation = 17;
	_frame = 11;
	if (!response) {
		say(15, 2);
		say(15, 3, true);
		flags[kTalkedUnderBridge] = 1;
	} else if (response == 1) {
		say(25, 1);
		say(25, 2, true);
	}
	if (response != 1)
		say(15, 4);
	_npcFrame = 84;
	animate(17, 10, 0);
	walkTo(1152, 308, 3);
}

void RunawayEngine::lookUnderBridge() {
	byte *flags = _state.flags;
	if (flags[kGabboAtBridge]) {
		if (!flags[kTalkedUnderBridge]) {
			say(13, 4);
		} else {
			const uint roll = flags[kSeenGabboUnderBridge] ? _random.getRandomNumber(59) : 0;
			say(13, roll < 30 ? 5 : roll < 44 ? 0 : 3);
			flags[kSeenGabboUnderBridge] = 1;
		}
	} else if (flags[kTakenCutters]) {
		// The unused "nothing else down there" remark belongs to this search.
		static const byte replies[] = {7, 3, 6};
		say(13, replies[_random.getRandomNumber(_restoredContent ? 2 : 1)]);
	} else {
		walkTo(892, 384, 3);
		animate(17, 1, 10);
		_animation = 17;
		_frame = 11;
		say(13, 0);
		playMusicCue(13);
		say(13, 1);
		animate(17, 30, 132);
		waitMovie(1000);
		animate(17, 142, 145);
		take(kWireCutters, lineId(13, 2));
		flags[kTakenCutters] = 1;
		_state.position = Common::Point(835, 449);
		_state.facing = 5;
		animate(19);
		walkTo(596, 442, 1);
	}
}

void RunawayEngine::cabinExteriorAction(byte spot, Verb verb, byte item) {
	const byte sinkholeAction = _sinkholeAction;
	static const Common::Point targets[] = {
		{1368, 238}, {1596, 230}, {1158, 252}, {1500, 231}, {892, 720}, {1515, 263}, {1643, 234},
		{10, 563}, {0, 0}, {0, 0}, {1596, 230}, {892, 720}, {1706, 273}
	};
	if (spot && spot <= ARRAYSIZE(targets) && (item || verb != kGo))
		walkInView(_state.position, runawayFacingTo(_state.position, targets[spot - 1]));

	byte *flags = _state.flags;
	if (item) {
		if (spot == 2 || spot == 11) {
			if (item == kCabinKeys && flags[kVisitedShed]) {
				say(7, 1);
			} else if (item == kCabinKeys) {
				speak(5000 + _random.getRandomNumber(2) * 10);
				walkTo(1596, 230, 1);
				enterChapter3(3111);
			} else if (flags[kVisitedShed]) {
				if (item != kWireCutters && _random.getRandomBit())
					inventoryLine(62, 1);
				else
					inventoryLine(63, 0);
			} else if (item == kWireCutters) {
				say(8, 0);
			} else {
				repeatLine(kTriedPadlockItem, 9, 2);
			}
		} else if ((spot == 5 || spot == 12) && flags[kTalkedUnderBridge]) {
			say(16, 0);
		} else if (spot == 1) {
			if (_random.getRandomBit())
				inventoryLine(62, 1);
			else
				inventoryLine(63, 0);
		} else if (spot == 6 || spot == 7) {
			refuseInsert();
		} else {
			refuseDiscard();
		}
		return;
	}

	const bool look = verb == kLook;
	switch (spot) {
	case 1:
		if (look) {
			repeatLine(kSeenCabin, 2, 3);
		} else {
			walkTo(1434, 268, 7);
			animate(15);
			enterChapter3(3151);
		}
		break;
	case 2:
	case 11:
		if (look) {
			if (flags[kVisitedShed])
				say(5, 2 + _random.getRandomBit());
			else
				say(5, (flags[kSeenPadlock] || flags[kTakenCabinKeys]) && _random.getRandomNumber(4) < 3);
		} else if (spot == 11) {
			repeatLine(kTriedPadlock, 6, 2);
		} else {
			walkTo(1596, 230, 1);
			if (flags[kTakenCabinKeys]) {
				if (!flags[kVisitedShed])
					say(4, 1);
				enterChapter3(3111);
			} else {
				say(4, 0);
				flags[kSeenPadlock] = 1;
			}
		}
		break;
	case 3:
	case 4:
		if (look) {
			repeatLine(kSeenPorch, 11, 3);
		} else {
			walkTo(spot == 3 ? 1160 : 1500, spot == 3 ? 264 : 231, 7);
			enterChapter3(spot == 3 ? 3102 : 3103);
		}
		break;
	case 5:
	case 12:
		if (look) {
			lookUnderBridge();
		} else if (spot == 5) {
			if (!flags[kTakenCutters])
				lookUnderBridge();
			else
				repeatLine(kTriedBridge, 14, 2);
		} else if (!flags[kTalkedUnderBridge]) {
			lookUnderBridge();
			for (uint i = 0; i <= 4; ++i)
				say(15, i, i % 2);
			flags[kTalkedUnderBridge] = 1;
		} else {
			say(15, 5 + _random.getRandomBit());
		}
		break;
	case 6:
		repeatLine(look ? kSeenGinaCar : kTriedGinaCar, look ? 17 : 18, 2);
		break;
	case 7:
		if (look) {
			repeatLine(kSeenBennettCar, 19, 2);
		} else {
			byte &attempt = flags[kTriedBennettCar];
			const bool first = attempt < 2 ? attempt++ == 0 : _random.getRandomBit();
			say(first ? 20 : 18, first ? 1 : 0);
		}
		break;
	case 8:
		repeatLine(look ? kSeenRoad : kTriedRoad, look ? 22 : 23, 2);
		break;
	case 13:
		if (look) {
			say(32, _random.getRandomBit());
		} else if (sinkholeAction) {
			say(33, 2);
		} else {
			say(33, 0);
			walkInView(_state.position, 4);
			say(33, 1);
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
