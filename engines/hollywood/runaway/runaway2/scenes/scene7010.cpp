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
	{"FAT-HEADED STATUE", {}, {}, 313, 314, -1, -1, 1, 2, "KNOCK OVER STATUE"},
	{"STATUE", {}, {}, 315, 316, -1, -1, 1, 2, "KNOCK OVER STATUE"},
	{"OPENING", {}, {}, 318, 320, -1, -1, 1, 2, nullptr},
	{"OPENING", {}, {}, 319, 320, -1, -1, 1, 2, nullptr},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
};

const ItemAction kItems[] = {
	{kAdelina, 0, 329, "THROW ADELINA THROUGH THE SLOT"},
	{kNoItem, 0, 330, nullptr},
	{kAdelina, 2, 326, "GIVE SPIDER TO TARANTULA"},
	{kProbes, 2, 1, "GIVE # TO TARANTULA"},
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
		for (uint i = 0; i < 5; ++i) {
			footstep(1, 1000, -10);
			delay(360);
		}
		animate(19, 25, 25);
		static const byte colors[] = {34, 28, 43, 34, 17, 43, 28};
		for (uint i = 0; i < ARRAYSIZE(colors); ++i)
			reply(0, i, colors[i]);
		effect(90);
		delay(800);
		effect(91);
		for (uint i = 0; i < 4; ++i) {
			footstep(1, 1000, -10);
			delay(600);
		}
		animate(19, 26, 75, true);
		reply(0, 7, 34);
		animate(19, 76, 143, true);
		reply(0, 8, 17);
		effect(144);
		reply(0, 9, 28);
		effect(143);
		animate(19, 182, 191);
		animate(19, 221, 264);
		animate(19, 296, 304);
		effect(144);
		reply(0, 10, 28);
		effect(143);
		animate(19, 303, 296, true);
		reply(0, 11, 34);
		continueAnimation(19, 264, 264);
		reply(0, 12, 17);
		animate(19, 327, 332);
		reply(0, 13, 28);
		animate(19, 343, 349);
		animate(19, 264, 264);
		say(0, 14);
		setFlag(kVisitedColiseum);
	} else if (!flag(kSwappedSpider) && flag(kVisitedColiseum) == 1) {
		animate(19, 327, 327);
		effect(92);
		delay(4000);
		animate(19, 328, 332);
		delay(3200);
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

void RunawayEngine::tarantulaFootsteps(uint first, uint last) {
	static const uint steps[] = {26, 36, 46, 56, 66, 76, 86, 96, 106, 116, 124, 198, 217, 236, 250, 263, 365, 378, 388};
	for (uint step : steps) {
		if (first <= step && step <= last)
			_audio.playFootstep(1, 470, 0);
	}
}

void RunawayEngine::advanceColiseum() {
	if (_entry == 7011 || _entry == 7012) {
		_npcBlink = !_npcBlink && _animation != 35 && !randomVariant(25);
		_otherNpcBlink = !_otherNpcBlink && _animation != 37 && !randomVariant(25);
	}

	// The first two soldiers can leave together and reappear on opposite sides.
	static const uint starts[] = {1, 52, 134, 227, 292};
	for (uint i = 0; i < ARRAYSIZE(_coliseumActors); ++i) {
		uint &frame = _coliseumActors[i];
		if (!frame) {
			if (randomVariant(2))
				continue;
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
}

void RunawayEngine::advanceSpiders() {
	for (uint i = 0; i < ARRAYSIZE(_spiders); ++i) {
		Spider &spider = _spiders[i];
		const uint count = _graphics[23 + 2 * i].frameCount();
		if (count < 2)
			continue;

		// The first spider can repeat its full cycle. The others rest at
		// either end of their path before retracing their steps.
		if (i == 0 && spider.frame + 1 == count) {
			spider.frame = randomVariant(5) ? 0 : 1;
			continue;
		}
		if (!spider.frame || spider.frame + 1 == count) {
			if (randomVariant(30))
				continue;
			spider.reverse = spider.frame != 0;
		}
		spider.frame += spider.reverse ? -1 : 1;
	}
}

void RunawayEngine::advanceTarantula() {
	if (_entry != 7010 || flag(kSwappedSpider) || (_backgroundLine >= 0 && _backgroundColor == 28))
		return;
	if (_speechIndex < 0 || _speechColor != 28)
		_npcBlink = !_npcBlink && _heldAnimation == 19 && _heldFrame == 332 && !randomVariant(25);
	if (_animation || _heldAnimation)
		return;
	if (_npcHold) {
		--_npcHold;
		return;
	}
	const bool quiet = _backgroundLine < 0 && _speechIndex < 0 && _commands.empty();
	// Tarantula makes the same gesture from either end of the room, between
	// the two halves of her remark. The intervening frames are empty.
	switch (_npcFrame) {
	case 143: case 304:
		if (_tarantulaReply) {
			_npcDirection = 1;
			_npcFrame = _npcFrame == 143 ? 172 : 305;
		} else if (_npcFrame == 304 && _npcDirection < 0) {
			--_npcFrame;
		} else if (!randomVariant(_npcFrame == 143 ? 20 : 5)) {
			if (_npcFrame == 143 && randomVariant(4)) {
				_npcDirection = 1;
				_npcFrame = 182;
			} else if (quiet) {
				const uint32 line = 70128000 + 20 * randomVariant(3);
				startBackgroundDialogue(line, 28);
				_tarantulaReply = line + 10;
			}
		}
		break;
	case 176: case 311:
		_npcDirection = -1;
		--_npcFrame;
		break;
	case 172: case 305:
		if (_npcDirection > 0) {
			++_npcFrame;
		} else if (quiet) {
			_npcFrame = _npcFrame == 172 ? 143 : 304;
			startBackgroundDialogue(_tarantulaReply, 28);
			_tarantulaReply = 0;
		}
		break;
	case 191: case 202: {
		const uint choice = _npcFrame == 191 ? randomVariant(7) : 0;
		if (!choice && quiet) {
			if (_npcFrame == 202)
				_npcFrame = 203;
			// Two remarks about the smell require the Stenchazol.
			const bool smell = flag(kDroveOffSoldiers) == 2;
			const uint line = randomVariant(smell ? 8 : 6);
			startBackgroundDialogue(70128100 + 10 * (!smell && line == 5 ? 7 : line), 28);
		} else if (choice == 1 || choice == 6) {
			_npcFrame = 190;
			_npcDirection = -1;
		} else if (choice == 2 || choice == 3) {
			_npcFrame = 221;
			_npcDirection = 1;
		} else if (choice && quiet) {
			_npcFrame = 192;
			_npcDirection = 1;
		}
		break;
	}
	case 219:
		_npcFrame = 190;
		_npcDirection = -1;
		break;
	case 264:
		_npcDirection = 1;
		if (!randomVariant(20)) {
			static const uint right[] = {265, 296, 351, 327};
			const uint next = right[randomVariant(ARRAYSIZE(right))];
			if (next != 327 || (quiet && _guardTopics))
				_npcFrame = next;
		}
		break;
	case 295: case 349:
		_npcFrame = 264;
		break;
	case 332:
		_npcFrame = 343;
		break;
	case 390:
		_npcFrame = 191;
		break;
	default:
		_npcFrame += _npcDirection;
		tarantulaFootsteps(_npcFrame, _npcFrame);
		if (_npcFrame == 181)
			_npcFrame = 143;
		else if (_npcFrame == 295 && _npcDirection < 0)
			_npcFrame = 264;
		else if (_npcFrame == 176 || _npcFrame == 311)
			_npcHold = 23;
		else if (_npcFrame == 332 && quiet)
			startBackgroundDialogue(randomVariant(2) ? 70128200 : 70100130, 28);
		break;
	}
}

void RunawayEngine::drawColiseum() {
	drawGraphic(5, _coliseumActors[0]);
	drawGraphic(7, _coliseumActors[1]);
	drawGraphic(17);
	for (uint i = 2; i < ARRAYSIZE(_coliseumActors); ++i)
		drawGraphic(5 + i * 2, _coliseumActors[i]);
	if (_coliseumActors[1] > 405 && _coliseumActors[1] < 441)
		drawGraphic(18);
	drawGraphic(21, 1);
	for (uint i = 0; i < ARRAYSIZE(_spiders); ++i)
		drawGraphic(23 + 2 * i, _spiders[i].frame);

	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (_entry == 7011 || _entry == 7012) {
		uint colonel = _npcFrame;
		if (_animation == 35) {
			drawGraphic(35, frame);
			if (frame <= 66 && _animationLast == 66 && !_reverseAnimation)
				colonel = frame;
		} else if (_overlayFrame == 116 || _overlayFrame == 131 || _overlayFrame == 73) {
			drawTalkingPose(35, _overlayFrame, _speechColor == 28 ? mouth : 0, _npcBlink);
		} else {
			drawGraphic(35, _overlayFrame);
		}
		if (_animation == 37)
			drawGraphic(37, frame);
		else if (colonel == 67 || colonel == 92)
			drawTalkingPose(37, colonel, _speechColor == 36 ? mouth : 0, _otherNpcBlink);
		else
			drawGraphic(37, colonel);
	} else if (flag(kSwappedSpider)) {
		drawGraphic(33);
		if (!flag(kTookRadio))
			drawGraphic(34);
	} else if (anim == 31) {
		drawGraphic(19, 25);
		if (frame)
			drawGraphic(31, frame);
		else
			drawTalkingPose(31, 0, mouth, _npcBlink);
	} else if (anim == 19) {
		if (frame == 332)
			drawTalkingPose(19, frame, _speechColor == 28 ? mouth : 0, _npcBlink);
		else
			drawGraphic(19, frame);
	} else if (_npcFrame == 332 && _backgroundLine >= 0 && _backgroundColor == 28) {
		drawTalkingPose(19, 332, _audio.mouth(_roomTime - _backgroundStart, true), _npcBlink);
	} else {
		drawGraphic(19, _npcFrame);
	}
	drawGraphic(3, coliseumFrame());
}

} // End of namespace Runaway2
} // End of namespace Hollywood
