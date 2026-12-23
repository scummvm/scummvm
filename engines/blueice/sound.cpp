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
#include "audio/mixer.h"
#include "audio/decoders/aiff.h"
#include "audio/decoders/raw.h"

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/memstream.h"
#include "common/stream.h"
#include "common/textconsole.h"

#include "blueice/blueice.h"
#include "blueice/detection.h"

namespace BlueIce {

// Original room_load: the sample table has 32 slots. Slots 1 to 19 are set to the first sample,
// then the samples found are stored from slot 0, and the slot after the last one gets the first
// sample again. Rooms 1, 9, 11 and 13 have more than 20 samples (at most 25). Slots from 20 that
// are not written keep the samples of an earlier room; no hotspot nor ambient sound uses them.
static const int kSfxSlots = 20;

// Miles pan 0..127 (64 = centre) to mixer balance -127..127
int8 BlueIceEngine::panToBalance(int16 pan) {
	return (int8)CLIP((pan - 64) * 2, -127, 127);
}

// Room sample n, copied: it keeps playing when the room (and _icxData) changes. nullptr if the
// room has no such sample.
// The sample is the data chunk of the RIFF WAV (RIFF + 0x2C, size in the dword before it), the
// WAV header is not read. The original also caps the size at 399999 bytes, no sample reaches it.
Audio::AudioStream *BlueIceEngine::sfxMakeStream(int16 n, const char *caller) {
	if (_sfxRiff.empty()) {
		debugC(1, kDebugSound, "%s: room %d has no samples", caller, _room);
		return nullptr;
	}
	uint32 riff;
	if (n >= 0 && n < (int16)_sfxRiff.size())
		riff = _sfxRiff[n];
	else if (n >= 0 && (n < kSfxSlots || n == (int16)_sfxRiff.size()))
		riff = _sfxRiff[0];
	else {
		// The original plays a sample of an earlier room
		warning("%s: room %d has no sample %d", caller, _room, n);
		return nullptr;
	}

	uint32 len = READ_LE_UINT32(_icxData + riff + 0x2C - 4);
	byte *data = (byte *)malloc(len);
	memcpy(data, _icxData + riff + 0x2C, len);

	debugC(1, kDebugSound, "%s: room %d, sample %d of %d, %d bytes", caller, _room, n, (int)_sfxRiff.size(), (int)len);

	// The original (DOS, Windows and Macintosh) plays every sample as 16-bit mono at about 11 kHz,
	// ignoring the WAV header. A few samples are stereo or 22050 Hz, so they play an octave too low
	// and twice as long. By default the header's rate and channels are used; the "originalsfx"
	// game option restores the original behaviour.
	uint16 channels = 1;
	uint32 rate = 11025;
	if (!ConfMan.getBool("originalsfx")) {
		const byte *fmt = _icxData + riff + 12;
		if (READ_BE_UINT32(fmt) == MKTAG('f', 'm', 't', ' ') && READ_LE_UINT16(fmt + 22) == 16) {
			channels = READ_LE_UINT16(fmt + 10);
			rate = READ_LE_UINT32(fmt + 12);
		}
	}
	byte flags = Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN;
	if (channels == 2)
		flags |= Audio::FLAG_STEREO;
	return Audio::makeRawStream(data, len, rate, flags, DisposeAfterUse::YES);
}

// The AIFF files of the Macintosh release (music, intro soundtrack) have 2 bytes more in their
// SSND chunk than the sample frames given in their COMM chunk, which the raw decoder refuses for
// stereo data. The file is read into memory and its SSND size set to the whole sample frames.
Audio::RewindableAudioStream *BlueIceEngine::makeMacAiffStream(Common::SeekableReadStream *file) {
	uint32 size = file->size();
	byte *data = (byte *)malloc(size);
	file->read(data, size);
	delete file;

	uint32 frameBytes = 0;
	for (uint32 pos = 12; pos + 8 <= size;) {
		uint32 tag = READ_BE_UINT32(data + pos);
		uint32 len = READ_BE_UINT32(data + pos + 4);
		if (tag == MKTAG('C', 'O', 'M', 'M') && pos + 16 <= size)
			frameBytes = READ_BE_UINT16(data + pos + 8) * READ_BE_UINT32(data + pos + 10) * (READ_BE_UINT16(data + pos + 14) / 8);
		else if (tag == MKTAG('S', 'S', 'N', 'D') && frameBytes && pos + 12 <= size) {
			uint32 wanted = 8 + READ_BE_UINT32(data + pos + 8) + frameBytes;
			if (len > wanted)
				WRITE_BE_UINT32(data + pos + 4, wanted);
		}
		pos += 8 + len + (len & 1);
	}

	return Audio::makeAIFFStream(new Common::MemoryReadStream(data, size, DisposeAfterUse::YES), DisposeAfterUse::YES);
}

// Original sfx_playRoomStart, at each room_load: move.raw (read at startup) is played on the sfx
// handle, with the pan of the last sample. It is big-endian in the Macintosh release.
void BlueIceEngine::roomStartSound() {
	if (_moveSound.empty())
		return;
	byte *data = (byte *)malloc(_moveSound.size());
	memcpy(data, _moveSound.data(), _moveSound.size());
	byte flags = Audio::FLAG_16BITS;
	if (!isMac())
		flags |= Audio::FLAG_LITTLE_ENDIAN;
	Audio::AudioStream *stream = Audio::makeRawStream(data, _moveSound.size(), 11025, flags, DisposeAfterUse::YES);
	_mixer->stopHandle(_sfxHandle);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_sfxHandle, stream, -1, Audio::Mixer::kMaxChannelVolume, panToBalance(_sfxPan));
}

