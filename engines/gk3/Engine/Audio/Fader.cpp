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

#include "gk3/Engine/Math/Interpolate.h"
#include "gk3/Engine/Audio/Fader.h"

#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/Math/MathUtil.h"

namespace GK3 {

bool Fader::Update(float deltaTime) {
	// If the sound is gone, there's nothing left to fade.
	if (!sound.IsPlaying()) {
		return true;
	}

	if (fadeTimer < fadeDuration) {
		fadeTimer += deltaTime;

		// Set gain based on lerp.
		float t = CLIP(fadeTimer / fadeDuration, 0.0f, 1.0f);
		float gain = Interpolate::Linear(fadeFrom, fadeTo, t);
		sound.mState->fadeGain = gain;
		gAudioManager->RefreshSound(*sound.mState);

		// After fading out completely, stop the sound.
		if (fadeTo <= 0.0f && gain <= 0.0f) {
			sound.Stop();
		}
	}
	return fadeTimer >= fadeDuration;
}

void Fader::SetFade(float fadeTime, float targetVolume, float startVolume) {
	// Set duration and reset timer.
	fadeDuration = fadeTime;
	fadeTimer = 0.0f;

	// Save target volume.
	fadeTo = CLIP(targetVolume, 0.0f, 1.0f);

	// If start volume is specified, use that value for "fade from".
	// If not specified, the current fade gain is used.
	if (startVolume >= 0.0f) {
		fadeFrom = CLIP(startVolume, 0.0f, 1.0f);
	} else if (sound.mState != nullptr) {
		fadeFrom = sound.mState->fadeGain;
	} else {
		fadeFrom = 0.0f;
	}
}

} // namespace GK3
