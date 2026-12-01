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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "engines/nancy/cursor.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/input.h"
#include "engines/nancy/nancy.h"
#include "engines/nancy/resource/resource.h"
#include "engines/nancy/sound.h"
#include "engines/nancy/util.h"
#include "engines/nancy/resource/video.h"

#include "engines/nancy/action/secondarymovie.h"
#include "engines/nancy/state/scene.h"
#include "engines/nancy/ui/ndui/manager.h"

#include "common/random.h"
#include "common/serializer.h"
#include "common/system.h"

#include "video/bink_decoder.h"

namespace Nancy {
namespace Action {

PlaySecondaryMovie::PlaySecondaryMovie(MovieType movieType)
		: RenderActionRecord(8), _movieType(movieType) {
	if (isRandom()) {
		NancySceneState.notifyRandomMovieARLoaded();
	}
}


PlaySecondaryMovie::~PlaySecondaryMovie() {
	if (NancySceneState.getActiveMovie() == this) {
		NancySceneState.setActiveMovie(nullptr);
	}

	if (_playerCursorAllowed == kNoPlayerCursorAllowed) {
		g_nancy->setMouseEnabled(true);
	}

	setUIMouseLocked(false);
}

// The UI panels get no mouse input while a Nancy18 random movie that asks for it is on
// screen. One whose dependencies stopped holding is gone, and gives the UI back, like
// the talking animations of Nancy18 scene 1301 that end with the line.
void PlaySecondaryMovie::setUIMouseLocked(bool isLocked) {
	UI::NDUI::Manager *ndui = NancySceneState.getNDUI();
	if (!ndui || isLocked == _hasLockedUIMouse) {
		return;
	}

	if (isLocked) {
		ndui->lockMouseInput();
	} else {
		ndui->unlockMouseInput();
	}

	_hasLockedUIMouse = isLocked;
}

bool PlaySecondaryMovie::survivesSceneChange(bool nextSceneIsNoArt) const {
	// A NO_ART_SCENE keeps every movie on screen: conversations that play the
	// character's animation in one scene and show their reply options in a
	// videoless one rely on it, so the character stays put instead of vanishing
	// as the options come up.
	if (nextSceneIsNoArt) {
		return true;
	}

	// Nancy11's random movies can be ambient loops that intentionally keep
	// playing across scene changes. Nancy13's per-character reaction movies
	// (AR 42) are scene-local: they must stop when their scene is left, and are
	// reloaded if it's re-entered.
	return isRandom() && g_nancy->getGameType() < kGameTypeNancy13 && !_isDone && !_randomStopRequested;
}

const PlaySecondaryMovie::InteractiveSet *PlaySecondaryMovie::getInteractiveSet(int32 setID) const {
	for (const InteractiveSet &set : _interactiveSets) {
		if (set.setID == setID) {
			return &set;
		}
	}

	return nullptr;
}

void PlaySecondaryMovie::handleInteractiveInput(NancyInput &input) {
	if (_state != kRun) {
		return;
	}

	int curFrame = _decoder.getCurFrame();
	if (curFrame < 0) {
		return;
	}

	for (const InteractiveFrame &frame : _interactiveVideo.frames) {
		if (frame.frameID != curFrame) {
			continue;
		}

		for (const InteractiveHotspot &hotspot : frame.hotspots) {
			if (!NancySceneState.getViewport().convertViewportToScreen(hotspot.hotspot).contains(input.mousePos)) {
				continue;
			}

			// The set the hotspot belongs to describes what it does; hotspots
			// carry their own flag and cursor in Nancy10 and earlier instead.
			const InteractiveSet *set = getInteractiveSet(hotspot.setID);
			if (!set) {
				return;
			}

			g_nancy->_cursor->setCursorType((CursorManager::CursorType)set->cursorID, true);

			if (input.input & NancyInput::kLeftMouseButtonUp) {
				NancySceneState.setEventFlag(set->flagDesc);
			}

			return;
		}

		return;
	}
}

void PlaySecondaryMovie::handleInput(NancyInput &input) {
	if (_movieType == kInteractiveMovie) {
		handleInteractiveInput(input);
		return;
	}

	// The mouse is hit-tested against the movie's own box whether or not the
	// record is clickable, since the sequence chain reacts to hovering on its
	// own (Nancy14 characters turn toward the player that way, Nancy13 ones
	// play their recognition movie).
	//
	// A character that names a conversation scene is clickable on top of that;
	// its hover cursor is applied by ActionManager via getHoverCursor().
	_isHovered = _isVisible &&
		NancySceneState.getViewport().convertViewportToScreen(_screenPosition).contains(input.mousePos);

	if (_talkSceneID == kNoScene) {
		return;
	}

	if (_isHovered && (input.input & NancyInput::kLeftMouseButtonUp)) {
		input.eatMouseInput();
		SceneChangeDescription desc;
		desc.sceneID = _talkSceneID;
		NancySceneState.changeScene(desc);
	}
}

CursorManager::CursorType PlaySecondaryMovie::getHoverCursor() const {
	// The character's own cursor type (a raw cursor id) comes from the chunk;
	// cursorSetFromScript() routes it through the raw-slot path. Records that
	// don't name one keep the generic hotspot cursor.
	return _talkCursorType >= 0 ? (CursorManager::CursorType)_talkCursorType : CursorManager::kHotspot;
}

void PlaySecondaryMovie::readRandomSequence(Common::Serializer &ser, RandomSequence &seq) {
	readFilename(ser, seq.name);
	ser.syncAsSint16LE(seq.pauseFlag, kGameTypeNancy18);
	ser.syncAsUint16LE(seq.startFrame);
	ser.syncAsUint16LE(seq.lastFrame);
	ser.syncAsSint32LE(seq.minPauseMs);
	ser.syncAsSint32LE(seq.maxPauseMs);

	if (g_nancy->getGameType() >= kGameTypeNancy13) {
		// Percent (0-100) chance to stay on this sequence and pause, rather
		// than transition to one of the next sequences.
		byte pauseChance = 0;
		ser.syncAsByte(pauseChance);
		seq.stayWeight = pauseChance;
	} else {
		ser.syncAsUint16LE(seq.stayWeight);
	}

	uint16 nextCount = 0;
	ser.syncAsUint16LE(nextCount);

	seq.nextSequences.resize(nextCount);
	for (uint i = 0; i < nextCount; ++i) {
		NextSequenceRef &next = seq.nextSequences[i];
		readFilename(ser, next.name);

		// A negative weight isn't a weight at all, but one of the special flags
		// that make this entry the one picked when its condition holds.
		int16 weight = 0;
		ser.syncAsSint16LE(weight);

		switch (weight) {
		case -1:
			next.condition = kNextEqualChance;
			seq.equalChanceNext = true;
			break;
		case -2:
			next.condition = kNextIfHovered;
			break;
		case -3:
			next.condition = kNextIfNotHovered;
			break;
		case -4:
			next.condition = kNextIfChannel13Playing;
			break;
		case -5:
			next.condition = kNextIfChannel12Playing;
			break;
		case -6:
			next.condition = kNextIfCommanded;
			break;
		default:
			next.weight = weight;
			break;
		}
	}
}

void PlaySecondaryMovie::readSecondaryRandomMovie(Common::Serializer &ser, RandomSequence &seq) {
	// Nancy13's random-movie chunk carries one extra "secondary" movie record
	// (a character's recognition animation) between the sequence list and the
	// hotspot list: a name + 5 uint16 + a next-list. The 4th uint16 is the scene
	// to open when the character is clicked (its conversation); 9999 means the
	// character isn't clickable. The whole record must be consumed here or the
	// hotspot list below misaligns.
	readFilename(ser, seq.name);
	ser.syncAsUint16LE(seq.startFrame);
	ser.syncAsUint16LE(seq.lastFrame);
	ser.syncAsSint16LE(_talkCursorType);	// hover cursor for the character
	ser.syncAsUint16LE(_talkSceneID);
	ser.skip(2);	// conversation frameID (0 in known data)

	uint16 nextCount = 0;
	ser.syncAsUint16LE(nextCount);
	seq.nextSequences.resize(nextCount);
	for (uint i = 0; i < nextCount; ++i) {
		readFilename(ser, seq.nextSequences[i].name);
		ser.syncAsUint16LE(seq.nextSequences[i].weight);
	}
}

void PlaySecondaryMovie::readRandomMovieData(Common::Serializer &ser, Common::SeekableReadStream &stream) {
	readFilename(ser, _startingSequenceName);
	ser.syncAsUint16LE(_randomPlayerCursorAllowed);

	uint16 sequenceCount = 0, hotspotCount = 0;

	if (g_nancy->getGameType() >= kGameTypeNancy13) {
		// Nancy13 replaced the inline hotspot count with two header fields (a
		// flag tested against 1, and a u16); the hotspot list is now length-
		// prefixed after the sequences instead.
		ser.skip(2);
		ser.skip(2);
		ser.syncAsUint16LE(sequenceCount);
	} else {
		ser.syncAsUint16LE(sequenceCount);
		ser.syncAsUint16LE(hotspotCount);
	}

	_sequences.resize(sequenceCount);
	for (uint i = 0; i < sequenceCount; ++i) {
		readRandomSequence(ser, _sequences[i]);
	}

	if (g_nancy->getGameType() >= kGameTypeNancy13) {
		readSecondaryRandomMovie(ser, _secondaryMovie);
		ser.syncAsUint16LE(hotspotCount);
	}

	_videoDescs.resize(hotspotCount);
	for (uint i = 0; i < hotspotCount; ++i) {
		_videoDescs[i].readData(stream);
	}

	applyStartingRandomSequence();
}

// Nancy14+ random-movie layout (verified byte-identical in Nancy14 and Nancy15).
// The header grew to mirror the non-random AR (videoFormat / visibility / cursor
// / sceneID / frameID, plus two currently unmapped u16s and a per-movie volume
// byte). The sequence records are unchanged. The tail is a blt-descriptor list
// for the main movie, then the name of a foreground mask image and its own
// blt-descriptor list, in place of Nancy13's secondaryMovie record + hotspot
// list.
void PlaySecondaryMovie::readRandomMovieDataNancy14(Common::Serializer &ser, Common::SeekableReadStream &stream) {
	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		readFilename(ser, _playlistName);
	}

