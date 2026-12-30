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
	kTalkToOracleChunk = 5, kTakeSignChunk, kOracleChunk, kFaceBackgroundChunk, kBodyChunk, kFaceChunk, kNoSignChunk = 17,
	kBoardBackgroundChunk, kHieroglyphChunk, kDropChunk = 27, kGiftChunk = 35, kTouchSignChunk, kFireChunk = 40, kTankChunk,
	kFarBoardChunk, kBoardChunk, kSmallHieroglyphChunk
};
enum {
	kExitSpot = 1, kOracleSpot, kFishbowlSpot, kEmergencyExitSpot, kSignSpot, kSmallObjectSpot, kBirdwomanSpot, kStatueSpot,
	kOtherExitSpot
};
// Dan sees the room, the face of the Oracle or the board with the hieroglyphs.
enum { kView, kGift, kFallingPlace, kFallingFrame };
enum { kWholeRoom, kFaceView, kBoardView };
enum { kOracle };
// The board has a place for eight hieroglyphs, and the test has six of them. They have the numbers of their names.
enum { kPlaces = 8, kTestPlaces = 6, kFirstHieroglyph = 20 };

class Scene302 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void nameOracle(NextBigThingEngine &vm);
	static uint countHieroglyphs(const NextBigThingEngine &vm);
	static void showOracle(NextBigThingEngine &vm, byte view);
	static void goToOracle(NextBigThingEngine &vm);
	static void leaveOracle(NextBigThingEngine &vm);
	static void oracleAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToOracle(NextBigThingEngine &vm);
	static void giveToOracle(NextBigThingEngine &vm, byte item);
	static void placeHieroglyph(NextBigThingEngine &vm, uint place, byte hieroglyph);
	static void takeTest(NextBigThingEngine &vm);
	static void winBeetle(NextBigThingEngine &vm);
	static void askOracle(NextBigThingEngine &vm);
	static void fishbowlAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void emergencyExitAction(NextBigThingEngine &vm, byte item);
	static void emergencySignAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void statueAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void setUpOracleDialogue(NextBigThingEngine &vm);
	static void oracleReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 685, 503, 3, 3, 807, 649, 3}, {2, 1056, 445, 3, 3, 1201, 516, 3}
};

static const Exit kExits[] = {{kExitSpot, kCourtyard, 4}, {kOtherExitSpot, kCourtyard, 3}};

static const Scene302 kOraclesRoomScene;

const Room kScene302 = {
	kOraclesRoom, 0, {756, 0, 1601, 0}, {4, 37, 38, 39}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kOraclesRoomScene
};

void Scene302::init(NextBigThingEngine &vm) const {
	// He leans forward to talk, and goes back.
	static const AnimationState oracleStates[] = {{0, 0, 0}, {1, 10, 2}, {10, 10, 2}, {10, 1, 0}};
	vm._actors[kOracle].setStates(oracleStates);
	vm._map.change(RoomMap::kZone, 2, 0);
	vm._map.change(RoomMap::kZone, 3, 0);
	vm._room.hotspots[kOtherExitSpot].name = kExitSpot;
	nameOracle(vm);
	updateRoom(vm);
}

void Scene302::updateRoom(NextBigThingEngine &vm) {
	if (vm._state.flags[kTookEmergencySign302])
		vm._map.change(RoomMap::kHotspot, kSignSpot, kEmergencyExitSpot);
	const bool seen = vm._state.flags[kSeenStatue302];
	vm._room.hotspots[kStatueSpot].name = seen ? kBirdwomanSpot : kStatueSpot;
	vm._room.hotspots[kStatueSpot].nameVariant = seen;
}

void Scene302::nameOracle(NextBigThingEngine &vm) {
	// He gets a new name when he has something from Dan, and another one when Dan has the beetle. At first only the new one.
	byte &names = vm._state.flags[kOracleNames302];
	const byte last = !countHieroglyphs(vm) ? 0 : !vm._state.flags[kTookBeetle302] ? 1 : 2;
	const bool fresh = last && names <= last;
	vm._room.hotspots[kOracleSpot].nameVariant = fresh ? last : vm._random.getRandomNumber(last);
	names += fresh;
}

uint Scene302::countHieroglyphs(const NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	return flags[kGaveCoin302] + flags[kGaveEmergencySign302] + flags[kGaveStaff302] + flags[kGaveDagger302] +
		flags[kGavePyramid302] * 4;
}

