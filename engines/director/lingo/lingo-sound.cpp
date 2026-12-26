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

namespace Director {

const int kNumSoundChannels = 8;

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
	"channelCount", "currentTime", "elapsedTime", "endTime", "loopCount", "loopEndTime", "loopsRemaining", "loopStartTime",
	"member", "pan", "preloadTime", "sampleCount", "sampleRate", "startTime", "status", "volume", nullptr
};

bool SoundChannelObject::hasProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("mostRecentCuePoint"))
		return true;
	// Channels above the last one are objects too, but do not have other properties
	if (_channel > kNumSoundChannels)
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
	bool isPlaying = channel->status >= kSoundPlaying;

	if (propName.equalsIgnoreCase("mostRecentCuePoint"))
		return Datum(sound->getMostRecentCuePoint(_channel));
	if (propName.equalsIgnoreCase("volume"))
		return Datum(channel->volume);
	if (propName.equalsIgnoreCase("pan"))
		return Datum(channel->pan);
	if (propName.equalsIgnoreCase("preloadTime"))
		return Datum(channel->preloadTime);
	if (propName.equalsIgnoreCase("status"))
		return Datum((int)sound->getStatus(_channel));
	if (propName.equalsIgnoreCase("member"))
		return isPlaying ? Datum(channel->current.member) : Datum();
	if (propName.equalsIgnoreCase("loopCount"))
		return Datum(isPlaying ? channel->current.loopCount : 1);
	if (propName.equalsIgnoreCase("loopsRemaining"))
		return Datum(sound->getLoopsRemaining(_channel));

	Audio::SeekableAudioStream *stream = nullptr;
	if (isPlaying)
		stream = sound->getMemberStream(channel->current.member);
	Datum result(0);
	if (propName.equalsIgnoreCase("sampleRate")) {
		result = Datum(stream ? stream->getRate() : 0);
	} else if (propName.equalsIgnoreCase("channelCount")) {
		result = Datum(stream ? (stream->isStereo() ? 2 : 1) : 0);
	} else if (propName.equalsIgnoreCase("currentTime")) {
		result = Datum((double)(sound->getCurrentTime(_channel)));
	} else if (propName.equalsIgnoreCase("elapsedTime")) {
		result = Datum((double)(isPlaying ? g_system->getMixer()->getSoundElapsedTime(channel->handle) : 0));
	} else if (propName.equalsIgnoreCase("startTime") || propName.equalsIgnoreCase("loopStartTime")) {
		// The original does not show the start time which was given to queue()
		result = Datum(0.0);
	} else {
		// endTime, loopEndTime, sampleCount
		double end = stream ? stream->getLength().totalNumberOfFrames() * 1000.0 / stream->getRate() : 0;
		if (isPlaying && channel->current.endTime > 0)
			end = MIN<double>(end, channel->current.endTime);
		result = Datum(end);
		if (propName.equalsIgnoreCase("sampleCount"))
			result = Datum(stream ? (int)(end * stream->getRate() / 1000 + 0.5) : 0);
	}
	delete stream;
	return result;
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
			} else if (name.equalsIgnoreCase("loopStartTime") || name.equalsIgnoreCase("loopEndTime")) {
				warning("STUB: The %s of a queued sound", name.c_str());
			}
		}
	}

	if (!hasMember) {
		g_lingo->lingoError("sound: Sound cast member expected");
		return false;
	}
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
		Datum entry;
		entry.type = PARRAY;
		entry.u.parr = new PArray;
		addProp(entry, "member", Datum(it.member));
		if (it.loopCount >= 0)
			addProp(entry, "loopCount", Datum(it.loopCount));
		if (it.startTime)
			addProp(entry, "startTime", Datum(it.startTime));
		if (it.endTime)
			addProp(entry, "endTime", Datum(it.endTime));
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

static void m_playNext(int nargs) {
	getSoundManager()->playNextInList(getChannel());
	g_lingo->pushVoid();
}

static void m_pause(int nargs) {
	getSoundManager()->pauseList(getChannel());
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
	g_lingo->push(Datum(getSoundManager()->getStatus(getChannel()) >= kSoundPlaying ? 1 : 0));
}

static void fade(int nargs, bool fadeIn) {
	int ms = nargs ? g_lingo->pop().asInt() : 1000;
	getSoundManager()->registerFade(getChannel(), fadeIn, MAX(ms * 60 / 1000, 1));
	g_director->getCurrentMovie()->getScore()->_activeFade = true;
	g_lingo->pushVoid();
}

static void m_fadeIn(int nargs) {
	fade(nargs, true);
}

static void m_fadeOut(int nargs) {
	fade(nargs, false);
}

static void m_fadeTo(int nargs) {
	// shortcut: sets the volume at once, until fades can end at any volume
	if (nargs > 1)
		g_lingo->pop();
	getSoundManager()->setChannelVolume(getChannel(), CLIP(g_lingo->pop().asInt(), 0, 255));
	g_lingo->pushVoid();
}

static const MethodProto soundMethods[] = {
	{ "breakLoop",		m_breakLoop,		0, 0, 700 },
	{ "fadeIn",			m_fadeIn,			0, 1, 700 },
	{ "fadeOut",		m_fadeOut,			0, 1, 700 },
	{ "fadeTo",			m_fadeTo,			1, 2, 700 },
	{ "getPlayList",	m_getPlayList,		0, 0, 700 },
	{ "isBusy",			m_isBusy,			0, 0, 700 },
	{ "isPastCuePoint",	m_isPastCuePoint,	-1, 0, 600 },
	{ "pause",			m_pause,			0, 0, 700 },
	{ "play",			m_play,				0, 1, 700 },
	{ "playNext",		m_playNext,			0, 0, 700 },
	{ "queue",			m_queue,			1, 1, 700 },
	{ "rewind",			m_rewind,			0, 0, 700 },
	{ "setPlayList",	m_setPlayList,		1, 1, 700 },
	{ "stop",			m_stop,				0, 0, 700 },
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
