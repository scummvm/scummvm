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

#include "hollywood/runaway/runaway1/presentation.h"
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
			const bool talking = _npc && _speaking && (_frame == 0 || _frame == 25);
			drawAnimation(8, _frame + (talking ? mouthFrame() : 0));
			if (_camera.y) {
				drawAnimation(5, (_time / kFrameTime) % 12);
				drawPlayer();
				drawAnimation(4, 0, true);
			}
			if (_frame >= 118)
				dimRunawaySurface(*_screen.surfacePtr(), _frame < 140 ? 140 - _frame : 0, 22);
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
			say(2, _state.flags[kChapter6Phase] ? 1 + _random.getRandomBit() : 0);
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
		} else if (!_phoneAction) {
			say(17, 0);
		} else {
			say(17, 1);
			walkInView(_state.position, 4);
			say(17, 2);
		}
		if (!look)
			_phoneAction = _random.getRandomBit();
		break;
	case 6:
		say(look ? 19 : 20, _random.getRandomBit());
		break;
	}
}

void RunawayEngine::callFinnegan() {
	byte *flags = _state.flags;
	const bool first = !flags[kCalledFinnegan];

	auto lean = [&](bool out) {
		animate(8, out ? 19 : 24, out ? 24 : 19);
		_animation = 8;
		_frame = out ? 25 : 0;
	};

	auto reject = [&]() {
		animate(8, 45, 49);
		_animation = 8;
		_frame = 0;
		inventoryLine(93, 17, true);
	};

	// Tom leans out as the camera travels from Brian to the office.
	auto pan = [&](bool up) {
		const int bottom = kScene6030.height - kHeight;
		const uint32 start = _system->getMillis();
		_animation = 8;
		while (running() && _camera.y != (up ? 0 : bottom)) {
			const uint elapsed = _system->getMillis() - start;
			const int distance = MIN<int>(8 * (elapsed / 10), bottom);
			_camera.y = up ? bottom - distance : distance;
			_frame = up ? MIN<uint>(19 + elapsed / kFrameTime, 25) : 25;
			if (poll(false))
				break;
			tick();
		}
		_camera.y = up ? 0 : bottom;
		_frame = 25;
	};

	if (first)
		say(4, 10);
	walkTo(752, 1154, 1);
	say(90, first ? 1 : 5);
	say(91, first ? 1 : 5, true);
	if (first)
		say(90, 2);
	flags[kCalledFinnegan] = 1;
	pan(true);
	say(91, first ? 2 : 6, true);
	lean(false);

	const bool appointment = !flags[kAskedAppointment] || (flags[kAskedAppointment] == 2 && _random.getRandomBit());
	const uint sign = flags[kAskedSign] == 2 ? _random.getRandomBit() : flags[kAskedSign];
	Common::Array<Choice> topics;
	if (!appointment)
		topics.push_back({92, 0});
	static const byte ideas[] = {5, 6, 8};
	topics.push_back({92, ideas[flags[kAskedIdeas]]});
	topics.push_back({92, 15 + sign});
	topics.push_back({92, flags[kAskedRoof] && _random.getRandomNumber(3) ? 19U : 18U});
	if (appointment)
		topics.push_back({92, 2});
	topics.push_back({92, 25, true});

	Common::Array<Choice> pitches;
	while (running() && !flags[kPitchedStory]) {
		Common::Array<Choice> &options = pitches.empty() ? topics : pitches;
		const int answer = choose(options, false, false);
		if (_frame >= 51) {
			animate(8, _frame, 95);
			_animation = 8;
			_frame = 0;
		}
		if (answer < 0 || options[answer].variant == 25) {
			inventoryLine(92, 25);
			lean(true);
			inventoryLine(93, 25, true);
			break;
		}
		const Choice choice = options.remove_at(answer);
		const uint topic = choice.variant;
		say(choice.row, topic);
		if (choice.row == 94) {
			if (topic == 3) {
				say(95, 3, true);
				lean(true);
				say(95, 5, true);
				animate(8, 98, 117);
				animate(8, 118, 169, -1, lineId(95, 4), true);
				flags[kPitchedStory] = 1;
			} else if (topic == 20) {
				pitches.clear();
			} else {
				reject();
			}
			continue;
		}
		if (topic == 0 || topic == 2) {
			if (!topic)
				lean(true);
			say(93, topic + (flags[kAskedAppointment] == 2 ? _random.getRandomBit() : 0), true);
			if (!topic)
				lean(false);
			if (flags[kAskedAppointment] < 2)
				++flags[kAskedAppointment];
		} else if (topic == 5) {
			say(93, 5, true);
			flags[kAskedIdeas] = 1;
			topics.insert_at(answer, Choice(92, 6));
		} else if (topic == 6 || topic == 8) {
			if (topic == 6) {
				say(93, 6, true);
				say(92, 7);
				lean(true);
				say(93, 7, true);
				lean(false);
			}
			inventoryLine(93, 8, true);
			flags[kAskedIdeas] = 2;
			topics.insert_at(answer, Choice(92, 8));
			// Shuffle the seven decoys once per pitch, then show the selected stories in script order.
			byte decoys[] = {0, 1, 2, 4, 5, 6, 7};
			for (byte &decoy : decoys)
				SWAP(decoy, decoys[_random.getRandomNumber(ARRAYSIZE(decoys) - 1)]);
			for (uint i = 0; i < 8; ++i) {
				if (i == 3 || Common::find(decoys, decoys + 4, i) != decoys + 4)
					pitches.push_back({94, i});
			}
			pitches.push_back({94, 20});
		} else if (topic == 15) {
			say(93, 15, true);
			if (!flags[kAskedSign])
				flags[kAskedSign] = 1;
		} else if (topic == 16) {
			say(93, 16, true);
			say(92, 17);
			reject();
			flags[kAskedSign] = 2;
		} else {
			say(93, topic, true);
			flags[kAskedRoof] = 1;
		}
	}
	if (flags[kPitchedStory]) {
		visitFinnegan();
	} else {
		pan(false);
		_animation = -1;
	}
}

