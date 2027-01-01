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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene2100 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return (animation == 14 && frame == 59) || animation == 16; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void turnAround(RunawayEngine &vm, Common::Point target) const override { switchView(vm, target); }
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	void changeView(RunawayEngine &vm) const override { switchView(vm); }
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 12 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 7 || spot == 8 || spot == 11 || spot == 36; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	int musicTrack(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void nextMime(RunawayEngine &vm);
	static void guessMovie(RunawayEngine &vm);
	static void switchView(RunawayEngine &vm, Common::Point target = Common::Point());
	static void useInBedroom(RunawayEngine &vm, byte spot, byte item);
	static byte bedroomCommand(const RunawayEngine &vm, byte spot);
	static void tryHatch(RunawayEngine &vm);
	static void talkToMarcelo(RunawayEngine &vm);
	static int chooseMarcelo(RunawayEngine &vm, Common::Array<Choice> &options);
	static bool askAboutAct(RunawayEngine &vm);
	static bool askAboutFlower(RunawayEngine &vm);
	static void useOnMarcelo(RunawayEngine &vm, byte item);
	static void performAct(RunawayEngine &vm, uint row);
	static void openCasino(RunawayEngine &vm, uint row);
};

static const Scene2100 kBedroomScene;

// The demo loads B90 for Marcelo's room, but its captions and dialogue still use room 10.
const Room kScene2100 = {kBedroom, 1280, 1440, 31, "RESOURCE.B10", 0, 1, 3, kBedroomScene};
const Room kDemoBedroom = {kBedroom, 1280, 1440, 20, "RESOURCE.B90", 0, 1, 3, kBedroomScene};

static const byte kMimeFrames[] = {26, 26, 21, 21, 38, 15, 24, 21, 18, 25, 30};
static const byte kMimePoses[] = {14, 15, 8, 12, 12, 7, 10, 11, 9, 13, 13};

void Scene2100::enter(RunawayEngine &vm, uint) const {
	byte *flags = vm._state.flags;
	if (!flags[kBedroomState]) {
		flags[kBedroomState] = kEnteredBedroom;
		vm.enter(kBedroom, Common::Point(523, 535), 7);
		vm.playMovie("DATAVB04.000");
		vm.animate(12);
		vm.take(kFlower, vm.lineId(90, 4));
		vm.say(90, 5);
		vm.say(91, 5, true);
	} else {
		vm.enter(kBedroom, Common::Point(727, 1262), 4);
		if (!flags[kCasinoUnlocked]) {
			static const byte poses[] = {10, 20, 81, 91, 116, 120, 118};
			vm._npcFrame = poses[vm._random.getRandomNumber(ARRAYSIZE(poses) - 1)];
		}
		vm.animate(8);
		if (flags[kHospitalPhase] && flags[kBedroomState] == kEnteredBedroom) {
			vm.walkTo(570, 1356, 7);
			vm.say(0, 0);
			flags[kBedroomState] = kIntroducedMime;
		}
	}
}

void Scene2100::advance(RunawayEngine &vm, bool idle) const {
	if (idle)
		vm.advancePlayerIdle();
	if (vm._state.flags[kHospitalPhase]) {
		const byte mime = vm._state.flags[kMime];
		if (vm._npcFrame < kMimePoses[mime] || mime == 2 || mime == 3 || mime == 4 || mime == 7 || mime == 9)
			vm._npcFrame = (vm._npcFrame + 1) % kMimeFrames[mime];
		return;
	}
	if (!vm._demo && vm._state.flags[kCasinoUnlocked]) {
		if (vm._npcFrame == 0 && vm._random.getRandomNumber(24))
			return;
		if (vm._npcFrame == 20 && vm._ambientVoice.isPlaying())
			return;
		if (vm._npcFrame == 12)
			vm._audio.play(vm.soundBank(), 190 + vm._random.getRandomNumber(4), Audio::Mixer::kSFXSoundType, vm._ambientVoice, vm._camera.y ? 80 : 160);
		if (vm._npcFrame == 21)
			vm.playEffect(195 + vm._random.getRandomNumber(3));
		vm._npcFrame = (vm._npcFrame + 1) % 35;
		return;
	}

	// Both views use the same timeline. End each gesture at a pose from
	// which Marcelo can start another gesture or return to the poster.
	switch (vm._npcFrame) {
	case 0:
		if (vm._state.flags[kMarceloState] == kOffendedMarcelo)
			vm._npcFrame = 178;
		else if (!vm._choices.empty())
			vm._npcFrame = 155;
		else if (!vm._busy)
			vm._npcFrame = 1;
		break;
	case 10: {
		const uint roll = vm._random.getRandomNumber(99);
		if (vm._busy || roll >= 45)
			vm._npcFrame = 278;
		else if (roll < 16)
			vm._npcFrame = roll < 8 ? 11 : 40;
		else if (roll < 20)
			vm._npcFrame = 48;
		else
			vm._npcFrame = roll < 35 ? 75 : 107;
		break;
	}
	case 20:
		if (vm._busy || !vm._random.getRandomNumber(4))
			++vm._npcFrame;
		break;
	case 38:
	case 73:
	case 105:
		vm._npcFrame = 10;
		break;
	case 45:
		vm._npcFrame = 20;
		break;
	case 81: {
		const uint roll = vm._random.getRandomNumber(99);
		if (vm._busy || roll < 10)
			vm._npcFrame = 103;
		else if (roll < 25)
			vm._npcFrame = 82;
		break;
	}
	case 91: {
		const uint roll = vm._random.getRandomNumber(99);
		if (vm._busy || roll < 20)
			vm._npcFrame = 100;
		else if (roll < 25)
			vm._npcFrame = 92;
		break;
	}
	case 98:
		vm._npcFrame = 91;
		break;
	case 101:
		vm._npcFrame = 81;
		break;
	case 107:
		vm._npcFrame = vm._npcReverse ? 10 : 108;
		vm._npcReverse = false;
		break;
	case 116: {
		const uint roll = vm._random.getRandomNumber(99);
		if (vm._busy) {
			vm._npcFrame = 123;
		} else if (roll < 10) {
			vm._npcReverse = true;
			vm._npcFrame = 115;
		} else if (roll < 14) {
			vm._npcFrame = roll < 12 ? 117 : 121;
		}
		break;
	}
	case 117:
	case 121:
		vm._npcFrame = vm._npcReverse ? 116 : vm._npcFrame == 117 ? 118 : 120;
		vm._npcReverse = false;
		break;
	case 118:
	case 120: {
		const uint roll = vm._random.getRandomNumber(99);
		if (vm._busy || roll < 4) {
			vm._npcReverse = true;
			vm._npcFrame = vm._npcFrame == 118 ? 117 : 121;
		} else if (roll < 6) {
			vm._npcReverse = vm._npcFrame == 120;
			vm._npcFrame = 119;
		}
		break;
	}
	case 119:
		vm._npcFrame = vm._npcReverse ? 118 : 120;
		vm._npcReverse = false;
		break;
	case 155:
		if (vm._npcReverse) {
			vm._npcReverse = false;
			vm._npcFrame = 0;
		} else {
			++vm._npcFrame;
		}
		break;
	case 176:
		if (vm._state.flags[kMarceloState] == kOffendedMarcelo) {
			vm._npcFrame = 178;
		} else if (!vm._choices.empty()) {
			vm._npcFrame = 162;
		} else {
			vm._npcReverse = true;
			vm._npcFrame = 161;
		}
		break;
	case 185:
		if (vm._state.flags[kMarceloState] != kOffendedMarcelo)
			vm._npcFrame = 233;
		else
			vm._npcFrame = vm._speaking && vm._npc ? 186 : 205;
		break;
	case 203:
	case 224:
		vm._npcFrame = 185;
		break;
	case 137:
	case 240:
	case 284:
		vm._npcFrame = 0;
		break;
	default:
		if (vm._npcReverse)
			--vm._npcFrame;
		else
			++vm._npcFrame;
	}
}

