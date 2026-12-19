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
#include "audio/decoders/wave.h"
#include "common/array.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/hashmap.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/dsoundmix.h"
#include "ngi/ngi32vrt.h"
#include "ngi/ngiarchive.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/cdmusic.h"
#include "ngi/adv/newbarmalei/movie.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/sound.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;

uint32 fnvAdd(uint32 hash, const byte *data, uint size) {
	for (uint i = 0; i < size; i++)
		hash = (hash ^ data[i]) * 0x01000193;

	return hash;
}

uint32 fnvAddInt(uint32 hash, uint32 value) {
	byte bytes[4];

	WRITE_LE_UINT32(bytes, value);

	return fnvAdd(hash, bytes, 4);
}

// Adler-32 as zlib does it, over the bytes of the samples (little endian)
class Adler {
public:
	void add(const byte *data, uint size) {
		for (uint i = 0; i < size; i++) {
			_a += data[i];
			_b += _a;

			if (_a >= 65521)
				_a -= 65521;

			_b %= 65521;
		}
	}

	uint32 value() const { return (_b << 16) | _a; }

private:
	uint32 _a = 1;
	uint32 _b = 0;
};

void append(Common::Array<byte> &array, const void *data, uint size) {
	const byte *bytes = static_cast<const byte *>(data);

	for (uint i = 0; i < size; i++)
		array.push_back(bytes[i]);
}

Common::Array<Common::String> sortedFiles(const char *suffix) {
	Common::FSNode folder(ConfMan.getPath("path"));
	Common::FSList files;
	Common::Array<Common::String> names;

	folder.getChildren(files, Common::FSNode::kListFilesOnly);

	for (uint i = 0; i < files.size(); i++) {
		if (files[i].getName().hasSuffixIgnoreCase(suffix))
			names.push_back(files[i].getName());
	}

	for (uint i = 0; i < names.size(); i++) {
		for (uint j = i + 1; j < names.size(); j++) {
			Common::String a = names[i];
			Common::String b = names[j];

			a.toLowercase();
			b.toLowercase();

			if (b < a)
				SWAP(names[i], names[j]);
		}
	}

	return names;
}

// ---- the sound ----

class TestHost : public SoundHost {
public:
	bool aniPosition(uint16 aniId, int &x, int &y) override {
		if (aniId != 1)
			return false;

		x = _x;
		y = _y;

		return true;
	}

	int _x = 0;
	int _y = 0;
};

// a wave file of the given chunks: 'RIFF' size 'WAVE' and the chunks
Common::Array<byte> makeWave(const char *fmt, uint fmtSize, uint dataSize, uint dataClaim, bool extraChunk, bool oddChunk) {
	Common::Array<byte> wave;
	byte word[4];

	wave.resize(12);
	memcpy(&wave[0], "RIFF", 4);
	memcpy(&wave[8], "WAVE", 4);

	if (extraChunk) {
		wave.push_back('L');
		wave.push_back('I');
		wave.push_back('S');
		wave.push_back('T');
		WRITE_LE_UINT32(word, oddChunk ? 3 : 4);
		append(wave, word, 4);

		for (uint i = 0; i < (oddChunk ? 4u : 4u); i++)
			wave.push_back(0);
	}

	if (fmt) {
		wave.push_back('f');
		wave.push_back('m');
		wave.push_back('t');
		wave.push_back(' ');
		WRITE_LE_UINT32(word, fmtSize);
		append(wave, word, 4);

		for (uint i = 0; i < fmtSize; i++)
			wave.push_back(i < 16 ? static_cast<byte>(fmt[i]) : 0);
	}

	if (dataSize != 0xFFFFFFFFu) {
		wave.push_back('d');
		wave.push_back('a');
		wave.push_back('t');
		wave.push_back('a');
		WRITE_LE_UINT32(word, dataClaim);
		append(wave, word, 4);

		for (uint i = 0; i < dataSize; i++)
			wave.push_back(static_cast<byte>(i));
	}

	WRITE_LE_UINT32(&wave[4], wave.size() - 8);

	return wave;
}

