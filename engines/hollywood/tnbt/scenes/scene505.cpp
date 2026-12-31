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
	kElevatorChunk = 4, kQueenieChunk, kTakeSewingKitChunk, kHammockChunk, kHammockShadowChunk, kDresserChunk, kShelfChunk,
	kPaintingsChunk, kPaintedCanvasChunk
};
enum {
	kElevatorSpot = 1, kQueenieSpot, kWindowSpot, kHaySpot, kCanvasSpot, kDresserSpot, kShelfSpot, kBearSpot, kBeginningSpot,
	kCharismaSpot, kWomanSpot, kBigThingSpot, kSharedSpot
};
// How much of the studio one sees while it comes out of the dark, and whether Queenie has to listen.
enum { kStudioAppears, kQueenieListens, kPaintingTurns };
enum { kQueenie };
enum {
	kQueenieLooks = 1, kQueenieTurns = 5, kQueenieRests, kQueenieStepsBack = 8, kQueeniePaints = 11, kQueenieTalks = 13,
	kQueeniePoses = 15, kQueenieIsProud, kQueenieRelaxes, kQueenieShowsPalette, kPaletteIsThere, kQueenieHidesPalette,
	kPaletteIsGone
};
// The four parts of the studio appear one after the other.
enum { kNextPart = 160, kWholeStudio = 3 * kNextPart + 255 };

// Queenie paints five things that Liz remembers. Each of them has its item, its lines, its place and frame in the studio, its
// movie, that has the painting without and then with the signature, and its music.
static const struct {
	byte item;
	Flag told, seen;
	byte row, firstLine, spot, frame, lookRow;
	const char *movie;
	byte music;
} memories[] = {
	{kDreamHipFlask, kGaveHipFlask505, kSeenCharisma505, 4, 3, kCharismaSpot, 2, 32, "VE08", 90},
	{kDreamNotebook, kUsedNotebookWithQueenie505, kSeenBeginning505, 5, 0, kBeginningSpot, 4, 30, "VE09", 93},
	{kTeddyBear, kUsedTeddyBearWithQueenie505, kSeenLizVsBear505, 6, 0, kBearSpot, 1, 28, "VE10", 91},
	{kHelmet, kUsedHelmetWithQueenie505, kSeenLiberatedWoman505, 7, 0, kWomanSpot, 3, 34, "VE11", 92},
	{kCactusButton, kUsedCactusButtonWithQueenie505, kSeenBigThing505, 8, 0, kBigThingSpot, 0, 36, "VE12", 94}
};

class Scene505 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isQueenieStill(vm); }
	void runDialogueEvent(NextBigThingEngine &vm, byte event) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point position, byte zone) const override;
	bool isCovered(byte, Common::Point, byte zone) const override { return zone == 3; }
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;
	uint musicChannel() const override { return kStudioMusic; }
	uint musicPiece(const NextBigThingEngine &vm) const override { return vm._state.flags[kSeenCanvas505] ? 2 : 0; }
	bool isInElevator(Common::Point place) const override { return place.y < 631; }

private:
	static void updateRoom(NextBigThingEngine &vm);
	static bool isQueenieStill(const NextBigThingEngine &vm);
	static void moveQueenie(NextBigThingEngine &vm, byte state);
	static void queenieAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void tellMemory(NextBigThingEngine &vm, uint number);
	static void finishPaintings(NextBigThingEngine &vm);
	static void lookAtPainting(NextBigThingEngine &vm, byte spot);
	static void canvasAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void findStudio(NextBigThingEngine &vm);
	static void sayToQueenie(NextBigThingEngine &vm, uint row, uint variant, byte state);
	static void talkToQueenie(NextBigThingEngine &vm);
	static void setUpQueenieDialogue(NextBigThingEngine &vm);
	static void queenieReply(NextBigThingEngine &vm, uint menu, uint option);
};

static const Entrance kEntrances[] = {{1, 901, 607, 5, 7, 795, 657, 5}};

static const Scene505 kQueeniesStudioScene;

const Room kScene505 = {
	kQueeniesStudio, 3, {37, 0, 1630, 0}, {13}, kEntrances, ARRAYSIZE(kEntrances), nullptr, 0, kQueeniesStudioScene
};