void Scene2100::draw(RunawayEngine &vm) const {
	if (vm._camera.y)
		vm.drawAnimation(6, vm._animation == 7 ? MIN<uint>(vm._frame, 22) : vm._animation == 8 ? 23 + MIN<uint>(vm._frame, 20) : 43);
	uint frame = vm._npcFrame;
	if (vm._speaking && vm._npc && vm._state.flags[kMarceloState] != kOffendedMarcelo) {
		const uint mouth = vm.mouthFrame();
		frame = mouth == 0 ? 0 : mouth == 1 ? 286 : 136 + mouth;
	}
	const bool miming = vm._state.flags[kHospitalPhase] != kFirstVisit;
	const bool asleep = !miming && !vm._demo && vm._state.flags[kCasinoUnlocked];
	if (miming) {
		if (vm._camera.y)
			vm.drawAnimation(18 + vm._state.flags[kMime], vm._animation >= 18 ? vm._frame : vm._npcFrame);
	} else if (asleep) {
		if (!vm._camera.y)
			vm.drawAnimation(29, frame);
	} else {
		vm.drawAnimation(vm._camera.y ? 10 : 9, frame);
	}
	if (vm._demo && !vm._camera.y && vm.hasItem(kClips))
		vm.drawAnimation(17, 0);
	if (miming && vm._animation >= 18)
		vm.drawPlayer();
	else
		vm.drawActor(vm._companion != 18);
	vm.drawAnimation(vm._camera.y ? 4 : 5, 0, true);
	if (asleep && vm._camera.y)
		vm.drawAnimation(30, 0);
	if (vm._demo && !vm._camera.y)
		vm.drawAnimation(18, vm._companion == 18 ? vm._frame : vm._state.flags[kCutElastics] ? 45 : 0);
}

float Scene2100::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < RunawayEngine::kHeight)
		scale = -0.152f * pos.x + 1.2334f * pos.y + 340.71f;
	else
		scale = MIN(1000.0f, 3.1818f * pos.y - 3298.64f);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene2100::resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const {
	// Walking into either foreground strip reverses the camera.
	if (zone == (vm._camera.y ? 5 : 4) || pos.y - vm._camera.y >= RunawayEngine::kHeight - 38)
		return RunawayEngine::kTurnAround;
	if (!vm._demo) {
		// After the performance Marcelo is asleep in the other bed.
		const bool asleep = !vm._state.flags[kHospitalPhase] && vm._state.flags[kCasinoUnlocked];
		const bool miming = vm._state.flags[kHospitalPhase] != kFirstVisit;
		if (miming && spot >= 26 && spot <= 31 && vm._state.flags[kMime] != 4 && vm._state.flags[kMime] != 7)
			return 26;
		switch (spot) {
		case 1:
		case 22:
		case 23: if (asleep || miming) return 0; break;
		case 13:
		case 14: if (asleep || miming) return 11; break;
		case 21: if (asleep || miming) return 5; break;
		case 24:
		case 25: if (asleep || miming) return 18; break;
		case 17:
		case 26: return miming ? spot : 0;
		case 27: return 0;
		case 28: return 15;
		case 29: return miming ? 26 : 19;
		case 30: return 19;
		case 31: return miming ? 26 : 16;
		case 32: return asleep ? 27 : 4;
		case 33: return asleep ? 27 : 5;
		case 34: return asleep ? 27 : 8;
		case 35: return asleep ? 27 : 0;
		default: break;
		}
	}
	// Marcelo uncovers parts of the poster and the wardrobe as he sits.
	const bool seated = vm._npcFrame >= 116 && vm._npcFrame <= 121;
	switch (spot) {
	case 10: return 18;
	case 13: return seated ? 11 : 1;
	case 14:
	case 21: return 1;
	case 23: return seated ? 0 : 22;
	case 24: return 22;
	case 25: return seated ? 18 : 22;
	case 29: return 19;
	default: break;
	}
	return spot;
}