const char kFmtMono22[16] = {1, 0, 1, 0, 0x22, 0x56, 0, 0, 0x44, (char)0xAC, 0, 0, 2, 0, 16, 0};

void reportParse(const char *name, const Common::Array<byte> &wave) {
	WaveInfo info;
	const bool ok = parseWave(wave.data(), wave.size(), info);

	if (ok)
		debug("DT nbsound parse %s ok tag %u channels %u rate %u bps %u bits %u offset %u size %u", name, info._tag, info._channels, info._rate,
			info._bytesPerSecond, info._bits, info._dataOffset, info._dataSize);
	else
		debug("DT nbsound parse %s fails", name);
}

void testParse() {
	reportParse("plain", makeWave(kFmtMono22, 16, 100, 100, false, false));
	reportParse("extra", makeWave(kFmtMono22, 16, 100, 100, true, false));
	reportParse("odd", makeWave(kFmtMono22, 16, 100, 100, true, true));
	reportParse("nofmt", makeWave(nullptr, 0, 100, 100, false, false));
	reportParse("nodata", makeWave(kFmtMono22, 16, 0xFFFFFFFFu, 0, false, false));
	reportParse("emptydata", makeWave(kFmtMono22, 16, 0, 0, false, false));
	reportParse("longdata", makeWave(kFmtMono22, 16, 100, 101, false, false));
	reportParse("shortfmt", makeWave(kFmtMono22, 14, 100, 100, false, false));
	reportParse("fmt18", makeWave(kFmtMono22, 18, 100, 100, false, false));

	Common::Array<byte> bad = makeWave(kFmtMono22, 16, 100, 100, false, false);

	bad[8] = 'X';
	reportParse("notwave", bad);

	Common::Array<byte> cut = makeWave(kFmtMono22, 16, 100, 100, false, false);

	cut.resize(cut.size() - 1);
	reportParse("cut", cut);
	reportParse("empty", Common::Array<byte>());
}

void testMapping() {
	const int volumes[] = {0, -1, -100, -500, -1000, -3500, -5000, -9999, -10000};
	const int pans[] = {0, -1, -100, -1000, -3500, -5000, -10000, 100, 1000, 3500, 10000};

	for (uint i = 0; i < ARRAYSIZE(volumes); i++)
		debug("DT nbsound mixer volume %d %u", volumes[i], dsoundMixerVolume(volumes[i]));

	for (uint i = 0; i < ARRAYSIZE(pans); i++)
		debug("DT nbsound mixer pan %d %d", pans[i], dsoundMixerBalance(pans[i]));
}

void testRanges() {
	WaveData data(new Common::Array<byte>(makeWave(kFmtMono22, 16, 1000, 1000, false, false)));
	WaveInfo info;
	parseWave(data->data(), data->size(), info);

	SoundBuffer buffer(data, info, Audio::Mixer::kSFXSoundType);
	const bool volume[] = {buffer.setVolume(0), buffer.setVolume(1), buffer.setVolume(-10000), buffer.setVolume(-10001), buffer.setVolume(-3500)};
	const bool pan[] = {buffer.setPan(10000), buffer.setPan(10001), buffer.setPan(-10000), buffer.setPan(-10001), buffer.setPan(0)};
	const bool frequency[] = {buffer.setFrequency(0), buffer.setFrequency(99), buffer.setFrequency(100), buffer.setFrequency(100001), buffer.setFrequency(100000)};

	debug("DT nbsound range volume %d%d%d%d%d now %d", volume[0], volume[1], volume[2], volume[3], volume[4], buffer.volume());
	debug("DT nbsound range pan %d%d%d%d%d now %d", pan[0], pan[1], pan[2], pan[3], pan[4], buffer.pan());
	debug("DT nbsound range frequency %d%d%d%d%d now %d", frequency[0], frequency[1], frequency[2], frequency[3], frequency[4], buffer.frequency());

	buffer.setFrequency(0);
	debug("DT nbsound range original %d", buffer.frequency());

	SoundBuffer *copy = buffer.duplicate();

	debug("DT nbsound range duplicate volume %d pan %d frequency %d", copy->volume(), copy->pan(), copy->frequency());
	delete copy;
}

