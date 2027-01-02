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
	kWreckChunk = 4, kGrassChunk, kTakeBatChunk, kEmptyTrunkChunk, kEmptyGrassChunk, kTakeCorkscrewChunk, kSitChunk, kBatChunk,
	kRegretChunk
};
enum { kFalconSpiritSpot = 2, kCorkscrewSpot, kBatSpot };

class Scene201 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void init(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { vm.playDayNoises(); }
	void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const override { vm.keepMusic(kDayMusic, 16, kMusicVolume, elapsed); }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void falconSpiritAction(NextBigThingEngine &vm, Verb verb, byte item);
	static uint pickNew(NextBigThingEngine &vm, byte &used, byte among);
	static void setUpCarDialogue(NextBigThingEngine &vm);
	static void sitInCar(NextBigThingEngine &vm);
	static void wreckCar(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {{1, 2019, 946, 7, 3, 1797, 926, 5}};

static const Exit kExits[] = {{1, kMansionByDay, 1}};

static const Scene201 kParkingLotByDayScene;

const Room kScene201 = {
	kParkingLotByDay, 1, {1000, 0, 2019, 0}, {}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kParkingLotByDayScene
};

void Scene201::adjustRoom(const NextBigThingEngine &, RoomInfo &room) const {
	static const RoomInfo::Turn turns[] = {
		{1, 1, 3, 7}, {2, 2, 1, 5}, {1, 2, 7, 7}, {2, 1, 1, 1}
	};
	room.followsZones = true;
	room.turns = Common::Array<RoomInfo::Turn>(turns, ARRAYSIZE(turns));
}

void Scene201::init(NextBigThingEngine &vm) const {
	vm._map.change(RoomMap::kZone, 3, 0);
	vm._map.change(RoomMap::kZone, 4, 0);
	updateRoom(vm);
}

void Scene201::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	RoomInfo::Hotspot &car = vm._room.hotspots[kFalconSpiritSpot];
	const bool wrecked = flags[kUsedBatWithFalconSpirit201_2];
	if (wrecked && vm._room.background != kWreckChunk)
		vm.changeBackground(kWreckChunk);
	vm._map.change(RoomMap::kHotspot, 5, wrecked ? 0 : 2);
	vm._map.change(RoomMap::kHotspot, 6, wrecked ? 2 : 0);
	if (wrecked) {
		// It gets another name every time that Dan does something to it.
		const bool photographed = flags[kUsedCameraWithFalconSpirit201], finished = photographed && flags[kChapter2Phase] == 2;
		car.nameVariant = finished ? 3 : photographed ? 2 : 1;
		car.arrow = photographed;
		if (finished)
			car.approaches[kUse] = RoomInfo::kStay;
	}
	if (wrecked || flags[kTookBat201])
		vm._map.change(RoomMap::kHotspot, 4, 0);
	if (flags[kTookSoulExtractor201])
		vm._map.change(RoomMap::kHotspot, 3, 0);
}

void Scene201::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	if (flags[kTookBat201] && !flags[kUsedBatWithFalconSpirit201_2])
		vm.drawAnimation(kEmptyTrunkChunk, 0);
	if (flags[kTookSoulExtractor201])
		vm.drawAnimation(kEmptyGrassChunk, 0);
	vm.drawActor(false);
	vm.drawAnimation(kGrassChunk, flags[kTookSoulExtractor201] ? 1 : 0);
}

void Scene201::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kFalconSpiritSpot:
		falconSpiritAction(vm, verb, item);
		break;
	case kCorkscrewSpot:
		if (verb == kLook) {
			// This line has a room of its own.
			vm.speak(TextStore::textId(2, 12, 1));
		} else {
			vm.animate(kTakeCorkscrewChunk, 1, 3);
			vm.playStep(0.79f, -1, true);
			vm.animate(kTakeCorkscrewChunk, 4, 6);
			flags[kTookSoulExtractor201] = 1;
			vm.take(kSoulExtractor, 9, 0);
			updateRoom(vm);
			vm.say(9, 1);
		}
		break;
	case kBatSpot:
		if (verb == kLook) {
			vm.inventoryLine(4, 0);
		} else {
			vm.animate(kTakeBatChunk, 1, 6);
			flags[kTookBat201] = 1;
			vm.take(kBat, 4, 1, 200, TextStore::textId(vm._room.id, 11, 0));
			updateRoom(vm);
		}
		break;
	default:
		break;
	}
}

