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

#ifndef NGI_DSOUNDMIX_H
#define NGI_DSOUNDMIX_H

#include "audio/mixer.h"
#include "common/scummsys.h"

namespace NGI {

// DirectSound sets the gain of a buffer and the pan in hundredths of a decibel; the mixer takes
// a volume 0 .. 255 and a balance -127 .. 127

/** The volume of a buffer (0 is full, -10000 and lower silent) as the mixer volume */
inline byte dsoundMixerVolume(int volume) {
	if (volume <= -10000)
		return 0;

	if (volume >= 0)
		return Audio::Mixer::kMaxChannelVolume;

	return static_cast<byte>(Audio::Mixer::kMaxChannelVolume * pow(10.0, volume / 2000.0) + 0.5);
}

/** The pan of a buffer: the attenuation of the far side, as the mixer balance */
inline int8 dsoundMixerBalance(int pan) {
	if (pan == 0)
		return 0;

	const int amount = static_cast<int>(127.0 * (1.0 - pow(10.0, -ABS(pan) / 2000.0)) + 0.5);

	return pan < 0 ? -amount : amount;
}

} // End of namespace NGI

#endif