// the waves of the voice libraries decode as the stock decoder does it
void testWaves(uint &waves, uint &failed, uint &samplesTotal) {
	Common::Array<Common::String> names = sortedFiles(".nl");

	for (uint n = 0; n < names.size(); n++) {
		NlLibrary library{Common::Path(names[n])};

		if (!library.isOpen())
			continue;

		Common::String archive = names[n];

		archive.toLowercase();

		Common::Array<Common::String> members;

		for (int i = 0; i < library.count(); i++) {
			uint32 size = 0;
			Common::String name;

			if (library.getInfo(i, size, name) && name.hasSuffixIgnoreCase(".wav"))
				members.push_back(name);
		}

		// the order of the members in the archive is the order of the model
		for (uint m = 0; m < members.size(); m++) {
			Common::Array<byte> data;

			library.loadByName(members[m], data);

			Common::MemoryReadStream *stream = new Common::MemoryReadStream(data.data(), data.size(), DisposeAfterUse::NO);
			Audio::SeekableAudioStream *wave = Audio::makeWAVStream(stream, DisposeAfterUse::YES);
			WaveInfo info;
			const bool parsed = parseWave(data.data(), data.size(), info);

			waves++;

			if (!wave) {
				failed++;
				debug("DT nbsound wave %s %s FAILED", archive.c_str(), members[m].c_str());

				continue;
			}

			Adler adler;
			uint samples = 0;
			int16 buffer[4096];

			while (!wave->endOfData()) {
				const int count = wave->readBuffer(buffer, ARRAYSIZE(buffer));

				if (count <= 0)
					break;

				for (int i = 0; i < count; i++) {
					byte bytes[2];

					WRITE_LE_INT16(bytes, buffer[i]);
					adler.add(bytes, 2);
				}

				samples += count;
			}

			samplesTotal += samples;
			debug("DT nbsound wave %s %s parsed %d tag %u ch %u rate %u bps %u bits %u data %u samples %u adler %08x", archive.c_str(), members[m].c_str(), parsed,
				info._tag, info._channels, info._rate, info._bytesPerSecond, info._bits, info._dataSize, samples, adler.value());
			delete wave;
		}
	}
}

// the lists of the scenes: the entries, the waves, the search by the id, the lengths
void testLists(SoundSystem &sounds) {
	Common::Array<Common::String> names = sortedFiles(".sls");

	for (uint n = 0; n < names.size(); n++) {
		const int sceneId = atoi(names[n].c_str());
		Newbarmalei::SoundList *list = sounds.loadList(sceneId);

		if (!list) {
			debug("DT nbsound list %04d FAILED", sceneId);

			continue;
		}

		uint waves = 0;
		uint parsed = 0;
		uint idsOk = 0;
		uint32 hash = 0x811C9DC5;
		uint64 bytes = 0;
		uint64 ticks12 = 0;
		uint64 ticks24 = 0;

		list->loadAll();

		for (int i = 0; i < list->count(); i++) {
			Newbarmalei::Sound *sound = list->at(i);

			hash = fnvAdd(hash, reinterpret_cast<const byte *>(sound->fileName().c_str()), sound->fileName().size());
			hash = fnvAddInt(hash, sound->id());
			hash = fnvAddInt(hash, sound->aniId());

			if (sound->wave()) {
				waves++;
				bytes += sound->wave()->size();
			}

			if (sound->buffer()) {
				parsed++;
				sounds._ticksPerSecond = 12;
				ticks12 += sound->durationTicks();
				sounds._ticksPerSecond = 24;
				ticks24 += sound->durationTicks();
			}

			Newbarmalei::Sound *found = list->byId(sound->id());

			if (found && found->id() == sound->id())
				idsOk++;
		}

		sounds._ticksPerSecond = 12;
		list->releaseAll();
		debug("DT nbsound list %04d entries %d waves %u parsed %u idsOk %u bytes %u ticks12 %u ticks24 %u hash %08x", sceneId, list->count(), waves, parsed, idsOk,
			static_cast<uint32>(bytes), static_cast<uint32>(ticks12), static_cast<uint32>(ticks24), hash);
		sounds.releaseList(sceneId);
	}
}

