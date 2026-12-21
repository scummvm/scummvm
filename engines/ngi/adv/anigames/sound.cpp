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
#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/adv/anigames/sound.h"

namespace NGI {

namespace AniGames {

// sub_10003B40: 2000 * log10(volume * 0.99999 + 0.00001), the buffer takes -10000 .. 0
int volumeToDecibels(float volume) {
	const double decibels = log10(volume * 0.99999f + 0.0000099999997f) * 2000.0f;

	return static_cast<int>(floor(decibels + 0.5));
}

Wave::Wave(const Barmalei::WaveData &wave, const Barmalei::WaveInfo &info, uint flags) : _flags(flags), _buffer(wave, info, Audio::Mixer::kSFXSoundType) {
}

void Wave::play(bool loop) {
	_buffer.play(loop ? Barmalei::SoundBuffer::kPlayLooping : 0);
}

void Wave::stop() {
	_buffer.stop();
	_buffer.setPosition(0);
}

void Wave::setVolume(float volume) {
	if (_flags & SoundManager::kControlVolume)
		_buffer.setVolume(volumeToDecibels(volume));
}

bool Wave::isPlaying() {
	return _buffer.status() & Barmalei::SoundBuffer::kStatusPlaying;
}

ISound *SoundManager::create(const Common::Array<byte> &wave, uint flags) {
	Barmalei::WaveInfo info;

	if (!Barmalei::parseWave(wave.data(), wave.size(), info))
		return nullptr;

	return new Wave(Barmalei::WaveData(new Common::Array<byte>(wave)), info, flags);
}

// the slot 3 of the mixer sets the volume of every wave: the volume of the effects of the host
void SoundManager::setMixerVolume(float volume) {
	ConfMan.setInt("sfx_volume", static_cast<int>(CLIP(volume, 0.0f, 1.0f) * Audio::Mixer::kMaxMixerVolume + 0.5f));
	g_ngi->syncSoundSettings();
}

} // End of namespace AniGames

} // End of namespace NGI
