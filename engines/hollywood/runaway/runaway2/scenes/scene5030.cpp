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

#include "common/endian.h"
#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"STAIRS", {492, 330}, {555, 369}, 301, 302, -1, 0, 4, 4, "GO UP THE STAIRS"},
	{"PASSAGEWAY CORNER", {620, 320}, {678, 244}, 303, 304, 0, -1, 4, 4, "GO TO #"},
	{"CABIN", {191, 445}, {0, 397}, 305, 306, 0, -1, 4, 4, "ENTER THE CABIN"},
	{"DOOR", {601, 413}, {911, 333}, 307, 308, 0, -1, 1, 4, "GO TO THE TREASURE HOLD"},
	{"SWORD", {601, 413}, {911, 333}, 309, 310, 0, 0, 1, 2, "TAKE #"},
	{"RUSSIAN MONGREL", {}, {310, 597}, 311, 312, 0, 0, 1, 3, "SPEAK WITH RUSSIAN MONGREL"},
	{"CASK", {866, 541}, {930, 423}, 313, 314, 0, 1, 1, 2, "SEARCH THROUGH #"},
	{"FLAG", {438, 327}, {424, 143}, 315, 316, 0, 0, 1, 2, "USE #"},
	{"DRESS", {284, 362}, {211, 212}, 317, 318, 0, 0, 1, 2, "TAKE THE DRESS"},
	{"ORNAMENTAL PIRATE", {682, 480}, {930, 423}, 319, 320, 0, 0, 1, 3, "SPEAK WITH ORNAMENTAL PIRATE"},
	{"PAPERWEIGHT", {484, 406}, {474, 366}, 321, 322, 0, 1, 1, 2, "TAKE #"}
};

const ItemAction kItems[] = {
	{kBoard, 4, 326, nullptr},
	{kLetterOpener, 5, 330, "FIGHT IN A DUEL"},
	{kBoard, 5, 324, nullptr},
	{kPaperweight, 6, 328, "KILL OFF RUSSIAN MONGREL"},
	{kLetterOpener, 6, 328, "KILL OFF RUSSIAN MONGREL"},
	{kBoard, 6, 328, "KILL OFF RUSSIAN MONGREL"},
	{0, 6, 329, "GIVE # TO RUSSIAN MONGREL"},
	{kDemonDog, 7, 323, "PUT DEMON DOG INTO THE CASK"},
	{kSoap, 7, 325, "THROW SOAP INTO THE CASK"},
	{0, 7, 327, "THROW # INTO THE CASK"},
	{kNail, 8, 331, "TEAR APART @ WITH THE #"},
	{kLetterOpener, 8, 331, "TEAR APART @ WITH THE #"},
	{kNail, 9, 331, "TEAR APART @ WITH THE #"},
	{kLetterOpener, 9, 331, "TEAR APART @ WITH THE #"},
	{kPaperweight, 10, 332, "KILL OFF THE ORNAMENTAL PIRATE"},
	{kLetterOpener, 10, 332, "KILL OFF THE ORNAMENTAL PIRATE"},
	{kBoard, 10, 332, "KILL OFF THE ORNAMENTAL PIRATE"},
	{0, 10, 329, "GIVE # TO ORNAMENTAL PIRATE"}
};

const Topic kTopics[] = {
	{0, 0, 255, 0, 0, false, true},
	{0, 1, 255, 1, 0, false, true},
	{0, 2, 255, 2, 0, false, true},
	{0, 3, 255, 3, 0, false, true},
	{0, 4, 255, 4, 0, false, true},
	{0, 5, 255, 5, 0, false, true},
	{0, 6, 255, 6, 0, false, true},
	{0, 7, 255, 7, 0, false, true},
	{0, 8, 255, 8, 0, false, true},
	{0, 9, 255, 9, 255, true, false}
};