void Scene2100::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	if (item) {
		useInBedroom(vm, spot, item);
		return;
	}
	const bool look = verb == kLook;
	byte *flags = vm._state.flags;
	const uint roll = vm._random.getRandomNumber(99);
	switch (spot) {
	case 17: // Inspect Marcelo's imaginary basket or toss a coin.
		if (look && flags[kSeenBasketInBedroom]) {
			vm.say(37, vm._random.getRandomBit());
		} else {
			vm.walkTo(570, 1356, 7);
			vm.animate(17);
			vm.say(38, 0);
			nextMime(vm);
			flags[kSeenBasketInBedroom] = 1;
		}
		break;
	case 26: // Watch Marcelo's charades or guess the movie.
		if (look) {
			if (!flags[kSeenMime]) {
				vm.say(8, 0);
				flags[kSeenMime] = 1;
			} else if (vm._restoredContent && flags[kOfferedBox]) {
				static const byte variants[] = {0, 1, 3, 4};
				vm.say(8, variants[roll / 25]);
			} else {
				vm.say(8, roll < 35 ? 0 : roll < 65 ? 1 : 3);
			}
		} else {
			vm.say(79, !flags[kGuessedMovie] || roll < 35 ? 0 : roll < 65 ? 1 : 2);
			flags[kGuessedMovie] = 1;
			guessMovie(vm);
		}
		break;
	case 27: { // Look at or talk to the sleeping Marcelo.
		byte &count = flags[look ? kSeenSleepingMarcelo : kTalkedToSleepingMarcelo];
		vm.say(look ? 58 : 59, count < 2 ? count : vm._random.getRandomBit());
		if (count < 2)
			++count;
		break;
	}
	case 1: // Look at or talk to Marcelo.
	case 22: // Look at or talk to Marcelo from the other view.
		if (look) {
			if (flags[kMarceloState] == kOffendedMarcelo)
				vm.say(3, 4);
			else if (flags[kOfferedBox] || flags[kOfferedBraces])
				vm.say(3, flags[kOfferedBox] ? 2 : 3);
			else if (flags[kSeenMarcelo] < 2)
				vm.say(3, flags[kSeenMarcelo]++);
			else
				vm.say(3, vm._random.getRandomBit());
		} else {
			vm.walkTo(523, 535, 7);
			talkToMarcelo(vm);
		}
		break;
	case 2: // Inspect or lift the pillow to find the machete and mints.
		if (look) {
			if (vm._demo) {
				vm.say(13, vm.hasItem(kMachete) ? 11 : 10);
			} else if (!vm.hasItem(kMachete) || !flags[kRecreationState]) {
				vm.say(13, vm.hasItem(kMachete));
			} else if (flags[kAskedMickey]) {
				vm.say(13, vm._restoredContent && flags[kKnowsPill] ? 5 : 3);
			} else {
				vm.say(13, flags[kSeenMachetePillow] && roll >= 60 ? 2 : 1);
				flags[kSeenMachetePillow] = 1;
			}
			flags[kCheckedPillow] = 1;
		} else if (!vm.hasItem(kMachete)) {
			if (!vm._demo) {
				if (!flags[kCheckedPillow])
					vm.say(13, 0);
				vm.say(14, flags[kCheckedPillow] ? 1 : flags[kRecreationState] ? 5 : 0);
			}
			vm.walkTo(963, 410, 1);
			vm._music.pause(true);
			if (vm._demo) {
				vm.playMusicCue(12);
				vm.animate(13, 0, 30);
			} else {
				vm.animate(13, 0, 40);
				vm.playMusicCue(12);
				vm.animate(13, 41, -1, -1, vm.lineId(14, 2));
			}
			vm.take(kMachete, vm._demo ? vm.lineId(13, 11) : vm.lineId(14, flags[kRecreationState] ? 6 : 3));
			vm._musicCue.stop();
			vm._music.pause(false);
			if (!vm._demo)
				vm.take(kMints, vm.lineId(14, flags[kRecreationState] ? 7 : 4));
		} else {
			vm.say(14, vm._demo ? 11 + vm._random.getRandomBit() : roll < 40 ? 10 : roll < 80 ? 11 : 12);
		}
		break;
	case 3: // Inspect, make or lie on the bed.
		if (look)
			vm.say(15, roll < 30 ? 0 : roll < 60 ? 1 : roll < 80 ? 2 : 3);
		else
			vm.say(16, flags[kBedAction]);
		break;
	case 4: // Inspect, lift or take the other pillow.
		if (look) {
			if (flags[kSeenPillow] < 2)
				vm.say(17, flags[kSeenPillow]++);
			else
				vm.say(17, roll < 70 ? 0 : 1);
		} else {
			byte &action = flags[kTriedPillow];
			vm.say(18, action % 3);
			action = action < 2 ? action + 1 : roll < 30 ? 3 : roll < 70 ? 4 : 5;
		}
		break;
	case 5: // Inspect the other bed or take a nap.
		if (look)
			vm.say(19, vm._random.getRandomBit());
		else if (roll < 80)
			vm.say(16, roll < 40 ? 0 : 1);
		else
			vm.say(20, 0);
		break;
	case 6: // Look out of or open the window.
		if (look) {
			vm.say(33, !flags[kSeenWindow] || roll < 30 ? 0 : roll < 70 ? 1 : 2);
			flags[kSeenWindow] = 1;
		} else if (!flags[kOpenedWindow]) {
			vm.say(34, 0);
			vm.say(34, 1);
			flags[kOpenedWindow] = 1;
		} else {
			if (roll < 50)
				vm.say(34, 0);
			vm.say(34, 1 + vm._random.getRandomBit());
		}
		break;
	case 7: // Search the shelves for paper clips.
		if (look) {
			if (vm._demo && vm._restoredContent)
				vm.say(21, vm._random.getRandomNumber(2));
			else if (vm._demo || flags[kHospitalPhase])
				vm.say(21, 1 + vm._random.getRandomBit());
			else
				vm.say(21, flags[kSeenBedroomShelves] && roll >= 50);
			flags[kSeenBedroomShelves] = 1;
		} else if (vm._demo && !vm.hasItem(kClips)) {
			vm.say(22, 20);
			vm.walkTo(963, 410, 1);
			vm.reachForItem(false);
			vm.take(kClips, vm.lineId(22, 21));
			vm.reachForItem(true);
		} else if (vm.useFullHospitalActions()) {
			// The original never sets the flag that enables the reply about real boxes.
			vm.say(22, vm._restoredContent || flags[kHospitalPhase] ? roll / 25 : roll < 40 ? 1 : roll < 70 ? 2 : 3);
		} else {
			vm.say(22, 3);
		}
		break;
	case 8: // Inspect or search the other shelves.
		vm.say(look ? 23 : 24, look ? (roll < 30 ? 0 : roll < 60 ? 1 : 2) : vm._random.getRandomBit());
		break;
	case 9: // Inspect or move Marcelo's desk and search it for markers or a book.
	case 16: { // Inspect, move or search Brian's desk.
		const bool marcelo = spot == 9;
		byte &action = flags[marcelo ? kMarceloTableAction : kBedroomTableAction];
		if (look) {
			vm.say(marcelo ? 27 : 25, vm._random.getRandomNumber(2));
		} else if (!flags[kCasinoUnlocked]) {
			if (action == 1 && (!marcelo || !flags[kTriedHatch]))
				vm.speak(flags[kTriedHatch] ? 1024000 : 1023000);
			else if (marcelo && flags[kTriedHatch] && action == 2)
				vm.say(27, 1);
			else
				vm.say(26, flags[kTriedHatch]);
			if (!action)
				action = 1;
		} else if (!marcelo) {
			static const uint32 replies[] = {21026020, 21026000, 1023000, 1024000, 21026020};
			vm.speak(replies[action]);
			if (!action)
				action = 1;
		} else if (!vm.hasItem(kPen)) {
			static const uint32 replies[] = {21027010, 21026000, 1023000};
			vm.speak(replies[action]);
		} else {
			byte &book = flags[kMarceloBookAction];
			if (!book || book == 3)
				vm.say(28, 0);
			else
				vm.speak(book == 1 ? 1023000 : 1024000);
			if (!book)
				book = 1;
		}
		break;
	}
	case 11: // Inspect or take the poster.
		if (!look) {
			vm.say(36, vm._random.getRandomNumber(1));
		} else if (!flags[kSeenPoster]) {
			vm.say(35, 0);
			vm.say(35, 1);
			flags[kSeenPoster] = 1;
		} else {
			if (vm._random.getRandomBit())
				vm.say(35, 0);
			vm.say(35, roll < 50 ? 1 : roll < 75 ? 2 : 3);
		}
		break;
	case 12: // Look into or enter the hallway.
		if (look) {
			vm.say(2, vm._random.getRandomNumber(1));
		} else {
			vm.walkTo(727, 1262, 0);
			vm.animate(7);
			vm.enter(kCorridor, Common::Point(324, 520), 3);
			vm.animate(6, 0, 13, 7);
		}
		break;
	case 15: // Inspect or open the vent.
		if (look) {
			if (!flags[kTriedHatch])
				vm.say(11, flags[kSeenHatch]);
			else if (vm._demo && vm._restoredContent && !flags[kAskedGabboHatch])
				vm.say(11, 2);
			else if (!flags[kCasinoUnlocked])
				vm.say(11, 2 + vm._random.getRandomBit());
			else
				vm.say(11, roll < 33 ? 4 : roll < 66 ? 5 : 6);
			flags[kSeenHatch] = 1;
		} else {
			tryHatch(vm);
		}
		break;
	case 18: // Inspect, open or move the cabinet.
		if (!look) {
			vm.say(32, flags[kTriedHatch] && !flags[kCasinoUnlocked] ? 0 : 1 + flags[kWardrobeAction]);
		} else if (roll < 40) {
			vm.say(29, 3);
		} else {
			vm.say(31, 0);
		}
		break;
	case 19: // Inspect, move or open the other cabinet.
		if (flags[kTriedHatch] && !flags[kCasinoUnlocked]) {
			if (look) {
				vm.say(29, flags[kSeenWardrobe] ? vm._random.getRandomBit() : 0);
				flags[kSeenWardrobe] = 1;
			} else {
				vm.say(30, vm._random.getRandomBit());
			}
		} else if (look) {
			vm.say(29, 2 + vm._random.getRandomBit());
		} else if (!flags[kWardrobeAction]) {
			vm.speak(1014000 + 10 * vm._random.getRandomBit());
		} else {
			vm.say(30, 2);
		}
		break;
	case 20: // Inspect or operate the radiator.
		vm.radiatorAction(look);
		break;
	case 36: // Inspect or take the suitcase.
		if (!look) {
			vm.say(63, 10 + vm._random.getRandomNumber(1));
		} else if (flags[kCutElastics] || (flags[kSeenSuitcase] && roll >= 50)) {
			vm.say(62, 1);
			vm.walkInView(vm._state.position, 4);
			vm.say(62, 2);
		} else {
			vm.say(62, 0);
			flags[kSeenSuitcase] = 1;
		}
		break;
	default:
		vm.refuse();
	}
}

