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
#include "common/memstream.h"
#include "common/system.h"

#include "audio/audiostream.h"
#include "audio/decoders/wave.h"
#include "audio/mixer.h"

#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

// DirectSound buffers are streams on the ScummVM mixer (D-c): a buffer exists once the wave
// was read, Play starts a stream, a pause keeps the handle paused

// the sound lists of the scenes, g_soundLists (47FF70; data 47FF74, count 47FF78)
// (a pointer: created with the first list, deleted with the last)
static Common::Array<PSoundList *> *g_soundLists = nullptr;

// the clock of the culled buffers, the game ms of the updates (the recorder replays it)
static uint32 g_soundClock = 0;

static uint32 soundNow() {
	return g_soundClock;
}

void soundClockAdvance(uint32 ms) {
	g_soundClock += ms;
}

// wave bytes of a file or of a member of the library, 0 size when there is none
static byte *readWave(const Common::Path &path, NGIArchive *lib, uint &size) {
	Common::SeekableReadStream *stream = nullptr;

	if (lib)
		stream = lib->createReadStreamForMember(path);
	else
		stream = SearchMan.createReadStreamForMember(path);

	size = 0;

	if (!stream)
		return nullptr;

	byte *data = static_cast<byte *>(malloc(stream->size()));

	if (data) {
		size = stream->read(data, stream->size());

		if (size != (uint)stream->size()) {
			::free(data);
			data = nullptr;
			size = 0;
		}
	}

	delete stream;

	return data;
}

// DirectSound -10000 is silent and 0 full, the mixer takes 0..255 (as NGI::Sound::attenuate)
static byte mixerVolume(int volume) {
	return (byte)CLIP((volume + 10000) / 39, 0, 255);
}

static int8 mixerBalance(int pan) {
	return (int8)CLIP(pan / 78, -127, 127);
}

int PSound::slotCount() const {
	return g_ngi->usesEngine2006() ? kSlotCountMax : kSlotCount;
}

// Sound_ctorFromVar (428740)
PSound::PSound(int sceneId, GameVar *var, NGIArchive *lib) {
	_id = var->getAttrAsInt("id");

	const char *title = var->getAttrAsString("title");

	if (title)
		_title = title;

	_flags = var->getAttrAsInt("dwFlags");

	if (lib) {
		const Common::String name = Common::String::format("%08i.wav", _id);

		_data = readWave(Common::Path(name, '\\'), lib, _dataSize);
	} else {
		const Common::String dir = g_ngi->_game->soundDirName(sceneId);

		// genSoundFileName (431960)
		if (_flags & 2)
			_path = Common::String::format("SOUNDS\\%s\\TALKS\\%08i_%.50s.wav", dir.c_str(), _id, _title.c_str());
		else
			_path = Common::String::format("SOUNDS\\%s\\%08i_%.50s.wav", dir.c_str(), _id, _title.c_str());
	}
}

PSound::~PSound() {
	free();

	::free(_data);
}

// sound_loadWavBuffer (43C900): the wave is read and checked
bool PSound::createBuffer() {
	if (!_data && !_path.empty()) {
		_data = readWave(Common::Path(g_ngi->_game->waveFileName(_path), '\\'), nullptr, _dataSize);

		if (!_data)
			warning("Cannot open the wave %s", transCyrillic(_path));
	}

	if (!_data)
		return false;

	Common::MemoryReadStream *stream = new Common::MemoryReadStream(_data, _dataSize, DisposeAfterUse::NO);
	Audio::SeekableAudioStream *check = Audio::makeWAVStream(stream, DisposeAfterUse::YES);

	if (!check)
		return false;

	_lengthMs = check->getLength().msecs();

	delete check;

	return true;
}

// Sound_updateVolume (428920)
void PSound::updateVolume() {
	// a lost buffer (DSBSTATUS_BUFFERLOST) does not exist on the mixer: only the first case is left
	if (_main._buffer)
		return;

	_main._buffer = createBuffer();

	if (_main._buffer)
		setVolume(_main, g_ngi->_sfxVolume);
}

