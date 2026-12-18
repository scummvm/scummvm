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
#include "common/hashmap.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/ngiarchive.h"
#include "ngi/adv/newrobinson/reader.h"

namespace NGI {

namespace Newrobinson {

class Game;

typedef Common::SharedPtr<NlLibrary> LibraryPtr;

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
};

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
	int _handle = 0;
	int _flag = 0;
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
	int _drawOwns = 0;
	int _drawPending = 0;
};

/** A person of the game (Character, 3088 bytes) */
class Character {
public:
	/** Char_load (40CA00) */
	bool load(Game &game, const Common::String &name);
	/** Char_start (40DAC0) */
	bool start(Game &game, const Common::String &name);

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
};

/** An item of the bar (260 bytes): the name, the text, the place and a flag */
struct BarItem {
	Common::String _name;
	Common::String _text;
	int _x = 0;
	int _y = 0;
	int _flag = 0;
};

/** The bar of the screen: the boxes and the items of BAR.BAR (Bar, 904 bytes) */
class Bar {
public:
	/** Bar_parse (401740) */
	bool parse(Game &game, const Common::String &name);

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
	Common::Array<Common::String> _advancedItems;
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
	int _state = 0;
	bool _started = false;
	bool _loaded = false;
};

/** A place of the game (Scene, 1296 bytes) */
class Scene {
public:
	/** Scene_load (4119D0) */
	bool load(Game &game, const Common::String &name);
	/** Scene_gridIndex (408CD0) */
	int gridIndex(int x, int y) const;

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
	/** The scene that is shown (g_scene), -1 before the first one starts */
	int _shownScene = -1;
	/** The game speed (g_speedIndex, 0 .. 10) and the time of the pass (g_now) */
	int _speedIndex = 2;
	uint32 _now = 0;

	/** The library of a movie by its name, one for all scripts that name it */
	LibraryPtr openMovie(const Common::String &name);

private:
	Common::HashMap<Common::String, LibraryPtr, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _movies;
};

/** g_speedFactor (46DB70) of the speed 0 .. 10 */
float speedFactor(int speed);
/** g_speedFrequency (46DB40) of the speed 0 .. 10 */
int speedFrequency(int speed);

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