	readFilename(ser, _startingSequenceName);

	// Nancy17 dropped the video format
	ser.syncAsUint16LE(_videoFormat, 0, kGameTypeNancy16);
	_videoFormat = kLargeVideoFormat;
	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		ser.syncAsUint16LE(_z);
	} else {
		ser.skip(2);	// Visibility frame ID; ScummVM drives visibility from the videoDescs
	}
	ser.syncAsUint16LE(_randomPlayerCursorAllowed);
	ser.skip(2);	// Event flag gating the roll for a next sequence; -1 = always roll
	// Talkable character: the cursor shown while the mouse is over it, and the
	// conversation scene a click opens. -1 / kNoScene mean the record carries
	// neither, i.e. the character isn't clickable.
	ser.syncAsSint16LE(_talkCursorType);
	ser.syncAsUint16LE(_talkSceneID);
	ser.skip(2);	// Conversation frame ID (0 in known data)

	if (g_nancy->getGameType() >= kGameTypeNancy17 && _talkSceneID == kNoSceneNancy17) {
		_talkSceneID = kNoScene;
	}

	ser.syncAsByte(_movieVolume);
	_movieVolume = MIN<byte>(_movieVolume, 100);

	uint16 sequenceCount = 0;
	ser.syncAsUint16LE(sequenceCount);
	_sequences.resize(sequenceCount);
	for (uint i = 0; i < sequenceCount; ++i) {
		readRandomSequence(ser, _sequences[i]);
	}

	// Main movie blt/hotspot descriptors.
	uint16 numVideoDescs = 0;
	ser.syncAsUint16LE(numVideoDescs);
	_videoDescs.resize(numVideoDescs);
	for (uint i = 0; i < numVideoDescs; ++i) {
		_videoDescs[i].readData(stream);
	}

	// Foreground mask: the name of an image, followed by the blt descriptors
	// that place it over the movie for each background frame. Dropped in Nancy16.
	if (g_nancy->getGameType() <= kGameTypeNancy15) {
		readFilename(ser, _maskName);
		uint16 numMaskDescs = 0;
		ser.syncAsUint16LE(numMaskDescs);
		_maskDescs.resize(numMaskDescs);
		for (uint i = 0; i < numMaskDescs; ++i) {
			_maskDescs[i].readData(stream);
		}
	}

	applyStartingRandomSequence();
}

void PlaySecondaryMovie::applyStartingRandomSequence() {
	// "RandomMovie" ("random_movie" from Nancy16 on) picks any sequence; otherwise look up by name.
	if (!_sequences.empty()) {
		int startIdx = -1;
		if (_startingSequenceName == "RandomMovie" || _startingSequenceName.equalsIgnoreCase("random_movie")) {
			startIdx = g_nancy->_randomSource->getRandomNumber(_sequences.size() - 1);
		} else {
			for (uint i = 0; i < _sequences.size(); ++i) {
				if (_sequences[i].name.toString() == _startingSequenceName) {
					startIdx = (int)i;
					break;
				}
			}
			if (startIdx < 0) {
				warning("PlayRandomMovie: starting sequence \"%s\" is not part of this AR",
					_startingSequenceName.c_str());
			}
		}

		if (startIdx >= 0) {
			const RandomSequence &src = _sequences[startIdx];
			_activeSequenceIndex = startIdx;
			_videoName = src.name;
			_firstFrame = src.startFrame;
			_lastFrame = src.lastFrame;
			_videoFormat = kLargeVideoFormat;
			_videoSceneChange = kMovieNoSceneChange;
			// In Nancy18 a random movie doesn't take the cursor away from the scene,
			// only from the panels of the UI
			if (g_nancy->getGameType() >= kGameTypeNancy18) {
				_playerCursorAllowed = kPlayerCursorAllowed;
				_locksUIMouse = _randomPlayerCursorAllowed == kNoPlayerCursorAllowed;
			} else {
				_playerCursorAllowed = (byte)_randomPlayerCursorAllowed;
			}
			_playDirection = kPlayMovieForward;
		}
	}

	_sound.name = "NO SOUND";
}

bool PlaySecondaryMovie::activateRandomSequence(int index) {
	if (index < 0 || index >= (int)_sequences.size()) {
		return false;
	}

	const RandomSequence &src = _sequences[index];
	_activeSequenceIndex = index;

	// A commanded movie is done with once it starts
	if (!_commandedSequences.empty() && src.name == _commandedSequences[0]) {
		_commandedSequences.remove_at(0);
	}

	_videoName = src.name;
	_firstFrame = src.startFrame;
	_lastFrame = src.lastFrame;

	if (!_decoder.loadFile(_videoName)) {
		warning("PlayRandomMovie: couldn't load %s", _videoName.toString().c_str());
		return false;
	}

	_decoder.setVolume(_movieVolume);

	resolveSentinelFrames();

	_isFinished = false;
	_curViewportFrame = -1;	// force visibility re-evaluation next tick
	return true;
}

