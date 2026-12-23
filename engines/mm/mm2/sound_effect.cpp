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

#include "mm/mm2/sound_effect.h"

namespace MM {
namespace MM2 {

static const byte kEffect0[] = { 40, 7, 255 };
static const byte kEffect1[] = { 46, 6, 255 };
static const byte kEffect2[] = { 60, 3, 60, 4, 67, 3, 60, 4, 67, 2, 255 };
static const byte kEffect3[] = {
	57, 2, 62, 11, 64, 4, 66, 10, 66, 3, 67, 3,
	67, 3, 66, 3, 62, 3, 64, 1, 255
};
static const byte kEffect4[] = {
	55, 2, 60, 11, 60, 4, 60, 2, 62, 3, 64, 3,
	65, 3, 64, 3, 62, 3, 60, 3, 62, 1, 255
};
static const byte kEffect5[] = {
	62, 3, 64, 3, 65, 3, 67, 3, 69, 3, 67, 3,
	65, 3, 64, 3, 62, 3, 65, 3, 64, 3, 60, 3,
	62, 1, 255
};
static const byte kEffect6[] = { 60, 2, 59, 3, 60, 3, 59, 3, 56, 3, 57, 1, 255 };
static const byte kEffect7[] = {
	65, 10, 64, 3, 63, 3, 62, 3, 63, 10, 62, 3,
	60, 3, 62, 3, 58, 10, 255
};
static const byte kEffect8[] = { 58, 3, 65, 3, 62, 2, 60, 3, 62, 3, 58, 2, 255 };
static const byte kEffect9[] = { 71, 7, 72, 5, 255 };

static const byte *const kEffects[] = {
	kEffect0, kEffect1, kEffect2, kEffect3, kEffect4,
	kEffect5, kEffect6, kEffect7, kEffect8, kEffect9
};
static const uint16 kFrequencies[] = {
	65, 69, 73, 77, 82, 83, 92, 98, 104, 110, 117, 123,
	131, 138, 146, 155, 165, 175, 185, 196, 208, 220, 233, 247,
	262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494,
	523, 554, 587, 622, 659, 698, 739, 783, 830, 880, 932, 988
};

static const uint16 kDurations[] = {
	2000, 1000, 500, 250, 125, 62, 31, 15,
	2000, 1500, 750, 375, 186, 93, 45, 21
};

bool SoundEffectCursor::next(SoundEffectNote &note) {
	if (!_next || *_next == 255)
		return false;
	const byte frequencyIndex = *_next++;
	const byte durationIndex = *_next++;
	note.frequency = kFrequencies[frequencyIndex - 40];
	note.ticks = kDurations[durationIndex];
	return true;
}

bool SoundEffectCursor::start(int16 effect, byte effectsEnabled, byte walkingEnabled) {
	_next = nullptr;
	if (effect < 0)
		return false;
	if (effect >= 10)
		return true;
	if (effect == 0 ? walkingEnabled : effectsEnabled)
		_next = kEffects[effect];
	return true;
}

bool playSoundEffect(int16 effect, byte effectsEnabled, byte walkingEnabled,
		SoundEffectServices &services) {
	SoundEffectCursor cursor;
	if (!cursor.start(effect, effectsEnabled, walkingEnabled))
		return false;
	const byte enabled = effect == 0 ? walkingEnabled : effectsEnabled;
	SoundEffectNote note;
	while (cursor.next(note)) {
		services.playToneAndWait(note.frequency, note.ticks, enabled);
		if (services.isKeyPending()) {
			if (services.getDisplayMode() == 2)
				services.consumeKey();
			break;
		}
	}
	return true;
}

} // namespace MM2
} // namespace MM
