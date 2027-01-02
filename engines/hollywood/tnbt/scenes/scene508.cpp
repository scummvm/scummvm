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

enum { kFirstFlowerChunk = 4, kFirstNoteChunk = 10 };
enum { kFirstFlowerSpot = 1, kExitSpot = 7, kOtherExitSpot };
// Each flower has an instrument. On each side of the screen there can be a note, with its flower, its frame and its place.
enum { kInstruments, kLastBeat = 6, kNotes };
enum { kInstrumentCount = 6, kTangoInstruments = 4, kBeatTime = 500 };
enum { kNoteFlower, kNoteFrame, kNoteX, kNoteY, kNoteSize };
enum { kFlowerRests, kFlowerOpens, kFlowerPlays, kFlowerCloses = 4, kFlowerWilts, kFlowerIsWilted, kFlowerRecovers };

class Scene508 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	void startRoomSound(NextBigThingEngine &vm) const override { startInstruments(vm); }
	bool canSave() const override { return false; }

private:
	static void shuffleInstruments(NextBigThingEngine &vm);
	static void wiltFlowers(NextBigThingEngine &vm);
	// What happens when the player touches an instrument.
	enum Performance { kInstrumentFits, kInstrumentIsOffBeat, kInstrumentIsWrong, kTangoIsReady };
	static uint instrumentPiece(NextBigThingEngine &vm, uint instrument);
	static void startInstruments(NextBigThingEngine &vm);
	// Where the instruments are in a measure, from 0 to 3.
	static uint beat(const NextBigThingEngine &vm) { return vm._musics[0].elapsed() / kBeatTime % 4; }
	static Performance switchInstrument(NextBigThingEngine &vm, uint instrument);
	static void slowInstruments(NextBigThingEngine &vm);
	static void stopInstruments(NextBigThingEngine &vm);
};

static const Exit kExits[] = {{kExitSpot, kBallroom, 2}, {kOtherExitSpot, kBallroom, 2}};

static const Scene508 kFlowerpotScene;

const Room kScene508 = {kFlowerpot, -1, {}, {}, nullptr, 0, kExits, ARRAYSIZE(kExits), kFlowerpotScene};

void Scene508::adjustRoom(const NextBigThingEngine &, RoomInfo &room) const {
	// A close-up is a part of another room, and has its lines.
	room.texts = kBallroom;
}

void Scene508::init(NextBigThingEngine &vm) const {
	static const AnimationState flowerStates[] = {
		{18, 18, 0}, {17, 13, 2}, {0, 11, 2}, {0, 11, 4}, {13, 17, 0}, {19, 26, 6}, {26, 26, 6}, {27, 35, 0}
	};
	for (uint i = 0; i < kInstrumentCount; ++i) {
		vm._actors[i].setStates(flowerStates);
		vm._actors[i].set(kFlowerRests);
	}
	vm._room.hotspots[kOtherExitSpot].name = kExitSpot;
	shuffleInstruments(vm);
}

void Scene508::shuffleInstruments(NextBigThingEngine &vm) {
	int *instruments = vm._sceneValues + kInstruments;
	for (uint i = 0; i < kInstrumentCount; ++i)
		instruments[i] = i;
	for (uint i = kInstrumentCount - 1; i; --i)
		SWAP(instruments[i], instruments[vm._random.getRandomNumber(i)]);
}

void Scene508::enter(NextBigThingEngine &vm, uint, bool) const {
	if (!vm._state.flags[kVisitedRoom508])
		vm.say(60, 0);
	vm._state.flags[kVisitedRoom508] = 1;
}

void Scene508::draw(NextBigThingEngine &vm) const {
	for (int i = kInstrumentCount - 1; i >= 0; --i)
		vm.drawAnimation(kFirstFlowerChunk + i, vm._actors[i].frame());
	for (uint side = 0; side < 2; ++side) {
		const int *note = vm._sceneValues + kNotes + side * kNoteSize;
		if (note[kNoteFlower])
			vm.drawAnimation(kFirstNoteChunk + note[kNoteFlower] - 1, note[kNoteFrame], 255,
				Common::Point(note[kNoteX], note[kNoteY]));
	}
}

void Scene508::advance(NextBigThingEngine &vm) const {
	for (uint i = 0; i < kInstrumentCount; ++i)
		vm._actors[i].advance();
	int *notes[] = {vm._sceneValues + kNotes, vm._sceneValues + kNotes + kNoteSize};
	for (int *note : notes) {
		if (note[kNoteFlower] && ++note[kNoteFrame] > 30)
			note[kNoteFlower] = 0;
	}
	// On the first and on the third beat some of the flowers that play let a note go.
	const int now = beat(vm);
	const bool isStrong = now != vm._sceneValues[kLastBeat] && now % 2 == 0;
	vm._sceneValues[kLastBeat] = now;
	for (uint i = 0; isStrong && i < kInstrumentCount; ++i) {
		const int flower = i + 1;
		const bool hasNote = notes[0][kNoteFlower] == flower || notes[1][kNoteFlower] == flower;
		if (vm._actors[i].state() != kFlowerPlays || hasNote || vm._random.getRandomBit())
			continue;
		uint side = vm._random.getRandomBit();
		if (notes[side][kNoteFlower])
			side = !side;
		if (notes[side][kNoteFlower])
			break;
		notes[side][kNoteFlower] = flower;
		notes[side][kNoteFrame] = 0;
		notes[side][kNoteX] = (side ? 1520 : 100) + vm._random.getRandomNumber(199);
		notes[side][kNoteY] = vm._random.getRandomNumber(119);
	}
}