// Sound_free (428DC0)
void PSound::free() {
	stop();

	for (int i = slotCount() - 1; i >= 0; i--)
		_dups[i]._buffer = false;

	_main._buffer = false;
}

// a culled buffer plays logically until the natural end of the wave (a loop never ends)
bool PSound::isPlaying(const SoundSlot &slot) {
	if (!slot._buffer || slot._paused)
		return false;

	if (slot._culled)
		return (slot._playFlags & kPlayLooping) || soundNow() - slot._startTime < slot._owner->_lengthMs;

	return g_ngi->_mixer->isSoundHandleActive(slot._handle);
}

// lostpilots only (the mixer has 32 channels, DirectSound mixes any number of buffers)
bool PSound::cullsSilent() const {
	return g_ngi->_game->cullsSilentSounds() && _lengthMs != 0;
}

// a silent buffer gives its channel back, it comes back with the wave position of the clock
void PSound::updateCulling(SoundSlot &slot) {
	if (!slot._buffer || slot._paused || !slot._owner || !slot._owner->cullsSilent())
		return;

	const bool silent = slot._volume <= -10000;

	if (slot._culled && !silent) {
		slot._culled = false;
		slot._owner->playStream(slot, soundNow() - slot._startTime);
	} else if (!slot._culled && silent && g_ngi->_mixer->isSoundHandleActive(slot._handle)) {
		g_ngi->_mixer->stopHandle(slot._handle);
		slot._culled = true;
	}
}

void PSound::applyMixer(SoundSlot &slot) {
	updateCulling(slot);

	if (!g_ngi->_mixer->isSoundHandleActive(slot._handle))
		return;

	g_ngi->_mixer->setChannelVolume(slot._handle, mixerVolume(slot._volume));
	g_ngi->_mixer->setChannelBalance(slot._handle, mixerBalance(slot._pan));
}

// IDirectSoundBuffer::SetVolume
void PSound::setVolume(SoundSlot &slot, int volume) {
	slot._volume = volume;

	applyMixer(slot);
}

// IDirectSoundBuffer::SetPan
void PSound::setPan(SoundSlot &slot, int pan) {
	slot._pan = pan;

	applyMixer(slot);
}

// IDirectSoundBuffer::Stop
void PSound::stopSlot(SoundSlot &slot) {
	g_ngi->_mixer->stopHandle(slot._handle);

	slot._paused = false;
	slot._culled = false;
}

// IDirectSoundBuffer::SetCurrentPosition(0) and Play(0, 0, flags)
void PSound::startSlot(SoundSlot &slot, int flags) {
	debug(1, "Sound: start %08i %s flags %d", _id, transCyrillic(_title), flags);

	g_ngi->_mixer->stopHandle(slot._handle);

	slot._paused = false;
	slot._culled = false;
	slot._owner = this;
	slot._playFlags = flags;
	slot._startTime = soundNow();

	// Play fails with DSERR_INVALIDPARAM for a flag it does not know: the sound stays silent
	if (flags & ~kPlayKnownFlags)
		return;

	// a silent buffer starts without a channel
	if (cullsSilent() && slot._volume <= -10000) {
		slot._culled = true;

		return;
	}

	playStream(slot, 0);
}

// the stream of the wave on the mixer, offsetMs into the wave (a loop wraps)
void PSound::playStream(SoundSlot &slot, uint32 offsetMs) {
	Common::MemoryReadStream *data = new Common::MemoryReadStream(_data, _dataSize, DisposeAfterUse::NO);
	Audio::SeekableAudioStream *wave = Audio::makeWAVStream(data, DisposeAfterUse::YES);

	if (!wave)
		return;

	Audio::AudioStream *stream = wave;

	if (offsetMs && _lengthMs) {
		if (slot._playFlags & kPlayLooping)
			offsetMs %= _lengthMs;

		if (offsetMs >= _lengthMs) {
			delete wave;

			return;
		}

		wave->seek(Audio::Timestamp(offsetMs));
	}

	if (slot._playFlags & kPlayLooping)
		stream = new Audio::LoopingAudioStream(wave, 0);

	g_ngi->_mixer->playStream(Audio::Mixer::kSFXSoundType, &slot._handle, stream, -1, mixerVolume(slot._volume),
			mixerBalance(slot._pan));
}

