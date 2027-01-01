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

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/flashxtra.h"
#include "director/lingo/xtras-cast/vectorshapextra.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
Cast members #flash (since D6.5) and #flashComponent (since D9), and their sprites.
The timelines of the movie and its sprites run, everything is drawn and buttons work, but there are no texts which can be
changed, no sound and only the simplest actions. "Stub" marks what warns or only stores its value because of this. Values stand as default (allowed values).

Member properties. Those with * the sprite has as well, for itself alone.
- actionsEnabled* 1, buttonsEnabled* 1, sound* 1 (stub), imageEnabled* 1, static* 0 (stub), directToStage* 0
- bufferSize 32768 (stub), preLoad 0, always 1 if the file is in the movie, streamMode #frame (#frame #idle #manual) (stub),
  posterFrame 1, the frame which the image shows
- playbackMode* #normal (#normal #fixed #lockStep), fixedRate* 15 (0 to 500), loop* 1, pausedAtStart* 0
- quality* #high (#autoHigh #autoLow #high #low, since D9 also #autoMedium #medium)
- scaleMode* #autoSize (#showAll #noBorder #exactFit #autoSize #noScale), scale* 100.0, viewScale* 100.0, originMode* #center
  (#center #topLeft #point), originH*, originV*, viewH*, viewV* 0.0. Of the sprite only: originPoint, viewPoint, as points
- rotation* 0.0 (-360 to 360), obeyScoreRotation 0 (since D8)
- defaultRect, defaultRectMode #flash (#fixed #flash), centerRegPoint 1, regPoint, broadcastProps 1: a changed member also
  changes its sprites (stub)
- eventPassMode* #passAlways (#passAlways #passButton #passNotButton #passNever), clickMode* #opaque (#boundingBox #opaque
  #object)
- linked, pathName and URL (the file), sourceFileName "" (since D9, the document of the author)
- Read only: bgColor (since D8), bytesStreamed, percentStreamed, streamSize, flashRect, frameCount, frameRate,
  state (0 nothing, 1 to 3 being loaded, 4 loaded, -1 error), flashVersion (since D9, 0, in D12 9)
- commonPlayer #none (since D9): members with the same symbol share one player (stub)
- #flashComponent only: customPath "", read only eventList [:] and paramList [:] (stubs)

Sprite properties only
- frame, playing (read only), mouseOverButton (read only)
- Since D9: autoTab 1, propDirectAccess 0, level (read only, stub: 0), objectList (read only, stub: [:])

Member methods
- clearError(), getError(): 0 or #memory #network #fileNotFound #fileFormat #other
- stream([bytes]): loads more, returns how much. showProps(), dumpProps(): list of the properties in the message window
- getMedia(), setMedia(handle [, size]), freeMedia(handle): the file as a block of memory (stubs)

Sprite methods, also as method(sprite n, ...)
- play([from, to]), stop(), hold(), rewind(), fullPause() (since D8), goToFrame(number or label), callFrame(number or label)
  (since D8.5), which runs the actions of that frame
- findLabel(label), getFrameLabel(number) (both since D8), frameReady(number or label)
- stageToFlash(point), flashToStage(point), hitTest(point): #background #normal #button #editText (stub: #background)
- getVariable(name [, asText = TRUE]), setVariable(name, value) (since D8, always texts), createVariable(name, value)
  (since D9)
- getFlashProperty(target, property), setFlashProperty(target, property, value) (since D8): #posX #posY #scaleX #scaleY
  #currentFrame #totalFrames #alpha #visible #width #height #rotation #target #lastframeLoaded #name #dropTarget #url
  #highQuality #focusRect #spriteSoundBufferTime
- tellTarget(target), endTellTarget() (since D8.5)
- print([target, bounds]), printAsBitmap([target, bounds]) (since D8, stubs)
- Since D9, stubs: newObject(class, ...), setCallback(object, event, #handler, scriptObject), loadLayer(level, url),
  clearLayer(level), settingsPanel([tab])

Events which the movie sends to the scripts of the sprite
- on getURL me, address: for links, also with the window and data of a form
- on name me, ...: for links like "event: name arguments"
- "lingo: statement" as a link runs the statement, as long as the enableFlashLingo is TRUE
- on name me, ...: the callbacks of setCallback() (stub)
*/

namespace Director {

namespace AssetXtra {

AssetXtraCastMember *createFlash(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset) {
	return new FlashCastMember(cast, castId, source, asset);
}

const uint32 kMediaHeaderSize = 12;
const uint32 kMediaVersion = 1;

// The methods of sprites. The first argument is the sprite
struct SpriteCall {
	Common::Array<Datum> args;
	Channel *channel = nullptr;
	FlashCastMember *member = nullptr;

	SpriteCall(int nargs) {
		args = LingoValues::popArgs(nargs);
		if (args[0].type == SPRITEREF)
			channel = g_director->getCurrentMovie()->getScore()->getChannelById(args[0].u.i);
		if (channel)
			member = dynamic_cast<FlashCastMember *>(channel->_sprite->_cast);
	}

	// A number from 1 on or a label, as an index. It is -1 for unknown labels
	int getFrame() const {
		return args[1].type == STRING ? member->findLabel(channel, args[1].asString()) : args[1].asInt() - 1;
	}
};

static FlashCastMember *getFlashMember() {
	return static_cast<FlashCastMember *>(g_lingo->_state->me.u.obj);
}

static void reportMissing(int nargs, const char *method, const char *what) {
	g_lingo->dropStack(nargs);
	warning("STUB: FlashXtra::m_%s(): %s", method, what);
	g_lingo->pushVoid();
}

void m_flashGetError(int nargs) {
	FlashCastMember *member = getFlashMember();
	member->load();
	Datum result(0);
	if (!member->_error.empty()) {
		result = Datum(member->_error);
		result.type = SYMBOL;
	}

	g_lingo->push(result);
}

void m_flashClearError(int nargs) {
	getFlashMember()->_error.clear();
	g_lingo->pushVoid();
}

// Returns how much is new. Everything is read at once
void m_flashStream(int nargs) {
	g_lingo->dropStack(nargs);
	FlashCastMember *member = getFlashMember();
	const bool isNew = !member->isLoaded();
	const uint32 size = member->getMovie()._size;
	g_lingo->push(Datum(isNew ? (int)size : 0));
}

// The original writes to the message window
void m_flashShowProps(int nargs) {
	const Datum sprite = nargs ? g_lingo->pop() : Datum();
	FlashCastMember *member = nullptr;
	if (sprite.type == SPRITEREF)
		member = dynamic_cast<FlashCastMember *>(g_director->getCurrentMovie()->getScore()->getChannelById(sprite.u.i)->_sprite->_cast);
	else
		member = getFlashMember();
	if (member)
		debug("%s", member->formatInfo().c_str());
	g_lingo->pushVoid();
}

void m_flashPlay(int nargs) {
	SpriteCall call(nargs);
	if (call.member)
		call.member->play(call.channel);
	g_lingo->pushVoid();
}

void m_flashStop(int nargs) {
	SpriteCall call(nargs);
	if (call.member)
		call.member->stop(call.channel, true);
	g_lingo->pushVoid();
}

// Sounds which were started by a frame go on
void m_flashHold(int nargs) {
	SpriteCall call(nargs);
	if (call.member)
		call.member->stop(call.channel, false);
	g_lingo->pushVoid();
}

void m_flashFullPause(int nargs) {
	SpriteCall call(nargs);
	if (call.member) {
		call.member->stop(call.channel, true);
		call.member->update(call.channel).isPaused = true;
	}
	g_lingo->pushVoid();
}

void m_flashRewind(int nargs) {
	SpriteCall call(nargs);
	if (call.member)
		call.member->rewind(call.channel);
	g_lingo->pushVoid();
}

void m_flashGoToFrame(int nargs) {
	SpriteCall call(nargs);
	if (call.member && call.getFrame() >= 0)
		call.member->goToFrame(call.channel, call.getFrame());
	g_lingo->pushVoid();
}

void m_flashCallFrame(int nargs) {
	SpriteCall call(nargs);
	if (call.member && call.getFrame() >= 0)
		call.member->callFrame(call.channel, call.getFrame());
	g_lingo->pushVoid();
}

void m_flashFrameReady(int nargs) {
	SpriteCall call(nargs);
	// A number is also ready if there is no such frame
	const bool isReady = call.member && !call.member->getMovie()._frames.empty() && (call.args[1].type != STRING || call.getFrame() >= 0);
	g_lingo->push(Datum(isReady ? 1 : 0));
}

void m_flashFindLabel(int nargs) {
	SpriteCall call(nargs);
	g_lingo->push(Datum(call.member && call.args[1].type == STRING ? call.getFrame() + 1 : 0));
}

void m_flashGetFrameLabel(int nargs) {
	SpriteCall call(nargs);
	const int frame = call.args[1].asInt() - 1;
	const bool isFrame = call.member && frame >= 0 && frame < (int)call.member->getMovie()._frames.size();
	g_lingo->push(Datum(isFrame ? call.member->getMovie()._frames[frame].label : Common::String()));
}

static void convertPoint(int nargs, bool isToStage) {
	SpriteCall call(nargs);
	if (call.args[1].type != POINT)
		g_lingo->lingoError("Point expected");
	else if (call.member) {
		g_lingo->push(call.member->convertPoint(call.channel, call.args[1], isToStage));
		return;
	}

	g_lingo->pushVoid();
}

void m_flashStageToFlash(int nargs) {
	convertPoint(nargs, false);
}

void m_flashFlashToStage(int nargs) {
	convertPoint(nargs, true);
}

void m_flashHitTest(int nargs) {
	SpriteCall call(nargs);
	if (call.args[1].type != POINT) {
		g_lingo->lingoError("Point expected");
		g_lingo->pushVoid();
		return;
	}

	static const char *const names[] = { "background", "normal", "button" };
	const int hit = call.member ? call.member->hitTest(call.channel, call.args[1].asPoint()) : FlashCastMember::kHitNothing;
	Datum result{Common::String(names[hit])};
	result.type = SYMBOL;
	g_lingo->push(result);
}

// Names are paths from the main timeline, such as "clip.score" or "/clip:score"
void m_flashSetVariable(int nargs) {
	SpriteCall call(nargs);
	if (call.args[2].type != STRING)
		g_lingo->lingoError("String expected");
	else if (call.member)
		call.member->setVariable(call.channel, call.args[1].asString(), call.args[2].asString());
	g_lingo->pushVoid();
}

void m_flashGetVariable(int nargs) {
	SpriteCall call(nargs);
	if (call.args.size() > 2 && !call.args[2].asInt())
		warning("STUB: FlashXtra::m_flashGetVariable(): Lingo cannot use the objects of a movie, returning the text of %s", call.args[1].asString().c_str());
	g_lingo->push(Datum(call.member ? call.member->getVariable(call.channel, call.args[1].asString()) : Common::String()));
}

void m_flashCreateVariable(int nargs) {
	SpriteCall call(nargs);
	if (call.member)
		call.member->setVariable(call.channel, call.args[1].asString(), call.args[2].asString());
	g_lingo->pushVoid();
}

// In the order of the ones in scripts, _x and so on
static const char *const flashProperties[] = {
	"posX", "posY", "scaleX", "scaleY", "currentFrame", "totalFrames", "alpha", "visible", "width", "height", "rotation", "target", "lastframeLoaded", "name",
	"dropTarget", "url", "highQuality", "focusRect", "spriteSoundBufferTime"
};

static int findFlashProperty(const Datum &name) {
	for (int i = 0; i < ARRAYSIZE(flashProperties); i++)
		if (name.asString().equalsIgnoreCase(flashProperties[i]))
			return i;
	g_lingo->lingoError("Property not found: %s", name.asString().c_str());
	return -1;
}

void m_flashGetFlashProperty(int nargs) {
	SpriteCall call(nargs);
	const int property = findFlashProperty(call.args[2]);
	g_lingo->push(property >= 0 && call.member ? call.member->getFlashProperty(call.channel, call.args[1].asString(), property) : Datum());
}

void m_flashSetFlashProperty(int nargs) {
	SpriteCall call(nargs);
	const int property = findFlashProperty(call.args[2]);
	if (property >= 0 && call.member)
		call.member->setFlashProperty(call.channel, call.args[1].asString(), property, call.args[3]);
	g_lingo->pushVoid();
}

// Until its end play, stop and frames are about this one, and properties whatever their target is
void m_flashTellTarget(int nargs) {
	SpriteCall call(nargs);
	if (call.member) {
		FlashSpriteState &state = call.member->update(call.channel);
		state.target = state.player.findClip(state.player.getMain(), call.args[1].asString());
		if (!state.target)
			g_lingo->lingoError("tellTarget: There is no %s", call.args[1].asString().c_str());
	}

	g_lingo->pushVoid();
}

void m_flashEndTellTarget(int nargs) {
	SpriteCall call(nargs);
	if (call.member)
		call.member->update(call.channel).target.reset();
	g_lingo->pushVoid();
}

void m_flashPrint(int nargs) {
	reportMissing(nargs, "flashPrint", "There are no pictures to print");
}

void m_flashPrintAsBitmap(int nargs) {
	reportMissing(nargs, "flashPrintAsBitmap", "There are no pictures to print");
}

void m_flashSettingsPanel(int nargs) {
	reportMissing(nargs, "flashSettingsPanel", "There is no player with settings");
}

void m_flashNewObject(int nargs) {
	reportMissing(nargs, "flashNewObject", "Lingo cannot use the objects of a movie");
}

void m_flashSetCallback(int nargs) {
	reportMissing(nargs, "flashSetCallback", "Lingo cannot use the objects of a movie");
}

void m_flashLoadLayer(int nargs) {
	reportMissing(nargs, "flashLoadLayer", "There are no layers without a player");
}

void m_flashClearLayer(int nargs) {
	reportMissing(nargs, "flashClearLayer", "There are no layers without a player");
}

} // End of namespace AssetXtra

using namespace AssetXtra;

void FlashCastMember::load() {
	if (_loaded && !_needsReload)
		return;
	_loaded = true;
	_needsReload = false;
	_movie.reset(new Flash::Movie());
	_error.clear();

	Common::Array<byte> data;
	if (!readMedia(data))
		return;	// It is no error for getError()

	// Embedded movies have their whole size, a version and their own size in front
	if (data.size() > kMediaHeaderSize && data[1] != 'W' && READ_BE_UINT32(&data[4]) == kMediaVersion)
		data = Common::Array<byte>(data.data() + kMediaHeaderSize, data.size() - kMediaHeaderSize);

	// The players of older Directors do not know compressed movies
	if (!_movie->load(data, g_director->getVersion() >= 900)) {
		warning("FlashCastMember::load(): The cast member %d is no Flash movie", _castId);
		const uint32 size = _movie->_size;
		_movie.reset(new Flash::Movie());
		_movie->_size = size;
		_error = "fileFormat";
		return;
	}

	if (!_movie->_missing.empty())
		warning("STUB: FlashCastMember::load(): Tags of the cast member %d which have no effect:%s", _castId, _movie->_missing.c_str());
	if (_props["defaultRectMode"].asString().equalsIgnoreCase("flash"))
		fitToContent();
}

void FlashCastMember::fitToContent() {
	if (!_loaded) {
		load();	// It comes back here
		return;
	}

	if (_movie->_frames.empty())
		return;

	_initialRect = Common::Rect(MIN<int>(_movie->_rect.width() / kTwips, 0x7fff), MIN<int>(_movie->_rect.height() / kTwips, 0x7fff));
	_props["defaultRect"] = Datum(_initialRect);
}

bool FlashCastMember::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("URL") || propName.equalsIgnoreCase("pathName") || AssetXtraCastMember::hasProp(propName);
}

Datum FlashCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("URL") || propName.equalsIgnoreCase("pathName"))
		return getField(kTheFileName);

	static const char *const movieProps[] = { "flashRect", "bgColor", "percentStreamed", "bytesStreamed", "streamSize", "state", "frameRate", "frameCount" };
	bool isOfMovie = false;
	for (uint i = 0; i < ARRAYSIZE(movieProps); i++)
		isOfMovie |= propName.equalsIgnoreCase(movieProps[i]);
	if (!isOfMovie)
		return AssetXtraCastMember::getProp(propName);

	load();
	const bool isComplete = _movie->_size && _error.empty();
	if (propName.equalsIgnoreCase("flashRect"))
		return Datum(Common::Rect(MIN<int>(_movie->_rect.width() / kTwips, 0x7fff), MIN<int>(_movie->_rect.height() / kTwips, 0x7fff)));
	if (propName.equalsIgnoreCase("bgColor"))
		return Datum(new ColorObject(_movie->_backgroundColor >> 16, _movie->_backgroundColor >> 8, _movie->_backgroundColor));
	if (propName.equalsIgnoreCase("percentStreamed"))
		return Datum(isComplete ? 100 : 0);
	if (propName.equalsIgnoreCase("bytesStreamed"))
		return Datum(isComplete ? (int)_movie->_size : 0);
	if (propName.equalsIgnoreCase("streamSize"))
		return Datum((int)_movie->_size);
	if (propName.equalsIgnoreCase("state"))
		return Datum(_error.empty() ? (isComplete ? 4 : 0) : -1);
	if (propName.equalsIgnoreCase("frameRate"))
		return Datum((int)round(_movie->_frameRate));

	return Datum(_movie->_frameCount);
}

void FlashCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("URL") || propName.equalsIgnoreCase("pathName")) {
		if (value.type != STRING)
			g_lingo->lingoError("String expected: %s", propName.c_str());
		else if (!value.u.s->empty())
			setField(kTheFileName, value);

		return;
	}

	AssetXtraCastMember::setProp(propName, value, force);
}

void FlashCastMember::setField(int field, const Datum &value) {
	AssetXtraCastMember::setField(field, value);
	if (field == kTheFileName)
		load();
}

AssetSpriteState *FlashCastMember::createState() {
	return new FlashSpriteState();
}

// Only then there is something new to draw in each step
bool FlashCastMember::isModified() {
	return _movie->_isAnimated || AssetXtraCastMember::isModified();
}

// "C:\a\b.swf" is "file:///C|/a/b.swf"
static Common::String getURL(const Common::String &path) {
	if (path.contains("://"))
		return path;
	Common::String url = "file:///";
	for (uint i = 0; i < path.size(); i++)
		url += path[i] == '\\' ? '/' : path[i] != ':' ? path[i] : i == 1 && path.contains('\\') ? '|' : '/';
	return url;
}

FlashSpriteState &FlashCastMember::update(Channel *channel) {
	load();
	FlashSpriteState &state = static_cast<FlashSpriteState &>(*getState(channel));
	if (state.movie != _movie) {
		state.player.clear();	// First, its sounds belong to the old movie
		state.target.reset();
		state.movie = _movie;
		state.player._sounds.reset(new Flash::SoundPlayer(g_director->getCurrentWindow()));
	}

	Flash::Player &player = state.player;
	player._isMuted = !getChannelProp(channel, "sound").asInt() || state.isWaiting;
	const int count = _movie->_frames.size();
	const uint32 now = g_system->getMillis();
	const Common::String mode = getChannelProp(channel, "playbackMode").asString();
	const int fixedRate = getChannelProp(channel, "fixedRate").asInt();
	const bool isFixed = mode.equalsIgnoreCase("fixed"), isLockStep = mode.equalsIgnoreCase("lockStep"), isLooping = getChannelProp(channel, "loop").asInt() != 0;
	const uint32 delay = MAX<uint32>(isFixed ? 1000 / MAX(fixedRate, 1) : (uint32)(1000 / MAX(_movie->_frameRate, 0.01)), 1);
	player._areActionsEnabled = getChannelProp(channel, "actionsEnabled").asInt() != 0;

	if (count && (!player.hasStarted() || (state.isRewound && state.rewindStep != _step))) {
		if (player.hasStarted()) {
			player.goToFrame(player.getMain(), 0);
		} else {
			state.isWaiting = getChannelProp(channel, "pausedAtStart").asInt() != 0;
			player._isMuted |= state.isWaiting;
			player.getMain()->isPlaying = !state.isWaiting;
			player._url = getURL(getProp("pathName").asString());
			player.start(*_movie);
		}

		state.isRewound = false;
		state.nextTime = now + delay;
		state.step = _step;
		player.runActions();
		player.step(isLooping, false);
	}

	if (count && state.step != _step)
		moveMouse(state, channel);

	// A round is enough to come to the end or to where it was
	for (int i = 0; count && i <= count && !state.isPaused && !(isFixed && fixedRate == 0); i++) {
		if (isLockStep ? state.step == _step : state.nextTime > now)
			break;

		state.step++;
		state.nextTime += delay;
		player.step(isLooping);
	}

	if (state.isPaused || state.nextTime <= now)
		state.nextTime = now + delay;
	state.step = _step;
	if (!state.isPaused)
		player.runTimers();

	return state;
}