void Scene505::init(NextBigThingEngine &vm) const {
	// Queenie looks at her painting, steps back, or goes on with it. She turns to talk with Liz.
	static const AnimationState queenieStates[] = {
		{0, 0, 0}, {0, 0, 1}, {11, 15, 6}, {18, 25, 8}, {1, 4, 11}, {46, 58, 13}, {16, 16, 7}, {15, 11, 1}, {26, 26, 9},
		{25, 18, 1}, {28, 44, 1}, {5, 8, 12}, {4, 1, 1}, {59, 59, 13}, {58, 46, 1}, {78, 81, 16}, {82, 82, 16}, {81, 78, 13},
		{101, 103, 19}, {103, 103, 19}, {107, 101, 21}, {101, 101, 21}
	};
	vm.setUpElevator();
	vm._actors[kQueenie].setStates(queenieStates);
	if (vm._state.flags[kSeenCanvas505]) {
		vm._sceneValues[kStudioAppears] = kWholeStudio;
		moveQueenie(vm, 1 + vm._random.getRandomNumber(3));
	}
	vm._map.change(RoomMap::kZone, 3, 0);
	updateRoom(vm);
}

void Scene505::updateRoom(NextBigThingEngine &vm) {
	// At first there is only a canvas in the dark.
	const byte *flags = vm._state.flags;
	const bool seen = flags[kSeenCanvas505];
	static const byte things[] = {kQueenieSpot, kWindowSpot, kHaySpot, kDresserSpot, kShelfSpot};
	for (byte thing : things)
		vm._map.change(RoomMap::kHotspot, thing, seen ? thing : 0);
	vm._map.change(RoomMap::kHotspot, kSharedSpot, seen ? kQueenieSpot : kCanvasSpot);
	for (const auto &memory : memories)
		vm._map.change(RoomMap::kHotspot, memory.spot, flags[memory.told] ? memory.spot : 0);
}

void Scene505::enter(NextBigThingEngine &vm, uint, bool atOnce) const {
	// While nobody was looking Queenie has begun another painting.
	byte &visits = vm._state.flags[kVisitedRoom505];
	if (!visits)
		visits = 1;
	else if (vm._state.flags[kPaintings505] == ARRAYSIZE(memories))
		visits = 2;
	vm.comeFromElevator(atOnce);
}

void Scene505::draw(NextBigThingEngine &vm) const {
	const byte *flags = vm._state.flags;
	const auto visible = [&](uint part) { return CLIP<int>(vm._sceneValues[kStudioAppears] - part * kNextPart, 0, 255); };
	vm.drawAnimation(kHammockShadowChunk, 0, visible(0));
	vm.drawAnimation(kShelfChunk, 0, visible(2));
	for (const auto &memory : memories) {
		if (flags[memory.told])
			vm.drawAnimation(kPaintingsChunk, memory.frame);
	}
	if (flags[kVisitedRoom505] == 2)
		vm.drawAnimation(kPaintedCanvasChunk, 0);
	vm.drawActor(2);
	vm.drawAnimation(kElevatorChunk, vm._actors[kElevator].frame());
	vm.drawAnimation(kDresserChunk, 0, visible(1));
	vm.drawActor(1);
	vm.drawAnimation(kQueenieChunk,
		vm._actors[kQueenie].frame() + (isQueenieStill(vm) ? vm.face(vm._speaking && !vm.isPlayerTalking()) : 0),
		visible(3));
	vm.drawActor(0);
	vm.drawAnimation(kHammockChunk, 0, visible(0));
}

uint Scene505::isBehind(const NextBigThingEngine &, Common::Point position, byte) const {
	return position.y < 631 ? 2 : position.y < 912 ? 1 : 0;
}

bool Scene505::isQueenieStill(const NextBigThingEngine &vm) {
	return vm._actors[kQueenie].state() == kQueenieTalks || vm._actors[kQueenie].state() == kQueenieIsProud;
}

void Scene505::moveQueenie(NextBigThingEngine &vm, byte state) {
	vm._actors[kQueenie].set(state);
	if (state == kQueenieLooks || state == kQueenieRests || state == kQueenieStepsBack)
		vm._actors[kQueenie].pause(50 + vm._random.getRandomNumber(99));
	else if (state == kQueeniePaints)
		vm._sceneValues[kPaintingTurns] = 2 + vm._random.getRandomNumber(9);
}

