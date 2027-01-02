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
	kPortraitChunk = 6, kFitzArmchairChunk, kFitzChunk, kCartChunk, kSpeechChunk, kArmchairChunk, kSitDownChunk, kCookChunk,
	kFlamesChunk, kSafeChunk, kTurnDialChunk, kPrepareSafeChunk, kUsePipeChunk, kInHandsChunk, kTakeSpeechChunk
};
enum { kFitzSpot = 3, kPipeSpot, kSafeSpot, kCartSpot, kPortraitSpot, kTurnerSpot, kFireplaceSpot, kShelfSpot };
// These parts of the room belong to one of the hotspots, or to nobody.
enum { kMovedSafePart = 11, kSafePart, kPortraitPart, kSleepingPart, kFitzPart };
enum { kPipeInUse, kTimesLeft };
enum { kFitzActor, kCookActor };
enum { kFitzRests, kFitzSleeps = 7, kFitzTurns, kFitzTalks };
enum { kFitzSpeaker = 5, kCookSpeaker = 17 };
// The cart has been taken after some tries.
enum { kCartTaken = 10 };

class Scene401 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point position, byte zone) const override;
	bool isCovered(byte cover, Common::Point, byte zone) const override { return cover != 4 || zone > 2; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void nameFitz(NextBigThingEngine &vm);
	static void callCook(NextBigThingEngine &vm);
	static void leaveArmchair(NextBigThingEngine &vm);
	static void setFitz(NextBigThingEngine &vm, byte state);
	static void fitzAction(NextBigThingEngine &vm, Verb verb);
	static void useWithFitz(NextBigThingEngine &vm, byte item);
	static void shiftPlayer(NextBigThingEngine &vm);
	static bool saysMore(NextBigThingEngine &vm, Flag flag);
	static void pipeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void drugFitz(NextBigThingEngine &vm);
	static void cartAction(NextBigThingEngine &vm, Verb verb);
	static void safeAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void lookAtSafe(NextBigThingEngine &vm);
	static void useSafe(NextBigThingEngine &vm, byte item);
	static void tryCombinations(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 1239, 651, 5, 2, 1166, 705, 5}, {2, 37, 817, 2, 2, 273, 814, 3}, {5, 692, 718, 3, 0, 692, 718, 3}
};

static const Exit kExits[] = {{1, kBalcony, 1}, {2, kLounge, 2}};

static const Scene401 kDiningRoomScene;

const Room kScene401 = {
	kDiningRoom, 1, {170, 0, 1570, 0}, {5, 4}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kDiningRoomScene
};

void Scene401::init(NextBigThingEngine &vm) const {
	// FitzRandolph rests, smokes his pipe (1, 3, 4) or reads the speech (2, 5, 6), and in the end he sleeps. In the last two
	// states he turns to call the cook.
	static const AnimationState fitzStates[] = {
		{0, 0, kFitzRests}, {1, 11, 3}, {30, 43, 5}, {12, 22, 4}, {24, 28, kFitzRests}, {44, 53, 6}, {43, 30, kFitzRests},
		{120, 120, kFitzSleeps}, {62, 95, kFitzTalks}, {97, 97, kFitzTalks}
	};
	// The cook is away, comes, listens and goes.
	static const AnimationState cookStates[] = {{0, 0, 0}, {65, 99, 2}, {99, 99, 2}, {126, 148, 0}};
	vm._actors[kFitzActor].setStates(fitzStates);
	vm._actors[kCookActor].setStates(cookStates);
	vm._map.change(RoomMap::kZone, 1, 0);
	vm._map.change(RoomMap::kZone, 5, 0);
	vm._map.change(RoomMap::kZone, 6, 0);
	setFitz(vm, vm._state.flags[kTookSpeech401] ? (uint)kFitzSleeps : vm._random.getRandomNumber(6));
	nameFitz(vm);
}