void Scene302::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	if (flags[kVisitedRoom302]) {
		vm.comeIn(way, atOnce);
		return;
	}
	flags[kVisitedRoom302] = 1;
	vm.comeIn(way, false);
	vm.turnPlayer(5);
	vm.say(0, 0);
	vm.walkToSpot(kOracleSpot);
	goToOracle(vm);
	vm.say(90, 0);
	vm._actors[kOracle].set(1);
	vm.waitForActor(kOracle, 2);
	showOracle(vm, kFaceView);
	vm.say(91, 0);
	vm.sayInterrupted(90, 1);
	vm.say(91, 1);
	vm.wait(160);
	vm.say(91, 2);
	vm.say(90, 3);
	vm.say(91, 3);
	vm.say(90, 4);
	vm.say(91, 4);
	vm.wait(160);
	vm.say(91, 5);
	vm.showGoal(20, TextStore::textId(vm._room.id, 91, 10));
	vm.showGoal(21, TextStore::textId(vm._room.id, 91, 11));
	showOracle(vm, kWholeRoom);
	vm._actors[kOracle].set(3);
	leaveOracle(vm);
}

void Scene302::showOracle(NextBigThingEngine &vm, byte view) {
	vm._sceneValues[kView] = view;
	vm._sceneValues[kGift] = vm._sceneValues[kFallingFrame] = 0;
	if (view == kFaceView) {
		vm._musics[kTempleMusic].leave();
		if (!vm._musics[kCharacterMusic].isPlaying())
			vm.playTheme(5, 1, 1000, kAnywhere, kCharacterMusic);
	} else if (view == kWholeRoom) {
		vm.resumeMusic(kTempleMusic, kMusicVolume);
		vm._musics[kCharacterMusic].fadeOut(2000);
	}
	vm.changeBackground(view == kFaceView ? kFaceBackgroundChunk : view == kBoardView ? kBoardBackgroundChunk : 0);
}

void Scene302::goToOracle(NextBigThingEngine &vm) {
	vm.animate(kTalkToOracleChunk, 1, 6);
	vm.playStep(0.41f);
	vm.animate(kTalkToOracleChunk, 7, 8);
	vm.hold(kTalkToOracleChunk, 8, -1, true);
}

void Scene302::leaveOracle(NextBigThingEngine &vm) {
	vm.animate(kTalkToOracleChunk, 7, 1);
	vm.playStep(0.44f);
	vm.animate(kTalkToOracleChunk, 0, 0);
}

void Scene302::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const byte pose = flags[kOraclePose302], *hieroglyphs = flags + kHieroglyph302;
	const uint count = flags[kTookBeetle302] ? 0 : countHieroglyphs(vm);
	if (vm._sceneValues[kView] == kFaceView) {
		if (count)
			vm.drawAnimation(kFarBoardChunk, 0);
		vm.drawAnimation(kBodyChunk + 2 * pose, 0);
		// In a pose he does something with his hands, in the other ones he moves his mouth.
		vm.drawAnimation(kFaceChunk + 2 * pose,
			pose == 2 ? vm._time / NextBigThingEngine::kFrameTime % 13 : vm.face(vm._speaking && !vm.isPlayerTalking()));
	} else if (vm._sceneValues[kView] == kBoardView) {
		for (uint i = 0; i < kPlaces && hieroglyphs[i]; ++i) {
			const bool falls = vm._sceneValues[kFallingFrame] && i == (uint)vm._sceneValues[kFallingPlace];
			const uint frame = falls ? vm._sceneValues[kFallingFrame] : 4;
			vm.drawAnimation(kDropChunk + i, frame);
			vm.drawAnimation(kHieroglyphChunk + i, (hieroglyphs[i] - kFirstHieroglyph) * 5 + frame);
		}
		if (vm._sceneValues[kGift])
			vm.drawAnimation(kGiftChunk, vm._sceneValues[kGift] - 1);
	} else {
		// After a test there are only its hieroglyphs.
		const uint shown = count < kPlaces ? count : (uint)kTestPlaces;
		static const byte frames[] = {0, 12, 24, 12};
		if (flags[kTookEmergencySign302])
			vm.drawAnimation(kNoSignChunk, 0);
		vm.drawAnimation(kBoardChunk, shown);
		vm.drawActor(false);
		vm.drawAnimation(kOracleChunk, vm._actors[kOracle].frame() + (vm._actors[kOracle].state() ? frames[pose] : 0));
		vm.drawAnimation(kFireChunk, vm._time / NextBigThingEngine::kFrameTime % 37);
		vm.drawAnimation(kTankChunk, vm._time / NextBigThingEngine::kFrameTime % 151);
		for (uint i = 0; i < shown && hieroglyphs[i]; ++i)
			vm.drawAnimation(kSmallHieroglyphChunk + i, hieroglyphs[i] - kFirstHieroglyph);
	}
}

