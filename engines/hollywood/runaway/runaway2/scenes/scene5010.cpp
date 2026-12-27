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
	{"CABINET", {803, 353}, {780, 336}, 313, 314, 0, 1, 1, 2, "OPEN THE CABINET"},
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
	{0, 1, 350, "THROW # ONTO THE BALCONY"},
	{kPaperweight, 2, 351, "HIT THE SHIELD WITH #"},
	{kBoard, 2, 351, "HIT THE SHIELD WITH #"},
	{kDemonDog, 10, 359, "PUT DEMON DOG INTO THE JAPANESE ARMOR"},
	{kDragonTongue, 11, 338, "TIE THE SEVEN-TAILED DRAGON'S TONGUE TO THE BARS ON THE DOOR"},
	{kSeeds, 12, 358, "CUT # WITH @"},
	{kCertificate, 12, 358, "CUT # WITH @"},
	{kBoard, 12, 358, "CUT # WITH @"},
	{kDragonTongue, 12, 358, "CUT # WITH @"},
	{kVoucher, 12, 358, "CUT # WITH @"},
	{kSeeds, 14, 358, "CUT # WITH @"},
	{kCertificate, 14, 358, "CUT # WITH @"},
	{kBoard, 14, 358, "CUT # WITH @"},
	{kDragonTongue, 14, 358, "CUT # WITH @"},
	{kVoucher, 14, 358, "CUT # WITH @"},
	{kGrog, 15, 357, "GIVE THE BOTTLE TO CAMILLE"},
	{kSeeds, 15, 352, "GIVE SUNFLOWER SEEDS TO CAMILLE"},
	{kLetterOpener, 15, 340, "THROW LETTER-OPENER TO @"},
	{kBoard, 15, 369, "POKE @"},
	{kIdol, 15, 360, "GIVE # TO @"},
	{kDemonDog, 15, 354, "GIVE CAMILLE A LOVELY LITTLE PET"},
	{kVoucher, 15, 360, "GIVE # TO @"},
	{kFunnel, 15, 353, "PLACE FUNNEL ON CAMILLE"},
	{kSoap, 15, 356, "GIVE BODY-CLEANER TO CAMILLE"},
	{kSeeds, 17, 339, "GIVE SUNFLOWER SEEDS TO THE PARROT"},
	{kLetterOpener, 17, 355, "STAB @"},
	{kBoard, 17, 369, "POKE @"},
	{kIdol, 17, 360, "GIVE # TO @"},
	{kVoucher, 17, 360, "GIVE # TO @"},
	{kLetterOpener, 18, 337, "REMOVE @ WITH #"},
	{kNail, 19, 341, "FORCE SHACKLES OPEN WITH THE NAIL"},
	{kPaperweight, 19, 348, "SMASH SHACKLES BY HITTING WITH THE PAPERWEIGHT"},
	{kLetterOpener, 19, 349, "FORCE SHACKLES OPEN WITH THE LETTER-OPENER"},
	{kPaperweight, 20, 345, "LAUNCH THE PAPERWEIGHT LIKE A PROJECTILE USING THE SHOOTING DEVICE OF DRACONIC INSPIRATION"},
	{kSeeds, 21, 358, "CUT # WITH @"},
	{kCertificate, 21, 358, "CUT # WITH @"},
	{kBoard, 21, 358, "CUT # WITH @"},
	{kDragonTongue, 21, 358, "CUT # WITH @"},
	{kVoucher, 21, 358, "CUT # WITH @"},
	{kDemonDog, 22, 367, "PUT DEMON DOG INTO THE MING\xc2\xa9 SPITTOON"},
	{0, 22, 366, "THROW # INTO THE @"}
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
	{343, 43}, {344, 44}, {351, 51}, {352, 52},
	{353, 53}, {354, 54}, {355, 55}, {356, 57}, {359, 59}, {360, 60}, {369, 55}
};

void feedParrot(RunawayEngine &vm) {
	const bool five = vm.flag(kFiveSeeds);
	vm.say(39, five ? 5 : 0);
	vm.approach(436, 431, 7);
	vm.animate(23, 0, 16);
	for (uint i = 0; i < (five ? 5 : 3); ++i) {
		if (!i) vm.say(39, 1);
		vm.animate(23, 27, 42);
		vm.animate(12, 165, 224);
		vm.animate(23, 16, 16);
		if (!i) vm.say(39, 2);
		vm.reply(95, 20 + i);
		vm.reply(95, 30);
	}
	vm.say(39, five ? 6 : 3);
	if (!five)
		vm.reply(95, vm.randomVariant(17));
	vm.animate(23, 16, 1);
	vm.setPosition(436, 431, 4);
	vm.say(39, five ? 7 : 4);
	vm.queueTake(kSeeds);
	vm.changeFlag(kFedParrot, five ? 5 : 3);
}

