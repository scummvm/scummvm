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

#ifndef DIRECTOR_FLASH_SOUND_H
#define DIRECTOR_FLASH_SOUND_H

#include "common/array.h"

namespace Audio {
class AudioStream;
}

namespace Common {
class SWFReader;
}

namespace Director {

class DirectorSound;
class Window;

namespace Flash {

struct Clip;
struct Timeline;

struct Sound {
	enum Compression {
		kNative,
		kADPCM,
		kMP3,
		kLittleEndian,
		kUnsupported	// The first one of these
	};

	int getCompression() const { return format >> 4; }
	int getRate() const { return 44100 >> (3 - (format >> 2 & 3)); }
	int getChannels() const { return (format & 1) + 1; }
	const Common::Array<int16> &getSamples() const;	// All at once, unpacked when it is needed

	byte format = kUnsupported << 4;	// Also has the rate, the size of the samples and if it is stereo
	uint32 count = 0;		// Samples of one channel. For a stream: of a frame
	int delay = 0;			// MP3 only: which come before the first one
	Common::Array<byte> data;

private:
	mutable Common::Array<int16> _samples;
};

// How a frame or a button starts one. Times count 44100 per second
struct SoundStart {
	enum Flags {
		kHasStart = 1 << 0,
		kHasEnd = 1 << 1,
		kHasLoops = 1 << 2,
		kHasLevels = 1 << 3,
		kIsSingle = 1 << 4,	// Not if it plays already
		kIsStop = 1 << 5
	};
	struct Level {
		uint32 time;
		uint16 left, right;	// 0 to 0x8000
	};

	void read(Common::SWFReader &reader);

	const Sound *sound = nullptr;
	int flags = 0;
	uint32 start = 0, end = 0xffffffff;
	int loops = 1;
	Common::Array<Level> levels;
};

// Changes a sound while it plays, 100 is all of it
struct Levels {
	int left = 100, right = 100;
};

// The sounds of one performance, each has a channel of Director for itself
class SoundPlayer {
public:
	SoundPlayer(Window *window) : _window(window) {}
	~SoundPlayer() { stop(); }

	uint start(const SoundStart &start);	// Its number, or 0
	// The part of a timeline which comes with its frames
	void startStream(const Clip *clip, const Timeline &frames, int frame);
	void stopStream(const Clip *clip);
	void stop();
	void stopSound(const Sound *sound) { stop(sound, nullptr); }

	// Of the class Sound. Numbers are never used again, 0 is none
	void stopNumber(uint number);
	void setVolume(uint number, int volume, int pan);	// To 100, from -100 to 100
	uint32 getPosition(uint number) const;			// In milliseconds
	bool isPlaying(uint number) const;

private:
	struct Voice {
		int channel;
		uint playCount;			// Another number means that others use the channel now
		const Sound *sound;
		const Clip *clip;		// Of a stream
		uint number;
		uint32 begin, length;	// In milliseconds
		Common::SharedPtr<Levels> levels;
	};

	bool isPlaying(const Voice &voice) const;
	uint play(Audio::AudioStream *stream, const Sound *sound, const Clip *clip);
	const Voice *findVoice(uint number) const;	// Or null
	void stop(const Sound *sound, const Clip *clip);

	Window *_window;	// Its sounds end before its movie
	Common::Array<Voice> _voices;
	uint _voiceCount = 0;
};

} // End of namespace Flash

} // End of namespace Director

#endif