void Scene508::performAction(NextBigThingEngine &vm, byte spot, Verb, byte) const {
	byte *flags = vm._state.flags;
	if (spot >= kExitSpot) {
		stopInstruments(vm);
		vm.enter(kBallroom, 2, vm._atOnce);
		return;
	}
	const uint flower = spot - kFirstFlowerSpot, instrument = vm._sceneValues[kInstruments + flower];
	vm._actors[flower].set(vm._musics[instrument].isHeard() ? kFlowerCloses : kFlowerOpens);
	switch (switchInstrument(vm, instrument)) {
	case kInstrumentFits:
		if (!flags[kPlayedInstrument508])
			vm.say(61, 1);
		flags[kPlayedInstrument508] = 1;
		break;
	case kInstrumentIsOffBeat:
		wiltFlowers(vm);
		vm.say(61, 3);
		// Now and then Armando explains it.
		if (!(flags[kOffBeatInstruments508] % 5))
			vm.say(61, 5);
		++flags[kOffBeatInstruments508];
		shuffleInstruments(vm);
		break;
	case kInstrumentIsWrong:
		wiltFlowers(vm);
		vm.say(61, flags[kWrongInstruments508] % 5 ? 4 : 2);
		++flags[kWrongInstruments508];
		shuffleInstruments(vm);
		break;
	case kTangoIsReady:
		vm.say(63, 30);
		vm.say(63, 31);
		stopInstruments(vm);
		vm.say(62, 32);
		flags[kTunedOrchestra504] = 1;
		vm.playMovie("VE07");
		vm.showGoal(25, TextStore::textId(vm._room.texts, 63, 40));
		vm.enter(kBallroom, 2);
		break;
	default:
		break;
	}
}

void Scene508::wiltFlowers(NextBigThingEngine &vm) {
	vm.wait(3000);
	for (uint i = 0; i < kInstrumentCount; ++i)
		vm._actors[i].set(kFlowerWilts);
	slowInstruments(vm);
	vm.waitForActor(0, kFlowerIsWilted);
	for (uint i = 0; i < kInstrumentCount; ++i)
		vm._actors[i].set(kFlowerRecovers);
	startInstruments(vm);
}

uint Scene508::instrumentPiece(NextBigThingEngine &vm, uint instrument) {
	// Percussion, double bass, piano and violin; then a cow or a mouth harp, and a horn or a monkey.
	if (instrument < kTangoInstruments)
		return 5 + instrument;
	return 9 + 2 * (instrument - kTangoInstruments) + vm._random.getRandomBit();
}

void Scene508::startInstruments(NextBigThingEngine &vm) {
	byte &count = vm._state.flags[kMusicStarts508];
	if (count < 255)
		++count;
	{
		// All of them start at the same time, and nobody hears them until the player wants to.
		Common::StackLock lock(vm._mixer->mutex());
		for (uint i = 0; i < kInstrumentCount; ++i)
			vm.playTheme(instrumentPiece(vm, i), 0, 0, 0, i);
	}
	vm._musics[0].setSide(0);
	vm._musics[1].setSide(1);
	for (uint i = kTangoInstruments; i < kInstrumentCount; ++i)
		vm._musics[i].setSide(vm._random.getRandomBit());
}

Scene508::Performance Scene508::switchInstrument(NextBigThingEngine &vm, uint instrument) {
	if (vm._musics[instrument].isHeard()) {
		vm._musics[instrument].setLevel(0);
		return kInstrumentFits;
	}
	bool alone = true, wrong = instrument >= kTangoInstruments;
	for (uint i = 0; i < kInstrumentCount; ++i) {
		if (vm._musics[i].isHeard()) {
			alone = false;
			wrong |= i >= kTangoInstruments;
		}
	}
	// The first one is always right. The others have to come in on the first beat, until the player has tried many times, and
	// only the ones of a tango can play together.
	const bool offBeat = beat(vm) && vm._state.flags[kMusicStarts508] <= 30;
	if (!alone && (wrong || offBeat)) {
		vm.playTheme(instrumentPiece(vm, instrument), 1, 0, (beat(vm) + 1) * kBeatTime, instrument);
		return wrong ? kInstrumentIsWrong : kInstrumentIsOffBeat;
	}
	vm._musics[instrument].setLevel(1);
	for (uint i = 0; i < kTangoInstruments; ++i) {
		if (!vm._musics[i].isHeard())
			return kInstrumentFits;
	}
	// Now that they play a tango they come together.
	const uint kSteps = 10;
	for (uint i = 1; i <= kSteps; ++i) {
		vm._musics[0].setSide(0.5f * i / kSteps);
		vm._musics[1].setSide(1 - 0.5f * i / kSteps);
		vm.wait(300);
	}
	return kTangoIsReady;
}

void Scene508::slowInstruments(NextBigThingEngine &vm) {
	// They get slower and lower, like an old record that stops.
	vm.playEffect(13, 0.5f, kQuiet);
	for (uint rate = 44000; vm.running() && rate > 10000; rate -= 600) {
		for (uint i = 0; i < kInstrumentCount; ++i)
			vm._musics[i].setRate(rate);
		vm.poll(false);
		vm.tick();
	}
	for (uint i = 0; i < kInstrumentCount; ++i)
		vm._musics[i].stop();
}

void Scene508::stopInstruments(NextBigThingEngine &vm) {
	for (uint i = 0; i < kInstrumentCount; ++i)
		vm._musics[i].fadeOut(2000);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
