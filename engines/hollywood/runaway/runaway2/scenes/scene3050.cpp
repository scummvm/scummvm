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
	{"SHACK", {578, 427}, {655, 400}, 301, 302, 0, 0, 1, 4, "ENTER THE #"},
	{"PATH", {413, 328}, {470, 270}, 303, 304, 0, 3, 4, 4, "LEAVE THE COVE"},
	{"SAND TURTLE", {584, 580}, {460, 580}, 305, 306, 0, 0, 1, 2, "DESTROY #"},
	{"KNIFE", {272, 441}, {360, 420}, 307, 308, 0, 1, 1, 3, nullptr},
	{"KAI", {1044, 432}, {990, 410}, 309, 310, 0, -1, 1, 3, nullptr},
	{"MOTORBOAT", {0, 394}, {0, 394}, 311, 312, 0, -1, 1, 4, nullptr},
	{"PLASTIC BOTTLE", {679, 423}, {680, 412}, 313, 314, -1, 1, 1, 2, nullptr},
	{"SHARK TEETH", {0, 0}, {640, 140}, 315, 316, 0, 0, 1, 2, nullptr},
	{"HAMMOCK", {0, 0}, {970, 410}, 317, 318, 0, 0, 1, 2, "LIE DOWN IN THE HAMMOCK"},
	{"PIECE OF ROPE", {570, 396}, {575, 385}, 319, 320, -1, 0, 1, 2, nullptr},
	{"SURFBOARD", {0, 0}, {770, 415}, 328, 329, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kMetalDetector, 3, 321, nullptr},
	{kTurtleShell, 3, 327, "PUT # ON @"},
	{kLittleDemon, 4, 330, "GIVE # TO @"},
	{kPignonPhoto, 4, 325, "SHOW # TO @"},
	{kBeerBottle, 4, 326, "GIVE # TO @"},
	{kSouvenir, 4, 334, "SHOW # TO @"},
	{kCoordinates, 4, 331, "GIVE # TO @"},
	{kDoctoredPhoto, 4, 325, "SHOW # TO @"},
	{kPignonPhoto, 5, 325, "SHOW # TO @"},
	{kAolani, 5, 333, "GIVE # TO @"},
	{kBeerBottle, 5, 326, "GIVE # TO @"},
	{kSouvenir, 5, 334, "SHOW # TO @"},
	{kBogusLeg, 5, 322, "GIVE # TO @"},
	{kCoordinates, 5, 324, "GIVE # TO @"},
	{kGPS, 5, 323, "GIVE # TO @"},
	{kDoctoredPhoto, 5, 325, "SHOW # TO @"},
	{kMetalDetector, 8, 332, "THROW # AT SHARK TEETH"},
	{kSteelCable, 8, 332, "THROW # AT SHARK TEETH"},
	{kToolBox, 8, 332, "THROW # AT SHARK TEETH"}
};

