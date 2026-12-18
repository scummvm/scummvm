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

#ifndef NGI_NEWROBINSON_NEWROBINSON_H
#define NGI_NEWROBINSON_NEWROBINSON_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/events.h"
#include "common/hashmap.h"
#include "common/list.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/str.h"
#include "common/stream.h"
#include "common/formats/winexe.h"

#include "graphics/wincursor.h"

#include "ngi/ngiarchive.h"
#include "ngi/ngi32vrt.h"
#include "ngi/adv/newrobinson/reader.h"
#include "ngi/adv/newrobinson/sound.h"

namespace NGI {

namespace Newrobinson {

class Game;
class Scene;
struct MiniGameMemory;
class MiniGameProbe;

typedef Common::SharedPtr<NlLibrary> LibraryPtr;
typedef Common::SharedPtr<Ngb> NgbPtr;
typedef Common::SharedPtr<Graphics::WinCursorGroup> CursorPtr;

/** The picture shown in this pass, left by Script_update (+2668, +3060) */
struct DrawState {
	bool _pending = false;
	NgbPtr _ngb;
};

/** A box of the screen, given by the INF and BAR files as ltrb or as x, y, w, h */
struct IntBox {
	int _a = 0;
	int _b = 0;
	int _c = 0;
	int _d = 0;
};

/** A movie of a script: its .MV library, the .SCR of it and the frames (Movie, 36 bytes) */
class Movie {
public:
	/** Movie_openArchive (40A870) */
	bool openArchive(Game &game, const Common::String &name);
	/** Movie_loadScript (40AA30) */
	bool loadScript(Game &game);
	/** Movie_unloadScript (40AAB0) */
	void unloadScript();
	/** Movie_close (40AB00) */
	void close();

	Common::String _name;
	LibraryPtr _lib;
	Common::Array<byte> _script;
	bool _scriptLoaded = false;
	bool _open = false;
};

/** A statement of a frame of a script: the keyword and its values */
struct Statement {
	Common::String _keyword;
	Common::String _args;
};

/** A frame of a script: the number of statements, the delay and the picture */
struct Frame {
	int _count = -1;
	int _delay = 0;
	Common::Array<Statement> _statements;
	Common::Array<byte> _picture;
	/** The picture of a preloaded frame as a frame of the library, made when it is first shown */
	NgbPtr _ngb;
};

/** Char_findPath (4105A0): the steps to the target, or to the nearest cell reached (ok 0) */
int findPath(Scene &scene, int moveType, int targetX, int targetY, int *out, int startX, int startY, int &ok);

/** One .FS animation script (Script, 108 bytes) */
class Script {
public:
	/** Script_load (415C40) */
	bool load(Game &game, const Common::String &name, const LibraryPtr &lib);
	/** Script_prepare (416480) */
	bool prepare(Game &game, const Common::String &name, bool preload, const LibraryPtr &lib);
	/** Script_adjustSoundDelays (416F60) */
	void adjustSoundDelays(Game &game);
	/** Script_hasKeyword (421770) */
	bool hasKeyword(const Common::String &keyword) const;
	/** Script_update (4165B0): runs the due frames and leaves the frame picture in draw */
	void update(Game &game, const int &x, const int &y, int flags, DrawState &draw);
	/** Script_showFrame (4169A0): the statements and the picture of one frame without waiting */
	void showFrame(Game &game, const int &x, const int &y, int frame, int flags, DrawState &draw);
	/** Script_stop (416B80) */
	void stop();
	/** Script_unload (416C00) */
	void unload();
	/** Script_runFrame (416D20): the statements of the current frame; the owner is Roby or Frid */
	void runFrame(Game &game, int mode, const char *owner);
	/** Script_runFrameAt (416E30) */
	void runFrameAt(Game &game, int frame, int mode, const char *owner);
	/** Script_play (416F20) */
	void play(int loop, int frame);

