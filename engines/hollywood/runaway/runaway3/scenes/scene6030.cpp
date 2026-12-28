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

const Room kScene6030 = {kLadder, 1280, 1352, 22, "RESOURCE.D03", 0, 1, 3};

void RunawayEngine::drawLadder() {
	if (_background.h == kHeight) {
		if (_animation == 14 || _animation == 15 || _animation == 16)
			drawActor();
		return;
	}
	if (_state.flags[kChapter6Phase]) {
		if (_animation == 17) {
			drawAnimation(9, _frame > 26 ? _frame - 26 : 0);
			drawAnimation(18, _frame);
			drawAnimation(17, _frame);
			drawAnimation(4, 0, true);
			return;
		}
		drawAnimation(9, 0);
		if (_animation == 8) {
			drawAnimation(8, _frame + (_npc && _speaking ? mouthFrame() : 0));
			return;
		}
	}
	drawAnimation(5, (_time / kFrameTime) % 12);
	drawActor();
	drawAnimation(4, 0, true);
}

void RunawayEngine::ladderAction(byte spot, Verb verb, byte item) {
	if (_state.flags[kChapter6Phase] && (spot == 2 || spot >= 7 || item)) {
		chapter6LadderAction(spot, verb, item);
		return;
	}
	const bool look = verb == kLook;
	if (item) {
		useAlleyItem(spot, item);
		return;
	}

	switch (spot) {
	case 1:
		if (look) {
			say(2, 0);
		} else {
			walkTo(800, 1351, 4);
			enter(kAlley, Common::Point(2047, 460), 5);
			walkTo(1740, 565, 5);
		}
		break;
	case 2:
		if (look) {
			say(6, 0);
		} else {
			walkTo(752, 1154, 1);
			animate(6, 0, 44);
			_music.stop();
			playMovie("DATAVD02.000");
			startSession();
		}
		break;
	case 3:
		if (look)
			say(9, _random.getRandomBit() ? 1 + _state.flags[kAskedCans] : 0);
		else if (_random.getRandomBit())
			say(10, 0);
		else
			speak(1011000 + 10 * _random.getRandomNumber(3));
		break;
	case 4:
		if (look)
			say(13, _random.getRandomBit());
		else
			say(14, _state.flags[kFoodStandAction] ? 1 + _state.flags[kFoodStandAction] : _state.flags[kAskedHunger]);
		break;
	case 5:
		if (look) {
			say(16, _random.getRandomBit());
		} else if (_random.getRandomBit()) {
			say(17, 0);
		} else {
			say(17, 1);
			walkInView(_state.position, 4);
			say(17, 2);
		}
		break;
	case 6:
		say(look ? 19 : 20, _random.getRandomBit());
		break;
	}
}

void RunawayEngine::callFinnegan() {
	byte *flags = _state.flags;
	const bool first = !flags[kCalledFinnegan];
	if (first)
		say(4, 10);
	walkTo(752, 1154, 1);
	say(90, first ? 1 : 5);
	say(91, first ? 1 : 5, true);
	if (first)
		say(90, 2);
	flags[kCalledFinnegan] = 1;
	_camera.y = 0;
	_animation = 8;
	_frame = 25;
	say(91, first ? 2 : 6, true);

	bool ideas = false;
	while (running() && !flags[kPitchedStory]) {
		Common::Array<Choice> options;
		if (ideas) {
			// Four decoys and Brian's real story make up each pitch.
			const uint start = _random.getRandomNumber(6);
			for (uint i = 0; i < 4; ++i) {
				const uint pitch = (start + i) % 7;
				options.push_back({94, pitch < 3 ? pitch : pitch + 1});
			}
			options.insert_at(_random.getRandomNumber(4), Choice(94, 3));
			options.push_back({94, 20});
		} else {
			options.push_back({92, flags[kAskedAppointment] ? 0U : 2U});
			options.push_back({92, 5});
			options.push_back({92, flags[kAskedIdeas] ? 8U : 6U});
			options.push_back({92, flags[kAskedSign] ? 16U : 15U});
			options.push_back({92, flags[kAskedRoof] ? 19U : 18U});
			options.push_back({92, 25, true});
		}
		const int answer = choose(options);
		if (answer < 0)
			break;
		const uint topic = options[answer].variant;
		if (ideas) {
			if (topic == 3) {
				say(95, 3, true);
				say(95, 4, true);
				say(95, 5, true);
				flags[kPitchedStory] = 1;
			} else if (topic == 20) {
				ideas = false;
			} else {
				inventoryLine(93, 17, true);
			}
			continue;
		}
		if (topic == 25) {
			inventoryLine(93, 25, true);
			break;
		}
		if (topic != 8)
			say(93, topic, true);
		if (topic == 2) {
			flags[kAskedAppointment] = 1;
		} else if (topic == 6 || topic == 8) {
			if (topic == 6) {
				say(92, 7);
				say(93, 7, true);
			}
			inventoryLine(93, 8, true);
			flags[kAskedIdeas] = 1;
			ideas = true;
		} else if (topic == 15) {
			flags[kAskedSign] = 1;
		} else if (topic == 16) {
			say(92, 17);
			inventoryLine(93, 17, true);
		} else if (topic == 18) {
			flags[kAskedRoof] = 1;
		}
	}
	if (flags[kPitchedStory])
		animate(8, 96, 169);
	else
		animate(8, 24, 19);
	_camera.y = 632;
	if (flags[kPitchedStory])
		visitFinnegan();
}

