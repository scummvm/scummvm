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

#include "agds/soundManager.h"
#include "agds/agds.h"
#include "agds/object.h"
#include "agds/process.h"
#include "audio/audiostream.h"
#include "audio/decoders/vorbis.h"
#include "audio/decoders/wave.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/textconsole.h"

namespace AGDS {

void SoundManager::tick() {
	for (auto it = _sounds.begin(); it != _sounds.end();) {
		Sound &sound = *it;
		auto &phaseVar = sound.phaseVar;

		bool active = playing(sound.id);
		if (!sound.phaseVar.empty()) {
			int value = _engine->getGlobal(sound.phaseVar);
			if (value <= 1) {
				if (value == 1 && !active) {
					debug("sample %s:%s resets phase var to 0", sound.resource.c_str(), sound.filename.c_str());
					_engine->setGlobal(phaseVar, 0);
				}
			} else if (value & 2) {
				debug("sample %s:%s restarts (via phase var)", sound.resource.c_str(), sound.filename.c_str());
				_engine->setGlobal(phaseVar, 1);
				_mixer->stopID(sound.id);
				if (auto *stream = openStream(sound.filename))
					start(sound, stream);
			} else if (value & 4) {
				debug("sample %s:%s stops (via phase var)", sound.resource.c_str(), sound.filename.c_str());
				_mixer->stopID(sound.id);
				_engine->setGlobal(phaseVar, 0);
				it = _sounds.erase(it);
				continue;
			}
			++it;
		} else if (!active) {
			if (sound.process && sound.process->passive()) {
				debug("sample %s:%s finished, waking %s", sound.resource.c_str(), sound.filename.c_str(), sound.process->getName().c_str());
				sound.process->activate();
			}
			it = _sounds.erase(it);
		} else
			++it;
	}
	_engine->runPendingReactivatedProcesses();
}

const Sound *SoundManager::find(int id) const {
	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		auto &sound = *i;
		if (sound.id == id)
			return &sound;
	}
	return nullptr;
}

Sound *SoundManager::findSampleByPhaseVar(const Common::String &phaseVar) {
	if (phaseVar.empty())
		return nullptr;

	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		auto &sound = *i;
		if (sound.phaseVar == phaseVar) {
			return &sound;
		}
	}
	return nullptr;
}

void SoundManager::stopAll() {
	_mixer->stopAll();
	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		auto &sound = *i;
		if (!sound.phaseVar.empty())
			_engine->setGlobal(sound.phaseVar, 0);
	}
	_sounds.clear();
}

void SoundManager::stopScreenSounds(int ambientId, int syncId) {
	for (auto i = _sounds.begin(); i != _sounds.end();) {
		auto &sound = *i;
		if (sound.id != ambientId && sound.id != syncId) {
			debug("stopping screen sound %s:%s", sound.resource.c_str(), sound.filename.c_str());
			_mixer->stopID(sound.id);
			if (!sound.phaseVar.empty())
				_engine->setGlobal(sound.phaseVar, 0);
			i = _sounds.erase(i);
		} else {
			++i;
		}
	}
}

void SoundManager::stop(int id) {
	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		if (i->id == id) {
			_mixer->stopID(id);
			_sounds.erase(i);
			return;
		}
	}
}

void SoundManager::stopAllFrom(const Process *process) {
	for (auto i = _sounds.begin(); i != _sounds.end();) {
		if (i->process == process) {
			_mixer->stopID(i->id);
			i = _sounds.erase(i);
		} else {
			++i;
		}
	}
}

Audio::SeekableAudioStream *SoundManager::openStream(const Common::String &filename) {
	Common::ScopedPtr<Common::File> file(new Common::File());
	if (!file->open(Common::Path{filename}))
		return nullptr;

	Common::String lname(filename);
	lname.toLowercase();
#ifdef USE_VORBIS
	if (lname.hasSuffix(".ogg"))
		return Audio::makeVorbisStream(file.release(), DisposeAfterUse::YES);
#endif
	if (lname.hasSuffix(".wav"))
		return Audio::makeWAVStream(file.release(), DisposeAfterUse::YES);
	return nullptr;
}

void SoundManager::start(Sound &sound, Audio::SeekableAudioStream *stream) {
	_mixer->playStream(
		sound.sampleType,
		&sound.handle, stream, sound.id,
		sound.volume * Audio::Mixer::kMaxChannelVolume / 100, sound.pan * 127 / 100);
}

int SoundManager::play(Process *process, const Common::String &resource, const Common::String &filename, const Common::String &phaseVar, bool startPlaying, int volume, int pan, int id, bool ambient, Audio::Mixer::SoundType sampleType) {
	debug("SoundMan::play(process: '%s', resource: '%s', filename: '%s', phaseVar: '%s', start: %d, volume: %d, pan: %d, id: %d, ambient: %d", process ? process->getName().c_str() : "", resource.c_str(), filename.c_str(), phaseVar.c_str(), startPlaying, volume, pan, id, ambient);
	if (filename.empty())
		return -1;

	// a new ambient track always replaces the old one, even on a shared phase var
	if (!ambient) {
		auto sample = findSampleByPhaseVar(phaseVar);
		if (sample && playing(sample->id)) {
			debug("already playing");
			return sample->id;
		}
	}
	if (!Common::File::exists(Common::Path{filename})) {
		if (!phaseVar.empty())
			_engine->setGlobal(phaseVar, 1);
		warning("no sound %s", filename.c_str());
		return -1;
	}
	if (ambient) {
		process = nullptr;
		sampleType = Audio::Mixer::kMusicSoundType;
	}

	auto *stream = openStream(filename);
	if (!stream) {
		warning("could not play sound %s", filename.c_str());
		if (!phaseVar.empty())
			_engine->setGlobal(phaseVar, _engine->getGlobal(phaseVar) ? 1 : 0);
		return -1;
	}
	if (id == -1)
		id = _nextId++;

	_sounds.push_back(Sound(id, process, resource, filename, phaseVar, volume, pan, 0, sampleType));
	Sound &sound = _sounds.back();
	if (startPlaying)
		start(sound, stream);
	else
		delete stream;
	if (ambient)
		_mixer->loopChannel(sound.handle);
	// if (sound_off)
	//	setPhaseVar(_sounds.back(), 1);
	return id;
}

void SoundManager::setVolumeAndPan(Sound &sound, int volume, int pan) {
	sound.volume = volume;
	sound.pan = pan;
	_mixer->setChannelVolume(sound.handle, volume * Audio::Mixer::kMaxChannelVolume / 100);
	_mixer->setChannelBalance(sound.handle, pan * 127 / 100);
}

bool SoundManager::playing(int id) const {
	return _mixer->isSoundIDActive(id);
}

} // namespace AGDS
