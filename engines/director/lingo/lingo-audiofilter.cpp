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
#include "common/system.h"

#include "audio/mixer.h"

#include "director/director.h"
#include "director/lingo/lingo-audiofilter.h"
#include "director/lingo/lingo-bytearray.h"
#include "director/lingo/lingo-matrix.h"

/*
audioFilter(#type {, properties}), Director 11.5. Values stand as default (allowed values). All have enabled 1 and filterType
(read only). Times are in ms, frequencies in Hz.

- #echoFilter: delayTime 1000 (1 to 2000), feedback 0.5 (0 to 1), echoLevel 0.8 (0 to 1)
- #flangeFilter: delayTime 10 (1 to 30), width 10 (1 to 30), rate 0.25 (0.01 to 60), feedback 0.5 (0 to 1), mix 0.8 (0 to 1),
  waveform #sine (#triangle, #logarithmic), inverted 0
- #lowPassFilter: lowCutOffFreq 1000, #highPassFilter: highCutOffFreq 4000, #bandPassFilter and #bandStopFilter: both (20 to 96000)
- #paramEqFilter: centerFrequency 8000, bandwidth 200 (20 to 96000), gain 0 (-20 to 20) in dB
- #envelopeFilter: rate 1 (0.01 to 100), waveform #sine (#sawtooth, #rectangle, #triangle, #input), byteArray: the wave of
  #input, where 255 is the full volume
- #distortionFilter: amount 25 (0 to 32000), percentage 1, useRandom 1, distortionValues: a matrix with a row for each range,
  minimum, maximum and factor (0 to 10), for samples from -32768 to 32767. Used if useRandom is 0, all rows one after the other.
  numRange 0 (0 to 100), the number of rows
- #amplifierFilter: factor 2 (0 to 10)
- #fadeInFilter, #fadeOutFilter and #fadeToFilter: startDelay 0 (0 to 8000000), duration 1000 (1 to 1000000), the last one also
  toValue 0 (0 to 255)
- #reverbFilter: wetMix 1 and dryMix 0 (0 to 1), reverbWidth 1 (0.1 to 10), decayRate 0.2 (0.01 to 0.99), lowCutOffFreq 500,
  highCutOffFreq 5000 (20 to 96000)
- #pitchShiftFilter: shift 2 (0.1 to 5)
*/

