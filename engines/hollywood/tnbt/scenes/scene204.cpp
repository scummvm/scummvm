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


#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

enum {
	kComeInChunk = 5, kGoOutChunk, kFlyChunk, kVisitorChunk, kCameraChunk, kTakeCameraChunk, kLightsChunk, kFanChunk, kHatchChunk,
	kFetusChunk, kOnScaleChunk, kScaleChunk, kFishesChunk, kNearFishesChunk = 19, kTestChunk
};
enum { kDockSpot = 1, kProfessorFlySpot, kScaleSpot, kCameraSpot, kPortholeSpot, kConsoleSpot, kTableSpot, kTankSpot };
enum { kCalled, kWanted, kTesting, kHatchFrame, kHatchWanted, kFishes, kFishesFrame, kFishesTime };
// Dan while he talks to Professor Fly, that comes down from the ceiling.
enum { kVisitor, kFly };
// What Dan has to do in the talk.
enum { kGoOn, kStandUp, kSitDown, kLookAtTest };
static const uint kHatchClosed = 12;

// The test of Professor Fly has four pictures, each one with some wrong answers. Dan finds the right one in a poem.
static const struct Test {
	Flag done, poem, wrong;
	byte rightOption, firstVariant, rightVariant;
} tests[] = {
	{kTalkedToProfessorFly204_3, kTalkedToPoetOfPain203, kAsked204_96_10, 4, 10, 16},
	{kTalkedToProfessorFly204_4, kUsedClawWithBlackboard203, kAsked204_96_60, 3, 60, 64},
	{kTalkedToProfessorFly204_5, kUsedSaltAndLemonWithPoetOfPain203, kAsked204_96_70, 4, 70, 74},
	{kTalkedToProfessorFly204_6, kUsedSoulExtractorWithPoetOfPain203, kAsked204_96_80, 1, 80, 84}
};
enum { kFirstTestMenu = 5, kForgetTest = 19 };

class Scene204 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isFlyStill(vm) && isVisitorStill(vm); }
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static bool isVisitorStill(const NextBigThingEngine &vm);
	static bool isFlyStill(const NextBigThingEngine &vm);
	static void moveVisitor(NextBigThingEngine &vm, byte state);
	static void advanceVisitor(NextBigThingEngine &vm);
	static void moveFly(NextBigThingEngine &vm, byte state);
	static void advanceFly(NextBigThingEngine &vm);
	static void professorFlyAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void scaleAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void portholeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void consoleAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void tableAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void tankAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void setUpTests(NextBigThingEngine &vm);
	static void setUpFlyDialogue(NextBigThingEngine &vm);
	static void showTest(NextBigThingEngine &vm, byte menu);
	static void closeTest(NextBigThingEngine &vm);
	static void getOnScale(NextBigThingEngine &vm);
	static void breathe(NextBigThingEngine &vm);
	static void breatheOnScale(NextBigThingEngine &vm, bool surprised);
	static void breatheThroughLeaf(NextBigThingEngine &vm);
	static void comeThroughHatch(NextBigThingEngine &vm);
	static void goThroughHatch(NextBigThingEngine &vm);
	static bool becomeVolunteer(NextBigThingEngine &vm);
	static void leaveFly(NextBigThingEngine &vm);
	static void explainScale(NextBigThingEngine &vm, bool asks);
	static void meetFly(NextBigThingEngine &vm);
	static void callFly(NextBigThingEngine &vm);
	static void talkToFly(NextBigThingEngine &vm);
	static void flyReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 798, 959, 3, 0, 798, 959, 3}, {2, 1510, 892, 1, 0, 1510, 892, 1}
};

static const Scene204 kFlysShipScene;

const Room kScene204 = {
	kFlysShip, 3, {737, 0, 2678, 0}, {4}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kFlysShipScene
};

void Scene204::init(NextBigThingEngine &vm) const {
	// He sits down in front of the console, and moves now and then.
	static const AnimationState visitorStates[] = {
		{-1, -1, 0}, {0, 0, 1}, {124, 124, 2}, {120, 123, 2}, {123, 120, 1}, {1, 2, 6}, {3, 3, 7}, {2, 1, 1},
		{22, 25, 9}, {26, 26, 10}, {64, 66, 6}, {45, 52, 12}, {53, 53, 13}, {54, 61, 9}, {68, 73, 15}, {74, 74, 16},
		{112, 114, 6}, {93, 100, 18}, {101, 101, 19}, {103, 110, 15}, {116, 119, 21}, {119, 119, 21}
	};
	static const AnimationState flyStates[] = {
		{-1, -1, 0}, {0, 0, 1}, {1, 17, 4}, {110, 118, 1}, {18, 18, 3}, {37, 45, 4}, {47, 58, 4}, {60, 72, 4},
		{74, 81, 9}, {81, 81, 9}, {81, 74, 4}, {82, 82, 12}, {101, 108, 4}
	};
	vm._actors[kVisitor].setStates(visitorStates);
	vm._actors[kVisitor].set(0);
	vm._actors[kFly].setStates(flyStates);
	vm._map.change(RoomMap::kZone, 5, 0);
	vm._sceneValues[kFishesTime] = 200 + vm._random.getRandomNumber(399);
	vm._sceneValues[kHatchFrame] = vm._sceneValues[kHatchWanted] = kHatchClosed;
	vm._sceneValues[kCalled] = !vm._state.flags[kVisitedRoom204] || vm._way == 2;
	moveFly(vm, !vm._state.flags[kVisitedRoom204] ? 4 : vm._way == 2 ? 11 : 1);
	updateRoom(vm);
}

