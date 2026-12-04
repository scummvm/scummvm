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
#include "gk3/Engine/Audio/AudioManager.h"

#include "common/algorithm.h"

#include "audio/audiostream.h"
#include "audio/decoders/wave.h"
#include "audio/mixer.h"
#include "common/config-manager.h"
#include "common/memstream.h"
#include "common/system.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Config.h"

namespace GK3 {

AudioManager *gAudioManager = nullptr;

namespace {
// ScummVM's volume range for config values and mixer sound types.
constexpr int kConfMaxVolume = ::Audio::Mixer::kMaxMixerVolume;

// ConfMan keys. VO/music/SFX volumes use ScummVM's standard keys. Ambient audio shares the SFX volume.
// The master volume has no ScummVM equivalent, so it's a GK3-specific key.
const char *const kMasterVolumeKey = "gk3_master_volume";
const char *const kMuteKey = "mute";

const char *GetVolumeKey(AudioType audioType) {
	switch (audioType) {
	case AudioType::VO:
		return "speech_volume";
	case AudioType::Music:
		return "music_volume";
	default:
		return "sfx_volume";
	}
}

const char *GetMuteKey(AudioType audioType) {
	switch (audioType) {
	case AudioType::VO:
		return "speech_mute";
	case AudioType::Music:
		return "music_mute";
	case AudioType::Ambient:
		return "gk3_ambient_mute";
	default:
		return "sfx_mute";
	}
}

float ConfToFloat(int value) {
	return CLIP(static_cast<float>(value) / kConfMaxVolume, 0.0f, 1.0f);
}

int FloatToConf(float value) {
	return static_cast<int>(CLIP(value, 0.0f, 1.0f) * kConfMaxVolume + 0.5f);
}

::Audio::Mixer::SoundType GetMixerType(AudioType audioType) {
	switch (audioType) {
	case AudioType::VO:
		return ::Audio::Mixer::kSpeechSoundType;
	case AudioType::Music:
		return ::Audio::Mixer::kMusicSoundType;
	default:
		return ::Audio::Mixer::kSFXSoundType;
	}
}
} // namespace

bool AudioManager::Initialize() {
	// The mixer is owned by ScummVM's OSystem.
	mMixer = g_system->getMixer();
	if (mMixer == nullptr) {
		LOG_ERROR("ScummVM mixer is not available.");
		return false;
	}

	// ScummVM registers defaults for its standard keys; the GK3-specific ones are registered here.
	ConfMan.registerDefault(kMasterVolumeKey, kConfMaxVolume);
	ConfMan.registerDefault(GetMuteKey(AudioType::Ambient), false);

	// Apply volumes/mutes from ScummVM config.
	SyncSoundSettings();

	// Grab defaults from GAME.CFG.
	Config *gameConfig = gAssetManager->LoadAsset<Config>("GAME.CFG");
	if (gameConfig != nullptr) {
		mDefault3DMinDist = gameConfig->GetFloat("Sound", "Default Sound Min Distance", mDefault3DMinDist);
		mDefault3DMaxDist = gameConfig->GetFloat("Sound", "Default Sound Max Distance", mDefault3DMaxDist);
	}

	// We initialized audio successfully!
	return true;
}

void AudioManager::Shutdown() {
	StopAll();
	mFaders.clear();
	mMixer = nullptr;
}

void AudioManager::Pause() {
	// Pausing the mixer stops all playing sounds from advancing.
	if (mMixer != nullptr) {
		mMixer->pauseAll(true);
	}
}

void AudioManager::Resume() {
	if (mMixer != nullptr) {
		mMixer->pauseAll(false);
	}
}

void AudioManager::Update(float deltaTime) {
	if (mMixer == nullptr) {
		return;
	}

	// Update faders.
	for (size_t i = 0; i < mFaders.size(); ++i) {
		if (mFaders[i].Update(deltaTime)) {
			SWAP(mFaders[i], mFaders[mFaders.size() - 1]);
			mFaders.pop_back();
			--i;
		}
	}

	// See if any playing sounds are no longer playing.
	for (int i = static_cast<int>(mPlayingSounds.size()) - 1; i >= 0; --i) {
		// A finish callback may have stopped or removed other sounds.
		if (i >= static_cast<int>(mPlayingSounds.size())) {
			continue;
		}

		if (!mPlayingSounds[i].IsPlaying()) {
			// Put dead sound on back of playing sounds vector.
			SWAP(mPlayingSounds[i], mPlayingSounds.back());

			// Save callback locally.
			auto callback = mPlayingSounds.back().mState->finishCallback;

			// Remove from vector.
			mPlayingSounds.pop_back();

			// Execute callback if set.
			if (callback != nullptr) {
				callback();
			}
		}
	}

	// 3D sounds change volume/balance as the listener or sound moves.
	for (PlayingSoundHandle &sound : mPlayingSounds) {
		if (sound.mState->is3d) {
			RefreshSound(*sound.mState);
		}
	}
}

void AudioManager::UpdateListener(const Math::Vector3d &position, const Math::Vector3d &velocity, const Math::Vector3d &forward, const Math::Vector3d &up) {
	mListenerPosition = position;
	mListenerForward = forward;
	mListenerUp = up;
}

PlayingSoundHandle AudioManager::PlaySFX(Audio *audio, Function<void()> finishCallback) {
	PlayAudioParams params;
	params.audio = audio;
	params.audioType = AudioType::SFX;
	params.finishCallback = finishCallback;
	return Play(params);
}

PlayingSoundHandle AudioManager::Play(const PlayAudioParams &params) {
	// We need a valid audio asset and mixer, for one.
	if (params.audio == nullptr || mMixer == nullptr) {
		return PlayingSoundHandle();
	}
	if (params.audio->GetDataBuffer() == nullptr || params.audio->GetDataBufferLength() == 0) {
		return PlayingSoundHandle();
	}

	// The stream shares the WAV data with the asset, so it stays valid even if the asset is unloaded while playing.
	// Decode the WAV data (PCM, ADPCM, etc).
	::Audio::SeekableAudioStream *wavStream = ::Audio::makeWAVStream(new Common::MemoryReadStream(params.audio->GetDataBuffer(), params.audio->GetDataBufferLength()), DisposeAfterUse::YES);
	if (wavStream == nullptr) {
		LOG_WARNING("Failed to decode WAV data for audio %s.", params.audio->GetName().c_str());
		return PlayingSoundHandle();
	}

	// loopCount: -1 = loop forever, 0 = no loop, N = loop N more times after the first play.
	// ScummVM's looping stream takes the total number of plays, where 0 means forever.
	::Audio::AudioStream *stream = wavStream;
	if (params.loopCount != 0) {
		stream = ::Audio::makeLoopingAudioStream(wavStream, params.loopCount < 0 ? 0 : static_cast<uint>(params.loopCount) + 1);
	}

	// Set up the sound state.
	auto state = Common::SharedPtr<PlayingSoundState>(new PlayingSoundState());
	state->audio = params.audio;
	state->audioType = params.audioType;
	state->startFrame = GEngine::Instance()->GetFrameNumber();
	state->finishCallback = params.finishCallback;
	state->volume = CLIP(params.volume, 0.0f, 1.0f);

	// Fade in starts from silence; a fader ramps the gain up.
	bool fadeIn = !MathUtil::IsZero(params.fadeInTime);
	state->fadeGain = fadeIn ? 0.0f : 1.0f;

	// If 3D, set positional and distance parameters.
	if (params.is3d) {
		// Sometimes, callers may pass negative values to mean "use default" for min/max dists.
		float minDist = params.minDist;
		float maxDist = params.maxDist;

		if (minDist < 0.0f) {
			minDist = mDefault3DMinDist;
		}
		if (maxDist < 0.0f) {
			maxDist = mDefault3DMaxDist;
		}

		// Make sure min/max dist are in valid ranges.
		if (maxDist < minDist) {
			maxDist = minDist;
		}

		state->is3d = true;
		state->position = params.position;
		state->minDist = minDist;
		state->maxDist = maxDist;
	}

	// Start playing with the correct volume/balance from the very first sample.
	int volume = 0;
	int balance = 0;
	ComputeMix(*state, volume, balance);
	state->lastVolume = volume;
	state->lastBalance = balance;

	mMixer->playStream(GetMixerType(params.audioType), &state->mixerHandle, stream, -1,
					   static_cast<byte>(volume), static_cast<int8>(balance), DisposeAfterUse::YES);

	// Add to playing sounds.
	PlayingSoundHandle handle(state);
	mPlayingSounds.push_back(handle);

	// Handle fade-in time if specified.
	if (fadeIn) {
		// Create a fader, which will tick each frame and adjust volume as needed.
		mFaders.emplace_back(handle);
		mFaders.back().SetFade(params.fadeInTime, 1.0f, 0.0f);
	}

	// Return handle to caller.
	return handle;
}

void AudioManager::Stop(Audio *audio) {
	if (audio == nullptr) {
		return;
	}
	for (auto &sound : mPlayingSounds) {
		if (sound.mState->audio == audio) {
			// After stopping, sound is removed from playing sounds during next update loop.
			Stop(sound);
		}
	}
}

void AudioManager::Stop(PlayingSoundHandle &soundHandle, float fadeOutTime) {
	// Need a valid, active sound to stop the thing.
	PlayingSoundState *state = soundHandle.mState.get();
	if (state == nullptr || state->stopped || mMixer == nullptr) {
		return;
	}

	// If no fade out is specified, just stop it right away - easy.
	if (MathUtil::IsZero(fadeOutTime)) {
		mMixer->stopHandle(state->mixerHandle);
		state->stopped = true;
		return;
	}

	// We have to fade out before stopping it - employ a fader for this.
	// Any fade already running on this sound is replaced.
	for (size_t i = 0; i < mFaders.size(); ++i) {
		if (mFaders[i].sound.mState == soundHandle.mState) {
			mFaders.erase(mFaders.begin() + i);
			--i;
		}
	}
	mFaders.emplace_back(soundHandle);
	mFaders.back().SetFade(fadeOutTime, 0.0f);
}

void AudioManager::StopAll() {
	// Stop() with no fade never touches the playing sounds vector.
	for (auto &sound : mPlayingSounds) {
		sound.Stop();
	}
	mPlayingSounds.clear();
}

void AudioManager::StopOnOrAfterFrame(uint32_t frame) {
	for (auto &sound : mPlayingSounds) {
		// Only interested in sounds that started on or after the given frame.
		if (sound.mState->startFrame < frame) {
			continue;
		}

		// We'll ignore music and ambient sounds for now.
		// Since this function is primarily meant for stopping sounds during an action skip...
		if (sound.mState->audioType == AudioType::Music || sound.mState->audioType == AudioType::Ambient) {
			continue;
		}

		// Stop this sound.
		sound.Stop();
	}
}

void AudioManager::ReleaseAudioData(Audio *audio) {
	// Playing sounds share ownership of the audio data, so they can keep playing.
	// They just must not refer to the Audio asset anymore.
	for (auto &sound : mPlayingSounds) {
		if (sound.mState->audio == audio) {
			sound.mState->audio = nullptr;
		}
	}
}

void AudioManager::SetMasterVolume(float volume) {
	ConfMan.setInt(kMasterVolumeKey, FloatToConf(volume));
	SyncSoundSettings();
}

float AudioManager::GetMasterVolume() const {
	return ConfToFloat(ConfMan.getInt(kMasterVolumeKey));
}

void AudioManager::SetVolume(AudioType audioType, float volume) {
	// The volume passed in is the user's preference between 0% and 100% volume for this audio type.
	// ScummVM config is the source of truth, so save it there.
	ConfMan.setInt(GetVolumeKey(audioType), FloatToConf(volume));
	SyncSoundSettings();
}

float AudioManager::GetVolume(AudioType audioType) const {
	return ConfToFloat(ConfMan.getInt(GetVolumeKey(audioType)));
}

void AudioManager::SetMuted(bool mute) {
	ConfMan.setBool(kMuteKey, mute);
	SyncSoundSettings();
}

bool AudioManager::GetMuted() {
	return ConfMan.getBool(kMuteKey);
}

void AudioManager::SetMuted(AudioType audioType, bool mute) {
	ConfMan.setBool(GetMuteKey(audioType), mute);
	SyncSoundSettings();
}

bool AudioManager::GetMuted(AudioType audioType) {
	return ConfMan.getBool(GetMuteKey(audioType));
}

void AudioManager::SyncSoundSettings() {
	if (mMixer == nullptr) {
		return;
	}

	// Global volumes and mute apply to the mixer's sound types.
	ApplyMixerVolumes();

	for (AudioType type : {AudioType::SFX, AudioType::VO, AudioType::Ambient, AudioType::Music}) {
		mTypeMuted[static_cast<int>(type)] = GetMuted(type);
	}

	// Per-audio-type mutes apply to individual channels (since ambient and SFX share a mixer type).
	for (PlayingSoundHandle &sound : mPlayingSounds) {
		RefreshSound(*sound.mState);
	}
}

void AudioManager::ApplyMixerVolumes() {
	bool mute = GetMuted();
	float master = GetMasterVolume();

	// Ambient audio plays as SFX, so it's covered by the SFX type.
	for (AudioType type : {AudioType::SFX, AudioType::VO, AudioType::Music}) {
		int volume = mute ? 0 : static_cast<int>(GetVolume(type) * master * kConfMaxVolume + 0.5f);
		mMixer->setVolumeForSoundType(GetMixerType(type), MIN(volume, kConfMaxVolume));
	}
}

void AudioManager::SaveAudioState(bool sfx, bool vo, bool ambient, AudioSaveState &saveState) {
	// Empty any existing stuff in the save state.
	saveState.playingSounds.clear();

	// If don't want to save anything, we can early out.
	if (!sfx && !vo && !ambient) {
		return;
	}

	// Iterate playing sounds to save each piece of audio (maybe).
	for (int i = static_cast<int>(mPlayingSounds.size()) - 1; i >= 0; --i) {
		AudioType type = mPlayingSounds[i].mState->audioType;

		// Ignore audio that shouldn't be included in the save state.
		if (!sfx && type == AudioType::SFX) {
			continue;
		}
		if (!vo && type == AudioType::VO) {
			continue;
		}
		if (!ambient && (type == AudioType::Ambient || type == AudioType::Music)) {
			continue;
		}

		// Pause sound.
		mPlayingSounds[i].Pause();

		// Put it in the save state list.
		saveState.playingSounds.push_back(mPlayingSounds[i]);

		// Pop sound out of playing sounds list.
		SWAP(mPlayingSounds[i], mPlayingSounds.back());
		mPlayingSounds.pop_back();
	}
}

void AudioManager::RestoreAudioState(AudioSaveState &audioSaveState) {
	// Resume playback of state sounds.
	for (auto &sound : audioSaveState.playingSounds) {
		sound.Resume();
		RefreshSound(*sound.mState);
	}

	// Add back to playing sounds.
	// We'll say that restoring audio state *does not* clear other playing audio, so just append to existing playing sounds.
	mPlayingSounds.push_back(audioSaveState.playingSounds);
}

void AudioManager::ComputeMix(const PlayingSoundState &sound, int &outVolume, int &outBalance) const {
	float gain = sound.volume * sound.fadeGain * GetVolumeMultiplierForAudioType(sound.audioType);
	if (mTypeMuted[static_cast<int>(sound.audioType)]) {
		gain = 0.0f;
	}
	outBalance = 0;

	// Emulate FMOD's 3D behavior: linear-squared rolloff between min/max distance (silent past max),
	// and stereo pan based on where the sound is relative to the listener's right side.
	if (sound.is3d) {
		Math::Vector3d toSound = sound.position - mListenerPosition;
		float distance = toSound.getMagnitude();

		float attenuation = 1.0f;
		if (distance >= sound.maxDist) {
			attenuation = 0.0f;
		} else if (distance > sound.minDist) {
			float t = (distance - sound.minDist) / (sound.maxDist - sound.minDist);
			attenuation = (1.0f - t) * (1.0f - t);
		}
		gain *= attenuation;

		// FMOD's default coordinate system is left-handed: right = up x forward.
		if (distance > 0.001f) {
			Math::Vector3d right = MathUtil::Normalized(Math::Vector3d::crossProduct(mListenerUp, mListenerForward));
			float pan = CLIP(Math::Vector3d::dotProduct(toSound / distance, right), -1.0f, 1.0f);
			outBalance = static_cast<int>(pan * 127.0f + (pan < 0.0f ? -0.5f : 0.5f));
		}
	}

	outVolume = static_cast<int>(CLIP(gain, 0.0f, 1.0f) * ::Audio::Mixer::kMaxChannelVolume + 0.5f);
}

void AudioManager::RefreshSound(PlayingSoundState &sound) {
	if (mMixer == nullptr || sound.stopped) {
		return;
	}

	int volume = 0;
	int balance = 0;
	ComputeMix(sound, volume, balance);

	if (volume != sound.lastVolume) {
		sound.lastVolume = volume;
		mMixer->setChannelVolume(sound.mixerHandle, static_cast<byte>(volume));
	}
	if (balance != sound.lastBalance) {
		sound.lastBalance = balance;
		mMixer->setChannelBalance(sound.mixerHandle, static_cast<int8>(balance));
	}
}

float AudioManager::GetVolumeMultiplierForAudioType(AudioType audioType) const {
	// Get volume multiplier for audio type.
	switch (audioType) {
	case AudioType::SFX:
		return kSFXVolumeMultiplier;
	case AudioType::VO:
		return kVOVolumeMultiplier;
	case AudioType::Ambient:
		return kAmbientVolumeMultiplier;
	case AudioType::Music:
		return kMusicVolumeMultiplier;
	default:
		return 1.0f;
	}
}

} // namespace GK3
