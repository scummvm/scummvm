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
	{"STAIRS", {382, 182}, {419, 194}, 301, 302, 0, 3, 4, 4, "GO UP STAIRS"},
	{"FIRE EXTINGUISHER", {689, 268}, {712, 261}, 303, 304, 1, 0, 1, 2, nullptr},
	{"MONITOR", {597, 375}, {569, 358}, 305, 306, 1, 1, 1, 2, "TURN ON MONITOR"},
	{"SEA-LOCK CHAMBER", {}, {1050, 391}, 307, 308, 0, 0, 1, 2, "OPEN SEA-LOCK CHAMBER"},
	{"SEA-LOCK CAPSULE", {}, {1428, 452}, 309, 310, 0, 0, 1, 2, "OPEN SEA-LOCK CAPSULE"},
	{"SEA-LOCK CAPSULE", {}, {1650, 474}, 311, 312, 0, 0, 1, 2, "OPEN SEA-LOCK CAPSULE"},
	{"SWIM FINS", {}, {1807, 300}, 313, 314, -1, 0, 1, 2, nullptr},
	{"DEAN", {455, 448}, {225, 506}, 315, 316, 0, 1, 3, 3, nullptr},
	{"CAMILLE", {455, 448}, {632, 560}, 317, 318, 0, 1, 3, 3, nullptr},
	{"SIGN", {}, {173, 453}, 319, 320, 0, 0, 1, 2, nullptr},
	{"OXYGEN TANKS", {}, {1772, 300}, 321, 322, 0, 0, 1, 2, nullptr},
	{"DIVING GOGGLES", {}, {1807, 300}, 323, 324, 0, 0, 1, 2, nullptr},
	{"WEIGHT BELT", {}, {1772, 300}, 325, 326, 0, 0, 1, 2, nullptr},
	{"BOX", {1747, 309}, {1772, 300}, 327, 328, 1, 1, 1, 2, "TAKE SOMETHING OUT OF THE BOX"},
	{"MINI-SUB", {}, {1428, 452}, 333, 334, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kJugs, 8, 330, nullptr},
	{kSketchPad, 8, 329, "GIVE # TO @"},
	{kJugs, 9, 331, nullptr},
	{kMarker, 10, 332, nullptr}
};

const Response kResponses[] = {
	{301, 1}, {324, 24}, {332, 32}
};