bool Scene302::isCovered(byte cover, Common::Point, byte zone) const {
	switch (cover) {
	case 38: return zone == 2;
	case 39: return zone == 3;
	default: return true;
	}
}

void Scene302::advance(NextBigThingEngine &vm) const {
	Actor &actor = vm._actors[kOracle];
	const byte state = actor.state();
	actor.advance();
	// The next time he takes another pose.
	if (state == 3 && !actor.state() && vm._state.flags[kOraclePose302] != 3)
		vm._state.flags[kOraclePose302] = vm._random.getRandomNumber(2);
}

void Scene302::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kOracleSpot:
		oracleAction(vm, verb, item);
		break;
	case kFishbowlSpot:
		fishbowlAction(vm, verb, item);
		break;
	case kEmergencyExitSpot:
		emergencyExitAction(vm, item);
		break;
	case kSignSpot:
		emergencySignAction(vm, verb, item);
		break;
	case kSmallObjectSpot:
		if (verb == kLook)
			vm.say(22, vm.nextLine(kSeenSmallObject302, 2) * 2);
		else
			vm.say(23, vm.nextLine(kUsedSmallObject302, 2));
		break;
	case kBirdwomanSpot:
		switch (item) {
		case kNoItem:
			if (verb == kLook)
				vm.say(24, vm.nextLine(kSeenBirdwoman302, 2));
			else
				vm.say(25, vm.nextLine(kUsedBirdwoman302, 2));
			break;
		case kTopHat:
		case kMagicWand:
			vm.say(27, 0);
			break;
		default:
			vm.say(26, 0);
			break;
		}
		break;
	case kStatueSpot:
		statueAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene302::oracleAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kTalk) {
			talkToOracle(vm);
		} else {
			vm.say(2, flags[kTookBeetle302] ? 2 : vm.nextLine(kSeenOracle302, 2));
			nameOracle(vm);
		}
		break;
	case kTempleBat:
		vm.say(4, vm.nextLine(kUsedBatWithOracle302, 2));
		break;
	case kTopHat:
		vm.say(5, 0);
		break;
	case kMagicWand:
		vm.say(6, 0);
		break;
	case kBeetle:
		vm.say(7, 0);
		break;
	case kBookOfTheDead:
		vm.say(8, 0);
		break;
	default:
		if (flags[kTookBeetle302])
			vm.say(9, 8);
		else if (flags[kGaveEverything302])
			vm.say(9, 7);
		else
			giveToOracle(vm, item);
		break;
	}
}

void Scene302::talkToOracle(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	if (flags[kGaveEverything302] && !flags[kTookBeetle302]) {
		if (flags[kPostponedExam302] == 1) {
			vm.say(97, 5);
			flags[kPostponedExam302] = 2;
		}
		goToOracle(vm);
		vm._musics[kTempleMusic].leave();
		vm.say(97, 6);
		takeTest(vm);
		return;
	}
	goToOracle(vm);
	if (!flags[kTookBeetle302])
		vm.say(90, 15);
	vm._actors[kOracle].set(1);
	vm.waitForActor(kOracle, 2);
	showOracle(vm, kFaceView);
	if (flags[kTookBeetle302]) {
		vm.sayInterrupted(3, 0);
		vm.say(3, 1 + vm.nextLine(kFinalAnswers302, 2));
		nameOracle(vm);
	} else {
		askOracle(vm);
	}
	showOracle(vm, kWholeRoom);
	vm._actors[kOracle].set(3);
	leaveOracle(vm);
}

