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

enum { kBoothChunk = 6, kBeltChunk, kTakeBeltChunk, kTrapdoorChunk, kPaintChunk, kRopeChunk, kRestChunk };
enum { kExitSpot = 1, kBeltSpot, kTrapdoorSpot, kPosterSpot, kBoothSpot, kBoilerSpot, kSofaSpot, kNewspapersSpot };

class Scene206 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point, byte zone) const override { return zone == 7; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override;
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void trapdoorAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void storeroomPosterAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void boothAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void boilerAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void sofaAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void newspapersAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void restOnSofa(NextBigThingEngine &vm);
	static void getUpFromSofa(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 1632, 590, 6, 0, 1022, 765, 5}, {2, 930, 719, 3, 0, 930, 719, 3}, {3, 636, 739, 5, 0, 636, 739, 5}
};

static const Scene206 kStoreroomScene;

const Room kScene206 = {
	kStoreroom, 3, {403, 0, 1022, 0}, {4, 5}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kStoreroomScene
};

void Scene206::adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const {
	// The storeroom changes when the trapdoor is open, and when the booth is there.
	if (!vm._state.flags[kUsedBeltWithTobby202])
		return;
	room.maps = vm._state.flags[kAsked204_92_23] ? 16 : 13;
	room.routes = room.maps + 2;
	room.floor.left = 453;
}

void Scene206::init(NextBigThingEngine &vm) const {
	vm._map.change(RoomMap::kZone, 1, 0);
	vm._map.change(RoomMap::kZone, 2, 0);
	updateRoom(vm);
}

void Scene206::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	// The belt is on the trapdoor, and the booth in front of the sofa.
	const bool open = flags[kUsedBeltWithTobby202], taken = flags[kTookBelt206], booth = flags[kAsked204_92_23];
	vm._map.change(RoomMap::kHotspot, 2, taken ? 0 : 2);
	vm._map.change(RoomMap::kHotspot, 3, open ? 3 : 0);
	vm._map.change(RoomMap::kHotspot, 9, open ? 3 : taken ? 0 : 2);
	vm._map.change(RoomMap::kHotspot, 5, booth ? 5 : 0);
	vm._map.change(RoomMap::kHotspot, 10, booth ? 5 : 7);
	if (flags[kUsedSprayCansWithTeletransporterBooth206] == 1)
		vm._room.hotspots[kBoothSpot].nameVariant = 1;
	if (flags[kUsedSofa206] > 0)
		vm._room.hotspots[kSofaSpot].approaches[kUse] = RoomInfo::kWalk;
}

void Scene206::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	switch (way) {
	case 1:
		if (!flags[kVisitedRoom206]) {
			vm.playMovie("VB01");
			vm.placePlayer(Common::Point(1632, 590), 6);
			vm.showGoal(6, TextStore::textId(vm._room.id, 0, 30));
			vm.playNoise(2, 3, 0.5f, 0.3f);
			vm.playEffect(vm._ownEffects[9], 59, 0.8f, 0.9f, GameAudio::kLoop);
			vm.say(0, 40);
			vm.wait(160);
			vm.say(0, 41);
			vm.say(0, 42);
			vm._ownEffects[9].stop();
			vm.walkTo(1364, 625, 5);
			vm.playMusic(kStoreroomMusic, 15, kMusicVolume, 0.5f, kMusicFade);
			vm.say(0, 43);
			vm.walkTo(1022, 765, 5);
			++flags[kVisitedRoom206];
		} else {
			vm.comeIn(way, atOnce);
		}
		break;
	case 2:
		vm.playMovie("VB23");
		vm.placePlayer(Common::Point(930, 719), 3);
		vm.say(0, 45);
		break;
	case 3:
		vm.placePlayer(Common::Point(636, 739), 5);
		if (!atOnce) {
			vm._musics[kMovieMusic].fadeOut(500);
			vm.playMovie("VB05");
			vm.speak(TextStore::textId(kMansionByDay, 7, 30));
		}
		break;
	default:
		vm.comeIn(way, atOnce);
		break;
	}
}

void Scene206::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	vm.drawActor(true);
	if (flags[kAsked204_92_23])
		vm.drawAnimation(kBoothChunk, flags[kUsedSprayCansWithTeletransporterBooth206] ? 1 : 0);
	if (!flags[kTookBelt206])
		vm.drawAnimation(kBeltChunk, 0);
	vm.drawActor(false);
	if (flags[kUsedBeltWithTobby202] == 1)
		vm.drawAnimation(kTrapdoorChunk, 0);
}