bool PlaySecondaryMovie::activateSecondaryMovie() {
	_videoName = _secondaryMovie.name;
	_firstFrame = _secondaryMovie.startFrame;
	_lastFrame = _secondaryMovie.lastFrame;

	if (!_decoder.loadFile(_videoName)) {
		warning("PlayRandomMovie: couldn't load recognition movie %s", _videoName.toString().c_str());
		return false;
	}

	_decoder.setVolume(_movieVolume);

	resolveSentinelFrames();

	_isFinished = false;
	_secondaryRewinding = false;
	_curViewportFrame = -1;
	return true;
}

void PlaySecondaryMovie::beginSecondaryRewind() {
	_secondaryRewinding = true;
	_rewindFrame = _decoder.getCurFrame();
	_rewindLastFrameTime = g_system->getMillis();

	const int frameCount = _decoder.getFrameCount();
	const uint32 durationMs = _decoder.getDuration().msecs();
	_rewindFrameDelay = (frameCount > 0 && durationMs > 0) ? (durationMs / frameCount) : 66;
	_isFinished = false;
}

const Graphics::Surface *PlaySecondaryMovie::updateSecondaryRewind() {
	uint32 now = g_system->getMillis();
	if (now - _rewindLastFrameTime < _rewindFrameDelay) {
		return nullptr;
	}

	_rewindLastFrameTime = now;

	if (_rewindFrame > (int)_firstFrame) {
		--_rewindFrame;
	}

	return _decoder.decodeNextFrame(_rewindFrame);
}

void PlaySecondaryMovie::resolveSentinelFrames() {
	// Random sequences use -1/-2 for the start/last frame to mean "play the
	// movie's own first/last frame". Resolve them now that the decoder (and
	// thus the real frame count) is available.
	if (_firstFrame == 0xFFFF) {
		_firstFrame = 0;
	}
	if (_lastFrame == 0xFFFE || _lastFrame == 0xFFFF) {
		int frameCount = _decoder.getFrameCount();
		_lastFrame = frameCount > 0 ? (uint16)(frameCount - 1) : 0;
	}

	// Nancy17 uses the same values for the frames its flags get set at
	for (FlagAtFrame &frameFlag : _frameFlags) {
		if (frameFlag.frameID == -1) {
			frameFlag.frameID = 0;
		} else if (frameFlag.frameID == -2) {
			frameFlag.frameID = MAX<int>(_decoder.getFrameCount() - 1, 0);
		}
	}
}

void PlaySecondaryMovie::stopRandomNow() {
	if (!isRandom()) {
		return;
	}

	_randomStopRequested = true;

	if (_state == kRun) {
		if (!_isFinished) {
			_decoder.pauseVideo(true);
			_isFinished = true;
		}

		_state = kActionTrigger;
	}
}

void PlaySecondaryMovie::pauseRandom(bool pause) {
	// The decoder counts pause levels, so only follow an actual change.
	if (!isRandom() || _randomPaused == pause) {
		return;
	}

	_randomPaused = pause;
	_decoder.pauseVideo(pause);
}

void PlaySecondaryMovie::playRandomSequence() {
	if (!isRandom() || _sequences.empty()) {
		return;
	}
	int picked = g_nancy->_randomSource->getRandomNumber(_sequences.size() - 1);
	_randomChainState = kRandomPlaying;
	_randomStopRequested = false;
	activateRandomSequence(picked);
}

int PlaySecondaryMovie::beginRandomPause(const RandomSequence &seq) {
	_randomChainState = kRandomPaused;

	_randomPauseFlag = seq.pauseFlag;
	if (_randomPauseFlag != -1) {
		NancySceneState.setEventFlag(_randomPauseFlag, g_nancy->_true);
	}

	// Two of the pause values are sentinels: instead of a duration they hold
	// the sequence on its last frame until the mouse enters or leaves the
	// movie, which is how a character keeps looking at the player for as long
	// as the mouse stays on them.
	if (seq.minPauseMs == -2 || seq.minPauseMs == -3) {
		_randomPauseMode = seq.minPauseMs == -2 ? kPauseUntilHovered : kPauseUntilNotHovered;
		return -1;
	}

	int32 pauseMs = seq.minPauseMs;
	if (seq.maxPauseMs > seq.minPauseMs) {
		pauseMs += g_nancy->_randomSource->getRandomNumber(seq.maxPauseMs - seq.minPauseMs - 1);
	}

	// The movie holds its last frame for the length of the pause
	_randomPauseMode = kPauseTimed;
	_randomPauseEndTime = g_system->getMillis() + (uint32)MAX<int32>(0, pauseMs);
	_decoder.pauseVideo(true);
	return -1;
}

bool PlaySecondaryMovie::randomPauseElapsed() const {
	switch (_randomPauseMode) {
	case kPauseUntilHovered:
		return _isHovered;
	case kPauseUntilNotHovered:
		return !_isHovered;
	default:
		return !_commandedSequences.empty() || g_system->getMillis() >= _randomPauseEndTime;
	}
}

int PlaySecondaryMovie::lookupSequence(const Common::Path &name) const {
	for (uint j = 0; j < _sequences.size(); ++j) {
		if (_sequences[j].name == name) {
			return (int)j;
		}
	}
	warning("PlayRandomMovie: next-sequence \"%s\" not part of this AR", name.toString().c_str());
	return -1;
}

int PlaySecondaryMovie::pickNextSequence() {
	if (_activeSequenceIndex < 0 || _activeSequenceIndex >= (int)_sequences.size()) {
		return -1;
	}

	const RandomSequence &seq = _sequences[_activeSequenceIndex];

	if (seq.nextSequences.empty()) {
		_randomChainState = kRandomPaused;
		_randomPauseMode = kPauseTimed;
		_randomPauseEndTime = g_system->getMillis() + 1000;	// re-check in 1s
		return -1;
	}

	// A commanded movie takes over where the sequence allows it: "commanded_movie" plays
	// it right away, another name is played on the way to it, and "random_movie" leaves
	// the pick to chance
	if (!_commandedSequences.empty()) {
		for (const NextSequenceRef &next : seq.nextSequences) {
			if (next.condition != kNextIfCommanded) {
				continue;
			}

			if (next.name == "random_movie") {
				break;
			}

			return lookupSequence(next.name == "commanded_movie" ? _commandedSequences[0] : next.name);
		}
	}

	// The special-flag entries are tried first, in the order the original uses:
	// the one matching the current hover state, then the sound-gated ones.
	const NextCondition hoverCondition = _isHovered ? kNextIfHovered : kNextIfNotHovered;
	for (const NextSequenceRef &next : seq.nextSequences) {
		if (next.condition == hoverCondition) {
			return lookupSequence(next.name);
		}

		if (next.condition == kNextIfChannel12Playing || next.condition == kNextIfChannel13Playing) {
			warning("PlayRandomMovie: sound-gated next-sequence \"%s\" is not implemented",
				next.name.toString().c_str());
		}
	}

	// Otherwise a percent-weighted pick among the weighted entries, whose
	// weights sum to 100 (or take an equal share each).
	uint numWeighted = 0;
	for (const NextSequenceRef &next : seq.nextSequences) {
		if (next.condition == kNextWeighted || next.condition == kNextEqualChance) {
			++numWeighted;
		}
	}

	if (numWeighted == 0) {
		// Nothing but conditions that don't hold right now. Hold the sequence
		// on its last frame and re-check shortly, since moving the mouse can
		// change the answer.
		_randomChainState = kRandomPaused;
		_randomPauseMode = kPauseTimed;
		_randomPauseEndTime = g_system->getMillis() + 100;
		return -1;
	}

	const uint step = 100 / numWeighted;
	const uint roll = g_nancy->_randomSource->getRandomNumber(99);
	uint cumulative = 0;
	uint weightedIndex = 0;
	for (const NextSequenceRef &next : seq.nextSequences) {
		if (next.condition != kNextWeighted && next.condition != kNextEqualChance) {
			continue;
		}

		if (++weightedIndex == numWeighted) {
			cumulative = 100;
		} else {
			cumulative += seq.equalChanceNext ? step : next.weight;
		}

		if (roll < cumulative) {
			return lookupSequence(next.name);
		}
	}

	return -1;
}