// Sound_play (4289C0), 200601 (41EE20): the start of a buffer. The 200601 build sets volume and pan
// (SetVolume and SetPan, or the ani of the slot as it was) before Play and stores the ani after it
void PSound::playSlot(SoundSlot &slot, int flags, int aniId, int aniCopyId, int volume, int pan) {
	slot._culled = false;

	if (g_ngi->usesEngine2006()) {
		if (volume == -1) {
			setPanAndVolumeByStaticAni(slot);
		} else {
			setVolume(slot, volume);
			setPan(slot, pan);
		}

		startSlot(slot, flags);

		slot._aniId = aniId;
		slot._aniCopyId = aniCopyId;
		slot._savedPos = 0;
		slot._loop = (flags & kPlayLooping) ? 1 : 0;

		return;
	}

	startSlot(slot, flags);

	slot._aniId = aniId;
	slot._aniCopyId = aniCopyId;
	slot._savedPos = 0;
	slot._loop = (flags & kPlayLooping) ? 1 : 0;

	setPanAndVolumeByStaticAni(slot);
}

// the buffers that hold a mixer channel now
static int activeVoices() {
	int count = 0;

	if (!g_soundLists)
		return 0;

	for (uint i = 0; i < g_soundLists->size(); i++) {
		const Common::Array<PSound *> &sounds = (*g_soundLists)[i]->_sounds;

		for (uint j = 0; j < sounds.size(); j++) {
			PSound *sound = sounds[j];

			if (!sound)
				continue;

			if (PSound::isPlaying(sound->_main) && !sound->_main._culled)
				count++;

			for (int k = 0; k < kSlotCountMax; k++) {
				if (PSound::isPlaying(sound->_dups[k]) && !sound->_dups[k]._culled)
					count++;
			}
		}
	}

	return count;
}

// Sound_play (4289C0), 41EE20: the buffer that plays (null on the first play in 4289C0)
SoundSlot *PSound::play(int flags, int aniId, int aniCopyId, int volume, int pan) {
	// Sound_play (41EF30) has no limit, a start above the host mixer limit is dropped
	const int voices = g_ngi->_game->maxSoundVoices();

	if (voices && !(flags & kPlayLooping) && activeVoices() >= voices)
		return nullptr;

	if (!_main._buffer) {
		updateVolume();

		if (!_main._buffer)
			return nullptr;

		playSlot(_main, flags, aniId, aniCopyId, volume, pan);

		return g_ngi->usesEngine2006() ? &_main : nullptr;
	}

	if (!isPlaying(_main) && !_main._savedPos) {
		playSlot(_main, flags, aniId, aniCopyId, volume, pan);

		return &_main;
	}

	int index = 0;

	while (_dups[index]._buffer) {
		if (!isPlaying(_dups[index]) && !_dups[index]._savedPos)
			break;

		if (++index >= slotCount())
			return nullptr;
	}

	SoundSlot &slot = _dups[index];

	// IDirectSound::DuplicateSoundBuffer
	if (!slot._buffer)
		slot._buffer = _main._buffer;

	if (!slot._buffer)
		return nullptr;

	playSlot(slot, flags, aniId, aniCopyId, volume, pan);

	return &slot;
}

// Sound_stop (428BB0)
void PSound::stop() {
	for (int i = 0; i < slotCount(); i++) {
		SoundSlot &slot = _dups[i];

		// Stop and Release
		if (slot._buffer) {
			stopSlot(slot);
			slot._buffer = false;
		}

		slot._savedPos = 0;
		slot._loop = 0;
	}

	// Stop: a paused buffer is stopped as well, it has no position to come back to
	if (_main._buffer)
		stopSlot(_main);

	_main._savedPos = 0;
	_main._loop = 0;
}

