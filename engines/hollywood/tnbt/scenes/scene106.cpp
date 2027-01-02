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
	kPortraitChunk = 4, kEyesChunk, kTryDoorChunk, kTryBeverleysChunk, kTryOfficeChunk, kTalkChunk, kJimmyChunk, kBrokenJimmyChunk,
	kOpenDoorChunk, kFallingDoorChunk, kRunningJimmyChunk
};
enum { kVestibuleSpot = 1, kBeverleysSpot, kOfficeSpot, kDoorSpot, kJimmySpot, kFilmSpot, kSheepSpot, kPortraitSpot };
enum { kJimmy };
// Jimmy opens the doors of the hallway, when he is awake. In the end he breaks one of them, and stays on the floor.
enum JimmyState {
	kJimmySleeps, kJimmyHears, kJimmyBreathes, kJimmyWakes, kJimmyDozesOff, kJimmyListens, kJimmyChecks, kJimmyTakesCan,
	kJimmyDrinks, kJimmyGivesCan, kJimmyShakes, kJimmyRests, kJimmyTwitches, kJimmyTurns, kJimmyAnswers, kJimmyTurnsBack,
	kJimmyRuns, kJimmyIsGone
};

class Scene106 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isJimmyStill(vm); }
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 826; }
	bool isCovered(byte, Common::Point position, byte) const override { return position.x > 598 && position.y < 417; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm._musics[vm.officeRecord()].leave(); }
	void advanceRoomSound(NextBigThingEngine &vm, uint) const override { vm.keepPartyMusic(); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static bool isBeverleysDoorOpen(const NextBigThingEngine &vm);
	static void playJimmyRun(NextBigThingEngine &vm, uint frame);
	static bool isJimmyStill(const NextBigThingEngine &vm);
	static void tryDoor(NextBigThingEngine &vm, uint chunk);
	static void lookAtDoor(NextBigThingEngine &vm);
	static void lookAtPicture(NextBigThingEngine &vm, byte spot);
	static void showPortrait(NextBigThingEngine &vm, uint eyes);
	static void jimmyAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void callJimmy(NextBigThingEngine &vm, uint row, uint variant);
	static void wakeJimmy(NextBigThingEngine &vm);
	static void leaveJimmy(NextBigThingEngine &vm);
	static void offerPunch(NextBigThingEngine &vm);
	static void serveJimmy(NextBigThingEngine &vm);
	static void checkPlayer(NextBigThingEngine &vm, bool opens);
	static void talkToJimmy(NextBigThingEngine &vm);
	static void breakDoor(NextBigThingEngine &vm);
	static void consoleJimmy(NextBigThingEngine &vm);
	static void setUpJimmyDialogue(NextBigThingEngine &vm);
	static void jimmyReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 550, 1179, 0, 3, 570, 995, 0}, {2, 644, 408, 5, 3, 598, 417, 5}
};

static const Exit kExits[] = {{kVestibuleSpot, kVestibule, 4}};

static const Scene106 kHallwayScene;

const Room kScene106 = {
	kHallway, 1, {224, 0, 1402, 0}, {15}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kHallwayScene
};