void Scene204::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	if (flags[kTookCamera204])
		vm._map.change(RoomMap::kHotspot, 4, 0);
	if (flags[kSeenTank204] > 1) {
		// Dan does not look at what is in the tank any more.
		vm._room.hotspots[kTankSpot].turnPoint = Common::Point(1334, 794);
		vm._room.hotspots[kTankSpot].nameVariant = 1;
	}
	if (flags[kAsked204_92_5] || flags[kAsked204_92_9])
		vm._room.hotspots[kScaleSpot].nameVariant = 1;
}

void Scene204::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	if (way == 1) {
		vm.placePlayer(Common::Point(798, 959), 3);
		if (!flags[kVisitedRoom204]) {
			++flags[kVisitedRoom204];
			vm._noises[0].stop();
			vm._noises[1].stop();
			vm.setNoise(2, 2, 0.2f, 0.3f);
			vm.playMovie("VB09");
			vm._noises[2].stop();
			vm.setNoise(0, 76, 0.06f, 0.5f);
			vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, 91, 0)));
			comeThroughHatch(vm);
			vm.walkToSpot(kProfessorFlySpot);
			vm.finishSpeech();
			talkToFly(vm);
		} else if (!atOnce) {
			comeThroughHatch(vm);
		}
		return;
	}
	if (way != 2) {
		vm.comeIn(way, atOnce);
		return;
	}
	// Dan brings a picture of the car.
	vm.placePlayer(vm._room.hotspots[kProfessorFlySpot].walkPoint, vm._room.hotspots[kProfessorFlySpot].facing);
	moveVisitor(vm, 6);
	vm.say(0, 30);
	vm.say(0, 31);
	vm.showGoal(9, TextStore::textId(vm._room.id, 0, 32));
	leaveFly(vm);
}

void Scene204::draw(NextBigThingEngine &vm) const {
	const byte state = vm._actors[kFly].state(), visitor = vm._actors[kVisitor].state();
	const bool flyTalks = vm._speaking && !vm.isPlayerTalking();
	if (!vm._state.flags[kTookCamera204])
		vm.drawAnimation(kCameraChunk, 0);
	vm.drawAnimation(kLightsChunk, vm._time / NextBigThingEngine::kFrameTime % 16);
	vm.drawAnimation(kFanChunk, vm._time / NextBigThingEngine::kFrameTime % 6);
	vm.drawAnimation(kHatchChunk, vm._sceneValues[kHatchFrame]);
	vm.drawAnimation(kFetusChunk, vm._time / NextBigThingEngine::kFrameTime % 48);
	if (vm._companion != kScaleChunk)
		vm.drawAnimation(kScaleChunk, 0);
	if (!vm._sceneValues[kFishesTime])
		vm.drawAnimation(kFishesChunk + vm._sceneValues[kFishes], vm._sceneValues[kFishesFrame]);
	vm.drawAnimation(kFlyChunk, vm._actors[kFly].frame() + (state == 4 || state == 11 ? vm.face(flyTalks) : 0));
	vm.drawAnimation(kNearFishesChunk, vm._time / NextBigThingEngine::kFrameTime % 200);
	if (visitor)
		vm.drawAnimation(kVisitorChunk, vm._actors[kVisitor].frame() +
			(visitor == 6 || visitor == 9 || visitor == 15 ? vm.face(vm.isPlayerTalking()) : 0));
	else
		vm.drawActor(false);
}

bool Scene204::isVisitorStill(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kVisitor].state();
	return state == 0 || state == 6 || state == 9 || state == 15 || state == 21;
}

bool Scene204::isFlyStill(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kFly].state();
	return state == 1 || state == 4 || state == 9 || state == 11;
}

