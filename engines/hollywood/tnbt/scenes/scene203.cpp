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
	kNearRopesChunk = 4, kFarRopesChunk, kScratchesChunk, kNoShipRopeChunk, kNoRopeChunk, kPoetChunk, kLogoChunk, kScratchChunk,
	kTakeRopeChunk, kSeagullChunk
};
enum { kShipSpot = 2, kRopeSpot, kPoetOfPainSpot, kBlackboardSpot, kStudiosSpot, kZeppelinSpot, kGalleonSpot };
enum { kCalled, kSeagull, kSeagullFrame, kSeagullsGone };
enum { kPoet };

class Scene203 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &, RoomInfo &room) const override { room.followsZones = true; }
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override { vm.keepMusic(kDayMusic, 16, kMusicVolume, elapsed); }

private:
	static void showPoet(NextBigThingEngine &vm, bool there);
	static void updateRoom(NextBigThingEngine &vm);
	static void advancePoet(NextBigThingEngine &vm);
	static void shipAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void ropeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void poetAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void blackboardAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void setUpPoetDialogue(NextBigThingEngine &vm);
	static void callPoet(NextBigThingEngine &vm);
	static void leavePoet(NextBigThingEngine &vm);
	static void recitePoem(NextBigThingEngine &vm, uint row, uint variant, bool thinks);
	static void listenToPoem(NextBigThingEngine &vm, uint row, uint variant);
	static void askPoet(NextBigThingEngine &vm);
	static void poetReply(NextBigThingEngine &vm, uint menu, uint option);
	static void talkToPoet(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 2963, 950, 7, 3, 2550, 742, 7}, {2, 1200, 535, 4, 3, 908, 708, 7}
};

static const Exit kExits[] = {{1, kMansionByDay, 2}};

static const Scene203 kPierScene;

const Room kScene203 = {
	kPier, 1, {419, 0, 2578, 0}, {}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits), kPierScene
};

void Scene203::init(NextBigThingEngine &vm) const {
	// The poet is not there at the beginning. Then he writes, until somebody calls him.
	static const AnimationState poetStates[] = {
		{43, 43, 0}, {1, 14, 4}, {119, 121, 3}, {15, 34, 1}, {0, 0, 2}, {36, 40, 6}, {41, 41, 6}, {40, 36, 4},
		{49, 56, 9}, {57, 57, 9}, {56, 49, 4}, {76, 87, 12}, {88, 88, 12}, {107, 114, 9}
	};
	byte *flags = vm._state.flags;
	vm._actors[kPoet].setStates(poetStates);
	vm._map.change(RoomMap::kZone, 2, 0);
	if (flags[kWentToShip203] == 2)
		flags[kWentToShip203] = 1;
	showPoet(vm, flags[kTalkedToPoetOfPain203]);
	updateRoom(vm);
}

void Scene203::showPoet(NextBigThingEngine &vm, bool there) {
	vm._actors[kPoet].set(there ? 4 : 0);
	vm._map.change(RoomMap::kHotspot, 4, there ? 4 : 0);
}

void Scene203::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	RoomInfo::Hotspot &ship = vm._room.hotspots[kShipSpot];
	if (flags[kUsedClawWithBlackboard203])
		vm._room.hotspots[kBlackboardSpot].itemApproaches.erase(kClaw);
	// Dan does not go on board before he knows why.
	ship.leavesAtOnce = flags[kChapter2Phase];
	ship.approaches[kGo] = flags[kChapter2Phase] ? RoomInfo::kWalkAway : flags[kWentToShip203] == 2 ? RoomInfo::kTurn : RoomInfo::kWalk;
	if (flags[kTookRope203])
		vm._map.change(RoomMap::kHotspot, 3, 0);
}

