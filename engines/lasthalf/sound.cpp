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

#include "lasthalf/sound.h"

#include "common/file.h"
#include "common/memstream.h"
#include "common/path.h"
#include "common/system.h"
#include "common/util.h"

#ifdef USE_VORBIS
#include "audio/audiostream.h"
#include "audio/decoders/vorbis.h"
#include "audio/mixer.h"
#endif

namespace Lasthalf {

// Part boundaries within lh1sounds.ogg in milliseconds (cumulative
// durations of the source recordings, rounded; verified sample-exact
// against the source WAVs by waveform correlation at 48000 Hz).
struct VoicePart {
	uint32 startMs;
	uint32 durationMs;
};
static const VoicePart kVoiceParts[] = {
	{ 0,     22300 },  // Sound::kVoiceWelcome:      0.000s, 22.300s long
	{ 22300,  5737 },  // Sound::kVoiceNoescape:    22.300s,  5.737s long
	{ 28037,  4706 },  // Sound::kVoiceGoodEvening: 28.037s,  4.706s long
	{ 32743,  5883 },  // Sound::kVoiceOnlyFools:   32.743s,  5.883s long
	{ 38626,  4015 }   // Sound::kVoiceScream:      38.626s,  4.015s long
};

#ifdef USE_VORBIS
// In-memory copy of lh1sounds.ogg, loaded once by init(), plus the
// mixer handle of the most recently started voice line (the only one
// stop() can interrupt). Session lifetime: freed on the next init()
// or at process exit.
static byte *s_soundData = nullptr;
static uint32 s_soundSize = 0;
static Audio::SoundHandle s_currentHandle;
static bool s_handleActive = false;
#endif

void Sound::init() {
#ifdef USE_VORBIS
	delete[] s_soundData;
	s_soundData = nullptr;
	s_soundSize = 0;
	s_handleActive = false;

	// Optional voice lines, concatenated into a single Ogg Vorbis file
	// (lh1sounds.ogg) in the game directory. Missing file = silent.
	Common::File file;
	if (!file.open(Common::Path("lh1sounds.ogg", '/')))
		return;
	s_soundSize = file.size();
	if (s_soundSize == 0)
		return;
	s_soundData = new byte[s_soundSize];
	if (file.read(s_soundData, s_soundSize) != s_soundSize) {
		warning("Sound::init: cannot read lh1sounds.ogg");
		delete[] s_soundData;
		s_soundData = nullptr;
		s_soundSize = 0;
	}
#endif
}

void Sound::playLH1Sound(VoiceLine line) {
#ifdef USE_VORBIS
	if (!s_soundData || line < 0 || line >= ARRAYSIZE(kVoiceParts))
		return;
	const VoicePart &p = kVoiceParts[line];

	// Stream from the in-memory copy. The MemoryReadStream does not own
	// the buffer (DisposeAfterUse::NO default), so the data stays valid
	// for the whole session. Ownership chain: MemoryReadStream -> Vorbis
	// stream -> limiting wrapper, all DisposeAfterUse::YES; playStream's
	// default autofreeStream frees the whole chain when playback ends.
	Common::MemoryReadStream *mem = new Common::MemoryReadStream(s_soundData, s_soundSize);
	Audio::SeekableAudioStream *stream = Audio::makeVorbisStream(mem, DisposeAfterUse::YES);
	if (!stream) {
		warning("Sound::playLH1Sound: cannot decode lh1sounds.ogg");
		return;  // makeVorbisStream already deleted mem
	}
	if (!stream->seek(Audio::Timestamp(p.startMs, 1000))) {
		warning("Sound::playLH1Sound: cannot seek to voice part %d", (int)line);
		delete stream;  // the stream chain owns mem
		return;
	}
	Audio::AudioStream *limited = makeLimitingAudioStream(stream, Audio::Timestamp(p.durationMs, 1000), DisposeAfterUse::YES);
	g_system->getMixer()->playStream(Audio::Mixer::kSFXSoundType, &s_currentHandle, limited);
	s_handleActive = true;
#endif
}

void Sound::stop() {
#ifdef USE_VORBIS
	if (s_handleActive) {
		g_system->getMixer()->stopHandle(s_currentHandle);
		s_handleActive = false;
	}
#endif
}

} // End of namespace Lasthalf