void Scene302::giveToOracle(NextBigThingEngine &vm, byte item) {
	// There is something written on each thing.
	static const struct {
		byte item;
		Flag given;
		byte line, hieroglyphs[4], pictures[4];
	} gifts[] = {
		{kCoin, kGaveCoin302, 3, {24}, {6}}, {kStaff, kGaveStaff302, 1, {27}, {8}},
		{kEmergencySign, kGaveEmergencySign302, 1, {23}, {7}}, {kDagger, kGaveDagger302, 1, {20}, {1}},
		{kPyramid, kGavePyramid302, 2, {26, 21, 25, 22}, {2, 3, 4, 5}}
	};
	byte *flags = vm._state.flags;
	for (const auto &gift : gifts) {
		if (gift.item != item)
			continue;
		if (flags[gift.given]) {
			vm.say(9, item == kPyramid ? 6 : 5);
			vm._held = 0;
			nameOracle(vm);
			return;
		}
		vm.walkToSpot(kOracleSpot);
		goToOracle(vm);
		showOracle(vm, kBoardView);
		uint place = countHieroglyphs(vm);
		if (!place)
			vm.playMovie("VC09");
		vm.say(9, 0);
		for (uint i = 0; i < ARRAYSIZE(gift.hieroglyphs) && gift.hieroglyphs[i]; ++i) {
			vm._sceneValues[kGift] = gift.pictures[i];
			placeHieroglyph(vm, place++, gift.hieroglyphs[i]);
			vm.wait(500);
		}
		vm.say(9, gift.line);
		if (item == kCoin)
			vm.say(9, 4);
		flags[gift.given] = 1;
	}
	vm._held = 0;
	if (countHieroglyphs(vm) == kPlaces) {
		flags[kGaveEverything302] = flags[kPostponedExam302] = 1;
		vm.showGoal(20, TextStore::textId(vm._room.id, 98, 0));
		vm.say(97, 0);
		vm.say(98, 1);
		vm.say(97, 1);
		vm._musics[kTempleMusic].leave();
		vm.say(98, 2);
		takeTest(vm);
	} else {
		showOracle(vm, kWholeRoom);
		leaveOracle(vm);
		nameOracle(vm);
	}
}

void Scene302::placeHieroglyph(NextBigThingEngine &vm, uint place, byte hieroglyph) {
	vm._state.flags[kHieroglyph302 + place] = hieroglyph;
	vm._sceneValues[kFallingPlace] = place;
	for (uint frame = 1; vm.running() && frame <= 4; ++frame) {
		vm._sceneValues[kFallingFrame] = frame;
		if (frame == 2)
			vm.playEffect(40, (2 + place) / 10.0f, 0.7f);
		vm.wait(NextBigThingEngine::kFrameTime);
	}
}

void Scene302::takeTest(NextBigThingEngine &vm) {
	// Six hieroglyphs come, with six names: only one of them has its own. The player has to find it five times.
	byte *flags = vm._state.flags, &answers = flags[kRightAnswers302];
	answers = 0;
	vm._inConversation = true;
	bool right = true;
	while (vm.running() && right && answers < 5) {
		vm.playTheme(15, kMusicVolume, 0, 0, kCharacterMusic);
		vm.say(98, 10 + answers);
		showOracle(vm, kBoardView);
		Common::fill(flags + kHieroglyph302, flags + kHieroglyph302 + kPlaces, 0);
		byte hieroglyphs[] = {20, 22, 24, 25, 23, 27, 21, 26};
		// The last two are not there, and their names take two other places. These two are too much like each other.
		const byte *missing = hieroglyphs + kTestPlaces;
		do {
			for (uint i = kPlaces - 1; answers < 4 && i; --i)
				SWAP(hieroglyphs[i], hieroglyphs[vm._random.getRandomNumber(i)]);
		} while (answers < 4 && missing[0] + missing[1] == 21 + 26 && (missing[0] == 21 || missing[0] == 26));
		byte names[kTestPlaces];
		const uint place = vm._random.getRandomNumber(kTestPlaces - 1);
		Common::copy(hieroglyphs, hieroglyphs + kTestPlaces, names);
		names[place] = missing[0];
		names[(place + kTestPlaces - 1) % kTestPlaces] = missing[1];
		vm._dialogue.clear();
		for (uint i = 0; i < kTestPlaces; ++i) {
			placeHieroglyph(vm, i, hieroglyphs[i]);
			vm._dialogue.setOption(0, i, true, 0, 96, i == place ? hieroglyphs[i] : names[(i + 2) % kTestPlaces], 0, 0, true,
				true);
		}
		const int option = vm.choose();
		if (option < 0) {
			answers = 0;
			break;
		}
		vm.say(97, vm._dialogue.option(option).variant);
		right = option == (int)place;
		vm._musics[kCharacterMusic].fadeOut(200);
		vm.playMusic(3, right ? 16 : 17, 1);
		if (right) {
			vm.say(98, 50 + answers++);
			if (answers == 4)
				vm.say(97, 53);
		} else {
			vm.say(98, 40 + flags[kFailedExams302]);
			if (flags[kFailedExams302] % 2)
				vm.say(97, 45);
			flags[kFailedExams302] = (flags[kFailedExams302] + 1) % 6;
		}
	}
	if (answers == 5 && vm.running())
		winBeetle(vm);
	vm._inConversation = false;
	vm.resumeMusic(kTempleMusic, kMusicVolume);
	showOracle(vm, kWholeRoom);
	leaveOracle(vm);
	nameOracle(vm);
	if (answers == 5) {
		vm.walkToSpot(kExitSpot);
		vm.enter(kCourtyard, 8);
	}
}

