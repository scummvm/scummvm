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

#ifndef MM_MM2_SOUND_H
#define MM_MM2_SOUND_H

#include "audio/mixer.h"
#include "common/scummsys.h"

namespace Audio {

class PCSpeaker;
class PCSpeakerStream;

} // namespace Audio

namespace MM {
namespace MM2 {

/**
 * Handles game music and queued sound effects for the engine.
 */
class Sound {
public:
	/**
	 * Allocate the effect speaker without starting the mixer stream.
	 */
	Sound();

	/**
	 * Stop the music mixer handle before releasing its stream and the effect speaker.
	 */
	~Sound();

	/**
	 * Initialize the effect speaker and register a separate music stream at the mixer output rate.
	 * Return false if the speaker fails to initialize.
	 */
	bool init();

	/**
	 * Return whether either the effect speaker or the music stream is playing.
	 */
	bool isPlaying() const;

	/**
	 * Stop both sound effects and intro music.
	 */
	void stop();

	/**
	 * Play a square wave at the requested frequency in Hz for a duration in milliseconds if the
	 * speaker is ready.
	 */
	void playTone(int frequency, int32 lengthMs);

	/**
	 * Queue a pause on the effects channel, with duration in microseconds.
	 */
	void queueSilence(uint32 lengthUs);

	/**
	 * Append a square wave specified in Hz and microseconds to the effects channel.
	 */
	void queueTone(float frequency, uint32 lengthUs);

	/**
	 * Check the effect speaker independently of the music stream.
	 */
	bool isEffectPlaying() const;

	/**
	 * Stop current playback and queue intro music from timer.drv. Return false without an
	 * initialized stream or readable melody data.
	 */
	bool playTimerDriverMelody();

	/**
	 * Queue a tone at the frequency obtained from the PC timer divisor, converting game ticks to microseconds.
	 */
	void queueEffectTone(uint16 frequency, uint16 ticks);

private:
	Audio::PCSpeaker *_speaker = nullptr;           ///< PC speaker used for individual effects.
	Audio::PCSpeakerStream *_musicStream = nullptr; ///< Stream that plays the introduction music.
	Audio::SoundHandle _musicHandle;                ///< Mixer handle used to stop the music stream.
	bool _ready = false;                            ///< The speaker initialized successfully.
};

} // namespace MM2
} // namespace MM

#endif
