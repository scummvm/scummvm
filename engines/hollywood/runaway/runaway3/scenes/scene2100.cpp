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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

// The demo loads B90 for Marcelo's room, but its captions and dialogue still use room 10.
const Room kScene2100 = {kBedroom, 1280, 1440, 20, "RESOURCE.B90", 0, 1, 3};

void RunawayEngine::drawBedroom() {
	if (_camera.y) {
		drawAnimation(6, _animation == 7 ? MIN<uint>(_frame, 22) : _animation == 8 ? 23 + MIN<uint>(_frame, 20) : 43);
		drawAnimation(10, 0);
	} else {
		const uint mouth = _speaking && _npc ? mouthFrame() : 0;
		drawAnimation(9, mouth == 0 ? 0 : mouth == 1 ? 286 : 136 + mouth);
	}
	if (!_camera.y && hasItem(kClips))
		drawAnimation(17, 0);
	drawActor();
	drawAnimation(_camera.y ? 4 : 5, 0, true);
	if (!_camera.y)
		drawAnimation(18, _companion == 18 ? _frame : _state.flags[kCutElastics] ? 45 : 0);
}

void RunawayEngine::switchView() {
	// The two views of the bedroom are stacked in one background and mask.
	if (_camera.y) {
		walkInView(Common::Point(710, 1375), 4);
		_state.position = Common::Point(547, 550);
		_state.facing = 1;
		_camera.y = 0;
	} else {
		walkInView(Common::Point(475, 585), 4);
		_state.position = Common::Point(708, 1328);
		_state.facing = 0;
		_camera.y = kHeight;
	}
	_walk.reset(_state.position);
}

void RunawayEngine::bedroomAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	if (item) {
		if (spot == 1 || spot == 22) {
			useOnMarcelo(item);
		} else if (spot == 36 && item == kMachete && !flags[kCutElastics]) {
			say(64, 0);
			walkTo(947, 408, 3);
			animate(19, 0, 44, 18);
			flags[kCutElastics] = 1;
			take(kElastics, 1006000);
		} else if (spot == 11 && item == kMachete) {
			say(53, 0);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
	case 22:
		if (look) {
			if (spot == 22)
				say(8, _random.getRandomNumber(1));
			else
				say(3, flags[kOfferedBox] ? 2 : flags[kOfferedBraces] ? 3 : _random.getRandomNumber(1));
		} else {
			walkTo(523, 535, 7);
			talkToMarcelo();
		}
		break;
	case 2:
		if (look) {
			say(13, hasItem(kMachete) ? 11 : 10);
		} else if (!hasItem(kMachete)) {
			walkTo(963, 410, 1);
			animate(13, 0, 40);
			_animation = 13;
			_frame = 41;
			say(14, 2);
			animate(13, 42);
			take(kMachete, lineId(13, 11));
		} else {
			say(14, 11 + _random.getRandomNumber(1));
		}
		break;
	case 3:
		say(look ? 15 : 16, _random.getRandomNumber(look ? 3 : 2));
		break;
	case 4:
		say(look ? 17 : 18, _random.getRandomNumber(look ? 1 : 2));
		break;
	case 5:
		if (look)
			say(19, _random.getRandomNumber(1));
		else
			say(20, 0);
		break;
	case 6:
		if (look) {
			say(33, flags[kSeenWindow] ? 1 + _random.getRandomNumber(1) : 0);
			flags[kSeenWindow] = 1;
		} else if (!flags[kOpenedWindow]) {
			say(34, 0);
			say(34, 1);
			flags[kOpenedWindow] = 1;
		} else {
			say(34, _random.getRandomNumber(1) * 2);
		}
		break;
	case 7:
		if (look) {
			say(21, 1 + _random.getRandomNumber(1));
		} else if (!hasItem(kClips)) {
			say(22, 20);
			walkTo(963, 410, 1);
			reachForClips(false);
			take(kClips, lineId(22, 21));
			reachForClips(true);
		} else {
			say(22, 3);
		}
		break;
	case 8:
		say(look ? 23 : 24, _random.getRandomNumber(look ? 2 : 1));
		break;
	case 9:
	case 16:
		if (look)
			say(spot == 9 ? 27 : 25, _random.getRandomNumber(2));
		else if (spot == 9 && flags[kTriedHatch])
			say(28, 0);
		else
			say(26, flags[kTriedHatch] ? 1 : 0);
		break;
	case 11:
		if (!look) {
			say(36, _random.getRandomNumber(1));
		} else if (!flags[kSeenPoster]) {
			say(35, 0);
			say(35, 1);
			flags[kSeenPoster] = 1;
		} else {
			say(35, _random.getRandomNumber(1) * 2);
		}
		break;
	case 12:
		if (look) {
			say(2, _random.getRandomNumber(1));
		} else {
			walkTo(727, 1262, 0);
			animate(7);
			enter(kCorridor, Common::Point(324, 520), 3);
			animate(6, 0, 13, 7);
		}
		break;
	case 15:
		if (look) {
			say(11, flags[kTriedHatch] ? 2 + _random.getRandomNumber(1) : flags[kSeenHatch]);
			flags[kSeenHatch] = 1;
		} else {
			tryHatch();
		}
		break;
	case 18:
		if (!look)
			say(32, flags[kTriedHatch] ? 0 : 1);
		else if (_random.getRandomNumber(1))
			say(29, 3);
		else
			say(31, 0);
		break;
	case 19:
		if (look)
			say(29, (flags[kTriedHatch] ? 0 : 2) + _random.getRandomNumber(1));
		else if (flags[kTriedHatch])
			say(30, _random.getRandomNumber(1));
		else
			refuse();
		break;
	case 20:
		speak((look ? 270000 : 271000) + 10 * _random.getRandomNumber(look ? 4 : 11));
		break;
	case 36:
		if (!look) {
			say(63, 10 + _random.getRandomNumber(1));
		} else if (flags[kCutElastics] || flags[kSeenSuitcase]) {
			say(62, 1);
			say(62, 2);
		} else {
			say(62, 0);
			flags[kSeenSuitcase] = 1;
		}
		break;
	default:
		refuse();
	}
}

