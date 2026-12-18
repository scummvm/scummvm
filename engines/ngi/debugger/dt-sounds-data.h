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

#ifndef NGI_DT_SOUNDS_DATA_H
#define NGI_DT_SOUNDS_DATA_H

// The data layer of the Sounds tool: no ImGui here, plain data for the window and for the self test

#include "audio/mixer.h"
#include "common/array.h"
#include "common/fs.h"
#include "common/path.h"
#include "common/str.h"

#include "ngi/debugger/dt-archives-data.h"

namespace Audio {
class SeekableAudioStream;
}

namespace NGI {
namespace DT {

/** A sound that the tool can play: a wave in an archive or a loose file (wave or Ogg Vorbis) */
struct SoundSource {
	/** the name as shown: the member or the path below the game folder */
	Common::String _label;
	/** the archive name or the folder */
	Common::String _group;
	int _archive = -1;
	Common::String _member;
	/** a loose file of the scan */
	Common::FSNode _node;
	/** a loose file by the search manager (the XML projects and the loose waves
	 * of lostpilots name them so) */
	Common::Path _searchPath;
	uint32 _size = 0;
	/** the number of the file name 00001768.WAV, -1 when it has none */
	int _id = -1;
	bool _ogg = false;
	/** a file of the game folder that the game module opens as the member of a library */
	bool _loose = false;

	bool isArchive() const { return _archive >= 0; }
	bool valid() const;
};

/** What a stream says about itself */
struct SoundFormat {
	bool _valid = false;
	/** the decoder of the engine opened it (makeWAVStream, makeVorbisStream) */
	bool _decodable = false;
	Common::String _codec;
	uint _channels = 0;
	uint _rate = 0;
	/** the bits of the file; Ogg Vorbis is decoded to 16 */
	uint _bits = 0;
	uint32 _lengthMs = 0;
	uint32 _bytes = 0;
};

/** Every sound the tool can offer apart from the sound lists of the scene: the waves of the
 * archives, the loose waves and the Ogg files */
class SoundSources {
public:
	/** Builds the list from the archive index and a scan of the game folder */
	void build(ArchiveIndex &index);
	uint size() const { return _all.size(); }
	const SoundSource &at(uint idx) const { return _all[idx]; }
	uint archiveCount() const { return _archiveCount; }
	uint fileCount() const { return _all.size() - _archiveCount; }
	/** The source of an archive member; -1 when the tool has none */
	int find(const Common::String &archive, const Common::String &member) const;

private:
	void scanFolder(const Common::FSNode &dir, const Common::String &prefix, int depth);

	Common::Array<SoundSource> _all;
	uint _archiveCount = 0;
};

/** The bytes of a source, false when it cannot be read or is larger than maxSize */
bool readSoundSource(ArchiveIndex &index, const SoundSource &source, Common::Array<byte> &data, uint maxSize = 128 * 1024 * 1024);

/** A decoder for the bytes (a copy is made, the stream owns it), null when the engine's
 * decoders cannot read them; fills the format either way */
Audio::SeekableAudioStream *decodeSound(const Common::Array<byte> &data, SoundFormat &format);

/** One sound of a sound list of the engine (the scene) */
struct SceneSound {
	/** the number of the list, -1 when the game has one list */
	int _list = -1;
	int _id = 0;
	/** the name from the project or the title of the sound */
	Common::String _name;
	/** the member of the library or the file the sound is read from */
	Common::String _file;
	/** the data is in a library (the member name _file) or in a file (the search manager path
	 * _path) */
	bool _inLibrary = false;
	Common::Path _path;
	int _flags = 0;
	Common::String _type;
	bool _looped = false;
	bool _playing = false;
	bool _paused = false;
	/** the buffers that play (the sounds of 200502 to 200605 have a main buffer and duplicates) */
	int _copies = 0;
	/** the channel volume 0..255 of the sound that plays, -1 when it does not */
	int _volume = -1;
};

/** The sounds in the lists of the engine: the scene lists (classic), the scene lists of 200502
 * to 200605 or the sound manager (XML) */
Common::Array<SceneSound> collectSceneSounds();
/** The source of a sound of the scene for the player of the tool: the archive member of the
 * scene, or the file; invalid when it cannot be found */
SoundSource sourceOfSceneSound(ArchiveIndex &index, const SceneSound &sound);

/** The state of the mixer as far as the interface tells it */
struct MixerInfo {
	bool _ready = false;
	int _volume[4] = {};	// the sound types of the mixer: plain, music, effect, speech
	bool _active[4] = {};
};
MixerInfo getMixerInfo();
/** The buffers of the sounds of the engine that play (the mixer does not count its channels) */
uint countPlaying(const Common::Array<SceneSound> &sounds);
extern const char *const kMixerTypeNames[4];

/** One channel of the mixer for the tool, never the sound lists of the game */
class SoundPlayer {
public:
	SoundPlayer();
	~SoundPlayer();

	/** Reads and decodes the header of the source; false when it cannot be read (the message
	 * says why) */
	bool load(ArchiveIndex &index, const SoundSource &source);
	bool loaded() const { return !_data.empty(); }
	const SoundSource &source() const { return _source; }
	const SoundFormat &format() const { return _format; }
	const Common::String &message() const { return _message; }

	/** Starts from the beginning; volume 0..255, balance -127..127 */
	bool play(bool loop, byte volume, int8 balance);
	void stop();
	void pause(bool paused);
	/** The sound plays or is paused (the mixer has the handle) */
	bool active() const;
	bool paused() const { return _paused; }
	/** The position in the sound (after a loop: in the last pass) */
	uint32 elapsedMs() const;
	void setVolume(byte volume);
	void setBalance(int8 balance);

private:
	SoundSource _source;
	SoundFormat _format;
	Common::String _message;
	Common::Array<byte> _data;
	Audio::SoundHandle _handle;
	bool _paused = false;
	bool _loop = false;
};

} // namespace DT
} // namespace NGI

#endif
