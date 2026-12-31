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
	kNoParachuteChunk = 5, kNoPenKnifeChunk, kTakePenKnifeChunk, kTakeParachuteChunk, kLookIntoKitchenChunk = 10, kGoDownChunk,
	kComeUpChunk, kHandleChunk, kOpenFreezerChunk, kCounterChunk, kAdrianChunk, kTakeFromCounterChunk
};
// The last four belong to Adrian and to the exit, or to what is behind them when he has gone.
enum {
	kDiningRoomSpot = 1, kFreezerSpot, kTrophyRoomSpot, kAdrianSpot, kParachuteSpot, kSyringeSpot, kMoldSpot, kBowlSpot,
	kKitchenKnivesSpot, kStaircaseSpot, kKitchenSpot, kPhotographSpot, kSculptureSpot, kPhotographCornerSpot,
	kKitchenMiddleSpot, kMoldTopSpot, kKitchenEdgeSpot
};
enum { kAdrian };
enum { kAdrianIsGone, kAdrianWorks, kAdrianFinishes, kAdrianLooksUp, kAdrianListens, kAdrianLooksDown };

class Scene406 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point, byte zone) const override { return zone == 4 || zone == 7; }
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void freezerAction(NextBigThingEngine &vm, Verb verb);
	static void adrianAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void kitchenAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void lookAtPhotograph(NextBigThingEngine &vm);
	static void lookAtSculpture(NextBigThingEngine &vm);
	static void staircaseAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void goDownstairs(NextBigThingEngine &vm);
	static void comeUpstairs(NextBigThingEngine &vm);
	static void talkToCowboy(NextBigThingEngine &vm, byte item);
	static void talkToAdrian(NextBigThingEngine &vm);
	static void setUpAdrianDialogue(NextBigThingEngine &vm);
	static void adrianReply(NextBigThingEngine &vm, uint menu, uint option);
	static void playRobotTheme(NextBigThingEngine &vm, uint channel, uint sample, uint32 start);
	static void leaveRobotTheme(NextBigThingEngine &vm, uint channel);
};

static const Entrance kEntrances[] = {
	{1, 1347, 841, 5, 0, 1347, 841, 5}, {2, 1870, 1179, 7, 4, 1499, 1036, 7}, {3, 243, 940, 2, 7, 283, 942, 3},
	{4, 1347, 841, 5, 0, 1347, 841, 5}
};

static const Exit kExits[] = {{kDiningRoomSpot, kDiningRoom, 2}, {kTrophyRoomSpot, kTrophyRoom, 1}};

static const Scene406 kLoungeScene;

const Room kScene406 = {
	kLounge, 1, {218, 0, 1573, 1079}, {4, 9, 18}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kLoungeScene
};

void Scene406::init(NextBigThingEngine &vm) const {
	// Adrian makes buns without end. To talk he finishes the last one and looks up, and then he looks down again.
	static const AnimationState adrianStates[] = {
		{0, 0, kAdrianIsGone}, {0, 59, kAdrianWorks}, {0, 59, kAdrianLooksUp}, {61, 64, kAdrianListens}, {65, 65, kAdrianListens},
		{64, 61, kAdrianWorks}
	};
	static const byte closed[] = {2, 4, 5}, hidden[] = {kSyringeSpot, kMoldSpot, kBowlSpot, kKitchenSpot};
	static const byte covered[] = {kPhotographCornerSpot, kKitchenMiddleSpot, kMoldTopSpot};
	Actor &adrian = vm._actors[kAdrian];
	adrian.setStates(adrianStates);
	for (byte zone : closed)
		vm._map.change(RoomMap::kZone, zone, 0);
	if (vm._state.flags[kVisitedRoom401_2]) {
		// He is in the cold room, and one can reach what was behind him.
		adrian.set(kAdrianIsGone);
		vm._map.change(RoomMap::kHotspot, kAdrianSpot, 0);
		vm._map.change(RoomMap::kHotspot, kPhotographCornerSpot, kPhotographSpot);
		vm._map.change(RoomMap::kHotspot, kKitchenMiddleSpot, kKitchenSpot);
		vm._map.change(RoomMap::kHotspot, kMoldTopSpot, kMoldSpot);
		vm._map.change(RoomMap::kHotspot, kKitchenEdgeSpot, kKitchenSpot);
	} else {
		adrian.set(kAdrianWorks);
		adrian.setFrame(vm._random.getRandomNumber(59));
		for (byte spot : hidden)
			vm._map.change(RoomMap::kHotspot, spot, 0);
		for (byte spot : covered)
			vm._map.change(RoomMap::kHotspot, spot, kAdrianSpot);
		vm._map.change(RoomMap::kHotspot, kKitchenEdgeSpot, kDiningRoomSpot);
	}
	vm._room.hotspots[kTrophyRoomSpot].nameVariant = vm._state.flags[kVisitedRoom405];
	updateRoom(vm);
}

