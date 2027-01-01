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
#include "common/text-to-speech.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/s/speechxtra.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
-- xtra SpeechXtra
* voiceCount
* voiceGet
* voiceGetAll
* voiceGetPitch
* voiceGetRate
* voiceGetVolume
* voiceInitialize
* voicePause
* voiceResume
* voiceSet integer voiceIndex
* voiceSetPitch integer value
* voiceSetRate integer rate
* voiceSetVolume integer volume
* voiceSpeak string stringToSpeak
* voiceState
* voiceStop
* voiceWordPos

All handlers are there since D10. Without speech all of them return 0.
- voiceInitialize(): 1 if there is speech, else 0. A failed attempt is not repeated.
- voiceCount(): number of voices.
- voiceGet(): the current voice, [#name: string, #age: string, #gender: string, #index: integer]. voiceGetAll(): a list
  of them. #gender is "Male", "Female" or "Neuter", #age is "Child", "Adult" and others, as the system calls them.
- voiceSet(1 to voiceCount()): the number which was set, for the next voiceSpeak(). Others become the nearest one.
- voiceSetPitch(), voiceSetRate(), voiceSetVolume(): the new value. The range is that of the system. Newer Windows has -10
  to 10 for rate and pitch and 0 to 100 for the volume, older ones and the Macintosh have others.
- voiceSpeak(string): ends the text before and also a pause. The result has no meaning.
- voicePause(), voiceResume(), voiceStop(): 1 if successful, else 0. Only a voice which speaks can be paused.
- voiceState(): #playing, #paused or #stopped.
- voiceWordPos(): number of the word which is spoken, 0 at the end.
Not implemented: voiceWordPos() is always 0, the ages "Senior" and similar, the ranges of older systems.
 */

namespace Director {

const char *SpeechXtraXtra::xlibName = "SpeechXtra";
const XlibFileDesc SpeechXtraXtra::fileNames[] = {
	{ "speechxtra",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto SpeechXtraXtra::builtins[] = {
	{ "voiceCount",			SpeechXtraXtra::m_voiceCount,		0, 0,	1000, HBLTIN },
	{ "voiceGet",			SpeechXtraXtra::m_voiceGet,			0, 0,	1000, HBLTIN },
	{ "voiceGetAll",		SpeechXtraXtra::m_voiceGetAll,		0, 0,	1000, HBLTIN },
	{ "voiceGetPitch",		SpeechXtraXtra::m_voiceGetPitch,	0, 0,	1000, HBLTIN },
	{ "voiceGetRate",		SpeechXtraXtra::m_voiceGetRate,		0, 0,	1000, HBLTIN },
	{ "voiceGetVolume",		SpeechXtraXtra::m_voiceGetVolume,	0, 0,	1000, HBLTIN },
	{ "voiceInitialize",	SpeechXtraXtra::m_voiceInitialize,	0, 0,	1000, HBLTIN },
	{ "voicePause",			SpeechXtraXtra::m_voicePause,		0, 0,	1000, HBLTIN },
	{ "voiceResume",		SpeechXtraXtra::m_voiceResume,		0, 0,	1000, HBLTIN },
	{ "voiceSet",			SpeechXtraXtra::m_voiceSet,			1, 1,	1000, HBLTIN },
	{ "voiceSetPitch",		SpeechXtraXtra::m_voiceSetPitch,	1, 1,	1000, HBLTIN },
	{ "voiceSetRate",		SpeechXtraXtra::m_voiceSetRate,		1, 1,	1000, HBLTIN },
	{ "voiceSetVolume",		SpeechXtraXtra::m_voiceSetVolume,	1, 1,	1000, HBLTIN },
	{ "voiceSpeak",			SpeechXtraXtra::m_voiceSpeak,		1, 1,	1000, HBLTIN },
	{ "voiceState",			SpeechXtraXtra::m_voiceState,		0, 0,	1000, HBLTIN },
	{ "voiceStop",			SpeechXtraXtra::m_voiceStop,		0, 0,	1000, HBLTIN },
	{ "voiceWordPos",		SpeechXtraXtra::m_voiceWordPos,		0, 0,	1000, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

static int currentVoice = 0;
static int currentPitch = 0;
static int currentRate = 0;

SpeechXtraXtraObject::SpeechXtraXtraObject(ObjectType ObjectType) :Object<SpeechXtraXtraObject>("SpeechXtra") {
	_objType = ObjectType;
}

bool SpeechXtraXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum SpeechXtraXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(SpeechXtraXtra::xlibName);
	warning("SpeechXtraXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

static Common::TextToSpeechManager *getSpeech();

void SpeechXtraXtra::open(ObjectType type, const Common::Path &path) {
    SpeechXtraXtraObject::initMethods(xlibMethods);
    SpeechXtraXtraObject *xobj = new SpeechXtraXtraObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(builtins);
}

void SpeechXtraXtra::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
	if (Common::TextToSpeechManager *speech = getSpeech())
		speech->stop();
    SpeechXtraXtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

// Without speech all handlers return 0
static Common::TextToSpeechManager *getSpeech() {
#ifdef USE_TTS
	Common::TextToSpeechManager *speech = g_system->getTextToSpeechManager();
	if (speech && !speech->getVoicesArray().empty())
		return speech;
#endif
	return nullptr;
}

// The range is -10 to 10, that of ScummVM -100 to 100. Values outside of it are kept.
static int toScummVM(int value) {
	return CLIP(value, -10, 10) * 10;
}

static Datum getVoiceInfo(Common::TTSVoice voice, int index) {
	static const char *const genders[] = { "Male", "Female", "Neuter" };
	Datum info = newPropList();
	addSymbolProp(info, "name", voice.getDescription());
	addSymbolProp(info, "age", Common::String(voice.getAge() == Common::TTSVoice::CHILD ? "Child" : "Adult"));
	addSymbolProp(info, "gender", Common::String(genders[voice.getGender()]));
	addSymbolProp(info, "index", index);
	return info;
}

void SpeechXtraXtra::m_voiceCount(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	g_lingo->push(speech ? (int)speech->getVoicesArray().size() : 0);
}

void SpeechXtraXtra::m_voiceGet(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	g_lingo->push(speech ? getVoiceInfo(speech->getVoicesArray()[currentVoice], currentVoice + 1) : Datum(0));
}

void SpeechXtraXtra::m_voiceGetAll(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	if (!speech) {
		g_lingo->push(0);
		return;
	}

	const Common::Array<Common::TTSVoice> voices = speech->getVoicesArray();
	Datum result = newList();
	for (uint i = 0; i < voices.size(); i++)
		result.u.farr->arr.push_back(getVoiceInfo(voices[i], i + 1));
	g_lingo->push(result);
}

void SpeechXtraXtra::m_voiceGetPitch(int nargs) {
	g_lingo->push(getSpeech() ? currentPitch : 0);
}

void SpeechXtraXtra::m_voiceGetRate(int nargs) {
	g_lingo->push(getSpeech() ? currentRate : 0);
}

void SpeechXtraXtra::m_voiceGetVolume(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	g_lingo->push(speech ? speech->getVolume() : 0);
}

void SpeechXtraXtra::m_voiceInitialize(int nargs) {
	g_lingo->push(getSpeech() ? 1 : 0);
}

void SpeechXtraXtra::m_voicePause(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	if (!speech || !speech->isSpeaking()) {
		g_lingo->push(0);
		return;
	}

	if (!speech->isPaused())
		speech->pause();
	g_lingo->push(1);
}

void SpeechXtraXtra::m_voiceResume(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	const bool paused = speech && speech->isPaused();
	if (paused)
		speech->resume();
	// Only the Macintosh reports the success
	g_lingo->push(paused && g_director->getPlatform() == Common::kPlatformMacintosh ? 1 : 0);
}

static bool popInt(int &value) {
	const Datum d = g_lingo->pop();
	if (d.type != INT && d.type != FLOAT) {
		g_lingo->lingoError("Integer expected");
		return false;
	}
	value = d.asInt();
	return true;
}

void SpeechXtraXtra::m_voiceSet(int nargs) {
	int index;
	if (!popInt(index))
		return;

	Common::TextToSpeechManager *speech = getSpeech();
	if (!speech) {
		g_lingo->push(0);
		return;
	}

	if (!speech->isSpeaking() && !speech->isPaused()) {
		index = CLIP<int>(index, 1, speech->getVoicesArray().size());
		currentVoice = index - 1;
		speech->setVoice(currentVoice);
	}

	g_lingo->push(index);
}

void SpeechXtraXtra::m_voiceSetPitch(int nargs) {
	int pitch;
	if (!popInt(pitch))
		return;

	Common::TextToSpeechManager *speech = getSpeech();
	if (speech) {
		currentPitch = pitch;
		speech->setPitch(toScummVM(pitch));
	}

	g_lingo->push(speech ? currentPitch : 0);
}

void SpeechXtraXtra::m_voiceSetRate(int nargs) {
	int rate;
	if (!popInt(rate))
		return;

	Common::TextToSpeechManager *speech = getSpeech();
	if (speech) {
		currentRate = rate;
		speech->setRate(toScummVM(rate));
	}

	g_lingo->push(speech ? currentRate : 0);
}

void SpeechXtraXtra::m_voiceSetVolume(int nargs) {
	int volume;
	if (!popInt(volume))
		return;
	Common::TextToSpeechManager *speech = getSpeech();
	if (speech && volume >= 0 && volume <= 100)
		speech->setVolume(volume);
	g_lingo->push(speech ? speech->getVolume() : 0);
}

void SpeechXtraXtra::m_voiceSpeak(int nargs) {
	const Datum text = g_lingo->pop();
	if (text.type != STRING) {
		g_lingo->lingoError("String expected");
		return;
	}

	Common::TextToSpeechManager *speech = getSpeech();
	if (speech) {
		if (speech->isPaused())
			speech->stop();
		speech->say(*text.u.s, Common::TextToSpeechManager::INTERRUPT);
	}

	g_lingo->push(0);
}

void SpeechXtraXtra::m_voiceState(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	if (!speech) {
		g_lingo->push(0);
		return;
	}
	g_lingo->push(newSymbol(speech->isPaused() ? "paused" : speech->isSpeaking() ? "playing" : "stopped"));
}

void SpeechXtraXtra::m_voiceStop(int nargs) {
	Common::TextToSpeechManager *speech = getSpeech();
	if (speech)
		speech->stop();
	g_lingo->push(speech ? 1 : 0);
}

void SpeechXtraXtra::m_voiceWordPos(int nargs) {
	// Movies ask for it in every frame
	static bool isReported = false;
	if (!isReported)
		warning("STUB: SpeechXtraXtra::m_voiceWordPos(): the position in the text is unknown");
	isReported = true;
	g_lingo->push(0);
}

} // End of namespace Director
