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

class Scene8010 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;

private:
	static bool playHelpIntro(RunawayEngine &vm);
};

static const Scene8010 kHelpScene;

const Room kScene8010 = {kHelpRoom, 1280, 720, 12, "RESOURCE.H01", 0, 0, 0, kHelpScene};

static void updateHelpSound(SoundChannel &sound, uint frame) {
	// The source crosses the room, then passes behind the listener.
	// Interpolate the original pan, distance and level as stereo keyframes.
	static const struct {
		int frame, pan, volume;
	} keys[] = {
		{0, -138, 190}, {39, -30, 153}, {139, -30, 76}, {159, -30, 76},
		{200, 0, 71}, {240, 0, 71}, {280, 22, 75}, {310, 55, 81},
		{400, 0, 143}, {480, 110, 181}, {500, 138, 163}, {520, 107, 129},
		{530, 80, 63}, {540, 52, 48}, {560, -3, 44}, {590, -88, 94},
		{600, -115, 158}, {610, -138, 179}, {620, -138, 190}
	};
	for (uint i = 1; i < ARRAYSIZE(keys); ++i) {
		const auto &a = keys[i - 1], &b = keys[i];
		if ((int)frame > b.frame)
			continue;
		const int time = frame - a.frame;
		const int length = b.frame - a.frame;
		const int pan = a.pan + (b.pan - a.pan) * time / length;
		const int volume = a.volume + (b.volume - a.volume) * time / length;
		sound.setPosition(Common::Point(pan, 100), volume);
		break;
	}
}

void Scene8010::enter(RunawayEngine &vm, uint) const {
	const SceneId scene = vm._state.room;
	const Common::Point camera = vm._camera;
	if (!vm.loadRoom(kScene8010)) {
		vm.fail("Cannot load the Runaway 3 help screen");
		return;
	}
	vm._music.pause(true);
	vm._musicCue.pause(true);
	for (SoundChannel &channel : vm._ambience)
		channel.pause(true);
	vm._camera = Common::Point();
	vm._state.room = kHelpRoom;
	byte *flags = vm._state.flags;
	const uint group = vm._bank == 2 && flags[kHospitalPhase] ? 4 : vm._bank;
	byte &greeting = flags[kHintGreeting];
	if (greeting || !playHelpIntro(vm))
		vm._audio.play("RESOURCE.S00", 14, Audio::Mixer::kSFXSoundType, vm._effect, 190, true);

	vm._helpStart = vm._system->getMillis();
	vm._helpFrame = greeting ? vm._random.getRandomNumber(540) : 0;
	vm._helpVisitor = -1;
	if (greeting && vm._random.getRandomNumber(99) >= 20)
		vm._helpVisitor = vm._random.getRandomBit() ? vm._random.getRandomNumber(19) : 27 + vm._random.getRandomNumber(39);
	if (!greeting) {
		for (uint i = 3; i <= 7; ++i)
			vm.speak(2000000 + i * 10, true);
	} else if (greeting < group) {
		byte &next = flags[kNextHintGreeting];
		vm.speak(2002010 + next * 10, true);
		next = (next + 1) % 5;
		vm.speak(2002060, true);
	}
	if (greeting != group)
		flags[kLastHint] = flags[kHintImage] = 0;
	greeting = group;

	switch (group) {
	case 1:
		vm.giveHint(vm.chapter1Hint());
		break;
	case 2:
		if (vm._demo && !vm._restoredContent) {
			// The demo shows a single notice immediately after the greeting.
			vm._hintImage = 0;
			vm._hintStart = vm._system->getMillis();
			while (vm.running() && vm._system->getMillis() - vm._hintStart < 30000 && !vm.poll(false))
				vm.tick();
			vm._hintImage = -1;
			vm._hintShown = false;
		} else {
			vm.giveHint(vm._demo ? vm.demoHint() : vm.chapter2Hint());
		}
		break;
	case 3:
		vm.giveHint(vm.chapter3Hint());
		break;
	case 4:
		vm.showHospitalHints();
		break;
	default:
		if (group == 6 && flags[kChapter6Phase] == 2 && flags[kFoundScarf] && flags[kLaundryUnlocked])
			vm.showPlanHints();
		else if (flags[kChapter6Phase])
			vm.giveHint(vm.chapter6Hint());
		else
			vm.giveHint(vm.chapter5Hint());
		break;
	}

	vm._effect.stop();
	vm._state.room = scene;
	vm._camera = camera;
	vm._music.pause(false);
	vm._musicCue.pause(false);
	for (SoundChannel &channel : vm._ambience)
		channel.pause(false);
	if (vm.running() && !vm.loadRoom(*vm.findRoom(scene)))
		vm.fail("Cannot return from the Runaway 3 help screen");
}

void Scene8010::draw(RunawayEngine &vm) const {
	const uint elapsed = (vm._time - vm._helpStart) / RunawayEngine::kChapter2FrameTime;
	const uint frame = (vm._helpFrame + elapsed) % 621;
	updateHelpSound(vm._effect, frame);
	if (vm._hintImage >= 0 && (vm._demo || vm._time - vm._hintStart >= RunawayEngine::kHintDelay)) {
		if (!vm._hintShown) {
			if (!vm.loadBackground(kScene8010, 1)) {
				vm.fail("Cannot load the Runaway 3 hint display");
				return;
			}
			vm._screen.blitFrom(vm._background);
			vm._hintShown = true;
		}
		vm.drawAnimation(11, elapsed % 42);
		// Chapters 5 and 6 share the last set of illustrations.
		const uint chunk = vm._state.flags[kHospitalPhase] ? 9 : vm._bank <= 3 ? 5 + vm._bank : 10;
		vm.drawAnimation(vm._demo ? 6 : chunk, vm._hintImage);
		return;
	}

	if (frame < 541)
		vm.drawAnimation(4, frame);
	if (vm._helpVisitor >= 0 && vm._helpVisitor + elapsed < (vm._helpVisitor < 27 ? 27u : 85u))
		vm.drawAnimation(3, vm._helpVisitor + elapsed);
	vm.drawAnimation(2, vm._speaking ? vm.mouthFrame() : 0);
}

bool Scene8010::playHelpIntro(RunawayEngine &vm) {
	if (!vm.playMovieRange("DATAVH00.000", 1, 168))
		return false;

	// The footsteps and answering machine play over the paused movie.
	vm._closeup.copyFrom(vm._screen);
	static const int steps[] = {50, 30, 20, 10, 0};
	int previous = -1;
	for (uint i = 0; i < ARRAYSIZE(steps); ++i) {
		if (i && !vm.waitMovie(300))
			break;
		int sample;
		do {
			sample = 20 + vm._random.getRandomNumber(2);
		} while (sample == previous);
		previous = sample;
		const Common::Point position(steps[i], 40);
		vm._audio.play("RESOURCE.S00", sample, Audio::Mixer::kSFXSoundType, vm._footstep, 155, false, 0, &position);
	}
	for (uint i = 0; i < 3; ++i)
		vm.speak(2000000 + i * 10, true);
	vm._closeup.free();
	return vm.playMovieRange("DATAVH00.000", 168, 360);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
