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

enum { kMummyChunk = 4, kDaggerChunk, kSarcophagusChunk, kOpenSarcophagusChunk = 13 };
enum { kExitSpot = 1, kSarcophagusSpot, kMummySpot, kDaggerSpot, kFirstSarcophagusSpot };
enum { kSarcophagusCount = 7 };
// The cover of a sarcophagus that moves by itself.
enum { kCoverPlace, kCoverFrame };
enum { kOpenFrame = 16, kClosedFrame = 22 };

class Scene304 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void draw(NextBigThingEngine &vm) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void moveCover(NextBigThingEngine &vm, uint place, bool opens);
	static void showMummy(NextBigThingEngine &vm);
	static void moveMummy(NextBigThingEngine &vm);
	static void openSarcophagus(NextBigThingEngine &vm, uint place);
	static void stopShellGame(NextBigThingEngine &vm);
	static void playShellGame(NextBigThingEngine &vm, byte spot);
	static void mummyAction(NextBigThingEngine &vm, Verb verb, byte item);
};

static const Entrance kEntrances[] = {{1, 960, 1199, 0, 7, 964, 982, 0}};

static const Scene304 kCryptScene;

const Room kScene304 = {kCrypt, 0, {201, 0, 1661, 0}, {}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kCryptScene};

void Scene304::init(NextBigThingEngine &vm) const {
	updateRoom(vm);
	// When a game is loaded the tune goes on.
	if (!vm._way && !vm._state.flags[kOpenedSarcophagus304])
		vm.playTheme(61, 0.7f, 0, 0, kShellGameMusic);
}

void Scene304::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool opened = flags[kOpenedSarcophagus304];
	for (uint i = 0; i < kSarcophagusCount; ++i) {
		const byte spot = kFirstSarcophagusSpot + i;
		vm._room.hotspots[spot].name = kSarcophagusSpot;
		if (opened)
			vm._room.hotspots[spot].approaches[kUse] = RoomInfo::kTurn;
		// The map has a place for what is in each sarcophagus.
		const bool mummy = opened && spot == flags[kMummyPlace304];
		vm._map.change(RoomMap::kHotspot, spot, mummy ? (uint)kMummySpot : spot);
		vm._map.change(RoomMap::kHotspot, spot + kSarcophagusCount, mummy ? (uint)kMummySpot : spot);
		vm._map.change(RoomMap::kHotspot, spot + 2 * kSarcophagusCount,
			!mummy ? spot : (uint)(flags[kTookDagger304] ? kMummySpot : kDaggerSpot));
	}
	if (opened) {
		const RoomInfo::Hotspot &sarcophagus = vm._room.hotspots[flags[kMummyPlace304]];
		RoomInfo::Hotspot &mummy = vm._room.hotspots[kMummySpot], &dagger = vm._room.hotspots[kDaggerSpot];
		mummy.walkPoint = dagger.walkPoint = sarcophagus.walkPoint;
		mummy.turnPoint = dagger.turnPoint = sarcophagus.turnPoint;
		mummy.markerPoint = sarcophagus.markerPoint + Common::Point(0, flags[kTookDagger304] ? 50 : 100);
		dagger.markerPoint = sarcophagus.markerPoint;
		dagger.facing = sarcophagus.facing;
	}
}

void Scene304::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	if (!flags[kVisitedRoom304]) {
		// The mummy is not in the middle, and it moves on by some places every time.
		uint place = vm._random.getRandomNumber(5);
		place += place > 2;
		const byte spot = kFirstSarcophagusSpot + place;
		flags[kMummyPlace304] = spot;
		flags[kMummySteps304] = 3 + vm._random.getRandomNumber(2);
		vm.comeIn(way, false);
		vm.startWalk(vm._state.position, vm.facingSpot(spot));
		moveCover(vm, place, true);
		vm.finishWalk();
		vm.say(0, 0);
		vm.startWalk(vm._room.hotspots[spot].walkPoint, vm._room.hotspots[spot].facing);
		moveCover(vm, place, false);
		vm.finishWalk();
		moveMummy(vm);
		openSarcophagus(vm, place);
		vm.say(0, 1);
		showMummy(vm);
		vm.say(0, 2);
		flags[kVisitedRoom304] = 1;
		vm._musics[kTempleMusic].leave();
		vm.showGoal(22, TextStore::textId(vm._room.id, 0, 10));
	} else {
		vm._musics[kTempleMusic].leave();
		vm.comeIn(way, atOnce);
	}
	if (!flags[kOpenedSarcophagus304]) {
		vm.playMusic(5, 60, 0.7f);
		vm.playEffect(63, 0.5f, 0.8f * kQuiet);
		vm.wait(2000);
		vm.playTheme(61, 0.7f, 0, 0, kShellGameMusic);
	}
}