void Scene206::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kExitSpot:
		if (!vm._atOnce)
			vm.walkTo(1632, 590, vm._room.hotspots[kBeltSpot].facing);
		vm.enter(kBackyard, 2, vm._atOnce);
		break;
	case kBeltSpot:
		if (verb == kLook) {
			flags[kSeenBelt206] = 1;
			vm.say(2, 0);
		} else {
			if (!flags[kSeenBelt206]) {
				flags[kSeenBelt206] = 1;
				vm.say(2, 0);
			}
			vm.walkToSpot(kBeltSpot);
			vm.animate(kTakeBeltChunk, 1, 3);
			vm.playStep(0.22f);
			vm.animate(kTakeBeltChunk, 4, 6);
			flags[kTookBelt206] = 1;
			vm.take(kBelt, 3, 0);
			updateRoom(vm);
		}
		break;
	case kTrapdoorSpot:
		trapdoorAction(vm, verb, item);
		break;
	case kPosterSpot:
		storeroomPosterAction(vm, verb, item);
		break;
	case kBoothSpot:
		boothAction(vm, verb, item);
		break;
	case kBoilerSpot:
		boilerAction(vm, verb, item);
		break;
	case kSofaSpot:
		sofaAction(vm, verb, item);
		break;
	case kNewspapersSpot:
		newspapersAction(vm, verb, item);
		break;
	default:
		break;
	}
}

void Scene206::trapdoorAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kChapter2Phase]) {
				vm.say(4, 0);
			} else if (flags[kSeenTrapdoor206] < 2) {
				vm.say(4, ++flags[kSeenTrapdoor206]);
			} else {
				vm.say(4, 1 + vm._random.getRandomBit());
			}
		} else if (!flags[kChapter2Phase]) {
			vm.say(5, vm.nextLine(kUsedTrapdoor206, 2));
		} else if (flags[kUsedTrapdoor206] < 3) {
			flags[kUsedTrapdoor206] = 3;
			vm.say(5, 3);
		} else if (flags[kUsedTrapdoor206] < 4) {
			flags[kUsedTrapdoor206] = 4;
			vm.say(5, 2);
		} else {
			vm.say(5, 2 + vm._random.getRandomBit());
		}
		break;
	case kRope:
		vm.removeItem(kRope);
		vm.say(6, 0);
		vm.animate(kRopeChunk, 1, 12);
		vm.playStep(0.34f);
		vm.animate(kRopeChunk, 13, 18);
		vm._musics[kStoreroomMusic].leave();
		vm._noises[2].fadeOut(3000);
		vm.playMovie("VB07");
		flags[kChapter2Phase] = 1;
		flags[kUsedRopeWithTrapdoor206] = 1;
		vm.enter(kBackyard, 3, vm._atOnce);
		break;
	case kBelt:
		if (!flags[kChapter2Phase])
			vm.say(7, 0);
		else
			vm.say(5, 2 + vm._random.getRandomBit());
		break;
	default:
		vm.say(8, 0);
		break;
	}
}

void Scene206::storeroomPosterAction(NextBigThingEngine &vm, Verb verb, byte item) {
	const byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(11, !flags[kAsked208_92_0] ? 0 : 1 + vm._random.getRandomBit());
		else
			vm.say(12, vm._random.getRandomBit());
		break;
	case kHat:
		vm.say(13, 0);
		break;
	case kLizsRecorder:
		vm.inventoryLine(51, 0);
		break;
	case kSoulExtractor:
		vm.inventoryLine(52, 0);
		break;
	default:
		vm.inventoryLine(53, 0);
		break;
	}
}

void Scene206::boothAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(18, !flags[kUsedSprayCansWithTeletransporterBooth206] ? vm.nextLine(kSeenTeletransporterBooth206, 2) : 2);
		} else if (!flags[kUsedSprayCansWithTeletransporterBooth206]) {
			vm.say(19, vm._random.getRandomBit());
		} else if (!flags[kUsedTeletransporterBooth206]) {
			++flags[kUsedTeletransporterBooth206];
			vm.say(19, 2);
			vm.say(19, 3);
		} else {
			vm.say(19, 2 + vm._random.getRandomBit());
		}
		break;
	case kSprayCans:
		if (!flags[kUsedSprayCansWithTeletransporterBooth206]) {
			vm.walkToSpot(kBoothSpot);
			vm._held = 0;
			// He paints it in the dark.
			vm.say(35, 0);
			vm.fadeLight(0, 0.1f);
			vm.waitForLight();
			vm.wait(2000);
			++flags[kUsedSprayCansWithTeletransporterBooth206];
			updateRoom(vm);
			vm.fadeLight(1, 0.1f);
			vm.animate(kPaintChunk, 1, 8);
			vm.playEffect(60, 0.48f, 0.8f);
			vm.animate(kPaintChunk, 9, 19);
			vm.say(35, 1);
		} else {
			vm.say(35, 2);
		}
		break;
	default:
		vm.say(20, 0);
		break;
	}
}

