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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_AUDIO_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_AUDIO_H

#include "common/random.h"
#include "hollywood/runaway/audio.h"

namespace Hollywood {
namespace Runaway2 {

struct Room;

class RunawayAudio : public RunawaySoundBank {
public:
	RunawayAudio(Audio::Mixer *mixer, Common::RandomSource &random, Common::CodePage codePage = Common::kWindows1252) :
		RunawaySoundBank(mixer, random, codePage) {}
	bool readLine(uint index, Common::U32String &subtitle) override;
	void setRoom(uint chapter, const Room &room, uint entry, bool restore);
	void setListenerPosition(Common::Point listener);
	void update(uint elapsed);
	void playBackgroundSpeech(uint index);
	bool backgroundSpeaking() const { return _backgroundSpeech.channel.isPlaying(); }
	void stopBackgroundSpeech() { _backgroundSpeech.channel.stop(); }
	void stopRoomSound();
	void playMusic(uint index, bool loop = false);
	void crossfadeMusic(uint index, uint fadeOut, uint fadeIn);
	void updateChapterOneMovie(uint movie, uint frame);
	uint32 playEffect(uint index);
	uint32 playAt(uint sample, int x, int y, int z, byte volume);
	void updateTraffic(uint index, uint frame);
	void updateRepairs(bool tools, bool interrupted);
	uint32 surfPosition() const;
	void playHumming(uint sample);
	bool humming() const { return _humming.channel.isPlaying(); }
	uint32 hummingPosition() const { return _humming.channel.elapsed(); }
	void fadeHumming(uint duration);
	void playAmbientLine(uint32 id, int x, int y, int z);
	void playFootstep(byte surface, int x) { playFootstep(surface, x, _listener.y); }
	void playFootstep(byte surface, int x, int y);
	void playFootstepSample(uint index, int x, int y);
	void playInventoryEffect(uint index, byte volume);
	void roomSound();
	void updateRadio(uint frame);
	void playHouseSound(int x);
	void stopEffects();

private:
	struct Ambience {
		SoundChannel channel;
		int sample = -1;
		uint32 start = 0, duration = 0;
	};
	struct Music {
		SoundChannel channel;
		int first = -1, track = -1;
		uint count = 0, delay = 0;
		byte volume = 0;
		void suspend();
	};
	uint32 playAt(Effect &effect, const char *archive, uint sample, int x, int y, int z, byte volume,
		Audio::Mixer::SoundType type = Audio::Mixer::kSFXSoundType);
	uint32 playSpeech(uint index) override;
	void randomEffect();
	void ambience(uint channel, int sample, byte volume, uint startMs = 0);
	void selectMusic(int first, uint count, bool loop, uint fade, uint start = 0);
	void startMusic(int track, byte volume, bool loop, uint start);
	void updateMusic(uint elapsed);

	const Room *_room = nullptr;
	uint _entry = 0;
	uint _chapter = 1;
	Common::Point _listener;
	Effect _effects[10], _footsteps[14 * 4];
	Effect _traffic[2];
	Effect _humming;
	uint _hummingFade = 0, _hummingFadeDuration = 0;
	uint _repairDelay = 0;
	int _lastStep = -1;
	uint _ambientTick = 0;
	Ambience _ambience[3];
	Music _music[2];
	uint _musicChannel = 0, _fadeTime = 0, _fadeDuration = 0, _fadeInDuration = 0;
	Effect _backgroundSpeech;
};

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