int PlaySecondaryMovie::rollNextSequence() {
	if (_activeSequenceIndex < 0 || _activeSequenceIndex >= (int)_sequences.size()) {
		return -1;
	}

	const RandomSequence &seq = _sequences[_activeSequenceIndex];

	if (g_nancy->getGameType() >= kGameTypeNancy13) {
		// First a percent chance to stay on this sequence and pause; the pick
		// among the next sequences happens once the pause is over.
		if (_commandedSequences.empty() && seq.stayWeight != 0 &&
				(uint)g_nancy->_randomSource->getRandomNumber(99) < seq.stayWeight) {
			return beginRandomPause(seq);
		}

		return pickNextSequence();
	}

	uint32 totalWeight = seq.stayWeight;
	for (const NextSequenceRef &ns : seq.nextSequences) {
		totalWeight += ns.weight;
	}

	if (totalWeight == 0) {
		// No weights at all: stay indefinitely without a pause.
		_randomChainState = kRandomPaused;
		_randomPauseEndTime = g_system->getMillis() + 1000;	// re-check in 1s
		return -1;
	}

	uint32 roll = g_nancy->_randomSource->getRandomNumber(totalWeight - 1);

	if (roll < seq.stayWeight) {
		return beginRandomPause(seq);
	}

	uint32 cumulative = seq.stayWeight;
	for (uint i = 0; i < seq.nextSequences.size(); ++i) {
		cumulative += seq.nextSequences[i].weight;
		if (roll < cumulative) {
			return lookupSequence(seq.nextSequences[i].name);
		}
	}

	return -1;
}

// Movies whose data is damaged, and fails to decode in other players too
struct BrokenMovie {
	GameType gameType;
	const char *name;
};

static const BrokenMovie kBrokenMovies[] = {
	{ kGameTypeNancy14, "OFF0007_Water_OVLANIM" },
	{ kGameTypeNancy17, "LIB_BaANIM" }	// scenes 2613, 2661 and 2663
};

static bool isBrokenMovie(const Common::Path &videoName) {
	for (const BrokenMovie &movie : kBrokenMovies) {
		if (g_nancy->getGameType() == movie.gameType && videoName.baseName().equalsIgnoreCase(movie.name)) {
			return true;
		}
	}

	return false;
}

// Orders a frame field that may still hold a sentinel: -1 is the movie's own
// first frame, -2 its last.
static int32 orderSentinelFrame(uint16 frame) {
	switch ((int16)frame) {
	case -1:
		return -1;
	case -2:
		return 0x7FFFFFFF;
	default:
		return frame;
	}
}

void PlaySecondaryMovie::readDataNancy13(Common::Serializer &ser, Common::SeekableReadStream &stream) {
	readFilename(ser, _videoName);

	ser.skip(2);	// Z order

	// 2 selects an alpha plane, 1 no alpha; transparency comes from the
	// decoded pixel format instead.
	ser.syncAsUint16LE(_videoFormat);
	_videoFormat = kLargeVideoFormat;

	ser.syncAsUint16LE(_playerCursorAllowed);
	ser.syncAsUint16LE(_numLoops);
	ser.syncAsUint16LE(_firstFrame);
	ser.syncAsUint16LE(_lastFrame);
	ser.syncAsSint16LE(_sceneChange.sceneID);
	ser.syncAsUint16LE(_sceneChange.frameID);

	// The scene sounds keep playing
	_sceneChange.continueSceneSound = kContinueSceneSound;

	_playDirection = orderSentinelFrame(_lastFrame) < orderSentinelFrame(_firstFrame) ?
		kPlayMovieReverse : kPlayMovieForward;

	_videoSceneChange = _sceneChange.sceneID != kNoScene ? kMovieSceneChange : kMovieNoSceneChange;

	uint16 numFrameFlags = 0;
	ser.syncAsUint16LE(numFrameFlags);
	_frameFlags.resize(numFrameFlags);
	for (uint i = 0; i < numFrameFlags; ++i) {
		ser.syncAsSint16LE(_frameFlags[i].frameID);
		ser.syncAsSint16LE(_frameFlags[i].flagDesc.label);
		ser.syncAsUint16LE(_frameFlags[i].flagDesc.flag);
	}

	uint16 numVideoDescs = 0;
	ser.syncAsUint16LE(numVideoDescs);
	_videoDescs.resize(numVideoDescs);
	for (uint i = 0; i < numVideoDescs; ++i) {
		_videoDescs[i].readData(stream);
	}

	_sound.name = "NO SOUND";
}

// Nancy14 compacted the non-random layout: the videoSceneChange 5/6 flag is
// gone (a scene change is now requested via the sceneID sentinel), a loop count
// and a "hide on finish" flag were added, and the play direction follows from
// the frame range, as in Nancy13. AR 44 matches AR 41 plus a trailing
// movie-volume byte.
//
// Nancy15 adds two things on top: AR 44 gained a "play style" u16 (1/3) after
// the hide-on-finish flag, and the loop count can be -1 (LOOP_RANDOM), in which
// case a min/max loop-count pair follows and a random value in that range is
// chosen.
void PlaySecondaryMovie::readDataNancy14(Common::Serializer &ser, Common::SeekableReadStream &stream) {
	const bool isNancy15 = g_nancy->getGameType() >= kGameTypeNancy15;

	readFilename(ser, _videoName);

	// Nancy17 dropped the video format
	ser.syncAsUint16LE(_videoFormat, 0, kGameTypeNancy16);
	_videoFormat = kLargeVideoFormat;

	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		// Sorted together with the overlays, e.g. shadows under the characters
		ser.syncAsUint16LE(_z);
	} else {
		ser.skip(2);	// Visibility frame ID; ScummVM drives visibility from the videoDescs instead
	}
	ser.syncAsUint16LE(_playerCursorAllowed);
	ser.syncAsUint16LE(_hideOnFinish);

	// AR 44 and its subclass AR 47 read the play-style field (retail "mode 0");
	// AR 41 ("mode 1") does not.
	if (isNancy15 && (_movieType == kMovieWithVolume || _movieType == kMovieWithRandomPosition || _movieType == kInteractiveMovie)) {
		ser.syncAsUint16LE(_playStyle);
	}

	// 0 loops forever
	ser.syncAsUint16LE(_numLoops);

	if (isNancy15 && (int16)_numLoops == -1) {
		// LOOP_RANDOM: a min/max loop count follows; the game picks a random
		// value in [min, max) (min must be < max).
		uint16 minLoops = 0, maxLoops = 0;
		ser.syncAsUint16LE(minLoops);
		ser.syncAsUint16LE(maxLoops);
		_numLoops = maxLoops > minLoops ?
			(uint16)(minLoops + g_nancy->_randomSource->getRandomNumber(maxLoops - minLoops - 1)) : minLoops;
	}

	ser.skip(1, kGameTypeNancy17);	// Always 0 in the game data

	ser.syncAsUint16LE(_firstFrame);
	ser.syncAsUint16LE(_lastFrame);

	_playDirection = orderSentinelFrame(_lastFrame) < orderSentinelFrame(_firstFrame) ?
		kPlayMovieReverse : kPlayMovieForward;

	ser.syncAsSint16LE(_sceneChange.sceneID);
	ser.syncAsUint16LE(_sceneChange.frameID);

	// The scene sounds keep playing (e.g. Nancy's monologue in Nancy14 scenes 0 -> 6401)
	_sceneChange.continueSceneSound = kContinueSceneSound;

	// Nancy17 marks "no scene change" with a different value
	if (g_nancy->getGameType() >= kGameTypeNancy17 && _sceneChange.sceneID == kNoSceneNancy17) {
		_sceneChange.sceneID = kNoScene;
	}

	_videoSceneChange = _sceneChange.sceneID != kNoScene ? kMovieSceneChange : kMovieNoSceneChange;

	// Per-movie volume. AR 44 always carries it. AR 47 does too, but only from
	// Nancy15 - the retail flipped the "mode" convention, and Nancy14's AR 47
	// omits the byte.
	if (_movieType == kMovieWithVolume || _movieType == kMovieWithRandomPosition || (_movieType == kInteractiveMovie && isNancy15)) {
		ser.syncAsByte(_movieVolume);
		_movieVolume = MIN<byte>(_movieVolume, 100);
	}

	uint16 numFrameFlags = 0;
	ser.syncAsUint16LE(numFrameFlags);
	_frameFlags.resize(numFrameFlags);
	for (uint i = 0; i < numFrameFlags; ++i) {
		ser.syncAsSint16LE(_frameFlags[i].frameID);
		ser.syncAsSint16LE(_frameFlags[i].flagDesc.label);
		ser.syncAsUint16LE(_frameFlags[i].flagDesc.flag);
	}

	if (_movieType == kMovieWithRandomPosition) {
		ser.syncAsByte(_randomPosition);
	}

	uint16 numVideoDescs = 0;
	ser.syncAsUint16LE(numVideoDescs);
	_videoDescs.resize(numVideoDescs);
	for (uint i = 0; i < numVideoDescs; ++i) {
		_videoDescs[i].readData(stream);
	}

	_sound.name = "NO SOUND";

	// AR 47 ("InteractiveVideo") appends its interactive-video data on top of
	// the AR-44 movie data.
	if (_movieType == kInteractiveMovie) {
		readInteractiveData(ser);
		readInteractiveVideoFileNancy14(_interactiveName, _interactiveVideo);
		resolveInteractiveSets();
	}
}

