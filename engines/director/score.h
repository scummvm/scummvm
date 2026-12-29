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

#ifndef DIRECTOR_SCORE_H
#define DIRECTOR_SCORE_H

#include "director/cursor.h"

namespace Graphics {
	struct Surface;
	class ManagedSurface;
	class Font;
	class MacWindow;
}

namespace Common {
	class ReadStreamEndian;
	class MemoryReadStreamEndian;
	class SeekableReadStreamEndian;
	class SeekableWriteStream;
	class MemoryWriteStreamDynamic;
}

namespace Director {

class Window;
class Archive;
class DirectorEngine;
class DirectorSound;
class Frame;
class Movie;
struct Resource;
class Cursor;
class Channel;
class Sprite;
class CastMember;
class AudioDecoder;
struct BehaviorElement;
struct SpriteInfo;

struct Label {
	Common::String comment;
	Common::String name;
	uint16 number;
	Label(Common::String name1, uint16 number1, Common::String comment1) { name = name1; number = number1; comment = comment1;}
};

/** FADE of a later VideoWorks player */
struct FadeVW {
	int steps = 0;		///< 0: none
	int first, last;	///< Range of colors
	byte color[3];
	byte target[768];	///< The palette afterwards
};

class Score {
public:
	Score(Movie *movie, bool haveInteractivity);
	~Score();

	Movie *getMovie() const { return _movie; }
	void setMovie(Movie *movie);

	void loadFrames(Common::SeekableReadStreamEndian &stream, uint16 version, bool loadSprites = false);
	bool loadFrame(int frame, bool loadCast);
	void loadEmptyFrame(int frame);
	void setCurrentFrameData(Frame *frame, int frameNum);
	bool readOneFrame();
	void updateFrame(Frame *frame);
	Frame *getFrameData(int frameNum);

	/* score-saving.cpp */
	bool isRecorded() const { return _playFromCache; }
	bool writeFrames(Common::MemoryWriteStreamDynamic &out);
	void writeLabels(Common::MemoryWriteStreamDynamic &out);

	void loadLabels(Common::SeekableReadStreamEndian &stream);
	void loadChannelNames(Common::SeekableReadStreamEndian &stream);
	int getChannelByName(const Common::String &name) const;
	int getSpriteByName(const Common::String &name) const;
	void loadActions(Common::SeekableReadStreamEndian &stream);
	void loadFrameTimes(Common::SeekableReadStreamEndian &stream);
	void loadLabelsVW(Common::SeekableReadStreamEndian &stream);
	void loadActionsVW();
	void playFadeVW(bool isOut);
	void showWindowVW();
	bool hasContinueButtonVW();
	bool isCheckedVW(int member) const;
	void updateButtonsVW();
	void clickButtonVW(uint16 spriteId);
	void compileActions();
	void loadSampleSounds(uint type);

	static int compareLabels(const void *a, const void *b);
	uint16 getLabel(Common::String &label);
	Common::String *getLabelList();
	Common::String getFrameLabel(uint id);
	void setStartToLabel(Common::String &label);
	void gotoLoop();
	void gotoNext();
	void gotoPrevious();
	void startPlay();
	void step();
	bool isWaitingForNextFrame();
	void stopPlay();
	void setDelay(uint32 ticks);

	void setCurrentFrame(uint16 frameId);
	uint16 getCurrentFrameNum() { return _curFrameNumber; }
	int getNextFrame() { return _nextFrame; }
	// One more than the number of frames
	uint16 getFramesNum() { return _numFrames; }

	// Changing the score from Lingo, see score-recording.cpp
	bool isRecording() const { return _recording; }
	void beginRecording();
	void endRecording();
	void updateRecordedFrame();
	void insertRecordedFrame();
	void deleteRecordedFrame();
	void clearRecordedFrame();
	void setFrameScript(CastMemberID script);
	bool hasLabel(int frameNum) const;
	void removeLabel(int frameNum);
	void setLabel(int frameNum, const Common::String &text);
	Datum getMarkerList();

	void setPuppetTempo(int16 puppetTempo);
	void updateStageTempo();

	CastMemberID getCurrentPalette();

	Channel *getChannelById(uint16 id);
	Sprite *getSpriteById(uint16 id);
	Sprite *getOriginalSpriteById(uint16 id);

	void setSpriteCasts();
	void applyActionKinds();