uint countDuplicates(const Newbarmalei::Sound *sound) {
	uint count = 0;

	for (int i = 0; i < Newbarmalei::Sound::kDuplicates; i++) {
		if (sound->duplicate(i))
			count++;
	}

	return count;
}

// sound_updatePanVolume (47D000) at places around the view, with a wave of scene 0822
void testPan(SoundSystem &sounds, TestHost &host) {
	NlLibrary library{Common::Path("00170822.nl")};
	Common::String wave;

	for (int i = 0; library.isOpen() && i < library.count() && wave.empty(); i++) {
		uint32 size = 0;
		Common::String name;

		if (library.getInfo(i, size, name) && name.hasSuffixIgnoreCase(".wav"))
			wave = name;
	}

	if (wave.empty()) {
		debug("DT nbsound pan skipped: no wave of scene 0822");

		return;
	}

	Common::Array<byte> entry;
	const Common::String path = "0822\\" + wave;

	entry.resize(4);
	WRITE_LE_UINT32(entry.data(), 1);
	entry.push_back(path.size());
	append(entry, path.c_str(), path.size());

	const byte tail[] = {7, 0, 0, 0, 0, 1, 0};

	append(entry, tail, sizeof(tail));

	// the entry: id 7, an empty description, the object 1
	Common::MemoryReadStream stream(entry.data(), entry.size());
	Newbarmalei::SoundList list(sounds);

	if (!list.load(stream, "00170822.nl") || list.count() != 1) {
		debug("DT nbsound pan FAILED: the entry does not load");

		return;
	}

	Newbarmalei::Sound *sound = list.at(0);

	sounds._fullVolume = -100;
	sounds._minVolume = -3500;
	sounds._view = Common::Rect(100, 50, 699, 449);
	sound->load();

	const int points[][2] = {
		{300, 200}, {100, 200}, {699, 449}, {99, 200}, {0, 200}, {-700, 200}, {-701, 200}, {-5000, 200}, {700, 200},
		{1400, 200}, {1500, 200}, {300, 49}, {300, 0}, {300, -750}, {300, -751}, {300, 450}, {300, 1250}, {300, 1251},
		{50, 10}, {900, 600}
	};

	for (uint i = 0; i < ARRAYSIZE(points); i++) {
		host._x = points[i][0];
		host._y = points[i][1];
		sound->buffer()->setVolume(-9000);
		sound->buffer()->setPan(5);
		sound->updatePanVolume();
		debug("DT nbsound pan at %d,%d volume %d pan %d", points[i][0], points[i][1], sound->buffer()->volume(), sound->buffer()->pan());
	}

	// Sound_play (47BC80): a playing sound goes on duplicates, up to seven
	sound->release();
	sound->load();

	uint playing = 0;

	for (int i = 0; i < 10; i++) {
		sound->play(0);
		debug("DT nbsound play %d status %u duplicates %u", i, sound->buffer()->status(), countDuplicates(sound));
	}

	for (int i = 0; i < Newbarmalei::Sound::kDuplicates; i++) {
		if (sound->duplicate(i) && sound->duplicate(i)->status())
			playing++;
	}

	debug("DT nbsound play duplicates playing %u", playing);
	sound->release();
	debug("DT nbsound play released buffer %d", sound->buffer() ? 1 : 0);
	sound->play(1);
	debug("DT nbsound play loop status %u", sound->buffer()->status());
	sound->buffer()->stop();
	debug("DT nbsound play stopped status %u", sound->buffer()->status());
	sound->release();

	// the message of a sound of an object: handled while the volume is above the quiet one
	sounds._lists.clear();
	sounds._lists.push_back(&list);
	host._x = 300;
	host._y = 200;
	debug("DT nbsound message 7 %d volume %d", sounds.onMessage(7), sound->buffer()->volume());
	debug("DT nbsound message 8 %d", sounds.onMessage(8));
	sound->release();
	debug("DT nbsound message 1008 %d", sounds.onMessage(1008));
	sounds._lists.clear();
}

