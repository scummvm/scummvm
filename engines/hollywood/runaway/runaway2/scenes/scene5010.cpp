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

#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {120, 500}, {0, 500}, 301, 302, 0, 0, 4, 4, "GO OUTSIDE"},
	{"SHIELD", {}, {204, 446}, 303, 304, 0, 0, 1, 2, "USE #"},
	{"CHAIR", {}, {370, 402}, 305, 306, 0, 0, 1, 2, "SIT DOWN ROYAL HINDQUARTERS"},
	{"BOTTLE", {593, 409}, {550, 350}, 307, 308, 0, 0, 1, 2, "TAKE #"},
	{"PAPERWEIGHT", {}, {608, 355}, 309, 310, 0, 0, 1, 2, "TAKE #"},
	{"DAGGER", {}, {670, 345}, 311, 312, 0, 0, 1, 2, "TAKE #"},
	{"CABINET", {803, 353}, {780, 336}, 313, 314, 0, 1, 1, 2, "OPEN #"},
	{"CHESS BOARD TABLE", {}, {720, 466}, 315, 316, 0, 0, 1, 2, "PLAY CHESS"},
	{"GLOBE", {1150, 393}, {1180, 406}, 317, 318, 0, 1, 1, 2, "SPIN GLOBE"},
	{"JAPANESE ARMOR", {}, {1002, 326}, 319, 320, 0, 0, 1, 2, "PUT ON THE JAPANESE ARMOR"},
	{"PASSAGEWAY", {1049, 338}, {1101, 321}, 321, 322, 0, 0, 1, 4, "GO INTO PASSAGEWAY"},
	{"SWORDS OF THE RISING SUN", {}, {1188, 342}, 323, 324, -1, 0, 1, 2, "USE #"},
	{"MAPS", {1351, 395}, {1383, 370}, 325, 326, 1, 0, 1, 2, "USE #"},
	{"ETHNICALLY INSPIRED SWORDS", {}, {482, 379}, 327, 328, 0, 0, 1, 2, "USE #"},
	{"WRITING GIRL", {847, 394}, {1187, 510}, 329, 330, 0, 1, 1, 3, nullptr},
	{"GLASS FLASK", {951, 340}, {919, 330}, 331, 332, 1, 1, 1, 2, "TAKE #"},
	{"PARROT", {436, 431}, {384, 403}, 333, 334, 0, 1, 1, 3, nullptr},
	{"NAIL", {}, {989, 599}, 335, 336, 0, 0, 1, 2, "TAKE #"},
	{"SHACKLES", {}, {838, 329}, 346, 347, 0, 0, 1, 2, "FORCE THE SHACKLES"},
	{"SHOOTING DEVICE OF DRACONIC INSPIRATION", {1049, 338}, {1101, 321}, 343, 344, 0, 0, 1, 2, "LOAD SHOOTING DEVICE INSPIRED BY DRAGON"},
	{"SWORD", {}, {303, 415}, 361, 362, 0, 0, 1, 2, "TAKE #"},
	{"VASE", {951, 340}, {919, 330}, 364, 365, 0, 0, 1, 2, "SPIT INTO #"}
};

