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
#include "common/algorithm.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/substream.h"
#include "common/system.h"

#include "audio/decoders/raw.h"
#include "audio/mixer.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/sound.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/xtras-cast/mixerxtra.h"

/*
new(#mixer), Director 11.5: a member which plays any number of sound objects in one sound channel, the last free one.

Properties: bufferSize 100 (from 20, steps of 10), numBuffersToPreload 0, volume 255, toChannels 0 (1 to 6), useMatrix 0,
panMatrix, sampleRate 44100 (8000 to 192000), bitDepth 24 (8, 16, 24, 32), channelCount 2 (1 to 6), sampleRateMode #manual
Read only: isMuted, channel, status (#stopped, #playing, #paused, #stopping), elapsedTime, isSaving, filterList, soundObjectList
Methods: createSoundObject(name, member or file {, options}), getSoundObject(name), getSoundObjectList(),
deleteSoundObject(name or object), play(), pause(), stop() {each also with a list of names and objects}, mute(), unmute(), reset()

Sound objects
Properties: name, volume 255, playRate 1.0 (0.25 to 4.0), toChannels 0, useMatrix 0, and while it is stopped: loopCount 1 (0 is
forever), panMatrix, startTime, endTime, loopStartTime, loopEndTime (ms), preLoadTime
Read only: member, sourceName, sourceType (0 member, 1 file), mixer, filterList, isMuted, status, currentTime, elapsedTime,
duration, loopsRemaining, sampleCount, sampleRate, sampleSize, bitDepth, channelCount, percentStreamed, connectionStatus,
mostRecentCuePoint, isSaving
Methods: play(), pause(), stop(), mute(), unmute(), breakLoop(), seek(ms), moveTo(mixer), replaceMember(member {, options}),
registerCuePointCallback(#handler {, object}): called with the sound object, the number and the name
registerEndOfSpoolCallback(#handler {, object}), unregisterCuePointCallback(), unregisterEndOfSpoolCallback()

panMatrix is a matrix with a row for each input channel and a column for each output channel, from 0 to 5. It needs useMatrix and
the same numbers of channels as the sound (or the mixer: channelCount) and toChannels. Reading it gives the one in use.

Missing
- createSoundObject(name, #handler {, object}, options), registerByteArrayCallback() and unregisterByteArrayCallback(): they need
  byte arrays
- save(), startSave(), stopSave(), swap(), mix()
- the sound objects and filters of a member in a file, see readData()
*/

namespace Director {

namespace MixerXtra {

static const char *const statusNames[] = { "stopped", "playing", "paused", "stopping" };

static const char *const mixerProps[] = {
	"bufferSize", "numBuffersToPreload", "volume", "toChannels", "useMatrix", "sampleRate", "bitDepth", "channelCount",
	"sampleRateMode", "isMuted", nullptr
};
static const char *const mixerReadOnlyProps[] = {
	"channel", "status", "elapsedTime", "isSaving", "panMatrix", "filterList", "soundObjectList", nullptr
};

static const char *const soundProps[] = {
	"name", "volume", "playRate", "toChannels", "useMatrix", "loopCount", "startTime", "endTime", "loopStartTime",
	"loopEndTime", "preLoadTime", nullptr
};
static const char *const soundReadOnlyProps[] = {
	"member", "sourceName", "sourceType", "mixer", "filterList", "isMuted", "status", "currentTime", "elapsedTime",
	"duration", "loopsRemaining", "sampleCount", "sampleRate", "sampleSize", "bitDepth", "channelCount",
	"percentStreamed", "connectionStatus", "mostRecentCuePoint", "isSaving", "panMatrix", nullptr
};

static bool isIn(const char *const *names, const Common::String &name) {
	for (; *names; names++)
		if (name.equalsIgnoreCase(*names))
			return true;
	return false;
}

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

static bool isNumber(const Datum &d) {
	return d.type == INT || d.type == FLOAT;
}

static int roundToInt(const Datum &d) {
	return (int)floor(CLIP<double>(d.asFloat(), -2147483647, 2147483646) + 0.5);
}

static DirectorSound *getSoundManager() {
	Window *stage = g_director->getStage();
	return stage ? stage->getSoundManager() : nullptr;
}

static Datum getStub(const char *what) {
	warning("STUB: MixerXtra: %s", what);
	return Datum();
}

void Callback::call(const Common::Array<Datum> &args) const {
	if (handler.empty())
		return;
	const Common::String name = handler;	// It can unregister itself
	const int frame = g_lingo->_state->callstack.size();
	const int count = object.isVoid() ? 0 : 1;
	if (count)
		g_lingo->push(object);
	for (auto &it : args)
		g_lingo->push(it);
	LC::call(name, args.size() + count, false);
	g_lingo->execute(frame);
}

// All sounds of a mixer. It is silent but goes on until it is stopped.
class MixerStream : public Audio::AudioStream {
public:
	MixerStream(const Common::SharedPtr<MixerCore> &core) : _core(core), _rate(core->_sampleRate) { _core->_stream = this; }
	~MixerStream() override {
		if (_core->_stream == this)
			_core->_stream = nullptr;
	}

	int readBuffer(int16 *buffer, const int numSamples) override {
		_core->render(buffer, numSamples / 2);
		return numSamples;
	}
	bool isStereo() const override { return true; }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return false; }

private:
	Common::SharedPtr<MixerCore> _core;
	const int _rate;
};

} // End of namespace MixerXtra

using namespace MixerXtra;

// What a script gets for a sound, each time another one
class SoundObject : public ValueObject<SoundObject> {
public:
	explicit SoundObject(const Common::SharedPtr<MixerSound> &sound) : ValueObject("soundObject"), _sound(sound) {}

	// The sound can be deleted, and its mixer erased
	bool isValid() const {
		return _sound->_mixer && !_sound->_mixer->_owner._erase;
	}

	Common::String asString() override {
		return isValid() ? Common::String::format("<SoundObject: %s %x>", _sound->_name.c_str(), (uint)(size_t)this) : "<Void>";
	}
	bool hasProp(const Common::String &propName) override {
		return isValid() && (isIn(soundProps, propName) || isIn(soundReadOnlyProps, propName));
	}
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	const Common::SharedPtr<MixerSound> _sound;
};

static MixerSound *toSound(const Datum &d) {
	const SoundObject *object = d.type == OBJECT && d.u.obj->getObjType() == kValueObj ? dynamic_cast<SoundObject *>(d.u.obj) : nullptr;
	return object && object->isValid() ? object->_sound.get() : nullptr;
}

static MixerCastMember *toMixer(const Datum &d) {
	CastMember *member = d.type == CASTREF ? g_director->getCurrentMovie()->getCastMember(*d.u.cast) : nullptr;
	return member && !member->_erase ? dynamic_cast<MixerCastMember *>(member) : nullptr;
}

// Channels

Datum ChannelMap::getMatrix() const {
	MatrixObject *matrix = new MatrixObject(_matrix.rows, _matrix.columns);
	for (int i = 0; i < _matrix.rows * _matrix.columns; i++)
		matrix->at(0, i) = _matrix.values[i];
	return Datum(matrix);
}