void Scene304::moveCover(NextBigThingEngine &vm, uint place, bool opens) {
	vm._sceneValues[kCoverPlace] = place;
	vm.playEffect((opens ? 45 : 47) + vm._random.getRandomBit(), (2 + place) / 10.0f);
	const uint last = opens ? kOpenFrame : kClosedFrame;
	for (uint frame = opens ? 1 : kOpenFrame + 1; vm.running() && frame <= last; ++frame) {
		vm._sceneValues[kCoverFrame] = frame;
		vm.wait(NextBigThingEngine::kFrameTime);
	}
	if (!opens)
		vm._sceneValues[kCoverFrame] = 0;
}

void Scene304::showMummy(NextBigThingEngine &vm) {
	// It laughs at Dan from another sarcophagus, and goes to the next one.
	const byte spot = vm._state.flags[kMummyPlace304];
	vm.startWalk(vm._state.position, vm.facingSpot(spot));
	moveCover(vm, spot - kFirstSarcophagusSpot, true);
	vm.finishWalk();
	vm.wait(1000);
	moveCover(vm, spot - kFirstSarcophagusSpot, false);
	moveMummy(vm);
}

void Scene304::moveMummy(NextBigThingEngine &vm) {
	byte &spot = vm._state.flags[kMummyPlace304];
	spot = kFirstSarcophagusSpot + (spot - kFirstSarcophagusSpot + vm._state.flags[kMummySteps304]) % kSarcophagusCount;
}

void Scene304::openSarcophagus(NextBigThingEngine &vm, uint place) {
	const uint chunk = kOpenSarcophagusChunk + place;
	const float side = (2 + place) / 10.0f;
	const bool found = vm._state.flags[kMummyPlace304] == kFirstSarcophagusSpot + place;
	vm.animate(chunk, 1, 4);
	vm.playStep(side, 0);
	vm.animate(chunk, 5, 6);
	vm.playEffect(45 + vm._random.getRandomBit(), side);
	vm.animate(chunk, 7, 21);
	if (found) {
		vm.playMusic(5, 60, 0.7f);
		vm._musics[kShellGameMusic].fadeOut(300);
		vm.playEffect(63, 0.5f, 0.8f * kQuiet);
		vm.animate(chunk, 59, 62);
		vm.playStep(side, 0);
		vm.animate(chunk, 63, 65);
		return;
	}
	vm.animate(chunk, 22, 29);
	vm.hold(chunk, 29);
	if (vm._state.flags[kVisitedRoom304])
		stopShellGame(vm);
	vm.animate(chunk, 39, 42);
	vm.playEffect(47 + vm._random.getRandomBit(), side);
	vm.animate(chunk, 43, 48);
	vm.playStep(side, 0);
	vm.animate(chunk, 49, 54);
}

void Scene304::stopShellGame(NextBigThingEngine &vm) {
	// The tune gets slower and lower, like an old record that stops.
	vm.playEffect(64, 0.5f, 0.8f * kQuiet);
	for (uint rate = 44000; vm.running() && rate > 10000; rate -= 600) {
		vm._musics[kShellGameMusic].setRate(rate);
		vm.poll(false);
		vm.tick();
	}
	vm._musics[kShellGameMusic].stop();
}

void Scene304::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const uint mummy = flags[kMummyPlace304] - kFirstSarcophagusSpot;
	vm.drawAnimation(kMummyChunk, mummy);
	if (!flags[kTookDagger304])
		vm.drawAnimation(kDaggerChunk, mummy);
	for (int i = 0; i < kSarcophagusCount; ++i) {
		uint frame = i == vm._sceneValues[kCoverPlace] ? vm._sceneValues[kCoverFrame] : 0;
		if (vm._animation == kOpenSarcophagusChunk + i) {
			// The cover follows the hands of Dan. After frame 58 it is already open.
			if (vm._frame < 43 || vm._frame > 58)
				frame = vm._frame > 22 ? (uint)kOpenFrame : vm._frame > 6 ? vm._frame - 6 : 0;
			else
				frame = vm._frame < 49 ? vm._frame - 26 : 0;
		} else if (flags[kOpenedSarcophagus304]) {
			frame = i == (int)mummy ? kOpenFrame : 0;
		}
		vm.drawAnimation(kSarcophagusChunk + i, frame);
	}
	vm.drawActor(false);
}