void RunawayEngine::reachForClips(bool returning) {
	// This pickup uses the first three cels of the regular reach action.
	const uint32 start = _system->getMillis();
	while (running()) {
		const uint frame = (_system->getMillis() - start) / kFrameTime;
		if (frame >= 3 || poll(false))
			break;
		_playerFrame = returning ? 96 - frame : 94 + frame;
		tick();
	}
	_playerFrame = 0;
}

void RunawayEngine::tryHatch() {
	if (_state.flags[kTriedHatch]) {
		say(12, 4 + _random.getRandomNumber(1));
		return;
	}
	say(12, 50);
	walkTo(481, 1318, 7);
	animate(14, 0, 21);
	_animation = 14;
	_frame = 22;
	say(12, 2);
	animate(14, 23, 59);
	_animation = 14;
	_frame = 59;
	say(12, 3);
	animate(14, 60, 90);
	_state.position = Common::Point(457, 1346);
	_state.facing = 3;
	say(12, 4);
	say(12, 5);
	_state.flags[kTriedHatch] = 1;
}

void RunawayEngine::talkToMarcelo() {
	byte *flags = _state.flags;
	say(90, flags[kMetMarcelo] ? 20 + _random.getRandomNumber(1) : 20);
	flags[kMetMarcelo] = 1;
	while (running()) {
		Common::Array<Choice> options;
		if (flags[kTriedHatch])
			options.push_back({92, flags[kOfferedBox] ? 3u : flags[kAskedHatch] ? 1u : 0u});
		options.push_back({92, flags[kTriedHatch] || flags[kAskedAct] ? 11u : 10u});
		if (!flags[kOfferedBraces])
			options.push_back({92, flags[kAskedRope] ? 25u : 20u});
		if (!flags[kAskedFlower])
			options.push_back({92, 26});
		options.push_back({92, 34});
		const int choice = choose(options);
		if (choice < 0)
			return;
		const uint variant = options[choice].variant;
		say(93, variant, true);
		switch (variant) {
		case 0:
		case 1:
			flags[kAskedHatch] = 1;
			break;
		case 10:
		case 11:
			flags[kAskedAct] = 1;
			askAboutAct();
			break;
		case 20:
			for (uint i = 21; i <= 23; ++i) {
				say(92, i);
				say(93, i, true);
			}
			say(92, 24);
			flags[kAskedRope] = 1;
			break;
		case 26:
			askAboutFlower();
			flags[kAskedFlower] = 1;
			break;
		case 34:
			return;
		}
	}
}

