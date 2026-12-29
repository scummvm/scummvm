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

#ifndef DIRECTOR_DIRECTOR_H
#define DIRECTOR_DIRECTOR_H

#include "common/bitarray.h"
#include "common/hash-ptr.h"
#include "common/gui_options.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/types.h"
#include "director/util.h"
#include "director/detection.h"

#define GAMEOPTION_GAMMA_CORRECTION GUIO_GAMEOPTIONS1
#define GAMEOPTION_TRUE_COLOR GUIO_GAMEOPTIONS2

namespace Common {
class MacResManager;
class SeekableReadStream;
class SeekableReadStreamEndian;
}

namespace Graphics {
class Primitives;
class MacWindowManager;
struct MacPlotData;
struct WinCursorGroup;
typedef Common::Array<const byte *> MacPatterns;

class ManagedSurface;
}

namespace Director {

class Archive;
class MacArchive;
class Cast;
class Debugger;
class DirectorSound;
class Lingo;
class LingoProfiler;
class Movie;
class Window;
class WindowVW;
struct Picture;
class Score;
class Channel;
class CastMember;
class Stxt;

enum {
	kDebugLingoExec	= 1,
	kDebugCompile,
	kDebugLoading,
	kDebugImages,
	kDebugText,
	kDebugEvents,
	kDebugParse,
	kDebugCompileOnly,
	kDebugSlow,
	kDebugFast,
	kDebugNoLoop,
	kDebugNoBytecode,
	kDebugFewFramesOnly,
	kDebugPreprocess,
	kDebugScreenshot,
	kDebugDesktop,
	kDebug32bpp,
	kDebugEndVideo,
	kDebugLingoStrict,
	kDebugSound,
	kDebugConsole,
	kDebugXObj,
	kDebugLingoThe,
	kDebugPaused,
	kDebugPauseOnLoad,
	kDebugSaving,
	kDebugPaths,
	kDebugOpenGL,
};

enum {
	GF_DESKTOP   = 1 << 0,
	GF_640x480   = 1 << 1,
	GF_TRUECOLOR = 1 << 2,
	GF_GAMMA     = 1 << 3,
};

struct MovieReference {
	Common::String movie;
	Common::String frameS;
	int frameI;

	MovieReference() { frameI = -1; }
};

struct StartMovie {
	Common::String startMovie;
	int16 startFrame;

};

struct StartOptions {
	StartMovie startMovie;
	Common::String startupPath;
};

struct PaletteV4 {
	CastMemberID id;
	const byte *palette;
	int length;

	PaletteV4(CastMemberID i, const byte *p, int l) : id(i), palette(p), length(l) {}
	PaletteV4() : id(), palette(nullptr), length(0) {}
};

struct MacShape {
	InkType ink;
	byte spriteType;
	uint32 foreColor;
	uint32 backColor;
	int lineSize;
	uint pattern;

	Picture *tile;
	const Common::Rect *tileRect;

	Graphics::MacPlotData *pd;
};

struct PatternTile {
	Picture *img = nullptr;
	Common::Rect rect;

	~PatternTile();
};

const int SCALE_THRESHOLD = 0x100;

// The inks lighten and darken, for one component
byte tintColor(InkType ink, int src, int foreColor, int backColor);

// The palette indexes for colors with 5 bits per component. Boxes around the colors
// of the palette grow in turn until they meet others, so it is not always the
// nearest color.
class InverseTable {
public:
	const byte *update(const byte *palette, int size, bool isQuickDraw = false);	// Palettes have up to 256 colors

private:
	void fillQuickDraw();

	byte _table[1 << 15];
	byte _palette[256 * 3];
	int _size = 0;
};

// Converts colors to 8 or 16 bits. Half of the error goes to the next pixel, the other half to the one below.
class ColorDither {
public:
	// Without a table the colors get 16 bits. The palette has RGB triplets.
	ColorDither(int width, const byte *inverseTable, const byte *palette);

	uint32 convert(int x, uint32 color);	// For each row from the left. Returns an index or a color

private:
	const byte *_inverseTable;
	const byte *_palette;
	Common::Array<int> _errors;	// Three for each pixel, the ones of the last row are replaced from the left
};

class DirectorEngine : public ::Engine {
public:
	DirectorEngine(OSystem *syst, const DirectorGameDescription *gameDesc);
	~DirectorEngine() override;

