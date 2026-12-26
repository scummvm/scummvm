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

#define FORBIDDEN_SYMBOL_EXCEPTION_getenv

#include "common/config-manager.h"
#include "common/file.h"
#include "common/rational.h"
#include "common/memstream.h"
#include "common/punycode.h"
#include "common/substream.h"

#include "audio/audiostream.h"

#include "graphics/cursorman.h"
#include "graphics/macgui/mactext.h"

#ifdef USE_PNG
#include "image/png.h"
#endif

#include "director/director.h"
#include "director/debugger.h"
#include "director/cast.h"
#include "director/frame.h"
#include "director/score.h"
#include "director/movie.h"
#include "director/sound.h"
#include "director/channel.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/lingo/lingo-timeout.h"
#include "director/castmember/castmember.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/filmloop.h"
#include "director/castmember/movie.h"
#include "director/castmember/transition.h"
#include "director/deskacc/deskacc.h"
#include "director/debugger/debugtools.h"

namespace Director {

#include "director/palette-fade.h"

Score::Score(Movie *movie, bool haveInteractivity) {
	_movie = movie;
	_window = movie->getWindow();
	_vm = _movie->getVM();
	_lingo = _vm->getLingo();
	_haveInteractivity = haveInteractivity;

	_soundManager = _window->getSoundManager();

	_puppetTempo = 0;
	_hasPuppetTempo = false;
	_puppetPalette = false;
	_paletteTransitionIndex = 0;
	memset(_paletteSnapshotBuffer, 0, 768);

	_labels = nullptr;

	_currentFrameRate = 20;
	_currentDigitalVideoTimeScale = 60;
	_nextFrame = 0;
	_currentLabel = 0;
	_nextFrameTime = 0;
	_nextFrameDelay = 0;
	_frameTicks = 0;
	_frameTimesStart = 0;
	_lastTimedFrame = 0;
	_waitForChannel = 0;
	_waitForChannelCue = 0;
	_nextCuePoint = 0;
	_waitForVideoChannel = 0;
	_cursorDirty = false;
	_waitForClick = false;
	_waitForClickCursor = false;
	_activeFade = false;
	_exitFrameCalled = false;
	_stopPlayCalled = false;
	_playState = kPlayNotStarted;

	_numChannelsDisplayed = 0;
	_skipTransition = false;
	_skipIdle = false;

	_curFrameNumber = 1;
	_framesStream = nullptr;
	_currentFrame = nullptr;

	_disableGoPlayUpdateStage = false;
}

Score::~Score() {
	for (uint i = 0; i < _channels.size(); i++)
		delete _channels[i];

	if (_labels)
		for (auto &it : *_labels)
			delete it;

	delete _labels;

	for (auto &it : _recordedFrames)
		delete it;

	for (auto &it : _scoreCache)
		delete it;

	if (_framesStream)
		delete _framesStream;

	if (_currentFrame) {
		delete _currentFrame;
	}
}

void Score::setPuppetTempo(int16 puppetTempo) {
	_puppetTempo = puppetTempo;
	_hasPuppetTempo = puppetTempo != 0;

	// Before D7 the frameTempo changes with the next frame, and 0 is no puppet
	if (g_director->getVersion() >= 700) {
		_puppetTempo = MAX<int16>(1, puppetTempo);
		_hasPuppetTempo = true;
		_currentFrameRate = _puppetTempo;
	}
}

// Puts it in place of the tempo of this frame
void Score::applyPuppetTempo() {
	_hasPuppetTempo = false;

	MainChannels &main = _currentFrame->_mainChannels;
	if (_version >= kFileVer600) {
		main.tempo = kTempoRate;
		main.tempoCuePoint = _puppetTempo;
	} else {
		// A code like in the score, e.g. 251 or -5 is a delay of 5 seconds
		main.tempo = (byte)_puppetTempo;
	}
}

void Score::updateStageTempo() {
	if (!_hasPuppetTempo)
		return;

	applyPuppetTempo();
	const int16 rate = _currentFrame->_mainChannels.getFrameRate(_version);
	_currentFrame->_mainChannels.tempo = 0;
	if (rate) {
		_currentFrameRate = rate;
		_frameTicks = 0;
		// Later versions keep the length of the frame
		if (g_director->getVersion() < 400)
			_nextFrameTime = _frameStartTime + getFrameRateDelay();
	}
}

uint32 Score::getFrameRateDelay() const {
	int rate = _currentFrameRate;
	if (_vm->_fpsLimit)
		rate = MIN<int>(_vm->_fpsLimit, rate);
	// VideoWorks, Director 1 and 2 count whole ticks: a tempo of 18 is as fast as 20
	if (_vm->getVersion() < 300) {
		if (_frameTicks)
			return MAX<uint32>(_frameTicks * 1000 / 60, _vm->_fpsLimit ? 1000 / _vm->_fpsLimit : 0);
		if (rate > 0 && rate <= 60)
			return (60 / rate) * 1000 / 60;
	}
	return rate > 0 ? 1000 / rate : 0;
}

CastMemberID Score::getCurrentPalette() {
	return _puppetPalette ? _vm->_lastPuppetPalette : _vm->_lastPalette;
}

bool Score::processFrozenScripts(bool recursion, int count) {
	if (!_haveInteractivity)
		return true;

	// Unfreeze any in-progress scripts and attempt to run them
	// to completion.
	bool limit = count != 0;
	uint32 remainCount = recursion ? _window->frozenLingoRecursionCount() : _window->frozenLingoStateCount();
	while (remainCount && (limit ? count > 0 : true)) {
		_window->thawLingoState();
		LingoState *state = _window->getLingoState();
		Symbol currentScript;
		if (state && !state->callstack.empty())
			currentScript = state->callstack.front()->sp;
		g_lingo->switchStateFromWindow();
		bool completed = g_lingo->execute();
		if (!completed || (recursion ? _window->frozenLingoRecursionCount() : _window->frozenLingoStateCount()) >= remainCount) {
			debugC(3, kDebugLingoExec, "Score::processFrozenScripts(): State froze again mid-thaw, interrupting");
			// Workaround for if a state gets moved to to the play state
			if (currentScript == g_lingo->_currentInputEvent && state == _window->getLingoPlayState()) {
				debugC(3, kDebugEvents, "Score::processFrozenScripts(): Input event got moved to the play state, clearing block");
				g_lingo->_currentInputEvent = Symbol();
			}

			return false;
		} else if (currentScript == g_lingo->_currentInputEvent) {
			// script that just completed was the current input event, clear the flag
			debugC(3, kDebugEvents, "Score::processFrozenScripts(): Input event completed");
			g_lingo->_currentInputEvent = Symbol();
		}
		remainCount = recursion ? _window->frozenLingoRecursionCount() : _window->frozenLingoStateCount();
		count -= 1;
	}
	return true;
}

uint16 Score::getLabel(Common::String &label) {
	if (!_labels) {
		warning("Score::getLabel: No labels set");
		return 0;
	}

	for (auto &i : *_labels) {
		if (i->name.equalsIgnoreCase(label)) {
			return i->number;
		}
	}

	return 0;
}

Common::String *Score::getLabelList() {
	Common::String *res = new Common::String;

	for (auto &i : *_labels) {
		*res += i->name;
		*res += '\r';
	}

	return res;
}

Common::String Score::getFrameLabel(uint id) {
	if (!_labels)
		return Common::String();

	for (auto &i : *_labels) {
		if (i->number == id)
			return i->name;
	}

	return Common::String();
}

void Score::setStartToLabel(Common::String &label) {
	uint16 num = getLabel(label);

	if (num == 0)
		warning("Label %s not found", label.c_str());
	else
		_nextFrame = num;
}

void Score::gotoLoop() {
	// This command has the playback head continuously return to the first marker to the left and then loop back.
	// If no marker are to the left of the playback head, the playback head continues to the right.
	if (_labels == nullptr) {
		_nextFrame = 1;
		return;
	} else {
		_nextFrame = _currentLabel;
	}

	_window->_skipFrameAdvance = true;
}

int Score::getCurrentLabelNumber() {
	if (!_labels)
		return 0;

	int frame = 0;

	for (auto &i : *_labels) {
		if (i->number <= _curFrameNumber)
			frame = i->number;
	}

	return frame;
}

void Score::gotoNext() {
	// we can just try to use the current frame and get the next label
	_nextFrame = getNextLabelNumber(_curFrameNumber);
}

void Score::gotoPrevious() {
	// we actually need the frame of the label prior to the most recent label.
	_nextFrame = getPreviousLabelNumber(getCurrentLabelNumber());
}

int Score::getNextLabelNumber(int referenceFrame) {
	if (_labels == nullptr || _labels->size() == 0)
		return 0;

	for (auto &it : *_labels) {
		if (it->number > referenceFrame) {
			return it->number;
		}
	}
	// if no markers are to the right of the playback head,
	// return the last marker
	return _labels->back()->number;
}

int Score::getPreviousLabelNumber(int referenceFrame) {
	if (_labels == nullptr || _labels->size() == 0)
		return 0;

	// One label
	if (_labels->begin() == _labels->end())
		return (*_labels->begin())->number;

	Common::SortedArray<Label *>::iterator previous = _labels->begin();
	Common::SortedArray<Label *>::iterator i;

	for (i = (previous + 1); i != _labels->end(); ++i, ++previous) {
		if ((*i)->number >= referenceFrame)
			return (*previous)->number;
	}

	return 0;
}

void Score::startPlay() {
	_playState = kPlayStarted;
	_nextFrameTime = 0;
	_nextFrameDelay = 0;

	if (!_currentFrame) {
		warning("Score::startLoop(): Movie has no frames");
		_playState = kPlayStopped;

		return;
	}

	if (_version < kFileVer100 && _window->_startMovieVW.empty() && !_window->isPlayingOverview())
		_window->_startMovieVW = _movie->_movieArchive->getPathName().toString(g_director->_dirSeparator);

	// load first frame (either 1 or _nextFrame)
	updateCurrentFrame();

	// All frames in the same movie have the same number of channels
	if (_playState != kPlayStopped && _channels.size() == 0)
		for (uint i = 0; i < _currentFrame->_sprites.size(); i++)
			_channels.push_back(new Channel(this, _currentFrame->_sprites[i], i));

	// Videos start when the cast member of a channel changes, which is not the
	// case for the ones the channels have been created with
	for (uint i = 0; i < _channels.size() && i < _currentFrame->_sprites.size(); i++) {
		if (_channels[i]->_sprite->_castId == _currentFrame->_sprites[i]->_castId)
			_channels[i]->startVideo(_currentFrame->_sprites[i]);
	}

	updateSprites(kRenderForceUpdate, true);

	_needsStartMovie = _haveInteractivity && _version >= kFileVer300;
}

void Score::step() {
	if (_playState == kPlayPaused)
		return;

	if (_playState == kPlayStopped)
		return;
	bool hasJump = (_nextFrame != 0) || !_window->_nextMovie.movie.empty();

	if (_haveInteractivity && !hasJump) {
		// Not while the delay command is in effect
		if (_version >= kFileVer800 && !_window->_newMovieStarted && !_nextFrameDelay && !_window->frozenLingoStateCount())
			LingoTimeout::checkTimeouts();
		if (!_movie->_inputEventQueue.empty() && !_window->frozenLingoStateCount()) {
			_lingo->processEvents(_movie->_inputEventQueue, true);
		}
		if (_version >= kFileVer300 && !_window->_newMovieStarted && _playState != kPlayStopped && _window->isIdleDue()) {
			// Like input events, idle is only sent when no Lingo is mid-execution.
			// Otherwise a handler frozen by "go" (e.g. one called from idle itself)
			// can be overtaken by a re-entrant idle before it resumes.
			if (!_skipIdle && !_window->frozenLingoStateCount())
				_movie->processEvent(kEventIdle);

			if (_version >= kFileVer600) {
				if (_movie->_currentHoveredSpriteId) {
					_movie->processEvent(kEventMouseWithin, _movie->_currentHoveredSpriteId);
				}

				// From D8 on the frame goes on before the event of its cue point is sent
				if (g_director->getVersion() < 800 || !isWaitedCuePassed())
					_soundManager->processCuePoints();
				else if (g_director->getVersion() < 850)
					_soundManager->updateMostRecentCuePoint(_waitForChannel);
				processVideoCuePoints();
				_soundManager->processPlayLists();
			} else 	if (_version >= kFileVer500) {
				// In D5, these events are only generated if a mouse button is pressed
				bool isButtonDown = !Director::DT::isMouseInputIgnored() && (g_system->getEventManager()->getButtonState() != 0);
				if (_movie->_currentHoveredSpriteId && isButtonDown) {
					_movie->processEvent(kEventMouseWithin, _movie->_currentHoveredSpriteId);
				}
			}
		}
	}

	update();

	if (debugChannelSet(-1, kDebugFewFramesOnly) || debugChannelSet(-1, kDebugScreenshot)) {
		warning("Score::startLoop(): ran frame %0d", _vm->_framesRan);
		_vm->_framesRan++;
	}

	if (debugChannelSet(-1, kDebugFewFramesOnly) && _vm->_framesRan > kFewFamesMaxCounter) {
		warning("Score::startLoop(): exiting due to debug few frames only");
		_playState = kPlayStopped;
		return;
	}

	if (debugChannelSet(-1, kDebugScreenshot))
		screenShot();
}

void Score::stopPlay() {
	if (_stopPlayCalled)
		return;
	_stopPlayCalled = true;

	if (_haveInteractivity) {
		if (_version >= kFileVer800) {
			LingoTimeout::sendEvent("stopMovie");
			LingoTimeout::clearTimeouts();
		}
		if (_version >= kFileVer300)
			_movie->processEvent(kEventStopMovie);

		_lingo->executePerFrameHook(-1, 0);
	}
}

void Score::setDelay(uint32 ticks) {
	// the score will continually loop at the exitFrame handler,
	// even if the handler sets a new delay value only the first one
	// will be acknowledged.
	if (!_nextFrameDelay) {
		_nextFrameDelay = g_system->getMillis() + (ticks * 1000 / 60);
		debugC(5, kDebugEvents, "Score::setDelay(): delaying %d ticks, next frame time at %d", ticks, _nextFrameDelay);
	}
}

void Score::setCurrentFrame(uint16 frameId) {
	_nextFrame = frameId;
}

// Whether the cue point of a sound is reached for which the tempo channel waits
bool Score::isWaitedCuePassed() {
	if (!_waitForChannel || _waitForChannelCue == 0 || _waitForChannelCue == kWaitForEnd)
		return false;

	const uint16 version = g_director->getVersion();
	int cuePoint = _waitForChannelCue;
	if (cuePoint == kWaitForNextCuePoint) {
		// D8.0 waits for the end of the sound instead
		if (version >= 800 && version < 850)
			return false;
		if (!_nextCuePoint)
			_nextCuePoint = version >= 850 ? _soundManager->getMostRecentCuePoint(_waitForChannel) + 1 : _soundManager->getNextCuePoint(_waitForChannel);
		cuePoint = _nextCuePoint;
	} else if (version < 700 && !_soundManager->isScoreSound(_waitForChannel)) {
		// D6 only knows the numbers in sounds of the score
		return true;
	}
	return _soundManager->isPastCuePoint(_waitForChannel, Datum(cuePoint));
}

// The same for a video
bool Score::isWaitedVideoCuePassed() {
	if (_waitForChannelCue == 0 || _waitForChannelCue == kWaitForEnd)
		return false;
	CastMember *cast = _channels[_waitForVideoChannel]->_sprite->_cast;
	if (!cast || cast->_type != kCastDigitalVideo)
		return false;

	DigitalVideoCastMember *video = static_cast<DigitalVideoCastMember *>(cast);
	const int time = video->getMovieCurrentTimeMillis();
	const uint16 version = g_director->getVersion();
	int cuePoint = _waitForChannelCue;
	if (cuePoint == kWaitForNextCuePoint) {
		// D7 and D8.0 wait for the end of the video instead, and from D8.5 on it is always the first one
		if (version >= 700 && version < 850)
			return false;
		if (!_nextCuePoint) {
			_nextCuePoint = 1;
			const Common::Array<CuePoint> &cuePoints = video->getCuePoints();
			while (version < 700 && _nextCuePoint <= (int)cuePoints.size() && cuePoints[_nextCuePoint - 1].time <= time)
				_nextCuePoint++;
		}
		cuePoint = _nextCuePoint;
	}
	return isPastCuePoint(video->getCuePoints(), Datum(cuePoint), 0, time, false);
}

void Score::processVideoCuePoints() {
	for (uint i = 1; i < _channels.size(); i++) {
		CastMember *cast = _channels[i]->_sprite->_cast;
		if (!cast || cast->_type != kCastDigitalVideo)
			continue;
		DigitalVideoCastMember *video = static_cast<DigitalVideoCastMember *>(cast);
		if (video->_channel != _channels[i])
			continue;

		const Common::Array<int> passed = video->processCuePoints();
		if (passed.empty())
			continue;
		// The handlers can remove the video
		const Common::Array<CuePoint> cuePoints = video->getCuePoints();
		for (int number : passed)
			_movie->sendCuePassed(Datum((int)i), number, cuePoints[number - 1].name);
	}
}

bool Score::isWaitingForNextFrame() {
	bool keepWaiting = false;
	debugC(8, kDebugEvents, "Score::isWaitingForNextFrame(): nextFrameTime: %d, time: %d, sound: %d, click: %d, video: %d", _nextFrameTime, g_system->getMillis(false), _waitForChannel, _waitForClick, _waitForVideoChannel);

	bool goingTo = _nextFrame && _nextFrame != _curFrameNumber;

	if (_waitForChannel) {
		if (_waitForChannelCue == kWaitForEnd && g_director->getVersion() >= 850)
			_soundManager->endLoopOf(_waitForChannel);

		if (_soundManager->isChannelActive(_waitForChannel) && !goingTo && !isWaitedCuePassed()) {
			keepWaiting = true;
		} else {
			_waitForChannel = 0;
		}
	} else if (_waitForClick) {
		if (!goingTo) {
			if (g_system->getMillis() >= _nextFrameTime + 1000) {
				_waitForClickCursor = !_waitForClickCursor;
				renderCursor(_movie->getWindow()->getMousePos());
				_nextFrameTime = g_system->getMillis();
			}
			keepWaiting = true;
		}
	} else if (_waitForVideoChannel) {
		Channel *movieChannel = _channels[_waitForVideoChannel];
		if (movieChannel->isActiveVideo() && movieChannel->_movieRate != 0.0 && !goingTo && !isWaitedVideoCuePassed()) {
			keepWaiting = true;
		} else {
			_waitForVideoChannel = 0;
		}
	} else if (g_system->getMillis() < _nextFrameTime) {
		keepWaiting = true;
	}

	if (!keepWaiting) {
		debugC(8, kDebugEvents, "Score::isWaitingForNextFrame(): end of wait cycle");
	}
	return keepWaiting;
}

void Score::updateCurrentFrame() {
	uint32 nextFrameNumberToLoad = _curFrameNumber;

	if (!_window->_playbackPaused) {
		if (_nextFrame) {
			// With the advent of demand loading frames and due to partial updates, we rebuild our channel data
			// when jumping.
			nextFrameNumberToLoad = _nextFrame;
		} else if (!_window->_newMovieStarted)
			nextFrameNumberToLoad = (_curFrameNumber+1);
	}

	// whether this frame is held by an explicit jump (go the frame), which
	// film loops treat differently from a natural single-frame loop
	_frameHeldByJump = (_nextFrame != 0);

	_nextFrame = 0;
	_window->_skipFrameAdvance = false;

	// Only playing on wraps at the end, "go" reaches the empty frames behind it
	const bool isPastEnd = nextFrameNumberToLoad >= getFramesNum();
	if (isPastEnd && !_frameHeldByJump) {
		Window *window = _vm->getCurrentWindow();
		// reached the end of the movie
		if (!window->_movieStack.empty()) {
			MovieReference ref = window->_movieStack.back();
			window->_movieStack.pop_back();
			if (_version < kFileVer100)
				ref.frameI++;
			if (!ref.movie.empty()) {
				_playState = kPlayStopped;
				window->setNextMovie(ref.movie);
				window->_nextMovie.frameI = ref.frameI;
				return;
			}
			if (window->getLingoPlayState()) {
				window->requeueLingoPlayState();
			}
			nextFrameNumberToLoad = ref.frameI;
		} else {
			if (debugChannelSet(-1, kDebugNoLoop) || window->endOverviewMovie(_movie)) {
				_playState = kPlayStopped;
				processFrozenScripts();
				return;
			}

			// The player of VideoWorks goes on in its first movie, behind the frame which started this one
			if (_version < kFileVer100 && !window->_startMovieVW.empty() && window->_startMovieVW != _movie->_movieArchive->getPathName().toString(g_director->_dirSeparator)) {
				_playState = kPlayStopped;
				window->setNextMovie(window->_startMovieVW);
				window->_nextMovie.frameI = 2;
				return;
			}

			nextFrameNumberToLoad = 1;
		}
	}

	if (_labels != nullptr) {
		for (auto &i : *_labels) {
			if (i->number == nextFrameNumberToLoad) {
				_currentLabel = nextFrameNumberToLoad;
			}
		}
	}

	// Playing on applies only the changes in the score, but these start over.
	// Up to D6.5 any "go" does.
	const bool startsOver = nextFrameNumberToLoad <= _curFrameNumber || (_frameHeldByJump && g_director->getVersion() < 700);

	const uint32 prevFrameNumber = _window->_newMovieStarted ? 0 : _curFrameNumber;

	if (_curFrameNumber != nextFrameNumberToLoad) {
		// Load the current sprite information into the _currentFrame data store.
		// This copies in the frame data and updates _curFrameNumber.
		if (isPastEnd && nextFrameNumberToLoad >= getFramesNum())
			loadEmptyFrame(nextFrameNumberToLoad);
		else
			loadFrame(nextFrameNumberToLoad, true);

		for (uint ch = 0; ch < _channels.size(); ch++)
			_channels[ch]->endAutoPuppet(_currentFrame->_sprites[ch], _curFrameNumber, startsOver);

		if (startsOver)
			clearAutoPuppets();

		// Also sprites which are no puppets anymore, or changed without puppetSprite before D6
		if (startsOver && g_director->getVersion() < 700) {
			for (auto &it : _currentFrame->_sprites)
				it->_copyBackMask = static_cast<uint32>(kSCBNoMask);
		}

		// Finally, update the channels and buffer any dirty rectangles.
		// This will ignore any channel data that is overridden with the puppet flag.
		updateSprites(kRenderModeNormal, true);
	} else if (!_window->_playbackPaused) {
		// Loading the same frame; e.g. "go to frame".
		// This is mostly a no-op, however any sprite changes for
		// non-puppet sprites will be reverted.

		// If playback has been paused on a frame, the sprites aren't cleaned.
		clearAutoPuppets();
		updateSprites(kRenderModeNormal, true);

	}

	if (_frameHeldByJump)
		updateJumpTempo(prevFrameNumber);

	if (_resumeRecording) {
		_resumeRecording = false;
		beginRecording();
	}
}

void Score::clearAutoPuppets() {
	for (uint ch = 0; ch < _channels.size(); ch++)
		_channels[ch]->clearAutoPuppet(_currentFrame->_sprites[ch]);
}

// A jump applies the rates of the frames which it reads on its way, but not their delays and waits
void Score::updateJumpTempo(uint32 prevFrameNumber) {
	if (_curFrameNumber > _scoreCache.size() || _movie->_isClip)
		return;

	// From D8 "go to the frame" keeps the frame as it is
	if (_curFrameNumber == prevFrameNumber && g_director->getVersion() >= 800 && _version >= kFileVer600)
		return;

	uint32 start = 0;
	for (uint32 keyFrame : _keyFrames) {
		if (keyFrame < _curFrameNumber)
			start = keyFrame;
	}

	if (start || g_director->getVersion() < 700 || _curFrameNumber <= prevFrameNumber) {
		// Read anew, puppetTempo may have cleared it
		const MainChannels &main = _scoreCache[_curFrameNumber - 1]->_mainChannels;
		_currentFrame->_mainChannels.tempo = main.tempo;
		_currentFrame->_mainChannels.tempoCuePoint = main.tempoCuePoint;
	} else {
		start = prevFrameNumber;
	}

	for (uint32 i = _curFrameNumber - 1; i > start; i--) {
		const int16 frameRate = _scoreCache[i - 1]->_mainChannels.getFrameRate(_version);
		if (frameRate) {
			_currentFrameRate = frameRate;
			_frameTicks = 0;
			break;
		}
	}
}

void Score::updateNextFrameTime() {
	MainChannels &main = _currentFrame->_mainChannels;

	// puppetTempo wins over the tempo channel for one frame. Its value stays until
	// the score changes the tempo, so the one it replaced must not come back.
	const bool isPuppet = _hasPuppetTempo && !_window->_playbackPaused;
	if (isPuppet)
		applyPuppetTempo();

	// Clips of an overview keep the tempo of their file
	const byte tempo = _movie->_isClip ? 0 : main.tempo;
	const int16 tempoCuePoint = main.tempoCuePoint;
	const int16 frameRate = _movie->_isClip ? 0 : main.getFrameRate(_version);
	if (isPuppet)
		main.tempo = 0;

	_frameStartTime = g_system->getMillis();

	if (frameRate) {
		_currentFrameRate = frameRate;
		_frameTicks = 0;
	}

	if (!tempo || frameRate) {
		_nextFrameTime = _frameStartTime + getFrameRateDelay();
		debugC(5, kDebugEvents, "Score::updateNextFrameTime(): setting _nextFrameTime to %d based on a framerate of %d", _nextFrameTime, _currentFrameRate);
	} else {
		if (_version < kFileVer600) {
			const bool waitForClickOnly = _version < kFileVer300;
			int maxDelay = 60;
			if (_version < kFileVer300) {
				maxDelay = 120;
			} else if (_version < kFileVer400) {
				// Director 3 has a slider that goes up to 120, but any value
				// beyond 95 gets converted into a video wait instruction.
				maxDelay = 95;
			}
			if (tempo >= 256 - maxDelay) {
				// Delay
				_nextFrameTime = g_system->getMillis() + (256 - tempo) * 1000;
				// After a jump, the length of a frame comes on top
				if (_frameHeldByJump && g_director->getVersion() < 400)
					_nextFrameTime += getFrameRateDelay();
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): setting _nextFrameTime to %d based on a delay of %d", _nextFrameTime, 256 - tempo);
			} else {
				if (tempo == 128) {
					_waitForClick = true;
					_waitForClickCursor = false;
					renderCursor(_movie->getWindow()->getMousePos());
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for mouse click before next frame");
				} else if (!waitForClickOnly && tempo == 135) {
					// Wait for sound channel 1
					_waitForChannel = 1;
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 1 before next frame");
				} else if (!waitForClickOnly && tempo == 134) {
					// Wait for sound channel 2
					_waitForChannel = 2;
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 2 before next frame");
				} else if (!waitForClickOnly && tempo >= 136 && tempo <= 135 + _numChannelsDisplayed) {
					// Wait for a digital video in a channel to finish playing
					_waitForVideoChannel = tempo - 135;
					debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for video in channel %d before next frame", _waitForVideoChannel);
				} else {
					warning("Score::updateNextFrameTime(): Unhandled tempo instruction: %d", tempo);
				}
				_nextFrameTime = g_system->getMillis();
			}
		} else { // D6+
			if (tempo == 255) {
				// Wait for sound channel 1
				_waitForChannel = 1;
				_waitForChannelCue = tempoCuePoint;
				_nextCuePoint = 0;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 1, cue point %d before next frame", _waitForChannelCue);
				_nextFrameTime = g_system->getMillis();
			} else if (tempo == 254) {
				// Wait for sound channel 2
				_waitForChannel = 2;
				_waitForChannelCue = tempoCuePoint;
				_nextCuePoint = 0;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for sound channel 2, cue point %d before next frame", _waitForChannelCue);
				_nextFrameTime = g_system->getMillis();
			} else if (tempo == 248) {
				_waitForClick = true;
				_waitForClickCursor = false;
				renderCursor(_movie->getWindow()->getMousePos());
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for mouse click before next frame");
				_nextFrameTime = g_system->getMillis();
			} else if (tempo == 247) {
				// Delay
				_nextFrameTime = g_system->getMillis() + tempoCuePoint * 1000;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): setting _nextFrameTime to %d based on a delay of %d", _nextFrameTime, tempoCuePoint);
			} else {
				// Wait for a digital video in a channel to finish playing
				_waitForVideoChannel = tempo;
				_waitForChannelCue = tempoCuePoint;
				_nextCuePoint = 0;
				debugC(5, kDebugEvents, "Score::updateNextFrameTime(): waiting for video in channel %d before next frame", _waitForVideoChannel);
				_nextFrameTime = g_system->getMillis();
			}
		}
	}

	// The recorded times replace the tempo. They go on from the frame after a jump or a wait.
	if (_curFrameNumber + 1 < _frameTimes.size() && !_waitForClick && !_waitForChannel && !_waitForVideoChannel) {
		if (_curFrameNumber != _lastTimedFrame + 1)
			_frameTimesStart = g_system->getMillis() - _frameTimes[_curFrameNumber] * 1000 / 30;
		_nextFrameTime = _frameTimesStart + _frameTimes[_curFrameNumber + 1] * 1000 / 30;
		_lastTimedFrame = _curFrameNumber;
	} else {
		_lastTimedFrame = 0;
	}

	if (debugChannelSet(-1, kDebugSlow))
		_nextFrameTime += 1000;
}