void Scene204::moveVisitor(NextBigThingEngine &vm, byte state) {
	Actor &visitor = vm._actors[kVisitor];
	visitor.set(state);
	if (state == 6 || state == 9 || state == 15)
		visitor.pause(36 + vm._random.getRandomNumber(79));
	else if (state == 12 || state == 18)
		visitor.pause(6 + vm._random.getRandomNumber(19));
}

void Scene204::advanceVisitor(NextBigThingEngine &vm) {
	Actor &visitor = vm._actors[kVisitor];
	const byte state = visitor.state(), fly = vm._actors[kFly].state();
	const int wanted = vm._sceneValues[kWanted];
	switch (state) {
	case 0:
	case 21:
		return;
	case 1:
		// He sits down when Fly is near.
		if (wanted == kSitDown && (fly >= 4 || (fly == 2 && vm._actors[kFly].frame() > 9)))
			moveVisitor(vm, 5);
		return;
	case 2:
		if (wanted == kSitDown)
			moveVisitor(vm, 4);
		return;
	case 6:
	case 9:
	case 15: {
		if (vm.isPlayerTalking())
			return;
		if (wanted == kGoOn) {
			const uint roll = visitor.isPaused() ? 99 : vm._random.getRandomNumber(99);
			if (roll < 20)
				moveVisitor(vm, state == 6 ? (roll < 10 ? 8 : 14) : state + (roll < 10 ? 1 : 2));
		} else if (state != 6) {
			moveVisitor(vm, state + 1);
		} else if (wanted != kSitDown) {
			moveVisitor(vm, wanted == kStandUp ? 7 : 20);
		}
		return;
	}
	case 12:
	case 18:
		if (wanted != kGoOn || !visitor.isPaused())
			moveVisitor(vm, state + 1);
		return;
	default:
		break;
	}
	const uint frame = visitor.frame();
	visitor.advance();
	if (visitor.state() != state) {
		moveVisitor(vm, visitor.state());
		return;
	}
	if (frame == 122 && state == 3)
		vm.playEffect(87, 0.43f);
	if ((frame == 122 && state == 3) || (frame == 121 && state == 4) || (frame == 71 && state == 14) || (frame == 113 && state == 16))
		vm.playStep(0.43f, -1, true);
}

void Scene204::moveFly(NextBigThingEngine &vm, byte state) {
	vm._actors[kFly].set(state);
	if (state == 3)
		vm._sceneValues[kWanted] = kStandUp;
	else if (state == 4)
		vm._actors[kFly].pause(12 + vm._random.getRandomNumber(49));
}

void Scene204::advanceFly(NextBigThingEngine &vm) {
	static const struct {
		byte frame, sample;
		float volume;
	} noises[] = {{1, 70, 1}, {12, 71, 0.7f}, {38, 72, 0.6f}, {47, 73, 0.6f}, {60, 74, 1}, {110, 75, 1}};
	Actor &fly = vm._actors[kFly];
	const byte state = fly.state();
	const bool called = vm._sceneValues[kCalled];
	switch (state) {
	case 1:
		if (called)
			moveFly(vm, 2);
		break;
	case 4:
		if (!called) {
			moveFly(vm, 3);
		} else if (vm._sceneValues[kTesting]) {
			moveFly(vm, 8);
		} else if ((!vm._speaking || vm.isPlayerTalking()) && !fly.isPaused()) {
			const uint roll = vm._random.getRandomNumber(99);
			if (roll < 20)
				moveFly(vm, roll < 5 ? 5 : roll < 10 ? 6 : 7);
		}
		break;
	case 9:
		break;
	case 11:
		if (!called)
			moveFly(vm, 12);
		break;
	default:
		fly.advance();
		if (fly.state() != state)
			moveFly(vm, fly.state());
		break;
	}
	for (const auto &noise : noises) {
		if (noise.frame == fly.frame())
			vm.playEffect(noise.sample, 0.48f, noise.volume);
	}
}

void Scene204::advance(NextBigThingEngine &vm) const {
	advanceFly(vm);
	advanceVisitor(vm);
	int &hatch = vm._sceneValues[kHatchFrame];
	hatch += (hatch < vm._sceneValues[kHatchWanted]) - (hatch > vm._sceneValues[kHatchWanted]);
	// Now and then some fishes go by behind the window.
	int &frame = vm._sceneValues[kFishesFrame], &fishesTime = vm._sceneValues[kFishesTime];
	if (fishesTime) {
		--fishesTime;
	} else if (frame < (vm._sceneValues[kFishes] ? 38 : 58)) {
		++frame;
	} else {
		frame = 0;
		vm._sceneValues[kFishes] = vm._random.getRandomBit();
		fishesTime = 200 + vm._random.getRandomNumber(399);
	}
}

