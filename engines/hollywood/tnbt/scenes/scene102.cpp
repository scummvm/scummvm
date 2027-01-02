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
#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

enum { kTorchesChunk = 5, kTalkChunk = 8, kRobotChunk, kTobbyChunk, kTobbyFrontChunk };
enum { kCarSpot = 1, kDoorSpot, kRobotSpot, kDoghouseSpot, kWindowSpot, kTheaterSpot };
enum { kRobotActor };
// The robot sleeps on the ground until somebody talks to it. Then it listens from there, or it gets up.
enum RobotState { kRobotSleeps, kRobotWakes, kRobotLiesDown, kRobotListens, kRobotRises, kRobotStands, kRobotSinks, kRobotSways };

class Scene102 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override;
	void runDialogueEvent(NextBigThingEngine &vm, byte event) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	bool isCompanionInFront() const override { return true; }
	void startRoomSound(NextBigThingEngine &vm) const override { vm.resumeMusic(kNightMusic, kMusicVolume); }
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override;

private:
	static void raiseRobot(NextBigThingEngine &vm, bool up);
	static void robotAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void doghouseAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void windowAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void feedTobby(NextBigThingEngine &vm);
	static void talkToPhil(NextBigThingEngine &vm);
	static void setUpPhilDialogue(NextBigThingEngine &vm);
	static void philReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 0, 1078, 2, 3, 107, 1075, 3}, {2, 561, 923, 5, 0, 444, 956, 5}
};

static const Exit kExits[] = {{kCarSpot, kParkingLot, 1}, {kDoorSpot, kVestibule, 1}};

static const Scene102 kMansionScene;

const Room kScene102 = {
	kMansion, 3, {0, 0, 2519, 0}, {4, 6, 7}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kMansionScene
};

void Scene102::init(NextBigThingEngine &vm) const {
	static const AnimationState robotStates[] = {
		{0, 0, kRobotSleeps}, {1, 39, kRobotListens}, {39, 1, kRobotSleeps}, {40, 40, kRobotListens},
		{41, 50, kRobotStands}, {51, 51, kRobotStands}, {50, 41, kRobotListens}, {52, 69, kRobotStands}
	};
	static const byte closed[] = {1, 16, 17, 18, 19, 20, 21, 22, 23};
	for (byte zone : closed)
		vm._map.change(RoomMap::kZone, zone, 0);
	vm._actors[kRobotActor].setStates(robotStates);
	vm._actors[kRobotActor].set(kRobotSleeps);
	vm._robotWanted = kRobotSleeps;
}

void Scene102::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	vm._state.flags[kVisitedMansion] = 1;
	vm.comeIn(way, atOnce);
}

void Scene102::draw(NextBigThingEngine &vm) const {
	vm.drawAnimation(kTorchesChunk, vm._time / NextBigThingEngine::kFrameTime % 37);
	vm.drawAnimation(kRobotChunk, vm._actors[kRobotActor].frame());
	vm.drawActor(false);
}

bool Scene102::isCovered(byte cover, Common::Point, byte zone) const {
	switch (cover) {
	case 6: return zone == 1 || zone == 23;
	case 7: return zone == 16;
	default: return true;
	}
}

void Scene102::advance(NextBigThingEngine &vm) const {
	Actor &robot = vm._actors[kRobotActor];
	switch (robot.state()) {
	case kRobotSleeps:
		if (vm._robotWanted) {
			vm.playEffect(45);
			robot.set(kRobotWakes);
		}
		break;
	case kRobotListens:
		if (!vm._robotWanted)
			robot.set(kRobotLiesDown);
		else if (vm._robotWanted == kRobotStands)
			raiseRobot(vm, true);
		break;
	case kRobotStands:
		if (vm._robotWanted != kRobotStands)
			raiseRobot(vm, false);
		else if (vm._random.getRandomNumber(99) < 5)
			robot.set(kRobotSways);
		break;
	default:
		robot.advance();
		if (robot.state() == kRobotLiesDown && robot.frame() == 33)
			vm.playEffect(46);
		break;
	}
}

