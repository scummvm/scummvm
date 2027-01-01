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

#include "audio/audiostream.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/window.h"
#include "director/castmember/sound.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/a/amplitude.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs: Tokimeki Memorial Girl's Side Typing
 *
 **************************************************/

/*
-- xtra Amplitude
new object me
* ampRegister string userName, string regString -- enter user name and registration string.
ampSetSound object me, integer soundChannel, any srcCMem -- define a sound to be scanned for amplitude data, the sound channel will be polled during payback.
ampGetCurve object me -- returns a list of amplitude values for the current sound defined by SetSound(). Returns a stereo or mon list depending on the sound source.
ampGetMonoCurve object meo -- returns a list of mono amplitude values for the current sound defined by SetSound(). Always returns a mono list.
ampSetCurve object me, any ampList, integer soundChannel, integer loopStart, integer loopEnd, integer stereo -- sends a list (ampList) of values to the xtra.
ampSetLoopPoints object me, integer loopStart, integer loopEnd -- set loop points (in whole milliseconds) for Windows playback.
ampGetError object me -- returns the current error status for the Amplitude xtra.
 */

namespace Director {

const char *AmplitudeXtra::xlibName = "Amplitude";
const XlibFileDesc AmplitudeXtra::fileNames[] = {
	{ "amplitude",   nullptr },
	{ nullptr,        nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				AmplitudeXtra::m_new,					0, 0,	500 },
	{ "ampSetSound",		AmplitudeXtra::m_ampSetSound,			2, 2,	500 },
	{ "ampGetCurve",		AmplitudeXtra::m_ampGetCurve,			0, 0,	500 },
	{ "ampGetMonoCurve",	AmplitudeXtra::m_ampGetMonoCurve,		0, 0,	500 },
	{ "ampSetCurve",		AmplitudeXtra::m_ampSetCurve,			5, 5,	500 },
	{ "ampSetLoopPoints",	AmplitudeXtra::m_ampSetLoopPoints,		2, 2,	500 },
	{ "ampGetError",		AmplitudeXtra::m_ampGetError,			0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "ampRegister", AmplitudeXtra::m_ampRegister, 2, 2, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

enum AmplitudeError {
	kAmpErrMemberReference = -3000,
	kAmpErrMemberType = -3001,
	kAmpErrMemberProperties = -3002,
	kAmpErrNoCurve = -3003,
	kAmpErrLoopPoints = -3004,
	kAmpErrFile = -3005,
	kAmpErrList = -3006,
	kAmpErrParameter = -4003,
	kAmpErrNoProperty = -4004,
	kAmpErrRange = -4005
};

static const struct {
	int code;
	const char *text;
} kAmplitudeErrors[] = {
	{ 0, "No error!" },
	{ kAmpErrMemberReference, "Invalid cast member reference!" },
	{ kAmpErrMemberType, "Invalid or unsupported cast member type!" },
	{ kAmpErrMemberProperties, "Unable to get sound member properties!" },
	{ kAmpErrNoCurve, "There is no amplitude curve loaded! Use SetSound() first." },
	{ kAmpErrLoopPoints, "Invalid loop point value(s). Check that you use millesecond values and that the start point is before the end point." },
	{ kAmpErrFile, "Unsupported cast member type or file not found!" },
	{ kAmpErrList, "Error reading amplitude list!" },
	{ kAmpErrParameter, "Invalid parameter in method call!" },
	{ kAmpErrNoProperty, "Property not found!" },
	{ kAmpErrRange, "Property value outside valid range!" }
};

static const char *const kAmplitudeProps[] = {
	"name", "scale", "resolution", "use_dB", "normalize", "smoothed", "ampValue", "ampValueLeft", "ampValueRight", "ampIndex"
};

static int roundHalfUp(double value) {
	return (int)floor(value + 0.5);
}

AmplitudeXtraObject::AmplitudeXtraObject(ObjectType objType) : Object<AmplitudeXtraObject>("Amplitude") {
	_objType = objType;
}

bool AmplitudeXtraObject::hasProp(const Common::String &propName) {
	for (const char *name : kAmplitudeProps) {
		if (propName.equalsIgnoreCase(name))
			return true;
	}
	return false;
}

Datum AmplitudeXtraObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("name"))
		return Datum(AmplitudeXtra::xlibName);
	if (propName.equalsIgnoreCase("scale"))
		return Datum(_scale);
	if (propName.equalsIgnoreCase("resolution"))
		return Datum(_resolution);
	if (propName.equalsIgnoreCase("use_dB"))
		return Datum(_useDB);
	if (propName.equalsIgnoreCase("normalize"))
		return Datum(_normalize);
	if (propName.equalsIgnoreCase("smoothed"))
		return Datum(_smoothed);

	updateIndex();
	if (propName.equalsIgnoreCase("ampIndex"))
		return Datum(MAX(_index, 0));

	// Silence is far below the loudest value, which is 0 dB
	int left = _useDB ? 100 : 0;
	int right = left;
	if (_index >= 0) {
		left = _curve[_index];
		right = _curve[_index + _channelCount - 1];
	}

	if (propName.equalsIgnoreCase("ampValue"))
		return Datum((left + right) / 2);
	if (propName.equalsIgnoreCase("ampValueLeft"))
		return Datum(left);
	if (propName.equalsIgnoreCase("ampValueRight"))
		return Datum(right);

	_error = kAmpErrNoProperty;
	warning("AmplitudeXtraObject::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void AmplitudeXtraObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	const int number = value.asInt();
	const bool isFlag = number == 0 || number == 1;
	const bool isNumber = number > 0 && number <= 0x7fff;

	if (propName.equalsIgnoreCase("scale") && isNumber)
		_scale = number;
	else if (propName.equalsIgnoreCase("resolution") && isNumber)
		_resolution = number;
	else if (propName.equalsIgnoreCase("use_dB") && isFlag)
		_useDB = number;
	else if (propName.equalsIgnoreCase("normalize") && isFlag)
		_normalize = number;
	else if (propName.equalsIgnoreCase("smoothed") && isFlag)
		_smoothed = number;
	else {
		_error = hasProp(propName) && !propName.hasPrefixIgnoreCase("amp") && !propName.equalsIgnoreCase("name") ? kAmpErrRange : kAmpErrNoProperty;
		warning("AmplitudeXtraObject::setProp: can't set '%s' to %d", propName.c_str(), number);
	}
}

Datum AmplitudeXtraObject::fail(int error) {
	_error = error;
	return Datum(-1);
}

// The properties count at the time of the scan: each value is the highest sample of its time slice
void AmplitudeXtraObject::scan(Audio::AudioStream &stream, int sampleSize) {
	_channelCount = stream.isStereo() ? 2 : 1;
	_resolution = MIN(_resolution, stream.getRate());
	if (sampleSize == 8)
		_scale = MIN(_scale, 128);
	_interval = 1000.0 / _resolution / _channelCount;

	const uint sliceSize = MAX(1, roundHalfUp((double)stream.getRate() / _resolution)) * _channelCount;
	Common::Array<int> peaks;
	int peak[2] = { 0, 0 };
	int loudest = 0;
	uint total = 0;
	int16 buffer[4096];
	int count;
	while (!stream.endOfData() && (count = stream.readBuffer(buffer, ARRAYSIZE(buffer))) > 0) {
		for (int i = 0; i < count; i++) {
			int &current = peak[total % _channelCount];
			current = MAX(current, ABS<int>(buffer[i]));
			loudest = MAX(loudest, current);

			if (++total % sliceSize == 0) {
				for (int j = 0; j < _channelCount; j++) {
					peaks.push_back(peak[j]);
					peak[j] = 0;
				}
			}
		}
	}

	// The last slice counts from its half on
	if (total % sliceSize * 2 >= sliceSize) {
		for (int j = 0; j < _channelCount; j++)
			peaks.push_back(peak[j]);
	}

	const double factor = (_normalize && loudest ? 32767.0 / loudest : 1) * _scale / 32768;
	int highest = 0;
	_curve.clear();
	for (uint i = 0; i < peaks.size(); i++) {
		_curve.push_back(roundHalfUp(peaks[i] * factor));
		highest = MAX<int>(highest, _curve[i]);
	}

	if (_useDB) {
		for (uint i = 0; i < _curve.size(); i++)
			_curve[i] = _curve[i] ? roundHalfUp(20 * log10((double)highest / _curve[i])) : 0;
	}

	if (_smoothed) {
		for (int i = _channelCount; i < (int)_curve.size() - _channelCount; i++)
			_curve[i] = roundHalfUp((_curve[i - _channelCount] + _curve[i] + _curve[i + _channelCount]) / 3.0);
	}
}

// The original looks at the sound channel whenever Director is idle
void AmplitudeXtraObject::updateIndex() {
	DirectorSound *sound = g_director->getCurrentWindow()->getSoundManager();
	_index = -1;
	if (_curve.empty() || !sound->isChannelActive(_soundChannel))
		return;

	int time = sound->getCurrentTime(_soundChannel);
	if (_looping && time >= _loopEnd)
		time = _loopStart + (_loopEnd > _loopStart ? (time - _loopEnd) % (_loopEnd - _loopStart) : 0);

	_index = CLIP<int>(roundHalfUp(time / _interval), 0, _curve.size() - 1);
	_index -= _index % _channelCount;
}

void AmplitudeXtra::open(ObjectType type, const Common::Path &path) {
	AmplitudeXtraObject::initMethods(xlibMethods);
	AmplitudeXtraObject *xobj = new AmplitudeXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void AmplitudeXtra::close(ObjectType type) {
	AmplitudeXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void AmplitudeXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Accepts everything, there is no difference
void AmplitudeXtra::m_ampRegister(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

void AmplitudeXtra::m_ampSetSound(int nargs) {
	AmplitudeXtraObject *me = static_cast<AmplitudeXtraObject *>(g_lingo->_state->me.u.obj);
	Datum memberRef = g_lingo->pop();
	Datum soundChannel = g_lingo->pop();

	CastMember *member = memberRef.isCastRef() ? g_director->getCurrentMovie()->getCastMember(memberRef.asMemberID()) : nullptr;
	if (!member) {
		g_lingo->push(me->fail(kAmpErrMemberReference));
		return;
	}

	if (soundChannel.type != INT) {
		g_lingo->push(me->fail(kAmpErrParameter));
		return;
	}

	me->_soundChannel = soundChannel.u.i;
	if (member->_type != kCastSound) {
		g_lingo->push(me->fail(kAmpErrMemberProperties));
		return;
	}

	SoundCastMember *sound = static_cast<SoundCastMember *>(member);
	sound->load();
	Common::ScopedPtr<Audio::AudioStream> stream(sound->_audio ? sound->_audio->getAudioStream() : nullptr);
	if (!stream) {
		g_lingo->push(me->fail(kAmpErrFile));
		return;
	}

	me->_looping = sound->_looping;
	me->scan(*stream, sound->_audio->getSampleSize());
	g_lingo->push(Datum(0));
}

void AmplitudeXtra::m_ampGetCurve(int nargs) {
	AmplitudeXtraObject *me = static_cast<AmplitudeXtraObject *>(g_lingo->_state->me.u.obj);
	if (me->_curve.empty()) {
		g_lingo->push(me->fail(kAmpErrNoCurve));
		return;
	}

	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	for (int16 value : me->_curve)
		list.u.farr->arr.push_back(Datum(value));
	g_lingo->push(list);
}

void AmplitudeXtra::m_ampGetMonoCurve(int nargs) {
	AmplitudeXtraObject *me = static_cast<AmplitudeXtraObject *>(g_lingo->_state->me.u.obj);
	if (me->_curve.empty()) {
		g_lingo->push(me->fail(kAmpErrNoCurve));
		return;
	}

	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	for (uint i = 0; i + me->_channelCount <= me->_curve.size(); i += me->_channelCount)
		list.u.farr->arr.push_back(Datum((me->_curve[i] + me->_curve[i + me->_channelCount - 1]) / 2));
	g_lingo->push(list);
}

void AmplitudeXtra::m_ampSetCurve(int nargs) {
	AmplitudeXtraObject *me = static_cast<AmplitudeXtraObject *>(g_lingo->_state->me.u.obj);
	const bool isStereo = g_lingo->pop().asInt() == 1;
	const int loopEnd = g_lingo->pop().asInt();
	const int loopStart = g_lingo->pop().asInt();
	const int soundChannel = g_lingo->pop().asInt();
	Datum list = g_lingo->pop();
	if (list.type != ARRAY || list.u.farr->arr.empty()) {
		g_lingo->push(me->fail(kAmpErrParameter));
		return;
	}

	me->_curve.clear();
	for (const Datum &value : list.u.farr->arr)
		me->_curve.push_back(value.asInt());
	me->_channelCount = isStereo ? 2 : 1;
	if (me->_curve.size() % me->_channelCount)
		me->_curve.push_back(0);

	me->_interval = 1000.0 / me->_resolution / me->_channelCount;
	me->_soundChannel = soundChannel;
	me->_loopStart = loopStart;
	me->_loopEnd = loopEnd;
	me->_looping = loopEnd != 0;
	g_lingo->push(Datum(0));
}

void AmplitudeXtra::m_ampSetLoopPoints(int nargs) {
	AmplitudeXtraObject *me = static_cast<AmplitudeXtraObject *>(g_lingo->_state->me.u.obj);
	const int loopEnd = g_lingo->pop().asInt();
	const int loopStart = g_lingo->pop().asInt();
	if (loopStart >= loopEnd && loopEnd) {
		g_lingo->push(me->fail(kAmpErrLoopPoints));
		return;
	}

	me->_loopStart = loopStart;
	me->_loopEnd = loopEnd;
	g_lingo->push(Datum(0));
}

// Asking for the error clears it
void AmplitudeXtra::m_ampGetError(int nargs) {
	AmplitudeXtraObject *me = static_cast<AmplitudeXtraObject *>(g_lingo->_state->me.u.obj);
	Common::String text;
	for (const auto &error : kAmplitudeErrors) {
		if (error.code == me->_error)
			text = Common::String("Amplitude Xtra error: ") + error.text;
	}

	me->_error = 0;
	g_lingo->push(Datum(text));
}

} // End of namespace Director