// Sound_setPanAndVolumeByStaticAni (428C70)
void PSound::setPanAndVolumeByStaticAni(SoundSlot &slot) {
	if (!slot._buffer)
		return;

	// 425300 of dobrynya
	if (g_ngi->_game->panNeedsScene() && !g_ngi->_currentScene)
		return;

	AniObject *ani = nullptr;

	if ((_flags & kFlagByAni) && slot._aniId && g_ngi->_currentScene)
		ani = g_ngi->_currentScene->findAniObjectById(slot._aniId, slot._aniCopyId);

	if (!ani) {
		setVolume(slot, g_ngi->_sfxVolume);
		setPan(slot, 0);

		return;
	}

	const int posX = ani->pivotX();
	const Common::Rect &rc = g_ngi->_sceneRect;
	int distance = 0;

	if (posX < rc.left)
		distance = rc.left - posX;
	else if (posX > rc.right)
		distance = posX - rc.right;

	if (distance > 800) {
		setVolume(slot, -3500);

		return;
	}

	setVolume(slot, (800 - distance) * (g_ngi->_sfxVolume + 3500) / 800 - 3500);

	const int pan = posX - (rc.left + rc.right) / 2;

	setPan(slot, CLIP(pan, -10000, 10000));
}

// Sound_updatePanAll (428C30)
void PSound::updatePanAll() {
	if (!_main._buffer)
		return;

	setPanAndVolumeByStaticAni(_main);

	for (int i = 0; i < slotCount(); i++) {
		if (!_dups[i]._buffer)
			break;

		setPanAndVolumeByStaticAni(_dups[i]);
	}
}

// Sound_getStatus (428E10): DSBSTATUS_PLAYING of the main buffer
int PSound::getStatus() {
	if (!_main._buffer)
		return 0;

	return isPlaying(_main) ? 1 : 0;
}

// SoundSlot_pause (429570)
bool PSound::slotPause(SoundSlot &slot) {
	if (slot._buffer && isPlaying(slot)) {
		if (!slot._culled)
			g_ngi->_mixer->pauseHandle(slot._handle, true);

		slot._pausedAt = soundNow();
		slot._paused = true;
		slot._savedPos = 1;
	}

	return true;
}

// SoundSlot_resume (4295D0)
bool PSound::slotResume(SoundSlot &slot) {
	if (slot._buffer && slot._savedPos) {
		if (isPlaying(slot))
			return false;

		if (!slot._culled)
			g_ngi->_mixer->pauseHandle(slot._handle, false);

		// the clock of the wave does not run during the pause
		slot._startTime += soundNow() - slot._pausedAt;
		slot._paused = false;
		slot._savedPos = 0;

		updateCulling(slot);
	}

	return true;
}

// Sound_pause (429510)
void PSound::pause() {
	slotPause(_main);

	for (int i = 0; i < slotCount(); i++)
		slotPause(_dups[i]);
}

// Sound_resume (429540)
void PSound::resume() {
	slotResume(_main);

	for (int i = 0; i < slotCount(); i++)
		slotResume(_dups[i]);
}

// SoundList_ctor (428E30)
PSoundList::PSoundList() {
	if (!g_soundLists)
		g_soundLists = new Common::Array<PSoundList *>();

	g_soundLists->push_back(this);
}

// SoundList dtor (428ED0)
PSoundList::~PSoundList() {
	free();

	// the NGIArchive constructor and destructor set the current library, rsOpenLib does not
	Common::Archive *current = g_ngi->_currArchive;

	delete _lib;
	g_ngi->_currArchive = current;

	for (uint i = 0; i < g_soundLists->size(); i++) {
		if ((*g_soundLists)[i] == this) {
			g_soundLists->remove_at(i);
			break;
		}
	}

	if (g_soundLists->empty()) {
		delete g_soundLists;
		g_soundLists = nullptr;
	}
}

// SoundList_free (428F90)
void PSoundList::free() {
	for (uint i = 0; i < _sounds.size(); i++)
		delete _sounds[i];

	_sounds.clear();
}

// SoundList_freeAll (41F4F0)
void PSoundList::freeBuffers() {
	for (uint i = 0; i < _sounds.size(); i++)
		_sounds[i]->free();
}