void Scene102::runDialogueEvent(NextBigThingEngine &vm, byte event) const {
	vm._robotWanted = event == 1 ? kRobotListens : kRobotStands;
}

void Scene102::raiseRobot(NextBigThingEngine &vm, bool up) {
	vm.playEffect(47);
	vm._actors[kRobotActor].set(up ? kRobotRises : kRobotSinks);
}

bool Scene102::areActorsStill(const NextBigThingEngine &vm) const {
	switch (vm._actors[kRobotActor].state()) {
	case kRobotListens:
		return vm._robotWanted != kRobotStands;
	case kRobotStands:
	case kRobotSways:
		return vm._robotWanted != kRobotListens;
	default:
		return false;
	}
}

void Scene102::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kRobotSpot:
		robotAction(vm, verb, item);
		break;
	case kDoghouseSpot:
		doghouseAction(vm, verb, item);
		break;
	case kWindowSpot:
		windowAction(vm, verb, item);
		break;
	case kTheaterSpot: {
		const uint row = verb == kLook ? 18 : 19;
		byte &count = vm._state.flags[verb == kLook ? kSeenTheater : kTriedTheater];
		const uint roll = count < 3 ? 0 : vm._random.getRandomNumber(99);
		vm.say(row, count < 3 ? count++ : roll < 40 ? 0 : roll < 80 ? 1 : 2);
		break;
	}
	default:
		break;
	}
}

void Scene102::robotAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	if (item == kTapeRecorder) {
		vm.inventoryLine(50, vm._random.getRandomBit());
	} else if (item == kPressPass) {
		vm.say(6, 0);
	} else if (item) {
		if (flags[kMetPhil])
			vm.say(7, 0);
		else
			vm.speak(TextStore::textId(0, 3, 0));
	} else if (verb == kTalk) {
		talkToPhil(vm);
	} else if (flags[kChapter1Phase] < 2) {
		const uint roll = flags[kSeenPhil] < 3 ? 0 : vm._random.getRandomNumber(99);
		vm.say(3, flags[kSeenPhil] < 3 ? flags[kSeenPhil]++ : roll < 30 ? 0 : roll < 60 ? 1 : 2);
	} else {
		const uint roll = flags[kSeenPhil] < 4 ? 0 : vm._random.getRandomNumber(99);
		flags[kSeenPhil] = 4;
		vm.say(3, roll < 50 ? 3 : roll < 75 ? 2 : 1);
	}
}

void Scene102::doghouseAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool late = flags[kChapter1Phase] == 2;
	if (item == kCaviar) {
		feedTobby(vm);
	} else if (item) {
		vm.say(11, 0);
	} else if (verb == kLook) {
		vm.say(8, late ? flags[kTakenNotebook] + 2 : flags[kAskedTobbyFood]);
	} else if (late && flags[kTakenNotebook]) {
		vm.say(9, 5);
	} else if (!flags[kTouchedDoghouse]) {
		vm.say(9, 0);
		vm.wait(160);
		flags[kTouchedDoghouse] = 1;
		vm.say(9, late ? 3 : 1);
	} else if (late) {
		vm.say(9, 3);
		vm.wait(160);
		vm.say(9, 4);
	} else if (flags[kTouchedDoghouse] == 1 || vm._random.getRandomNumber(99) < 50) {
		flags[kTouchedDoghouse] = 2;
		vm.say(9, 2);
	} else {
		vm.say(9, 1);
	}
}

