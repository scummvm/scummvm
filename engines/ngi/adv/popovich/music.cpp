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
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

enum {
	kMaxTracks = 10,
	kTrackNameSize = 260
};

// A record of the track table at 47D474, 264 bytes
struct Track {
	uint32 _flags; // dwFlags, bit 0: disabled
	char _name[kTrackNameSize];
};

// The music state at 47D468 (initSound clears it)
struct MusicState {
	int _minDelay; // 47D468: nMinDelay
	int _maxDelay; // 47D46C: nMaxDelay
	Track _tracks[kMaxTracks]; // 47D470
	int _trackCount; // 47DEC0
	bool _playing; // 47DEC4: a track plays, or the end of it is waited for
	char _currentTrack[kTrackNameSize]; // 47DEC8
	int _startDelay; // 47DFCC: ticks until the next track
	int _local; // 47DFD0: nLocal
};

static MusicState g_music;

// 47DFD4 to 47DFE0: the four streams, the music is the first; 47DFE4 is g_stream2Flag
static Audio::SoundHandle g_stream1;
static Audio::SoundHandle g_stream2;
static Audio::SoundHandle g_stream3;
static Audio::SoundHandle g_stream4;
static bool g_stream1Started = false;
static bool g_stream2Flag = false;
// 47A468: the sound is on, the mixer stands in for FSOUND
static bool g_soundEnabled = true;

// initSound (406990)
bool initSound() {
	memset(&g_music, 0, sizeof(g_music));
	g_soundEnabled = g_ngi->_mixer->isReady();

	return g_soundEnabled;
}

// stopAllSoundStreams (406B90)
bool stopAllSoundStreams() {
	if (!g_soundEnabled)
		return false;

	g_ngi->_mixer->stopHandle(g_stream1);
	g_ngi->_mixer->stopHandle(g_stream2);
	g_ngi->_mixer->stopHandle(g_stream3);
	g_ngi->_mixer->stopHandle(g_stream4);
	g_stream1Started = false;
	g_stream2Flag = false;
	g_music._playing = false;

	return true;
}

// music_onTrackEnd (406C20): the delay until the next track
void music_onTrackEnd() {
	g_music._playing = false;

	const int64 range = static_cast<int64>(g_music._maxDelay - g_music._minDelay) * g_ngi->_rnd.getRandomNumber(32767);

	g_music._startDelay = g_music._minDelay + static_cast<int>(range / 32767);
}

// startSoundStream1 (406C70)
bool startSoundStream1(const Common::Path &path) {
	if (!g_soundEnabled)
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

	// the volume of the stream is the music volume of the mixer (FSOUND_SetVolume with 47A464)
	g_ngi->_mixer->playStream(Audio::Mixer::kMusicSoundType, &g_stream1, stream);
	g_stream1Started = true;
	return true;
#else
	warning("STUB/untested: no Ogg Vorbis decoder, no music");
	return false;
#endif
}

// music_playTrack (406CF0): the file is MUSIC\<name> of the game directory
bool music_playTrack(int index) {
	if (index >= g_music._trackCount)
		return false;

	Common::strlcpy(g_music._currentTrack, g_music._tracks[index]._name, kTrackNameSize);
	debug(1, "Music: track %d %s", index, g_music._currentTrack);
	startSoundStream1(Common::Path(Common::String("MUSIC/") + g_music._currentTrack, '/'));
	g_music._playing = true;

	return true;
}

// stopSoundStream2 (406D80)
bool stopSoundStream2() {
	if (!g_soundEnabled)
		return false;

	g_stream2Flag = false;

	if (g_ngi->_mixer->isSoundHandleActive(g_stream3)) {
		g_ngi->_mixer->stopHandle(g_stream2);
		g_ngi->_mixer->stopHandle(g_stream3);
	}

	return true;
}

// setMusicVolume (406DC0): the music volume of the mixer
bool setMusicVolume(int volume) {
	if (!g_soundEnabled)
		return false;

	g_ngi->setMusicVolume(volume);
	return true;
}

// getMusicVolume (406DF0)
int getMusicVolume() {
	return g_soundEnabled ? g_ngi->_musicVolume : 0;
}

// snd_toggleMute (406E10): mute is the argument that is not 0
bool snd_toggleMute(bool mute) {
	if (!g_soundEnabled)
		return false;

	g_ngi->_mixer->setVolumeForSoundType(Audio::Mixer::kMusicSoundType, mute ? 0 : g_ngi->_musicVolume);
	return true;
}

// music_sameTrackList (406E50)
bool music_sameTrackList(GameVar *musicVar) {
	if (!musicVar)
		return false;

	GameVar *item = musicVar->_subVars;
	int index = 0;

	if (!item)
		return false;

	while (index <= g_music._trackCount - 1) {
		if (!strcmp(item->_varName.c_str(), "MUSICTRACK")) {
			const char *name = item->getAttrAsString("name");

			if (!name || strcmp(g_music._tracks[index]._name, name))
				return false;

			index++;
		}

		item = item->_nextVarObj;

		if (!item)
			return true;
	}

	return false;
}