void Scene406::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	RoomInfo::Hotspot *spots = vm._room.hotspots;
	RoomInfo::Hotspot &freezer = spots[kFreezerSpot];
	// Once Liz has opened the freezer it is an exit like the others, until Adrian is inside.
	const bool gone = flags[kVisitedRoom401_2];
	if (flags[kSeenDoor406] || gone) {
		freezer.verbs = 6;
		freezer.verb = kGo;
	}
	if (flags[kWentToDoor406] && !gone) {
		freezer.leavesAtOnce = true;
		freezer.approaches[kGo] = RoomInfo::kWalk;
	}
	freezer.nameVariant = flags[kWentToDoor406] || gone;
	spots[kAdrianSpot].nameVariant = flags[kTalkedToRobot406];
	if (flags[kAsked406_92_20])
		spots[kAdrianSpot].itemApproaches[kSkiPole] = RoomInfo::kTurn;
	if (flags[kTookParachute406])
		vm._map.change(RoomMap::kHotspot, kParachuteSpot, 0);
	if (flags[kTookSyringe406])
		vm._map.change(RoomMap::kHotspot, kSyringeSpot, 0);
	if (flags[kTookMold406]) {
		vm._map.change(RoomMap::kHotspot, kMoldSpot, 0);
		vm._map.change(RoomMap::kHotspot, kMoldTopSpot, kKitchenSpot);
	}
	if (flags[kTookPenKnife406])
		spots[kKitchenKnivesSpot].approaches[kUse] = RoomInfo::kTurn;
	if (flags[kSeenPhotograph406])
		spots[kPhotographSpot].approaches[kLook] = RoomInfo::kTurn;
	// She uses these things only when she knows who is there.
	if (flags[kSeenKitchen406]) {
		static const byte items[] = {kSyringe, kPistol, kDarts, kPenKnife};
		spots[kKitchenSpot].approaches[kLook] = spots[kKitchenSpot].approaches[kGo] = RoomInfo::kTurn;
		for (byte item : items)
			spots[kKitchenSpot].itemApproaches[item] = RoomInfo::kTurn;
	}
	if (flags[kWentToSpiralStaircase406]) {
		static const byte items[] = {kGlove, kSyringe, kPistol, kDarts, kPenKnife};
		spots[kStaircaseSpot].approaches[kGo] = RoomInfo::kWalk;
		for (byte item : items)
			spots[kStaircaseSpot].itemApproaches[item] = RoomInfo::kWalk;
	}
}

void Scene406::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way != 4) {
		vm.comeIn(way, atOnce);
		return;
	}
	// Adrian has to look for the dinner in the freezer, and Liz shuts him in.
	vm.playMovie("VD08");
	vm.comeIn(way, true);
	vm.showGoal(16, TextStore::textId(vm._room.id, 0, 0));
}

void Scene406::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const Actor &adrian = vm._actors[kAdrian];
	if (flags[kTookParachute406])
		vm.drawAnimation(kNoParachuteChunk, 0);
	if (flags[kTookPenKnife406])
		vm.drawAnimation(kNoPenKnifeChunk, 0);
	if (vm._companion != kHandleChunk)
		vm.drawAnimation(kHandleChunk, 0);
	vm.drawActor(true);
	if (adrian.state() == kAdrianIsGone) {
		// The bowl, with the syringe and the mold until Liz takes them.
		vm.drawAnimation(kCounterChunk, 83 + flags[kTookMold406] + 2 * flags[kTookSyringe406]);
	} else {
		const uint frame = adrian.frame() +
			(adrian.state() == kAdrianListens ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0);
		vm.drawAnimation(kCounterChunk, frame);
		vm.drawAnimation(kAdrianChunk, frame);
	}
	vm.drawActor(false);
}

