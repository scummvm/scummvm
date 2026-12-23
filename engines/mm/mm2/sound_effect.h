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

struct SoundEffectNote {
	uint16 frequency;
	uint16 ticks;
};

class SoundEffectCursor {
public:
	bool next(SoundEffectNote &note);

	bool start(int16 effect, byte effectsEnabled, byte walkingEnabled);

private:
	const byte *_next = nullptr;
};

class SoundEffectServices {
public:
	virtual ~SoundEffectServices() {}

	virtual void consumeKey() = 0;

	virtual byte getDisplayMode() = 0;

	virtual bool isKeyPending() = 0;

	virtual void playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) = 0;
};

bool playSoundEffect(int16 effect, byte effectsEnabled, byte walkingEnabled,
	SoundEffectServices &services);

} // namespace MM2
} // namespace MM

#endif