void Scene304::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kExitSpot:
		if (!flags[kOpenedSarcophagus304]) {
			stopShellGame(vm);
			vm.resumeMusic(kTempleMusic, kMusicVolume);
		}
		if (!vm._atOnce)
			vm.walkInView(Common::Point(960 + (vm._state.position.x - 960) / 2, 1199), 0xff, false);
		vm.enter(kCourtyard, 5, vm._atOnce);
		break;
	case kMummySpot:
		mummyAction(vm, verb, item);
		break;
	case kDaggerSpot:
		if (verb == kLook) {
			vm.say(11, 0);
		} else {
			const uint place = flags[kMummyPlace304] - kFirstSarcophagusSpot;
			vm.animate(kOpenSarcophagusChunk + place, 69, 71);
			vm.playStep((2 + place) / 10.0f, 0);
			vm.animate(kOpenSarcophagusChunk + place, 72, 74);
			flags[kTookDagger304] = 1;
			updateRoom(vm);
			vm.take(kDagger, 12, 0);
			vm.say(12, 1);
		}
		break;
	default:
		if (item) {
			byte &count = flags[kUsedThingsWithSarcophagus304];
			if (count % 5)
				vm.refuse();
			else
				vm.say(3, 0);
			count = count < 255 ? count + 1 : 1;
		} else if (flags[kOpenedSarcophagus304]) {
			// Some lines are of other rooms, or of the whole game.
			static const struct {
				uint16 room;
				byte row, variant;
			} lines[] = {{kBedroom, 28, 1}, {kCourtyard, 22, 0}, {0, 52, 0}, {0, 52, 1}, {0, 56, 0}};
			const auto &line = lines[vm._random.getRandomNumber(ARRAYSIZE(lines) - 1)];
			vm.speak(TextStore::textId(line.room, line.row, line.variant));
		} else {
			playShellGame(vm, spot);
		}
		break;
	}
}

void Scene304::playShellGame(NextBigThingEngine &vm, byte spot) {
	byte *flags = vm._state.flags;
	openSarcophagus(vm, spot - kFirstSarcophagusSpot);
	if (spot == flags[kMummyPlace304]) {
		// In the end Dan says how it goes.
		flags[kOpenedSarcophagus304] = 1;
		updateRoom(vm);
		vm.say(2, 2);
		vm.wait(160);
		vm.say(2, 3);
		vm.showGoal(22, TextStore::textId(vm._room.id, 2, 10));
		vm.say(2, 20);
		vm.resumeMusic(kTempleMusic, kMusicVolume, 0.5f, 3000);
		vm.say(2, 18 + flags[kMummySteps304]);
		return;
	}
	byte &count = flags[kWrongSarcophagi304];
	if (count && count % 5 == 0)
		vm.say(2, count % 10 ? 0 : 1);
	count = count < 255 ? count + 1 : 1;
	vm.playEffect(vm._ownEffects[0], 66, (flags[kMummyPlace304] - 3) / 10.0f, 0.8f);
	showMummy(vm);
	vm.wait(2000);
	vm.playMusic(5, 60, 0.7f);
	vm.wait(2000);
	vm.playTheme(61, 0.7f, 0, 0, kShellGameMusic);
	vm.playEffect(65, 0.5f, 0.8f * kQuiet);
}

void Scene304::mummyAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			if (!flags[kSeenMummy304]) {
				vm.say(4, 0);
				vm.wait(160);
				flags[kSeenMummy304] = 1;
				vm.say(4, 1);
			} else if (flags[kSeenMummy304] < 3) {
				vm.say(4, 1 + flags[kSeenMummy304]++);
			} else {
				const uint line = vm._random.getRandomNumber(2);
				vm.say(4, line ? 1 + line : 0);
			}
		} else {
			vm.say(5, vm._random.getRandomBit());
		}
		break;
	case kTopHat:
		vm.say(6, 0);
		break;
	case kBeetle:
		vm.say(7, 0);
		break;
	case kRemoteControl:
		vm.say(8, 0);
		break;
	case kTempleBat:
		vm.say(9, 0);
		break;
	case kStaff:
		vm.say(10, 0);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
