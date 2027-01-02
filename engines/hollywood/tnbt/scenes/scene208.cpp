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

enum { kGraffitiChunk = 5, kSpraysChunk, kLeafChunk, kTakeLeafChunk, kTakeSpraysChunk, kEdgarChunk, kSteamChunk };
enum { kKajdanovskiSpot = 3, kSpraysSpot, kLeafSpot, kGraffitiSpot };
enum { kCalled, kWorkTime, kSteamTime, kSteamFrame, kInsults };
enum { kEdgar };
// Edgar cleans the wall with steam in three places. From each one he goes to another one, or to the player when it calls him.
static const struct WorkPlace {
	byte state, called, others[2];
	int firstFrame, lastFrame;
} workPlaces[] = {{1, 4, {2, 3}, 152, 166}, {5, 8, {6, 7}, 167, 180}, {9, 12, {10, 11}, 181, 196}};

class Scene208 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isWorkerStill(vm); }
	void runDialogueEvent(NextBigThingEngine &vm, byte event) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playDayNoises(); }
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override { vm.keepMusic(kDayMusic, 16, kMusicVolume, elapsed); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static bool isWorkerStill(const NextBigThingEngine &vm);
	static void moveWorker(NextBigThingEngine &vm, byte state);
	static void cleanWall(NextBigThingEngine &vm, const WorkPlace &place);
	static void kajdanovskiAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void graffitiAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void setUpBackyardDialogue(NextBigThingEngine &vm);
	static void talkToKajdanovski(NextBigThingEngine &vm);
	static void backyardReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {
	{1, 0, 1017, 2, 2, 841, 1017, 3}, {2, 1350, 704, 4, 2, 1335, 865, 4}, {3, 1078, 920, 5, 0, 1348, 977, 3}
};

static const Exit kExits[] = {{1, kMansionByDay, 3}, {2, kStoreroom, 1}};

static const Scene208 kBackyardScene;

const Room kScene208 = {
	kBackyard, 1, {0, 0, 1719, 0}, {4}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kBackyardScene
};

void Scene208::init(NextBigThingEngine &vm) const {
	static const AnimationState edgarStates[] = {
		// He works in the first place, and goes to the second one, to the third one or to the player. The same from the other ones.
		{0, 0, 0}, {0, 0, 2}, {1, 7, 5}, {40, 45, 9}, {9, 14, 13}, {8, 8, 6}, {35, 38, 1}, {25, 32, 9}, {17, 22, 13},
		{33, 33, 10}, {47, 53, 1}, {56, 62, 5}, {65, 70, 13}, {132, 132, 15}, {91, 96, 1}, {82, 89, 5}, {73, 79, 9},
		{99, 105, 18}, {106, 106, 20}, {125, 131, 13}, {197, 207, 5}
	};
	vm._actors[kEdgar].setStates(edgarStates);
	vm._map.change(RoomMap::kZone, 3, 0);
	if (!vm._state.flags[kUsedBeltWithTobby202]) {
		vm._map.change(RoomMap::kHotspot, 7, 6);
		vm._map.change(RoomMap::kHotspot, 3, 0);
	} else {
		vm._map.change(RoomMap::kHotspot, 7, 3);
		moveWorker(vm, workPlaces[vm._random.getRandomNumber(ARRAYSIZE(workPlaces) - 1)].state);
	}
	updateRoom(vm);
}

void Scene208::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	if (flags[kSeenKajdanovski208] > 0)
		vm._room.hotspots[kKajdanovskiSpot].nameVariant = 1 + vm._random.getRandomNumber(8);
	if (flags[kUsedSprays208])
		vm._map.change(RoomMap::kHotspot, 4, 0);
	if (!flags[kUsedBeltWithTobby202] || flags[kUsedLeaf208] > 0)
		vm._map.change(RoomMap::kHotspot, 5, 0);
}