void Scene204::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kDockSpot:
		if (!vm._atOnce)
			goThroughHatch(vm);
		vm.enter(kPier, 2, vm._atOnce);
		break;
	case kProfessorFlySpot:
		professorFlyAction(vm, verb, item);
		break;
	case kScaleSpot:
		scaleAction(vm, verb, item);
		break;
	case kCameraSpot:
		if (verb == kLook) {
			vm.say(12, 0);
		} else {
			vm.animate(kTakeCameraChunk, 1, 4);
			vm.playStep(0.41f, -1, true);
			vm.animate(kTakeCameraChunk, 5, 6);
			flags[kTookCamera204] = 1;
			vm.take(kCamera, 13, 0);
			vm.say(13, 1);
			vm.say(13, 2);
			updateRoom(vm);
		}
		break;
	case kPortholeSpot:
		portholeAction(vm, verb, item);
		break;
	case kConsoleSpot:
		consoleAction(vm, verb, item);
		break;
	case kTableSpot:
		tableAction(vm, verb, item);
		break;
	case kTankSpot:
		tankAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene204::professorFlyAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (flags[kSeenProfessorFly204] < 2) {
				vm.say(2, ++flags[kSeenProfessorFly204]);
			} else {
				vm.say(2, 1 + vm._random.getRandomBit());
			}
		} else {
			talkToFly(vm);
		}
		break;
	case kLizsRecorder:
		vm.inventoryLine(51, 0);
		break;
	case kCamera:
		vm.say(6, 0);
		break;
	case kBelt:
	case kRope:
		vm.say(7, 0);
		break;
	default:
		vm.say(5, 0);
		break;
	}
}

void Scene204::scaleAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool known = flags[kAsked204_92_5] || flags[kAsked204_92_9];
	if (item == kLeaf) {
		if (known)
			breatheThroughLeaf(vm);
		else
			vm.speak(TextStore::textId(0, 53, 0));
	} else if (item) {
		vm.inventoryLine(53, 0);
	} else if (verb == kLook) {
		vm.say(8, !known ? 0 : flags[kUsedLeafWithScale204] ? 3 : flags[kUsedScale204] ? 2 : 1);
		flags[kSeenScale204] = 1;
	} else if (!known) {
		vm.say(9, 0);
	} else if (!flags[kUsedLeafWithScale204]) {
		vm.say(9, flags[kUsedScale204] ? 5 : 1);
		vm.walkToSpot(kScaleSpot);
		breatheOnScale(vm, !flags[kUsedScale204]);
		vm.walkTo(2642, 935);
		if (!flags[kUsedScale204]) {
			vm.say(9, 4);
			flags[kUsedScale204] = 1;
		}
	} else if (flags[kUsedScale204] < 2) {
		vm.say(9, 6);
		vm.say(9, 7);
		flags[kUsedScale204] = 2;
		vm.say(9, 8);
	} else {
		vm.say(9, 7);
	}
}

void Scene204::portholeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	const byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(14, vm._random.getRandomBit());
		else
			vm.say(15, 0);
		break;
	case kClaw:
		vm.say(16, !flags[kUsedClawWithBlackboard203] ? 0 : 1);
		break;
	case kBat:
		vm.say(17, 0);
		break;
	case kCamera:
		vm.say(18, 0);
		break;
	case kSoulExtractor:
		vm.say(19, 0);
		break;
	default:
		break;
	}
}

void Scene204::consoleAction(NextBigThingEngine &vm, Verb verb, byte item) {
	const byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(20, !flags[kAsked204_92_0] ? 0 : flags[kTalkedToProfessorFly204] < 4 ? 1 : 2);
		else
			vm.say(21, !flags[kAsked204_92_0] ? 0 : flags[kTalkedToProfessorFly204] < 4 ? 1 : 2);
		break;
	case kBat:
		if (!flags[kAsked204_92_0])
			vm.say(21, 0);
		else if (flags[kTalkedToProfessorFly204] < 4)
			vm.say(22, 0);
		else
			vm.say(21, 2);
		break;
	case kBaseballCard:
		vm.say(23, 0);
		break;
	default:
		break;
	}
}

void Scene204::tableAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	if (item) {
		vm.say(26, 0);
	} else if (verb == kUse) {
		vm.say(25,
			flags[kUsedTable204] < 2 ? flags[kUsedTable204]++ : vm._random.getRandomNumber(flags[kVisitedRoom203] < 2 ? 1 : 2));
	} else {
		const uint line = flags[kSeenTable204] && flags[kVisitedRoom203] == 2 ? vm._random.getRandomBit() * 2 : 0;
		flags[kSeenTable204] = 1;
		vm.say(24, line);
		if (!line && flags[kUsedCameraWithFalconSpirit201])
			vm.say(24, 1);
	}
}