	int getMarkerFrame(int offset);
	int getNextLabelNumber(int referenceFrame);

	uint16 getSpriteIDOfActiveWidget();
	uint16 getSpriteIDFromPos(Common::Point pos);
	uint16 getMouseSpriteIDFromPos(Common::Point pos);
	uint16 getRolloverSpriteIDFromPos(Common::Point pos);	// For mouseEnter, mouseLeave and mouseWithin
	Common::Array<uint16> getChannelsInFront() const;	// From front to back
	uint16 getActiveSpriteIDFromPos(Common::Point pos);
	bool checkSpriteRollOver(uint16 spriteId, Common::Point pos);
	uint16 getRollOverSpriteIDFromPos(Common::Point pos);
	Common::Array<Channel *> getSpriteIntersections(const Common::Rect &r);
	uint16 getSpriteIdByMemberId(CastMemberID id);
	Common::Rect getChannelDirtyRectBounds();
	bool refreshPointersForCastMemberID(CastMemberID id);
	bool refreshPointersForCastLib(uint16 castLib);

	bool renderTransition(uint16 frameId, RenderMode mode);
	void renderFrame(uint16 frameId, RenderMode mode = kRenderModeNormal, bool sound1Changed = true, bool sound2Changed = true);
	void runMemberEvents();
	void incrementFilmLoops();
	void updateSprites(RenderMode mode = kRenderModeNormal, bool withClean = false);
	void clearAutoPuppets();
	bool renderPrePaletteCycle(RenderMode mode = kRenderModeNormal);
	void setLastPalette();
	bool isPaletteColorCycling();
	void renderPaletteCycle(RenderMode mode = kRenderModeNormal);
	void renderCursor(Common::Point pos, bool forceUpdate = false);
	void animateCursor();
	bool hidesCursor() const;
	void updateWidgets(bool hasVideoPlayback, bool isScriptRunning = false);

	void invalidateRectsForMember(CastMember *member);

	void playSoundChannel(bool puppetOnly, bool sound1Changed = true, bool sound2Changed = true);

	Common::String formatChannelInfo();

	Common::MemoryReadStreamEndian *getSpriteDetailsStream(int spriteIdx);

	// They live in lingo/lingo-events.cpp
	void sendScriptChannelEvent(LEvent event);
	void setSpriteBehaviors(int channelId, const Common::Array<BehaviorElement> &behaviors);
	void finishJump(uint32 frozenCount);
	void killScriptInstances(int frameNum);
	void createScriptInstances(int frameNum, bool isNewFrame = false);
	void createChannelInstances(int channelId, int frameNum);
	void updateBehaviorSpriteNums(const Datum &list);
	Datum createScriptInstance(BehaviorElement *behavior, int channelId);

	// Inside of new, beginSprite and prepareFrame: what Lingo changes counts at once for the
	// place where a sprite was drawn last
	int _updatesSprites = 0;
	LEvent _frameEvent = kEventNone;	// enterFrame or exitFrame while it is being sent

private:
	void enterNextFrame(bool isInEvent = false);
	void updateCurrentFrame();
	void updateNextFrameTime();
	void updateJumpTempo(uint32 prevFrameNumber);
	void applyPuppetTempo();
	uint32 getFrameRateDelay() const;
	void update();
	void playQueuedSound();

	void screenShot();
	bool checkShotSimilarity(const Graphics::Surface *surface1, const Graphics::Surface *surface2);

	bool processFrozenScripts(bool recursion = false, int count = 0);

	void findKeyFrames(const Common::Array<uint32> &frameEnds);
	void seekToMemberInList(int frame);

	void loadFrameSpriteDetails(bool skipLog);

	BehaviorElement loadSpriteBehavior(Common::MemoryReadStreamEndian *stream, bool skipLog);
	SpriteInfo loadSpriteInfo(int spriteId, bool skipLog);

public:
	Common::Array<Channel *> _channels;
	Common::SortedArray<Label *> *_labels;
	Common::HashMap<int, Common::String> _channelNames; // D10+
	Common::HashMap<uint16, Common::String> _actions;
	Common::HashMap<Common::String, Common::String, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _menusVW;		// Menus of VideoWorks in the format of Director 2
	FadeVW _fadeVW;
	bool _acceptsKeysVW = true;			// DIALOGSTYLE of VideoWorks: its text fields
	bool _hasFieldFrameVW = true;
	uint16 _activeFieldVW = 0;
	Common::Rect _activeFieldRectVW;
	Common::HashMap<uint16, byte> _actionKinds;
	Datum _scriptChannelScriptInstance;