void RunawayEngine::askAboutAct() {
	uint next = 0;
	while (running()) {
		Common::Array<Choice> options;
		if (!_state.flags[kAskedBox])
			options.push_back({94, 0});
		if (_state.flags[kTriedHatch] && !hasItem(kBox))
			options.push_back({94, 2});
		if (!next)
			options.push_back({94, _state.flags[kAskedRetirement] ? 11u : 10u});
		else if (next <= 17)
			options.push_back({96, next});
		options.push_back({94, 22});
		const int choice = choose(options);
		if (choice < 0)
			return;
		const uint variant = options[choice].variant;
		if (variant == 22)
			return;
		if (options[choice].row == 96) {
			say(97, next++, true);
		} else if (variant == 0) {
			say(95, 0, true);
			_state.flags[kAskedBox] = 1;
		} else if (variant == 2) {
			say(95, 2, true);
			say(94, 3);
			take(kBox, lineId(94, 4));
			say(95, 5, true);
		} else {
			say(95, 10, true);
			_state.flags[kAskedRetirement] = 1;
			next = 12;
		}
	}
}

void RunawayEngine::askAboutFlower() {
	bool real = true;
	uint next = 31;
	while (running()) {
		Common::Array<Choice> options;
		if (real)
			options.push_back({94, 30});
		if (next <= 34)
			options.push_back({94, next});
		options.push_back({94, 36});
		const int choice = choose(options);
		if (choice < 0)
			return;
		const uint variant = options[choice].variant;
		say(95, variant, true);
		if (variant == 36)
			return;
		if (variant == 30)
			real = false;
		else
			++next;
	}
}

void RunawayEngine::useOnMarcelo(byte item) {
	byte *flags = _state.flags;
	if (item == kElastics && !flags[kMadeBraces]) {
		speak(1019010);
	} else if (item == kBox || item == kElastics) {
		walkTo(523, 535, 7);
		const bool box = item == kBox;
		const Flag offered = box ? kOfferedBox : kOfferedBraces;
		if (flags[box ? kOfferedBraces : kOfferedBox]) {
			finishDemo(box ? 5 : 6);
		} else if (flags[offered]) {
			say(box ? 5 : 6, 10 + _random.getRandomNumber(1));
		} else {
			for (uint i = 0; i <= (box ? 4u : 6u); ++i)
				say(box ? 5 : 6, i, box ? i == 2 : i % 2 != 0);
			flags[offered] = 1;
		}
	} else if (item == kFlower) {
		say(43, 0);
	} else {
		refuse();
	}
}

void RunawayEngine::performAct(uint row) {
	say(row, 20);
	say(5, 21);
	say(5, 22, true);
	animate(16, 0, 44);
	_animation = 16;
	_frame = 44;
	say(5, 23);
	say(5, 24, true);
	animate(16, 45, 68);
	_animation = 16;
	_frame = 68;
	say(5, 25);
	_animation = -1;
	_music.stop();
	playMovie("DATAVB05.000");
}

} // End of namespace Runaway3
} // End of namespace Hollywood