const Response kResponses[] = {
	{324, 24}, {326, 26}, {327, 27}, {330, 28}, {331, 29}, {334, 25}
};

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		// The original can mention Little Demon's new home before the GPS exchange.
		if (!vm.flag(kVisitedKoala))
			vm.say(1, vm.randomVariant(2));
		else if (vm.has(kGPS))
			vm.say(1, vm.randomVariant(2) * 2);
		else
			vm.say(1);
		break;
	case 302:
		if (!vm.flag(kKnifeRiding))
			vm.say(2, vm.randomVariant(2));
		else if (vm.has(kGPS))
			vm.say(2, 4);
		else {
			if (!vm.skippingExit())
				vm.say(2, vm.flag(kVisitedKoala) ? 3 : 2);
			vm.approach(578, 427, 0);
			vm.animate(11, 0, 39);
			vm.goTo(3210);
		}
		break;
	case 303: vm.say(3, vm.randomVariant(2)); break;
	case 304:
		vm.approach(413, 328, 0);
		vm.goTo(3160);
		break;
	case 305:
		if (!vm.flag(kVisitedKoala))
			vm.say(5, vm.randomVariant(2));
		else if (!vm.flag(kSawSandTurtle)) {
			vm.say(5, 2);
			vm.setFlag(kSawSandTurtle);
		} else
			vm.say(5, vm.randomVariant(3));
		break;
	case 306: vm.say(6, vm.randomVariant(2)); break;
	case 307: vm.say(7, vm.randomVariant(2)); break;
	case 308:
		vm.say(80, vm.flag(kMetKnife) ? 10 : 0);
		vm.goTo(3060);
		break;
	case 309: vm.say(9, vm.randomVariant(2)); break;
	case 310:
		if (!vm.flag(kMetKai))
			vm.say(10);
		vm.approach(1044, 432, 7);
		vm.goTo(3067);
		break;
	case 311:
		vm.say(11, vm.flag(kSawMotorboat) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawMotorboat);
		break;
	case 312:
		if (!vm.flag(kVisitedBoat)) {
			if (!vm.flag(kSawMotorboat)) {
				vm.say(11);
				vm.setFlag(kSawMotorboat);
			}
			vm.say(12);
		}
		vm.approach(0, 394, 0xff);
		vm.goTo(3130);
		break;
	case 313:
		if (!vm.flag(kSawPlasticBottle)) {
			vm.approach(679, 423, 0);
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.changeFlag(kSawPlasticBottle);
		}
		vm.say(13);
		break;
	case 314:
		if (!vm.flag(kSawPlasticBottle)) {
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.say(13);
			vm.delay(1000);
		}
		vm.sayGlobal(18, vm.randomVariant(3));
		vm.reach(4, 0);
		vm.changeFlag(kTookTalc);
		vm.receive(kTalc, 14, 0);
		break;
	case 315: vm.say(15, vm.randomVariant(3)); break;
	case 316: vm.say(16, vm.randomVariant(2)); break;
	case 317: vm.say(17, vm.randomVariant(2)); break;
	case 318:
		if (!vm.flag(kTriedHammock)) {
			vm.say(18);
			vm.setFlag(kTriedHammock);
		} else if (vm.randomVariant(2))
			vm.say(18, 1);
		else
			vm.sayGlobal(4);
		break;
	case 319:
		if (!vm.flag(kSawRope)) {
			vm.approach(570, 396, 0);
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.changeFlag(kSawRope);
		}
		vm.say(19);
		break;
	case 320:
		vm.say(20);
		vm.approach(570, 396, 0);
		vm.reach(4, 0);
		vm.changeFlag(kTookRope);
		vm.receive(kRope, 20, 1);
		break;
	case 321:
		if (!vm.flag(kHeardAboutLeg)) {
			if (vm.restoredContentEnabled() && vm.randomVariant(2))
				vm.say(21);
			else
				vm.say(18, 1);
			break;
		}
		if (vm.flag(kDugTurtle)) {
			vm.say(21, 6);
			break;
		}
		vm.getIdea();
		vm.say(21, 1);
		vm.approach(584, 580, 7);
		if (vm.restoredContentEnabled()) {
			vm.animate(24, 0, 134, true);
			vm.say(21, 2);
			vm.animate(24, 135, 169, true);
			vm.say(21, 3);
			vm.animate(24, 170, 215, true);
			vm.say(21, 4);
		} else {
			vm.animate(24, 0, 215);
		}
		vm.changeFlag(kDugTurtle);
		vm.receive(kBogusLeg, 21, 5);
		vm.setPosition(584, 580, 4);
		break;
	case 322:
		if (!vm.flag(kAskedHut)) {
			vm.say(22, vm.flag(kTriedLeg) ? vm.randomVariant(2) : 0);
			vm.setFlag(kTriedLeg);
		} else if (!vm.flag(kVisitedGraves)) {
			vm.say(22, vm.flag(kTriedLeg) < 2 ? 2 : 1 + vm.randomVariant(3));
			vm.setFlag(kTriedLeg, 2);
		} else {
			vm.approach(1044, 432, 7);
			vm.goTo(3066);
		}
		break;
	case 323: vm.say(23, vm.flag(kVisitedGraves)); break;
	case 325: vm.sayGlobal(10); break;
	case 328: vm.say(31, vm.randomVariant(2)); break;
	case 329: {
		const uint roll = vm.randomVariant(100);
		if (roll < 66)
			vm.say(32, roll < 33 ? 0 : 1);
		else
			vm.sayGlobal(32, vm.randomVariant(2));
		break;
	}
	case 332: vm.sayGlobal(1); break;
	case 333:
		if (!vm.flag(kAskedAboutGrandpa)) {
			vm.sayGlobal(10);
		} else if (vm.flag(kAskedHut)) {
			vm.say(30, 11);
		} else {
			vm.say(30);
			vm.approach(1044, 432, 7);
			vm.goTo(3065);
		}
		break;
	default: return false;
	}
	return true;
}

