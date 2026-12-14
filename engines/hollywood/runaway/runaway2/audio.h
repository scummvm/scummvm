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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_AUDIO_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_AUDIO_H

#include "common/array.h"
#include "common/file.h"
#include "common/ustr.h"
#include "hollywood/sound.h"

namespace Hollywood {
namespace Runaway2 {

class RunawayAudio {
public:
	RunawayAudio(Audio::Mixer *mixer, bool demo) : _mixer(mixer), _demo(demo), _chapter(demo ? 4 : 1) {}
	bool load();
	int findLine(uint32 id) const;
	uint32 lineId(uint index) const { return index < _ids.size() ? _ids[index] : 0; }
	bool readLine(uint index, Common::U32String &subtitle);
	bool playLine(uint index, Common::U32String &subtitle);
	byte mouth(uint32 elapsed) const;
	byte faceFrame(uint32 elapsed, bool eyes) const;
	uint32 lineDuration() const { return _lineDuration; }
	void stopRoomSound();
	bool speaking() const { return _speech.isPlaying(); }
	void stopSpeech() { _speech.stop(); }
	void playMusic(uint index);
	void playEffect(uint index);
	void playInventorySound(uint index) { playMenuSample(index, Audio::Mixer::kSFXSoundType, _effect, 160); }
	void playAmbientEffect(uint index);
	uint32 playMenuSample(uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop = false);
	void roomSound(uint room);
	void stopEffect() { _effect.stop(); }

	uint32 play(const char *archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop = false, uint startMs = 0);

private:
	Audio::Mixer *_mixer;
	const bool _demo;
	uint _chapter = 1;
	int _musicTrack = -1;
	uint32 _lineDuration = 0;
	Common::File _text, _lipSync;
	Common::Array<uint32> _ids;
	Common::Array<byte> _mouth, _eyes;
	SoundChannel _speech, _music, _effect, _ambience, _ambientEffect;
};

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