void Scene204::tankAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kSeenTank204]) {
				++flags[kSeenTank204];
				vm.say(27, 0);
			} else if (flags[kSeenTank204] == 1) {
				vm.say(27, 1);
				++flags[kSeenTank204];
				updateRoom(vm);
				vm.turnPlayer(vm.facingSpot(kTankSpot));
				vm.say(27, 2);
			} else {
				vm.say(27, 3);
			}
		} else {
			vm.say(28, 0);
		}
		break;
	case kCamera:
		vm.say(29, 0);
		break;
	case kBelt:
		vm.say(31, 0);
		break;
	case kSoulExtractor:
		vm.say(32, 0);
		break;
	default:
		vm.say(30, 0);
		break;
	}
}

void Scene204::setUpTests(NextBigThingEngine &vm) {
	// First come the pictures that Dan can already answer. Each right answer leads to the next picture.
	const byte *flags = vm._state.flags;
	Common::Array<byte> order;
	for (uint ready = 2; ready--;) {
		for (uint i = 0; i < ARRAYSIZE(tests); ++i) {
			if (!flags[tests[i].done] && (flags[tests[i].poem] > 0) == (ready == 1))
				order.push_back(i);
		}
	}
	const uint first = order.empty() ? 0 : kFirstTestMenu + order[0];
	if (!flags[kAsked204_92_0])
		vm._dialogue.setOption(0, 0, true, first, 92, 0, 93, 1);
	else
		vm._dialogue.setOption(0, 1, true, first, 92, 1);
	for (uint i = 0; i < order.size(); ++i) {
		const Test &test = tests[order[i]];
		const uint menu = kFirstTestMenu + order[i];
		uint wrong = 0, hidden = flags[test.poem] ? 2 : 1;
		for (uint option = 0; option < 5; ++option) {
			if (option != test.rightOption)
				vm._dialogue.setOption(menu, option, true, 0, 96, test.firstVariant + wrong++, 97, 14);
			else if (flags[test.poem])
				vm._dialogue.setOption(menu, option, true, i + 1 < order.size() ? kFirstTestMenu + order[i + 1] : 0, 96,
					test.rightVariant, 97, 17);
		}
		vm._dialogue.setOption(menu, kForgetTest, true, 0, 96, 18);
		// Not all the wrong answers are there.
		while (hidden) {
			const uint option = vm._random.getRandomNumber(4);
			if (option != test.rightOption && vm._dialogue.isVisible(menu, option)) {
				vm._dialogue.hideOption(menu, option);
				--hidden;
			}
		}
	}
}

void Scene204::setUpFlyDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool tested = flags[kTalkedToProfessorFly204] >= 4, old = flags[kUsedLeafWithScale204], photo = flags[kUsedCameraWithFalconSpirit201];
	const uint passed = tested + old + photo;
	vm._dialogue.clear();
	if (!tested)
		setUpTests(vm);
	if (!old) {
		if (flags[kAsked204_92_5] || flags[kAsked204_92_9])
			vm._dialogue.setOption(0, 4, true, 0, 92, 10, 93, 7);
		else if (!flags[kSeenScale204])
			vm._dialogue.setOption(0, 2, true, 0, 92, 5, 93, 5);
		else
			vm._dialogue.setOption(0, 3, true, 0, 92, 9);
	}
	if (!photo) {
		if (!flags[kAsked204_92_15])
			vm._dialogue.setOption(0, 5, true, 0, 92, 15, 93, 15);
		else
			vm._dialogue.setOption(0, 6, true, 0, 92, 16, 93, 16);
	}
	vm._dialogue.setOption(0, 7, true, 4, 92, 17);
	if (flags[kChapter2Phase] < 2) {
		if (passed)
			vm._dialogue.setOption(0, 8, true, 2, 92, 20, 93, 20);
		if (passed > 1)
			vm._dialogue.setOption(0, 9, true, 0, 92, 21, 93, 22);
	} else {
		vm._dialogue.setOption(0, 9, true, 0, 92, 21, 93, 22);
		if (!flags[kAsked204_92_23])
			vm._dialogue.setOption(0, 10, true, 0, 92, 23, 93, 23);
	}
	vm._dialogue.setOption(0, 18, false, Dialogue::kEnd, 92, 40);
	vm._dialogue.setOption(0, 19, false, Dialogue::kEnd, 92, 41);
	vm._dialogue.showOption(0,
		flags[kTalkedToProfessorFly204_2] < 2 ? 18 + flags[kTalkedToProfessorFly204_2] : 18 + vm._random.getRandomBit());

	vm._dialogue.setOption(2, 0, true, 2, 94, 0, 95, 0);
	if (!old)
		vm._dialogue.setOption(2, 1, true, 2, 94, 1, 95, 1);
	if (!tested) {
		if (vm._random.getRandomBit())
			vm._dialogue.setOption(2, 2, true, 2, 94, 3, 95, 3);
		else
			vm._dialogue.setOption(2, 3, true, 2, 94, 4, 95, 4);
	}
	if (!photo)
		vm._dialogue.setOption(2, 4, true, 3, 94, 5, 95, 5);
	vm._dialogue.setOption(2, 5, true, 0, 96, 7);
	for (uint i = 0; i < 4; ++i)
		vm._dialogue.setOption(3, i, true, 3, 94, 10 + i, 95, 10 + i);
	vm._dialogue.setOption(3, 4, true, 2, 94, 14);
	vm._dialogue.setOption(4, 0, true, 4, 94, 20, 95, 20);
	for (uint i = 1; i < 9; ++i)
		vm._dialogue.setOption(4, i, false, 4, 94, 20 + i, 95, 20 + i);
	vm._dialogue.setOption(4, 9, false, 4, 94, 29, 95, 20);
	for (uint i = 0; i < 4; ++i)
		vm._dialogue.setOption(4, 10 + i, true, 4, 94, 40 + i, 95, 40 + i);
	vm._dialogue.setOption(4, 14, true, 0, 94, 44);
}

