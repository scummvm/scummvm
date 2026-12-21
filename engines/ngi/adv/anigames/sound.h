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

#ifndef NGI_ANIGAMES_SOUND_H
#define NGI_ANIGAMES_SOUND_H

#include "common/array.h"
#include "common/ptr.h"

#include "common/hashmap.h"

#include "ngi/adv/anigames/interface.h"
#include "ngi/adv/barmalei/sound.h"

namespace NGI {

namespace AniGames {

class IniFile;

/** The volume 0.0 .. 1.0 of nas.dll as the hundredths of a decibel of the buffer (10003B40) */
int volumeToDecibels(float volume);

/** A sound of nas.dll (the object that CreateSound 100042F0 returns): a buffer on the mixer */
class Wave : public ISound {
public:
	Wave(const Barmalei::WaveData &wave, const Barmalei::WaveInfo &info, uint flags);

	/** Play (10003470): the buffer plays once or loops */
	void play(bool loop) override;
	/** Stop (100034A0) */
	void stop() override;
	/** SetVolume (100034F0): only a buffer made with the volume control takes it */
	void setVolume(float volume) override;
	/** GetStatus (100035A0) */
	bool isPlaying() override;

	uint flags() const { return _flags; }
	const Barmalei::SoundBuffer &buffer() const { return _buffer; }

private:
	uint _flags;
	Barmalei::SoundBuffer _buffer;
};

/** The sound manager of nas.dll (nsCreateSoundManager 10001010) */
class SoundManager {
public:
	/** The flags of CreateSound: the controls of the buffer (the others of nas.dll are not used) */
	enum {
		kControlVolume = 1,
		kControlFrequency = 2,
		kControlPan = 4
	};

	/** CreateSound (100042F0) with a wave in memory; null for a wave that is not a wave */
	ISound *create(const Common::Array<byte> &wave, uint flags);
	/** The mixer of the system (nsGetSysAudioMixer, slot 3): the volume of every sound */
	void setMixerVolume(float volume);
	/** The slot 2 of the mixer: the volume of every sound */
	float mixerVolume() const;
};

class Resources;

/** The sound functions of Leo.exe over the table of Resources: a sound is made at its first use */
class SoundBank {
public:
	explicit SoundBank(Resources *resources);

	/** Nas_init (411AE0): the volume of the settings, none when the key is missing */
	void init(const IniFile &ini);
	/** Sound_play (411C30): stopped first when asked */
	void play(int id, bool restart);
	/** Sound_isPlaying (411D20), Sound_stop (411CA0) */
	bool isPlaying(int id);
	void stop(int id);
	/** Sound_loop (411C70): the sound plays again and again */
	void loop(int id);
	/** Sound_setVolume (411CD0): the volume 0.0 .. 1.0 of one sound */
	void setSoundVolume(int id, float volume);
	/** Nas_getVolume (411BF0), Nas_setVolume (411BA0): 0 to 100 */
	int volume() const;
	void setVolume(int volume);

	// Resources_getSound (404330): a loop of the table has a volume control
	ISound *wave(int id);

private:
	Resources *_resources;
	SoundManager _manager;
	Common::HashMap<int, Common::SharedPtr<ISound> > _waves;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
