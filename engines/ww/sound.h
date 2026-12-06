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

#ifndef WW_SOUND_H
#define WW_SOUND_H

#include "common/scummsys.h"
#include "audio/midiplayer.h"

#define MAX_SOUNDS 20

namespace Audio {
class AudioStream;
class SoundHandle;
}

class MidiDriver_Multisource;

namespace WW {

class WWEngine;

class SoundManager {
	Audio::AudioStream *_stream;
	Common::String _filename;

private:
	WWEngine *_vm;
	Audio::Mixer *_mixer;
	Audio::SoundHandle *_effectsHandle;
	char _abtLookupTable[256] = {0};

	byte decompDelta1(int16 *curVal, byte **src, byte **dst, byte count);
	byte decompDelta2(int16 *curVal, byte **src, byte **dst, byte count);
	byte decompDelta4(int16 *curVal, byte **src, byte **dst, byte count);
	
	byte* abtDecomp(Common::File *fd, int *size, int *freq);

public:
	SoundManager(WWEngine *vm, Audio::Mixer *mixer);
	~SoundManager();

	void playSound(const char *filename, bool flag, int defaultFreq = 9000);
	bool isSFXPlaying();

	void syncVolume();

	void stopSound();
};

class MusicManager : public Audio::MidiPlayer {
private:
	//WWEngine *_vm;
	byte *_music;
	// Set when the driver is a Miles driver (AdLib with MIDPAK.AD, MT-32 or GM), which scales the volume itself
	MidiDriver_Multisource *_milesDriver = nullptr;

	// MidiDriver_BASE interface implementation
	void send(uint32 b) override;

public:
	MusicManager(WWEngine *vm);
	~MusicManager() override;

	bool checkMidiDone();

	void midiRepeat();
	void stopSong();

	void playMusic(const char *filename, bool loop = false);

	void setLoop(bool loop);
	void syncSoundSettings();
};
} // End of namespace WW

#endif /* WW_SOUND_H*/