bool cabinAction(RunawayEngine &vm, uint action) {
	const bool free = vm.flag(kFree);
	if (!free) {
		switch (action) {
		case 302: vm.say(42, 2); return true;
		case 306: vm.say(42, 2 + vm.randomVariant(2)); return true;
		case 308: vm.say(42, 2 * vm.randomVariant(2)); return true;
		case 322: vm.say(42, 1 + vm.randomVariant(2)); return true;
		case 362: case 363: {
			const uint remark = vm.randomVariant(vm.restoredContentEnabled() ? 5 : 3);
			if (remark < 3) {
				vm.say(42, remark);
			} else if (remark == 3) {
				vm.say(63);
				vm.say(63, 1);
			} else {
				vm.say(63, 2);
			}
			return true;
		}
		case 304: case 316: case 318: case 320: case 324: case 326: case 328:
			vm.say(42, vm.randomVariant(4));
			return true;
		}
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
	case 307: case 309: case 311:
		vm.say(action - 300);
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
		vm.reach(5, 3);
		vm.changeFlag(kTookGrog);
		vm.receive(kGrog, 8, 1, 1);
		break;
	case 313:
		if (!vm.flag(kDrawersOpen)) {
			vm.say(13, vm.flag(kOpenedDrawers) ? vm.randomVariant(2) : 0);
		} else if (vm.flag(kNeedCertificate) && !vm.flag(kTookCertificate)) {
			vm.say(13, 4);
			vm.approach(803, 353, 7);
			vm.animate(33, 0, 34);
			vm.receive(kCertificate, 13, 5, 2);
			vm.animate(33, 35, 53);
			vm.changeFlag(kTookCertificate);
		} else if (vm.flag(kTookCertificate)) {
			vm.say(13, 6);
		} else {
			vm.say(13, vm.flag(kReadPapers) ? 2 + vm.randomVariant(2) : 2);
			vm.setFlag(kReadPapers);
		}
		break;
	case 314:
		if (vm.flag(kDrawersOpen)) {
			vm.animate(34, 51, 110);
			vm.changeFlag(kDrawersOpen, 0);
		} else {
			if (!vm.flag(kOpenedDrawers) && !vm.flag(kPassedTests))
				vm.say(14);
			vm.animate(34, 0, 50);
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
		vm.say(16, vm.pirateActions().chess < 2 ? 0 : vm.pirateActions().chess - 1);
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
		if (!free || !vm.flag(kMetGuard) || vm.flag(kGuardGone)) {
			vm.say(21, !free ? 0 : vm.flag(kGuardGone) ? 3 : 1);
		} else {
			vm.say(21, vm.flag(kSawGuard) ? 1 + vm.randomVariant(2) : 2);
			vm.setFlag(kSawGuard);
		}
		break;
	case 322:
		if (vm.flag(kLoadedDragon)) {
			vm.say(vm.restoredContentEnabled() && !vm.flag(kGuardGone) && vm.randomVariant(2) ? 22 : 21, 2);
			break;
		}
		if (!vm.flag(kDoorOpen)) {
			if (!vm.flag(kMetGuard) && !vm.flag(kGuardGone)) {
				vm.say(22);
			} else if (vm.flag(kGuardGone) && !vm.flag(kLeftCabinAfterGuard)) {
				vm.say(22, 1);
			}
			vm.approach(1049, 338, 1);
			vm.animate(18, 0, 27);
			vm.changeFlag(kDoorOpen);
		}
		if (vm.flag(kGuardGone))
			vm.setFlag(kLeftCabinAfterGuard);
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
		vm.say(29, vm.flag(kMetCamille) ? 1 + vm.pirateActions().camille : 0);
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
			vm.animate(26, 0, 22);
			vm.changeFlag(kFlask, 2);
			vm.receive(kDragonTongue, 32, 1, 1);
			vm.animate(26, 12, 1);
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
		vm.say(42, vm.randomVariant(4));
		break;
	case 337:
		if (!vm.flag(kSawShackles))
			vm.sayGlobal(32, vm.randomVariant(2));
		else if (!vm.flag(kFoundNail)) {
			vm.say(37);
			vm.say(35, 1);
			vm.setFlag(kFoundNail);
		} else {
			vm.say(42, vm.randomVariant(4));
		}
		break;
	case 338:
		if (vm.flag(kGuardGone) || vm.flag(kLoadedDragon)) {
			vm.sayGlobal(29);
			break;
		}
		vm.say(38);
		vm.approach(1049, 338, 1);
		vm.animate(21, 0, 56);
		vm.changeFlag(kLoadedDragon);
		vm.queueTake(kDragonTongue);
		if (vm.restoredContentEnabled() && vm.flag(kMetGuard)) {
			vm.approach(1049, 338, 4);
			vm.say(38, 1);
		}
		break;
	case 339:
		feedParrot(vm);
		break;
	case 340:
		if (!vm.flag(kMetCamille)) {
			if (vm.flag(kOfferedOpener) && vm.randomVariant(2))
				vm.sayGlobal(32, vm.randomVariant(2));
			else
				vm.say(40);
			vm.setFlag(kOfferedOpener);
		} else if (!vm.flag(kFoundNail)) {
			switch (vm.flag(kWarnedCamille) ? vm.randomVariant(3) : 0) {
			case 0: vm.say(40, 1); break;
			case 1: vm.sayGlobal(24); break;
			case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
			}
			vm.setFlag(kWarnedCamille);
		} else if (!vm.flag(kRemovedNail)) {
			vm.say(40, 2);
			vm.reply(40, 3);
			vm.say(40, 4);
			vm.reply(40, 5);
			vm.say(40, 6);
			// The two actors overlap as Brian hands Camille the letter opener.
			vm.animate(28, 253, 283);
			vm.animate(30, 147, 184);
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
		vm.animate(22, 0, 61);
		vm.queueTake(kPaperweight);
		vm.movie(70);
		vm.animate(22, 65, 75);
		vm.say(45, 1);
		vm.animate(22, 86, 117);
		vm.receive(kDragonTongue, 45, 2, 1);
		vm.animate(22, 118, 126);
		vm.changeFlag(kLoadedDragon, 0);
		vm.changeFlag(kGuardGone);
		vm.changeFlag(kWeightInPassage);
		break;
	case 346:
		if (free) {
			vm.say(46, 3 + vm.randomVariant(2));
		} else {
			vm.say(46);
			vm.background(31);
			vm.say(46, vm.flag(kSawShackles) ? 1 + vm.randomVariant(2) : 1);
			vm.background(0);
			vm.setFlag(kSawShackles);
		}
		break;
	case 347:
		if (free)
			vm.say(47, 1 + vm.pirateActions().shackles);
		else if (vm.randomVariant(2))
			vm.sayGlobal(6, vm.randomVariant(2));
		else
			vm.say(47);
		break;
	case 348:
		if (free && vm.randomVariant(2))
			vm.sayGlobal(14, vm.randomVariant(3));
		else
			vm.say(48, free);
		break;
	case 349:
		if (free) {
			vm.sayGlobal(vm.randomVariant(2) ? 4 : 2);
		} else {
			if (vm.flag(kTriedShackles) && vm.randomVariant(2))
				vm.sayGlobal(5);
			else
				vm.say(49);
			vm.setFlag(kTriedShackles);
		}
		break;
	case 350: vm.sayGlobal(17, vm.randomVariant(2)); break;
	case 357: vm.sayGlobal(24); break;
	case 358: vm.sayGlobal(22, vm.randomVariant(2)); break;
	case 361:
		if (!vm.flag(kSawSword))
			vm.say(61);
		vm.say(61, vm.flag(kSawSword) ? 1 + vm.randomVariant(2) : 1);
		vm.setFlag(kSawSword);
		break;
	case 362: case 363:
		if (!vm.flag(kTriedSword)) {
			vm.say(24);
			vm.setFlag(kTriedSword);
		} else {
			vm.say(62, vm.flag(kSawSword) ? vm.randomVariant(2) : 1);
		}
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
		vm.animate(24, 0, 76);
		vm.say(65, vm.flag(kSpat) ? 5 : 1);
		vm.setFlag(kSpat);
		break;
	case 366:
		if (vm.flag(kSawVase) && vm.randomVariant(2))
			vm.say(66);
		else
			vm.sayGlobal(17, vm.randomVariant(2));
		break;
	case 367:
		if (vm.flag(kSawVase))
			vm.say(66, 1);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 368:
		vm.approach(1049, 338, 1);
		vm.animate(18, 29, 55);
		vm.changeFlag(kDoorOpen, 0);
		break;
	default:
		return false;
	}
	return true;
}

bool performAction(RunawayEngine &vm, uint action) {
	if (vm.flag(kFree))
		return cabinAction(vm, action);

	// While shackled, Brian has three turns, each ending in a set of talking frames.
	uint first = 0, pose = 0;
	switch (action) {
	case 307: case 308: case 309: case 310: case 311: case 312: case 327: case 328:
		first = 86;
		pose = 91;
		break;
	case 319: case 320: case 321: case 322: case 323: case 324:
		first = 103;
		pose = 108;
		break;
	case 317: case 318: case 325: case 326: case 329: case 330:
	case 335: case 336: case 337: case 340:
		first = 121;
		pose = 124;
		break;
	}
	if (pose)
		vm.animate(28, first, pose);
	const bool handled = cabinAction(vm, action);
	// The conversation and the handoff have their own return animations.
	const bool handoff = action == 340 && vm.flag(kMetCamille) && vm.flag(kFoundNail) && !vm.flag(kRemovedNail);
	if (pose && action != 330 && !handoff)
		vm.animate(28, pose, first);
	return handled;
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
		animate(29, 0, 0, true);
		fadeRoom(500, true);
		reply(0, 15, kCaptainColor);
		delay(4000);
		for (uint i = 16; i <= 22; i += 2) {
			reply(0, i, kCaptainColor);
			say(0, i + 1);
		}
		animate(11, 43, 33);
		animate(11, 22, 22);
		reply(0, 28, kGuardColor);
		reply(0, 29, kCaptainColor);
		reply(0, 30, kCaptainColor);
		say(0, 31);
		animate(29, 11, 55);
		animate(29, 56, 76, true);
		reply(0, 32, kCaptainColor);
		reply(0, 33, kGuardColor);
		animate(11, 0, 22);
		animate(11, 32, 43);
		say(0, 34);
		animate(11, 43, 33);
		animate(11, 22, 22);
		reply(0, 35, kGuardColor);
		animate(11, 32, 43);
		reply(0, 36, kGuardColor);
		animate(28, 108, 103);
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
			animate(11, 0, 22);
			const uint warning = randomVariant(3);
			reply(0, !flag(kGuardReply) ? 42 : warning == 0 ? 35 : 39 + warning, kGuardColor);
			animate(11, 32, 43);
		} else {
			_position = Common::Point(1172, 299);
			_facing = 5;
			approach(1049, 338, 5);
		}
		break;
	case 5013:
		_npcFrame = 129;
		animate(28, 124, 124);
		reply(40, 7);
		say(40, 8);
		animate(28, 124, 121);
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
		animate(32, 11, 1);
		setPosition(1150, 393, 3);
		if (_restoredContent)
			say(18, 1 + randomVariant(flag(kAskedBeacon) ? 3 : 2));
		break;
	}
}

