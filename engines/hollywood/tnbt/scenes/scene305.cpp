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
	kPazzoChunk = 4, kDuckyChunk, kStopChunk, kBoothChunk = 8, kUseRemoteChunk = 11, kFarPropsChunk = 13, kNearPropsChunk,
	kTakePropsChunk
};
enum {
	kExitSpot = 1, kToolsSpot, kRabbitSpot, kCarrotSpot, kPyramidSpot, kPazzoSpot, kDuckySpot, kSarcophagusSpot, kBoothSpot,
	kVomitoriumSpot, kPropsSpot, kFirstBackSpot, kSecondBackSpot, kFloorSpot, kOtherExitSpot, kSharedSpot
};
enum { kBoothFrame };
enum { kPazzo, kDucky };
enum { kPazzoSpeaker = 30, kDuckySpeaker };

class Scene305 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	bool areActorsStill(const NextBigThingEngine &vm) const override { return isPazzoStill(vm); }
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &vm, Common::Point position, byte zone) const override;
	bool isCovered(byte cover, Common::Point position, byte zone) const override;
	bool adjustWalkTarget(const NextBigThingEngine &vm, Common::Point &target) const override;
	void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const override;

private:
	static void updateRoom(NextBigThingEngine &vm);
	static void showProps(NextBigThingEngine &vm, bool close);
	static bool isPazzoStill(const NextBigThingEngine &vm);
	static void drawProps(NextBigThingEngine &vm, uint chunk);
	static void rabbitAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void carrotAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void pazzoAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void duckyAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void theaterSarcophagusAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void theaterBoothAction(NextBigThingEngine &vm, Verb verb, byte item);
	static void useRemoteControl(NextBigThingEngine &vm);
	static void setUpPazzoDialogue(NextBigThingEngine &vm);
	static void talkToPazzo(NextBigThingEngine &vm, bool ducky);
	static void pazzoReply(NextBigThingEngine &vm, uint menu, uint option);
	static void callDucky(NextBigThingEngine &vm);
	static void sendDucky(NextBigThingEngine &vm);
};

static const Entrance kEntrances[] = {
	{1, 984, 676, 3, 2, 1068, 690, 5}, {2, 1792, 773, 5, 2, 1635, 797, 5}
};

static const Exit kExits[] = {{kExitSpot, kCourtyard, 2}, {kOtherExitSpot, kCourtyard, 1}};

static const Scene305 kTheaterScene;

const Room kScene305 = {
	kTheater, 0, {798, 0, 1758, 1079}, {7, 9, 10, 12}, kEntrances, ARRAYSIZE(kEntrances), kExits, ARRAYSIZE(kExits),
	kTheaterScene
};

void Scene305::init(NextBigThingEngine &vm) const {
	// Pazzo leans forward to talk, and Ducky turns to him. For his trick Ducky goes away.
	static const AnimationState pazzoStates[] = {{0, 0, 0}, {19, 21, 2}, {22, 22, 2}, {21, 19, 0}};
	static const AnimationState duckyStates[] = {{0, 0, 0}, {1, 5, 2}, {6, 6, 2}, {5, 1, 0}, {25, 74, 5}, {74, 74, 5}};
	vm._actors[kPazzo].setStates(pazzoStates);
	vm._actors[kDucky].setStates(duckyStates);
	vm._room.hotspots[kFirstBackSpot].name = vm._room.hotspots[kSecondBackSpot].name = vm._room.hotspots[kOtherExitSpot].name = kExitSpot;
	vm._map.change(RoomMap::kZone, 2, 0);
	vm._map.change(RoomMap::kZone, 9, 0);
	// A saved game can be near the things of the magician.
	if (!vm._way)
		showProps(vm, vm._state.position.y > NextBigThingEngine::kHeight);
	updateRoom(vm);
}

void Scene305::updateRoom(NextBigThingEngine &vm) {
	// Where there is nothing one sees only the floor.
	const byte *flags = vm._state.flags;
	const bool trick = flags[kSeenTrick305], pyramid = flags[kUsedMagicWandWithSpinningTopHat309];
	const byte thing = !pyramid ? kRabbitSpot : flags[kTookPyramid305] ? kFloorSpot : kPyramidSpot;
	vm._map.change(RoomMap::kHotspot, kToolsSpot, trick && !flags[kTookMagicWand305] ? kToolsSpot : kFloorSpot);
	vm._map.change(RoomMap::kHotspot, kCarrotSpot, trick ? kCarrotSpot : kFloorSpot);
	vm._map.change(RoomMap::kHotspot, kRabbitSpot, trick && !pyramid ? kRabbitSpot : kFloorSpot);
	vm._map.change(RoomMap::kHotspot, kPyramidSpot, trick && pyramid ? thing : (uint)kFloorSpot);
	vm._map.change(RoomMap::kHotspot, kSharedSpot, trick ? thing : (uint)kFloorSpot);
}