bool Scene406::isCovered(byte cover, Common::Point, byte zone) const {
	switch (cover) {
	case 9: return zone == 4 || zone == 7;
	case 18: return zone == 2;
	default: return true;
	}
}

void Scene406::advance(NextBigThingEngine &vm) const {
	static const struct {
		byte frame, sample;
		float side;
	} noises[] = {
		{3, 47, 0.93f}, {5, 46, 0.92f}, {12, 42, 0.92f}, {17, 43, 0.92f}, {23, 44, 0.93f}, {29, 47, 0.91f}, {36, 47, 0.93f},
		{45, 47, 0.92f}, {47, 45, 0.92f}, {53, 47, 0.92f}, {57, 46, 0.93f}, {62, 36, 0.9f}
	};
	Actor &adrian = vm._actors[kAdrian];
	adrian.advance();
	for (const auto &noise : noises) {
		// The last noise is for when he looks up. When he looks down there is none.
		if (noise.frame == adrian.frame() && adrian.state() != kAdrianLooksDown)
			vm.playEffect(noise.sample, noise.side);
	}
}

void Scene406::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kFreezerSpot:
		freezerAction(vm, verb);
		break;
	case kAdrianSpot:
		adrianAction(vm, verb, item);
		break;
	case kParachuteSpot:
		if (verb == kLook) {
			vm.say(12, 0);
		} else {
			vm.say(13, 0);
			vm.wait(160);
			vm.say(13, 1);
			vm.wait(1000);
			vm.animate(kTakeParachuteChunk, 1, 5);
			vm.playStep(0.63f);
			vm.animate(kTakeParachuteChunk, 6, 7);
			flags[kTookParachute406] = 1;
			vm.take(kParachute, 13, 2);
			updateRoom(vm);
		}
		break;
	case kSyringeSpot:
		if (verb == kLook) {
			vm.say(14, 0);
		} else {
			vm.leanPlayer(true);
			vm.say(15, 0);
			vm.leanPlayer(false);
			vm.say(15, 1);
			vm.leanPlayer(true);
			vm.say(15, 2);
			vm.restPlayer();
			vm.animate(kTakeFromCounterChunk, 2, 4);
			vm.playStep(0.84f);
			vm.animate(kTakeFromCounterChunk, 5, 7);
			flags[kTookSyringe406] = 1;
			vm.take(kSyringe, 15, 3);
			updateRoom(vm);
		}
		break;
	case kMoldSpot:
		if (verb == kLook) {
			vm.say(16, 0);
		} else {
			vm.animate(kTakeFromCounterChunk, 12, 15);
			vm.playStep(0.86f);
			vm.animate(kTakeFromCounterChunk, 16, 17);
			flags[kTookMold406] = 1;
			vm.take(kMold, 17, 0);
			updateRoom(vm);
			vm.say(17, 1);
		}
		break;
	case kBowlSpot:
		if (item)
			vm.say(item == kSyringe ? 20 : 21, 0);
		else if (verb == kLook)
			vm.say(18, vm.nextLine(kSeenBowl406, 2));
		else
			vm.say(19, vm.nextLine(kUsedBowl406, 2));
		break;
	case kKitchenKnivesSpot:
		if (item) {
			vm.say(24, 0);
		} else if (verb == kLook) {
			vm.say(22, vm.nextLine(kSeenKitchenKnives406, 2));
		} else if (!flags[kTookPenKnife406]) {
			vm.animate(kTakePenKnifeChunk, 1, 10);
			flags[kTookPenKnife406] = 1;
			vm.take(kPenKnife, 23, 0);
			updateRoom(vm);
		} else {
			vm.say(23, flags[kTookPenKnife406] < 3 ? flags[kTookPenKnife406]++ : 1 + vm._random.getRandomBit());
		}
		break;
	case kStaircaseSpot:
		staircaseAction(vm, verb, item);
		break;
	case kKitchenSpot:
		kitchenAction(vm, verb, item);
		break;
	case kPhotographSpot:
		if (item)
			vm.say(39, 0);
		else if (verb == kLook || !flags[kSeenPhotograph406])
			lookAtPhotograph(vm);
		else
			vm.say(38, vm._random.getRandomBit());
		break;
	case kSculptureSpot:
		if (verb == kLook)
			lookAtSculpture(vm);
		else
			vm.say(41, vm.nextLine(kUsedSculpture406, 2));
		break;
	default:
		break;
	}
}