void Scene106::init(NextBigThingEngine &vm) const {
	static const AnimationState jimmyStates[] = {
		{87, 116, kJimmyBreathes}, {87, 116, kJimmyWakes}, {0, 0, kJimmySleeps}, {1, 7, kJimmyListens}, {7, 1, kJimmySleeps},
		{8, 8, kJimmyListens}, {118, 172, kJimmyListens}, {27, 46, kJimmyDrinks}, {47, 47, kJimmyDrinks}, {46, 27, kJimmyListens},
		{1, 28, kJimmyRests}, {0, 0, kJimmyShakes}, {29, 33, kJimmyRests}, {35, 42, kJimmyAnswers}, {43, 43, kJimmyAnswers},
		{62, 71, kJimmyRests}, {1, 100, kJimmyIsGone}, {100, 100, kJimmyIsGone}
	};
	Actor &jimmy = vm._actors[kJimmy];
	RoomInfo::Hotspot &door = vm._room.hotspots[kBeverleysSpot], &spot = vm._room.hotspots[kJimmySpot];
	const bool open = isBeverleysDoorOpen(vm);
	jimmy.setStates(jimmyStates);
	jimmy.set(open ? kJimmyShakes : kJimmySleeps);
	jimmy.setFrame(jimmy.frame() + vm._random.getRandomNumber(27));
	vm._jimmyCalled = false;
	vm._map.change(RoomMap::kZone, 9, 0);
	if (open) {
		// Jimmy lies on the floor, somewhere else.
		vm._map.change(RoomMap::kHotspot, 5, 0);
		vm._map.change(RoomMap::kHotspot, 9, 5);
		vm._map.change(RoomMap::kHotspot, 10, 4);
		door.verbs = 6;
		door.verb = kGo;
		door.arrow = 0;
		door.leavesAtOnce = true;
		door.exit = kBeverleysOffice * 10 + 1;
		door.walkPoint = Common::Point(644, 408);
		spot.walkPoint = Common::Point(1348, 1004);
		spot.turnPoint = Common::Point(1920, 1080);
		spot.markerPoint = spot.namePoint = Common::Point(1730, 870);
	} else {
		vm._map.change(RoomMap::kZone, 8, 0);
		vm._map.change(RoomMap::kHotspot, 9, 0);
		vm._map.change(RoomMap::kHotspot, 10, 5);
	}
	updateRoom(vm);
}

void Scene106::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	RoomInfo::Hotspot *spots = vm._room.hotspots;
	if (flags[kSeenFilm])
		spots[kFilmSpot].approaches[kLook] = RoomInfo::kTurn;
	if (flags[kSeenSheep])
		spots[kSheepSpot].approaches[kLook] = RoomInfo::kTurn;
	spots[kFilmSpot].nameVariant = flags[kSeenFilm] ? 1 : 0;
	spots[kSheepSpot].nameVariant = flags[kSeenSheep] ? 1 : 0;
	spots[kPortraitSpot].nameVariant = flags[kSeenPortrait] ? 1 : 0;
	spots[kJimmySpot].nameVariant = !flags[kTalkedToRobot] ? 0 : !flags[kServedRobot] ? 1 : !flags[kConsoledRobot] ? 2 : 3;
}

bool Scene106::isBeverleysDoorOpen(const NextBigThingEngine &vm) {
	return vm._state.flags[kVisitedBeverleysOffice] > 0;
}

void Scene106::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	const RoomInfo::Hotspot *spots = vm._room.hotspots;
	if (vm._state.flags[kVisitedHallway]) {
		vm.comeIn(way, atOnce);
		return;
	}
	// The player tries the doors of both the offices.
	vm.comeIn(way, atOnce);
	vm.say(0, 0);
	vm.walkInView(spots[kOfficeSpot].walkPoint, spots[kOfficeSpot].facing);
	tryDoor(vm, kTryOfficeChunk);
	vm.say(0, 1);
	vm.walkInView(vm._state.position, 3);
	vm.say(1, 2);
	vm.walkInView(spots[kBeverleysSpot].walkPoint, spots[kBeverleysSpot].facing);
	tryDoor(vm, kTryBeverleysChunk);
	vm.walkInView(vm._state.position, 4);
	vm.say(1, 3);
	vm._state.flags[kVisitedHallway] = 1;
}

void Scene106::draw(NextBigThingEngine &vm) const {
	const Actor &jimmy = vm._actors[kJimmy];
	const bool runs = jimmy.state() == kJimmyRuns || jimmy.state() == kJimmyIsGone;
	if (isBeverleysDoorOpen(vm))
		vm.drawAnimation(kOpenDoorChunk, 0);
	if (runs)
		vm.drawAnimation(kFallingDoorChunk, jimmy.frame());
	vm.drawActor(true);
	if (runs)
		vm.drawAnimation(kRunningJimmyChunk, jimmy.frame());
	else
		vm.drawAnimation(isBeverleysDoorOpen(vm) ? kBrokenJimmyChunk : kJimmyChunk,
			jimmy.frame() + (isJimmyStill(vm) ? vm.face(vm._speaking && (vm._together || !vm.isPlayerTalking())) : 0));
	vm.drawActor(false);
}