void Scene208::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way != 3) {
		vm.comeIn(way, atOnce);
		return;
	}
	// Dan comes out of the storeroom with the news.
	vm.placePlayer(vm._room.hotspots[kKajdanovskiSpot].walkPoint, vm._room.hotspots[kKajdanovskiSpot].facing);
	vm.showGoal(6, TextStore::textId(vm._room.id, 0, 10));
	vm._sceneValues[kCalled] = 1;
	moveWorker(vm, 18);
	for (uint i = 20; i <= 25; ++i)
		vm.say(0, i);
	vm._musics[kDayMusic].fadeTo(0, 2000);
	vm.playMovie("VB08");
	vm._state.flags[kVisitedRoom208] = 1;
	vm.showGoal(7, TextStore::textId(vm._room.id, 0, 40));
	vm._sceneValues[kCalled] = 0;
	moveWorker(vm, 5);
	vm.placePlayer(Common::Point(1122, 971), 2, 2);
	vm.walkTo(1348, 977, 3);
	vm.say(0, 50);
	vm.turnPlayer(4);
	vm.say(0, 51);
}

void Scene208::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	// The wall gets clean while the player is away.
	const uint clean = flags[kChapter2Phase] == 2 ? 3 : flags[kChapter2Phase] + (flags[kChapter2Phase] && flags[kVisitedRoom204]);
	vm.drawAnimation(kGraffitiChunk, clean);
	if (!flags[kUsedSprays208])
		vm.drawAnimation(kSpraysChunk, 0);
	if (flags[kUsedBeltWithTobby202]) {
		if (!flags[kUsedLeaf208])
			vm.drawAnimation(kLeafChunk, 0);
		if (vm._sceneValues[kSteamFrame])
			vm.drawAnimation(kSteamChunk + clean, vm._sceneValues[kSteamFrame], 200);
		vm.drawAnimation(kEdgarChunk,
			vm._actors[kEdgar].frame() + (isWorkerStill(vm) ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	}
	vm.drawActor(false);
}

bool Scene208::isWorkerStill(const NextBigThingEngine &vm) {
	const byte state = vm._actors[kEdgar].state();
	return state == 13 || state == 18;
}

void Scene208::moveWorker(NextBigThingEngine &vm, byte state) {
	vm._actors[kEdgar].set(state);
	if (state == 1 || state == 5 || state == 9) {
		vm._sceneValues[kWorkTime] = 30 + vm._random.getRandomNumber(14);
		vm._sceneValues[kSteamTime] = 3;
		vm._sceneValues[kSteamFrame] = 0;
	}
}

void Scene208::advance(NextBigThingEngine &vm) const {
	static const struct {
		byte frame;
		float side;
	} steps[] = {
		{5, 0.27f}, {7, 0.27f}, {12, 0.3f}, {25, 0.27f}, {30, 0.28f}, {37, 0.27f}, {44, 0.27f}, {46, 0.29f}, {52, 0.27f}, {61, 0.27f},
		{67, 0.28f}, {70, 0.34f}, {85, 0.3f}, {130, 0.32f}
	};
	Actor &edgar = vm._actors[kEdgar];
	const byte state = edgar.state();
	const bool called = vm._sceneValues[kCalled];
	for (const WorkPlace &place : workPlaces) {
		if (place.state == state)
			cleanWall(vm, place);
	}
	if (state == 13) {
		if (!called)
			moveWorker(vm, 14 + vm._random.getRandomNumber(2));
	} else if (state == 18) {
		if (!called)
			moveWorker(vm, 20);
	} else if (state && state != 1 && state != 5 && state != 9) {
		edgar.advance();
		if (edgar.state() != state)
			moveWorker(vm, edgar.state());
	}
	for (const auto &step : steps) {
		if (step.frame == edgar.frame())
			vm.playStep(step.side, 0);
	}
}

void Scene208::runDialogueEvent(NextBigThingEngine &vm, byte event) const {
	if (event == 2 && vm._actors[kEdgar].state() == 18)
		moveWorker(vm, 19);
}

void Scene208::cleanWall(NextBigThingEngine &vm, const WorkPlace &place) {
	int &frame = vm._sceneValues[kSteamFrame], &workTime = vm._sceneValues[kWorkTime], &steamTime = vm._sceneValues[kSteamTime];
	const bool steam = !steamTime;
	if (!steam) {
		--steamTime;
		if (vm._sceneValues[kCalled]) {
			moveWorker(vm, place.called);
			return;
		}
		if (!workTime) {
			moveWorker(vm, place.others[vm._random.getRandomBit()]);
			return;
		}
	}
	if (workTime)
		--workTime;
	if (!steam)
		return;
	if (!vm._ownEffects[9].isPlaying()) {
		vm.playEffect(vm._ownEffects[9], 93, 0.3f, 0);
		vm._ownEffects[9].fadeTo(0.1f, 200);
	}
	if (frame < place.lastFrame) {
		frame = frame ? frame + 1 : place.firstFrame + 1;
	} else {
		steamTime = 3 + vm._random.getRandomNumber(5);
		frame = 0;
		vm._ownEffects[9].fadeOut(200);
	}
}

void Scene208::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kKajdanovskiSpot:
		kajdanovskiAction(vm, verb, item);
		break;
	case kSpraysSpot:
		if (verb == kLook) {
			flags[kSeenSprays208] = 1;
			vm.say(11, 0);
		} else {
			vm.animate(kTakeSpraysChunk, 1, 3);
			vm.playStep(0.57f);
			vm.animate(kTakeSpraysChunk, 4, 6);
			flags[kUsedSprays208] = 1;
			updateRoom(vm);
			if (!flags[kSeenSprays208])
				vm.take(kSprayCans, 11, 0);
			else
				vm.take(kSprayCans, 13, 1, 200);
		}
		break;
	case kLeafSpot:
		if (verb == kLook) {
			flags[kSeenLeaf208] = 1;
			vm.say(13, 0);
		} else {
			vm.animate(kTakeLeafChunk, 1, 3);
			vm.playStep(0.88f, -1, true);
			vm.animate(kTakeLeafChunk, 4, 6);
			flags[kUsedLeaf208] = 1;
			updateRoom(vm);
			if (!flags[kSeenLeaf208])
				vm.take(kLeaf, 13, 0);
			else
				vm.take(kLeaf, 14, 0);
		}
		break;
	case kGraffitiSpot:
		graffitiAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene208::kajdanovskiAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kSeenKajdanovski208]) {
				vm.say(3, 0);
				++flags[kSeenKajdanovski208];
			} else if (!flags[kUsedSprayCansWithTeletransporterBooth206]) {
				vm.say(3, 1 + vm._random.getRandomBit());
			} else {
				vm.say(3, 3);
			}
			vm._room.hotspots[kKajdanovskiSpot].nameVariant = 1 + vm._random.getRandomNumber(8);
		} else {
			talkToKajdanovski(vm);
		}
		break;
	case kLizsRecorder:
		vm.inventoryLine(51, 0);
		break;
	case kSoulExtractor:
		vm.say(6, 0);
		break;
	case kBelt:
		vm.say(7, 0);
		break;
	case kHat:
		vm.say(8, 0);
		break;
	case kCamera:
		vm.say(9, 0);
		break;
	case kSprayCans:
		vm.say(20, 0);
		break;
	default:
		vm.say(10, 0);
		break;
	}
}

