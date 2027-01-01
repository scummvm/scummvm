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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene2020 final : public RunawayScene {
public:
	void mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool canWalkToZone(const RunawayEngine &, byte zone) const override { return zone < 4 || zone > 6; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 7 || spot == 10; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void advanceErnie(RunawayEngine &vm);
	static void turnErnie(RunawayEngine &vm, bool facingBrian);
	static void advanceChuck(RunawayEngine &vm);
	static void advanceFight(RunawayEngine &vm);
	static void faceCorridorSpot(RunawayEngine &vm, byte spot);
	static void advanceQuickle(RunawayEngine &vm);
	static void talkToQuickle(RunawayEngine &vm);
	static void askQuickle(RunawayEngine &vm, uint visit);
	static void damageRadiator(RunawayEngine &vm);
	static void talkToChuck(RunawayEngine &vm);
	static void markPortrait(RunawayEngine &vm);
	static void takeTools(RunawayEngine &vm);
	static void talkToErnie(RunawayEngine &vm);
	static void askAboutPatients(RunawayEngine &vm);
};

static const Scene2020 kCorridorScene;

const Room kScene2020 = {kCorridor, 2048, 720, 50, "RESOURCE.B02", 0, 1, 3, kCorridorScene};

void Scene2020::mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const {
	if (vm._state.flags[kHospitalPhase]) {
		// Chuck is gone. Ernie leaves the corridor to cover for Palmer.
		if (vm._state.flags[kHospitalPhase] == kMedicated) {
			mask = 35;
			routes = 37;
		}
	} else if (vm._state.flags[kChuckState]) {
		mask = vm._state.flags[kChuckState] == 1 ? 29 : 32;
		routes = mask + 2;
	}
}

void Scene2020::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kMarkPortrait)
		markPortrait(vm);
	else
		vm.enter(kCorridor, Common::Point(1081, 546), 1);
}

void Scene2020::init(RunawayEngine &vm) const {
	vm._steamFrame = vm._chuckFrame = vm._gestureRepeats = 0;
	vm._chuckReverse = false;
	vm._corridorDelay = !vm._state.flags[kHospitalPhase] && vm._state.flags[kChuckState] == 2 ? vm._random.getRandomNumberRng(1, 30) * 1000 / RunawayEngine::kChapter2FrameTime :
		vm._random.getRandomNumberRng(36, 74) * 3;
}

void Scene2020::advance(RunawayEngine &vm, bool idle) const {
	if (idle)
		vm.advancePlayerIdle();
	if (vm._quicklePhase != RunawayEngine::kQuiet)
		advanceQuickle(vm);
	if (vm._steamFrame && ++vm._steamFrame > 48)
		vm._steamFrame = 25;
	if (vm._state.flags[kHospitalPhase] == kMedicated)
		return;
	if (!vm._state.flags[kHospitalPhase] && vm._state.flags[kChuckState] == 2) {
		advanceFight(vm);
	} else {
		advanceErnie(vm);
		if (vm._state.flags[kChuckState] == 1)
			advanceChuck(vm);
	}
}

void Scene2020::draw(RunawayEngine &vm) const {
	// The background has open doorways. Each entrance has its own door track.
	if (vm._companion != 16 && vm._companion != 18)
		vm.drawAnimation(16, 0);
	if (vm._companion != 5 && vm._companion != 7)
		vm.drawAnimation(5, 0);
	if (vm._animation == 8)
		vm.drawAnimation(9, vm._frame == 16 ? 17 : MAX<uint>(14, vm._frame));
	else if (vm._companion != 11 && vm._companion != 24)
		vm.drawAnimation(11, 14);
	vm.drawAnimation(19, 0);
	static const byte shaking[] = {0, 1, 1, 0, 1, 0, 1, 0};
	vm.drawAnimation(48, shaking[vm._quickleFrame % ARRAYSIZE(shaking)]);
	const uint blink = (vm._time % 3000) / RunawayEngine::kChapter2FrameTime;
	vm.drawAnimation(13, blink < 3 ? blink : 0);
	vm.drawAnimation(14, blink < 3 ? blink : 0);

	if (vm._steamFrame)
		vm.drawAnimation(27, vm._steamFrame);
	const byte phase = vm._state.flags[kHospitalPhase];
	const byte chuck = phase ? 0 : vm._state.flags[kChuckState];
	vm.drawAnimation(25, phase ? 2 : chuck && !vm.hasItem(kMarker) ? 1 : 0);
	if (chuck == 2 || phase == kMedicated) {
		vm.drawAnimation(42, 0);
	} else {
		uint frame = vm._npcFrame;
		if (vm._quicklePhase == RunawayEngine::kQuiet && vm._ambientLine >= 0)
			frame = (frame == 107 ? 107 : 145) + vm.mouthFrame(true);
		else if (vm._speaking && vm._npc && (vm._state.position.x > 1300 || vm._animation == 23 || frame == 170) && frame < 189)
			frame = (frame == 170 ? 170 : 145) + vm.mouthFrame();
		vm.drawAnimation(12, frame);
	}

	const bool inFront = vm._state.position.y >= (chuck == 2 ? 562 : 534);
	if (!inFront)
		vm.drawActor();
	if (chuck) {
		if (chuck == 1)
			vm.drawAnimation(38, vm._chuckFrame);
		else
			vm.drawAnimation(39, vm._fightLine ? (vm._fightLine == 2 ? 71 : 53) + vm.mouthFrame() : vm._npcFrame);
		const uint toolbox = vm._animation == 46 && vm._frame >= 9 && vm._frame <= 37 ? vm._frame : 36;
		vm.drawAnimation(47, toolbox);
	}
	if (inFront)
		vm.drawActor();
}

