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
	{"HAWAIIAN BAR", {551, 511}, {0, 0}, 314, 304, -1, 3, 4, 4, nullptr},
	{"BUCKING BRONCO", {770, 535}, {0, 0}, 315, 305, -1, -1, 4, 4, nullptr},
	{"BASEMENT ENTRANCE", {372, 477}, {0, 0}, 313, 303, -1, 3, 4, 4, nullptr},
	{"SHACK", {947, 425}, {890, 390}, 316, 306, 0, 3, 4, 4, nullptr},
	{"WOODEN STRUCTURE", {1040, 370}, {1065, 350}, 317, 310, 0, 3, 4, 4, nullptr},
	{"SEAFOOD KAHUNA", {227, 401}, {237, 396}, 311, 301, -1, -1, 4, 4, nullptr},
	{"VISITOR CENTER", {489, 354}, {465, 345}, 312, 302, 0, -1, 4, 4, nullptr},
	{"HAWAIIAN BAR", {732, 502}, {0, 0}, 314, 308, -1, 3, 4, 4, nullptr},
	{"BUCKING BRONCO", {758, 582}, {0, 0}, 315, 309, -1, 3, 4, 4, nullptr},
	{"WOODEN STRUCTURE", {1074, 326}, {1065, 350}, 317, 307, 0, 3, 4, 4, nullptr},
	{"MILITARY CAR", {86, 397}, {130, 350}, 318, 319, 0, 0, 4, 4, nullptr},
	{"HIGHWAY", {460, 333}, {300, 85}, 320, 321, 0, -1, 4, 4, nullptr}
};

bool performAction(RunawayEngine &vm, uint action) {
	const byte events = vm.flag(kBeachEvents);
	switch (action) {
	case 301: case 302: {
		const bool kahuna = action == 301;
		const byte visited = kahuna ? kTriedKahuna : kTriedVisitorCenter;
		const Hotspot &building = kHotspots[kahuna ? 6 : 7];
		// After the first visit Brian usually answers without walking back.
		const bool visit = !(events & visited) || !vm.randomVariant(10);
		if (visit)
			vm.approach(building.approach.x, building.approach.y, kahuna ? 1 : 7);
		else
			vm.approach(vm.position().x, vm.position().y, runawayFacingTo(vm.position(), building.lookAt));
		if (kahuna) {
			vm.say(1, (events & visited) && (events & kAskedAboutAlarms) ? vm.randomVariant(3) : 0);
		} else if (visit) {
			vm.say(2, 1);
			vm.delay(300);
			vm.say(2);
		} else {
			const uint variant = (events & kAskedAboutAlarms) ? vm.randomVariant(3) : 0;
			if (variant)
				vm.say(1, variant);
			else
				vm.say(2, 1);
		}
		vm.setFlag(kBeachEvents, events | visited);
		break;
	}
	case 303:
		vm.setFlag(kSawBasement);
		vm.goTo(3141);
		break;
	case 304: vm.goTo(3030); break;
	case 305:
		if (vm.position().y < 560 || vm.position().x > 800) {
			vm.approach(775, 541, 3);
			vm.goTo(3101);
		} else {
			vm.approach(744, 590, 1);
			vm.goTo(3102);
		}
		break;
	case 306: vm.goTo(3040); break;
	case 307: vm.goTo(3111); break;
	case 308: vm.goTo(3031); break;
	case 309: vm.goTo(3102); break;
	case 310: vm.goTo(3112); break;
	case 311:
		if (!(events & (kTriedKahuna | kLookedAtKahuna))) {
			vm.approach(227, 401, 1);
			vm.say(11);
		} else {
			const uint pick = vm.randomVariant(4);
			vm.say(11, pick < 2 ? 0 : pick - 1);
		}
		vm.setFlag(kBeachEvents, events | kLookedAtKahuna);
		break;
	case 312: {
		const uint pick = (events & kLookedAtVisitorCenter) ? vm.randomVariant(100) : 0;
		if (pick < 40)
			vm.say(12);
		else if (pick >= 60 && (events & kTriedVisitorCenter))
			vm.say(12, 1);
		else
			vm.say(11, 1);
		vm.setFlag(kBeachEvents, events | kLookedAtVisitorCenter);
		break;
	}
	case 313:
		vm.say(13, vm.flag(kBrokeBoard) ? 1 + vm.flag(kBasementOpen) : 0);
		vm.setFlag(kSawBasement);
		break;
	case 314: vm.say(14, vm.randomVariant(2)); break;
	case 315: vm.say(15, (vm.flag(kKnifeRiding) ? 2 : 0) + vm.randomVariant(2)); break;
	case 316: vm.say(16, vm.randomVariant(2)); break;
	case 317:
		if (!vm.flag(kVisitedStand)) {
			vm.say(17);
			vm.approach(1040, 370, 0xff);
			vm.goTo(3112);
		} else {
			vm.say(17, vm.flag(kVisitedBronco) ? 1 + vm.randomVariant(2) : 2);
		}
		break;
	case 318: vm.say(19, vm.flag(kSawBeachCar)); break;
	case 319:
		if (!vm.flag(kSawBeachCar))
			vm.say(18);
		vm.setFlag(kSawBeachCar);
		vm.approach(86, 397, 1);
		vm.goTo(3091);
		break;
	case 320:
		vm.say(20);
		vm.say(20, 1);
		vm.say(20, 2);
		break;
	case 321:
		if (!vm.flag(kLeftBeachByHighway)) {
			vm.say(21);
			vm.setFlag(kLeftBeachByHighway);
			vm.approach(460, 333, 1);
		}
		vm.goTo(3160);
		break;
	default: return false;
	}
	return true;
}

