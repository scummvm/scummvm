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

#include "ngi/ngi.h"
#include "ngi/soundmanager.h"

#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/ngiarchive.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlnode.h"
#include "ngi/messages.h"
#include "ngi/statics.h"

#include "common/config-manager.h"
#include "common/memstream.h"
#include "audio/mixer.h"
#include "audio/audiostream.h"
#include "audio/decoders/vorbis.h"
#include "audio/decoders/wave.h"

namespace NGI {

SoundList::~SoundList() {
	if (_ownsSounds) {
		for (Sound *sound : _soundItems)
			delete sound;
	}
}

bool SoundList::load(MfcArchive &file, const Common::Path &fname) {
	debugC(5, kDebugLoading, "SoundList::load()");

	uint32 count = file.readUint32LE();
	_soundItems.resize(count);

	if (!fname.empty()) {
		_libHandle.reset(g_ngi->_game->createLibrary(fname));
	} else {
		_libHandle.reset();
	}

	_ownsSounds = true;
	for (uint i = 0; i < count; i++) {
		_soundItems[i] = new Sound();
		_soundItems[i]->load(file, _libHandle.get());
	}

	return true;
}

bool SoundList::loadFile(const Common::Path &fname, const Common::Path &libname) {
	Common::File file;

	if (!file.open(fname))
		return false;

	MfcArchive archive(&file);

	return load(archive, libname);
}

Sound *SoundList::getSound(int id) {
	for (uint i = 0; i < _soundItems.size(); ++i) {
		if (_soundItems[i]->getId() == id)
			return _soundItems[i];
	}
	return nullptr;
}

Sound::Sound() :
	_id(0),
	_soundData(nullptr),
	_handle(new Audio::SoundHandle()),
	_objectId(0) {}

// CSound::CSound (124A5C)
Sound::Sound(const XmlNode &node, int sceneId) : Sound() {
	_id = g_ngi->_gameProject->_objectIds.find(node.attrStr("id", ""));
	_flags = node.attrInt("flags", 0);
	_memfilename = PathManager::makeSoundPath(sceneId, node.attrStr("file", ""), (_flags & kSpeech) != 0);
}

// CScene::Init SOUND (123748): CSoundManager::AddSound takes the sound
void SoundList::addSound(Sound *sound) {
	if (g_ngi->_soundManager.addSound(sound))
		_soundItems.push_back(sound);
}

void SoundList::stopByCreator(int objectId) {
	for (Sound *sound : _soundItems) {
		if (sound->_objectId == objectId)
			sound->stop();
	}
}

Sound::~Sound() {
	if (g_ngi)
		g_ngi->_soundManager.removeSound(this);
	unload();
	delete _handle;
}

// CSoundManager::~CSoundManager (125488)
SoundManager::~SoundManager() {
	while (!_sounds.empty()) {
		Sound *sound = _sounds.back();
		_sounds.pop_back();
		delete sound;
	}
}

// CSoundManager::AddSound (1215B0): a map by id, a second sound of the id is deleted
bool SoundManager::addSound(Sound *sound) {
	uint pos = 0;
	while (pos < _sounds.size() && static_cast<uint>(_sounds[pos]->getId()) < static_cast<uint>(sound->getId()))
		pos++;
	if (pos < _sounds.size() && _sounds[pos]->getId() == sound->getId()) {
		delete sound;
		return false;
	}
	_sounds.insert_at(pos, sound);
	return true;
}

void SoundManager::removeSound(Sound *sound) {
	for (uint i = 0; i < _sounds.size(); i++) {
		if (_sounds[i] == sound) {
			_sounds.remove_at(i);
			return;
		}
	}
}

Sound *SoundManager::getSound(int id) const {
	for (Sound *sound : _sounds) {
		if (sound->getId() == id)
			return sound;
	}
	return nullptr;
}

// CSoundManager::IsPaused (1251D0)
bool SoundManager::isPaused(int soundId, int sceneId) const {
	const Sound *sound = getSound(soundId);
	return sound && sound->isPaused(sceneId);
}

// CSoundManager::GetCurrentMusId (124F14): the walk of the map goes by the id
int SoundManager::getCurrentMusId() const {
	int result = 0;
	for (const Sound *sound : _sounds) {
		const int id = sound->getId();
		if (sound->getFlags() == Sound::kMusic && (!result || id < result) && getSound(id)->isPlayed(0))
			result = id;
	}
	return result;
}

// CSoundManager::Play (1253E8)
void SoundManager::play(int soundId, int loop, float volume, float pan, int creator) {
	if (Sound *sound = getSound(soundId))
		sound->play(loop, creator, volume, pan, 0);
}

// CSoundManager::PlayInScene (125428): an unknown id does nothing
void SoundManager::playInScene(int sceneId, int soundId, int loop, float volume, float pan, int creator) {
	if (Sound *sound = getSound(soundId))
		sound->play(loop, creator, volume, pan, sceneId);
}

// CSoundManager::IsPlayed (12519E)
bool SoundManager::isPlayed(int soundId, int sceneId) const {
	const Sound *sound = getSound(soundId);
	return sound && sound->isPlayed(sceneId);
}

// CSoundManager::Stop (125202)
void SoundManager::stop(int soundId) {
	if (Sound *sound = getSound(soundId))
		sound->stop();
}

// CSoundManager::Pause (12522C)
void SoundManager::pause(int soundId) {
	if (Sound *sound = getSound(soundId))
		sound->pause(true);
}

// CSoundManager::Resume (125256)
void SoundManager::resume(int soundId) {
	if (Sound *sound = getSound(soundId))
		sound->pause(false);
}

// CSoundManager::Update (124EA2)
void SoundManager::update() {
	for (Sound *sound : _sounds)
		sound->update();
}

// CSoundManager::PauseAll (124F4C)
void SoundManager::pauseAll() {
	for (Sound *sound : _sounds)
		sound->pause(true);
}

// CSoundManager::PauseAllSounds (124F6E)
void SoundManager::pauseAllSounds(bool includeLooped) {
	for (Sound *sound : _sounds) {
		if (!(sound->getFlags() & 2) && (includeLooped || !sound->isLooped()))
			sound->pause(true);
	}
}

// CSoundManager::ResumeAll (124FAA)
void SoundManager::resumeAll() {
	for (Sound *sound : _sounds)
		sound->pause(false);
}

// CSoundManager::PauseInScene (124FCC)
void SoundManager::pauseInScene(int sceneId) {
	for (Sound *sound : _sounds) {
		if (sound->getSceneId() == sceneId)
			sound->pause(true);
	}
}

// CSoundManager::ResumeInScene (124FF6)
void SoundManager::resumeInScene(int sceneId) {
	for (Sound *sound : _sounds) {
		if (sound->getSceneId() == sceneId)
			sound->pause(false);
	}
}

// CSoundManager::ResumeMusicInScene (125020)
void SoundManager::resumeMusicInScene(int sceneId) {
	for (Sound *sound : _sounds) {
		if (sound->getSceneId() == sceneId && (sound->getFlags() & 2))
			sound->pause(false);
	}
}

// CSoundManager::StopInScene (125050)
void SoundManager::stopInScene(int sceneId) {
	for (Sound *sound : _sounds) {
		if (sound->getSceneId() == sceneId)
			sound->stop();
	}
}

// CSoundManager::StopAll (124EC8)
void SoundManager::stopAll() {
	for (Sound *sound : _sounds)
		sound->stop();
}

// CSoundManager::Attenuate (12513C)
void SoundManager::attenuate() {
	for (Sound *sound : _sounds) {
		if (sound->isPlayed(0))
			sound->attenuate();
	}
}

// CSoundManager::AttenuateByFlag (125116)
void SoundManager::attenuateByFlag(int flags) {
	for (Sound *sound : _sounds)
		sound->attenuateByFlag(flags);
}

// CSoundManager::StopByCreator (12507A)
void SoundManager::stopByCreator(int creator) {
	for (Sound *sound : _sounds) {
		if (sound->_objectId == creator && !sound->isLooped())
			sound->stop();
	}
}

// CSoundManager::StopAllSoundsByFlag (124EEA)
void SoundManager::stopAllSoundsByFlag(int flags) {
	for (Sound *sound : _sounds) {
		if (sound->getFlags() == flags)
			sound->stop();
	}
}

bool Sound::load(MfcArchive &file, Common::Archive *archive) {
	debugC(5, kDebugLoading, "Sound::load()");

	MemoryObject::load(file);

	_id = file.readUint32LE();
	/*_description = */file.readPascalString();

	// SoundEntry_ctor (401000, 199705): the sounds have no object
	if (g_ngi->_gameProjectVersion >= 6)
		_objectId = file.readSint16LE();

	if (archive && archive->hasFile(_memfilename)) {
		Common::SeekableReadStream *s = archive->createReadStreamForMember(_memfilename);

		_soundData = (byte *)calloc(s->size(), 1);

		s->read(_soundData, s->size());

		delete s;
	}

	return true;
}

void Sound::updateVolume() {
	// not needed in our implementation
}

void Sound::setPanAndVolumeByStaticAni() {
	// the 2015 build does not pan by the position of the animation
	if (!_objectId || g_ngi->_gameVersion >= 201501)
		return;

	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(_objectId);
	if (!ani)
		return;

	int a, b;

	if (ani->pivotX() >= g_ngi->_sceneRect.left) {
		int par, pan;

		if (ani->pivotX() <= g_ngi->_sceneRect.right) {
			int dx;

			if (ani->pivotY() <= g_ngi->_sceneRect.bottom) {
				if (ani->pivotY() >= g_ngi->_sceneRect.top) {
					attenuate(g_ngi->_sfxVolume, 0);

					return;
				}
				dx = g_ngi->_sceneRect.top - ani->pivotY();
			} else {
				dx = ani->pivotY() - g_ngi->_sceneRect.bottom;
			}

			par = 0;

			if (dx > 800) {
				attenuate(-3500, 0);
				return;
			}

			pan = -3500;
			a = g_ngi->_sfxVolume - (-3500);
			b = 800 - dx;
		} else {
			int dx = ani->pivotX() - g_ngi->_sceneRect.right;

			if (dx > 800) {
				attenuate(-3500, 0);
				return;
			}

			pan = -3500;
			par = dx * (-3500) / -800;
			a = g_ngi->_sfxVolume - (-3500);
			b = 800 - dx;
		}

		int32 pp = b * a;

		attenuate(pan + pp / 800, par);

		return;
	}

	int dx = g_ngi->_sceneRect.left - ani->pivotX();
	if (dx <= 800) {
		int32 s = (800 - dx) * (g_ngi->_sfxVolume - (-3500));
		int32 p = -3500 + s / 800;

		if (p > g_ngi->_sfxVolume)
			p = g_ngi->_sfxVolume;

		attenuate(p, dx * (-3500) / 800);
	} else {
		attenuate(-3500, 0);
	}
}

void Sound::attenuate(int vol, int pan) {
	g_ngi->_mixer->setChannelVolume(*_handle, MIN((vol + 10000) / 39, 255)); // -10000..0
	g_ngi->_mixer->setChannelBalance(*_handle, CLIP(pan / 78, -127, 127)); // -10000..10000
}

// The gain is (1 - exp(-4.605 * volume / 100)) in percent (PP_Source_SetVolume), the pan is
// (pan - 50) / 100 as the x of the source (PP_Source_SetPan)
void Sound::mixerValues(float volume, float pan, byte &channelVolume, int8 &balance) {
	volume = CLIP(volume, 0.0f, 100.0f);
	pan = CLIP(pan, 0.0f, 100.0f);

	const float gain = (1.0f - expf(volume / 100.0f * -4.605f)) * 100.0f;
	const int percent = (int)(gain + 0.5f);

	channelVolume = (byte)((percent * Audio::Mixer::kMaxChannelVolume + 50) / 100);
	balance = (int8)CLIP(((int)(pan + 0.5f) - 50) * 127 / 50, -127, 127);
}

// CSound::Attenuate (124D40)
void Sound::attenuate(float volume, float pan) {
	byte channelVolume;
	int8 balance;

	mixerValues(volume, pan, channelVolume, balance);
	debugC(2, kDebugEvents, "Sound %d: volume %.1f pan %.1f -> channel %d balance %d", _id, volume, pan, channelVolume, balance);
	g_ngi->_mixer->setChannelVolume(*_handle, channelVolume);
	g_ngi->_mixer->setChannelBalance(*_handle, balance);
}

// CSound::Attenuate (1250DC): the music (flags 2) has its own volume
void Sound::attenuate() {
	attenuate((float)(_flags == kMusic ? g_ngi->getMusicSetting() : g_ngi->getSoundSetting()), 50.0f);
}

// CSound::AttenuateByFlag (125108)
void Sound::attenuateByFlag(int flags) {
	if (_flags == flags)
		attenuate();
}

// CSound::Play (125338)
void Sound::play(int loop, int creator, float volume, float pan, int sceneId) {
	if (g_ngi->_gameVersion < 201501) {
		playWave(loop, sceneId);
		return;
	}

	if (!_loaded)
		loadSample();
	_objectId = creator;
	if (!sceneId)
		sceneId = g_ngi->getCurrentScene()->_sceneId;
	_sceneId = sceneId;
	_looped = loop != 0;

	_hasSource = startSource(_looped);
	_sources.push_back(*_handle);

	if (volume < 0 || pan < 0)
		attenuate();
	else
		attenuate(volume, pan);
}

// PP_Sample_Play (ECDF0) / PP_Sample_PlayStream (ECC40): a streamed sound is never looped
bool Sound::startSource(bool loop) {
	*_handle = Audio::SoundHandle();
	_paused = false;

	Audio::RewindableAudioStream *stream = nullptr;
#ifdef USE_VORBIS
	Common::SeekableReadStream *data = nullptr;
	if (_flags == kMusic) {
		data = SearchMan.createReadStreamForMember(_memfilename);
	} else if (_data) {
		// the mixer owns its copy: the sample may be unloaded while the stream still runs
		byte *copy = static_cast<byte *>(malloc(_dataSize));
		memcpy(copy, _data, _dataSize);
		data = new Common::MemoryReadStream(copy, _dataSize, DisposeAfterUse::YES);
	}
	if (data)
		stream = Audio::makeVorbisStream(data, DisposeAfterUse::YES);
#endif
	if (!stream) {
		warning("Could not play sound %d (%s)", _id, transCyrillic(_memfilename.toString()));
		return false;
	}

	const bool music = _flags == kMusic;
	Audio::AudioStream *audioStream = new Audio::LoopingAudioStream(stream, (loop && !music) ? 0 : 1);
	g_ngi->_mixer->playStream(music ? Audio::Mixer::kMusicSoundType : Audio::Mixer::kSFXSoundType, _handle, audioStream, -1, 0);
	debugC(3, kDebugEvents, "Playing sound %d (%s), loop %d", _id, transCyrillic(_memfilename.toString()), loop);
	return true;
}

// sound_loadWave (4394C0) makes the buffer from the whole data chunk; the port drops a half sample
static void dropHalfSample(byte *data, uint size) {
	if (size < 12 || READ_BE_UINT32(data) != MKTAG('R', 'I', 'F', 'F'))
		return;

	uint blockAlign = 0;

	for (uint pos = 12; pos + 8 <= size;) {
		const uint32 tag = READ_BE_UINT32(data + pos);
		const uint32 length = READ_LE_UINT32(data + pos + 4);

		if (tag == MKTAG('f', 'm', 't', ' ') && length >= 16 && pos + 24 <= size) {
			if (READ_LE_UINT16(data + pos + 8) == 1)
				blockAlign = READ_LE_UINT16(data + pos + 20);
		} else if (tag == MKTAG('d', 'a', 't', 'a')) {
			if (blockAlign && length % blockAlign)
				WRITE_LE_UINT32(data + pos + 4, length - length % blockAlign);

			return;
		}

		pos += 8 + length + (length & 1);
	}
}

void Sound::playWave(int loop, int sceneId) {
	byte *soundData = loadData();

	if (g_ngi->_gameVersion == 200404)
		dropHalfSample(soundData, getDataSize());

	Common::MemoryReadStream *data = new Common::MemoryReadStream(soundData, getDataSize());
	Audio::RewindableAudioStream *stream = Audio::makeWAVStream(data, DisposeAfterUse::YES);
	if (!stream) {
		warning("Could not play sound %d (%s)", _id, transCyrillic(_memfilename.toString()));
		return;
	}
	Audio::AudioStream *audioStream = new Audio::LoopingAudioStream(stream, (loop == 1) ? 0 : 1);

	// Sound_play (4381F0): a sound that still plays starts again on a duplicate, up to 7 at once
	if (g_ngi->_gameVersion < 200408 && isPlaying()) {
		for (int i = (int)_sources.size() - 1; i >= 0; i--) {
			if (!g_ngi->_mixer->isSoundHandleActive(_sources[i]))
				_sources.remove_at(i);
		}

		if (_sources.size() >= 6) {
			delete audioStream;
			return;
		}

		Audio::SoundHandle duplicate;
		g_ngi->_mixer->playStream(Audio::Mixer::kSFXSoundType, &duplicate, audioStream);
		g_ngi->_mixer->setChannelVolume(duplicate, g_ngi->_mixer->getChannelVolume(*_handle));
		_sources.push_back(duplicate);
		return;
	}

	g_ngi->_mixer->stopHandle(*_handle);
	g_ngi->_mixer->playStream(Audio::Mixer::kSFXSoundType, _handle, audioStream);
	_looped = loop != 0;
	if (sceneId)
		_sceneId = sceneId;
	else
		_sceneId = g_ngi->getCurrentScene() ? g_ngi->getCurrentScene()->_sceneId : 0;
	_hasSource = true;
	debugC(3, kDebugEvents, "Playing sound %d (%s), loop %d", _id, transCyrillic(_memfilename.toString()), loop);
}

bool Sound::isPlaying() const {
	return g_ngi->_mixer->isSoundHandleActive(*_handle);
}

// CSound::IsPlayed (124C54)
bool Sound::isPlayed(int sceneId) const {
	if (!_hasSource)
		return false;
	if (_flags == kMusic)
		return true;
	return isPlaying() && (!sceneId || sceneId == _sceneId);
}

void Sound::unload() {
	stop();

	free(_soundData);
}

int Sound::getVolume() {
	return g_ngi->_mixer->getChannelVolume(*_handle) * 39;  // 0..10000
}

// CSound::IsPaused (124CD0): music that has stopped counts as paused too
bool Sound::isPaused(int sceneId) const {
	if (!_hasSource || (sceneId && sceneId != _sceneId))
		return false;
	if (_flags == kMusic)
		return _paused || !isPlaying();
	return _paused && isPlaying();
}

// CSound::Pause (124C30), CSound::Resume (124D10)
void Sound::pause(bool paused) {
	if (g_ngi->_gameVersion < 201501) {
		g_ngi->_mixer->pauseHandle(*_handle, paused);
		return;
	}
	if (!paused && !isPaused(0))
		return;
	for (const Audio::SoundHandle &handle : _sources) {
		// OpenAL does not count pauses, the mixer does
		g_ngi->_mixer->pauseHandle(handle, false);
		if (paused)
			g_ngi->_mixer->pauseHandle(handle, true);
	}
	_paused = paused;
}

// CSound::Load (124B68)
void Sound::loadSample() {
	if (_flags != kMusic) {
		freeData();
		if (Common::SeekableReadStream *file = SearchMan.createReadStreamForMember(_memfilename)) {
			_dataSize = file->size();
			_data = static_cast<byte *>(malloc(_dataSize));
			file->read(_data, _dataSize);
			delete file;
		}
	}
	_loaded = true;
}

// CSound::Unload (124B90)
void Sound::unloadSample() {
	freeData();
	_dataSize = 0;
	_loaded = false;
}

// CSound::Stop (124BEC)
void Sound::stop() {
	g_ngi->_mixer->stopHandle(*_handle);
	for (const Audio::SoundHandle &handle : _sources)
		g_ngi->_mixer->stopHandle(handle);
	_sources.clear();
	if (g_ngi->_gameVersion >= 201501) {
		unloadSample();
		_hasSource = false;
		_sceneId = 0;
	}
}

// CSound::Update (124C90)
void Sound::update() {
	if (!_hasSource)
		return;
	if (_flags == kMusic ? !isPlaying() : (!isPlaying() && !_looped))
		stop();
}

void NGIEngine::setSceneMusicParameters(GameVar *gvar) {
	stopSoundStream2();

	if (_mixer->isSoundHandleActive(_soundStream3))
		_mixer->stopHandle(_soundStream4);

	if (_musicLocal)
		stopAllSoundStreams();

	GameVar *var = gvar->getSubVarByName("MUSIC");

	for (int i = 0; i < 10; i++)
		_sceneTracks[i].clear();

	_numSceneTracks = 0;
	_sceneTrackHasSequence = false;

	if (!var)
		return;

	_musicGameVar = var;

	GameVar *tr = var->getSubVarByName("TRACKS");
	if (tr) {
		GameVar *sub = tr->_subVars;

		while (sub) {
			if (_musicAllowed & sub->_value.intValue) {
				_sceneTracks[_numSceneTracks] = sub->_varName;

				_numSceneTracks++;
			}

			sub = sub->_nextVarObj;
		}
	}

	_musicMinDelay = var->getSubVarAsInt("MINDELAY");
	_musicMaxDelay = var->getSubVarAsInt("MAXDELAY");
	_musicLocal = var->getSubVarAsInt("LOCAL");

	GameVar *seq = var->getSubVarByName("SEQUENCE");

	if (seq) {
		_sceneTrackHasSequence = true;

		_trackName = seq->_value.stringValue;
	}

	if (_musicLocal)
		stopAllSoundStreams();

	if (!_sceneTrackIsPlaying || _musicLocal)
		_trackStartDelay = var->getSubVarAsInt("STARTDELAY");
}

void NGIEngine::updateTrackDelay() {
	_sceneTrackIsPlaying = false;
	_trackStartDelay = _musicMinDelay + (_musicMaxDelay - _musicMinDelay) * (_updateTicks % 10) / 9;
}

void NGIEngine::startSceneTrack() {
	if (_sceneTrackIsPlaying) {
		if (!_mixer->isSoundHandleActive(_soundStream1)) { // Simulate end of sound callback
			updateTrackDelay();
		}
	}

	if (!_sceneTrackIsPlaying && _numSceneTracks > 0) {
		if (_trackStartDelay > 0) {
			_trackStartDelay--;
		} else {
			int trackNum = getSceneTrack();

			if (trackNum == -1) {
				_sceneTracksCurrentTrack = "silence";

				_trackStartDelay = 2880;
				_sceneTrackIsPlaying = 0;
			} else {
				_sceneTracksCurrentTrack = _sceneTracks[trackNum];

				startSoundStream1(_sceneTracksCurrentTrack);

				_sceneTrackIsPlaying = true;
			}
		}
	}
}

int NGIEngine::getSceneTrack() {
	int res;

	if (_sceneTrackHasSequence) {
		int num = _musicGameVar->getSubVarAsInt("TRACKS");

		if (_trackName[num + 1] == 's') { // 'silence'
			res = -1;
		} else {
			res = _trackName[num + 1] - '0';

			if (res < 0 || res >= _numSceneTracks)
				res = 0;
		}

		int track = num + 1;

		if (num + 2 >= (int)_trackName.size())
			track = 0;

		_musicGameVar->setSubVarAsInt("TRACKS", track);
	} else {
		res = _numSceneTracks * (_updateTicks % 10) / 10;
	}

	return res;
}

void NGIEngine::startSoundStream1(const Common::Path &trackName) {
	stopAllSoundStreams();

	playOggSound(trackName, _soundStream1);
}

void NGIEngine::playOggSound(const Common::Path &trackName, Audio::SoundHandle &stream) {
#ifdef USE_VORBIS
	if (_mixer->isSoundHandleActive(stream))
		return;

	Common::File *track = new Common::File();
	if (!track->open(trackName)) {
		warning("Could not open %s", transCyrillic(trackName.toString()));
		delete track;
		return;
	}
	Audio::RewindableAudioStream *ogg = Audio::makeVorbisStream(track, DisposeAfterUse::YES);
	_mixer->playStream(Audio::Mixer::kMusicSoundType, &stream, ogg);
#endif
}

void NGIEngine::stopAllSounds(int flags) {
	for (int i = 0; i < _currSoundListCount; i++)
		for (int j = 0; j < _currSoundList1[i]->getCount(); j++) {
			Sound &sound = _currSoundList1[i]->getSoundByIndex(j);
			if (flags == -1 || sound.getFlags() == flags)
				sound.stop();
		}
}

void NGIEngine::toggleMute() {
	if (_soundEnabled) {
		_sfxVolume = _sfxVolume != -10000 ? -10000 : 0;

		updateSoundVolume();
	}
}

Sound *NGIEngine::findSound(int id) const {
	// CSoundManager::Play (1253E8): any loaded sound of the id, not only of the current scene
	if (usesXMLProject())
		return _soundManager.getSound(id);

	for (int i = 0; i < _currSoundListCount; i++) {
		Sound *sound = _currSoundList1[i]->getSound(id);
		if (sound)
			return sound;
	}
	return nullptr;
}

void NGIEngine::playSound(int id, int flag, int creator, float volume, float pan) {
	// playSound (405210): every current sound list that holds the id plays it
	if (_gameVersion < 200408) {
		bool found = false;

		for (int i = 0; i < _currSoundListCount; i++) {
			Sound *snd = _currSoundList1[i]->getSound(id);
			if (snd) {
				snd->play(flag, creator, volume, pan);
				found = true;
			}
		}

		if (!found)
			warning("playSound: Can't find sound with ID %d", id);
		return;
	}

	Sound *sound = findSound(id);
	if (!sound) {
		warning("playSound: Can't find sound with ID %d", id);
		return;
	}

	sound->play(flag, creator, volume, pan);
}

// CSettings::GetSound (19E11E) and GetMusic (19E114): 0..100, kept as the ScummVM volumes (0..255)
int NGIEngine::getSoundSetting() {
	return (ConfMan.getInt("sfx_volume") * 100 + 127) / 255;
}

int NGIEngine::getMusicSetting() {
	return (ConfMan.getInt("music_volume") * 100 + 127) / 255;
}

// CSettings::SetSound (19E134) and SetMusic (19E128)
void NGIEngine::setSoundSetting(int volume) {
	ConfMan.setInt("sfx_volume", (CLIP(volume, 0, 100) * 255 + 50) / 100);
}

void NGIEngine::setMusicSetting(int volume) {
	ConfMan.setInt("music_volume", (CLIP(volume, 0, 100) * 255 + 50) / 100);
}

void NGIEngine::syncSoundSettings() {
	Engine::syncSoundSettings();

	if (_gameVersion >= 201501) {
		// the gain of every sound carries the volume (CSound::Attenuate), the mixer takes it at full
		_mixer->setVolumeForSoundType(Audio::Mixer::kSFXSoundType, Audio::Mixer::kMaxMixerVolume);
		_mixer->setVolumeForSoundType(Audio::Mixer::kMusicSoundType, Audio::Mixer::kMaxMixerVolume);
		_soundManager.attenuate();
	}
}

void NGIEngine::playTrack(GameVar *sceneVar, const char *name, bool delayed) {
	if (_mixer->isSoundHandleActive(_soundStream3))
		_mixer->stopHandle(_soundStream4);

	stopSoundStream2();

	if (_musicLocal)
		stopAllSoundStreams();

	GameVar *var = sceneVar->getSubVarByName(name);

	for (int i = 0; i < 10; i++)
		_sceneTracks[i].clear();

	_numSceneTracks = 0;
	_sceneTrackHasSequence = false;

	if (!var)
		return;

	_musicGameVar = var;

	GameVar *tr = var->getSubVarByName("TRACKS");
	if (tr) {
		GameVar *sub = tr->_subVars;

		while (sub) {
			if (_musicAllowed & sub->_value.intValue) {
				_sceneTracks[_numSceneTracks] = sub->_varName;

				_numSceneTracks++;
			}

			sub = sub->_nextVarObj;
		}
	}

	_musicMinDelay = var->getSubVarAsInt("MINDELAY");
	_musicMaxDelay = var->getSubVarAsInt("MAXDELAY");
	_musicLocal = var->getSubVarAsInt("LOCAL");

	GameVar *seq = var->getSubVarByName("SEQUENCE");

	if (seq) {
		_sceneTrackHasSequence = true;

		_trackName = seq->_value.stringValue;
	}

	if (delayed) {
		if (_sceneTrackIsPlaying && _numSceneTracks == 1) {
			if (_sceneTracksCurrentTrack != _sceneTracks[0])
				stopAllSoundStreams();
		}

		_trackStartDelay = var->getSubVarAsInt("STARTDELAY");
	}
}

void global_messageHandler_handleSound(Command *cmd) {
	if (!g_ngi->_soundEnabled)
		return;

	Sound *snd = g_ngi->findSound(cmd->_messageNum);
	if (!snd)
		return;

	if (cmd->_z & 1) {
		if (g_ngi->_gameVersion >= 201501) {
			snd->play(cmd->_param);
			return;
		}
		if (!g_ngi->_flgSoundList && (cmd->_z & 4))
			snd->unload();

		snd->updateVolume();

		if (snd->_objectId && g_ngi->_currentScene->findAniObjectByCopy(snd->_objectId))
			snd->setPanAndVolumeByStaticAni();
		else
			snd->attenuate(g_ngi->_sfxVolume, 0);

		if (snd->getVolume() > -3500)
			snd->play(cmd->_param);
	} else if (cmd->_z & 2) {
		snd->stop();
	}
}

void NGIEngine::stopSoundStream2() {
	_stream2playing = false;

	if (_mixer->isSoundHandleActive(_soundStream3)) {
		_mixer->stopHandle(_soundStream2);
		_mixer->stopHandle(_soundStream3);
	}
}

void NGIEngine::stopAllSoundStreams() {
	_mixer->stopHandle(_soundStream1);
	_mixer->stopHandle(_soundStream2);
	_mixer->stopHandle(_soundStream3);
	_mixer->stopHandle(_soundStream4);

	_stream2playing = false;
}

void NGIEngine::stopAllSoundInstances(int id) {
	for (int i = 0; i < _currSoundListCount; i++) {
		Sound *sound = _currSoundList1[i]->getSound(id);

		if (sound)
			sound->stop();
	}
}

void NGIEngine::updateSoundVolume() {
	// updateSoundVolume (444040) only attenuates the sounds; the config sync is Android glue
	if (_gameVersion >= 201501) {
		ConfMan.setInt("sfx_volume", MAX((_sfxVolume + 10000) / 39, 255));
		syncSoundSettings();
	}

	for (int i = 0; i < _currSoundListCount; i++)
		for (int j = 0; j < _currSoundList1[i]->getCount(); j++) {
			_currSoundList1[i]->getSoundByIndex(j).attenuate(_sfxVolume, 0);
		}
}

void NGIEngine::setMusicVolume(int vol) {
	_musicVolume = vol;

	ConfMan.setInt("music_volume", _musicVolume);
	syncSoundSettings();
}

} // End of namespace NGI
