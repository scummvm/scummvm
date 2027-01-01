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
#include "director/score.h"
#include "director/sound.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/lingo/lingo-sound.h"
#include "director/lingo/lingo-values.h"

namespace Director {


static DirectorSound *getSoundManager() {
	return g_director->getCurrentWindow()->getSoundManager();
}

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

// The name is the ilk
SoundChannelObject::SoundChannelObject(int channel)
		: Object(g_director->getVersion() >= 1100 ? "sound" : "instance"), _channel(channel) {
	_objType = kValueObj;
}

bool SoundChannelObject::equals(const AbstractObject *obj) const {
	const SoundChannelObject *other = dynamic_cast<const SoundChannelObject *>(obj);
	return other && other->_channel == _channel;
}

static const char *const soundProps[] = {
	"channelCount", "currentChannel", "currentTime", "elapsedTime", "endTime", "loopCount", "loopEndTime", "loopsRemaining", "loopStartTime",
	"member", "pan", "preloadTime", "rateShift", "sampleCount", "sampleRate", "sampleSize", "startTime", "status", "volume", nullptr
};

// Playing sounds are described like the output of Director for Windows up to 11, not like the member
const int kOutputRate = 22050;
const int kOutputSampleSize = 16;

bool SoundChannelObject::hasProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("mostRecentCuePoint"))
		return true;

	// Channels above the last one are objects too, but do not have other properties
	if (_channel > getNumSoundChannels())
		return false;

	for (const char *const *prop = soundProps; *prop; prop++) {
		if (propName.equalsIgnoreCase(*prop))
			return true;
	}

	return false;
}

Datum SoundChannelObject::getProp(const Common::String &propName) {
	DirectorSound *sound = getSoundManager();
	SoundChannel *channel = sound->getChannel(_channel);
	const bool isPlaying = sound->getStatus(_channel) >= kSoundPlaying;

	if (propName.equalsIgnoreCase("mostRecentCuePoint"))
		return Datum(sound->getMostRecentCuePoint(_channel));

	if (propName.equalsIgnoreCase("volume")) {
		sound->fadeChannels();	// It also changes while a script runs
		return Datum(channel->volume);
	}

	if (propName.equalsIgnoreCase("pan"))
		return Datum(channel->pan);
	if (propName.equalsIgnoreCase("preloadTime"))
		return Datum(channel->preloadTime);
	if (propName.equalsIgnoreCase("status"))
		return Datum((int)sound->getStatus(_channel));
	if (propName.equalsIgnoreCase("member"))
		return isPlaying && channel->current.member.member ? Datum(channel->current.member) : Datum();
	if (propName.equalsIgnoreCase("loopCount") && isPlaying && !channel->current.member.member)
		return Datum(1);	// A file
	if (propName.equalsIgnoreCase("loopCount"))
		return Datum(channel->current.loopCount >= 0 ? channel->current.loopCount : 1);
	if (propName.equalsIgnoreCase("currentChannel"))
		return Datum(_channel);
	if (propName.equalsIgnoreCase("rateShift"))
		return Datum(isPlaying ? channel->current.rateShift : 0.0);
	if (propName.equalsIgnoreCase("loopsRemaining"))
		return Datum(sound->getLoopsRemaining(_channel));

	int channelCount = 2, sampleSize = kOutputSampleSize, sampleRate = kOutputRate;
	CastMember *member = isPlaying && channel->current.member.member ? g_director->getCurrentMovie()->getCastMember(channel->current.member) : nullptr;
	if (g_director->getVersion() >= 1150 && member && member->_type == kCastSound) {
		channelCount = member->getProp("channelCount").asInt();
		sampleSize = member->getProp("sampleSize").asInt();
		sampleRate = (int)(member->getProp("sampleRate").asInt() * pow(2.0, channel->current.rateShift / 12));
	}

	if (propName.equalsIgnoreCase("channelCount"))
		return Datum(isPlaying ? channelCount : 0);
	if (propName.equalsIgnoreCase("sampleSize"))
		return Datum(isPlaying ? sampleSize : 0);
	if (propName.equalsIgnoreCase("sampleRate"))
		return Datum(isPlaying ? sampleRate : 0);

	const PlayedPart part = isPlaying ? channel->part : PlayedPart();
	if (propName.equalsIgnoreCase("sampleCount"))
		return Datum((int)round((part.exactEnd - part.start) * sampleRate / 1000));
	if (propName.equalsIgnoreCase("currentTime"))
		return Datum((double)sound->getCurrentTime(_channel));
	if (propName.equalsIgnoreCase("elapsedTime"))
		return Datum((double)(isPlaying ? g_system->getMixer()->getSoundElapsedTime(channel->handle) : 0));
	if (propName.equalsIgnoreCase("startTime"))
		return Datum((double)part.start);
	if (propName.equalsIgnoreCase("loopStartTime"))
		return Datum((double)part.loopStart);
	if (propName.equalsIgnoreCase("loopEndTime"))
		return Datum((double)part.loopEnd);

	return Datum(part.exactEnd);	// endTime
}

void SoundChannelObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("volume")) {
		getSoundManager()->setChannelVolume(_channel, CLIP(value.asInt(), 0, 255));
	} else if (propName.equalsIgnoreCase("pan")) {
		getSoundManager()->setPan(_channel, value.asInt());
	} else if (propName.equalsIgnoreCase("preloadTime")) {
		getSoundManager()->getChannel(_channel)->preloadTime = value.asInt();
	} else if (propName.equalsIgnoreCase("currentTime")) {
		getSoundManager()->setCurrentTime(_channel, value.asInt());
	} else {
		g_lingo->lingoError("sound: Cannot set property '%s'", propName.c_str());
	}
}

namespace LingoSound {

static int getChannel() {
	return static_cast<SoundChannelObject *>(g_lingo->_state->me.u.obj)->_channel;
}

static bool isSound(const CastMemberID &id) {
	CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
	return member && member->_type == kCastSound;
}

// A sound is a cast member, or a property list with at least #member. Other cast
// members are ignored.
static bool addSound(const Datum &d, Common::Array<QueuedSound> &playList) {
	QueuedSound sound;
	sound.window = g_director->getCurrentWindow();
	bool hasMember = d.type == CASTREF;
	if (hasMember) {
		sound.member = d.asMemberID();
	} else if (d.type == PARRAY) {
		for (auto &it : d.u.parr->arr) {
			if (it.p.type != SYMBOL)
				continue;

			const Common::String &name = *it.p.u.s;
			if (name.equalsIgnoreCase("member") && it.v.type == CASTREF) {
				sound.member = it.v.asMemberID();
				hasMember = true;
			} else if (name.equalsIgnoreCase("loopCount")) {
				sound.loopCount = MAX(it.v.asInt(), 0);
			} else if (name.equalsIgnoreCase("startTime")) {
				sound.startTime = MAX(it.v.asInt(), 0);
			} else if (name.equalsIgnoreCase("endTime")) {
				sound.endTime = MAX(it.v.asInt(), 0);
			} else if (name.equalsIgnoreCase("loopStartTime")) {
				sound.loopStartTime = MAX(it.v.asInt(), 0);
			} else if (name.equalsIgnoreCase("loopEndTime")) {
				sound.loopEndTime = MAX(it.v.asInt(), 0);
			} else if (name.equalsIgnoreCase("rateShift")) {
				sound.rateShift = (int)(it.v.asFloat() * 100) / 100.0;
			}
		}
	}

	if (!hasMember) {
		g_lingo->lingoError("sound: Sound cast member expected");
		return false;
	}

	if (d.type == PARRAY)
		sound.entry.reset(new Datum(d.clone()));
	if (isSound(sound.member))
		playList.push_back(sound);

	return true;
}

static void addProp(Datum &list, const char *name, const Datum &value) {
	list.u.parr->arr.push_back(PCell(makeSymbol(name), value));
}

static SoundChannel *getSoundChannel() {
	return getSoundManager()->getChannel(getChannel());
}

static void setLoading(SoundChannel *channel) {
	if (channel->status == kSoundIdle && !channel->playList.empty())
		channel->status = kSoundLoading;
}

static void m_queue(int nargs) {
	SoundChannel *channel = getSoundChannel();
	if (addSound(g_lingo->pop(), channel->playList))
		setLoading(channel);
	g_lingo->pushVoid();
}

static void m_setPlayList(int nargs) {
	Datum list = g_lingo->pop();
	g_lingo->pushVoid();
	if (list.type != ARRAY) {
		g_lingo->lingoError("setPlayList: List expected");
		return;
	}

	Common::Array<QueuedSound> playList;
	for (auto &it : list.u.farr->arr) {
		if (!addSound(it, playList))
			return;
	}

	SoundChannel *channel = getSoundChannel();
	channel->playList = playList;
	if (channel->status == kSoundLoading)
		channel->status = kSoundIdle;
	setLoading(channel);
}

static void m_getPlayList(int nargs) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;