const Topic kKnifeTopics[] = {
	{0, 0, 0, 15, 15, true, true},
	{0, 1, 10, 17, 17, true, true},
	{0, 2, 0, 18, 18, true, true},
	{0, 3, 0, 19, 19, false, true},
	{0, 4, 0, 20, 20, false, true},
	{0, 5, 11, 22, 22, true, true},
	{0, 6, 255, 23, 23, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 20, 31, 31, true, true},
	{10, 2, 10, 32, 32, false, true},
	{10, 3, 0, 34, 34, true, false},
	{11, 0, 11, 40, 40, true, true},
	{11, 1, 11, 41, 41, true, true},
	{11, 2, 11, 42, 42, true, true},
	{11, 3, 11, 43, 43, true, true},
	{11, 4, 0, 44, 44, true, false},
	{20, 0, 20, 50, 50, true, true},
	{20, 1, 20, 53, 53, true, true},
	{20, 2, 20, 55, 55, true, true},
	{20, 3, 10, 56, 56, true, false}
};

const Topic kKaiTopics[] = {
	{0, 0, 0, 15, 15, true, true},
	{0, 1, 10, 16, 16, true, true},
	{0, 2, 10, 17, 17, false, true},
	{0, 3, 11, 18, 18, false, true},
	{0, 4, 0, 19, 19, false, true},
	{0, 5, 0, 21, 21, false, true},
	{0, 6, 0, 22, 22, false, true},
	{0, 7, 0, 26, 26, true, true},
	{0, 8, 255, 32, 32, true, false},
	{10, 0, 10, 40, 40, true, true},
	{10, 1, 10, 41, 41, true, true},
	{10, 2, 0, 43, 255, true, false},
	{11, 0, 11, 50, 50, true, true},
	{11, 1, 11, 51, 51, true, true},
	{11, 2, 11, 52, 52, true, true},
	{11, 3, 11, 53, 53, true, true},
	{11, 4, 0, 56, 56, true, false}
};

} // End of anonymous namespace

const Room kScene3050 = {
	kSurferCove, 1124, 728, 29, {100, 0, 100, 128},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0, performAction
};

const Room kScene3060 = {
	kKnifeTalk, 1024, 600, 9, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kKnifeTopics, ARRAYSIZE(kKnifeTopics), nullptr
};

const Room kScene3065 = {
	kKaiTalk, 1024, 600, 9, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	kKaiTopics, ARRAYSIZE(kKaiTopics), nullptr
};