void Scene406::freezerAction(NextBigThingEngine &vm, Verb verb) {
	byte *flags = vm._state.flags;
	if (verb == kLook) {
		vm.say(2, 0);
		flags[kSeenDoor406] = 1;
		updateRoom(vm);
	} else if (flags[kVisitedRoom401_2]) {
		vm.say(3, vm.nextLine(kWentToDoor406_2, 2));
	} else {
		if (!flags[kWentToDoor406]) {
			if (!flags[kSeenDoor406])
				freezerAction(vm, kLook);
			vm.walkToSpot(kFreezerSpot);
			vm.animate(kOpenFreezerChunk, 1, 10, kHandleChunk);
			vm.playEffect(48, 0.7f);
			vm.animate(kOpenFreezerChunk, 11, 13, kHandleChunk);
			flags[kWentToDoor406] = 1;
		}
		vm.enter(kColdRoom, 1);
	}
}

void Scene406::adrianAction(NextBigThingEngine &vm, Verb verb, byte item) {
	const byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(5, flags[kAsked406_92_20]);
		else
			talkToAdrian(vm);
		break;
	case kGlove:
		vm.say(7, 0);
		break;
	case kPistol:
	case kDarts:
		if (item == kPistol && !flags[kLoadedPistol400]) {
			vm.say(8, 0);
			break;
		}
		vm.say(8, 1);
		if (flags[kAsked406_92_20]) {
			vm.wait(160);
			vm.say(8, 2);
		}
		break;
	case kSkiPole:
		vm.say(10, 0);
		break;
	case kPenKnife:
		vm.say(11, 0);
		break;
	default:
		break;
	}
}

void Scene406::kitchenAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &seen = vm._state.flags[kSeenKitchen406];
	switch (item) {
	case kNoItem:
		if (!seen) {
			vm.animate(kLookIntoKitchenChunk, 1, 7);
			vm.hold(kLookIntoKitchenChunk, 8, -1, true);
			vm.say(32, 0);
			vm.animate(kLookIntoKitchenChunk, 7, 1);
			seen = 1;
			updateRoom(vm);
		} else if (verb == kLook) {
			vm.say(32, 1 + vm._random.getRandomNumber(2));
		} else {
			vm.say(33, vm._random.getRandomBit());
		}
		break;
	case kDessertCart:
		vm.say(35, 0);
		break;
	case kMold:
		vm.say(36, 0);
		break;
	default:
		vm.say(34, vm._random.getRandomNumber(2));
		break;
	}
}

void Scene406::lookAtPhotograph(NextBigThingEngine &vm) {
	byte &seen = vm._state.flags[kSeenPhotograph406];
	if (seen) {
		vm.say(37, seen < 6 ? 29 + seen++ : 30 + vm._random.getRandomNumber(4));
		return;
	}
	// The crocodile in the photograph frightens Liz so much that she runs through the zeppelin.
	vm.say(37, 0);
	vm.playMovie("VD03");
	vm.placePlayer(Common::Point(1623, 1079), 0);
	vm.say(37, 20);
	vm.leanPlayer(true);
	vm.say(37, 21);
	vm.leanPlayer(false);
	vm.say(37, 22);
	vm.leanPlayer(true);
	vm.say(37, 23);
	vm.restPlayer();
	vm.walkTo(1622, 1061, 0);
	seen = 1;
	updateRoom(vm);
}

void Scene406::lookAtSculpture(NextBigThingEngine &vm) {
	byte &last = vm._state.flags[kSeenSculpture406];
	if (!last) {
		last = 2;
		vm.say(40, 0);
		return;
	}
	// Each time Liz adds something to the list of what he cannot be. After the last line she goes on from the second one.
	for (uint line = 2; line <= last; ++line) {
		if (line > 2)
			vm.wait(160);
		vm.say(40, line > 2 ? 3 + (line - 3) % 17 : 2);
	}
	++last;
}