void Scene102::windowAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenWindow], &tried = flags[kTriedWindow];
	const uint phase = flags[kChapter1Phase];
	const bool half = vm._random.getRandomNumber(99) < 50;
	switch (item) {
	case kNoItem:
		if (verb == kUse) {
			const uint count = phase < 2 ? 1 : 2;
			if (tried < count || half) {
				tried = count;
				vm.say(13, phase < 2 ? 0 : 2);
			} else {
				vm.say(13, 1);
			}
		} else if (phase == 0) {
			vm.say(12, seen < 2 ? seen++ : vm._random.getRandomBit());
		} else if (phase == 1) {
			if (seen < 3 || half) {
				seen = 3;
				vm.say(12, 2);
			} else {
				vm.say(12, vm._random.getRandomBit());
			}
		} else if (seen < 4) {
			seen = 4;
			vm.say(12, 3);
		} else if (seen < 5 || half) {
			seen = 5;
			vm.say(12, 4);
			if (flags[kSeenSculpture] == 4) {
				vm.wait(160);
				vm.say(12, 5);
			}
		} else {
			vm.say(12, 3);
		}
		break;
	case kGlasses:
		vm.say(14, 0);
		break;
	case kCrank:
		if (phase == 2)
			vm.speak(TextStore::textId(0, 3, 0));
		else
			vm.say(15, 0);
		break;
	case kPigment:
		// There is no line for this.
		break;
	default:
		vm.say(16, phase == 2 ? 1 : 0);
		break;
	}
}

void Scene102::feedTobby(NextBigThingEngine &vm) {
	vm._quiet = true;
	vm._held = 0;
	vm._musics[kNightMusic].leave();
	vm.playTheme(16, 1);
	vm.removeItem(kCaviar);
	vm.addItem(kNotebook);
	vm._state.flags[kTakenNotebook] = 1;
	vm.say(10, 0);

	vm.animate(kTobbyChunk, 1, 5, kTobbyFrontChunk);
	vm.playStep(0.32f);
	vm.animate(kTobbyChunk, 6, 10, kTobbyFrontChunk);
	vm.playStep(0.33f);
	vm.animate(kTobbyChunk, 11, 25, kTobbyFrontChunk);
	vm.playEffect(57, 0.31f, 0.5f);
	vm.animate(kTobbyChunk, 26, 27, kTobbyFrontChunk);
	vm._musics[kThemeMusic].fadeOut(3000);
	vm.playMusic(kSceneMusic, 17, 1);
	vm.animate(kTobbyChunk, 28, 29, kTobbyFrontChunk);
	Effect *growl = &vm.playEffect(61, 0.34f, 0.5f);
	// Tobby comes out of its house, and then it goes back.
	static const struct {
		byte last, sample;
		float side;
	} comes[] = {{38, 55, 0.34f}, {48, 56, 0.33f}, {51, 55, 0.32f}, {54, 56, 0.31f}, {56, 55, 0.31f}, {60, 56, 0.3f}, {61, 55, 0.31f}},
		goes[] = {{98, 56, 0.31f}, {101, 55, 0.31f}, {105, 56, 0.32f}, {108, 55, 0.33f}, {111, 56, 0.33f}, {116, 55, 0.34f}};
	uint frame = 30;
	for (const auto &step : comes) {
		vm.animate(kTobbyChunk, frame, step.last, kTobbyFrontChunk);
		if (step.last == 61)
			vm.playStep(0.31f);
		vm.playEffect(step.sample, step.side, 0.5f);
		frame = step.last + 1;
	}
	vm.animate(kTobbyChunk, frame, 64, kTobbyFrontChunk);
	vm.playStep(0.32f);
	vm.animate(kTobbyChunk, 65, 67, kTobbyFrontChunk);
	growl->stop();
	vm.animate(kTobbyChunk, 68, 68, kTobbyFrontChunk);
	vm.playEffect(58, 0.3f, 0.7f);
	vm.animate(kTobbyChunk, 69, 82, kTobbyFrontChunk);
	vm.playEffect(59, 0.3f, 0.7f);
	vm.animate(kTobbyChunk, 83, 89, kTobbyFrontChunk);
	vm.playEffect(60, 0.31f);
	vm.animate(kTobbyChunk, 90, 90, kTobbyFrontChunk);
	vm.playStep(0.33f);
	vm.animate(kTobbyChunk, 91, 95, kTobbyFrontChunk);
	vm.hold(kTobbyChunk, 95, kTobbyFrontChunk);
	vm.showItem(kNotebook, 10, 1, -1, -1, vm._room.id);

	vm.resumeMusic(kNightMusic, kMusicVolume, 0.5f, 4000);
	vm.playStep(0.33f);
	vm.animate(kTobbyChunk, 96, 96, kTobbyFrontChunk);
	growl = &vm.playEffect(61, 0.34f, 0.5f);
	frame = 97;
	for (const auto &step : goes) {
		vm.animate(kTobbyChunk, frame, step.last, kTobbyFrontChunk);
		vm.playEffect(step.sample, step.side, 0.5f);
		frame = step.last + 1;
	}
	vm.animate(kTobbyChunk, frame, 119, kTobbyFrontChunk);
	growl->fadeOut(1500);
	vm.animate(kTobbyChunk, 120, 130, kTobbyFrontChunk);
	vm.playStep(0.32f);
	vm.animate(kTobbyChunk, 131, 139, kTobbyFrontChunk);
	vm.playStep(0.32f);
	vm.animate(kTobbyChunk, 140, 150, kTobbyFrontChunk);
	vm._quiet = false;
}