void Scene305::showProps(NextBigThingEngine &vm, bool close) {
	// The lower half of the picture is a corner of the stage, seen from near.
	vm._room.scrolling.top = vm._room.scrolling.bottom = close ? NextBigThingEngine::kHeight : 0;
}

void Scene305::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	byte *flags = vm._state.flags;
	if (flags[kMetPazzo305]) {
		vm.comeIn(way, atOnce);
		return;
	}
	vm.comeIn(way, false);
	vm.say(90, 0);
	vm.walkToSpot(kSarcophagusSpot);
	vm.animate(kStopChunk, 1, 5);
	vm.playStep(0.48f);
	vm.animate(kStopChunk, 6, 7);
	vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, 91, 0)));
	vm.animate(kStopChunk, 8, 14);
	vm.playStep(0.49f);
	vm.animate(kStopChunk, 15, 16);
	vm.playStep(0.49f);
	vm.animate(kStopChunk, 17, 17);
	vm.turnPlayer(vm.facingSpot(kPazzoSpot));
	vm.finishSpeech();
	talkToPazzo(vm, false);
	flags[kMetPazzo305] = 1;
}

void Scene305::draw(NextBigThingEngine &vm) const {
	vm.drawActor(true);
	vm.drawAnimation(kPazzoChunk,
		vm._actors[kPazzo].frame() + (isPazzoStill(vm) ? vm.face(vm._speaking && vm._speaker == kPazzoSpeaker) : 0));
	vm.drawAnimation(kBoothChunk, vm._sceneValues[kBoothFrame]);
	drawProps(vm, kNearPropsChunk);
	vm.drawAnimation(kDuckyChunk,
		vm._actors[kDucky].frame() +
		(vm._actors[kDucky].state() == 2 ? vm.face(vm._speaking && vm._speaker == kDuckySpeaker) : 0));
	vm.drawActor(false);
	drawProps(vm, kFarPropsChunk);
}

uint Scene305::isBehind(const NextBigThingEngine &, Common::Point position, byte) const {
	return position.y >= NextBigThingEngine::kHeight || (position.x >= 1400 && position.y < 793);
}

bool Scene305::isCovered(byte cover, Common::Point position, byte) const {
	switch (cover) {
	case 9: return position.y < 700;
	case 10: return position.y < 795;
	default: return true;
	}
}

bool Scene305::isPazzoStill(const NextBigThingEngine &vm) {
	return vm._actors[kPazzo].state() == 0 || vm._actors[kPazzo].state() == 2;
}

void Scene305::drawProps(NextBigThingEngine &vm, uint chunk) {
	// The hat with the wand, the carrot, and the rabbit or the pyramid.
	const byte *flags = vm._state.flags;
	if (!flags[kSeenTrick305])
		return;
	if (!flags[kTookMagicWand305])
		vm.drawAnimation(chunk, 0);
	vm.drawAnimation(chunk, 1);
	if (!flags[kUsedMagicWandWithSpinningTopHat309])
		vm.drawAnimation(chunk, 2);
	else if (!flags[kTookPyramid305])
		vm.drawAnimation(chunk, 3);
}

void Scene305::advance(NextBigThingEngine &vm) const {
	static const struct {
		byte frame, sample;
		float side, volume;
	} steps[] = {{40, 54, 0.45f, 0.5f}, {47, 55, 0.46f, 0.5f}, {54, 54, 0.46f, 0.3f}, {61, 55, 0.46f, 0.2f}, {68, 54, 0.46f, 0.1f}};
	Actor &ducky = vm._actors[kDucky];
	vm._actors[kPazzo].advance();
	ducky.advance();
	if (ducky.state() != 4)
		return;
	for (const auto &step : steps) {
		if (ducky.frame() == step.frame)
			vm.playEffect(step.sample, step.side, step.volume);
	}
	// Before the trick the theater gets dark.
	if (ducky.frame() == 43)
		vm.fadeLight(0, 0.04f);
}

