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

class Sound {
public:
	Sound();

	~Sound();

	bool init();

	bool isPlaying() const;

	void stop();

	void playTone(int frequency, int32 lengthMs);

	void queueSilence(uint32 lengthUs);

	void queueTone(float frequency, uint32 lengthUs);

	bool isEffectPlaying() const;

	bool playTimerDriverMelody();

	void queueEffectTone(uint16 frequency, uint16 ticks);

private:
	Audio::PCSpeaker *_speaker = nullptr;
	Audio::PCSpeakerStream *_musicStream = nullptr;
	Audio::SoundHandle _musicHandle;
	bool _ready = false;
};

} // namespace MM2
} // namespace MM

#endif