void Scene204::showTest(NextBigThingEngine &vm, byte menu) {
	if (menu >= kFirstTestMenu && !vm.loadPicture(vm._archive, kTestChunk + menu - kFirstTestMenu, vm._closeup))
		vm.fail("Cannot load a picture of the test");
	vm.say(97, vm._state.flags[kTalkedToProfessorFly204]);
	vm.say(97, 4);
}

void Scene204::closeTest(NextBigThingEngine &vm) {
	vm._closeup.free();
	vm._sceneValues[kTesting] = 0;
	vm._sceneValues[kWanted] = kGoOn;
	moveFly(vm, 4);
	moveVisitor(vm, 6);
}

void Scene204::getOnScale(NextBigThingEngine &vm) {
	vm.animate(kOnScaleChunk, 1, 7, kScaleChunk);
	vm.playEffect(79, 0.78f, 0.5f);
	vm.animate(kOnScaleChunk, 8, 13, kScaleChunk);
	vm.playEffect(80, 0.8f, 0.5f);
	vm.animate(kOnScaleChunk, 14, 26, kScaleChunk);
}

void Scene204::breathe(NextBigThingEngine &vm) {
	vm.animate(kOnScaleChunk, 47, 50, kScaleChunk);
	vm.playEffect(81, 0.8f);
	vm.animate(kOnScaleChunk, 51, 59, kScaleChunk);
	vm.playEffect(82, 0.8f);
	vm.animate(kOnScaleChunk, 60, 70, kScaleChunk);
	vm._noises[0].setSide(0.5f);
}

void Scene204::breatheOnScale(NextBigThingEngine &vm, bool surprised) {
	getOnScale(vm);
	breathe(vm);
	vm.playMovie("VB12");
	vm.hold(kOnScaleChunk, 26, kScaleChunk, true);
	if (surprised)
		vm.say(9, 2);
	vm.say(9, 3);
	vm.animate(kOnScaleChunk, 25, 10, kScaleChunk);
	vm.playStep(0.78f);
	vm.animate(kOnScaleChunk, 9, 1, kScaleChunk);
	vm.playStep(0.76f);
	vm.animate(kOnScaleChunk, 0, 0, kScaleChunk);
}

void Scene204::breatheThroughLeaf(NextBigThingEngine &vm) {
	vm.removeItem(kLeaf);
	if (vm._state.flags[kUsedScale204]) {
		vm.say(10, 0);
		vm.walkToSpot(kScaleSpot);
	} else {
		vm.say(10, 10);
		vm.walkToSpot(kScaleSpot);
		breatheOnScale(vm, true);
		vm.say(9, 4);
		vm.say(10, 11);
	}
	getOnScale(vm);
	vm.animate(kOnScaleChunk, 71, 89, kScaleChunk);
	vm.playEffect(83, 0.82f);
	vm.animate(kOnScaleChunk, 90, 107, kScaleChunk);
	vm.playEffect(84, 0.81f);
	vm.animate(kOnScaleChunk, 108, 147, kScaleChunk);
	vm.playEffect(85, 0.8f);
	vm.animate(kOnScaleChunk, 148, 152, kScaleChunk);
	vm.playEffect(86, 0.8f);
	vm.animate(kOnScaleChunk, 153, 162, kScaleChunk);
	breathe(vm);
	vm.playMovie("VB13");
	vm._playerHidden = true;
	vm.say(10, 24);
	vm._playerHidden = false;
	vm.placePlayer(vm._room.hotspots[kProfessorFlySpot].walkPoint, vm._room.hotspots[kProfessorFlySpot].facing);
	vm._sceneValues[kWanted] = kGoOn;
	vm._sceneValues[kCalled] = 1;
	moveVisitor(vm, 6);
	moveFly(vm, 4);
	vm.say(10, 1);
	vm.say(10, 2);
	vm._state.flags[kUsedLeafWithScale204] = 1;
	vm.showGoal(10, TextStore::textId(vm._room.id, 10, 3));
	vm.say(10, 4);
	vm.say(10, 5);
	leaveFly(vm);
}

