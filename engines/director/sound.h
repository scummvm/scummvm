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

#ifndef DIRECTOR_SOUND_H
#define DIRECTOR_SOUND_H

#include "audio/audiostream.h"
#include "audio/mixer.h"

#include "common/ptr.h"

#include "director/types.h"

namespace Audio {
	class AudioStream;
	class SoundHandle;
	class PCSpeaker;
	class RewindableAudioStream;
	class LoopableAudioStream;
	class SeekableAudioStream;
}

namespace Common {
	class MacResManager;
}

namespace Director {

class AudioDecoder;
class SNDDecoder;

struct FadeParams {
	int startVol;
	int targetVol;
	int totalTicks;
	int startTicks;
	int lapsedTicks;
	bool fadeIn;
	bool autoStop;
	bool keepsTarget = false;	// The sound is not set back to its volume afterwards

	FadeParams(int sv, int tv, int tt, int st, bool f, bool as) :
		startVol(sv), targetVol(tv), totalTicks(tt), startTicks(st), lapsedTicks(0), fadeIn(f), autoStop(as) {}
};

const uint16 kMinSampledMenu = 1;
const uint16 kMaxSampledMenu = 21; // 22 is MIDI, 23 a cast member
const uint16 kNumSampledMenus = kMaxSampledMenu - kMinSampledMenu + 1;

struct ExternalSoundID {
	uint16 menu;
	uint16 submenu;

	ExternalSoundID() : menu(0), submenu(0) {}
	ExternalSoundID(uint16 menuID, uint16 submenuID)
		: menu(menuID), submenu(submenuID) {}

	bool operator==(const ExternalSoundID &b) {
		return menu == b.menu && submenu == b.submenu;
	}
	bool operator!=(const ExternalSoundID &b) {
		return !(*this == b);
	}
};

enum SoundIDType {
	kSoundCast,
	kSoundExternal
};

struct SoundID {
	SoundIDType type;
	union {
		struct {
			int member;
			int castLib;
		} cast;
		struct {
			uint16 menu;
			uint16 submenu;
		} external;
	} u;

	SoundID() {
		type = kSoundCast;
		u.cast.member = 0;
		u.cast.castLib = 0;
	}
	SoundID(SoundIDType type_, int a, int b) {
		type = type_;
		switch (type) {
		case kSoundCast:
			u.cast.member = a;
			u.cast.castLib = b;
			break;
		case kSoundExternal:
			u.external.menu = a;
			u.external.submenu = b;
		}
	}
	SoundID(CastMemberID memberID) {
		type = kSoundCast;
		u.cast.member = memberID.member;
		u.cast.castLib = memberID.castLib;
	}

	bool operator==(const SoundID &b) {
		if (type != b.type)
			return false;

		switch (type) {
		case kSoundCast:
			return u.cast.member == b.u.cast.member && u.cast.castLib == b.u.cast.castLib;
		case kSoundExternal:
			return u.external.menu == b.u.external.menu && u.external.submenu == b.u.external.submenu;
		}

		return false;
	}
	bool operator!=(const SoundID &b) {
		return !(*this == b);
	}
	bool isZero() {
		if (type == kSoundCast)
			return u.cast.member == 0;
		return false;
	}
};

// A sound which waits in the playlist of a channel, D7+
struct QueuedSound {
	Window *window = nullptr;	// The one whose movie has the member
	CastMemberID member;
	int loopCount = -1;	// 0 is forever, -1 is as set in the cast member
	int startTime = 0;	// in ms
	int endTime = 0;	// in ms, 0 is the end of the sound
	int loopStartTime = -1;	// in ms, -1 is as set in the cast member
	int loopEndTime = -1;
	double rateShift = 0;	// in semitones
	Common::SharedPtr<Datum> entry;	// As Lingo has given it
};

enum SoundStatus {
	kSoundIdle = 0,
	kSoundLoading = 1,
	kSoundPlaying = 3,
	kSoundPaused = 4,
	kSoundSuspended = 5
};

// A marker in a sound or a video, D6+
struct CuePoint {
	int time;	// in ms
	Common::String name;
};

Datum getCuePointNames(const Common::Array<CuePoint> &cuePoints);
Datum getCuePointTimes(const Common::Array<CuePoint> &cuePoints);
// As it is in a sound or video file
Common::String decodeCuePointName(const Common::String &name);
// The cue point is a number from 1 on or a name. Times in ms, the ones before the start are not passed
int isPastCuePoint(const Common::Array<CuePoint> &cuePoints, const Datum &cuePoint, int start, int time, bool isSound);

// The place of a playing sound in its file, for its cue points. All times are in ms
struct PlayedPart {
	Common::Array<CuePoint> cuePoints;
	int start = 0;
	int end = 0;
	int loopStart = 0;
	int loopEnd = 0;
	double exactEnd = 0;
	int loopCount = 1;	// 0 is forever
	int seekTime = 0;	// Where the stream of the mixer has begun