float Scene2020::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.x < 1368)
		scale = 0.082f * pos.x + 3.1024f * pos.y - 1081.52f;
	else
		scale = -0.0341f * pos.x + 3.2656f * pos.y - 1022.09f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene2020::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 9 && (!vm.useFullHospitalActions() || !vm._state.flags[kQuickleState]))
		return 17;
	return spot;
}

void Scene2020::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	const bool look = verb == kLook;
	byte *flags = vm._state.flags;
	if (item) {
		if (spot == 10 && (item == kPhotocopy || item == kPen)) {
			// Mark the photo board with the pen or add the photocopy.
			faceCorridorSpot(vm, spot);
			vm.say(item == kPen ? 52 : 55, 0);
		} else if (spot == 12 && item == kIronBar) { // Force the security door with the iron bar.
			faceCorridorSpot(vm, spot);
			vm.say(54, 0);
		} else if ((spot == 8 || spot == 11) && (item == kBowl || item == kCandles) && flags[kHospitalPhase]) {
			// Melt candle wax on a radiator.
			vm.inventoryLine(73, flags[kTriedMeltingWax]);
			flags[kTriedMeltingWax] = 1;
		} else if (item == kWeight && spot == 8) { // Hit Chuck's radiator with the scale weight.
			damageRadiator(vm);
		} else if (item == kWeight && spot == 11) { // Hit the other radiator with the scale weight.
			faceCorridorSpot(vm, spot);
			vm.speak(flags[kChuckState] ? 272010 : 272000);
		} else if (item == kMarker && spot == 10) { // Mark a portrait on the photo board.
			faceCorridorSpot(vm, spot);
			if (flags[kChuckState] == 1) {
				vm.say(25, 10);
				vm.walkTo(1081, 546, 1);
				vm.enter(kPhotos);
				vm._held = kMarker;
			} else if (!flags[kChuckState] && vm._random.getRandomBit()) {
				vm.speak(1012000);
			} else {
				vm.say(25, flags[kChuckState] ? 30 : 0);
			}
		} else if (spot == 5 || spot == 6) {
			switch (item) {
			case kChips: // Offer Ernie or Chuck the casino chips.
				vm.inventoryLine(78, vm._random.getRandomBit());
				break;
			case kFunnel: // Offer Ernie or Chuck the funnel.
				vm.inventoryLine(80, vm._random.getRandomBit());
				break;
			case kMachete: // Threaten Ernie or Chuck with the machete.
				if (vm._demo)
					vm.speak(274100);
				else
					vm.refuseWeapon();
				break;
			case kTube: // Strangle Ernie or Chuck with the tube.
			case kElastics: // Strangle Ernie or Chuck with the elastic bands.
				vm.inventoryLine(74, vm._demo ? 20 : vm._random.getRandomBit());
				break;
			default: vm.speak(1022000); break;
			}
		} else if (spot <= 4 || (spot >= 14 && spot <= 16)) { // Leave an item in a room off the hallway.
			vm.speak(vm._random.getRandomBit() ? 1017000 : 1010000 + 10 * vm._random.getRandomBit());
		} else if (item == kChips || item == kFunnel) { // Use the chips or funnel elsewhere in the hallway.
			vm.inventoryLine(item == kChips ? 78 : 79, vm._random.getRandomBit());
		} else if (spot == 7) { // Store an item in the toolbox.
			vm.say(53, 0);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Check room 303 or go talk to Gabbo.
		if (look) {
			const uint roll = vm._random.getRandomNumber(3);
			vm.say(2, !flags[kSeenRoom303] || roll == 0 ? 0 : roll == 3 ? 2 : 1);
			flags[kSeenRoom303] = 1;
		} else {
			vm.enter(kGabbo);
		}
		break;
	case 2: // Look into or enter room 304.
		if (look) {
			if (flags[kCasinoUnlocked]) {
				const uint roll = vm._random.getRandomNumber(9);
				vm.say(4, roll < 4 ? roll / 2 : roll < 7 ? 2 : 3);
			} else {
				vm.say(4, vm._random.getRandomBit());
			}
			break;
		}
		vm.walkTo(324, 520, 7);
		vm.animate(4, 0, 22, 5);
		vm.enter(kBedroom);
		break;
	case 3: // Look into or enter the recreation room.
	case 16: // Enter the recreation room through the left door.
		if (vm._demo || look) {
			faceCorridorSpot(vm, spot);
			const bool describe = vm._demo ? look : flags[kRecreationState] != 0;
			const uint variant = vm._restoredContent && describe ? vm._random.getRandomNumber(3) : 0;
			// The group therapy remark continues the description of the room.
			if (variant == 1)
				vm.say(6, 0);
			vm.say(6, variant);
		} else {
			vm.walkTo(690, 454, 7);
			vm.enter(kRecreation, spot == 16 ? kLeftDoor : kDefaultEntry);
		}
		break;
	case 4: { // Look into or enter the casino.
		if (!look && flags[kCasinoUnlocked]) {
			vm.walkTo(798, 496, 1);
			vm.animate(8);
			vm.enter(kCasino);
			vm.animate(12);
			break;
		}
		const Flag flag = look ? kSeenCasino : kTriedCasino;
		if (vm._demo) {
			vm.say(look ? 8 : 7, flags[flag] && vm._random.getRandomBit() ? 2 : 10);
		} else if (look) {
			vm.walkTo(798, 496, 1);
			vm.animate(40);
			const uint variant = flags[flag] < 2 ? flags[flag] : vm._random.getRandomNumber(3);
			if (flags[flag] < 2)
				++flags[flag];
			vm.playMovie("DATAVB13.000", 0, vm.lineId(8, variant));
			vm.animate(40, 7, 0);
			break;
		} else {
			faceCorridorSpot(vm, spot);
			vm.say(7, flags[flag] ? vm._random.getRandomNumber(2) : 0);
		}
		flags[flag] = 1;
		break;
	}
	case 5: // Look at or talk to Ernie.
		if (look) {
			faceCorridorSpot(vm, spot);
			vm.say(9, vm._random.getRandomNumber(3));
		} else {
			talkToErnie(vm);
		}
		break;
	case 6: // Look at or talk to Chuck.
		if (look)
			vm.say(13, vm._random.getRandomBit());
		else
			talkToChuck(vm);
		break;
	case 7: // Search the toolbox for a tool.
		if (look) {
			vm.say(26, flags[kToolboxState] ? vm._random.getRandomBit() : 0);
			if (!flags[kToolboxState])
				flags[kToolboxState] = 1;
		} else {
			takeTools(vm);
		}
		break;
	case 9: // Look at room 305 or talk to Quickle.
		if (look)
			vm.say(17, vm._random.getRandomNumber(2));
		else
			talkToQuickle(vm);
		break;
	case 8: // Inspect, damage or fix Chuck's radiator.
		if (look && flags[kChuckState] == 2 && !flags[kHospitalPhase]) {
			const uint roll = vm._random.getRandomNumber(99);
			if (!flags[kSeenChucksRadiator] || roll < 50)
				vm.say(20, 0);
			else
				vm.inventoryLine(70, roll < 70 ? 1 : roll < 85 ? 3 : 4);
			flags[kSeenChucksRadiator] = 1;
		} else if (look) {
			vm.inventoryLine(70, flags[kChuckState] != 0);
		} else if (flags[kChuckState] == 1) {
			vm.say(21, 2);
		} else if (flags[kChuckState] || vm._radiatorAction) {
			vm.radiatorAction(false);
		} else {
			if (vm._quicklePhase == RunawayEngine::kComplaint || vm._quicklePhase == RunawayEngine::kChant)
				vm.say(21, 1);
			vm.say(21, 0);
		}
		break;
	case 11: // Inspect or damage the other radiator.
		faceCorridorSpot(vm, spot);
		vm.radiatorAction(look);
		break;
	case 10: // Examine or move the photo board.
		if (look) {
			vm.walkTo(1081, 546, 1);
			vm.enter(kPhotos);
			if (!flags[kSeenPhotos]) {
				flags[kSeenPhotos] = 1;
				vm.say(0, 0);
			}
		} else {
			faceCorridorSpot(vm, spot);
			if (vm._demo) {
				// Moving the board in the full game reveals who took the key.
				if (vm._restoredContent)
					vm.say(24, vm._photoBoardAction ? 1 + vm._random.getRandomBit() : 3);
				else
					vm.say(24, 2 + vm._random.getRandomBit());
			} else if (!flags[kCasinoUnlocked] && flags[kUsedPhotoBoard] < 2) {
				vm.say(24, flags[kUsedPhotoBoard]);
				++flags[kUsedPhotoBoard];
				vm._photoBoardAction = 1;
			} else if (!vm._photoBoardAction) {
				vm.say(24, flags[kCasinoUnlocked] ? 3 : 0);
			} else {
				vm.say(24, vm._random.getRandomNumber(3) ? 2 : 1);
			}
		}
		break;
	case 12: // Inspect or open the security door.
		faceCorridorSpot(vm, spot);
		if (!look) {
			vm.say(29, vm._random.getRandomNumber(2));
		} else if (!vm.useFullHospitalActions()) {
			vm.say(28, 2 + vm._random.getRandomBit());
		} else if (flags[kSeenSecurityDoor] < 4) {
			vm.say(28, flags[kSeenSecurityDoor]);
			++flags[kSeenSecurityDoor];
		} else {
			vm.say(28, MIN<uint>(3, vm._random.getRandomNumber(9)));
		}
		break;
	case 13: // Inspect the keypad or enter the code.
		if (look) {
			vm.say(30, flags[kSeenKeypad] && vm._random.getRandomBit() ? 1 + vm._random.getRandomBit() : 0);
			flags[kSeenKeypad] = 1;
		} else {
			vm.walkTo(1727, 469, 0);
			if (!flags[kTriedKeypad])
				vm.say(31, 0);
			vm.animate(45);
			vm.say(31, 1 + vm._random.getRandomNumber(2), true);
			flags[kTriedKeypad] = 1;
		}
		break;
	case 14: // Look into or try to enter room 301.
		if (!flags[kSeenRoom301]) {
			vm.say(32, 0);
			vm.say(32, 1);
			flags[kSeenRoom301] = 1;
			if (!look) {
				vm.walkInView(vm._state.position, 4);
				vm.say(33, 0);
			}
		} else if (look) {
			vm.say(32, 2 * vm._random.getRandomBit());
		} else {
			vm.say(33, 1 + vm._random.getRandomBit());
		}
		break;
	case 15: // Look into or try to enter room 302.
		if (!flags[kSeenRoom302]) {
			vm.say(look ? 34 : 35, 0);
			vm.say(34, 1);
			flags[kSeenRoom302] = 1;
		} else if (look) {
			const uint roll = vm._random.getRandomNumber(54);
			vm.say(34, roll < 25 ? 0 : roll < 44 ? 1 : 2);
		} else {
			const uint roll = vm._random.getRandomNumber(9);
			if (roll < 3)
				vm.say(33, 1);
			else
				vm.say(35, roll < 7 ? 2 : 3);
		}
		break;
	case 17: // Look into or try to enter room 305.
		// In the released demo room 305 stays empty. The questions,
		// protests and door animation are all still in the archives.
		if (!vm.useFullHospitalActions()) {
			vm.say(look ? 17 : 18, look ? 10 + vm._random.getRandomBit() : 10);
		} else if (look) {
			vm.say(17, vm._random.getRandomNumber(2));
		} else {
			vm.say(18, 0);
			if (!flags[kQuickleState])
				flags[kQuickleState] = 1;
		}
		break;
	default:
		vm.refuse();
	}
}