// Which Lingo talks to
static const Common::SharedPtr<Flash::Clip> &getTarget(FlashSpriteState &state) {
	return state.target && !state.target->isRemoved ? state.target : state.player.getMain();
}

Common::String FlashCastMember::getVariable(Channel *channel, const Common::String &path) {
	Flash::Player &player = update(channel).player;
	if (!player.hasStarted())
		return "";

	Flash::Script &script = player.getScript();
	Flash::Value value;
	script._isLingo = true;
	script.getVariable(player.getMain(), path, value);
	script._isLingo = false;
	return value.isUndefined() ? "" : script.toString(value);
}

void FlashCastMember::setVariable(Channel *channel, const Common::String &path, const Common::String &value) {
	Flash::Player &player = update(channel).player;
	if (!player.hasStarted())
		return;

	Flash::Script &script = player.getScript();
	script._isLingo = true;
	script.setVariable(player.getMain(), path, Flash::Value(value));
	script._isLingo = false;
	player.runActions();
}

static Common::SharedPtr<Flash::Clip> findTarget(FlashSpriteState &state, const Common::String &path) {
	const Common::SharedPtr<Flash::Clip> clip = state.target ? getTarget(state) : state.player.findClip(state.player.getMain(), path);
	return clip ? clip : state.player.getMain();
}