void openHold(RunawayEngine &vm) {
	if (!vm.flag(kVisitedHold) && !vm.flag(kWedgedTrap)) {
		vm.approach(601, 413, 1);
		if (!vm.flag(kTrap)) {
			vm.say(8);
			vm.say(7);
		}
		uint first = 0;
		const uint strikes[] = {6, 13, 18, 22};
		for (uint frame : strikes) {
			vm.animate(19, first, frame);
			vm.effect(71 + vm.randomVariant(4));
			first = frame + 1;
		}
		vm.animate(19, first, 28);
		vm.changeFlag(kTrap);
		vm.say(8, vm.flag(kTrap) ? 2 + vm.randomVariant(2) : 1);
		return;
	}
	const bool firstVisit = !vm.flag(kVisitedHold);
	vm.approach(669, 402, 1);
	if (firstVisit)
		vm.say(8, 4);
	vm.animate(34, 0, 8);
	vm.effect(77);
	vm.animate(34, 9, 34);
	if (firstVisit)
		vm.say(8, 5);
	vm.animate(34, 35, 51);
	vm.effect(78);
	vm.animate(34, 52, 53);
	if (firstVisit) {
		vm.say(8, 6);
		vm.receive(kDemonDog, 8, 7);
	}
	vm.goTo(5050);
}

