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

namespace Hollywood {
namespace Runaway2 {
namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TOWER-TOP CABIN", {1206, 210}, {1206, 210}, 301, 302, 0, -1, 4, 4, nullptr},
	{"PROFESSOR SIMON'S HOUSE", {1328, 208}, {1328, 208}, 303, 304, 0, -1, 4, 4, nullptr},
	{"MOUNTAINSIDE", {1726, 579}, {1726, 579}, 305, 306, 0, 3, 4, 4, nullptr},
	{"TREE TRUNK", {627, 365}, {470, 380}, 307, 308, 0, 0, 1, 2, "CLIMB ONTO TREE TRUNK"},
	{"BEAR", {0, 0}, {470, 360}, 309, 310, 0, 0, 1, 2, "SCARE AWAY THE BEAR"},
	{"HOLE", {0, 0}, {465, 420}, 311, 312, 0, 0, 1, 2, "PUT YOUR HAND IN THE HOLE"},
	{"BEAR CLAW", {819, 435}, {700, 550}, 313, 314, 0, 0, 1, 2, nullptr},
	{"FROZEN RIVER", {0, 0}, {900, 3000}, 315, 316, 0, 0, 1, 4, nullptr},
};

const ItemAction kItems[] = {
	{kPhone, 5, 317, nullptr},
	{kPhone, 6, 326, nullptr},
	{kWallet, 5, 317, nullptr},
	{kWallet, 6, 326, nullptr},
	{kSalmon, 6, 322, nullptr},
	{kClaw, 6, 330, nullptr},
	{kStick, 5, 317, nullptr},
	{kStick, 6, 320, "FISH WITH #"},
	{kStick, 7, 328, "TAKE @ WITH THE #"},
	{kStick, 8, 327, "PLAY HOCKEY"},
	{kChainsaw, 5, 317, nullptr},
	{kChainsaw, 6, 326, nullptr},
	{kChainsaw, 8, 318, "MAKE A HOLE IN THE ICE"},
	{kGasTank, 5, 317, nullptr},
	{kGasTank, 6, 326, nullptr},
	{kGasTank, 8, 319, nullptr},
	{kMooseHead, 5, 317, nullptr},
	{kMooseHead, 6, 326, nullptr},
	{kMooseHead, 8, 319, nullptr},
	{kAntlers, 5, 317, nullptr},
	{kAntlers, 6, 321, nullptr},
	{kAntlers, 7, 329, "TAKE @ WITH THE #"},
	{kLeaf, 6, 326, nullptr},
	{kChopsticks, 5, 317, nullptr},
	{kChopsticks, 6, 326, nullptr},
	{kSparkPlug, 5, 317, nullptr},
	{kSparkPlug, 6, 326, nullptr},
	{kBambooMat, 5, 317, nullptr},
	{kBambooMat, 6, 326, nullptr},
	{kBottle, 5, 331, nullptr},
	{kBottle, 6, 326, nullptr},
	{kKnife, 5, 317, nullptr},
	{kKnife, 6, 326, nullptr},
	{kOilCan, 5, 317, nullptr},
	{kOilCan, 6, 323, "POUR OIL INTO THE @"},
	{kWhistle, 5, 325, nullptr},
	{kWhistle, 6, 326, nullptr},
	{kPlasticTube, 5, 317, nullptr},
	{kPlasticTube, 6, 324, nullptr},
	{kFirewood, 5, 317, nullptr},
	{kFirewood, 6, 326, nullptr},
	{kFirewood, 8, 319, nullptr},
	{kBleach, 5, 317, nullptr},
	{kBleach, 6, 323, "POUR # INTO THE @"},
};

const Response kResponses[] = {
	{305, 5}, {312, 11}, {313, 12}, {314, 13}, {315, 14}, {316, 15},
	{317, 16}, {319, 18}, {321, 22}, {322, 23}, {323, 24}, {324, 25},
	{325, 26}, {326, 27}, {327, 28}, {329, 30}, {330, 31}, {331, 32},
};

void climbLog(RunawayEngine &vm) {
	vm.approach(627, 365, 7);
	vm.animate(12, 0, 48);
}

void leaveLog(RunawayEngine &vm) {
	vm.animate(10, 0, 49);
	vm.setPosition(627, 365, 1);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(2, vm.flag(kVisitedTower) ? 2 : vm.flag(kSawTower));
		vm.setFlag(kSawTower);
		break;
	case 302:
		if (!vm.flag(kVisitedTower))
			vm.say(1);
		vm.approach(1206, 210, 0xff);
		vm.goTo(2043);
		break;
	case 303:
		vm.say(3, vm.randomVariant(2));
		break;
	case 304:
		vm.approach(1328, 208, 0xff);
		vm.goTo(2012);
		break;
	case 306:
		vm.approach(1726, 579, 0xff);
		vm.goTo(2081);
		break;
	case 307:
		vm.say(6, vm.flag(kBearGone) ? 4 : vm.flag(kMadeHole) ? 2 : vm.flag(kSawLog));
		vm.setFlag(kSawLog);
		break;
	case 308:
		if (vm.flag(kMadeHole) && !vm.flag(kBearGone)) {
			vm.say(7, 2 + vm.randomVariant(3));
			break;
		}
		if (!vm.flag(kMadeHole)) {
			vm.say(7, vm.flag(kTriedLog) ? 7 : 0);
			if (!vm.flag(kTriedLog))
				vm.say(7, 1);
		}
		climbLog(vm);
		if (vm.flag(kMadeHole))
			vm.say(7, vm.flag(kCaughtSalmon) ? 9 : vm.randomVariant(2) ? 5 : 10);
		else
			vm.say(7, vm.flag(kTriedLog) ? 8 : 6);
		leaveLog(vm);
		vm.setFlag(kTriedLog);
		break;
	case 309:
		vm.say(8, vm.flag(kSawBear) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kSawBear);
		break;
	case 311:
		vm.say(10, vm.flag(kCaughtSalmon) ? 3 + vm.randomVariant(2) : vm.flag(kSawIceHole));
		vm.setFlag(kSawIceHole);
		break;
	case 310:
		vm.say(9, 1 + vm.randomVariant(3));
		break;
	case 318:
		if (vm.flag(kMadeHole)) {
			vm.say(17, vm.flag(kBearGone) ? 8 : 7);
		} else if (!vm.isDemo() && !vm.flag(kFueledSaw)) {
			if (!vm.flag(kTriedSaw)) {
				vm.say(17);
				vm.approach(627, 365, 7);
				vm.say(17, 1);
				vm.animate(12, 0, 48);
				vm.say(17, 2);
				leaveLog(vm);
				vm.setFlag(kTriedSaw);
			} else {
				vm.say(17, 3);
			}
			vm.setFlag(kCheckedSaw);
		} else {
			vm.say(17);
			vm.approach(627, 365, 7);
			vm.say(17, vm.flag(kTriedSaw) ? 4 : 1);
			vm.animate(12, 0, 48);
			vm.effect(50);
			vm.animate(22, 0, 50);
			vm.effect(51);
			vm.animate(22, 51, 233);
			vm.effect(52);
			vm.animate(22, 234, 257);
			vm.changeFlag(kMadeHole);
			vm.say(17, 5);
			vm.animate(22, 267, 272);
			vm.effect(15);
			vm.animate(22, 273, 281);
			vm.say(17, 9);
			vm.animate(22, 291, 323);
			vm.setPosition(627, 365, 1);
			if (!vm.isDemo())
				vm.approach(756, 315, 5);
			vm.say(17, 6);
		}
		break;
	case 320:
		if (!vm.flag(kBearGone)) {
			vm.say(19, 6);
		} else if (vm.flag(kCaughtSalmon)) {
			vm.say(19, vm.flag(kAteSushi) ? 5 : 4);
		} else if (!vm.flag(kClawOnStick)) {
			vm.say(21, vm.flag(kTriedFishing) ? 3 : 0);
			vm.approach(627, 365, 7);
			vm.animate(12, 0, 48);
			vm.animate(18, 0, 47);
			vm.effect(53);
			vm.animate(18, 48, 130);
			vm.say(21, vm.flag(kTriedFishing) ? 4 : 1);
			if (!vm.flag(kTriedFishing))
				vm.say(21, 2);
			leaveLog(vm);
			vm.setFlag(kTriedFishing);
		} else {
			vm.say(19, 1);
			climbLog(vm);
			vm.animate(35, 0, 47);
			vm.effect(53);
			vm.animate(35, 48, 145);
			vm.say(19, 2);
			leaveLog(vm);
			if (!vm.isDemo()) {
				vm.approach(685, 346, 5);
				vm.reach(4, 0);
			}
			vm.showItem(kSalmon);
			vm.say(19, 3);
			vm.hideItem();
			if (vm.isDemo()) {
				vm.say(50);
				vm.goTo(2063);
			} else {
				vm.setFlag(kCaughtSalmon);
			}
		}
		break;
	case 328:
		vm.say(29);
		vm.approach(819, 435, 5);
		vm.say(29, 1);
		vm.animate(26, 0, 47);
		vm.effect(54);
		vm.animate(26, 48, 84);
		vm.changeFlag(kTookClaw);
		vm.showItem(kClaw);
		vm.say(29, 2);
		vm.hideItem();
		vm.animate(26, 85, 97);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene2030 = {
	kRiver, 1756, 620, 41, {10, 10, 722, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

void RunawayEngine::advanceBear() {
	const uint frame = _npcFrame;
	const int x = _position.x;
	switch (frame) {
	case 0: case 175: _audio.playAmbientEffect(19); break;
	case 16: case 27: case 32: case 37: case 45: case 47: case 56:
		_audio.playAmbientEffect(56 + randomVariant(4));
		break;
	case 258: case 352:
		_splashFrame = 1;
		_audio.playAmbientEffect(53);
		break;
	case 317: _audio.playAmbientEffect(18); break;
	case 385: _audio.playAmbientEffect(142); break;
	case 410: _audio.playAmbientEffect(143 + randomVariant(2)); break;
	default: break;
	}

	switch (frame) {
	case 61: {
		if (x < 750) {
			_npcFrame = 126;
			break;
		}
		const uint choice = randomVariant(100);
		if (choice < 45)
			_npcFrame = randomVariant(100) < 60 ? 62 : 85;
		else if (choice < 60)
			_npcFrame = choice < 54 ? 244 : 338;
		break;
	}
	case 74:
		if (x < 750 || !randomVariant(4))
			++_npcFrame;
		break;
	case 84: case 124: case 223: case 243: case 382:
		_npcFrame = 61;
		break;
	case 104: _npcDirection = 1; ++_npcFrame; break;
	case 105:
		if (x < 750 || !randomVariant(4)) {
			_npcDirection = 1;
			++_npcFrame;
		}
		break;
	case 109:
		if (x < 750 || !randomVariant(5)) {
			_npcDirection = 1;
			++_npcFrame;
		} else if (!randomVariant(4)) {
			_npcDirection = -1;
			--_npcFrame;
		}
		break;
	case 106: case 107: case 108:
		_npcFrame += _npcDirection;
		break;
	case 146: case 456:
		_npcFrame = x < 700 ? 147 : x < 751 ? 428 : 235;
		break;
	case 168: case 487:
		_npcFrame = x < 680 ? 169 : x < 751 ? 457 : 224;
		break;
	case 195: _npcFrame = 384; break;
	case 421: _npcFrame = x < 751 ? 384 : 196; break;
	case 337: _npcFrame = 61; break;
	default: ++_npcFrame; break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