void Scene208::graffitiAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenGraffiti208];
	const byte phase = flags[kChapter2Phase];
	switch (item) {
	case kNoItem:
		if (verb == kUse) {
			vm.say(16, phase ? 1 : 0);
		} else if (!seen && (!phase || (phase == 1 && !flags[kVisitedRoom204]))) {
			vm.say(15, 0);
			++seen;
			vm.say(15, 1);
		} else if (phase != 1) {
			vm.say(15, phase ? 5 : 0);
		} else if (!flags[kVisitedRoom204]) {
			vm.say(15, 2);
		} else {
			vm.say(15, 3);
			if (seen == 2)
				vm.say(15, 4);
			seen = seen < 2 ? 2 : 3;
		}
		break;
	case kSprayCans:
		vm.say(17, phase ? 1 + vm._random.getRandomNumber(2) : 0);
		break;
	case kCamera:
		vm.say(18, 0);
		break;
	case kSaltAndLemon:
		vm.say(19, 0);
		break;
	default:
		break;
	}
}

void Scene208::setUpBackyardDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	vm._sceneValues[kInsults] = 0;
	if (!flags[kAsked208_92_0]) {
		vm._dialogue.setOption(0, 0, true, 0, 92, 0, 93, 0, true, false, 2, 2);
		vm._dialogue.setOption(0, 1, false, 0, 92, 3, 93, 3);
	} else if (!flags[kAsked208_92_3]) {
		vm._dialogue.setOption(0, 1, true, 0, 92, 3, 93, 3);
	} else if (!flags[kUsedScale204] && !flags[kUsedLeafWithScale204]) {
		vm._dialogue.setOption(0, 2, true, 1, 92, 4);
	}
	vm._dialogue.setOption(0, 3, true, 2, 92, 5, 93, 5);
	if (flags[kChapter2Phase] > 0 && !flags[kUsedSprayCansWithTeletransporterBooth206])
		vm._dialogue.setOption(0, 4, true, 3, 92, 10);
	else if (flags[kUsedSprayCansWithTeletransporterBooth206])
		vm._dialogue.setOption(0, 5, true, Dialogue::kEnd, 92, 11, 93, 11, true, false, 2, 2);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 30, 0, 0, true, true);
	vm._dialogue.setOption(1, 0, true, 1, 94, 0, 95, 0);
	vm._dialogue.setOption(1, 1, true, 4, 94, 2);
	vm._dialogue.setOption(1, 2, true, 1, 94, 3, 95, 3);
	vm._dialogue.setOption(1, 3, true, 1, 94, 4, 95, 4);
	vm._dialogue.setOption(1, 4, true, 1, 94, 6, 95, 6);
	vm._dialogue.setOption(1, 19, true, 0, 94, 7);
	vm._dialogue.setOption(2, 0, true, 2, 94, 10, 95, 10);
	if (flags[kSeenGraffiti208] > 0) {
		vm._dialogue.setOption(2, 1, true, 2, 94, 11, 95, 11);
		vm._dialogue.setOption(2, 2, false, 2, 94, 12, 95, 12);
		vm._dialogue.setOption(2, 3, false, 2, 94, 13, 95, 13);
	}
	if (vm.hasItem(kSprayCans))
		vm._dialogue.setOption(2, 4, true, 2, 94, 14, 95, 14);
	vm._dialogue.setOption(2, 19, true, 0, 94, 16);
	vm._dialogue.setOption(3, 0, true, 5, 96, 0, 97, 0);
	vm._dialogue.setOption(3, 1, true, 3, 96, 1, 97, 1);
	vm._dialogue.setOption(3, 2, true, 3, 96, 2, 97, 2);
	vm._dialogue.setOption(3, 3, false, 3, 96, 3, 97, 3);
	vm._dialogue.setOption(3, 4, false, 3, 96, 4, 97, 4);
	vm._dialogue.setOption(3, 19, false, 0, 96, 5, 97, 5);
	vm._dialogue.setOption(4, 0, true, 4, 96, 10, 97, 10);
	vm._dialogue.setOption(4, 1, true, 4, 96, 11, 97, 11);
	vm._dialogue.setOption(4, 2, true, 4, 96, 12, 97, 12);
	vm._dialogue.setOption(4, 3, true, 4, 96, 13, 97, 13);
	vm._dialogue.setOption(4, 4, true, 4, 96, 14, 97, 14);
	vm._dialogue.setOption(4, 5, false, 1, 96, 15, 97, 15);
	vm._dialogue.setOption(4, 19, true, 0, 96, 17);
	vm._dialogue.setOption(5, 0, true, 5, 96, 20, 97, 20);
	vm._dialogue.setOption(5, 1, false, 5, 96, 21, 97, 21);
	vm._dialogue.setOption(5, 2, true, 5, 96, 23, 97, 23);
	vm._dialogue.setOption(5, 19, true, 5, 96, 25);
}

