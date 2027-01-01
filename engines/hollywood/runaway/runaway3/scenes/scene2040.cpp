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

class Scene2040 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 || spot == 6 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 2 : spot == 6 ? 6 : 0; }
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void panToLadder(RunawayEngine &vm, int targetY);
	static void findKurgan(RunawayEngine &vm);
};

static const Scene2040 kKurganScene;

const Room kScene2040 = {kKurgan, 1280, 960, 15, "RESOURCE.B04", 0, 1, 3, kKurganScene};

void Scene2040::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kFindKurgan) {
		findKurgan(vm);
		return;
	}
	const bool ladder = entrance == kFromLadder;
	if (ladder) {
		vm.enter(kKurgan, Common::Point(735, 745), 5);
		vm.animate(9);
	} else {
		vm.enter(kKurgan, Common::Point(1279, 819), 5);
		vm.walkTo(1068, 872, 5);
	}
}

void Scene2040::draw(RunawayEngine &vm) const {
	vm.drawAnimation(4, (vm._time / RunawayEngine::kChapter2FrameTime) % 94);
	if (vm._state.flags[kHospitalPhase])
		vm.drawAnimation(12, 0);
	const bool behind = vm._state.flags[kHospitalPhase] && vm.walkZone() >= 2 && vm.walkZone() <= 4;
	const bool movingHatch = (vm._animation == 14 && vm._frame >= 52) || vm._animation == 7;
	if (!behind)
		vm.drawAnimation(7, movingHatch ? vm._frame : 0);
	if (vm._animation == 7)
		vm.drawAnimation(14, 162);
	else if (vm._animation == 10)
		vm.drawAnimation(10, vm._frame + (vm._speaking && vm._frame == 23 ? vm.mouthFrame() : 0));
	else if (vm._animation >= 0 || vm._state.flags[kHospitalPhase])
		vm.drawActor();
	if (behind)
		vm.drawAnimation(7, movingHatch ? vm._frame : 0);
	vm.drawAnimation(5, 0, true);
}

float Scene2040::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = pos.y < 872 ? 2.58333f * pos.y - 1392.66663f : 3.58974f * pos.y - 2270.25635f;
	return MAX(550.0f, scale) / 1000;
}