void PlaySecondaryMovie::readInteractiveData(Common::Serializer &ser) {
	const bool named = g_nancy->getGameType() >= kGameTypeNancy14;

	readFilename(ser, _interactiveName);

	ser.skip(1);	// Draws the hotspot rects on top of the movie when set

	uint16 numSets = 0;
	ser.syncAsUint16LE(numSets);
	_interactiveSets.resize(numSets);
	for (uint i = 0; i < numSets; ++i) {
		InteractiveSet &set = _interactiveSets[i];

		if (named) {
			readFilename(ser, set.name);
		} else {
			int16 setID = 0;
			ser.syncAsSint16LE(setID);
			set.setID = setID;
		}

		ser.syncAsSint16LE(set.flagDesc.label);
		ser.syncAsByte(set.flagDesc.flag);
		ser.syncAsSint16LE(set.cursorID);
	}
}

// Turns the Nancy14 sets' names into the set indices the .iv file's hotspots use
void PlaySecondaryMovie::resolveInteractiveSets() {
	for (InteractiveSet &set : _interactiveSets) {
		set.setID = -1;
		for (uint i = 0; i < _interactiveVideo.setNames.size(); ++i) {
			if (_interactiveVideo.setNames[i].equalsIgnoreCase(set.name)) {
				set.setID = i;
				break;
			}
		}
	}
}

void PlaySecondaryMovie::readData(Common::SeekableReadStream &stream) {
	Common::Serializer ser(&stream, nullptr);
	ser.setVersion(g_nancy->getGameType());

	if (isRandom()) {
		// Nancy14 reworked the random-movie layout (Nancy13 and earlier use the
		// older secondaryMovie-record + hotspot-list form).
		if (g_nancy->getGameType() >= kGameTypeNancy14) {
			readRandomMovieDataNancy14(ser, stream);
		} else {
			readRandomMovieData(ser, stream);
		}
		return;
	}

	if (g_nancy->getGameType() >= kGameTypeNancy14) {
		readDataNancy14(ser, stream);
		return;
	}

	// Nancy13's AR 41 shares this class but carries a more compact chunk, and
	// AR 47 stacks its interactive-video data on top of that same layout.
	if (g_nancy->getGameType() == kGameTypeNancy13 &&
			(_movieType == kSecondaryMovieTerse || _movieType == kInteractiveMovie)) {
		readDataNancy13(ser, stream);

		if (_movieType == kInteractiveMovie) {
			readInteractiveData(ser);
			readInteractiveVideoFile(_interactiveName, _interactiveVideo);
		}

		return;
	}

	readFilename(ser, _videoName);
	readFilename(ser, _paletteName, kGameTypeVampire, kGameTypeVampire);
	readFilename(ser, _bitmapOverlayName, kGameTypeVampire, kGameTypeNancy9);

	if (g_nancy->getGameType() >= kGameTypeNancy7) {
		uint16 videoType = 0;
		ser.syncAsUint16LE(videoType);

		// Nancy13 dropped AVF altogether, so the slot no longer selects a container.
		if (g_nancy->getGameType() <= kGameTypeNancy12) {
			_videoPlaytype = videoType == kVideoPlaytypeBink ? kVideoPlaytypeBink : kVideoPlaytypeAVF;
		}
	}

	ser.skip(2, kGameTypeVampire, kGameTypeNancy9); // videoPlaySource
	ser.syncAsUint16LE(_videoFormat);
	if (g_nancy->getGameType() >= kGameTypeNancy10)
		_videoFormat = kLargeVideoFormat;
	ser.skip(4, kGameTypeVampire, kGameTypeVampire); // paletteStart, paletteSize
	ser.skip(2, kGameTypeVampire, kGameTypeNancy9);  // hasBitmapOverlaySurface
	ser.skip(2, kGameTypeVampire, kGameTypeNancy9);  // VIDEO_STOP_RENDERING, VIDEO_CONTINUE_RENDERING

	ser.syncAsUint16LE(_videoSceneChange);
	ser.syncAsUint16LE(_playerCursorAllowed);
	ser.syncAsUint16LE(_playDirection);
	ser.syncAsUint16LE(_firstFrame);
	ser.syncAsUint16LE(_lastFrame);

	if (g_nancy->getGameType() >= kGameTypeNancy10) {
		ser.syncAsSint16LE(_sceneChange.sceneID);
		ser.syncAsUint16LE(_sceneChange.frameID);
		ser.syncAsUint16LE(_sceneChange.verticalOffset);
		ser.syncAsUint16LE(_sceneChange.continueSceneSound);
	}

	if (g_nancy->getGameType() >= kGameTypeNancy10) {
		ser.syncAsSint16LE(_videoStartFlag.label);
		ser.syncAsUint16LE(_videoStartFlag.flag);
	}

	if (ser.getVersion() >= kGameTypeNancy1) {
		uint size = 15;
		
		if (ser.getVersion() >= kGameTypeNancy10)
			ser.syncAsUint16LE(size);

		_frameFlags.resize(size);
		for (uint i = 0; i < size; ++i) {
			ser.syncAsSint16LE(_frameFlags[i].frameID);
			ser.syncAsSint16LE(_frameFlags[i].flagDesc.label);
			ser.syncAsUint16LE(_frameFlags[i].flagDesc.flag);
		}
	}

	if (ser.getVersion() <= kGameTypeNancy9) {
		_triggerFlags.readData(stream);
		_sound.readNormal(stream);
		_sceneChange.readData(stream, ser.getVersion() == kGameTypeVampire);
	}

	uint16 numVideoDescs = 0;
	ser.syncAsUint16LE(numVideoDescs);
	_videoDescs.resize(numVideoDescs);
	for (uint i = 0; i < numVideoDescs; ++i) {
		_videoDescs[i].readData(stream);
	}

	if (ser.getVersion() >= kGameTypeNancy6) {
		// Movie sound was deliberately disabled in nancy6
		_sound.name = "NO SOUND";
	}
}

