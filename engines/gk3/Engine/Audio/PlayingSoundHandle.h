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

// A handle representing a playing sound. Returned by AudioManager.
//
// After sound stops/finishes, the handle is no longer valid. But it can still be passed around, used, and stored just fine.
// Calling functions on an invalid handle will have no effect.
//
#ifndef GK3_ENGINE_AUDIO_PLAYINGSOUNDHANDLE_H
#define GK3_ENGINE_AUDIO_PLAYINGSOUNDHANDLE_H

#include "gk3/Engine/Util/Function.h"
#include "common/ptr.h"

#include "audio/mixer.h"
#include "math/vector3d.h"

namespace GK3 {

class Audio;
enum class AudioType;

// State of a single sound playing on the ScummVM mixer.
// Shared between all copies of a PlayingSoundHandle, so that every copy sees the same sound.
struct PlayingSoundState {
	// The mixer channel playing this sound.
	::Audio::SoundHandle mixerHandle;

	// The Audio asset being played (null if the asset was unloaded while playing).
	GK3::Audio *audio = nullptr;
	AudioType audioType;

	// Set once the sound is explicitly stopped.
	bool stopped = false;

	// Caller-specified volume (0-1), and the gain contributed by a fade in/out (0-1).
	float volume = 1.0f;
	float fadeGain = 1.0f;

	// 3D positional attributes.
	bool is3d = false;
	Math::Vector3d position;
	float minDist = 0.0f;
	float maxDist = 0.0f;

	// Last values sent to the mixer, to avoid redundant calls.
	int lastVolume = -1;
	int lastBalance = 1000;

	// Callback to execute when sound finishes playing (either naturally or via stop).
	Function<void()> finishCallback = nullptr;

	// The frame this sound started on.
	uint32_t startFrame = 0;
};

class PlayingSoundHandle {
public:
	PlayingSoundHandle() = default;

	void Stop(float fadeOutTime = 0.0f);
	void Pause();
	void Resume();
	bool IsPlaying() const;

	void SetVolume(float volume);
	void SetPosition(const Math::Vector3d &position);

	// Elapsed playback time in milliseconds (0 if not playing).
	uint32_t GetPlaybackPositionMs() const;

private:
	friend class AudioManager; // Allow audio manager to access internals.
	friend struct Fader;

	explicit PlayingSoundHandle(Common::SharedPtr<PlayingSoundState> state) : mState(Common::move(state)) {}

	Common::SharedPtr<PlayingSoundState> mState;
};

} // namespace GK3

#endif
