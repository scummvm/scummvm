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

#ifndef NGI_SOUND_H
#define NGI_SOUND_H

#include "common/array.h"
#include "common/ptr.h"
#include "audio/mixer.h"

namespace NGI {

class XmlNode;

class Sound : public MemoryObject {
	int _id;
	int _flags = 0;
	byte *_soundData;
	Audio::SoundHandle *_handle;
	Common::Array<Audio::SoundHandle> _sources; // CSound +48: the sources started since the last stop

public:
	enum { kEffect = 0, kSpeech = 1, kMusic = 2 };
	int _objectId;

	Sound();
	/** CSound::CSound (124A5C): the SOUND node of the scene; +4 (streamed) is flags == kMusic */
	Sound(const XmlNode &node, int sceneId);
	~Sound() override;

	virtual bool load(MfcArchive &file, Common::Archive *archive);
	bool load(MfcArchive &file) override { assert(0); return false; } // Disable base class
	void updateVolume();
	int getId() const { return _id; }
	int getFlags() const { return _flags; }
	Audio::SoundHandle *getHandle() const { return _handle; }
	bool isPlaying() const;

	// CSound::Play (125338): volume and pan 0..100 (below 0: the settings), scene 0: the current one
	void play(int loop, int creator = 0, float volume = -1, float pan = -1, int sceneId = 0);
	void unload();
	int getVolume();
	/** CSound::IsPlayed (124C54): runs or is paused (music: always once started), in the scene */
	bool isPlayed(int sceneId) const;
	/** CSound::Stop (124BEC): stops every source of the sound and forgets the scene (+68) */
	void stop();
	/** CSound::Update (124C90): a started sound that is not looped and no longer plays is stopped */
	void update();
	void pause(bool paused);
	bool isPaused(int sceneId) const;

	void setPanAndVolumeByStaticAni();
	void attenuate(int vol, int pan);
	// 201509: CSound::Attenuate (124D40) with volume and pan 0..100, the one without them (1250DC)
	// takes the volume of the settings, CSound::AttenuateByFlag (125108)
	void attenuate(float volume, float pan);
	void attenuate();
	void attenuateByFlag(int flags);

	/** CSound::isLooped (+64): the sound was started with a loop */
	bool isLooped() const { return _looped; }
	/** CSound +68: the scene that was current when the sound was started (CSound::Play) */
	int getSceneId() const { return _sceneId; }
	void setSceneId(int sceneId) { _sceneId = sceneId; }

private:
	// the gain curve of the original and the pan as the mixer takes them
	static void mixerValues(float volume, float pan, byte &channelVolume, int8 &balance);

	bool _looped = false;
	int _sceneId = 0;
	bool _hasSource = false; // CSound +44: a source was started and not stopped since
	bool _loaded = false; // CSound +76
	bool _paused = false; // the last source is paused

	// PP_Sample_Play / PlayStream: a new source on the mixer, silent until attenuate()
	bool startSource(bool loop);
	// the Windows games play a WAV on one handle
	void playWave(int loop, int sceneId);

	// CSound::Load (124B68): an effect is read once, the music streams from its file
	void loadSample();
	// CSound::Unload (124B90)
	void unloadSample();
};

class SoundList : public CObject {
	Common::Array<Sound *> _soundItems;
	Common::ScopedPtr<Common::Archive> _libHandle;
	bool _ownsSounds = false; // archives: the list owns them, XML: the sound manager

 public:
	~SoundList() override;
	virtual bool load(MfcArchive &file, const Common::Path &fname);
	bool load(MfcArchive &file) override { assert(0); return false; } // Disable base class
	bool loadFile(const Common::Path &fname, const Common::Path &libname);

	int getCount() { return _soundItems.size(); }
	Sound &getSoundByIndex(int idx) { return *_soundItems[idx]; }
	/** CScene::Init: the sound of a SOUND node joins the list */
	void addSound(Sound *sound);
	void stopByCreator(int objectId);
	Sound *getSound(int id);
};

} // End of namespace NGI

#endif /* NGI_SOUND_H */