bool ChannelMap::setMatrix(const MatrixObject &matrix) {
	if (matrix._rows > kMaxChannels || matrix._columns > kMaxChannels)
		return false;
	for (int i = 0; i < matrix._rows * matrix._columns; i++)
		if (!(matrix.at(0, i) >= 0.0 && matrix.at(0, i) <= 5.0))
			return false;

	_newMatrix.rows = matrix._rows;
	_newMatrix.columns = matrix._columns;
	for (int i = 0; i < matrix._rows * matrix._columns; i++)
		_newMatrix.values[i] = matrix.at(0, i);
	_hasNewMatrix = true;

	return true;
}

void ChannelMap::setToChannels(int count) {
	_toChannels = count;
	_isUsed = true;
}

// When there is nothing to do at the start, useMatrix alone changes nothing before the next one
void ChannelMap::start(int channels) {
	_isUsed = _toChannels && (_useMatrix || _toChannels != channels);
	_delay.clear();
}

// The source of each output without a matrix, by the number of inputs and outputs. m is the mean of the first two.
static const char *const channelSources[kMaxChannels][kMaxChannels] = {
	{ "0", "00", "000",	"0000",	"00000", "000000" },
	{ "m", "01", "01m",	"01mm",	"01m01", "01mm01" },
	{ "m", "01", "012",	"01m2",	"01212", "01m212" },
	{ "m", "01", "013",	"0123",	"01323", "012323" },
	{ "m", "01", "013",	"01m2",	"01234", "01m234" },
	{ "m", "01", "013",	"0123",	"01345", "012345" }
};

static void convertFrame(const float *input, int channels, float *output, int outputs) {
	const char *const sources = channelSources[channels - 1][outputs - 1];
	for (int i = 0; i < outputs; i++)
		output[i] = sources[i] == 'm' ? (input[0] + input[1]) / 2 : input[sources[i] - '0'];
}

int ChannelMap::convert(Common::Array<float> &samples, int frames, int channels, int rate) {
	if (_hasNewMatrix)
		_matrix = _newMatrix;
	_hasNewMatrix = false;

	const int outputs = _toChannels;
	const bool hasMatrix = _useMatrix && _matrix.rows == channels && _matrix.columns == outputs;
	if (!_isUsed || (outputs == channels && !hasMatrix))
		return channels;

	SWAP(_source, samples);
	samples.resize(frames * outputs);

	for (int i = 0; i < frames; i++) {
		const float *input = &_source[i * channels];
		if (!hasMatrix) {
			convertFrame(input, channels, &samples[i * outputs], outputs);
			continue;
		}

		for (int j = 0; j < outputs; j++) {
			float output = 0.0f;
			for (int k = 0; k < channels; k++)
				output += input[k] * _matrix.values[k * outputs + j];
			samples[i * outputs + j] = CLIP(output, -32768.0f, 32767.0f);
		}
	}

	// The surround channels which were made up change places: the left one comes 1 frame later, the right one 30 ms, or 15 ms
	// for a mono sound
	if (!hasMatrix && channels <= 4 && outputs >= 5) {
		const uint size = MAX(rate * 15 / 1000 * (channels == 1 ? 1 : 2), 2);
		if (_delay.size() != size) {
			_delay.clear();
			_delay.resize(size, 0.0f);
			_delayPos = 0;
		}

		for (float *output = samples.data() + outputs - 2, *end = samples.data() + samples.size(); output < end; output += outputs) {
			SWAP(_delay[_delayPos], output[0]);
			_delayPos = (_delayPos + 1) % size;
			SWAP(_delay[_delayPos], output[1]);
		}
	}

	return outputs;
}

// Sounds

MixerSound::MixerSound(const Common::String &name) : _name(name) {
}

// The decoders know one or two channels. Returns nullptr for all files without more of them.
static Audio::SeekableAudioStream *openManyChannels(const Common::String &path, int &channels) {
	Common::ScopedPtr<Common::SeekableReadStream> file(Common::MacResManager::openFileOrDataFork(findAudioPath(path)));
	if (!file || file->readUint32BE() != MKTAG('R', 'I', 'F', 'F'))
		return nullptr;
	file->skip(4);
	if (file->readUint32BE() != MKTAG('W', 'A', 'V', 'E'))
		return nullptr;

	int rate = 0;
	byte flags = 0;
	while (file->pos() + 8 <= file->size()) {
		const uint32 tag = file->readUint32BE(), size = file->readUint32LE();
		const int64 start = file->pos(), end = start + size;
		if (tag == MKTAG('f', 'm', 't', ' ')) {
			uint16 format = file->readUint16LE();
			channels = file->readUint16LE();
			rate = file->readUint32LE();
			file->skip(6);
			const uint16 bits = file->readUint16LE();
			if (format == 0xfffe && size >= 26) {
				file->skip(8);
				format = file->readUint16LE();
			}
			if (channels <= 2)
				return nullptr;
			if (format != 1 || channels > kMaxChannels || (bits != 8 && bits != 16 && bits != 24) || rate <= 0 || rate > 192000) {
				warning("openManyChannels(): Unsupported format %d of %s, %d channels, %d bits", format, path.c_str(), channels, bits);
				return nullptr;
			}
			flags = bits == 8 ? Audio::FLAG_UNSIGNED : Audio::FLAG_LITTLE_ENDIAN | (bits == 16 ? Audio::FLAG_16BITS : Audio::FLAG_24BITS);
		} else if (tag == MKTAG('d', 'a', 't', 'a') && rate) {
			const int frameSize = channels * (flags & Audio::FLAG_UNSIGNED ? 1 : flags & Audio::FLAG_16BITS ? 2 : 3);
			const int64 length = (MIN<int64>(end, file->size()) - start) / frameSize * frameSize;
			return Audio::makeRawStream(new Common::SeekableSubReadStream(file.release(), start, start + length, DisposeAfterUse::YES), rate * channels, flags);
		}
		file->seek(end + (size & 1));
	}
	return nullptr;
}

Audio::SeekableAudioStream *MixerSound::openSource() {
	Audio::AudioStream *stream = nullptr;
	if (!_path.empty()) {
		if (Audio::SeekableAudioStream *source = openManyChannels(_path, _sourceChannels))
			return source;

		stream = AudioFileDecoder(_path).getAudioStream(false, true);
	} else {
		CastMember *member = g_director->getCurrentMovie()->getCastMember(_member);
		if (member && member->_type == kCastSound) {
			member->load();
			AudioDecoder *audio = static_cast<SoundCastMember *>(member)->_audio;
			stream = audio ? audio->getAudioStream(false, true) : nullptr;
		}
	}
	Audio::SeekableAudioStream *seekable = dynamic_cast<Audio::SeekableAudioStream *>(stream);
	if (stream && !seekable) {
		warning("STUB: MixerSound::openSource(): The sound of %s cannot be used in a mixer", _name.c_str());
		delete stream;
	}

	_sourceChannels = seekable && seekable->isStereo() ? 2 : 1;

	return seekable;
}

bool MixerSound::setSource(const Datum &source) {
	_member = CastMemberID();
	_path.clear();
	if (source.type == CASTREF)
		_member = *source.u.cast;
	else
		_path = source.asString();

	Common::ScopedPtr<Audio::SeekableAudioStream> stream(openSource());
	const int step = getStep();
	_cuePoints.clear();
	_sampleRate = stream ? stream->getRate() / step : 0;
	_sampleCount = stream ? stream->getLength().totalNumberOfFrames() / step : 0;
	_channelCount = stream ? _sourceChannels : 0;
	_sampleSize = 16;
	if (!_path.empty()) {
		if (stream)
			AudioFileDecoder(_path).readCuePoints(_cuePoints);
	} else {
		const SoundCastMember *member = static_cast<SoundCastMember *>(g_director->getCurrentMovie()->getCastMember(_member));
		_cuePoints = member->_cuePoints;
		if (member->_audio)
			_sampleSize = member->_audio->getSampleSize();
	}
	_loopCount = 1;
	_startTime = _loopStartTime = 0.0;
	_endTime = _loopEndTime = getDuration();
	_preLoadTime = 0;
	return stream || _path.empty();
}

