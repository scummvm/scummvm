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

#include "common/config-manager.h"
#include "common/file.h"
#include "audio/audiostream.h"
#include "audio/decoders/vorbis.h"
#include "audio/mixer.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

bool g_fmodEnabled = true;

enum {
	kMaxTracks = 10,
	kTrackNameSize = 260
};

// The music state at 484140 (initSound clears it)
struct MusicState {
	int _minDelay; // 484140: nMinDelay
	int _maxDelay; // 484144: nMaxDelay
	char _trackNames[kMaxTracks][kTrackNameSize]; // 484148
	int _trackCount; // 484B70
	bool _playing; // 484B74: a track plays, or the end of it is waited for
	char _currentTrack[kTrackNameSize]; // 484B78
	int _startDelay; // 484C7C: ticks until the next track
	int _local; // 484C80: nLocal
};

static MusicState g_music;

// 484C84 to 484C90: the four FMOD streams, the music is the first
static Audio::SoundHandle g_stream1;
static Audio::SoundHandle g_stream2;
static Audio::SoundHandle g_stream3;
static Audio::SoundHandle g_stream4;
static bool g_stream1Started = false;
static bool g_stream2Flag = false; // 484C94

// 42D170: FMOD is started by the engine, the mixer stands in
bool initSound() {
	memset(&g_music, 0, sizeof(g_music));
	g_fmodEnabled = g_ngi->_mixer->isReady();

	return g_fmodEnabled;
}

// 42D350
bool stopAllSoundStreams() {
	if (!g_fmodEnabled)
		return false;

	g_ngi->_mixer->stopHandle(g_stream1);
	g_ngi->_mixer->stopHandle(g_stream2);
	g_ngi->_mixer->stopHandle(g_stream3);
	g_ngi->_mixer->stopHandle(g_stream4);
	g_stream1Started = false;
	g_stream2Flag = false;

	return true;
}

// 42D3D0: the end callback of the music stream, the delay until the next track
void music_onTrackEnd() {
	g_music._playing = false;

	const int64 range = static_cast<int64>(g_music._maxDelay - g_music._minDelay) * g_ngi->_rnd.getRandomNumber(32767);

	g_music._startDelay = g_music._minDelay + static_cast<int>(range / 32767);
}

// 42D420
bool startSoundStream1(const Common::Path &path) {
	if (!g_fmodEnabled)
		return false;

	stopAllSoundStreams();

#ifdef USE_VORBIS
	Common::File *file = new Common::File();

	if (!file->open(path)) {
		warning("Could not open %s", transCyrillic(path.toString()));
		delete file;
		return false;
	}

	Audio::RewindableAudioStream *stream = Audio::makeVorbisStream(file, DisposeAfterUse::YES);

	// the volume of the stream is the music volume of the mixer (FSOUND_SetVolume with g_musicVolume)
	g_ngi->_mixer->playStream(Audio::Mixer::kMusicSoundType, &g_stream1, stream);
	g_stream1Started = true;
	return true;
#else
	warning("STUB/untested: no Ogg Vorbis decoder, no music");
	return false;
#endif
}

// 42D4C0
bool stopSoundStream2() {
	if (!g_fmodEnabled)
		return false;

	g_stream2Flag = false;

	if (g_ngi->_mixer->isSoundHandleActive(g_stream3)) {
		g_ngi->_mixer->stopHandle(g_stream2);
		g_ngi->_mixer->stopHandle(g_stream3);
	}

	return true;
}

// 42D500
bool shutdownSound() {
	if (!g_fmodEnabled)
		return false;

	stopAllSoundStreams();
	return true;
}

// 42D520: the music volume of the mixer (FSOUND_SetVolume -3)
bool setMusicVolume(int volume) {
	if (!g_fmodEnabled)
		return false;

	g_ngi->setMusicVolume(volume);
	return true;
}

// 42D540
int getMusicVolume() {
	return g_fmodEnabled ? g_ngi->_musicVolume : 0;
}