	Common::Array<Frame *> _scoreCache;
	Common::Array<uint32> _keyFrames; // D7+

	// On demand frames loading
	uint32 _version;
	Frame *_currentFrame;
	uint32 _curFrameNumber;
	uint32 _numFrames;
	uint8 _currentTempo;
	CastMemberID _currentPaletteId;

	// header D4+
	uint32 _framesStreamSize;
	int32 _frame1Offset;
	int32 _numOfFrames;
	uint16 _framesVersion;
	uint16 _spriteRecordSize;
	uint16 _numChannels;
	int16 _numChannelsDisplayed;  // D7+, no-op in earlier versions
	int32 _scoreWrapperVer = 0;	// D6+ wrapper header version (e.g. -3)
	bool _spriteDetailIndexValid = false;	// D6+ index had the trailing sentinel

	int16 _maxChannelsUsed; // max channel number used in the score, used to optimize rendering

	uint _firstFramePosition;
	uint _indexStart = 0;
	uint _frameDataOffset = 0;
	Common::MemoryReadStreamEndian *_framesStream;

	int16 _currentFrameRate; // set by the last rate in the tempo channel or puppetTempo
	byte _frameTicks; // Ticks per frame of the movie up to Director 2, 0 if not known or after the first rate
	int _currentDigitalVideoTimeScale;
	int16 _puppetTempo;
	bool _hasPuppetTempo; // until the next frame or updateStage

	bool _puppetPalette;
	int _paletteTransitionIndex;
	byte _paletteSnapshotBuffer[768];

	PlayState _playState;
	uint32 _frameStartTime = 0;
	uint32 _nextFrameTime;
	uint32 _nextFrameDelay;
	Common::Array<uint16> _frameTimes; // Recorded start of the frames in 1/30 s
	uint32 _frameTimesStart;
	uint _lastTimedFrame;
	int _waitForChannel;
	int _waitForChannelCue;
	int _nextCuePoint;	// Set when the wait for the next one begins
	bool isWaitedCuePassed();
	bool isWaitedVideoCuePassed();
	void processVideoCuePoints();
	int _waitForVideoChannel;
	bool _waitForClick;
	bool _waitForClickCursor;
	bool _cursorDirty;
	bool _activeFade;
	bool _exitFrameCalled;
	bool _stopPlayCalled;
	Cursor _defaultCursor;
	CursorRef _currentCursor;
	bool _skipTransition;
	bool _skipIdle;

	Common::Array<uint32> _spriteDetailOffsets;
	Common::Array<bool> _spriteDetailAccessed;

	bool _disableGoPlayUpdateStage;

	bool _haveInteractivity;
	Common::Point _offset;	// Moves the sprites of a clip in an overview

	bool _resumeRecording = false;	// after a "go" to a distant frame

private:
	bool loadCachedFrame(int frameNum, bool loadCast);
	void reloadFrame(int frameNum);
	void moveToFrame(int frameNum);
	void updateChannels();
	void recordFrame();
	void shiftLabels(int position, int offset);
	void updateSpriteSpans();
	// Where the present frame will be in the changed score
	int getRecordedPosition() const { return _recordStart + _recordedFrames.size(); }

	bool _recording = false;
	bool _playFromCache = false;	// the score was changed
	uint _recordStart = 0;
	uint _replacedFrames = 0;
	Common::Array<Frame *> _recordedFrames;

	DirectorEngine *_vm;
	Lingo *_lingo;
	Movie *_movie;
	Window *_window;

	uint16 _nextFrame;
	DirectorSound *_soundManager;

	// score frame number at the last film loop advance
	uint32 _filmLoopsLastFrame = 0;

	// true when the current frame is held by an explicit jump (e.g. go the
	// frame) rather than natural playback; in D4 this freezes film loops.
	bool _frameHeldByJump = false;

	int _previousBuildBotBuild = -1;
	bool _firstRun = true;
	bool _needsStartMovie = false;	///< Sent after the first frame has been drawn
	int _enterFrameLevel = 0;	// How many enterFrame events are being sent
	uint32 _enteredFrames = 0;	// By "go" in frame events
	bool _enterFrameAgain = false;	// startMovie went to another frame
};

} // End of namespace Director

#endif
