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

#ifndef NGI_NEWROBINSON_MINIGAMES_MINIGAME_H
#define NGI_NEWROBINSON_MINIGAMES_MINIGAME_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/rect.h"

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

class MiniGame;

/** The values of the variables of MiniGame.dll that a game does not set again when it starts */
struct MiniGameMemory {
	// the cryptogram: the letter in the hand (10029E80) and the last place of the mouse (1002EB38)
	int _cryptHeld = -1;
	int _cryptMouseX = 0;
	int _cryptMouseY = 0;
};

/** A picture of a movie: the frame, its delay, the number of the text and the sound (FrameRec) */
struct MovieFrame {
	NgbPtr _ngb;
	int _delay = 0;
	int _text = -2;
	int _soundParam = 0;
	SoundPtr _sound;
};

/** A movie of a game: a script of MINIGAME.SDT and the frames of its .MV file (MovieSlot) */
class MovieSlot {
public:
	explicit MovieSlot(MiniGame &host);

	/** MovieSlot_loadScript (1000CA60): the script is a member of the library */
	bool loadScript(const NlLibrary &lib, int index);
	/** MovieSlot_loadMovie (1000CD60) */
	bool loadMovie(const Common::String &name);
	/** MovieSlot_start (1000CE20) */
	void start(int frame);
	/** MovieSlot_nextFrame (1000CE60) */
	void nextFrame();
	/** MovieSlot_draw (1000CE90) */
	void draw();
	/** MovieSlot_tick (1000CF20) */
	void tick();
	/** MovieSlot_setOrigin (1000CF90) */
	void setOrigin(int x, int y);

	int frames() const { return _total; }
	int current() const { return _current; }
	bool finished() const { return _finished != 0; }
	int finishedCount() const { return _finished; }
	void setFinished(int finished) { _finished = finished; }
	void setCurrent(int frame) { _current = frame; }
	int originX() const { return _x; }
	int originY() const { return _y; }
	int frameDelay(int frame) const { return frame >= 0 && frame < static_cast<int>(_frames.size()) ? _frames[frame]._delay : 0; }

private:
	MiniGame &_host;
	Common::Array<MovieFrame> _frames;
	int _total = 0;
	int _current = -1;
	int _nextTick = 0;
	int _x = 0;
	int _y = 0;
	int _shiftX = 0;
	int _shiftY = 0;
	int _finished = 0;

	/** MovieSlot_parseFrame (1000D1A0): the statements of one frame of the script */
	void parseFrame(const Common::Array<Common::String> &lines, uint &at, int count, MovieFrame &frame);
};

/** The buttons of the bar of a game: the strip and the pictures of the pressed buttons */
class ButtonGroup {
public:
	/** ButtonGroup_load (1000F440): the strip is the member first, the buttons follow */
	void load(const NlLibrary &lib, int first, int count, const Common::Rect *boxes);
	/** ButtonGroup_draw (1000F500) */
	void draw(Vrt &bar);

	int _pressed = -1;

private:
	NgbPtr _strip;
	NgbPtr _buttons[7];
	int _count = 0;
};

/** The tokens of a statement line of a movie script (MovieScript_nextToken, 1000D3A0) */
class MovieTokens {
public:
	enum Token {
		kOther = 0,
		kKeyword = 1,
		kWord = 2,
		kNumber = 3,
		kComma = 4,
		kQuote = 5,
		kEnd = 6
	};

	void setLine(const Common::String &line) {
		_line = line;
		_pos = 0;
	}
	Token next();

	Common::String _name;
	/** The last keyword: 0 delay, 1 sound, 2 text */
	int _keyword = 0;

private:
	Common::String _line;
	uint _pos = 0;
};

/** The input of a mini game that nobody plays: called once in every pass of the message loop */
class MiniGameProbe {
public:
	virtual ~MiniGameProbe() {}
	virtual void pass(MiniGame &game, int count) = 0;
	/** The wait for the end of a movie that the player would leave with a key */
	virtual bool skipMovie() { return false; }
};

/** A game of MiniGame.dll: the eight handlers of the table at 1002A398 and what all games share */
class MiniGame {
public:
	enum State {
		kRunning = 0,
		kCancelled = 3,
		kWon = 4
	};

	MiniGame(Game &game, MiniGameMemory &memory, int param);
	virtual ~MiniGame();

	/** The handlers: init, exit (the destructor), paint, idle, key, buttons, mouse move */
	virtual void init() = 0;
	virtual void paint(const Common::Rect &clip);
	virtual void idle() = 0;
	virtual void keyDown(int key);
	virtual void leftButtonDown(const Common::Point &point) = 0;
	virtual void rightButtonDown(const Common::Point &point) {}
	virtual void mouseMove(const Common::Point &point) {}

	/** MiniGame_0 (1000C120): the message loop until the game is cancelled or won; true when won */
	bool run();

	/** QueryPerformanceCounter and its frequency: the clock of the host in microseconds */
	static uint64 counter();
	static uint64 frequency() { return 1000000; }

	Game &_game;
	MiniGameMemory &_memory;
	int _param;
	int _state = kRunning;
	/** The picture has to be drawn again (1002A390) */
	bool _dirty = false;
	/** The sound volume in hundredths of a decibel, as the exe gives it (10030190) */
	int _volume;
	/** timeGetTime of the pass (1003015C) and the counts of one pass of the game (10030180) */
	int32 _now = 0;
	uint64 _period = 0;
	/** The two contexts: the picture and the strip of the bar below it */
	Common::SharedPtr<Vrt> _main;
	Common::SharedPtr<Vrt> _bar;
	/** The palette of the game (10030160) and the one of the strip (1002EAB0) */
	Common::Array<byte> _palette;
	Common::Array<byte> _barPalette;
	Common::ScopedPtr<NlLibrary> _wdt;
	Common::ScopedPtr<NlLibrary> _sdt;
	/** The tokens of the lines of the movie scripts (100302A8 and the strings around it) */
	MovieTokens _tokens;

	/** The sounds of MINIGAME.WDT, by the position of the member; copies is the count of buffers */
	SoundPtr loadSound(int member, int copies);
	/** The sound plays with the volume of the game */
	void playSound(const SoundPtr &sound, int flags = 0);
	/** rsOpenLib of a file of the game folder; false when it is not there */
	bool openLibrary(Common::ScopedPtr<NlLibrary> &lib, const char *name);
	/** The member of a library as a picture, null when it is not a frame */
	NgbPtr picture(const NlLibrary &lib, int member);
	/** MiniGame_paintTwoPalettes (10001FE0) */
	void paintTwoPalettes(const Common::Rect &clip);
	/** rand () of the C library */
	int rand15() const { return _game.rand15(); }
};

// The six games, by the number that StartGame gives
MiniGame *createMap(Game &game, MiniGameMemory &memory, int param);
MiniGame *createHouse(Game &game, MiniGameMemory &memory, int param);
MiniGame *createCheckers(Game &game, MiniGameMemory &memory, int param);
MiniGame *createBalloon(Game &game, MiniGameMemory &memory, int param);
MiniGame *createPipe(Game &game, MiniGameMemory &memory, int param);
MiniGame *createCrypt(Game &game, MiniGameMemory &memory, int param);

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
