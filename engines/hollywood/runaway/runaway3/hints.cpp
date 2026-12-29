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

static const Room kHelp = {kHelpRoom, 1280, 720, 12, "RESOURCE.H01", 0, 0, 0};
static const uint kHintDelay = 3000;

bool RunawayEngine::repeatedHint(byte step, Flag topic) {
	byte &last = _state.flags[topic];
	const bool repeat = last == step;
	last = step;
	return repeat;
}

// The topics remember their own progress but share the picture toggle.
bool RunawayEngine::alternateHint(byte step, Flag topic) {
	byte &image = _state.flags[kHintImage];
	image = repeatedHint(step, topic) && !image;
	return image;
}

int RunawayEngine::repeatImage(byte step, int first, int second, Flag topic) {
	const bool repeat = _state.flags[topic] == step;
	const int frame = alternateHint(step, topic) ? first : second;
	return repeat ? frame : -1;
}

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

void RunawayEngine::drawHelp() {
	const uint elapsed = (_time - _helpStart) / kChapter2FrameTime;
	const uint frame = (_helpFrame + elapsed) % 621;
	updateHelpSound(_effect, frame);
	if (_hintImage >= 0 && (_demo || _time - _hintStart >= kHintDelay)) {
		if (!_hintShown) {
			if (!loadBackground(kHelp, 1)) {
				fail("Cannot load the Runaway 3 hint display");
				return;
			}
			_screen.blitFrom(_background);
			_hintShown = true;
		}
		drawAnimation(11, elapsed % 42);
		// Chapters 5 and 6 share the last set of illustrations.
		const uint chunk = _state.flags[kHospitalPhase] ? 9 : _bank <= 3 ? 5 + _bank : 10;
		drawAnimation(_demo ? 6 : chunk, _hintImage);
		return;
	}

	if (frame < 541)
		drawAnimation(4, frame);
	if (_helpVisitor >= 0 && _helpVisitor + elapsed < (_helpVisitor < 27 ? 27u : 85u))
		drawAnimation(3, _helpVisitor + elapsed);
	drawAnimation(2, _speaking ? mouthFrame() : 0);
}

void RunawayEngine::giveHint(const Hint &hint) {
	_hintImage = hint.image;
	// The picture appears on the third whole-second tick after the line starts.
	_hintStart = _system->getMillis();
	_hintStart -= _hintStart % 1000;
	speak(hint.line, true);
	if (hint.followUp)
		speak(hint.followUp, true);
	if (_hintShown) {
		// Hold short illustrations unless the player skipped the line.
		if (_system->getMillis() - _speechStart >= _audio.lineDuration()) {
			while (running() && _system->getMillis() - _hintStart < kHintDelay + 3000 && !poll(false))
				tick();
		}
		if (running() && !loadBackground(kHelp, 0))
			fail("Cannot return to the Runaway 3 hint menu");
		_hintShown = false;
	}
	_hintImage = -1;
}

bool RunawayEngine::playHelpIntro() {
	if (!playMovieRange("DATAVH00.000", 1, 168))
		return false;

	// The footsteps and answering machine play over the paused movie.
	_closeup.copyFrom(_screen);
	static const int steps[] = {50, 30, 20, 10, 0};
	int previous = -1;
	for (uint i = 0; i < ARRAYSIZE(steps); ++i) {
		if (i && !waitMovie(300))
			break;
		int sample;
		do {
			sample = 20 + _random.getRandomNumber(2);
		} while (sample == previous);
		previous = sample;
		const Common::Point position(steps[i], 40);
		_audio.play("RESOURCE.S00", sample, Audio::Mixer::kSFXSoundType, _footstep, 155, false, 0, &position);
	}
	for (uint i = 0; i < 3; ++i)
		speak(2000000 + i * 10, true);
	_closeup.free();
	return playMovieRange("DATAVH00.000", 168, 360);
}

void RunawayEngine::showHelp() {
	const SceneId scene = _state.room;
	const Common::Point camera = _camera;
	if (!loadRoom(kHelp)) {
		fail("Cannot load the Runaway 3 help screen");
		return;
	}
	_music.pause(true);
	_musicCue.pause(true);
	for (SoundChannel &channel : _ambience)
		channel.pause(true);
	_camera = Common::Point();
	_state.room = kHelpRoom;
	byte *flags = _state.flags;
	const uint group = _bank == 2 && flags[kHospitalPhase] ? 4 : _bank;
	byte &greeting = flags[kHintGreeting];
	if (greeting || !playHelpIntro())
		_audio.play("RESOURCE.S00", 14, Audio::Mixer::kSFXSoundType, _effect, 190, true);

	_helpStart = _system->getMillis();
	_helpFrame = greeting ? _random.getRandomNumber(540) : 0;
	_helpVisitor = -1;
	if (greeting && _random.getRandomNumber(99) >= 20)
		_helpVisitor = _random.getRandomBit() ? _random.getRandomNumber(19) : 27 + _random.getRandomNumber(39);
	if (!greeting) {
		for (uint i = 3; i <= 7; ++i)
			speak(2000000 + i * 10, true);
	} else if (greeting < group) {
		byte &next = flags[kNextHintGreeting];
		speak(2002010 + next * 10, true);
		next = (next + 1) % 5;
		speak(2002060, true);
	}
	if (greeting != group)
		flags[kLastHint] = flags[kHintImage] = 0;
	greeting = group;

	switch (group) {
	case 1:
		giveHint(chapter1Hint());
		break;
	case 2:
		if (_demo && !_restoredContent) {
			// The demo shows a single notice immediately after the greeting.
			_hintImage = 0;
			_hintStart = _system->getMillis();
			while (running() && _system->getMillis() - _hintStart < 30000 && !poll(false))
				tick();
			_hintImage = -1;
			_hintShown = false;
		} else {
			giveHint(_demo ? demoHint() : chapter2Hint());
		}
		break;
	case 3:
		giveHint(chapter3Hint());
		break;
	case 4:
		showHospitalHints();
		break;
	default:
		if (group == 6 && flags[kChapter6Phase] == 2 && flags[kFoundScarf] && flags[kLaundryUnlocked])
			showPlanHints();
		else if (flags[kChapter6Phase])
			giveHint(chapter6Hint());
		else
			giveHint(chapter5Hint());
		break;
	}

	_effect.stop();
	_state.room = scene;
	_camera = camera;
	_music.pause(false);
	_musicCue.pause(false);
	for (SoundChannel &channel : _ambience)
		channel.pause(false);
	if (running() && !loadRoom(*findRoom(scene)))
		fail("Cannot return from the Runaway 3 help screen");
}

} // End of namespace Runaway3
} // End of namespace Hollywood