	int loop = 0;		// How often it has started over, at the last look
	uint nextCuePoint = 0;
	int mostRecentCuePoint = 0;	// From 1 on
	int spriteId = 0;	// Which gets the events, if not 0
	bool isOfXtra = false;	// The channel does not count it as its own
	bool isOfMixer = false;	// But the channel is busy
};

struct SoundChannel {
	Audio::SoundHandle handle;
	SoundID lastPlayedSound;
	Window *window = nullptr; // The window which has started the sound
	bool stopOnZero; // Should the sound be stopped when the channel contains cast member 0?
	bool fromLastMovie; // Was this sound carried over from a movie switch?
	byte volume;
	int pitchShiftPercent;
	int originalRate;
	FadeParams *fade;
	PlayedPart part;
	uint playCount = 0;	// Changes with each start and stop

	// a non-zero sound ID if the channel is a puppet. i.e. it's controlled by lingo
	SoundID puppet;
	Window *puppetWindow = nullptr; // The window which has set the puppet
	bool newPuppet;

	// this indicate whether the sound is playing across the movie. Because the cast name may be the same while the actual sounds are changing.
	// And we will override the sound when ever the sound is changing. thus we use a flag to indicate whether the movie is changed.
	bool movieChanged;

	// Pointer for keeping track of a looping sound, used to signal
	// a stop at the end of a loop.
	Audio::LoopableAudioStream *loopPtr;

	// Only for sounds which are played from the playlist
	Common::Array<QueuedSound> playList;
	QueuedSound current;
	SoundStatus status = kSoundIdle;
	SoundStatus pauseStatus = kSoundIdle;	// Whether and how it is paused, also without a playlist
	int preFadeVolume = -1;	// From before the last fade out of sound()
	int pan = 0;	// -100 to 100
	int preloadTime = 1500;	// in ms, not used

	SoundChannel(): handle(), lastPlayedSound(SoundID()), stopOnZero(true), fromLastMovie(false), volume(255), originalRate(-1),
		pitchShiftPercent(100), fade(nullptr), puppet(SoundID()), newPuppet(false), movieChanged(false), loopPtr(nullptr) {}
};

int getNumSoundChannels();

// A sound outside of the channels which needs the idle time
class IdleSound {
public:
	virtual ~IdleSound() {}
	virtual void idle() = 0;
};

class DirectorSound {

private:
	Window *_window;
	Common::HashMap<int, SoundChannel *> _channels;
	Common::HashMap<int, int> _volumes;
	Audio::SoundHandle _scriptSound;
	Audio::Mixer *_mixer;
	Audio::PCSpeaker *_speaker;

	Common::Array<IdleSound *> _idleSounds;

	// these two were used in fplay xobj
	Common::Queue<Common::String> _fplayQueue;
	Common::String _currentSoundName;

	bool _enable;

	Common::Array<SNDDecoder *> _sampleSounds[kNumSampledMenus];
	Common::Array<byte> _synthSounds[kNumSampledMenus];

public:
	Common::Point _synthPlace;	// Of the current sound cell, VideoWorks only

	DirectorSound(Window *window);
	~DirectorSound();

	SoundChannel *getChannel(int soundChannel);
	void playFile(Common::String filename, int soundChannel);
	void playMCI(Audio::AudioStream &stream, uint32 from, uint32 to);
	void playStream(Audio::AudioStream &stream, int soundChannel);
	// Its cue points are sent to the sprite, or as those of the channel
	void playStream(Audio::SeekableAudioStream &stream, int soundChannel, const Common::Array<CuePoint> &cuePoints, int spriteId);
	void pauseStream(int soundChannel, bool isPaused);
	int getFreeChannel();	// Or 0
	uint getPlayCount(int soundChannel) const { return _channels[soundChannel]->playCount; }	// Changes with each start and stop
	void playAssetStream(Audio::AudioStream &stream, int soundChannel);	// Cast member 0 in the score does not stop it
	void addIdleSound(IdleSound *sound);
	void removeIdleSound(IdleSound *sound);
	void processIdleSounds();
	void playSound(SoundID soundId, int soundChannel, bool forPuppet = false);
	void playCastMember(CastMemberID memberID, int soundChannel, bool forPuppet = false);
	void playExternalSound(uint16 menu, uint16 submenu, int soundChannel);
	void playFPlaySound(const Common::Array<Common::String> &fplayList);
	void playFPlaySound();
	void setSoundEnabled(bool enabled);
	void systemBeep();
	void changingMovie(Window *window);