Verb Scene2020::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 5 || spot == 6 || spot == 9)
		return kTalk;
	return (spot >= 1 && spot <= 4) || spot >= 14 ? kGo : kLook;
}

uint Scene2020::exitDirection(const RunawayEngine &, byte spot, bool, bool &) const {
	if (spot == 4)
		return 1;
	if (spot == 3 || spot == 14 || spot == 15)
		return 2;
	return 6;
}

void Scene2020::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (vm.useFullHospitalActions()) {
		vm._photoBoardAction = vm._demo || flags[kCasinoUnlocked] || flags[kUsedPhotoBoard] >= 2 ? vm._random.getRandomBit() : flags[kUsedPhotoBoard];
	}
}

ActionCaption Scene2020::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse) {
		if (spot == 7 && !flags[kHospitalPhase] && (flags[kToolboxState] || flags[kChuckState] == 2))
			id = 33;
		if (spot == 10)
			id = 30 + vm._photoBoardAction;
	}
	return ActionCaption(id, verb);
}

ItemCaption Scene2020::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kCorridor);
	// The command for forcing the security door is filed under the keypad.
	if (item == kIronBar && (spot == 12 || spot == 13) && vm._strings.caption(3, room, 12, item).empty())
		return spot == 12 ? vm._strings.caption(3, room, 13, item) : Common::U32String();

	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	if ((spot == 8 || spot == 11) && item == kWeight && vm._state.flags[kChuckState]) {
		custom = vm._strings.caption(3, room, spot, 30);
	} else if (spot == 5 || spot == 6) {
		if (item == kMachete || item == kVacuum)
			custom = vm._strings.caption(3, room, spot, 30);
		else if (item == kElastics || item == kTube || item == kShackles)
			custom = vm._strings.caption(3, room, spot, 31);
		else if (custom.empty() && item != kFunnel && item != kIronBar)
			custom = vm._strings.caption(3, room, 30, 30);
	} else if (item == kFlashlight) {
		custom = vm._strings.caption(3, room, 30, 11);
	} else if (spot <= 4 || (spot >= 14 && spot <= 16)) {
		custom = vm._strings.caption(3, room, 25, 30);
	} else if (item == kVacuum) {
		custom = vm._strings.caption(3, room, 17, 30);
	} else if (spot == 7) {
		custom = vm._strings.caption(3, room, 7, 30);
	}
	return custom;
}

