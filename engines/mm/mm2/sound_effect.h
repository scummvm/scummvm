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

#ifndef MM_MM2_SOUND_EFFECT_H
#define MM_MM2_SOUND_EFFECT_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {

/**
 * One tone decoded from an effect sequence.
 */
struct SoundEffectNote {
	uint16 frequency; ///< Tone frequency in hertz.
	uint16 ticks;     ///< Duration in game timer ticks, before conversion to milliseconds.
};

/**
 * Position in a built-in effect sequence. Copies resume at the same note.
 */
class SoundEffectCursor {
public:
	/**
	 * Decode one tone and advance. Return false at the terminator or for a silent effect.
	 */
	bool next(SoundEffectNote &note);

	/**
	 * Select an effect, using the walking option for effect zero. Negative IDs fail;
	 * disabled effects and IDs above nine leave the cursor silent.
	 */
	bool start(int16 effect, byte effectsEnabled, byte walkingEnabled);

private:
	const byte *_next = nullptr; ///< Next note or the 0xff terminator; null for silence.
};

/**
 * Keyboard and timing operations used during blocking effect playback.
 */
class SoundEffectServices {
public:
	/**
	 * Support cleanup through the blocking playback interface.
	 */
	virtual ~SoundEffectServices() {}

	/**
	 * Consume the pending key that interrupted an effect in combat.
	 */
	virtual void consumeKey() = 0;

	/**
	 * Return the panel mode used to decide whether to discard an interrupting key.
	 */
	virtual byte getDisplayMode() = 0;

	/**
	 * Test for an interrupting key without removing it from the input queue.
	 */
	virtual bool isKeyPending() = 0;

	/**
	 * Play the requested frequency in Hz according to the enable flag and wait for its duration in
	 * game ticks.
	 */
	virtual void playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) = 0;
};

/**
 * Play until the sequence ends or a key interrupts it. Only combat consumes that key. Negative
 * effect IDs fail; disabled effects are successful no-ops.
 */
bool playSoundEffect(int16 effect, byte effectsEnabled, byte walkingEnabled,
	SoundEffectServices &services);

} // namespace MM2
} // namespace MM

#endif