	Common::String _name;
	Movie _movie;
	int _shiftX = 0;
	int _shiftY = 0;
	int _totalFrames = 0;
	Common::Array<Frame> _frames;
	int _currentFrame = 0;
	int _nextTime = 0;
	bool _playing = false;
	bool _loop = false;
	bool _timed = false;
	bool _prepared = false;
	bool _parsed = false;
	bool _hasMovie = false;
	bool _preloaded = false;

private:
	/** The picture of the frame: the one that was preloaded or the member of the movie */
	NgbPtr picture(Game &game, int frame, int movieIndex);
	/** The wait of the frame in milliseconds at the speed of the game */
	static int frameWait(Game &game, int delay);
};

/** A variable of the game with a number (IntVar, 36 bytes) */
struct IntVariable {
	Common::String _name;
	int _value = 0;
};

/** A variable of the game with a text (CharVar and TextVar, 1054 bytes) */
struct TextVariable {
	Common::String _name;
	Common::String _text;
};

/** A sound of a scene: the name of the variable, the wave and its parameter (SoundVar, 64 bytes) */
struct SoundVariable {
	Common::String _name;
	Common::String _wave;
	int _param = 0;
	SoundPtr _sound;
	bool _loaded = false;
};

/** A cell of the grid of a scene (44 bytes): closed, and closed for every direction */
struct Cell {
	int _closed = 0;
	int _dir[10] = {};
};

/** A point of the closing of cells of an object or a character: the cell and the direction */
struct CellMark {
	int _x = 0;
	int _y = 0;
	int _dir = 0;
};

/** A thing of a scene (Object, 2680 bytes) */
class Object {
public:
	/** Object_load (40B550) */
	bool load(Game &game, const LibraryPtr &lib, const Common::String &name, int y, int zPerGrid);
	/** Object_start (40C3D0): in the scene with the number */
	bool start(Game &game, int scene);
	/** Object_update (40C540) */
	void update(Game &game);
	/** Object_draw (40C610) */
	void draw(Game &game);
	/** Object_stop (40C6B0) */
	void stop();
	/** Object_unload (40C710) */
	void unload();
	/** Object_openGrid (40C7F0): the cells the object closed are open again */
	void openGrid(Scene &scene);

	Common::String _name;
	Script _script;
	int _x = 0;
	int _y = 0;
	int _z = 0;
	int _zCoord = 0;
	Common::Array<IntBox> _zones;
	int _active = 0;
	bool _started = false;
	bool _loaded = false;
	bool _hasScript = false;
	int _cursor = 0;
	int _finished = 0;
	Common::String _text;
	Common::Array<CellMark> _closedVert;
	Common::Array<CellMark> _closedDir;
	bool _preloadFrames = false;
	DrawState _draw;
};

/** A person of the game (Character, 3088 bytes) */
class Character {
public:
	/** Char_load (40CA00) */
	bool load(Game &game, const Common::String &name);
	/** Char_start (40DAC0) */
	bool start(Game &game, const Common::String &name);
	/** Char_draw (40DD10) */
	void draw(Game &game);
	/** Char_update (40DDB0) */
	void update(Game &game);
	/** Char_stop (40FF50) */
	void stop();
	/** Char_unload (410020) */
	void unload();
	/** Char_playScript (4101D0): the script of the action by its name; false when there is none */
	bool playScript(Game &game, const Common::String &name, int approach);
	/** Char_endScript (4104F0) */
	void endScript();
	/** Char_walkTo (40F110): the cell of the point of the screen; false when the way is refused */
	bool walkTo(Game &game, int x, int y);
	/** The step of the way at an index; the one before the first is the z of the character */
	int pathAt(int index) const;
	/** The script that the do table has at an index; null outside the tables */
	Script *doScript(int index);
	/** The name of the script of the item in hand */
	Common::String itemScriptName(const Game &game) const;
	/** The script of the current step plays */
	bool currentDoPlaying() const;

