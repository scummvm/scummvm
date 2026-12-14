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
	{"DUNGEON DOOR", {}, {216, 334}, 301, 302, 0, 0, 1, 4, "GO TO THE DUNGEON"},
	{"PASSAGEWAY", {1220, 600}, {1300, 440}, 303, 304, -1, 1, 4, 4, "RETURN TO THE PASSAGEWAY"},
	{"NOTICE BOARD", {742, 418}, {754, 394}, 305, 306, 1, 0, 1, 2, "TEAR OFF AN ADVERTISEMENT"},
	{"RAT", {}, {406, 385}, 307, 308, 0, 0, 1, 2, "TAKE #"},
	{"KEYS", {}, {526, 359}, 309, 310, 0, 0, 1, 2, "TAKE #"},
	{"SIGN", {}, {484, 366}, 311, 312, 0, 0, 1, 2, "TAKE #"},
	{"CABINET", {172, 345}, {103, 330}, 313, 314, 0, 0, 1, 2, "RUMMAGE THROUGH THE CABINET"},
	{"SIGN", {200, 358}, {55, 330}, 315, 316, 0, 0, 1, 2, "USE #"},
	{"HUSKY HOUND", {540, 393}, {484, 366}, 317, 318, 0, 1, 1, 3, nullptr}
};

const ItemAction kItems[] = {
	{kNail, 1, 332, nullptr},
	{kSoap, 7, 328, nullptr},
	{kGrog, 9, 324, "GIVE # TO @"},
	{kSeeds, 9, 331, nullptr},
	{kCertificate, 9, 322, "GIVE # TO @"},
	{kIdol, 9, 321, "GIVE # TO @"},
	{kDemonDog, 9, 323, "SHOW # TO @"},
	{kDragonTongue, 9, 330, nullptr},
	{kVoucher, 9, 330, nullptr},
	{kFunnel, 9, 325, nullptr},
	{kSoap, 9, 329, nullptr},
	{0, 9, 327, nullptr}
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, true, false},
	{0, 1, 10, 13, 10, true, false},
	{0, 2, 10, 14, 10, true, false},
	{0, 3, 10, 15, 10, true, false},
	{10, 0, 20, 20, 20, true, true},
	{10, 1, 20, 21, 20, false, true},
	{10, 2, 10, 22, 22, false, true},
	{10, 3, 30, 26, 26, false, true},
	{10, 4, 40, 28, 28, false, true},
	{10, 5, 21, 35, 35, true, true},
	{10, 6, 22, 36, 36, false, true},
	{10, 9, 255, 37, 37, true, false},
	{20, 0, 20, 45, 45, true, true},
	{20, 1, 20, 46, 46, true, true},
	{20, 2, 20, 49, 22, true, true},
	{20, 3, 30, 50, 50, false, true},
	{20, 4, 10, 52, 255, true, false},
	{21, 0, 21, 55, 55, true, true},
	{21, 1, 21, 56, 56, true, true},
	{21, 2, 21, 57, 57, true, true},
	{21, 3, 21, 58, 58, true, true},
	{21, 4, 21, 59, 59, true, true},
	{21, 5, 10, 60, 60, true, false},
	{22, 0, 22, 65, 65, true, false},
	{22, 1, 22, 67, 67, true, false},
	{22, 2, 22, 68, 68, true, false},
	{22, 3, 22, 69, 69, true, false},
	{22, 4, 22, 70, 70, true, false},
	{22, 5, 10, 71, 255, true, false},
	{30, 0, 30, 75, 75, true, true},
	{30, 1, 40, 76, 28, true, true},
	{30, 2, 41, 77, 77, true, true},
	{30, 3, 20, 78, 255, false, false},
	{30, 4, 10, 79, 255, false, false},
	{40, 0, 10, 100, 104, true, false},
	{40, 1, 10, 101, 104, true, false},
	{40, 2, 50, 105, 105, true, false},
	{40, 3, 10, 102, 104, true, false},
	{40, 4, 10, 103, 104, true, false},
	{40, 5, 10, 104, 104, true, false},
	{41, 0, 41, 85, 85, true, true},
	{41, 1, 41, 86, 86, true, true},
	{41, 2, 10, 87, 87, true, false},
	{50, 0, 10, 110, 114, true, false},
	{50, 1, 10, 111, 114, true, false},
	{50, 2, 10, 112, 114, true, false},
	{50, 3, 10, 113, 114, true, false},
	{50, 4, 60, 115, 115, true, false},
	{50, 5, 10, 114, 114, true, false},
	{60, 0, 10, 120, 124, true, false},
	{60, 1, 10, 121, 124, true, false},
	{60, 2, 10, 122, 124, true, false},
	{60, 3, 70, 125, 125, true, false},
	{60, 4, 10, 123, 124, true, false},
	{60, 5, 10, 124, 124, true, false},
	{70, 0, 80, 130, 135, true, false},
	{70, 1, 80, 131, 135, true, false},
	{70, 2, 80, 132, 135, true, false},
	{70, 3, 80, 133, 135, true, false},
	{70, 4, 80, 134, 135, true, false},
	{70, 5, 80, 135, 135, true, false},
	{80, 0, 10, 140, 143, true, false},
	{80, 1, 10, 141, 143, true, false},
	{80, 2, 10, 142, 143, true, false},
	{80, 3, 10, 143, 143, true, false}
};