void Scene401::updateRoom(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool sleeps = flags[kTookSpeech401], moved = flags[kUsedDessertCartWithSafe401];
	// On the cart the safe is in front of the portrait.
	vm._map.change(RoomMap::kHotspot, kMovedSafePart, moved ? kSafeSpot : 0);
	vm._map.change(RoomMap::kHotspot, kSafePart, moved ? 0 : kSafeSpot);
	vm._map.change(RoomMap::kHotspot, kPortraitPart, moved ? kSafeSpot : kPortraitSpot);
	vm._map.change(RoomMap::kHotspot, kSleepingPart, sleeps ? kFitzSpot : 0);
	vm._map.change(RoomMap::kHotspot, kFitzPart, sleeps ? 0 : kFitzSpot);
	// The pipe is on the cart only while FitzRandolph rests.
	const byte cart = flags[kUsedCart401] == kCartTaken ? 0 : kCartSpot;
	vm._map.change(RoomMap::kHotspot, kCartSpot, cart);
	vm._map.change(RoomMap::kHotspot, kPipeSpot, vm._actors[kFitzActor].state() == kFitzRests ? (byte)kPipeSpot : cart);
	if (sleeps) {
		vm._room.hotspots[kFitzSpot].itemApproaches.erase(kSyringe);
		vm._room.hotspots[kFitzSpot].itemApproaches.erase(kDarts);
	}
	vm._room.hotspots[kPortraitSpot].nameVariant = flags[kAsked401_94_10];
	vm._room.hotspots[kTurnerSpot].nameVariant = flags[kSeenTurner401];
}

void Scene401::nameFitz(NextBigThingEngine &vm) {
	// Liz calls him in more and more ways. After she has seen the parakeet or the photograph the new name comes at once.
	const byte *flags = vm._state.flags;
	byte &name = vm._room.hotspots[kFitzSpot].nameVariant;
	if (flags[kTookSpeech401])
		name = 5 + (flags[kBadGuyLines401] < 2 ? flags[kBadGuyLines401] : vm._random.getRandomBit());
	else if (flags[kVisitedRoom405] && !flags[kSeenBadGuy401])
		name = 3;
	else if (flags[kSeenPhotograph406] && !flags[kRecognizedBadGuy401])
		name = 4;
	else
		name = vm._random.getRandomNumber(!flags[kVisitedRoom405] ? 2 : !flags[kSeenPhotograph406] ? 3 : 4);
}

void Scene401::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	if (way != 4 && way != 5) {
		vm.comeIn(way, atOnce);
		return;
	}
	// After the talk Liz is still in the armchair.
	vm.placePlayer(vm._room.hotspots[kFitzSpot].walkPoint, vm._room.hotspots[kFitzSpot].facing);
	if (way == 4) {
		callCook(vm);
	} else {
		setFitz(vm, kFitzRests);
		leaveArmchair(vm);
	}
}

void Scene401::callCook(NextBigThingEngine &vm) {
	vm.hold(kSitDownChunk, 19);
	vm.playTheme(13, 0.5f, 3000, kAnywhere);
	setFitz(vm, kFitzTurns);
	vm.waitForActor(kFitzActor, kFitzTalks);
	vm.say(97, 10);
	vm.playEffect(34, 0.25f);
	vm._actors[kCookActor].set(1);
	vm.waitForActor(kCookActor, 2);
	vm.say(96, 11);
	vm.say(97, 11);
	vm.sayInterrupted(96, 12, 600);
	vm.say(97, 12);
	vm.say(96, 13);
	vm.playEffect(35, 0.25f);
	vm._actors[kCookActor].set(3);
	vm.waitForActor(kCookActor, 0);
	leaveArmchair(vm);
	vm.walkInView(Common::Point(505, 755), 0xff, false);
	vm._state.flags[kVisitedRoom401_2] = 1;
	vm._musics[kThemeMusic].fadeOut(6000);
	vm.enter(kLounge, 4);
}

void Scene401::leaveArmchair(NextBigThingEngine &vm) {
	vm.animate(kSitDownChunk, 18, 18);
	vm.playEffect(20, 0.41f);
	vm.animate(kSitDownChunk, 17, 14);
	vm.playStep(0.41f);
	vm.animate(kSitDownChunk, 13, 6);
	vm.playStep(0.38f);
	vm.animate(kSitDownChunk, 5, 3);
	vm.playStep(0.36f);
	vm.animate(kSitDownChunk, 2, 0);
}