	Common::String _name;
	Common::Array<Script> _doScripts;
	int _doTable[100] = {};
	int _currentDo = 0;
	int _chain = 0;
	IntBox _lookBox;
	LibraryPtr _lib;
	Common::Array<Script> _fonScripts;
	int _fonCount = 0;
	Script _action;
	int _scriptActive = 0;
	int _currentFon = 0;
	int _idleTime = 0;
	int _idleShown = 0;
	int _okClip = 0;
	int _moveType = 0;
	int _x = 0;
	int _y = 0;
	int _z = 0;
	/** The steps of the walk; the cell before the first one is the z of the character */
	int _path[200] = {};
	int _pathLen = 0;
	int _pathPos = 0;
	int _lastX = 0;
	int _lastY = 0;
	int _walking = 0;
	int _visible = 0;
	bool _started = false;
	bool _loaded = false;
	int _queuedAction = 0;
	int _drawnThisFrame = 0;
	Common::Array<int> _items;
	int _hidden = 0;
	Common::Array<CellMark> _gridToClose;
	int _hasTarget = 0;
	int _targetX = 0;
	int _targetY = 0;
	int _targetObject = -1;
	DrawState _draw;
};

/** An item of the bar (260 bytes): the name, the text, the place and a flag */
struct BarItem {
	Common::String _name;
	Common::String _text;
	int _x = 0;
	int _y = 0;
	int _flag = 0;
	/** The picture of the item and the one under the cursor, and the cursor of the item */
	NgbPtr _normal;
	NgbPtr _highlight;
	CursorPtr _cursor;
};

/** The bar of the screen: the boxes and the items of BAR.BAR (Bar, 904 bytes) */
class Bar {
public:
	/** Bar_parse (401740) */
	bool parse(Game &game, const Common::String &name);
	/** Bar_create (402F50): the pictures of BAR.DAT and the context of the bar */
	bool create(Game &game);
	/** Bar_layoutInventory (4044E0): the items of the character that is led in the bar */
	void layoutInventory(Game &game);
	/** Bar_update (403BC0) */
	void update(Game &game);
	/** Bar_setText (405C30): the text window; mode 1 (cursor text) waits for a mouse move */
	void setText(Game &game, const Common::String &text, int mode);
	/** Bar_onClick (404DF0) */
	void onClick(Game &game);
	/** Bar_updateHover (404990) */
	void updateHover(Game &game);
	/** Bar_addItem (405020): the master list item goes to the character; -1 if there is none */
	int addItem(Game &game, const Common::String &item, const Common::String &owner);
	/** Bar_removeItem (405190): the item of the shown list leaves the items of the character */
	void removeItem(Game &game, const Common::String &item, const Common::String &owner);
	/** Bar_scrollToItem (405D10): the first item that the bar shows */
	void scrollToItem(Game &game, int item);

	Common::SharedPtr<Vrt> _ctx;
	Common::Array<byte> _palette;
	/** The items of the led character in the order of the bar (the list the bar shows) */
	Common::Array<BarItem> _shown;

	LibraryPtr _lib;
	bool _drawBar = false;
	Common::String _barData;
	IntBox _barLTWH;
	IntBox _characterBox;
	IntBox _textBox;
	IntBox _inventoryLTWH;
	int _invMaskLeft = 0;
	int _invMaskTop = 0;
	Common::Array<BarItem> _items;
	/** The cursors of the objects of the scenes (ADV1 ...); the first one is the cursor of the bar */
	Common::Array<BarItem> _advancedItems;
	int _itemWidth = 0;
	int _itemHeight = 0;
	int _itemsDisplayed = 0;
	IntBox _leftArrowBox;
	IntBox _rightArrowBox;
	IntBox _scisorsBox;
	IntBox _saveBox;
	int _scrollDescret = 0;
	int _fontHeight = 0;
	int _textDelay = 0;
	bool _started = false;
	bool _loaded = false;

	/** The pictures of BAR.DAT: strip, faces of the character, text window, inventory mask */
	NgbPtr _strip;
	NgbPtr _faces[3];
	NgbPtr _textWindow;
	NgbPtr _invMask;
	NgbPtr _map[3];
	NgbPtr _menu[2];
	NgbPtr _left[3];
	NgbPtr _right[3];
	Common::Array<byte> _font;
	/** The state of the buttons: the arrows, the map, the menu and the face (the pressed one is 1) */
	int _leftState = 0;
	int _rightState = 0;
	int _mapState = 0;
	int _menuState = 0;
	int _faceState = 0;
	/** The inventory scroll: direction (4 left, 6 right), step, steps of a move, item distance */
	int _scrollDir = 0;
	int _scrollStep = 0;
	int _scrollSteps = 0;
	int _scrollSpacing = 0;
	uint32 _scrollTime = 0;
	/** The text window: text, page start, shown flag, end time, page time, pages left */
	Common::String _text;
	int _textOffset = 0;
	int _textActive = 0;
	uint32 _textEnd = 0;
	int _textDuration = 0;
	int _pagesLeft = 0;
	int _textRedraw = 0;
	/** Bar_drawText (405560): the page goes to the context; returns where the next page begins */
	int drawText(Game &game, int advance);
};

/** A place of the game (Scene, 1296 bytes) */
class Scene {
public:
	/** Scene_load (4119D0) */
	bool load(Game &game, const Common::String &name);
	/** Scene_gridIndex (408CD0) */
	int gridIndex(int x, int y) const;
	/** Scene_start (4139C0) */
	bool start(Game &game, const Common::String &name);
	/** Scene_stop (414B60) */
	void stop(Game &game);
	/** Scene_unload (414D40) */
	void unload(Game &game);
	/** Scene_update (414230) */
	void update(Game &game);
	/** Scene_buildDrawOrder (414860) */
	void buildDrawOrder(Game &game);
	/** Scene_drawBackground (414A00) */
	void drawBackground();
	/** Scene_clearAndPresent (414AA0) */
	void clearAndPresent(Game &game);
	/** Scene_scrollStep (414E90) */
	void scrollStep();
	/** Scene_hitTest (4151A0): the object under the point, its number in object */
	bool hitTest(Game &game, int x, int y, int &object);
	/** Scene_setCellClosed (415510): the cell of the character in name (empty: absolute) */
	void setCellClosed(Game &game, const Common::String &name, int x, int y, int closed);
	/** Scene_setCellDirClosed (4155D0) */
	void setCellDirClosed(Game &game, const Common::String &name, int x, int y, int dir, int closed);
	/** Scene_shiftScreen (415690) */
	void shiftScreen(int x, int y);
	/** Scene_applyObjectZones (4157C0): the cells of the active objects are closed */
	void applyObjectZones();
	/** Scene_adjustObjectScripts (415B20) */
	void adjustObjectScripts(Game &game);
	/** Scene_applySoundVolume (415B80) */
	void applySoundVolume(Game &game);

