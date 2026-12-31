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
	kBathChunk = 5, kLookVaseChunk = 7, kDanChunk, kKromHaChunk, kLastBackgroundChunk, kLastBathChunk, kLastDanChunk,
	kLastKromHaChunk
};
enum { kKromHaSpot = 2, kVaseSpot, kBedSpot, kBathSpot, kPlantSpot, kTerraceSpot };
enum { kKromHaListens, kKromHaPause, kAfterEmbrace };
// They stay in each other's arms until the player does something else.
enum { kDanEmbraces = 5, kKromHaEmbraces = 8 };
enum { kDanActor, kKromHa };

class Scene301 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override;
	void runDialogueEvent(NextBigThingEngine &vm, byte event) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool isCovered(byte cover, Common::Point position, byte) const override { return cover != 6 || position.y < 755; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	bool interrupt(NextBigThingEngine &vm) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playNoise(1, 10, 0.1f, 0.6f); }

private:
	static void wakeWithKromHa(NextBigThingEngine &vm);
	static bool canKromHaTalk(const NextBigThingEngine &vm);
	static bool isDanWithKromHa(const NextBigThingEngine &vm);
	static void moveKromHa(NextBigThingEngine &vm, byte state);
	static void advanceKromHa(NextBigThingEngine &vm);
	static void kromHaAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void talkToKromHa(NextBigThingEngine &vm);
	static void leaveKromHa(NextBigThingEngine &vm);
	static void vaseAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void bedAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void plantAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void setUpKromHaDialogue(NextBigThingEngine &vm);
	static void kromHaReply(NextBigThingEngine &vm, uint menu, uint option);
	static void openPassage(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 1339, 761, 1, 0, 1339, 761, 1}, {2, 50, 680, 3, 3, 436, 786, 3}
};

static const Exit kExits[] = {{1, kCourtyard, 7}};

static const Scene301 kBedroomScene;

const Room kScene301 = {
	kBedroom, 0, {425, 0, 1358, 0}, {4, 6}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kBedroomScene
};

void Scene301::init(NextBigThingEngine &vm) const {
	static const AnimationState kromHaStates[] = {
		// She waits and listens, also when she leans forward.
		{0, 0, 16}, {1, 10, 2}, {11, 11, 2}, {10, 1, 0}, {30, 32, 5}, {33, 33, 5}, {32, 30, 2},
		// The embrace, with Dan who takes a coin, and its end.
		{52, 65, 8}, {66, 86, 8}, {87, 111, 10}, {113, 115, 11}, {116, 116, 11}, {135, 147, 3},
		// She stands in two other ways.
		{151, 159, 14}, {160, 160, 15}, {159, 151, 0}, {164, 169, 17}, {170, 170, 18}, {169, 164, 0},
		// The end of the chapter.
		{0, 0, 20}, {41, 42, 20}, {19, 21, 22}, {22, 22, 22}, {21, 19, 19}
	};
	static const AnimationState danStates[] = {
		// In the first state he is the usual player.
		{0, 0, 0}, {1, 16, 2}, {17, 17, 2}, {16, 1, 0}, {52, 65, 5}, {66, 86, 5}, {87, 111, 7}, {113, 115, 8}, {116, 116, 8},
		{135, 144, 0}, {0, 0, 10}, {19, 21, 12}, {22, 22, 12}, {21, 19, 10}
	};
	vm._actors[kKromHa].setStates(kromHaStates);
	vm._actors[kDanActor].setStates(danStates);
	vm._map.change(RoomMap::kZone, 2, 0);
	if (vm._state.flags[kSeenKromHa301])
		vm._room.hotspots[kKromHaSpot].nameVariant = 1;
	if (vm._state.flags[kFoundPassage300]) {
		vm._room.width = NextBigThingEngine::kWidth;
		vm._camera = Common::Point();
		vm.changeBackground(kLastBackgroundChunk);
	} else if (vm._state.flags[kEmbraced301]) {
		vm._actors[kDanActor].set(kDanEmbraces);
		moveKromHa(vm, kKromHaEmbraces);
		vm.playTheme(7, 1, 0, 0, kLoveMusic);
	} else {
		static const byte poses[] = {0, 14, 17};
		moveKromHa(vm, poses[vm._random.getRandomNumber(ARRAYSIZE(poses) - 1)]);
	}
}