void Scene2020::startRoomSound(RunawayEngine &vm) const {
	if (vm._state.flags[kChuckState] == 1) {
		vm._audio.play(vm.soundBank(), 49, Audio::Mixer::kSFXSoundType, vm._ambience[0], 85, true);
	}
}

void Scene2020::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{4, 7, 77}, {4, 13, 0}, {4, 19, 0},
		{6, 4, 78}, {6, 6, 0},
		{8, 3, 0}, {8, 8, 0}, {8, 9, 79},
		{8, 13, 0}, {8, 18, 0}, {8, 20, 77},
		{8, 26, 0}, {8, 28, 78}, {8, 37, 0},
		{8, 42, 0}, {8, 47, 0},
		{15, 7, 77}, {15, 13, 0}, {15, 20, 0},
		{15, 25, 0}, {17, 4, 78}, {17, 6, 0},
		{10, 4, 78}, {10, 6, 0}, {10, 11, 0},
		{23, 41, 79}, {23, 52, 77}, {23, 58, 0},
		{23, 69, 0}, {41, 8, 89},
		{43, 12, 83}, {43, 23, 80}, {43, 93, 84},
		{43, 101, 81}, {43, 118, 82},
		{46, 7, 87}, {46, 37, 88}
	};
	if (vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame))
		return;
	if (chunk == 22 && (frame == 20 || frame == 29 || frame == 38 || frame == 49)) {
		if (vm._quicklePhase == RunawayEngine::kStriking) {
			vm._audio.play(vm.soundBank(), 45 + vm._random.getRandomBit(), Audio::Mixer::kSFXSoundType, vm._footstep, 190);
			vm._quickleFrame = 1;
		}
		vm.playEffect(47 + vm._random.getRandomBit());
		if (frame == 49 && vm._steamFrame)
			vm._audio.play(vm.soundBank(), 49, Audio::Mixer::kSFXSoundType, vm._ambience[0], 85, true);
	}
	if (chunk == 22 && frame == 56 && vm._quicklePhase == RunawayEngine::kStriking && !vm._quickleChant)
		vm.startAmbientSpeech(95, 40 + vm._random.getRandomNumber(6));
	if (chunk == 45 && (frame == 9 || frame == 14 || frame == 19 || frame == 25))
		vm.playEffect(70 + vm._random.getRandomNumber(3));
}