	bool _started = false;
	bool _loaded = false;
	Common::String _name;
	Common::String _screenName;
	LibraryPtr _lib;
	int _screenWidth = 0;
	int _screenHeight = 0;
	int _scrollX = 0;
	int _scrollY = 0;
	int _scrollParX = 0;
	int _scrollParY = 0;
	int _scrollDescX = 0;
	int _scrollDescY = 0;
	int _leftTopGridX = 0;
	int _leftTopGridY = 0;
	int _gridShiftX = 0;
	int _gridShiftY = 0;
	int _gridSizeX = 0;
	int _gridSizeY = 0;
	int _gridColumns = 0;
	int _gridRows = 0;
	int _zPerGrid = 0;
	Common::Array<SoundVariable> _soundVars;
	Common::Array<int> _soundStarts;
	Common::Array<TextVariable> _textVars;
	Common::Array<Cell> _grid;
	Common::Array<Object> _objects;
	Common::String _barName;
	Common::String _music;

	/** A thing in the order of the drawing: an object or a character */
	struct DrawEntry {
		bool _object = false;
		int _index = 0;
	};

	/** The pictures and the shade tables of the scene (the .DAT of the scene) */
	LibraryPtr _dat;
	FadeTable _fade;
	Common::Array<byte> _palette;
	NgbPtr _background;
	Common::SharedPtr<Vrt> _ctx;
	/** The scene scrolls in a direction (+88, +92), and the place it scrolls to (+112, +116) */
	bool _scrollableX = false;
	bool _scrollableY = false;
	int _targetX = 0;
	int _targetY = 0;
	Common::Array<DrawEntry> _drawOrder;
	/** The sounds that the Sound statement makes (the 16 slots at +160) */
	SoundVariable _dynamic[16];
	int _ambientIndex = 0;
	int _ambientTime = 0;
};

/** The game (Game, global 4732C8): the files, scenes, characters and variables */
class Game {
public:
	/** Game_loadStartup (417480): the directories of the game and STARTUP.INF in them */
	bool loadStartup(const Common::String &dataDir, const Common::String &startupName);

	/** scene_find (41E610): the position of the scene, -1 when there is none */
	int sceneFind(const Common::String &name) const;
	/** character_find (41E460) */
	int characterFind(const Common::String &name) const;
	/** object_find (41E7C0) */
	int objectFind(const Common::String &sceneName, const Common::String &name) const;
	/** item_find (41F0C0): in the items of the bar (1) or the displayed ones (0) */
	int itemFind(const Common::String &name, int list) const;
	/** intVar_find (41F630) */
	int intVarFind(const Common::String &name) const;
	/** charVar_find (41F7D0) */
	int charVarFind(const Common::String &name) const;
	/** textVar_find (41F480): in the current scene */
	int textVarFind(const Common::String &name) const;
	/** soundVar_find (41F980): in the current scene */
	int soundVarFind(const Common::String &name) const;
	/** text_readLine (41F3D0): the line n of TEXT.DAT */
	void textReadLine(int line, Common::String &out, int maxLen);