void Scene203::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	if (way == 1 && !flags[kVisitedRoom203])
		flags[kVisitedRoom203] = 1;
	if (way != 2 || flags[kVisitedRoom203] != 1) {
		vm.comeIn(way, atOnce);
		return;
	}
	// Dan meets the poet when he comes from the ship.
	vm.placePlayer(Common::Point(1200, 535), 4, 3);
	showPoet(vm, true);
	vm.walkToSpot(kPoetOfPainSpot);
	talkToPoet(vm);
	flags[kVisitedRoom203] = 2;
}

void Scene203::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const byte state = vm._actors[kPoet].state();
	if (flags[kUsedClawWithBlackboard203])
		vm.drawAnimation(kScratchesChunk, 0);
	if (flags[kUsedRopeWithTrapdoor206])
		vm.drawAnimation(kNoShipRopeChunk, 0);
	if (flags[kTookRope203])
		vm.drawAnimation(kNoRopeChunk, 0);
	vm.drawAnimation(kLogoChunk, vm._time / NextBigThingEngine::kFrameTime % 96);
	if (vm._sceneValues[kSeagull])
		vm.drawAnimation(kSeagullChunk + vm._sceneValues[kSeagull] - 1, vm._sceneValues[kSeagullFrame]);
	if (state)
		vm.drawAnimation(kPoetChunk,
			vm._actors[kPoet].frame() + (state == 9 || state == 12 ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0));
	vm.drawActor(false);
	// What is nearer goes by faster.
	vm.drawAnimation(kFarRopesChunk, 0, 255, Common::Point((744 - vm._camera.x) / 2, 0));
	vm.drawAnimation(kNearRopesChunk, 0, 255, Common::Point(-vm._camera.x, 0));
}

bool Scene203::areActorsStill(const NextBigThingEngine &vm) const {
	const byte state = vm._actors[kPoet].state();
	return state == 4 || state == 6 || state == 9 || state == 12;
}

void Scene203::advancePoet(NextBigThingEngine &vm) {
	Actor &poet = vm._actors[kPoet];
	const bool called = vm._sceneValues[kCalled];
	switch (poet.state()) {
	case 0:
		return;
	case 3:
		if (!poet.isAtEnd())
			poet.advance();
		else if (called)
			poet.set(4);
		else
			poet.set(vm._random.getRandomNumber(9) ? 3 : 1);
		break;
	case 4:
		if (!called && !vm._random.getRandomNumber(14))
			poet.set(2);
		break;
	default:
		poet.advance();
		break;
	}
	if (poet.frame() == 3)
		vm.playEffect(31 + vm._random.getRandomBit());
	else if (poet.frame() == 40)
		vm.playEffect(34);
	else if (poet.frame() == 86)
		vm.playEffect(35);
}

void Scene203::advance(NextBigThingEngine &vm) const {
	static const uint16 lastFrames[] = {720, 720, 335};
	advancePoet(vm);
	// Now and then a seagull flies by, each one a single time.
	int &seagull = vm._sceneValues[kSeagull], &frame = vm._sceneValues[kSeagullFrame], &gone = vm._sceneValues[kSeagullsGone];
	if (seagull) {
		if (frame < lastFrames[seagull - 1])
			++frame;
		else
			seagull = 0;
		return;
	}
	for (uint next = vm._random.getRandomNumber(99) / 4; next < ARRAYSIZE(lastFrames) && !seagull; ++next) {
		if (!(gone & (1 << next))) {
			seagull = next + 1;
			frame = 0;
			gone |= 1 << next;
		}
	}
}