	for (auto &it : getSoundChannel()->playList) {
		if (it.entry) {
			result.u.farr->arr.push_back(it.entry->clone());
			continue;
		}

		Datum entry;
		entry.type = PARRAY;
		entry.u.parr = new PArray;
		addProp(entry, "member", Datum(it.member));
		result.u.farr->arr.push_back(entry);
	}

	g_lingo->push(result);
}

// play() plays the list or continues after pause(), play(sound) replaces the list
static void m_play(int nargs) {
	if (nargs) {
		Common::Array<QueuedSound> playList;
		if (addSound(g_lingo->pop(), playList) && !playList.empty()) {
			getSoundChannel()->playList = playList;
			getSoundManager()->playNextInList(getChannel());
		}
	} else {
		getSoundManager()->playList(getChannel());
	}

	g_lingo->pushVoid();
}

static void m_playFile(int nargs) {
	getSoundManager()->playFile(g_lingo->pop().asString(), getChannel());
	g_lingo->pushVoid();
}

static void m_playNext(int nargs) {
	getSoundManager()->playNextInList(getChannel());
	g_lingo->pushVoid();
}

static void m_pause(int nargs) {
	getSoundManager()->pauseList(getChannel());
	g_lingo->pushVoid();
}

static void m_suspend(int nargs) {
	getSoundManager()->pauseList(getChannel(), kSoundSuspended);
	g_lingo->pushVoid();
}

static void m_resume(int nargs) {
	getSoundManager()->resumeList(getChannel());
	g_lingo->pushVoid();
}

static void m_isPaused(int nargs) {
	// The original returns the opposite
	g_lingo->push(Datum(getSoundChannel()->pauseStatus == kSoundIdle ? 1 : 0));
}

static void m_showProps(int nargs) {
	static const char *const props[] = {
		"currentTime", "elapsedTime", "startTime", "loopStartTime", "loopEndTime", "endTime", "loopCount", "loopsRemaining", "rateShift", "member", "preLoadTime",
		"pan", "volume", "currentChannel", "channelCount", "sampleCount", "sampleRate", "sampleSize", "mostRecentCuePoint", "status", nullptr
	};

	SoundChannelObject *sound = static_cast<SoundChannelObject *>(g_lingo->_state->me.u.obj);
	for (const char *const *prop = props; *prop; prop++)
		debug("%-20s%s", (Common::String(*prop) + ":").c_str(), sound->getProp(*prop).asString().c_str());
	g_lingo->pushVoid();
}

static void m_stop(int nargs) {
	getSoundManager()->stopList(getChannel());
	g_lingo->pushVoid();
}

static void m_rewind(int nargs) {
	SoundChannel *channel = getSoundChannel();
	if (channel->status >= kSoundPlaying) {
		channel->playList.insert_at(0, channel->current);
		getSoundManager()->playNextInList(getChannel());
	}
	g_lingo->pushVoid();
}