void Scene106::advance(NextBigThingEngine &vm) const {
	Actor &jimmy = vm._actors[kJimmy];
	const byte state = jimmy.state();
	const uint frame = jimmy.frame();
	switch (state) {
	case kJimmyWakes:
		if (frame == 1)
			vm.playEffect(vm._ownEffects[0], 71, 0.5f, 0.6f);
		else if (frame == 3)
			vm.playEffect(84 + vm._state.flags[kServedRobot], 0.5f, 0.6f);
		break;
	case kJimmyDozesOff:
		if (frame == 7)
			vm.playEffect(vm._ownEffects[0], 71, 0.5f, 0.6f);
		break;
	case kJimmyTakesCan:
		if (frame == 28 || frame == 41)
			vm.playEffect(frame == 28 ? 73 : 81, 0.5f, 0.6f);
		break;
	case kJimmyGivesCan:
		if (frame == 45 || frame == 41)
			vm.playEffect(frame == 45 ? 73 : 82, 0.5f, 0.6f);
		break;
	case kJimmyShakes:
		// He beats on the floor one time out of two.
		if (frame == 1 && ++vm._jimmyBeats % 2)
			vm.playEffect(vm._jimmyBeats % 4 == 1 ? 36 : 37, 0.9f, 0.8f);
		break;
	case kJimmyRests:
		if (vm._jimmyCalled)
			return;
		if (!vm._random.getRandomNumber(24)) {
			jimmy.set(kJimmyTwitches);
			return;
		}
		break;
	case kJimmyRuns:
		playJimmyRun(vm, frame + 1);
		break;
	default:
		break;
	}
	jimmy.advance();
	if (jimmy.state() != state && (state == kJimmyWakes || state == kJimmyDozesOff))
		vm._ownEffects[0].stop();
}

void Scene106::playJimmyRun(NextBigThingEngine &vm, uint frame) {
	// He goes back and forward until the door falls.
	static const struct {
		byte frame, sample;
		float side, volume;
	} noises[] = {
		{2, 27, 0.3f, 0.5f}, {16, 28, 0.26f, 0.5f}, {24, 25, 0.31f, 1}, {33, 27, 0.31f, 0.5f}, {41, 28, 0.28f, 0.5f}, {47, 26, 0.31f, 1},
		{54, 27, 0.31f, 0.5f}, {63, 28, 0.24f, 0.5f}, {68, 25, 0.31f, 1}, {70, 31, 0.18f, 1}, {71, 29, 0.3f, 0.5f}, {71, 30, 0.3f, 1},
		{91, 31, 0.18f, 1}
	};
	for (const auto &noise : noises) {
		if (noise.frame == frame)
			vm.playEffect(noise.sample, noise.side, noise.volume);
	}
	if (frame == 24 || frame == 47 || frame == 68)
		vm.playMusic(kSceneMusic, frame == 24 ? 32 : frame == 47 ? 33 : 34, 0.8f);
}

bool Scene106::isJimmyStill(const NextBigThingEngine &vm) {
	return vm._actors[kJimmy].state() == kJimmyListens || vm._actors[kJimmy].state() == kJimmyAnswers;
}

void Scene106::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	const byte *flags = vm._state.flags;
	const bool phase2 = flags[kChapter1Phase] == 2;
	switch (spot) {
	case kBeverleysSpot:
	case kOfficeSpot:
	case kDoorSpot:
		if (item) {
			// The original looks for this line in the wrong room, and says nothing.
			if (phase2 && spot != kDoorSpot)
				vm.refuse();
			else
				vm.inventoryLine(52, 0);
		} else if (verb == kLook) {
			if (spot == kDoorSpot)
				lookAtDoor(vm);
			else
				vm.say(spot == kBeverleysSpot ? 2 : 5, vm._random.getRandomBit());
		} else if (phase2) {
			vm.say(6, 0);
		} else {
			tryDoor(vm, spot == kDoorSpot ? kTryDoorChunk : spot == kBeverleysSpot ? kTryBeverleysChunk : kTryOfficeChunk);
			vm.say(3, vm._random.getRandomBit());
		}
		break;
	case kJimmySpot:
		jimmyAction(vm, verb, item);
		break;
	case kFilmSpot:
	case kSheepSpot:
	case kPortraitSpot:
		if (verb == kLook)
			lookAtPicture(vm, spot);
		else
			vm.inventoryLine(54, vm.nextLine(kTriedPicture, 4));
		break;
	default:
		break;
	}
}