void Scene302::winBeetle(NextBigThingEngine &vm) {
	vm.showGoal(21, TextStore::textId(vm._room.id, 97, 54));
	vm.say(98, 55);
	vm.playTheme(5, 1, 2500, kAnywhere, kCharacterMusic);
	vm.say(97, 55);
	vm.say(98, 56);
	vm.playMovie("VC10");
	vm.playMovie("VC11");
	vm.addItem(kBeetle);
	vm.showItem(kBeetle, 97, 60, -1, -1, vm._room.id);
	vm._state.flags[kTookBeetle302] = 1;
	vm._state.flags[kOraclePose302] = 3;
	showOracle(vm, kFaceView);
	vm._actors[kOracle].set(2);
	vm.say(98, 60);
	for (uint i = 1; i <= 6; ++i) {
		vm.say(97, 60 + i);
		vm.say(98, 60 + i);
		if (i < 4)
			vm.wait(i < 3 ? 2000 : 1000);
	}
	vm.say(97, 67);
}

void Scene302::askOracle(NextBigThingEngine &vm) {
	setUpOracleDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 40);
			vm.say(93, 40);
			break;
		}
		// What one reads is shorter than what Dan says. The last option of each menu is the same.
		const Dialogue::Option chosen = vm._dialogue.option(option);
		vm.sayInterrupted(chosen.row, chosen.variant + (option != 19), 200);
		if (option != 19 && menu * 100 + option != 1)
			vm.say(chosen.row + 1, chosen.variant + 1);
		oracleReply(vm, menu, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
}

void Scene302::fishbowlAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kUse) {
			vm.say(11, flags[kUsedFishbowl302] < 2 ? flags[kUsedFishbowl302]++ : vm._random.getRandomNumber(99) < 25);
		} else if (!flags[kAsked302_94_34]) {
			vm.say(10, vm.nextLine(kSeenFishbowl302, 2));
		} else if (flags[kSeenFishbowl302] < 4) {
			flags[kSeenFishbowl302] = MAX<byte>(3, flags[kSeenFishbowl302] + 1);
			vm.say(10, flags[kSeenFishbowl302] - 1);
		} else {
			vm.say(10, vm._random.getRandomNumber(99) < 25 ? 2 : 3);
		}
		break;
	case kMagicWand:
		vm.say(13, 0);
		break;
	case kBeetle:
		vm.say(14, 0);
		break;
	default:
		vm.say(12,
			flags[kUsedThingsWithFishbowl302] < 2 ? flags[kUsedThingsWithFishbowl302]++ : vm._random.getRandomNumber(99) < 25);
		break;
	}
}

void Scene302::emergencyExitAction(NextBigThingEngine &vm, byte item) {
	// Some lines are for the whole game.
	static const byte others[] = {52, 54, 56};
	const uint roll = vm._random.getRandomNumber(4);
	if (!item)
		vm.say(15, vm.nextLine(kWentToEmergencyExit302, 3));
	else if (roll < 2)
		vm.say(16, roll);
	else
		vm.speak(TextStore::textId(0, others[roll - 2], 0));
}

void Scene302::emergencySignAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(17, vm.nextLine(kSeenEmergencySign302, 2));
		} else {
			// The first time Dan wants to know whether it moves.
			const bool first = !flags[kUsedEmergencySign302];
			if (first && flags[kSeenEmergencySign302] < 2)
				vm.say(17, 1);
			if (first || vm._random.getRandomNumber(99) < 25) {
				vm.walkToSpot(kSignSpot);
				vm.animate(kTouchSignChunk, 1, 7);
				vm.playEffect(42, 0.78f);
				vm.animate(kTouchSignChunk, 8, 29);
			}
			flags[kUsedEmergencySign302] = 1;
			vm.say(18, 0);
		}
		break;
	case kDagger:
		vm._held = 0;
		vm.animate(kTakeSignChunk, 1, 13);
		vm.playEffect(41, 0.78f);
		vm.animate(kTakeSignChunk, 14, 26);
		flags[kTookEmergencySign302] = 1;
		updateRoom(vm);
		vm.addItem(kEmergencySign);
		vm.showItem(kEmergencySign, 19, 0, -1, -1, vm._room.id);
		break;
	case kMagicWand:
		vm.say(20, 0);
		break;
	default:
		vm.say(21, 0);
		break;
	}
}