void inspectCask(RunawayEngine &vm) {
	vm.approach(866, 541, 0);
	vm.moveHead(RunawayHeadMovement::kDown, 2);
	vm.say(13);
	vm.setFlag(kSawCask);
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		if (!vm.flag(kSawStairs)) {
			vm.approach(492, 330, 3);
			vm.moveHead(RunawayHeadMovement::kUp, 2);
		}
		vm.say(1, vm.flag(kSawStairs) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawStairs);
		break;
	case 302:
		vm.say(2, vm.flag(kTriedStairs) ? vm.randomVariant(3) : 0);
		vm.setFlag(kTriedStairs);
		break;
	case 303:
		vm.say(3, vm.flag(kMetHound) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 304:
		if (!vm.flag(kMetHound)) vm.say(4);
		vm.approach(620, 320, 3);
		if (!vm.flag(kMetHound))
			vm.reply(4, 1);
		vm.goTo(5040);
		break;
	case 305: case 309: case 310: case 317:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 306:
		if (!vm.skippingExit() && !vm.randomVariant(4)) {
			vm.approach(168, 487, 4);
			vm.animate(25, 1, 35);
			vm.say(6);
			vm.animate(15, 0, 29);
			vm.animate(25, 36, 49);
			vm.delay(1000);
			vm.animate(15, 30, 68);
			vm.setPosition(168, 487, 4);
			vm.say(6, 1);
		}
		vm.approach(191, 445, 7);
		vm.goTo(5012);
		break;
	case 307: vm.say(7, vm.flag(kTrap)); break;
	case 308: openHold(vm); break;
	case 311: case 312: case 315: case 319:
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 313:
		if (!vm.flag(kSawCask))
			inspectCask(vm);
		else if (vm.flag(kSoapyWater))
			vm.say(13, vm.flag(kCleanDog) ? 4 : 2 + vm.randomVariant(2));
		else
			vm.say(13, vm.randomVariant(2));
		break;
	case 314:
		if (!vm.flag(kSawCask)) {
			vm.say(13);
			vm.delay(500);
			vm.say(14);
			break;
		}
		switch (vm.randomVariant(5)) {
		case 0: vm.say(14); break;
		case 1: vm.say(14, 1); break;
		case 2:
			if (vm.flag(kCleanDog))
				vm.say(14, 2);
			else
				vm.sayGlobal(25);
			break;
		case 3: vm.sayGlobal(25); break;
		default: vm.sayGlobal(11); break;
		}
		break;
	case 316:
		switch (vm.flag(kMetHound) ? vm.randomVariant(3) : 0) {
		case 0: vm.say(16); break;
		case 1: vm.say(16, 1); break;
		case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
		}
		break;
	case 318: vm.say(18, vm.pirateActions().dress); break;
	case 320:
		vm.approach(682, 480, 3);
		vm.say(20, vm.randomVariant(4));
		break;
	case 321: vm.say(21); break;
	case 322:
		vm.say(22);
		vm.reach(4, 0);
		vm.changeFlag(kWeightInPassage, 0);
		vm.receive(kPaperweight, 22, 1);
		break;
	case 323:
		if (!vm.flag(kSawCask)) {
			inspectCask(vm);
			vm.approach(866, 541, 4);
		}
		if (vm.flag(kCleanDog)) {
			vm.say(23, 4);
		} else if (!vm.flag(kSoapyWater)) {
			vm.say(23, vm.flag(kNeedSoap) ? 5 : 0);
			vm.setFlag(kNeedSoap);
		} else {
			vm.say(23, 1);
			vm.approach(866, 541, 0);
			vm.animate(12, 0, 11);
			vm.animate(12, 12, 112, true);
			vm.say(23, vm.restoredContentEnabled() ? 6 + vm.randomVariant(2) : 6);
			vm.changeFlag(kCleanDog);
			vm.showItem(kDemonDog, 3);
			vm.say(23, 2);
			vm.say(23, 3);
			vm.hideItem();
		}
		break;
	case 324: {
		vm.say(24, vm.flag(kTriedBoard) ? 2 : 0);
		vm.approach(601, 413, 1);
		static const struct {
			byte frame, sample;
		} cues[] = {
			{18, 0}, {20, 75}, {22, 0}, {29, 0}, {32, 0}, {38, 0}, {41, 0}, {44, 0},
			{49, 0}, {51, 64}, {78, 0}, {79, 76}, {80, 64}, {96, 0}, {98, 126}
		};
		uint first = 0;
		for (const auto &cue : cues) {
			vm.animate(27, first, cue.frame - 1);
			vm.effect(cue.sample ? cue.sample : 71 + vm.randomVariant(4));
			first = cue.frame;
		}
		vm.animate(27, first, 98);
		vm.setFlag(kWedgedTrap);
		vm.changeFlag(kTrap, 2);
		vm.say(24, 1);
		openHold(vm);
		break;
	}
	case 325:
		if (!vm.flag(kSawCask)) {
			inspectCask(vm);
			vm.delay(1000);
		}
		vm.approach(866, 541, 0);
		vm.say(25);
		vm.animate(39, 0, 26);
		vm.setPosition(866, 541, 0);
		vm.delay(1200);
		vm.say(25, 1);
		vm.approach(866, 541, 4);
		vm.say(25, 2);
		vm.queueTake(kSoap);
		vm.changeFlag(kSoapyWater);
		break;
	case 326:
		if (!vm.flag(kTrap))
			vm.sayGlobal(32, vm.randomVariant(2));
		else {
			vm.say(26, vm.flag(kTriedBoard));
			vm.setFlag(kTriedBoard);
		}
		break;
	case 327:
		switch (vm.randomVariant(3)) {
		case 0: vm.sayGlobal(1, vm.randomVariant(3)); break;
		case 1: vm.sayGlobal(14, vm.randomVariant(3)); break;
		case 2: vm.sayGlobal(25); break;
		}
		break;
	case 328: vm.say(27); break;
	case 329:
		if (vm.randomVariant(3))
			vm.say(28, vm.randomVariant(2));
		else
			vm.sayGlobal(10);
		break;
	case 330: vm.say(29); break;
	case 331:
		if (vm.flag(kMetHound) && vm.randomVariant(2))
			vm.say(16, 1);
		else
			vm.say(30);
		break;
	case 332: vm.say(31); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene5030 = {
	kPassage, 1024, 600, 41, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), performAction
};

// The French GOG release has a 28% version of RESOURCE.E03, padded to
// 1024x600. Keep the scripts, walk targets and saved positions in room
// coordinates. Brian still needs the original mask when drawn into the art.
static int passageCoordinate(int value) {
	return (value * 28 + 50) / 100;
}

void RunawayEngine::loadPassageMap() {
	if (_archive.chunkSize(1) != 8247 || _archive.chunkSize(4) != 1974)
		return;

	const int width = _room->width;
	const int height = passageCoordinate(_room->height);
	_smallPassageMask.assign(_mask.begin(), _mask.begin() + height * width);
	for (uint y = 0; y < _room->height; ++y) {
		const int row = MIN(height - 1, passageCoordinate(y)) * width;
		for (int x = 0; x < width; ++x)
			_mask[y * width + x] = _smallPassageMask[row + passageCoordinate(x)];
	}
	// Each pair of zones has 20 waypoints, followed by the route table.
	for (uint i = 0; i < 51 * 51 * 80; i += 2) {
		byte *coord = &_routes[i];
		const uint value = READ_LE_UINT16(coord);
		if (value != 0xffff)
			WRITE_LE_UINT16(coord, (value * 100 + 14) / 28);
	}
}

void RunawayEngine::drawSmallPassageBrian(RunawayActor::RenderParams &params) {
	params.position.x = passageCoordinate(params.position.x);
	params.position.y = passageCoordinate(params.position.y);
	params.height = passageCoordinate(params.height);
	_actor.draw(_screen, params, _smallPassageMask, _maps);
}

void RunawayEngine::expandPassage() {
	// Expand the composited layers in place before drawing the interface.
	const int height = passageCoordinate(_room->height);
	for (int y = _room->height - 1; y >= 0; --y) {
		const int row = MIN(height - 1, passageCoordinate(y));
		const uint16 *src = (const uint16 *)_screen.getBasePtr(0, kRunawayViewportTop + row);
		uint16 *dst = (uint16 *)_screen.getBasePtr(0, kRunawayViewportTop + y);
		for (int x = _room->width - 1; x >= 0; --x)
			dst[x] = src[passageCoordinate(x)];
	}
}

void RunawayEngine::enterPassage(uint entry) {
	_facing = 3;
	_position = Common::Point(191, 444);
	switch (entry) {
	case 5031:
		reply(0, 20);
		animate(5, 8, 0, true);
		say(0, 21);
		effect(62);
		delay(1200);
		reply(0, 22, kCamilleColor);
		animate(5, 0, 8);
		reply(0, 23);
		animate(5, 8, 0, true);
		reply(0, 24, kCamilleColor);
		effect(63);
		delay(1400);
		animate(5, 27, 66);
		reply(0, 25);
		animate(5, 77, 80, true);
		say(0, 26);
		reply(0, 27, kCamilleColor);
		animate(5, 0, 8);
		reply(0, 28);
		effect(64);
		animate(5, 8, 5);
		animate(5, 27, 66);
		reply(0, 29);
		animate(5, 77, 80, true);
		say(0, 30);
		reply(0, 31, kCamilleColor);
		say(0, 32);
		animate(5, 27, 66);
		reply(0, 33);
		animate(5, 77, 80, true);
		say(0, 34);
		receive(kNail, 0, 35);
		goTo(5013);
		break;
	case 5032:
		if (!flag(kGuardGone)) {
			animate(9, 0, 10);
			if (!flag(kMetGuard)) {
				for (uint i = 0; i <= 8; ++i) {
					if (i == 1 || i == 3 || i == 5 || i == 8) say(0, i);
					else reply(0, i);
				}
				setFlag(kMetGuard);
				setFlag(kGuardReply);
				animate(9, 40, 55);
				goTo(5012);
			} else {
				reply(0, 9);
				converse();
			}
		} else {
			approach(208, 456, 3);
		}
		break;
	case 5033:
		_position = Common::Point(669, 402);
		_facing = 5;
		// The door keeps swinging while Brian holds frame 25.
		animate(30, 0, 14);
		effect(77);
		animate(30, 15, 60);
		effect(78);
		animate(30, 61, 67);
		break;
	case 5034:
		movie(61);
		effect(65 + randomVariant(2));
		reply(0, 40);
		if (_restoredContent)
			reply(0, 41);
		effect(65 + randomVariant(2));
		delay(300);
		reply(0, 42);
		for (uint i = 43; i <= 55; ++i) {
			if (i == 43 || i == 46 || i == 48 || i == 50 || i == 52) {
				if (i != 52)
					effect(i == 50 ? 69 : i == 43 ? 65 + randomVariant(2) : 67);
				const uint pause = i <= 46 ? 8 : i == 52 ? 0 : 3;
				if (pause)
					animate(5, 8, 9 - pause);
				animate(5, 8 - pause, 0, true);
				if (i == 43 || i == 52)
					reply(0, i, kCamilleColor);
				else
					say(0, i);
				if (i == 48)
					delay(500);
				animate(5, 0, 8);
			} else {
				if (i == 45 || i >= 54) {
					effect(65 + randomVariant(2));
					delay(i == 45 ? 500 : i == 54 ? 300 : 200);
				}
				reply(0, i);
			}
		}
		effect(65 + randomVariant(2));
		delay(300);
		effect(68);
		delay(500);
		goTo(5014);
		break;
	case 5035:
		_position = Common::Point(620, 320);
		_facing = 5;
		approach(398, 360, 5);
		break;
	default:
		_position = Common::Point(168, 487);
		_facing = 4;
		break;
	}
}

static const byte kSwordFirst[] = {0, 22, 43, 66};
static const byte kSwordLast[] = {21, 42, 65, 85};

void RunawayEngine::startSwordTrap() {
	_npcFrame = kSwordFirst[randomVariant(ARRAYSIZE(kSwordFirst))];
	_npcDirection = 1;
	_npcHold = 2 + randomVariant(10);
}

void RunawayEngine::advancePassage() {
	if (flag(kGuardGone)) {
		if (_speechIndex >= 0 && _npcSpeaking && _speechColor == kHoundColor)
			_audio.fadeHumming(800);
		else if (!_audio.humming())
			playHoundTune();
	}
	if (_entry == 5031 || _entry == 5034) {
		_npcBlink = !_npcBlink && _speechIndex >= 0 && _speechColor == kGuardColor && !randomVariant(25);
		return;
	}
	if (_entry == 5032 && !flag(kGuardGone)) {
		if (_animation == 9) {
			_npcFrame = 4;
			_overlayFrame = 10;
			_npcBlink = false;
			return;
		}
		if (_speechIndex >= 0 && _npcSpeaking)
			_npcFrame = 4;
		else if (_npcFrame == 15 || _npcFrame == 30)
			_npcFrame = 4;
		else if (_npcFrame > 4)
			++_npcFrame;
		else if (!randomVariant(10))
			_npcFrame = randomVariant(2) ? 5 : 16;
		_npcBlink = !_npcBlink && _npcFrame == 4 && !randomVariant(25);
		if ((_speechIndex >= 0 && !_npcSpeaking) || _overlayFrame == 39)
			_overlayFrame = 10;
		else if (_overlayFrame >= 21)
			++_overlayFrame;
		else if (!randomVariant(20))
			_overlayFrame = 21;
		return;
	}
	if (flag(kTrap) != 1 || _animation == 19 || _animation == 27)
		return;
	// The third table in the passage mask marks the tiles that trigger the trap.
	if (!_npcHold) {
		// A slow update can finish a swing and tick again before the queued
		// door or board animation has had a chance to start.
		if (!_walk.active() && !_commands.empty() && _commands.front().type == kAnimate)
			return;
		if (_position.x < 0 || _position.x >= (int)_room->width || _position.y < 0 || _position.y >= (int)_room->height ||
				_maps[512 + _mask[_position.y * _room->width + _position.x]] != 1)
			return;
		startSwordTrap();
		return;
	}
	for (uint i = 0; i < ARRAYSIZE(kSwordFirst); ++i) {
		if (_npcFrame == kSwordLast[i]) {
			_npcDirection = -1;
			_npcFrame = kSwordFirst[i] + (i == 3 ? 1 : 2);
			return;
		}
		if (_npcDirection < 0 && _npcFrame == kSwordFirst[i]) {
			_npcFrame = --_npcHold ? kSwordFirst[randomVariant(ARRAYSIZE(kSwordFirst))] : 0;
			_npcDirection = 1;
			return;
		}
	}
	switch (_npcFrame) {
	case 2: case 6: case 13:
	case 24: case 27: case 30: case 34: case 37:
	case 46: case 50: case 53: case 57:
	case 68: case 72: case 75: case 81: case 84:
		if (_npcDirection > 0 || _npcFrame == 24)
			_audio.playEffect(71 + randomVariant(4));
		break;
	}
	_npcFrame += _npcDirection;
}

void RunawayEngine::drawPassage() {
	const uint anim = _animation ? _animation : _heldAnimation;
	if (_entry == 5031 || _entry == 5034 || (_entry == 5032 && !flag(kGuardGone))) {
		const uint frame = _animation ? _animationFrame : _heldFrame;
		const byte mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		drawGraphic(11);
		if (_entry == 5032) {
			const uint guard = _npcSpeaking && _speechIndex >= 0 ? 30 + mouth : _npcFrame;
			const uint brian = !_npcSpeaking && _speechIndex >= 0 ? 10 + mouth : _overlayFrame;
			drawGraphic(7, _animation == 9 && frame < 5 ? frame : guard);
			if (_npcBlink && _animation != 9)
				drawGraphic(7, 39);
			drawGraphic(9, _animation == 9 ? frame : brian);
		} else {
			const uint pose = anim == 5 ? (frame == 80 && !_animation ? 0 : frame) : 8;
			if (_speechIndex >= 0 && _speechColor == kGuardColor && (pose == 8 || pose == 66))
				drawTalkingPose(5, pose, mouth, _npcBlink);
			else
				drawGraphic(5, pose);
		}
		drawGraphic(30, 0);
		drawGraphic(32, 1);
		drawGraphic(4);
		drawGraphic(38);
		return;
	}
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const bool behindWeight = anim != 34 && anim != 30 && walkZone(_position) == 3;
	if (flag(kWeightInPassage) && !behindWeight)
		drawGraphic(23, 1);
	if (anim == 34 || anim == 30) {
		drawGraphic(25);
		drawGraphic(30, anim == 34 ? frame + 1 : frame ? MAX<uint>(57, frame + 48) : 0);
		drawGraphic(32, 0);
		if (anim == 34)
			drawGraphic(34, frame);
		else
			drawGraphic(36, frame <= 25 ? MAX(0, (int)frame - 1) : frame <= 34 ? 25 : frame - 9);
		drawGraphic(29);
	} else {
		drawGraphic(30);
		drawGraphic(32, 1);
		if (anim == 19)
			drawGraphic(21, frame);
		else if (flag(kTrap) == 1 && _npcHold && anim != 27)
			drawGraphic(17, _npcFrame);
		// Brian steps over the fallen guard, who stirs and then drops back down.
		const bool stepping = anim == 15 || (anim == 25 && frame >= 36);
		if (!stepping && anim == 25)
			drawBrian();
		else if (!stepping)
			drawActor();
		if (flag(kGuardGone))
			drawGraphic(25, anim == 25 ? frame : anim == 15 && frame < 30 ? 35 : 0);
		if (stepping)
			drawGraphic(15, anim == 15 ? frame : 29);
		else
			drawGraphic(4);
		if (behindWeight) {
			drawGraphic(14);
			if (flag(kWeightInPassage))
				drawGraphic(23, 1);
		}
	}
	drawGraphic(38);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