	/** The folder of the files of a scene and the others, below the game folder */
	Common::Path _sceneDir;
	Common::Path _movieDir;
	Common::Path _waveDir;
	Common::Path _charDir;
	Common::Path _barDir;
	Common::Path _dataDir;
	LibraryPtr _startupLib;
	LibraryPtr _waveLib;
	Common::ScopedPtr<Common::WinResources> _exeResources;
	CursorPtr _waitCursor;
	TextBuffer _text;
	bool _loaded = false;
	Common::Array<Scene> _scenes;
	/** The scene the game starts in, the one with the star in STARTUP.INF */
	int _sceneIndex = -1;
	Common::Array<Character> _characters;
	int _currentChar = 0;
	Common::Array<IntVariable> _intVars;
	Common::Array<TextVariable> _charVars;
	Bar _bar;
	int _gridDebug = 0;
	/** The game speed (g_speedIndex, 0 .. 10) and the time of the pass (g_now) */
	int _speedIndex = 2;
	uint32 _now = 0;

	/** The library of a movie by its name, one for all scripts that name it */
	LibraryPtr openMovie(const Common::String &name);

	// ---- the program: the display, the clock and the input (App_* and globals) ----

	Game();

	/** app_init (409060): the logo, startup file, bar and first scene; false stops the game */
	bool init();
	/** timeGetTime */
	uint32 timeNow() const;
	/** ngiSetPalette (0, -256, palette): 256 entries of B, G, R, 0; drawn pictures keep theirs */
	void setPalette(const Common::Array<byte> &bgr0);
	void setPalette(const byte *bgr0);
	/** palette_fadeOut (4097F0): the colours fade to black; -1 when a key or the button was pressed */
	int fadeOut(Vrt &ctx, byte *palette);
	/** palette_fadeIn (409A20): the colours come up from black */
	int fadeIn(Vrt &ctx, const byte *palette);
	/** A key or the left button was released since the last look (taken from the queue) */
	bool takeKeyOrButton();
	/** Sleep: the events of the host are still taken */
	void sleepMs(uint32 ms);
	/** vrtFlush: the picture of the context is sent to the screen with the colours of the palette */
	void flush(Vrt &ctx);
	/** vrtRedrawRect: sends a part of the last flushed picture again with the current palette */
	void redraw(Vrt &ctx, int x1, int y1, int x2, int y2);
	/** The converted part of the screen goes to the host */
	void show(const Common::Rect &area);
	/** The events of the host are put in the queue, a quit is seen by shouldQuit */
	void pumpEvents();
	/** The messages of the window: the queue is emptied and the handlers run */
	void handleEvents();
	/** App_OnIdle (421CA0): one pass of the game */
	void onIdle();
	/** app_idleStep (408B60) */
	bool idleStep();
	/** app_present (408BC0) */
	void present();
	/** app_quit (408D70) */
	void quit();
	/** The handlers of the main window */
	void onLButtonDown();
	void onLButtonUp();
	void onRButtonDown();
	void onKeyDown();
	void onSetFocus();
	/** Game_updateMouse (418C90): the cursor and the scrolling at the edge */
	void updateMouse();
	/** Game_adjustScriptSoundDelays (419180), Game_applySoundVolume (4191E0) */
	void adjustScriptSoundDelays();
	void applySoundVolume();
	/** script_runStatement (419FF0): a statement of a frame; owner is the character of the script */
	void runStatement(const Common::String &keyword, const Common::String &args, const char *owner);
	/** rect_containsPoint (41E2D0): the rectangle includes its right and bottom */
	static bool containsPoint(int x, int y, int left, int top, int right, int bottom) {
		return x >= left && x <= right && y >= top && y <= bottom;
	}
	/** rand () of the C library: 0 .. 32767 */
	int rand15() const;
	/** The volume of the sound effects (an option 0 .. 5000 as DirectSound has it) */
	int sfxVolume() const { return Sound::volumeOf(_sfxVolume); }
	int musicVolume() const { return Sound::volumeOf(_musicVolume); }

	/** scene_go (41ED60): the scene stops and another one starts with the scroll at a cell */
	void sceneGo(const Common::String &name, int x, int y);
	/** object_create (41E9A0), object_delete (41EC90) */
	void objectCreate(const Common::String &scene, const Common::String &object, const Common::String &person, int x, int y);
	void objectDelete(const Common::String &scene, const Common::String &object);
	/** The cursor of resource 247 (the arrow with the hourglass), and a cursor of the exe by name */
	void setWaitCursor();
	void setCursor(const CursorPtr &cursor);
	CursorPtr loadCursor(const Common::String &name);
	/** OptionsMenu_create, OptionsMenu_run, OptionsMenu_destroy (the menu that the bar opens) */
	void runOptionsMenu();
	/** StartGame (419FF0): MiniGame (number, ..., param, volume); true when the game is won */
	bool startMiniGame(int number, int param);
	/** avi_play (40AB70) */
	void showNavMovie(const Common::String &name);