namespace Director {

enum AudioFilterPropType {
	kAFPFloat,
	kAFPInt,
	kAFPBool,
	kAFPSymbol
};

struct AudioFilterProp {
	const char *name;
	AudioFilterPropType type;
	double min, max;
	double value;	// The default. For symbols the index.
	const char *const *names;
};

enum Waveform {
	kWaveSine,
	kWaveTriangle,
	kWaveLogarithmic,
	kWaveSawtooth,
	kWaveRectangle,
	kWaveInput
};

static const char *const waveforms[] = { "sine", "triangle", "logarithmic", "sawtooth", "rectangle", "input", nullptr };

static const AudioFilterProp echoProps[] = {
	{ "delayTime",		kAFPFloat,	1, 2000,		1000,	nullptr },
	{ "feedback",		kAFPFloat,	0, 1,			0.5,	nullptr },
	{ "echoLevel",		kAFPFloat,	0, 1,			0.8,	nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp flangeProps[] = {
	{ "delayTime",		kAFPFloat,	1, 30,			10,		nullptr },
	{ "width",			kAFPFloat,	1, 30,			10,		nullptr },
	{ "rate",			kAFPFloat,	0.01, 60,		0.25,	nullptr },
	{ "feedback",		kAFPFloat,	0, 1,			0.5,	nullptr },
	{ "mix",			kAFPFloat,	0, 1,			0.8,	nullptr },
	{ "waveform",		kAFPSymbol,	kWaveSine, kWaveLogarithmic,	kWaveSine,	waveforms },
	{ "inverted",		kAFPBool,	0, 1,			0,		nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp lowPassProps[] = {
	{ "lowCutOffFreq",	kAFPFloat,	20, 96000,		1000,	nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp highPassProps[] = {
	{ "highCutOffFreq",	kAFPFloat,	20, 96000,		4000,	nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp bandProps[] = {
	{ "lowCutOffFreq",	kAFPFloat,	20, 96000,		1000,	nullptr },
	{ "highCutOffFreq",	kAFPFloat,	20, 96000,		4000,	nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp paramEqProps[] = {
	{ "centerFrequency",	kAFPFloat,	20, 96000,	8000,	nullptr },
	{ "bandwidth",		kAFPFloat,	20, 96000,		200,	nullptr },
	{ "gain",			kAFPFloat,	-20, 20,		0,		nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp envelopeProps[] = {
	{ "rate",			kAFPFloat,	0.01, 100,		1,		nullptr },
	{ "waveform",		kAFPSymbol,	kWaveSine, kWaveInput,	kWaveSine,	waveforms },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp distortionProps[] = {
	{ "amount",			kAFPFloat,	0, 32000,		25,		nullptr },
	{ "percentage",		kAFPInt,	0, 1,			1,		nullptr },
	{ "useRandom",		kAFPInt,	0, 1,			1,		nullptr },
	{ "numRange",		kAFPInt,	0, 100,			0,		nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp amplifierProps[] = {
	{ "factor",			kAFPFloat,	0, 10,			2,		nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp fadeProps[] = {
	{ "startDelay",		kAFPFloat,	0, 8000000,		0,		nullptr },
	{ "duration",		kAFPFloat,	1, 1000000,		1000,	nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp fadeToProps[] = {
	{ "startDelay",		kAFPFloat,	0, 8000000,		0,		nullptr },
	{ "duration",		kAFPFloat,	1, 1000000,		1000,	nullptr },
	{ "toValue",		kAFPFloat,	0, 255,			0,		nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp reverbProps[] = {
	{ "wetMix",			kAFPFloat,	0, 1,			1,		nullptr },
	{ "dryMix",			kAFPFloat,	0, 1,			0,		nullptr },
	{ "reverbWidth",	kAFPFloat,	0.099, 10,		1,		nullptr },
	{ "decayRate",		kAFPFloat,	0.01, 0.99,		0.2,	nullptr },
	{ "lowCutOffFreq",	kAFPFloat,	20, 96000,		500,	nullptr },
	{ "highCutOffFreq",	kAFPFloat,	20, 96000,		5000,	nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp pitchShiftProps[] = {
	{ "shift",			kAFPFloat,	0.1, 5,			2,		nullptr },
	{ nullptr, kAFPFloat, 0, 0, 0, nullptr }
};

static const AudioFilterProp enabledProp = { "enabled", kAFPBool, 0, 1, 1, nullptr };

static const struct {
	const char *symbol;
	const char *name;
	const AudioFilterProp *props;
} audioFilterTypes[] = {
	{ "echoFilter",			"Echo",					echoProps },
	{ "flangeFilter",		"Flange",				flangeProps },
	{ "lowPassFilter",		"Low Pass",				lowPassProps },
	{ "highPassFilter",		"High Pass",			highPassProps },
	{ "bandPassFilter",		"Band Pass",			bandProps },
	{ "bandStopFilter",		"Band Stop",			bandProps },
	{ "paramEqFilter",		"Parametric Equalizer",	paramEqProps },
	{ "envelopeFilter",		"Envelope",				envelopeProps },
	{ "distortionFilter",	"Distortion",			distortionProps },
	{ "amplifierFilter",	"Amplifier",			amplifierProps },
	{ "fadeinFilter",		"Fade In",				fadeProps },
	{ "fadeoutFilter",		"Fade Out",				fadeProps },
	{ "fadeToFilter",		"Fade To",				fadeToProps },
	{ "reverbFilter",		"Reverb",				reverbProps },
	{ "pitchShiftFilter",	"PitchShift",			pitchShiftProps }
};

const float kMaxSample = 32767.0f;

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

// The switch comes after the other properties
static const AudioFilterProp *findAudioFilterProp(AudioFilterType type, const Common::String &propName, int &index) {
	const AudioFilterProp *props = audioFilterTypes[type].props;
	for (index = 0; props[index].name; index++)
		if (propName.equalsIgnoreCase(props[index].name))
			return props + index;
	return propName.equalsIgnoreCase(enabledProp.name) ? &enabledProp : nullptr;
}

AudioFilterObject::AudioFilterObject(AudioFilterType type) : ValueObject("instance"), _type(type) {
	for (const AudioFilterProp *prop = audioFilterTypes[type].props; prop->name; prop++)
		_values.push_back(prop->value);
	_values.push_back(enabledProp.value);
	reset();
}

AudioFilterObject::AudioFilterObject(const AudioFilterObject &src) : ValueObject(src), _type(src._type), _values(src._values), _ranges(src._ranges), _bytes(src._bytes) {
	reset();
}

Common::String AudioFilterObject::asString() {
	return Common::String::format("<FilterType: %s Filter>", audioFilterTypes[_type].name);
}

double AudioFilterObject::get(const char *propName) const {
	int index;
	if (!findAudioFilterProp(_type, propName, index))
		error("AudioFilterObject::get(): %s has no %s", audioFilterTypes[_type].symbol, propName);
	return _values[index];
}

bool AudioFilterObject::hasProp(const Common::String &propName) {
	int index;
	return findAudioFilterProp(_type, propName, index) || propName.equalsIgnoreCase("filterType") ||
		(_type == kAudioFilterEnvelope && propName.equalsIgnoreCase("byteArray")) ||
		(_type == kAudioFilterDistortion && propName.equalsIgnoreCase("distortionValues"));
}

Datum AudioFilterObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("filterType"))
		return makeSymbol(audioFilterTypes[_type].symbol);

	int index;
	const AudioFilterProp *prop = findAudioFilterProp(_type, propName, index);
	if (!prop) {
		if (propName.equalsIgnoreCase("byteArray"))
			return Datum(new ByteArrayObject(_bytes.data(), _bytes.size()));

		if (_ranges.empty()) {
			g_lingo->lingoError("Error");
			return Datum();
		}

		MatrixObject *matrix = new MatrixObject(_ranges.size() / 3, 3);
		for (uint i = 0; i < _ranges.size(); i++)
			matrix->at(0, i) = _ranges[i];
		return Datum(matrix);
	}

	if (prop->type == kAFPSymbol)
		return makeSymbol(prop->names[(int)_values[index]]);

	return prop->type == kAFPFloat ? Datum(_values[index]) : Datum((int)_values[index]);
}

bool AudioFilterObject::setBytes(const Datum &value) {
	const ByteArrayObject *bytes = LingoByteArray::toByteArray(value);
	if (!bytes) {
		g_lingo->lingoError("Wrong type");
		return false;
	}

	Common::StackLock lock(g_system->getMixer()->mutex());
	_bytes = bytes->_data;
	_phase = 0.0;
	return true;
}

bool AudioFilterObject::setRanges(const Datum &value) {
	const MatrixObject *matrix = LingoMatrix::toMatrix(value);
	if (!matrix) {
		g_lingo->lingoError("Wrong type");
		return false;
	}

	if (matrix->_columns != 3) {
		g_lingo->lingoError("Value out of range");
		return false;
	}

	int index;
	findAudioFilterProp(_type, "numRange", index);
	Common::StackLock lock(g_system->getMixer()->mutex());
	_values[index] = matrix->_rows;
	_ranges.resize(matrix->_rows * 3);
	for (uint i = 0; i < _ranges.size(); i++)
		_ranges[i] = i % 3 == 2 ? CLIP(matrix->at(0, i), 0.0, 10.0) : matrix->at(0, i);

	return true;
}

bool AudioFilterObject::setValue(const Common::String &propName, const Datum &value) {
	int index;
	const AudioFilterProp *prop = findAudioFilterProp(_type, propName, index);
	if (!prop) {
		if (hasProp(propName) && propName.equalsIgnoreCase("byteArray"))
			return setBytes(value);
		if (hasProp(propName) && propName.equalsIgnoreCase("distortionValues"))
			return setRanges(value);

		g_lingo->lingoError("Property not found");
		return false;
	}

	double number = 0.0;
	if (prop->type == kAFPSymbol) {
		if (value.type != SYMBOL) {
			g_lingo->lingoError("Symbol expected");
			return false;
		}

		while (prop->names[(int)number] && !value.u.s->equalsIgnoreCase(prop->names[(int)number]))
			number++;
		if (_type == kAudioFilterEnvelope && number == kWaveLogarithmic)
			number = kWaveInput + 1;
	} else {
		// VOID counts as 0
		if (value.type != INT && value.type != FLOAT && !value.isVoid()) {
			g_lingo->lingoError(prop->type == kAFPFloat ? "Floating point number expected" : "Integer expected");
			return false;
		}

		number = value.isVoid() ? 0.0 : value.asFloat();
		if (prop->type != kAFPFloat)
			number = floor(number + 0.5);
		if (prop->type == kAFPBool)
			number = number != 0.0;
	}

	if (!(number >= prop->min && number <= prop->max)) {
		g_lingo->lingoError("Value out of range");
		return false;
	}

	Common::StackLock lock(g_system->getMixer()->mutex());
	if (_values[index] != number) {
		_values[index] = number;
		_isChanged = true;
	}
	return true;
}

// Processing

void AudioFilterObject::DelayLine::resize(uint size) {
	size = MAX<uint>(size, 1);
	if (samples.size() == size)
		return;
	samples.clear();
	samples.resize(size, 0.0f);
	pos = 0;
}

bool AudioFilterObject::DelayLine::isSilent() const {
	for (const float sample : samples)
		if (sample >= 1.0f || sample <= -1.0f)
			return false;
	return true;
}

void AudioFilterObject::reset() {
	_isChanged = true;
	_sections.clear();
	_lines.clear();

	_phase = 0.0;
	_wave = 0.0;
	_gain = _type == kAudioFilterFadeIn ? 0.0 : 1.0;
	_gainStep = 0.0;
	_gainTarget = _gain;
	_delay = -1;
}

bool AudioFilterObject::isSilent() const {
	if ((_type != kAudioFilterEcho && _type != kAudioFilterReverb) || !_values.back())
		return true;
	for (const DelayLine &line : _lines)
		if (!line.isSilent())
			return false;
	return true;
}

// The polynomials of a filter in the Laplace domain, the frequency is part of them
void AudioFilterObject::addSection(double num0, double num1, double num2, double den0, double den1, double den2) {
	Section section;
	const double scale = 1.0 / (den0 + den1 + den2);
	section.b0 = (num0 + num1 + num2) * scale;
	section.b1 = 2.0 * (num0 - num2) * scale;
	section.b2 = (num0 - num1 + num2) * scale;
	section.a1 = 2.0 * (den0 - den2) * scale;
	section.a2 = (den0 - den1 + den2) * scale;
	memset(section.state, 0, sizeof(section.state));
	_sections.push_back(section);
}

// Butterworth filters
void AudioFilterObject::addSections(bool isHighPass, int order, double frequency) {
	const double k = tan(MIN(frequency / _rate, 0.4999) * M_PI);
	for (int i = 0; i < order / 2; i++) {
		const double damping = 2.0 * sin((2 * i + 1) * M_PI / (2 * order));
		addSection(isHighPass ? 0.0 : k * k, 0.0, isHighPass ? 1.0 : 0.0, k * k, damping * k, 1.0);
	}
	if (order & 1)
		addSection(isHighPass ? 0.0 : k, isHighPass ? 1.0 : 0.0, 0.0, k, 1.0, 0.0);
}

double AudioFilterObject::runSection(Section &section, int channel, double sample) {
	double *state = section.state[channel];
	const double result = section.b0 * sample + state[0];
	state[0] = section.b1 * sample - section.a1 * result + state[1];
	state[1] = section.b2 * sample - section.a2 * result;
	return result;
}

void AudioFilterObject::runSections(float *samples, int count) {
	for (Section &section : _sections)
		for (int i = 0; i < count; i++)
			samples[i] = runSection(section, i % _channels, samples[i]);
}

// A property has changed, or the format of the sound
void AudioFilterObject::configure() {
	_isChanged = false;
	const Common::Array<Section> oldSections = _sections;
	_sections.clear();

	const double nyquist = _rate / 2.0;
	switch (_type) {
	case kAudioFilterEcho:
		_lines.resize(1);
		_lines[0].resize((uint)(get("delayTime") * _rate / 1000) * _channels);
		break;

	case kAudioFilterFlange:
		_lines.resize(1);
		_lines[0].resize(((int)((get("delayTime") + get("width")) * _rate / 1000) + 2) * _channels);
		break;

	case kAudioFilterLowPass:
		if (get("lowCutOffFreq") < nyquist)
			addSections(false, 6, get("lowCutOffFreq"));
		break;

	case kAudioFilterHighPass:
		addSections(true, 6, get("highCutOffFreq"));
		break;

	case kAudioFilterBandPass:
	case kAudioFilterBandStop:
		// Behind each other or side by side
		addSections(_type == kAudioFilterBandPass, 3, get("lowCutOffFreq"));
		addSections(_type != kAudioFilterBandPass, 3, get("highCutOffFreq"));
		break;

	case kAudioFilterParamEq:
		if (get("centerFrequency") <= nyquist) {
			const double k = tan(MIN(get("centerFrequency") / _rate, 0.4999) * M_PI);
			const double damping = k * get("bandwidth") / get("centerFrequency"), gain = get("gain");
			addSection(k * k, damping * pow(10.0, MAX(gain, 0.0) / 20), 1.0, k * k, damping * pow(10.0, MAX(-gain, 0.0) / 20), 1.0);
		}
		break;

	case kAudioFilterFadeIn:
	case kAudioFilterFadeOut:
	case kAudioFilterFadeTo:
		// The first two are done once in a sound
		if (_type != kAudioFilterFadeTo && _delay >= 0 && _gain == _gainTarget)
			break;
		if (_type != kAudioFilterFadeTo)
			_gain = _type == kAudioFilterFadeIn ? 0.0 : 1.0;

		_gainTarget = _type == kAudioFilterFadeIn ? 1.0 : _type == kAudioFilterFadeOut ? 0.0 : get("toValue") / 255;
		_gainStep = (_gainTarget - _gain) / (get("duration") * _rate / 1000);
		if (_delay <= 0)
			_delay = (int)(get("startDelay") * _rate / 1000);
		break;

	case kAudioFilterReverb: {
		static const int widths[] = { 1439, 1607, 1861, 2063, 2243, 2393 };
		static const int delays[] = { 349, 109, 41, 61, 53, 41 };
		int width = 0;
		_inputs = 0;
		while (_inputs < ARRAYSIZE(widths) && width <= get("reverbWidth") * 1000)
			width += widths[_inputs++];

		const uint count = MIN(_inputs + 2, ARRAYSIZE(delays));
		if (_lines.size() != count)
			_lines.clear();
		_lines.resize(count);
		for (uint i = 0; i < count; i++)
			_lines[i].resize(delays[ARRAYSIZE(delays) - count + i] * _rate / 1000);

		addSections(false, 2, MIN(get("highCutOffFreq"), nyquist));
		addSections(true, 2, MIN(get("lowCutOffFreq"), nyquist));
		break;
	}

	case kAudioFilterPitchShift:
		_lines.resize(1);
		_lines[0].resize(5024 * _channels);
		break;

	default:
		break;
	}

	if (oldSections.size() == _sections.size())
		for (uint i = 0; i < _sections.size(); i++)
			memcpy(_sections[i].state, oldSections[i].state, sizeof(_sections[i].state));
}

void AudioFilterObject::process(float *samples, int frames, int channels, int rate) {
	if (_rate != rate || _channels != channels) {
		_rate = rate;
		_channels = channels;
		_lines.clear();
		_sections.clear();
		_isChanged = true;
	}

	if (_isChanged)
		configure();
	if (!_values.back() || !frames)
		return;

	const int count = frames * channels;
	const double nyquist = rate / 2.0;
	switch (_type) {
	case kAudioFilterEcho:
		processEcho(samples, count);
		break;

	case kAudioFilterFlange:
		processFlange(samples, frames);
		break;

	case kAudioFilterBandPass:
		if (get("highCutOffFreq") < get("lowCutOffFreq") || nyquist < get("lowCutOffFreq"))
			memset(samples, 0, count * sizeof(float));
		runSections(samples, count);
		break;

	case kAudioFilterHighPass:
		if (nyquist <= get("highCutOffFreq"))
			memset(samples, 0, count * sizeof(float));
		runSections(samples, count);
		break;

	case kAudioFilterLowPass:
	case kAudioFilterParamEq:
		runSections(samples, count);
		break;

	case kAudioFilterBandStop: {
		const uint half = _sections.size() / 2;
		for (int i = 0; i < count; i++) {
			double low = samples[i], high = samples[i];
			for (uint j = 0; j < half; j++) {
				low = runSection(_sections[j], i % channels, low);
				high = runSection(_sections[half + j], i % channels, high);
			}

			samples[i] = low + high;
		}
		break;
	}

	case kAudioFilterEnvelope:
		processEnvelope(samples, frames);
		break;

	case kAudioFilterDistortion:
		processDistortion(samples, count);
		break;

	case kAudioFilterAmplifier: {
		const float factor = get("factor");
		for (int i = 0; i < count; i++)
			samples[i] = CLIP(samples[i] * factor, -kMaxSample, kMaxSample);
		break;
	}

	case kAudioFilterFadeIn:
	case kAudioFilterFadeOut:
	case kAudioFilterFadeTo:
		processFade(samples, frames);
		break;

	case kAudioFilterReverb:
		processReverb(samples, count);
		break;

	case kAudioFilterPitchShift:
		processPitchShift(samples, frames);
		break;

	default:
		break;
	}
}

void AudioFilterObject::processEcho(float *samples, int count) {
	const float feedback = get("feedback"), level = get("echoLevel");
	DelayLine &line = _lines[0];
	for (int i = 0; i < count; i++, line.next()) {
		const float old = line.current();
		line.current() = CLIP(samples[i] + old, -kMaxSample, kMaxSample) * feedback;
		samples[i] += old * level;
	}
}

// The next value of a wave between 0 and 1. The rate is for the whole wave.
double AudioFilterObject::getWave(double rate, int waveform) {
	_phase += rate / _rate;
	_phase -= floor(_phase);

	switch (waveform) {
	case kWaveSine:
		return sin(_phase * M_PI);

	case kWaveTriangle:
		return _phase < 0.5 ? _phase * 2 : 2 - _phase * 2;

	case kWaveLogarithmic:
		// Twice as slow as the others
		_phase -= rate / _rate / 2;
		return log10(1 + 9 * (_phase < 0.5 ? _phase * 2 : 2 - _phase * 2));

	case kWaveSawtooth:
	case kWaveRectangle: {
		// It does not jump
		const double target = waveform == kWaveSawtooth ? _phase : _phase < 0.5 ? 1.0 : 0.0, step = 250.0 / _rate;
		_wave += CLIP(target - _wave, -step, step);
		return _wave;
	}

	default:
		return _bytes.empty() ? 1.0 : _bytes[MIN<uint>(_phase * _bytes.size(), _bytes.size() - 1)] / 255.0;
	}
}

void AudioFilterObject::processFlange(float *samples, int frames) {
	const double rate = get("rate"), width = get("width") * _rate / 1000;
	const double delay = MAX(get("delayTime") * _rate / 1000 - width / 2, 0.0);
	const float feedback = get("feedback"), mix = get("mix"), sign = get("inverted") ? -1.0f : 1.0f;
	const int waveform = (int)get("waveform");
	DelayLine &line = _lines[0];
	const int size = line.samples.size();
	for (int i = 0; i < frames; i++) {
		const int offset = CLIP((int)(delay + getWave(rate, waveform) * width) * _channels, _channels, size - _channels);
		for (int channel = 0; channel < _channels; channel++, samples++, line.next()) {
			const float old = line.samples[((int)line.pos - offset + size) % size];
			line.current() = CLIP(old * feedback + sign * *samples, -kMaxSample, kMaxSample);
			*samples = old * mix + sign * *samples * (1.0f - mix);
		}
	}
}

void AudioFilterObject::processEnvelope(float *samples, int frames) {
	const double rate = get("rate");
	const int waveform = (int)get("waveform");
	for (int i = 0; i < frames; i++) {
		const float gain = getWave(rate, waveform);
		for (int channel = 0; channel < _channels; channel++)
			*samples++ *= gain;
	}
}

void AudioFilterObject::processDistortion(float *samples, int count) {
	if (!get("useRandom")) {
		const uint size = MIN<uint>((uint)get("numRange") * 3, _ranges.size());
		for (int i = 0; i < count; i++)
			for (uint j = 0; j < size; j += 3)
				if (samples[i] >= _ranges[j] && samples[i] <= _ranges[j + 1])
					samples[i] *= _ranges[j + 2];

		return;
	}

	const float amount = get("amount");
	const bool isPercentage = get("percentage") != 0.0;
	for (int i = 0; i < count; i++) {
		_random = _random * 214013 + 2531011;
		const float random = ((_random >> 16) & 0x7fff) / 32767.0f * 2.0f - 1.0f;
		samples[i] += random * (isPercentage ? samples[i] * MIN(amount, 100.0f) / 100.0f : amount);
	}
}

void AudioFilterObject::processFade(float *samples, int frames) {
	for (int i = 0; i < frames; i++) {
		if (_delay > 0) {
			_delay--;
		} else if (_gain != _gainTarget) {
			_gain += _gainStep;
			if ((_gainStep >= 0.0) == (_gain >= _gainTarget))
				_gain = _gainTarget;
		}

		for (int channel = 0; channel < _channels; channel++)
			*samples++ *= _gain;
	}
}

// All-pass filters behind each other, the last two side by side. The channels are not told apart.
void AudioFilterObject::processReverb(float *samples, int count) {
	const float wet = get("wetMix") / 2, dry = get("dryMix");
	const float input = _inputs * (1.0 - get("decayRate"));
	const float gain = get("decayRate") <= 0.5 ? 0.7f : 0.3f;
	const bool isMuted = _rate / 2.0 <= get("lowCutOffFreq");
	for (int i = 0; i < count; i++) {
		double sample = samples[i];
		for (Section &section : _sections)
			sample = runSection(section, i % _channels, sample);

		float value = isMuted ? 0.0f : (float)sample * input;
		float result = 0.0f;
		for (uint j = 0; j < _lines.size(); j++) {
			const float old = _lines[j].current();
			const float next = CLIP(value + old * gain, -kMaxSample, kMaxSample);
			_lines[j].current() = next;
			_lines[j].next();

			if (j + 2 < _lines.size())
				value = CLIP(old - next * gain, -kMaxSample, kMaxSample);
			else
				result += old - next * gain;
		}

		samples[i] = result * wet + samples[i] * dry;
	}
}

// Two readers go through a buffer at another speed, each one is silent when it has to jump
void AudioFilterObject::processPitchShift(float *samples, int frames) {
	const int kLength = 5000, kHalf = kLength / 2, kMin = 12;
	const double step = (1.0 - get("shift")) / kLength;
	DelayLine &line = _lines[0];
	const int size = line.samples.size();
	for (int i = 0; i < frames; i++) {
		_phase += step;
		_phase -= floor(_phase);

		const int delay1 = kMin + (int)(_phase * kLength), delay2 = kMin + (int)(_phase * kLength + kHalf) % kLength;
		const float gain = ABS(_phase * kLength + kMin - kHalf + kMin) / (kHalf + kMin);
		for (int channel = 0; channel < _channels; channel++, samples++, line.next()) {
			const float old1 = line.samples[((int)line.pos - delay1 * _channels + size) % size];
			const float old2 = line.samples[((int)line.pos - delay2 * _channels + size) % size];
			line.current() = *samples;
			*samples = old1 * (1.0f - gain) + old2 * gain;
		}
	}
}

// Lists of filters

AudioFilterChain::AudioFilterChain() {
	_list.type = ARRAY;
	_list.u.farr = new FArray;
	_list.u.farr->_isAudioFilterList = true;
}

void AudioFilterChain::update() {
	const DatumArray &list = _list.u.farr->arr;
	Common::Array<AudioFilterObject *> filters;
	for (const auto &it : list)
		if (AudioFilterObject *filter = LingoAudioFilter::toFilter(it))
			filters.push_back(filter);
	if (filters == _filters)
		return;

	for (AudioFilterObject *filter : filters) {
		bool isNew = true;
		for (AudioFilterObject *old : _filters)
			isNew = isNew && old != filter;
		if (isNew)
			filter->reset();
	}

	_filters = filters;
	_entries = list;
}

void AudioFilterChain::reset() {
	update();
	for (AudioFilterObject *filter : _filters)
		filter->reset();
}

void AudioFilterChain::process(float *samples, int frames, int channels, int rate) {
	for (AudioFilterObject *filter : _filters)
		filter->process(samples, frames, channels, rate);
}

bool AudioFilterChain::isSilent() const {
	for (const AudioFilterObject *filter : _filters)
		if (!filter->isSilent())
			return false;
	return true;
}

namespace LingoAudioFilter {

static const MethodProto audioFilterMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

void initMethods() {
	AudioFilterObject::initMethods(audioFilterMethods);
}

void cleanupMethods() {
	AudioFilterObject::cleanupMethods();
}

AudioFilterObject *toFilter(const Datum &d) {
	return d.type == OBJECT && d.u.obj->getObjType() == kValueObj ? dynamic_cast<AudioFilterObject *>(d.u.obj) : nullptr;
}

bool checkEntry(const Datum &list, const Datum &value) {
	if (list.type != ARRAY || !list.u.farr->_isAudioFilterList || toFilter(value))
		return true;
	g_lingo->lingoError("Wrong type");
	return false;
}

void b_audioFilter(int nargs) {
	if (nargs < 1 || nargs > 2) {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("Wrong number of parameters");
		g_lingo->pushVoid();
		return;
	}

	const Datum props = nargs == 2 ? g_lingo->pop() : Datum();
	const Datum type = g_lingo->pop();

	for (uint i = 0; type.type == SYMBOL && i < ARRAYSIZE(audioFilterTypes); i++) {
		if (!type.u.s->equalsIgnoreCase(audioFilterTypes[i].symbol))
			continue;

		AudioFilterObject *filter = new AudioFilterObject((AudioFilterType)i);
		const Datum result(filter);

		if (props.type == PARRAY) {
			for (auto &it : props.u.parr->arr) {
				if (it.p.type != SYMBOL)
					g_lingo->lingoError("Symbol expected");
				if (it.p.type != SYMBOL || !filter->setValue(*it.p.u.s, it.v)) {
					g_lingo->pushVoid();
					return;
				}
			}
		}

		g_lingo->push(result);
		return;
	}

	g_lingo->lingoError("Invalid parameter");
	g_lingo->pushVoid();
}

} // End of namespace LingoAudioFilter

} // End of namespace Director
