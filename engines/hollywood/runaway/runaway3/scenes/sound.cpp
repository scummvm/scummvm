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

void RunawayEngine::playFootstep() {
	_audio.play("RESOURCE.S00", 20 + _random.getRandomNumber(3), Audio::Mixer::kSFXSoundType, _footstep, 155);
}

void RunawayEngine::playEffect(uint sample) {
	_audio.play("RESOURCE.S02", sample, Audio::Mixer::kSFXSoundType, _effect, 190);
}

void RunawayEngine::playMusicCue(uint sample) {
	_audio.play("RESOURCE.S02", sample, Audio::Mixer::kMusicSoundType, _musicCue, 190);
}

void RunawayEngine::updateMusic() {
	if (_musicCue.isPlaying() || _music.isPlaying() || (_state.room == kBedroom && _animation == 16))
		return;
	uint sample;
	if (_state.room == kCorridor) {
		static const byte tracks[] = {5, 6, 19};
		sample = tracks[_random.getRandomNumber(ARRAYSIZE(tracks) - 1)];
	} else if (_state.room == kBedroom) {
		sample = 8 + _random.getRandomNumber(1);
	} else {
		return;
	}
	_audio.play("RESOURCE.S02", sample, Audio::Mixer::kMusicSoundType, _music, 100);
}

void RunawayEngine::animationSound(uint chunk, uint frame) {
	struct SoundCue {
		SceneId room;
		byte animation, frame, sound;
	};
	// A zero sample selects one of the walking sounds from the common bank.
	static const SoundCue sounds[] = {
		{kCorridor, 4, 7, 77}, {kCorridor, 4, 13, 0}, {kCorridor, 4, 19, 0},
		{kCorridor, 6, 4, 78}, {kCorridor, 6, 6, 0},
		{kCorridor, 8, 3, 0}, {kCorridor, 8, 8, 0}, {kCorridor, 8, 9, 79},
		{kCorridor, 8, 13, 0}, {kCorridor, 8, 18, 0}, {kCorridor, 8, 20, 77},
		{kCorridor, 8, 26, 0}, {kCorridor, 8, 28, 78}, {kCorridor, 8, 37, 0},
		{kCorridor, 8, 42, 0}, {kCorridor, 8, 47, 0},
		{kCorridor, 15, 7, 77}, {kCorridor, 15, 13, 0}, {kCorridor, 15, 20, 0},
		{kCorridor, 15, 25, 0}, {kCorridor, 17, 4, 78}, {kCorridor, 17, 6, 0},
		{kCasino, 12, 6, 78}, {kCasino, 12, 8, 0}, {kCasino, 13, 11, 96},
		{kCasino, 13, 17, 97}, {kCasino, 13, 22, 96}, {kCasino, 13, 32, 100},
		{kCasino, 13, 39, 0},
		{kGabbo, 3, 97, 0}, {kGabbo, 3, 107, 0}, {kGabbo, 3, 114, 0},
		{kGabbo, 5, 104, 0}, {kGabbo, 5, 109, 0}, {kGabbo, 5, 115, 0}, {kGabbo, 7, 122, 0},
		{kBedroom, 7, 7, 77}, {kBedroom, 7, 11, 0}, {kBedroom, 7, 19, 0},
		{kBedroom, 7, 22, 0}, {kBedroom, 8, 4, 78}, {kBedroom, 8, 5, 0},
		{kBedroom, 8, 11, 0}, {kBedroom, 8, 15, 0}, {kBedroom, 12, 5, 0},
		{kBedroom, 13, 10, 0}, {kBedroom, 13, 20, 95}, {kBedroom, 14, 9, 96},
		{kBedroom, 14, 16, 97}, {kBedroom, 14, 25, 98}, {kBedroom, 14, 54, 97},
		{kBedroom, 14, 55, 96}, {kBedroom, 14, 82, 96}, {kBedroom, 14, 85, 97},
		{kBedroom, 15, 1, 0}, {kBedroom, 15, 2, 0}
	};
	for (const SoundCue &cue : sounds) {
		if (_state.room != cue.room || chunk != cue.animation || frame != cue.frame)
			continue;
		if (cue.sound)
			playEffect(cue.sound);
		else
			playFootstep();
		return;
	}
	if (_state.room == kCorridor && chunk == 45 && (frame == 9 || frame == 14 || frame == 19 || frame == 25))
		playEffect(70 + _random.getRandomNumber(3));
}

uint32 RunawayEngine::lineId(uint row, uint variant) const {
	return _state.room * 10000 + row * 1000 + variant * 10;
}

void RunawayEngine::say(uint row, uint variant, bool npc) {
	speak(lineId(row, variant), npc);
}

void RunawayEngine::speak(uint32 id, bool npc) {
	int index = _audio.findLine(id);
	if (index < 0) {
		warning("Runaway 3: Missing dialogue line %u", id);
		return;
	}
	_npc = npc;
	while (running() && _audio.lineId(index) / 10 == id / 10) {
		if (!_audio.playLine(index, _subtitle))
			break;
		_speaking = true;
		_speechStart = _system->getMillis();
		const uint32 duration = _audio.lineDuration() ? _audio.lineDuration() : MAX<uint32>(1100, _subtitle.size() * 50);
		while (running() && _system->getMillis() - _speechStart < duration) {
			if (poll(false))
				break;
			tick();
		}
		_audio.stopSpeech();
		_speaking = false;
		_subtitle.clear();
		++index;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