void Scene208::talkToKajdanovski(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	setUpBackyardDialogue(vm);
	vm._quiet = true;
	vm._musics[kDayMusic].leave();
	if (!flags[kTalkedToKajdanovski208]) {
		vm.say(90, 0);
		vm._sceneValues[kCalled] = 1;
		vm.waitForActor(kEdgar, 13);
		vm.playMusic(5, 96, 1);
		vm._musics[5].fadeTo(0.6f, 600);
		vm.say(91, 0);
		vm.playMusic(7, 94, 0.6f);
		vm.wait(2000);
		vm._musics[7].fadeTo(0.4f, 2000);
		vm._musics[5].fadeTo(0.4f, 2000);
		vm.wait(2000);
		vm.say(90, 1);
		vm._musics[7].fadeOut(500);
		vm._musics[5].fadeOut(1500);
		vm.playMusic(6, 95, 0.4f, 0.5f, 500);
		vm.say(91, 1);
		vm.playTheme(19, 0.4f);
		moveWorker(vm, 17);
		vm.say(90, 2);
		vm.waitForActor(kEdgar, 18);
		vm.say(91, 2);
		vm.say(90, 3);
		++flags[kTalkedToKajdanovski208];
	} else {
		vm.playTheme(19, 0.4f, 3000, kAnywhere);
		vm.say(90, 10);
		vm._sceneValues[kCalled] = 1;
		vm.waitForActor(kEdgar, 13);
		vm.say(91, 10);
		moveWorker(vm, 17);
		vm.waitForActor(kEdgar, 18);
	}
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 31 + flags[kTalkedToKajdanovski208_2]);
			flags[kTalkedToKajdanovski208_2] = (flags[kTalkedToKajdanovski208_2] + 1) % 7;
			vm.say(93, 37);
			break;
		}
		backyardReply(vm, vm._dialogue.menu(), option);
		// In the end he makes a phone call, and the player goes to the temple.
		if (vm._state.room != kBackyard)
			return;
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._sceneValues[kCalled] = 0;
	vm._quiet = false;
	vm.leaveTheme();
}

