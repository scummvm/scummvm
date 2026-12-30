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

void RunawayEngine::playEnding() {
	playMovie("DATAVD90.000");
	enter(kAlley, kAlleyEnding);
	if (!running())
		return;

	// The credits score starts on frame 5184, seven frames before the cut.
	_creditTrack = 15;
	if (!playMovieRange("DATAVD91.000", 1, 5191)) {
		stopRoomAudio();
		_creditTrack = 14;
	}
	if (running())
		playCredits();
	_audio.stopSpeech();
	stopRoomAudio();
	_done = true;
}

void RunawayEngine::playCreditLine() {
	const int index = _audio.findLine(99900000 + _creditLine * 10);
	_speaking = index >= 0 && _audio.playLine(index, _subtitle);
	_speechStart = _system->getMillis();
	_npc = true;
	++_creditLine;
}

void RunawayEngine::creditsCue(uint frame) {
	if (frame < 2950) {
		if (!_music.isPlaying() && _creditTrack < 17)
			_audio.play(soundBank(), ++_creditTrack, Audio::Mixer::kMusicSoundType, _music, 255);
		return;
	}

	// Crossfade to the backing track for the critic's monologue over 1.5 seconds.
	if (frame == 2950)
		_audio.play(soundBank(), 19, Audio::Mixer::kMusicSoundType, _musicCue, 0);
	if (frame <= 2986) {
		_music.setVolume(255 * (2986 - frame) / 36);
		_musicCue.setVolume(204 * (frame - 2950) / 36);
		if (frame == 2986)
			_music.stop();
	}
	if (frame > 3000 && _creditLine < 6 && !_audio.speaking())
		playCreditLine();
}

void RunawayEngine::endingCue(uint movie, uint frame) {
	if (movie == 91) {
		if (frame <= 25) {
			_ambience[0].setVolume(128 * (25 - frame) / 24);
			_music.setVolume(100 * (25 - frame) / 24);
			if (frame == 25)
				stopRoomAudio();
		}
		if (frame == 5184)
			_audio.play(soundBank(), _creditTrack, Audio::Mixer::kMusicSoundType, _music, 255);
	} else if (movie == 92) {
		if (frame == 30)
			playCreditLine();
		if (frame >= 50 && frame <= 242)
			_musicCue.setVolume(204 * (242 - frame) / 192);
		if (frame == 242)
			_musicCue.stop();
		if (frame == 250) {
			_audio.play(soundBank(), 59, Audio::Mixer::kMusicSoundType, _music, 255);
			_subtitle.clear();
			_speaking = false;
		}
	}
}

void RunawayEngine::playCredits() {
	_creditLine = 0;
	if (!playMovie("DATAVZ00.000") || !playMovieRange("DATAVD92.000", 1, 25))
		return;

	// Longer translations can outlast the scroll. Hold the first shot of D92
	// until the first six lines have all played.
	while (running()) {
		const uint elapsed = _system->getMillis() - _speechStart;
		if (_speaking && elapsed < _audio.lineDuration() && !waitMovie(_audio.lineDuration() - elapsed))
			return;
		if (_creditLine >= 6)
			break;
		playCreditLine();
		if (!playMovieRange("DATAVD92.000", 25, 25))
			return;
	}
	_speaking = false;
	_subtitle.clear();

	// The same four frames are played three times with different pauses.
	for (uint i = 0; i < 3; ++i) {
		_audio.play(soundBank(), i ? 58 : 57, Audio::Mixer::kSFXSoundType, i ? _effect : _ambientVoice, 255);
		if (!playMovieRange("DATAVD92.000", 26, 29) || !waitMovie(i == 2 ? 700 : 500))
			return;
	}
	if (playMovieRange("DATAVD92.000", 30, 400))
		waitMovie(4000);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
