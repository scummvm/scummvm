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
#include "audio/decoders/raw.h"

#include "common/textconsole.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original room_load: the sample table has 20 slots, all set to the first sample, then
// overwritten by the samples found. Rooms 1, 9, 11 and 13 have more than 20 samples, the
// original writes past the table for them.
static const int kSfxSlots = 20;

// Original sfx_play(n, pan, vol): copies room sample n into the sfx buffer and starts it on the
// single sfx sample handle (a new sample replaces the playing one).
// The sample is the data chunk of the RIFF WAV (RIFF + 0x2C, size in the dword before it), the
// WAV header is not read. The original also caps the size at 399999 bytes, no sample reaches it.
void BlueIceEngine::sfxPlay(int16 n, int16 pan, int16 volume) {
	// TODO: nothing is played when the sound is off

	if (_sfxRiff.empty())
		return;
	uint32 riff;
	if (n >= 0 && n < (int16)_sfxRiff.size())
		riff = _sfxRiff[n];
	else if (n >= 0 && n < kSfxSlots)
		riff = _sfxRiff[0];
	else {
		warning("sfxPlay: room %d has no sample %d", _room, n);
		return;
	}

	// The sample is copied, it keeps playing when the room (and _icxData) changes
	uint32 len = READ_LE_UINT32(_icxData + riff + 0x2C - 4);
	byte *data = (byte *)malloc(len);
	memcpy(data, _icxData + riff + 0x2C, len);

	// Like the original, every sample is played as 16-bit mono 11025 Hz, although a few of them
	// are stereo or 22050 Hz and play at the wrong speed. To be checked later (see TODO).
	Audio::AudioStream *stream = Audio::makeRawStream(data, len, 11025,
		Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN, DisposeAfterUse::YES);

	// Miles pan 0..127 (64 = centre) to mixer balance -127..127
	int8 balance = (int8)CLIP((pan - 64) * 2, -127, 127);
	_mixer->stopHandle(_sfxHandle);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_sfxHandle, stream, -1, Audio::Mixer::kMaxChannelVolume, balance);

	// TODO: 'volume' is the music volume while the sample plays (music ducking, with the music)
	_sfxPan = pan;
}

} // End of namespace BlueIce