void Scene505::advance(NextBigThingEngine &vm) const {
	static const struct {
		byte state, frame, sample;
		float side;
	} steps[] = {
		{kQueenieTurns, 53, 87, 0.2f}, {kQueenieTurns, 58, 88, 0.21f}, {kQueenieTalks + 1, 50, 87, 0.2f},
		{kQueenieTalks + 1, 46, 88, 0.21f}
	};
	Actor &queenie = vm._actors[kQueenie];
	const byte state = queenie.state();
	const bool listens = vm._sceneValues[kQueenieListens];
	vm.advanceElevator();
	switch (state) {
	case kQueenieLooks:
		if (listens) {
			moveQueenie(vm, kQueenieTurns);
		} else if (!queenie.isPaused()) {
			static const byte gestures[] = {2, 3, 4, 10};
			moveQueenie(vm, gestures[vm._random.getRandomNumber(3)]);
		}
		break;
	case kQueenieRests:
	case kQueenieStepsBack:
		if (listens || !queenie.isPaused())
			moveQueenie(vm, state + 1);
		break;
	case kQueeniePaints:
		if (queenie.isAtEnd() && !listens && vm._sceneValues[kPaintingTurns]) {
			--vm._sceneValues[kPaintingTurns];
			queenie.setFrame(5);
		} else {
			queenie.advance();
		}
		break;
	case kQueenieTalks:
		if (!listens)
			moveQueenie(vm, state + 1);
		break;
	default:
		queenie.advance();
		if (queenie.state() != state)
			moveQueenie(vm, queenie.state());
		break;
	}
	for (const auto &step : steps) {
		if (queenie.state() == step.state && queenie.frame() == step.frame)
			vm.playEffect(step.sample, step.side, 0.8f);
	}
}

void Scene505::runDialogueEvent(NextBigThingEngine &vm, byte) const {
	moveQueenie(vm, kQueeniePoses);
}

void Scene505::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kElevatorSpot:
		vm.takeElevator();
		break;
	case kQueenieSpot:
		queenieAction(vm, verb, item);
		break;
	case kWindowSpot:
		if (item)
			vm.say(16, 0);
		else if (verb == kLook)
			vm.say(14, vm.nextLine(kSeenWindow505, 4));
		else
			vm.say(15, vm.nextLine(kUsedWindow505, 2));
		break;
	case kHaySpot:
		if (verb == kLook) {
			vm.say(17, vm.nextLine(kSeenHay505, 2));
		} else if (flags[kTookSewingKit505]) {
			vm.say(18, 2 + vm.nextLine(kUsedHay505, 3));
		} else {
			vm.say(18, 0);
			vm.walkToSpot(kHaySpot);
			vm.animate(kTakeSewingKitChunk, 1, 5);
			vm.playStep(0.28f);
			vm.animate(kTakeSewingKitChunk, 6, 9);
			vm.playEffect(86, 0.28f, 0.8f);
			vm.animate(kTakeSewingKitChunk, 10, 20);
			vm.addItem(kSewingKit);
			vm.showItem(kSewingKit, 18, 1, -1, -1, vm._room.id);
			flags[kTookSewingKit505] = 1;
		}
		break;
	case kCanvasSpot:
		canvasAction(vm, verb, item);
		break;
	case kDresserSpot:
		if (!item) {
			if (verb == kLook)
				vm.say(23, vm.nextLine(kSeenDresser505, 3));
			else
				vm.say(24, vm.nextLine(kUsedDresser505, 2));
			break;
		}
		if (!flags[kUsedItemWithDresser505] || vm._random.getRandomNumber(99) < 75)
			vm.say(25, 0);
		else
			vm.speak(TextStore::textId(0, 3, 0));
		flags[kUsedItemWithDresser505] = 1;
		break;
	case kShelfSpot:
		if (verb == kLook)
			vm.say(26, vm.nextLine(kSeenShelf505, 2));
		else
			vm.say(27, vm.nextLine(kUsedShelf505, 2));
		break;
	default:
		if (verb == kLook)
			lookAtPainting(vm, spot);
		else if (flags[kUsedPaintings505] < 4 || vm._random.getRandomNumber(99) < 80)
			vm.say(29, vm.nextLine(kUsedPaintings505, 4));
		else
			vm.speak(TextStore::textId(0, 7, 0));
		break;
	}
}