// music_load (406F20): musicVar is the SCENEMUSIC var of the scene
bool music_load(GameVar *musicVar) {
	const bool same = music_sameTrackList(musicVar);

	stopSoundStream2();

	if (g_ngi->_mixer->isSoundHandleActive(g_stream3))
		g_ngi->_mixer->stopHandle(g_stream4);

	if (g_music._local == 1 && !same)
		stopAllSoundStreams();

	if (!musicVar)
		return false;

	memset(g_music._tracks, 0, sizeof(g_music._tracks));
	g_music._trackCount = 0;

	for (GameVar *item = musicVar->_subVars; item; item = item->_nextVarObj) {
		if (strcmp(item->_varName.c_str(), "MUSICTRACK"))
			continue;

		// guard: the original copies into a table of 10 records without a test
		if (g_music._trackCount >= kMaxTracks)
			break;

		const char *name = item->getAttrAsString("name");
		Track &track = g_music._tracks[g_music._trackCount++];

		Common::strlcpy(track._name, name ? name : "", kTrackNameSize);
		track._flags = item->getAttrAsInt("dwFlags");
	}

	g_music._minDelay = musicVar->getAttrAsInt("nMinDelay");
	g_music._maxDelay = musicVar->getAttrAsInt("nMaxDelay");
	g_music._local = musicVar->getAttrAsInt("nLocal");

	if (g_music._playing) {
		if (g_music._local == 1) {
			if (!same)
				stopAllSoundStreams();
		} else if (g_music._local == 2) {
			bool found = false;

			for (int i = 0; i < g_music._trackCount; i++) {
				if (!strcmp(g_music._currentTrack, g_music._tracks[i]._name))
					found = true;
			}

			if (!found)
				stopAllSoundStreams();
		}
	}

	if (!g_music._playing)
		g_music._startDelay = musicVar->getAttrAsInt("nStartDelay");

	return true;
}

// music_tick (407110): every frame; the end of the stream is polled for the end callback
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

	const int first = g_music._trackCount * g_ngi->_rnd.getRandomNumber(32767) / 0x8000;
	int track = first;

	if ((g_music._tracks[track]._flags & 1) == 0) {
		music_playTrack(track);
		return;
	}

	while (g_music._trackCount >= 2) {
		if (++track >= g_music._trackCount)
			track = 0;

		if (track == first)
			break;

		if ((g_music._tracks[track]._flags & 1) == 0) {
			music_playTrack(track);
			return;
		}
	}
}

// music_setTrackEnabled (4071A0): false when the index is out of range
bool music_setTrackEnabled(int index, bool enabled) {
	if (g_music._trackCount < index + 1)
		return false;

	if (enabled) {
		g_music._tracks[index]._flags &= ~1u;
		return true;
	}

	g_music._tracks[index]._flags |= 1;

	if (g_music._playing && g_music._local == 2 && !strcmp(g_music._currentTrack, g_music._tracks[index]._name))
		stopAllSoundStreams();

	return true;
}

// the credits (422C50) copy 47D468 (0xB6C bytes) and bring it back (422ED0, 47DEC4 = 0)
void *music_saveState() {
	return new MusicState(g_music);
}

void music_restoreState(void *saved) {
	MusicState *state = static_cast<MusicState *>(saved);

	g_music = *state;
	g_music._playing = false;
	delete state;
}

// settings_loadFromRegistry (408A60): the values of the registry are in ConfMan
void loadVolumeFromRegistry() {
	g_ngi->_sfxVolume = ConfMan.hasKey("sfx_volume") ? ConfMan.getInt("sfx_volume") * 3000 / 255 - 3000 : 0;
	setMusicVolume(ConfMan.hasKey("music_volume") ? ConfMan.getInt("music_volume") : 255);
	settings_setDetailLevel(ConfMan.hasKey("detail_level") ? ConfMan.getInt("detail_level") : 2);
	settings_setShowSubtitles(ConfMan.hasKey("subtitles") ? ConfMan.getBool("subtitles") : 0);
}

// settings_storeToRegistry (408CD0)
void storeVolumeToRegistry() {
	ConfMan.setInt("sfx_volume", CLIP((g_ngi->_sfxVolume + 3000) * 255 / 3000, 0, 255));
	ConfMan.setInt("detail_level", settings_getDetailLevel());
	ConfMan.setBool("subtitles", settings_getShowSubtitles() != 0);
	ConfMan.setInt("music_volume", getMusicVolume());
}

} // End of namespace Popovich

} // End of namespace NGI