const Hotspot kMapHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BEACH", {0, 0}, {0, 0}, 301, 301, 0, -1, 4, 4, nullptr},
	{"MILITARY CAMP", {0, 0}, {0, 0}, 302, 302, 0, -1, 4, 4, nullptr},
	{"SURFER COVE", {0, 0}, {0, 0}, 303, 303, 0, -1, 4, 4, nullptr},
	{"RITUAL HUT", {0, 0}, {0, 0}, 304, 304, 0, -1, 4, 4, nullptr},
	{"CRASHED HYDRO-PLANE", {0, 0}, {0, 0}, 305, 305, 0, -1, 4, 4, nullptr}
};

bool performMapAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.goTo(3150); break;
	case 302: vm.goTo(3021); break;
	case 303: vm.goTo(3051); break;
	case 304: vm.goTo(3200); break;
	case 305: {
		const byte events = vm.flag(kBeachEvents);
		if (!(events & kTriedHydroplane)) {
			vm.say(5);
			vm.delay(300);
			vm.say(5, 1);
			vm.setFlag(kBeachEvents, events | kTriedHydroplane);
			break;
		}
		const uint pick = vm.randomVariant(10);
		if (pick < 4)
			vm.sayGlobal(pick < 2 ? 4 : 11);
		else if (pick < 8)
			vm.say(5, pick < 6 ? 0 : pick - 5);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	}
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3150 = {
	kBeach, 1600, 600, 25, {0, 0, 576, 0},
	kHotspots, ARRAYSIZE(kHotspots), nullptr, 0, nullptr, 0,
	nullptr, 0, performAction
};

const Room kScene3160 = {
	kIslandMap, 1024, 600, 5, {0, 0, 0, 0},
	kMapHotspots, ARRAYSIZE(kMapHotspots), nullptr, 0, nullptr, 0,
	nullptr, 0, performMapAction
};

void RunawayEngine::initBeach() {
	// The foreground masks restore parts of the doors and bronco from the background.
	const uint doors = flag(kBasementOpen) ? 21 : flag(kBrokeBoard) ? 20 : flag(kCableOnBoard) ? 19 : 18;
	_graphics[doors].draw(_background, Common::Point());
	if (flag(kBroncoFixed)) {
		_graphics[22].draw(_background, Common::Point());
		_graphics[17].draw(_background, Common::Point());
		_npcFrame = 8;
	}
	// Frame 74 is the empty bronco, outside Knife's riding loop.
	_overlayFrame = flag(kKnifeRiding) ? randomVariant(74) : 74;

	// The surf keeps playing in neighbouring rooms, so resume at the same point in the wave.
	const uint frames = _graphics[14].frameCount();
	const uint phase = (_audio.surfPosition() / 80) % (2 * frames);
	_npcDirection = phase < frames ? 1 : -1;
	_splashFrame = phase < frames ? phase : 2 * frames - phase;
	if (_splashFrame == frames)
		_splashFrame = 1;
}