void Scene2020::advanceErnie(RunawayEngine &vm) {
	// Ernie alternates between playing Elvis Braining and looking up at Brian.
	if (!vm._busy && vm._corridorDelay)
		--vm._corridorDelay;
	switch (vm._npcFrame) {
	case 0:
		if (vm._busy || (vm._quicklePhase == RunawayEngine::kQuiet && vm._ambientLine >= 0))
			return;
		if (!vm._corridorDelay) {
			vm._npcFrame = 63;
			vm._corridorDelay = vm._random.getRandomNumberRng(36, 74) * 3;
			break;
		}
		if (vm._random.getRandomNumber(9))
			return;
		vm._npcFrame = vm._random.getRandomBit() ? 32 : 1;
		break;
	case 6: {
		const uint roll = vm._random.getRandomNumber(99);
		vm._npcFrame = vm._busy || roll < 60 ? 0 : roll < 75 ? 8 : roll < 90 ? 43 : 127;
		break;
	}
	case 30:
	case 62:
	case 100:
	case 144:
		vm._npcFrame = 0;
		break;
	case 32:
		if (vm._npcReverse) {
			vm._npcReverse = false;
			vm._npcFrame = 0;
		} else {
			++vm._npcFrame;
		}
		break;
	case 37:
		if (!vm._busy && vm._random.getRandomNumber(5))
			return;
		vm._npcReverse = true;
		--vm._npcFrame;
		break;
	case 102:
		if (vm._npcReverse) {
			vm._npcReverse = false;
			vm._npcFrame = 0;
			if (!vm._busy && vm._quicklePhase == RunawayEngine::kQuiet && vm._ambientLine < 0)
				vm.startAmbientSpeech(99, 51 + vm._random.getRandomNumber(2));
		} else {
			++vm._npcFrame;
		}
		break;
	case 106:
		if (vm._npcReverse) {
			--vm._npcFrame;
		} else {
			vm._npcFrame = 107;
			if (!vm._busy && vm._quicklePhase == RunawayEngine::kQuiet && vm._ambientLine < 0)
				vm.startAmbientSpeech(99, 50);
		}
		break;
	case 107:
		if (vm._ambientLine < 0 || vm._quicklePhase != RunawayEngine::kQuiet) {
			vm._npcReverse = true;
			--vm._npcFrame;
		}
		break;
	case 163:
		if (vm._npcReverse) {
			vm._npcFrame = 0;
			vm._npcReverse = false;
		} else {
			++vm._npcFrame;
		}
		break;
	case 170:
		return;
	case 208:
		vm._npcFrame = 170;
		break;
	default:
		if (vm._npcReverse)
			--vm._npcFrame;
		else
			++vm._npcFrame;
	}
	if (vm._npcFrame == 6)
		vm.playEffect(76);
	else if (vm._npcFrame == 8 || vm._npcFrame == 43)
		vm.playEffect(74);
	else if (vm._npcFrame == 127)
		vm.playEffect(75);

	int variant = -1;
	if (vm._npcFrame == 12)
		variant = 1;
	else if (vm._npcFrame == 32)
		variant = 5;
	else if (vm._npcFrame == 46)
		variant = vm._random.getRandomBit();
	else if (vm._npcFrame == 128)
		variant = 2 + vm._random.getRandomBit();
	if (variant >= 0 && !vm._busy && vm._ambientLine < 0 && vm._quicklePhase == RunawayEngine::kQuiet) {
		const int index = vm._audio.findLine(vm.lineId(57, variant));
		if (index >= 0)
			vm._audio.play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, vm._ambientVoice, 190);
	}
}

void Scene2020::turnErnie(RunawayEngine &vm, bool facingBrian) {
	const uint target = facingBrian ? 170 : 0;
	if (vm._npcFrame == target)
		return;
	vm._npcFrame = facingBrian ? 163 : 169;
	vm._npcReverse = !facingBrian;
	while (vm.running() && vm._npcFrame != target && !vm.poll(false))
		vm.tick();
	vm._npcFrame = target;
	vm._npcReverse = false;
}

void Scene2020::advanceChuck(RunawayEngine &vm) {
	// Two short hammering loops and a longer gesture with two resting poses.
	switch (vm._chuckFrame) {
	case 0:
		if (!vm._random.getRandomNumber(14)) {
			vm._chuckFrame = 1 + 8 * vm._random.getRandomNumber(2);
			vm._gestureRepeats = vm._random.getRandomNumber(4);
		}
		break;
	case 8:
	case 16:
		if (vm._gestureRepeats) {
			--vm._gestureRepeats;
			vm._chuckFrame -= 7;
		} else {
			vm._chuckFrame = 0;
		}
		break;
	case 21:
	case 25:
		if (!vm._chuckReverse) {
			if (vm._random.getRandomNumber(14))
				return;
			vm._chuckReverse = vm._chuckFrame == 25 || vm._random.getRandomBit();
		}
		vm._chuckFrame += vm._chuckReverse ? -1 : 1;
		break;
	default:
		if (vm._chuckReverse && vm._chuckFrame == 17) {
			vm._chuckFrame = 0;
			vm._chuckReverse = false;
		} else {
			vm._chuckFrame += vm._chuckReverse ? -1 : 1;
		}
	}
	if (vm._chuckFrame == 2 || vm._chuckFrame == 10)
		vm.playEffect(85 + vm._random.getRandomBit());
}

void Scene2020::advanceFight(RunawayEngine &vm) {
	// The argument continues in the background while Brian is free to move.
	if (vm._corridorDelay)
		--vm._corridorDelay;
	if (vm._fightLine && vm._time - vm._speechStart < vm._audio.lineDuration())
		return;
	if (vm._fightLine == 3) {
		vm.stopFightDialogue();
		return;
	}
	if (!vm._corridorDelay && !vm._npcFrame && (!vm._busy || vm._fightLine) && vm._quicklePhase == RunawayEngine::kQuiet) {
		const int index = vm._audio.findLine(vm.lineId(56, vm._fightLine * 10 + vm._random.getRandomNumber(3)));
		++vm._fightLine;
		if (index < 0 || !vm._audio.playLine(index, vm._subtitle)) {
			vm.stopFightDialogue();
			return;
		}
		vm._speaking = vm._npc = true;
		vm._speechStart = vm._time;
		return;
	}
	switch (vm._npcFrame) {
	case 0:
		if (!vm._random.getRandomNumber(14)) {
			static const byte gestures[] = {1, 48, 15, 0};
			vm._npcFrame = gestures[vm._random.getRandomNumber(3)];
			vm._gestureRepeats = vm._random.getRandomNumber(4);
		}
		break;
	case 14:
	case 47:
	case 52:
		vm._npcFrame = 0;
		break;
	case 39:
		if (vm._gestureRepeats && vm._corridorDelay) {
			--vm._gestureRepeats;
			vm._npcFrame = 20;
		} else {
			vm._npcFrame = 40;
		}
		break;
	default:
		++vm._npcFrame;
	}
}

