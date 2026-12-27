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

#ifndef HOLLYWOOD_TNBT_AUDIO_H
#define HOLLYWOOD_TNBT_AUDIO_H

#include "common/array.h"
#include "common/file.h"
#include "common/hashmap.h"
#include "common/random.h"
#include "hollywood/sound.h"

namespace Hollywood {
namespace NextBigThing {

static const float kMusicVolume = 0.8f, kNoiseVolume = 0.4f, kStepVolume = 0.7f, kInterfaceVolume = 0.7f;
// Only the voices and the effects have all their volume.
static const float kQuiet = 0.7f;
static const uint kMusicFade = 2000;
// A piece that starts from any point.
static const uint32 kAnywhere = 0xffffffff;

// A sound that can come and go little by little.
class FadingSound : public SoundChannel {
public:
	explicit FadingSound(float loudness = kQuiet) : _loudness(loudness) {}
	// The volume goes from 0 to 1, the side from 0 on the left to 1 on the right.
	void set(float level, float side);
	void setLevel(float level) { set(level, _side); }
	void setSide(float side);
	void fade(float from, float to, uint duration);
	void fadeTo(float level, uint duration) { fade(_level, level, duration); }
	// It ends when nobody can hear it.
	void fadeOut(uint duration);
	bool isEnding() const { return _ends; }
	// It can play without anybody hearing it.
	bool isHeard() const { return isPlaying() && _target > 0; }
	void advance(uint elapsed);

private:
	void update();

	const float _loudness;
	float _level = 0, _target = 0, _speed = 0, _side = 0.5f;
	bool _ends = false;
};

class Effect : public FadingSound {
public:
	Effect() : FadingSound(1) {}
};

// A music can stop, and go on from there when the player is back.
class Music : public FadingSound {
public:
	// The times are in milliseconds.
	void setPiece(uint sample, uint32 start, uint32 position);
	uint sample() const { return _sample; }
	// Where it is, or where it has stopped.
	uint32 position() const { return isPlaying() && !isEnding() ? _start + elapsed() : _position; }
	void leave();
	// Whether it is time for another piece: there is some silence after each one.
	bool isOver(uint elapsed, Common::RandomSource &random);
	// The first piece can come after some silence too.
	void startWithSilence() { _heard = true; }

private:
	uint _sample = 0;
	uint32 _start = 0, _position = 0, _silence = 0;
	bool _heard = false;
};

class GameAudio {
public:
	// The narrator is not in the room, and his voice has no echo.
	enum Mode { kOnce, kLoop, kRobotVoice, kNarration, kMuffled, kStep, kRecorded };

	// In some places the voices and the steps have an echo. How long it takes to fade and to start, in seconds, and how much it
	// loses of the highest tones.
	struct Echo {
		float decay, delay, damping;
	};

	explicit GameAudio(Audio::Mixer *mixer) : _mixer(mixer) {}
	bool load() { return _lipSync.open("RESOURCE.004"); }
	// The voices of chapter 1 are in DATAA1.000, the ones for every chapter in DATAA0.000. The name of each one is the
	// id of its text.
	bool loadVoices(uint chapter);
	// A line has its position in the texts and its id.
	void playLine(uint position, uint32 id, Mode mode, float side = 0.5f);
	// It is louder when the player is far.
	void setEcho(const Echo *echo) { _echo = echo; }
	void setDistant(bool distant) { _distant = distant; }
	// While a line goes on the mouth changes every 40 milliseconds.
	enum { kMouthTime = 40 };
	byte mouth(uint32 elapsed) const;
	uint32 lineDuration() const { return _lineDuration; }
	// A voice can fade away, from 1 to 0.
	void setSpeechVolume(float volume) { _speech[_channel].setVolume(volume * 255); }
	// At the end of a line its echo goes on.
	void stopSpeech(bool finished);
	// Somebody else says a line at the same time.
	void playOtherLine(uint32 id, Mode mode);
	// Only the voice of a line, somewhere in the background.
	uint32 playVoice(uint32 id, SoundChannel &channel, Mode mode, float side = 0.5f);
	// The volume goes from 0 to 1, the side from 0 on the left to 1 on the right. Return the duration.
	uint32 play(const Common::Path &archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, float volume = 1,
		float side = 0.5f, Mode mode = kOnce, uint start = 0);

private:
	struct Entry {
		uint32 offset, size;
		byte type;
		Common::String name;
	};
	struct Voice {
		uint chapter, index;
	};
	static bool readEntry(Common::File &file, Entry &entry);

	Audio::Mixer *_mixer;
	Common::File _lipSync;
	Common::Array<byte> _mouth;
	Common::HashMap<uint32, Voice> _voices;
	// While the echo of a line goes on, the next one is on the other channel.
	SoundChannel _speech[2], _otherSpeech;
	uint _channel = 0;
	const Echo *_echo = nullptr;
	bool _distant = false;
	uint32 _lineDuration = 0;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