	void loadSampleSounds(uint type);
	void unloadSampleSounds();

	bool isChannelPuppet(int soundChannel);
	void setPuppetSound(SoundID soundId, int soundChannel);
	void disablePuppetSound(int soundChannel);
	void playPuppetSound(int soundChannel);

	bool getSoundEnabled() { return _enable; }

	Common::String getCurrentSound() { return _currentSoundName; }

	void registerFade(int soundChannel, int startVol, int targetVol, int ticks, bool autoStop = false, bool keepsTarget = false);
	void registerFade(int soundChannel, bool fadeIn, int ticks, bool autoStop = false);
	bool fadeChannels();

	bool isChannelActive(int soundChannel);
	uint8 getChannelVolume(int soundChannel);
	void setChannelVolume(int channel, uint8 volume);
	int8 getChannelBalance(int soundChannel);
	void setChannelBalance(int soundChannel, int8 balance);
	uint8 getChannelFaderL(int soundChannel);
	void setChannelFaderL(int soundChannel, uint8 faderL);
	uint8 getChannelFaderR(int soundChannel);
	void setChannelFaderR(int soundChannel, uint8 faderR);
	void stopSound(int soundChannel);
	void stopSound();
	void stopSoundsOf(Window *window);
	void setChannelDefaultVolume(int soundChannel);
	void setChannelPitchShift(int soundChannel, int pitchShiftPercent);

	void processCuePoints();
	SoundStatus getStatus(int soundChannel);
	int isPastCuePoint(int soundChannel, const Datum &cuePoint);
	int getMostRecentCuePoint(int soundChannel);
	int getNextCuePoint(int soundChannel, int delay = 0);
	void updateMostRecentCuePoint(int soundChannel);
	bool isScoreSound(int soundChannel);
	void endLoopOf(int soundChannel);
	// Of the file, in ms
	int getCurrentTime(int soundChannel);
	void setCurrentTime(int soundChannel, int time);

	void playNextInList(int soundChannel);
	void playList(int soundChannel);
	void pauseList(int soundChannel, SoundStatus status = kSoundPaused);
	void resumeList(int soundChannel);
	void fadeSound(int soundChannel, bool fadeIn, int ms);
	void fadeSoundTo(int soundChannel, int startVolume, int volume, int ms);
	void stopList(int soundChannel);
	void setPan(int soundChannel, int pan);
	int getLoopsRemaining(int soundChannel);
	void breakLoop(int soundChannel);
	void processPlayLists();

private:
	void playQueued(int soundChannel, const QueuedSound &next, int time);
	void setPlayedPart(int soundChannel, const Common::Array<CuePoint> &cuePoints, int start, int end, int loopCount);
	int getPlayedTime(int soundChannel, int &loop);
	void endLoop(int soundChannel);
	void setLastPlayedSound(int soundChannel, SoundID soundId, bool stopOnZero = true);
	bool isLastPlayedSound(int soundChannel, const SoundID &soundId);
	bool shouldStopOnZero(int soundChannel);

	void setChannelVolumeInternal(int soundChannel, uint8 volume);
	bool assertChannel(int soundChannel);
	void cancelFade(int soundChannel);
	Movie *getMovie(int soundChannel);
};

// A part of a sound with a loop inside of it. The places are counted in frames
class SoundPartStream : public Audio::LoopableAudioStream {
public:
	SoundPartStream(Audio::SeekableAudioStream *parent, double rate, uint32 pos, uint32 end, uint32 loopStart, uint32 loopEnd, int loopCount)
		: _parent(parent), _step((int)(rate / kMaxRate) + 1), _rate(MAX((int)(rate / _step), 1)), _end(end), _loopStart(loopStart), _loopEnd(loopEnd), _loopCount(loopCount) {
		if (_loopEnd <= _loopStart)	// Shorter than a frame
			_loopCount = 1;
		seek(pos);
	}

