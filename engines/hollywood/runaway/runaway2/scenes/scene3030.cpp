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
	{"NAPKIN HOLDER", {0, 0}, {970, 450}, 320, 321, 0, 0, 1, 2, "TAKE A NAPKIN"}
};

const ItemAction kItems[] = {
	{kLittleDemon, 3, 325, "GIVE # TO @ AS A GIFT"},
	{kMetalDetector, 3, 326, nullptr},
	{kChalkboard, 3, 324, "RETURN # TO @"},
	{kPignonPhoto, 3, 328, "GIVE # TO @"},
	{kAolani, 3, 329, "GIVE # TO @"},
	{kBeerBottle, 3, 330, "RETURN # TO @"},
	{kSouvenir, 3, 345, "GIVE # TO @"},
	{kToolBox, 3, 327, "GIVE # TO @"},
	{kCoordinates, 3, 331, "GIVE # TO @"},
	{kGPS, 3, 1, "GIVE # TO @"},
	{kDoctoredPhoto, 3, 1, "GIVE # TO @"},
	{kBeerBottle, 4, 335, "GIVE BEER TO @"},
	{kLittleDemon, 5, 339, "RELEASE # AMONG THE @"},
	{kAolani, 5, 340, nullptr},
	{kCigarHolder, 6, 341, "THROW THE # AT THE @ AGAIN"},
	{kLittleDemon, 7, 342, "LIFT # ONTO THE BACK OF THE @"},
	{kSteelCable, 7, 343, "TIE # TO @"},
	{kAolani, 7, 344, "PRICK # WITH THE @'S BEAK"},
	{kRope, 7, 343, "TIE # TO @"},
	{kLittleDemon, 9, 336, "PLACE # ON @"},
	{kAolani, 9, 337, "PLACE # ON ITS PERCH"},
	{kCigarHolder, 9, 338, nullptr},
	{0, 3, 332, "GIVE # TO @"}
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

void givePhoto(RunawayEngine &vm, Item photo) {
	if (!vm.flag(kAskedMakeover)) {
		vm.sayGlobal(24);
		return;
	}
	vm.approach(803, 563, 7);
	vm.say(23, vm.flag(kGavePhoto) ? 3 : 0);
	vm.callLokelani();
	vm.animate(20, 0, 35);
	vm.setPosition(803, 563, 7);
	vm.queueTake(photo);
	if (!vm.flag(kGavePhoto)) {
		vm.animate(18, 466, 473);
		vm.reply(23, 1, 24);
		vm.animate(18, 485, 514);
		vm.say(23, 2);
		vm.reply(23, 30, 24);
		vm.changeFlag(kGavePhoto);
	} else {
		vm.say(23, 4);
		vm.reply(23, 5, 24);
		vm.animate(18, 466, 473);
		vm.reply(23, 6, 24);
		vm.animate(18, 485, 514);
		vm.say(23, 7);
		vm.reply(23, 8, 24);
		vm.say(23, 9);
		vm.changeFlag(kGavePhoto, 2);
		vm.goTo(3143);
	}
}

enum AolaniDialogue {
	kMetAolani = 1,
	kHeardCheapskate = 2
};

uint parrotRemark(RunawayEngine &vm, bool ambient) {
	// Brian's replies require an insult. Aolani can also imitate customers when idle.
	static const byte insults[] = {13, 14, 17, 18, 16};
	static const byte chatter[] = {0, 1, 2, 3, 4, 5, 6, 8, 10};
	const uint count = ARRAYSIZE(insults) - ((vm.flag(kAolaniDialogue) & kHeardCheapskate) ? 1 : 0);
	const uint choice = vm.randomVariant(count + (ambient && vm.restoredContentEnabled() ? ARRAYSIZE(chatter) : 0));
	return choice < count ? insults[choice] : chatter[choice - count];
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301: vm.say(1, vm.randomVariant(2)); break;
	case 302: vm.goTo(3153); break;
	case 303:
		if (vm.flag(kJoshuaHelping))
			vm.say(3, 3);
		else
			vm.say(3, vm.flag(kIdentifiedMonk) ? 2 : vm.flag(kSawMonk));
		break;
	case 304: vm.goTo(3158); break;
	case 305: {
		const uint pick = vm.randomVariant(100);
		if (vm.flag(kLostAolani)) {
			vm.say(5, pick < 50 ? 1 : 5);
		} else if (pick < 66) {
			vm.say(5, pick / 33);
		} else {
			const byte count = vm.flag(kMetLokelani);
			vm.say(5, count <= 3 ? 2 : count <= 6 ? 3 : 4);
			vm.setFlag(kMetLokelani, count < 7 ? count + 1 : 1);
		}
		break;
	}
	case 306:
		vm.say(80, 12);
		vm.callLokelani();
		vm.reply(90, 12, 24);
		vm.converse();
		break;
	case 307: vm.say(7, vm.randomVariant(2)); break;
	case 308: {
		const bool met = vm.flag(kAolaniDialogue) & kMetAolani;
		if (!met)
			vm.say(8);
		vm.approach(410, 560, 7);
		vm.say(8, met ? 3 : 1);
		vm.reply(9, parrotRemark(vm, false), 22);
		if (!met)
			vm.say(8, 2);
		vm.setFlag(kAolaniDialogue, vm.flag(kAolaniDialogue) | kMetAolani);
		break;
	}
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
			if (!vm.flag(kSawAshtray)) {
				vm.moveHead(RunawayHeadMovement::kDown, 1);
				vm.say(12);
			}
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
	case 325: vm.say(28, vm.flag(kLostAolani) ? 0 : 1); break;
	case 328: givePhoto(vm, kPignonPhoto); break;
	case 345: givePhoto(vm, kSouvenir); break;
	case 332: vm.say(29, vm.randomVariant(2)); break;
	case 338:
		vm.getIdea();
		vm.say(38);
		vm.approach(vm.position().x, vm.position().y, runawayFacingTo(vm.position(), kHotspots[3].lookAt));
		vm.delay(800);
		vm.say(38, 1);
		break;
	case 341: vm.say(31); break;
	case 343:
		if (vm.flag(kBeachEvents) & kTriedSwordfish) {
			vm.say(32, 2);
			break;
		}
		vm.say(32);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(32, 1);
		vm.setFlag(kBeachEvents, vm.flag(kBeachEvents) | kTriedSwordfish);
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
	if (entry == 3033) {
		_position = Common::Point(534, 545);
		_facing = 7;
		say(0);
		animate(18, 581, 585);
		animate(18, 586, 593, true);
		reply(0, 1, 24);
		animate(18, 594, 618, true);
		reply(0, 2, 24);
		reply(0, 3, 24);
		reply(9, 7, 22);
		// Lokelani keeps walking away as Brian turns to the parrot.
		animate(18, 629, 629, true);
		say(0, 4);
		animate(24, 1, 17, true);
		say(0, 5);
		reply(0, 6, 24);
		reply(9, 15, 22);
		delay(700);
		say(0, 7);
		delay(700);
		animate(24, 27, 35);
		say(0, 8);
		animate(24, 36, 28);
		animate(24, 60, 64);
		animate(24, 65, 84, true);
		say(0, 9);
		animate(24, 85, 92, true);
		say(0, 10);
		animate(24, 93, 110, true);
		say(0, 11);
		movie(40);
		changeFlag(kLostAolani);
		setPosition(250, 540, 7);
		say(0, 14);
		say(0, 15);
		goTo(3123);
		return;
	}
	if (entry == 3034) {
		_position = Common::Point(803, 563);
		_facing = 7;
		say(0, 16);
		reply(0, 17, 24);
		say(0, 18);
		reply(0, 19, 24);
		animate(18, 557, 580);
		animate(22, 0, 20);
		movie(34);
		give(kDoctoredPhoto);
		setPosition(803, 563, 7);
		say(0, 21);
		animate(18, 297, 305);
		animate(18, 306, 318, true);
		reply(0, 22, 24);
		continueAnimation(18, 652, 657);
		reply(0, 23, 24);
		animate(18, 668, 672);
		reply(0, 24, 24);
		animate(18, 683, 689);
		reply(0, 25, 24);
		reply(0, 26, 24);
		say(0, 27);
		animate(18, 690, 693);
		reply(0, 28, 24);
		animate(18, 692, 689);
		say(0, 29);
		say(0, 35);
		say(0, 30);
		animate(18, 690, 693);
		reply(0, 31, 24);
		animate(18, 692, 689);
		reply(0, 32, 24);
		setPosition(803, 563, 1);
		say(0, 33);
		setPosition(803, 563, 7);
		say(0, 34);
		approach(5, 505, 7);
		goTo(3251);
		return;
	}
	if (entry == 3035) {
		_position = Common::Point(803, 563);
		_facing = 7;
		_npcHold = 3;
		reply(50, 0, 22);
		reply(50, 1, 24);
		say(50, 2);
		animate(26, 10, 30);
		reply(50, 3, 24);
		say(50, 4);
		animate(26, 40, 156);
		animate(26, 157, 165, true);
		say(50, 5);
		animate(26, 166, 225, true);
		reply(50, 6, 24);
		animate(26, 226, 238, true);
		reply(50, 7, 24);
		movie(35);
		goTo(3092);
		return;
	}
	if (entry == 3032) {
		_position = Common::Point(9, 501);
		_facing = 1;
		reply(0, flag(kLostAolani) ? 40 : 41, 24);
		delay(1000);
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
	for (uint i = 0; i <= 11; ++i) {
		say(80, i);
		if (!i)
			callLokelani();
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
			animate(18, 346, 435);
			reply(91, 29, 24);
			say(81, 29);
			reach(5, 3);
			receive(kBeerBottle, 81, 30);
			delay(2000);
			reply(91, 30, 24);
			say(81, 31);
			animate(18, 447, 465);
			say(80, 29);
			reply(90, 29, 24);
		}
		return;
	}
	say(80, topic.question);
	reply(90, topic.question == 77 && flag(kAskedMakeover) ? 79 : topic.answer, 24);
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
	case 19:
		setFlag(kBeachEvents, flag(kBeachEvents) | kAskedAboutAlarms);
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
	case 77:
		if (!flag(kAskedMakeover)) {
			say(80, 78);
			reply(90, 78, 24);
			setFlag(kAskedMakeover);
		}
		break;
	case 59: case 64:
		say(80, topic.question + 1);
		reply(90, topic.question + 1, 24);
		break;
	case 37:
		reply(9, 16, 22);
		setFlag(kAolaniDialogue, flag(kAolaniDialogue) | kHeardCheapskate);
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
	if (_page == 20 && !_topics.empty()) {
		// Once the last of the three questions about the surfers is answered,
		// return to the conversation about the island.
		for (const Topic &choice : _topics) {
			if (choice.page == 20 && choice.available)
				return;
		}
		_page = 10;
	}
}

void RunawayEngine::callLokelani() {
	if (_npcFrame < 83) {
		if (randomVariant(2)) {
			animate(18, 83, 190);
		} else {
			animate(18, 83, 136);
			animate(18, 515, 556);
		}
	}
}

void RunawayEngine::advanceLokelani() {
	if (_animation == 18)
		return;

	_npcBlink = !_npcBlink && !randomVariant(25);
	if (_entry == 3033 && _npcFrame >= 629 && _npcFrame < 651) {
		++_npcFrame;
		if (_npcFrame == 640 || _npcFrame == 648)
			_audio.playFootstep(8, 428, 493);
	}
	if (_entry > 3031)
		return;
	if (_npcFrame < 83) {
		if (_npcFrame == 33 || _npcFrame == 82)
			_npcFrame = 0;
		else if (!_npcFrame && !randomVariant(10))
			_npcFrame = 34;
		else
			++_npcFrame;
		if (_npcFrame == 8 && randomVariant(10))
			_audio.playAt(171 + randomVariant(2), 894, 0, 542, 76);
	} else if (_npcFrame == 190) {
		if (_dialogue || _speechIndex >= 0 || !_commands.empty() || _animation)
			return;
		if (!_roomTimer)
			_roomTimer = (8 + randomVariant(5)) * 1000;
		_roomTimer -= MIN<uint32>(_roomTimer, 80);
		if (!_roomTimer) {
			_npcFrame = 201;
			_barLoops = randomVariant(10);
		}
	} else if (_npcFrame >= 201 && _npcFrame <= 296) {
		if (_npcFrame == 289 && _barLoops && !_npcTalking && _commands.empty()) {
			--_barLoops;
			_npcFrame = 256;
		} else if (_npcFrame == 296) {
			_npcFrame = 190;
		} else {
			++_npcFrame;
		}
	}
}

void RunawayEngine::advanceAolani() {
	// Frame 0 is the empty perch, which stays on the bar after Aolani flies away.
	if (!_npcHold)
		return;
	if (_npcHold >= 166) {
		if (_npcHold == 166)
			_audio.playAt(239, 350, 0, 193, 255);
		if (_npcHold < 177) {
			++_npcHold;
			if (_npcHold == 167 || _npcHold == 170)
				_audio.playAt(232 + randomVariant(3), 350, 200, 193, 204);
		} else {
			_npcHold = 0;
		}
		return;
	}

	switch (_npcHold) {
	case 62: case 88: case 140: case 165: {
		static const byte starts[] = {1, 64, 89, 141, 141, 141};
		_npcHold = starts[randomVariant(ARRAYSIZE(starts))];
		break;
	}
	default:
		++_npcHold;
		break;
	}
	switch (_npcHold) {
	case 8: case 26: case 32: case 43: case 109: case 119: case 129:
		_audio.playAt(232 + randomVariant(3), 350, 200, 193, 204);
		break;
	case 110:
		_audio.playAt(239, 350, 200, 193, 76);
		break;
	default:
		break;
	}
	if ((_npcHold == 6 || _npcHold == 19 || _npcHold == 58 || _npcHold == 110) &&
			!_dialogue && _speechIndex < 0 && _commands.empty() && !randomVariant(2))
		_audio.playAmbientLine(30309000 + parrotRemark(*this, true) * 10, 350, 200, 193);
}

void RunawayEngine::drawBeachBar() {
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	const uint bank = _animation ? _animation : _heldAnimation;
	uint frame = _animation ? _animationFrame : _heldFrame;
	if (flag(kTookChalkboard))
		drawGraphic(10);
	if (has(kCigarHolder))
		drawGraphic(11);
	drawGraphic(6, _roomTime / 60);
	const bool speaking = _npcSpeaking && _speechColor == 24;
	if (_entry == 3035) {
		// Brian and Lokelani have paired full-body banks for the reunion.
		drawGraphic(8, _npcHold);
		drawGraphic(4, _roomTime / 40);
		const uint pose = bank == 26 ? frame : 0;
		const bool talking = !_animation && (pose == 0 || pose == 30);
		drawGraphic(28, pose + (talking && speaking ? mouth : 0));
		if (talking && _npcBlink)
			drawGraphic(28, pose + 9);
		drawGraphic(26, pose + (talking && !_npcSpeaking ? mouth : 0));
		return;
	}
	if (_animation == 18) {
		drawGraphic(18, frame);
	} else {
		// Each speaking pose has eight mouth frames followed by a blink overlay.
		switch (_npcFrame) {
		case 190: case 435: case 473: case 618: case 657: case 672: case 693:
			drawGraphic(18, _npcFrame + (speaking ? mouth : 0));
			if (_npcBlink)
				drawGraphic(18, _npcFrame + 9);
			break;
		default:
			drawGraphic(18, _npcFrame);
			break;
		}
	}
	drawGraphic(8, _npcHold);
	drawGraphic(12, _entry <= 3031 && (_animation == 18 ? frame : _npcFrame) >= 190);
	drawGraphic(14, _barPhoto);
	drawGraphic(16, _npcFrame == 435 && _animation != 18 && !has(kBeerBottle));
	drawGraphic(4, _roomTime / 40);
	if (bank == 24 && !_animation && !_npcSpeaking && (frame == 17 || frame == 35))
		frame += mouth;
	if (bank == 20 || bank == 22 || bank == 24)
		drawGraphic(bank, frame);
	else
		drawBrian();
}

} // End of namespace Runaway2
} // End of namespace Hollywood
