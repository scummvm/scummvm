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

#ifndef AWE_SOUND_H
#define AWE_SOUND_H

#include "audio/mixer.h"
#include "common/hashmap.h"
#include "awe/intern.h"

namespace Audio {
class AudioStream;
}

namespace Awe {

class MidiMusicPlayer;
struct SfxPlayer;

/**
 * Plays the music and the sound effects.
 * The data of the sound effects isn't copied, so it has to stay valid
 * until stopAll() is called.
 */
class Sound {
private:
	static const int MAX_CHANNELS = 4;

	Audio::Mixer *_mixer;
	Audio::SoundHandle _musicHandle;
	Audio::SoundHandle _menuHandle;
	Audio::SoundHandle _channels[MAX_CHANNELS];
	SfxPlayer *_sfx = nullptr;
	MidiMusicPlayer *_midi = nullptr; // only created when there is MIDI music to play
	Common::HashMap<int, const byte *> _preloads; // 3DO sounds

	void playMusicStream(Audio::AudioStream *stream, byte volume = Audio::Mixer::kMaxChannelVolume);
	void playSoundStream(byte channel, Audio::AudioStream *stream, byte volume);

public:
	explicit Sound(Audio::Mixer *mixer);
	~Sound();

	void setPlayer(SfxPlayer *player) { _sfx = player; }

	void stopAll();
	void playMusic(const char *path, bool loop);
	void playAifcMusic(const char *path, uint32 offset);
	void playSfxMusic();
	void stopMusic();
	void playMenuSound(const char *path);
	// Pause everything but the sounds of the menus
	void pauseGameSounds(bool pause);

	// The mixer takes care of everything but the MIDI music
	void pauseMidi(bool pause);
	void syncMidiVolume();

	void preloadSoundAiff(byte num, const byte *data);
	void playSoundRaw(byte channel, const byte *data, uint32 size, int freq, byte volume);
	void playSoundWav(byte channel, const byte *data, uint32 size, int freq, byte volume, bool loop);
	void playSoundAiff(byte channel, byte num, byte volume);
	void stopSound(byte channel);
};

} // namespace Awe

#endif
