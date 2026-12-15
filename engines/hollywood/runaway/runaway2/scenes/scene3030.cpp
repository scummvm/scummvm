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
	{"BEACH", {5, 505}, {0, 400}, 301, 302, 0, 3, 4, 4, nullptr},
	{"BEACH", {1220, 540}, {1223, 550}, 303, 304, 0, 3, 4, 4, nullptr},
	{"LOKELANI", {803, 563}, {450, 450}, 305, 306, 0, 1, 1, 3, nullptr},
	{"AOLANI", {410, 560}, {330, 470}, 307, 308, 0, -1, 1, 3, nullptr},
	{"BOTTLES", {0, 0}, {650, 450}, 310, 311, 0, 0, 1, 2, nullptr},
	{"ASHTRAY", {874, 564}, {850, 530}, 312, 313, 0, 1, 1, 2, nullptr},
	{"SWORDFISH", {0, 0}, {1000, 450}, 314, 315, 0, 0, 1, 2, nullptr},
	{"CHALKBOARD", {979, 538}, {970, 450}, 316, 317, 0, 0, 1, 2, nullptr},
	{"AOLANI'S PERCH", {0, 0}, {330, 450}, 318, 319, 0, 0, 1, 2, nullptr},
	{"NAPKIN HOLDER", {0, 0}, {970, 450}, 320, 321, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 3, 325, nullptr},
	{kMetalDetector, 3, 326, nullptr},
	{kChalkboard, 3, 324, nullptr},
	{kPignonPhoto, 3, 328, nullptr},
	{kAolani, 3, 329, nullptr},
	{kBeerBottle, 3, 330, nullptr},
	{kSouvenir, 3, 328, nullptr},
	{kToolBox, 3, 327, nullptr},
	{kCoordinates, 3, 331, nullptr},
	{kBeerBottle, 4, 335, nullptr},
	{kLittleDemon, 5, 339, nullptr},
	{kAolani, 5, 340, nullptr},
	{kCigarHolder, 6, 341, nullptr},
	{kLittleDemon, 7, 342, nullptr},
	{kSteelCable, 7, 343, nullptr},
	{kAolani, 7, 344, nullptr},
	{kRope, 7, 343, nullptr},
	{kLittleDemon, 9, 336, nullptr},
	{kAolani, 9, 337, nullptr},
	{kCigarHolder, 9, 338, nullptr},
	{0, 3, 332, nullptr}
};

const Response kResponses[] = {
	{315, 15}, {316, 16}, {318, 18}, {324, 30}, {326, 26}, {327, 24},
	{329, 21}, {330, 27}, {331, 25}, {335, 20}, {336, 37}, {337, 21},
	{339, 36}, {340, 35}, {342, 33}, {344, 34}
};