void Scene302::statueAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(28, flags[kSeenStatue302] < 3 ? flags[kSeenStatue302]++ : 1 + vm._random.getRandomBit());
			updateRoom(vm);
		} else {
			vm.say(29, !flags[kSeenStatue302] ? 0 : vm._random.getRandomBit());
		}
		break;
	default:
		vm.say(30, 0);
		break;
	}
}

void Scene302::setUpOracleDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, false, 0, 92, 0, 0, 0, true, true);
	vm._dialogue.setOption(0, 1, false, 0, 92, 3, 0, 0, true, true);
	vm._dialogue.setOption(0, 2, false, 0, 92, 20, 0, 0, true, true);
	vm._dialogue.setOption(0, 3, false, 0, 92, 22, 0, 0, true, true);
	if (!countHieroglyphs(vm))
		vm._dialogue.showOption(0, 0);
	else if (!flags[kGaveEverything302])
		vm._dialogue.showOption(0, 1);
	else if (!flags[kTookBeetle302])
		vm._dialogue.showOption(0, 3);
	vm._dialogue.setOption(0, 4, true, 0, 92, 30, 0, 0, true, true);
	vm._dialogue.setOption(0, 5, true, 1, 92, 32, 0, 0, true, true);
	vm._dialogue.setOption(0, 6, true, 2, 92, 34, 0, 0, true, true);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 40, 0, 0, true, true);
	vm._dialogue.setOption(1, 0, true, 1, 94, 0, 0, 0, true, true);
	vm._dialogue.setOption(1, 1, true, 1, 94, 2, 0, 0, true, true);
	vm._dialogue.setOption(1, 2, false, 1, 94, 10, 0, 0, true, true);
	if (flags[kOpenedSarcophagus304])
		vm._dialogue.showOption(1, 2);
	vm._dialogue.setOption(1, 3, true, 1, 94, 14, 0, 0, true, true);
	vm._dialogue.setOption(1, 19, true, 0, 94, 18, 0, 0, true, true);
	vm._dialogue.setOption(2, 0, true, 2, 94, 30, 0, 0, true, true);
	vm._dialogue.setOption(2, 1, true, 2, 94, 32, 0, 0, true, true);
	vm._dialogue.setOption(2, 2, true, 2, 94, 34, 0, 0, true, true);
	vm._dialogue.setOption(2, 3, false, 2, 94, 40, 0, 0, true, true);
	vm._dialogue.setOption(2, 4, false, 2, 94, 44, 0, 0, true, true);
	if (flags[kAsked301_94_1])
		vm._dialogue.showOption(2, 4);
	vm._dialogue.setOption(2, 19, true, 0, 94, 46, 0, 0, true, true);
}

void Scene302::oracleReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
		vm.say(92, 2);
		vm.say(93, 2);
		break;
	case 1:
		// He counts them.
		vm.say(93, countHieroglyphs(vm) < 7 ? 3 + countHieroglyphs(vm) : 10);
		if (countHieroglyphs(vm) == 7) {
			vm.say(92, 11);
			vm.say(93, 11);
		}
		vm._dialogue.showOption(0, 2);
		break;
	case 3:
		vm.say(92, 24);
		break;
	case 101:
		vm.say(94, 4);
		vm.say(95, 4);
		vm.say(94, 5);
		break;
	case 102:
		vm.say(94, 12);
		vm.say(95, 12);
		vm.say(94, 13);
		vm.say(95, 13);
		break;
	case 103:
		vm.say(94, 16);
		vm.say(95, 16);
		vm.say(94, 17);
		break;
	case 202:
		flags[kAsked302_94_34] = 1;
		vm._dialogue.showOption(2, 3);
		break;
	case 203:
		vm.sayInterrupted(94, 42, 200);
		vm.say(95, 42);
		vm.say(94, 43);
		break;
	case 19:
		vm.say(93, 40);
		break;
	case 119:
		vm.say(95, 19);
		break;
	case 219:
		vm.say(95, 47);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