void Scene106::tryDoor(NextBigThingEngine &vm, uint chunk) {
	vm.animate(chunk, 1, 8);
	vm.playEffect(35, 0.45f, 0.8f);
	vm.animate(chunk, 9, 11);
	vm.playEffect(35, 0.45f, 0.5f);
	vm.animate(chunk, 12, 16);
	vm.playEffect(35, 0.46f, 0.8f);
	vm.animate(chunk, 17, 26);
}

void Scene106::lookAtDoor(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kPlayedMusic]) {
		vm.say(7, flags[kAskedFirstDoor] ? 1 : 0);
	} else if (flags[kSeenDoor]) {
		vm.say(7, 2 + vm._random.getRandomBit());
	} else {
		flags[kSeenDoor] = 1;
		vm.say(7, 2);
		vm.wait(160);
		vm.say(7, 3);
	}
}

void Scene106::lookAtPicture(NextBigThingEngine &vm, byte spot) {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kFilmSpot:
		vm.say(16, flags[kSeenFilm] < 3 ? flags[kSeenFilm]++ : 1 + vm._random.getRandomBit());
		break;
	case kSheepSpot:
		if (!flags[kSeenSheep]) {
			vm.say(18, 0);
			vm.wait(160);
		}
		vm.say(18, flags[kSeenSheep] < 2 ? ++flags[kSeenSheep] : 1 + vm._random.getRandomBit());
		break;
	default:
		// The ghost of the portrait looks back.
		vm.playTheme(22, 0.3f, 500, kAnywhere);
		if (!flags[kSeenPortrait]) {
			showPortrait(vm, 1);
			vm.say(20, 0);
			showPortrait(vm, 0);
			vm.wait(160);
		} else {
			showPortrait(vm, vm._random.getRandomBit());
		}
		vm.say(20, flags[kSeenPortrait] < 2 ? ++flags[kSeenPortrait] : 1 + vm._random.getRandomBit());
		vm._closeup.free();
		vm._musics[kThemeMusic].fadeOut(1500);
		break;
	}
	updateRoom(vm);
}

void Scene106::showPortrait(NextBigThingEngine &vm, uint eyes) {
	if ((!vm._closeup.w && !vm.loadPicture(vm._archive, kPortraitChunk, vm._closeup)) || !vm.loadGraphic(kEyesChunk)) {
		vm.fail("Cannot load a picture");
		return;
	}
	vm._graphics[kEyesChunk].draw(vm._closeup, Common::Point(), eyes);
}

void Scene106::jimmyAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const RoomInfo::Hotspot &jimmy = vm._room.hotspots[kJimmySpot];
	const bool half = vm._random.getRandomBit();
	switch (item) {
	case kNoItem:
		if (verb == kTalk) {
			if (flags[kChapter1Phase] == 2)
				consoleJimmy(vm);
			else
				talkToJimmy(vm);
		} else if (flags[kChapter1Phase] < 2) {
			vm.say(9, flags[kTalkedToRobot] && half ? 1 : 0);
		} else if (!flags[kConsoledRobot]) {
			vm.say(9, !flags[kSeenRobot] || half ? 2 : 1);
			flags[kSeenRobot] = MAX<byte>(flags[kSeenRobot], 1);
		} else {
			vm.say(9, flags[kSeenRobot] < 2 || half ? 3 : 1 + vm._random.getRandomBit());
			flags[kSeenRobot] = 2;
		}
		break;
	case kCan:
		if (flags[kServedRobot])
			vm.say(11, 10);
		else if (!flags[kTalkedToRobot])
			vm.say(11, 0);
		else if (!flags[kFilledCan])
			vm.say(11, 1);
		else
			serveJimmy(vm);
		break;
	case kHipFlask:
		if (flags[kServedRobot]) {
			vm.say(11, 10);
		} else if (!flags[kTalkedToRobot]) {
			vm.say(11, 0);
		} else if (flags[kOfferedPunch]) {
			vm.say(12, 2);
		} else {
			vm.walkInView(jimmy.walkPoint, jimmy.facing);
			offerPunch(vm);
			leaveJimmy(vm);
			flags[kOfferedPunch] = 1;
		}
		break;
	case kPressPass:
		if (flags[kServedRobot]) {
			vm.say(14, 6);
		} else if (!flags[kShownRobotPass] || vm._random.getRandomNumber(99) < 25) {
			vm.walkInView(jimmy.walkPoint, jimmy.facing);
			callJimmy(vm, 14, 0);
			vm.say(14, 1);
			vm.say(14, 2);
			leaveJimmy(vm);
			flags[kShownRobotPass] = 1;
		} else {
			vm.say(14, 5);
		}
		break;
	case kJacket:
		vm.say(15, 0);
		if (flags[kTalkedToRobot]) {
			vm.wait(160);
			vm.say(15, 1);
		}
		break;
	default:
		vm.inventoryLine(50, vm._random.getRandomBit());
		break;
	}
}

