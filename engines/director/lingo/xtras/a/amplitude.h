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

#ifndef DIRECTOR_LINGO_XTRAS_A_AMPLITUDE_H
#define DIRECTOR_LINGO_XTRAS_A_AMPLITUDE_H

namespace Audio {
class AudioStream;
}

namespace Director {

class AmplitudeXtraObject : public Object<AmplitudeXtraObject> {
public:
	AmplitudeXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	void scan(Audio::AudioStream &stream, int sampleSize);
	void updateIndex();
	Datum fail(int error);

	int _scale = 256;		// The value of the loudest possible sample
	int _resolution = 15;	// Values per second
	bool _smoothed = false;
	bool _useDB = false;
	bool _normalize = false;

	Common::Array<int16> _curve;	// Stereo sounds have the left and the right one in turns
	int _soundChannel = 0;
	int _channelCount = 1;
	double _interval = 0;	// Milliseconds per element of the curve
	bool _looping = false;
	int _loopStart = 0;		// In milliseconds
	int _loopEnd = 0;

	int _index = -1;		// What is playing now, -1 for silence
	int _error = 0;
};

namespace AmplitudeXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_ampRegister(int nargs);
void m_ampSetSound(int nargs);
void m_ampGetCurve(int nargs);
void m_ampGetMonoCurve(int nargs);
void m_ampSetCurve(int nargs);
void m_ampSetLoopPoints(int nargs);
void m_ampGetError(int nargs);

} // End of namespace AmplitudeXtra

} // End of namespace Director

#endif