	// Detection related functions

	DirectorGameGID getGameGID() const;
	const char *getGameId() const;
	uint16 getDescriptionVersion() const;
	uint16 getVersion() const { return _version; }
	void setVersion(uint16 version);
	void updateWordWrapMode();
	Common::Platform getPlatform() const;
	Common::Language getLanguage() const;
	uint32 getGameFlags() const;
	bool isDemo() const;
	Common::String getTargetName() { return _targetName; }
	const char *getExtra();
	Common::String getRawEXEName() const;
	Common::String getEXEName() const;
	StartMovie getStartMovie() const;
	void parseOptions();
	Graphics::MacWindowManager *getMacWindowManager() const { return _wm; }
	Lingo *getLingo() const { return _lingo; }
	Window *getStage() const { return _stage; }
	Window *getCurrentWindow() const { return _currentWindow; }
	Window *getFrontWindow() const;
	Window *getActiveWindow() const;
	WindowVW *getWindowVW();
	Window *getOrCreateWindow(Common::String &name);
	void forgetWindow(Window *window);
	Window *findWindow(const Common::String &name);	// By its name, or "Stage"
	bool isWindowRegistered(Window *window) const;
	void setCurrentWindow(Window *window);
	Window *getCursorWindow() const { return _cursorWindow; }
	void setCursorWindow(Window *window) { _cursorWindow = window; }
	bool _isCursorHidden = false;
	bool _isCursorObscured = false;	// By typing, until the mouse moves
	bool _isActive = true;	// Has the focus of the desktop
	Movie *getCurrentMovie() const;
	void setCurrentMovie(Movie *movie);
	Common::SharedPtr<Archive> getMainArchive() const { return _mainArchive; }
	void setMainArchive(Common::SharedPtr<Archive> archive) { _mainArchive = archive; }
	// A projector plays the movies of its list once and quits
	bool isProjector() const { return _isProjector; }
	void setPlayList(const Common::StringArray &movies);
	Common::String getNextProjectorMovie();
	Common::String getCurrentPath() const;
	Common::String getRootPrefix() const;	// What scripts see as the folder of the game
	Common::String getCurrentAbsolutePath();
	Common::Path getStartupPath() const;

	// graphics.cpp
	bool hasFeature(EngineFeature f) const override;

	void addPalette(CastMemberID &id, const byte *palette, int length);
	void setMac16Palette(const byte *palette);
	bool setPalette(const CastMemberID &id);
	void setPalette(const byte *palette, uint16 count);
	void shiftPalette(int startIndex, int endIndex, bool reverse);
	void syncPalette();
	void clearPalettes();
	PaletteV4 *getPalette(CastMemberID id);
	bool hasPalette(CastMemberID id);
	void loadDefaultPalettes();

	const Common::HashMap<CastMemberID, PaletteV4> &getLoadedPalettes() { return _loadedPalettes; }
	PaletteV4 getSmallPalette(uint bitsPerPixel, const CastMemberID &id) const;

	const Common::FSNode *getGameDataDir() const { return &_gameDataDir; }
	const byte *getPalette() const { return _currentPalette; }
	uint16 getPaletteColorCount() const { return _currentPaletteLength; }

	void loadPatterns();
	Picture *getTile(int num);
	const Common::Rect &getTileRect(int num);
	uint32 transformColor(uint32 color);
	int getColorIndex(uint32 color);	// The reverse of transformColor()
	int findColorIndex(byte r, byte g, byte b) const;	// The nearest color, as Lingo tells it
	Graphics::MacPatterns &getPatterns();
	void setCursor(DirectorCursor type);
	void draw();

	Graphics::Primitives *getInkPrimitives();
	const byte *getInverseTable();	// For the current palette
	// Pictures get the colors of this palette when they are drawn at 8 bits. The caller deletes the surface.
	Graphics::Surface *mapToPalette(const Graphics::Surface &source, const byte *sourcePalette, int sourceCount, const byte *palette, int count, bool isDithered);
	bool hasQuickDrawInks() const;
	bool hasOldWindowsInks() const { return getVersion() < 700 && !hasQuickDrawInks(); }	// Do the inks calculate like QuickDraw?
	uint32 getColorBlack();
	uint32 getColorWhite();