void Scene401::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const Actor &fitz = vm._actors[kFitzActor], &cook = vm._actors[kCookActor];
	const uint frame = fitz.frame();
	const bool atSafe = vm._animation == kPrepareSafeChunk;
	vm.drawActor(2);

	// The safe goes on the cart, then it gets the strap.
	uint safe = flags[kUsedStrapWithSafe401] ? 62 : flags[kUsedDessertCartWithSafe401] ? 61 : 0;
	if (!safe && atSafe && vm._frame > 7)
		safe = MIN<uint>(vm._frame, vm._frame < 25 ? 16 : 61);
	vm.drawAnimation(kSafeChunk, safe);
	vm.drawAnimation(kArmchairChunk, vm._animation == kSitDownChunk ? vm._frame : 0);
	// In her hands there is the parachute, that stays on the safe, or the strap.
	if (flags[kUsedParachuteWithSafe401] == 1)
		vm.drawAnimation(kInHandsChunk, 94);
	else if (atSafe && vm._frame > 71 && (vm._frame < 95 || (vm._frame > 103 && vm._frame < 118)))
		vm.drawAnimation(kInHandsChunk, vm._frame);
	if (cook.state())
		vm.drawAnimation(kCookChunk, cook.frame() + (vm._speaking && vm._speaker == kCookSpeaker ? vm.mouthFrame() : 0));
	vm.drawActor(1);

	// His armchair turns with him.
	const bool turned = fitz.state() >= kFitzTurns;
	vm.drawAnimation(kFitzArmchairChunk, turned ? CLIP<uint>(frame, 70, 85) : flags[kTookSpeech401] ? 120 : 54);
	if (flags[kUsedCart401] != kCartTaken)
		vm.drawAnimation(kCartChunk, 0);
	// The speech is on the cart, or in his hand.
	if (!flags[kTookSpeech401] || vm._animation == kTakeSpeechChunk)
		vm.drawAnimation(kSpeechChunk, frame > 39 && frame < 54 ? frame : 39);
	vm.drawAnimation(kFlamesChunk, vm._time / NextBigThingEngine::kFrameTime % 37);
	vm.drawActor(0);
	if (fitz.state() == kFitzSleeps)
		vm.drawAnimation(kFitzChunk, flags[kUsedCart401] == kCartTaken ? 121 : 120);
	else
		vm.drawAnimation(kFitzChunk,
			frame + (fitz.state() == kFitzTalks ? vm.face(vm._speaking && vm._speaker == kFitzSpeaker) : 0));
}

uint Scene401::isBehind(const NextBigThingEngine &, Common::Point position, byte) const {
	return position.y > 1000 ? 0 : position.y >= 718 ? 1 : 2;
}

void Scene401::setFitz(NextBigThingEngine &vm, byte state) {
	vm._actors[kFitzActor].set(state);
	if (state == kFitzRests)
		vm._actors[kFitzActor].pause(120 + vm._random.getRandomNumber(299));
	// How many times he does the same again, when he smokes or reads.
	vm._sceneValues[kTimesLeft] = 2 + vm._random.getRandomNumber(9);
	updateRoom(vm);
}

void Scene401::advance(NextBigThingEngine &vm) const {
	// The noises of the pipe, of the papers and of the armchair.
	static const struct {
		byte state, frame, sample;
	} noises[] = {{2, 31, 20}, {2, 37, 23}, {4, 28, 22}, {6, 42, 24}, {6, 35, 21}, {kFitzTurns, 80, 22}};
	Actor &fitz = vm._actors[kFitzActor], &cook = vm._actors[kCookActor];
	const byte state = fitz.state();
	if (state == kFitzRests) {
		if (!fitz.isPaused() && !vm._sceneValues[kPipeInUse])
			setFitz(vm, 1 + vm._random.getRandomBit());
	} else if ((state == 3 || state == 5) && fitz.isAtEnd() && vm._sceneValues[kTimesLeft]) {
		--vm._sceneValues[kTimesLeft];
		fitz.set(state);
	} else {
		fitz.advance();
		if (fitz.state() != state)
			setFitz(vm, fitz.state());
	}
	for (const auto &noise : noises) {
		if (fitz.state() == noise.state && fitz.frame() == noise.frame)
			vm.playEffect(noise.sample, 0.45f);
	}
	cook.advance();
	if (cook.state() == 1 && cook.frame() == 98)
		vm.playEffect(36, 0.25f, 0.7f);
}