void Scene106::callJimmy(NextBigThingEngine &vm, uint row, uint variant) {
	vm.animate(kTalkChunk, 1, 8);
	vm.hold(kTalkChunk, 8, -1, true);
	vm.say(row, variant);
	wakeJimmy(vm);
}

void Scene106::wakeJimmy(NextBigThingEngine &vm) {
	Actor &jimmy = vm._actors[kJimmy];
	if (jimmy.state() == kJimmySleeps || jimmy.state() == kJimmyBreathes) {
		// He ends his breath.
		const uint frame = jimmy.state() == kJimmySleeps ? jimmy.frame() : 116;
		jimmy.set(kJimmyHears);
		jimmy.setFrame(frame);
	}
	vm.waitForActor(kJimmy, kJimmyListens);
}

void Scene106::leaveJimmy(NextBigThingEngine &vm) {
	vm._actors[kJimmy].set(kJimmyDozesOff);
	vm.animate(kTalkChunk, 7, 1);
	vm.waitForActor(kJimmy, kJimmySleeps);
}

void Scene106::offerPunch(NextBigThingEngine &vm) {
	callJimmy(vm, 12, 0);
	vm.say(12, 1);
	vm.say(12, 10);
	vm.say(12, 11);
	vm.say(12, 12);
}

void Scene106::serveJimmy(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kOfferedPunch]) {
		offerPunch(vm);
		vm.animate(kTalkChunk, 7, 1);
	}
	vm.say(11, 2);
	wakeJimmy(vm);
	vm.say(11, 3);
	vm.restPlayer();
	vm._held = 0;
	vm._actors[kJimmy].set(kJimmyTakesCan);
	vm.animate(kTalkChunk, 27, 64);
	vm.playEffect(83, 0.4f, 0.6f);
	vm.animate(kTalkChunk, 65, 74);
	vm._actors[kJimmy].set(kJimmyGivesCan);
	vm.animate(kTalkChunk, 75, 85);
	vm.waitForActor(kJimmy, kJimmyListens);
	flags[kServedRobot] = 1;
	updateRoom(vm);
	vm.say(11, 4);
	vm._actors[kJimmy].set(kJimmyDozesOff);
	vm.waitForActor(kJimmy, kJimmySleeps);
}

void Scene106::checkPlayer(NextBigThingEngine &vm, bool opens) {
	// Jimmy looks at who is there, from head to toe.
	vm._actors[kJimmy].set(kJimmyChecks);
	vm.animate(kTalkChunk, 119, 121);
	vm.playEffect(vm._ownEffects[1], 80, 0.5f, 0.4f, GameAudio::kLoop);
	vm.animate(kTalkChunk, 122, 153);
	vm._ownEffects[1].fadeOut(1000);
	vm.playMovie(opens ? "VA09" : "VA08");
	if (opens)
		return;
	vm.animate(kTalkChunk, 154, 164);
	vm.hold(kTalkChunk, 8, -1, true);
	vm.waitForActor(kJimmy, kJimmyListens);
}