	int readBuffer(int16 *buffer, const int numSamples) override {
		if (_step == 1)
			return readFrames(buffer, numSamples);

		const int channels = isStereo() ? 2 : 1;
		int total = 0;
		int16 frames[2048];
		while (total + channels <= numSamples) {
			const int count = readFrames(frames, (int)MIN<int64>(ARRAYSIZE(frames), ((int64)(numSamples - total) / channels - 1) * _step * channels + (_skipped + 1) * channels));
			if (!count)
				break;

			for (int i = 0; i < count; i += channels) {
				if (_skipped) {
					_skipped--;
					continue;
				}

				_skipped = _step - 1;
				for (int j = 0; j < channels; j++)
					buffer[total++] = frames[i + j];
			}
		}

		return total;
	}

	bool isStereo() const override { return _parent->isStereo(); }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return _pos >= _end && !isLooping(); }
	uint getCompleteIterations() const override { return _loop; }
	void setRemainingIterations(uint loops) override { _loopCount = _loop + loops; }

	uint32 getPosition() const { return _pos; }	// In frames of the parent
	int getLoopsRemaining() const { return MAX(_loopCount - _loop - 1, 0); }
	uint32 getFramesLeft() const { return isLooping() ? 0xffffffff : _end - MIN(_pos, _end); }	// The last loop
	void seek(uint32 pos) {
		_parent->seek(Audio::Timestamp(0, pos, _parent->getRate()));
		_pos = pos;
	}

private:
	enum { kMaxRate = 65535 };	// The mixer cannot do more, frames are left out

	bool isLooping() const { return !_loopCount || _loop + 1 < _loopCount; }

	int readFrames(int16 *buffer, int numSamples) {
		const int channels = isStereo() ? 2 : 1;
		int total = 0;
		while (total + channels <= numSamples) {
			const uint32 limit = isLooping() ? _loopEnd : _end;
			if (_pos >= limit) {
				if (!isLooping())
					break;

				_loop++;
				seek(_loopStart);
				continue;
			}

			const int count = _parent->readBuffer(buffer + total, MIN<uint32>(numSamples - total, (limit - _pos) * channels));
			if (count <= 0) {
				// A loop without sound would never end
				if (_pos == _loopStart)
					_loopCount = _loop + 1;
				_pos = limit;
				continue;
			}

			total += count;
			_pos += count / channels;
		}

		return total;
	}

	Common::ScopedPtr<Audio::SeekableAudioStream> _parent;
	int _step;
	int _rate;
	int _skipped = 0;
	uint32 _pos = 0;
	uint32 _end;
	uint32 _loopStart;
	uint32 _loopEnd;
	int _loopCount;		// 0 is forever
	int _loop = 0;
};

// The synthesizer of VideoWorks, also in Director 1 and 2: one voice, controlled at each tick
class SynthStream : public Audio::AudioStream {
public:
	// Some sounds depend on a place which changes while they play, without one it is constant
	SynthStream(const Common::Array<byte> &menu, uint16 item, const Common::Point *place);

	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override { return false; }
	int getRate() const override { return 22255; }
	bool endOfData() const override { return _isOver; }

private:
	uint16 readWord(uint32 pos) const;
	byte readByte();
	void readNote();
	void readNoise();
	void step();

	static const int kSamplesPerTick = 370;

	Common::Array<byte> _data;
	const Common::Point *_place;
	uint32 _pos = 0;
	bool _isNoise = false;
	bool _isOver = false;
	byte _ticks = 1;
	byte _transpose = 0;
	uint32 _phase = 0;		// 16.16, there are 256 samples in the wave
	uint32 _increment = 0;
	uint32 _slope = 0;		// Added to the increment at each tick
	byte _mask = 0xff;		// The volume is reduced by leaving out bits
	byte _maskSlope = 0;
	uint32 _random = 0x80000000;
	uint32 _randomMask = 0xffffff;

	byte _samples[kSamplesPerTick];
	int _used = kSamplesPerTick;
	byte _wave[256];
};

class AudioDecoder {
public:
	AudioDecoder() {};
	virtual ~AudioDecoder() {};
public:
	virtual Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) { return nullptr; }
	virtual int getChannelCount();
	virtual int getSampleRate();
	// shortcut: files with 8 bits tell 16 too, the audio streams do not know it
	virtual int getSampleSize() { return 16; }
	virtual int getDuration();	// In milliseconds
	// Of looping streams, in milliseconds. Returns false if all of it is repeated
	virtual bool getLoopTimes(int &start, int &end) { return false; }
	// Corrects missing and wrong loop bounds. Returns false if the sound plays only once with them
	virtual bool cleanLoopBounds() { return true; }
};

