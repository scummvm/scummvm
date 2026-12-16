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
	{"COLISEUM", {}, {}, 301, 302, -1, -1, 1, 4, "ENTER THE COLISEUM"},
	{"TARANTULA", {}, {}, 303, 304, -1, -1, 1, 3, "TALK TO #"},
	{"SOLDIER", {}, {}, 305, 306, -1, -1, 1, 3, "TALK TO #"},
	{"SOLDIER", {}, {}, 305, 306, -1, -1, 1, 3, "TALK TO #"},
	{"WALKIE-TALKIE", {}, {}, 307, 308, -1, -1, 1, 2, nullptr},
	{"TERRARIUM", {}, {}, 309, 310, -1, -1, 1, 2, "GET SPIDER"},
	{"CRATE", {}, {}, 311, 312, -1, -1, 1, 2, nullptr},
	{"FAT-HEADED STATUE", {}, {}, 313, 314, -1, -1, 1, 2, nullptr},
	{"STATUE", {}, {}, 315, 316, -1, -1, 1, 2, nullptr},
	{"OPENING", {}, {}, 318, 320, -1, -1, 1, 2, nullptr},
	{"OPENING", {}, {}, 319, 320, -1, -1, 1, 2, nullptr},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
};

const ItemAction kItems[] = {
	{kAdelina, 0, 329, "THROW ADELINA THROUGH THE SLOT"},
	{kNoItem, 0, 330, nullptr},
	{kAdelina, 2, 326, "GIVE SPIDER TO TARANTULA"},
	{kProbes, 2, 1, nullptr},
	{kNoItem, 2, 325, "GIVE # TO TARANTULA"},
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: case 303: case 313: case 325:
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 302: {
		const uint choice = vm.flag(kTriedColiseum) ? vm.randomVariant(4) : 0;
		if (choice < 2)
			vm.say(2, choice);
		else if (choice == 2)
			vm.sayGlobal(5);
		else
			vm.sayGlobal(6, vm.randomVariant(2));
		vm.setFlag(kTriedColiseum);
		break;
	}
	case 304:
		vm.say(4, vm.randomVariant(4));
		break;
	case 305:
		vm.say(5, vm.randomVariant(vm.flag(kMetSoldiers) ? 5 : 4));
		break;
	case 306: {
		const uint choice = vm.flag(kCallSoldier) ? 0 : vm.randomVariant(6);
		if (vm.flag(kCallSoldier))
			vm.say(6, 3);
		else if (choice < 3)
			vm.say(6, choice);
		else if (choice == 3)
			vm.sayGlobal(1, vm.randomVariant(3));
		else
			vm.sayGlobal(choice == 4 ? 4 : 25);
		break;
	}
	case 307: case 315: case 322:
		vm.say(action - 300);
		break;
	case 308:
		vm.say(8);
		vm.goTo(7085);
		break;
	case 309:
		vm.say(9, vm.flag(kLookAtSpiders));
		break;
	case 310:
		vm.say(10, vm.flag(kSwappedSpider) ? 2 : vm.flag(kCaughtSpider));
		break;
	case 311:
		if (!vm.flag(kSawCrate)) {
			vm.say(11);
			vm.say(11, 2);
		} else {
			vm.say(11, vm.flag(kSwappedSpider) ? 3 : 1 + vm.randomVariant(2));
		}
		vm.setFlag(kSawCrate);
		break;
	case 312:
		if (!vm.flag(kSwappedSpider) && !vm.flag(kSawCrate)) {
			vm.say(11);
			vm.say(11, 2);
			vm.setFlag(kSawCrate);
		}
		vm.say(12, vm.flag(kSwappedSpider) ? 2 : vm.flag(kTriedCrate));
		vm.setFlag(kTriedCrate);
		break;
	case 314: case 316:
		vm.say(14, vm.randomVariant(4));
		break;
	case 317: {
		const uint choice = vm.flag(kSwappedSpider) ? 1 : vm.flag(kTriedOpening) ? vm.randomVariant(3) : 0;
		if (choice < 2)
			vm.say(17, choice);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		vm.setFlag(kTriedOpening);
		break;
	}
	case 318: case 319:
		vm.panColiseum(action == 318);
		break;
	case 320:
		if (vm.flag(kSwappedSpider))
			vm.say(17, 1);
		else
			vm.say(20, vm.randomVariant(2));
		break;
	case 321:
		vm.goTo(7081);
		break;
	case 326:
		vm.say(26, vm.randomVariant(2));
		break;
	case 329:
		if (!vm.flag(kSawCrate)) {
			vm.sayGlobal(230);
		} else if (vm.flag(kDroveOffSoldiers) == 2) {
			vm.goTo(7083);
		} else {
			vm.sayGlobal(230, vm.flag(kNeedDistraction) ? 2 : 1);
			vm.setFlag(kNeedDistraction);
		}
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7010 = {
	kColiseum, 1024, 872, 39, {0, 0, 0, 272},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0, performAction
};

void RunawayEngine::enterColiseum(uint entry) {
	setPosition(512, 650, 1);
	if (entry == 7011 || entry == 7012) {
		if (entry == 7011) {
			movie(53);
			animate(35, 0, 66, true);
			reply(4, 9, 36);
			reply(4, 10, 28);
			reply(4, 11, 36);
			reply(4, 31, 36);
			animate(37, 78, 92, true);
			reply(4, 12, 28);
			animate(35, 127, 131, true);
			reply(4, 13, 36);
			reply(4, 14, 28);
			reply(4, 41, 36);
			animate(37, 92, 78, true);
			reply(4, 42, 28);
			reply(4, 43, 36);
			animate(37, 78, 92, true);
			reply(4, 44, 28);
			animate(35, 130, 127);
			animate(35, 66, 73);
			animate(35, 107, 110);
			effect(143);
			reply(4, 15, 44);
			reply(4, 16, 44);
			animate(35, 109, 107);
			animate(35, 73, 73);
			reply(4, 17, 36);
			effect(144);
			reply(4, 18, 28);
			effect(143);
			animate(35, 72, 66);
			animate(35, 127, 131);
			animate(37, 92, 78, true);
			reply(4, 19, 36);
			reply(4, 20, 12);
			reply(4, 21, 36);
			animate(37, 78, 92, true);
			reply(4, 22, 28);
			reply(4, 23, 36);
			reply(4, 24, 28);
			goTo(7082);
		} else {
			animate(35, 0, 66, true);
			replyGlobal(232, 0, 36);
			animate(37, 78, 92, true);
			replyGlobal(232, 1, 28);
			animate(35, 127, 131, true);
			replyGlobal(232, 2, 36);
			replyGlobal(232, 3, 28);
			replyGlobal(232, 4, 36);
			animate(37, 92, 78, true);
			replyGlobal(232, 5, 28);
			replyGlobal(232, 6, 36);
			sayGlobal(235);
			movie(54);
			goTo(7084);
		}
	} else if (!flag(kVisitedColiseum)) {
		animate(31, 0, 0);
		reply(0, 15, 28);
		animate(31, 10, 49);
		animate(19, 25, 25);
		static const byte colors[] = {34, 28, 43, 34, 17, 43, 28};
		for (uint i = 0; i < ARRAYSIZE(colors); ++i)
			reply(0, i, colors[i]);
		effect(90);
		delay(800);
		effect(91);
		animate(19, 26, 75, true);
		reply(0, 7, 34);
		animate(19, 76, 143, true);
		reply(0, 8, 17);
		effect(144);
		reply(0, 9, 28);
		effect(143);
		effect(144);
		reply(0, 10, 28);
		effect(143);
		animate(19, 182, 191);
		animate(19, 221, 264, true);
		reply(0, 11, 34);
		reply(0, 12, 17);
		animate(19, 327, 332);
		reply(0, 13, 28);
		animate(19, 343, 349);
		animate(19, 264, 264);
		say(0, 14);
		setFlag(kVisitedColiseum);
	} else if (!flag(kSwappedSpider) && flag(kVisitedColiseum) == 1) {
		effect(92);
		animate(19, 327, 332);
		reply(0, 20, 28);
		reply(0, 21, 44);
		reply(0, 22, 28);
		reply(0, 23, 44);
		animate(19, 343, 349);
		animate(19, 264, 264);
		animate(19, 351, 390);
		animate(19, 191, 203);
		reply(0, 24, 28);
		if (flag(kDroveOffSoldiers) == 2)
			reply(0, 25, 28);
		animate(19, 204, 219);
		setFlag(kVisitedColiseum, 2);
	}
}

void RunawayEngine::panColiseum(bool up) {
	const int y = up ? _room->cameraLimits.top : _room->cameraLimits.bottom;
	if (_camera.y != y) {
		panTo(0, y, ABS(_camera.y - y) * 2);
		return;
	}
	const uint choice = flag(kSwappedSpider) ? 2 : randomVariant(5);
	if (choice < 3)
		say(18, choice);
	else if (choice == 3)
		sayGlobal(6, randomVariant(2));
	else
		sayGlobal(5);
}

void RunawayEngine::advanceColiseum() {
	// The first two soldiers can leave together and reappear on opposite sides.
	static const uint starts[] = {1, 52, 134, 227, 292};
	for (uint i = 0; i < ARRAYSIZE(_coliseumActors); ++i) {
		uint &frame = _coliseumActors[i];
		if (!frame) {
			const uint choice = randomVariant(i < 2 ? 30 : 9);
			if (choice < 9) {
				frame = starts[choice / 2];
			} else if (i < 2 && !_coliseumActors[1 - i]) {
				_coliseumActors[0] = _coliseumActors[1] = 375;
				_soldierPause = 200;
				i = 1;
			}
		} else if (frame == 431) {
			if (!i && _soldierPause)
				--_soldierPause;
			if (!_soldierPause)
				frame = 440;
		} else if (frame == 51 || frame == 291) {
			frame = randomVariant(5) ? 0 : (frame == 51 ? 1 : 227);
		} else if ((frame == 117 || frame == 205) && !randomVariant(5)) {
			frame = frame == 117 ? 72 : 161;
		} else if (frame == 133 || frame == 226 || frame == 374 ||
				frame + 1 == _graphics[5 + i * 2].frameCount()) {
			frame = 0;
		} else {
			++frame;
		}
	}

	if (flag(kSwappedSpider) || _animation || _heldAnimation || _entry != 7010)
		return;
	if (_npcHold) {
		--_npcHold;
		return;
	}
	if (_backgroundLine < 0 && _speechIndex < 0 && _commands.empty()) {
		if ((_npcFrame == 143 || _npcFrame == 264) && !randomVariant(5)) {
			startBackgroundDialogue(70128000 + 20 * randomVariant(3), 28, 2);
		} else if ((_npcFrame == 191 || _npcFrame == 203) && !randomVariant(7)) {
			// Two remarks about the smell are only possible after using the Stenchazol.
			uint line = randomVariant(flag(kDroveOffSoldiers) == 2 ? 8 : 6);
			if (line == 5 && flag(kDroveOffSoldiers) != 2)
				line = 7;
			startBackgroundDialogue(70128100 + 10 * line, 28);
		} else if (_npcFrame == 304 && !randomVariant(2)) {
			startBackgroundDialogue(randomVariant(2) ? 70128200 : 70100130, 28);
		}
	}
	// Tarantula can stop and look around at either end of her walk.
	switch (_npcFrame) {
	case 143:
		_npcDirection = 1;
		_npcFrame = 182;
		break;
	case 191: {
		static const uint left[] = {190, 192, 221};
		_npcFrame = left[randomVariant(ARRAYSIZE(left))];
		_npcDirection = _npcFrame == 190 ? -1 : 1;
		break;
	}
	case 219: case 390:
		_npcFrame = 191;
		break;
	case 264: {
		static const uint right[] = {265, 296, 351};
		_npcFrame = right[randomVariant(ARRAYSIZE(right))];
		_npcDirection = 1;
		break;
	}
	case 295:
		_npcFrame = 264;
		break;
	case 304:
		_npcDirection = -1;
		--_npcFrame;
		break;
	default:
		_npcFrame += _npcDirection;
		if (_npcFrame == 181)
			_npcFrame = 143;
		else if (_npcFrame == 295 && _npcDirection < 0)
			_npcFrame = 264;
		break;
	}
	if (_npcFrame == 143 || _npcFrame == 191 || _npcFrame == 203 || _npcFrame == 264 || _npcFrame == 304)
		_npcHold = 25 + randomVariant(60);
}

void RunawayEngine::drawColiseum() {
	const uint tick = _roomTime / 80;
	drawGraphic(5, _coliseumActors[0]);
	drawGraphic(7, _coliseumActors[1]);
	drawGraphic(17);
	for (uint i = 2; i < ARRAYSIZE(_coliseumActors); ++i)
		drawGraphic(5 + i * 2, _coliseumActors[i]);
	if (_coliseumActors[1] > 405 && _coliseumActors[1] < 441)
		drawGraphic(18);
	drawGraphic(21, 1);
	for (uint bank = 23; bank <= 29; bank += 2)
		drawGraphic(bank, tick);

	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (_entry == 7011 || _entry == 7012) {
		uint tarantula = _overlayFrame;
		uint colonel = _npcFrame;
		if (_animation == 35) {
			tarantula = frame;
			if (frame <= 66 && _animationLast == 66 && !_reverseAnimation)
				colonel = frame;
		} else if (_speechColor == 28 && (tarantula == 116 || tarantula == 131 || tarantula == 73)) {
			tarantula += mouth;
		}
		if (_animation == 37)
			colonel = frame;
		else if (_speechColor == 36 && (colonel == 67 || colonel == 92))
			colonel += mouth;
		drawGraphic(35, tarantula);
		drawGraphic(37, colonel);
	} else if (flag(kSwappedSpider)) {
		drawGraphic(33);
		if (!flag(kTookRadio))
			drawGraphic(34);
	} else if (anim == 31) {
		drawGraphic(19, 25);
		drawGraphic(31, frame ? frame : mouth);
	} else if (anim == 19) {
		drawGraphic(19, frame == 332 && _speechColor == 28 ? frame + mouth : frame);
	} else {
		drawGraphic(19, _npcFrame);
	}
	drawGraphic(3, coliseumFrame());
}

} // End of namespace Runaway2
} // End of namespace Hollywood
