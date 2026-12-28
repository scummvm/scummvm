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

#ifndef DIRECTOR_MOVIE_H
#define DIRECTOR_MOVIE_H

#define DEFAULT_CAST_LIB 1
#define SHARED_CAST_LIB -1337

namespace Common {
struct Event;
class ReadStreamEndian;
class SeekableReadStreamEndian;
class MemoryWriteStream;
}

namespace Director {

class Archive;
class Cast;
struct CastMemberInfo;
class CastMember;
class DirectorEngine;
class Lingo;
struct LingoArchive;
struct LingoEvent;
class ScriptContext;
class Window;
struct Symbol;

struct InfoEntry {
	uint32 len;
	byte *data;

	InfoEntry() { len = 0; data = nullptr; }

	InfoEntry(const InfoEntry &old) {
		len = old.len;
		data = (byte *)malloc(len);
		memcpy(data, old.data, len);
	}

	~InfoEntry() {
		free(data);
		data = nullptr;
	}

	InfoEntry &operator=(const InfoEntry &old) {
		free(data);
		len = old.len;
		data = (byte *)malloc(len);
		memcpy(data, old.data, len);
		return *this;
	}

	Common::String readString(bool pascal = true);
};

struct InfoEntries {
	uint32 unk1;
	uint32 unk2;
	uint32 flags;
	uint32 scriptId;
	Common::Array<byte> unknown;	// The rest of the header
	Common::Array<InfoEntry> strings;

	InfoEntries() : unk1(0), unk2(0), flags(0), scriptId(0) {}
};

// Lingo properties which the next movie of the window takes over
struct MovieSettings {
	int _checkBoxType = 0;
	int _checkBoxAccess = 0;

	uint32 _lastTimerReset = 0;
	int _timeOutLength = 10800;	// D4 dictionary p297, default value is 3minutes
	// default value of keydown and mouse is true, for timeOutPlay is false. check D4 dictionary p297
	bool _timeOutKeyDown = true;
	bool _timeOutMouse = true;
	bool _timeOutPlay = false;
};

class Movie : public MovieSettings {
public:
	Movie(Window *window);
	~Movie();

	static Common::Rect readRect(Common::ReadStreamEndian &stream);
	static InfoEntries loadInfoEntries(Common::SeekableReadStreamEndian &stream, uint16 version);

	static void writeRect(Common::WriteStream *writeStream, Common::Rect rect);

	void loadCastLibMapping(Common::SeekableReadStreamEndian &stream);
	bool loadArchive();
	int getInvertStyleVW() const;
	void dragHeldSprite();
	void setArchive(Common::SharedPtr<Archive> archive);
	Common::SharedPtr<Archive> getArchive() const { return _movieArchive; };
	Common::String getMacName() const { return _macName; }
	bool save(const Common::String &filename);	// archive-save.cpp
	Window *getWindow() const { return _window; }
	DirectorEngine *getVM() const { return _vm; }
	Cast *getCast() const { return _casts.getValOrDefault(DEFAULT_CAST_LIB, nullptr); }
	bool hasInkLimitations() const;	// Since D7 a movie can do without those of D6
	void setInkLimitations(bool isEnabled);
	Cast *getCast(CastMemberID memberID);
	Cast *getCastByLibResourceID(uint32 libresourceID);
	Cast *getSharedCast() const { return _sharedCast; }
	const Common::HashMap<int, Cast *> *getCasts() const { return &_casts; }
	Score *getScore() const { return _score; }

	void clearSharedCast();
	void loadSharedCastsFrom(Common::Path &filename);
	Common::SharedPtr<Archive> loadExternalCastFrom(Common::Path &filename);
	bool loadCastLibFrom(uint16 libId, Common::Path &filename);

	CastMember *getCastMember(CastMemberID memberID);
	CastMember *createOrReplaceCastMember(CastMemberID memberID, CastMember *cast);
	bool eraseCastMember(CastMemberID memberID);
	bool duplicateCastMember(CastMemberID source, CastMemberID target);
	CastMemberID getCastMemberIDByMember(int memberID);
	int getCastLibIDByName(const Common::String &name);
	int addExternalCast(const Common::String &name, const Common::String &path);
	void setCastLibName(const Common::String &name, int castLib);
	CastMemberID getCastMemberIDByName(const Common::String &name);
	CastMemberID getCastMemberIDByNameAndType(const Common::String &name, int castLib, CastType type);
	CastMemberInfo *getCastMemberInfo(CastMemberID memberID);
	bool isValidCastMember(CastMemberID memberID, CastType type);
	const Stxt *getStxt(CastMemberID memberID);
	int getMaxCastID();


	LingoArchive *getMainLingoArch();
	LingoArchive *getSharedLingoArch();
	ScriptContext *getScriptContext(ScriptType type, CastMemberID id);
	Symbol getHandler(const Common::String &name, uint16 castLibHint = 0);
	Symbol getMovieScriptHandler(const Common::String &name);

	// lingo/lingo-events.cpp
	bool processSysEvent(Common::Event &event);
	void sendKeyToMembers(const Common::KeyState &key, bool isDown);
	void processRollovers();	// mouseEnter and mouseLeave, sent when the movie is idle
	void broadcastEvent(LEvent event);