void Score::update() {
	if (_activeFade) {
		_activeFade = _soundManager->fadeChannels();
	}

	// Process timeout events independently of the frame delay
	if (_haveInteractivity && !_window->_playbackPaused) {
		if (_vm->getMacTicks() - _movie->_lastTimeOut >= _movie->_timeOutLength) {
			_movie->processEvent(kEventTimeout);
			_movie->_lastTimeOut = _vm->getMacTicks();
		}
	}

	// Don't process frozen script if we use jump instructions
	// like "go to frame", or open a new movie.
	bool hasJump = (_nextFrame != 0) || !_window->_nextMovie.movie.empty();
	if ((g_director->getVersion() < 400) && hasJump)
		_skipIdle = true;

	if (!debugChannelSet(-1, kDebugFast)) {
		// end update cycle if we're still waiting for the next frame
		if (isWaitingForNextFrame()) {
			if (_movie->_videoPlayback) {
				updateWidgets(true);
				_window->render();
			}

			if (!hasJump) {
				processFrozenScripts();
			}
			return;
		}
	}

	// The scripts of the frame can place the sprite elsewhere afterwards
	_movie->dragHeldSprite();

	// For previous frame
	if (!_window->_newMovieStarted && !_window->_playbackPaused) {
		// When Lingo::func_goto* is called, _nextFrame is set
		// and _skipFrameAdvance is set to true.
		// exitFrame is not called in this case.
		if (_haveInteractivity && !_window->_skipFrameAdvance && !_exitFrameCalled) {
			// Exit the current frame. This can include scopeless ScoreScripts.
			if (_version >= kFileVer800)
				LingoTimeout::sendEvent("exitFrame");
			if (_version >= kFileVer600)
				_movie->broadcastEvent(kEventExitFrame);
			else
				_movie->processEvent(kEventExitFrame);
			// VideoWorks also waits in a frame with a button to go on
			if (_version < kFileVer100 && !_window->_skipFrameAdvance && hasContinueButtonVW())
				_window->_playbackPaused = true;
			_exitFrameCalled = true;
			_skipIdle = false;
		}
	}

	// Again and again, so it can not be moved in such a frame
	if (_version < kFileVer100 && _exitFrameCalled)
		showWindowVW();

	// Check for delay. In VideoWorks a jump ends it
	if (g_system->getMillis() < _nextFrameDelay && !(hasJump && _version < kFileVer100)) {
		if (_movie->_videoPlayback) {
			updateWidgets(true);
			_window->render();
		}

		if (!hasJump || _nextFrame == _curFrameNumber) {
			processFrozenScripts();
		}

		return;
	}
	_nextFrameDelay = 0;

	// the exitFrame event handler may have stopped this movie
	if (_playState == kPlayStopped) {
		return;
	}

	// Kill behaviors if they are going to expire next frame.
	// A movie which has just started stays in its first frame.
	if (!_window->_playbackPaused && (_nextFrame || !_window->_newMovieStarted))
		killScriptInstances(_nextFrame ? _nextFrame : _curFrameNumber + 1);

	CastMemberID oldSound1 = _currentFrame->_mainChannels.sound1;
	CastMemberID oldSound2 = _currentFrame->_mainChannels.sound2;

	// change current frame and load frame data, if required
	updateCurrentFrame();

	// set the delay time/condition until the next frame
	updateNextFrameTime();

	debugC(1, kDebugEvents, "##############################");
	debugC(1, kDebugEvents, "###### Current frame: %d, time: %d", _curFrameNumber, g_system->getMillis(false));
	debugC(1, kDebugEvents, "##############################");
	g_debugger->frameHook();

	uint32 count = 0;

	if (_haveInteractivity) {
		// movie could have been stopped by a window switch or a debug flag
		if (_playState == kPlayStopped) {
			processFrozenScripts();
			return;
		}

		count = _window->frozenLingoStateCount();

		// Director 4 and below will allow infinite recursion via the perFrameHook.
		if (_version < kFileVer500) {
			// new frame, first call the perFrameHook (if one exists)
			if (!_window->_newMovieStarted && !_window->_playbackPaused) {
				// Call the perFrameHook as soon as a frame switch is done.
				// If there is a transition, the perFrameHook is called
				// after each transition subframe instead of here.
				if (_currentFrame->_mainChannels.transType == 0 && _currentFrame->_mainChannels.trans.isNull()) {
					_lingo->executePerFrameHook(_curFrameNumber, 0);
				}
			}
			if (_window->frozenLingoStateCount() > count)
				return;
		}

		// Check to see if we've hit the recursion limit
		if (_version >= kFileVer400 && _window->frozenLingoRecursionCount() >= 2) {
			debugC(1, kDebugEvents, "Score::update(): hitting D4 recursion depth limit, defrosting");
			processFrozenScripts(true);
			return;
		} else if (_window->frozenLingoStateCount() >= 64) {
			warning("Score::update(): Stopping runaway script recursion. By this point D3 will have run out of stack space");
			processFrozenScripts();
			return;
		}

		if (_version >= kFileVer800 && !_window->_playbackPaused)
			LingoTimeout::sendEvent("prepareFrame");

		// Director 5 and above actually check for recursion for the perFrameHook.
		if (_version >= kFileVer500) {
			// new frame, first call the perFrameHook (if one exists)
			if (!_window->_newMovieStarted && !_window->_playbackPaused) {
				// Call the perFrameHook as soon as a frame switch is done.
				// If there is a transition, the perFrameHook is called
				// after each transition subframe instead of here.
				//
				// This also sends stepFrame message to actorList
				if (_currentFrame->_mainChannels.transType == 0 && _currentFrame->_mainChannels.trans.isNull()) {
					_lingo->executePerFrameHook(_curFrameNumber, 0);
				}
			}
			if (_window->frozenLingoStateCount() > count)
				return;
		}

		if (_version >= kFileVer600) {
			bool prevDis = _disableGoPlayUpdateStage;
			_disableGoPlayUpdateStage = true;

			_updatesSprites++;
			_movie->broadcastEvent(kEventPrepareFrame);
			_updatesSprites--;

			if (!_window->_playbackPaused)
				runMemberEvents();

			_disableGoPlayUpdateStage = prevDis;
		}
	}

	bool sound1Changed = true;
	bool sound2Changed = true;

	if (_version >= kFileVer500 && !_firstRun) {
		// We check if the sound channels have changed, and only restart
		// the sound if they have. Even if the sound was stopped
		//
		// We need to check _firstRun, because we come here with the
		// first frame already loaded.
		sound1Changed = oldSound1 != _currentFrame->_mainChannels.sound1;
		sound2Changed = oldSound2 != _currentFrame->_mainChannels.sound2;
	}

	_firstRun = false;

	// Force cursor update if a new movie's started.
	if (_window->_newMovieStarted)
		renderCursor(_movie->getWindow()->getMousePos(), true);

	_window->_newMovieStarted = false;

	if (!_haveInteractivity)
		return;

	// Window is drawn between the prepareFrame and enterFrame events (Lingo in a Nutshell, p.100)
	renderFrame(_curFrameNumber, kRenderModeNormal, sound1Changed, sound2Changed);
	g_lingo->_needsWindowDraw = true;

	// The first frame is on the Stage already when startMovie runs
	if (_needsStartMovie) {
		_needsStartMovie = false;
		count = _window->frozenLingoStateCount();
		if (_version >= kFileVer800)
			LingoTimeout::sendEvent("startMovie");
		_movie->processEvent(kEventStartMovie);
		if (_window->frozenLingoStateCount() > count || _playState == kPlayStopped)
			return;
	}

	runDeskAccessory();

	// then call the stepMovie hook (if one exists)
	// D4 and above only call it if _allowOutdatedLingo is enabled.
	count = _window->frozenLingoStateCount();
	if (!_window->_playbackPaused && (_version < kFileVer400 || _movie->_allowOutdatedLingo)) {
		_movie->processEvent(kEventStepMovie);
	}
	// If this stepMovie call is frozen, drop the next enterFrame event
	if (_window->frozenLingoStateCount() > count)
		return;

	// If we've hit the recursion limit, don't enterFrame
	if (_version >= kFileVer400 && _window->frozenLingoRecursionCount() >= 2) {
		debugC(1, kDebugEvents, "Score::update: exiting early due to recursion depth limit");
		return;
	}

	// then call the enterFrame hook (if one exists)
	count = _window->frozenLingoStateCount();
	if (!_window->_playbackPaused) {
		_exitFrameCalled = false;
		if (_version >= kFileVer600) {
			_movie->broadcastEvent(kEventEnterFrame);
		} else if (_version >= kFileVer400) {
			_movie->processEvent(kEventEnterFrame);
		}
	}
	if (_window->frozenLingoStateCount() > count)
		return;

	// Attempt to thaw and continue any frozen execution after startMovie and enterFrame.
	// If they don't complete (i.e. another freezing event like a "go to frame"),
	// force another cycle of Score::update().
	if (!_nextFrame && _window->_nextMovie.movie.empty() && !processFrozenScripts())
		return;

	if (!_window->_playbackPaused) {
		if (_movie->_timeOutPlay)
			_movie->_lastTimeOut = _vm->getMacTicks();
	}

	// TODO Director 6 - another order
}