const ItemAction kItems[] = {
	{0, 1, 350, nullptr},
	{kPaperweight, 2, 351, nullptr},
	{kBoard, 2, 351, nullptr},
	{kDemonDog, 10, 359, nullptr},
	{kDragonTongue, 11, 338, "USE # WITH @"},
	{kSeeds, 12, 358, nullptr},
	{kCertificate, 12, 358, nullptr},
	{kBoard, 12, 358, nullptr},
	{kDragonTongue, 12, 358, nullptr},
	{kVoucher, 12, 358, nullptr},
	{kSeeds, 14, 358, nullptr},
	{kCertificate, 14, 358, nullptr},
	{kBoard, 14, 358, nullptr},
	{kDragonTongue, 14, 358, nullptr},
	{kVoucher, 14, 358, nullptr},
	{kGrog, 15, 357, nullptr},
	{kSeeds, 15, 352, nullptr},
	{kLetterOpener, 15, 340, "GIVE # TO @"},
	{kBoard, 15, 369, nullptr},
	{kIdol, 15, 360, nullptr},
	{kDemonDog, 15, 354, nullptr},
	{kVoucher, 15, 360, nullptr},
	{kFunnel, 15, 353, nullptr},
	{kSoap, 15, 356, nullptr},
	{kSeeds, 17, 339, "GIVE # TO @"},
	{kLetterOpener, 17, 355, nullptr},
	{kBoard, 17, 369, nullptr},
	{kIdol, 17, 360, nullptr},
	{kVoucher, 17, 360, nullptr},
	{kLetterOpener, 18, 337, "REMOVE @ WITH #"},
	{kNail, 19, 341, "OPEN @ WITH #"},
	{kPaperweight, 19, 348, nullptr},
	{kLetterOpener, 19, 349, nullptr},
	{kPaperweight, 20, 345, "SHOOT #"},
	{kSeeds, 21, 358, nullptr},
	{kCertificate, 21, 358, nullptr},
	{kBoard, 21, 358, nullptr},
	{kDragonTongue, 21, 358, nullptr},
	{kVoucher, 21, 358, nullptr},
	{kDemonDog, 22, 367, nullptr},
	{0, 22, 366, nullptr}
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, false, true},
	{0, 1, 11, 11, 11, false, true},
	{0, 2, 11, 12, 12, false, true},
	{0, 3, 12, 14, 14, true, true},
	{0, 4, 21, 15, 255, false, true},
	{0, 5, 13, 16, 16, false, true},
	{0, 6, 0, 18, 18, false, true},
	{0, 7, 0, 21, 21, false, true},
	{0, 8, 255, 22, 22, true, false},
	{10, 0, 10, 25, 25, true, true},
	{10, 1, 10, 26, 26, true, true},
	{10, 2, 10, 27, 27, true, true},
	{10, 3, 0, 29, 29, true, false},
	{11, 0, 11, 35, 35, true, true},
	{11, 1, 20, 36, 36, true, false},
	{12, 0, 12, 40, 40, true, true},
	{12, 1, 12, 41, 41, true, true},
	{12, 2, 12, 42, 42, true, true},
	{12, 3, 21, 43, 43, true, true},
	{12, 4, 0, 44, 45, true, false},
	{13, 0, 13, 50, 50, true, true},
	{13, 1, 13, 52, 52, true, true},
	{13, 2, 13, 53, 53, true, true},
	{13, 3, 13, 54, 54, true, true},
	{13, 4, 13, 55, 55, true, true},
	{13, 5, 0, 56, 255, true, false},
	{20, 0, 20, 60, 60, true, true},
	{20, 1, 20, 63, 63, true, true},
	{21, 0, 21, 70, 70, true, true},
	{21, 1, 21, 72, 72, false, true},
	{21, 2, 21, 73, 73, false, true},
	{21, 3, 21, 74, 74, false, true},
	{21, 4, 12, 75, 255, true, false},
	{30, 0, 30, 2, 0, false, true},
	{30, 1, 30, 3, 0, false, true},
	{30, 2, 30, 4, 0, false, true},
	{30, 3, 30, 5, 0, false, true},
	{30, 4, 30, 6, 0, true, true},
	{30, 5, 30, 7, 15, true, true},
	{30, 6, 30, 8, 10, true, true},
	{30, 7, 255, 9, 7, true, true}
};

const Response kResponses[] = {
	{307, 7}, {309, 9}, {311, 11}, {343, 43}, {344, 44}, {351, 51}, {352, 52},
	{353, 53}, {354, 54}, {355, 55}, {356, 57}, {359, 59}, {360, 60}, {369, 55}
};

void feedParrot(RunawayEngine &vm) {
	const bool five = vm.flag(kFiveSeeds);
	vm.say(39, five ? 5 : 0);
	vm.approach(436, 431, 7);
	vm.animate(23, 0, 15);
	for (uint i = 0; i < (five ? 5 : 3); ++i) {
		if (!i) vm.say(39, 1);
		vm.animate(23, 16, 29);
		if (!i) vm.say(39, 2);
		vm.reply(95, 20 + i);
		vm.reply(95, 30);
	}
	vm.say(39, five ? 6 : 3);
	if (!five)
		vm.reply(95, vm.randomVariant(17));
	vm.animate(23, 30, 43);
	vm.setPosition(436, 431, 4);
	vm.say(39, five ? 7 : 4);
	vm.queueTake(kSeeds);
	vm.changeFlag(kFedParrot, five ? 5 : 3);
}