void Scene203::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kShipSpot:
		shipAction(vm, verb, item);
		break;
	case kRopeSpot:
		ropeAction(vm, verb, item);
		break;
	case kPoetOfPainSpot:
		poetAction(vm, verb, item);
		break;
	case kBlackboardSpot:
		blackboardAction(vm, verb, item);
		break;
	case kStudiosSpot:
		if (verb == kLook)
			vm.say(25, vm.nextLine(kSeenStudios203, 2));
		else
			vm.say(26, vm.nextLine(kWentToStudios203, 2));
		break;
	case kZeppelinSpot:
		if (verb == kLook) {
			vm.say(27, vm.nextLine(kSeenZeppelin203, 2));
		} else if (!flags[kChapter2Phase]) {
			vm.say(26, 0);
			vm.wait(160);
			vm.say(26, 1);
		} else {
			vm.say(28, 0);
		}
		break;
	case kGalleonSpot:
		if (verb == kLook) {
			vm.say(29, flags[kSeenGalleon203]);
			if (flags[kSeenGalleon203] == 3) {
				vm.turnPlayer(4);
				vm.say(29, 4);
			}
			flags[kSeenGalleon203] = (1 + flags[kSeenGalleon203]) % 4;
		} else {
			vm.say(30, 5 + vm.nextLine(kWentToGalleon203, 2));
		}
		break;
	default:
		break;
	}
}

void Scene203::shipAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const byte phase = flags[kChapter2Phase];
	switch (item) {
	case kNoItem:
		if (phase) {
			vm.enter(kFlysShip, 1, vm._atOnce);
		} else if (flags[kWentToShip203] == 2) {
			vm.say(2, 5);
		} else {
			if (flags[kWentToShip203] == 0) {
				vm.say(2, 0);
				vm.wait(1000);
				vm.say(2, 1);
				vm.wait(2000);
				vm.say(2, 2);
				vm.turnPlayer(4);
			} else {
				vm.say(2, 4);
				vm.wait(160);
			}
			vm.say(2, 3);
			flags[kWentToShip203] = 2;
			updateRoom(vm);
		}
		break;
	case kHat:
		vm.say(3, 0);
		break;
	case kBat:
	case kClaw:
		if (!phase) {
			vm.say(item == kBat ? 4 : 5, 0);
		} else {
			vm.say(4, 1);
			vm.wait(160);
			vm.say(4, 1 + phase);
		}
		break;
	case kSoulExtractor:
		vm.say(6, 0);
		break;
	case kSprayCans:
		vm.inventoryLine(55, 0);
		vm.wait(160);
		vm.inventoryLine(55, 1);
		break;
	default:
		break;
	}
}

void Scene203::ropeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(8, !flags[kUsedRope203] ? 0 : 1);
		} else {
			if (vm.nextLine(kUsedRope203, 2)) {
				vm.say(9, 2);
			} else {
				vm.say(9, 0);
				vm.wait(160);
				vm.say(9, 1);
			}
		}
		break;
	case kClaw:
		vm.animate(kTakeRopeChunk, 1, 9);
		vm.playEffect(30, 0.52f);
		vm.animate(kTakeRopeChunk, 10, 12);
		flags[kTookRope203] = 1;
		updateRoom(vm);
		vm.take(kRope, 10, 0);
		break;
	case kSoulExtractor:
		vm.inventoryLine(52, 0);
		break;
	default:
		break;
	}
}