// Other names are ignored
void MixerSound::setOptions(const Datum &options) {
	if (options.type != PARRAY)
		return;
	for (auto &it : options.u.parr->arr) {
		if ((it.p.type != SYMBOL && it.p.type != STRING) || !isNumber(it.v))
			continue;
		const Common::String &key = *it.p.u.s;
		if (key.equalsIgnoreCase("loopCount"))
			_loopCount = roundToInt(it.v);
		else if (key.equalsIgnoreCase("startTime"))
			_startTime = it.v.asFloat();
		else if (key.equalsIgnoreCase("endTime"))
			_endTime = it.v.asFloat();
		else if (key.equalsIgnoreCase("loopStartTime"))
			_loopStartTime = it.v.asFloat();
		else if (key.equalsIgnoreCase("loopEndTime"))
			_loopEndTime = it.v.asFloat();
		else if (key.equalsIgnoreCase("preLoadTime"))
			_preLoadTime = roundToInt(it.v);
	}
}

double MixerSound::getCurrentTime() const {
	return _stream && _sampleRate ? _stream->getPosition() / getStep() * 1000.0 / _sampleRate : 0.0;
}

int MixerSound::getLoopsRemaining() const {
	if (_status == kPlaying || _status == kPaused)
		return _stream->getLoopsRemaining();
	return _loopCount == 1 ? 0 : _loopCount;
}

Status MixerSound::getStatus() {
	if (_status == kStopping && (!_mixer || g_system->getMillis() - _stopTime >= (uint32)_mixer->_bufferSize))
		_status = kStopped;
	return _status;
}

// The place in the sound, with the audio mixer locked
void MixerSound::openPart(double time) {
	Audio::SeekableAudioStream *source = openSource();
	if (!source) {
		_stream.reset();
		return;
	}
	const double duration = getDuration(), rate = _sampleRate / 1000.0;
	const uint32 step = getStep();

	// The rate is converted in render(), here it must not leave out frames
	_stream.reset(new SoundPartStream(source, 44100, (uint32)(CLIP(time, 0.0, duration) * rate) * step, (uint32)(CLIP(_endTime, 0.0, duration) * rate) * step,
		(uint32)(CLIP(_loopStartTime, 0.0, duration) * rate) * step, (uint32)(CLIP(_loopEndTime, 0.0, duration) * rate) * step, _loopCount));
	_fraction = 2 << 16;	// Both frames are missing
	memset(_frames, 0, sizeof(_frames));
	_cueLoop = 0;
	_cueTime = time;
}

void MixerSound::start() {
	Common::StackLock lock(g_system->getMixer()->mutex());
	openPart(_startTime);
	if (!_stream)
		return;
	_filters.reset();
	_channels.start(_channelCount);
	_elapsedTime = 0.0;
	_mostRecentCuePoint = 0;
	_hasEnded = false;
	_status = kPlaying;
	debugC(3, kDebugSound, "MixerSound::start(): %s, from %g to %g ms, %d times from %g to %g ms", _name.c_str(), _startTime, _endTime, _loopCount,
		_loopStartTime, _loopEndTime);
}

void MixerSound::end(Status status) {
	_stream.reset();
	_elapsedTime = 0.0;
	_mostRecentCuePoint = 0;
	_status = status;
}

// Nothing happens as long as the mixer does not play
void MixerSound::play() {
	if (_mixer->getStatus() != kPlaying)
		return;
	if (_status == kPaused)
		_status = kPlaying;
	else if (_status != kPlaying)
		start();
}

void MixerSound::pause() {
	if (_status == kPlaying)
		_status = kPaused;
}

void MixerSound::stop() {
	if (_status != kPlaying && _status != kPaused)
		return;
	Common::StackLock lock(g_system->getMixer()->mutex());
	end(kStopping);
	_stopTime = g_system->getMillis();
}

void MixerSound::breakLoop() {
	Common::StackLock lock(g_system->getMixer()->mutex());
	if (_stream)
		_stream->setRemainingIterations(1);
}

bool MixerSound::replace(const Datum &source, const Datum &options) {
	if (_status != kPlaying && _status != kPaused)
		return false;
	Common::StackLock lock(g_system->getMixer()->mutex());
	const int channels = _channelCount;

	end(kStopped);
	setSource(source);
	setOptions(options);
	_channelCount = channels;
	start();
	return true;
}

bool MixerSound::seek(double time) {
	if (!_stream || !(time >= 0.0 && time <= getDuration()))
		return false;
	Common::StackLock lock(g_system->getMixer()->mutex());
	_stream->seek((uint32)(time * _sampleRate / 1000) * getStep());
	_fraction = 2 << 16;
	_cueLoop = _stream->getCompleteIterations();
	_cueTime = time;
	return true;
}

// The original converts the rate in tenths with a windowed sinc filter, which makes some rates quieter: the sum of its coefficients
static double getRateGain(int tenths) {
	if (tenths == 10)
		return 1.0;
	const int divisor = Common::gcd(tenths, 10), down = tenths / divisor, up = 10 / divisor;
	const int taps = up * ((up >= down ? 8 : 2 * down) | 1);
	const double cutoff = up >= down ? 1.0 : (double)up / down;
	double sum = 0.0;
	for (int i = 0; i < taps; i++) {
		const double w = 2.0 * M_PI * i / taps, x = (i - taps / 2.0) * cutoff * M_PI / up;
		sum += (0.35875 - 0.48829 * cos(w) + 0.14128 * cos(2 * w) - 0.01168 * cos(3 * w)) * (x ? sin(x) / x : 1.0);
	}
	return sum * cutoff * 0.9 / up;
}

void MixerSound::setPlayRate(double rate) {
	if (rate < 0.25 || rate > 4.0 || ABS(rate - _playRate) <= 0.01)
		return;
	Common::StackLock lock(g_system->getMixer()->mutex());
	_playRate = rate;
	_rateGain = getRateGain((int)(rate * 10 + 0.0001));
}

