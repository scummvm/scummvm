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
#ifndef DIRECTOR_LINGO_LINGO_AUDIOFILTER_H
#define DIRECTOR_LINGO_LINGO_AUDIOFILTER_H

#include "director/lingo/lingo-values.h"

namespace Director {

enum AudioFilterType {
	kAudioFilterEcho,
	kAudioFilterFlange,
	kAudioFilterLowPass,
	kAudioFilterHighPass,
	kAudioFilterBandPass,
	kAudioFilterBandStop,
	kAudioFilterParamEq,
	kAudioFilterEnvelope,
	kAudioFilterDistortion,
	kAudioFilterAmplifier,
	kAudioFilterFadeIn,
	kAudioFilterFadeOut,
	kAudioFilterFadeTo,
	kAudioFilterReverb,
	kAudioFilterPitchShift
};

struct AudioFilterProp;

// audioFilter(), D11.5+
// process(), reset() and isSilent() are called while a sound plays: the caller has locked the audio mixer.
// shortcut: a filter has one state, in the lists of two sounds at once it would mix them up. Give each list its own
// state when a movie does this.
class AudioFilterObject : public ValueObject<AudioFilterObject> {
public:
	explicit AudioFilterObject(AudioFilterType type);
	AudioFilterObject(const AudioFilterObject &src);

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override { setValue(propName, value); }
	// Returns false after an error
	bool setValue(const Common::String &propName, const Datum &value);

	// Changes samples in place, they are as large as those with 16 bits
	void process(float *samples, int frames, int channels, int rate);
	void reset();	// The sound starts
	bool isSilent() const;	// Nothing comes after the end of the sound

	const AudioFilterType _type;

private:
	bool setBytes(const Datum &value);
	bool setRanges(const Datum &value);

	// Two poles and two zeros
	struct Section {
		double a1, a2, b0, b1, b2;
		double state[6][2];	// For each channel
	};
	// A buffer which is written and read at the same place
	struct DelayLine {
		void resize(uint size);
		bool isSilent() const;
		float &current() { return samples[pos]; }
		void next() { pos = pos + 1 < samples.size() ? pos + 1 : 0; }

		Common::Array<float> samples;
		uint pos = 0;
	};

	double get(const char *propName) const;
	void configure();
	void addSections(bool isHighPass, int order, double frequency);
	void addSection(double num0, double num1, double num2, double den0, double den1, double den2);
	static double runSection(Section &section, int channel, double sample);
	void runSections(float *samples, int count);
	double getWave(double rate, int waveform);

	void processEcho(float *samples, int count);
	void processFlange(float *samples, int frames);
	void processEnvelope(float *samples, int frames);
	void processDistortion(float *samples, int count);
	void processFade(float *samples, int frames);
	void processReverb(float *samples, int count);
	void processPitchShift(float *samples, int frames);

	Common::Array<double> _values;	// Of the properties, for symbols the index
	Common::Array<float> _ranges;	// distortionValues, row after row
	Common::Array<byte> _bytes;

	bool _isChanged = true;	// configure() is needed
	int _rate = 0;
	int _channels = 0;
	Common::Array<Section> _sections;
	Common::Array<DelayLine> _lines;
	double _phase = 0.0;		// Of the wave, 0 to 1
	double _wave = 0.0;
	double _gain = 0.0;			// Of the fades
	double _gainStep = 0.0;
	double _gainTarget = 0.0;
	int _delay = -1;			// Frames until the fade starts
	int _inputs = 0;			// Of the reverb
	uint32 _random = 1;
};

namespace LingoAudioFilter {

void initMethods();
void cleanupMethods();

AudioFilterObject *toFilter(const Datum &d);

// To be called for each new entry of a list. Returns false for something else than an audio
// filter in the filterList of a mixer or a sound object.
bool checkEntry(const Datum &list, const Datum &value);

void b_audioFilter(int nargs);

} // End of namespace LingoAudioFilter

// The filterList of a mixer or a sound object with the filters which are in use
class AudioFilterChain {
public:
	AudioFilterChain();

	const Datum &getList() const { return _list; }

	// To be called with the audio mixer locked
	void update();	// Scripts change the list without telling
	void reset();
	void process(float *samples, int frames, int channels, int rate);
	bool isSilent() const;

private:
	Datum _list;
	DatumArray _entries;	// Keeps the filters
	Common::Array<AudioFilterObject *> _filters;
};

} // End of namespace Director

#endif