// the commands of the disc and the fade of its volume; no track files, so nothing plays
void testDisc() {
	CdMusic disc;

	disc.init(true);
	disc.start();
	debug("DT nbsound disc start %s playing %d", disc.command().c_str(), disc.playing());
	disc.notify(2);
	debug("DT nbsound disc notify2 %s", disc.command().c_str());
	disc.notify(4);
	debug("DT nbsound disc notify4 %s", disc.command().c_str());
	disc.playTrackNow(20, false);
	debug("DT nbsound disc now20 %s last %d current %d", disc.command().c_str(), disc.lastTrack(), disc.currentTrack());
	disc.queueTrack(5);
	debug("DT nbsound disc queue5 %s active %d", disc.command().c_str(), disc.active());
	disc.volumeTick(0);
	debug("DT nbsound disc first tick %s active %d volume %u", disc.command().c_str(), disc.active(), disc.volume());
	disc.queueTrack(7);

	int ticks = 0;

	while (disc.active() && ticks < 200) {
		disc.volumeTick(ticks == 63 ? -1 : 1);
		ticks++;

		if (ticks == 63 || ticks == 64 || ticks == 65)
			debug("DT nbsound disc tick %d volume %u active %d", ticks, disc.volume(), disc.active());
	}

	debug("DT nbsound disc fade ticks %d volume %u command %s", ticks, disc.volume(), disc.command().c_str());
	disc.shutdown();
	debug("DT nbsound disc shutdown playing %d", disc.playing());
}

// ---- the movies ----

struct KeyEvent {
	// the key is there after this many flushes
	uint _after;
	int _key;
};

class MovieTestHost : public MovieHost {
public:
	explicit MovieTestHost(Vrt &vrt) : _vrt(vrt) {}

	void movieStart() override {
		_started++;
	}

	bool setPaused(bool paused) override {
		const bool old = _paused;

		_paused = paused;

		return old;
	}

	void sendCue(uint16 message) override {
		_cueHash = fnvAddInt(_cueHash, _flushes);
		_cueHash = fnvAddInt(_cueHash, message);
		_cues++;
		debug("DT nbmovie %s cue flush %u message %u", _name.c_str(), _flushes, message);
	}

	void setPalette(const byte *bgr0) override {
		_palettes++;
		_paletteHash = fnvAdd(_paletteHash, bgr0, 1024);
	}

	void fadeIn(const byte *bgr0) override {
		_fadeIns++;
		_paletteHash = fnvAddInt(_paletteHash, 0xFADE);
		_paletteHash = fnvAdd(_paletteHash, bgr0, 1024);
	}

	void flush() override {
		const Graphics::ManagedSurface &surface = _vrt.surface();
		Adler adler;

		for (int y = 0; y < surface.h; y++)
			adler.add(static_cast<const byte *>(surface.getBasePtr(0, y)), surface.w);

		_flushHash = fnvAddInt(_flushHash, adler.value());
		_lastSurface = adler.value();
		_flushes++;
	}

	bool peekKey(int &key) override {
		if (_keys.empty() || _keys[0]._after > _flushes)
			return false;

		key = _keys[0]._key;

		return true;
	}

	void removeKey() override {
		_keys.remove_at(0);
		_removed++;
	}

	int runMenu() override {
		_menus++;

		return _menuResult;
	}