void MixerSound::render(float *samples, int frames, int channels, int rate) {
	if (_status != kPlaying || !_stream)
		return;

	// shortcut: linear interpolation as in the audio mixer. Needs a low pass when high play rates sound rough.
	const int64 step = (int64)((double)_sampleRate * (int)(_playRate * 10 + 0.0001) / 10 / rate * 65536);
	const int sources = _sourceChannels, inputs = _channelCount;
	const int needed = (int)((_fraction + (frames - 1) * step) >> 16) * sources;
	if ((int)_buffer.size() < needed)
		_buffer.resize(needed);
	int count = needed ? _stream->readBuffer(_buffer.data(), needed) : 0;
	const bool isAtEnd = count < needed || (_stream->endOfData() && needed);
	memset(_buffer.data() + count, 0, (needed - count) * sizeof(int16));

	_output.resize(frames * inputs);
	const int16 *input = _buffer.data();
	for (int i = 0; i < frames; i++) {
		for (; _fraction >= 65536; _fraction -= 65536, input += sources) {
			memcpy(_frames[0], _frames[1], sizeof(_frames[0]));
			float frame[kMaxChannels];
			for (int j = 0; j < sources; j++)
				frame[j] = input[j];
			convertFrame(frame, sources, _frames[1], inputs);
		}
		for (int j = 0; j < inputs; j++)
			_output[i * inputs + j] = _frames[0][j] + (_frames[1][j] - _frames[0][j]) * (_fraction / 65536.0f);
		_fraction += step;
	}

	// A reverb depends on the number of channels
	_filters.process(_output.data(), frames, inputs, rate);
	const int outputs = _channels.convert(_output, frames, inputs, rate);

	const float gain = _isMuted ? 0.0f : log10(1.0 + 9.0 * _volume / 255) * _rateGain * (_sampleRate != rate ? 0.9 : 1.0);
	for (int i = 0; i < frames; i++) {
		const float *output = &_output[i * outputs];
		float *sample = samples + i * channels;
		if (channels == 1 && outputs > 1) {
			*sample += (output[0] + output[1]) / 2 * gain;
			continue;
		}

		// Channels without a source are silent, except for the second one
		for (int j = 0; j < channels && j < MAX(outputs, 2); j++)
			sample[j] += output[outputs == 1 ? 0 : j] * gain;
	}
	_elapsedTime += frames * 1000.0 / rate;

	// An echo can go on
	if (isAtEnd && _filters.isSilent()) {
		_status = kStopped;
		_hasEnded = true;
	}
}

void MixerSound::addCuePoints(double from, double to, Common::Array<int> &passed) const {
	for (uint i = 0; i < _cuePoints.size(); i++)
		if (_cuePoints[i].time >= from && _cuePoints[i].time < to)
			passed.push_back(i + 1);
}

// Returns with the sound possibly deleted by a script, the caller has to keep it
void MixerSound::idle() {
	Common::Array<int> passed;
	const Common::Array<CuePoint> cuePoints = _cuePoints;
	bool hasEnded;
	{
		Common::StackLock lock(g_system->getMixer()->mutex());
		_filters.update();
		if (_stream) {
			const int loop = _stream->getCompleteIterations();
			for (; _cueLoop < loop; _cueLoop++) {
				addCuePoints(_cueTime, _loopEndTime, passed);
				_cueTime = _loopStartTime;
			}
			const double time = _hasEnded ? _endTime : getCurrentTime();
			addCuePoints(_cueTime, time, passed);
			_cueTime = time;
			if (!passed.empty())
				_mostRecentCuePoint = passed.back();
		}
		hasEnded = _hasEnded;
		_hasEnded = false;
		if (hasEnded)
			end(kStopped);
	}

	if (!_cuePointCallback.handler.empty()) {
		for (const int number : passed) {
			if (!_mixer)
				return;
			for (auto &it : _mixer->_sounds) {
				if (it.get() == this) {
					Callback(_cuePointCallback).call({ Datum(new SoundObject(it)), Datum(number), Datum(cuePoints[number - 1].name) });
					break;
				}
			}
		}
	}
	if (hasEnded)
		Callback(_endCallback).call({});
}

// Mixers

MixerCore::~MixerCore() {
	for (auto &it : _sounds)
		it->_mixer = nullptr;
}

Status MixerCore::getStatus() {
	if (_status == kStopping && g_system->getMillis() - _stopTime >= (uint32)_bufferSize)
		_status = kStopped;
	return _status;
}

void MixerCore::stop() {
	if (_status != kPlaying && _status != kPaused)
		return;
	for (auto &it : _sounds)
		it->stop();
	// Another sound can be in the channel now
	if (_stream && getSoundManager())
		getSoundManager()->stopSound(_channel);
	_channel = 0;
	_playedFrames = 0;
	_status = kStopping;
	_stopTime = g_system->getMillis();
}

// It is the one of the sound channel: whoever sets it last wins, even if the mixer is muted. The sound is in the centre
// until the channel gets another volume or pan.
// shortcut: the volume is linear as for all channels, the original rounds it down to decibels. Matters when 1 dB does.
void MixerCore::applyVolume(int volume) {
	DirectorSound *sound = getSoundManager();
	if (!_stream || !sound)
		return;
	sound->setChannelVolume(_channel, volume);
	g_system->getMixer()->setChannelBalance(sound->getChannel(_channel)->handle, 0);
}

void MixerCore::reset() {
	stop();
	Common::StackLock lock(g_system->getMixer()->mutex());
	for (auto &it : _sounds)
		it->_mixer = nullptr;
	_sounds.clear();
	_bufferSize = 100;
	_numBuffersToPreload = 0;
	_volume = 255;
	_isMuted = false;
	_channelCount = 2;

	_channels = ChannelMap();
}

MixerSound *MixerCore::find(const Common::String &name) {
	for (auto &it : _sounds)
		if (it->_name.equalsIgnoreCase(name))
			return it.get();
	return nullptr;
}

void MixerCore::remove(MixerSound *sound) {
	Common::StackLock lock(g_system->getMixer()->mutex());
	for (uint i = 0; i < _sounds.size(); i++) {
		if (_sounds[i].get() == sound) {
			sound->_mixer = nullptr;
			_sounds.remove_at(i);
			break;
		}
	}
}

void MixerCore::render(int16 *buffer, int frames) {
	if (_status != kPlaying) {
		memset(buffer, 0, frames * 2 * sizeof(int16));
		return;
	}

	const int rate = _stream->getRate();
	_output.clear();
	_output.resize(frames * _channelCount, 0.0f);
	for (auto &it : _sounds)
		it->render(_output.data(), frames, _channelCount, rate);
	_filters.process(_output.data(), frames, _channelCount, rate);
	const int channels = _channels.convert(_output, frames, _channelCount, rate);

	// It starts within 16 ms
	const uint32 fadeFrames = rate * 16 / 1000;
	for (uint i = 0; i < _output.size() && _playedFrames + i / channels < fadeFrames; i++)
		_output[i] *= (float)(_playedFrames + i / channels) / fadeFrames;

	for (int i = 0; i < frames; i++) {
		const float *output = &_output[i * channels];
		float left = output[0], right = output[channels > 1 ? 1 : 0];
		// What a stereo device plays of more channels: with three and five only the first two
		if (channels == 4) {
			left = left * 0.9f + output[2] * 0.1f;
			right = right * 0.9f + output[3] * 0.1f;
		} else if (channels == 6) {
			left += output[2] * 0.7f + output[4] * 0.24f;
			right += output[2] * 0.7f + output[5] * 0.24f;
		}
		buffer[i * 2] = (int16)CLIP(left, -32768.0f, 32767.0f);
		buffer[i * 2 + 1] = (int16)CLIP(right, -32768.0f, 32767.0f);
	}
	_playedFrames += frames;
}

// The member

CastMember *MixerXtra::createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new MixerCastMember(cast, castId, *xtra);
}

MixerCastMember::MixerCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: XtraCastMember(cast, castId, source), _core(new MixerCore(*this, CastMemberID(castId, cast->_castLibID))) {
	if (_xtraData.empty())
		_isXtraDataOld = true;
	else
		readData();
}