Verb Scene2100::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && (spot == 1 || spot == 22 || spot == 26 || spot == 27))
		return kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

void Scene2100::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	flags[kBedAction] = (flags[kBedAction] + 1 + vm._random.getRandomBit()) % 3;
	if (!flags[kTriedHatch] || flags[kCasinoUnlocked])
		flags[kWardrobeAction] ^= 1;

	// Both tables initially offer "move". The alternatives depend on
	// whether Brian still needs a way up to the ventilation hatch.
	byte &table = flags[kBedroomTableAction];
	byte &marcelo = flags[kMarceloTableAction];
	if (!flags[kCasinoUnlocked]) {
		if (table)
			table = table == 1 ? 2 : 1;
		if (marcelo)
			marcelo = marcelo == 1 ? 2 : 1;
	} else {
		if (table)
			table = 1 + (table + vm._random.getRandomNumber(2)) % 4;
		if (!vm.hasItem(kPen)) {
			const uint roll = vm._random.getRandomNumber(99);
			marcelo = roll < 40 ? 0 : roll < 80 ? 1 : 2;
		} else if (flags[kMarceloBookAction]) {
			flags[kMarceloBookAction] = 1 + (flags[kMarceloBookAction] + vm._random.getRandomBit()) % 3;
		}
	}
}