void Scene401::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kFitzSpot:
		if (item)
			useWithFitz(vm, item);
		else
			fitzAction(vm, verb);
		break;
	case kPipeSpot:
		pipeAction(vm, verb, item);
		break;
	case kSafeSpot:
		safeAction(vm, verb, item);
		break;
	case kCartSpot:
		cartAction(vm, verb);
		break;
	case kPortraitSpot:
		if (item) {
			vm.say(30, vm._random.getRandomBit());
		} else if (verb == kLook) {
			// She sees it from near.
			if (!vm.loadPicture(vm._archive, kPortraitChunk, vm._closeup))
				vm.fail("Cannot load a picture");
			vm.say(28, flags[kAsked401_94_10] ? 1 + vm.nextLine(kSeenPortrait401, 2) : 0);
			vm._closeup.free();
		} else {
			vm.say(29, flags[kUsedPortrait401] < 3 ? flags[kUsedPortrait401]++ : MIN<uint>(2, vm._random.getRandomNumber(3)));
		}
		break;
	case kTurnerSpot:
		if (item) {
			vm.say(vm._random.getRandomBit() ? 30 : 33, 0);
		} else if (verb == kUse) {
			vm.say(32, vm._random.getRandomBit());
		} else {
			vm.say(31, flags[kSeenTurner401] ? 1 + vm._random.getRandomBit() : 0);
			flags[kSeenTurner401] = 1;
			updateRoom(vm);
		}
		break;
	case kFireplaceSpot:
		if (item) {
			vm.say(36, vm._random.getRandomBit());
		} else if (verb == kLook) {
			vm.say(34, vm._random.getRandomBit());
		} else if (!flags[kUsedFireplace401]) {
			flags[kUsedFireplace401] = 1;
			vm.say(35, 0);
			vm.say(35, 1);
		} else {
			vm.say(35, flags[kUsedFireplace401] == 1 ? 2 : vm._random.getRandomBit() * 2);
			flags[kUsedFireplace401] = 2;
		}
		break;
	case kShelfSpot:
		if (item) {
			vm.say(39, 0);
		} else if (verb == kUse) {
			vm.say(38, vm._random.getRandomBit());
		} else {
			// The title of a book.
			if (flags[kSeenShelf401] < 2) {
				++flags[kSeenShelf401];
				vm.say(37, 0);
			}
			vm.say(37, 1 + vm._random.getRandomNumber(8));
		}
		break;
	default:
		break;
	}
}

void Scene401::fitzAction(NextBigThingEngine &vm, Verb verb) {
	byte *flags = vm._state.flags;
	const bool sleeps = flags[kTookSpeech401];
	if (verb == kLook) {
		if (sleeps) {
			static const byte lines[] = {2, 3, 5};
			const byte line = lines[vm.nextLine(kBadGuyLines401, ARRAYSIZE(lines))];
			vm.say(3, line);
			if (line == 3) {
				// She thanks herself.
				shiftPlayer(vm);
				vm.say(3, 4);
			}
		} else {
			const byte name = vm._room.hotspots[kFitzSpot].nameVariant;
			vm.say(3, vm._random.getRandomBit());
			if (name == 3)
				flags[kSeenBadGuy401] = 1;
			else if (name == 4)
				flags[kRecognizedBadGuy401] = 1;
		}
		nameFitz(vm);
	} else if (sleeps) {
		byte &talks = flags[kTalkedToBadGuy401];
		const uint line = talks < 3 ? talks++ : (1 + vm._random.getRandomNumber(4)) / 2;
		if (line) {
			vm.say(4, 1 + line);
		} else {
			vm.say(4, 0);
			vm.wait(1500);
			vm.say(4, 1);
		}
	} else {
		vm.walkToSpot(kFitzSpot);
		vm.animate(kSitDownChunk, 1, 12);
		vm.playEffect(21, 0.41f);
		vm.animate(kSitDownChunk, 13, 14);
		vm.playStep(0.41f);
		vm.animate(kSitDownChunk, 15, 16);
		vm.playStep(0.41f);
		vm.animate(kSitDownChunk, 17, 19);
		vm.enter(kArmchair, 0);
	}
}