void Scene406::staircaseAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &visits = flags[kWentToSpiralStaircase406];
	if (!item && verb == kLook) {
		// Liz tells who is downstairs when she has been there.
		byte &told = flags[kSeenSpiralStaircase406];
		vm.say(25, visits && (!told || vm._random.getRandomBit()) ? 1 : 0);
		told = visits > 0;
		return;
	}
	if (!visits) {
		vm.say(26, 0);
		vm.walkToSpot(kStaircaseSpot);
	}
	goDownstairs(vm);
	talkToCowboy(vm, item);
	comeUpstairs(vm);
	if (item)
		return;
	if (visits == 1)
		vm.say(26, 20);
	if (visits < 6)
		++visits;
	updateRoom(vm);
}

void Scene406::goDownstairs(NextBigThingEngine &vm) {
	// There is a step after each of these frames. After the one without a side the music of the robot downstairs begins.
	static const struct {
		byte frame;
		float side;
	} steps[] = {
		{4, 0.52f}, {11, 0.51f}, {17, 0.5f}, {23, 0.51f}, {29, 0.51f}, {35, 0.54f}, {39, 0}, {42, 0.56f}, {48, 0.56f}, {54, 0.56f},
		{60, 0.55f}, {63, 0.55f}
	};
	uint frame = 1;
	for (const auto &step : steps) {
		vm.animate(kGoDownChunk, frame, step.frame);
		if (step.side)
			vm.playStep(step.side, 5);
		else
			playRobotTheme(vm, kStaircaseMusic, 14, vm._state.flags[kWentToSpiralStaircase406] ? kAnywhere : 16900);
		frame = step.frame + 1;
	}
	// Nobody is on the stairs any more.
	vm.hold(kGoDownChunk, frame);
}

void Scene406::comeUpstairs(NextBigThingEngine &vm) {
	static const struct {
		byte frame;
		float side;
	} steps[] = {
		{5, 0.56f}, {8, 0.55f}, {14, 0.56f}, {19, 0.54f}, {26, 0.53f}, {29, 0}, {31, 0.51f}, {36, 0.5f}, {42, 0.51f}, {48, 0.52f}
	};
	uint frame = 1;
	vm.playStep(0.57f, 5);
	for (const auto &step : steps) {
		vm.animate(kComeUpChunk, frame, step.frame);
		if (step.side)
			vm.playStep(step.side, step.frame < 48 ? 5 : 0);
		else
			leaveRobotTheme(vm, kStaircaseMusic);
		frame = step.frame + 1;
	}
	vm.animate(kComeUpChunk, frame, 53);
	vm.placePlayer(vm._state.position, 3);
}

void Scene406::talkToCowboy(NextBigThingEngine &vm, byte item) {
	byte *flags = vm._state.flags;
	const uint visits = flags[kWentToSpiralStaircase406];
	switch (item) {
	case kNoItem:
		if (!visits) {
			for (uint i = 1; i <= 8; ++i)
				vm.say(26, i);
		} else if (visits == 1) {
			vm.say(26, 1);
			vm.say(26, 15);
			vm.say(26, 16);
		} else {
			vm.say(26, vm._random.getRandomBit() ? 1 : 3);
			vm.say(26, visits < 6 ? 28 + visits : 30 + vm._random.getRandomNumber(3));
		}
		break;
	case kGlove:
		vm.say(27, 0);
		if (flags[kUsedGloveWithSpiralStaircase406]) {
			vm.say(27, 2);
		} else {
			vm.say(27, 1);
			vm.say(27, 3);
			vm.wait(160);
		}
		vm.say(27, 4);
		flags[kUsedGloveWithSpiralStaircase406] = 1;
		break;
	case kSyringe:
		vm.say(28, 0);
		vm.say(28, 1);
		vm.say(27, 3);
		break;
	case kPenKnife:
		for (uint i = 0; i <= 5; ++i)
			vm.say(30, i);
		vm.say(29, 2);
		break;
	default:
		// The pistol, or only its darts.
		vm.say(29, 0);
		if (item == kPistol && !flags[kLoadedPistol400]) {
			vm.say(29, 3);
			vm.say(27, 3);
		} else {
			vm.say(29, 1);
			vm.say(29, 2);
		}
		break;
	}
}