// shortcut: a copy has the settings but neither sound objects nor filters. Measure what the original copies before a movie needs it.
MixerCastMember::MixerCastMember(Cast *cast, uint16 castId, MixerCastMember &source)
		: XtraCastMember(cast, castId, source), _core(new MixerCore(*this, CastMemberID(castId, cast->_castLibID))) {
	source.updateXtraData();
	_xtraData = source._xtraData;
	readData();
}

MixerCastMember::~MixerCastMember() {
	_core->reset();
	if (getSoundManager())
		getSoundManager()->removeIdleSound(this);
}

// Big endian: 1.0 as the version, the settings, the matrix, the number of sound objects and of filters. The original writes the
// size of the matrix in a way which it does not read back and stops there, so that a member comes back without matrix, objects
// and filters.
void MixerCastMember::readData() {
	Common::MemoryReadStream stream(_xtraData.data(), _xtraData.size());
	stream.skip(8);
	_core->_bufferSize = MAX<int>(stream.readSint32BE(), 20);
	_core->_numBuffersToPreload = stream.readSint32BE();
	_core->_volume = CLIP<int>(stream.readSint32BE(), 0, 255);
	_core->_sampleRate = CLIP<int>(stream.readSint32BE(), 8000, 192000);
	_core->_bitDepth = stream.readSint32BE();
	_core->_channelCount = CLIP<int>(stream.readSint32BE(), 1, kMaxChannels);
	_core->_channels._toChannels = MIN<int>(stream.readByte(), kMaxChannels);
	stream.skip(3);
	_core->_channels._useMatrix = stream.readSint32BE() != 0;
	if (stream.err() || stream.eos())
		warning("MixerCastMember::readData(): The data of cast member %d is too short", _castId);
}

void MixerCastMember::updateXtraData() {
	if (!_isXtraDataOld)
		return;
	_isXtraDataOld = false;

	if (!_core->_sounds.empty() || !_core->_filters.getList().u.farr->arr.empty())
		warning("STUB: MixerCastMember::updateXtraData(): The sound objects and filters of cast member %d are not saved", _castId);
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	stream.writeDoubleBE(1.0);
	stream.writeSint32BE(_core->_bufferSize);
	stream.writeSint32BE(_core->_numBuffersToPreload);
	stream.writeSint32BE(_core->_volume);
	stream.writeSint32BE(_core->_sampleRate);
	stream.writeSint32BE(_core->_bitDepth);
	stream.writeSint32BE(_core->_channelCount);
	stream.writeByte(_core->_channels._toChannels);
	stream.writeByte(0);
	stream.writeUint16BE(0);
	stream.writeSint32BE(_core->_channels._useMatrix);

	const ChannelMap::Matrix &matrix = _core->_channels._matrix;
	stream.writeUint32BE(matrix.rows << 16);
	stream.writeUint32BE(matrix.columns << 16);
	for (int i = 0; i < matrix.rows * matrix.columns; i++)
		stream.writeFloatBE(matrix.values[i]);

	stream.writeSint32BE(0);	// Sound objects
	stream.writeSint32BE(0);	// Filters
	_xtraData = Common::Array<byte>(stream.getData(), stream.size());
}

Graphics::MacWidget *MixerCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	return nullptr;	// Not visible on the stage
}

Common::String MixerCastMember::formatInfo() {
	return Common::String::format("mixer Xtra: volume: %d, sampleRate: %d, sound objects: %d", _core->_volume, _core->_sampleRate, _core->_sounds.size());
}

bool MixerCastMember::play() {
	// It does not start again before it has stopped
	if (_core->getStatus() == kStopping)
		return false;
	if (_core->_status == kStopped) {
		DirectorSound *sound = getSoundManager();
		const int channel = sound ? sound->getFreeChannel() : 0;
		if (!channel) {
			warning("MixerCastMember::play(): All sound channels are in use");
			return false;
		}
		_core->_channel = channel;
		debugC(3, kDebugSound, "MixerCastMember::play(): cast member %d in channel %d", _castId, channel);
		_core->_filters.reset();
		_core->_channels.start(_core->_channelCount);

		sound->playStream(*new MixerStream(_core), channel);
		PlayedPart &part = sound->getChannel(channel)->part;
		part.isOfXtra = true;
		part.isOfMixer = true;
		_core->applyVolume(_core->_isMuted ? 0 : _core->_volume);
		sound->removeIdleSound(this);
		sound->addIdleSound(this);
	}
	_core->_status = kPlaying;
	return true;
}

void MixerCastMember::idle() {
	if (_erase) {
		_core->reset();
		getSoundManager()->removeIdleSound(this);
		return;
	}
	// A script can delete all of this
	const Common::SharedPtr<MixerCore> core = _core;
	const Common::Array<Common::SharedPtr<MixerSound> > sounds = core->_sounds;
	{
		Common::StackLock lock(g_system->getMixer()->mutex());
		core->_filters.update();
	}
	for (auto &it : sounds)
		if (it->_mixer == core.get())
			it->idle();
}

static void setMatrix(ChannelMap &channels, const Datum &value) {
	const MatrixObject *matrix = LingoMatrix::toMatrix(value);
	Common::StackLock lock(g_system->getMixer()->mutex());
	if (!matrix)
		g_lingo->lingoError("Wrong type");
	else if (!channels.setMatrix(*matrix))
		g_lingo->lingoError("Value out of range");
}

static Datum makeSoundList(const MixerCore &core) {
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	for (auto &it : core._sounds)
		list.u.farr->arr.push_back(Datum(new SoundObject(it)));
	return list;
}

bool MixerCastMember::hasProp(const Common::String &propName) {
	return isIn(mixerProps, propName) || isIn(mixerReadOnlyProps, propName) || XtraCastMember::hasProp(propName);
}

Datum MixerCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("bufferSize"))
		return Datum(_core->_bufferSize);
	if (propName.equalsIgnoreCase("numBuffersToPreload"))
		return Datum(_core->_numBuffersToPreload);
	if (propName.equalsIgnoreCase("volume"))
		return Datum(_core->_volume);
	if (propName.equalsIgnoreCase("toChannels"))
		return Datum(_core->_channels._toChannels);
	if (propName.equalsIgnoreCase("useMatrix"))
		return Datum((int)_core->_channels._useMatrix);
	if (propName.equalsIgnoreCase("sampleRate"))
		return Datum(_core->_sampleRate);
	if (propName.equalsIgnoreCase("bitDepth"))
		return Datum(_core->_bitDepth);
	if (propName.equalsIgnoreCase("channelCount"))
		return Datum(_core->_channelCount);
	if (propName.equalsIgnoreCase("sampleRateMode"))
		return makeSymbol("manual");
	if (propName.equalsIgnoreCase("isMuted"))
		return Datum((int)_core->_isMuted);
	if (propName.equalsIgnoreCase("channel"))
		return Datum(_core->_channel);
	if (propName.equalsIgnoreCase("status"))
		return makeSymbol(statusNames[_core->getStatus()]);
	if (propName.equalsIgnoreCase("elapsedTime"))
		return Datum((int)((int64)_core->_playedFrames * 1000 / _core->_sampleRate));
	if (propName.equalsIgnoreCase("isSaving"))
		return Datum(0);
	if (propName.equalsIgnoreCase("panMatrix"))
		return _core->_channels.getMatrix();
	if (propName.equalsIgnoreCase("filterList"))
		return _core->_filters.getList();
	if (propName.equalsIgnoreCase("soundObjectList"))
		return makeSoundList(*_core);
	return XtraCastMember::getProp(propName);
}

void MixerCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (isIn(mixerReadOnlyProps, propName)) {
		if (propName.equalsIgnoreCase("panMatrix"))
			setMatrix(_core->_channels, value);
		else
			g_lingo->lingoError("Property not found");
		return;
	}
	if (!isIn(mixerProps, propName)) {
		XtraCastMember::setProp(propName, value, force);
		return;
	}
	if (propName.equalsIgnoreCase("isMuted")) {
		g_lingo->lingoError("Cannot set this property");
		return;
	}
	if (propName.equalsIgnoreCase("sampleRateMode")) {
		// Always reads as #manual, but with the others the format cannot be set
		if (value.type == SYMBOL && (value.u.s->equalsIgnoreCase("optimized") || value.u.s->equalsIgnoreCase("bestOfSoundObjects")))
			_core->_isFormatFixed = true;
		else if (value.type == SYMBOL && value.u.s->equalsIgnoreCase("manual"))
			_core->_isFormatFixed = false;
		return;
	}

	// The format is fixed while it plays, wrong values are ignored
	const bool isChangeable = _core->getStatus() == kStopped;
	const bool isFormat = propName.equalsIgnoreCase("sampleRate") || propName.equalsIgnoreCase("bitDepth") || propName.equalsIgnoreCase("channelCount");
	const bool isChannels = propName.equalsIgnoreCase("toChannels"), isMatrix = propName.equalsIgnoreCase("useMatrix");
	if (isMatrix ? value.type != INT : !isNumber(value)) {
		if (!isFormat)
			g_lingo->lingoError(isChannels || isMatrix ? "Floating point number expected" : "Integer expected");
		return;
	}

	const int number = roundToInt(value);
	if (propName.equalsIgnoreCase("bufferSize")) {
		if (number >= 20 && isChangeable)
			_core->_bufferSize = (int)CLIP<double>(value.asFloat(), 0, 2147483640) / 10 * 10;
	} else if (propName.equalsIgnoreCase("numBuffersToPreload")) {
		if (number >= 0)
			_core->_numBuffersToPreload = number;
	} else if (propName.equalsIgnoreCase("volume")) {
		_core->_volume = CLIP(number, 0, 255);
		_core->applyVolume(_core->_volume);
	} else if (isChannels) {
		if (number >= 1 && number <= 6)
			_core->_channels.setToChannels(number);
	} else if (isMatrix) {
		_core->_channels._useMatrix = number != 0;
	} else if (!isChangeable || _core->_isFormatFixed) {
		return;
	} else if (propName.equalsIgnoreCase("sampleRate")) {
		_core->_sampleRate = CLIP(number, 8000, 192000);
	} else if (propName.equalsIgnoreCase("bitDepth")) {
		if (number == 8 || number == 16 || number == 24 || number == 32)
			_core->_bitDepth = number;
	} else if (number >= 1 && number <= 6) {
		_core->_channelCount = number;
	}
	_isXtraDataOld = true;
	setModified(true);
}

// Methods of the member

static MixerCastMember *getMe() {
	return static_cast<MixerCastMember *>(g_lingo->_state->me.u.obj);
}

static Common::Array<Datum> popArgs(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	return args;
}

// The result is VOID after an error
static void fail(const char *text) {
	g_lingo->lingoError("%s", text);
	g_lingo->pushVoid();
}

static MixerSound *findSound(MixerCore &core, const Datum &d) {
	if (d.type == STRING)
		return core.find(*d.u.s);
	MixerSound *sound = toSound(d);
	return sound && sound->_mixer == &core ? sound : nullptr;
}

// play(), pause() and stop(), also for a list of names and objects. Then all others stay as they are, and only play() has
// an effect on the mixer itself
template<int action>
static void m_mixerPlay(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs > 1) {
		fail("Wrong number of parameters");
		return;
	}
	const bool isPart = nargs == 1 && !args[0].isVoid();
	if (isPart && args[0].type != ARRAY && args[0].type != STRING) {
		fail("Invalid parameter");
		return;
	}

	const Common::SharedPtr<MixerCore> core = getMe()->_core;
	if (action == kPlaying) {
		if (!getMe()->play()) {
			g_lingo->pushVoid();
			return;
		}
	}

	Common::Array<MixerSound *> sounds;
	if (!isPart) {
		for (auto &it : core->_sounds)
			sounds.push_back(it.get());
	} else if (args[0].type == ARRAY) {
		for (auto &it : args[0].u.farr->arr)
			if (MixerSound *sound = findSound(*core, it))
				sounds.push_back(sound);
	}
	for (MixerSound *sound : sounds) {
		if (action == kPlaying)
			sound->play();
		else if (action == kPaused)
			sound->pause();
		else
			sound->stop();
	}
	if (!isPart && action == kStopped)
		core->stop();
	else if (!isPart && action == kPaused && core->_status == kPlaying)
		core->_status = kPaused;
	g_lingo->pushVoid();
}

template<bool isMuted>
static void m_mixerMute(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs) {
		fail("Zero parameters expected");
		return;
	}
	MixerCore &core = *getMe()->_core;
	if (core._isMuted != isMuted) {
		core._isMuted = isMuted;
		core.applyVolume(isMuted ? 0 : core._volume);
	}
	g_lingo->pushVoid();
}

static void m_mixerReset(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs) {
		fail("Zero parameters expected");
		return;
	}

	const Status status = getMe()->_core->getStatus();
	const bool isStopped = status != kPlaying && status != kPaused;
	if (isStopped)
		getMe()->_core->reset();
	g_lingo->push(Datum((int)isStopped));
}

static void m_mixerSetModified(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs) {
		fail("Zero parameters expected");
		return;
	}
	getMe()->setModified(true);
	g_lingo->pushVoid();
}

static void m_createSoundObject(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	const CastMember *member = nargs > 1 && args[1].type == CASTREF ? g_director->getCurrentMovie()->getCastMember(*args[1].u.cast) : nullptr;
	if (nargs > 1 && args[0].type == STRING && args[1].type == SYMBOL) {
		g_lingo->push(getStub("createSoundObject(): A handler as the source"));
		return;
	}
	if (nargs < 2 || args[0].type != STRING || (args[1].type != STRING && (!member || member->_erase || member->_type != kCastSound)) ||
			(nargs > 2 && args[2].type != PARRAY)) {
		fail("Wrong type");
		return;
	}
	if (args[0].u.s->empty()) {
		fail("Invalid parameter");
		return;
	}

	MixerCore &core = *getMe()->_core;
	if (core.find(*args[0].u.s)) {
		fail("SoundObject Already Exists");
		return;
	}
	const Common::SharedPtr<MixerSound> sound(new MixerSound(*args[0].u.s));
	if ((args[1].type == STRING && findAudioPath(*args[1].u.s).empty()) || !sound->setSource(args[1])) {
		fail("File not found");
		return;
	}
	if (nargs > 2)
		sound->setOptions(args[2]);
	sound->_mixer = &core;
	{
		Common::StackLock lock(g_system->getMixer()->mutex());
		core._sounds.push_back(sound);
	}
	g_lingo->push(Datum(new SoundObject(sound)));
}

