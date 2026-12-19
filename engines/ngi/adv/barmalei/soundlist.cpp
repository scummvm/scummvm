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

#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-sounds-data.h"
#include "ngi/ngiarchive.h"
#include "ngi/utils.h"
#include "ngi/adv/barmalei/sound.h"

namespace NGI {

namespace Barmalei {

namespace {

enum {
	// the message that puts the volume and pan of all sounds right
	kMessageUpdateSounds = 1008,
	// a step of the fade out of the music, a step of the fade in
	kFadeOutStep = 40,
	kFadeInStep = 50
};

} // End of anonymous namespace

SoundList::SoundList(SoundSystem &system) : _system(system) {
}

SoundList::~SoundList() {
	clear();
}

// SoundList_ctorFromArchive (47BDD0)
bool SoundList::load(Common::SeekableReadStream &sls, const Common::String &library) {
	MfcArchive archive(&sls);
	const uint32 count = archive.readUint32LE();

	if (!library.empty())
		_library.reset(new NlLibrary(Common::Path(library)));

	if (_library && !_library->isOpen())
		_library.reset();

	for (uint32 i = 0; i < count; i++) {
		Common::SharedPtr<Sound> sound(new Sound(_system));

		if (!sound->read(archive, _library.get()) || sls.err() || sls.eos()) {
			warning("SoundList::load: the list ends in the entry %u of %u", i, count);

			return false;
		}

		_sounds.push_back(sound);
	}

	return true;
}

// SoundList_getSoundById (47C020): the list is sorted, and the original halves it
Sound *SoundList::byId(int id) const {
	if (_sounds.empty())
		return nullptr;

	int low = 0;
	int high = _sounds.size() - 1;
	int middle = high / 2;

	for (;;) {
		Sound *sound = _sounds[middle].get();

		if (sound->id() == id)
			return sound;

		if (sound->id() > id)
			high = middle;
		else
			low = middle;

		const int previous = middle;

		middle = low + (high - low) / 2;

		if (middle == previous)
			break;
	}

	return _sounds[high]->id() == id ? _sounds[high].get() : nullptr;
}

// SoundList_clear (47BF10)
void SoundList::clear() {
	_sounds.clear();
}

// SoundList_callSlot0 (47BF70)
void SoundList::loadAll() {
	for (uint i = 0; i < _sounds.size(); i++)
		_sounds[i]->load();
}

// SoundList_loadAll (47BF90): the slot of the original is the one that releases
void SoundList::releaseAll() {
	for (uint i = 0; i < _sounds.size(); i++)
		_sounds[i]->release();
}

// SoundList_reloadLost (47BFB0)
void SoundList::releaseIdle() {
	warning("STUB/untested: SoundList::releaseIdle, the original has no caller");

	for (uint i = 0; i < _sounds.size(); i++) {
		Sound *sound = _sounds[i].get();

		if (!sound->buffer() || !(sound->buffer()->status() & (SoundBuffer::kStatusPlaying | SoundBuffer::kStatusLooping)))
			sound->release();
	}
}

void SoundList::setType(Audio::Mixer::SoundType type) {
	for (uint i = 0; i < _sounds.size(); i++)
		_sounds[i]->setType(type);
}

SoundSystem::SoundSystem(SoundHost *host) : _host(host) {
}

SoundSystem::~SoundSystem() {
	shutdown();
}

// App_createWindowAndInit (462E70)
bool SoundSystem::init(bool wanted) {
	_enabled = wanted && g_system->getMixer()->isReady();
	_primary = _enabled;
	_disc.init(_enabled);

	return _enabled;
}

// App_ExitInstance (464550)
void SoundSystem::shutdown() {
	_lists.clear();
	_heroLists[0] = nullptr;
	_heroLists[1] = nullptr;
	_music = nullptr;
	_sceneLists.clear();

	if (_enabled)
		_disc.shutdown();

	_enabled = false;
	_primary = false;
}

// Scene_ctorFromArchive (46A6E0): "0822.sls" and its library "00170822.nl"
SoundList *SoundSystem::loadList(int sceneId) {
	if (!_enabled)
		return nullptr;

	Common::File sls;

	if (!sls.open(Common::Path(Common::String::format("%04d.sls", sceneId))))
		return nullptr;

	Common::SharedPtr<SoundList> list(new SoundList(*this));

	if (!list->load(sls, Common::String::format("0017%04d.nl", sceneId)))
		return nullptr;

	_sceneLists[sceneId] = list;

	return list.get();
}

SoundList *SoundSystem::list(int sceneId) const {
	Common::HashMap<int, Common::SharedPtr<SoundList> >::const_iterator it = _sceneLists.find(sceneId);

	return it == _sceneLists.end() ? nullptr : it->_value.get();
}

void SoundSystem::releaseList(int sceneId) {
	SoundList *found = list(sceneId);

	if (!found)
		return;

	for (uint i = 0; i < _lists.size(); i++) {
		if (_lists[i] == found)
			_lists[i] = nullptr;
	}

	for (int i = 0; i < 2; i++) {
		if (_heroLists[i] == found)
			_heroLists[i] = nullptr;
	}

	if (_music) {
		for (int i = 0; i < found->count(); i++) {
			if (found->at(i) == _music)
				_music = nullptr;
		}
	}

	_sceneLists.erase(sceneId);
}

bool SoundSystem::owns(const Sound *sound) const {
	for (Common::HashMap<int, Common::SharedPtr<SoundList> >::const_iterator it = _sceneLists.begin(); it != _sceneLists.end(); ++it) {
		for (int i = 0; i < it->_value->count(); i++) {
			if (it->_value->at(i) == sound)
				return true;
		}
	}

	return false;
}

// sound_findById (47C800)
Sound *SoundSystem::findSound(int id) const {
	for (uint i = 0; i < _lists.size(); i++) {
		// crash guard: the original asks a list that is not there
		if (!_lists[i])
			continue;

		Sound *sound = _lists[i]->byId(id);

		if (sound)
			return sound;
	}

	return nullptr;
}

// sound_resetAllVolumes (47D520)
void SoundSystem::resetAllVolumes() {
	for (uint i = 0; i < _lists.size(); i++) {
		if (!_lists[i])
			continue;

		for (int j = 0; j < _lists[i]->count(); j++) {
			Sound *sound = _lists[i]->at(j);

			if (sound == _music || !sound->buffer())
				continue;

			sound->buffer()->setVolume(_fullVolume);
			sound->buffer()->setPan(0);
		}
	}
}

// globalMessageHandler (47D240)
bool SoundSystem::onMessage(int kind) {
	if (!_enabled)
		return false;

	if (kind == kMessageUpdateSounds) {
		for (uint i = 0; i < _lists.size(); i++) {
			if (!_lists[i])
				continue;

			for (int j = 0; j < _lists[i]->count(); j++)
				_lists[i]->at(j)->updatePanVolume();
		}

		return false;
	}

	Sound *sound = findSound(kind);

	if (!sound)
		return false;

	if (!sound->buffer())
		sound->load();

	SoundBuffer *buffer = sound->buffer();

	if (!buffer)
		return false;

	int x = 0;
	int y = 0;

	if (sound->aniId() && _host && _host->aniPosition(sound->aniId(), x, y)) {
		sound->updatePanVolume();
	} else {
		buffer->setVolume(_fullVolume);
		buffer->setPan(0);
	}

	if (buffer->volume() > _minVolume)
		sound->play(0);

	return true;
}

// palette_fade (4799C0)
void SoundSystem::fadeOutStep(int mode) {
	if (_music && _music->buffer()) {
		const int volume = _music->buffer()->volume();

		_music->buffer()->setVolume(volume <= SoundBuffer::kVolumeMin ? SoundBuffer::kVolumeMin : volume - kFadeOutStep);
	} else {
		_disc.volumeTick(mode);
	}
}

// palette_fadeIn (479C30)
void SoundSystem::fadeInStep(int mode) {
	if (_music && _music->buffer() && !_music->aniId()) {
		const int volume = _music->buffer()->volume();

		_music->buffer()->setVolume(volume >= _musicVolume - kFadeInStep ? _musicVolume : volume + kFadeInStep);
	} else {
		_disc.volumeTick(mode);
	}
}

Audio::Mixer::SoundType SoundSystem::typeOf(const Sound &sound) const {
	return &sound == _music ? Audio::Mixer::kMusicSoundType : sound.type();
}

// A row per sound of the lists of the scenes of the project
bool collectSoundRows(const SoundSystem &system, Common::Array<DT::SceneSound> &rows) {
	if (!g_ngi->_gameProject || !g_ngi->_gameProject->_sceneTagList)
		return true;

	for (SceneTagList::const_iterator tag = g_ngi->_gameProject->_sceneTagList->begin(); tag != g_ngi->_gameProject->_sceneTagList->end(); ++tag) {
		const SoundList *list = system.list(tag->_sceneId);

		for (int i = 0; list && i < list->count(); i++) {
			const Sound *sound = list->at(i);
			DT::SceneSound row;
			const SoundBuffer *buffer = sound->buffer();

			row._list = tag->_sceneId;
			row._id = sound->id();
			row._file = sound->fileName();

			// the name of the wave in the library: the list names it with its folder
			const uint slash = row._file.findLastOf('\\');

			if (slash != Common::String::npos)
				row._file = row._file.substr(slash + 1);

			row._inLibrary = true;
			row._name = sound->aniId() ? Common::String::format("object %d", sound->aniId()) : Common::String();
			row._type = system.typeOf(*sound) == Audio::Mixer::kSpeechSoundType ? "speech" :
				(system.typeOf(*sound) == Audio::Mixer::kMusicSoundType ? "music" : "effect");

			if (buffer) {
				row._playing = (buffer->status() & SoundBuffer::kStatusPlaying) != 0;
				row._looped = (buffer->status() & SoundBuffer::kStatusLooping) != 0;
				row._volume = row._playing ? g_system->getMixer()->getChannelVolume(buffer->handle()) : -1;
			}

			row._copies = row._playing ? 1 : 0;

			for (int d = 0; d < Sound::kDuplicates; d++) {
				if (sound->duplicate(d) && (sound->duplicate(d)->status() & SoundBuffer::kStatusPlaying))
					row._copies++;
			}

			rows.push_back(row);
		}
	}

	return true;
}

} // End of namespace Barmalei

} // End of namespace NGI