// The original also plays nothing while its window is inactive or when its sound driver failed
// to start: ScummVM takes care of both.

// Original sfx_play(n, pan, vol): copies room sample n into the sfx buffer and starts it on the
// single sfx sample handle (a new sample replaces the playing one).
void BlueIceEngine::sfxPlay(int16 n, int16 pan, int16 volume) {
	// Like the original, sound effects only play along with the music, not while the room
	// voice plays
	if (_soundState == 1) {
		debugC(1, kDebugSound, "sfxPlay: sample %d skipped, no music", n);
		return;
	}


	Audio::AudioStream *stream = sfxMakeStream(n, "sfxPlay");
	if (!stream)
		return;
	debugC(1, kDebugSound, "sfxPlay: pan %d, music volume %d", pan, volume);

	_mixer->stopHandle(_sfxHandle);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_sfxHandle, stream, -1, Audio::Mixer::kMaxChannelVolume, panToBalance(pan));

	// The music is lowered to 'volume', soundService raises it again once the sample ends
	setMusicVolume(volume);
	_sfxPan = pan;
}

// Original ambient_playSample(n, vol): like sfx_play, but on a second sample handle, centred. The
// music is lowered to 'volume' too, but soundService raises it again at once, as it only checks
// the first handle.
void BlueIceEngine::ambientPlaySample(int16 n, int16 volume) {
	if (_soundState == 1)
		return;

	Audio::AudioStream *stream = sfxMakeStream(n, "ambientPlaySample");
	if (!stream)
		return;

	_mixer->stopHandle(_ambientHandle);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_ambientHandle, stream);
	setMusicVolume(volume);
}

