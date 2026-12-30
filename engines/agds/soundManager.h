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

#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include "audio/mixer.h"
#include "common/array.h"
#include "common/hashmap.h"
#include "common/list.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Common {
class SeekableReadStream;
}

namespace Audio {
class SeekableAudioStream;
}

namespace AGDS {
class AGDSEngine;
class Process;

struct SoundDescriptor {
	Process *process = nullptr;
	Common::String resource;
	Common::String filename;
	Common::String phaseVar;
	bool startPlaying = true;
	int volume = 100;
	int pan = 0;
	int id = -1;
	bool ambient = false;
	Audio::Mixer::SoundType sampleType = Audio::Mixer::kSFXSoundType;
	int delay = -1;
	int periodic = 0;
	int random = 0;
	int cycles = 1;
};

struct Sound {
	SoundDescriptor desc;
	Audio::SoundHandle handle;
	int wait;
	Sound(const SoundDescriptor &desc_) : desc(desc_), handle(), wait(0) {
	}

	int leftVolume() const {
		return desc.pan < 0 ? desc.volume : desc.volume * (100 - desc.pan) / 100;
	}

	int rightVolume() const {
		return desc.pan < 0 ? desc.volume * (100 + desc.pan) / 100 : desc.volume;
	}
};

class SoundManager {
	using SoundList = Common::List<Sound>;
	int _nextId;
	AGDSEngine *_engine;
	Audio::Mixer *_mixer;
	SoundList _sounds;

	static const int kSoundGroupCount = 11;
	static const uint kSoundGroupSize = 10;
	struct GroupSample {
		Common::String filename;
		int id = -1; // last playback
	};
	Common::Array<GroupSample> _groups[kSoundGroupCount];
	int _stepVolume;

	static bool validGroup(int group);

	static Audio::SeekableAudioStream *openStream(const Common::String &filename);
	void start(Sound &sound, Audio::SeekableAudioStream *stream);
	void restart(Sound &sound);
	int pause(const SoundDescriptor &desc) const;

public:
	SoundManager(AGDSEngine *engine, Audio::Mixer *mixer) : _nextId(1), _engine(engine), _mixer(mixer), _stepVolume(100) {}
	void tick();
	void addToGroup(int group, const Common::String &filename);
	void clearGroup(int group);
	void playRandomFromGroup(int group, int left, int right);
	int stepVolume() const {
		return _stepVolume;
	}
	void stepVolume(int volume) {
		_stepVolume = volume;
	}
	int play(SoundDescriptor desc);
	void setVolumeAndPan(Sound &sound, int volume, int pan);
	bool playing(int id) const;
	void stopAll();
	void stopAllFrom(const Process *process);
	void stop(int id);
	void stopScreenSounds(int ambientId, int syncId);
	const Sound *find(int id) const;
	Sound *findSampleByPhaseVar(const Common::String &phaseVar);
};

} // End of namespace AGDS

#endif /* AGDS_SOUND_MANAGER_H */