void Scene208::backyardReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
		moveWorker(vm, 17);
		vm.say(92, 1);
		vm.waitForActor(kEdgar, 18);
		vm.say(93, 1);
		vm.say(92, 2);
		vm.say(93, 2);
		flags[kAsked208_92_0] = 1;
		vm._dialogue.showOption(0, 1);
		break;
	case 1:
		flags[kAsked208_92_3] = 1;
		break;
	case 5:
		vm.say(92, 12);
		vm.say(93, 12);
		moveWorker(vm, 17);
		vm.say(92, 13);
		vm.waitForActor(kEdgar, 18);
		vm.say(93, 13);
		vm.say(92, 14);
		vm.playNoise(2, 3, 0.5f, 0.3f);
		vm._noises[0].stop();
		vm._noises[1].stop();
		vm.playMovie("VB18");
		vm.stopSounds();
		vm._quiet = false;
		vm.startChapter3();
		break;
	case 100:
		vm.say(94, 1);
		break;
	case 103:
		vm.say(94, 5);
		break;
	case 201:
		vm._dialogue.showOption(2, 2);
		break;
	case 202:
		vm._dialogue.showOption(2, 3);
		break;
	case 204:
		vm.say(94, 15);
		break;
	case 302:
		vm._dialogue.showOption(3, 3);
		break;
	case 303:
		vm._dialogue.showOption(3, 4);
		break;
	case 400:
	case 401:
	case 402:
	case 403:
	case 404:
		if (++vm._sceneValues[kInsults] == 5)
			vm._dialogue.showOption(4, 5);
		break;
	case 405:
		vm.say(96, 16);
		break;
	case 500:
		vm._dialogue.showOption(5, 1);
		break;
	case 501:
		vm.say(96, 22);
		break;
	case 502:
		vm.say(96, 24);
		vm.say(97, 24);
		break;
	case 19:
		vm.say(92, 31 + flags[kTalkedToKajdanovski208_2]);
		flags[kTalkedToKajdanovski208_2] = (flags[kTalkedToKajdanovski208_2] + 1) % 7;
		vm.say(93, 37);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