const Topic kTopics[] = {
	{0, 0, 0, 15, 15, true, true},
	{0, 1, 0, 17, 17, false, true},
	{0, 2, 0, 20, 20, false, true},
	{0, 3, 10, 22, 22, false, true},
	{0, 4, 11, 23, 23, false, true},
	{0, 5, 11, 24, 24, false, true},
	{0, 6, 0, 25, 25, false, true},
	{0, 7, 0, 27, 27, false, true},
	{0, 8, 255, 29, 29, true, false},
	{10, 0, 20, 40, 40, true, false},
	{10, 1, 20, 42, 40, true, false},
	{10, 2, 20, 43, 43, true, false},
	{10, 3, 20, 44, 43, true, false},
	{11, 0, 11, 50, 50, true, true},
	{11, 1, 21, 51, 51, false, true},
	{11, 2, 21, 52, 52, false, true},
	{11, 3, 11, 53, 53, true, true},
	{11, 4, 0, 54, 54, true, false},
	{20, 0, 20, 60, 60, true, true},
	{20, 1, 20, 61, 61, true, true},
	{20, 2, 20, 62, 62, true, true},
	{20, 3, 20, 63, 63, true, true},
	{20, 4, 0, 64, 64, true, false},
	{21, 0, 21, 70, 70, true, true},
	{21, 1, 21, 71, 71, true, true},
	{21, 2, 21, 72, 72, true, true},
	{21, 3, 11, 73, 73, true, false}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 302: vm.approach(382, 182, 7); vm.goTo(4132); break;
	case 303: case 304:
		if (!vm.flag(kSawExtinguisher)) {
			vm.say(3);
			vm.setFlag(kSawExtinguisher);
		}
		vm.say(action - 300, action == 303 ? 1 : 0);
		break;
	case 305: case 306:
		if (!vm.flag(kSawMonitor) || action == 305)
			vm.say(5, vm.flag(kSawMonitor));
		vm.setFlag(kSawMonitor);
		if (action == 306)
			vm.say(6);
		break;
	case 307: case 308: case 317: case 321: case 325: case 326: case 333: case 334:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 309: case 311:
		vm.say(9, vm.flag(kSawCapsule) ? vm.randomVariant(3) : action == 311);
		vm.setFlag(kSawCapsule);
		break;
	case 310: case 312:
		vm.say(10, vm.flag(kCleaning) ? 2 : 0);
		vm.say(10, vm.flag(kCleaning) ? 3 : 1);
		break;
	case 313:
		vm.say(13, vm.flag(kSawFins));
		vm.setFlag(kSawFins);
		break;
	case 314: case 322: case 323: vm.say(action - 300, vm.flag(kCleaning) ? 2 : vm.randomVariant(2)); break;
	case 315: vm.say(15, vm.flag(kAskedLunch) ? 2 : vm.randomVariant(2)); break;
	case 316:
		vm.say(80, 10);
		vm.reply(90, 10 + (vm.flag(kDeanGreeting) != 0));
		if (vm.flag(kDeanGreeting) < 2)
			vm.setFlag(kDeanGreeting, vm.flag(kDeanGreeting) + 1);
		vm.converse();
		break;
	case 318:
		vm.say(18);
		vm.reply(18, 1);
		vm.reply(18, 2);
		vm.converse();
		break;
	case 319: vm.say(19, vm.randomVariant(3)); break;
	case 320: vm.say(20, vm.flag(kAskedLunch)); break;
	case 327:
		vm.say(27, vm.flag(kSawBox));
		vm.setFlag(kSawBox);
		break;
	case 328:
		if (vm.has(kHose)) {
			vm.say(28, 7);
		} else if (vm.flag(kJoinedTubes) && vm.flag(kDivePlan)) {
			if (!vm.has(kCaseKey)) {
				vm.say(28, 7);
				vm.say(28, 8);
				break;
			}
			vm.say(28, 5);
			vm.reach(4, 3);
			vm.queueTake(kTubes);
			vm.changeFlag(kUsedTies);
			vm.receive(kHose, 28, 6);
			vm.checkDive(kHose);
		} else if (vm.has(kTubes)) {
			vm.say(28, 4);
		} else if (vm.has(kTube)) {
			vm.say(28, 2);
			vm.reach(4, 3);
			vm.queueTake(kTube);
			vm.receive(kTubes, 28, 3);
		} else {
			if (!vm.flag(kSawBox))
				vm.say(27);
			vm.say(28);
			vm.reach(4, 3);
			vm.setFlag(kSawBox);
			vm.receive(kTube, 28, 1);
		}
		break;
	case 329:
		if (!vm.has(kMarker)) {
			vm.say(29);
			break;
		}
		vm.say(29, 1);
		vm.say(16);
		vm.approach(455, 448, 6);
		vm.say(29, 2);
		vm.reply(29, 3);
		vm.say(29, 4);
		vm.reply(50, 10, 47);
		vm.animate(25, 0, 0);
		vm.reply(50, 20);
		vm.animate(25, 0, 13, true);
		vm.reply(50, 21);
		vm.animate(25, 0, 0);
		vm.reply(50, 24);
		vm.animate(25, 0, 13, true);
		vm.reply(50, 25);
		vm.animate(25, 0, 0);
		vm.reply(29, 6);
		vm.reply(29, 7);
		vm.reply(29, 8, 47);
		vm.animate(25, 25, 39);
		vm.reply(29, 9, 47);
		vm.animate(21, 171, 178);
		vm.reply(29, 10);
		vm.animate(21, 189, 214);
		vm.effect(150);
		vm.reply(29, 11);
		vm.say(29, 12);
		vm.effect(151);
		vm.reply(29, 13);
		vm.animate(25, 50, 65);
		vm.queueTake(kSketchPad);
		vm.changeFlag(kGotArticle);
		vm.receive(kArticle, 29, 15);
		vm.setPosition(762, 542, 4);
		vm.checkDive(kArticle);
		break;
	case 330: vm.sayGlobal(vm.flag(kJugContents) ? 2 : 300); break;
	case 331: vm.sayGlobal(304, vm.flag(kJugContents) != 0); break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene4080 = {
	kSeaLock, 1884, 600, 47, {0, 0, 860, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterSeaLock(uint entry) {
	if (entry == 4080) {
		_position = Common::Point(382, 182);
		_facing = 3;
		approach(532, 282, 3);
		if (!flag(kMetDean)) {
			approach(455, 448, 6);
			say(0);
			reply(0, 1);
			for (uint i = 0; i <= 3; ++i) {
				say(80, i);
				reply(90, i);
			}
			setFlag(kMetDean);
			converse();
		}
		return;
	}

	_position = Common::Point(1460, 494);
	_facing = 1;
	if (entry == 4081) {
		reply(60, 0, 30);
		reply(60, 1, 47);
		animate(45, 0, 45);
		animate(45, 46, 91, true);
		reply(60, 2);
		setPosition(512, 494, 1);
		reply(60, 3);
		say(60, 4);
		reply(60, 5);
		setPosition(1460, 494, 1);
		animate(43, 0, 72, true);
		reply(60, 6, 30);
		animate(43, 73, 201, true);
		reply(60, 7);
		queueTake(kHelmet);
		queueTake(kArticle);
		setFlag(kMagnetRequest);
	} else {
		static const byte firstFrame[] = {35, 55, 65, 45};
		animate(43, firstFrame[entry - 4082], 201);
	}
	switch (entry) {
	case 4081: goTo(4161); break;
	case 4082: goTo(4162); break;
	case 4083: goTo(has(kBroomPiece) ? 4164 : 4163); break;
	case 4084:
		if (!flag(kNeedMagnets)) {
			setFlag(kBlockedDoor, 0);
			setFlag(kHatchesOpen, 0);
		}
		goTo(flag(kNeedMagnets) ? 4166 : 4165);
		break;
	case 4085: goTo(4167); break;
	}
}

void RunawayEngine::talkToDean(const Topic &topic) {
	switch (topic.question) {
	case 17:
		reply(90, 18);
		reply(90, 19);
		setFlag(kAskedGrassick);
		break;
	case 20:
		reply(70, 20, kCamilleColor);
		reply(90, 21);
		break;
	case 23: setFlag(kAskedArticle); break;
	case 40: case 42: case 43: case 44: say(80, 41); break;
	case 51: setFlag(kAskedLunch); break;
	case 29:
		if (flag(kAskedLunch) && !flag(kAskedAdventure)) {
			approach(838, 505, 4);
			say(80, 35);
			setFlag(kAskedAdventure);
		}
		break;
	}
}

void RunawayEngine::drawSeaLock() {
	drawGraphic(28, _roomTime / 100);
	drawGraphic(13, _roomTime / 100);
	drawGraphic(15, _roomTime / 100);
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (_entry != 4080) {
		// The left capsule stays at frame 35 until both doors start closing.
		const uint capsule = anim == 43 ? frame : 0;
		drawGraphic(10, capsule > 72);
		drawGraphic(11, capsule > 72);
		drawGraphic(41, MAX(35U, capsule));
		if (anim == 45)
			drawGraphic(45, frame);
		else
			drawGraphic(43, capsule);
		if (_entry == 4081) {
			drawGraphic(39, 7);
			drawGraphic(37, _npcSpeaking && _speechColor == 46 ? mouth : 0);
			drawGraphic(23);
		}
	} else {
		if (!flag(kGotArticle)) {
			const uint dean = anim == 21 ? frame : anim == 25 && frame >= 50 ? 214 : 0;
			drawGraphic(21, dean);
			drawGraphic(19, dean + (_npcSpeaking && _speechColor == 46 && dean != 214 ? mouth : 0));
			drawGraphic(23, _npcSpeaking && _speechColor == kCamilleColor ? 30 + mouth : 0);
		}
		if (anim == 21)
			drawGraphic(25, 39 + (_npcSpeaking ? 0 : mouth));
		else
			drawActor();
	}
	if (_position.x < 435 && _position.y < 268)
		drawGraphic(6);
	if (_position.x < 690 && _position.y < 323)
		drawGraphic(7);
	drawGraphic(8, 0, -_camera.x);
	drawGraphic(4, 0, 900 - _camera.x);
	drawGraphic(5, 0, -_camera.x / 4);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