void Scene401::useWithFitz(NextBigThingEngine &vm, byte item) {
	byte *flags = vm._state.flags;
	const bool sleeps = flags[kTookSpeech401];
	switch (item) {
	case kGlove:
		vm.say(5, sleeps);
		break;
	case kSyringe:
	case kDarts: {
		// She thinks aloud, and the second thing makes her go on.
		const bool syringe = item == kSyringe;
		const bool other = flags[syringe ? kUsedDartsWithBadGuy401 : kUsedSyringeWithBadGuy401];
		byte &used = flags[syringe ? kUsedSyringeWithBadGuy401 : kUsedDartsWithBadGuy401];
		if (used) {
			vm.say(6, 15);
			break;
		}
		used = 1;
		for (uint i = 0; i < (other ? 3u : 4u); ++i) {
			vm.say(6, (other ? 10 : 0) + i);
			shiftPlayer(vm);
		}
		break;
	}
	case kStrap:
		vm.say(sleeps ? 7 : 5, 0);
		break;
	case kPistol:
		vm.say(sleeps ? 8 : 6, 0);
		break;
	case kSkiPole:
		vm.say(10, sleeps);
		break;
	case kPenKnife:
		if (!sleeps)
			vm.say(11, 0);
		vm.say(11, 1);
		break;
	case kSpeech:
		vm.say(12, 0);
		break;
	default:
		break;
	}
}

void Scene401::shiftPlayer(NextBigThingEngine &vm) {
	// She moves her weight to a foot, or back to the middle.
	if (vm._idleFrame)
		vm.restPlayer();
	else
		vm.leanPlayer(vm._random.getRandomBit());
}

bool Scene401::saysMore(NextBigThingEngine &vm, Flag flag) {
	// The first time and then once in a while there is something more to say.
	byte &tries = vm._state.flags[flag];
	tries = tries < 8 ? tries + 1 : 4;
	return tries == 1 || tries == 5;
}

void Scene401::pipeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	const byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(13, 0);
		} else {
			vm.say(14, 0);
			if (saysMore(vm, kUsedPipe401))
				vm.say(14, 1);
		}
		break;
	case kDarts:
		vm.say(15, 0);
		break;
	case kPistol:
		vm.say(16, flags[kLoadedPistol400]);
		break;
	case kSyringe:
		// Meanwhile FitzRandolph leaves it where it is.
		vm._sceneValues[kPipeInUse] = 1;
		if (flags[kFilledSyringe400])
			drugFitz(vm);
		else
			vm.say(17, 0);
		vm._sceneValues[kPipeInUse] = 0;
		break;
	default:
		break;
	}
}

void Scene401::drugFitz(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags;
	vm._held = 0;
	vm.walkToSpot(kCartSpot);
	// If FitzRandolph has just taken the pipe, he has to put it back first.
	vm.waitForActor(kFitzActor, kFitzRests);
	vm.animate(kUsePipeChunk, 2, 6);
	vm.playStep(0.29f);
	vm.animate(kUsePipeChunk, 7, 11);
	vm.playStep(0.32f);
	vm.animate(kUsePipeChunk, 12, 20);
	vm.playStep(0.32f);
	vm.animate(kUsePipeChunk, 21, 29);
	vm.playMovie("VD04");
	flags[kFilledSyringe400] = 2;
	flags[kTookSpeech401] = 1;
	setFitz(vm, kFitzSleeps);
	vm.showGoal(15, TextStore::textId(vm._room.id, 17, 10));
	vm.animate(kTakeSpeechChunk, 1, 9);
	vm.take(kSpeech, 17, 20);
}