const Topic kTopics[] = {
	{0, 0, 10, 13, 13, true, true},
	{0, 1, 11, 14, 14, true, true},
	{0, 1, 31, 18, 18, false, true},
	{0, 2, 12, 15, 15, false, true},
	{0, 3, 13, 16, 16, false, true},
	{0, 4, 0, 81, 81, false, true},
	{0, 5, 0, 19, 19, false, true},
	{0, 6, 15, 20, 20, false, true},
	{0, 7, 15, 26, 26, false, true},
	{0, 8, 14, 28, 28, false, true},
	{0, 9, 255, 29, 29, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 20, 32, 32, true, true},
	{10, 2, 21, 33, 33, true, true},
	{10, 3, 22, 34, 34, true, true},
	{10, 4, 0, 36, 36, true, false},
	{11, 0, 11, 37, 37, true, true},
	{11, 1, 11, 39, 39, true, true},
	{11, 2, 23, 40, 40, true, false},
	{12, 0, 12, 41, 41, true, true},
	{12, 1, 12, 42, 42, true, true},
	{13, 0, 13, 43, 43, true, true},
	{13, 1, 13, 44, 44, true, true},
	{14, 0, 255, 47, 47, true, false},
	{14, 1, 255, 48, 48, true, false},
	{14, 2, 255, 49, 49, true, false},
	{15, 0, 255, 3, 5, true, false},
	{15, 1, 255, 2, 5, true, false},
	{15, 2, 255, 5, 5, true, false},
	{15, 3, 255, 1, 5, true, false},
	{15, 4, 255, 4, 5, true, false},
	{15, 5, 24, 6, 6, true, false},
	{20, 0, 20, 50, 50, true, true},
	{20, 1, 20, 51, 51, true, true},
	{20, 2, 20, 52, 52, true, true},
	{21, 0, 21, 53, 53, true, true},
	{21, 1, 30, 55, 55, true, true},
	{21, 2, 10, 57, 57, true, false},
	{22, 0, 22, 59, 59, true, true},
	{22, 1, 22, 61, 61, true, true},
	{22, 2, 22, 62, 62, true, true},
	{22, 3, 10, 63, 63, true, false},
	{23, 0, 23, 64, 64, true, true},
	{23, 1, 31, 66, 66, true, true},
	{23, 2, 23, 67, 67, true, true},
	{23, 3, 0, 69, 69, true, false},
	{24, 0, 255, 8, 5, true, false},
	{24, 1, 255, 9, 5, true, false},
	{24, 2, 32, 12, 12, true, false},
	{24, 3, 255, 11, 5, true, false},
	{24, 4, 255, 7, 5, true, false},
	{24, 5, 255, 10, 5, true, false},
	{30, 0, 30, 70, 70, true, true},
	{30, 1, 30, 71, 71, true, true},
	{30, 2, 21, 72, 72, true, false},
	{31, 0, 31, 74, 74, true, true},
	{31, 1, 31, 75, 75, true, true},
	{31, 2, 31, 77, 77, false, true},
	{31, 3, 23, 80, 80, true, false},
	{32, 0, 255, 17, 5, true, false},
	{32, 1, 255, 15, 5, true, false},
	{32, 2, 255, 13, 5, true, false},
	{32, 3, 40, 18, 18, true, false},
	{32, 4, 255, 16, 5, true, false},
	{32, 5, 255, 14, 5, true, false},
	{40, 0, 255, 25, 5, true, false},
	{40, 1, 255, 27, 5, true, false},
	{40, 2, 255, 23, 5, true, false},
	{40, 3, 255, 24, 5, true, false},
	{40, 4, 255, 28, 28, true, false},
	{40, 5, 255, 26, 5, true, false}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.randomVariant(2)); break;
	case 302:
		vm.approach(5, 505, 7);
		vm.goTo(3153);
		break;
	case 303: vm.say(3, vm.flag(kIdentifiedMonk) ? 2 : vm.flag(kMetMonk)); break;
	case 304:
		vm.approach(1220, 540, 1);
		vm.goTo(3158);
		break;
	case 305: vm.say(5, vm.randomVariant(5)); break;
	case 306:
		vm.say(80, 12);
		vm.reply(90, 12, 24);
		vm.converse();
		break;
	case 307: vm.say(7, vm.randomVariant(2)); break;
	case 308:
		if (!vm.flag(kMetAolani))
			vm.say(8);
		vm.approach(410, 560, 7);
		vm.say(8, vm.flag(kMetAolani) ? 3 : 1);
		vm.reply(9, vm.randomVariant(16), 22);
		if (!vm.flag(kMetAolani))
			vm.say(8, 2);
		vm.setFlag(kMetAolani);
		break;
	case 310: vm.say(10, vm.randomVariant(2)); break;
	case 311: vm.say(11, vm.randomVariant(2)); break;
	case 312:
		vm.say(12, vm.has(kCigarHolder));
		vm.setFlag(kSawAshtray);
		break;
	case 313:
		if (vm.has(kCigarHolder)) {
			vm.say(13, 2);
		} else {
			if (!vm.flag(kSawAshtray))
				vm.say(12);
			vm.say(13);
			vm.reach(4, 0);
			vm.receive(kCigarHolder, 13, 1);
		}
		break;
	case 314: vm.say(14, vm.randomVariant(2)); break;
	case 317:
		vm.say(17, vm.flag(kMetMonk) ? 0 : 4);
		vm.approach(979, 538, 7);
		vm.say(17, 1);
		vm.reply(17, 2, 24);
		vm.approach(979, 538, 0);
		vm.reach(5, 2);
		vm.changeFlag(kTookChalkboard);
		vm.receive(kChalkboard, 17, 3);
		break;
	case 319: vm.say(19, vm.randomVariant(2)); break;
	case 320: vm.say(39, vm.randomVariant(2)); break;
	case 321: vm.say(40, vm.randomVariant(2)); break;
	case 325: vm.say(28, vm.flag(kAskedCockatoo) ? 0 : 1); break;
	case 328:
		vm.approach(803, 563, 7);
		vm.say(23);
		vm.reply(23, 1, 24);
		vm.say(23, 2);
		vm.reply(23, 30, 24);
		break;
	case 332: vm.say(29, vm.randomVariant(2)); break;
	case 338:
		vm.say(38);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(38, 1);
		break;
	case 341: vm.say(31); break;
	case 343:
		vm.say(32);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(32, 1);
		vm.say(32, 2);
		break;
	default: return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene3030 = {
	kBeachBar, 1224, 600, 30, {100, 0, 100, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterBeachBar(uint entry) {
	setFlag(kVisitedBeach);
	if (entry == 3032) {
		_position = Common::Point(9, 501);
		_facing = 1;
		reply(0, 40, 24);
		goTo(3105);
		return;
	}
	if (entry == 3031) {
		_position = Common::Point(1220, 540);
		_facing = 7;
		approach(1040, 540, 7);
		return;
	}
	_position = Common::Point(5, 505);
	_facing = 1;
	if (flag(kMetLokelani)) {
		approach(260, 550, 1);
		return;
	}
	approach(803, 563, 7);
	animate(18, 83, 190);
	for (uint i = 0; i <= 11; ++i) {
		say(80, i);
		if (i == 7)
			reply(9, 12, 22);
		if (i == 8)
			reply(9, 11, 22);
		else
			reply(90, i, 24);
		if (i == 1 || i == 5)
			reply(9, i == 1 ? 9 : 15, 22);
	}
	changeFlag(kMetLokelani);
	converse();
}

void RunawayEngine::talkToLokelani(const Topic &topic) {
	if (topic.page == 15 || topic.page == 24 || topic.page == 32 || topic.page == 40) {
		say(81, topic.question);
		reply(91, topic.answer, 24);
		if (topic.question == 18) {
			for (uint i = 19; i <= 21; ++i) {
				say(81, i);
				reply(91, i, 24);
			}
			for (uint i = 0; i < 3; ++i) {
				say(81, 22);
				reply(91, i == 2 ? 22 : 21, 24);
			}
		} else if (topic.question == 28) {
			reply(91, 29, 24);
			say(81, 29);
			reach(5, 3);
			receive(kBeerBottle, 81, 30);
			reply(91, 30, 24);
			say(81, 31);
			say(80, 29);
			reply(90, 29, 24);
		}
		return;
	}
	say(80, topic.question);
	reply(90, topic.answer, 24);
	// Brian follows up on these answers only the first time he hears them.
	static const struct {
		byte question;
		Flag asked;
	} followUps[] = {
		{30, kAskedAboutMonk}, {53, kAskedAboutCharlie}, {55, kAskedAboutBrian},
		{57, kAskedAboutMikhail}, {67, kAskedAboutFilms}, {75, kAskedAboutSoftware}
	};
	for (const auto &followUp : followUps) {
		if (topic.question == followUp.question && !flag(followUp.asked)) {
			say(80, topic.question + 1);
			reply(90, topic.question + 1, 24);
			setFlag(followUp.asked);
		}
	}
	switch (topic.question) {
	case 16:
		say(80, 17);
		reply(90, 17, 24);
		setFlag(kAskedBronco);
		break;
	case 20:
		setFlag(kTriedBeerQuiz);
		for (uint i = 21; i <= 25; ++i) {
			say(80, i);
			reply(90, i, 24);
		}
		break;
	case 26:
		say(80, 27);
		reply(90, 25, 24);
		break;
	case 34:
		say(80, 35);
		reply(90, 35, 24);
		for (uint i = 32; i <= 35; ++i) {
			delay(500);
			reply(91, i, 24);
		}
		break;
	case 59: case 64: case 77:
		say(80, topic.question + 1);
		reply(90, topic.question + 1, 24);
		break;
	case 37:
		reply(9, 16, 22);
		reply(90, 38, 24);
		break;
	case 42:
		setFlag(kKnowsToken);
		break;
	case 44:
		setFlag(kHeardBroncoTrick);
		if (flag(kAskedMotorboat) && !flag(kKnowsTrap)) {
			say(80, 45);
			reply(90, 45, 24);
			say(80, 46);
			setFlag(kKnowsTrap);
			_page = 255;
		}
		break;
	case 50:
		setFlag(kAskedAboutKai);
		break;
	case 52:
		setFlag(kAskedSurfers);
		break;
	case 80:
		if (flag(kHeardMakeup))
			_page = 0;
		setFlag(kHeardMakeup);
		break;
	default:
		break;
	}
	if (_page == 20 && !_available.empty()) {
		// Once the last of the three questions about the surfers is answered,
		// return to the conversation about the island.
		for (uint i = 0; i < _room->topicCount; ++i) {
			if (_room->topics[i].page == 20 && _available[i])
				return;
		}
		_page = 10;
	}
}

void RunawayEngine::drawBeachBar() {
	const uint tick = _roomTime / 60;
	const bool talking = _npcSpeaking && _speechIndex >= 0;
	if (flag(kTookChalkboard))
		drawGraphic(10);
	if (has(kCigarHolder))
		drawGraphic(11);
	drawGraphic(6, tick);
	if (_animation == 18)
		drawGraphic(18, _animationFrame);
	else
		drawGraphic(18, talking && _speechColor == 24 ? 190 + _audio.mouth(_system->getMillis() - _speechStart) : _npcFrame);
	if (!flag(kBorrowedAolani))
		drawGraphic(8, talking && _speechColor == 22 ? 150 + tick % 10 : tick % 150);
	drawGraphic(12, flag(kBorrowedAolani));
	drawGraphic(14, has(kCigarHolder));
	drawGraphic(16, flag(kTookChalkboard));
	drawGraphic(4, tick);
	drawBrian();
}

} // End of namespace Runaway2
} // End of namespace Hollywood