void RunawayEngine::enterSurferCove(uint entry) {
	_facing = 5;
	setFlag(kVisitedSurfers);
	switch (entry) {
	case 3050:
		_position = Common::Point(584, 580);
		break;
	case 3051:
		if (!flag(kMetKnife)) {
			_position = Common::Point(526, 242);
			approach(481, 249, 4);
			say(0);
			approach(272, 441, 1);
			say(80);
			goTo(3060);
		} else {
			_position = Common::Point(413, 328);
			_facing = 4;
			approach(580, 460, 3);
		}
		break;
	case 3052:
		_position = Common::Point(0, 394);
		_facing = 3;
		approach(260, 480, 3);
		break;
	case 3054:
		_position = Common::Point(272, 441);
		_facing = 1;
		if (flag(kAskedMotorboat) && flag(kHeardBroncoTrick) && !flag(kKnowsTrap)) {
			say(80, 52);
			setFlag(kKnowsTrap);
		}
		break;
	case 3055:
		_position = Common::Point(1044, 432);
		_facing = 7;
		if (flag(kAskedHut) == 1) {
			approach(995, 525, 4);
			say(30, 10);
			changeFlag(kAskedHut, 2);
		}
		break;
	case 3053: case 3056:
		_position = Common::Point(578, 427);
		_facing = 7;
		if (entry == 3056) {
			animate(13, 13, 13);
			say(0, 4);
		}
		animate(13, 14, 74);
		setPosition(578, 427, 5);
		if (entry == 3053)
			break;
		say(0, 5);
		approach(787, 422, 1);
		say(0, 2);
		reach(4, 0);
		receive(kGPS, 0, 3);
		approach(787, 422, 4);
		say(0, 1);
		break;
	case 3060:
		_position = Common::Point(283, 490);
		_facing = 1;
		animate(7, 0, 11);
		if (flag(kMetKnife)) {
			reply(90, 10, 31);
		} else {
			reply(90, 0, 31);
			for (uint i = 1; i <= 9; ++i) {
				say(80, i);
				if (i == 3)
					reply(70, 3, 33);
				reply(90, i, 31);
			}
		}
		converse();
		break;
	case 3065: case 3066: case 3067:
		_position = Common::Point(890, 469);
		_facing = 7;
		_npcFrame = 34;
		animate(7, 1, 6);
		if (entry == 3066) {
			returnLegToKai();
		} else if (entry == 3065) {
			say(30, 1);
			reply(30, 2, 33);
			animate(7, 181, 201);
			for (uint i = 3; i <= 7; i += 2) {
				say(30, i);
				reply(30, i + 1, 33);
			}
			reply(30, 9, 33);
			animate(7, 213, 234);
			if (!flag(kAskedHut))
				changeFlag(kAskedHut);
			goTo(3055);
		} else {
			if (!flag(kMetKai)) {
				for (uint i = 0; i <= 6; ++i) {
					say(81, i);
					reply(91, i, 33);
				}
			} else {
				say(81, 7);
				reply(91, 7, 33);
			}
			converse();
		}
		break;
	}
}

void RunawayEngine::talkToSurfers(const Topic &topic) {
	if (_room->id == kKnifeTalk) {
		say(80, topic.question);
		const bool repeat = topic.question == 15 && flag(kAskedKnife) && randomVariant(4);
		reply(90, repeat ? 16 : topic.answer, 31);
		switch (topic.question) {
		case 15:
			setFlag(kAskedKnife);
			break;
		case 20:
			if (flag(kBroncoFixed)) {
				say(80, 57);
				_page = 255;
				goTo(3103);
				return;
			}
			say(80, 21);
			reply(90, 21, 31);
			break;
		case 32: case 53:
			say(80, topic.question + 1);
			reply(90, topic.answer + 1, 31);
			break;
		case 50:
			setFlag(kAskedMotorboat);
			if (flag(kHeardBroncoTrick) && !flag(kKnowsTrap)) {
				say(80, 51);
				reply(90, 51, 31);
				_page = 255;
			}
			break;
		default:
			break;
		}
		if (_page == 255) {
			if (!flag(kMetKnife))
				reply(90, 24, 31);
			animate(7, 22, 33);
			changeFlag(kMetKnife);
			goTo(3054);
		}
	} else {
		say(81, topic.question);
		if (topic.answer != 255)
			reply(91, topic.answer, 33);
		switch (topic.question) {
		case 16:
			setFlag(kAskedKai);
			break;
		case 18:
			setFlag(kAskedAboutGrandpa);
			break;
		case 19:
			reply(91, 20, 33);
			break;
		case 22:
			say(81, 23);
			reply(91, 23, 33);
			say(81, 24);
			reply(91, 24, 33);
			if (has(kBogusLeg)) {
				say(81, 25);
				returnLegToKai();
				_page = 255;
			}
			break;
		case 26:
			// Kai turns to Knife and Brian leans back during their exchange.
			animate(5, 59, 65);
			animate(7, 6, 1, true);
			reply(91, 33, 33);
			for (uint i = 26; i < 30; ++i) {
				reply(71, i, 31);
				reply(91, i + 1, 33);
			}
			reply(71, 30, 31);
			animate(5, 65, 59);
			animate(7, 1, 6, true);
			reply(91, 31, 33);
			break;
		case 32:
			animate(5, 48, 34);
			changeFlag(kMetKai);
			goTo(3055);
			break;
		case 41:
			if (!has(kBogusLeg)) {
				say(81, 42);
				reply(91, 42, 33);
				setFlag(kHeardAboutLeg);
			}
			break;
		case 53:
			say(81, 54);
			reply(91, 54, 33);
			say(81, 55);
			reply(91, 55, 33);
			break;
		default:
			break;
		}
	}
}