void Scene406::talkToAdrian(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	Actor &adrian = vm._actors[kAdrian];
	playRobotTheme(vm, kThemeMusic, 13, kAnywhere);
	vm.say(90, 0);
	// He goes on from where he is.
	const uint frame = adrian.frame();
	adrian.set(kAdrianFinishes);
	adrian.setFrame(frame);
	vm.waitForActor(kAdrian, kAdrianListens);
	if (!flags[kTalkedToRobot406]) {
		for (uint i = 0; i < 4; ++i) {
			vm.say(91, i);
			vm.say(90, i + 1);
		}
	}
	setUpAdrianDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 31);
			vm.say(93, 31);
			break;
		}
		adrianReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	adrian.set(kAdrianLooksDown);
	vm.waitForActor(kAdrian, kAdrianWorks);
	flags[kTalkedToRobot406] = 1;
	updateRoom(vm);
	leaveRobotTheme(vm, kThemeMusic);
}

void Scene406::setUpAdrianDialogue(NextBigThingEngine &vm) {
	// First the hat and then the hallway. The next times only one of them, by chance.
	const byte *flags = vm._state.flags;
	const bool hat = !flags[kAsked406_92_10] || vm._random.getRandomBit();
	vm._dialogue.clear();
	for (uint i = 0; i < 4; ++i)
		vm._dialogue.setOption(0, i, !i, 0, 92, i, 93, i);
	vm._dialogue.setOption(0, 4, hat, 0, 92, 10, 93, 10);
	vm._dialogue.setOption(0, 5, !hat, 0, 92, 12, 93, 12);
	vm._dialogue.setOption(0, 6, !flags[kAsked406_92_20], 0, 92, 20, 93, 20);
	vm._dialogue.setOption(0, 7, flags[kAsked406_92_20], 0, 92, 25, 93, 25);
	vm._dialogue.setOption(0, 8, true, 1, 92, 30, 93, 30);
	vm._dialogue.setOption(0, 9, true, Dialogue::kEnd, 92, 31, 93, 31);

	// The recipes.
	for (uint i = 0; i < 6; ++i)
		vm._dialogue.setOption(1, i, false, 1, 94, i, 95, i);
	vm._dialogue.showOptions(1, 3, 6, vm._random);
	vm._dialogue.setOption(1, 9, true, 0, 94, 6);
}

void Scene406::adrianReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
	case 1:
	case 2:
		vm._dialogue.showOption(0, option + 1);
		break;
	case 4:
		if (!flags[kAsked406_92_10])
			vm._dialogue.showOption(0, 5);
		flags[kAsked406_92_10] = 1;
		vm.say(92, 11);
		break;
	case 6:
		flags[kAsked406_92_20] = 1;
		updateRoom(vm);
		for (uint i = 21; i <= 23; ++i) {
			vm.say(92, i);
			vm.say(93, i);
		}
		if (flags[kVisitedRoom404])
			vm._dialogue.showOption(0, 7);
		vm.showGoal(16, TextStore::textId(vm._room.id, 93, 24));
		break;
	default:
		break;
	}
}

void Scene406::playRobotTheme(NextBigThingEngine &vm, uint channel, uint sample, uint32 start) {
	// Each of the two robots has its own music. The one of the last talk can still be there.
	Music &theme = vm._musics[channel];
	vm._quiet = true;
	vm._musics[kZeppelinMusic].leave();
	if (theme.isPlaying())
		theme.fadeTo(0.5f, 3000);
	else
		vm.playTheme(sample, 0.5f, start == kAnywhere ? 3000 : 100, start, channel);
}

void Scene406::leaveRobotTheme(NextBigThingEngine &vm, uint channel) {
	vm._musics[channel].fadeOut(4000);
	vm.resumeMusic(kZeppelinMusic, kMusicVolume, 0.5f, 4000);
	vm._quiet = false;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
