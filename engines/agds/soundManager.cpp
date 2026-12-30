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
		auto &phaseVar = sound.desc.phaseVar;

		bool active = playing(sound.desc.id);
		if (!phaseVar.empty() && (!sound.desc.startPlaying || sound.desc.ambient)) {
			int value = _engine->getGlobal(sound.desc.phaseVar);
			if (value <= 1) {
				if (value == 1 && !active) {
					debug(AGDSEngine::kScriptDebugLevel, "sample %s:%s resets phase var to 0", sound.desc.resource.c_str(), sound.desc.filename.c_str());
					_engine->setGlobal(phaseVar, 0);
				}
			} else if (value & 2) {
				debug(AGDSEngine::kScriptDebugLevel, "sample %s:%s restarts (via phase var)", sound.desc.resource.c_str(), sound.desc.filename.c_str());
				_engine->setGlobal(phaseVar, 1);
				_mixer->stopID(sound.desc.id);
				restart(sound);
			} else if (value & 4) {
				debug(AGDSEngine::kScriptDebugLevel, "sample %s:%s stops (via phase var)", sound.desc.resource.c_str(), sound.desc.filename.c_str());
				_mixer->stopID(sound.desc.id);
				_engine->setGlobal(phaseVar, 0);
				it = _sounds.erase(it);
				continue;
			}
			++it;
		} else if (active) {
			++it;
		} else if (sound.wait > 0) {
			--sound.wait;
			if (sound.wait == 0)
				debug(AGDSEngine::kScriptDebugLevel, "wait finished for sample %s:%s", sound.desc.resource.c_str(), sound.desc.filename.c_str());
			++it;
		} else if (--sound.desc.cycles > 0 || sound.desc.periodic > 0 || sound.desc.random > 0) {
			sound.wait = pause(sound.desc);
			restart(sound);
			++it;
		} else {
			if (!phaseVar.empty()) {
				_engine->setGlobal(phaseVar, 0);
			} else if (sound.desc.process && sound.desc.process->passive()) {
				debug("sample %s:%s finished, waking %s", sound.desc.resource.c_str(), sound.desc.filename.c_str(), sound.desc.process->getName().c_str());
				sound.desc.process->activate();
			}
			it = _sounds.erase(it);
		}
	}
	_engine->runPendingReactivatedProcesses();
}

const Sound *SoundManager::find(int id) const {
	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		auto &sound = *i;
		if (sound.desc.id == id)
			return &sound;
	}
	return nullptr;
}

Sound *SoundManager::findSampleByPhaseVar(const Common::String &phaseVar) {
	if (phaseVar.empty())
		return nullptr;

	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		auto &sound = *i;
		if (sound.desc.phaseVar == phaseVar) {
			return &sound;
		}
	}
	return nullptr;
}

void SoundManager::stopAll() {
	_mixer->stopAll();
	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		auto &sound = *i;
		if (!sound.desc.phaseVar.empty())
			_engine->setGlobal(sound.desc.phaseVar, 0);
	}
	_sounds.clear();
}

void SoundManager::stopScreenSounds(int ambientId, int syncId) {
	for (auto i = _sounds.begin(); i != _sounds.end();) {
		auto &sound = *i;
		if (sound.desc.id != ambientId && sound.desc.id != syncId) {
			debug(AGDSEngine::kScriptDebugLevel, "stopping screen sound %s:%s", sound.desc.resource.c_str(), sound.desc.filename.c_str());
			_mixer->stopID(sound.desc.id);
			if (!sound.desc.phaseVar.empty())
				_engine->setGlobal(sound.desc.phaseVar, 0);
			i = _sounds.erase(i);
		} else {
			++i;
		}
	}
}

void SoundManager::stop(int id) {
	for (auto i = _sounds.begin(); i != _sounds.end(); ++i) {
		if (i->desc.id == id) {
			_mixer->stopID(id);
			_sounds.erase(i);
			return;
		}
	}
}

