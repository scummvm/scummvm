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
	{313, 12}, {322, 23}, {325, 26}, {331, 32},
};

void leaveLog(RunawayEngine &vm) {
	vm.animate(10, 0, 49);
	vm.setPosition(627, 365, 1);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(2, vm.flag(kVisitedTower) ? 2 + vm.randomVariant(2) : vm.flag(kSawTower));
		vm.setFlag(kSawTower);
		break;
	case 302:
		if (!vm.flag(kVisitedTower)) {
			if (!vm.flag(kSawTower)) {
				vm.say(2);
				vm.setFlag(kSawTower);
			}
			vm.say(1);
		}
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
	case 305:
		vm.say(5, vm.flag(kWazowskiAway));
		break;
	case 306:
		vm.approach(1726, 579, 0xff);
		vm.goTo(2081);
		break;
	case 307:
		vm.say(6, vm.flag(kBearGone) ? 4 : vm.flag(kMadeHole) ? 2 + vm.randomVariant(2) : vm.flag(kSawLog));
		vm.setFlag(kSawLog);
		break;
	case 308:
		if (vm.flag(kMadeHole) && !vm.flag(kBearGone)) {
			vm.say(7, 2 + vm.randomVariant(3));
			break;
		}
		vm.approach(627, 365, 7);
		if (!vm.flag(kMadeHole)) {
			vm.say(7, vm.flag(kTriedLog) ? 7 : 0);
			if (!vm.flag(kTriedLog))
				vm.say(7, 1);
		}
		vm.animate(12, 0, 48);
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
	case 310:
		if (!vm.flag(kTriedScaringBear)) {
			vm.say(9, 1);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(9, 2);
			vm.setFlag(kTriedScaringBear);
		} else {
			vm.say(9, 3);
		}
		break;
	case 311:
		vm.say(10, vm.flag(kCaughtSalmon) ? 3 + vm.randomVariant(2) : vm.flag(kSawIceHole) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawIceHole);
		break;
	case 312:
		if (vm.flag(kCaughtSalmon)) {
			vm.say(11, 3 + vm.randomVariant(2));
		} else if (vm.randomVariant(2)) {
			vm.say(11);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(11, 1);
		} else {
			vm.say(11, 2);
		}
		break;
	case 314:
		vm.say(13, vm.randomVariant(2));
		break;
	case 315:
		vm.say(14, vm.flag(kMadeHole) ? 2 : vm.randomVariant(2));
		break;
	case 316:
		vm.say(15, vm.randomVariant(3));
		break;
	case 317:
		vm.say(16, vm.randomVariant(4));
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
			if (!vm.flag(kTriedSaw))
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
	case 319:
		vm.say(18, vm.flag(kMadeHole) ? 2 : vm.randomVariant(2));
		break;
	case 320:
		if (!vm.flag(kBearGone)) {
			vm.say(19, 6 + vm.randomVariant(2));
		} else if (vm.flag(kCaughtSalmon)) {
			vm.say(19, vm.flag(kAteSushi) ? 5 : 4);
		} else if (!vm.flag(kClawOnStick)) {
			if (!vm.flag(kTriedFishing)) {
				vm.approach(vm.position().x, vm.position().y, 4);
				vm.say(21);
			}
			vm.approach(627, 365, 7);
			vm.say(21, vm.flag(kTriedFishing) ? 3 : 1);
			vm.animate(12, 0, 48);
			vm.animate(18, 0, 47);
			vm.effect(53);
			vm.animate(18, 48, 93);
			vm.say(21, vm.flag(kTriedFishing) && vm.randomVariant(10) < 7 ? 4 : 2);
			vm.animate(18, 104, 130);
			leaveLog(vm);
			vm.setFlag(kTriedFishing);
		} else {
			vm.approach(627, 365, 7);
			vm.say(19, 1);
			vm.animate(12, 0, 48);
			vm.animate(35, 0, 49);
			vm.effect(53);
			vm.animate(35, 50, 108);
			vm.say(19, 2);
			vm.animate(35, 119, 145);
			leaveLog(vm);
			vm.approach(685, 346, 3);
			vm.reach(4, 3);
			vm.changeFlag(kCaughtSalmon);
			vm.showItem(kSalmon, 3);
			vm.say(19, 3);
			vm.hideItem();
			if (vm.isDemo()) {
				vm.say(50);
				vm.goTo(2063);
			}
		}
		break;
	case 321:
		vm.say(22, vm.flag(kCaughtSalmon) ? 2 : vm.flag(kTriedAntlers));
		vm.setFlag(kTriedAntlers);
		break;
	case 323: case 326: case 329: case 330:
		vm.say(action - 299, vm.randomVariant(2));
		break;
	case 324:
		if (vm.flag(kCaughtSalmon))
			vm.sayGlobal(25);
		else
			vm.say(25);
		break;
	case 327:
		if (vm.flag(kClawOnStick))
			vm.sayGlobal(14);
		else
			vm.say(28, vm.randomVariant(2));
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

void RunawayEngine::drawRiver() {
	drawGraphic(4, _riverFrame);
	drawGraphic(20, flag(kMadeHole));
	drawGraphic(24, flag(kBearGone) && !flag(kTookClaw));
	drawActor();
	if (flag(kMadeHole) && !flag(kBearGone))
		drawGraphic(39, _npcFrame);
	if (_animation == 18 || _animation == 35) {
		const uint start = _animation == 18 ? 48 : 49;
		if (_animationFrame >= start && _animationFrame < start + 15)
			drawGraphic(33, _animationFrame - start + 1);
	} else if (_splashFrame) {
		drawGraphic(33, _splashFrame);
	}
	const bool salmon = _overlayFrame && !flag(kCaughtSalmon);
	if (salmon)
		drawGraphic(37, _overlayFrame);
	if (_position.y < 350 || salmon)
		drawGraphic(6);
	if (_position.y < 300)
		drawGraphic(7);
	if (_position.y < 400)
		drawGraphic(8);
	drawGraphic(29, 0, 400 - _camera.x / 2);
	drawGraphic(30, 0, 120 - _camera.x / 6);
	drawGraphic(31, 0, 20 - _camera.x / 6);
}

void RunawayEngine::advanceRiver() {
	if (_riverFrame || !randomVariant(10)) {
		if (_riverFrame == 75 && randomVariant(10))
			_riverFrame = 61;
		else
			_riverFrame = (_riverFrame + 1) % 136;
	}
	if (_splashFrame)
		_splashFrame = (_splashFrame + 1) % 16;
	if (flag(kMadeHole) && !flag(kBearGone))
		advanceBear();
	// The salmon lands on the ice and keeps flopping while Brian climbs down.
	if (_overlayFrame && !flag(kCaughtSalmon)) {
		switch (_overlayFrame) {
		case 12: case 16: case 20: case 22: case 26: case 32: case 37: case 42: case 46: case 50:
			_audio.playAmbientEffect(47 + randomVariant(3));
			break;
		default:
			break;
		}
		_overlayFrame = _overlayFrame == 84 ? 69 : _overlayFrame + 1;
	}
}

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