void PlaySecondaryMovie::init() {
	if (!_decoder.isVideoLoaded()) {
		if (!_decoder.loadFile(_videoName, _videoPlaytype)) {
			error("Couldn't load video file %s", _videoName.toString().c_str());
		}

		_decoder.setVolume(_movieVolume);

		if (!_paletteName.empty()) {
			GraphicsManager::loadSurfacePalette(_fullFrame, _paletteName);
			GraphicsManager::loadSurfacePalette(_drawSurface, _paletteName);
		}

		if (g_nancy->getGameType() == kGameTypeVampire) {
			setTransparent(true);
			_fullFrame.setTransparentColor(_drawSurface.getTransparentColor());

			// TVD uses empty video files during the endgame ceremony
			// This makes sure the screen doesn't go black while the sound is playing
			_drawSurface.clear(_drawSurface.getTransparentColor());
		}
	}

	if (isRandom()) {
		resolveSentinelFrames();
	}

	if (!_maskName.empty() && _maskImage.empty()) {
		g_nancy->_resource->loadImage(_maskName, _maskImage);
		_mask.setVisible(false);
		_mask.init();
	}

	_screenPosition = _drawSurface.getBounds();

	RenderObject::init();
}

void PlaySecondaryMovie::registerGraphics() {
	if (!_maskImage.empty()) {
		_mask.registerGraphics();
	}

	RenderActionRecord::registerGraphics();
}

void PlaySecondaryMovie::updateMask(int viewportFrame) {
	if (_maskImage.empty()) {
		return;
	}

	for (const SecondaryVideoDescription &desc : _maskDescs) {
		if (desc.frameID == viewportFrame) {
			_mask._drawSurface.create(_maskImage, desc.srcRect);
			_mask.setTransparent(true);
			_mask.moveTo(desc.destRect);
			_mask.setVisible(_isVisible);
			return;
		}
	}

	_mask.setVisible(false);
}

void PlaySecondaryMovie::updateGraphics() {
	// A movie that played to its end keeps its last frame on screen after the
	// record is done, and one whose dependencies stopped holding isn't executed
	// anymore. Neither follows the viewport through execute(), so keep them
	// attached to their background frame here. Records that never got to show a
	// frame, or random movies that were stopped, have nothing to keep on screen.
	if (_fullFrame.empty() || _randomStopRequested || (_isFinished && _hideOnFinish)) {
		return;
	}

	// A Nancy18 random movie is only there for as long as its dependencies hold,
	// like Nancy on the dance floor, who is gone once the music stops
	if (g_nancy->getGameType() >= kGameTypeNancy18 && isRandom() && _state == kRun && !_isDone && !_isActive) {
		if (!_isHiddenByDependencies) {
			_isHiddenByDependencies = true;
			_decoder.pauseVideo(true);
			setVisible(false);
			setUIMouseLocked(false);
		}

		return;
	}

	if (_isDone || !_isActive) {
		updateViewportFrame();
	}
}

void PlaySecondaryMovie::updateViewportFrame() {
	int newFrame = NancySceneState.getSceneInfo().frameID;
	if (newFrame == _curViewportFrame) {
		return;
	}

	_curViewportFrame = newFrame;
	int activeFrame = -1;
	for (uint i = 0; i < _videoDescs.size(); ++i) {
		if (newFrame == _videoDescs[i].frameID) {
			activeFrame = i;
			break;
		}
	}

	if (activeFrame != -1) {
		if (_fullFrame.empty()) {
			moveTo(getVideoDescDest(activeFrame));
		} else {
			// Crop the last decoded frame for the new background frame, since a
			// finished or paused movie won't decode another one.
			applyVideoDesc(activeFrame);
		}

		setVisible(true);

		// Nancy13 talkable characters: the character's on-screen box
		// doubles as a clickable hotspot that opens its conversation.
		if (_talkSceneID != kNoScene) {
			_hotspot = _screenPosition;
			_hasHotspot = true;
		}
	} else if (isRandom() && _videoDescs.empty()) {
		// A random movie with no descriptors isn't tied to a specific
		// background frame: play it across the full viewport.
		moveTo(NancySceneState.getViewport().getBounds());
		setVisible(true);
		_hasHotspot = false;
	} else {
		setVisible(false);
		_hasHotspot = false;
	}

	updateMask(newFrame);
}

void PlaySecondaryMovie::applyVideoDesc(int descID) {
	// Nancy14 stores an all -1 srcRect to mean "use the whole frame".
	Common::Rect srcRect = descID != -1 ? _videoDescs[descID].srcRect : Common::Rect();
	if (srcRect.isEmpty()) {
		srcRect = Common::Rect(_fullFrame.w, _fullFrame.h);
	}

	Common::Rect destRect = descID != -1 ? getVideoDescDest(descID) : _screenPosition;

	// The videoDesc's size might be larger than the decoded video (for example, nancy10's
	// COR_AceFidgetEars_ANIM, and nancy12's PAR_ArcadeAnimationB); clamp here to avoid
	// reading out-of-bounds during draw. (Adjust destRect too: avoid stretching)
	const int16 decodedWidth = (int16)_decoder.getWidth();
	if (srcRect.width() > decodedWidth) {
		srcRect.setWidth(decodedWidth);
		destRect.setWidth(decodedWidth);
	}
	const int16 decodedHeight = (int16)_decoder.getHeight();
	if (srcRect.height() > decodedHeight) {
		srcRect.setHeight(decodedHeight);
		destRect.setHeight(decodedHeight);
	}

	_drawSurface.create(_fullFrame, srcRect);
	moveTo(destRect);
}

Common::Rect PlaySecondaryMovie::getVideoDescDest(int descID) const {
	const SecondaryVideoDescription &desc = _videoDescs[descID];
	if (_randomPosition == kFixedPosition) {
		return desc.destRect;
	}

	Common::Rect dest(desc.srcRect.isEmpty() ? _decoder.getWidth() : desc.srcRect.width(),
					desc.srcRect.isEmpty() ? _decoder.getHeight() : desc.srcRect.height());
	dest.moveTo(desc.destRect.left + _randomOffset.x, desc.destRect.top + _randomOffset.y);
	return dest;
}

void PlaySecondaryMovie::pickRandomPosition() {
	_randomOffset = Common::Point();

	int frameID = NancySceneState.getSceneInfo().frameID;
	for (const SecondaryVideoDescription &desc : _videoDescs) {
		if (desc.frameID != frameID) {
			continue;
		}

		int16 width = desc.srcRect.isEmpty() ? _decoder.getWidth() : desc.srcRect.width();
		int16 height = desc.srcRect.isEmpty() ? _decoder.getHeight() : desc.srcRect.height();
		int16 rangeX = desc.destRect.width() - width;
		int16 rangeY = desc.destRect.height() - height;

		if (rangeX > 0) {
			_randomOffset.x = g_nancy->_randomSource->getRandomNumber(rangeX - 1);
		}

		if (rangeY > 0) {
			_randomOffset.y = g_nancy->_randomSource->getRandomNumber(rangeY - 1);
		}

		break;
	}

	// Reapply the position on the next graphics update
	_curViewportFrame = -1;
}

void PlaySecondaryMovie::onPause(bool pause) {
	_decoder.pauseVideo(pause);
	RenderActionRecord::onPause(pause);
}