void Scene201::falconSpiritAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kUsedBatWithFalconSpirit201_2]) {
				if (!flags[kSeenFalconSpirit201]) {
					vm.say(2, 0);
					vm.wait(160);
					flags[kSeenFalconSpirit201] = 1;
					vm.say(2, 1);
				} else if (!flags[kVisitedRoom204]) {
					vm.say(2, vm._random.getRandomBit() << 1);
				} else {
					vm.say(2, 3);
				}
			} else if (!flags[kUsedCameraWithFalconSpirit201]) {
				vm.say(2, 4);
			} else if (flags[kChapter2Phase] < 2) {
				vm.say(2, 5 + vm._random.getRandomBit());
			} else {
				vm.say(2, 7);
			}
		} else if (!flags[kUsedBatWithFalconSpirit201_2]) {
			if (!flags[kSeenFalconSpirit201])
				vm.say(3, 0);
			vm.walkToSpot(kFalconSpiritSpot);
			sitInCar(vm);
			flags[kSeenFalconSpirit201] = 1;
		} else if (!flags[kUsedCameraWithFalconSpirit201]) {
			vm.say(3, 4);
		} else if (flags[kChapter2Phase] < 2) {
			vm.say(3, 5);
		} else {
			vm.refuse();
		}
		break;
	case kBat:
		if (!flags[kVisitedRoom204]) {
			vm.say(4, vm._random.getRandomBit());
		} else if (!flags[kUsedBatWithFalconSpirit201_2]) {
			vm._held = 0;
			vm.say(4, 2);
			vm.wait(160);
			vm.say(4, 3);
			vm.wait(160);
			vm.say(4, 4);
			vm.wait(2000);
			vm.say(4, 5);
			vm.walkToSpot(kFalconSpiritSpot);
			vm.say(4, 6);
			wreckCar(vm);
		} else if (!flags[kUsedCameraWithFalconSpirit201]) {
			vm.say(4, 11);
		} else if (flags[kChapter2Phase] < 2) {
			vm.say(4, 12);
		} else {
			vm.say(4, 11);
		}
		break;
	case kClaw:
	case kSoulExtractor:
		if (!flags[kVisitedRoom204])
			vm.say(5, 0);
		else if (!flags[kUsedBatWithFalconSpirit201_2])
			vm.say(5, 1);
		else
			vm.say(4, 11);
		break;
	case kCamera:
		if (!flags[kVisitedRoom204]) {
			vm.say(6, 0);
		} else if (!flags[kUsedBatWithFalconSpirit201_2]) {
			vm.say(6, 1);
		} else if (!flags[kUsedCameraWithFalconSpirit201]) {
			vm._held = 0;
			vm.say(6, 2);
			vm.turnPlayer(1);
			vm.say(6, 3);
			vm._musics[kDayMusic].leave();
			vm.playMovie("VB11");
			flags[kUsedCameraWithFalconSpirit201] = 1;
			vm.enter(kFlysShip, 2, vm._atOnce);
		} else {
			vm.say(6, 20);
		}
		break;
	default:
		vm.say(7, 0);
		break;
	}
}

uint Scene201::pickNew(NextBigThingEngine &vm, byte &used, byte among) {
	// Chance picks one that has not come yet. When they are over it starts again.
	if (!(among & ~used))
		used = 0;
	uint number;
	do {
		number = vm._random.getRandomNumber(7);
	} while (!(among & ~used & (1 << number)));
	used |= 1 << number;
	return number;
}