	void loadKeyCodes();
	void setMachineType(int machineType);
	Common::CodePage getPlatformEncoding();

	Archive *createArchive();
	Common::SharedPtr<Archive> openArchive(const Common::Path &movie);
	void addArchiveToOpenList(const Common::Path &path);
	Archive *loadEXE(const Common::Path &movie);
	Archive *loadEXEv3(Common::SeekableReadStream *stream);
	Archive *loadEXEv4(Common::SeekableReadStream *stream);
	Archive *loadEXEv5(Common::SeekableReadStream *stream);
	Archive *loadEXEv7(Common::SeekableReadStream *stream);
	Archive *loadEXERIFX(Common::SeekableReadStream *stream, uint32 offset);
	Archive *loadMac(const Common::Path &movie);

	bool desktopEnabled();

	// events.cpp
	bool pollEvent(Common::Event &event);
	bool flushInputEvents();
	bool processSysEvents(bool captureClick = false, bool skipWindowManager = false);
	void processEventQUIT();
	void processFocusEvent(bool isActive);
	int getMacTicks();
	Common::Array<Common::Event> _injectedEvents;

	// game-quirks.cpp
	bool lingoOpenWrapper(const char *target, Common::Platform platform, const Common::String &whichApplication, const Common::String &whichDocument);
	void gameQuirks(const char *target, Common::Platform platform);
	void loadSlowdownCooloff(uint32 delay = 2000);

	void delayMillis(uint32 delay);

public:
	RandomState _rnd;
	Graphics::MacWindowManager *_wm;
	Graphics::PixelFormat _pixelformat;
	InverseTable _imageInverseTable;	// The last one of an image
	uint _ditheredRows = 0;	// Of imported pictures, the pattern goes on with the next picture

	uint32 _debugDraw = 0;

public:
	int _colorDepth;
	Common::HashMap<int, int> _KeyCodes;
	int _machineType;
	bool _centerStage;
	char _dirSeparator;
	bool _fixStageSize;
	Common::SharedPtr<Archive> _mainArchive;
	bool _isProjector = false;
	Common::StringArray _playList;	// The movies which come after the present one
	Common::Rect _fixStageRect;
	Common::List<Common::String> _extraSearchPath;
	bool _emulateMultiButtonMouse;

	// Owner of all Archive objects.
	Common::HashMap<Common::Path, Common::SharedPtr<Archive>, Common::Path::IgnoreCaseAndMac_Hash, Common::Path::IgnoreCaseAndMac_EqualTo> _allSeenResFiles;
	// Handles to resource files that were opened by OpenResFile.
	Common::HashMap<Common::Path, Common::SharedPtr<Archive>, Common::Path::IgnoreCaseAndMac_Hash, Common::Path::IgnoreCaseAndMac_EqualTo> _openResFiles;
	// List of all currently open resource files
	Common::List<Common::Path> _allOpenResFiles;

	Common::Array<Graphics::WinCursorGroup *> _winCursor;


protected:
	Common::Error run() override;

public:
	const DirectorGameDescription *_gameDescription;
	Common::HashMap<Common::String, Common::String> _cachedSaveFiles;
	Common::FSNode _gameDataDir;
	CastMemberID *_clipBoard;
	uint32 _wmMode;
	uint16 _wmWidth;
	uint16 _wmHeight;
	CastMemberID _lastPalette;
	CastMemberID _lastPuppetPalette;

	// used for quirks
	byte _fpsLimit;
	void (*_deskAccessory)() = nullptr;	// Opened, but runs after the next frame
	TimeDate _forceDate;
	uint32 _loadSlowdownFactor;
	uint32 _loadSlowdownCooldownTime;
	int _fileIOType;
	bool _vfwPaletteHack;

	uint16 _key; // Of the key event which was handled last
	int _keyCode;
	uint16 _pressedKey; // Of the last key pressed, its event may still wait
	int _pressedKeyCode;
	Common::KeyCode _heldKey; // Nothing if it is released again
	Common::HashMap<int, bool> _pressedKeys; // By Common::KeyCode, also modifiers
	byte _keyFlags;

	LingoProfiler *_lingoProfiler = nullptr;

private:
	byte _currentPalette[768];
	uint16 _currentPaletteLength;
	bool _gammaCorrection;
	bool _grayscale;	// A monitor without colors, for the versions before D2
	Lingo *_lingo;
	uint16 _version;