Datum FlashCastMember::getFlashProperty(Channel *channel, const Common::String &path, int property) {
	FlashSpriteState &state = update(channel);
	const Common::String name = Flash::clipProperties[property];
	Flash::Value value;
	if (!state.player.hasStarted())
		return Datum();

	Flash::Script &script = state.player.getScript();
	Flash::getClipProperty(script, findTarget(state, path), name, value);
	if (name == "_target" || name == "_name" || name == "_droptarget" || name == "_url")
		return Datum(script.toString(value));

	const double number = name == "_focusrect" ? 1 : script.toNumber(value);

	return number == (int)number ? Datum((int)number) : Datum(number);
}

void FlashCastMember::setFlashProperty(Channel *channel, const Common::String &path, int property, const Datum &value) {
	FlashSpriteState &state = update(channel);
	if (state.player.hasStarted())
		Flash::setClipProperty(state.player.getScript(), findTarget(state, path), Flash::clipProperties[property], value.type == STRING ? Flash::Value(value.asString()) : Flash::Value(value.asFloat()));
}

// The movie counts keys as Windows does
static int getWindowsKey(const Common::KeyState &key) {
	static const struct {
		Common::KeyCode code;
		byte number;
	} keys[] = {
		{ Common::KEYCODE_BACKSPACE, 8 }, { Common::KEYCODE_TAB, 9 }, { Common::KEYCODE_RETURN, 13 }, { Common::KEYCODE_KP_ENTER, 13 },
		{ Common::KEYCODE_LSHIFT, 16 }, { Common::KEYCODE_RSHIFT, 16 }, { Common::KEYCODE_LCTRL, 17 }, { Common::KEYCODE_RCTRL, 17 },
		{ Common::KEYCODE_LALT, 18 }, { Common::KEYCODE_RALT, 18 }, { Common::KEYCODE_CAPSLOCK, 20 }, { Common::KEYCODE_ESCAPE, 27 },
		{ Common::KEYCODE_SPACE, 32 }, { Common::KEYCODE_PAGEUP, 33 }, { Common::KEYCODE_PAGEDOWN, 34 }, { Common::KEYCODE_END, 35 },
		{ Common::KEYCODE_HOME, 36 }, { Common::KEYCODE_LEFT, 37 }, { Common::KEYCODE_UP, 38 }, { Common::KEYCODE_RIGHT, 39 },
		{ Common::KEYCODE_DOWN, 40 }, { Common::KEYCODE_INSERT, 45 }, { Common::KEYCODE_DELETE, 46 }, { Common::KEYCODE_SEMICOLON, 186 },
		{ Common::KEYCODE_EQUALS, 187 }, { Common::KEYCODE_COMMA, 188 }, { Common::KEYCODE_MINUS, 189 }, { Common::KEYCODE_PERIOD, 190 },
		{ Common::KEYCODE_SLASH, 191 }
	};

	for (auto &it : keys)
		if (it.code == key.keycode)
			return it.number;
	if (key.keycode >= Common::KEYCODE_a && key.keycode <= Common::KEYCODE_z)
		return key.keycode - Common::KEYCODE_a + 'A';
	if (key.keycode >= Common::KEYCODE_KP0 && key.keycode <= Common::KEYCODE_KP9)
		return key.keycode - Common::KEYCODE_KP0 + 96;
	if (key.keycode >= Common::KEYCODE_F1 && key.keycode <= Common::KEYCODE_F12)
		return key.keycode - Common::KEYCODE_F1 + 112;

	return key.keycode >= Common::KEYCODE_0 && key.keycode <= Common::KEYCODE_9 ? key.keycode : 0;
}