void Scene2020::faceCorridorSpot(RunawayEngine &vm, byte spot) {
	// Brian must approach the middle of the hall to see objects at the
	// far end. Otherwise he just turns to look at the selected object.
	const bool left = spot == 3 || spot == 16 || spot == 4 || spot == 10;
	const Common::Point pos = vm._state.position;
	if (left && pos.x >= 1335) {
		vm.walkTo(1280, 612, 7);
		return;
	}
	if (!left && spot != 7 && vm._maps[vm._mask[pos.y * vm._background.w + pos.x]] == 1) {
		vm.walkTo(1280, 592, 1);
		return;
	}
	Common::Point target;
	switch (spot) {
	case 3:
	case 16: target = Common::Point(590, 475); break;
	case 4: target = Common::Point(800, 300); break;
	case 5: target = Common::Point(1485, 500); break;
	case 7: target = Common::Point(445, 365); break;
	case 10: target = Common::Point(1120, 520); break;
	case 11: target = Common::Point(1365, 520); break;
	case 12: target = Common::Point(1648, 470); break;
	default: return;
	}
	vm.walkInView(pos, runawayFacingTo(pos, target));
}

void Scene2020::advanceQuickle(RunawayEngine &vm) {
	// Quickle bangs on the door in two groups of four, with a chant between them.
	// During the successful action Brian's blows drive the knocks instead.
	if (vm._quicklePhase == RunawayEngine::kStriking) {
		if (vm._quickleFrame && ++vm._quickleFrame == 8)
			vm._quickleFrame = 0;
		return;
	}
	if (vm._ambientLine >= 0)
		return;
	if (vm._quicklePhase == RunawayEngine::kComplaint) {
		if (vm._busy && vm._state.position == Common::Point(248, 543))
			return;
		vm._quicklePhase = RunawayEngine::kFirstKnocks;
	} else if (vm._quicklePhase == RunawayEngine::kChant) {
		vm._quicklePhase = RunawayEngine::kLastKnocks;
	}
	if (vm._quickleFrame % 8 == 0)
		vm.playEffect(45 + vm._random.getRandomBit());
	if (++vm._quickleFrame < 32)
		return;
	vm._quickleFrame = 0;
	if (vm._quicklePhase == RunawayEngine::kFirstKnocks) {
		vm._quicklePhase = RunawayEngine::kChant;
		// 95.47 has no speech record.
		vm._quickleChant = 40 + vm._random.getRandomNumber(6);
		vm.startAmbientSpeech(95, vm._quickleChant);
	} else {
		vm._quicklePhase = RunawayEngine::kQuiet;
		if (!vm._busy && vm._state.flags[kHospitalPhase] != kMedicated &&
				(vm._state.flags[kHospitalPhase] || !vm._state.flags[kChuckState]) && vm._random.getRandomBit()) {
			vm._npcFrame = 102;
			vm._npcReverse = false;
		}
	}
}

void Scene2020::talkToQuickle(RunawayEngine &vm) {
	if (vm._quicklePhase != RunawayEngine::kQuiet) {
		vm.say(19, 0);
		return;
	}
	vm.walkTo(459, 488, 7);
	vm._quickleChant = 0;
	// State 1 reveals the door. The following eight visits have different question pools.
	byte &state = vm._state.flags[kQuickleState];
	if (state < 2)
		state = 2;
	else if (state < 9)
		++state;
	if (state == 2) {
		vm.say(90, 0);
		vm.say(91, 0, true);
		const int choice = vm.choose({{90, 1}, {92, 0}, {92, 1}});
		if (choice < 0) {
			if (vm.hasRestoredLines(vm.lineId(98, 0)))
				vm.say(98, 0);
			return;
		}
		if (choice == 2) {
			vm.say(93, 1, true);
			return;
		}
		if (choice == 1) {
			vm._quicklePhase = RunawayEngine::kComplaint;
			vm.startAmbientSpeech(93, 0);
			return;
		}
	} else {
		vm.say(90, 1 + vm._random.getRandomNumber(2));
	}
	askQuickle(vm, state - 1);
}

void Scene2020::askQuickle(RunawayEngine &vm, uint visit) {
	Common::Array<byte> groups[] = {{0, 1, 2, 3}, {10, 11, 12, 13}, {20, 21, 22}, {25, 26, 27}, {35}, {36}};
	bool enabled[37] = {};
	auto pick = [&](uint group) {
		Common::Array<byte> &pool = groups[group];
		if (!pool.empty())
			enabled[pool.remove_at(vm._random.getRandomNumber(pool.size() - 1))] = true;
	};
	if (visit <= 2) {
		for (uint i = 0; i < 3; ++i)
			pick(visit - 1);
	} else if (visit == 8) {
		for (uint i = 0; i < 3; ++i)
			pick(vm._random.getRandomNumber(5));
	} else {
		pick(vm._random.getRandomBit());
		if (visit != 5)
			pick(vm._random.getRandomBit());
		if (visit == 3 || visit == 5)
			pick(2);
		if (visit == 4 || visit == 5)
			pick(3);
		if (visit == 6 || visit == 7)
			pick(visit == 6 ? 4 : 5);
	}

	Common::Array<Choice> topics;
	for (uint i = 0; i < ARRAYSIZE(enabled); ++i) {
		if (enabled[i])
			topics.push_back({94, i});
	}
	const uint goodbye = vm._random.getRandomNumber(2);
	topics.push_back(goodbye == 2 ? Choice(92, 1) : Choice(94, 37 + goodbye));
	while (vm.running()) {
		const int choice = vm.choose(topics);
		if (choice < 0) {
			if (vm.hasRestoredLines(vm.lineId(98, 0)))
				vm.say(98, 0);
			return;
		}
		const Choice topic = topics.remove_at(choice);
		if (topic.row == 92 || topic.variant >= 37) {
			vm.say(93, 1, true);
			return;
		}
		// Quickle agrees with Brian on this one and never raises his voice.
		if (topic.variant == 27) {
			vm.say(95, 27, true);
			vm.say(94, 28);
			vm.say(95, 28, true);
			continue;
		}
		vm._quicklePhase = RunawayEngine::kComplaint;
		vm.startAmbientSpeech(95, topic.variant);
		return;
	}
}