	Window *_stage;
	Common::Array<Window *> _windowList;
	WindowVW *_windowVW = nullptr;
	Common::Array<Window *> _windowsToForget;
	Window *_currentWindow;
	Window *_cursorWindow;

	Graphics::MacPatterns _director3Patterns;
	Graphics::MacPatterns _director3QuickDrawPatterns;
	PatternTile _builtinTiles[kNumBuiltinTiles];

	Common::HashMap<CastMemberID, PaletteV4> _loadedPalettes;
	byte _customMac16Palette[16 * 3];
	bool _hasCustomMac16Palette = false;

	Graphics::ManagedSurface *_surface;
	Graphics::Primitives *_primitives;
	InverseTable _inverseTable;

	StartOptions _options;

public:
	const Common::Array<Window *> *getWindowList() { return &_windowList; }

	int _tickBaseline;
	Common::Path _traceLogFile;
	Common::String _traceLogFileName;	// As the movie wrote it

	uint16 _framesRan = 0; // used by kDebugFewFramesOnly
	bool _noFatalLingoError = false;

	bool _firstMovie = true;
};

// An extension of MacPlotData for interfacing with inks and patterns without
// needing extra surfaces.
struct DirectorPlotData {
	DirectorEngine *d = nullptr;
	Graphics::ManagedSurface *dst = nullptr;

	Common::Rect destRect;
	Common::Point srcPoint;

	Graphics::ManagedSurface *srf = nullptr;
	Graphics::ManagedSurface *srfMask = nullptr;
	MacShape *ms = nullptr;

	SpriteType sprite = kInactiveSprite;
	bool oneBitImage = false;
	bool inkLimitations = false;	// of movies up to Director 6
	InkType ink = kInkTypeCopy;
	uint32 colorWhite;
	uint32 colorBlack;
	int alpha = 0;
	bool isMaskAlpha = false;	// The mask is the alpha channel of the bitmap

	uint32 backColor;
	uint32 foreColor;
	bool applyColor = false;
	bool isMaskColored = false;
	const byte *inverseTable = nullptr;	// Set by findColor()
	bool hasTint = false;	// The components below are set, by drawPoint()
	byte tintFore[3], tintBack[3];
	Common::BitArray *drawnPixels = nullptr;	// Of a shape, inside destRect

	// graphics.cpp
	uint32 findColor(byte r, byte g, byte b);
	void setApplyColor();
	uint32 preprocessColor(uint32 src);
	uint32 mixColors(uint32 old, uint32 color, const byte *levels);
	void inkBlitShape(Common::Rect &srcRect);
	void inkBlitSurface(Common::Rect &srcRect, const Graphics::Surface *mask);

	DirectorPlotData(DirectorEngine *d_, SpriteType s, InkType i, int a, uint32 b, uint32 f) : d(d_), sprite(s), ink(i), alpha(a), backColor(b), foreColor(f) {
		colorWhite = d->_wm->_colorWhite;
		colorBlack = d->_wm->_colorBlack;
	}

	DirectorPlotData(const DirectorPlotData &old) : d(old.d), sprite(old.sprite),
	                                                ink(old.ink), alpha(old.alpha), isMaskAlpha(old.isMaskAlpha),
	                                                backColor(old.backColor), foreColor(old.foreColor),
	                                                srf(old.srf), dst(old.dst),
	                                                destRect(old.destRect), srcPoint(old.srcPoint),
	                                                colorWhite(old.colorWhite), colorBlack(old.colorBlack),
	                                                applyColor(old.applyColor),
	                                                oneBitImage(old.oneBitImage), inkLimitations(old.inkLimitations) {
		if (old.ms) {
			ms = new MacShape(*old.ms);
		} else {
			ms = nullptr;
		}
	}

	DirectorPlotData &operator=(const DirectorPlotData &);

	~DirectorPlotData() {
		if (ms)
			delete ms;
	}
};

// The first pixel of a row of an oval drawn by QuickDraw, or the width if the row is empty
int getMacOvalStart(int width, int height, int y);
bool getMacLineSpan(Common::Point from, Common::Point to, int penWidth, int penHeight, int y, int &left, int &right);

extern DirectorEngine *g_director;
extern Debugger *g_debugger;

} // End of namespace Director

#endif
