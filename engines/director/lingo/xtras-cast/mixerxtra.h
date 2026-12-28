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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_MIXERXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_MIXERXTRA_H

#include "common/ptr.h"

#include "director/sound.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-audiofilter.h"
#include "director/lingo/lingo-bytearray.h"
#include "director/lingo/lingo-matrix.h"
#include "director/lingo/lingo-values.h"

namespace Director {

class MixerCore;

namespace MixerXtra {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

void initMethods();
void cleanupMethods();

enum Status {
	kStopped,
	kPlaying,
	kPaused,
	kStopping	// It cannot be heard anymore, but its last buffer is still in use
};

// What a script wants to be called
struct Callback {
	Datum call(const Common::Array<Datum> &args, bool hasResult = false) const;

	Common::String handler;
	Datum object;
};

// Gives samples to a script as a byte array
struct ByteCallback {
	void call(Common::Array<float> &samples, uint count, int bits, int rate, int channels) const;

	Callback callback;
	bool isWritable = false;	// The script can change them
};

enum {
	kMaxChannels = 6
};

// The numbers of channels at the input and the output of a sound or a mixer, and how loud each one is in the others.
// Changed with the audio mixer locked.
class ChannelMap {
public:
	Datum getMatrix() const;	// The one which is in use
	// Returns false for a matrix which cannot be used
	bool setMatrix(const MatrixObject &matrix);
	void setToChannels(int count);
	void start(int channels);
	// Changes the samples in place, returns the new number of channels
	int convert(Common::Array<float> &samples, int frames, int channels, int rate);

	int _toChannels = 0;		// 0 is as many as before
	bool _useMatrix = false;
	// A row for each input, a column for each output
	struct Matrix {
		int rows = 0, columns = 0;
		float values[kMaxChannels * kMaxChannels] = {};
	} _matrix;

private:
	Matrix _newMatrix;	// For the next samples
	bool _hasNewMatrix = false;
	bool _isUsed = false;
	Common::Array<float> _source;
	Common::Array<float> _delay;	// Of the surround channels
	uint _delayPos = 0;
};

// A WAVE file which gets what a sound or a mixer plays, without its own volume. The destructor writes it.
// shortcut: all of it is in memory before. Matters for movies which record for an hour.
class WaveWriter {
public:
	WaveWriter(const Common::String &path, int bits, int rate, int channels) : _path(path), _bits(bits), _rate(rate), _channels(channels) {}
	~WaveWriter();
	void write(const float *samples, int frames, int channels, int rate, double gain);

	const int _rate;

private:
	const Common::String _path;
	const int _bits;
	const int _channels;
	Common::Array<byte> _data;
	float _last[kMaxChannels] = {};
	double _time = 1.0;	// Of the next frame, from the last one on
};

} // End of namespace MixerXtra

// A sound object. Everything which render() uses is only changed with the audio mixer locked
class MixerSound {
public:
	MixerSound(const Common::String &name);

	// Returns false if there is no sound
	bool setSource(const Datum &source);
	void setHandler(const MixerXtra::Callback &handler, const Datum &options);
	// Returns the samples of more than two channels as those of a mono sound with a higher rate
	Audio::SeekableAudioStream *openSource();
	// The options of createSoundObject()
	void setOptions(const Datum &options);
	double getDuration() const { return _sampleRate ? _sampleCount * 1000.0 / _sampleRate : 0.0; }
	double getCurrentTime() const;
	int getLoopsRemaining() const;
	MixerXtra::Status getStatus();

	void play();
	void pause();
	void stop();
	void end(MixerXtra::Status status);
	void breakLoop();
	// Only of a playing sound, which starts again
	bool replace(const Datum &source, const Datum &options);
	bool seek(double time);
	void setPlayRate(double rate);
	bool hasScripts() const;	// They get or make samples
	bool canSave() const;
	void save(const Common::String &path);	// Without playing it
	void startSave(const Common::String &path, int bits, int rate, int channels);
	void idle();

	// Without the mixer
	void start();
	// Adds the sound to the samples
	void render(float *samples, int frames, int channels, int rate);

	MixerCore *_mixer = nullptr;	// Without one it is deleted
	Common::String _name;
	CastMemberID _member;
	Common::String _path;
	int _sampleRate = 0;
	int _sampleSize = 0;
	int _channelCount = 0;
	uint32 _sampleCount = 0;

	int _loopCount = 1;
	double _startTime = 0.0;	// In ms
	double _endTime = 0.0;
	double _loopStartTime = 0.0;
	double _loopEndTime = 0.0;
	int _preLoadTime = 0;
	int _volume = 255;
	bool _isMuted = false;
	double _playRate = 1.0;
	MixerXtra::ChannelMap _channels;
	AudioFilterChain _filters;
	Common::ScopedPtr<MixerXtra::WaveWriter> _file;
	int _saveProgress = 0;