void RunawayEngine::advanceCabin() {
	if (_entry == 5014) {
		if (_walk.active() && (_npcFrame < 17 || (_position.x < 336 && _npcFrame < 34)))
			++_npcFrame;
		return;
	}

	if (_animation == 12) {
		_parrotFrame = 0;
	} else if (!_parrotFrame || _parrotFrame == 62 || _parrotFrame == 88 || _parrotFrame == 140 || _parrotFrame == 165) {
		static const byte starts[] = {1, 64, 89, 141, 141, 141};
		_parrotFrame = starts[randomVariant(ARRAYSIZE(starts))];
	} else {
		++_parrotFrame;
	}

	const bool free = flag(kFree);
	if (!free) {
		if (_animation == 29 && _animationFrame >= 65)
			_seatedFrame = 65;
		if (_seatedFrame >= 65 && _seatedFrame < 75 && _animation == 11)
			++_seatedFrame;
		// Brian turns to the guard as he opens the door again.
		if (_heldAnimation == 11 && _heldFrame == 22 && _seatedFrame == 75)
			_seatedFrame = 103;
		else if ((_animation == 11 || _heldAnimation == 11) && _seatedFrame >= 103)
			_seatedFrame = MIN<uint>(108, _seatedFrame + 1);
		else if (_animation == 28 || (_seatedFrame >= 75 && (_animation || _speechIndex >= 0 || _dialogue || !_commands.empty()))) {
			_seatedFrame = 75;
			_npcHold = 0;
		} else if (_seatedFrame == 75) {
			if (!_npcHold)
				_npcHold = 50 + randomVariant(84);
			if (!--_npcHold)
				_seatedFrame = randomVariant(2) ? 136 : 206;
		} else if (_seatedFrame == 204 || _seatedFrame == 237) {
			_seatedFrame = 75;
		} else if (_seatedFrame > 75) {
			++_seatedFrame;
		}
	}

	// Camille has separate writing and turning sequences before and after the escape.
	const uint turn = free ? 106 : 111;
	const uint pose = free ? 113 : 129;
	if (_npcTalking) {
		if (_npcFrame < turn)
			_npcFrame = turn;
		else if (_npcFrame < pose)
			++_npcFrame;
	} else if (_npcFrame >= turn) {
		_npcFrame = _npcFrame == turn ? 0 : _npcFrame - 1;
	} else if (free) {
		if (!_npcFrame) {
			if (!randomVariant(40))
				_npcFrame = randomVariant(2) ? 1 : 90;
		} else if (_npcFrame == 88 || _npcFrame == 104) {
			_npcFrame = 0;
		} else {
			++_npcFrame;
		}
	} else if (_npcFrame == 50 && randomVariant(2)) {
		_npcFrame = 1;
	} else if (_npcFrame == 57) {
		if (!randomVariant(25))
			_npcFrame = randomVariant(2) ? 63 : 71;
		else if (!randomVariant(25))
			_npcFrame = 58;
	} else if (_npcFrame == 62) {
		_npcFrame = 57;
	} else if (_npcFrame == 66 || _npcFrame == 109) {
		_npcFrame = 1;
	} else {
		++_npcFrame;
	}
	_npcBlink = !_npcBlink && _npcFrame == pose && !randomVariant(25);
	_otherNpcBlink = !_otherNpcBlink && _heldAnimation == 11 && _heldFrame == 22 && !randomVariant(25);
}

