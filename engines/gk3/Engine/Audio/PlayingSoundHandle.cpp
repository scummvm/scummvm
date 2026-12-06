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

#include "math/vector3d.h"
#include "gk3/Engine/Audio/PlayingSoundHandle.h"

#include "common/system.h"

#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/Math/MathUtil.h"

namespace GK3 {

void PlayingSoundHandle::Stop(float fadeOutTime) {
	gAudioManager->Stop(*this, fadeOutTime);
}

void PlayingSoundHandle::Pause() {
	if (mState != nullptr && !mState->stopped) {
		g_system->getMixer()->pauseHandle(mState->mixerHandle, true);
	}
}

void PlayingSoundHandle::Resume() {
	if (mState != nullptr && !mState->stopped) {
		g_system->getMixer()->pauseHandle(mState->mixerHandle, false);
	}
}

bool PlayingSoundHandle::IsPlaying() const {
	// No state means not playing.
	if (mState == nullptr || mState->stopped) {
		return false;
	}

	// The mixer drops the channel when the stream runs out, so an inactive handle means the sound has finished.
	return g_system->getMixer()->isSoundHandleActive(mState->mixerHandle);
}

void PlayingSoundHandle::SetVolume(float volume) {
	// If the sound isn't playing, this has no effect.
	if (mState != nullptr && !mState->stopped) {
		mState->volume = CLIP(volume, 0.0f, 1.0f);
		gAudioManager->RefreshSound(*mState);
	}
}

void PlayingSoundHandle::SetPosition(const Math::Vector3d &position) {
	if (mState != nullptr && !mState->stopped) {
		mState->position = position;
		gAudioManager->RefreshSound(*mState);
	}
}

uint32_t PlayingSoundHandle::GetPlaybackPositionMs() const {
	if (!IsPlaying()) {
		return 0;
	}
	return g_system->getMixer()->getSoundElapsedTime(mState->mixerHandle);
}

} // namespace GK3