void Scene505::queenieAction(NextBigThingEngine &vm, Verb verb, byte item) {
	for (uint i = 0; i < ARRAYSIZE(memories); ++i) {
		if (item == memories[i].item) {
			tellMemory(vm, i);
			return;
		}
	}
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(2, vm.nextLine(kSeenQueenie505, 4));
		else
			talkToQueenie(vm);
		break;
	case kPaint:
		if (vm._state.flags[kPaintings505] < ARRAYSIZE(memories)) {
			vm.say(10, 0);
			break;
		}
		vm.walkToSpot(kQueenieSpot);
		vm._sceneValues[kQueenieListens] = 1;
		vm.say(4, 1);
		vm.say(10, 1);
		vm.waitForActor(kQueenie, kQueenieTalks);
		vm.say(10, 2);
		vm.say(10, 3);
		vm.removeItem(kPaint);
		vm._state.flags[kUsedPaintWithQueenie505] = 1;
		vm.enter(kBathroom, 2, vm._atOnce);
		break;
	case kSewingKit:
		vm.say(11, 0);
		break;
	case kDanceCard:
		vm.say(13, 0);
		break;
	default:
		vm.say(12, 0);
		break;
	}
}

void Scene505::tellMemory(NextBigThingEngine &vm, uint number) {
	const auto &memory = memories[number];
	byte *flags = vm._state.flags;
	Music &music = vm._musics[kStudioMusic];
	if (flags[memory.told]) {
		vm.speak(TextStore::textId(0, 3, 1));
		return;
	}
	++flags[kPaintings505];
	vm._quiet = true;
	vm._held = 0;
	vm.say(4, 0);
	vm.walkToSpot(kQueenieSpot);
	vm._sceneValues[kQueenieListens] = 1;
	vm.say(4, 1);
	if (memory.item == kDreamHipFlask)
		vm.say(4, 2);
	vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, memory.row, memory.firstLine)));
	if (music.isPlaying())
		music.fadeTo(0, 3000);
	// Her voice goes away with the light.
	vm.fadeLight(0, 0.02f);
	while (vm.running() && vm._light > 0) {
		vm.poll(false);
		vm.tick();
		vm._audio.setSpeechVolume(vm._light);
	}
	vm.finishSpeech(UINT_MAX);
	vm.wait(1500);
	vm._light = vm._lightWanted = 1;
	vm.playMusic(kJungleMusic, memory.music, 1);
	vm.playMovie(memory.movie, true, 1, 120);
	// The first memory has more lines before the painting.
	const uint line = memory.firstLine ? 10 : 1;
	vm.say(memory.row, line);
	vm.say(memory.row, line + 1);
	// Now the painting is with the other ones.
	flags[memory.told] = 1;
	vm._closeup.free();
	updateRoom(vm);
	if (music.isPlaying())
		music.fadeTo(kMusicVolume, 3000);
	if (flags[kPaintings505] < ARRAYSIZE(memories)) {
		vm.say(4, 12);
		vm._sceneValues[kQueenieListens] = 0;
		moveQueenie(vm, 1 + vm._random.getRandomNumber(3));
		vm.placePlayer(vm._room.hotspots[memory.spot].walkPoint, vm._room.hotspots[memory.spot].facing);
	} else {
		finishPaintings(vm);
	}
	vm._quiet = false;
}

void Scene505::finishPaintings(NextBigThingEngine &vm) {
	// All of them are there, but Queenie signs only with a color that she does not have.
	vm.showGoal(26, TextStore::textId(vm._room.id, 9, 0));
	moveQueenie(vm, kQueenieTalks);
	vm.say(9, 1);
	vm.say(9, 2);
	moveQueenie(vm, kQueenieShowsPalette);
	vm.waitForActor(kQueenie, kPaletteIsThere);
	vm.playMovie("VE13", false, 10);
	vm.say(9, 3);
	vm.say(9, 4);
	moveQueenie(vm, kQueenieHidesPalette);
	vm.waitForActor(kQueenie, kPaletteIsGone);
	moveQueenie(vm, kQueenieTalks);
	vm.say(9, 5);
	sayToQueenie(vm, 9, 6, kQueeniePoses);
	vm.say(9, 7);
	moveQueenie(vm, kQueenieRelaxes);
	vm._sceneValues[kQueenieListens] = 0;
}

