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

#include "common/endian.h"
#include "audio/softsynth/pcspk.h"
#include "common/array.h"
#include "mm/mm2/resources.h"
#include "common/system.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/play.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/sound_effect.h"
#include "mm/mm2/timing.h"

namespace MM {
namespace MM2 {

Sound::Sound() {
	_speaker = new Audio::PCSpeaker();
}

Sound::~Sound() {
	if (_musicStream) {
		g_system->getMixer()->stopHandle(_musicHandle);
		delete _musicStream;
	}
	delete _speaker;
}

bool Sound::init() {
	_ready = _speaker->init();
	if (_ready) {
		Audio::Mixer *mixer = g_system->getMixer();
		_musicStream = new Audio::PCSpeakerStream(mixer->getOutputRate());
		mixer->playStream(Audio::Mixer::kMusicSoundType, &_musicHandle, _musicStream,
				-1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO, true);
	}
	return _ready;
}

void Sound::stop() {
	if (_ready)
		_speaker->stop();
	if (_musicStream)
		_musicStream->stop();
}

bool Sound::isPlaying() const {
	return _ready && (_speaker->isPlaying() || (_musicStream && _musicStream->isPlaying()));
}

void Sound::playTone(int frequency, int32 lengthMs) {
	if (_ready)
		_speaker->play(Audio::PCSpeaker::kWaveFormSquare, frequency, lengthMs);
}

void Sound::queueTone(float frequency, uint32 lengthUs) {
	if (_ready)
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, frequency, lengthUs);
}

void Sound::queueSilence(uint32 lengthUs) {
	if (_ready)
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSilence, 0.0f, lengthUs);
}

bool Sound::isEffectPlaying() const {
	return _ready && _speaker->isPlaying();
}

void Sound::queueEffectTone(uint16 frequency, uint16 ticks) {
	const uint16 divisor = speakerPitDivisor(frequency);
	queueTone(float(kPitFrequency) / (divisor ? divisor : 0x10000), timerTicksToMicros(ticks));
}

bool Sound::playEffectToneAndWait(uint16 frequency, uint16 ticks, byte enabled) {
	if (enabled && !frequency)
		return false;

	const uint32 drainStart = g_system->getMillis();
	while (_ready && _speaker->isPlaying() && g_system->getMillis() - drainStart < 500)
		g_engine->sleepMillis(1);

	if (_ready && ticks) {
		const uint32 duration = timerTicksToMicros(ticks);
		if (enabled) {
			queueEffectTone(frequency, ticks);
		} else {
			queueSilence(duration);
		}
	}
	const uint32 start = g_system->getMillis();
	const uint32 durationMillis = timerTicksToMillis(ticks);
	while (g_system->getMillis() - start < durationMillis)
		g_engine->sleepMillis(1);
	return true;
}

bool Sound::playTimerDriverMelody() {
	if (!_ready || !_musicStream)
		return false;

	Common::Array<byte> data;
	if (!Resources::readIntroMelody(data) || data.size() <= 0xa0)
		return false;

	static const uint kDurationTableOffset = 0x20;
	static const uint kFrequencyTableOffset = 0x40;
	static const uint kMelodyOffset = 0xa0;

	stop();
	_musicStream->playQueue(Audio::PCSpeaker::kWaveFormSilence, 0.0f, timerTicksToMicros(1));

	for (uint pos = kMelodyOffset; pos < data.size(); ) {
		const byte note = data[pos++];
		if (note == 0xff)
			break;
		if (pos >= data.size())
			break;

		const byte durationIndex = data[pos++];
		const uint durationOffset = kDurationTableOffset + durationIndex * 2;
		const uint frequencyOffset = kFrequencyTableOffset + byte(note - 0x28) * 2;
		if (durationOffset + 1 >= data.size() || frequencyOffset + 1 >= data.size())
			break;
		const uint32 durationUs = timerTicksToMicros(READ_LE_UINT16(&data[durationOffset]) + 1);
		const uint16 frequency = READ_LE_UINT16(&data[frequencyOffset]);
		if (frequency) {
			const uint16 divisor = speakerPitDivisor(frequency);
			_musicStream->playQueue(Audio::PCSpeaker::kWaveFormSquare,
					float(kPitFrequency) / (divisor ? divisor : 0x10000), durationUs);
		} else {
			_musicStream->playQueue(Audio::PCSpeaker::kWaveFormSilence, 0.0f, durationUs);
		}
	}

	return true;
}

void MM2Engine::playGameSound(int16 effect) {
	class Services : public SoundEffectServices {
		MM2Engine &_engine;
	public:
		explicit Services(MM2Engine &engine) : _engine(engine) {}
		void playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) override {
			if (!_engine._sound->playEffectToneAndWait(frequency, ticks, enabled))
				error("MM2: Could not play a sound effect");
		}
		bool isKeyPending() override { return _engine.play().hasPendingKey(); }
		byte getDisplayMode() override { return _engine._playState.resident[0x3ce]; }
		void consumeKey() override { _engine.play().pollKey(false); }
	} services(*this);

	if (!playSoundEffect(effect, _playState.resident[0x3d0], _playState.resident[0x3d1], services))
		error("MM2: Invalid sound effect %d", effect);
}

} // namespace MM2
} // namespace MM
