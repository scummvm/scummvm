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

#ifndef NGI_BARMALEI_SOUND_H
#define NGI_BARMALEI_SOUND_H

#include "audio/mixer.h"
#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/stream.h"

#include "ngi/adv/barmalei/data.h"
#include "ngi/adv/barmalei/cdmusic.h"

namespace NGI {

namespace DT {
struct SceneSound;
}

class MfcArchive;
class NlLibrary;

namespace Barmalei {

class Sound;
class SoundList;
class SoundSystem;

/** The bytes of a wave file: the buffers that DuplicateSoundBuffer makes share them */
typedef Common::SharedPtr<Common::Array<byte> > WaveData;

/** What a wave file says (wav_open, wav_read): the format and the data chunk */
struct WaveInfo {
	uint16 _tag = 0;
	uint16 _channels = 0;
	uint32 _rate = 0;
	uint32 _bytesPerSecond = 0;
	uint16 _bits = 0;
	uint32 _dataOffset = 0;
	uint32 _dataSize = 0;
};

/** The RIFF, fmt and data chunks as mmioDescend finds them; false where the original fails */
bool parseWave(const byte *data, uint size, WaveInfo &info);

/** An IDirectSoundBuffer on the mixer: volume and pan in hundredths of a dB, range checked */
class SoundBuffer {
public:
	enum {
		// the status of GetStatus
		kStatusPlaying = 1,
		kStatusBufferLost = 2,
		kStatusLooping = 4,
		// the flag of Play
		kPlayLooping = 1,
		kVolumeMin = -10000,
		kPanMax = 10000,
		kFrequencyMin = 100,
		kFrequencyMax = 100000
	};

	SoundBuffer(const WaveData &wave, const WaveInfo &info, Audio::Mixer::SoundType type);
	~SoundBuffer();

	/** GetVolume */
	int volume() const { return _volume; }
	/** SetVolume: false for a value outside -10000 .. 0 */
	bool setVolume(int volume);
	/** GetPan */
	int pan() const { return _pan; }
	/** SetPan: false for a value outside -10000 .. 10000 */
	bool setPan(int pan);
	/** GetFrequency: the rate that plays, the one of the file after SetFrequency(0) */
	int frequency() const { return _frequency; }
	/** SetFrequency: 0 is the rate of the file, 100 .. 100000 else */
	bool setFrequency(int frequency);
	/** GetStatus */
	uint32 status() const;
	/** SetCurrentPosition: a buffer that is not playing starts at its beginning */
	void setPosition(uint32 position);
	/** GetCurrentPosition: the play cursor in bytes of the data, 0 for a buffer that is not playing */
	uint32 playPosition() const;
	/** Play: a buffer that plays goes on */
	void play(uint32 flags);
	/** Stop */
	void stop();
	/** DuplicateSoundBuffer: the same wave with the volume, the pan and the frequency of now */
	SoundBuffer *duplicate() const;
	/** The type of the mixer for the next Play */
	void setType(Audio::Mixer::SoundType type) { _type = type; }

	const WaveInfo &info() const { return _info; }
	const Audio::SoundHandle &handle() const { return _handle; }
	/** The size of the data of the buffer (the Lock of the whole buffer) */
	uint32 size() const { return _info._dataSize; }

private:
	WaveData _wave;
	WaveInfo _info;
	Audio::Mixer::SoundType _type;
	Audio::SoundHandle _handle;
	int _volume = 0;
	int _pan = 0;
	int _frequency = 0;
	bool _looping = false;
};

/** What the sounds need from the scene logic */
class SoundHost {
public:
	virtual ~SoundHost() {}

	/** Scene_getAniById (4771F0): the position (+16, +20) of the object, false without one */
	virtual bool aniPosition(uint16 aniId, int &x, int &y) = 0;
};

/** A sound of a scene (Sound, 0x58 bytes, 4CF790): the wave of the library and its buffers */
class Sound {
public:
	enum {
		kDuplicates = 7
	};

	explicit Sound(SoundSystem &system);
	~Sound();

	/** Sound_ctorFromArchive (47B940): the entry of a .sls and its wave from the library */
	bool read(MfcArchive &file, const NlLibrary *library);

