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

const Room kScene1100 = {kGrave, 1380, 720, 18, "RESOURCE.A10", 0, 1, 3};

void RunawayEngine::translateManual() {
	enter(kGrave, Common::Point(960, 431), 7);
	// The second half has separate shots with and without the wreath ribbon.
	if (_state.flags[kTookRibbon]) {
		playMovieRange("DATAVA14.000", 1, 1172);
		playMovieRange("DATAVA14.000", 1406, 1635);
	} else {
		playMovieRange("DATAVA14.000", 1, 1405);
	}
	_state.flags[kTranslatedManual] = 1;
	removeItem(kManual);
	take(kManual, lineId(50, 21));
	animate(16);
}

void RunawayEngine::enterGrave(bool opening) {
	if (_state.room == kCryptExterior) {
		enter(kGrave, Common::Point(990, 375), 4);
		walkTo(985, 395, 4);
	} else if (_state.room == kCemeteryPath) {
		enter(kGrave, Common::Point(1379, 478), 5);
		walkTo(1120, 478, 5);
	} else {
		_state.room = kGrave;
		const bool credits = opening && playOpeningCredits();
		enter(kGrave, Common::Point(906, 424), 5);
		if (!opening)
			return;
		const bool firstMovie = credits && playMovie("DATAVA20.000");
		_audio.stopSpeech();
		_speaking = false;
		_subtitle.clear();
		if (!firstMovie) {
			// A skip can leave the cemetery loops in the middle of a fade.
			for (SoundChannel &channel : _ambience)
				channel.setVolume(kCemeteryVolume);
			return;
		}
		if (!showChapterTitle(1) || !waitMovie(3000) || !fadeMovie(1280, false) || !playMovie("DATAVA21.000"))
			return;
		animate(17, 0, 18);
		_animation = 17;
		_frame = 19;
		for (uint i = 56; i <= 60; ++i)
			say(60, i);
		animate(17, 38, 58);
		_animation = 17;
		_frame = 59;
		say(60, 61);
		say(60, 62);
		animate(17, 78);
		say(0, 0);
	}
}

void RunawayEngine::advanceRaven() {
	// The bird lands on the headstone, hops onto the slab and can fly
	// away from either perch. The clickable area follows its position.
	byte &frame = _state.flags[kRavenFrame];
	if (!frame) {
		if (_ravenDelay)
			--_ravenDelay;
		else {
			frame = 7;
			_ravenDelay = _random.getRandomNumberRng(41, 59) * 12;
		}
		return;
	}
	if (_ravenDelay)
		--_ravenDelay;
	switch (frame) {
	case 55:
	case 130: {
		const bool slab = frame == 130;
		if (!_ravenDelay) {
			frame = slab ? 221 : 194;
		} else if (_random.getRandomNumber(19) == 0) {
			static const byte poses[][5] = {{56, 75, 93, 106, 113}, {131, 151, 163, 169, 169}};
			frame = poses[slab][_random.getRandomNumber(4)];
		}
		break;
	}
	case 73:
	case 91:
	case 104:
	case 111:
	case 192:
		frame = 55;
		break;
	case 149:
	case 161:
	case 167:
		frame = 130;
		break;
	case 211:
	case 237:
		frame = 0;
		_ravenDelay = _random.getRandomNumberRng(16, 34) * 12;
		break;
	default:
		++frame;
		break;
	}
	if (frame == 82 || frame == 87 || frame == 93 || frame == 101 || frame == 106 ||
			frame == 151 || frame == 157 || frame == 163 || frame == 223)
		playEffect(36 + _random.getRandomBit());
	else if (frame == 25 || frame == 81 || frame == 169 || frame == 195)
		playEffect(50);
}

void RunawayEngine::drawGrave() {
	if (_animation == 10 || _animation == 11) {
		drawAnimation(_animation, 0);
		return;
	}
	if (_state.flags[kTookRibbon])
		drawAnimation(12, 0);
	if (_state.flags[kRavenFrame])
		drawAnimation(13, _state.flags[kRavenFrame]);
	drawActor();
	if (_state.position.y < 438)
		drawAnimation(5, 0, true);
	drawAnimation(4, 0, true);
	drawAnimation(9, 0, true);
}