void Scene204::comeThroughHatch(NextBigThingEngine &vm) {
	vm._sceneValues[kHatchFrame] = vm._sceneValues[kHatchWanted] = 0;
	vm.animate(kComeInChunk, 1, 4);
	vm.playStep(0.23f, 4);
	vm.animate(kComeInChunk, 5, 12);
	vm.playStep(0.17f, 0);
	vm.animate(kComeInChunk, 13, 13);
	vm._sceneValues[kHatchWanted] = kHatchClosed;
	vm.playEffect(78, 0.16f, 0.6f);
	vm.animate(kComeInChunk, 14, 18);
	vm.playStep(0.22f, 0);
	vm.animate(kComeInChunk, 19, 21);
	while (vm.running() && vm._sceneValues[kHatchFrame] != kHatchClosed) {
		vm.poll(false);
		vm.tick();
	}
}

void Scene204::goThroughHatch(NextBigThingEngine &vm) {
	vm._sceneValues[kHatchWanted] = 0;
	vm.playEffect(77, 0.2f, 0.6f);
	vm.animate(kGoOutChunk, 1, 5);
	vm.playStep(0.23f, 0);
	vm.animate(kGoOutChunk, 6, 11);
	vm.playStep(0.2f, 4);
	vm.animate(kGoOutChunk, 12, 16);
	vm.playStep(0.18f, 4);
	vm.animate(kGoOutChunk, 17, 23);
	vm.playStep(0.16f, 4);
	vm.animate(kGoOutChunk, 24, 32);
}

bool Scene204::becomeVolunteer(NextBigThingEngine &vm) {
	// Dan has passed the three tests.
	byte *flags = vm._state.flags;
	if (flags[kChapter2Phase] != 1 || !flags[kUsedLeafWithScale204] || !flags[kUsedCameraWithFalconSpirit201] || flags[kTalkedToProfessorFly204] != 4)
		return false;
	vm.say(0, 33);
	vm.say(0, 34);
	flags[kFlyTests204] = 4;
	vm.showGoal(8, TextStore::textId(vm._room.id, 0, 35));
	vm.playMovie("VB20");
	flags[kChapter2Phase] = 2;
	vm.showGoal(12, TextStore::textId(vm._room.id, 0, 41));
	vm._inConversation = false;
	vm._sceneValues[kCalled] = vm._sceneValues[kTesting] = 0;
	vm._sceneValues[kWanted] = kGoOn;
	moveFly(vm, 1);
	moveVisitor(vm, 0);
	vm.placePlayer(Common::Point(1708, 1079), 7, 3);
	vm.walkTo(1538, 978, 7);
	return true;
}

void Scene204::leaveFly(NextBigThingEngine &vm) {
	if (becomeVolunteer(vm))
		return;
	vm._sceneValues[kCalled] = 0;
	moveVisitor(vm, 7);
	vm.waitForActor(kVisitor, 1);
	moveVisitor(vm, 0);
}

void Scene204::explainScale(NextBigThingEngine &vm, bool asks) {
	// Everybody looks at the scale, in the corner of the ship.
	const uint kPanTime = 1000;
	const Common::Point corner = vm._camera;
	vm.panCamera(Common::Point(vm._room.scrolling.right, corner.y), kPanTime);
	if (asks) {
		vm.say(92, 6);
		vm.say(93, 6);
	}
	vm.say(93, 7);
	vm.panCamera(corner, kPanTime);
	vm.say(92, 8);
	vm.say(93, 8);
}

void Scene204::meetFly(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	moveVisitor(vm, 5);
	vm.waitForActor(kVisitor, 6);
	vm.say(90, 0);
	vm.say(91, 1);
	vm.say(90, 1);
	vm.say(91, 2);
	vm.say(90, 2);
	vm.say(91, 3);
	vm._noises[0].stop();
	vm._musics[kShipMusic].leave();
	vm.playMovie("VB19");
	vm.playNoise(0, 76, 0.06f, 0.5f);
	vm.resumeMusic(kShipMusic, kMusicVolume, 0.5f, 4000);
	vm.showGoal(8, TextStore::textId(vm._room.id, 90, 20));
	vm.say(90, 30);
	vm.say(91, 30);
	vm.say(90, 31);
	vm.say(91, 31);
	vm.say(91, 32);
	// He explains his three tests.
	for (uint i = 0; i < 3; ++i) {
		flags[kFlyTests204] = i + 1;
		vm.showGoal(9 + i, TextStore::textId(vm._room.id, 90, 40 + i));
	}
}