void RunawayEngine::returnLegToKai() {
	say(22, 4);
	animate(5, 81, 88);
	animate(5, 89, 106, true);
	reply(22, 5, 33);
	animate(5, 107, 169, true);
	say(22, 6);
	reply(22, 7, 33);
	say(22, 8);
	reply(22, 9, 33);
	say(22, 10);
	queueTake(kBogusLeg);
	goTo(3182);
}

void RunawayEngine::drawSurferCove() {
	const uint tick = _roomTime / 60;
	if (_room->id == kKnifeTalk || _room->id == kKaiTalk) {
		if (flag(kTookRope))
			drawGraphic(3);
		if (flag(kTookTalc))
			drawGraphic(4);
		const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
		if (_room->id == kKnifeTalk) {
			drawGraphic(5);
			if (_animation == 7)
				drawGraphic(7, _animationFrame);
			else
				drawTalkingPose(7, 11, _speechColor == 31 ? mouth : 0, _npcBlink);
			drawBrian();
		} else if (_animation == 5 || (_heldAnimation == 5 && _heldFrame == 106)) {
			const uint kai = _animation ? _animationFrame : _heldFrame;
			uint brian = _npcFrame == 65 ? 1 : 6;
			if (kai >= 81) // Both actors use the same frame numbers for the handover.
				brian = kai;
			else if (_animationLast == 34)
				brian = 6 - MIN<uint>(5, 48 - kai);
			drawGraphic(5, kai);
			drawGraphic(7, brian);
		} else {
			// Brian holds Aolani up while Kai explains where to find the hut.
			const bool showingParrot = _heldAnimation == 7 && _heldFrame == 201;
			const bool leaving = _animation == 7 && _animationFrame >= 213;
			const uint kai = leaving ? 48 - MIN<uint>(14, _animationFrame - 213) : _npcFrame;
			const uint brian = showingParrot ? 202 : kai == 170 ? 170 : kai == 65 ? 1 : 6;
			if (kai < 48 || leaving)
				drawGraphic(5, kai);
			else
				drawTalkingPose(5, kai, _speechColor == 33 ? mouth : 0, _npcBlink);
			drawGraphic(7, _animation == 7 ? _animationFrame : brian + (!_npcSpeaking ? mouth : 0));
		}
		return;
	}

	const bool inFront = _position.y > 410;
	const uint bank = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	if (_entry == 3056 && !has(kGPS))
		drawGraphic(27);
	else if (has(kGPS))
		drawGraphic(28);
	if (flag(kTookTalc))
		drawGraphic(19);
	if (flag(kTookRope))
		drawGraphic(20);
	if (inFront) {
		drawGraphic(9, flag(kKnifeRiding));
		drawGraphic(7, _npcFrame);
	}
	drawGraphic(5, flag(kKaiInHut) ? 0 : 1 + tick % 33);
	// The curtain keeps swinging after Brian steps out of the hut.
	uint curtain = _overlayFrame;
	if (bank == 11 && frame >= 18)
		curtain = frame;
	else if (bank == 13 && frame >= 14)
		curtain = 81 + frame;
	drawGraphic(21, curtain);
	drawGraphic(23);
	if (bank == 11 || bank == 13 || bank == 24)
		drawGraphic(bank, frame);
	else
		drawBrian();
	if (_position.y < 270)
		drawGraphic(18);
	if (!inFront) {
		drawGraphic(9, flag(kKnifeRiding));
		drawGraphic(7, _npcFrame);
	}
	drawGraphic(15, tick);
	drawGraphic(4, 0, 0, 64 - _camera.y / 2);
	if (walkZone(_position) == 16)
		drawGraphic(26);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