void Scene102::talkToPhil(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	// The robot has its own music.
	vm._musics[kNightMusic].leave();
	vm.playTheme(7, 0.7f, flags[kMetPhil] ? kMusicFade : 0, flags[kMetPhil] ? kAnywhere : 0);
	setUpPhilDialogue(vm);
	vm.say(90, flags[kMetPhil] ? 10 : 0);
	vm._robotWanted = kRobotListens;
	vm.animate(kTalkChunk, 1, 3);
	vm.playStep(0.53f);
	vm.animate(kTalkChunk, 4, 36);
	vm.hold(kTalkChunk, 36, -1, true);
	vm.waitForActor(kRobotActor, kRobotListens);
	vm._inConversation = true;
	if (!flags[kMetPhil]) {
		for (uint i = 0; i < 3; ++i) {
			vm.say(91, i);
			vm.say(90, i + 1);
		}
		vm._robotWanted = kRobotStands;
		raiseRobot(vm, true);
		vm.waitForActor(kRobotActor, kRobotStands);
		vm.say(91, 3);
		vm._robotWanted = kRobotListens;
	}
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm._robotWanted = kRobotStands;
			vm.say(92, 30);
			vm.say(93, 30);
			break;
		}
		philReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._robotWanted = kRobotSleeps;
	vm.animate(kTalkChunk, 35, 2);
	vm.playStep(0.53f);
	vm.animate(kTalkChunk, 1, 0);
	flags[kMetPhil] = 1;
	vm._musics[kThemeMusic].fadeOut(4000);
	vm.resumeMusic(kNightMusic, kMusicVolume, 0.5f, 4000);
}