void Scene2040::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 7 && item == kIronBar) { // Break open the hatch with the iron bar.
			if (flags[kOpenedHatch]) {
				vm.say(29, 5);
				return;
			}
			vm.say(29, flags[kTriedKurganHatch] ? 4 : 0);
			vm.walkTo(607, 861, 0);
			vm.animate(14, 34, 49);
			vm.animate(14, 50, 144, -1, 1029020);
			vm._animation = 14;
			vm._frame = 144;
			vm.say(29, 1);
			vm.animate(14, 146, 162);
			vm._ambientVoice.stop();
			// The hatch keeps moving for six frames after Brian stops.
			vm.animate(7, 163, 168);
			flags[kOpenedHatch] = 1;
			vm.walkInView(vm._state.position, 4);
			vm.say(29, 2);
			vm.say(27, 2);
			vm.say(29, 3);
			vm.showKurgan(4);
			vm.checkKurgan();
		} else if (spot == 7 && (item == kWeight || item == kFlashlight || item == kVacuum)) {
			// Hit the hatch with the weight, flashlight or vacuum.
			vm.say(30, 0);
		} else if (spot == 7 && (item == kMachete || item == kForceps || item == kShackles || item == kPen)) {
			// Pry the hatch open with another tool.
			vm.speak(1013000 + 10 * vm._random.getRandomNumber(2));
		} else if (spot == 5 && (item == kMachete || item == kForceps || item == kIronBar || item == kTube || item == kShackles)) {
			// Try to repair the broken ladder.
			vm.say(23, 0);
		} else if (spot == 2) { // Throw an item up the shaft.
			vm.say(24, 0);
		} else if (spot == 6) { // Throw an item at the door.
			vm.inventoryLine(77, 2 + vm._random.getRandomBit());
		} else if (spot != 4) {
			vm.refuse();
		} else if (item == kMachete || item == kPen || item == kPhotocopy) {
			// Trim Kurgan's nail or copy the tattoo onto him.
			const bool nail = item == kMachete;
			if (!nail && !vm.hasItem(kPen)) {
				vm.say(16, 0);
				if (!flags[kTriedTattooWithoutPen] || !vm._random.getRandomNumber(3))
					vm.say(16, 1);
				flags[kTriedTattooWithoutPen] = 1;
			} else if (!nail && !vm.hasItem(kPhotocopy)) {
				vm.say(16, !flags[kTriedTattooWithoutCopy] || !vm._random.getRandomNumber(3) ? 2 : 3);
				flags[kTriedTattooWithoutCopy] = 1;
			} else if (flags[nail ? kCutNail : kCopiedTattoo]) {
				vm.say(nail ? 15 : 16, nail ? 2 : 6);
			} else {
				vm.say(nail ? 15 : 16, nail ? 0 : 4);
				vm.walkTo(573, 745, 0);
				// Unused comments for the manicure and the tattoo checklist.
				if (vm._restoredContent && nail)
					vm.say(15, 10);
				vm.animate(13, nail ? 0 : 19, nail ? 17 : 44);
				flags[nail ? kCutNail : kCopiedTattoo] = 1;
				if (vm._restoredContent && !nail) {
					vm._animation = 13;
					vm._frame = 44;
					vm.say(16, 5);
				}
				vm.showKurgan(nail ? 1 : 2);
				vm.animate(13, 55, 75);
				vm._state.facing = 4;
				if (vm._restoredContent && nail)
					vm.say(15, 1);
				vm.checkKurgan();
			}
		} else if (item == kTube || item == kShackles) { // Tie Kurgan up with the tube or shackles.
			vm.say(18, flags[kTriedTyingKurgan] && vm._random.getRandomBit());
			flags[kTriedTyingKurgan] = 1;
		} else if (item == kVacuum) { // Use the vacuum on Kurgan.
			vm.refuseVacuum();
		} else if (item == kFlashlight) { // Give Kurgan the flashlight.
			vm.say(19, 0);
		} else if (item == kMints || item == kPill) { // Give Kurgan the mints or pill.
			vm.say(20, 0);
		} else { // Offer Kurgan another item.
			byte &tried = flags[kOfferedKurgan];
			const uint roll = vm._random.getRandomNumber(99);
			const uint variant = tried < 3 ? tried++ : roll < 40 ? 0 : roll < 75 ? 1 : 2;
			vm.say(21 + variant, variant);
		}
		return;
	}

	switch (spot) {
	case 1: // Go back through the door to the incinerator.
		if (look) {
			vm.say(4, vm._random.getRandomBit());
		} else {
			vm.walkTo(1279, 819, 1);
			vm.enter(kIncinerator);
		}
		break;
	case 2: // Inspect or climb the ladder.
	case 5: // Inspect or climb the broken ladder.
		if (look) {
			panToLadder(vm, 0);
			if (spot == 5) {
				byte &seen = flags[kSeenBrokenLadder];
				const uint roll = vm._random.getRandomNumber(3);
				vm.say(11, seen < 3 ? seen++ : roll < 2 ? 0 : roll - 1);
			} else if (!flags[kSeenBars] || flags[kBentBars]) {
				vm.say(2, flags[kBentBars] ? 3 : 0);
			} else {
				vm.repeatLine(kSeenLadder, 2, 2, 1);
			}
			panToLadder(vm, 240);
		} else if (spot == 5) {
			vm.say(12, vm._random.getRandomNumber(2));
		} else {
			if (!flags[kSeenBars])
				vm.say(1, 0);
			vm.walkTo(735, 745, 1);
			vm.animate(8);
			if (flags[kBentBars]) {
				vm.enter(kGrille);
			} else {
				vm.enter(kBars);
				if (!flags[kSeenBars]) {
					vm.playMovie("DATAVB18.000");
					vm.say(0, 0);
					flags[kSeenBars] = 1;
				}
			}
		}
		break;
	case 4: // Examine or move Kurgan.
		if (look) {
			Common::Array<byte> lines = {0, 1};
			if (flags[kBowlState] == 2)
				lines.push_back(2);
			if (flags[kCutNail])
				lines.push_back(3);
			if (flags[kCopiedTattoo])
				lines.push_back(4);
			vm.say(13, lines[vm._random.getRandomNumber(lines.size() - 1)]);
		} else {
			byte &tried = flags[kTriedMovingKurgan];
			if (!flags[kOpenedHatch]) {
				if (!tried || !vm._random.getRandomNumber(3))
					vm.say(14, 0);
				vm.say(14, 1);
				tried = 1;
			} else {
				vm.say(14, 2);
				if (tried != 2 || !vm._random.getRandomNumber(3))
					vm.say(14, 3);
				tried = 2;
			}
		}
		break;
	case 6: // Inspect or try the other door.
		if (look) {
			const uint roll = flags[kSeenKurganDoor] ? vm._random.getRandomNumber(3) : 0;
			vm.say(roll == 3 ? 4 : 25, roll != 0);
			flags[kSeenKurganDoor] = 1;
		} else {
			byte &tried = flags[kTriedKurganDoor];
			vm.say(26, tried);
			tried = (tried + 1) % 3;
		}
		break;
	case 7: // Inspect or open the hatch.
		if (look) {
			vm.say(27, flags[kOpenedHatch] ? 2 : flags[kTriedKurganHatch]);
		} else if (flags[kOpenedHatch]) {
			vm.say(28, 3);
			vm.say(27, 2);
		} else {
			if (flags[kTriedKurganHatch])
				vm.say(28, 2);
			else
				vm.speak(1005000);
			vm.walkTo(607, 861, 0);
			vm.animate(14, 0, 6);
			vm.animate(14, 7, 32, -1, 1029020);
			vm.walkInView(vm._state.position, 4);
			vm.say(28, 1);
			flags[kTriedKurganHatch] = 1;
		}
		break;
	default:
		vm.refuse();
		break;
	}
}