ActionCaption Scene2100::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	uint action = verb;
	uint id = spot;
	if (verb == kUse) {
		id = bedroomCommand(vm, spot);
		// The US release leaves the marker command blank and supplies it at 27.
		if (id == 35 && vm._strings.caption(2, roomNumber(kBedroom), id, verb).empty())
			id = 27;
	}
	if (spot == 26 && verb == kLook)
		action = kUse;
	return ActionCaption(id, action);
}

ItemCaption Scene2100::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	// Object 21 holds the generic item commands for Marcelo's room.
	uint action = 0;
	switch (spot) {
	case 1: // Give an item to Marcelo.
	case 22: // Give an item to Marcelo from the other view.
	case 26: // Offer an item during charades.
	case 27: // Give an item to Marcelo in bed or use the machete.
		if (custom.empty())
			action = 14;
		break;
	case 2: // Hide an item under the pillow.
	case 4: // Hide an item under the other pillow.
		action = 5;
		break;
	case 3: // Leave an item on the bed.
	case 5: // Leave an item on the other bed.
		action = 3;
		break;
	case 6: // Throw an item out of the window.
		action = 10;
		break;
	case 7: // Leave an item on the shelves.
	case 8: // Leave an item on the other shelves.
		action = 4;
		break;
	case 9: // Leave an item on Marcelo's desk.
	case 16: // Leave an item on Brian's desk.
		action = 2;
		break;
	case 11: // Draw on the poster with the pen or marker.
		if (item == kPen)
			custom = vm._strings.caption(3, roomNumber(kBedroom), 11, kMarker);
		break;
	case 12: // Throw an item into the hallway.
		action = 12;
		break;
	case 15: // Throw an item through the air vent.
		action = 11;
		break;
	case 17: // Throw an item into Marcelo's imaginary basket.
		if (item != kChips)
			action = 13;
		break;
	case 20: // Damage the radiator or destroy another one.
		if (canDamageRadiator(item))
			custom = vm._strings.caption(3, roomNumber(kBedroom), vm._state.flags[kChuckState] ? 21 : 20, kWeight);
		break;
	case 18: // Put an item in the cabinet.
	case 19: // Put an item in the other cabinet.
		action = 1;
		break;
	case 36: // Cut the straps while they are still on the suitcase.
		if (vm._state.flags[kCutElastics])
			custom.clear();
		break;
	}
	if (action)
		custom = vm._strings.caption(3, roomNumber(kBedroom), 21, action);
	return custom;
}

void Scene2100::startRoomSound(RunawayEngine &vm) const {
	if (!vm._demo) {
		vm._audio.play(vm.soundBank(), 1, Audio::Mixer::kSFXSoundType, vm._ambience[0], 95, true);
		vm._audio.play(vm.soundBank(), 0, Audio::Mixer::kSFXSoundType, vm._ambience[1], 70, true);
	}
}

int Scene2100::musicTrack(RunawayEngine &vm) const {
	if (vm._animation == 16)
		return -1;
	return 8 + vm._random.getRandomNumber(1);
}