void Score::renderFrame(uint16 frameId, RenderMode mode, bool sound1Changed, bool sound2Changed) {
	// An embedded movie only refreshes its own channels for the host to
	// composite via getSubChannels(); it must never touch the shared window.
	if (_movie->_isEmbedded) {
		updateSprites(mode);
		return;
	}

	uint32 start = g_system->getMillis(false);
	// Force cursor update if a new movie's started.
	if (_window->_newMovieStarted)
		renderCursor(_movie->getWindow()->getMousePos(), true);

	// If we have transitions, sounds start in parallel
	playSoundChannel(false, sound1Changed, sound2Changed);

	const bool hasFade = _fadeVW.steps > 0;
	if (hasFade)
		playFadeVW(true);

	if (_skipTransition) {
		incrementFilmLoops();
		_window->render();
		_skipTransition = false;
	} else if (_window->_playbackPaused) {
		updateSprites(mode);
		incrementFilmLoops();
		_window->render();
	} else if (!renderTransition(frameId, mode)) {
		bool skip = renderPrePaletteCycle(mode);
		setLastPalette();
		updateSprites(mode);
		incrementFilmLoops();
		_window->render();
		if (!skip)
			renderPaletteCycle(mode);
	}

	if (hasFade)
		playFadeVW(false);

	playQueuedSound(); // this is currently only used in FPlayXObj

	// The sprites may have moved below the mouse
	renderCursor(_movie->getWindow()->getMousePos(), _cursorDirty);
	_cursorDirty = false;
	uint32 end = g_system->getMillis(false);
	debugC(5, kDebugEvents, "Score::renderFrame() finished in %d millis", end - start);
}

bool Score::renderTransition(uint16 frameId, RenderMode mode) {
	Frame *currentFrame = _currentFrame;
	TransParams *tp = _window->_puppetTransition;

	if (!_window->_dissolvesVW.empty()) {
		setLastPalette();
		return _window->playDissolvesVW(mode);
	}

	if (tp) {
		setLastPalette();
		_window->playTransition(frameId, mode, tp->duration, tp->area, tp->chunkSize, tp->type, currentFrame->_mainChannels.scoreCachedPaletteId, tp->stepTicks, tp->blinds);
		delete _window->_puppetTransition;
		_window->_puppetTransition = nullptr;
		return true;
	} else if (currentFrame->_mainChannels.transType) {
		setLastPalette();
		// VideoWorks has the ticks from one step to the next in place of the quarter seconds of the whole transition
		const int stepTicks = _movie->getCast()->_version < kFileVer100 ? (int)currentFrame->_mainChannels.transDuration / 250 : -1;
		_window->playTransition(frameId, mode, currentFrame->_mainChannels.transDuration, currentFrame->_mainChannels.transArea, currentFrame->_mainChannels.transChunkSize, currentFrame->_mainChannels.transType, currentFrame->_mainChannels.scoreCachedPaletteId, stepTicks);
		return true;
	} else if (!currentFrame->_mainChannels.trans.isNull()) {
		CastMember *member = _movie->getCastMember(currentFrame->_mainChannels.trans);
		if (member && member->_type == kCastTransition) {
			TransitionCastMember *trans = static_cast<TransitionCastMember *>(member);
			setLastPalette();
			_window->playTransition(frameId, mode, trans->_durationMillis, trans->_area, trans->_chunkSize, trans->_transType, currentFrame->_mainChannels.scoreCachedPaletteId);
			return true;
		}
	}
	return false;
}

// The events which Asset Xtras have for Lingo
void Score::runMemberEvents() {
	Common::Array<CastMemberID> members;	// The handlers may change the sprites
	for (auto &it : _channels)
		if (it->_sprite->_cast && Common::find(members.begin(), members.end(), it->_sprite->_castId) == members.end())
			members.push_back(it->_sprite->_castId);

	for (auto &it : members)
		if (CastMember *member = _movie->getCastMember(it))
			member->runEvents();
}

// increment filmloops or movie cast members
void Score::incrementFilmLoops() {
	// Film loops do not advance while the movie is paused
	if (_window->_playbackPaused)
		return;

	// In D4, film loops freeze while an explicit jump holds the playhead on
	// one frame (a natural single-frame loop still advances them); D5+ always
	// animate. Movie cast members are independent and always keep running.
	bool filmLoopsFrozen = (_vm->getVersion() < 500 && _curFrameNumber == _filmLoopsLastFrame && _frameHeldByJump);
	if (!filmLoopsFrozen)
		_filmLoopsLastFrame = _curFrameNumber;

	for (auto &it : _channels) {
		if (!it->_sprite->_cast)
			continue;
		CastType type = it->_sprite->_cast->_type;

		if (type == kCastMovie) {
			// A movie cast member steps its own embedded score like a normal
			// movie, not the film loop flipbook.
			((MovieCastMember *)it->_sprite->_cast)->update();
		} else if (type == kCastFilmLoop && !filmLoopsFrozen) {
			FilmLoopCastMember *fl = ((FilmLoopCastMember *)it->_sprite->_cast);
			if (fl->_score && !fl->_score->_scoreCache.empty()) {
				if (fl->_looping) {
					it->_filmLoopFrame += 1;
					it->_filmLoopFrame %= fl->_score->_scoreCache.size();
				} else if (it->_filmLoopFrame < (fl->_score->_scoreCache.size() - 1)) {
					it->_filmLoopFrame += 1;
				}
			} else if (!fl->_score) {	// New ones are empty
				warning("Score::incrementFilmLoops(): invalid film loop in castId %s", it->_sprite->_castId.asString().c_str());
			}
		}
	}
}

// Several sprites may show the same member, but the first one which is updated
// resets the flag of the member. So it has to be set again for the others.
class ModifiedMembers {
public:
	ModifiedMembers(const Common::Array<Channel *> &channels) : _channels(channels), _members(channels.size()) {
		for (uint i = 0; i < channels.size(); i++) {
			CastMember *member = channels[i]->_sprite->_cast;
			_members[i] = member && member->isModified() ? member : nullptr;
		}
	}

	bool begin(uint i) {
		if (!isShown(i) || _members[i]->isModified())
			return false;
		_members[i]->setModified(true);
		return true;
	}

	void end(uint i) {
		if (isShown(i))
			_members[i]->setModified(false);
	}

private:
	bool isShown(uint i) const { return _members[i] && _channels[i]->_sprite->_cast == _members[i]; }

	const Common::Array<Channel *> &_channels;
	Common::Array<CastMember *> _members;
};