void Scene301::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way == 1)
		wakeWithKromHa(vm);
	else if (way == 3)
		openPassage(vm);
	else
		vm.comeIn(way, atOnce);
}

void Scene301::wakeWithKromHa(NextBigThingEngine &vm) {
	vm.playTheme(6, kMusicVolume, 2500, 0, kCharacterMusic);
	vm.placePlayer(vm._room.hotspots[kKromHaSpot].walkPoint, vm._room.hotspots[kKromHaSpot].facing);
	vm._state.flags[kVisitedRoom301] = 1;
	vm._actors[kDanActor].set(2);
	vm._sceneValues[kKromHaListens] = 1;
	moveKromHa(vm, 2);
	vm.say(90, 0);
	vm.say(91, 0);
	vm.sayInterrupted(90, 1);
	vm.say(91, 1);
	vm.say(90, 2);
	vm.say(91, 2);
	vm.say(90, 3);
	vm.say(91, 4);
	moveKromHa(vm, 4);
	vm.waitForActor(kKromHa, 5);
	vm.say(91, 5);
	vm.sayInterrupted(90, 6);
	vm.say(91, 6);
	vm.say(90, 7);
	vm.showGoal(19, TextStore::textId(vm._room.id, 91, 10));
	vm.showGoal(18, TextStore::textId(vm._room.id, 91, 11));
	moveKromHa(vm, 2);
	vm.say(91, 20);
	leaveKromHa(vm);
	vm._musics[kCharacterMusic].fadeOut(3000);
}

void Scene301::draw(NextBigThingEngine &vm) const {
	const bool last = vm._state.flags[kFoundPassage300];
	vm.drawAnimation(last ? kLastBathChunk : kBathChunk, vm._time / 40 % 48);
	vm.drawAnimation(last ? kLastKromHaChunk : kKromHaChunk,
		vm._actors[kKromHa].frame() + (canKromHaTalk(vm) ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	if (vm._actors[kDanActor].state())
		vm.drawAnimation(last ? kLastDanChunk : kDanChunk,
			vm._actors[kDanActor].frame() + (isDanWithKromHa(vm) ? vm.face(vm.isPlayerTalking()) : 0));
	else
		vm.drawActor(false);
}

bool Scene301::canKromHaTalk(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kKromHa].state();
	return state == 2 || state == 5 || state == 14 || state == 17 || state == 19 || state == 22;
}

bool Scene301::isDanWithKromHa(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kDanActor].state();
	return state == 2 || state == 8 || state == 10 || state == 12;
}

bool Scene301::areActorsStill(const NextBigThingEngine &vm) const {
	return isDanWithKromHa(vm) && (canKromHaTalk(vm) || (vm._actors[kKromHa].state() == 20 && !vm._sceneValues[kKromHaListens]));
}

void Scene301::moveKromHa(NextBigThingEngine &vm, byte state) {
	vm._actors[kKromHa].set(state);
	if (state == 0 || state == 14 || state == 17)
		vm._sceneValues[kKromHaPause] = 60 + vm._random.getRandomNumber(35);
}

void Scene301::advanceKromHa(NextBigThingEngine &vm) {
	// Her steps, forwards and backwards.
	static const struct {
		byte state, frame;
		float side;
	} steps[] = {{1, 7, 0.7f}, {3, 1, 0.7f}, {12, 142, 0.69f}, {13, 157, 0.75f}, {15, 151, 0.74f}, {16, 169, 0.74f}, {18, 164, 0.74f}};
	Actor &actor = vm._actors[kKromHa];
	const byte state = actor.state();
	const bool listens = vm._sceneValues[kKromHaListens];
	int next = -1;
	switch (state) {
	case 0:
	case 14:
	case 17:
		if (listens || !vm._sceneValues[kKromHaPause])
			next = state ? state + 1 : listens ? 1 : vm._random.getRandomBit() ? 13 : 16;
		else
			--vm._sceneValues[kKromHaPause];
		break;
	case kKromHaEmbraces:
		if (actor.isAtEnd() && vm._sceneValues[kAfterEmbrace])
			next = vm._sceneValues[kAfterEmbrace] == 1 ? 9 : 10;
		break;
	case 19:
		if (!listens)
			next = 20;
		break;
	case 20:
		if (actor.isAtEnd() && listens)
			next = 19;
		break;
	default:
		break;
	}
	if (next >= 0)
		moveKromHa(vm, next);
	else if (state != 0 && state != 14 && state != 17 && state != 19)
		actor.advance();
	if (actor.state() != state && next < 0)
		moveKromHa(vm, actor.state());
	for (const auto &step : steps) {
		if (actor.state() == step.state && actor.frame() == step.frame)
			vm.playStep(step.side, 0);
	}
}