	/** +40 */
	int id() const { return _id; }
	/** +4: the file name of the wave as the list has it */
	const Common::String &fileName() const { return _fileName; }
	/** +48: the object of the scene that the sound belongs to, 0 for none */
	uint16 aniId() const { return _aniId; }
	/** +48 set to 0: the sound is not tied to an object any more */
	void setAniId(uint16 id) { _aniId = id; }
	/** +52: the buffer of DirectSound, null until the sound is loaded */
	SoundBuffer *buffer() const { return _buffer.get(); }
	/** +56 .. +80 */
	SoundBuffer *duplicate(int index) const { return _duplicates[index].get(); }
	/** +84: the wave of the library */
	const WaveData &wave() const { return _wave; }
	/** The type that the mixer plays the sound as */
	void setType(Audio::Mixer::SoundType type) { _type = type; }
	Audio::Mixer::SoundType type() const { return _type; }

	/** Sound_load (47BB50): the buffer from the wave, at the full volume */
	void load();
	/** Sound_play (47BC80): flag 1 loops; a sound that plays goes on a duplicate of its buffer */
	void play(uint32 flags);
	/** Sound_release (47BD80): the duplicates and the buffer */
	void release();
	/** Sound_getDurationMs (47BBE0): the length in the ticks of the game (dword_4E1D84 a second) */
	int durationTicks();
	/** Sound_setVolumePan (47CFE0) */
	void setVolumePan(int volume, int pan);
	/** sound_updatePanVolume (47D000): the volume and pan from the place of the object */
	void updatePanVolume();

private:
	SoundSystem &_system;
	int _id = 0;
	Common::String _fileName;
	uint16 _aniId = 0;
	WaveData _wave;
	Audio::Mixer::SoundType _type = Audio::Mixer::kSFXSoundType;
	Common::ScopedPtr<SoundBuffer> _buffer;
	Common::ScopedPtr<SoundBuffer> _duplicates[kDuplicates];

	void makeBuffer();
};

/** The sounds of a scene (SoundList, 12 bytes): sorted by the id, with the wave library open */
class SoundList {
public:
	explicit SoundList(SoundSystem &system);
	~SoundList();

	/** SoundList_ctorFromArchive (47BDD0): the entries of the .sls, the waves from the library file */
	bool load(Common::SeekableReadStream &sls, const Common::String &library);

	/** SoundList_getCount (47C090) */
	int count() const { return _sounds.size(); }
	/** SoundList_getSound (47C0A0) */
	Sound *at(int index) const { return _sounds[index].get(); }
	/** SoundList_getSoundById (47C020): the search of the original, which halves the list by the id */
	Sound *byId(int id) const;
	/** SoundList_clear (47BF10) */
	void clear();
	/** SoundList_callSlot0 (47BF70): the buffers of all sounds */
	void loadAll();
	/** SoundList_loadAll (47BF90): the buffers of all sounds are released */
	void releaseAll();
	/** SoundList_reloadLost (47BFB0): the sounds that do not play are released */
	void releaseIdle();
	/** The type that the mixer plays the sounds as (the voices are speech) */
	void setType(Audio::Mixer::SoundType type);

private:
	SoundSystem &_system;
	Common::Array<Common::SharedPtr<Sound> > _sounds;
	Common::ScopedPtr<NlLibrary> _library;
};

/** The sound of the game: the primary buffer, the volumes, the lists in use, the music, the disc */
class SoundSystem {
public:
	explicit SoundSystem(SoundHost *host);
	~SoundSystem();

	/** App_createWindowAndInit (462E70): DirectSoundCreate; without a mixer the sound is off */
	bool init(bool wanted);
	/** dword_4E1B40 */
	bool enabled() const { return _enabled; }
	/** dword_4E1B40 = 0 */
	void disable() { _enabled = false; }
	/** ppDS: DirectSound is there, so buffers can be made */
	bool directSound() const { return _primary; }
	/** App_ExitInstance (464550) and fatalError (462A50): the sounds are released, the disc stops */
	void shutdown();