void Scene102::setUpPhilDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const uint kSorrows = 5;
	vm._dialogue.clear();
	// What to talk about. The robot goes on with its sorrows, one each time.
	const bool often = vm._random.getRandomNumber(99) >= 25;
	if (flags[kChapter1Phase] < 2)
		vm._dialogue.setOption(0, 0, true, 0, 92, 0, 93,
			flags[kAskedPhilAlbert] >= 2 && (flags[kAskedPhilAlbert] < 3 || often) ? 1 : 0);
	else if (!flags[kAccusedPhil] || (flags[kDiscussedAlbert] && !often))
		vm._dialogue.setOption(0, 1, true, 1, 92, 3, 93, 3, true, false, 8, 2);
	else
		vm._dialogue.setOption(0, 2, true, 1, 92, 4);
	vm._dialogue.setOption(0, 3, true, 3, 92, 10);
	if (flags[kChapter1Phase] == 2 && vm.hasItem(kNotebook)) {
		vm._dialogue.setOption(0, 8, true, 2, 92, 20);
	} else {
		const uint sorrow = flags[kPhilSorrows] < kSorrows ? flags[kPhilSorrows] : vm._random.getRandomNumber(kSorrows - 1);
		vm._dialogue.setOption(0, 9 + sorrow, true, 0, 92, 21 + sorrow, 93, 21 + sorrow, true, false, sorrow == 2 ? 8 : 0,
			sorrow == 2 ? 2 : 0);
	}
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 30, 93, 30, true, false, 2, 2);

	// Big Albert.
	vm._dialogue.setOption(1, 0, true, 1, 94, 0, 95, 0);
	vm._dialogue.setOption(1, 1, true, 1, 94, 1, 95, 1);
	vm._dialogue.setOption(1, 2, true, 1, 94, 2, 95, 2);
	vm._dialogue.setOption(1, 3, flags[kAskedPhilNote], 1, 94, 3, 95, 3, true, false, 8, 2);
	vm._dialogue.setOption(1, 19, true, 0, 94, 4, 95, 4);

	// Tobby and its house.
	vm._dialogue.setOption(2, 0, !flags[kAskedTobby], 2, 94, 10, 95, 10);
	vm._dialogue.setOption(2, 1, flags[kAskedTobby], 2, 94, 11, 95, 11);
	vm._dialogue.setOption(2, 2, true, 2, 94, 13, 95, 13);
	vm._dialogue.setOption(2, 3, true, 2, 94, 14, 95, 14, true, false, 8, 2);
	vm._dialogue.setOption(2, 4, !flags[kRefusedDinner], 2, 94, 15, 95, 15);
	vm._dialogue.setOption(2, 19, true, 0, 94, 16);

	// The robot itself.
	vm._dialogue.setOption(3, 0, !flags[kAskedPhilJob], 3, 96, 0, 97, 0);
	vm._dialogue.setOption(3, 1, flags[kAskedPhilJob], 3, 96, 1, 97, 1);
	vm._dialogue.setOption(3, 2, true, 3, 96, 2, 97, 2);
	vm._dialogue.setOption(3, 3, !flags[kAskedPhilRest], 3, 96, 4, 97, 4, true, false, 8, 2);
	vm._dialogue.setOption(3, 4, flags[kAskedPhilRest], 3, 96, 5, 97, 5);
	vm._dialogue.setOption(3, 19, true, 0, 96, 6);
}

void Scene102::philReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
		flags[kAskedPhilAlbert] = MIN(flags[kAskedPhilAlbert] + 1, 3);
		break;
	case 1:
		flags[kAccusedPhil] = 1;
		vm._robotWanted = kRobotListens;
		break;
	case 2:
		flags[kDiscussedAlbert] = 1;
		break;
	case 9:
	case 10:
	case 11:
	case 12:
	case 13:
		flags[kPhilSorrows] = MAX<uint>(flags[kPhilSorrows], option - 8);
		if (option == 11)
			vm._robotWanted = kRobotListens;
		break;
	case 100:
		flags[kAskedPhilNote] = 1;
		vm._dialogue.showOption(1, 3);
		break;
	case 103:
	case 203:
		vm._robotWanted = kRobotListens;
		break;
	case 200:
		flags[kAskedTobby] = 1;
		vm._dialogue.showOption(2, 1);
		break;
	case 201:
		if (!flags[kAskedTobbyFood] || vm._random.getRandomNumber(99) < 25)
			vm.say(95, 12);
		flags[kAskedTobbyFood] = 1;
		break;
	case 204:
		flags[kRefusedDinner] = 1;
		break;
	case 300:
		flags[kAskedPhilJob] = 1;
		vm._dialogue.showOption(3, 1);
		break;
	case 302:
		vm.say(96, 3);
		vm.say(97, 3);
		break;
	case 303:
		flags[kAskedPhilRest] = 1;
		vm._dialogue.showOption(3, 4);
		vm._robotWanted = kRobotListens;
		break;
	default:
		break;
	}
}

void Scene102::advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const {
	vm.keepNightMusic(elapsed);
	vm.keepPartyMusic();
	// One can hear Tobby in its house.
	const int x = vm._state.position.x;
	if (vm._state.flags[kTakenNotebook] || x <= 850 || x >= 1100 || (vm._growl && vm._growl->isPlaying()))
		return;
	const uint sample = 48 + (vm._growlNumber + 1 + vm._random.getRandomNumber(5)) % 7;
	vm._growlNumber = sample - 48;
	vm._growl = &vm.playEffect(sample, 0.4f, 0.35f, GameAudio::kMuffled);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