// Original play_voice: streams <lang>\voiceNN.raw (NN = room, voice01.raw if missing), raw 16-bit
// mono 22050 Hz. Until it ends there is no music, so no sound effect either.
// The Macintosh release has AIFF files instead (voiceNN.aif).
void BlueIceEngine::playVoice() {
	const char *ext = isMac() ? "aif" : "raw";
	Common::String name = Common::String::format("voice%02d.%s", _room, ext);
	Common::SeekableReadStream *file = openLang(name.c_str());
	if (!file)
		file = openLang(Common::String::format("voice01.%s", ext).c_str());
	if (!file)
		error("Can't load voice");

	debugC(1, kDebugSound, "playVoice: %s, %d bytes", name.c_str(), (int)file->size());

	// The original streams the voice through the music file and buffers, the music stops
	_mixer->stopHandle(_musicHandle);
	_mixer->stopHandle(_voiceHandle);
	Audio::AudioStream *stream;
	if (isMac())
		stream = makeMacAiffStream(file);
	else
		stream = Audio::makeRawStream(file, 22050, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN, DisposeAfterUse::YES);
	if (!stream)
		error("Can't play %s", name.c_str());
	_mixer->playStream(Audio::Mixer::kSpeechSoundType, &_voiceHandle, stream);
	_soundState = 1;
}

bool BlueIceEngine::isVoicePlaying() {
	return _mixer->isSoundHandleActive(_voiceHandle);
}

// Miles volume 0..127 to mixer volume
void BlueIceEngine::setMusicVolume(int16 volume) {
	_musicVolume = volume;
	_mixer->setChannelVolume(_musicHandle, CLIP<int>(volume * 2, 0, Audio::Mixer::kMaxChannelVolume));
}

// Original play_music: music\musicNN.raw of the room, music\chNN.raw during a thought, or
// intro.<lang> for the intro (music\music01.raw if missing). Raw 16-bit stereo 22050 Hz (intro
// 11025 Hz). Room and thought music loop, the intro plays once. It starts at volume 10, then
// soundService raises it.
// The Macintosh release has AIFF files instead: music\musicNN.aif, music\chNN.aif, <lang>intro.aif.
void BlueIceEngine::playMusic() {
	if (_roomLoading || !_musicAllowed)
		return;

	const char *ext = isMac() ? "aif" : "raw";
	Common::String name;
	if (_thoughtChar >= 0)
		name = Common::String::format("music\\ch%02d.%s", _thoughtChar, ext);
	else if (_thoughtChar == -1)
		name = Common::String::format("music\\music%02d.%s", _room, ext);
	else if (isMac())
		name = Common::String::format("%sintro.aif", _langDir);
	else
		name = Common::String::format("intro.%s", _langDir);

	Common::SeekableReadStream *file = openEither(name.c_str());
	if (!file)
		file = openEither(Common::String::format("music\\music01.%s", ext).c_str());
	if (!file)
		error("Can't load music");

	debugC(1, kDebugSound, "playMusic: %s, %d bytes", name.c_str(), (int)file->size());

	bool intro = (_thoughtChar == -2);
	Audio::RewindableAudioStream *stream;
	if (isMac())
		stream = makeMacAiffStream(file);
	else
		stream = Audio::makeRawStream(file, intro ? 11025 : 22050,
			Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN | Audio::FLAG_STEREO, DisposeAfterUse::YES);
	if (!stream)
		error("Can't play %s", name.c_str());

	_mixer->stopHandle(_musicHandle);
	_mixer->playStream(Audio::Mixer::kMusicSoundType, &_musicHandle,
		Audio::makeLoopingAudioStream(stream, intro ? 1 : 0));
	_musicVolume = 0;
	_mixer->setChannelVolume(_musicHandle, 10 * 2);
	_soundState = intro ? 3 : 2;
}

// Original sound_service / music_streamUpdate: once the voice has ended, the music starts. While
// no sound effect and no voice plays, the music volume goes back up by 5 until 125.
// Not in the original: the volume goes up once per timer interval, the original does it at each
// call (every loop iteration), and not while musicFadeOut runs.
void BlueIceEngine::soundService() {
	if (_soundState == 1) {
		if (!isVoicePlaying())
			playMusic();
		return;
	}

	uint32 now = _system->getMillis();
	if (now - _lastSoundServiceMillis < 55)
		return;
	_lastSoundServiceMillis = now;

	if (!_musicFading && !_mixer->isSoundHandleActive(_sfxHandle) && !isVoicePlaying() && _musicVolume < 125)
		setMusicVolume(_musicVolume + 5);
}