bool performAction(RunawayEngine &vm, uint action) {
	const bool free = vm.flag(kFree);
	if (!free && (action == 302 || action == 304 || action == 306 || action == 308 ||
			action == 316 || action == 318 || action == 320 || action == 322 || action == 324 ||
			action == 326 || action == 328 || action == 336 || action == 362)) {
		vm.say(42, vm.randomVariant(3));
		return true;
	}
	switch (action) {
	case 301:
		vm.say(1, vm.flag(kSawBalcony));
		vm.setFlag(kSawBalcony);
		break;
	case 302:
		if (!vm.flag(kLeftCabin))
			vm.say(2);
		vm.setFlag(kLeftCabin);
		vm.approach(120, 500, 7);
		vm.goTo(5020);
		break;
	case 303: case 304: case 305: case 306: case 315: case 326: case 327:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 310: case 312:
		vm.say(action - 300);
		vm.animate(28, 241, 251);
		vm.changeFlag(action == 310 ? kTookWeight : kTookOpener);
		vm.receive(action == 310 ? kPaperweight : kLetterOpener, action - 300, 1);
		break;
	case 308:
		vm.say(8);
		vm.approach(593, 409, 7);
		vm.reach(5, 0);
		vm.changeFlag(kTookGrog);
		vm.receive(kGrog, 8, 1, 1);
		break;
	case 313:
		if (!vm.flag(kDrawersOpen)) {
			vm.say(13, vm.flag(kOpenedDrawers) ? 1 : 0);
		} else if (vm.flag(kNeedCertificate) && !vm.flag(kTookCertificate)) {
			vm.say(13, 4);
			vm.approach(803, 353, 7);
			vm.animate(33, 0, 9);
			vm.effect(132);
			vm.animate(33, 10, 34);
			vm.receive(kCertificate, 13, 5, 2);
			vm.animate(33, 35, 35);
			vm.effect(133);
			vm.animate(33, 36, 53);
			vm.changeFlag(kTookCertificate);
		} else if (vm.flag(kTookCertificate)) {
			vm.say(13, 6);
		} else {
			vm.say(13, vm.flag(kReadPapers) ? 3 : 2);
			vm.setFlag(kReadPapers);
		}
		break;
	case 314:
		if (vm.flag(kDrawersOpen)) {
			vm.animate(34, 51, 97);
			vm.effect(131);
			vm.animate(34, 98, 110);
			vm.changeFlag(kDrawersOpen, 0);
		} else {
			if (!vm.flag(kOpenedDrawers) && !vm.flag(kPassedTests))
				vm.say(14);
			vm.animate(34, 0, 14);
			vm.effect(130);
			vm.animate(34, 15, 50);
			vm.changeFlag(kDrawersOpen);
			vm.setPosition(803, 353, 7);
			if (!vm.flag(kOpenedDrawers) && !vm.flag(kPassedTests)) {
				vm.say(14, 1);
				vm.delay(2000);
				vm.say(14, 2);
			}
			vm.setFlag(kOpenedDrawers);
		}
		break;
	case 316:
		vm.say(16);
		vm.reply(16, 1);
		vm.say(16, 2);
		break;
	case 317:
		vm.say(17, vm.flag(kFedParrot) ? (vm.flag(kTriedGlobe) ? 3 : 2) : vm.randomVariant(2));
		break;
	case 318:
		if (!vm.flag(kTriedGlobe))
			vm.say(18);
		vm.setFlag(kTriedGlobe);
		vm.animate(32, 0, 11);
		vm.goTo(5070);
		break;
	case 319: case 320:
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 321:
		vm.say(21, !free ? 0 : vm.flag(kGuardGone) ? 3 : vm.flag(kMetGuard) ? 1 : 2);
		break;
	case 322:
		if (vm.flag(kLoadedDragon)) {
			vm.say(21, 2);
			break;
		}
		if (!vm.flag(kDoorOpen)) {
			if (!vm.flag(kMetGuard) && !vm.flag(kGuardGone))
				vm.say(22);
			vm.approach(1049, 338, 1);
			vm.animate(18, 0, 12);
			vm.effect(37);
			vm.animate(18, 13, 27);
			vm.changeFlag(kDoorOpen);
		}
		vm.approach(1172, 299, 1);
		vm.goTo(5032);
		break;
	case 323:
		if (free && vm.flag(kSawSwords) && !vm.flag(kLookedCloser)) {
			vm.approach(1134, 338, 1);
			vm.setFlag(kLookedCloser);
		}
		vm.say(23, vm.flag(kSawSwords) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kSawSwords);
		break;
	case 324: case 328:
		vm.say(24, vm.flag(kTriedSwords) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kTriedSwords);
		break;
	case 325:
		vm.say(25, free ? 1 + vm.flag(kSawMaps) : 0);
		if (free) vm.setFlag(kSawMaps);
		break;
	case 329:
		vm.say(29, vm.flag(kMetCamille) ? 1 + vm.randomVariant(3) : 0);
		break;
	case 330:
		if (!vm.flag(kMetCamille)) {
			vm.say(80);
			for (uint i = 1; i <= 3; ++i) {
				vm.say(80, i);
				vm.reply(90, i);
			}
			vm.setFlag(kMetCamille);
		} else {
			vm.say(80, 6);
			vm.reply(90, 6);
		}
		vm.converse();
		break;
	case 331:
		vm.say(31, vm.flag(kFlask));
		if (!vm.flag(kFlask))
			vm.setFlag(kFlask);
		break;
	case 332:
		if (vm.flag(kFlask) == 2) {
			vm.say(32, 2 + vm.randomVariant(2));
		} else {
			if (!vm.flag(kFlask))
				vm.say(31);
			vm.say(32);
			vm.animate(26, 0, 11);
			vm.changeFlag(kFlask, 2);
			vm.receive(kDragonTongue, 32, 1, 1);
			vm.animate(26, 12, 22);
		}
		break;
	case 333:
		vm.say(33, vm.randomVariant(3));
		break;
	case 334:
		if (!vm.flag(kMetParrot)) {
			vm.say(85);
			vm.reply(95);
			vm.setFlag(kMetParrot);
		}
		vm.say(85, 1);
		vm.converse(30);
		break;
	case 335:
		vm.say(35, vm.flag(kFoundNail));
		break;
	case 336:
		vm.say(42, vm.randomVariant(3));
		break;
	case 337:
		if (!vm.flag(kSawShackles))
			vm.sayGlobal(32, vm.randomVariant(2));
		else if (!vm.flag(kFoundNail)) {
			vm.say(37);
			vm.say(35, 1);
			vm.setFlag(kFoundNail);
		} else {
			vm.say(42, vm.randomVariant(3));
		}
		break;
	case 338:
		if (vm.flag(kGuardGone) || vm.flag(kLoadedDragon)) {
			vm.sayGlobal(29);
			break;
		}
		vm.say(38);
		vm.approach(1049, 338, 1);
		vm.animate(21, 0, 58);
		vm.changeFlag(kLoadedDragon);
		vm.queueTake(kDragonTongue);
		break;
	case 339:
		feedParrot(vm);
		break;
	case 340:
		if (!vm.flag(kMetCamille) || !vm.flag(kFoundNail)) {
			vm.say(40, vm.flag(kMetCamille));
		} else if (!vm.flag(kRemovedNail)) {
			vm.say(40, 2);
			vm.reply(40, 3);
			vm.say(40, 4);
			vm.reply(40, 5);
			vm.say(40, 6);
			vm.changeFlag(kRemovedNail);
			vm.goTo(5031);
		} else {
			vm.say(40, 20);
		}
		break;
	case 341:
		if (free)
			vm.sayGlobal(25);
		else if (!vm.has(kPaperweight))
			vm.say(41, vm.flag(kSawShackles));
		else {
			vm.say(41, 2);
			vm.changeFlag(kFree);
			vm.goTo(5034);
		}
		break;
	case 345:
		vm.approach(1049, 338, 1);
		vm.say(43);
		vm.say(45);
		vm.animate(22, 0, 48);
		vm.effect(128);
		vm.animate(22, 49, 57);
		vm.queueTake(kPaperweight);
		vm.movie(70);
		vm.animate(22, 58, 75);
		vm.say(45, 1);
		vm.animate(22, 76, 117);
		vm.receive(kDragonTongue, 45, 2, 1);
		vm.animate(22, 118, 127);
		vm.changeFlag(kLoadedDragon, 0);
		vm.changeFlag(kGuardGone);
		vm.changeFlag(kWeightInPassage);
		break;
	case 346:
		if (!free) vm.say(46);
		vm.say(46, free ? 4 : vm.flag(kSawShackles) ? 2 + vm.randomVariant(2) : 1);
		vm.setFlag(kSawShackles);
		break;
	case 347: case 348:
		vm.say(action - 300, free);
		break;
	case 349:
		if (!free) vm.say(49);
		else vm.sayGlobal(4);
		break;
	case 350: case 357: case 358:
		vm.sayGlobal(1, vm.randomVariant(3));
		break;
	case 361:
		if (!vm.flag(kSawSword))
			vm.say(61);
		vm.say(61, vm.flag(kSawSword) ? 2 : 1);
		vm.setFlag(kSawSword);
		break;
	case 362: case 363:
		vm.say(62, vm.flag(kSawSword) ? vm.randomVariant(2) : 1);
		break;
	case 364:
		vm.say(64, vm.flag(kSawVase) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kSawVase);
		break;
	case 365:
		if (!vm.flag(kSawVase)) vm.say(64);
		vm.setFlag(kSawVase);
		if (vm.flag(kSpat) && vm.randomVariant(2)) {
			vm.say(65, 2 + vm.randomVariant(2));
			break;
		}
		vm.say(65, vm.flag(kSpat) ? 4 : 0);
		vm.approach(951, 340, 7);
		vm.animate(24, 0, 77);
		vm.say(65, vm.flag(kSpat) ? 5 : 1);
		vm.setFlag(kSpat);
		break;
	case 366: case 367:
		if (vm.flag(kSawVase)) vm.say(66, action == 367);
		else vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 368:
		vm.approach(1049, 338, 1);
		vm.animate(18, 29, 44);
		vm.effect(38);
		vm.animate(18, 45, 55);
		vm.changeFlag(kDoorOpen, 0);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Hotspot kOpenCabinDoor = {"PASSAGEWAY", {1049, 338}, {1101, 321}, 368, 322, 0, 0, 2, 4, "GO INTO PASSAGEWAY"};

const Room kScene5010 = {
	kCabin, 1584, 600, 46, {0, 0, 560, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterCabin(uint entry) {
	_position = Common::Point(840, 395);
	_facing = 3;
	switch (entry) {
	case 5010:
		movie(27);
		animate(29, 0, 0);
		reply(0, 15, 33);
		delay(4000);
		for (uint i = 16; i <= 22; i += 2) {
			reply(0, i, 33);
			say(0, i + 1);
		}
		reply(0, 28, 34);
		reply(0, 29, 33);
		reply(0, 30, 33);
		say(0, 31);
		animate(29, 11, 55);
		animate(29, 56, 76, true);
		reply(0, 32, 33);
		reply(0, 33, 34);
		animate(11, 0, 22);
		animate(11, 32, 43);
		say(0, 34);
		animate(11, 43, 33);
		reply(0, 35, 34);
		animate(11, 32, 43);
		reply(0, 36, 34);
		break;
	case 5011:
		_position = Common::Point(120, 500);
		_facing = 2;
		approach(206, 499, 3);
		break;
	case 5012:
		if (!flag(kGuardGone)) {
			_position = Common::Point(1017, 350);
			_facing = 1;
			setFlag(kDoorOpen, 0);
			reply(0, flag(kGuardReply) ? 40 + randomVariant(2) : 42);
		} else {
			_position = Common::Point(1172, 299);
			_facing = 5;
			approach(1049, 338, 5);
		}
		break;
	case 5013:
		reply(40, 7);
		say(40, 8);
		break;
	case 5014:
		_position = Common::Point(455, 429);
		animate(45, 0, 0);
		say(41, 3);
		reply(41, 4);
		say(41, 5);
		animate(45, 10, 16);
		approach(120, 500, 7);
		goTo(5021);
		break;
	case 5015:
		_position = Common::Point(206, 499);
		say(41, 6);
		reply(41, 7);
		break;
	case 5016:
		_position = Common::Point(1150, 393);
		animate(32, 11, 0);
		say(18, 1 + randomVariant(3));
		break;
	}
}

void RunawayEngine::drawCabin() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint tick = _roomTime / 80;
	const bool talking = _speechIndex >= 0;
	const byte mouth = talking ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	if (flag(kTookWeight)) drawGraphic(13);
	if (flag(kTookOpener)) drawGraphic(14);
	if (flag(kTookGrog)) drawGraphic(15);
	if (flag(kFlask) == 2) drawGraphic(16);
	drawGraphic(12, tick % 226 < 50 ? tick % 226 : 1);
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (anim != 34) {
		drawGraphic(4, anim == 33 ? frame : 0);
		drawGraphic(5, flag(kDrawersOpen) ? 1 : 0);
	}
	const bool behindDoor = flag(kFree) && _position.y < 336 && !anim;
	if (behindDoor)
		drawActor();
	if (anim == 11)
		drawGraphic(11, frame);
	else if (anim == 29) {
		const bool ajar = frame || (talking && _audio.lineId(_speechIndex) >= 50100280);
		drawGraphic(11, ajar ? CLIP<int>(37 - (int)frame, 0, 22) : 43);
	} else if (anim != 18)
		drawGraphic(11, flag(kDoorOpen) ? 0 : 43);
	if (flag(kLoadedDragon) && anim != 22) drawGraphic(20);
	if (behindDoor)
		drawGraphic(19);
	if (!flag(kFree)) {
		if (anim == 29) {
			drawGraphic(29, frame ? frame : _speechColor == 33 ? mouth : 0);
			drawGraphic(28, frame ? MIN<uint>(65, frame) : _npcSpeaking ? 0 : mouth);
		} else if (anim == 28) {
			drawActor();
		} else {
			drawGraphic(28, 75 + (_npcSpeaking ? 0 : mouth));
			if (!talking && tick % 45 == 44)
				drawGraphic(28, 84);
		}
	} else if (!behindDoor) {
		if (anim == 45 && !frame)
			drawGraphic(45, !_npcSpeaking ? mouth : 0);
		else
			drawActor();
	}
	drawGraphic(17, flag(kGlobeAngle));
	const bool free = flag(kFree);
	const bool speaking = talking && _speechColor == 29;
	if (_entry == 5014) {
		const uint pose = anim == 45 ? (frame ? frame : speaking ? mouth : 0) : _position.x < 336 ? 34 : 17;
		drawGraphic(44, pose);
	} else if (speaking) {
		drawGraphic(free ? 35 : 30, (free ? 113 : 129) + mouth);
	} else {
		drawGraphic(free ? 35 : 30, tick % 90 < 60 ? tick % 30 : 1);
	}
	if (!flag(kRemovedNail))
		drawGraphic(10);
	if (free) {
		drawGraphic(6);
		drawGraphic(7);
	}
	drawGraphic(8, 0, -_camera.x / 2);
	drawGraphic(9, 0, ((free ? 340 : 448) - _camera.x) / 2);
}

void RunawayEngine::talkInCabin(const Topic &topic) {
	uint next = topic.next;
	if (_page == 30) {
		say(85, topic.question);
		const uint seeds = flag(kFedParrot);
		if (topic.question <= 4 && seeds) {
			reply(95, randomVariant(seeds + 1) ? 20 + randomVariant(seeds) : 30);
		} else if (topic.question <= 6 || (topic.question == 7 && seeds != 3)) {
			const uint answer = randomVariant(seeds ? 17 : 16);
			reply(95, !seeds && answer == 15 ? 16 : answer);
		} else {
			reply(95, topic.answer);
		}
		if (topic.question <= 4 && flag(kParrotPrompts) < 2)
			setFlag(kParrotPrompts, flag(kParrotPrompts) + 1);
		if (next == 255) {
			say(85, 10);
			reply(95, 16);
			say(85, 11);
		}
	} else {
		say(80, topic.question);
		if (topic.question == 18) {
			reply(90, !flag(kGuardGone) ? 18 : flag(kSignedCertificate) ? 20 : 19);
			setFlag(kAskedShip);
		} else if (topic.question == 70) {
			reply(90, flag(kAskedCrew) && randomVariant(5) >= 2 ? 71 : 70);
			setFlag(kAskedCrew);
		} else if (topic.answer != 255) {
			reply(90, topic.answer);
		}
		switch (topic.question) {
		case 11: setFlag(kAskedCamille); break;
		case 12: reply(90, 11); break;
		case 16: say(80, 17); break;
		case 27: say(80, 28); break;
		case 43:
			if (flag(kAskedBeacon))
				next = 12;
			setFlag(kAskedBeacon);
			break;
		case 50: say(80, 51); break;
		case 60: case 63:
			setFlag(kCamilleStory);
			next = 0;
			for (uint i = 0; i < _room->topicCount; ++i) {
				if (_room->topics[i].page == 20 && _available[i])
					next = 20;
			}
			if (!next)
				say(80, 65);
			if (topic.question == 63) {
				say(80, 61);
				reply(90, 61);
				say(80, 62);
				say(80, 64);
				reply(90, 64);
			}
			break;
		case 72: setFlag(kAskedParrot); break;
		}
	}
	_page = next;
	if (next != 255)
		converse(255);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