void Score::updateSprites(RenderMode mode, bool withClean) {
	if (_window->_newMovieStarted)
		mode = kRenderForceUpdate;

	debugC(5, kDebugImages, "Score::updateSprites(): starting render cycle, mode %d", mode);

	_movie->_videoPlayback = false;

	_movie->_currentKeyDownCastID = CastMemberID();
	_movie->_currentKeyDownSpriteScriptID = CastMemberID();

	Graphics::MacWidget *focus = _vm->_wm->getActiveWidget();
	const bool wasEdited = focus && focus->isEditable();
	const uint16 editedId = wasEdited ? getSpriteIDOfActiveWidget() : 0;
	const CastMemberID editedMember = editedId ? _channels[editedId]->_sprite->_castId : CastMemberID();

	if (_version < kFileVer100)
		updateButtonsVW();

	ModifiedMembers modified(_channels);
	for (uint16 i = 0; i < _channels.size(); i++) {
		Channel *channel = _channels[i];
		const bool isShared = modified.begin(i);
		Sprite *currentSprite = channel->_sprite;
		Sprite *nextSprite = _currentFrame->_sprites[i];

		// widget content has changed and needs a redraw.
		// this doesn't include changes in dimension or position!
		bool widgetRedrawn = channel->updateWidget();

		if (channel->isActiveVideo()) {
			channel->updateVideoTime();
			_movie->_videoPlayback = true;
		}

		// Not every version redraws the sprite then, but nothing may draw the member again
		if (currentSprite && currentSprite->_cast && currentSprite->_cast->_erase) {
			currentSprite->_cast->_erase = false;
			_movie->eraseCastMember(currentSprite->_castId);

			currentSprite->setCast(currentSprite->_castId);
			nextSprite->setCast(nextSprite->_castId);
			channel->replaceWidget(CastMemberID(), true);
		}

		const bool isChanged = channel->isDirty(nextSprite) || widgetRedrawn || _window->_newMovieStarted;
		if (isChanged || mode == kRenderForceUpdate) {
			// Only clean out the channel if we're moving to a different frame
			if (withClean)
				channel->setClean(nextSprite);
			bool invalidCastMember = currentSprite ? (currentSprite->_spriteType == kCastMemberSprite && currentSprite->_cast == nullptr) : false;
			// Check again to see if a video has just been started by setClean.
			if (channel->isActiveVideo())
				_movie->_videoPlayback = true;

			// flag channel for drawing
			channel->setNeedsDraw(isChanged);

			if (currentSprite) {
				Common::Rect bbox = channel->getBbox();
				debugC(5, kDebugImages,
					"Score::updateSprites(): CH: %-3d castId: %s invalid: %d [ink: %d, puppet: %d, moveable: %d, trails: %d, visible: %d] [bbox: %d,%d,%d,%d] [type: %d fg: %d bg: %d] [script: %s]",
					i, currentSprite->_castId.asString().c_str(), invalidCastMember,
					currentSprite->_ink, currentSprite->_puppet, currentSprite->_moveable,
					currentSprite->_trails, channel->_visible,
					PRINT_RECT(bbox), currentSprite->_spriteType, currentSprite->_foreColor, currentSprite->_backColor,
					currentSprite->_scriptId.asString().c_str());
			} else {
				debugC(5, kDebugImages, "Score::updateSprites(): CH: %-3d: No sprite", i);
			}
		} else {
			channel->setClean(nextSprite, true);
		}
		if (isShared)
			modified.end(i);
		if (withClean && _version < kFileVer700)	// Later versions do it after the frame script
			channel->updateDrawnBbox();

		// update editable text channel after we render the sprites. because for the current frame, we may get those sprites only when we finished rendering
		// (because we are creating widgets and setting active state when we rendering sprites)
		if (channel->isActiveText())
			_movie->_currentEditableTextChannel = i;
	}

	// Before D5, another member in the same sprite is not the field which was edited
	if (editedId && g_director->getVersion() < 500 && editedId < _channels.size() && !_channels[editedId]->_sprite->_puppet &&
			_channels[editedId]->_sprite->_castId != editedMember)
		_vm->_wm->setActiveWidget(nullptr);

	// The field which was edited is gone, go on with the first one of this frame
	for (uint i = 0; wasEdited && !_vm->_wm->getActiveWidget() && i < _channels.size(); i++) {
		Channel *channel = _channels[i];
		if (channel->_widget && channel->_sprite->_cast && channel->_sprite->_cast->_type == kCastText && channel->_sprite->getEditable()) {
			_vm->_wm->setActiveWidget(channel->_widget);
			_movie->_currentEditableTextChannel = i;
		}
	}

	createScriptInstances(_curFrameNumber, withClean);

	// We've updated the channels from the frame, reset the copyback mask so that e.g.
	// disabling the puppet flag copies all the data as expected.
	for (auto &it : _currentFrame->_sprites) {
		it->_copyBackMask = static_cast<uint32>(kSCBNoMask);
	}
}

bool Score::renderPrePaletteCycle(RenderMode mode) {
	if (_puppetPalette)
		return false;

	// Skip this if we don't have a palette instruction
	CastMemberID currentPalette = _currentFrame->_mainChannels.palette.paletteId;
	if (currentPalette.isNull())
		return false;

	if (!_currentFrame->_mainChannels.palette.colorCycling &&
		!_currentFrame->_mainChannels.palette.overTime) {

		int frameRate = CLIP<int>(_currentFrame->_mainChannels.palette.speed, 1, 30);

		if (debugChannelSet(-1, kDebugFast))
			frameRate = 30;

		if (_vm->_fpsLimit)
			frameRate = MIN((int)_vm->_fpsLimit, frameRate);

		int frameDelay = 1000 / 60;
		int fadeFrames = kFadeColorFrames[frameRate - 1];
		if (_version >= kFileVer500)
			fadeFrames = kFadeColorFramesD5[frameRate - 1];
		byte calcPal[768];

		// Copy the current palette into the snapshot buffer
		memset(_paletteSnapshotBuffer, 0, 768);
		memcpy(_paletteSnapshotBuffer, _vm->getPalette(), _vm->getPaletteColorCount() * 3);
		PaletteV4 *destPal = _vm->getPalette(currentPalette);
		if (!destPal) {
			warning("Unable to fetch palette %s", currentPalette.asString().c_str());
			return false;
		}

		if (_currentFrame->_mainChannels.palette.normal) {
			// If the target palette ID is the same as the previous palette ID,
			// a normal fade is a no-op.
			if (_currentFrame->_mainChannels.palette.paletteId == _vm->_lastPalette) {
				return false;
			}

			// For fade palette transitions, the whole fade happens with
			// the previous frame's layout.
			debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): fading palette to %s over %d frames", currentPalette.asString().c_str(), fadeFrames);
			for (int i = 0; i < fadeFrames; i++) {
				uint32 startTime = g_system->getMillis();
				lerpPalette(
					calcPal,
					_paletteSnapshotBuffer, 256,
					destPal->palette, destPal->length,
					i + 1,
					fadeFrames
				);
				_vm->setPalette(calcPal, 256);
				_vm->draw();
				if (_activeFade) {
					_activeFade = _soundManager->fadeChannels();
				}
				// On click, stop loop and reset palette
				if (_vm->processSysEvents(true)) {
					debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
					_vm->setPalette(currentPalette);
					return true;
				}
				uint32 endTime = g_system->getMillis();
				int diff = (int)frameDelay - (int)(endTime - startTime);
				_vm->delayMillis(MAX(0, diff));
			}

		} else {
			// For fade to black and fade to white palette transitions,
			// the first half happens with the previous frame's layout.

			const byte *fadePal = nullptr;
			if (_currentFrame->_mainChannels.palette.fadeToBlack) {
				// Fade everything except color index 0 to black
				debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): fading palette to black over %d frames", fadeFrames);
				fadePal = kBlackPalette;
			} else if (_currentFrame->_mainChannels.palette.fadeToWhite) {
				// Fade everything except color index 255 to white
				debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): fading palette to white over %d frames", fadeFrames);
				fadePal = kWhitePalette;
			} else {
				// Shouldn't reach here
				return false;
			}

			for (int i = 0; i < fadeFrames; i++) {
				uint32 startTime = g_system->getMillis();
				lerpPalette(
					calcPal,
					_paletteSnapshotBuffer, 256,
					fadePal, 256,
					i + 1,
					fadeFrames
				);
				_vm->setPalette(calcPal, 256);
				_vm->draw();
				if (_activeFade) {
					_activeFade = _soundManager->fadeChannels();
				}
				// On click, stop loop and reset palette
				if (_vm->processSysEvents(true)) {
					debugC(2, kDebugImages, "Score::renderPrePaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
					_vm->setPalette(currentPalette);
					return true;
				}
				uint32 endTime = g_system->getMillis();
				int diff = (int)frameDelay - (int)(endTime - startTime);
				_vm->delayMillis(MAX(0, diff));
			}
		}
	}
	return false;
}

void Score::setLastPalette() {
	if (_puppetPalette)
		return;

	bool isCachedPalette = false;
	CastMemberID currentPalette = _currentFrame->_mainChannels.palette.paletteId;
	// Director allows you to use palette IDs for cast members
	// that have long since been erased. Check all of them.
	if (!_vm->hasPalette(currentPalette))
		currentPalette = CastMemberID();
	// Palette not specified in the frame
	if (currentPalette.isNull()) {
		// Use the score cached palette ID
		isCachedPalette = true;
		currentPalette = _currentFrame->_mainChannels.scoreCachedPaletteId;
		if (!_vm->hasPalette(currentPalette))
			currentPalette = CastMemberID();
		// The cached ID is created before the cast gets loaded; if it's zero,
		// this corresponds to the movie default palette.
		if (currentPalette.isNull()) {
			currentPalette = _vm->getCurrentMovie()->_defaultPalette;
		}
		// If for whatever reason this doesn't resolve, abort.
		if (currentPalette.isNull())
			return;
	}

	// If the palette is defined in the frame and doesn't match
	// the current one, set it
	bool paletteChanged = (currentPalette != _vm->_lastPalette) && (!currentPalette.isNull());
	if (paletteChanged) {
		debugC(2, kDebugImages, "Score::setLastPalette(): palette changed to %s, from %s", currentPalette.asString().c_str(), isCachedPalette ? "cache" :"frame");
		_vm->_lastPalette = currentPalette;
		_paletteTransitionIndex = 0;

		// Switch to a new palette immediately if:
		// - this is color cycling mode, or
		// - the cached palette ID is different (i.e. we jumped in the score)
		if (_currentFrame->_mainChannels.palette.colorCycling || isCachedPalette)
			_vm->setPalette(_vm->_lastPalette);
	}

}

bool Score::isPaletteColorCycling() {
	return _currentFrame->_mainChannels.palette.colorCycling;
}