void PlaySecondaryMovie::execute() {
	if (_isHiddenByDependencies) {
		_isHiddenByDependencies = false;
		_decoder.pauseVideo(_randomPaused);
		setVisible(true);
		setUIMouseLocked(_locksUIMouse);
	}

	switch (_state) {
	case kBegin:
		// WORKAROUND: Skip playing the movies that fail to decode
		if (isBrokenMovie(_videoName)) {
			_isDone = true;
			return;
		}

		init();
		registerGraphics();

		if (_randomPosition != kFixedPosition) {
			pickRandomPosition();
		}

		g_nancy->_sound->loadSound(_sound);
		g_nancy->_sound->playSound(_sound);

		if (_sound.name != "NO SOUND" && g_nancy->getGameType() <= kGameTypeNancy5) {
			// Sync audio and video. This is mostly relevant for some nancy2 scenes, as the
			// devs stopped using the built-in movie sound around nancy4. The 12 ms
			// difference is roughly how long it takes for a single execution of the main game loop
			_decoder.addFrameTime(12);
		}

		if (_playerCursorAllowed == kNoPlayerCursorAllowed) {
			g_nancy->setMouseEnabled(false);
		}

		setUIMouseLocked(_locksUIMouse);

		NancySceneState.setActiveMovie(this);

		if (g_nancy->getGameType() >= kGameTypeNancy10)
			NancySceneState.setEventFlag(_videoStartFlag);

		_state = kRun;

		if (Common::Rect(_decoder.getWidth(), _decoder.getHeight()) == NancySceneState.getViewport().getBounds()) {
			g_nancy->_graphics->suppressNextDraw();
			break;
		}

		// fall through
	case kRun: {
		// Frozen by a PlayRandomMovieControl until it resumes the movie.
		if (_randomPaused) {
			break;
		}

		// Nancy16: movies commanded through the playlist left under this movie's name
		if (isRandom() && !_playlistName.empty()) {
			Common::Array<Common::String> movies;
			if (NancySceneState.takeMoviePlaylist(_playlistName, movies)) {
				for (const Common::String &movie : movies) {
					_commandedSequences.push_back(Common::Path(movie));
				}
			}
		}

		// Random-movie chain: while paused, wait for the pause to expire
		// then re-roll. The roll itself may set up another pause, swap to
		// the next sequence, or finish the AR if stop was requested.
		if (isRandom() && _randomChainState == kRandomPaused) {
			if (_randomStopRequested) {
				_state = kActionTrigger;
				break;
			}
			if (!randomPauseElapsed()) {
				break;
			}

			if (_randomPauseFlag != -1) {
				NancySceneState.setEventFlag(_randomPauseFlag, g_nancy->_false);
				_randomPauseFlag = -1;
			}

			_randomChainState = kRandomPlaying;
			int picked = g_nancy->getGameType() >= kGameTypeNancy13 ? pickNextSequence() : rollNextSequence();
			if (picked >= 0) {
				activateRandomSequence(picked);
			}
			// If picked < 0, rollNextSequence() set up another pause.
			break;
		}

		// Talkable character: swap immediately from the idle loop to the
		// recognition ("turn around") movie as the mouse enters the character,
		// without waiting for the current cycle to finish. On the way out the
		// recognition movie is played backwards instead, so the character turns
		// away again before the idle loop resumes.
		if (isTalkable()) {
			if (_isHovered) {
				if (!_playingSecondary) {
					_playingSecondary = true;
					activateSecondaryMovie();
				} else if (_secondaryRewinding) {
					// The mouse came back mid-turn: play forward again from here.
					_secondaryRewinding = false;
					_isFinished = false;
					_decoder.pauseVideo(false);
				}
			} else if (_playingSecondary && !_secondaryRewinding) {
				beginSecondaryRewind();
			}
		}

		updateViewportFrame();

		// We update the decoder here instead of in updateGraphics() to avoid an
		// edge case in nancy4 (scene 3180) where the very last frame has a frameFlag that should trigger
		// another action record, but doesn't do so, because updateGraphics() gets called after all
		// action record execution. Instead, the movie's own scene change (which is inexplicably enabled)
		// gets triggered, and teleports the player to the wrong place instead of making them lose the game
		if (!_decoder.isPlaying() && _isVisible && !_isFinished && !_secondaryRewinding) {
			_decoder.start();
			resolveSentinelFrames();

			if (_playDirection == kPlayMovieReverse) {
				_decoder.setRate(-_decoder.getRate());
				_decoder.seekToFrame(_lastFrame);
			} else {
				_decoder.seekToFrame(_firstFrame);
			}
		}

		const Graphics::Surface *decodedFrame = _secondaryRewinding ? updateSecondaryRewind() :
			(_decoder.needsUpdate() ? _decoder.decodeNextFrame() : nullptr);

		if (decodedFrame) {
			int descID = -1;

			for (uint i = 0; i < _videoDescs.size(); ++i) {
				if (_videoDescs[i].frameID == _curViewportFrame) {
					descID = i;
				}
			}

			GraphicsManager::copyToManaged(*decodedFrame, _fullFrame, g_nancy->getGameType() == kGameTypeVampire, _videoFormat == kSmallVideoFormat);
			applyVideoDesc(descID);

			_needsRedraw = true;

			for (auto &f : _frameFlags) {
				if (_decoder.getCurFrame() == f.frameID) {
					NancySceneState.setEventFlag(f.flagDesc);
				}
			}
		}

		if (_secondaryRewinding) {
			// The character has turned away again: hand the screen back to the
			// idle loop it was playing before the mouse arrived.
			if (_rewindFrame <= (int)_firstFrame) {
				_playingSecondary = false;
				_secondaryRewinding = false;
				activateRandomSequence(_activeSequenceIndex);
			}
		} else if ((_decoder.getCurFrame() == _lastFrame && _playDirection == kPlayMovieForward) ||
			(_decoder.getCurFrame() == _firstFrame && _playDirection == kPlayMovieReverse) ||
			_decoder.endOfVideo()) {

			// A movie held on its last frame keeps matching the check above every
			// tick; only pause it the once, so the pause level stays balanced for
			// whoever resumes playback.
			if (!_isFinished) {
				_decoder.pauseVideo(true);
				_isFinished = true;
			}

			if (isRandom()) {
				// Sequence finished: roll for next. If stop was requested
				// by a PlayRandomMovieControl, wind the AR down normally.
				if (_randomStopRequested) {
					_state = kActionTrigger;
				} else if (isTalkable()) {
					// Hover swaps are handled at the top of kRun. Here we only
					// keep the idle loop going; the recognition movie, once
					// finished, holds on its last frame while the mouse stays.
					if (!_playingSecondary) {
						// Replay the idle movie in place without reopening it.
						_isFinished = false;
						_decoder.seekToFrame(_playDirection == kPlayMovieReverse ? _lastFrame : _firstFrame);
						_decoder.pauseVideo(false);
					}
				} else {
					int picked = rollNextSequence();
					if (picked >= 0) {
						activateRandomSequence(picked);
					}
					// Otherwise the chain entered the paused state; no
					// state-trigger transition.
				}
			} else if (_numLoops == 0 || _playCount + 1 < _numLoops) {
				// More plays to go; restart in place.
				++_playCount;

				if (_randomPosition == kRandomPositionPerLoop) {
					pickRandomPosition();
				}
				_isFinished = false;
				_decoder.seekToFrame(_playDirection == kPlayMovieReverse ? _lastFrame : _firstFrame);
				_decoder.pauseVideo(false);
			} else {
				// Hide it right away, as the flags of its last frame may stop the
				// record from running; e.g. pouring the hot sauce in Nancy17 scene
				// 3008, where the bottle overlay takes over. A movie that changes
				// the scene stays until the next one replaces it, or the scene would
				// show without it for a moment, like Helena in Nancy18 scene 2320.
				if (_hideOnFinish && _videoSceneChange != kMovieSceneChange) {
					setVisible(false);
					_mask.setVisible(false);
				}

				if (!g_nancy->_sound->isSoundPlaying(_sound)) {
					// Stop the video and block it from starting again, but also wait for
					// sound to end before changing state
					g_nancy->_sound->stopSound(_sound);
					_state = kActionTrigger;
				}
			}
		}

		break;
	}
	case kActionTrigger:
		_triggerFlags.execute();
		if (_videoSceneChange == kMovieSceneChange) {
			NancySceneState.changeScene(_sceneChange);
		}

		NancySceneState.setActiveMovie(nullptr);
		finishExecution();

		// Allow looping
		if (!_isDone) {
			_isFinished = false;
			_playCount = 0;
			_decoder.seek(0);
			_decoder.pauseVideo(false);
		} else if (_playerCursorAllowed == kNoPlayerCursorAllowed) {
			// The movie finished and isn't looping, so restore the cursor now.
			// WORKAROUND: Don't restore the cursor for Nancy 8, scenes 5420 - 5422
			// (confrontation with the culprit). For some reason, the original engine
			// doesn't restore the cursor in this scene - restoring it allows the user
			// to examine items and break the scene itself.
			// Refer to bug #16728 for more details
			const uint16 sceneId = NancySceneState.getSceneInfo().sceneID;
			if (!(g_nancy->getGameType() == kGameTypeNancy8 && (sceneId >= 5420 && sceneId <= 5422)))
				g_nancy->setMouseEnabled(true);
		}

		break;
	}
}