	Vrt &_vrt;
	Common::String _name;
	Common::Array<KeyEvent> _keys;
	int _menuResult = 0;
	bool _paused = false;
	uint _started = 0;
	uint _flushes = 0;
	uint _cues = 0;
	uint _palettes = 0;
	uint _fadeIns = 0;
	uint _menus = 0;
	uint _removed = 0;
	uint32 _flushHash = 0x811C9DC5;
	uint32 _cueHash = 0x811C9DC5;
	uint32 _paletteHash = 0x811C9DC5;
	uint32 _lastSurface = 0;
};

struct MovieScenario {
	const char *_name;
	bool _fadeIn;
	bool _menuOnEscape;
	bool _skipOnSpace;
	int _menuResult;
	int _keyCount;
	KeyEvent _keys[3];
};

const MovieScenario kScenarios[] = {
	{"plain", true, true, true, 0, 0, {}},
	{"nofade", false, false, false, 0, 0, {}},
	{"esc", true, true, true, 0, 1, {{3, 27}}},
	{"escmenu", true, true, true, 7, 1, {{3, 27}}},
	{"escdrop", false, false, true, 0, 3, {{0, 27}, {2, 65}, {4, 27}}},
	{"space", true, true, true, 0, 1, {{5, 32}}},
	{"spacestay", true, true, false, 0, 1, {{5, 32}}}
};

void testMovies(uint &moviesTotal, uint &framesTotal) {
	Common::Array<Common::String> names = sortedFiles(".mv");

	for (uint n = 0; n < names.size(); n++) {
		Common::String stem = names[n].substr(0, names[n].size() - 3);

		stem.toLowercase();

		for (uint k = 0; k < ARRAYSIZE(kScenarios); k++) {
			const MovieScenario &scenario = kScenarios[k];

			// every scenario for the first movie, the plain one for the others
			if (k && n)
				break;

			Vrt vrt(0, 40, 800, 480, 256);
			MovieTestHost host(vrt);
			Newbarmalei::MoviePlayer player(host, vrt);

			host._name = stem;
			host._menuResult = scenario._menuResult;

			for (int i = 0; i < scenario._keyCount; i++)
				host._keys.push_back(scenario._keys[i]);

			const int result = player.play(stem, scenario._fadeIn, scenario._menuOnEscape, scenario._skipOnSpace);
			const FlsCues &cues = player.cues();

			if (!k) {
				moviesTotal++;
				framesTotal += host._flushes;
			}

			debug("DT nbmovie %s %s result %d started %u paused %d flushes %u palettes %u fadeins %u cues %u menus %u removed %u left %u cuelist %u/%d", stem.c_str(),
				scenario._name, result, host._started, host._paused, host._flushes, host._palettes, host._fadeIns, host._cues, host._menus, host._removed,
				host._keys.size(), cues.cues().size(), cues.frame());
			debug("DT nbmovie %s %s hashes flush %08x cue %08x palette %08x last %08x", stem.c_str(), scenario._name, host._flushHash, host._cueHash, host._paletteHash,
				host._lastSurface);
		}
	}
}

} // End of anonymous namespace

bool selfTestNbAudio(const Common::String &tool) {
	if (tool != "nbsound" && tool != "nbmovie")
		return false;

	if (tool == "nbsound") {
		TestHost host;
		SoundSystem sounds(&host);

		if (!sounds.init(true)) {
			debug("DT nbsound FAILED: the mixer is not ready");

			return true;
		}

		testMapping();
		testRanges();
		testParse();

		uint waves = 0;
		uint failed = 0;
		uint samples = 0;

		testWaves(waves, failed, samples);
		debug("DT nbsound waves %u failed %u samples %u", waves, failed, samples);
		testLists(sounds);
		testPan(sounds, host);
		testDisc();
	} else {
		uint movies = 0;
		uint frames = 0;

		testMovies(movies, frames);
		debug("DT nbmovie movies %u frames %u", movies, frames);
	}

	return true;
}

} // namespace DT
} // namespace NGI