void Scene203::poetAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const bool inspires = item == kSaltAndLemon || item == kSoulExtractor || item == kBat || item == kClaw || item == kRope ||
		item == kSprayCans;
	// Before they have talked these do nothing: the original looks for a line that is not there.
	if (inspires && !flags[kTalkedToPoetOfPain203])
		return;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(12, !flags[kTalkedToPoetOfPain203] ? 0 : flags[kTalkedToProfessorFly204] < 4 ? 1 : 0);
		else
			talkToPoet(vm);
		break;
	case kSaltAndLemon:
		vm.removeItem(kSaltAndLemon);
		vm.walkToSpot(kPoetOfPainSpot);
		vm.say(14, 1);
		callPoet(vm);
		vm.say(91, 1);
		vm.say(14, 2);
		vm._musics[kDayMusic].leave();
		vm.playMovie("VB16");
		listenToPoem(vm, 14, 23);
		flags[kUsedSaltAndLemonWithPoetOfPain203] = 1;
		break;
	case kSoulExtractor:
		vm.removeItem(kSoulExtractor);
		vm.walkToSpot(kPoetOfPainSpot);
		vm.say(14, 1);
		callPoet(vm);
		vm.say(91, 1);
		vm.say(15, 0);
		vm._musics[kDayMusic].leave();
		vm.playMovie("VB17");
		listenToPoem(vm, 15, 20);
		flags[kUsedSoulExtractorWithPoetOfPain203] = 1;
		break;
	case kBat:
		if (!flags[kUsedBatWithPoetOfPain203]) {
			vm.walkToSpot(kPoetOfPainSpot);
			vm.say(14, 1);
			callPoet(vm);
			vm.say(91, 1);
			vm.say(17, 0);
			vm.say(17, 1);
			vm.say(17, 2);
			vm.say(91, 1);
			leavePoet(vm);
			flags[kUsedBatWithPoetOfPain203] = 1;
			vm.say(17, 3);
		} else {
			vm.say(17, 4);
		}
		break;
	case kClaw:
		if (!flags[kUsedClawWithPoetOfPain203]) {
			vm.walkToSpot(kPoetOfPainSpot);
			vm.say(14, 1);
			callPoet(vm);
			vm.say(91, 1);
			vm.say(18, 0);
			vm.say(17, 1);
			vm.say(18, 1);
			vm.say(91, 1);
			leavePoet(vm);
			flags[kUsedClawWithPoetOfPain203] = 1;
			vm.say(17, 3);
		} else {
			vm.say(17, 4);
		}
		break;
	case kRope:
		if (!flags[kUsedRopeWithPoetOfPain203]) {
			vm.walkToSpot(kPoetOfPainSpot);
			vm.say(14, 1);
			callPoet(vm);
			vm.say(91, 1);
			vm.say(19, 0);
			vm.say(17, 1);
			vm.say(19, 1);
			vm.say(91, 1);
			leavePoet(vm);
			vm.say(17, 3);
			flags[kUsedRopeWithPoetOfPain203] = 1;
		} else {
			vm.say(17, 4);
		}
		break;
	case kSprayCans:
		if (!flags[kUsedSprayCansWithPoetOfPain203]) {
			vm.walkToSpot(kPoetOfPainSpot);
			vm.say(14, 1);
			callPoet(vm);
			vm.say(91, 1);
			vm.say(20, 0);
			vm.say(20, 1);
			vm.say(20, 2);
			vm.say(20, 3);
			vm.wait(160);
			vm.say(20, 4);
			leavePoet(vm);
			vm.say(20, 5);
			flags[kUsedSprayCansWithPoetOfPain203] = 1;
		} else {
			vm.say(20, 6);
		}
		break;
	default:
		break;
	}
}

void Scene203::blackboardAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kUsedClawWithBlackboard203]) {
				vm.say(21, 0);
				if (flags[kSeenBlackboard203] && vm._random.getRandomNumber(99) >= 25)
					return;
				vm.wait(160);
				flags[kSeenBlackboard203] = 1;
				vm.say(21, 1);
			} else {
				vm.say(21, 2);
			}
		} else {
			vm.say(22, vm._random.getRandomNumber(2));
		}
		break;
	case kSprayCans:
		vm.inventoryLine(55, 0);
		vm.wait(160);
		vm.inventoryLine(55, 1);
		break;
	case kClaw:
		if (!flags[kTalkedToPoetOfPain203]) {
			vm.speak(TextStore::textId(0, 53, 0));
		} else {
			vm._held = 0;
			vm.walkToSpot(kBlackboardSpot);
			vm.say(23, 2);
			vm.animate(kScratchChunk, 1, 9);
			vm.playStep(0.35f, -1, true);
			vm.animate(kScratchChunk, 10, 14);
			vm.playEffect(36, 0.35f);
			vm.animate(kScratchChunk, 15, 24);
			flags[kUsedClawWithBlackboard203] = 1;
			updateRoom(vm);
			vm._musics[kDayMusic].leave();
			vm.playMovie("VB15");
			vm.placePlayer(vm._room.hotspots[kPoetOfPainSpot].walkPoint, vm._room.hotspots[kPoetOfPainSpot].facing);
			vm._sceneValues[kCalled] = 1;
			vm._actors[kPoet].set(9);
			listenToPoem(vm, 23, 20);
		}
		break;
	default:
		break;
	}
}

