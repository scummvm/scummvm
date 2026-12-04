/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Helpers for fading in/out audio.
//
#ifndef GK3_ENGINE_AUDIO_FADER_H
#define GK3_ENGINE_AUDIO_FADER_H

#include "gk3/Engine/Audio/PlayingSoundHandle.h"

namespace GK3 {

// Handles fading in/out the volume of a single playing sound.
// The fade is applied as a gain multiplier on top of the sound's own volume.
struct Fader {
	float fadeDuration = 0.0f;
	float fadeTimer = 0.0f;
	float fadeTo = 0.0f;
	float fadeFrom = 0.0f;
	PlayingSoundHandle sound;

	Fader() = default;
	Fader(const PlayingSoundHandle &handle) : sound(handle) {}

	// Returns true when the fade is finished (or the sound is gone).
	bool Update(float deltaTime);
	void SetFade(float fadeTime, float targetVolume, float startVolume = -1.0f);
};

} // namespace GK3

#endif