// 42D560: mute is the argument that is not 0
bool snd_toggleMute(bool mute) {
	if (!g_fmodEnabled)
		return false;

	g_ngi->_mixer->setVolumeForSoundType(Audio::Mixer::kMusicSoundType, mute ? 0 : g_ngi->_musicVolume);
	return true;
}

// 42D590
bool music_sameTrackList(GameVar *sceneVar) {
	GameVar *music = sceneVar->getSubVarByName("MUSIC");

	if (!music)
		return false;

	GameVar *item = music->_subVars;
	int index = 0;

	if (!item)
		return true;

	while (index <= g_music._trackCount - 1) {
		if (!strcmp(item->_varName.c_str(), "MUSICTRACK")) {
			const char *name = GameVar_getAttrAsString(item, "name");

			if (!name || strcmp(g_music._trackNames[index], name))
				return false;

			index++;
		}

		item = item->_nextVarObj;

		if (!item)
			return true;
	}

	return false;
}

// 42D660
bool music_load(GameVar *sceneVar) {
	const bool same = music_sameTrackList(sceneVar);

	stopSoundStream2();

	if (g_ngi->_mixer->isSoundHandleActive(g_stream3))
		g_ngi->_mixer->stopHandle(g_stream4);

	if (g_music._local && !same)
		stopAllSoundStreams();

	GameVar *music = sceneVar->getSubVarByName("MUSIC");

	memset(g_music._trackNames, 0, sizeof(g_music._trackNames));
	g_music._trackCount = 0;

	if (music) {
		for (GameVar *item = music->_subVars; item; item = item->_nextVarObj) {
			if (strcmp(item->_varName.c_str(), "MUSICTRACK"))
				continue;

			// guard: the original copies into a table of 10 names without a test
			if (g_music._trackCount >= kMaxTracks)
				break;

			const char *name = GameVar_getAttrAsString(item, "name");

			Common::strlcpy(g_music._trackNames[g_music._trackCount++], name ? name : "", kTrackNameSize);
		}

		g_music._minDelay = GameVar_getAttrAsInt(music, "nMinDelay");
		g_music._maxDelay = GameVar_getAttrAsInt(music, "nMaxDelay");
		g_music._local = GameVar_getAttrAsInt(music, "nLocal");

		if (g_music._local && !same)
			stopAllSoundStreams();

		if (!g_music._playing || g_music._local)
			g_music._startDelay = GameVar_getAttrAsInt(music, "nStartDelay");
	}

	return true;
}

// 42D7D0: every frame; the end of the stream is polled for the end callback
void music_tick() {
	if (g_music._playing && g_stream1Started && !g_ngi->_mixer->isSoundHandleActive(g_stream1)) {
		g_stream1Started = false;
		music_onTrackEnd();
	}

	if (g_music._playing || g_music._trackCount <= 0)
		return;

	if (g_music._startDelay > 0) {
		g_music._startDelay--;
		return;
	}

	const int track = g_music._trackCount * g_ngi->_rnd.getRandomNumber(32767) / 0x8000;

	Common::strlcpy(g_music._currentTrack, g_music._trackNames[track], kTrackNameSize);
	startSoundStream1(Common::Path(Common::String("MUSIC/") + g_music._currentTrack, '/'));
	g_music._playing = true;
}

// 401420: the registry values are sfx_volume and music_volume
void loadVolumeFromRegistry() {
	g_ngi->_sfxVolume = ConfMan.getInt("sfx_volume") * 3000 / 255 - 3000;
	setMusicVolume(ConfMan.getInt("music_volume"));
}

// 4014E0
void storeVolumeToRegistry() {
	ConfMan.setInt("sfx_volume", CLIP((g_ngi->_sfxVolume + 3000) * 255 / 3000, 0, 255));
	ConfMan.setInt("music_volume", getMusicVolume());
}

} // End of namespace Pilot7

} // End of namespace NGI