void Score::renderPaletteCycle(RenderMode mode) {
	if (_puppetPalette)
		return;

	// If the palette is defined in the frame and doesn't match
	// the current one, set it
	CastMemberID currentPalette = _currentFrame->_mainChannels.palette.paletteId;
	if (currentPalette.isNull())
		return;

	// For palette cycling, the only thing that is checked is if
	// the palette ID is the same. Different cycling configs with
	// the same palette ID will persist any mutated state.
	// e.g. if you use overTime to cycle the palette partially
	// through a cycle, then switch to doing a full color cycle
	// on the same palette, it will not reset and the weird
	// offset will remain.

	// Cycle speed in FPS
	int speed = _currentFrame->_mainChannels.palette.speed;
	if (speed == 0)
		return;

	// Apply the global FPS limit if required
	if (_vm->_fpsLimit)
		speed = MIN((int)_vm->_fpsLimit, speed);

	if (debugChannelSet(-1, kDebugFast))
		speed = 30;

	// 30 (the maximum) is actually unbounded
	int delay = speed == 30 ? 10 : 1000 / speed;
	if (_currentFrame->_mainChannels.palette.colorCycling) {
		// Cycle the colors of a chosen palette
		int firstColor = _currentFrame->_mainChannels.palette.firstColor;
		int lastColor = _currentFrame->_mainChannels.palette.lastColor;

		if (_currentFrame->_mainChannels.palette.overTime) {
			// Do a single color step in one frame transition
			debugC(2, kDebugImages, "Score::renderPaletteCycle(): color cycle palette %s, from colors %d to %d, by 1 frame", currentPalette.asString().c_str(), firstColor, lastColor);
			_vm->shiftPalette(firstColor, lastColor, false);
			_vm->draw();
		} else {
			// Short circuit for few frames renderer
			if (debugChannelSet(-1, kDebugFast)) {
				_vm->setPalette(currentPalette);
				return;
			}

			// Do a full color cycle in one frame transition
			int steps = lastColor - firstColor + 1;
			debugC(2, kDebugImages, "Score::renderPaletteCycle(): color cycle palette %s, from colors %d to %d, over %d steps %d times (delay: %d ms)", currentPalette.asString().c_str(), firstColor, lastColor, steps, _currentFrame->_mainChannels.palette.cycleCount, delay);
			for (int i = 0; i < _currentFrame->_mainChannels.palette.cycleCount; i++) {
				for (int j = 0; j < steps; j++) {
					uint32 startTime = g_system->getMillis();
					_vm->shiftPalette(firstColor, lastColor, false);
					_vm->draw();
					if (_activeFade) {
						_activeFade = _soundManager->fadeChannels();
					}
					// On click, stop loop and reset palette
					if (_vm->processSysEvents(true)) {
						_vm->setPalette(currentPalette);
						return;
					}
					uint32 endTime = g_system->getMillis();
					int diff = (int)delay - (int)(endTime - startTime);
					_vm->delayMillis(MAX(0, diff));
				}
				if (_currentFrame->_mainChannels.palette.autoReverse) {
					for (int j = 0; j < steps; j++) {
						uint32 startTime = g_system->getMillis();
						_vm->shiftPalette(firstColor, lastColor, true);
						_vm->draw();
						if (_activeFade) {
							_activeFade = _soundManager->fadeChannels();
						}
						// On click, stop loop and reset palette
						if (_vm->processSysEvents(true)) {
							_vm->setPalette(currentPalette);
							return;
						}
						uint32 endTime = g_system->getMillis();
						int diff = (int)delay - (int)(endTime - startTime);
						_vm->delayMillis(MAX(0, diff));
					}
				}
			}
		}
	} else {
		// Transition from the current palette to a new palette
		PaletteV4 *destPal = _vm->getPalette(currentPalette);
		if (!destPal) {
			warning("Score::renderPaletteCycle(): no match for palette id %s", currentPalette.asString().c_str());
			return;
		}
		int frameCount = _currentFrame->_mainChannels.palette.frameCount;
		byte calcPal[768];

		if (_currentFrame->_mainChannels.palette.overTime) {
			// Transition over a series of frames
			if (_paletteTransitionIndex == 0) {
				// Copy the current palette into the snapshot buffer
				memset(_paletteSnapshotBuffer, 0, 768);
				memcpy(_paletteSnapshotBuffer, _vm->getPalette(), _vm->getPaletteColorCount() * 3);
				debugC(2, kDebugImages, "Score::renderPaletteCycle(): fading palette to %s over %d frames", currentPalette.asString().c_str(), frameCount);
			}

			if (_currentFrame->_mainChannels.palette.normal) {
				// Fade the palette directly to the new palette
				lerpPalette(
					calcPal,
					_paletteSnapshotBuffer, 256,
					destPal->palette, destPal->length,
					_paletteTransitionIndex + 1,
					frameCount
				);
			} else {
				// Fade the palette to an intermediary color (black or white),
				// then to the new palette
				int halfway = frameCount / 2;

				const byte *fadePal = nullptr;
				if (_currentFrame->_mainChannels.palette.fadeToBlack) {
					// Fade everything except color index 0 to black
					fadePal = kBlackPalette;
				} else if (_currentFrame->_mainChannels.palette.fadeToWhite) {
					// Fade everything except color index 255 to white
					fadePal = kWhitePalette;
				} else {
					// Shouldn't reach here
					return;
				}

				if (_paletteTransitionIndex < halfway) {
					lerpPalette(
						calcPal,
						_paletteSnapshotBuffer, 256,
						fadePal, 256,
						_paletteTransitionIndex + 1,
						halfway
					);
				} else {
					lerpPalette(
						calcPal,
						fadePal, 256,
						destPal->palette, destPal->length,
						_paletteTransitionIndex - halfway + 1,
						frameCount - halfway
					);
				}
			}
			_vm->setPalette(calcPal, 256);
			_paletteTransitionIndex++;
			_paletteTransitionIndex %= frameCount;
		} else {
			// Short circuit for fast renderer
			if (debugChannelSet(-1, kDebugFast)) {
				debugC(2, kDebugImages, "Score::renderPaletteCycle(): setting palette to %s", currentPalette.asString().c_str());
				_vm->setPalette(currentPalette);
				return;
			}

			// Do a full cycle in one frame transition
			// For normal mode, we've already faded the palette in renderPrePaletteCycle
			if (!_currentFrame->_mainChannels.palette.normal) {
				const byte *fadePal = nullptr;
				if (_currentFrame->_mainChannels.palette.fadeToBlack) {
					// Fade everything except color index 0 to black
					fadePal = kBlackPalette;
				} else if (_currentFrame->_mainChannels.palette.fadeToWhite) {
					// Fade everything except color index 255 to white
					fadePal = kWhitePalette;
				} else {
					// Shouldn't reach here
					return;
				}
				int frameRate = CLIP<int>(_currentFrame->_mainChannels.palette.speed, 1, 30);

				if (debugChannelSet(-1, kDebugFast))
					frameRate = 30;

				if (_vm->_fpsLimit)
					frameRate = MIN((int)_vm->_fpsLimit, frameRate);

				int frameDelay = 1000 / 60;
				int fadeFrames = kFadeColorFrames[frameRate - 1];
				if (_version >= kFileVer500)
					fadeFrames = kFadeColorFramesD5[frameRate - 1];

				// Wait for a fixed time
				_vm->setPalette(fadePal, 256);
				_vm->draw();
				for (int i = 0; i < kFadeColorWait; i++) {
					uint32 startTime = g_system->getMillis();
					if (_activeFade) {
						_activeFade = _soundManager->fadeChannels();
					}
					// On click, stop loop and reset palette
					if (_vm->processSysEvents(true)) {
						debugC(2, kDebugImages, "Score::renderPaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
						_vm->setPalette(currentPalette);
						return;
					}
					uint32 endTime = g_system->getMillis();
					int diff = (int)frameDelay - (int)(endTime - startTime);
					_vm->delayMillis(MAX(0, diff));
				}

				debugC(2, kDebugImages, "Score::renderPaletteCycle(): fading palette to %s over %d frames", currentPalette.asString().c_str(), fadeFrames);

				for (int i = 0; i < fadeFrames; i++) {
					uint32 startTime = g_system->getMillis();
					lerpPalette(
						calcPal,
						fadePal, 256,
						destPal->palette, destPal->length,
						i + 1,
						fadeFrames
					);
					_vm->setPalette(calcPal, 256);
					_vm->draw();
					if (_activeFade) {
						_activeFade = _soundManager->fadeChannels();
					}
					// On click, stop loop and reset palette
					if (_vm->processSysEvents(true)) {
						debugC(2, kDebugImages, "Score::renderPaletteCycle(): interrupted, setting palette to %s", currentPalette.asString().c_str());
						_vm->setPalette(currentPalette);
						return;
					}
					uint32 endTime = g_system->getMillis();
					int diff = (int)frameDelay - (int)(endTime - startTime);
					_vm->delayMillis(MAX(0, diff));
				}

			}
		}
	}
}

// Director 2 and 3 for Mac hide the pointer while there is nothing to click and no menu
bool Score::hidesCursor() const {
	if (_window->_isPlayingAccelerator)
		return true;

	if (_vm->getPlatform() != Common::kPlatformMacintosh || _vm->getVersion() < 200 || _vm->getVersion() >= 400)
		return false;

	if (_playState == kPlayStopped || _waitForClick || _vm->_wm->getMenu() || Director::DT::isMouseInputIgnored())
		return false;

	for (const Channel *channel : _channels) {
		// The script of an editable field is no code
		if (channel->_sprite->_scriptId.member || channel->_sprite->isActive())
			return false;
	}
	return true;
}

void Score::renderCursor(Common::Point pos, bool forceUpdate) {
	if (Director::DT::isMouseInputIgnored()) {
		pos = _movie->_lastMousePos;
	}

	if (_window != _vm->getCursorWindow()) {
		// The cursor is outside of this window.
		return;
	}

	if (_vm->_isCursorHidden != hidesCursor()) {
		_vm->_isCursorHidden = !_vm->_isCursorHidden;
		CursorMan.showMouse(!_vm->_isCursorHidden);
	}

	if (_waitForClick) {
		_vm->setCursor(_waitForClickCursor ? kCursorMouseDown : kCursorMouseUp);
		return;
	}

	if (!_channels.empty() && _playState != kPlayStopped) {
		uint spriteId = 0;

		for (uint16 i : getChannelsInFront()) {
			CollisionTest test = _channels[i]->isMouseIn(pos);
			if (test == kCollisionYes && !_channels[i]->_cursor.isEmpty()) {
				spriteId = i;
				break;
			} else if (test == kCollisionHole) {
				break;
			}
		}

		if (!_channels[spriteId]->_cursor.isEmpty()) {
			if (!forceUpdate && _currentCursor == _channels[spriteId]->_cursor)
				return;

			// try to use the cursor read from exe file.
			// currently, we are using mac arrow to represent custom win cursor since we didn't find where it stores. So i comment it out here.
//			if (_vm->getPlatform() == Common::kPlatformWindows && _channels[spriteId]->_cursor._cursorType == Graphics::kMacCursorCustom)
//				_vm->_wm->replaceCursor(_channels[spriteId]->_cursor._cursorType, _vm->_winCursor[_channels[spriteId]->_cursor._cursorResId]);
			_vm->_wm->replaceCursor(_channels[spriteId]->_cursor._cursorType, &_channels[spriteId]->_cursor);
			_currentCursor = _channels[spriteId]->_cursor.getRef();
			return;
		}
	}

	if (!forceUpdate && _currentCursor == _defaultCursor)
		return;

	_vm->_wm->replaceCursor(_defaultCursor._cursorType, &_defaultCursor);
	_currentCursor = _defaultCursor.getRef();
}

void Score::updateWidgets(bool hasVideoPlayback, bool isScriptRunning) {
	ModifiedMembers modified(_channels);
	Common::Array<CastMember *> playing;
	for (uint16 i = 0; i < _channels.size(); i++) {
		Channel *channel = _channels[i];
		CastMember *cast = channel->_sprite->_cast;
		if (hasVideoPlayback)
			channel->updateVideoTime();
		// Asset Xtras are drawn once per frame, or by updateStage
		if (isScriptRunning && cast && cast->_type == kCastXtra)
			continue;
		if (cast && (cast->_type != kCastDigitalVideo || hasVideoPlayback)) {
			const bool isShared = modified.begin(i);
			if (cast->isModified()) {
				channel->replaceWidget();
				channel->setNeedsDraw();
				// The next frame draws buttons again, by then with a checkBoxType which the script sets later
				if (isScriptRunning && channel->_widget && channel->_sprite->isButton())
					channel->_widget->setDirty(true);
				if (isScriptRunning && cast->_type == kCastDigitalVideo && ((DigitalVideoCastMember *)cast)->hasOwnWindow())
					playing.push_back(cast);
			}
			if (isShared)
				modified.end(i);
		}
	}

	for (auto &it : playing)
		_window->drawMember(it);
}

void Score::invalidateRectsForMember(CastMember *member) {
	for (uint16 i = 0; i < _channels.size(); i++) {
		Channel *channel = _channels[i];
		if (channel->_sprite->_cast == member) {
			channel->setDirty();
			channel->updateDrawnBbox();
		}
	}
}

bool Score::checkShotSimilarity(const Graphics::Surface *oldSurface, const Graphics::Surface *newSurface) {
	if (oldSurface->w != newSurface->w || oldSurface->h != newSurface->h || oldSurface->format != newSurface->format) {
		warning("BUILDBOT: Score::checkShotSimilarity(): Dimensions or format do not match");
		return false;
	}

	uint32 absolute_pixel_differences = 0;
	uint32 different_pixel_count = 0;
	uint32 total_pixel_count = oldSurface->w * oldSurface->h;

	for (int y = 0; y < oldSurface->h; y++) {
		const uint32 *oldPtr = (const uint32 *)oldSurface->getBasePtr(0, y);
		const uint32 *newPtr = (const uint32 *)newSurface->getBasePtr(0, y);

		for (int x = 0; x < oldSurface->w; x++) {
			uint32 newColor = *newPtr++;
      		uint32 oldColor = *oldPtr++;

			if (newColor != oldColor) {
				absolute_pixel_differences++;

				for (int c = 0; c < 4; c++) {
					if (ABS<int32>((newColor & 0xFF) - (oldColor & 0xFF)) > kShotColorDiffThreshold) {
						different_pixel_count++;
						break;
					}

					newColor >>= 8;
					oldColor >>= 8;
				}
			}
		}
	}

	// Check 1: If two images are absolutely same, we don't need to check further
	if (absolute_pixel_differences == 0) {
		return true;
	}

	// Check 2: Images are different, but the difference can be small enough to be in threshold
	Common::Rational difference_percentage = Common::Rational(different_pixel_count, total_pixel_count);
	if (difference_percentage > kShotPercentPixelThreshold)
		warning("BUILDBOT: Score::checkShotSimilarity(): Screenshot is %d%% different from previous one, threshold is %d percent", difference_percentage.getNumerator() * 100 / difference_percentage.getDenominator(), kShotPercentPixelThreshold);

	return false;
}

void Score::screenShot() {
#ifndef USE_PNG
		warning("Screenshot requested, but PNG support is not compiled in");

		return;
#else

	Graphics::Surface rawSurface = _window->getSurface()->rawSurface();
	const Graphics::PixelFormat requiredFormat_4byte = Graphics::PixelFormat::createFormatRGBA32();
	Graphics::Surface *newSurface = rawSurface.convertTo(requiredFormat_4byte, _vm->getPalette());

	Common::String currentPath = _vm->getCurrentPath().c_str();
	Common::replace(currentPath, Common::String(_vm->_dirSeparator), "-"); // exclude dir separator from screenshot filename prefix
	Common::String prefix = Common::String::format("%s%s", currentPath.c_str(), Common::punycode_encodefilename(_movie->getMacName()).c_str());
	Common::Path filename = dumpScriptName(prefix.c_str(), kMovieScript, _vm->_framesRan, "png");

	const char *buildNumber = getenv("BUILD_NUMBER");

	// If we are not inside of buildbot, we just dump it
	if (buildNumber && ConfMan.hasKey("screenshotpath")) {
		// The filename is in the form:
		// ./dumps/theapartment/25/xn--Main Menu-zd0e-19.png

		Common::Path buildDir(Common::String::format("%s/%s", ConfMan.get("screenshotpath").c_str(),
			_vm->getTargetName().c_str()), '/');

		// We run for the first time, let's check if we had the directory previously
		if (_previousBuildBotBuild == -1) {
			Common::FSNode dir(buildDir);

			if (!dir.exists())
				_previousBuildBotBuild = 0; // We will skip attempts to search screenshots
			else
				_previousBuildBotBuild = atoi(buildNumber) - 1;
		}

		int prevbuild = _previousBuildBotBuild;

		// Now we try to find any previous dump
		while (prevbuild > 0) {
			filename = buildDir.join(Common::Path(Common::String::format("%d/%s-%d.png", prevbuild, prefix.c_str(), _vm->_framesRan), '/'));

			Common::FSNode fs(filename);

			if (fs.exists())
				break;

			prevbuild--;
		}

		// We found a previous screenshot. Let's compare it
		if (prevbuild > 0) {
			Common::FSNode fs(filename);
			Image::PNGDecoder decoder;
			Common::SeekableReadStream *stream = fs.createReadStream();

			if (stream && decoder.loadStream(*stream)) {
				if (checkShotSimilarity(decoder.getSurface(), newSurface)) {
					warning("Screenshot is equal to previous one, skipping: %s", filename.toString(Common::Path::kNativeSeparator).c_str());
					newSurface->free();
					delete newSurface;
					delete stream;
					return;
				}
			} else {
				warning("Error loading previous screenshot %s", filename.toString(Common::Path::kNativeSeparator).c_str());
			}

			delete stream;
		}

		// We are here because we either have nothing to compare with or
		// the screenshot was different from the previous one.
		//
		// Regenerate file name with the correct build number
		filename = buildDir.join(Common::Path(Common::String::format("%s/%s-%d.png", buildNumber, prefix.c_str(), _vm->_framesRan), '/'));
	}

	Common::DumpFile screenshotFile;
	if (screenshotFile.open(filename, true)) {
		debug("Dumping screenshot to %s", filename.toString(Common::Path::kNativeSeparator).c_str());

		Image::writePNG(screenshotFile, *newSurface);
	} else {
		warning("Cannot write screenshot to %s", filename.toString(Common::Path::kNativeSeparator).c_str());
	}

	newSurface->free();
	delete newSurface;

#endif // USE_PNG
}

uint16 Score::getSpriteIDOfActiveWidget() {
	Graphics::MacWidget *active = _vm->_wm->getActiveWidget();
	if (!active)
		return 0;
	for (int i = _channels.size() - 1; i >= 0; i--) {
		if (active == _channels[i]->_widget)
			return i;
	}
	return 0;
}

// Sorted by the locZ, channels with the same one by their number
Common::Array<uint16> Score::getChannelsInFront() const {
	Common::Array<uint16> order;
	order.reserve(_channels.size());
	for (int i = _channels.size() - 1; i >= 0; i--) {
		uint pos = order.size();
		while (pos > 0 && _channels[order[pos - 1]]->_priority < _channels[i]->_priority)
			pos--;
		order.insert_at(pos, i);
	}
	return order;
}

uint16 Score::getSpriteIDFromPos(Common::Point pos) {
	for (uint16 i : getChannelsInFront()) {
		CollisionTest test = _channels[i]->isMouseIn(pos);
		if (test == kCollisionYes)
			return i;
		else if (test == kCollisionHole)
			break;
	}

	return 0;
}

uint16 Score::getMouseSpriteIDFromPos(Common::Point pos) {
	const bool isD6 = g_director->getVersion() >= 600;
	for (uint16 i : getChannelsInFront()) {
		if (isD6 && !_channels[i]->_sprite->_cast)
			continue;
		CollisionTest test = _channels[i]->isMouseIn(pos);
		if (test == kCollisionYes && (_channels[i]->_sprite->respondsToMouse() || (isD6 && _channels[i]->hasMouseBehavior(false))))
			return i;
		else if (test == kCollisionHole)
			break;
	}

	return 0;
}

uint16 Score::getRolloverSpriteIDFromPos(Common::Point pos) {
	if (g_director->getVersion() < 600)
		return getMouseSpriteIDFromPos(pos);

	for (uint16 i : getChannelsInFront()) {
		if (!_channels[i]->_sprite->_cast)
			continue;
		CollisionTest test = _channels[i]->isMouseIn(pos);
		if (test == kCollisionYes && (_channels[i]->_sprite->respondsToRollover() || _channels[i]->hasMouseBehavior(true)))
			return i;
		else if (test == kCollisionHole)
			break;
	}

	return 0;
}

uint16 Score::getActiveSpriteIDFromPos(Common::Point pos) {
	for (uint16 i : getChannelsInFront()) {
		CollisionTest test = _channels[i]->isMouseIn(pos);
		if (test == kCollisionYes && _channels[i]->_sprite->isActive())
			return i;
		else if (test == kCollisionHole)
			break;
	}
	return 0;
}

bool Score::checkSpriteRollOver(uint16 spriteId, Common::Point pos) {
	// Invisible sprites count too, but from D7 on only a mouse on the stage
	const Common::Rect dims = _window->getMacWindow()->getInnerDimensions();
	const Common::Rect stage(dims.width(), dims.height());
	return _channels[spriteId]->_rollOverBbox.contains(pos) && (g_director->getVersion() < 700 || stage.contains(pos));
}

uint16 Score::getRollOverSpriteIDFromPos(Common::Point pos) {
	for (uint16 i : getChannelsInFront()) {
		// Up to D6 an emptied sprite is still found
		if (_channels[i]->_visible && _channels[i]->_rollOverBbox.contains(pos) && (g_director->getVersion() < 700 || !_channels[i]->_drawnEmpty))
			return i;
	}

	return 0;
}


Common::Array<Channel *> Score::getSpriteIntersections(const Common::Rect &r) {
	Common::Array<Channel *> intersections;
	Common::Array<Channel *> appendix;

	const Common::Array<uint16> order = getChannelsInFront();
	for (int n = order.size() - 1; n >= 0; n--) {
		const uint16 i = order[n];
		if (!_channels[i]->isEmpty() && !r.findIntersectingRect(_channels[i]->getBbox()).isEmpty()) {
			// Editable text sprites will (more or less) always be rendered in front of other sprites,
			// regardless of their order in the channel list.
			if (_channels[i]->getEditable()) {
				appendix.push_back(_channels[i]);
			} else {
				intersections.push_back(_channels[i]);
			}
		}
	}
	for (auto &ch : appendix) {
		intersections.push_back(ch);
	}

	return intersections;
}

uint16 Score::getSpriteIdByMemberId(CastMemberID id) {
	for (uint i = 0; i < _channels.size(); i++)
		if (_channels[i]->_sprite->_castId == id)
			return i;

	return 0;
}

Common::Rect Score::getChannelDirtyRectBounds() {
	// if we've just started a new movie, we need to redraw everything.
	if (_window->_newMovieFirstDraw) {
		return _window->_window->getInnerDimensions();
	}
	Common::Array<Common::Rect> dirtyRects;
	for (auto &it : _channels) {
		if (it->_needsDraw) {
			if (!it->_lastRenderedBbox.isEmpty())
				dirtyRects.push_back(it->_lastRenderedBbox);
			Common::Rect bbox = it->getBbox();
			if (!bbox.isEmpty())
				dirtyRects.push_back(bbox);
		}
	}

	Common::Rect result;
	const Common::Rect dims = _window->_window->getInnerDimensions();
	const Common::Rect stage(dims.width(), dims.height());
	for (auto &r : dirtyRects) {
		// In D2 a place outside of the stage does not count
		if (g_director->getVersion() < 300 && !r.intersects(stage))
			continue;
		if (result.isEmpty())
			result = r;
		else
			result.extend(r);
	}
	return result;
}

bool Score::refreshPointersForCastMemberID(CastMemberID id) {
	// FIXME: This can be removed once Sprite is refactored to not
	// keep a pointer to a CastMember.
	bool hit = false;
	for (auto &it : _channels) {
		if (it->_sprite->_castId == id) {
			const bool needsDraw = it->_needsDraw;
			const bool isChanged = it->_isChanged;
			it->_sprite->_cast = nullptr;
			it->setCast(id);
			// Director 5 and 6 leave the picture of an erased member on the stage until something else is drawn there
			if (!it->_sprite->_cast && g_director->getVersion() >= 500 && g_director->getVersion() < 700) {
				it->_needsDraw = needsDraw;
				it->_isChanged = isChanged;
			}
			hit = true;
		}
	}

	for (auto &it : _currentFrame->_sprites) {
		if (it->_castId == id) {
			it->_cast = nullptr;
			it->setCast(id, !it->_stretch);
			hit = true;
		}
	}
	return hit;
}

bool Score::refreshPointersForCastLib(uint16 castLib) {
	// FIXME: This can be removed once Sprite is refactored to not
	// keep a pointer to a CastMember.
	bool hit = false;
	for (auto &it : _channels) {
		if (it->_sprite->_castId.castLib == castLib) {
			it->_sprite->_cast = nullptr;
			it->setCast(it->_sprite->_castId);
			hit = true;
		}
	}

	// The frame may not be loaded yet, e.g. when Lingo swaps a cast lib
	// before the score started playing.
	if (!_currentFrame)
		return hit;

	for (auto &it : _currentFrame->_sprites) {
		if (it->_castId.castLib == castLib) {
			it->_cast = nullptr;
			it->setCast(it->_castId, !it->_stretch);
			hit = true;
		}
	}
	return hit;
}

Sprite *Score::getSpriteById(uint16 id) {
	Channel *channel = getChannelById(id);

	if (channel) {
		return channel->_sprite;
	} else {
		warning("Score::getSpriteById(): sprite on frame %d with id %d not found", _curFrameNumber, id);
		return nullptr;
	}
}

Sprite *Score::getOriginalSpriteById(uint16 id) {
	if (id < _currentFrame->_sprites.size())
		return _currentFrame->_sprites[id];
	warning("Score::getOriginalSpriteById(%d): out of bounds, >= %d", id, _currentFrame->_sprites.size());
	return nullptr;
}

Channel *Score::getChannelById(uint16 id) {
	if (id >= _channels.size()) {
		warning("Score::getChannelById(%d): out of bounds, >= %d", id, _channels.size());
		return nullptr;
	}

	return _channels[id];
}

void Score::playSoundChannel(bool puppetOnly, bool sound1Changed, bool sound2Changed) {
	if (!_window->hasOverviewSound(_movie))
		return;

	DirectorSound *sound = _window->getSoundManager();
	sound->_synthPlace = _currentFrame->_mainChannels.soundPlace;
	CastMemberID sound1 = _currentFrame->_mainChannels.sound1;
	CastMemberID sound2 = _currentFrame->_mainChannels.sound2;
	if (_version < kFileVer400) {
		// Without a type the cell is empty, whatever the number is
		if (!_currentFrame->_mainChannels.soundType1)
			sound1 = CastMemberID();
		if (!_currentFrame->_mainChannels.soundType2)
			sound2 = CastMemberID();
	}
	for (int i = (int)_channels.size() - 1; i >= 0; i--) {
		if (_channels[i]->hasSubChannels()) {
			if (sound1.isNull())
				sound1 = _channels[i]->getSubChannelSound1();
			if (sound2.isNull())
				sound2 = _channels[i]->getSubChannelSound2();
		}
	}

	debugC(5, kDebugSound, "Score::playSoundChannel(): movie: %s, frame: %d, Sound1: %s [changed: %d, puppet: %d, type: %d, volume: %d], Sound2: %s [changed: %d, puppet: %d, type: %d, volume: %d]",
			_movie->getMacName().c_str(), _curFrameNumber,
			sound1.asString().c_str(), sound1Changed, sound->isChannelPuppet(1), _currentFrame->_mainChannels.soundType1, sound->getChannelVolume(1),
			sound2.asString().c_str(), sound2Changed, sound->isChannelPuppet(2), _currentFrame->_mainChannels.soundType2, sound->getChannelVolume(2));

	if (sound->isChannelPuppet(1)) {
		sound->playPuppetSound(1);
	} else if (!puppetOnly && sound1Changed) {
		if (_currentFrame->_mainChannels.soundType1 >= kMinSampledMenu && _currentFrame->_mainChannels.soundType1 <= kMaxSampledMenu) {
			sound->playExternalSound(_currentFrame->_mainChannels.soundType1, _currentFrame->_mainChannels.sound1.member, 1);
		} else {
			sound->playCastMember(sound1, 1);
		}
	}

	if (sound->isChannelPuppet(2)) {
		sound->playPuppetSound(2);
	} else if (!puppetOnly && sound2Changed) {
		if (_currentFrame->_mainChannels.soundType2 >= kMinSampledMenu && _currentFrame->_mainChannels.soundType2 <= kMaxSampledMenu) {
			sound->playExternalSound(_currentFrame->_mainChannels.soundType2, _currentFrame->_mainChannels.sound2.member, 2);
		} else {
			sound->playCastMember(sound2, 2);
		}
	}

	// Channels above 2 are only usable by Lingo.
	if (_version >= kFileVer300) {
		sound->playPuppetSound(3);
		sound->playPuppetSound(4);
	}
}

void Score::playQueuedSound() {
	DirectorSound *sound = _window->getSoundManager();
	sound->playFPlaySound();
}

void Score::loadFrames(Common::SeekableReadStreamEndian &stream, uint16 version, bool loadSprites) {
	debugC(1, kDebugLoading, "****** Loading frames VWSC");

	// Setup our streams for frames processing
	uint dataSize = stream.size();
	byte *data = (byte *)malloc(dataSize);
	stream.read(data, dataSize);

	_framesStream = new Common::MemoryReadStreamEndian(data, dataSize, stream.isBE(), DisposeAfterUse::YES);

	if (debugChannelSet(8, kDebugLoading)) {
		_framesStream->hexdump(_framesStream->size());
	}

	_frameDataOffset = 0;
	_maxChannelsUsed = 0;

	if (version < kFileVer100) {
		_framesStreamSize = _framesStream->readUint32();
		_numChannelsDisplayed = 24;

		_firstFramePosition = _framesStream->pos();
	} else if (version < kFileVer400) {
		_framesStreamSize = _framesStream->readUint32();
		_numChannelsDisplayed = 30;

		_firstFramePosition = _framesStream->pos();
	} else if (version >= kFileVer600) {
		_framesStreamSize = _framesStream->readUint32();
		_scoreWrapperVer = (int32)_framesStream->readUint32();
		int32 ver = _scoreWrapperVer;
		uint32 listStart = _framesStream->readUint32();

		debugC(1, kDebugLoading, "Score::loadFrames(): D6+ len: %d, version: %d, listStart: 0x%x",
			_framesStreamSize, ver, listStart);

		_framesStream->seek(listStart);
		int32 numEntries = (int32)_framesStream->readUint32();
		int32 listSize = (int32)_framesStream->readUint32();
		int32 maxDataLen = (int32)_framesStream->readUint32();

		debugC(1, kDebugLoading, "Score::loadFrames(): Sprite Details: numEntries: %d, maxVar: %d, maxDataLen: 0x%x",
			numEntries, listSize, maxDataLen);

		// 3 * 4 = 3 int32 from above
		_indexStart = listStart + 3 * 4;
		_frameDataOffset = _indexStart + listSize * 4;

		_spriteDetailOffsets.resize(numEntries);
		_spriteDetailAccessed.resize(numEntries);

		int prevOff = 0;
		for (int i = 0; i < numEntries; i++) {
			uint32 off = _framesStream->readUint32();
			_spriteDetailOffsets[i] = _frameDataOffset + off;
			_spriteDetailAccessed[i] = false;

			if (i > 0) {
				debugC(2, kDebugLoading, "  Detail entry %d offset: 0x%x (%d) -> 0x%x, size: %d",
					i - 1, prevOff, prevOff, _frameDataOffset + prevOff, off - prevOff);
			}
			prevOff = off;
		}

		// The index stores numEntries+1 offsets: the trailing one is an
		// end-of-data sentinel, needed to size the last detail entry.
		// Since Director 11 there is room for more
		if (numEntries > 0) {
			if (listSize > numEntries) {
				uint32 endOff = _framesStream->readUint32();
				_spriteDetailOffsets.push_back(_frameDataOffset + endOff);
				_spriteDetailAccessed.push_back(true);
				_spriteDetailIndexValid = true;
			} else {
				warning("Score::loadFrames(): Unexpected sprite detail list size %d for %d entries; last entry may be truncated",
					listSize, numEntries);
			}

			// now seek to the header, which is position 0 in the list
			_framesStream->seek(_indexStart, SEEK_SET);
			uint32 off = _framesStream->readUint32();
			_framesStream->seek(_frameDataOffset + off, SEEK_SET);
			_spriteDetailAccessed[0] = true;
		}
	}

	if (version >= kFileVer400) {
		_framesStreamSize = _framesStream->readUint32();
		_frame1Offset = _framesStream->readUint32();
		_numOfFrames = _framesStream->readUint32();
		_framesVersion = _framesStream->readUint16();
		_spriteRecordSize = _framesStream->readUint16();
		_numChannels = _framesStream->readUint16();

		if (_framesVersion >= 13) {	// Director 7
			_numChannelsDisplayed = _framesStream->readUint16(); // Up to 1000
		} else {
			if (_framesVersion <= 7)    // Director5
				_numChannelsDisplayed = 48;
			else
				_numChannelsDisplayed = 120;    // D6

			_framesStream->readUint16(); // Skip
		}

		_firstFramePosition = _framesStream->pos();

		debugC(1, kDebugLoading, "Score::loadFrames(): size: %d, frame1Offset: %d, numOfFrames: %d, version: %d, spriteRecordSize: %d, numChannels: %d, numChannelsDisplayed: %d",
			_framesStreamSize, _frame1Offset, _numOfFrames, _framesVersion, _spriteRecordSize, _numChannels, _numChannelsDisplayed);
	}

	// partically by channels, hence we keep it and read the score from left to right
	// TODO Merge it with shared cast
	_currentFrame = new Frame(this, _numChannelsDisplayed);

	_currentTempo = 0;
	_currentPaletteId = CastMemberID(0, 0);

	// Prepare frameOffsets
	_version = version;

	// Pre-computing number of frames, as sometimes the frameNumber in stream mismatches
	debugC(1, kDebugLoading, "Score::loadFrames(): Precomputing total number of frames! First frame pos: 0x%x",
			_firstFramePosition);

	// Index 1 in the list contains the sprite order. We are not using it,
	if (_version >= kFileVer600) {
		Common::MemoryReadStreamEndian *stream1 = getSpriteDetailsStream(1);
		if (!stream1) {
			warning("Score::loadFrames: could not fetch sprite details stream");
		} else {
			int numSprites = stream1->readUint32();
			debugCN(2, kDebugLoading, "Sprites order: ");
			for (int i = 0; i < numSprites; i++) {
				int spriteId = stream1->readUint32();
				debugCN(2, kDebugLoading, "%d ", spriteId);
			}
			debugC(2, kDebugLoading, "%s", "");
			delete stream1;
		}
	}

	// Calculate number of frames and their positions
	// numOfFrames in the header is often incorrect
	Common::Array<uint32> frameEnds;
	for (_numFrames = 1; loadFrame(_numFrames, loadSprites); _numFrames++) {
		_scoreCache.push_back(new Frame(*_currentFrame));
		frameEnds.push_back(_framesStream->pos() - _firstFramePosition);

		for (int i = 0; i < (int)_currentFrame->_sprites.size(); i++) {
			if (_currentFrame->_sprites[i]->_castId.member && i > _maxChannelsUsed)
				_maxChannelsUsed = i;
		}
	}

	debugC(1, kDebugLoading, "Score::loadFrames(): Calculated, total number of frames %d", _numFrames);

	if (g_director->getVersion() >= 700)
		findKeyFrames(frameEnds);

	if (_version >= kFileVer600) {
		for (uint i = 0; i < _spriteDetailAccessed.size() - 1; i++) {
			int size = _spriteDetailOffsets[i + 1] - _spriteDetailOffsets[i];
			if (!_spriteDetailAccessed[i] && size > 0) {
				int type = i % 3;
				const char *purpose = (type == 0) ? "spriteInfo" : (type == 1) ? "behavior" : "name";
				debugC(2, kDebugLoading, "Sprite detail %d not accessed, size: %d (%s)", i, size, purpose);

				Common::MemoryReadStreamEndian *stream1 = getSpriteDetailsStream(i);
				if (stream1) {
					stream1->hexdump(stream1->size());
					delete stream1;
				}
			}
		}
	}

	_currentFrame->reset();

	loadFrame(1, true);

	debugC(1, kDebugLoading, "Score::loadFrames(): Number of frames: %d, framesStreamSize: %d", _numFrames, _framesStreamSize);
}

BehaviorElement Score::loadSpriteBehavior(Common::MemoryReadStreamEndian *stream, bool skipLog) {
	BehaviorElement behavior;
	behavior.read(*stream);

	if (behavior.initializerIndex) {
		Common::MemoryReadStreamEndian *stream1 = getSpriteDetailsStream(behavior.initializerIndex);

		if (stream1) {
			behavior.initializerParams = stream1->readString();
			delete stream1;
		}
	}

	if (!skipLog)
		debugC(2, kDebugLoading, "    Behavior: %s", behavior.toString().c_str());

	return behavior;
}

SpriteInfo Score::loadSpriteInfo(int spriteId, bool skipLog) {
	SpriteInfo info;

	Common::MemoryReadStreamEndian *stream = getSpriteDetailsStream(spriteId);
	if (stream) {
		info.read(*stream);
		delete stream;
	}

	stream = getSpriteDetailsStream(spriteId + 2);
	if (stream) {
		info.name = stream->readString();
		delete stream;
	}

	if (!skipLog)
		debugC(2, kDebugLoading, "  SpriteInfo: %s", info.toString().c_str());

	return info;
}

void Score::loadFrameSpriteDetails(bool skipLog) {
	Common::MemoryReadStreamEndian *stream = nullptr;
	for (uint i = 0; i < _currentFrame->_sprites.size(); i++) {
		Sprite *sprite = _currentFrame->_sprites[i];
		sprite->_behaviors.clear();
		sprite->_spriteInfo = SpriteInfo();
		if (sprite->_spriteListIdx) {
			if (!skipLog)
				debugC(2, kDebugLoading, "Sprite %d", i);
			sprite->_spriteInfo = loadSpriteInfo(sprite->_spriteListIdx, skipLog);

			stream = getSpriteDetailsStream(sprite->_spriteListIdx + 1);
			if (stream) {
				while (stream->pos() < stream->size()) {
					BehaviorElement behavior = loadSpriteBehavior(stream, skipLog);

					sprite->_behaviors.push_back(behavior);
				}
				delete stream;
			}
		}
	}

	// Script channel
	_currentFrame->_mainChannels.behaviors.clear();
	if (_currentFrame->_mainChannels.scriptSpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Script channel");

		_currentFrame->_mainChannels.scriptSpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.scriptSpriteListIdx, skipLog);

		stream = getSpriteDetailsStream(_currentFrame->_mainChannels.scriptSpriteListIdx + 1);
		// We can have only one behavior here
		if (stream) {
			_currentFrame->_mainChannels.behaviors.push_back(loadSpriteBehavior(stream, skipLog));
			delete stream;
		}
	}

	// Tempo channel
	if (_currentFrame->_mainChannels.tempoSpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Tempo channel");
		_currentFrame->_mainChannels.tempoSpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.tempoSpriteListIdx, skipLog);
	}

	// Transition channel
	if (_currentFrame->_mainChannels.transSpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Transition channel");
		_currentFrame->_mainChannels.transSpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.transSpriteListIdx, skipLog);
	}

	// Sound2 channel
	if (_currentFrame->_mainChannels.sound2SpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Sound2 channel");
		_currentFrame->_mainChannels.sound2SpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.sound2SpriteListIdx, skipLog);
	}

	// Sound1 channel
	if (_currentFrame->_mainChannels.sound1SpriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Sound1 channel");
		_currentFrame->_mainChannels.sound1SpriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.sound1SpriteListIdx, skipLog);
	}

	// Palette channel
	if (_currentFrame->_mainChannels.palette.spriteListIdx) {
		if (!skipLog)
			debugC(2, kDebugLoading, "Palette channel");
		_currentFrame->_mainChannels.palette.spriteInfo = loadSpriteInfo(_currentFrame->_mainChannels.palette.spriteListIdx, skipLog);
	}
}