ItemCaption Scene2040::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	return custom.empty() ? vm._strings.caption(3, roomNumber(kKurgan), spot, 30) : custom;
}

void Scene2040::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 2, Audio::Mixer::kSFXSoundType, vm._ambience[0], 95, true);
	vm._audio.play(vm.soundBank(), 3, Audio::Mixer::kSFXSoundType, vm._ambience[1], 110, true);
}

void Scene2040::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	if (chunk == 14 && frame == 117)
		vm._audio.play(vm.soundBank(), 139, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 150, true);
	static const AnimationCue cues[] = {
		{8, 11, 0}, {8, 18, 0}, {8, 24, 0},
		{9, 5, 0}, {9, 14, 0}, {9, 18, 0}, {9, 25, 0},
		{9, 31, 0},
		{13, 3, 132}, {13, 53, 133}, {13, 56, 130}, {13, 67, 131},
		{14, 6, 0}, {14, 32, 0}, {14, 44, 0}, {14, 47, 134},
		{14, 50, 135}, {14, 87, 0}, {14, 100, 136}, {14, 117, 138},
		{14, 152, 137},
		{11, 1, 0}, {11, 5, 0}, {11, 8, 0}, {11, 11, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene2040::panToLadder(RunawayEngine &vm, int targetY) {
	// Both ladder close-ups move the camera six pixels per 10 ms tick.
	const int from = vm._camera.y;
	const uint32 start = vm._system->getMillis();
	while (vm.running() && vm._camera.y != targetY) {
		const int distance = 6 * ((vm._system->getMillis() - start) / 10);
		vm._camera.y = targetY < from ? MAX(targetY, from - distance) : MIN(targetY, from + distance);
		if (vm.poll(false))
			break;
		vm.tick();
	}
	vm._camera.y = targetY;
}

void Scene2040::findKurgan(RunawayEngine &vm) {
	vm.enter(kKurgan, Common::Point(1068, 872), 5);
	vm.playMusicCue(25);
	vm.animate(10, 0, 23);
	vm._animation = 10;
	vm._frame = 23;
	vm.say(10, 0);
	vm.say(10, 1);
	vm.playMovie("DATAVB19.000");
	vm.animate(10, 41);
	vm.animate(11);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