void Scene505::lookAtPainting(NextBigThingEngine &vm, byte spot) {
	const bool isSigned = vm._state.flags[kUsedPaintWithQueenie505];
	for (const auto &memory : memories) {
		if (memory.spot != spot)
			continue;
		vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, memory.lookRow, vm.nextLine(memory.seen, 2))));
		vm.playMovie(memory.movie, true, isSigned ? 120 : 1, isSigned ? 240 : 120);
		vm.finishSpeech();
		vm._closeup.free();
	}
}

void Scene505::canvasAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &seen = flags[kSeenCanvas505];
	const bool painted = flags[kVisitedRoom505] == 2;
	if (item == kSewingKit) {
		vm.say(21, vm.nextLine(kUsedSewingKitWithCanvas505, 2));
	} else if (item) {
		vm.say(20, 1);
	} else if (verb != kLook) {
		byte &used = flags[kUsedCanvas505];
		if (!flags[kTalkedToQueenie505]) {
			vm.say(20, 1);
		} else if (!painted) {
			vm.say(20, vm.nextLine(kUsedCanvas505, 2));
		} else {
			vm.say(20, used < 3 || vm._random.getRandomNumber(99) < 75 ? 2 : 1);
			used = 3;
		}
	} else if (!seen) {
		findStudio(vm);
	} else if (!painted) {
		vm.say(19, seen < 4 ? seen++ : 1 + vm._random.getRandomNumber(2));
	} else if (!flags[kAsked505_92_22]) {
		vm.say(19, 4);
	} else {
		vm.say(19, seen < 5 ? 5 : 4 + vm._random.getRandomBit());
		seen = 5;
	}
}

void Scene505::findStudio(NextBigThingEngine &vm) {
	// Liz remembers her sister, and the studio comes out of the dark.
	int &visible = vm._sceneValues[kStudioAppears];
	vm.walkToSpot(kQueenieSpot);
	vm.say(19, 0);
	vm.playEffect(89, 0.5f, kQuiet);
	vm.playMusic(kStudioMusic, 2, kMusicVolume);
	vm.wait(500);
	moveQueenie(vm, 1 + vm._random.getRandomNumber(3));
	while (vm.running() && visible < kWholeStudio) {
		visible = MIN<int>(visible + 16, kWholeStudio);
		vm.wait(40);
	}
	vm._state.flags[kSeenCanvas505] = 1;
	updateRoom(vm);
	talkToQueenie(vm);
}

void Scene505::sayToQueenie(NextBigThingEngine &vm, uint row, uint variant, byte state) {
	// She changes her pose while Liz speaks.
	vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, row, variant)));
	moveQueenie(vm, state);
	vm.finishSpeech();
	vm.waitForActors();
}

void Scene505::talkToQueenie(NextBigThingEngine &vm) {
	vm._sceneValues[kQueenieListens] = 1;
	vm._inConversation = true;
	if (vm._state.flags[kTalkedToQueenie505]) {
		vm.say(90, 20);
		vm.say(91, 20);
	} else {
		vm._state.flags[kTalkedToQueenie505] = 1;
		for (uint i = 0; i < 8; ++i) {
			if (i == 3 || i == 5)
				sayToQueenie(vm, 90, i, i == 3 ? kQueeniePoses : kQueenieRelaxes);
			else
				vm.say(90, i);
			vm.say(91, i);
		}
		vm.showGoal(26, TextStore::textId(vm._room.id, 91, 10));
	}
	setUpQueenieDialogue(vm);
	while (vm.running()) {
		const uint menu = vm._dialogue.menu();
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 40);
			vm.say(93, 40);
			break;
		}
		queenieReply(vm, menu, option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
	vm._sceneValues[kQueenieListens] = 0;
}