void Scene301::advance(NextBigThingEngine &vm) const {
	advanceKromHa(vm);
	Actor &actor = vm._actors[kDanActor];
	if (actor.state() == kDanEmbraces && actor.isAtEnd() && vm._sceneValues[kAfterEmbrace])
		actor.set(vm._sceneValues[kAfterEmbrace] == 1 ? 6 : 7);
	else
		actor.advance();
	const uint frame = actor.frame();
	switch (actor.state()) {
	case 1:
		if (frame == 10)
			vm.playStep(0.65f);
		break;
	case 3:
		if (frame == 3)
			vm.playStep(0.65f);
		break;
	case 4:
		if (frame == 60)
			vm.playStep(0.69f);
		break;
	case 6:
		// The coins.
		if (frame == 93)
			vm.playEffect(20, 0.6f, 0.3f);
		break;
	default:
		break;
	}
}

void Scene301::runDialogueEvent(NextBigThingEngine &vm, byte) const {
	moveKromHa(vm, 4);
}

void Scene301::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	switch (spot) {
	case kKromHaSpot:
		kromHaAction(vm, verb, item);
		break;
	case kVaseSpot:
		vaseAction(vm, verb, item);
		break;
	case kBedSpot:
		bedAction(vm, verb, item);
		break;
	case kBathSpot:
		switch (item) {
		case kNoItem:
			if (verb == kLook)
				vm.say(20, vm.nextLine(kSeenBath301, 3));
			else
				vm.say(21, vm.nextLine(kUsedBath301, 2));
			break;
		case kTempleBat:
		case kStaff:
		case kPyramid:
			vm.say(22, 0);
			break;
		default:
			vm.say(23, vm.nextLine(kUsedThingsWithBath301, 3));
			break;
		}
		break;
	case kPlantSpot:
		plantAction(vm, verb, item);
		break;
	case kTerraceSpot:
		vm.say(28, vm._random.getRandomBit());
		break;
	default:
		break;
	}
}

void Scene301::kromHaAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			byte &seen = flags[kSeenKromHa301];
			const uint line = seen < 4 ? seen++ : vm._random.getRandomBit() ? 1 : 2 + vm._random.getRandomBit();
			vm.say(2, line);
			vm._room.hotspots[kKromHaSpot].nameVariant = 1;
		} else {
			talkToKromHa(vm);
		}
		break;
	case kTopHat:
	case kMagicWand:
		vm.say(5, 0);
		break;
	case kBeetle:
		vm.say(6, 0);
		break;
	case kBookOfTheDead:
		vm.say(7, 0);
		break;
	case kRemoteControl:
		vm.say(8, 0);
		break;
	default:
		vm.say(4, vm.nextLine(kUsedThingsWithKromHa301, 2));
		break;
	}
}

void Scene301::talkToKromHa(NextBigThingEngine &vm) {
	vm._actors[kDanActor].set(1);
	vm.waitForActor(kDanActor, 2);
	vm._musics[kTempleMusic].leave();
	vm.playTheme(6, kMusicVolume, 2500, 0, kCharacterMusic);
	vm.say(90, 21);
	vm._sceneValues[kKromHaListens] = 1;
	vm.waitForActor(kKromHa, 0);
	moveKromHa(vm, 1);
	vm.waitForActor(kKromHa, 2);
	vm.say(91, 21);
	setUpKromHaDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 30);
			vm.say(93, 30);
			break;
		}
		kromHaReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
		if (vm._actors[kKromHa].state() == 5) {
			moveKromHa(vm, 6);
			vm.waitForActor(kKromHa, 2);
		}
	}
	vm._inConversation = false;
	vm._musics[kCharacterMusic].fadeOut(3000);
	if (vm._state.flags[kEmbraced301]) {
		vm.playTheme(7, 1, 0, 0, kLoveMusic);
	} else {
		vm.resumeMusic(kTempleMusic, kMusicVolume);
		leaveKromHa(vm);
	}
}