void RunawayEngine::drawCabin() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const bool free = flag(kFree);
	const bool talking = _speechIndex >= 0;
	const byte mouth = talking ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	const byte brian = _npcSpeaking ? 0 : mouth;
	if (flag(kTookWeight)) drawGraphic(13);
	if (flag(kTookOpener)) drawGraphic(14);
	if (flag(kTookGrog)) drawGraphic(15);
	if (flag(kFlask) == 2) drawGraphic(16);
	drawGraphic(12, anim == 12 ? frame : _parrotFrame);
	if (anim != 34) {
		drawGraphic(4, anim == 33 ? frame : 0);
		drawGraphic(5, flag(kDrawersOpen) ? 1 : 0);
	}
	const bool behindDoor = free && _position.y < 336 && !anim;
	if (!free) {
		uint pose = _seatedFrame;
		if (anim == 29)
			pose = MIN<uint>(65, frame);
		else if (anim == 28)
			pose = frame;
		else if (anim != 30 && (_npcTalking || _dialogue))
			pose = 124;
		if (pose == 0 || pose == 75 || pose == 91 || pose == 108 || pose == 124)
			pose += brian;
		drawGraphic(28, pose);
		if (!talking && _seatedFrame == 75 && !anim && !_dialogue && _roomTime / 80 % 45 == 44)
			drawGraphic(28, 84);
		if (anim == 29 || (anim == 11 && !_seatedFrame))
			drawGraphic(29, anim == 29 && frame ? frame : _speechColor == kCaptainColor ? mouth : 0);
	} else if (behindDoor) {
		drawActor();
	}
	if (anim == 11 && frame == 22)
		drawTalkingPose(11, 22, _speechColor == kGuardColor ? mouth : 0, _otherNpcBlink);
	else if (anim == 11)
		drawGraphic(11, frame);
	else if (anim == 29)
		drawGraphic(11, frame ? CLIP<int>(37 - (int)frame, 0, 22) : 43);
	else if (anim != 18)
		drawGraphic(11, flag(kDoorOpen) ? 0 : 43);
	if (flag(kLoadedDragon) && anim != 22) drawGraphic(20);
	if (behindDoor)
		drawGraphic(19);
	if (free && !behindDoor) {
		if (anim == 11)
			drawBrian();
		else if (anim == 45 && !frame)
			drawGraphic(45, brian);
		else if (anim == 12 || (anim == 23 && frame == 16))
			drawGraphic(23, 16 + brian);
		else if (anim == 22 && frame == 75)
			drawGraphic(22, 75 + brian);
		else
			drawActor();
	}
	drawGraphic(17, flag(kGlobeAngle));
	const uint camille = _speechColor == kCamilleColor ? mouth : 0;
	if (_entry == 5014)
		drawGraphic(44, anim == 45 ? (frame ? frame : camille) : _npcFrame);
	else if (anim == 30)
		drawGraphic(30, frame);
	else if (anim == 28 && frame >= 253)
		drawGraphic(30, frame < 277 ? 129 : 140 + frame - 277);
	else
		drawTalkingPose(free ? 35 : 30, _npcFrame, camille, _npcBlink);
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
			for (const Topic &choice : _topics) {
				if (choice.page == 20 && choice.available)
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
	else if (!flag(kFree))
		animate(28, 124, 121);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