void Scene2020::damageRadiator(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (flags[kChuckState] == 1) {
		vm.say(22, 70);
		return;
	}
	if (flags[kChuckState] == 2) {
		vm.inventoryLine(72, 1);
		return;
	}
	const bool distracted = vm._quicklePhase != RunawayEngine::kQuiet;
	vm.walkTo(248, 543, 7);
	if (!flags[kCasinoHatch]) {
		// The original shares this counter with examining Chuck's toolbox.
		byte &tools = flags[kToolboxState];
		vm.say(22, tools < 2 ? tools : vm._random.getRandomNumber(3) != 0);
		if (tools < 2)
			++tools;
		return;
	}
	if (vm._quicklePhase == RunawayEngine::kQuiet || (vm._quicklePhase == RunawayEngine::kComplaint && vm._ambientLine < 0)) {
		if (distracted) {
			vm.say(22, 10 + vm._random.getRandomBit());
			if (vm._quicklePhase == RunawayEngine::kComplaint)
				vm._quicklePhase = RunawayEngine::kFirstKnocks;
		} else if (!flags[kTriedUnmaskedHit]) {
			vm.say(22, 2);
			vm.animate(22, 65, 46);
			vm.animate(22, 47, 53);
			vm._animation = 22;
			vm._frame = 53;
			vm.say(22, 3, true);
			vm.animate(22, 54, 65);
			vm.say(22, 4, true);
			vm.walkInView(vm._state.position, 4);
			vm.say(22, 5);
			flags[kTriedUnmaskedHit] = 1;
		} else {
			vm.say(22, 6);
		}
		return;
	}

	const bool late = vm._quicklePhase != RunawayEngine::kComplaint;
	if (!late)
		vm._quicklePhase = RunawayEngine::kStriking;
	vm.animate(22, 0, 12);
	vm._animation = 22;
	vm._frame = 12;
	if (late) {
		// If he is already finishing the last knocks, Brian asks him to repeat the chant.
		const bool repeat = vm._quicklePhase == RunawayEngine::kLastKnocks || vm._quicklePhase == RunawayEngine::kQuiet;
		while (vm.running() && vm._quicklePhase != RunawayEngine::kQuiet && (repeat || vm._quicklePhase != RunawayEngine::kLastKnocks) && !vm.poll(false))
			vm.tick();
		if (repeat) {
			vm.say(22, 20);
			vm.say(95, vm._quickleChant, true);
		}
	} else if (vm.hasTakenMarker()) {
		while (vm.running() && vm._ambientLine >= 0 && !vm.poll(false))
			vm.tick();
	}
	vm._quicklePhase = RunawayEngine::kStriking;
	vm._quickleFrame = 0;
	vm.animate(22, 13, 48);
	vm._steamFrame = 1;
	vm.animate(22, 49);
	vm.say(22, 30);
	vm.stopAmbientSpeech();
	vm._quicklePhase = RunawayEngine::kQuiet;
	vm._quickleFrame = 0;
	vm.walkTo(798, 496, 1);
	vm.animate(23, 0, 13, 24);
	vm._animation = 23;
	vm._companion = 24;
	vm._frame = 13;
	vm.say(22, 31);
	turnErnie(vm, true);
	vm.say(22, 32, true);
	vm.animate(23, 14, 69, 24);
	flags[kChuckState] = 1;
	vm.enter(kCasino, kWatchRepairs);
}

void Scene2020::talkToChuck(RunawayEngine &vm) {
	byte &talked = vm._state.flags[kTalkedToChuck];
	const uint variant = 2 * (talked < 2 ? talked : MIN<uint>(2, vm._random.getRandomNumber(4)));
	if (talked < 2)
		++talked;
	if (variant == 4) {
		vm.walkInView(vm._state.position, 4);
		vm.say(14, 4);
		return;
	}
	vm.walkTo(353, 527, 5);
	vm.say(14, variant);
	vm.say(14, variant + 1, true);
}

void Scene2020::markPortrait(RunawayEngine &vm) {
	vm.enter(kCorridor, Common::Point(1081, 547), 1);
	vm.animate(43, 0, 48);
	vm._animation = 43;
	vm._frame = 48;
	vm.say(30, 20);
	vm.say(30, 21);
	vm.removeItem(kMarker);
	vm.animate(43, 52);
	vm.playMovie("DATAVB08.000");
	vm.walkTo(1581, 522, 7);
	vm.say(0, 20);
	turnErnie(vm, true);
	vm.say(0, 23, true);
	vm.say(0, 24);
	vm.playMovie("DATAVB09.000");
	vm._state.flags[kChuckState] = 2;
	vm._npcFrame = vm._gestureRepeats = 0;
	vm._corridorDelay = vm._random.getRandomNumberRng(1, 30) * 1000 / RunawayEngine::kChapter2FrameTime;
	if (!vm.loadWalkMap(kScene2020))
		vm.fail("Cannot load the corridor map after the fight");
	vm._state.position = Common::Point(1493, 496);
	vm._state.facing = 3;
	vm._walk.reset(vm._state.position);
	vm.updateCamera();
	vm.animate(49);
}