bool Scene305::adjustWalkTarget(const NextBigThingEngine &vm, Common::Point &) const {
	// In the corner there is no place to go.
	return vm._state.position.y <= NextBigThingEngine::kHeight;
}

void Scene305::performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	switch (spot) {
	case kToolsSpot:
		if (verb == kLook) {
			vm.say(2, 0);
		} else {
			vm.animate(kTakePropsChunk, 2, 6);
			vm.addItem(kTopHat);
			flags[kTookMagicWand305] = 1;
			vm.take(kMagicWand, 3, 0);
			updateRoom(vm);
		}
		break;
	case kRabbitSpot:
		rabbitAction(vm, verb, item);
		break;
	case kCarrotSpot:
		carrotAction(vm, verb, item);
		break;
	case kPyramidSpot:
		if (verb == kLook) {
			vm.say(15, 0);
		} else {
			vm.animate(kTakePropsChunk, 10, 15);
			flags[kTookPyramid305] = 1;
			vm.take(kPyramid, 16, 0);
			updateRoom(vm);
		}
		break;
	case kPazzoSpot:
		pazzoAction(vm, verb, item);
		break;
	case kDuckySpot:
		duckyAction(vm, verb, item);
		break;
	case kSarcophagusSpot:
		theaterSarcophagusAction(vm, verb, item);
		break;
	case kBoothSpot:
		theaterBoothAction(vm, verb, item);
		break;
	case kVomitoriumSpot:
		if (verb == kLook) {
			vm.say(42, vm.nextLine(kSeenVomitorium305, 2));
		} else if (flags[kWentToVomitorium305] < 2) {
			// The second time there is one more line.
			const bool first = !flags[kWentToVomitorium305]++;
			vm.say(43, first ? 0 : 1);
			if (!first)
				vm.say(43, 2);
		} else {
			vm.say(43, vm._random.getRandomBit() * 2);
		}
		break;
	case kPropsSpot:
		showProps(vm, true);
		vm.placePlayer(Common::Point(758, 2099), 4);
		break;
	case kFirstBackSpot:
	case kSecondBackSpot:
		showProps(vm, false);
		vm.placePlayer(vm._room.hotspots[kPropsSpot].walkPoint, vm._room.hotspots[kPropsSpot].facing);
		break;
	default:
		break;
	}
}

void Scene305::rabbitAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(4, 0);
		} else {
			vm.say(5, 0);
			vm.say(5, 1);
		}
		break;
	case kMagicWand:
		vm.say(6, 0);
		break;
	case kTopHat:
		vm.say(7, 0);
		break;
	default:
		vm.say(8, 0);
		break;
	}
}

void Scene305::carrotAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(9, vm.nextLine(kSeenCarrot305, 3));
		else
			vm.say(10, vm.nextLine(kUsedCarrot305, 2));
		break;
	case kMagicWand:
		vm.say(6, 0);
		break;
	case kTopHat:
		vm.say(12, 0);
		break;
	case kBeetle:
		vm.say(13, 0);
		break;
	default:
		vm.say(8, 0);
		break;
	}
}

void Scene305::pazzoAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(17, vm.nextLine(kSeenPazzo305, 3));
		else
			talkToPazzo(vm, false);
		break;
	case kRemoteControl:
		vm.say(19, 0);
		break;
	case kStaff:
		vm.say(21, 0);
		break;
	case kTempleBat:
	case kDagger:
		vm.say(22, 0);
		if (!flags[kUsedBatWithPazzo305]++)
			vm.say(22, 1);
		break;
	case kCoin:
		vm.say(23, 0);
		break;
	case kBookOfTheDead:
		vm.say(24, 0);
		break;
	default:
		vm.say(20, 0);
		break;
	}
}

void Scene305::duckyAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	switch (item) {
	case kNoItem:
		if (verb == kLook)
			vm.say(25, vm.nextLine(kSeenDucky305, 3));
		else
			talkToPazzo(vm, true);
		break;
	case kRemoteControl:
		vm.say(19, 0);
		break;
	case kStaff:
		vm.say(21, 0);
		break;
	case kTempleBat:
	case kDagger:
		vm.say(22, 0);
		if (!flags[kUsedBatWithDucky305]++)
			vm.say(22, 1);
		break;
	case kCoin:
		vm.say(31, 0);
		break;
	case kBookOfTheDead:
		vm.say(24, 0);
		break;
	default:
		vm.say(28, 0);
		if (flags[kUsedTopHatWithDucky305] && vm._random.getRandomNumber(99) < 20)
			vm.say(28, 1);
		flags[kUsedTopHatWithDucky305] = 1;
		break;
	}
}

