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

#include "common/array.h"
#include "common/file.h"
#include "common/random.h"
#include "common/ustr.h"
#include "hollywood/sound.h"

namespace Hollywood {

Common::U32String decodeRunawayText(byte *record, uint size, byte key, Common::CodePage codePage = Common::kWindows1252);

namespace Runaway2 {

struct Room;

class RunawayAudio {
public:
	RunawayAudio(Audio::Mixer *mixer, Common::RandomSource &random, Common::CodePage codePage = Common::kWindows1252) :
		_mixer(mixer), _random(random), _codePage(codePage) {}
	bool load(uint lipRecordSize = 7);
	void setRoom(uint chapter, const Room &room, uint entry, bool restore);
	void setListenerPosition(Common::Point listener);
	void update(uint elapsed);
	int findLine(uint32 id) const;
	uint32 lineId(uint index) const { return index < _ids.size() ? _ids[index] : 0; }
	bool readLine(uint index, Common::U32String &subtitle);
	void playBackgroundSpeech(uint index);
	bool backgroundSpeaking() const { return _backgroundSpeech.channel.isPlaying(); }
	void stopBackgroundSpeech() { _backgroundSpeech.channel.stop(); }
	bool playLine(uint index, Common::U32String &subtitle);
	void loadBackgroundLipSync(uint index) { loadLipSync(index, _backgroundMouth); }
	byte mouth(uint32 elapsed, bool background = false, byte maxFrame = 8) const;
	byte faceFrame(uint32 elapsed, bool eyes) const;
	uint32 lineDuration() const { return _lineDuration; }
	void stopRoomSound();
	bool speaking() const { return _speech.channel.isPlaying(); }
	void setSpeechVolume(byte volume) { _speech.channel.setVolume(volume); }
	void stopSpeech() { _speech.channel.stop(); }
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
	void playInventorySound(uint index) { playMenuSample(index, Audio::Mixer::kSFXSoundType, _interface, 160); }
	void playInventoryEffect(uint index, byte volume);
	uint32 playMenuSample(uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop = false);
	void roomSound();
	void updateRadio(uint frame);
	void playHouseSound(int x);
	void stopEffects();

	uint32 play(const char *archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop = false, uint startMs = 0,
		const Common::Point *position = nullptr);

private:
	struct Effect {
		SoundChannel channel;
		int x, y, z;
		byte volume = 0;
		uint sample = 0;
		Common::Point project(Common::Point listener, byte &level) const;
		void update(Common::Point listener);
	};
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
	uint32 playSpeech(uint index);
	void randomEffect();
	void ambience(uint channel, int sample, byte volume, uint startMs = 0);
	void loadLipSync(uint index, Common::Array<byte> &mouth, Common::Array<byte> *eyes = nullptr);
	void selectMusic(int first, uint count, bool loop, uint fade, uint start = 0);
	void startMusic(int track, byte volume, bool loop, uint start);
	void updateMusic(uint elapsed);

	Audio::Mixer *_mixer;
	Common::RandomSource &_random;
	const Common::CodePage _codePage;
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
	uint32 _lineDuration = 0;
	Common::File _text, _lipSync;
	uint _lipRecordSize = 7;
	Common::Array<uint32> _ids;
	Common::Array<byte> _mouth, _eyes, _backgroundMouth;
	Effect _speech, _backgroundSpeech;
	SoundChannel _interface;
};

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
