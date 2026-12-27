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

#include "hollywood/runaway/runaway2/engine.h"

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"HIGHWAY", {0, 590}, {0, 590}, 301, 302, 0, 0, 4, 4, "FOLLOW THE NORTHBOUND HIGHWAY"},
	{"HIGHWAY", {2163, 484}, {2163, 484}, 303, 304, 0, 0, 4, 4, "FOLLOW THE SOUTHBOUND HIGHWAY"},
	{"MILITARY CAMP", {0, 0}, {430, 180}, 305, 306, 0, -1, 1, 4, "GO TO CAMP"},
	{"LAKE", {0, 0}, {856, 155}, 307, 308, 0, 0, 1, 4, nullptr},
	{"BILLBOARD", {0, 0}, {406, 342}, 321, 322, 0, 0, 1, 2, nullptr},
	{"HUMMER", {0, 0}, {747, 313}, 309, 310, 0, 0, 1, 2, "HOP INTO HUMMER"},
	{"TANK", {0, 0}, {1032, 259}, 311, 312, 0, 0, 1, 2, "GET INTO TANK"},
	{"HUMMER", {0, 0}, {1278, 416}, 313, 314, 0, 0, 1, 2, "BORROW HUMMER"},
	{"MILITARY VEHICLES", {0, 0}, {1627, 300}, 315, 316, 0, 0, 1, 4, "APPROACH THE MILITARY VEHICLES"},
	{"SOLDIER", {1188, 432}, {1278, 416}, 317, 318, 0, 1, 3, 3, "SPEAK WITH SOLDIER"},
	{"POLE", {0, 0}, {340, 460}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {524, 423}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {734, 400}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {934, 394}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1532, 398}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1737, 422}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1886, 409}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1990, 402}, 319, 320, 0, 0, 1, 2, nullptr}
};

const Response kResponses[] = {
	// Both fragments of the billboard refusal (327) are in take 0. Take 1 is missing.
	{322, 22}, {326, 26}, {327, 27}, {329, 29}, {330, 30}, {331, 31}, {333, 33}
};