// SoundList_loadFromVar (429050)
bool PSoundList::loadFromVar(int sceneId, GameVar *var) {
	bool any = false;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), "SOUND")) {
			any = true;
			break;
		}
	}

	if (!any)
		return true;

	// useSoundLibs (47FFF8): the waves are in the libraries unless the command line says -sl;
	// 200601 never sets dword_5152C8, the waves are loose files (SoundList_loadFromXml 41F420)
	if (g_ngi->_game->usesSoundLibs()) {
		Common::Archive *current = g_ngi->_currArchive;

		_lib = makeNGIArchive(Common::Path(Common::String::format("%08i.nls", sceneId)));
		g_ngi->_currArchive = current;
	}

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), "SOUND"))
			_sounds.push_back(new PSound(sceneId, child, _lib));
	}

	return true;
}

const Common::Array<PSoundList *> *soundLists() {
	return g_soundLists;
}

PSoundList *SoundList_create() {
	return new PSoundList();
}

bool SoundList_loadFromVar(PSoundList *list, int sceneId, GameVar *var) {
	return list->loadFromVar(sceneId, var);
}

void SoundList_destroy(PSoundList *list) {
	delete list;
}

// SoundList_updateVolume (428FE0)
void SoundList_updateVolume(PSoundList *list) {
	for (uint i = 0; i < list->_sounds.size(); i++)
		list->_sounds[i]->updateVolume();
}

// SoundList_getSound (429010)
PSound *SoundList_getSound(PSoundList *list, int id) {
	for (uint i = 0; i < list->_sounds.size(); i++) {
		if (list->_sounds[i]->_id == id)
			return list->_sounds[i];
	}

	return nullptr;
}

// sound_findById (4292B0)
PSound *sound_findById(int id) {
	if (!g_soundLists)
		return nullptr;

	for (uint i = 0; i < g_soundLists->size(); i++) {
		PSound *sound = SoundList_getSound((*g_soundLists)[i], id);

		if (sound)
			return sound;
	}

	return nullptr;
}

// sound_playById (4292F0)
int sound_playById(int id, int flags, int aniId, int aniCopyId) {
	PSound *sound = sound_findById(id);

	if (!sound)
		return 0;

	sound->play(flags, aniId, aniCopyId);

	return 1;
}

// sound_stopById (429320)
int sound_stopById(int id) {
	PSound *sound = sound_findById(id);

	if (!sound)
		return 0;

	sound->stop();

	return 1;
}

// the sounds of every list, in order of the lists
static void forEachSound(void (PSound::*method)()) {
	if (!g_soundLists)
		return;

	for (uint i = 0; i < g_soundLists->size(); i++) {
		PSoundList *list = (*g_soundLists)[i];

		for (uint j = 0; j < list->_sounds.size(); j++)
			(list->_sounds[j]->*method)();
	}
}

// preload_unloadSounds (402450) of every list
void soundLists_freeExcept(const Common::Array<PSound *> &kept) {
	if (!g_soundLists)
		return;

	for (uint i = 0; i < g_soundLists->size(); i++) {
		PSoundList *list = (*g_soundLists)[i];

		for (uint j = 0; j < list->_sounds.size(); j++) {
			bool found = false;

			for (uint k = 0; k < kept.size(); k++) {
				if (kept[k] == list->_sounds[j])
					found = true;
			}

			if (!found)
				list->_sounds[j]->free();
		}
	}
}

// soundLists_updatePanAll (429350)
void soundLists_updatePanAll() {
	forEachSound(&PSound::updatePanAll);
}

// soundLists_stopAll (4293A0)
void soundLists_stopAll() {
	forEachSound(&PSound::stop);
}

// soundLists_fadeOutAndStop (4293F0)
void soundLists_fadeOutAndStop(uint ms) {
	const int volume = g_ngi->_sfxVolume;

	while (g_ngi->_sfxVolume > -3000) {
		g_ngi->_sfxVolume -= 300;

		soundLists_updatePanAll();

		g_system->delayMillis(ms / 10);
	}

	soundLists_stopAll();

	g_ngi->_sfxVolume = volume;
}

// soundLists_pauseAll (429450)
void soundLists_pauseAll() {
	forEachSound(&PSound::pause);
}

// soundLists_resumeAll (4294A0)
void soundLists_resumeAll() {
	forEachSound(&PSound::resume);
}

} // End of namespace Popovich

} // End of namespace NGI
