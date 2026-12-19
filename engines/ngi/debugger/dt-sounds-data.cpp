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

#include "audio/audiostream.h"
#include "audio/decoders/vorbis.h"
#include "audio/decoders/wave.h"
#include "common/algorithm.h"
#include "common/archive.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/memstream.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/soundmanager.h"
#include "ngi/adv/popovich/sound.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-sounds-data.h"

namespace NGI {
namespace DT {

const char *const kMixerTypeNames[4] = { "plain", "music", "effect", "speech" };

enum {
	kScanDepth = 4,
	kScanMax = 20000
};

static bool isSoundName(const Common::String &name, bool &ogg) {
	Common::String lower = name;
	lower.toLowercase();

	ogg = lower.hasSuffix(".ogg");

	return ogg || lower.hasSuffix(".wav");
}

static int numberOfName(const Common::String &name) {
	const int dot = name.findLastOf('.');
	const Common::String stem = dot == (int)Common::String::npos ? name : name.substr(0, dot);

	if (stem.empty())
		return -1;

	for (uint i = 0; i < stem.size(); i++) {
		if (stem[i] < '0' || stem[i] > '9')
			return -1;
	}

	return atoi(stem.c_str());
}

bool SoundSource::valid() const {
	if (isArchive() || _loose)
		return true;

	return _searchPath.empty() ? _node.exists() : SearchMan.hasFile(_searchPath);
}

void SoundSources::build(ArchiveIndex &index) {
	_all.clear();

	for (uint i = 0; i < index.size(); i++) {
		const ArchiveInfo &info = index.at(i);

		for (uint f = 0; f < info._files.size(); f++) {
			const ArchiveFile &file = info._files[f];
			bool ogg = false;

			if (file._kind != kFileSound || file._outside || file._size <= 0 || !isSoundName(file._name, ogg))
				continue;

			SoundSource source;
			source._label = displayName(file._name);
			source._group = info._name;
			source._archive = i;
			source._member = file._name;
			source._size = file._size;
			source._id = numberOfName(file._name);
			source._ogg = ogg;

			_all.push_back(source);
		}
	}

	_archiveCount = _all.size();

	scanFolder(Common::FSNode(ConfMan.getPath("path")), "", 0);
}

void SoundSources::scanFolder(const Common::FSNode &dir, const Common::String &prefix, int depth) {
	Common::FSList list;

	if (!dir.isDirectory() || !dir.getChildren(list, Common::FSNode::kListAll))
		return;

	struct ByName {
		bool operator()(const Common::FSNode &a, const Common::FSNode &b) const {
			return a.getName().compareToIgnoreCase(b.getName()) < 0;
		}
	};
	Common::sort(list.begin(), list.end(), ByName());

	for (uint i = 0; i < list.size() && _all.size() < kScanMax; i++) {
		const Common::String name = list[i].getName();

		if (list[i].isDirectory())
			continue;

		bool ogg = false;
		if (!isSoundName(name, ogg))
			continue;

		SoundSource source;
		source._label = prefix + name;
		source._group = prefix.empty() ? Common::String("(game folder)") : prefix.substr(0, prefix.size() - 1);
		source._node = list[i];
		source._id = numberOfName(name);
		source._ogg = ogg;

		Common::ScopedPtr<Common::SeekableReadStream> stream(list[i].createReadStream());
		source._size = stream ? stream->size() : 0;

		_all.push_back(source);
	}

	// the folders after the files of this one
	for (uint i = 0; i < list.size() && depth + 1 < kScanDepth; i++) {
		if (list[i].isDirectory())
			scanFolder(list[i], prefix + list[i].getName() + "/", depth + 1);
	}
}

int SoundSources::find(const Common::String &archive, const Common::String &member) const {
	for (uint i = 0; i < _archiveCount; i++) {
		if (!_all[i]._member.compareToIgnoreCase(member) && !_all[i]._group.compareToIgnoreCase(archive))
			return i;
	}

	return -1;
}

bool readSoundSource(ArchiveIndex &index, const SoundSource &source, Common::Array<byte> &data, uint maxSize) {
	data.clear();

	if (source.isArchive())
		return index.readMember(source._archive, source._member, data, maxSize);

	Common::ScopedPtr<Common::SeekableReadStream> stream;

	if (source._loose)
		stream.reset(g_ngi->_game->openLooseFile(Common::Path(source._member)));
	else if (!source._searchPath.empty())
		stream.reset(SearchMan.createReadStreamForMember(source._searchPath));
	else
		stream.reset(source._node.createReadStream());

	if (!stream || (uint64)stream->size() > maxSize)
		return false;

	data.resize(stream->size());
	if (!data.empty())
		stream->read(data.data(), data.size());

	return true;
}

Audio::SeekableAudioStream *decodeSound(const Common::Array<byte> &data, SoundFormat &format) {
	format = SoundFormat();
	format._bytes = data.size();

	if (data.size() < 12)
		return nullptr;

	const bool ogg = !memcmp(data.data(), "OggS", 4);
	WavInfo wav;

	if (ogg) {
		format._codec = "Ogg Vorbis";
		format._bits = 16;
	} else if (parseWavHeader(data.data(), data.size(), wav)) {
		format._codec = wavCodecName(wav._tag);
		format._channels = wav._channels;
		format._rate = wav._rate;
		format._bits = wav._bits;
		format._lengthMs = wav._lengthMs;
		format._valid = true;
	} else {
		return nullptr;
	}

	// the stream owns a copy of the bytes
	byte *copy = static_cast<byte *>(malloc(data.size()));
	if (!copy)
		return nullptr;

	memcpy(copy, data.data(), data.size());
	Common::MemoryReadStream *stream = new Common::MemoryReadStream(copy, data.size(), DisposeAfterUse::YES);
	Audio::SeekableAudioStream *audio = nullptr;

	if (ogg) {
#ifdef USE_VORBIS
		audio = Audio::makeVorbisStream(stream, DisposeAfterUse::YES);
#else
		delete stream;
#endif
	} else {
		audio = Audio::makeWAVStream(stream, DisposeAfterUse::YES);
	}

	if (audio) {
		format._valid = true;
		format._decodable = true;
		format._channels = audio->isStereo() ? 2 : 1;
		format._rate = audio->getRate();
		format._lengthMs = audio->getLength().msecs();
	}

	return audio;
}

static Common::String typeOfSound(int flags) {
	switch (flags) {
	case Sound::kEffect:
		return "effect";
	case Sound::kSpeech:
		return "speech";
	case Sound::kMusic:
		return "music";
	default:
		return Common::String::format("flags %d", flags);
	}
}

static Common::String nameOfId(int id) {
	return g_ngi->_gameProject ? toUtf8(g_ngi->_gameProject->_objectIds.findName(id)) : Common::String();
}

static void collectClassic(Common::Array<SceneSound> &rows) {
	for (int i = 0; i < g_ngi->_currSoundListCount; i++) {
		SoundList *list = g_ngi->_currSoundList1[i];

		if (!list)
			continue;

		for (int j = 0; j < list->getCount(); j++) {
			const Sound &sound = list->getSoundByIndex(j);
			SceneSound row;

			row._list = i;
			row._id = sound.getId();
			row._name = nameOfId(row._id);
			row._file = sound.getFileName().toString('/');
			row._inLibrary = true;
			row._flags = sound.getFlags();
			row._type = typeOfSound(row._flags);
			row._looped = sound.isLooped();
			row._playing = sound.isPlaying();
			row._paused = sound.isPaused(0);
			row._copies = row._playing ? 1 : 0;
			row._volume = row._playing ? g_system->getMixer()->getChannelVolume(*sound.getHandle()) : -1;

			rows.push_back(row);
		}
	}
}

// the 1997 scenes have a sound list each: the lists of the scenes in memory (list = scene id)
static void collect1997(Common::Array<SceneSound> &rows) {
	if (!g_ngi->_gameProject || !g_ngi->_gameProject->_sceneTagList)
		return;

	for (SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (!tag._scene || !tag._initialized || !tag._scene->_soundList)
			continue;

		SoundList *list = tag._scene->_soundList.get();

		for (int i = 0; i < list->getCount(); i++) {
			const Sound &sound = list->getSoundByIndex(i);
			SceneSound row;

			row._list = tag._sceneId;
			row._id = sound.getId();
			row._name = nameOfId(row._id);
			row._file = sound.getFileName().toString('/');
			row._inLibrary = true;
			row._flags = sound.getFlags();
			row._type = typeOfSound(row._flags);
			row._looped = sound.isLooped();
			row._playing = sound.isPlaying();
			row._paused = sound.isPaused(0);
			row._copies = row._playing ? 1 : 0;
			row._volume = row._playing ? g_system->getMixer()->getChannelVolume(*sound.getHandle()) : -1;

			rows.push_back(row);
		}
	}
}

static void collectXml(Common::Array<SceneSound> &rows) {
	const Common::Array<Sound *> &sounds = g_ngi->_soundManager.getSounds();

	for (uint i = 0; i < sounds.size(); i++) {
		const Sound &sound = *sounds[i];
		SceneSound row;

		row._id = sound.getId();
		row._name = nameOfId(row._id);
		row._path = sound.getFileName();
		row._file = row._path.toString('/');
		row._flags = sound.getFlags();
		row._type = typeOfSound(row._flags);
		row._looped = sound.isLooped();
		row._playing = sound.isPlaying();
		row._paused = sound.isPaused(0);
		row._copies = row._playing ? 1 : 0;
		row._volume = row._playing ? g_system->getMixer()->getChannelVolume(*sound.getHandle()) : -1;

		rows.push_back(row);
	}
}

static void collectPopovich(Common::Array<SceneSound> &rows) {
	const Common::Array<Popovich::PSoundList *> *lists = Popovich::soundLists();

	if (!lists)
		return;

	for (uint i = 0; i < lists->size(); i++) {
		const Popovich::PSoundList *list = (*lists)[i];

		for (uint j = 0; j < list->_sounds.size(); j++) {
			const Popovich::PSound &sound = *list->_sounds[j];
			SceneSound row;

			row._list = i;
			row._id = sound._id;
			row._name = toUtf8(sound._title);
			row._flags = sound._flags;
			row._type = Common::String::format("%s%s", (sound._flags & 2) ? "speech" : "effect", (sound._flags & Popovich::kFlagByAni) ? ", by ani" : "");

			if (list->_lib) {
				row._inLibrary = true;
				row._file = Common::String::format("%08i.wav", sound._id);
			} else {
				// loose waves of lostpilots: windows-1251 titles, UTF-8 file names (PSound::createBuffer)
				row._path = Common::Path(g_ngi->_game->waveFileName(sound._path), '\\');
				row._file = row._path.toString('/');
			}

			const Popovich::SoundSlot *slots[1 + Popovich::kSlotCountMax];
			uint count = 0;

			slots[count++] = &sound._main;
			for (int k = 0; k < Popovich::kSlotCountMax; k++)
				slots[count++] = &sound._dups[k];

			for (uint k = 0; k < count; k++) {
				const Popovich::SoundSlot &slot = *slots[k];

				if (slot._paused && slot._buffer)
					row._paused = true;

				if (!Popovich::PSound::isPlaying(slot))
					continue;

				row._copies++;
				row._playing = true;
				if (slot._playFlags & Popovich::kPlayLooping)
					row._looped = true;
				if (row._volume < 0)
					row._volume = g_system->getMixer()->getChannelVolume(slot._handle);
			}

			rows.push_back(row);
		}
	}
}

Common::Array<SceneSound> collectSceneSounds() {
	Common::Array<SceneSound> rows;

	if (!g_ngi)
		return rows;

	if (g_ngi->_game->collectSceneSounds(rows))
		return rows;

	if (g_ngi->usesEngine1997())
		collect1997(rows);
	else if (g_ngi->usesXMLProject())
		collectXml(rows);
	else if (g_ngi->usesEngine2005())
		collectPopovich(rows);
	else
		collectClassic(rows);

	return rows;
}

SoundSource sourceOfSceneSound(ArchiveIndex &index, const SceneSound &sound) {
	SoundSource source;

	source._label = sound._file;
	source._id = sound._id;

	if (!sound._inLibrary) {
		source._searchPath = sound._path;
		source._ogg = sound._file.hasSuffixIgnoreCase(".ogg");
		source._group = "(file)";

		return source;
	}

	// the 2000 lists are those of every scene in memory: the library of the scene of the list
	const int archive = index.findMember(sound._file, g_ngi->usesEngine2000() && sound._list >= 0 ? sound._list : currentSceneId());

	if (archive >= 0) {
		source._archive = archive;
		source._member = sound._file;
		source._group = index.at(archive)._name;
		source._size = index.at(archive)._files[index.findFile(archive, sound._file)]._size;

		return source;
	}

	// the loose build has the waves as files of the folder
	Common::ScopedPtr<Common::SeekableReadStream> loose(g_ngi->_game->openLooseFile(Common::Path(sound._file)));

	if (loose) {
		source._loose = true;
		source._member = sound._file;
		source._group = "(game folder)";
		source._size = loose->size();
	}

	return source;
}

MixerInfo getMixerInfo() {
	MixerInfo info;
	Audio::Mixer *mixer = g_system->getMixer();

	info._ready = mixer && mixer->isReady();
	if (!info._ready)
		return info;

	for (int i = 0; i < 4; i++) {
		info._volume[i] = mixer->getVolumeForSoundType((Audio::Mixer::SoundType)i);
		info._active[i] = mixer->hasActiveChannelOfType((Audio::Mixer::SoundType)i);
	}

	return info;
}

uint countPlaying(const Common::Array<SceneSound> &sounds) {
	uint count = 0;

	for (uint i = 0; i < sounds.size(); i++)
		count += sounds[i]._copies;

	return count;
}

SoundPlayer::SoundPlayer() {
}

SoundPlayer::~SoundPlayer() {
	stop();
}

bool SoundPlayer::load(ArchiveIndex &index, const SoundSource &source) {
	stop();

	_source = source;
	_format = SoundFormat();
	_message.clear();
	_data.clear();

	if (!source.valid()) {
		_message = "The sound is not in an archive or a file the tool knows";
		return false;
	}

	if (!readSoundSource(index, source, _data)) {
		_data.clear();
		_message = "The sound could not be read";
		return false;
	}

	Audio::SeekableAudioStream *audio = decodeSound(_data, _format);
	delete audio;

	if (!_format._decodable)
		_message = _format._valid ? "The decoders of the engine do not read this sound" : "Neither a RIFF wave nor Ogg Vorbis";

	return _format._decodable;
}

bool SoundPlayer::play(bool loop, byte volume, int8 balance) {
	stop();

	SoundFormat format;
	Audio::SeekableAudioStream *audio = decodeSound(_data, format);

	if (!audio)
		return false;

	_loop = loop;
	_paused = false;

	Audio::AudioStream *stream = loop ? Audio::makeLoopingAudioStream(audio, 0) : audio;

	g_system->getMixer()->playStream(Audio::Mixer::kPlainSoundType, &_handle, stream, -1, volume, balance);

	return true;
}

void SoundPlayer::stop() {
	if (g_system && g_system->getMixer())
		g_system->getMixer()->stopHandle(_handle);

	_handle = Audio::SoundHandle();
	_paused = false;
}

void SoundPlayer::pause(bool paused) {
	g_system->getMixer()->pauseHandle(_handle, paused);
	_paused = paused;
}

bool SoundPlayer::active() const {
	return g_system->getMixer()->isSoundHandleActive(_handle);
}

uint32 SoundPlayer::elapsedMs() const {
	const uint32 ms = g_system->getMixer()->getSoundElapsedTime(_handle);

	return _loop && _format._lengthMs ? ms % _format._lengthMs : ms;
}

void SoundPlayer::setVolume(byte volume) {
	g_system->getMixer()->setChannelVolume(_handle, volume);
}

void SoundPlayer::setBalance(int8 balance) {
	g_system->getMixer()->setChannelBalance(_handle, balance);
}

} // namespace DT
} // namespace NGI