void searchCabinet(RunawayEngine &vm) {
	if (!vm.flag(kSawCabinet))
		vm.say(15);
	vm.setFlag(kSawCabinet);
	const bool soap = vm.flag(kNeedSoap) && !vm.has(kSoap) && !vm.flag(kSoapyWater);
	if (vm.flag(kSearchedCabinet) && !soap) {
		vm.say(14, 9);
		return;
	}
	vm.say(14, vm.flag(kSearchedCabinet) ? 11 : 0);
	vm.approach(172, 345, 7);
	vm.animate(8, 0, 25);
	vm.effect(160);
	if (vm.flag(kSearchedCabinet)) {
		vm.say(14, 12);
	} else {
		vm.say(14, 1 + vm.randomVariant(4));
		if (soap)
			vm.say(14, 5);
	}
	vm.animate(8, 26, 48);
	if (soap) {
		vm.receive(kSoap, 14, 6);
		vm.effect(161);
		vm.say(14, 7);
	}
	vm.animate(8, 49, 74);
	vm.setFlag(kSearchedCabinet);
}

void requestGrog(RunawayEngine &vm) {
	vm.setFlag(kNeedCertificate);
	if (vm.flag(kSignedCertificate)) {
		if (vm.flag(kFullGrog)) {
			vm.say(24, 13);
			return;
		}
		vm.approach(540, 393, 7);
		vm.say(24, 8);
		vm.reply(24, 9);
		vm.animate(11, 1, 13);
		vm.effect(96);
		vm.animate(11, 14, 52);
		vm.reply(24, 10);
		vm.say(24, 11);
		vm.reply(24, 12);
		vm.changeFlag(kFullGrog);
	} else if (!vm.flag(kAskedGrog)) {
		vm.say(24);
		vm.reply(24, 2);
		vm.say(24, 4);
		vm.reply(24, 5);
		vm.say(24, 6);
		vm.reply(24, 7);
		vm.setFlag(kAskedGrog);
	} else {
		vm.say(24, vm.randomVariant(2));
		if (vm.flag(kAskedGrog) == 1) {
			vm.reply(24, 14);
			vm.say(24, 15);
			vm.reply(24, 16);
			vm.setFlag(kAskedGrog, 2);
		} else {
			vm.reply(24, 14 + vm.randomVariant(3));
		}
	}
}