const Topic kTopics[] = {
	{0, 0, 255, 0, 0, true, false},
	{0, 1, 0, 2, 2, false, true},
	{0, 2, 0, 3, 2, false, true},
	{0, 3, 0, 4, 2, false, true},
	{0, 4, 0, 5, 1, false, true},
	{0, 5, 0, 6, 1, false, true},
	{0, 6, 255, 7, 7, true, false}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.flag(kVisitedBeach)); break;
	case 302:
		if (!vm.flag(kVisitedBeach)) {
			vm.say(2, 1);
		} else {
			if (!vm.flag(kUsedWestHighway)) {
				vm.say(2);
				vm.setFlag(kUsedWestHighway);
			}
			vm.approach(0, 590, 5);
			vm.goTo(3160);
		}
		break;
	case 303: vm.say(3, vm.flag(kVisitedBeach)); break;
	case 304:
		if (!vm.flag(kUsedEastHighway)) {
			vm.say(4);
			vm.setFlag(kUsedEastHighway);
		}
		vm.approach(2163, 484, 1);
		vm.goTo(vm.flag(kVisitedBeach) ? 3160 : 3150);
		break;
	case 305: vm.say(5, vm.randomVariant(2)); break;
	case 306:
		if (vm.skippingExit()) {
			vm.say(6, 4);
			vm.goTo(3190);
		} else if (!vm.flag(kQuestionedSoldier)) {
			vm.say(6, vm.randomVariant(2));
		} else if (vm.flag(kQuestionedSoldier) == 1) {
			vm.say(6, 2);
			vm.approach(1188, 432, 1);
			vm.say(6, 3);
			vm.changeFlag(kQuestionedSoldier, 2);
			vm.converse();
		} else {
			vm.approach(1188, 432, 1);
			vm.converse();
		}
		break;
	case 307: vm.say(7, vm.randomVariant(2)); break;
	case 308: vm.say(8, vm.randomVariant(2)); break;
	case 309: vm.say(9, vm.randomVariant(2)); break;
	case 310: vm.say(10, vm.randomVariant(2)); break;
	case 311: vm.say(11, vm.randomVariant(2)); break;
	case 312: vm.say(12, vm.randomVariant(2)); break;
	case 313: vm.say(13, vm.randomVariant(2)); break;
	case 314: vm.say(14, vm.randomVariant(2)); break;
	case 315: vm.say(15, vm.randomVariant(2)); break;
	case 316:
		vm.say(16);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(16, 1);
		vm.say(16, 2);
		break;
	case 317: vm.say(17, vm.randomVariant(2)); break;
	case 318:
		if (vm.restoredContentEnabled()) {
			vm.say(18);
			vm.reply(18, 1, 25);
		}
		vm.converse();
		break;
	case 319:
		vm.say(19, vm.flag(kSawPoles) ? 1 + vm.randomVariant(4) : 0);
		vm.setFlag(kSawPoles);
		break;
	case 320:
		if (!vm.flag(kSawPoles)) {
			vm.say(19);
			vm.setFlag(kSawPoles);
		}
		vm.say(20, vm.randomVariant(5));
		break;
	case 321: vm.say(21, vm.randomVariant(2)); break;
	case 323: vm.say(23, vm.randomVariant(3)); break;
	case 324: vm.say(24, vm.randomVariant(2)); break;
	case 325:
		vm.say(25);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(25, 1);
		break;
	case 328: vm.say(28, vm.randomVariant(2)); break;
	case 332: {
		const uint variant = vm.randomVariant(3);
		// Both releases number the first half of this reply 30231010 instead of 30232010.
		if (variant == 1)
			vm.say(31, 1);
		vm.say(32, variant);
		break;
	}
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3020 = {
	kHighway, 2164, 600, 53, {100, 0, 1040, 0},
	kHotspots, ARRAYSIZE(kHotspots), nullptr, 0, kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterHighway(uint entry) {
	if (entry == 3020) {
		_position = Common::Point(0, 599);
		_facing = 1;
		movie(51);
		say(0);
		effect(126);
		startWalk(269, 512, 1);
		reply(0, 2, 25);
		waitForWalk();
		say(0, 3);
		reply(0, 4, 25);
		animate(49, 0, 13);
		animate(49, 14, 56, true);
		say(0, 19);
		say(0, 5);
		panTo(360, 0, 1200);
		reply(0, 6, 25);
		say(0, 7);
		reply(0, 8, 25);
		animate(4, 55, 64);
		reply(0, 1, 25);
		panTo(100, 0, 1200);
		animate(49, 67, 84);
		approach(1188, 432, 1);
		say(0, 9);
		reply(0, 10, 25);
		escortToCamp(true);
	} else if (entry == 3021) {
		_position = Common::Point(2163, 480);
		_facing = 5;
		approach(1865, 460, 5);
	} else {
		setFlag(kMetColonel);
		_position = Common::Point(1241, 422);
		_facing = 3;
		approach(1323, 464, 3);
		if (!flag(kSawHighway)) {
			say(0, 16);
			say(0, 17);
			receive(kLittleDemon, 0, 18);
			if (_restoredContent)
				say(0, 20);
			changeFlag(kSawHighway);
		}
	}
}

void RunawayEngine::escortToCamp(bool firstVisit) {
	approach(1188, 432, 0);
	if (firstVisit) {
		animate(4, 65, 69);
		animate(4, 70, 146, true);
	} else {
		animate(4, 147, 149);
		animate(4, 150, 159, true);
	}
	reply(0, 11, 25);
	if (firstVisit) {
		reply(0, 12, 25);
	} else {
		continueAnimation(4, 73, 146);
		reply(90, 1, 25);
	}
	delay(3000);
	reply(0, 13, 25);
	startWalk(1125, 384, 7);
	reply(0, 15, 26);
	waitForWalk();
	goTo(3190);
}

void RunawayEngine::advanceSoldier() {
	// Felton lowers his weapon after the first challenge and steps aside for Brian.
	if (_feltonFrame >= 71 && _npcFrame == 146) {
		if (_feltonFrame < 88)
			++_feltonFrame;
	} else if (_entry == 3020) {
		if (_feltonFrame == 71)
			_feltonFrame = 0;
		else if (_feltonFrame != 53 && (_feltonFrame != 54 || (_panDuration && _panEnd.x == 100)))
			++_feltonFrame;
	} else if (!randomVariant(30)) {
		_feltonPaused = !_feltonPaused;
	} else if (!_feltonPaused) {
		_feltonFrame = (_feltonFrame + 1) % 54;
	}

	if (_animation == 4 || _entry == 3020 || _npcFrame > 52)
		return;
	if (_npcTalking) {
		if (_npcFrame)
			--_npcFrame;
		return;
	}

	// The sentry sometimes pauses midway through a turn, then continues or turns back.
	if (_npcFrame == 0 || _npcFrame == 33) {
		if (randomVariant(30))
			return;
		_npcDirection = 1;
		_npcHold = !randomVariant(4);
	} else if ((_npcFrame == 12 || _npcFrame == 43) && _npcHold) {
		if (randomVariant(20))
			return;
		_npcDirection = randomVariant(2) ? 1 : -1;
	}
	_npcFrame = (_npcFrame + _npcDirection) % 53;
}

void RunawayEngine::advanceHighway(uint elapsed) {
	// The two vehicles, the turret and the line of poles run on a 40 ms clock.
	for (uint tick = (_roomTime - elapsed) / 40; tick < _roomTime / 40; ++tick) {
		if (tick & 1) {
			for (uint i = 0; i < ARRAYSIZE(_flagFrames); ++i) {
				if (_flagFrames[i] || !randomVariant(i ? 100 : 20))
					_flagFrames[i] = (_flagFrames[i] + 1) % (i ? 36 : 123);
			}

			// Both guns track Brian, one frame per tick.
			const int x = _position.x;
			const int target[] = {
				x <= 300 ? 0 : x <= 740 ? (x - 300) / 23 + 1 : x < 1200 ? (x - 740) * 2 / 19 + 21 : 70,
				x <= 500 ? 0 : x <= 1300 ? (x - 500) / 23 : x < 1800 ? (x - 1300) / 14 + 35 : 70
			};
			for (uint i = 0; i < ARRAYSIZE(_gunFrames); ++i) {
				if (_gunFrames[i] != target[i])
					_gunFrames[i] += _gunFrames[i] < target[i] ? 1 : -1;
			}
		}
		for (uint i = 0; i < ARRAYSIZE(_trafficFrame); ++i) {
			uint &frame = _trafficFrame[i];
			if (!frame && randomVariant(i ? 250 : 150))
				continue;
			_audio.updateTraffic(i, ++frame);
			if (frame == (i ? 654U : 356U))
				frame = 0;
		}

		if (_turretFrame % 40 || !randomVariant(150)) {
			if (_turretFrame == 4 || _turretFrame == 44)
				_audio.playAt(_turretFrame == 4 ? 122 : 123, 1037, 100, 220, 255);
			_turretFrame = (_turretFrame + 1) % 80;
		}

		static const int poles[][3] = {
			{2061, 20, 353}, {2002, 40, 358}, {1904, 60, 357}, {1741, 80, 363}, {1539, 100, 346},
			{920, 100, 345}, {732, 80, 339}, {523, 60, 361}, {342, 40, 395}, {122, 20, 392}
		};
		const uint step = tick % 125;
		if (!(step & 1) && step / 2 < ARRAYSIZE(poles)) {
			const int *pos = poles[step / 2];
			_audio.playAt(120 + randomVariant(2), pos[0], pos[1], pos[2], 102);
		}
	}
}

void RunawayEngine::drawHighway() {
	const uint tick = _roomTime / 60;
	drawGraphic(38, _trafficFrame[0]);
	drawGraphic(40, _trafficFrame[1]);
	drawGraphic(26, _flagFrames[0]);
	drawGraphic(28, _flagFrames[1]);
	drawGraphic(32, _flagFrames[2]);
	drawGraphic(44, tick);
	drawGraphic(42, _turretFrame <= 40 ? _turretFrame : 80 - _turretFrame);
	drawGraphic(34, _feltonFrame);
	drawGraphic(30, _gunFrames[0]);
	drawGraphic(36, _gunFrames[1]);
	const int step = _roomTime % 5000 / 40;
	for (int bank = 6; bank <= 24; bank += 2) {
		const int pole = step - (24 - bank) + 1;
		drawGraphic(bank, pole >= 1 && pole <= 9 ? pole : 0);
	}
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	uint soldier = bank == 4 ? frame : _npcFrame;
	if (_npcSpeaking && _speechIndex >= 0 && _speechColor == 25 && soldier <= 64) {
		const uint mouth = _audio.mouth(_system->getMillis() - _speechStart);
		const uint pose = soldier == 64 ? 64 : soldier == 54 ? 54 : 0;
		soldier = mouth ? (pose == 64 ? 177 : pose == 54 ? 168 : 159) + mouth : pose;
	}
	drawGraphic(4, soldier);
	if (soldier >= 125 && soldier < 147)
		drawGraphic(46);
	if (bank == 49 || (bank == 4 && _position.x == 269)) {
		uint brian = bank == 49 ? frame : 56;
		if (brian == 56 && !_npcSpeaking && _speechIndex >= 0)
			brian += _audio.mouth(_system->getMillis() - _speechStart);
		drawGraphic(49, brian);
	} else {
		drawBrian();
	}
	drawGraphic(47);
	drawGraphic(48, 0, 50 - _camera.x / 2);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