	/** Game_save (41FBA0), Game_load (420600): the state as the original writes it */
	void saveState(Common::WriteStream &out);
	bool loadState(Common::ReadStream &in);
	/** The slot files: a wrapper with the menu preview, the state and the launcher footer */
	bool saveSlot(int slot, const Common::String &description, bool isAutosave, const Common::Array<byte> &thumbnail);
	bool loadSlot(int slot);
	static bool readSlot(Common::SeekableReadStream &in, Common::Array<byte> &thumbnail, uint32 &stateAt);
	/** The new game: the state in begin.bgi */
	bool loadBegin();
	/** The preview that a slot shows: the scene in the size of a slot, a raw NGB frame */
	void makeThumbnail(Common::Array<byte> &frame);
	/** app_showLogo (40A1D0) */
	void showLogo();
	/** OptionsMenu_show (4097A0) */
	void showMenu();
	/** Object_actionScriptName (41E320): the script of the item that is chosen on the object */
	Common::String objectActionScriptName(int object);
	/** The scene that is shown (g_scene); a game that is not started has none */
	Scene &scene() { return _scenes[_sceneIndex]; }
	/** The character that the player leads */
	Character &current() { return _characters[_currentChar]; }

	// The state of the program (the globals 46D350 .. 473C00)
	bool _soundOn = true;
	int _sfxVolume = 4500;
	int _musicVolume = 5000;
	int _sliderThird = 2000;
	SoundPtr _music;
	Common::String _musicName;
	/** g_idleEnabled, the menu: g_menuActive, g_menuPending and g_firstRun */
	bool _idleEnabled = false;
	int _menuActive = 1;
	int _menuPending = 1;
	int _firstRun = 1;
	int _quit = 0;
	/** g_mouseOn: SetMouse; g_walkEnabled: the walking */
	int _mouseOn = 1;
	int _walkEnabled = 0;
	int _barLocked = 0;
	int _interrupt = 0;
	int _mapEnabled = 0;
	int _endGame = 0;
	int _scriptAbort = 0;
	int _clearScreen = 0;
	int _inMiniGame = 0;
	int _clickPending = 0;
	int _clickWorldX = 0;
	int _clickWorldY = 0;
	int _hoverCursor = 0;
	int _mouseDown = 0;
	int _mouseMoved = 0;
	int _mouseInBar = 0;
	int _barRedrawFlag = 0;
	int _skipPresent = 0;
	int _windowFix = 1000;
	int _activeItem = 0;
	/** The first item that the bar shows */
	int _barFirstItem = 0;
	int _otherChar = 0;
	/** The If statements that are open: the depth and the condition of each */
	int _ifDepth = 0;
	int _ifCond[52] = {};
	/** The objects that are updated again after the ones of the scene (dword_473800) */
	Common::Array<int> _redrawObjects;
	Common::Point _cursorPos;
	/** The messages of the window that are not handled yet */
	Common::List<Common::Event> _events;

	/** The colours of the display, red, green and blue of every entry */
	byte _colors[256][3] = {};
	/** The display in 256 colours: what the flushes of the contexts made */
	Graphics::ManagedSurface _indexed;
	/** The variables of MiniGame.dll that stay between two calls */
	Common::SharedPtr<MiniGameMemory> _miniMemory;
	/** A script that plays a mini game without a player (the self tests); null in the game */
	MiniGameProbe *_miniProbe = nullptr;

private:
	Common::HashMap<Common::String, LibraryPtr, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _movies;
};

/** rsLoad of a picture of the library: null when it is not a frame */
NgbPtr loadPicture(const NlLibrary &lib, int index);
/** The sound of a wave of WAVE.DAN: null when it is not there */
SoundPtr loadSound(Game &game, const Common::String &name, int copies, Audio::Mixer::SoundType type);

/** g_speedFactor (46DB70) of the speed 0 .. 10 */
float speedFactor(int speed);
/** g_speedFrequency (46DB40) of the speed 0 .. 10 */
int speedFrequency(int speed);

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