void Scene301::leaveKromHa(NextBigThingEngine &vm) {
	vm._sceneValues[kKromHaListens] = 0;
	moveKromHa(vm, 3);
	vm._actors[kDanActor].set(3);
	vm.waitForActor(kKromHa, 0);
	vm.waitForActor(kDanActor, 0);
}

bool Scene301::interrupt(NextBigThingEngine &vm) const {
	byte *flags = vm._state.flags;
	if (!flags[kEmbraced301])
		return false;
	// The vase is behind the back of Krom-Ha.
	const bool vase = vm._spot == kVaseSpot && vm._verb == kUse && !vm._held;
	vm._busy = true;
	vm._spot = 0;
	if (vase && !flags[kTookCoin301]) {
		vm._sceneValues[kAfterEmbrace] = 1;
		vm.waitForActor(kDanActor, 7);
		vm._musics[kLoveMusic].fadeOut(5000);
		vm.resumeMusic(kTempleMusic, kMusicVolume, 0.5f, 5000);
		flags[kTookCoin301] = 1;
		vm.take(kCoin, 10, 2);
		vm.waitForActor(kDanActor, 8);
		vm.say(1, 2);
	} else {
		vm._sceneValues[kAfterEmbrace] = 2;
		vm.waitForActor(kDanActor, 8);
		vm.say(1, vase ? 3 : flags[kReleaseLine301]);
		if (!vase)
			flags[kReleaseLine301] = (flags[kReleaseLine301] + 1) % 5;
		vm._musics[kLoveMusic].fadeOut(3000);
		vm.resumeMusic(kTempleMusic, kMusicVolume, 0.5f, 2500);
	}
	vm._sceneValues[kKromHaListens] = vm._sceneValues[kAfterEmbrace] = 0;
	vm._actors[kDanActor].set(9);
	moveKromHa(vm, 12);
	vm.waitForActor(kKromHa, 3);
	flags[kEmbraced301] = 0;
	vm._busy = false;
	vm.updatePointer();
	return vase;
}

void Scene301::vaseAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (!flags[kSeenVase301] && !flags[kTookCoin301] && (verb == kLook || !flags[kUsedVase301])) {
			vm.walkToSpot(kVaseSpot);
			vm.animate(kLookVaseChunk, 1, 6);
			vm.playStep(0.58f);
			vm.animate(kLookVaseChunk, 7, 23);
			vm.animate(kLookVaseChunk, 8, 2);
			vm.playStep(0.57f);
			vm.animate(kLookVaseChunk, 1, 0);
			if (verb == kUse)
				flags[kSeenVase301] = 1;
		}
		if (verb == kUse) {
			vm.say(10, flags[kTookCoin301] ? 3 : vm.nextLine(kUsedVase301, 2));
		} else if (!flags[kTookCoin301]) {
			vm.say(9, 1 + vm.nextLine(kSeenVase301, 2));
		} else if (!flags[kSeenVase301_2]) {
			flags[kSeenVase301_2] = 1;
			vm.say(9, 2);
		} else {
			vm.say(9, vm._random.getRandomBit() ? 2 : vm._random.getRandomBit() ? 1 : 3);
		}
		break;
	case kTempleBat:
	case kStaff:
		vm.say(12, 0);
		break;
	case kTopHat:
		vm.say(13, 1);
		break;
	case kMagicWand:
		vm.say(14, 0);
		break;
	default:
		vm.say(11, 0);
		break;
	}
}

void Scene301::bedAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(15, vm.nextLine(kSeenBed301, 3));
		else
			vm.say(16, vm.nextLine(kUsedBed301, 3));
		break;
	case kTopHat:
		vm.say(17, 0);
		break;
	case kMagicWand:
		vm.say(18, 0);
		break;
	case kRemoteControl:
		vm.say(19, 0);
		break;
	default:
		break;
	}
}