void Scene204::callFly(NextBigThingEngine &vm) {
	moveVisitor(vm, 3);
	vm.waitForActor(kVisitor, 2);
	vm.wait(2000);
	if (vm._state.flags[kTalkedToProfessorFly204_2] == 1)
		vm.say(91, 40);
	vm._sceneValues[kWanted] = kSitDown;
	vm._sceneValues[kCalled] = 1;
	vm.waitForActor(kFly, 4);
	vm.say(91, 41);
	vm.waitForActor(kVisitor, 6);
	vm._sceneValues[kWanted] = kGoOn;
}

void Scene204::talkToFly(NextBigThingEngine &vm) {
	byte &count = vm._state.flags[kTalkedToProfessorFly204_2];
	setUpFlyDialogue(vm);
	vm._sceneValues[kTesting] = 0;
	vm._sceneValues[kWanted] = kGoOn;
	if (!count)
		meetFly(vm);
	else
		callFly(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			if (vm._sceneValues[kTesting])
				closeTest(vm);
			vm.say(92, vm._dialogue.isVisible(0, 18) ? 40 : 41);
			break;
		}
		flyReply(vm, vm._dialogue.menu(), option);
		if (vm._state.room != kFlysShip || becomeVolunteer(vm))
			return;
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._sceneValues[kCalled] = 0;
	vm._sceneValues[kWanted] = kSitDown;
	if (!count || vm._random.getRandomNumber(99) < 25) {
		vm.waitForActor(kFly, 1);
		vm.say(93, 42);
	}
	if (count < 2)
		++count;
	vm.waitForActor(kVisitor, 1);
	moveVisitor(vm, 0);
}

void Scene204::flyReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	if (menu >= kFirstTestMenu) {
		const Test &test = tests[menu - kFirstTestMenu];
		if (option == test.rightOption) {
			flags[test.done] = 1;
			if (++flags[kTalkedToProfessorFly204] < 4) {
				showTest(vm, vm._dialogue.option(option).nextMenu);
			} else {
				vm.say(97, 90);
				vm.showGoal(11, TextStore::textId(vm._room.id, 97, 91));
				closeTest(vm);
			}
		} else {
			if (option != kForgetTest && flags[test.wrong] < 2) {
				++flags[test.wrong];
				vm.say(97, 15);
			}
			closeTest(vm);
		}
		return;
	}
	switch (menu * 100 + option) {
	case 0:
	case 1:
		flags[kAsked204_92_0] = 1;
		vm._sceneValues[kWanted] = kLookAtTest;
		vm._sceneValues[kTesting] = 1;
		vm.waitForActor(kFly, 9);
		vm.waitForActor(kVisitor, 21);
		showTest(vm, vm._dialogue.option(option).nextMenu);
		break;
	case 2:
		explainScale(vm, true);
		flags[kAsked204_92_5] = 1;
		break;
	case 3:
		explainScale(vm, false);
		flags[kAsked204_92_9] = 1;
		break;
	case 5:
		flags[kAsked204_92_15] = 1;
		break;
	case 10:
		// The booth goes to the storeroom, and Dan with it.
		vm.say(92, 24);
		vm.say(93, 24);
		vm.say(92, 25);
		vm._noises[0].fadeOut(1500);
		vm._musics[kShipMusic].leave();
		vm.playMovie("VB21");
		flags[kAsked204_92_23] = 1;
		vm.enter(kStoreroom, 2);
		break;
	case 201:
		if (!flags[kAsked204_94_1]) {
			vm.say(95, 2);
			++flags[kAsked204_94_1];
		}
		break;
	case 204:
		vm.say(94, 6);
		break;
	case 400:
	case 401:
	case 402:
	case 403:
	case 404:
	case 405:
	case 406:
	case 407:
	case 408:
		vm._dialogue.showOption(4, option + 1);
		break;
	case 409:
		vm._dialogue.showOption(4, 1);
		break;
	default:
		break;
	}
}

void Scene204::startRoomSound(NextBigThingEngine &vm) const {
	if (!vm._state.flags[kVisitedRoom204])
		return;
	vm._noises[2].stop();
	vm.setNoise(0, 76, 0.06f, 0.5f);
}

void Scene204::advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const {
	vm.keepMusic(kShipMusic, 17, 0.7f, elapsed);
	vm._noises[0].setSide(0.45f - 0.4f * vm._camera.x / 1248);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