void Scene106::talkToJimmy(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kTalkedToRobot]) {
		// Each one interrupts the other one.
		callJimmy(vm, 90, 0);
		vm.sayInterrupted(91, 0);
		vm.say(90, 1);
		vm.sayInterrupted(91, 1);
		vm.say(90, 2);
		vm.sayInterrupted(91, 2);
		vm.sayInterrupted(90, 3);
		vm.sayInterrupted(91, 3);
		vm.say(90, 4);
		checkPlayer(vm, false);
		vm.say(91, 20);
		flags[kTalkedToRobot] = 1;
		vm.showGoal(4, TextStore::textId(vm._room.id, 91, 30));
		updateRoom(vm);
	} else {
		callJimmy(vm, 90, 40);
		vm.say(91, 40);
	}
	setUpJimmyDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 40);
			break;
		}
		jimmyReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	if (flags[kChapter1Phase] == 2)
		breakDoor(vm);
	else
		leaveJimmy(vm);
}

void Scene106::breakDoor(NextBigThingEngine &vm) {
	const RoomInfo::Hotspot &jimmy = vm._room.hotspots[kJimmySpot];
	vm._musics[kPartyMusic].fadeOut(7000);
	vm._noises[kPartyNoise].fadeOut(7000);
	checkPlayer(vm, true);
	vm.placePlayer(jimmy.walkPoint, 7);
	vm._actors[kJimmy].set(kJimmyRuns);
	vm.waitForActor(kJimmy, kJimmyIsGone);
	vm.showGoal(4, TextStore::textId(vm._room.id, 93, 20));
	vm.enter(kOffice, 1);
}

void Scene106::consoleJimmy(NextBigThingEngine &vm) {
	vm._jimmyCalled = true;
	vm.say(90, 40);
	vm.waitForActor(kJimmy, kJimmyRests);
	vm._actors[kJimmy].set(kJimmyTurns);
	vm.waitForActor(kJimmy, kJimmyAnswers);
	vm.say(10, vm.nextLine(kConsoledRobot, 4));
	vm._jimmyCalled = false;
	vm._actors[kJimmy].set(kJimmyTurnsBack);
	updateRoom(vm);
}

void Scene106::setUpJimmyDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool served = flags[kServedRobot], half = vm._random.getRandomBit();
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, true, 0, 92, 0, 93, served ? 1 : 0);
	vm._dialogue.setOption(0, 1, !served, 1, 92, 3);
	vm._dialogue.setOption(0, 2, served, Dialogue::kEnd, 92, 4);
	vm._dialogue.setOption(0, 3, !served, 0, 92, 30, 93, 30);
	if (served || !flags[kQuotedTertullian] || half)
		vm._dialogue.setOption(0, 4, true, 0, 92, 31);
	else
		vm._dialogue.setOption(0, 5, true, 0, 92, 34, 93, 34);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 40);

	// The doors.
	vm._dialogue.setOption(1, 0, true, 1, 94, 0, 95, 0);
	vm._dialogue.setOption(1, 1, true, 1, 94, 2);
	vm._dialogue.setOption(1, 2, true, 1, 94, 3);
	vm._dialogue.setOption(1, 3, true, 1, 94, 5, 95, 5);
	vm._dialogue.setOption(1, 19, true, 0, 94, 10);
}

void Scene106::jimmyReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	const bool sometimes = vm._random.getRandomNumber(99) < 25;
	switch (menu * 100 + option) {
	case 2:
		flags[kChapter1Phase] = 2;
		break;
	case 4:
		flags[kQuotedTertullian] = 1;
		if (flags[kServedRobot]) {
			vm.say(93, 33);
		} else {
			vm.say(93, 31);
			vm.say(92, 32);
			vm.say(93, 32);
		}
		break;
	case 5:
		vm.sayTogether(92, 36, 93, 35);
		vm.say(92, 37);
		break;
	case 100:
		if (!flags[kAskedFirstDoor] || sometimes)
			vm.say(95, 1);
		flags[kAskedFirstDoor] = 1;
		break;
	case 101:
		checkPlayer(vm, false);
		vm.say(91, 20);
		break;
	case 102:
		vm.say(91, 20);
		vm.say(94, 4);
		vm.say(95, 4);
		break;
	case 103:
		if (!flags[kAskedAboutBeverley] || sometimes)
			vm.say(95, 6);
		flags[kAskedAboutBeverley] = 1;
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