void RunawayEngine::graveAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 4 || spot == 5) {
			if (item == kPhone) {
				walkTo(652, 486, 1);
				say(35, flags[kCalledBrian] ? 3 : 0);
				animate(15, 0, 30);
				_animation = 15;
				_frame = 31;
				say(35, 1, true);
				animate(15, 35);
				say(35, flags[kCalledBrian] ? 4 : 2);
				flags[kCalledBrian] = 1;
			} else if (item == kRibbon && spot == 4)
				say(18, 0);
			else if (item == kBasket)
				speak(29100);
			else if (item == kBollard || item == kProp)
				repeatLine(kHitSlab, 16, 4);
			else if (item == kStrap || item == kOtherStrap)
				say(17, 0);
			else if (item == kCryptKey || item == kFile)
				say(item == kCryptKey ? 20 : 21, 0);
			else
				refuse();
		} else if (spot == 7 || spot == 8) {
			switch (item) {
			case kPhone: say(26, 0); break;
			case kFile: say(27, 0); break;
			case kBasket: say(30, 0); break;
			case kCryptKey: say(28, 0); break;
			case kRibbon:
			case kStrap:
			case kOtherStrap:
				if (!flags[kTiedRaven] || _random.getRandomBit())
					say(25, 0);
				else
					speak(11000 + _random.getRandomNumber(3) * 10);
				flags[kTiedRaven] = 1;
				break;
			case kBollard:
			case kProp:
				repeatLine(kHitRaven, 24, 2);
				break;
			case kGrinder:
			case kLongGrinder:
				say(24, 0);
				break;
			case kUrn:
			case kTorch:
			case kManual:
			case kWoodenBox:
				speak(17000);
				break;
			default:
				refuse();
				break;
			}
		} else if (spot <= 3) {
			if (item == kCryptKey && flags[kRavenFrame])
				say(32, 0);
			else if (item == kCryptKey || _random.getRandomNumber(99) < 40)
				speak(17000);
			else
				speak(10000 + _random.getRandomBit() * 10);
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			say(2, !flags[kMetAgatha] ? 0 : flags[kAgathaOutside] ? 3 : 1 + _random.getRandomBit());
		} else {
			walkTo(1136, 307, 3);
			if (!flags[kMetAgatha])
				say(1, 0);
			enterExterior();
		}
		break;
	case 2:
		if (look)
			say(4, flags[kSeenPath] ? _random.getRandomBit() : 0);
		else {
			walkTo(1379, 478);
			enterPath();
		}
		break;
	case 3:
		if (look) {
			if (!flags[kVisitedCrypt])
				say(6, 0);
			else if (flags[kMetAgatha] && !flags[kAgathaOutside])
				say(6, 1);
			else
				repeatLine(kSeenCryptFromGrave, 6, 2, 2);
		} else {
			if (!flags[kVisitedCrypt])
				say(5, 0);
			walkTo(1379, 478);
			enterCrypt();
		}
		break;
	case 4:
		walkTo(904, 519, 7);
		if (look) {
			if (flags[kTookRibbon]) {
				say(7, flags[kSeenBareWreath] ? 3 : 2);
				flags[kSeenBareWreath] = 1;
			} else {
				say(7, flags[kSeenWreath] ? 0 : 1);
				flags[kSeenWreath] = 1;
			}
		} else if (flags[kTookRibbon]) {
			say(8, 3 + _random.getRandomBit());
		} else {
			say(8, 0);
			animate(6, 0, 8);
			_animation = 6;
			_frame = 9;
			say(8, 1);
			animate(6, 28, 32);
			flags[kTookRibbon] = 1;
			take(kRibbon, lineId(8, 2));
			animate(6, 33);
		}
		break;
	case 5:
		walkTo(652, 486, 1);
		if (look) {
			if (flags[kRavenFrame] >= 130 && flags[kRavenFrame] <= 176) {
				say(9, 3);
				flags[kRavenFrame] = 221;
				animate(14);
			}
			animate(7, 0, 7);
			_animation = flags[kTookRibbon] ? 11 : 10;
			repeatLine(kReadSlab, 9, 3);
			animate(7, 30, 33);
		} else {
			repeatLine(kTriedSlab, 10, 4);
		}
		break;
	case 6:
		if (look) {
			if (lookingForSwede())
				repeatLine(kSeenGraves, 11, 2);
			else
				say(11, 2 + _random.getRandomNumber(5));
		} else if (!_cemeteryCommands.graves) {
			const uint roll = _random.getRandomNumber(58);
			if (roll < 20)
				speak(13000 + _random.getRandomNumber(2) * 10);
			else if (roll < 45)
				speak(12000 + _random.getRandomNumber(3) * 10);
			else
				say(12, 0);
		} else if (_cemeteryCommands.graves == 3 && !flags[kAgathaOutside]) {
			speak(11010);
		} else {
			say(12, _cemeteryCommands.graves);
		}
		break;
	case 7:
	case 8:
		walkTo(652, 486, 1);
		if (look) {
			repeatLine(kSeenRaven, 22, 3);
		} else if (verb == kTalk) {
			if (flags[kTalkRaven] < 2) {
				say(33, flags[kTalkRaven]++);
			} else {
				const uint roll = _random.getRandomNumber(64);
				say(33, roll < 25 ? 0 : roll < 50 ? 1 : 3);
			}
		} else {
			repeatLine(kTriedRaven, 23, 4);
			flags[kRavenFrame] = spot == 7 ? 194 : 221;
			animate(14);
		}
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