void Scene206::boilerAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const uint roll = vm._random.getRandomNumber(99);
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(21, vm._random.getRandomBit());
		} else if (flags[kTalkedToPoetOfPain203] == 1 && flags[kTalkedToProfessorFly204] < 4) {
			if (flags[kUsedBoiler206] < 2) {
				++flags[kUsedBoiler206];
				vm.say(22, 0);
			} else {
				vm.say(22, roll < 50 ? 0 : roll < 75 ? 1 : 2);
			}
		} else {
			vm.say(22, 1 + vm._random.getRandomBit());
		}
		break;
	default:
		vm.say(23, 0);
		break;
	}
}

void Scene206::sofaAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	const uint roll = vm._random.getRandomNumber(99);
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kSeenSofa206]) {
				vm.say(24, 0);
				++flags[kSeenSofa206];
				vm.say(24, 1);
			} else if (flags[kSeenSofa206] == 1) {
				++flags[kSeenSofa206];
				vm.say(24, 2);
			} else if (roll < 30) {
				vm.say(24, 0);
				vm._room.hotspots[kSofaSpot].nameVariant = 0;
			} else if (roll < 60) {
				vm.say(24, 2);
				vm._room.hotspots[kSofaSpot].nameVariant = 0;
			} else {
				vm.say(24, 3);
				vm._room.hotspots[kSofaSpot].nameVariant = 1;
			}
		} else if (!flags[kUsedSofa206]) {
			++flags[kUsedSofa206];
			updateRoom(vm);
			vm.say(25, 0);
			vm.walkToSpot(kSofaSpot);
			restOnSofa(vm);
			vm.say(25, 1);
			getUpFromSofa(vm);
		} else if (flags[kUsedSofa206] < 3) {
			++flags[kUsedSofa206];
			restOnSofa(vm);
			vm.say(25, flags[kUsedSofa206]);
			getUpFromSofa(vm);
		} else {
			restOnSofa(vm);
			vm.say(25, 1 + vm._random.getRandomNumber(2));
			getUpFromSofa(vm);
		}
		break;
	case kSoulExtractor:
		vm.inventoryLine(52, 0);
		break;
	case kBelt:
	case kRope:
		vm.inventoryLine(54, vm._random.getRandomBit());
		break;
	default:
		vm.inventoryLine(53, 0);
		break;
	}
}

void Scene206::newspapersAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(29, vm.nextLine(kSeenNewspapers206, 3));
		else
			vm.say(34, vm._random.getRandomBit());
		break;
	case kClaw:
		vm.say(31, 0);
		break;
	case kSoulExtractor:
		vm.say(32, 0);
		break;
	case kLeaf:
		vm.say(33, 0);
		break;
	default:
		vm.say(30, 0);
		break;
	}
}

void Scene206::restOnSofa(NextBigThingEngine &vm) {
	vm.animate(kRestChunk, 1, 11);
	vm.playEffect(61, 0.53f, 0.8f);
	vm.animate(kRestChunk, 12, 18);
	vm.hold(kRestChunk, 18, -1, true);
}

void Scene206::getUpFromSofa(NextBigThingEngine &vm) {
	vm.playEffect(62, 0.53f, 0.8f);
	vm.animate(kRestChunk, 37, 38);
	vm.playStep(0.52f);
	vm.animate(kRestChunk, 39, 45);
	vm.playStep(0.52f);
	vm.animate(kRestChunk, 46, 51);
}

void Scene206::startRoomSound(NextBigThingEngine &vm) const {
	if (!vm._state.flags[kVisitedRoom206])
		return;
	vm._noises[0].stop();
	vm._noises[1].stop();
	vm.setNoise(2, 3, 0.5f, 0.3f);
}

void Scene206::advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const {
	if (vm._state.flags[kVisitedRoom206])
		vm.keepMusic(kStoreroomMusic, 15, kMusicVolume, elapsed);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