void RunawayEngine::chapter6LadderAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = !item && verb == kLook;
	if (item && !(spot == 8 && item == kTrophy) && !(spot == 9 && item == kBriefcase)) {
		const bool money = item == kBills || item == kTenMillion;
		if (spot == 1) {
			rejectThrow();
		} else if (spot == 2 && (item == kIronHook || item == kBlowtorch)) {
			say(item == kIronHook ? 8 : 7, 0);
		} else if (spot == 3 && item == kBlowtorch) {
			say(11, 0);
		} else if (spot == 3) {
			rejectPlacement(true);
		} else if (spot == 4 && money) {
			say(14, flags[kAskedHunger]);
		} else if (spot == 5 && money) {
			say(18, 0);
		} else if (spot != 5 && (item == kBlowtorch || item == kSpray || item == kRubble || item == kIronHook || item == kHammer)) {
			rejectChapter6Item(item);
		} else if (spot == 6) {
			rejectThrow();
		} else if (spot == 7) {
			rejectPlacement(true);
		} else if (spot == 8) {
			speak(_random.getRandomBit() ? 1017000 : 1022000);
		} else if (spot == 9 && (item == kGasMask || item == kFlyers || item == kBills)) {
			if (flags[kOpenedCans] && flags[kAskedCans])
				say(item == kGasMask ? 34 : 32, 0);
			else
				speak(1019000 + 10 * _random.getRandomBit());
		} else if (spot == 9 && (item == kScript || item == kSuit)) {
			say(33, 0);
		} else if (item == kAlleyFunnel || item == kPlan || item == kTray || (spot == 2 && money)) {
			rejectChapter6Item(item);
		} else {
			refuse();
		}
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
		if (look) {
			if (flags[kVisitedRoof] && _random.getRandomBit())
				say(24, 1);
			else
				inventoryLine(40, 0);
		} else {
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
	case 9:
		if (!item && !look && flags[kOpenedCans]) {
			say(30, flags[kOpenedCans] == 1 ? 3 : 3 + _random.getRandomBit());
			flags[kOpenedCans] = 2;
		} else if (!item) {
			showCans(verb, false);
		} else if (flags[kCaseContents] < 2) {
			speak(1019000 + 10 * _random.getRandomBit());
		} else if (flags[kCaseContents] == 3) {
			say(31, 7);
		} else {
			// Brian discusses the trap back on the landing, outside the close-up.
			if (!flags[kOpenedCans])
				showCans(kUse, false);
			if (!running())
				return;
			if (!hasItem(kGasMask)) {
				if (!flags[kTriedChloroform])
					say(31, 0);
				say(31, flags[kTriedChloroform] ? 2 : 1);
				flags[kTriedChloroform] = 1;
			} else {
				say(31, flags[kTriedChloroform] ? 6 : 0);
				showCans(kUse, true);
			}
		}
		break;
	}
}

void RunawayEngine::showCans(Verb verb, bool rigCase) {
	byte *flags = _state.flags;
	walkTo(1085, 560, 1);
	Room cans = kScene6030;
	cans.height = kHeight;
	if (!loadBackground(cans, 21)) {
		fail("Cannot load the Runaway 3 cans");
		return;
	}
	if (rigCase) {
		animate(flags[kPaintedCase] ? 16 : 15);
		playMovie("DATAVD12.000");
		flags[kCaseContents] = 3;
	} else if (!flags[kOpenedCans]) {
		if (verb == kLook || !flags[kSeenCans])
			say(29, 0);
		flags[kSeenCans] = 1;
		if (verb == kUse) {
			say(30, 0);
			animate(14, 0, 33, 13);
			animate(14, 34, 72, 13, lineId(30, 1));
			say(30, 2);
			flags[kOpenedCans] = 1;
		}
	} else if (flags[kCaseContents] == 3) {
		say(29, 3);
		if (!flags[kSeenRiggedCase] || !_random.getRandomNumber(3))
			say(29, 4);
		flags[kSeenRiggedCase] = 1;
	} else {
		say(29, 1 + _random.getRandomBit());
	}
	if (!loadBackground(kScene6030, 0)) {
		fail("Cannot return to the Runaway 3 ladder");
		return;
	}
	if (verb == kLook)
		return;
	_state.facing = 4;
	if (rigCase && _restoredContent)
		say(31, 5);
	if (!rigCase || !checkPlan())
		walkTo(876, 552, 5);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
