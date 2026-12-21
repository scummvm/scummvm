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
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/fpu.h"
#include "ngi/adv/anigames/resources.h"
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

// the slot 2 of the mixer
float SoundManager::mixerVolume() const {
	return ConfMan.getInt("sfx_volume") / static_cast<float>(Audio::Mixer::kMaxMixerVolume);
}

SoundBank::SoundBank(Resources *resources) : _resources(resources) {
}

// Nas_init (411AE0)
void SoundBank::init(const IniFile &ini) {
	// the volume of the effects is sfx_volume, Leo.ini gives it only when the target has none
	if (!ConfMan.hasKey("sfx_volume") && ini.hasKey("settings", "wave_vol"))
		setVolume(ini.getInt("settings", "wave_vol"));
}

ISound *SoundBank::wave(int id) {
	if (!_waves.contains(id)) {
		const SoundData *data = _resources->getSound(id);

		_waves[id] = Common::SharedPtr<ISound>(data ? _manager.create(data->_wave, data->_loop ? SoundManager::kControlVolume : 0) : nullptr);
	}

	return _waves[id].get();
}

// Sound_play (411C30)
void SoundBank::play(int id, bool restart) {
	ISound *sound = wave(id);

	if (!sound)
		return;

	if (restart)
		sound->stop();

	sound->play(false);
}

// Sound_isPlaying (411D20)
bool SoundBank::isPlaying(int id) {
	ISound *sound = wave(id);

	return sound && sound->isPlaying();
}

// Sound_stop (411CA0)
void SoundBank::stop(int id) {
	ISound *sound = wave(id);

	if (sound)
		sound->stop();
}

// Sound_loop (411C70)
void SoundBank::loop(int id) {
	ISound *sound = wave(id);

	if (sound)
		sound->play(true);
}

// Sound_setVolume (411CD0)
void SoundBank::setSoundVolume(int id, float volume) {
	ISound *sound = wave(id);

	if (sound)
		sound->setVolume(volume);
}

// Nas_getVolume (411BF0)
int SoundBank::volume() const {
	return roundToInt(_manager.mixerVolume() * 100.0f);
}

// Nas_setVolume (411BA0)
void SoundBank::setVolume(int volume) {
	_manager.setMixerVolume(CLIP(volume, 0, 100) * 0.0099999998f);
}

} // End of namespace AniGames

} // End of namespace NGI
