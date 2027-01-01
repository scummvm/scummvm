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
#include "director/lingo/xtras/f/fileio.h"

/*
new(#mixer), Director 11.5: a member which plays any number of sound objects in one sound channel, the last free one.

Properties: bufferSize 100 (from 20, steps of 10), numBuffersToPreload 0, volume 255, toChannels 0 (1 to 6), useMatrix 0,
panMatrix, sampleRate 44100 (8000 to 192000), bitDepth 24 (8, 16, 24, 32), channelCount 2 (1 to 6), sampleRateMode #manual
Read only: isMuted, channel, status (#stopped, #playing, #paused, #stopping), elapsedTime, isSaving, filterList, soundObjectList
Methods: createSoundObject(name, member or file {, options}), getSoundObject(name), getSoundObjectList(),
deleteSoundObject(name or object), play(), pause(), stop() {each also with a list of names and objects}, mute(), unmute(), reset(),
swap(place, place) in the list of the sound objects, mix(sound object)

createSoundObject(name, #handler {, object} {, options}): the handler gets an empty byte array which it fills, and returns 0 with
the last data. Options: sampleRate 48000, channelCount 2, bitDepth 16.
Mixers and sound objects: registerByteArrayCallback(#preFilter or #postFilter, #handler {, object} {, #readOnly or #readWrite}),
unregisterByteArrayCallback({which}). The handler gets a byte array with the samples, bits, rate and number of channels.

save(path of a .wav file) writes all of it at once, startSave({bits, rate, channels, }path) and stopSave() what it plays. The
file has the format of the mixer or sound object, and all but its own volume.

Sound objects
Properties: name, volume 255, playRate 1.0 (0.25 to 4.0), toChannels 0, useMatrix 0, and while it is stopped: loopCount 1 (0 is
forever), panMatrix, startTime, endTime, loopStartTime, loopEndTime (ms), preLoadTime
Read only: member, sourceName, sourceType (0 member, 1 file, 4 handler), mixer, filterList, isMuted, status, currentTime, elapsedTime,
duration, loopsRemaining, sampleCount, sampleRate, sampleSize, bitDepth, channelCount, percentStreamed, connectionStatus,
mostRecentCuePoint, isSaving, saveProgress (0, 100 after save())
Methods: play(), pause(), stop(), mute(), unmute(), breakLoop(), seek(ms), moveTo(mixer), replaceMember(member {, options}),
registerCuePointCallback(#handler {, object}): called with the sound object, the number and the name
registerEndOfSpoolCallback(#handler {, object}), unregisterCuePointCallback(), unregisterEndOfSpoolCallback()

panMatrix is a matrix with a row for each input channel and a column for each output channel, from 0 to 5. It needs useMatrix and
the same numbers of channels as the sound (or the mixer: channelCount) and toChannels. Reading it gives the one in use.

Missing
- the sound objects and filters of a member in a file, see readData()
- .mp4 files of save() and startSave(): there is no encoder for AAC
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
	"percentStreamed", "connectionStatus", "mostRecentCuePoint", "isSaving", "saveProgress", "panMatrix", nullptr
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

Datum Callback::call(const Common::Array<Datum> &args, bool hasResult) const {
	if (handler.empty() || (object.type == OBJECT && object.u.obj->getMethod(handler).type == VOIDSYM))
		return Datum();

	const Common::String name = handler;	// It can unregister itself
	const int frame = g_lingo->_state->callstack.size();
	const int count = object.isVoid() ? 0 : 1;
	if (count)
		g_lingo->push(object);
	for (auto &it : args)
		g_lingo->push(it);
	LC::call(name, args.size() + count, hasResult);
	g_lingo->execute(frame);

	return hasResult ? g_lingo->pop() : Datum();
}

// The samples are as large as those with 16 bits
static void addSample(Common::Array<byte> &data, float sample, int bits) {
	const float value = CLIP(sample, -32768.0f, 32767.0f);
	const int32 number = bits == 8 ? (int32)floor(value / 256) + 128 : (int32)(value * (1 << (bits - 16)));
	for (int i = 0; i < bits; i += 8)
		data.push_back(number >> i);
}

static float getSample(const byte *data, int bits) {
	switch (bits) {
	case 8:
		return (*data - 128) * 256.0f;
	case 16:
		return (int16)READ_LE_UINT16(data);
	case 24:
		return (int32)(READ_LE_UINT24(data) << 8) / 65536.0f;
	default:
		return (int32)READ_LE_UINT32(data) / 65536.0f;
	}
}

void ByteCallback::call(Common::Array<float> &samples, uint count, int bits, int rate, int channels) const {
	if (callback.handler.empty() || !count)
		return;

	ByteArrayObject *bytes = new ByteArrayObject();
	const Datum datum(bytes);
	bytes->_data.reserve(count * bits / 8);
	for (uint i = 0; i < count; i++)
		addSample(bytes->_data, samples[i], bits);

	bytes->_pos = bytes->_data.size();
	const bool isChanged = isWritable;	// It can unregister itself
	callback.call({ datum, Datum(bits), Datum((double)rate), Datum(channels) });
	for (uint i = 0; isChanged && i < count && (i + 1) * bits / 8 <= bytes->_data.size(); i++)
		samples[i] = getSample(&bytes->_data[i * bits / 8], bits);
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

// The original converts rates (the play rate in tenths) with a windowed sinc filter, which makes some rates quieter: the sum of its coefficients
static double getRateGain(int from, int to) {
	if (from == to)
		return 1.0;

	const int divisor = Common::gcd(from, to), down = from / divisor, up = to / divisor;
	const int taps = up * ((up >= down ? 8 : 2 * down) | 1);
	const double cutoff = up >= down ? 1.0 : (double)up / down;
	double sum = 0.0;
	for (int i = 0; i < taps; i++) {
		const double w = 2.0 * M_PI * i / taps, x = (i - taps / 2.0) * cutoff * M_PI / up;
		sum += (0.35875 - 0.48829 * cos(w) + 0.14128 * cos(2 * w) - 0.01168 * cos(3 * w)) * (x ? sin(x) / x : 1.0);
	}

	return sum * cutoff * 0.9 / up;
}

// Files

void WaveWriter::write(const float *samples, int frames, int channels, int rate, double gain) {
	for (int i = 0; i < frames; i++, samples += channels) {
		float frame[kMaxChannels];
		convertFrame(samples, channels, frame, _channels);
		for (; _time <= 1.0; _time += (double)rate / _rate)
			for (int j = 0; j < _channels; j++)
				addSample(_data, (_last[j] + (frame[j] - _last[j]) * _time) * gain, _bits);

		_time -= 1.0;
		memcpy(_last, frame, sizeof(_last));
	}
}

WaveWriter::~WaveWriter() {
	const bool isExtended = _bits > 16 || _channels > 2;
	const int frameSize = _channels * _bits / 8, formatSize = isExtended ? 40 : 16;
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	stream.writeUint32BE(MKTAG('R', 'I', 'F', 'F'));
	stream.writeUint32LE(4 + 8 + formatSize + 8 + _data.size());
	stream.writeUint32BE(MKTAG('W', 'A', 'V', 'E'));
	stream.writeUint32BE(MKTAG('f', 'm', 't', ' '));
	stream.writeUint32LE(formatSize);
	stream.writeUint16LE(isExtended ? 0xfffe : 1);
	stream.writeUint16LE(_channels);
	stream.writeUint32LE(_rate);
	stream.writeUint32LE(_rate * frameSize);
	stream.writeUint16LE(frameSize);
	stream.writeUint16LE(_bits);

	if (isExtended) {
		static const byte pcm[16] = { 1, 0, 0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71 };
		stream.writeUint16LE(22);
		stream.writeUint16LE(_bits);
		stream.writeUint32LE(0);
		stream.write(pcm, sizeof(pcm));
	}

	stream.writeUint32BE(MKTAG('d', 'a', 't', 'a'));
	stream.writeUint32LE(_data.size());
	stream.write(_data.data(), _data.size());
	if (!FileIOXtra::writeFile(_path, Common::Array<byte>(stream.getData(), stream.size())))
		warning("WaveWriter: Cannot write %s", _path.c_str());
}

// Sounds

MixerSound::MixerSound(const Common::String &name) : _name(name) {
}

// The decoders know one or two channels, and not the files which save() has written. Returns nullptr for all others.
static Audio::SeekableAudioStream *openWave(const Common::String &path, int &channels, int &bits) {
	const Common::Path found = findAudioPath(path);
	const bool isSaved = found.empty();
	Common::ScopedPtr<Common::SeekableReadStream> file(isSaved ? FileIOXtra::openFile(path) : Common::MacResManager::openFileOrDataFork(found));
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

			const uint16 fileBits = file->readUint16LE();
			if (format == 0xfffe && size >= 26) {
				file->skip(8);
				format = file->readUint16LE();
			}

			if (channels <= 2 && !isSaved)
				return nullptr;

			if (format != 1 || channels < 1 || channels > kMaxChannels || fileBits < 8 || fileBits > 24 || fileBits % 8 || rate <= 0 || rate > 192000) {
				warning("openWave(): Unsupported format %d of %s, %d channels, %d bits", format, path.c_str(), channels, fileBits);
				return nullptr;
			}

			bits = fileBits;
			flags = bits == 8 ? Audio::FLAG_UNSIGNED : Audio::FLAG_LITTLE_ENDIAN | (bits == 16 ? Audio::FLAG_16BITS : Audio::FLAG_24BITS);
		} else if (tag == MKTAG('d', 'a', 't', 'a') && rate) {
			const int frameSize = channels * bits / 8;
			const int64 length = (MIN<int64>(end, file->size()) - start) / frameSize * frameSize;
			return Audio::makeRawStream(new Common::SeekableSubReadStream(file.release(), start, start + length, DisposeAfterUse::YES), channels > 2 ? rate * channels : rate, flags | (channels == 2 ? Audio::FLAG_STEREO : 0));
		}

		file->seek(end + (size & 1));
	}

	return nullptr;
}

Audio::SeekableAudioStream *MixerSound::openSource() {
	Audio::AudioStream *stream = nullptr;
	if (!_path.empty()) {
		if (Audio::SeekableAudioStream *source = openWave(_path, _sourceChannels, _sampleSize))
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

// The samples come from the script: with 16 bits, 48000 Hz and two channels if nothing else is given
void MixerSound::setHandler(const Callback &handler, const Datum &options) {
	_source = handler;
	_sampleRate = 48000;
	_sampleSize = 16;
	_channelCount = 2;
	_endTime = -1.0;

	if (options.type == PARRAY) {
		for (auto &it : options.u.parr->arr) {
			if ((it.p.type != SYMBOL && it.p.type != STRING) || !isNumber(it.v))
				continue;

			const int value = roundToInt(it.v);
			if (it.p.u.s->equalsIgnoreCase("sampleRate"))
				_sampleRate = CLIP(value, 8000, 192000);
			else if (it.p.u.s->equalsIgnoreCase("channelCount"))
				_channelCount = CLIP<int>(value, 1, kMaxChannels);
			else if (it.p.u.s->equalsIgnoreCase("bitDepth") && (value == 8 || value == 24 || value == 32))
				_sampleSize = value;
		}
	}

	_sourceChannels = _channelCount;
}

bool MixerSound::setSource(const Datum &source) {
	_source = Callback();
	_member = CastMemberID();
	_path.clear();
	if (source.type == CASTREF)
		_member = *source.u.cast;
	else
		_path = source.asString();

	_sampleSize = _path.empty() ? 16 : AudioFileDecoder(_path).getSampleSize();
	Common::ScopedPtr<Audio::SeekableAudioStream> stream(openSource());
	const int step = getStep();
	_cuePoints.clear();
	_sampleRate = stream ? stream->getRate() / step : 0;
	_sampleCount = stream ? stream->getLength().totalNumberOfFrames() / step : 0;
	_channelCount = stream ? _sourceChannels : 0;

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
	if (_stream && (_status == kPlaying || _status == kPaused))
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
	_fraction = 2 << 16;	// Both frames are missing
	memset(_frames, 0, sizeof(_frames));
	_sourceData.clear();
	_isSourceDone = false;
	if (!_source.handler.empty()) {
		_stream.reset();
		return;
	}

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
	_cueLoop = 0;
	_cueTime = time;
}

void MixerSound::start() {
	Common::StackLock lock(g_system->getMixer()->mutex());
	openPart(_startTime);
	if (!_stream && _source.handler.empty())
		return;
	_filters.reset();
	_channels.start(_channelCount);

	_currentVolume = _targetVolume = 255;
	_elapsedTime = 0.0;
	_mostRecentCuePoint = 0;
	_hasEnded = false;
	_status = kPlaying;
	debugC(3, kDebugSound, "MixerSound::start(): %s, from %g to %g ms, %d times from %g to %g ms", _name.c_str(), _startTime, _endTime, _loopCount,
		_loopStartTime, _loopEndTime);
}

void MixerSound::end(Status status) {
	_file.reset();
	_hasEnded = false;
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

void MixerSound::setPlayRate(double rate) {
	if (rate < 0.25 || rate > 4.0 || ABS(rate - _playRate) <= 0.01)
		return;
	Common::StackLock lock(g_system->getMixer()->mutex());
	_playRate = rate;
	_rateGain = getRateGain((int)(rate * 10 + 0.0001), 10);
}

bool MixerSound::hasScripts() const {
	return !_source.handler.empty() || !_preFilter.callback.handler.empty() || !_postFilter.callback.handler.empty();
}

int MixerSound::readSource(int count, bool &isAtEnd) {
	if ((int)_buffer.size() < count)
		_buffer.resize(count);
	int filled = 0;
	if (_source.handler.empty()) {
		filled = _stream && count ? _stream->readBuffer(_buffer.data(), count) : 0;
		isAtEnd = filled < count || (count && _stream->endOfData());
	} else {
		// The script gets an empty byte array and returns 0 with the last data
		const uint size = _sampleSize / 8;
		while (!_isSourceDone && _status == kPlaying && _sourceData.size() < count * size) {
			ByteArrayObject *bytes = new ByteArrayObject();
			const Datum datum(bytes);
			const Datum result = Callback(_source).call({ datum }, true);

			// Without data it would be asked forever
			if (!isNumber(result) || !result.asInt() || bytes->_data.empty())
				_isSourceDone = true;
			_sourceData.push_back(bytes->_data);
		}

		filled = MIN<int>(count, _sourceData.size() / size);
		for (int i = 0; i < filled; i++)
			_buffer[i] = (int16)getSample(&_sourceData[i * size], _sampleSize);
		_sourceData.erase(_sourceData.begin(), _sourceData.begin() + filled * size);
		isAtEnd = _isSourceDone && _sourceData.size() < size;
	}

	memset(_buffer.data() + filled, 0, (count - filled) * sizeof(int16));

	return filled;
}

int MixerSound::renderChannels(int frames, int rate) {
	if (_status != kPlaying || (!_stream && _source.handler.empty()))
		return 0;

	// shortcut: linear interpolation as in the audio mixer. Needs a low pass when high play rates sound rough.
	const int64 step = (int64)((double)_sampleRate * (int)(_playRate * 10 + 0.0001) / 10 / rate * 65536);
	const int sources = _sourceChannels, inputs = _channelCount;
	const int needed = (int)((_fraction + (frames - 1) * step) >> 16) * sources;
	bool isAtEnd = false;
	const int count = readSource(needed, isAtEnd);

	_input.resize(needed);
	for (int i = 0; i < needed; i++)
		_input[i] = _buffer[i];

	// It ends within 16 ms
	const int fadeFrames = _sampleRate * 16 / 1000, left = _stream ? MIN<uint32>(_stream->getFramesLeft() / getStep(), fadeFrames) : fadeFrames;
	for (int i = count - 1, frame = left; i >= 0 && frame < fadeFrames; i -= sources, frame++)
		for (int j = 0; j < sources; j++)
			_input[i - j] *= (float)frame / fadeFrames;

	_preFilter.call(_input, count, _sampleSize, _sampleRate, sources);

	_output.resize(frames * inputs);
	const float *input = _input.data();
	for (int i = 0; i < frames; i++) {
		for (; _fraction >= 65536; _fraction -= 65536, input += sources) {
			memcpy(_frames[0], _frames[1], sizeof(_frames[0]));
			convertFrame(input, sources, _frames[1], inputs);
		}

		for (int j = 0; j < inputs; j++)
			_output[i * inputs + j] = (_frames[0][j] + (_frames[1][j] - _frames[0][j]) * (_fraction / 65536.0f)) * _rateGain;
		_fraction += step;
	}

	// A reverb depends on the number of channels
	_filters.process(_output.data(), frames, inputs, rate);
	const int outputs = _channels.convert(_output, frames, inputs, rate);

	// shortcut: at the rate of the mixer. The original changes the rate later, which only a script sees when the two are not the same.
	_postFilter.call(_output, frames * outputs, _sampleSize, rate, outputs);
	if (_status != kPlaying)
		return 0;	// The script has stopped it

	_elapsedTime += frames * 1000.0 / rate;
	// An echo can go on
	if (isAtEnd && _filters.isSilent()) {
		_status = kStopped;
		_hasEnded = true;
	}

	return outputs;
}

bool MixerSound::canSave() const {
	if (!_source.handler.empty())
		return false;	// Nothing happens in the original, either
	if (!_loopCount)
		warning("MixerSound::canSave(): %s never ends", _name.c_str());	// The original writes until the disk is full
	return _loopCount != 0;
}

void MixerSound::save(const Common::String &path) {
	const int frames = _sampleRate / 100;
	if (getStatus() != kStopped || !frames || _mixer->getStatus() != kStopped || !canSave())
		return;

	start();
	Common::ScopedPtr<WaveWriter> file;
	while (const int channels = renderChannels(frames, _sampleRate)) {
		if (!file)
			file.reset(new WaveWriter(path, _sampleSize, _sampleRate, channels));
		file->write(_output.data(), frames, channels, _sampleRate, 1.0);
	}

	end(kStopped);
	_saveProgress = 100;
}

void MixerSound::startSave(const Common::String &path, int bits, int rate, int channels) {
	Common::StackLock lock(g_system->getMixer()->mutex());
	_file.reset();
	_file.reset(new WaveWriter(path, bits, rate, channels));
}

void MixerSound::render(float *samples, int frames, int channels, int rate) {
	const int outputs = renderChannels(frames, rate);
	if (!outputs)
		return;
	if (_file)
		_file->write(_output.data(), frames, outputs, rate, getRateGain(_sampleRate, _file->_rate));

	// Changes of the volume take 16 ms
	const int target = _isMuted ? 0 : _volume;
	if (_targetVolume != target) {
		_targetVolume = target;
		_volumeStep = (target - _currentVolume) / (rate * 16 / 1000);
	}

	float gain = 0.0f;
	for (int i = 0; i < frames; i++) {
		const bool isChanging = _currentVolume != _targetVolume;
		if (isChanging || !i)
			gain = log10(1.0 + 9.0 * _currentVolume / 255) * (_sampleRate != rate ? 0.9 : 1.0);

		if (isChanging) {
			_currentVolume += _volumeStep;
			if ((_volumeStep >= 0.0) == (_currentVolume >= _targetVolume))
				_currentVolume = _targetVolume;
		}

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

	if (hasEnded && _source.handler.empty())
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

	_queue.clear();
	_queuePos = 0;
	_file.reset();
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
	_preFilter = _postFilter = ByteCallback();
	updateScripts();
}

MixerSound *MixerCore::find(const Common::String &name) {
	for (auto &it : _sounds)
		if (it->_name.equalsIgnoreCase(name))
			return it.get();
	return nullptr;
}

void MixerCore::add(const Common::SharedPtr<MixerSound> &sound) {
	Common::StackLock lock(g_system->getMixer()->mutex());
	sound->_mixer = this;
	_sounds.push_back(sound);
	updateScripts();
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

	updateScripts();
}

void MixerCore::updateScripts() {
	Common::StackLock lock(g_system->getMixer()->mutex());
	_hasScripts = !_preFilter.callback.handler.empty() || !_postFilter.callback.handler.empty();
	for (auto &it : _sounds)
		_hasScripts |= it->hasScripts();
}

// Two buffers before they are heard, or more if they are too short for the time between two frames of a movie
void MixerCore::fillQueue() {
	if (_isMixing)
		return;

	const int frames = getBufferFrames();
	const uint wanted = MAX(frames * 2, _sampleRate / 5) * 2;
	Common::Array<int16> buffer(frames * 2);
	while (_hasScripts && _status == kPlaying && _queue.size() - _queuePos < wanted) {
		{
			Common::StackLock lock(g_system->getMixer()->mutex());
			_isMixing = true;
		}

		mix(buffer.data(), frames);
		Common::StackLock lock(g_system->getMixer()->mutex());
		_isMixing = false;
		_queue.erase(_queue.begin(), _queue.begin() + _queuePos);
		_queuePos = 0;
		if (_status == kPlaying || _status == kPaused)
			_queue.push_back(buffer);
	}
}

void MixerCore::render(int16 *buffer, int frames) {
	int samples = frames * 2;
	if (_status == kPlaying) {
		const int queued = MIN<int>(samples, _queue.size() - _queuePos);
		if (queued)
			memcpy(buffer, &_queue[_queuePos], queued * sizeof(int16));

		_queuePos += queued;
		buffer += queued;
		samples -= queued;
		if (samples && !_hasScripts && !_isMixing) {
			mix(buffer, samples / 2);
			return;
		}
	}

	memset(buffer, 0, samples * sizeof(int16));
}

int MixerCore::mix(int frames) {
	const int rate = _sampleRate;
	_output.clear();
	_output.resize(frames * _channelCount, 0.0f);

	if (_hasScripts) {
		const Common::Array<Common::SharedPtr<MixerSound> > sounds = _sounds;
		for (auto &it : sounds)
			if (it->_mixer == this)
				it->render(_output.data(), frames, _channelCount, rate);
	} else {
		for (auto &it : _sounds)
			it->render(_output.data(), frames, _channelCount, rate);
	}

	_preFilter.call(_output, _output.size(), _bitDepth, rate, _channelCount);
	_filters.process(_output.data(), frames, _channelCount, rate);
	const int channels = _channels.convert(_output, frames, _channelCount, rate);
	_postFilter.call(_output, _output.size(), _bitDepth, rate, channels);

	// It starts within 16 ms
	const uint32 fadeFrames = rate * 16 / 1000;
	for (uint i = 0; i < _output.size() && _playedFrames + i / channels < fadeFrames; i++)
		_output[i] *= (float)(_playedFrames + i / channels) / fadeFrames;
	_playedFrames += frames;
	if (_file)
		_file->write(_output.data(), frames, channels, rate, getRateGain(rate, _file->_rate));

	return channels;
}

void MixerCore::save(const Common::String &path) {
	if (getStatus() != kStopped || _isMixing)
		return;
	for (auto &it : _sounds)
		if (!it->canSave())
			return;

	_isMixing = true;
	_filters.reset();
	_channels.start(_channelCount);
	_playedFrames = 0;
	for (auto &it : _sounds)
		it->start();

	_file.reset(new WaveWriter(path, _bitDepth, _sampleRate, _channelCount));
	bool isPlaying;
	do {
		mix(getBufferFrames());
		isPlaying = false;
		for (auto &it : _sounds)
			isPlaying |= it->getStatus() == kPlaying;
	} while (isPlaying);

	_file.reset();
	for (auto &it : _sounds)
		it->end(kStopped);
	_playedFrames = 0;
	_isMixing = false;
}

void MixerCore::mix(int16 *buffer, int frames) {
	const int channels = mix(frames);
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

	const int bits = stream.readSint32BE();
	_core->_bitDepth = bits == 8 || bits == 16 || bits == 32 ? bits : 24;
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

	core->fillQueue();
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
	const bool isHandler = nargs > 1 && args[1].type == SYMBOL;
	if (nargs < 2 || args[0].type != STRING || (!isHandler && ((args[1].type != STRING && (!member || member->_erase || member->_type != kCastSound)) ||
			(nargs > 2 && args[2].type != PARRAY)))) {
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
	if (isHandler) {
		Callback handler;
		handler.handler = *args[1].u.s;
		if (nargs > 2 && args[2].type == OBJECT)
			handler.object = args[2];
		sound->setHandler(handler, args.back());
	} else if ((args[1].type == STRING && findAudioPath(*args[1].u.s).empty() && !FileIOXtra::fileExists(*args[1].u.s)) || !sound->setSource(args[1])) {
		fail("File not found");
		return;
	}

	if (nargs > 2)
		sound->setOptions(args.back());
	core.add(sound);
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

static void m_swap(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs != 2) {
		fail("Two parameters expected");
		return;
	}

	if (!isNumber(args[0]) || !isNumber(args[1])) {
		fail("Integer expected");
		return;
	}

	// With two numbers Director 11.5 and 12 crash. It is clear what it was made for.
	MixerCore &core = *getMe()->_core;
	const int first = roundToInt(args[0]), second = roundToInt(args[1]), count = core._sounds.size();
	if (first < 1 || first > count || second < 1 || second > count) {
		fail("Value out of range");
		return;
	}

	Common::StackLock lock(g_system->getMixer()->mutex());
	SWAP(core._sounds[first - 1], core._sounds[second - 1]);
	g_lingo->pushVoid();
}

static void moveSound(const Common::SharedPtr<MixerSound> &sound, MixerCore &core) {
	sound->_mixer->remove(sound.get());
	Common::StackLock lock(g_system->getMixer()->mutex());
	sound->end(kStopped);
	core.add(sound);
}

// moveTo() of the original calls it for the other mixer, before it takes the sound out of its own.
// shortcut: here it is the same as moveTo(), in the original the sound is then in both lists. Matters if a title calls it.
static void m_mix(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs != 1) {
		fail("Zero parameters expected");
		return;
	}

	if (!toSound(args[0])) {
		fail("Wrong type");	// Director 11.5 crashes
		return;
	}

	moveSound(static_cast<SoundObject *>(args[0].u.obj)->_sound, *getMe()->_core);
	g_lingo->pushVoid();
}

// registerByteArrayCallback(#preFilter or #postFilter, #handler {, object} {, #readOnly or #readWrite})
static void registerBytes(const Common::Array<Datum> &args, ByteCallback &preFilter, ByteCallback &postFilter, MixerCore &core) {
	if (args.size() < 2 || args.size() > 4) {
		fail("Two parameters expected");
		return;
	}

	const Datum &mode = args.back();
	const bool hasMode = args.size() == 4 || (args.size() == 3 && mode.type == SYMBOL);
	const bool isWritable = hasMode && mode.type == SYMBOL && mode.u.s->equalsIgnoreCase("readWrite");
	if (args[0].type != SYMBOL || args[1].type != SYMBOL || (hasMode && !isWritable && (mode.type != SYMBOL || !mode.u.s->equalsIgnoreCase("readOnly")))) {
		fail("Value out of range");
		return;
	}

	ByteCallback bytes;
	bytes.callback.handler = *args[1].u.s;
	if (args.size() > 2 && args[2].type == OBJECT)
		bytes.callback.object = args[2];
	bytes.isWritable = isWritable;
	{
		Common::StackLock lock(g_system->getMixer()->mutex());
		if (args[0].u.s->equalsIgnoreCase("preFilter"))
			preFilter = bytes;
		else if (args[0].u.s->equalsIgnoreCase("postFilter"))
			postFilter = bytes;

		core.updateScripts();
	}

	g_lingo->pushVoid();
}

// Both without an argument
static void unregisterBytes(const Common::Array<Datum> &args, ByteCallback &preFilter, ByteCallback &postFilter, MixerCore &core) {
	const Common::String name = !args.empty() && args[0].type == SYMBOL ? *args[0].u.s : Common::String();
	Common::StackLock lock(g_system->getMixer()->mutex());
	if (args.empty() || name.equalsIgnoreCase("preFilter"))
		preFilter = ByteCallback();
	if (args.empty() || name.equalsIgnoreCase("postFilter"))
		postFilter = ByteCallback();
	core.updateScripts();
	g_lingo->pushVoid();
}

template<bool isRegister>
static void m_mixerBytes(int nargs) {
	const Common::SharedPtr<MixerCore> core = getMe()->_core;
	(isRegister ? registerBytes : unregisterBytes)(popArgs(nargs), core->_preFilter, core->_postFilter, *core);
}

// A full path of a WAVE file. Returns false after an error.
static bool checkPath(const Datum &d) {
	if (d.type != STRING) {
		fail("String expected");
		return false;
	}

	const Common::String &path = *d.u.s;
	const bool isMpeg = path.hasSuffixIgnoreCase(".mp4");
	if (!path.contains(':') || (!isMpeg && !path.hasSuffixIgnoreCase(".wav"))) {
		fail("Value out of range");
		return false;
	}

	if (isMpeg) {
		g_lingo->push(getStub("save() and startSave() to MPEG-4, there is no encoder for AAC"));
		return false;
	}

	return true;
}

// save(path): writes all of it at once, without playing it
template<class T>
static void save(const Common::Array<Datum> &args, T &source) {
	if (args.size() != 1) {
		fail("One parameter expected");
		return;
	}

	if (checkPath(args[0])) {
		source.save(*args[0].u.s);
		g_lingo->push(Datum(Common::String()));
	}
}

// startSave({bits, rate, channels, }path): writes what it plays from now on, until stopSave(). Nothing happens when it does not
// play, even with wrong arguments. Returns false without a file.
static bool getSaveFormat(const Common::Array<Datum> &args, int &bits, int &rate, int &channels) {
	if (args.size() != 1 && args.size() != 4) {
		fail("Four parameters expected");
		return false;
	}

	if (args.size() == 4) {
		for (int i = 0; i < 3; i++) {
			if (!isNumber(args[i])) {
				fail("Integer expected");
				return false;
			}
		}
	}

	if (!checkPath(args.back()))
		return false;

	if (args.size() == 4) {
		bits = roundToInt(args[0]);
		rate = roundToInt(args[1]);
		channels = roundToInt(args[2]);
	}

	g_lingo->push(Datum(Common::String()));

	return bits >= 8 && bits <= 32 && bits % 8 == 0 && rate >= 8000 && rate <= 192000 && channels >= 1 && channels <= kMaxChannels;
}

static void m_mixerSave(int nargs) {
	const Common::SharedPtr<MixerCore> core = getMe()->_core;
	save(popArgs(nargs), *core);
}

static void m_mixerStartSave(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	MixerCore &core = *getMe()->_core;
	if (core._status != kPlaying && core._status != kPaused) {
		g_lingo->push(Datum(Common::String()));
		return;
	}

	int bits = core._bitDepth, rate = core._sampleRate, channels = core._channelCount;
	if (!getSaveFormat(args, bits, rate, channels))
		return;

	Common::StackLock lock(g_system->getMixer()->mutex());
	core._file.reset();
	core._file.reset(new WaveWriter(*args.back().u.s, bits, rate, channels));
}

static void m_mixerStopSave(int nargs) {
	g_lingo->dropStack(nargs);
	Common::StackLock lock(g_system->getMixer()->mutex());
	getMe()->_core->_file.reset();
	g_lingo->push(Datum(Common::String()));
}

static const MethodProto mixerMethods[] = {
	{ "createSoundObject",		m_createSoundObject,		-1, 0, 1150 },
	{ "deleteSoundObject",		m_deleteSoundObject,		-1, 0, 1150 },
	{ "getSoundObject",			m_getSoundObject,			-1, 0, 1150 },
	{ "getSoundObjectList",		m_getSoundObjectList,		-1, 0, 1150 },
	{ "mix",					m_mix,						-1, 0, 1150 },
	{ "mute",					m_mixerMute<true>,			-1, 0, 1150 },
	{ "pause",					m_mixerPlay<kPaused>,		-1, 0, 1150 },
	{ "play",					m_mixerPlay<kPlaying>,		-1, 0, 1150 },
	{ "registerByteArrayCallback", m_mixerBytes<true>,		-1, 0, 1150 },
	{ "reset",					m_mixerReset,				-1, 0, 1150 },
	{ "save",					m_mixerSave,				-1, 0, 1150 },
	{ "setModified",			m_mixerSetModified,			-1, 0, 1150 },
	{ "startSave",				m_mixerStartSave,			-1, 0, 1150 },
	{ "stop",					m_mixerPlay<kStopped>,		-1, 0, 1150 },
	{ "stopSave",				m_mixerStopSave,			-1, 0, 1150 },
	{ "swap",					m_swap,						-1, 0, 1150 },
	{ "unmute",					m_mixerMute<false>,			-1, 0, 1150 },
	{ "unregisterByteArrayCallback", m_mixerBytes<false>,	-1, 0, 1150 },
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
		return sound._path.empty() && sound._source.handler.empty() ? Datum(sound._member) : Datum();
	if (propName.equalsIgnoreCase("sourceName"))
		return sound._path.empty() ? Datum() : Datum(sound._path);
	if (propName.equalsIgnoreCase("sourceType"))
		return Datum(!sound._source.handler.empty() ? 4 : sound._path.empty() ? 0 : 1);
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
	if (propName.equalsIgnoreCase("saveProgress"))
		return Datum(sound._saveProgress);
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

	if (mixer->_core->find(sound->_name)) {
		fail("SoundObject Already Exists");
		return;
	}
	moveSound(static_cast<SoundObject *>(g_lingo->_state->me.u.obj)->_sound, *mixer->_core);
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

template<bool isRegister>
static void m_soundBytes(int nargs) {
	Common::Array<Datum> args;
	if (MixerSound *sound = getSound(nargs, args))
		(isRegister ? registerBytes : unregisterBytes)(args, sound->_preFilter, sound->_postFilter, *sound->_mixer);
}

static void m_soundSave(int nargs) {
	Common::Array<Datum> args;
	if (getSound(nargs, args)) {
		const Common::SharedPtr<MixerSound> sound = static_cast<SoundObject *>(g_lingo->_state->me.u.obj)->_sound;
		save(args, *sound);
	}
}

static void m_soundStartSave(int nargs) {
	Common::Array<Datum> args;
	MixerSound *sound = getSound(nargs, args);
	if (!sound)
		return;

	if (sound->getStatus() != kPlaying && sound->getStatus() != kPaused) {
		g_lingo->push(Datum(Common::String()));
		return;
	}

	int bits = sound->_sampleSize, rate = sound->_sampleRate, channels = sound->_channelCount;
	if (getSaveFormat(args, bits, rate, channels))
		sound->startSave(*args.back().u.s, bits, rate, channels);
}

static void m_soundStopSave(int nargs) {
	Common::Array<Datum> args;
	if (MixerSound *sound = getSound(nargs, args)) {
		Common::StackLock lock(g_system->getMixer()->mutex());
		sound->_file.reset();
		g_lingo->push(Datum(Common::String()));
	}
}

static const MethodProto soundMethods[] = {
	{ "breakLoop",				m_soundBreakLoop,			-1, 0, 1150 },
	{ "moveTo",					m_soundMoveTo,				-1, 0, 1150 },
	{ "mute",					m_soundMute<true>,			-1, 0, 1150 },
	{ "pause",					m_soundPlay<kPaused>,		-1, 0, 1150 },
	{ "play",					m_soundPlay<kPlaying>,		-1, 0, 1150 },
	{ "registerByteArrayCallback", m_soundBytes<true>,		-1, 0, 1150 },
	{ "registerCuePointCallback", m_soundRegister<true>,	-1, 0, 1150 },
	{ "registerEndOfSpoolCallback", m_soundRegister<false>,	-1, 0, 1150 },
	{ "replaceMember",			m_soundReplaceMember,		-1, 0, 1150 },
	{ "save",					m_soundSave,				-1, 0, 1150 },
	{ "seek",					m_soundSeek,				-1, 0, 1150 },
	{ "startSave",				m_soundStartSave,			-1, 0, 1150 },
	{ "stop",					m_soundPlay<kStopped>,		-1, 0, 1150 },
	{ "stopSave",				m_soundStopSave,			-1, 0, 1150 },
	{ "unmute",					m_soundMute<false>,			-1, 0, 1150 },
	{ "unregisterByteArrayCallback", m_soundBytes<false>,	-1, 0, 1150 },
	{ "unregisterCuePointCallback", m_soundUnregister<true>, -1, 0, 1150 },
	{ "unregisterEndOfSpoolCallback", m_soundUnregister<false>, -1, 0, 1150 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void MixerXtra::initMethods() {
	SoundObject::initMethods(soundMethods);
}

void MixerXtra::cleanupMethods() {
	SoundObject::cleanupMethods();
}

} // End of namespace Director