void Scene203::setUpPoetDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	if (flags[kTalkedToProfessorFly204] < 4)
		vm._dialogue.setOption(0, 0, true, 1, 92, 0, 93, 0);
	if (flags[kChapter2Phase] == 2) {
		if (!flags[kAsked204_92_23])
			vm._dialogue.setOption(0, 1, true, 0, 92, 1, 93, 1);
		else
			vm._dialogue.setOption(0, 2, true, 0, 92, 2, 93, 2);
	}
	vm._dialogue.setOption(0, 3, true, 2, 92, 10);
	if (!flags[kAsked203_92_11])
		vm._dialogue.setOption(0, 4, true, 0, 92, 11, 93, 11);
	else
		vm._dialogue.setOption(0, 5, true, 3, 92, 12);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 20, 93, 20);
	vm._dialogue.setOption(1, 0, true, 1, 94, 0);
	if (flags[kUsedClawWithBlackboard203] == 1)
		vm._dialogue.setOption(1, 1, true, 1, 94, 1);
	if (flags[kUsedSoulExtractorWithPoetOfPain203] == 1)
		vm._dialogue.setOption(1, 2, true, 1, 94, 2);
	if (flags[kUsedSaltAndLemonWithPoetOfPain203] == 1)
		vm._dialogue.setOption(1, 3, true, 1, 94, 3);
	vm._dialogue.setOption(1, 4, true, 1, 94, 4, 95, 4);
	if (!flags[kUsedClawWithBlackboard203] || !flags[kUsedSoulExtractorWithPoetOfPain203] || !flags[kUsedSaltAndLemonWithPoetOfPain203])
		vm._dialogue.setOption(1, 5, true, 1, 94, 5, 95, 5);
	vm._dialogue.setOption(1, 6, true, 0, 94, 6);
	vm._dialogue.setOption(2, 2, true, 2, 94, 12, 95, 12);
	vm._dialogue.setOption(2, 0, false, 2, 94, 10, 95, 10);
	vm._dialogue.setOption(2, 1, false, 2, 94, 11, 95, 11);
	vm._dialogue.setOption(2, 7, false, 2, 94, 20, 95, 20);
	vm._dialogue.setOption(2, 8, false, 2, 94, 21, 95, 21);
	vm._dialogue.setOption(2, 9, false, 2, 94, 23, 95, 20);
	vm._dialogue.setOption(2, 10, false, 2, 94, 25, 95, 25);
	static const byte among[] = {0, 1, 7, 8, 9, 10};
	vm._dialogue.showOptions(2, 2, among, vm._random);
	vm._dialogue.setOption(2, 3, false, 2, 94, 13, 95, 13);
	vm._dialogue.setOption(2, 4, false, 2, 94, 14, 95, 14);
	vm._dialogue.setOption(2, 5, false, 2, 94, 15, 95, 15);
	vm._dialogue.setOption(2, 6, false, 2, 94, 16, 95, 12);
	vm._dialogue.setOption(2, 19, true, 0, 94, 26);
	vm._dialogue.setOption(3, 0, false, 3, 96, 0, 97, 0);
	vm._dialogue.setOption(3, 1, false, 3, 96, 1, 97, 1);
	vm._dialogue.setOption(3, 2, false, 3, 96, 2, 97, 2);
	vm._dialogue.setOption(3, 3, false, 3, 96, 3, 97, 3);
	vm._dialogue.setOption(3, 4, false, 3, 96, 4, 97, 4);
	vm._dialogue.showOptions(3, 3, 5, vm._random);
	vm._dialogue.setOption(3, 19, true, 0, 96, 10);
}