// From D7 Director saves the state of up to 10 frames, at least 50 apart, to start a jump there.
// This shows, as the tempos before such a frame are not applied.
void Score::findKeyFrames(const Common::Array<uint32> &frameEnds) {
	_keyFrames.clear();
	if (frameEnds.size() < 50)
		return;

	uint32 minFrame = MIN<uint32>(50, frameEnds.size() / 2);
	for (uint32 i = 1; i <= frameEnds.size() && _keyFrames.size() < 10; i++) {
		if (i > minFrame && frameEnds[i - 1] >= (uint64)frameEnds.back() * _keyFrames.size() / 11) {
			_keyFrames.push_back(i);
			minFrame += 50;
		}
	}
}

void Score::seekToMemberInList(int frameNum) {
	if (frameNum < 1 || frameNum >= _numOfFrames) {
		warning("Score::seekToMemberInList(): frameNum %d out of bounds [1, %d)", frameNum, _numOfFrames);
		return;
	}

	_framesStream->seek(_indexStart + frameNum * 4, SEEK_SET);
	uint32 off = _framesStream->readUint32();
	uint32 size = _framesStream->readUint32() - off;

	debugC(3, kDebugLoading, "    off: 0x%x size: %d", _frameDataOffset + off, size);

	_framesStream->seek(_frameDataOffset + off, SEEK_SET);
}