void Scene305::theaterSarcophagusAction(NextBigThingEngine &vm, Verb verb, byte item) {
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(33, vm.nextLine(kSeenSarcophagus305, 3));
		} else if (verb == kTalk) {
			vm.say(34, 0);
			vm.wait(2000);
			vm.say(34, 1);
		} else {
			vm.say(35, vm.nextLine(kUsedSarcophagus305, 6));
		}
		break;
	case kRemoteControl:
		vm.say(36, 0);
		break;
	default:
		vm.say(35, vm.nextLine(kUsedSarcophagus305, 6));
		break;
	}
}

void Scene305::theaterBoothAction(NextBigThingEngine &vm, Verb verb, byte item) {
	byte &tries = vm._state.flags[kWentToTeletransporterBooth305];
	switch (item) {
	case kNoItem:
		if (verb == kLook) {
			vm.say(38, vm.nextLine(kSeenTeletransporterBooth305, 3));
		} else if (!tries) {
			tries = 1;
			vm.say(39, 0);
			vm.say(39, 1);
		} else {
			vm.say(39, tries == 1 ? 2 : vm._random.getRandomBit() * 2);
			tries = 2;
		}
		break;
	case kRemoteControl:
		useRemoteControl(vm);
		vm.say(40, vm.nextLine(kUsedRemoteControlWithTeletransporterBooth305, 3));
		break;
	default:
		vm.say(41, 0);
		break;
	}
}

void Scene305::useRemoteControl(NextBigThingEngine &vm) {
	// The booth opens and closes.
	vm.animate(kUseRemoteChunk, 1, 11);
	vm.playEffect(53, 0.75f);
	vm.animate(kUseRemoteChunk, 12, 13);
	vm.playEffect(53, 0.75f);
	vm.playEffect(50, 0.81f);
	vm.playEffect(vm._ownEffects[9], 52, 0.81f, 0, GameAudio::kLoop);
	vm._ownEffects[9].fadeTo(0.7f, 500);
	for (uint frame = 1; vm.running() && frame <= 12; ++frame) {
		vm._sceneValues[kBoothFrame] = frame;
		vm.hold(kUseRemoteChunk, MIN<uint>(13 + frame, 22));
		vm.wait(NextBigThingEngine::kFrameTime);
	}
	vm.wait(500);
	vm.animate(kUseRemoteChunk, 23, 26);
	vm.playEffect(53, 0.75f);
	vm.animate(kUseRemoteChunk, 27, 28);
	vm.playEffect(51, 0.78f);
	vm._ownEffects[9].fadeOut(1000);
	for (uint frame = 11; vm.running() && frame; --frame) {
		vm._sceneValues[kBoothFrame] = frame;
		vm.hold(kUseRemoteChunk, 40 - frame);
		vm.wait(NextBigThingEngine::kFrameTime);
	}
	vm._sceneValues[kBoothFrame] = 0;
	vm.animate(kUseRemoteChunk, 40, 40);
}

void Scene305::setUpPazzoDialogue(NextBigThingEngine &vm) {
	const byte *flags = vm._state.flags;
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, false, 0, 92, 0, 93, 0);
	vm._dialogue.setOption(0, 1, false, 0, 92, 1, 93, 1);
	vm._dialogue.setOption(0, 2, false, 0, 92, 6, 93, 6);
	vm._dialogue.showOption(0, flags[kAsked305_92_0]);
	vm._dialogue.setOption(0, 3, true, 1, 92, 10);
	vm._dialogue.setOption(0, 19, true, Dialogue::kEnd, 92, 11, 93, 11);
	vm._dialogue.setOption(1, 0, true, 1, 94, 0, 95, 0);
	vm._dialogue.setOption(1, 1, true, 1, 94, 1, 95, 1);
	vm._dialogue.setOption(1, 2, false, 1, 94, 2);
	vm._dialogue.setOption(1, 3, false, 1, 94, 3);
	vm._dialogue.setOption(1, 4, false, 1, 94, 4);
	if (flags[kAsked305_94_1]) {
		if (!flags[kSeenTrick305])
			vm._dialogue.showOption(1, 2);
		else if (!flags[kTookMagicWand305])
			vm._dialogue.showOption(1, 3);
		vm._dialogue.showOption(1, 4);
	}
	if (flags[kTookMagicWand305])
		vm._dialogue.setOption(1, 5, true, 1, 94, 12);
	vm._dialogue.setOption(1, 19, true, 0, 94, 14);
}