static void m_getSoundObject(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs != 1) {
		fail("One parameter expected");
		return;
	}
	if (args[0].type != STRING) {
		fail("Wrong type");
		return;
	}
	for (auto &it : getMe()->_core->_sounds) {
		if (it->_name.equalsIgnoreCase(*args[0].u.s)) {
			g_lingo->push(Datum(new SoundObject(it)));
			return;
		}
	}
	g_lingo->pushVoid();
}

static void m_getSoundObjectList(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs) {
		fail("Zero parameters expected");
		return;
	}
	g_lingo->push(makeSoundList(*getMe()->_core));
}

static void m_deleteSoundObject(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs != 1) {
		fail("One parameter expected");
		return;
	}
	if (args[0].type != STRING && !toSound(args[0])) {
		fail("Wrong type");
		return;
	}
	MixerSound *sound = findSound(*getMe()->_core, args[0]);
	if (!sound) {
		fail("Error");
		return;
	}
	getMe()->_core->remove(sound);
	g_lingo->pushVoid();
}

static void m_mixerStub(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getStub("save(), startSave(), stopSave(), swap(), mix() and the callbacks for byte arrays"));
}

static const MethodProto mixerMethods[] = {
	{ "createSoundObject",		m_createSoundObject,		-1, 0, 1150 },
	{ "deleteSoundObject",		m_deleteSoundObject,		-1, 0, 1150 },
	{ "getSoundObject",			m_getSoundObject,			-1, 0, 1150 },
	{ "getSoundObjectList",		m_getSoundObjectList,		-1, 0, 1150 },
	{ "mute",					m_mixerMute<true>,			-1, 0, 1150 },
	{ "pause",					m_mixerPlay<kPaused>,		-1, 0, 1150 },
	{ "play",					m_mixerPlay<kPlaying>,		-1, 0, 1150 },
	{ "reset",					m_mixerReset,				-1, 0, 1150 },
	{ "setModified",			m_mixerSetModified,			-1, 0, 1150 },
	{ "stop",					m_mixerPlay<kStopped>,		-1, 0, 1150 },
	{ "unmute",					m_mixerMute<false>,			-1, 0, 1150 },
	{ "mix",					m_mixerStub,				-1, 0, 1150 },
	{ "registerByteArrayCallback", m_mixerStub,				-1, 0, 1150 },
	{ "save",					m_mixerStub,				-1, 0, 1150 },
	{ "startSave",				m_mixerStub,				-1, 0, 1150 },
	{ "stopSave",				m_mixerStub,				-1, 0, 1150 },
	{ "swap",					m_mixerStub,				-1, 0, 1150 },
	{ "unregisterByteArrayCallback", m_mixerStub,			-1, 0, 1150 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol MixerCastMember::getMethod(const Common::String &methodName) {
	for (const MethodProto *method = mixerMethods; method->name; method++) {
		if (!methodName.equalsIgnoreCase(method->name))
			continue;
		Symbol sym;
		sym.name = new Common::String(method->name);
		sym.type = HBLTIN;
		sym.nargs = method->minArgs;
		sym.maxArgs = method->maxArgs;
		sym.u.bltin = method->func;
		sym.target = this;
		return sym;
	}
	return XtraCastMember::getMethod(methodName);
}

// Sound objects

Datum SoundObject::getProp(const Common::String &propName) {
	MixerSound &sound = *_sound;
	if (propName.equalsIgnoreCase("name"))
		return Datum(sound._name);
	if (propName.equalsIgnoreCase("volume"))
		return Datum(sound._volume);
	if (propName.equalsIgnoreCase("playRate"))
		return Datum(sound._playRate);
	if (propName.equalsIgnoreCase("toChannels"))
		return Datum(sound._channels._toChannels);
	if (propName.equalsIgnoreCase("useMatrix"))
		return Datum((int)sound._channels._useMatrix);
	if (propName.equalsIgnoreCase("loopCount"))
		return Datum(sound._loopCount);
	if (propName.equalsIgnoreCase("startTime"))
		return Datum(sound._startTime);
	if (propName.equalsIgnoreCase("endTime"))
		return Datum(sound._endTime);
	if (propName.equalsIgnoreCase("loopStartTime"))
		return Datum(sound._loopStartTime);
	if (propName.equalsIgnoreCase("loopEndTime"))
		return Datum(sound._loopEndTime);
	if (propName.equalsIgnoreCase("preLoadTime"))
		return Datum(sound._preLoadTime);
	if (propName.equalsIgnoreCase("member"))
		return sound._path.empty() ? Datum(sound._member) : Datum();
	if (propName.equalsIgnoreCase("sourceName"))
		return sound._path.empty() ? Datum() : Datum(sound._path);
	if (propName.equalsIgnoreCase("sourceType"))
		return Datum(sound._path.empty() ? 0 : 1);
	if (propName.equalsIgnoreCase("mixer"))
		return Datum(sound._mixer->_member);
	if (propName.equalsIgnoreCase("filterList"))
		return sound._filters.getList();
	if (propName.equalsIgnoreCase("isMuted"))
		return Datum((int)sound._isMuted);
	if (propName.equalsIgnoreCase("status"))
		return makeSymbol(statusNames[sound.getStatus()]);
	if (propName.equalsIgnoreCase("duration"))
		return Datum(sound.getDuration());
	if (propName.equalsIgnoreCase("sampleCount"))
		return Datum((int)sound._sampleCount);
	if (propName.equalsIgnoreCase("sampleRate"))
		return Datum(sound._sampleRate);
	if (propName.equalsIgnoreCase("sampleSize") || propName.equalsIgnoreCase("bitDepth"))
		return Datum(sound._sampleSize);
	if (propName.equalsIgnoreCase("channelCount"))
		return Datum(sound._channelCount);
	if (propName.equalsIgnoreCase("percentStreamed") || propName.equalsIgnoreCase("isSaving"))
		return Datum(0);
	if (propName.equalsIgnoreCase("connectionStatus"))
		return makeSymbol("idle");
	if (propName.equalsIgnoreCase("mostRecentCuePoint"))
		return Datum(sound._mostRecentCuePoint);
	if (propName.equalsIgnoreCase("panMatrix"))
		return sound._channels.getMatrix();

	Common::StackLock lock(g_system->getMixer()->mutex());
	const bool isActive = sound.getStatus() == kPlaying || sound.getStatus() == kPaused;
	if (propName.equalsIgnoreCase("currentTime"))
		return Datum(isActive ? sound.getCurrentTime() : 0.0);
	if (propName.equalsIgnoreCase("elapsedTime"))
		return Datum(isActive ? sound._elapsedTime : 0.0);
	if (propName.equalsIgnoreCase("loopsRemaining"))
		return Datum(sound.getLoopsRemaining());
	return Datum();
}

void SoundObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	MixerSound &sound = *_sound;
	if (propName.equalsIgnoreCase("panMatrix")) {
		setMatrix(sound._channels, value);
		return;
	}
	if (isIn(soundReadOnlyProps, propName)) {
		g_lingo->lingoError(propName.equalsIgnoreCase("filterList") ? "Wrong number of parameters" : "Cannot set this property");
		return;
	}
	if (propName.equalsIgnoreCase("name")) {
		if (value.type == STRING)
			sound._name = *value.u.s;
		else
			g_lingo->lingoError("String expected");
		return;
	}

	const bool isInt = propName.equalsIgnoreCase("volume") || propName.equalsIgnoreCase("loopCount") || propName.equalsIgnoreCase("preLoadTime");
	if (!isNumber(value) || (value.type == FLOAT && propName.equalsIgnoreCase("useMatrix"))) {
		g_lingo->lingoError(isInt ? "Integer expected" : "Floating point number expected");
		return;
	}
	if (propName.equalsIgnoreCase("volume")) {
		sound._volume = CLIP(roundToInt(value), 0, 255);
	} else if (propName.equalsIgnoreCase("playRate")) {
		sound.setPlayRate(value.asFloat());
	} else if (propName.equalsIgnoreCase("toChannels")) {
		if (roundToInt(value) >= 1 && roundToInt(value) <= 6)
			sound._channels.setToChannels(roundToInt(value));
	} else if (propName.equalsIgnoreCase("useMatrix")) {
		sound._channels._useMatrix = value.asInt() != 0;
		if (sound._channels._useMatrix && !sound._channels._toChannels)
			sound._channels.setToChannels(sound._channelCount);
	} else if (sound.getStatus() == kPlaying || sound.getStatus() == kPaused) {
		// The rest does not change
	} else if (propName.equalsIgnoreCase("loopCount")) {
		sound._loopCount = roundToInt(value);
	} else if (propName.equalsIgnoreCase("preLoadTime")) {
		sound._preLoadTime = roundToInt(value);
	} else if (propName.equalsIgnoreCase("startTime")) {
		sound._startTime = value.asFloat();
	} else if (propName.equalsIgnoreCase("endTime")) {
		sound._endTime = value.asFloat();
	} else if (propName.equalsIgnoreCase("loopStartTime")) {
		sound._loopStartTime = value.asFloat();
	} else {
		sound._loopEndTime = value.asFloat();
	}
}

// Returns nullptr and the result for a sound which does not exist anymore
static MixerSound *getSound(int nargs, Common::Array<Datum> &args) {
	args = popArgs(nargs);
	const SoundObject *me = static_cast<SoundObject *>(g_lingo->_state->me.u.obj);
	if (me->isValid())
		return me->_sound.get();
	fail("Handler not found in object");
	return nullptr;
}

template<int action>
static void m_soundPlay(int nargs) {
	Common::Array<Datum> args;
	MixerSound *sound = getSound(nargs, args);
	if (!sound)
		return;
	if (action == kPlaying)
		sound->play();
	else if (action == kPaused)
		sound->pause();
	else
		sound->stop();
	g_lingo->pushVoid();
}

template<bool isMuted>
static void m_soundMute(int nargs) {
	Common::Array<Datum> args;
	if (MixerSound *sound = getSound(nargs, args)) {
		sound->_isMuted = isMuted;
		g_lingo->pushVoid();
	}
}

static void m_soundBreakLoop(int nargs) {
	Common::Array<Datum> args;
	if (MixerSound *sound = getSound(nargs, args)) {
		sound->breakLoop();
		g_lingo->pushVoid();
	}
}

static void m_soundSeek(int nargs) {
	Common::Array<Datum> args;
	if (MixerSound *sound = getSound(nargs, args))
		g_lingo->push(Datum(nargs && isNumber(args[0]) && sound->seek(args[0].asFloat()) ? 1 : 0));
}

static void m_soundMoveTo(int nargs) {
	Common::Array<Datum> args;
	MixerSound *sound = getSound(nargs, args);
	if (!sound)
		return;
	if (nargs != 1) {
		fail("One parameter expected");
		return;
	}
	MixerCastMember *mixer = toMixer(args[0]);
	if (!mixer) {
		fail("Wrong type");
		return;
	}

	const Common::SharedPtr<MixerSound> self = static_cast<SoundObject *>(g_lingo->_state->me.u.obj)->_sound;
	sound->_mixer->remove(sound);
	Common::StackLock lock(g_system->getMixer()->mutex());
	sound->end(kStopped);
	self->_mixer = mixer->_core.get();
	mixer->_core->_sounds.push_back(self);
	g_lingo->pushVoid();
}

static void m_soundReplaceMember(int nargs) {
	Common::Array<Datum> args;
	MixerSound *sound = getSound(nargs, args);
	if (!sound)
		return;
	const CastMember *member = nargs && args[0].type == CASTREF ? g_director->getCurrentMovie()->getCastMember(*args[0].u.cast) : nullptr;
	if (!member || member->_type != kCastSound) {
		g_lingo->pushVoid();
		return;
	}
	g_lingo->push(Datum(sound->replace(args[0], nargs > 1 ? args[1] : Datum()) ? 1 : 0));
}

template<bool isCuePoint>
static void m_soundRegister(int nargs) {
	Common::Array<Datum> args;
	MixerSound *sound = getSound(nargs, args);
	if (!sound)
		return;
	if (nargs < 1 || nargs > 2) {
		fail("Two parameters expected");
		return;
	}
	if (args[0].type != SYMBOL) {
		fail("Symbol expected");
		return;
	}
	Callback callback;
	callback.handler = *args[0].u.s;
	if (nargs > 1) {
		callback.object = args[1];
		if (args[1].type != OBJECT || args[1].u.obj->getMethod(callback.handler).type == VOIDSYM) {
			fail("Handler not found in object");
			return;
		}
	}
	(isCuePoint ? sound->_cuePointCallback : sound->_endCallback) = callback;
	g_lingo->pushVoid();
}

template<bool isCuePoint>
static void m_soundUnregister(int nargs) {
	Common::Array<Datum> args;
	if (MixerSound *sound = getSound(nargs, args)) {
		(isCuePoint ? sound->_cuePointCallback : sound->_endCallback) = Callback();
		g_lingo->pushVoid();
	}
}

static const MethodProto soundMethods[] = {
	{ "breakLoop",				m_soundBreakLoop,			-1, 0, 1150 },
	{ "moveTo",					m_soundMoveTo,				-1, 0, 1150 },
	{ "mute",					m_soundMute<true>,			-1, 0, 1150 },
	{ "pause",					m_soundPlay<kPaused>,		-1, 0, 1150 },
	{ "play",					m_soundPlay<kPlaying>,		-1, 0, 1150 },
	{ "registerCuePointCallback", m_soundRegister<true>,	-1, 0, 1150 },
	{ "registerEndOfSpoolCallback", m_soundRegister<false>,	-1, 0, 1150 },
	{ "replaceMember",			m_soundReplaceMember,		-1, 0, 1150 },
	{ "seek",					m_soundSeek,				-1, 0, 1150 },
	{ "stop",					m_soundPlay<kStopped>,		-1, 0, 1150 },
	{ "unmute",					m_soundMute<false>,			-1, 0, 1150 },
	{ "unregisterCuePointCallback", m_soundUnregister<true>, -1, 0, 1150 },
	{ "unregisterEndOfSpoolCallback", m_soundUnregister<false>, -1, 0, 1150 },
	{ "registerByteArrayCallback", m_mixerStub,				-1, 0, 1150 },
	{ "save",					m_mixerStub,				-1, 0, 1150 },
	{ "startSave",				m_mixerStub,				-1, 0, 1150 },
	{ "stopSave",				m_mixerStub,				-1, 0, 1150 },
	{ "unregisterByteArrayCallback", m_mixerStub,			-1, 0, 1150 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void MixerXtra::initMethods() {
	SoundObject::initMethods(soundMethods);
}

void MixerXtra::cleanupMethods() {
	SoundObject::cleanupMethods();
}

} // End of namespace Director