void Scene401::cartAction(NextBigThingEngine &vm, Verb verb) {
	if (verb == kLook) {
		for (uint i = 0; i < 3; ++i)
			vm.say(26, i);
	} else if (vm._state.flags[kTookSpeech401]) {
		vm.walkToSpot(kCartSpot);
		vm.animate(kUsePipeChunk, 32, 39);
		vm._state.flags[kUsedCart401] = kCartTaken;
		updateRoom(vm);
		vm.addItem(kDessertCart);
		vm.showItem(kDessertCart, 27, 3, -1, -1, vm._room.id);
	} else if (saysMore(vm, kUsedCart401)) {
		vm.say(27, 0);
		vm.say(27, 1);
	} else {
		vm.say(27, 2);
	}
}

void Scene401::safeAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kPistol:
		vm.say(23, 0);
		break;
	case kPenKnife:
		vm.say(24, 0);
		break;
	default:
		if (!item && verb == kLook)
			lookAtSafe(vm);
		else
			useSafe(vm, item);
		break;
	}
}

void Scene401::lookAtSafe(NextBigThingEngine &vm) {
	byte *flags = vm._state.flags, &seen = flags[kSeenSafe401];
	if (!flags[kUsedDessertCartWithSafe401]) {
		vm.say(18, flags[kTookSpeech401] ? vm._random.getRandomBit() : vm.nextLine(kSeenSafe401, 2));
		return;
	}
	// The cart, the strap and the parachute have a line each. It comes at once, and later most of the times.
	const uint line = flags[kUsedParachuteWithSafe401] == 1 ? 4 : flags[kUsedStrapWithSafe401] ? 3 : 2;
	const bool fresh = seen < 3 + line;
	seen = 3 + line;
	vm.say(18, fresh || vm._random.getRandomNumber(99) < 75 ? line : 1);
}

void Scene401::useSafe(NextBigThingEngine &vm, byte item) {
	byte *flags = vm._state.flags;
	const bool tied = flags[kUsedStrapWithSafe401];
	if (!flags[kTookSpeech401]) {
		vm.say(19, 0);
		if (!flags[kPostponedSafe401]) {
			flags[kPostponedSafe401] = 1;
			vm.say(19, 1);
		}
		return;
	}
	switch (item) {
	case kDessertCart:
		vm.say(20, 0);
		vm.walkTo(318, 749, 1);
		vm.animate(kPrepareSafeChunk, 2, 15);
		vm.playEffect(29, 0.19f);
		vm.animate(kPrepareSafeChunk, 16, 22);
		vm.playStep(0.15f);
		vm.animate(kPrepareSafeChunk, 23, 33);
		vm.playEffect(30, 0.14f);
		vm.animate(kPrepareSafeChunk, 34, 39);
		vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, 20, 1)));
		vm.animate(kPrepareSafeChunk, 40, 41);
		vm.playStep(0.16f);
		vm.animate(kPrepareSafeChunk, 42, 48);
		vm.playStep(0.16f);
		vm.animate(kPrepareSafeChunk, 49, 52);
		vm.playEffect(31, 0.17f);
		vm.animate(kPrepareSafeChunk, 53, 65);
		vm.playStep(0.16f);
		vm.animate(kPrepareSafeChunk, 66, 66);
		vm.removeItem(kDessertCart);
		flags[kUsedDessertCartWithSafe401] = 1;
		updateRoom(vm);
		vm.finishSpeech();
		break;
	case kStrap:
		if (!flags[kUsedDessertCartWithSafe401]) {
			vm.say(21, 0);
			break;
		}
		vm.say(21, 1);
		vm.walkTo(318, 749, 1);
		vm.animate(kPrepareSafeChunk, 101, 117);
		vm.playMovie("VD06");
		flags[kUsedStrapWithSafe401] = 1;
		vm.animate(kPrepareSafeChunk, 123, 125);
		vm.playEffect(32, 0.18f);
		vm.animate(kPrepareSafeChunk, 126, 134);
		vm.say(21, 2);
		vm.removeItem(kStrap);
		break;
	case kParachute:
		if (!tied) {
			// Later she will remember it.
			flags[kUsedParachuteWithSafe401] = 2;
			vm.say(22, 0);
			break;
		}
		if (flags[kUsedParachuteWithSafe401] == 2)
			vm.say(22, 1);
		vm.say(22, 2);
		vm.walkTo(318, 749, 1);
		vm.animate(kPrepareSafeChunk, 69, 79);
		vm.playEffect(33, 0.17f);
		vm.animate(kPrepareSafeChunk, 80, 85);
		vm.playEffect(32, 0.17f);
		vm.animate(kPrepareSafeChunk, 86, 94);
		flags[kUsedParachuteWithSafe401] = 1;
		vm.animate(kPrepareSafeChunk, 95, 98);
		vm.say(22, 3);
		vm.removeItem(kParachute);
		break;
	default:
		if (!flags[kUsedDessertCartWithSafe401]) {
			tryCombinations(vm);
		} else if (!tied) {
			vm.say(19, 3);
			vm.say(19, 4);
		} else if (flags[kUsedParachuteWithSafe401] != 1) {
			vm.say(19, 6);
			vm.say(19, 7);
		} else if (!flags[kUsedSkiPoleWithCurtainRing402]) {
			vm.say(19, 8);
		} else {
			vm.say(19, 9);
			vm.walkTo(318, 749, 1);
			flags[kOpenedSafe401] = 1;
			vm.showGoal(14, TextStore::textId(vm._room.id, 19, 10));
			vm._musics[kZeppelinMusic].fadeOut(3200);
			vm.playMovie("VD07");
			vm.startChapter6();
		}
		break;
	}
}