void Scene2100::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{7, 7, 77}, {7, 11, 0}, {7, 19, 0},
		{7, 22, 0}, {8, 4, 78}, {8, 5, 0},
		{8, 11, 0}, {8, 15, 0}, {12, 5, 0},
		{13, 10, 0}, {13, 20, 95}, {14, 9, 96},
		{14, 16, 97}, {14, 25, 98}, {14, 54, 97},
		{14, 55, 96}, {14, 82, 96}, {14, 85, 97},
		{15, 1, 0}, {15, 2, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene2100::nextMime(RunawayEngine &vm) {
	byte &mime = vm._state.flags[kMime];
	vm.animate(18 + mime, vm._npcFrame);
	if (mime == 10)
		vm._state.flags[kPlayedMimes] = 1;
	mime = vm._state.flags[kPlayedMimes] ? vm._random.getRandomNumber(10) : mime + 1;
	vm._npcFrame = 0;
}

void Scene2100::guessMovie(RunawayEngine &vm) {
	static const byte answers[] = {3, 0, 1, 4, 6, 0, 3, 1, 2, 2, 0};
	while (vm.running()) {
		const uint mime = vm._state.flags[kMime];
		const byte answer = answers[mime];
		const uint row = 80 + mime / 10;
		const uint first = 10 * (mime % 10);
		Common::Array<Choice> guesses;
		for (uint i = 0; i < 8; ++i) {
			if (i != answer)
				guesses.push_back({row, first + i});
		}
		while (guesses.size() > 4)
			guesses.remove_at(vm._random.getRandomNumber(guesses.size() - 1));
		uint index = 0;
		while (index < guesses.size() && guesses[index].variant < first + answer)
			++index;
		guesses.insert_at(index, {row, first + answer});
		guesses.push_back({row, first + 8});
		bool correct = false;
		while (vm.running() && !correct) {
			const int guess = vm.chooseTopic(guesses);
			if (guess < 0 || (uint)guess == first + 8)
				return;
			correct = (uint)guess == first + answer;
		}
		nextMime(vm);
	}
}

void Scene2100::switchView(RunawayEngine &vm, Common::Point target) {
	// The views are stacked vertically. The two edges of each crossing
	// strip correspond to the opposite ends of the strip in the other view.
	const bool reverse = vm._camera.y != 0;
	const int zone = reverse ? 5 : 4;
	if (target == Common::Point() || vm._maps[vm._mask[target.y * vm._background.w + target.x]] != zone)
		target = reverse ? Common::Point(710, 1375) : Common::Point(475, 585);
	vm.walkInView(target, reverse ? 4 : 3);
	if (reverse) {
		const int dx = CLIP<int>(vm._state.position.x - 513, 0, 391);
		vm._state.position = Common::Point(583 - dx * 61 / 391, 569 - dx * 33 / 391);
		vm._camera.y = 0;
	} else {
		const int dx = CLIP<int>(vm._state.position.x - 439, 0, 75);
		vm._state.position = Common::Point(893 - dx * 334 / 75, 1342 - dx * 22 / 75);
		vm._camera.y = RunawayEngine::kHeight;
	}
	static const byte facing[] = {5, 5, 7, 0, 1, 3, 3, 4};
	vm._state.facing = facing[vm._state.facing];
	vm._walk.reset(vm._state.position);
}

void Scene2100::useInBedroom(RunawayEngine &vm, byte spot, byte item) {
	switch (spot) {
	case 17: // Throw an item into Marcelo's imaginary basket.
		if (item == kChips) {
			// The original plays the paper clip descriptions (row 8).
			vm.inventoryLine(vm._restoredContent ? 78 : 8, vm._random.getRandomBit());
		} else {
			vm.say(54, 0);
		}
		break;
	case 1: // Give an item to Marcelo.
	case 22: // Offer Marcelo the box or braces.
		if (vm._restoredContent && item == kClips && !vm._state.flags[kMadeBraces] &&
				vm._state.flags[kMarceloState] != kOffendedMarcelo)
			// Offer Marcelo the paper clips before making the braces.
			vm.say(57, 0);
		else if (spot == 1 || item == kBox || item == kElastics)
			useOnMarcelo(vm, item);
		else
			vm.refuse();
		break;
	case 2: // Hide an item under the pillow.
	case 4: // Hide an item under the other pillow.
		// The original sets the shelf actions twice, leaving the "keep it on me" reply unused.
		if (vm._restoredContent)
			vm.inventoryLine(77, 3);
		else
			vm.refuse();
		break;
	case 3: // Leave an item on the bed.
	case 5: // Leave an item on the other bed.
	case 7: // Leave an item on the shelves.
	case 8: // Leave an item on the other shelves.
	case 9: // Leave an item on Marcelo's desk.
	case 16: // Leave an item on Brian's desk.
		if ((spot == 7 || spot == 8) && (item == kFlower || item == kBox)) {
			// Try to leave the flower or box on the shelves.
			vm.refuse();
		} else if (item == kFlower || item == kBox) { // Set the flower or box on a bed or desk.
			vm.speak(277000);
			vm.walkInView(vm._state.position, 4);
			vm.speak(277010);
		} else {
			vm.speak(vm._state.flags[kPutDownItem] && vm._random.getRandomBit() ? 1017000 : 277000);
			vm._state.flags[kPutDownItem] = 1;
		}
		break;
	case 6: // Throw an item out of the window.
		vm.speak(277020);
		break;
	case 11: // Use an item on the poster.
		if (item == kMachete) { // Slash the poster with the machete.
			vm.say(49, 0);
		} else if (item == kMarker || item == kPen) { // Draw on the poster with the marker or pen.
			vm.say(53, 0);
			if (vm._state.flags[kHospitalPhase])
				vm.say(53, vm._state.flags[kCopiedTattoo] ? 2 : 1);
		} else {
			vm.refuse();
		}
		break;
	case 12: // Throw an item into the hallway.
		vm.speak(277050);
		break;
	case 15: // Throw an item through the vent.
		if (vm._random.getRandomBit())
			vm.say(51, 0);
		else
			vm.speak(1010000);
		break;
	case 18: // Put an item in the cabinet.
	case 19: // Put an item in the other cabinet.
		if (vm._random.getRandomBit())
			vm.say(44, 0);
		else
			vm.speak(277040);
		break;
	case 20: // Hit the radiator with a heavy tool.
		if (!canDamageRadiator(item)) {
			vm.refuse();
		} else if (vm._state.flags[kChuckState]) {
			vm.inventoryLine(72, 1);
		} else if (!vm._state.flags[kTriedBedroomRadiator] || vm._random.getRandomNumber(3) == 0) {
			vm.inventoryLine(72, 0);
			vm.say(40, 0);
			vm._state.flags[kTriedBedroomRadiator] = 1;
		} else {
			vm.say(40, 1);
		}
		break;
	case 26: // Offer an item during charades.
		if (vm._restoredContent)
			vm.say(10, vm._random.getRandomNumber(2));
		else
			vm.refuse();
		break;
	case 27: // Use the machete on the sleeping Marcelo.
		if (item == kMachete)
			vm.refuseWeapon();
		else
			vm.refuse();
		break;
	case 36: // Cut the suitcase straps with the machete.
		if (item != kMachete) {
			vm.refuse();
		} else if (vm._state.flags[kCutElastics]) {
			vm.speak(1014000 + 10 * vm._random.getRandomBit());
		} else {
			vm.say(64, 0);
			vm.walkTo(947, 408, 3);
			vm.animate(19, 0, 44, 18);
			vm._state.flags[kCutElastics] = 1;
			vm.take(kElastics, 1006000);
		}
		break;
	default:
		vm.refuse();
	}
}

byte Scene2100::bedroomCommand(const RunawayEngine &vm, byte spot) {
	const byte *flags = vm._state.flags;
	switch (spot) {
	case 2: // Lift the pillow.
		return 31;
	case 3: // Make the bed or take a nap.
		return flags[kBedAction] == 2 ? 23 : 5;
	case 4: // Lift or take the other pillow.
		return flags[kTriedPillow] % 3 == 2 ? 21 : 33;
	case 9: // Move Marcelo's desk or take something from it.
		if (!flags[kCasinoUnlocked]) {
			if (!flags[kTriedHatch])
				return flags[kMarceloTableAction] == 1 ? 25 : 24;
			// The original reverses the captions for moving the table and taking the markers.
			return flags[kMarceloTableAction] == (vm._restoredContent ? 2 : 1) ? 35 : 24;
		}
		if (vm.hasItem(kPen))
			return !flags[kMarceloBookAction] || flags[kMarceloBookAction] == 3 ? 28 : 25;
		return flags[kMarceloTableAction] ? 23 + flags[kMarceloTableAction] : 35;
	case 16: { // Search, move or take Brian's desk.
		static const byte commands[] = {34, 24, 25, 25, 34};
		if (flags[kCasinoUnlocked])
			return commands[flags[kBedroomTableAction]];
		return flags[kBedroomTableAction] == 1 ? 25 : 24;
	}
	case 18: // Open or move the cabinet.
		if (vm._restoredContent && flags[kTriedHatch] && !flags[kCasinoUnlocked])
			return 29;
		return flags[kWardrobeAction] ? 29 : 30;
	case 19: // Move or open the other cabinet.
		return flags[kWardrobeAction] ? 30 : 29;
	default: return spot;
	}
}

void Scene2100::tryHatch(RunawayEngine &vm) {
	if (vm._state.flags[kCasinoUnlocked]) {
		// The second reply (12, 21) is absent from the speech bank.
		vm.say(12, 20);
		return;
	}
	if (vm._state.flags[kTriedHatch]) {
		vm.say(12, 4 + vm._random.getRandomBit());
		return;
	}
	vm.say(12, vm._demo ? 50 : 1);
	vm.walkTo(481, 1318, 7);
	vm.animate(14, 0, 21);
	vm.animate(14, 22, 58, -1, vm.lineId(12, 2));
	vm._animation = 14;
	vm._frame = 59;
	vm.say(12, 3);
	// Frames 60-77 are mouth shapes for the hanging pose.
	vm.animate(14, 78, 90);
	vm.animate(15);
	vm._state.position = Common::Point(457, 1346);
	vm._state.facing = 3;
	vm.say(12, 4);
	vm.say(12, 5);
	vm._state.flags[kTriedHatch] = 1;
	vm._state.flags[kBedroomTableAction] = vm._state.flags[kMarceloTableAction] = 0;
	vm._state.flags[kWardrobeAction] = 0;
}

void Scene2100::talkToMarcelo(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	vm.say(90, flags[kMarceloState] == kNotMetMarcelo ? 20 : 20 + vm._random.getRandomBit());
	if (flags[kMarceloState] == kOffendedMarcelo)
		vm.say(91, 20, true);
	else
		flags[kMarceloState] = kMetMarcelo;
	Common::Array<Choice> options;
	if (flags[kTriedHatch])
		options.push_back({92, !flags[kAskedHatch] ? 0u : flags[kOfferedBox] ? 3u : 1u});
	options.push_back({92, flags[kTriedHatch] || flags[kAskedAct] ? 11u : 10u});
	if (!flags[kOfferedBraces])
		options.push_back({92, flags[kAskedRope] ? 25u : 20u});
	else
		options.push_back({92, 26});
	// Keep the apology available if a restored demo save is loaded
	// with the option disabled. Otherwise Marcelo refuses both gifts.
	if (vm.useFullHospitalActions() || flags[kMarceloState] == kOffendedMarcelo)
		options.push_back({92, flags[kMarceloState] == kOffendedMarcelo ? 33u : 30 + vm._random.getRandomNumber(2)});
	options.push_back({92, 34});
	while (vm.running()) {
		const int choice = chooseMarcelo(vm, options);
		if (choice < 0)
			return;
		const uint variant = options.remove_at(choice).variant;
		uint reply = variant;
		if (variant == 1 && flags[kAskedHatch] > 1)
			reply = flags[kAskedHatch] == 2 ? 2 : 2 * vm._random.getRandomBit();
		vm.say(93, reply, true);
		switch (variant) {
		case 0:
		case 1:
			if (flags[kAskedHatch] < 3)
				++flags[kAskedHatch];
			break;
		case 10:
		case 11:
			flags[kAskedAct] = 1;
			if (!askAboutAct(vm))
				return;
			break;
		case 20:
			for (uint i = 21; i <= 23; ++i) {
				vm.say(92, i);
				vm.say(93, i, true);
			}
			vm.say(92, 24);
			flags[kAskedRope] = 1;
			break;
		case 26:
			if (!askAboutFlower(vm))
				return;
			break;
		case 34:
			return;
		}
	}
}

int Scene2100::chooseMarcelo(RunawayEngine &vm, Common::Array<Choice> &options) {
	byte &state = vm._state.flags[kMarceloState];
	while (vm.running()) {
		const int choice = vm.choose(options);
		if (choice < 0) {
			if (vm.useFullHospitalActions()) {
				const bool offended = state == kOffendedMarcelo;
				vm.say(98, offended ? 1 : 0);
				if (offended)
					vm.say(91, 20, true);
				else
					vm.say(99, 0, true);
			}
			return -1;
		}
		const Choice &topic = options[choice];
		if (topic.row == 92 && topic.variant == 33) {
			state = kMetMarcelo;
			options.remove_at(choice);
		} else if (state == kOffendedMarcelo) {
			vm.say(91, 20, true);
			if (topic.row == 92 && topic.variant == 34)
				return -1;
			if (topic.row != 94 || (topic.variant != 22 && topic.variant != 36))
				options.remove_at(choice);
		} else if ((topic.row == 92 && topic.variant >= 30 && topic.variant <= 32) ||
				(topic.row == 94 && (topic.variant == 20 || topic.variant == 35))) {
			state = kOffendedMarcelo;
			options[choice] = {92, 33};
		} else {
			return choice;
		}
	}
	return -1;
}

bool Scene2100::askAboutAct(RunawayEngine &vm) {
	Common::Array<Choice> options = {{94, 0}};
	if (vm._state.flags[kTriedHatch] && !vm.hasItem(kBox) && !vm._state.flags[kCasinoUnlocked])
		options.push_back({94, 2});
	if (vm.hasItem(kBox))
		options.push_back({94, vm._state.flags[kAskedRetirement] ? 11u : 10u});
	if (vm.useFullHospitalActions())
		options.push_back({94, 20});
	options.push_back({94, 22});
	while (vm.running()) {
		const int choice = chooseMarcelo(vm, options);
		if (choice < 0)
			return false;
		const Choice topic = options.remove_at(choice);
		const uint variant = topic.variant;
		if (variant == 22)
			return true;
		if (topic.row == 96) {
			vm.say(97, variant, true);
			if (variant < 17)
				options.insert_at(choice, {96, variant + 1});
		} else if (variant == 0) {
			vm.say(95, vm._state.flags[kAskedBox] || !vm._random.getRandomNumber(3) ? 1 : 0, true);
			vm._state.flags[kAskedBox] = 1;
		} else if (variant == 2) {
			vm.say(95, 2, true);
			vm.say(94, 3);
			vm.take(kBox, vm.lineId(94, 4));
			vm.say(95, 5, true);
		} else {
			vm.say(95, 10, true);
			vm._state.flags[kAskedRetirement] = 1;
			options.insert_at(choice, {96, 12});
		}
	}
	return false;
}

bool Scene2100::askAboutFlower(RunawayEngine &vm) {
	Common::Array<Choice> options = {{94, 30}, {94, 31}};
	if (vm.useFullHospitalActions())
		options.push_back({94, 35});
	options.push_back({94, 36});
	while (vm.running()) {
		const int choice = chooseMarcelo(vm, options);
		if (choice < 0)
			return false;
		const uint variant = options.remove_at(choice).variant;
		vm.say(95, variant, true);
		if (variant == 36)
			return true;
		if (variant >= 31 && variant < 34)
			options.insert_at(choice, {94, variant + 1});
	}
	return false;
}

void Scene2100::useOnMarcelo(RunawayEngine &vm, byte item) {
	byte *flags = vm._state.flags;
	if (item == kElastics && !flags[kMadeBraces]) { // Offer the loose elastics.
		vm.speak(1019010);
	} else if (flags[kMarceloState] == kOffendedMarcelo && item != kFlower) { // Offer an item after offending Marcelo.
		vm.say(5, 40);
	} else if (item == kBox || item == kElastics) { // Give Marcelo the box or the braces for his act.
		vm.walkTo(523, 535, 7);
		const bool box = item == kBox;
		const Flag offered = box ? kOfferedBox : kOfferedBraces;
		if (flags[box ? kOfferedBraces : kOfferedBox]) {
			openCasino(vm, box ? 5 : 6);
		} else if (flags[offered]) {
			vm.say(box ? 5 : 6, flags[offered] == 1 || !vm._random.getRandomNumber(3) ? 10 : 11);
			flags[offered] = 2;
		} else {
			for (uint i = 0; i <= (box ? 4u : 6u); ++i)
				vm.say(box ? 5 : 6, i, box ? i == 2 : i % 2 != 0);
			flags[offered] = 1;
		}
	} else if (item == kFlower) { // Give Marcelo the flower.
		vm.say(43, 0);
	} else {
		vm.say(7, 0);
	}
}

void Scene2100::performAct(RunawayEngine &vm, uint row) {
	vm.say(row, 20);
	vm.say(5, 21);
	vm.say(5, 22, true);
	vm.animate(16, 0, 44);
	vm._animation = 16;
	vm._frame = 44;
	vm._music.stop();
	vm.playMusicCue(13);
	vm.say(5, 23);
	vm.say(5, 24, true);
	// Frames 45-61 are the mouth shapes for the first pose.
	vm.animate(16, 62, 68);
	vm._animation = 16;
	vm._frame = 68;
	vm.playMusicCue(14);
	vm.say(5, 25);
	vm._animation = -1;
	vm.playMusicCue(15);
	vm.playMovie("DATAVB05.000");
}

void Scene2100::openCasino(RunawayEngine &vm, uint row) {
	performAct(vm, row);
	vm._state.flags[kCasinoUnlocked] = 1;
	vm._state.flags[kBedroomTableAction] = vm._state.flags[kMarceloTableAction] = 0;
	vm._state.flags[kOfferedBox] = vm._state.flags[kOfferedBraces] = 1;
	vm.removeItem(kBox);
	vm.removeItem(kElastics);
	vm.enter(kCorridor, Common::Point(798, 496), 5);
	vm.take(kKey, vm.lineId(0, vm._demo ? 90 : 99));
	vm.animate(8);
	vm.enter(kCasino, kOpenCasino);
	if (vm._demo) {
		vm.playMovie("DATAVZ04.000");
		vm.enter(kEnd);
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