void Scene301::plantAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(24, vm.nextLine(kSeenPlant301, 2));
		else
			vm.say(25, vm.nextLine(kUsedPlant301, 2));
		break;
	case kDagger:
		vm.say(26, 0);
		break;
	case kMagicWand:
		vm.say(27, 0);
		if (vm._state.flags[kSeenPlant301] < 2) {
			vm.wait(160);
			vm.say(27, 1);
		}
		break;
	default:
		break;
	}
}

void Scene301::setUpKromHaDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, true, 1, 92, 0, 0, 0, true, false, 3, 1);
	vm._dialogue.setOption(0, 1, false, 0, 92, 1, 93, 1);
	vm._dialogue.setOption(0, 2, false, 0, 92, 2, 93, 2);
	vm._dialogue.showOption(0, 1 + (flags[kAsked301_92_1] < 2 ? flags[kAsked301_92_1] : vm._random.getRandomBit()));
	if (!flags[kVisitedRoom302]) {
		vm._dialogue.setOption(0, 3, true, 0, 92, 10, 93, 10);
	} else if (!flags[kGaveEverything302]) {
		if (!flags[kAsked301_92_11])
			vm._dialogue.setOption(0, 4, true, 0, 92, 11, 93, 11, true, false, 3, 1);
		else if (flags[kAsked301_92_11] == 1)
			vm._dialogue.setOption(0, 6, true, 0, 92, 14, 93, 14);
		else if (vm._random.getRandomNumber(99) < 50)
			vm._dialogue.setOption(0, 4, true, 0, 92, 11, 93, 11);
		else
			vm._dialogue.setOption(0, 6, true, 0, 92, 14, 93, 14);
	} else if (!flags[kTookBeetle302]) {
		if (!flags[kAsked301_92_13])
			vm._dialogue.setOption(0, 5, true, 0, 92, 13, 93, 13);
		else if (flags[kAsked301_92_13] == 1)
			vm._dialogue.setOption(0, 6, true, 0, 92, 14, 93, 14);
		else if (vm._random.getRandomNumber(99) < 50)
			vm._dialogue.setOption(0, 5, true, 0, 92, 13, 93, 13);
		else
			vm._dialogue.setOption(0, 6, true, 0, 92, 14, 93, 14);
	} else {
		vm._dialogue.setOption(0, 7, true, 0, 92, 16, 93, 16);
	}
	vm._dialogue.setOption(0, 8, false, Dialogue::kEnd, 92, 20, 93, 20, true, false, 3, 1);
	vm._dialogue.setOption(0, 9, false, Dialogue::kEnd, 92, 21, 93, 21, true, false, 3, 1);
	vm._dialogue.setOption(0, 10, false, Dialogue::kEnd, 92, 22, 93, 22, true, false, 3, 1);
	vm._dialogue.setOption(0, 11, false, Dialogue::kEnd, 92, 23, 93, 23, true, false, 3, 1);
	vm._dialogue.setOption(0, 12, false, Dialogue::kEnd, 92, 24, 93, 24, true, false, 3, 1);
	vm._dialogue.setOption(0, 13, false, Dialogue::kEnd, 92, 25, 93, 25, true, false, 3, 1);
	vm._dialogue.setOption(0, 14, false, Dialogue::kEnd, 92, 26, 93, 26, true, false, 3, 1);
	vm._dialogue.showOption(0, 8 + flags[kEmbraceLine301]);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 30, 93, 30);
	vm._dialogue.setOption(1, 0, false, 1, 94, 0, 95, 0);
	vm._dialogue.setOption(1, 1, false, 1, 94, 1, 95, 1, true, false, 3, 1);
	vm._dialogue.setOption(1, 2, false, 1, 94, 2, 95, 2, true, false, 3, 1);
	vm._dialogue.setOption(1, 3, false, 1, 94, 3, 95, 3);
	vm._dialogue.setOption(1, 4, false, 1, 94, 4, 95, 4);
	switch (flags[kAsked301_94_0]) {
	case 0:
	case 1:
		vm._dialogue.showOption(1, flags[kAsked301_94_0]);
		break;
	case 2:
		vm._dialogue.showOption(1, vm._random.getRandomBit());
		break;
	}
	if (flags[kAsked302_94_34] == 1)
		vm._dialogue.showOption(1, 2);
	switch (flags[kAsked301_94_3]) {
	case 0:
	case 1:
		vm._dialogue.showOption(1, 3 + flags[kAsked301_94_3]);
		break;
	case 2:
		vm._dialogue.showOption(1, 3 + vm._random.getRandomBit());
		break;
	}
	vm._dialogue.setOption(1, 5, true, 0, 94, 5);
}