bool PlaySecondaryMovie::isSkippable() {
	// Interactive videos (AR 47) wait for the player to click their hotspots,
	// so they must play out in full.
	if (isRandom() || _movieType == kInteractiveMovie || _state != kRun) {
		return false;
	}

	// Movies that hide the player cursor are cinematics by definition.
	if (_playerCursorAllowed == kNoPlayerCursorAllowed) {
		return true;
	}

	// Some records (Nancy14's AR 44 in particular) leave the cursor enabled
	// while still playing a cutscene over the whole viewport. Those count as
	// cinematics as well, as long as they are not looping forever - an endless
	// loop is an ambient animation the player isn't waiting on.
	return _numLoops != 0 &&
		Common::Rect(_decoder.getWidth(), _decoder.getHeight()) == NancySceneState.getViewport().getBounds();
}

void PlaySecondaryMovie::getCutShortFlags(Common::Array<int16> &labels) const {
	if (isRandom() || _movieType == kInteractiveMovie || _state != kRun || _isFinished) {
		return;
	}

	for (const FlagAtFrame &frameFlag : _frameFlags) {
		labels.push_back(frameFlag.flagDesc.label);
	}
}

bool PlaySecondaryMovie::skip() {
	if (!isSkippable()) {
		return false;
	}

	// The flags of the frames that won't be played get set, as if the movie had
	// reached its end. Other records may be waiting for them.
	int curFrame = -1;
	if (_decoder.isVideoLoaded()) {
		curFrame = _decoder.getCurFrame();
		resolveSentinelFrames();
	}

	// The scene's records wait for times that count the whole movie in, like
	// the scene change after the opening cinematic of Nancy18
	if (_decoder.isVideoLoaded() && !_isFinished) {
		int framesLeft;
		if (_playDirection == kPlayMovieReverse) {
			framesLeft = curFrame == -1 ? _lastFrame - _firstFrame + 1 : curFrame - _firstFrame;
		} else {
			framesLeft = _lastFrame - curFrame;
		}

		const int frameCount = _decoder.getFrameCount();
		if (framesLeft > 0 && frameCount > 0) {
			NancySceneState.addSceneTime((uint32)((uint64)_decoder.getDuration().msecs() * framesLeft / frameCount));
		}
	}

	for (const FlagAtFrame &frameFlag : _frameFlags) {
		bool isPending;
		if (_playDirection == kPlayMovieReverse) {
			isPending = (curFrame == -1 || frameFlag.frameID < curFrame) && frameFlag.frameID >= _firstFrame;
		} else {
			isPending = frameFlag.frameID > curFrame && frameFlag.frameID <= _lastFrame;
		}

		if (isPending) {
			NancySceneState.setEventFlag(frameFlag.flagDesc);
		}

		NancySceneState.addSkippedMovieFlag(frameFlag.flagDesc.label);
	}

	g_nancy->_sound->stopSound(_sound);

	if (!_isFinished) {
		_decoder.pauseVideo(true);
		_isFinished = true;
	}

	_state = kActionTrigger;
	return true;
}

// --- PlayRandomMovieControl --------------------------------------------

void PlayRandomMovieControl::readData(Common::SeekableReadStream &stream) {
	if (g_nancy->getGameType() >= kGameTypeNancy15) {
		// Nancy15 names the movie to control. The literal "RandomMovie" keeps the
		// old behavior of addressing the scene's random movie; any other name is
		// a movie file, which is looked up among the loaded movies.
		readFilename(stream, _movieName);
		_isRandomMovie = _movieName.baseName().equalsIgnoreCase("RandomMovie");
	}

	_mode = stream.readByte();

	if (g_nancy->getGameType() >= kGameTypeNancy17) {
		// A list of names follows, which is a single empty one in the game data
		const uint16 numNames = stream.readUint16LE();
		stream.skip(numNames * 33);
	}

	_hasSceneChange = g_nancy->getGameType() < kGameTypeNancy13;
	if (_hasSceneChange) {
		_sceneChange.readData(stream, true, true);
	}
}

void PlayRandomMovieControl::execute() {
	if (_isRandomMovie) {
		PlaySecondaryMovie *target = NancySceneState.getActiveMovie();
		if (target && target->isRandom()) {
			if (_hasSceneChange) {
				target->stopRandom();
			} else {
				switch (_mode) {
				case kStopNow:
					target->stopRandomNow();
					break;
				case kPauseMovie:
					target->pauseRandom(true);
					break;
				case kResumeMovie:
					target->pauseRandom(false);
					break;
				case kStopAtEnd:
					target->stopRandom();
					break;
				case kPauseAtEnd:
					// The original defers the pause until the movie reaches its
					// end; nothing in the shipped data uses it
					warning("Unimplemented PlayRandomMovieControl mode kPauseAtEnd");
					break;
				default:
					warning("Unknown PlayRandomMovieControl mode %u", _mode);
					break;
				}
			}
		}
	} else {
		MoviePlayer *movie = MoviePlayer::findLoadedMovie(_movieName);
		if (movie) {
			switch (_mode) {
			case kStopNow:
				movie->stop();
				break;
			case kPauseMovie:
				movie->pauseVideo(true);
				break;
			case kResumeMovie:
				movie->pauseVideo(false);
				break;
			case kStopAtEnd:
			case kPauseAtEnd:
				warning("Unimplemented deferred PlayRandomMovieControl mode %u for movie %s",
					_mode, _movieName.toString().c_str());
				break;
			default:
				warning("Unknown PlayRandomMovieControl mode %u", _mode);
				break;
			}
		} else if (_mode == kResumeMovie) {
			// The original loads the movie and starts playing it here
			warning("PlayRandomMovieControl can't play movie %s, it is not loaded",
				_movieName.toString().c_str());
		}
	}

	if (_hasSceneChange) {
		_sceneChange.execute();
	}

	finishExecution();
}

} // End of namespace Action
} // End of namespace Nancy