static void m_breakLoop(int nargs) {
	getSoundManager()->breakLoop(getChannel());
	g_lingo->pushVoid();
}

static void m_isPastCuePoint(int nargs) {
	if (nargs != 1) {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("isPastCuePoint: Handler not defined");
		g_lingo->pushVoid();
		return;
	}

	const Datum cuePoint = g_lingo->pop();
	g_lingo->push(Datum(getSoundManager()->isPastCuePoint(getChannel(), cuePoint)));
}

static void m_isBusy(int nargs) {
	DirectorSound *sound = getSoundManager();
	const bool isOfMixer = sound->isChannelActive(getChannel()) && sound->getChannel(getChannel())->part.isOfMixer;
	g_lingo->push(Datum(sound->getStatus(getChannel()) >= kSoundPlaying || isOfMixer ? 1 : 0));
}

static void fade(int nargs, bool fadeIn) {
	const int ms = nargs ? g_lingo->pop().asInt() : 1000;
	g_lingo->pushVoid();
	if (ms < 0) {
		g_lingo->lingoError("Argument out of range");
		return;
	}
	getSoundManager()->fadeSound(getChannel(), fadeIn, ms);
}

static void m_fadeIn(int nargs) {
	fade(nargs, true);
}

static void m_fadeOut(int nargs) {
	fade(nargs, false);
}

static void m_fadeTo(int nargs) {
	const int ms = nargs > 1 ? g_lingo->pop().asInt() : 1000;
	const int volume = CLIP(g_lingo->pop().asInt(), 0, 255);
	g_lingo->pushVoid();
	if (ms < 0) {
		g_lingo->lingoError("Argument out of range");
		return;
	}

	getSoundManager()->fadeChannels();
	getSoundManager()->fadeSoundTo(getChannel(), getSoundChannel()->volume, volume, ms);
}

static const MethodProto soundMethods[] = {
	{ "breakLoop",		m_breakLoop,		0, 0, 700 },
	{ "fadeIn",			m_fadeIn,			0, 1, 700 },
	{ "fadeOut",		m_fadeOut,			0, 1, 700 },
	{ "fadeTo",			m_fadeTo,			1, 2, 700 },
	{ "getPlayList",	m_getPlayList,		0, 0, 700 },
	{ "isBusy",			m_isBusy,			0, 0, 700 },
	{ "isPastCuePoint",	m_isPastCuePoint,	-1, 0, 600 },
	{ "isPaused",		m_isPaused,			0, 0, 700 },
	{ "pause",			m_pause,			0, 0, 700 },
	{ "play",			m_play,				0, 1, 700 },
	{ "playFile",		m_playFile,			1, 1, 1000 },
	{ "playNext",		m_playNext,			0, 0, 700 },
	{ "queue",			m_queue,			1, 1, 700 },
	{ "resume",			m_resume,			0, 0, 700 },
	{ "rewind",			m_rewind,			0, 0, 700 },
	{ "setaProp",		LingoValues::m_setProp, 2, 2, 700 },
	{ "setPlayList",	m_setPlayList,		1, 1, 700 },
	{ "setProp",		LingoValues::m_setProp, 2, 2, 700 },
	{ "showProps",		m_showProps,		0, 0, 700 },
	{ "stop",			m_stop,				0, 0, 700 },
	{ "suspend",		m_suspend,			0, 0, 700 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void initMethods() {
	SoundChannelObject::initMethods(soundMethods);
}

void cleanupMethods() {
	SoundChannelObject::cleanupMethods();
}

void b_sound(int nargs) {
	int channel = g_lingo->pop().asInt();
	if (channel < 1) {
		warning("sound: Invalid channel %d", channel);
		g_lingo->pushVoid();
		return;
	}
	g_lingo->push(Datum(new SoundChannelObject(channel)));
}

} // End of namespace LingoSound

} // End of namespace Director