void FlashCastMember::trackKey(Channel *channel, const Common::KeyState &key, bool isDown) {
	FlashSpriteState &state = update(channel);
	const int code = getWindowsKey(key);
	if (code && !state.isPaused && state.player.hasStarted())
		state.player.pressKey(code, key.ascii < 256 ? key.ascii : 0, isDown);
}

// The first frame comes with the next step of the playhead
void FlashCastMember::rewind(Channel *channel) {
	FlashSpriteState &state = update(channel);
	state.isRewound = true;
	state.rewindStep = _step;
}

void FlashCastMember::play(Channel *channel) {
	FlashSpriteState &state = update(channel);
	state.isPaused = false;
	Flash::Clip &main = *getTarget(state);
	if (state.isWaiting) {	// Now the sounds of the first frame begin
		state.isWaiting = false;
		main.isPlaying = true;
		state.player._isMuted = !getChannelProp(channel, "sound").asInt();
		state.player.startSounds(state.player.getMain(), main.frame);
		return;
	}

	if (main.isPlaying)
		return;
	if (!getChannelProp(channel, "loop").asInt() && main.frame >= (int)_movie->_frames.size() - 1)
		goToFrame(channel, 0);
	main.isPlaying = true;
}

void FlashCastMember::stop(Channel *channel, bool isSilent) {
	FlashSpriteState &state = update(channel);
	Flash::Player &player = state.player;
	player.setPlaying(getTarget(state), false);
	if (isSilent)
		player._sounds->stop();
}