void signCertificate(RunawayEngine &vm) {
	if (!vm.flag(kPassedTests)) {
		vm.say(22, vm.randomVariant(2));
	} else if (vm.flag(kSignedCertificate)) {
		vm.say(22, 30 + vm.randomVariant(2));
	} else {
		vm.approach(540, 393, 7);
		vm.say(22, 10);
		vm.queueTake(kCertificate);
		vm.animate(11, 53, 80);
		vm.reply(22, 11);
		vm.reply(22, 12);
		vm.say(22, 13);
		vm.say(22, 14);
		vm.say(22, 15);
		vm.say(22, 20);
		vm.say(22, 21);
		vm.say(22, 22);
		vm.say(22, 23);
		vm.reply(22, 24);
		vm.reply(22, 25);
		vm.reach(5, 0);
		vm.changeFlag(kSignedCertificate);
		vm.receive(kCertificate, 22, 26);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: case 307: case 309: case 326:
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302: vm.say(2, vm.randomVariant(4)); break;
	case 303: vm.say(3, vm.randomVariant(2)); break;
	case 304: vm.goTo(5035); break;
	case 305:
		vm.say(5, vm.flag(kSawNotice) ? 1 + vm.randomVariant(10) : 0);
		vm.setFlag(kSawNotice);
		break;
	case 306: vm.say(6, vm.randomVariant(4)); break;
	case 308: case 310: vm.say(action - 300, vm.randomVariant(3)); break;
	case 311:
		vm.say(11, vm.flag(kReadNotice) ? vm.randomVariant(4) : 0);
		vm.setFlag(kReadNotice);
		break;
	case 312: vm.say(12, vm.randomVariant(2)); break;
	case 313:
		vm.say(13, vm.flag(kSawCabinet) ? 1 + vm.randomVariant(2) : 0);
		if (!vm.flag(kSawCabinet)) {
			vm.approach(200, 358, 7);
			vm.say(15);
			vm.setFlag(kSawCabinet);
		}
		break;
	case 314: searchCabinet(vm); break;
	case 315: case 316:
		vm.say(15, vm.flag(kSawCabinet) ? vm.randomVariant(4) : 0);
		vm.setFlag(kSawCabinet);
		if (action == 316) vm.say(16);
		break;
	case 317:
		if (!vm.flag(kSawNotice)) {
			vm.say(17, 1);
			vm.say(17, 2);
			vm.setFlag(kSawNotice);
		} else {
			vm.say(17, vm.randomVariant(4));
		}
		break;
	case 318:
		vm.say(80, 16);
		vm.reply(90, 12 + vm.flag(kHoundGreeting));
		vm.converse(10);
		break;
	case 321:
		if (!vm.flag(kHeardRules)) {
			vm.say(21);
			break;
		}
		vm.approach(540, 393, 7);
		vm.say(21, 1);
		vm.queueTake(kIdol);
		vm.animate(11, 81, 94);
		vm.effect(92);
		vm.animate(11, 95, 104);
		vm.reply(21, 2);
		vm.setFlag(kGaveIdol);
		vm.checkPirateTests();
		break;
	case 322: signCertificate(vm); break;
	case 323:
		if (!vm.flag(kHeardRules)) vm.say(23);
		else if (!vm.flag(kCleanDog)) vm.say(23, 1);
		else if (vm.flag(kShowedDog)) vm.say(23, 5);
		else {
			vm.approach(540, 393, 7);
			vm.say(23, 2);
			vm.animate(11, 105, 142);
			vm.reply(23, 3);
			vm.reply(23, 4);
			vm.animate(11, 143, 161);
			vm.setFlag(kShowedDog);
			vm.checkPirateTests();
		}
		break;
	case 324: requestGrog(vm); break;
	case 325: case 327: case 328: case 329: case 330: case 331: case 332:
		vm.say(action - 300);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene5040 = {
	kOffice, 1236, 600, 15, {0, 0, 212, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterOffice() {
	_facing = 7;
	if (!flag(kMetHound)) {
		_position = Common::Point(689, 426);
		say(80, 1);
		reply(90, 1);
		approach(540, 393, 7);
		for (uint i = 2; i <= 4; ++i) {
			say(80, i);
			reply(90, i);
		}
		setFlag(kMetHound);
		converse();
	} else {
		_position = Common::Point(741, 418);
		approach(575, 415, 7);
	}
}

void RunawayEngine::checkPirateTests() {
	if (flag(kShowedDog) && flag(kGaveIdol) && flag(kPassedQuiz) && !flag(kPassedTests)) {
		setFlag(kPassedTests);
		say(33);
		reply(33, 1);
	}
}

// The boat carries two pirates out and one back. The slower passenger
// determines the duration of a crossing. Times are in tenths of a day.
static const byte kTravelTimes[] = {10, 50, 5, 25};
static const byte kPairs[][2] = {{3, 2}, {2, 0}, {1, 3}, {3, 0}, {2, 1}, {0, 1}};

void RunawayEngine::pirateCrossing(const Topic &topic) {
	const bool outbound = _page == 70;
	const bool firstPair = !_crossedPirates;
	if (outbound) {
		const byte *pair = kPairs[topic.slot];
		_crossedPirates |= (1 << pair[0]) | (1 << pair[1]);
		_crossingTime += MAX(kTravelTimes[pair[0]], kTravelTimes[pair[1]]);
	} else {
		_crossedPirates &= ~(1 << topic.slot);
		_crossingTime += kTravelTimes[topic.slot];
	}
	reply(91, 57 + _crossingTime / 5);
	if (_crossingTime >= 85) {
		reply(91, _crossingTime == 85 ? 47 : 44);
		_page = 10;
		_crossedPirates = _crossingTime = 0;
		for (uint i = 0; i < ARRAYSIZE(kPairs); ++i)
			enableQuestion(130 + i);
		enableQuestion(28);
	} else if (!outbound && _crossingTime == 75 && _crossedPirates == 10) {
		// With the two slow pirates at the port, the last pair can
		// reach it in exactly one day.
		reply(91, 48);
		setFlag(kPassedQuiz);
		checkPirateTests();
		_page = 255;
	} else if (outbound) {
		reply(91, firstPair ? 36 : 46);
		for (uint i = 0; i < ARRAYSIZE(kTravelTimes); ++i)
			enableQuestion(140 + i, _crossedPirates & (1 << i));
		_page = 80;
	} else {
		// After the first return just one pirate remains at the port.
		const bool firstReturn = (_crossedPirates & (_crossedPirates - 1)) == 0;
		reply(91, firstReturn ? 45 : 49);
		for (uint i = 0; i < ARRAYSIZE(kPairs); ++i) {
			const byte mask = (1 << kPairs[i][0]) | (1 << kPairs[i][1]);
			enableQuestion(130 + i, !(_crossedPirates & mask));
		}
		_page = 70;
	}
}

void RunawayEngine::talkToHound(const Topic &topic) {
	const uint q = topic.question;
	say(80, q);
	if (q == 37)
		reply(90, 37 + flag(kHoundGreeting));
	else if (topic.answer != 255)
		reply(90, topic.answer);
	if (_page == 70 || _page == 80) {
		pirateCrossing(topic);
	} else if (!_page) {
		setFlag(kHoundGreeting, topic.slot);
		reply(90, 11);
		reply(90, 12 + topic.slot);
		_page = 10;
	} else {
		_page = topic.next;
		if (topic.next == 10 && q >= 100)
			enableQuestion(28);
		switch (q) {
		case 20:
			setFlag(kAskedDuties);
			enableQuestion(22);
			break;
		case 22: case 49:
			setFlag(kNeedCertificate);
			if (!flag(kAskedTests)) {
				reply(90, 23);
				say(80, 24);
				reply(90, 24);
				setFlag(kAskedTests);
			}
			enableQuestion(50);
			break;
		case 26: case 50:
			if (q == 50) {
				reply(90, 51);
				setFlag(kNeedCertificate);
				setFlag(kHeardRules);
				enableQuestion(26);
				enableQuestion(28);
				enableQuestion(78);
			} else {
				enableQuestion(79);
			}
			reply(90, 27);
			break;
		case 28: case 76:
			_page = flag(kPassedThirdQuestion) ? 70 : flag(kPassedSecondQuestion) ? 60 : flag(kPassedFirstQuestion) ? 50 : 40;
			reply(90, _page == 70 ? 34 : _page / 10 + 26);
			break;
		case 46: reply(90, 48); break;
		case 65: reply(90, 66); break;
		case 67: case 68: case 69: case 70: say(80, 72); break;
		case 105: reply(90, 31); setFlag(kPassedFirstQuestion); break;
		case 115: reply(90, 32); setFlag(kPassedSecondQuestion); break;
		case 125:
			reply(91, 26);
			say(81, 27);
			reply(91, 27);
			for (uint i = 65; i <= 70; ++i)
				reply(90, i);
			reply(90, 34);
			setFlag(kPassedThirdQuestion);
			enableQuestion(36);
			break;
		}
	}
	if (_page != 255)
		converse(255);
}

void RunawayEngine::drawOffice() {
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint tick = _roomTime / 80;
	if (_npcSpeaking && _speechIndex >= 0)
		drawGraphic(4, 66 + _audio.mouth(_system->getMillis() - _speechStart));
	else if (_dialogue || _speechIndex >= 0)
		drawGraphic(4, 65);
	else
		drawGraphic(4, tick % 100 < 40 ? tick % 100 : 0);
	if (anim != 8) drawGraphic(6);
	drawGraphic(13);
	drawActor();
	if (_position.y < 365 && anim != 8) drawGraphic(10);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