void RunawayEngine::enterBeach(uint entry) {
	_facing = 3;
	switch (entry) {
	case 3250:
		_position = Common::Point(358, 484);
		_facing = 5;
		approach(310, 507, 5);
		reply(0, 3, 24);
		say(0, 4);
		say(0, 5);
		approach(380, 500, 3);
		goTo(3034);
		break;
	case 3251:
		_position = Common::Point(550, 510);
		_facing = 5;
		approach(535, 520, 5);
		say(0, 6);
		break;
	case 3150:
		if (flag(kVisitedBeach)) {
			_position = Common::Point(460, 333);
			approach(487, 435, 4);
			break;
		}
		_position = Common::Point(134, 248);
		approach(160, 252, 3);
		say(0);
		approach(160, 252, 4);
		say(0, 1);
		approach(505, 283, 4);
		say(0, 2);
		approach(500, 454, 4);
		goTo(3030);
		break;
	case 3151:
		_position = Common::Point(1066, 332);
		_facing = 1;
		approach(1085, 320, 1);
		break;
	case 3152:
		_position = Common::Point(1036, 367);
		_facing = 5;
		approach(1020, 380, 5);
		break;
	case 3153:
		_position = Common::Point(550, 510);
		_facing = 5;
		approach(535, 520, 5);
		break;
	case 3154:
		_position = Common::Point(775, 541);
		_facing = 7;
		approach(767, 534, 7);
		break;
	case 3155:
		_position = Common::Point(744, 590);
		_facing = 5;
		approach(739, 592, 5);
		break;
	case 3156:
		_position = Common::Point(358, 484);
		approach(380, 495, 3);
		break;
	case 3157:
		_position = Common::Point(946, 426);
		approach(966, 445, 3);
		break;
	case 3158:
		_position = Common::Point(732, 502);
		approach(742, 509, 3);
		break;
	case 3159:
		_position = Common::Point(86, 397);
		_facing = 5;
		approach(80, 405, 5);
		break;
	}
	setFlag(kVisitedBeach);
}

void RunawayEngine::advanceBeach() {
	if (_splashFrame == 0)
		_npcDirection = 1;
	else if (_splashFrame + 1 == _graphics[14].frameCount())
		_npcDirection = -1;
	_splashFrame += _npcDirection;
	if (flag(kKnifeRiding))
		_overlayFrame = (_overlayFrame + 1) % 74;

	// Joshua returns to the shack after repairing the bronco.
	if (_npcFrame == 8) {
		const uint pick = randomVariant(100);
		if (pick < 50)
			_npcFrame = 9;
		else if (pick < 80)
			_npcFrame = 43;
	} else if (_npcFrame) {
		_npcFrame = _npcFrame == 42 || _npcFrame == 79 ? 8 : _npcFrame + 1;
	}
}

void RunawayEngine::drawBeach() {
	drawGraphic(14, _splashFrame);
	drawBrian();
	drawGraphic(5);
	if (walkZone(_position) == 27)
		drawGraphic(16);
	drawGraphic(6);
	if (_position.y < 392)
		drawGraphic(8);
	drawGraphic(12);
	drawGraphic(13);
	drawGraphic(10, _overlayFrame);
	drawGraphic(23, _npcFrame);
	if (_position.y < 338 || (_position.y < 370 && _position.x < 1060))
		drawGraphic(7);
	if (_position.y < 291)
		drawGraphic(9);
	drawGraphic(4, 0, -_camera.x / 2);
}

void RunawayEngine::drawIslandMap() {
	for (byte id = 3; id <= 4; ++id) {
		if (chapterTwoHotspot(id))
			drawGraphic(id);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