void FlashCastMember::goToFrame(Channel *channel, int frame) {
	FlashSpriteState &state = update(channel);
	if (_movie->_frames.empty())
		return;
	Flash::Player &player = state.player;
	const Common::SharedPtr<Flash::Clip> target = getTarget(state);
	const bool wasPlaying = target->isPlaying;

	player.goToFrame(target, frame);
	player.runActions();
	target->isPlaying |= wasPlaying;	// Also if the frame stops it
	state.isRewound = false;
	state.nextTime = g_system->getMillis() + (uint32)(1000 / MAX(_movie->_frameRate, 0.01));
}

int FlashCastMember::findLabel(Channel *channel, const Common::String &label) {
	const Common::SharedPtr<Flash::Clip> &target = getTarget(update(channel));
	return target->frames ? _movie->findLabel(*target->frames, label) : -1;
}

void FlashCastMember::callFrame(Channel *channel, int frame) {
	FlashSpriteState &state = update(channel);
	Flash::Player &player = state.player;
	player.queueActions(getTarget(state), frame);
	player.runActions();
}

Datum FlashCastMember::convertPoint(Channel *channel, const Datum &point, bool isToStage) {
	load();
	const Common::Rect bbox = channel->getBbox();
	return convertShapePoint(getView(channel, bbox.width(), bbox.height()), _movie->_rect, bbox, point, isToStage);
}