// Original music_fadeOut: music, sound effect and voice go down by 4 every timer interval from the
// music volume, then the music and the voice are stopped
void BlueIceEngine::musicFadeOut() {
	_musicFading = true;
	int volume = _musicVolume;
	do {
		int v = CLIP<int>(volume * 2, 0, Audio::Mixer::kMaxChannelVolume);
		_mixer->setChannelVolume(_musicHandle, v);
		_mixer->setChannelVolume(_sfxHandle, v);
		_mixer->setChannelVolume(_voiceHandle, v);
		waitTicks(1);
		volume -= 4;
		if (volume < 0)
			volume = 0;
	} while (volume > 1 && !shouldQuit());

	_mixer->stopHandle(_musicHandle);
	_mixer->stopHandle(_voiceHandle);
	_musicFading = false;
	_soundState = 1;
}

// Original sound_stopAll: every sample is stopped
void BlueIceEngine::soundStopAll() {
	_mixer->stopHandle(_musicHandle);
	_mixer->stopHandle(_voiceHandle);
	_mixer->stopHandle(_sfxHandle);
	_soundState = 1;
}

// Original ambient_update: while the sound effect plays, its pan moves by
// _sfxPanSpeed each room update according to _sfxPanMotion. When no sample plays, a random
// ambient sound may start.
void BlueIceEngine::ambientUpdate() {

	// While a sample plays, the pan of the first handle moves. Otherwise, a random ambient sound
	// of the room may start (not while the voice plays).
	if (!_mixer->isSoundHandleActive(_sfxHandle) && !_mixer->isSoundHandleActive(_ambientHandle)) {
		if (_soundState != 1)
			ambientRandom();
		return;
	}

	switch (_sfxPanMotion) {
	case kPanRightClamp:
		_sfxPan += _sfxPanSpeed;
		if (_sfxPan > 127)
			_sfxPan = 127;
		break;
	case kPanLeftClamp:
		_sfxPan -= _sfxPanSpeed;
		if (_sfxPan < 0)
			_sfxPan = 0;
		break;
	case kPanRightWrap:
		_sfxPan += _sfxPanSpeed;
		if (_sfxPan > 127)
			_sfxPan = 0;
		break;
	case kPanLeftWrap:
		_sfxPan -= _sfxPanSpeed;
		if (_sfxPan < 0)
			_sfxPan = 127;
		break;
	case kPanPingPongRight:
		// The speed is negated at the right end only: once it is negative, the pan goes left
		// without limit check (it is then clamped by the balance conversion)
		_sfxPan += _sfxPanSpeed;
		if (_sfxPan > 127) {
			_sfxPan = 127;
			_sfxPanSpeed = -_sfxPanSpeed;
		}
		break;
	case kPanPingPongLeft:
		_sfxPan -= _sfxPanSpeed;
		if (_sfxPan < 0) {
			_sfxPan = 0;
			_sfxPanSpeed = -_sfxPanSpeed;
		}
		break;
	default:
		return;
	}

	_mixer->setChannelBalance(_sfxHandle, panToBalance(_sfxPan));
}

// Original ambient_update: the first ambient sound of the room whose chance is above rand() is
// played, with its pan motion. Room 15 sample 14 is not played while kVarRoom15Quiet is 1.
void BlueIceEngine::ambientRandom() {
	for (int i = 0; i < kAmbientSfxCount; i++) {
		const AmbientSfx &a = kAmbientSfx[i];
		if (a.room != _room || a.chance <= (int)_rnd.getRandomNumber(32767))
			continue;
		if (a.room == 15 && a.sample == 14 && _vars[kVarRoom15Quiet] == 1)
			continue;

		if (a.motion < 7)
			sfxPlay(a.sample - 1, a.pan, 100);
		else
			ambientPlaySample(a.sample - 1, 100);
		_sfxPanMotion = a.motion;
		_sfxPanSpeed = a.speed;
		break;
	}
}

} // End of namespace BlueIce