void Scene203::callPoet(NextBigThingEngine &vm) {
	vm._sceneValues[kCalled] = 1;
	vm.waitForActor(kPoet, 4);
	vm._actors[kPoet].set(8);
	vm.waitForActor(kPoet, 9);
}

void Scene203::leavePoet(NextBigThingEngine &vm) {
	vm._actors[kPoet].set(10);
	vm._sceneValues[kCalled] = 0;
}

void Scene203::recitePoem(NextBigThingEngine &vm, uint row, uint variant, bool thinks) {
	if (thinks) {
		vm._actors[kPoet].set(10);
		vm.waitForActor(kPoet, 4);
		vm._actors[kPoet].set(5);
		vm.waitForActor(kPoet, 6);
		vm.wait(1000 + vm._random.getRandomNumber(499));
		vm._actors[kPoet].set(7);
		vm.waitForActor(kPoet, 4);
		vm._actors[kPoet].set(8);
		vm.waitForActor(kPoet, 9);
	}
	vm._actors[kPoet].set(11);
	vm.waitForActor(kPoet, 12);
	vm.say(row, variant);
	vm._actors[kPoet].set(13);
	vm.waitForActor(kPoet, 9);
}

void Scene203::listenToPoem(NextBigThingEngine &vm, uint row, uint variant) {
	for (uint i = 20; i <= 22; ++i)
		vm.say(14, i);
	recitePoem(vm, row, variant, true);
	vm.say(14, 24);
	vm.say(14, 25);
	leavePoet(vm);
	vm.leaveTheme();
}

void Scene203::askPoet(NextBigThingEngine &vm) {
	setUpPoetDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 20);
			vm.say(93, 20);
			break;
		}
		poetReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
}

void Scene203::poetReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 2:
		vm.say(92, 3);
		break;
	case 3:
		if (!flags[kAsked203_92_10]) {
			vm.say(93, 10);
			flags[kAsked203_92_10] = 1;
		}
		break;
	case 4:
		flags[kAsked203_92_11] = 1;
		break;
	case 5:
		if (flags[kAsked203_92_12])
			return;
		vm.say(92, 13);
		flags[kAsked203_92_12] = 1;
		break;
	case 100:
		recitePoem(vm, 91, 3, false);
		break;
	case 101:
		recitePoem(vm, 23, 20, false);
		break;
	case 102:
		recitePoem(vm, 15, 20, false);
		break;
	case 103:
		recitePoem(vm, 14, 23, false);
		break;
	case 202:
	case 203:
	case 204:
	case 205:
		vm._dialogue.showOption(2, option + 1);
		break;
	case 206:
		vm._dialogue.showOption(2, 3);
		break;
	default:
		break;
	}
}

void Scene203::talkToPoet(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kTalkedToPoetOfPain203]) {
		vm.playPoetTheme(0);
		vm.say(90, 0);
		callPoet(vm);
		vm.say(91, 2);
		recitePoem(vm, 91, 3, true);
		vm.say(90, 4);
		vm.say(91, 4);
		vm.say(90, 5);
		flags[kTalkedToPoetOfPain203] = 1;
	} else {
		byte &greeting = flags[kTalkedToPoetOfPain203_2];
		vm.playPoetTheme(kAnywhere);
		vm.say(90, 10);
		callPoet(vm);
		vm.say(91, 10 + greeting);
		greeting = (greeting + 1) % 6;
		askPoet(vm);
	}
	leavePoet(vm);
	vm.leaveTheme();
}

void Scene203::startRoomSound(NextBigThingEngine &vm) const {
	vm._noises[0].stop();
	vm._noises[1].stop();
	vm.setNoise(2, 2, 0.2f, 0.3f);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