void Scene401::tryCombinations(NextBigThingEngine &vm) {
	byte &tries = vm._state.flags[kTriedSafe401];
	if (!tries)
		vm.say(19, 2);
	vm.walkToSpot(kSafeSpot);
	vm.animate(kTurnDialChunk, 1, 3);
	vm.playStep(0.18f);
	vm.animate(kTurnDialChunk, 4, 10);
	vm.hold(kTurnDialChunk, 10);

	// The combinations are three times the same line, that has some marks in the place of the numbers.
	const Common::U32String mark("###");
	vm._dialogue.clear();
	for (uint i = 1; i < 4; ++i) {
		Common::U32String text = vm._texts.get(vm._room.id, 98, 10);
		for (uint place = text.find(mark); place != Common::U32String::npos; place = text.find(mark))
			text.replace(place, mark.size(), Common::U32String::format("%u", vm._random.getRandomNumber(19)));
		vm._texts.write(TextStore::textId(vm._room.id, 98, 10 + i), text);
		vm._dialogue.setOption(0, i, true, 0, 98, 10 + i, 0, 0, true, true);
	}
	vm._dialogue.setOption(0, 5, tries == 1, Dialogue::kEnd, 98, 20, 0, 0, true, true);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 98, 40, 0, 0, true, true);
	bool patient = false;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0)
			break;
		if (option < 4) {
			vm.turnDial(25, 0.6f, 0);
		} else if (option == 5) {
			// It takes so long that the screen goes dark.
			patient = true;
			vm.say(98, 21);
			vm.fadeLight(0, 0.05f);
			for (uint i = 0; i < 3; ++i) {
				if (i)
					vm.wait(9 * NextBigThingEngine::kFrameTime);
				vm.playEffect(25 + vm._random.getRandomNumber(3), 0.25f, 0.6f);
			}
			vm.waitForLight();
			vm.wait(1000);
			vm.turnDial(25, 0.6f, 0.1f);
			vm.wait(1000);
			vm.turnDial(25, 0.3f, 0.1f);
			vm.fadeLight(1, 0.1f);
		}
		if (!vm._dialogue.advance())
			break;
	}
	vm.animate(kTurnDialChunk, 9, 1);
	vm.playStep(0.18f);
	vm.animate(kTurnDialChunk, 0, 0);
	if (patient)
		vm.say(98, 30);
	tries = MIN(2, tries + 1);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