void Scene2020::takeTools(RunawayEngine &vm) {
	byte &tools = vm._state.flags[kToolboxState];
	if (vm._state.flags[kChuckState] != 2) {
		faceCorridorSpot(vm, 7);
		if (!tools)
			vm.say(26, 0);
		if (tools < 3)
			vm.walkInView(vm._state.position, 4);
		vm.say(27, tools < 3 ? 0 : 10);
		tools = 3;
		return;
	}
	vm.walkTo(288, 588, 7);
	if (!tools)
		vm.say(26, 0);
	vm.animate(46, 0, 30);
	vm.take(kPlans, vm.lineId(27, 20));
	vm.take(kFlashlight, vm.lineId(27, 21));
	vm.animate(46, 33, 64);
	vm.finishChapter2();
}

void Scene2020::talkToErnie(RunawayEngine &vm) {
	vm.walkTo(1581, 522, 7);
	vm._ambientVoice.stop();
	byte &ernie = vm._state.flags[kErnieState];
	vm._npcFrame = 0;
	vm._npcReverse = false;
	if (!vm._demo && !ernie) {
		vm.say(80, 0);
		vm.say(81, 0, true);
		turnErnie(vm, true);
		vm.say(81, 1, true);
		vm.say(80, 2);
		turnErnie(vm, false);
		vm.say(81, 2, true);
		vm.say(81, 3, true);
	} else {
		const bool shortGreeting = vm._random.getRandomBit();
		vm.say(80, shortGreeting && vm.hasRestoredLines(vm.lineId(80, 5)) ? 5 : 0);
		vm.say(81, shortGreeting ? 5 : 3, true);
	}
	if (!ernie)
		ernie = 1;
	byte *flags = vm._state.flags;
	Common::Array<Choice> options = {{82, 0}};
	if (flags[kHospitalPhase]) {
		if (!flags[kAskedErnieChuck] || !flags[kSeenOffice])
			options.push_back({82, 20});
		if (flags[kSeenOffice] && flags[kVacuumState] != 2)
			options.push_back({82, 22});
		if (flags[kVacuumState] == 2)
			options.push_back({82, flags[kAskedOfficeColor] ? 25u : 24u});
		options.push_back({82, 34 + vm._random.getRandomBit()});
	} else {
		options.push_back({82, ernie == 2 ? 12u : 10u});
		options.push_back({82, vm._random.getRandomBit() ? 32u : 30u});
	}
	options.push_back({82, 40 + vm._random.getRandomBit()});
	while (vm.running()) {
		const int choice = vm.choose(options);
		if (choice < 0) {
			vm.say(88, 0);
			vm.say(89, 0, true);
			break;
		}
		const uint variant = options[choice].variant;
		options.remove_at(choice);
		if (variant != 12 && variant != 20 && variant != 22)
			vm.say(83, variant, true);
		if (variant >= 40)
			break;
		switch (variant) {
		case 0:
			askAboutPatients(vm);
			break;
		case 10:
			turnErnie(vm, false);
			vm.say(83, 11, true);
			ernie = 2;
			break;
		case 12: {
			const uint roll = vm._random.getRandomNumber(6);
			vm.say(83, roll < 6 ? 12 + roll / 2 : 11, true);
			break;
		}
		case 20:
			if (!flags[kAskedErnieChuck]) {
				vm.say(83, 20, true);
				vm.say(82, 21);
				flags[kAskedErnieChuck] = 1;
			}
			vm.say(83, 21, true);
			break;
		case 22:
			if (!flags[kAskedErnieBennett] || vm._random.getRandomNumber(9) < 3)
				vm.say(83, 22, true);
			flags[kAskedErnieBennett] = 1;
			vm.say(83, 23, true);
			break;
		case 24:
			flags[kAskedOfficeColor] = 1;
			if (vm.choose({{84, 10}, {84, 11}, {84, 12}, {84, 13}}) >= 0)
				vm.say(85, 13, true);
			break;
		case 30:
		case 32:
			vm.say(83, variant + 1, true);
			break;
		}
	}
	turnErnie(vm, false);
}

void Scene2020::askAboutPatients(RunawayEngine &vm) {
	int group = vm.choose({{84, 0}, {84, 1}, {84, 2}});
	if (group < 0 || group == 2)
		return;
	vm.say(85, 0, true);

	// Only a selection of staff and patients is offered in each conversation.
	Common::Array<Choice> topics[2];
	topics[0] = {{86, 0}, {86, 3}, {86, 4 + vm._random.getRandomNumber(2)}};
	topics[1] = {{86, 20}, {86, 21}};
	if (vm._state.flags[kBedroomState])
		topics[1].push_back({86, 22});
	if (vm._state.flags[kSeenRoom302])
		topics[1].push_back({86, 26});
	topics[group].push_back({86, group ? 28u : 7u});
	for (auto &list : topics)
		list.push_back({86, 8});
	while (vm.running()) {
		const int choice = vm.choose(topics[group]);
		if (choice < 0)
			return;
		const uint variant = topics[group].remove_at(choice).variant;
		if (variant == 0) {
			byte &doctors = vm._state.flags[kAskedDoctors];
			vm.say(87, doctors < 2 ? ++doctors : 1 + vm._random.getRandomBit(), true);
		} else {
			vm.say(87, variant, true);
		}
		if (variant == 8)
			return;
		if (variant == 3 || variant == 5) {
			vm._npcFrame = 189;
			vm.say(83, 26, true);
			turnErnie(vm, false);
		}
		if (variant == 7 || variant == 28)
			group = 1 - group;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