void Scene505::setUpQueenieDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	const bool all = flags[kPaintings505] == ARRAYSIZE(memories), isSigned = flags[kUsedPaintWithQueenie505];
	vm._dialogue.clear();
	// One question at a time, and then again the second one.
	if (!flags[kAsked505_92_0])
		vm._dialogue.setOption(0, 0, true, 0, 92, 0, 93, 0);
	else if (flags[kAsked505_92_3] && !flags[kAsked505_92_10])
		vm._dialogue.setOption(0, 2, true, 0, 92, 10, 93, 10);
	else if (flags[kAsked505_92_10] && !flags[kAsked505_92_14])
		vm._dialogue.setOption(0, 3, true, 0, 92, 14, 93, 14);
	else
		vm._dialogue.setOption(0, 1, true, 0, 92, 3, 93, 3);

	// The opening, and then what she is painting now.
	const bool askedFirst = flags[isSigned ? kAsked505_92_23 : kAsked505_92_21];
	const bool askedNow = flags[kAsked505_92_22] > (isSigned ? 1 : 0);
	const bool first = !askedFirst || (askedNow && vm._random.getRandomBit());
	vm._dialogue.setOption(0, 4, !all, 1, 92, 20);
	vm._dialogue.setOption(0, 5, all && !isSigned && first, 0, 92, 21, 93, 21);
	vm._dialogue.setOption(0, 6, all && !first, 0, 92, 22, 93, 22);
	vm._dialogue.setOption(0, 7, isSigned && first, 0, 92, 23, 93, 23);
	vm._dialogue.setOption(0, 8, true, 2, 92, 30);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 40, 93, 40);

	vm._dialogue.setOption(1, 0, !all, 1, 94, 0, 95, flags[kPaintings505]);
	vm._dialogue.setOption(1, 1, true, 1, 94, 10, 95, 10);
	vm._dialogue.setOption(1, 2, flags[kAsked505_92_0], 1, 94, 12, 95, 12);
	vm._dialogue.setOption(1, 3, true, 1, 94, 14, 95, 14);
	vm._dialogue.setOption(1, 4, true, 0, 94, 15);

	// The family.
	const byte sitters = flags[kAsked505_94_22];
	vm._dialogue.setOption(2, 0, !flags[kAsked505_94_20], 2, 94, 20, 95, 20);
	vm._dialogue.setOption(2, 1, flags[kAsked505_94_20], 2, 94, 22, 95,
		22 + (sitters < 6 ? sitters : vm._random.getRandomNumber(5)));
	vm._dialogue.setOption(2, 2, true, 2, 94, 30, 95, 30, true, false, 2, 3);
	vm._dialogue.setOption(2, 3, true, 2, 94, 32, 95, 32);
	vm._dialogue.setOption(2, 4, true, 0, 94, 35);
}

void Scene505::queenieReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 0:
		vm.say(92, 1);
		vm.say(93, 1);
		vm.say(92, 2);
		vm.say(93, 2);
		flags[kAsked505_92_0] = 1;
		break;
	case 1:
		if (!flags[kAsked505_92_3]) {
			vm.say(92, 4);
			vm.say(93, 4);
			vm.say(92, 5);
			flags[kAsked505_92_3] = 1;
		}
		break;
	case 2:
		vm.say(92, 11);
		vm.say(93, 11);
		vm.say(92, 12);
		vm.say(93, 12);
		sayToQueenie(vm, 92, 13, kQueeniePoses);
		vm.say(93, 13);
		moveQueenie(vm, kQueenieRelaxes);
		flags[kAsked505_92_10] = 1;
		break;
	case 3:
		flags[kAsked505_92_14] = 1;
		break;
	case 5:
		flags[kAsked505_92_21] = 1;
		break;
	case 6:
		flags[kAsked505_92_22] = flags[kUsedPaintWithQueenie505] ? 2 : 1;
		break;
	case 7:
		vm.say(92, 24);
		vm.say(93, 24);
		sayToQueenie(vm, 92, 25, kQueeniePoses);
		vm.say(93, 25);
		moveQueenie(vm, kQueenieRelaxes);
		flags[kAsked505_92_23] = 1;
		break;
	case 101:
		vm.say(94, 11);
		vm.say(95, 11);
		break;
	case 102:
		vm.say(94, 13);
		vm.say(95, 13);
		break;
	case 200:
		vm.say(94, 21);
		flags[kAsked505_94_20] = 1;
		break;
	case 201:
		vm.say(94, vm._random.getRandomBit() ? 28 : 21);
		flags[kAsked505_94_22] = MIN(flags[kAsked505_94_22] + 1, 6);
		break;
	case 202:
		vm.say(94, 31);
		vm.say(95, 31);
		moveQueenie(vm, kQueenieRelaxes);
		break;
	case 203:
		vm.say(95, 33);
		vm.say(94, 34);
		vm.say(95, 34);
		break;
	default:
		break;
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