void Score::setCurrentFrameData(Frame *frame, int frameNum) {
	const bool isRewound = frameNum <= (int)_curFrameNumber;

	for (uint i = 0; i < frame->_sprites.size(); i++) {
		const bool isSame = !isRewound && *frame->_sprites[i] == *_currentFrame->_sprites[i];
		frame->_sprites[i]->_copyBackMask = isSame ? 0 : static_cast<uint32>(kSCBNoMask);
	}

	delete _currentFrame;
	_currentFrame = frame;
	_curFrameNumber = frameNum;
}

void Score::loadEmptyFrame(int frameNum) {
	Frame *frame = new Frame(this, _currentFrame->_numChannels);
	// These last until they are changed
	frame->_mainChannels.scoreCachedPaletteId = _currentFrame->_mainChannels.scoreCachedPaletteId;
	setCurrentFrameData(frame, frameNum);
}

bool Score::loadFrame(int frameNum, bool loadCast) {
	if (_playFromCache)
		return loadCachedFrame(frameNum, loadCast);

	debugC(7, kDebugLoading, "****** Frame request %d, current pos: 0x%x, current frame number: %d", frameNum, (uint32)_framesStream->pos(), _curFrameNumber);

	int sourceFrame = _curFrameNumber;
	int targetFrame = frameNum;

	if (frameNum <= (int)_curFrameNumber) {
		debugC(7, kDebugLoading, "****** Resetting frame %d to start 0x%x", sourceFrame, (uint32)_framesStream->pos());
		// If we are going back, we need to rebuild frames from start
		_currentFrame->reset();

		// Reset position to start
		_framesStream->seek(_firstFramePosition);
		sourceFrame = 0;

		// Reset sprite contents
		for (auto &it : _currentFrame->_sprites)
			it->reset();
	}

	// Reset the copyback mask on all sprites, so we know what changed
	for (auto &it : _currentFrame->_sprites) {
		if (frameNum <= (int)_curFrameNumber) {
			// starting from rewind, copy back everything
			it->_copyBackMask = static_cast<uint32>(-1);
		} else {
			// starting at delta, only copy back changes
			it->_copyBackMask = 0;
		}
	}

	debugC(7, kDebugLoading, "****** Source frame %d to Destination frame %d, current offset 0x%x", sourceFrame, targetFrame, (uint32)_framesStream->pos());

	_curFrameNumber = sourceFrame + 1;
	while (sourceFrame < targetFrame - 1 && readOneFrame()) {
		sourceFrame++;
		_curFrameNumber = sourceFrame + 1;
	}

	// Finally read the target frame!
	debugC(2, kDebugLoading, "Loading target frame %d", targetFrame);

	bool isFrameRead = readOneFrame();
	if (!isFrameRead)
		return false;

	int64 pos = _framesStream->pos();

	if (_version >= kFileVer600)
		loadFrameSpriteDetails(loadCast);

	_framesStream->seek(pos, SEEK_SET);

	// We have read the frame, now update current frame number
	_curFrameNumber = targetFrame;

	if (loadCast) {
		// Load frame cast
		setSpriteCasts();
	}

	return true;
}

bool Score::readOneFrame() {
	uint16 channelSize;
	uint16 channelOffset;

	if (_framesStream->pos() - _frameDataOffset >= _framesStreamSize || _framesStream->eos())
		return false;

	uint16 frameSize = _framesStream->readUint16();
	debugC(4, kDebugLoading, "  pos: 0x%x frameSize: %d (0x%x) streamSize: %d", (uint32)(_framesStream->pos() - 2)	, frameSize, frameSize, _framesStreamSize);
	assert(frameSize < _framesStreamSize);

	debugC(3, kDebugLoading, "++++++++++ score load frame %d (frameSize %d) saveOffset", _curFrameNumber, frameSize);
	if (debugChannelSet(8, kDebugLoading)) {
		_framesStream->hexdump(MAX(0, frameSize - 2));
	}
	if (frameSize > 0) {
		frameSize -= 2;

		while (frameSize != 0) {

			if (_version < kFileVer400) {
				channelSize = _framesStream->readByte() * 2;
				channelOffset = _framesStream->readByte() * 2;
				frameSize -= channelSize + 2;
			} else {
				channelSize = _framesStream->readUint16();
				channelOffset = _framesStream->readUint16();
				frameSize -= channelSize + 4;
			}

			_currentFrame->readChannel(*_framesStream, channelOffset, channelSize, _version);
		}

		if (debugChannelSet(9, kDebugLoading)) {
			debugC(9, kDebugLoading, "%s", _currentFrame->formatChannelInfo().c_str());
		}

		debugC(8, kDebugLoading, "Score::readOneFrame(): Frame %d actionId: %s", _curFrameNumber, _currentFrame->_mainChannels.actionId.asString().c_str());
		return true;
	} else {
		warning("Score::readOneFrame(): Zero sized frame!? exiting loop until we know what to do with the tags that follow.");
	}

	return false; // Error in loading frame
}

Frame *Score::getFrameData(int frameNum){
	// This function is for previewing selected frame,
	// It doesn't make any changes to current render state
	// In case of any problem, it returns nullptr
	// Be sure to delete this frame after use

	// Backup variables
	const int tempFrameNumber = _curFrameNumber;
	const int64 tempPos = _framesStream ? _framesStream->pos() : 0;
	Frame *tempFrame = _currentFrame;

	// The frames are differences to the one before, a new one needs all from the start
	_curFrameNumber = frameNum;
	_currentFrame = new Frame(this, _numChannelsDisplayed);
	const bool isFrameRead = loadFrame(frameNum, true);
	Frame *frame = _currentFrame;

	_currentFrame = tempFrame;
	_curFrameNumber = tempFrameNumber;
	if (_framesStream)
		_framesStream->seek(tempPos);

	if (isFrameRead)
		return frame;

	delete frame;
	return nullptr;
}

void Score::setSpriteCasts() {
	// Update sprite cache of cast pointers/info
	for (uint16 j = 0; j < _currentFrame->_sprites.size(); j++) {
		_currentFrame->_sprites[j]->setCast(_currentFrame->_sprites[j]->_castId, !_currentFrame->_sprites[j]->_stretch);

		debugC(8, kDebugLoading, "Score::setSpriteCasts(): Frame: 0 Channel: %d castId: %s type: %d (%s)",
			 j, _currentFrame->_sprites[j]->_castId.asString().c_str(), _currentFrame->_sprites[j]->_spriteType,
			spriteType2str(_currentFrame->_sprites[j]->_spriteType));
	}

	if (_channels.size() == 0) {
		for (uint i = 0; i < _currentFrame->_sprites.size(); i++) {
			_channels.push_back(new Channel(this, _currentFrame->_sprites[i], i));
		}
	}

	applyActionKinds();
}

void Score::applyActionKinds() {
	if (_actionKinds.empty())
		return;

	// Before D4 the script of a sprite makes it editable or moveable, also if it is a puppet
	for (uint i = 0; i < _currentFrame->_sprites.size(); i++) {
		Sprite *sprite = _currentFrame->_sprites[i];
		const byte kind = _actionKinds.getValOrDefault(sprite->_scriptId.member);
		sprite->_editable = kind == 2;
		sprite->_moveable = kind == 5;
		sprite->_copyBackMask |= kSCBMoveable;
		if (i < _channels.size() && _channels[i]->_sprite->_puppet) {
			_channels[i]->_sprite->_editable = sprite->_editable;
			_channels[i]->_sprite->_moveable = sprite->_moveable;
		}
	}
}

static Common::Array<Label> readLabels(Common::SeekableReadStreamEndian &stream, Cast *cast) {
	Common::Array<Label> result;
	uint16 count = stream.readUint16() + 1;
	uint32 offset = count * 4 + 2;

	uint16 frame = stream.readUint16();
	uint32 stringPos = stream.readUint16() + offset;

	for (uint16 i = 1; i < count; i++) {
		uint16 nextFrame = stream.readUint16();
		uint32 nextStringPos = stream.readUint16() + offset;
		uint32 streamPos = stream.pos();

		stream.seek(stringPos);
		Common::String label;
		Common::String comment = "";
		char ch;

		uint32 j = stringPos;
		// handle label
		while (j < nextStringPos) {
			j++;
			ch = stream.readByte();
			if (ch == '\r')
				break;
			label += ch;
		}
		// handle label comments
		while (j < nextStringPos) {
			j++;
			ch = stream.readByte();
			if (ch == '\r')
				ch = '\n';
			comment += ch;
		}

		label = cast->decodeString(label).encode(Common::kUtf8);

		result.push_back(Label(label, frame, comment));
		stream.seek(streamPos);

		frame = nextFrame;
		stringPos = nextStringPos;
	}
	return result;
}

void Score::loadLabels(Common::SeekableReadStreamEndian &stream) {
	if (debugChannelSet(5, kDebugLoading)) {
		debug("Score::loadLabels()");
		stream.hexdump(stream.size());
	}

	_labels = new Common::SortedArray<Label *>(compareLabels);
	for (auto &it : readLabels(stream, _movie->getCast()))
		_labels->insert(new Label(it));

	debugC(2, kDebugLoading, "****** Loading labels");
	for (auto &j : *_labels) {
		debugC(2, kDebugLoading, "Frame %d, Label '%s', Comment '%s'", j->number, utf8ToPrintable(j->name).c_str(), j->comment.c_str());
	}
}

int Score::compareLabels(const void *a, const void *b) {
	return ((const Label *)a)->number - ((const Label *)b)->number;
}

void Score::loadFrameTimes(Common::SeekableReadStreamEndian &stream) {
	uint32 count = stream.readUint32();
	stream.skip(8); // time of the start, loop, state of the recording
	_frameTimes.clear();
	while (_frameTimes.size() < count && stream.pos() + 2 <= stream.size())
		_frameTimes.push_back(stream.readUint16());
}

// They have the same format as the labels, with channels in place of frames
void Score::loadChannelNames(Common::SeekableReadStreamEndian &stream) {
	for (auto &it : readLabels(stream, _movie->getCast())) {
		debugC(2, kDebugLoading, "Channel %d, Name '%s'", it.number, utf8ToPrintable(it.name).c_str());
		_channelNames[it.number] = it.name;
	}
}

int Score::getChannelByName(const Common::String &name) const {
	int result = 0;
	for (auto &it : _channelNames) {
		if (it._value.equalsIgnoreCase(name) && (!result || it._key < result))
			result = it._key;
	}
	return result;
}

int Score::getSpriteByName(const Common::String &name) const {
	for (uint i = 1; _currentFrame && i < _currentFrame->_sprites.size(); i++) {
		if (_currentFrame->_sprites[i]->_spriteInfo.name.equalsIgnoreCase(name))
			return i;
	}
	return 0;
}

void Score::loadActions(Common::SeekableReadStreamEndian &stream) {
	debugC(2, kDebugLoading, "****** Loading Actions VWAC");

	uint16 count = stream.readUint16() + 1;
	uint32 offset = count * 4 + 2;

	byte id = stream.readByte();

	byte subId = stream.readByte();	// The kind of the script: 1 runs on a click, 2 editableText, 3 pause, 5 moveableSprite
	uint32 stringPos = stream.readUint16() + offset;

	for (uint16 i = 1; i <= count; i++) {
		uint16 nextId = stream.readByte();
		byte nextSubId = stream.readByte();
		uint32 nextStringPos = stream.readUint16() + offset;
		uint32 streamPos = stream.pos();

		stream.seek(stringPos);

		Common::String script = stream.readString(0, nextStringPos - stringPos);
		_actions[i] = _movie->getCast()->decodeString(script).encode(Common::kUtf8);
		_actionKinds[i] = subId;

		debugC(3, kDebugLoading, "Action index: %d id: %d nextId: %d subId: %d, code: %s", i, id, nextId, subId, _actions[i].c_str());

		stream.seek(streamPos);

		id = nextId;
		subId = nextSubId;
		stringPos = nextStringPos;

		if ((int32)stringPos == stream.size())
			break;
	}

	compileActions();
	applyActionKinds();	// The first frame is loaded already
}