	// lingo/lingo-events.cpp
	void setPrimaryEventHandler(LEvent event, const Common::String &code);
	void flipButton(uint16 channelId);
	void resolveScriptEvent(LingoEvent &event);
	void processEvent(LEvent event, int targetId = 0, const DatumArray *args = nullptr);
	void sendCuePassed(const Datum &channel, int number, const Common::String &name);
	bool flushInputEvents();
	void queueInputEvent(LEvent event, int targetId = 0, Common::Point pos = Common::Point(-1, -1));
	bool processInputEvent(LEvent event, int targetId = 0, Common::Point pos = Common::Point(-1, -1));

	Common::String formatMovieInfo();

private:
	void loadFileInfo(Common::SeekableReadStreamEndian &stream);
	void loadXtraList(Common::SeekableReadStreamEndian &stream);

	void queueEvent(Common::Queue<LingoEvent> &queue, LEvent event, int targetId = 0, Common::Point pos = Common::Point(-1, -1), bool isImmediate = false);
	void queueSpriteEvent(Common::Queue<LingoEvent> &queue, LEvent event, int eventId, int spriteId);

public:
	Common::SharedPtr<Archive> _movieArchive;
	uint16 _version;
	Common::Platform _platform;
	Common::Rect _movieRect;
	uint16 _lastClickedSpriteId;
	// The channel of the video whose control bar has been clicked
	int _controlBarChannel;
	bool _controlBarDragged;
	bool processControlBar(const Common::Event &event);
	bool leaveField();
	uint16 _currentHoveredSpriteId;
	uint _currentSpriteNum;
	uint16 _currentMouseDownChannelId;
	CastMemberID _currentMouseDownCastID;
	CastMemberID _currentMouseDownSpriteScriptID;
	bool _currentMouseDownSpriteImmediate = false;
	CastMemberID _currentKeyDownCastID;
	CastMemberID _currentKeyDownSpriteScriptID;
	uint16 _currentEditableTextChannel;
	int _keyboardFocusSprite = -1;	// See TextXtra::getKeyboardFocus()
	uint32 _lastEventTime;
	uint32 _lastRollTime;
	uint32 _lastClickTime;
	uint32 _lastClickTime2;
	uint32 _lastClickReset;		// For the lastClick, startTimer resets it as well
	Common::Point _lastClickPos;
	Common::Point _lastMousePos;
	uint32 _lastKeyTime;
	uint32 _stageColor;
	Cast *_sharedCast;
	bool _allowOutdatedLingo;
	bool _hasChangedScripts = false;	// Changed ones, which are not compiled
	bool _useFastQuads = false;	// D7+
	bool _remapPalettesWhenNeeded;
	bool _updateMovieEnabled;
	bool _executionStyle10; // D10+: missing members, windows etc. are VOID
	bool _preLoadEventAbort; // no-op, everything is always preloaded
	Common::String _createdBy;
	Common::String _changedBy;
	Common::String _origDirectory;
	Common::String _copyrightInfo, _aboutInfo;	// D7+
	bool _hasCopyrightInfo = false, _hasAboutInfo = false;
	int _imageCompression = kImageCompressionStandard;	// D8+
	int _imageQuality = 80;
	Common::StringArray _xtraNames;		// The files of the Xtras which the movie needs
	Common::String _windowTitle, _windowTrayTooltip;	// D10+
	bool _isWindowTitleChanged = false;
	CastMemberID _defaultPalette;

	bool _videoPlayback;
	bool _updateLock = false;	// nothing is painted

	int _nextEventId;
	int _consumedEventId = 0;	// The last one which a behavior did not pass on
	int _inputEventId = 0;	// The one which runs now or ran last
	Common::Queue<LingoEvent> _inputEventQueue;

	int _selStart;
	int _selEnd;

	uint16 _currentHiliteChannelId;
	uint16 _lastEnteredChannelId;

	int _lastTimeOut;

	bool _isBeepOn;
	Common::HashMap<LEvent, int> _lastEventId;

	Common::String _script;

	// A flag to disable the event processing in the Movie
	// This flag will be set when the user's interaction (mouse and key events like mouseUp, keyUp)
	// shouldn't be recorded as movie event, which may cause undesirable change in the lingo script
	bool _inGuiMessageBox = false;

	// Set for a movie loaded inside a cast member. It shares the host's
	// window but never owns the stage, so loadArchive() must not resize
	// or recolour it.
	bool _isEmbedded = false;

	// An embedded movie whose channels are drawn above those of the stage, see overview.cpp
	bool _isClip = false;

	// In place of the one in the file, see accelerator.cpp
	int _acceleratorTempo = 0;
	Common::Point _acceleratorScreen;	// Size of the area to center it in, 0 if it is at the upper left

	// For an embedded movie, the movie that hosts it. Its scripts share the
	// host's handler scope, so getHandler() falls back to the parent.
	Movie *_parentMovie = nullptr;

private:
	Window *_window;
	DirectorEngine *_vm;
	Lingo *_lingo;
	Cast *_cast;
	Common::HashMap<int, Cast *> _casts;
	Common::HashMap<Common::String, int, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _castNames;
	Score *_score;

	uint32 _flags;

	Common::String _macName;

	bool _mouseDownWasInButton;
	Channel *_currentDraggedChannel;
	Common::Point _draggingSpriteOffset;
	Common::Point _lastDragPos;
	void dragSprite(const Common::Point &mousePos);
};

} // End of namespace Director

#endif