void Scene201::setUpCarDialogue(NextBigThingEngine &vm) {
	static const byte places[] = {1, 2, 3, 11, 12};
	byte *flags = vm._state.flags;
	const byte phase = flags[kChapter2Phase];
	uint place = 12;
	if (phase && !flags[kUsedFalconSpirit201_5])
		flags[kUsedFalconSpirit201_5] = 1;
	else
		place = places[pickNew(vm, flags[kUsedFalconSpirit201],
			3 | (flags[kSeenStudios203] ? 4 : 0) | (flags[kSeenZeppelin203] ? 8 : 0) |
			(phase ? 16 : 0))];
	const uint other = pickNew(vm, flags[kUsedFalconSpirit201_2], 31);
	// The last one of the nine is rare.
	byte &used = flags[kUsedFalconSpirit201_3], &rare = flags[kUsedFalconSpirit201_4];
	uint last = 8;
	if (!rare && (used == 255 || !vm._random.getRandomNumber(8))) {
		rare = 1;
	} else {
		if (used == 255)
			rare = 0;
		last = pickNew(vm, used, 255);
	}
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, true, 0, 92, place, 93, place, true, place == 12);
	vm._dialogue.setOption(0, 1, true, 0, 92, 20 + other, 93, 20 + other);
	vm._dialogue.setOption(0, 2, true, 0, 92, 30 + last, 93, 30 + last);
	vm._dialogue.setOption(0, 3, true, Dialogue::kEnd, 92, 40, 93, 40);
}

void Scene201::sitInCar(NextBigThingEngine &vm) {
	const byte phase = vm._state.flags[kChapter2Phase];
	vm.animate(kSitChunk, 1, 6);
	vm.playEffect(20, 0.54f);
	vm.animate(kSitChunk, 7, 11);
	vm.playEffect(21, 0.55f);
	vm.animate(kSitChunk, 12, 17);
	vm.hold(kSitChunk, 17, -1, true);
	vm.say(3, 1);
	// Dan does not know where to go.
	setUpCarDialogue(vm);
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0)
			break;
		if (vm._dialogue.option(option).silent && phase) {
			vm.wait(160);
			vm.say(93, 12 + phase);
		}
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm.animate(kSitChunk, 17, 13);
	vm.playEffect(20, 0.55f);
	vm.animate(kSitChunk, 12, 5);
	vm.playStep(0.56f);
	vm.animate(kSitChunk, 4, 1);
}

void Scene201::wreckCar(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	vm.animate(kBatChunk, 1, 6);
	vm.playEffect(22, 0.56f);
	vm.animate(kBatChunk, 7, 17);
	vm.playEffect(23, 0.57f);
	vm.animate(kBatChunk, 18, 21);
	vm.playEffect(24, 0.57f);
	vm.animate(kBatChunk, 22, 47);
	vm.playEffect(25, 0.57f);
	vm.animate(kBatChunk, 48, 52);
	vm.playEffect(26, 0.57f);
	vm.animate(kBatChunk, 53, 55);
	vm.playEffect(27, 0.57f);
	vm.animate(kBatChunk, 56, 73);
	vm.playMovie("VB10");
	flags[kUsedBatWithFalconSpirit201] = flags[kUsedBatWithFalconSpirit201_2] = 1;
	updateRoom(vm);
	vm.hold(kRegretChunk, 0, -1, true);
	vm.say(4, 10);
	vm.animate(kRegretChunk, 19, 19);
	vm.playMusic(kMovieMusic, 28, 1);
	vm.animate(kRegretChunk, 20, 30);
	vm.playStep(0.57f);
	vm.animate(kRegretChunk, 31, 68);
	vm.playStep(0.51f);
	vm.animate(kRegretChunk, 69, 73);
	vm.playStep(0.56f);
	vm.animate(kRegretChunk, 74, 80);
	vm.placePlayer(Common::Point(1169, 963), 7);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
