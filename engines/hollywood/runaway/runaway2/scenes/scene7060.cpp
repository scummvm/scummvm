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
#ifdef USE_BINK
#include "video/bink_decoder.h"
#endif

namespace Hollywood {
namespace Runaway2 {
namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ROOM", {1115, 650}, {1115, 650}, 301, 302, 0, 3, 4, 4, "GO TO THE #"},
	{"BALL", {643, 415}, {657, 480}, 303, 304, 0, 0, 1, 2, "MOVE #"},
	{"SLOT", {739, 482}, {713, 470}, 305, 306, 0, 0, 1, 2, "PUT HAND IN SLOT"},
	{"BLACK HOLE", {643, 415}, {660, 370}, 307, 308, 0, 1, 1, 2, "PUT HAND IN BLACK HOLE"},
	{"BLACK HOLE", {643, 415}, {570, 380}, 309, 310, 0, 1, 1, 2, "PUT HAND IN BLACK HOLE"},
	{"BALL", {}, {622, 480}, 303, 304, 0, 0, 1, 2, "MOVE #"},
};

const ItemAction kItems[] = {
	{kCatalyzingGlove, 2, 317, nullptr},
	{kCatalyzingGlove, 6, 317, nullptr},
	{kCard, 3, 313, "PUT # IN @"},
	{kMarbles, 2, 311, "PUT MARBLES INTO THE HOLES IN THE BALL"},
	{kMarbles, 6, 311, "PUT MARBLES INTO THE HOLES IN THE BALL"},
	{kDuctTape, 3, 315, "TAPE UP THE SLOT"},
	{kWorkGlove, 2, 317, nullptr},
	{kWorkGlove, 6, 317, nullptr},
	{kStrongBag, 2, 312, "PUT @ IN #"},
	{kStrongBag, 6, 312, "PUT @ IN #"},
	{kSocketCam, 3, 1, "PUT # INTO @"},
	{kNoItem, 3, 314, "PUT # INTO @"},
};

const Topic kTopics[] = {
	{0, 0, 0, 0, 0, false, true},
	{0, 1, 0, 2, 2, false, true},
	{0, 2, 0, 3, 3, false, true},
	{0, 3, 0, 10, 10, false, true},
	{0, 4, 0, 12, 12, false, true},
	{0, 5, 0, 13, 13, false, true},
	{0, 6, 0, 15, 15, false, true},
	{0, 7, 255, 20, 20, true, true},
	{0, 8, 0, 23, 23, false, true},
	{0, 9, 255, 24, 24, true, false},
};

void useCard(RunawayEngine &vm) {
	const byte times = vm.flag(kUsedCard);
	if (times < 2)
		vm.say(13, times ? 3 : 0);
	vm.approach(739, 482, 7);
	vm.movie(!times ? 481 : vm.flag(kPlacedMarbles) ? 483 : 482);
	vm.changeFlag(kCubeOpen);
	if (!times) {
		vm.approach(739, 482, 4);
		vm.say(13, 1);
		vm.approach(660, 415, 4);
		vm.say(13, 2);
	} else if (times == 1) {
		vm.say(13, 4);
	}
	vm.setFlag(kUsedCard, times ? 2 : 1);
}

void useGlove(RunawayEngine &vm) {
	if (!vm.flag(kCubeOpen) || !vm.flag(kPlacedMarbles)) {
		vm.say(17, vm.flag(kCubeOpen));
		return;
	}
	if (!vm.has(kCatalyzingGlove)) {
		vm.say(17, 8);
		return;
	}
	if (!vm.flag(kTriedGlove))
		vm.say(17, 2);
	vm.approach(643, 415, 7);
	vm.animate(23, 1, 26);
	vm.movie(50);
	vm.changeFlag(kUsedBall);
	if (vm.has(kAmoebaChart)) {
		if (vm.flag(kTriedGlove) < 2)
			vm.say(17, 7);
		vm.setFlag(kTriedGlove, 2);
		vm.converse();
	} else if (!vm.flag(kTriedGlove)) {
		vm.say(17, 3);
		vm.animate(25, 0, 68);
		vm.animate(25, 69, 113, true);
		vm.say(17, 4);
		vm.approach(643, 415, 4);
		vm.say(17, 5);
		vm.setFlag(kTriedGlove);
	} else {
		vm.say(17, 6);
	}
}

bool performAction(RunawayEngine &vm, uint action) {
	switch (action) {
	case 301:
		vm.say(1);
		break;
	case 302:
		vm.goTo(7022);
		break;
	case 303:
		vm.say(3, vm.flag(kPlacedMarbles) ? 2 + vm.flag(kTriedGlove) : vm.randomVariant(2));
		break;
	case 304:
		if (!vm.flag(kCubeOpen)) {
			switch (vm.flag(kTriedBall) ? vm.randomVariant(3) : 0) {
			case 0: vm.say(4); break;
			case 1: vm.sayGlobal(5); break;
			case 2: vm.sayGlobal(6, vm.randomVariant(2)); break;
			}
			vm.setFlag(kTriedBall);
		} else if (!vm.flag(kPlacedMarbles)) {
			vm.say(4, vm.flag(kTriedBareBall) ? 9 : 1);
			vm.approach(643, 415, 7);
			vm.animate(21, 1, 82);
			vm.setPosition(643, 415, 7);
			vm.say(4, vm.flag(kTriedBareBall) && vm.randomVariant(2) ? 10 : 2);
			vm.setFlag(kTriedBareBall);
		} else {
			const bool first = !vm.has(kAmoebaChart) && !vm.flag(kLiftedBall);
			vm.say(4, vm.has(kAmoebaChart) ? 7 + vm.randomVariant(2) : first ? 3 : 6);
			vm.approach(643, 415, 7);
			vm.animate(19, 1, 11);
			vm.delay(first ? 1000 : 800);
			vm.say(4, 4);
			if (first) {
				vm.delay(1500);
				vm.say(4, 5);
			}
			vm.animate(19, 11, 1);
			vm.setFlag(kLiftedBall);
		}
		break;
	case 305:
		vm.say(5, (vm.flag(kUsedCard) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 306:
		vm.say(6, vm.templeActions().slot);
		vm.setFlag(kTriedSlot);
		break;
	case 307:
		vm.say(7, vm.has(kAmoebaChart));
		break;
	case 308: {
		const bool first = !vm.flag(kTriedPointA);
		const bool joke = !first && vm.randomVariant(2);
		if (!joke)
			vm.say(8, first ? 0 : 3);
		vm.animate(25, 115, 133);
		vm.animate(25, 134, 170, true);
		vm.say(8, first ? 1 : joke ? 7 : 4 + vm.randomVariant(3));
		vm.animate(25, 132, 131);
		vm.effect(67);
		vm.animate(25, 130, 115);
		vm.setPosition(643, 415, 7);
		if (first || joke)
			vm.say(8, first ? 2 : 8);
		vm.setFlag(kTriedPointA);
		break;
	}
	case 309:
		if (vm.has(kAmoebaChart)) {
			vm.say(9, 2);
		} else if (vm.randomVariant(2)) {
			vm.say(9, 1);
		} else {
			vm.sayGlobal(2);
			vm.delay(1000);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(9);
		}
		break;
	case 310:
		vm.animate(29, 1, 25);
		vm.animate(29, 9, 1);
		vm.setPosition(643, 415, 7);
		vm.say(10, vm.has(kAmoebaChart) ? 2 : vm.flag(kTriedPointB) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedPointB);
		break;
	case 311:
		if (!vm.flag(kCubeOpen)) {
			vm.say(11);
			break;
		}
		vm.approach(643, 415, 7);
		vm.say(11, 1);
		vm.animate(17, 1, 64);
		vm.movie(49);
		vm.queueTake(kMarbles);
		vm.changeFlag(kPlacedMarbles);
		vm.setPosition(643, 415, 7);
		vm.say(11, 4);
		break;
	case 312:
		vm.say(12);
		if (!vm.flag(kCubeOpen)) {
			vm.delay(1000);
			vm.say(12, 1);
		}
		break;
	case 313:
		useCard(vm);
		break;
	case 314: {
		const uint choice = vm.randomVariant(100);
		if (choice < 66)
			vm.say(14, choice < 33 ? 0 : 1);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	}
	case 315:
		vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 317:
		useGlove(vm);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

const Room kScene7060 = {
	// The extra 100 pixels on the right and bottom are for Brian's offscreen walk.
	kBallRoom, 1124, 700, 33, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics), performAction
};

void RunawayEngine::enterBallRoom(uint entry) {
	if (entry == 7060) {
		setPosition(739, 482, 7);
		return;
	}
	if (entry == 7062) {
		if (flag(kGotProbes) && !has(kProbes)) {
			setPosition(643, 415, 7);
			say(0, 7);
			queueTake(kCatalyzingGlove);
			animate(25, 125, 125);
			effect(67);
			animate(25, 124, 115);
			setPosition(643, 415, 7);
			say(0, 8);
			receive(kProbes, 0, 9);
			approach(643, 415, 4);
			say(0, 10);
		} else {
			setPosition(685, 391, 7);
			animate(31, 0, 25);
			setPosition(685, 391, 7);
			if (flag(kCoveVisits) == 1)
				say(0, 4);
			if (flag(kCoveQuestion)) {
				if (flag(kCoveVisits) == 1)
					delay(600);
				say(0, flag(kCoveVisits) == 1 ? 5 : 6);
			}
		}
		return;
	}
	_position = Common::Point(1115, 650);
	_facing = 7;
	if (!flag(kVisitedBallRoom)) {
		if (!flag(kVisitedCrypt)) {
			sayGlobal(_restoredContent && randomVariant(2) ? 220 : 234);
			delay(1000);
		}
		say(0);
		approach(739, 482, 7);
		say(0, 1);
		animate(15, 145, 212);
		setPosition(739, 482, 7);
		say(0, 2);
		setFlag(kVisitedBallRoom);
	} else {
		if (flag(kVisitedBallRoom) == 1 && flag(kUsedCard) == 1) {
			say(0, 3);
			setFlag(kVisitedBallRoom, 2);
		}
		if (flag(kCoveVisits) == 2)
			setFlag(kOperationDone);
		approach(820, 475, 7);
	}
}

void RunawayEngine::chooseDestination(const Topic &topic) {
	switch (topic.question) {
	case 20:
		if (flag(kCoveVisits) == 2 && !flag(kOperationDone)) {
			say(80, 30);
			break;
		}
		say(80, !flag(kCoveVisits) ? 20 : flag(kCoveVisits) == 1 ? 22 : 31);
		movie(504);
		if (flag(kCoveVisits) < 2)
			effect(59);
		animate(27, 0, 0);
		delay(24 * 80);
		animate(27, 1, 4);
		delay(12 * 80);
		if (!flag(kCoveVisits)) {
			say(80, 25);
			say(80, 21);
		}
		animate(27, 16, 39);
		goTo(7120);
		return;
	case 24:
		say(80, 24);
		movie(504);
		return;
	case 3: case 10: {
		const Flag attempted = topic.question == 3 ? kTriedCamp : kTriedCage;
		say(80, flag(attempted) ? 4 : topic.question);
		say(80, topic.question == 3 ? 5 : 11);
		setFlag(attempted);
		break;
	}
	default:
		say(80, topic.question);
		if (topic.question == 0 || topic.question == 13)
			say(80, topic.question + 1);
		break;
	}
	converse(255);
}

void RunawayEngine::drawBallRoom() {
	// Brian's first line on returning with the probes plays in darkness.
	if (_entry == 7062 && flag(kGotProbes) && !has(kProbes) && has(kCatalyzingGlove)) {
		_screen.fillRect(Common::Rect(0, kRunawayViewportTop, _screen.w, kRunawayViewportTop + kRunawayViewportHeight), 0);
		return;
	}
#ifdef USE_BINK
	// The centre section of the glove close-up loops while the player picks a destination.
	if (_gloveMovie) {
		if (_gloveMovie->endOfVideo()) {
			_gloveFrame = nullptr;
			if (!_gloveMovie->seekToFrame(0)) {
				_error = Common::Error(Common::kReadingFailed, "Cannot repeat the Runaway 2 glove movie");
				return;
			}
		}
		if (!_gloveFrame || _gloveMovie->needsUpdate())
			_gloveFrame = _gloveMovie->decodeNextFrame();
		if (!_gloveFrame) {
			_error = Common::Error(Common::kReadingFailed, "Cannot decode the Runaway 2 glove movie");
			return;
		}
		_screen.copyRectToSurface(*_gloveFrame, 0, kRunawayViewportTop, Common::Rect(_gloveFrame->w, _gloveFrame->h));
		return;
	}
#endif
	if (flag(kUsedBall)) {
		drawGraphic(13, 39 + oscillatingFrame(_npcFrame, 38));
		drawGraphic(11, _overlayFrame);
	}
	drawActor();
	drawGraphic(10);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