	/** Scene_ctorFromArchive (46A6E0): the .sls of the scene and its library; null without them */
	SoundList *loadList(int sceneId);
	/** The list of the scene that loadList made */
	SoundList *list(int sceneId) const;
	/** The scene is deleted: its list goes away (and out of the stack of lists) */
	void releaseList(int sceneId);
	/** True while the sound belongs to a list that is loaded (a pointer kept over a scene unload) */
	bool owns(const Sound *sound) const;
	/** sound_findById (47C800): the first list of the stack that has the sound */
	Sound *findSound(int id) const;
	/** sound_resetAllVolumes (47D520): every sound but the music goes to the full volume */
	void resetAllVolumes();
	/** globalMessageHandler (47D240): 1008 updates all sounds, the message of a sound plays it */
	bool onMessage(int kind);
	/** palette_fade (4799C0): the music is quieter by 40 every fifth step, else the disc */
	void fadeOutStep(int mode);
	/** palette_fadeIn (479C30): the music gets louder by 50 a step up to its volume, else the disc */
	void fadeInStep(int mode);

	/** The type that the mixer plays the sound as: the music, or the type of its list */
	Audio::Mixer::SoundType typeOf(const Sound &sound) const;

	SoundHost *host() const { return _host; }
	CdMusic &disc() { return _disc; }

	/** dword_4E9B58 and dword_4E9B9C: the lists of the sounds that play, the first the oldest */
	Common::Array<SoundList *> _lists;
	/** dword_4E9BB8 and dword_4E9BBC: the lists of the two scenes whose sounds the hero groups fade */
	SoundList *_heroLists[2] = {nullptr, nullptr};
	/** dword_4E96EC: the sound of the stage that the fades act on */
	Sound *_music = nullptr;
	/** dword_4E9B48: the volume of a sound in the scene */
	int _fullVolume = 0;
	/** dword_4E1D94: the volume below which a sound is not played (-3500 at the start) */
	int _minVolume = -3500;
	/** dword_4E9B4C: the volume of the music (-500 at InitInstance) */
	int _musicVolume = 0;
	/** dword_4E1D84: the ticks of the game in a second (12 or 24) */
	int _ticksPerSecond = 12;
	/** stru_4E96D0: the part of the scene that is on the screen, the corners included */
	Common::Rect _view = Common::Rect(0, 0, 799, 599);

private:
	SoundHost *_host;
	bool _enabled = false;
	/** The primary buffer exists (dword_4E9B44) */
	bool _primary = false;
	CdMusic _disc;
	Common::HashMap<int, Common::SharedPtr<SoundList> > _sceneLists;
};

/** The groups of heroes of hero.000 and a flag each (heroGroup_*, 47DBA0 .. 47E220) */
class HeroGroups {
public:
	HeroGroups(const Heroes &heroes, SoundSystem &sound);

	/** heroGroup_contains (47DD20): the group that starts with `first` has the object */
	bool contains(int16 aniId, int16 first) const;
	/** heroGroup_findFlag (47DDB0): a group has both objects */
	bool findFlag(int16 first, int16 second) const;
	/** heroGroup_findIndex (47E220): the first group whose first object shares a group with it */
	int findIndex(int16 aniId) const;
	/** heroGroup_getFlag (47E0F0) */
	bool getFlag(int16 aniId) const;
	/** HeroTable_anyEnabled (47E150) */
	bool anyEnabled() const;
	/** heroGroup_setFlag (47E170): false when no group has the object */
	bool setFlag(int16 aniId, bool enabled);
	/** HeroTable_clearFlags (47E200) */
	void clearFlags();
	/** heroGroup_fadeOut (47DE40): the sounds of the group stop and its flag is cleared */
	void fadeOut(int16 aniId);
	/** heroGroup_fadeIn (47DF90): the sounds of the group are 1000 quieter and its flag is cleared */
	void fadeIn(int16 aniId);

private:
	const Heroes &_heroes;
	SoundSystem &_sound;
	Common::Array<bool> _flags;

	int16 firstOf(uint group) const;
	void clearFlagOf(int16 aniId);
	bool groupHas(uint group, int16 aniId) const;
};

/** The rows of the sound lists of the scenes of the project for the Sounds tool */
bool collectSoundRows(const SoundSystem &system, Common::Array<DT::SceneSound> &rows);

} // End of namespace Barmalei

} // End of namespace NGI

#endif