void SoundManager::stopAllFrom(const Process *process) {
	for (auto i = _sounds.begin(); i != _sounds.end();) {
		if (i->desc.process == process) {
			_mixer->stopID(i->desc.id);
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
		sound.desc.sampleType,
		&sound.handle, stream, sound.desc.id,
		sound.desc.volume * Audio::Mixer::kMaxChannelVolume / 100, sound.desc.pan * 127 / 100);
}

void SoundManager::restart(Sound &sound) {
	if (auto *stream = openStream(sound.desc.filename))
		start(sound, stream);
}

int SoundManager::pause(const SoundDescriptor &desc) const {
	return desc.periodic + _engine->getRandomNumber(desc.random);
}

bool SoundManager::validGroup(int group) {
	if (group >= 0 && group < kSoundGroupCount)
		return true;

	warning("invalid sound group %d", group);
	return false;
}

void SoundManager::addToGroup(int group, const Common::String &filename) {
	if (!validGroup(group))
		return;

	if (_groups[group].size() >= kSoundGroupSize) {
		warning("sound group %d is full, skipping %s", group, filename.c_str());
		return;
	}
	GroupSample sample;
	sample.filename = filename;
	_groups[group].push_back(sample);
}

void SoundManager::clearGroup(int group) {
	if (!validGroup(group))
		return;

	for (auto &sample : _groups[group]) {
		if (sample.id >= 0)
			stop(sample.id);
	}
	_groups[group].clear();
}

void SoundManager::playRandomFromGroup(int group, int left, int right) {
	if (!validGroup(group) || _groups[group].empty())
		return;

	auto &samples = _groups[group];
	uint first = _engine->getRandomNumber(samples.size());
	for (uint i = 0; i < samples.size(); ++i) {
		auto &sample = samples[(first + i) % samples.size()];
		if (sample.id >= 0 && playing(sample.id))
			continue;

		SoundDescriptor desc;
		desc.resource = sample.filename;
		desc.filename = sample.filename;
		desc.volume = MAX(left, right);
		if (desc.volume > 0)
			desc.pan = left > right ? right * 100 / left - 100 : 100 - left * 100 / right;
		sample.id = play(desc);
		return;
	}
}

int SoundManager::play(SoundDescriptor desc) {
	debug(8, "SoundMan::play(process: '%s', resource: '%s', filename: '%s', phaseVar: '%s', start: %d, volume: %d, pan: %d, id: %d, ambient: %d, delay: %d, periodic: %d, random: %d, cycles: %d", desc.process ? desc.process->getName().c_str() : "", desc.resource.c_str(), desc.filename.c_str(), desc.phaseVar.c_str(), desc.startPlaying, desc.volume, desc.pan, desc.id, desc.ambient, desc.delay, desc.periodic, desc.random, desc.cycles);
	if (desc.filename.empty())
		return -1;

	// a new ambient track always replaces the old one, even on a shared phase var
	if (!desc.ambient) {
		auto sample = findSampleByPhaseVar(desc.phaseVar);
		if (sample && playing(sample->desc.id)) {
			debug(8, "already playing");
			return sample->desc.id;
		}
	}
	if (!Common::File::exists(Common::Path{desc.filename})) {
		if (!desc.phaseVar.empty())
			_engine->setGlobal(desc.phaseVar, 1);
		warning("no sound %s", desc.filename.c_str());
		return -1;
	}
	if (desc.ambient) {
		desc.process = nullptr;
		desc.sampleType = Audio::Mixer::kMusicSoundType;
	}

	auto *stream = openStream(desc.filename);
	if (!stream) {
		warning("could not play sound %s", desc.filename.c_str());
		if (!desc.phaseVar.empty())
			_engine->setGlobal(desc.phaseVar, _engine->getGlobal(desc.phaseVar) ? 1 : 0);
		return -1;
	}
	if (desc.id == -1)
		desc.id = _nextId++;

	_sounds.push_back(Sound(desc));
	Sound &sound = _sounds.back();
	bool startNow = desc.startPlaying;
	if (startNow && !desc.ambient) {
		if (desc.delay > 0) {
			++sound.desc.cycles;
			sound.wait = desc.delay;
			startNow = false;
		} else if (desc.periodic != 0) {
			sound.wait = pause(desc);
			startNow = desc.delay == 0;
		}
	}
	if (startNow)
		start(sound, stream);
	else
		delete stream;
	if (desc.ambient)
		_mixer->loopChannel(sound.handle);
	// if (sound_off)
	//	setPhaseVar(_sounds.back(), 1);
	return desc.id;
}

void SoundManager::setVolumeAndPan(Sound &sound, int volume, int pan) {
	sound.desc.volume = volume;
	sound.desc.pan = pan;
	_mixer->setChannelVolume(sound.handle, volume * Audio::Mixer::kMaxChannelVolume / 100);
	_mixer->setChannelBalance(sound.handle, pan * 127 / 100);
}

bool SoundManager::playing(int id) const {
	return _mixer->isSoundIDActive(id);
}

} // namespace AGDS