void Scene305::talkToPazzo(NextBigThingEngine &vm, bool ducky) {
	byte *flags = vm._state.flags;
	setUpPazzoDialogue(vm);
	if (!flags[kTalkedToPazzo305]) {
		for (uint i = 1; i <= 4; ++i) {
			vm.say(90, i);
			vm.say(91, i);
		}
		flags[kTalkedToPazzo305] = 1;
	} else if (!ducky) {
		vm.say(90, 10);
		vm.say(91, 10);
	} else {
		// Pazzo answers for him, and Dan turns.
		vm.say(90, 10);
		vm.startLine(vm._texts.find(TextStore::textId(vm._room.id, 91, 11)));
		vm.turnPlayer(vm.facingSpot(kPazzoSpot));
		vm.finishSpeech();
	}
	vm._inConversation = true;
	while (vm.running()) {
		const int option = vm.choose();
		if (option < 0) {
			vm.say(92, 11);
			vm.say(93, 11);
			break;
		}
		pazzoReply(vm, vm._dialogue.menu(), option);
		if (!vm._dialogue.advance())
			break;
	}
	vm._inConversation = false;
}

void Scene305::pazzoReply(NextBigThingEngine &vm, uint menu, uint option) {
	byte *flags = vm._state.flags;
	switch (menu * 100 + option) {
	case 1:
		callDucky(vm);
		vm.say(93, 2);
		vm.waitForActor(kDucky, 2);
		vm.say(92, 3);
		vm.say(93, 4);
		sendDucky(vm);
		vm.waitForActor(kPazzo, 0);
		vm.say(93, 5);
		// fall through
	case 0:
	case 2:
		flags[kAsked305_92_0] = (1 + flags[kAsked305_92_0]) % 3;
		vm._dialogue.showOption(0, flags[kAsked305_92_0]);
		break;
	case 101:
		if (!flags[kAsked305_94_1]) {
			flags[kAsked305_94_1] = 1;
			vm._dialogue.showOption(1, 2);
			vm._dialogue.showOption(1, 4);
		}
		break;
	case 102:
	case 103:
		// A trick, and later the same one again.
		callDucky(vm);
		vm.say(95, 2);
		vm.waitForActor(kDucky, 2);
		vm._actors[kDucky].set(4);
		vm.waitForActor(kDucky, 5);
		vm._musics[kTempleMusic].leave();
		vm.playMovie("VC03");
		vm._light = vm._lightWanted = 1;
		vm._actors[kPazzo].set(0);
		vm._actors[kDucky].set(0);
		if (option == 2) {
			flags[kSeenTrick305] = 1;
			updateRoom(vm);
		}
		break;
	case 104: {
		const bool fresh = flags[kAsked305_94_4] < 3;
		const uint thought = vm.nextLine(kAsked305_94_4, 3);
		callDucky(vm);
		vm.say(95, 4);
		vm.waitForActor(kDucky, 2);
		if (thought == 2) {
			vm.say(94, 10);
			vm.say(94, 11);
		} else {
			vm.say(94, 5 + thought);
			vm.say(95, fresh ? 5 + thought : 5);
		}
		sendDucky(vm);
		break;
	}
	case 105: {
		vm._actors[kPazzo].set(1);
		vm.waitForActor(kPazzo, 2);
		vm.say(95, 12);
		// The song is not in the files of the game.
		vm.wait(12000);
		vm._actors[kPazzo].set(3);
		if (!flags[kAsked305_94_12]) {
			flags[kAsked305_94_12] = 1;
			vm.say(94, 13);
			vm.say(95, 13);
		}
		break;
	}
	default:
		break;
	}
}

void Scene305::callDucky(NextBigThingEngine &vm) {
	vm._actors[kPazzo].set(1);
	vm.waitForActor(kPazzo, 2);
	vm._actors[kDucky].set(1);
}

void Scene305::sendDucky(NextBigThingEngine &vm) {
	vm._actors[kPazzo].set(3);
	vm._actors[kDucky].set(3);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