Common::SharedPtr<Flash::Clip> FlashCastMember::findButton(FlashSpriteState &state, Channel *channel, const Common::Point &pos, bool *isOnPicture) {
	const Common::Rect bbox = channel->getBbox();
	if (!bbox.contains(pos) || (uint)bbox.width() * bbox.height() > kMaxPixels || !state.player.hasStarted())
		return Common::SharedPtr<Flash::Clip>();

	const ShapeView view = getView(channel, bbox.width(), bbox.height());
	const ShapeTransform transform(view, _movie->_rect, view.points, 1);
	Flash::Raster raster(view.width, view.height, view.points);
	const int x = (pos.x - bbox.left) * view.points, y = (pos.y - bbox.top) * view.points;
	const Common::SharedPtr<Flash::Clip> button = state.player.findButton(raster, transform, x, y);
	if (isOnPicture)
		*isOnPicture = !button && state.player.isHit(raster, transform, x, y);

	return button;
}

FlashCastMember::Hit FlashCastMember::hitTest(Channel *channel, const Common::Point &pos) {
	bool isOnPicture = false;
	if (findButton(update(channel), channel, pos, &isOnPicture))
		return kHitButton;
	return isOnPicture ? kHitPicture : kHitNothing;
}

bool FlashCastMember::getMouseTest(Channel *channel, const Common::Point &pos, bool &isInside) {
	const Common::String mode = getChannelProp(channel, "clickMode").asString();
	const InkType ink = channel->_sprite->_ink;
	const bool isTransparent = ink == kInkTypeBackgndTrans || ink == kInkTypeTransparent || ink == kInkTypeBlend;
	isInside = mode.equalsIgnoreCase("boundingBox") || (mode.equalsIgnoreCase("opaque") && !isTransparent) || hitTest(channel, pos) != kHitNothing;
	return true;
}

void FlashCastMember::pressButton(FlashSpriteState &state, Channel *channel, const Common::Point &pos, bool isDown) {
	state.mousePos = pos;
	if (state.isPaused || !getChannelProp(channel, "buttonsEnabled").asInt())
		return;

	trackMovie(state, channel, pos, isDown);
	state.player.trackMouse(findButton(state, channel, pos), isDown);
	state.wasButton = state.player.hasButton();
	state.wasLeft = !state.wasButton && !isDown;
	state.isButtonHeld = state.wasButton && isDown;
}

// Scripts of the movie know where the mouse is, also outside of the sprite
void FlashCastMember::trackMovie(FlashSpriteState &state, Channel *channel, const Common::Point &pos, bool isDown) {
	const Common::Rect bbox = channel->getBbox();
	if (bbox.isEmpty())
		return;
	const ShapeView view = getView(channel, bbox.width(), bbox.height());
	const Flash::Transform transform = ShapeTransform(view, _movie->_rect, 1, 1);
	state.player.setMouse(transform.getInverse().apply(Common::Point32(pos.x - bbox.left, pos.y - bbox.top)), isDown);
}

// The buttons see where the mouse is once per step of the playhead
void FlashCastMember::moveMouse(FlashSpriteState &state, Channel *channel) {
	const Common::Point pos = g_director->getCurrentWindow()->getMousePos();
	state.isButtonHeld &= g_director->_wm->_mouseDown;

	if (channel->getBbox().contains(pos)) {
		pressButton(state, channel, pos, state.isButtonHeld);
	} else {
		state.mousePos = pos;
		state.isButtonHeld = false;
		trackMovie(state, channel, pos, g_director->_wm->_mouseDown);
		state.player.trackMouse(Common::SharedPtr<Flash::Clip>(), false);
	}
}

// They are events for the sprite, or Lingo
void FlashCastMember::openLinks(FlashSpriteState &state, Channel *channel) {
	Common::StringArray links;
	SWAP(links, state.player._links);	// The scripts can do anything with the sprite
	if (!g_lingo->_coreSettings.getValOrDefault("enableFlashLingo", 1))
		return;

	const Common::Array<Channel *> &channels = g_director->getCurrentMovie()->getScore()->_channels;
	const int spriteId = Common::find(channels.begin(), channels.end(), channel) - channels.begin();
	for (uint i = 0; i + 1 < links.size(); i += 2) {
		Common::String text = links[i];
		if (text.hasPrefixIgnoreCase("lingo:")) {
			text = text.substr(6);
		} else {
			Common::String name = "getURL", args = Common::String::format("\"%s\", \"%s\", \"\"", text.c_str(), links[i + 1].c_str());

			if (text.hasPrefixIgnoreCase("event:")) {
				uint start = 6;
				while (start < text.size() && (text[start] == ' ' || text[start] == ','))
					start++;

				uint end = start;
				while (end < text.size() && text[end] != ' ' && text[end] != ',')
					end++;
				name = text.substr(start, end - start);
				while (end < text.size() && (text[end] == ' ' || text[end] == ','))
					end++;
				args = text.substr(end);
			}

			text = Common::String::format("sendSprite sprite %d, #%s", spriteId, name.c_str());
			if (!args.empty())
				text += ", " + args;
		}

		g_lingo->push(Datum(text));
		g_lingo->executeHandler("do", 1);
	}
}