void Score::compileActions() {
	for (auto &j : _actions) {
		if (!j._value.empty()) {
			if (ConfMan.getBool("dump_scripts"))
				_movie->getCast()->dumpScript(j._value.c_str(), kScoreScript, j._key);

			_movie->getMainLingoArch()->addCode(j._value, kScoreScript, j._key, nullptr, kLPPTrimGarbage);
		}
	}
}

Common::String Score::formatChannelInfo() {
	Frame &frame = *_currentFrame;
	Common::String result;
	CastMemberID defaultPalette = _vm->getCurrentMovie()->_defaultPalette;
	result += Common::String::format("TMPO:   tempo: %d, skipFrameFlag: %d, blend: %d, currentFPS: %d\n",
		frame._mainChannels.tempo, frame._mainChannels.skipFrameFlag, frame._mainChannels.blend, _currentFrameRate);
	if (!frame._mainChannels.palette.paletteId.isNull()) {
		result += Common::String::format("PAL:    paletteId: %s, firstColor: %d, lastColor: %d, flags: %d, cycleCount: %d, speed: %d, frameCount: %d, fade: %d, delay: %d, style: %d, currentId: %s, defaultId: %s\n",
			frame._mainChannels.palette.paletteId.asString().c_str(), frame._mainChannels.palette.firstColor, frame._mainChannels.palette.lastColor, frame._mainChannels.palette.flags,
			frame._mainChannels.palette.cycleCount, frame._mainChannels.palette.speed, frame._mainChannels.palette.frameCount,
			frame._mainChannels.palette.fade, frame._mainChannels.palette.delay, frame._mainChannels.palette.style, _vm->_lastPalette.asString().c_str(), defaultPalette.asString().c_str());
	} else {
		result += Common::String::format("PAL:    paletteId: 000, currentId: %s, defaultId: %s\n", _vm->_lastPalette.asString().c_str(), defaultPalette.asString().c_str());
	}
	result += Common::String::format("TRAN:   transType: %d, transDuration: %d, transChunkSize: %d\n",
		frame._mainChannels.transType, frame._mainChannels.transDuration, frame._mainChannels.transChunkSize);
	result += Common::String::format("SND: 1  sound1: %d, soundType1: %d\n", frame._mainChannels.sound1.member, frame._mainChannels.soundType1);
	result += Common::String::format("SND: 2  sound2: %d, soundType2: %d\n", frame._mainChannels.sound2.member, frame._mainChannels.soundType2);
	result += Common::String::format("LSCR:   actionId: %s\n", frame._mainChannels.actionId.asString().c_str());

	bool skipped = false;

	for (int i = 0; (i < frame._numChannels && ((i + 1) < (int)_channels.size())); i++) {
		Channel &channel = *_channels[i + 1];
		Sprite &sprite = *channel._sprite;
		if (sprite._castId.member) {
			result += Common::String::format("CH: %-3d - %s\n", i + 1, channel.formatInfo().c_str());
			if (!sprite._behaviors.empty()) {
				result += Common::String::format("        behaviours: ");
				for (auto &it : sprite._behaviors) {
					result += Common::String::format("(%s), ", it.toString().c_str());
				}
				result += Common::String::format("\n");
			}

			skipped = false;
		} else {
			if (i == frame._numChannels - 1 || (i > 0 && _channels[i]->_sprite->_castId.member)) {
				result += Common::String::format("CH: %-3d - [sprite: castId: 000]\n", i + 1);
			} else {
				if (!skipped) {
					result += "...\n";
					skipped = true;
				}
			}
		}
	}

	return result;

}

// Serializes the D6+ VWSC wrapper: 12-byte header, sprite-detail offset
// index, entry 0 (the frames stream, re-serialized as one full frame
// followed by channel deltas) and the remaining detail entries copied
// from the retained stream. Returns false when the loaded index isn't
// usable (the caller then keeps the original bytes).
bool Score::buildD6Score(Common::MemoryWriteStreamDynamic &out) {
	// The detail offsets include the trailing end-of-data sentinel
	if (!_framesStream || !_spriteDetailIndexValid || _spriteDetailOffsets.size() < 2 || _scoreCache.empty())
		return false;

	// Validate the retained offsets: monotonic and within the stream
	for (uint i = 1; i < _spriteDetailOffsets.size(); i++)
		if (_spriteDetailOffsets[i] < _spriteDetailOffsets[i - 1] || _spriteDetailOffsets[i] > (uint32)_framesStream->size())
			return false;

	uint32 channelSize, mainChannelSize;
	if (_version >= kFileVer600 && _version < kFileVer700) {
		channelSize = kSprChannelSizeD6;
		mainChannelSize = kMainChannelSizeD6;
	} else if (_version >= kFileVer700 && _version < kFileVer1000) {
		channelSize = kSprChannelSizeD7;
		mainChannelSize = kMainChannelSizeD7;
	} else {
		return false;
	}

	uint32 numEntries = _spriteDetailOffsets.size() - 1;

	// Serialize each frame's channels; emit a full first frame, then only
	// the channels that changed (the chunk format readOneFrame() consumes)
	Common::MemoryWriteStreamDynamic frames(DisposeAfterUse::YES);
	Common::Array<byte> prev;
	for (uint f = 0; f < _scoreCache.size(); f++) {
		Frame &frame = *_scoreCache[f];
		uint numSprites = frame._sprites.size();

		// Serialize the frame's whole channel buffer
		Common::MemoryWriteStreamDynamic cur(DisposeAfterUse::YES);
		frame.writeMainChannels(&cur, _version);
		for (uint ch = 1; ch < numSprites; ch++) {
			if (_version < kFileVer700)
				writeSpriteDataD6(&cur, *frame._sprites[ch]);
			else
				writeSpriteDataD7(&cur, *frame._sprites[ch]);
		}

		// The chunk offsets below assume exactly this layout; a mismatch
		// means a channel writer is out of sync with its reader
		if ((uint32)cur.size() != mainChannelSize + (numSprites - 1) * channelSize) {
			warning("Score::buildD6Score(): channel buffer is %d bytes, expected %d; falling back",
				(int)cur.size(), mainChannelSize + (numSprites - 1) * channelSize);
			return false;
		}

		// Collect the chunks that differ from the previous frame
		struct Chunk { uint32 offset, size; };
		Common::Array<Chunk> chunks;
		const byte *data = cur.getData();
		if (prev.empty()) {
			chunks.push_back({0, (uint32)cur.size()});
		} else {
			for (uint ch = 0; ch < numSprites; ch++) {
				uint32 off = ch ? mainChannelSize + (ch - 1) * channelSize : 0;
				uint32 size = ch ? channelSize : mainChannelSize;
				if (off + size > (uint32)cur.size() || off + size > prev.size() ||
						memcmp(data + off, prev.data() + off, size))
					chunks.push_back({off, size});
			}
		}

		uint32 frameSize = 2;
		for (auto &c : chunks)
			frameSize += 4 + c.size;
		// All the on-disk fields are 16-bit
		if (frameSize > 0xFFFF || (chunks.size() && chunks[chunks.size() - 1].offset > 0xFFFF))
			return false;
		frames.writeUint16BE(frameSize);
		for (auto &c : chunks) {
			frames.writeUint16BE(c.size);
			frames.writeUint16BE(c.offset);
			frames.write(data + c.offset, c.size);
		}

		prev.resize(cur.size());
		memcpy(prev.data(), data, cur.size());
	}

	// entry 0 = 20-byte frames header + the frame data
	uint32 entry0Size = 20 + frames.size();

	Common::Array<uint32> offsets(numEntries + 1);
	offsets[0] = 0;
	offsets[1] = entry0Size;
	for (uint i = 1; i < numEntries; i++)
		offsets[i + 1] = offsets[i] + (_spriteDetailOffsets[i + 1] - _spriteDetailOffsets[i]);

	uint32 dataLen = offsets[numEntries];
	uint32 total = 12 + 12 + (numEntries + 1) * 4 + dataLen;

	out.writeUint32BE(total);
	out.writeSint32BE(_scoreWrapperVer);
	out.writeUint32BE(12);					// the index follows this header

	out.writeSint32BE(numEntries);
	out.writeSint32BE(numEntries + 1);
	out.writeUint32BE(dataLen);
	for (uint i = 0; i <= numEntries; i++)
		out.writeUint32BE(offsets[i]);

	out.writeUint32BE(entry0Size);
	out.writeSint32BE(20);					// frame data follows this header
	out.writeUint32BE(_scoreCache.size());	// the loader recomputes this anyway
	out.writeUint16BE(_framesVersion);
	out.writeUint16BE(_spriteRecordSize);
	out.writeUint16BE(_numChannels);
	out.writeUint16BE(_numChannelsDisplayed);
	out.write(frames.getData(), frames.size());

	// The remaining detail entries (sprite info, behaviors, names) can't
	// change at runtime; copy them from the retained stream
	for (uint i = 1; i < numEntries; i++) {
		uint32 size = _spriteDetailOffsets[i + 1] - _spriteDetailOffsets[i];
		if (!size)
			continue;
		byte *buf = (byte *)malloc(size);
		_framesStream->seek(_spriteDetailOffsets[i], SEEK_SET);
		if (_framesStream->read(buf, size) != size) {
			free(buf);
			return false;
		}
		out.write(buf, size);
		free(buf);
	}

	return true;
}

void Score::writeVWSCResource(Common::SeekableWriteStream *writeStream, uint32 offset) {
	uint32 channelSize = 0;
	uint32 mainChannelSize = 0;
	if (_version >= kFileVer400 && _version < kFileVer500) {
		channelSize = kSprChannelSizeD4;
		mainChannelSize = kMainChannelSizeD4;
	} else if (_version >= kFileVer500 && _version < kFileVer600) {
		channelSize = kSprChannelSizeD5;
		mainChannelSize = kMainChannelSizeD5;
	} else if (_version >= kFileVer600 && _version < kFileVer1000) {
		Common::MemoryWriteStreamDynamic buf(DisposeAfterUse::YES);
		if (!buildD6Score(buf)) {
			warning("Score::writeVWSCResource: Could not serialize the D6+ score");
			return;
		}
		writeStream->seek(offset);
		writeStream->writeUint32LE(MKTAG('V', 'W', 'S', 'C'));
		writeStream->writeUint32LE(buf.size());
		writeStream->write(buf.getData(), buf.size());
		return;
	} else {
		warning("Score::writeVWSCResource: Writing this Director version is not supported yet");
		return;
	}

	writeStream->seek(offset);

	uint32 scoreSize = getVWSCResourceSize();

	writeStream->writeUint32LE(MKTAG('V', 'W', 'S', 'C'));
	writeStream->writeUint32LE(scoreSize);

	// The format of a score is similar to that of FilmLoopCastMember, or rather its vice-verca
	writeStream->writeUint32BE(scoreSize);

	// Headers
	writeStream->writeUint32BE(0);		// frame10Offset
	writeStream->writeUint32BE(0);		// numOfFrames
	writeStream->writeUint16BE(_framesVersion);
	writeStream->writeUint16BE(_spriteRecordSize);
	writeStream->writeUint16BE(_numChannels);

	writeStream->writeUint16BE(_numChannelsDisplayed);		// Ignored while loading before version 13

	// until there are no more frames
		// size of the frame ->
		// until there are no more channels in the frame
			// width of message (One chunk of data) (This is the size of data for the sprite that needs to be read) ->
			// order of message (this order tells us the channel we're reading) ->
			// 1-20 bytes of Sprite data

	for (uint it = 0; it < _scoreCache.size(); it ++) {
		Frame frame = *(_scoreCache[it]);

		// The frame._sprites had an empty 0th index
		writeStream->writeUint16BE((mainChannelSize + 4) + (frame._sprites.size() - 1) * (channelSize + 4) + 2);		// frameSize

		// It's not necessary to make this code this modular, but for the sake of paralleling loading code
		// dividing this writing function into different parts
		// writeFrame is parallel to the combination of (loadFrame() and readOneFrame())
		writeFrame(writeStream, frame, channelSize, mainChannelSize);
	}
}

void Score::writeFrame(Common::SeekableWriteStream *writeStream, Frame frame, uint32 channelSize, uint32 mainChannelSize) {
	// The first sprite is the main channel
	writeStream->writeUint16BE(mainChannelSize);
	// the offset for the main channel should be 0 since we're writing all the 40/48 bytes
	writeStream->writeUint16BE(0);
	frame.writeMainChannels(writeStream, _version);

	for (uint it = 1; it < frame._sprites.size(); it++) {
		Sprite sprite = *(frame._sprites[it]);

		writeStream->writeUint16BE(channelSize);
		writeStream->writeUint16BE(((it - 1) * channelSize) + mainChannelSize);

		if (_version >= kFileVer400 && _version < kFileVer500) {
			writeSpriteDataD4(writeStream, sprite);
		} else if (_version >= kFileVer500 && _version < kFileVer600) {
			writeSpriteDataD5(writeStream, sprite);
		} else if (_version >= kFileVer600 && _version < kFileVer700) {
			writeSpriteDataD6(writeStream, sprite);
		} else if (_version >= kFileVer700 && _version < kFileVer1000) {
			writeSpriteDataD7(writeStream, sprite);
		}
	}
}

uint32 Score::getVWSCResourceSize() {
	uint32 channelSize = 0;
	uint32 mainChannelSize = 0;
	if (_version >= kFileVer400 && _version < kFileVer500) {
		channelSize = kSprChannelSizeD4;
		mainChannelSize = kMainChannelSizeD4;
	} else if (_version >= kFileVer500 && _version < kFileVer600) {
		channelSize = kSprChannelSizeD5;
		mainChannelSize = kMainChannelSizeD5;
	} else if (_version >= kFileVer600 && _version < kFileVer1000) {
		Common::MemoryWriteStreamDynamic buf(DisposeAfterUse::YES);
		if (!buildD6Score(buf))
			return 0;	// keep the original bytes
		return buf.size();
	} else {
		warning("Score::getVWSCResourceSize: Director version unsupported");
		return 0;
	}

	uint32 framesSize = 0;
	for (Frame *frame : _scoreCache) {
		// Frame size
		framesSize += 2;

		framesSize += (2 + 2 + mainChannelSize);
		for (uint it = 1; it < frame->_sprites.size(); it++) {
			// message width: 2 bytes
			// order: 2 bytes
			// Sprite data: 20 bytes
			framesSize += 2 + 2 + channelSize;
		}
	}
	// _firstFramePosition is the header size
	// header + frames (main channel + sprite channels) (20 bytes)
	return _firstFramePosition + framesSize;
}

Common::MemoryReadStreamEndian *Score::getSpriteDetailsStream(int spriteIdx) {
	Common::MemoryReadStreamEndian *stream = nullptr;

	if (!_framesStream || _spriteDetailOffsets.size() == 0)
		return nullptr;

	if (spriteIdx >= 0 && spriteIdx < (int)_spriteDetailOffsets.size() - 1) {
		uint32 size = _spriteDetailOffsets[spriteIdx + 1] - _spriteDetailOffsets[spriteIdx];

		_spriteDetailAccessed[spriteIdx] = true;

		if (!size)
			return nullptr;

		byte *data = (byte *)malloc(size);
		_framesStream->seek(_spriteDetailOffsets[spriteIdx], SEEK_SET);
		_framesStream->read(data, size);
		stream = new Common::MemoryReadStreamEndian(data, size, _framesStream->isBE(), DisposeAfterUse::YES);
	}

	return stream;
}

} // End of namespace Director