	MixerXtra::Callback _source;	// Makes the samples, instead of a member or file
	MixerXtra::ByteCallback _preFilter;
	MixerXtra::ByteCallback _postFilter;

	int _mostRecentCuePoint = 0;	// From 1 on
	double _elapsedTime = 0.0;	// In ms
	MixerXtra::Callback _cuePointCallback;
	MixerXtra::Callback _endCallback;

private:
	// Samples of the stream for each frame, counted as one
	int getStep() const { return _sourceChannels > 2 ? _sourceChannels : 1; }
	void openPart(double time);
	// Returns the number of channels of _output, 0 if it does not play
	int renderChannels(int frames, int rate);
	// Returns how many samples there are, all others are 0
	int readSource(int count, bool &isAtEnd);
	void addCuePoints(double from, double to, Common::Array<int> &passed) const;

	MixerXtra::Status _status = MixerXtra::kStopped;
	uint32 _stopTime = 0;
	bool _hasEnded = false;	// By itself, a script has not been told yet

	Common::ScopedPtr<SoundPartStream> _stream;
	Common::Array<byte> _sourceData;	// Of the script, not used yet
	bool _isSourceDone = false;
	Common::Array<int16> _buffer;
	Common::Array<float> _input;
	Common::Array<float> _output;
	int _sourceChannels = 0;	// _channelCount stays the same when another sound replaces a playing one
	int64 _fraction = 0;	// Of the place between the two frames, 1 is 65536
	float _frames[2][MixerXtra::kMaxChannels] = {};
	double _rateGain = 1.0;
	int _targetVolume = 255;
	double _currentVolume = 255.0;	// On its way to the other one
	double _volumeStep = 0.0;

	Common::Array<CuePoint> _cuePoints;
	int _cueLoop = 0;		// Up to here the cue points are done
	double _cueTime = 0.0;
};

// What the member and the stream of a mixer share
class MixerCore {
public:
	MixerCore(const CastMember &owner, const CastMemberID &member) : _owner(owner), _member(member) {}
	~MixerCore();

	void reset();
	void stop();
	void applyVolume(int volume);
	MixerXtra::Status getStatus();
	MixerSound *find(const Common::String &name);
	void add(const Common::SharedPtr<MixerSound> &sound);
	void remove(MixerSound *sound);

	// Returns samples with 16 bits, stereo
	void render(int16 *buffer, int frames);
	void save(const Common::String &path);	// Without playing it
	void updateScripts();	// After callbacks or sounds have changed
	void fillQueue();

	int _bufferSize = 100;	// In ms
	int getBufferFrames() const { return _sampleRate * MIN(_bufferSize, 10000) / 1000; }	// Movies can set any size
	int _numBuffersToPreload = 0;
	int _volume = 255;
	bool _isMuted = false;
	MixerXtra::ChannelMap _channels;
	int _sampleRate = 44100;
	int _bitDepth = 24;
	int _channelCount = 2;
	bool _isFormatFixed = false;	// By the sampleRateMode

	const CastMember &_owner;	// Only valid as long as there are sounds
	const CastMemberID _member;
	int _channel = 0;
	MixerXtra::Status _status = MixerXtra::kStopped;
	uint32 _stopTime = 0;
	uint32 _playedFrames = 0;
	Audio::AudioStream *_stream = nullptr;	// Belongs to the audio mixer
	AudioFilterChain _filters;
	MixerXtra::ByteCallback _preFilter;
	MixerXtra::ByteCallback _postFilter;
	Common::ScopedPtr<MixerXtra::WaveWriter> _file;
	Common::Array<Common::SharedPtr<MixerSound> > _sounds;

private:
	int mix(int frames);	// Returns the number of channels of _output
	void mix(int16 *buffer, int frames);

	Common::Array<float> _output;
	// Scripts cannot run while the audio mixer wants samples. With them all is mixed before, in idle().
	Common::Array<int16> _queue;
	uint _queuePos = 0;
	bool _hasScripts = false;
	bool _isMixing = false;	// By idle()
};

// "Mixer" Asset Xtra cast member, D11.5+: plays several sounds as one
class MixerCastMember : public XtraCastMember, public IdleSound {
public:
	MixerCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	MixerCastMember(Cast *cast, uint16 castId, MixerCastMember &source);
	~MixerCastMember() override;

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new MixerCastMember(cast, castId, *this)); }

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Symbol getMethod(const Common::String &methodName) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	Common::String formatInfo() override;

	void idle() override;
	bool play();	// Of the mixer alone, returns whether it plays

	Common::SharedPtr<MixerCore> _core;

protected:
	void updateXtraData() override;

private:
	void readData();

	bool _isXtraDataOld = false;
};

} // End of namespace Director

#endif