void FlashCastMember::runEvents() {
	_step++;
	Score *score = g_director->getCurrentMovie()->getScore();
	for (uint i = 1; i < score->_channels.size(); i++) {
		Channel *channel = score->_channels[i];
		if (channel->_sprite->_cast == this)
			openLinks(update(channel), channel);
	}
}

bool FlashCastMember::handleMouse(Channel *channel, const Common::Point &pos, bool isDown) {
	FlashSpriteState &state = update(channel);
	pressButton(state, channel, pos, isDown);
	const bool isButton = state.wasButton && (isDown || !state.wasLeft);
	openLinks(state, channel);
	const Common::String mode = getChannelProp(channel, "eventPassMode").asString();
	if (mode.equalsIgnoreCase("passButton"))
		return isButton;

	return mode.equalsIgnoreCase("passNotButton") ? !isButton : !mode.equalsIgnoreCase("passNever");
}

enum FlashSpriteProp {
	kFlashFrame,
	kFlashPlaying,
	kFlashMouseOverButton,
	kFlashAutoTab,
	kFlashLevel,
	kFlashObjectList,
	kFlashPropDirectAccess
};

static const char *const spriteProps[] = { "frame", "playing", "mouseOverButton", "autoTab", "level", "objectList", "propDirectAccess" };

static int findSpriteProp(const Common::String &propName) {
	for (int i = 0; i < (g_director->getVersion() < 900 ? kFlashAutoTab : ARRAYSIZE(spriteProps)); i++)
		if (propName.equalsIgnoreCase(spriteProps[i]))
			return i;
	return -1;
}

bool FlashCastMember::hasSpriteProp(const Common::String &propName) {
	return findSpriteProp(propName) >= 0 || AssetXtraCastMember::hasSpriteProp(propName);
}

Datum FlashCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	const int prop = findSpriteProp(propName);
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	if (prop < 0 || !channel)
		return AssetXtraCastMember::getSpriteProp(spriteId, propName);

	const FlashSpriteState &state = update(channel);
	switch (prop) {
	case kFlashFrame:
		return Datum(getTarget(update(channel))->frame + 1);

	case kFlashPlaying:
		return Datum(state.player.getMain()->isPlaying && !state.isPaused ? 1 : 0);

	case kFlashMouseOverButton:
		return Datum(findButton(update(channel), channel, state.mousePos) ? 1 : 0);

	case kFlashAutoTab:
		return Datum(state.hasAutoTab ? 1 : 0);

	case kFlashPropDirectAccess:
		return Datum(state.propDirectAccess);

	case kFlashObjectList: {
		warning("STUB: FlashCastMember::getSpriteProp(): Lingo cannot use the objects of a movie");
		Datum list;
		list.type = PARRAY;
		list.u.parr = new PArray;
		return list;
	}

	default: {
		static bool isReported = false;
		if (!isReported)
			warning("STUB: FlashCastMember::getSpriteProp(): %s is always 0, there are no layers", propName.c_str());
		isReported = true;
		return Datum(0);
	}
	}
}

void FlashCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	const int prop = findSpriteProp(propName);
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	if (prop < 0 || !channel)
		AssetXtraCastMember::setSpriteProp(spriteId, propName, value);
	else if (prop == kFlashFrame)
		goToFrame(channel, value.asInt() - 1);
	else if (prop == kFlashAutoTab)
		update(channel).hasAutoTab = value.asInt() != 0;
	else if (prop == kFlashPropDirectAccess)
		update(channel).propDirectAccess = value.asInt();
	else
		g_lingo->lingoError("Property cannot be set: %s", propName.c_str());
}

Graphics::Surface *FlashCastMember::render(Flash::Player &player, const ShapeView &view) {
	Graphics::Surface *picture = new Graphics::Surface();
	picture->create(view.width, view.height, Graphics::PixelFormat::createFormatRGBA32());
	Flash::Raster raster(view.width, view.height, view.points);
	player.draw(raster, ShapeTransform(view, _movie->_rect, view.points, 1), getColors(view));
	// Texts which can be changed have no transparent colors
	raster.draw(*picture, view.isTransparent && !player.hasEditText() ? 0 : _movie->_backgroundColor);
	return picture;
}

Graphics::Surface *FlashCastMember::getImage() {
	load();
	if (_movie->_frames.empty())
		return nullptr;
	Flash::Player player;
	player.start(*_movie);
	player.goToFrame(player.getMain(), _props["posterFrame"].asInt() - 1);
	return render(player, getView(nullptr, _initialRect.width(), _initialRect.height()));
}

Graphics::MacWidget *FlashCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!channel)
		return nullptr;

	FlashSpriteState &state = update(channel);
	if (!canDraw(bbox, channel) || _movie->_frames.empty())
		return nullptr;

	const ShapeView view = getView(channel, bbox.width(), bbox.height());
	Graphics::Surface *picture = render(state.player, view);
	return createShapeWidget(picture, bbox, view.isTransparent);
}

} // End of namespace Director