void Scene301::kromHaReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 1:
	case 2:
		if (flags[kAsked301_92_1] < 2)
			++flags[kAsked301_92_1];
		break;
	case 4:
		vm.say(92, 12);
		if (flags[kAsked301_92_11] < 2)
			++flags[kAsked301_92_11];
		break;
	case 5:
		if (flags[kAsked301_92_13] < 2)
			++flags[kAsked301_92_13];
		break;
	case 6:
		vm.say(92, 15);
		moveKromHa(vm, 4);
		vm.waitForActor(kKromHa, 5);
		vm.say(93, 15);
		if (flags[kAsked301_92_11] > 0)
			flags[kAsked301_92_11] = 2;
		if (flags[kAsked301_92_13] > 0)
			flags[kAsked301_92_13] = 2;
		break;
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
	case 13:
	case 14:
		flags[kEmbraceLine301] = (flags[kEmbraceLine301] + 1) % 7;
		flags[kEmbraced301] = 1;
		moveKromHa(vm, 7);
		vm._actors[kDanActor].set(4);
		vm.waitForActor(kDanActor, kDanEmbraces);
		break;
	case 100:
		if (flags[kAsked301_94_0] < 2)
			++flags[kAsked301_94_0];
		break;
	case 101:
		flags[kAsked301_94_1] = 1;
		if (flags[kAsked301_94_0] < 2)
			++flags[kAsked301_94_0];
		break;
	case 103:
	case 104:
		if (flags[kAsked301_94_3] < 2)
			++flags[kAsked301_94_3];
		break;
	default:
		break;
	}
}

void Scene301::openPassage(NextBigThingEngine &vm) {
	// Dan reads the book, and Krom-Ha is afraid of who is waking up. After three passages she gives up.
	vm._actors[kDanActor].set(12);
	moveKromHa(vm, 22);
	vm._musics[kTempleMusic].fadeOut(2000);
	vm.playTheme(6, kMusicVolume, 2500, 0, kCharacterMusic);
	vm.say(98, 0);
	vm.say(98, 1);
	vm.wait(160);
	vm.say(98, 2);
	vm._actors[kDanActor].set(13);
	vm.waitForActor(kDanActor, 10);
	vm.playTheme(9, 1, 0, 0, 3);
	vm._musics[kCharacterMusic].fadeOut(3000);
	vm._dialogue.clear();
	for (uint i = 0; i < 5; ++i)
		vm._dialogue.setOption(0, i, true, 0, 97, 3 + i, 98, 3 + i, true, true);
	vm._inConversation = true;
	for (uint count = 0; vm.running() && count < 3;) {
		if (vm.choose() < 0)
			continue;
		if (!vm._musics[kLoveMusic].isPlaying()) {
			vm._musics[3].fadeOut(2000);
			vm.playTheme(8, kMusicVolume, 0, 0, kLoveMusic);
		}
		vm._sceneValues[kKromHaListens] = 1;
		if (!count)
			moveKromHa(vm, 23);
		vm.waitForActors();
		vm.playEffect(count == 1 ? 13 : 12, count ? 0.2f : 0.8f, kQuiet);
		vm.say(98, 10 + 2 * count);
		vm._sceneValues[kKromHaListens] = 0;
		vm._actors[kDanActor].set(11);
		vm.waitForActors();
		if (count == 2)
			vm.playEffect(13, 0.8f, kQuiet);
		vm.say(98, 11 + 2 * count);
		if (++count < 3) {
			vm._actors[kDanActor].set(13);
			vm.waitForActors();
			vm._dialogue.advance();
		}
	}
	vm.say(98, 16);
	vm._inConversation = false;
	vm._musics[kLoveMusic].fadeOut(5000);
	vm.showGoal(19, TextStore::textId(vm._room.id, 98, 20));
	vm._noises[1].fadeOut(1000);
	vm.playMovie("VC07");
	vm.showGoal(18, TextStore::textId(vm._room.id, 98, 40));
	vm.startChapter4();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