void RunawayEngine::chapter6LadderAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = !item && verb == kLook;
	if (item && !(spot == 8 && item == kTrophy) && spot != 9) {
		if (spot == 2 && (item == kIronHook || item == kBlowtorch))
			say(item == kIronHook ? 8 : 7, 0);
		else
			refuse();
		return;
	}
	switch (spot) {
	case 2:
		if (look) {
			say(6, flags[kMetFinnegan] ? 2 + _random.getRandomBit() : 1);
		} else if (!flags[kPitchedStory]) {
			callFinnegan();
		} else if (_camera.y) {
			walkTo(752, 1154, 1);
			animate(6, 0, 44);
			animate(11, 0, 8);
			_camera.y = 0;
			_state.position = Common::Point(825, 560);
			_state.facing = 1;
			_walk.reset(_state.position);
		} else {
			walkTo(825, 560, 5);
			animate(12, 0, 41);
			animate(7, 26, 44);
			_camera.y = 632;
			_state.position = Common::Point(752, 1154);
			_state.facing = 1;
			_walk.reset(_state.position);
		}
		break;
	case 7:
		if (look)
			inventoryLine(40, 0);
		else {
			if (!flags[kVisitedRoof])
				say(22, 0);
			walkTo(314, 640, 1);
			animate(17, 0, flags[kVisitedRoof] ? 34 : 26);
			if (!flags[kVisitedRoof])
				playMovie("DATAVD19.000");
			enterRooftop();
		}
		break;
	case 8:
		if (look) {
			say(26, _random.getRandomNumber(2));
		} else {
			if (item)
				say(27, 0);
			walkTo(784, 584, 7);
			visitFinnegan();
		}
		break;
	case 9: {
		walkTo(1085, 560, 1);
		if (item && item != kBriefcase) {
			say(item == kGasMask ? 34 : item == kFlyers || item == kBills ? 32 : 33, 0);
			break;
		}
		if (item && flags[kCaseContents] < 2) {
			refuse();
			break;
		}
		Room cans = kScene6030;
		cans.height = kHeight;
		if (!loadBackground(cans, 21)) {
			fail("Cannot load the Runaway 3 cans");
			return;
		}
		if (!flags[kOpenedCans]) {
			if (look || !flags[kSeenCans])
				say(29, 0);
			flags[kSeenCans] = 1;
			if (!look) {
				say(30, 0);
				animate(14, 0, 33, 13);
				animate(14, 34, 72, 13, lineId(30, 1));
				say(30, 2);
				flags[kOpenedCans] = 1;
			}
		} else if (look && flags[kCaseContents] == 3) {
			say(29, 3);
			if (!flags[kSeenRiggedCase] || !_random.getRandomNumber(3))
				say(29, 4);
			flags[kSeenRiggedCase] = 1;
		} else if (look) {
			say(29, 1 + _random.getRandomBit());
		} else if (!item) {
			say(30, 3 + _random.getRandomBit());
		}
		if (item == kBriefcase) {
			if (flags[kCaseContents] == 3) {
				say(31, 7);
			} else if (!hasItem(kGasMask)) {
				if (!flags[kTriedChloroform])
					say(31, 0);
				say(31, flags[kTriedChloroform] ? 2 : 1);
				flags[kTriedChloroform] = 1;
			} else {
				say(31, flags[kTriedChloroform] ? 6 : 0);
				animate(flags[kPaintedCase] ? 16 : 15);
				playMovie("DATAVD12.000");
				flags[kCaseContents] = 3;
				_state.facing = 4;
			}
		}
		if (!loadBackground(kScene6030, 0))
			fail("Cannot return to the Runaway 3 ladder");
		if (item == kBriefcase && checkPlan())
			return;
		if (!look)
			walkTo(876, 552, 5);
		break;
	}
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