class SNDDecoder : public AudioDecoder {
public:
	SNDDecoder();
	~SNDDecoder();

	bool loadStream(Common::SeekableReadStreamEndian &stream);
	void loadExternalSoundStream(Common::SeekableReadStreamEndian &stream);
	bool processCommands(Common::SeekableReadStreamEndian &stream);
	bool processBufferCommand(Common::SeekableReadStreamEndian &stream);
	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;
	bool hasLoopBounds();
	void resetLoopBounds();
	bool checkEarlyLoop();
	bool hasValidLoopBounds();
	bool cleanLoopBounds() override;
	int getChannelCount() override { return _channels; }
	int getSampleRate() override { return _rate; }
	int getSampleSize() override { return _bits; }
	bool getLoopTimes(int &start, int &end) override;

private:
	byte *_data;
	uint16 _channels;
	uint32 _size;
	uint32 _rate;
	uint16 _bits;
	byte _flags;
	uint32 _loopStart;
	uint32 _loopEnd;
};

// What Shockwave Audio files have in front of their MP3 data
struct SWAHeader {
	uint32 dataStart = 0;
	uint32 sampleRate = 0;
	uint32 bitRate = 0;
	uint32 delay = 0;		// Samples before the sound begins
	uint32 sampleCount = 0;
	int bytesPerSample = 0;
	int numChannels = 0;
	Common::String copyrightInfo;
	Common::Array<CuePoint> cuePoints;

	// Returns false if it is another kind of file. The stream is left at its start
	bool load(Common::SeekableReadStream &stream);
};

class AudioFileDecoder : public AudioDecoder {
public:
	AudioFileDecoder(Common::String &path);
	// The content of a file
	explicit AudioFileDecoder(const Common::Array<byte> &data) : _data(data), _macresman(nullptr) {}
	~AudioFileDecoder();

	void setPath(Common::String &path);

	// Returns false for files which Director does not play because of a damaged list
	bool readCuePoints(Common::Array<CuePoint> &cuePoints);

	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;
	int getDuration() override;
	int getSampleSize() override;

private:
	Common::SeekableReadStream *openFile() const;

	Common::String _path;
	Common::Array<byte> _data;
	Common::MacResManager *_macresman;
};

class MoaStreamDecoder : public AudioDecoder {
public:
	MoaStreamDecoder(Common::String &format, Common::SeekableReadStreamEndian *stream);
	~MoaStreamDecoder();

	static bool isSupported(const Common::String &format);

	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;
	int getDuration() override;

private:
	Audio::RewindableAudioStream *createStream();

	Common::String _format;
	Common::SeekableReadStreamEndian *_stream;
};

// Source: mixsnd.h in the Director 7 XDK
struct MoaSoundFormat {
	int32 offset;
	int32 size;
	int32 playbackStart;
	int32 playbackStartFrame;
	int32 loopStart;
	int32 loopStartFrame;
	int32 loopEnd;
	int32 loopEndFrame;
	int32 playbackEnd;
	int32 playbackEndFrame;
	int32 numFrames;
	int32 frameRate;
	int32 byteRate;
	byte compressionType[16];
	int32 bitsPerSample;
	int32 bytesPerSample;
	int32 numChannels;
	int32 bytesPerFrame;
	byte soundHeaderType[16];
	uint32 platformData[63];
	int32 bytesPerBlock;
};

class MoaSoundFormatDecoder : public AudioDecoder {
public:
	MoaSoundFormatDecoder();
	~MoaSoundFormatDecoder();

	int getSampleSize() override { return _format.bitsPerSample; }
	bool getLoopTimes(int &start, int &end) override;
	bool cleanLoopBounds() override;
	bool loadHeaderStream(Common::SeekableReadStreamEndian &stream);
	bool loadSampleStream(Common::SeekableReadStreamEndian &stream);

	MoaSoundFormat _format;
	byte *_data = nullptr;
	uint32 _size = 0;

	Audio::AudioStream *getAudioStream(bool looping = false, bool forPuppet = false, DisposeAfterUse::Flag disposeAfterUse = DisposeAfterUse::YES) override;
};

} // End of namespace Director

#endif
