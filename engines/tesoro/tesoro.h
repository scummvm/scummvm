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

#ifndef TESORO_H
#define TESORO_H

#include "common/error.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/random.h"
#include "common/scummsys.h"
#include "common/serializer.h"
#include "common/system.h"
#include "engines/engine.h"
#include "engines/savestate.h"
#include "graphics/screen.h"

#include "tesoro/core/animbank.h"
#include "tesoro/core/archive.h"
#include "tesoro/core/camera.h"
#include "tesoro/core/clock.h"
#include "tesoro/core/display.h"
#include "tesoro/core/object.h"
#include "tesoro/core/pointerstate.h"
#include "tesoro/detection.h"
#include "tesoro/videoplayer.h"
#include "tesoro/world.h"

namespace Tesoro {

struct TesoroGameDescription;

class Level;
class Cursor;
class MenuItem;
class Console;

class TesoroEngine : public Engine {
private:
	const ADGameDescription *_gameDescription;
	GameClock _clock;
	Common::RandomSource _randomSource;
	Archive _archive;
	Level *_level = nullptr;		// the level shown
	Level *_mainMenu = nullptr;	// PRINCIPAL.LVL and NUEVO.LVL stay loaded while the other is shown
	Level *_newGameMenu = nullptr;
	Level *_interface = nullptr;	// INTERFACE.LVL, which holds the pointer
	Cursor *_cursor = nullptr;
	Display _display;
	PointerState _pointer;
	bool _buttonsDown[3] = { false, false, false };
	bool _inMenu = true;
	byte _escape = 0;

	World _world;
	VideoPlayer _video;
	bool _showOutlines = false;

	/** Makes a menu level the one shown, with its camera on the origin. */
	void showMenu(Level *menu);

	/** Hands the menu items of a level this engine for their clicks. */
	void hookMenuItems(Level *level);

	// Ctrl+F toggles this many times the normal game speed, for playtesting.
	static const int kFastModeSpeed = 4;
	void setButton(PointerState::Button button, bool down);

	/** One frame: events, then drawing. False when the game should end. */
	bool runFrame();

protected:
	// Engine APIs
	Common::Error run() override;
	void pauseEngineIntern(bool pause) override;
public:
	Graphics::Screen *_screen = nullptr;
public:
	TesoroEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~TesoroEngine() override;

	int32 gameTime() { return _clock.update(_system->getMillis()); }
	int32 now() { return gameTime(); }

	int32 randomBetween(int32 min, int32 max) { return max <= min ? min : min + (int32)_randomSource.getRandomNumber((uint32)(max - min)); }

	uint32 getFeatures() const;

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;

	/**
	 * Gets a random number
	 */
	uint32 getRandomNumber(uint maxNum) {
		return _randomSource.getRandomNumber(maxNum);
	}

	bool hasFeature(EngineFeature f) const override {
		return
		    (f == kSupportsLoadingDuringRuntime) ||
		    (f == kSupportsSavingDuringRuntime) ||
		    (f == kSupportsReturnToLauncher);
	};

	// The original saves only in the first 23 levels (the lab and the closing scenes cannot be saved), and not on the board game's level.
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override {
		return _inMenu || !_world.jimLevel() || _world.jimLevelIndex() < 23;
	}
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override {
		return !_inMenu && _world.jimLevel() && _world.jimLevelIndex() < 23 && _world.place() == Cursor::kGame;
	}

	/** The scene taken for the save list; see World::sceneThumbnail. */
	const Graphics::Surface &sceneThumbnail() const { return _world.sceneThumbnail(); }

	void syncSoundSettings() override;

	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	/** Second step of a level: draws it and, unless it is the interface level, composes the frame onto the screen. */
	int levelSecondStep(Level &level);
	void presentFrame();
	/** Draws the hit rectangle and outline of every object of a level over the finished frame. */
	void drawOutlines(Level &level);
	uint16 screenColour(byte r, byte g, byte b) const;
	/** Loads a level file from the archive; null if it is missing or cannot be read. */
	Level *loadLevel(const char *name);
	/** Sets the label next to the pointer (null clears it). */
	void setHoverText(const char *text);
	Cursor *cursor() { return _cursor; }
	World &world() { return _world; }
	Archive &archive() { return _archive; }
	Display &display() { return _display; }
	PointerState &pointer() { return _pointer; }
	VideoPlayer &video() { return _video; }
	Level *interfaceLevel() { return _interface; }
	bool inMenu() const { return _inMenu; }
	bool mainMenuShown() const { return _level == _mainMenu; }

	/** The menu key's state in this frame (PointerState::kPressed, kReleased), and the held mouse buttons. */
	byte menuKeyState() const { return _escape; }
	bool anyButtonDown() const { return _buttonsDown[0] || _buttonsDown[1] || _buttonsDown[2]; }
	void resetKeys() { _escape = 0; }
	void handleEvent(const Common::Event &e);

	void fadeOut(int steps, int delayMs);
	void enterMainMenu();
	void enterNewGameMenu();
	void startScript(const char *block, const char *label);
	void startGame();
	void openSavedGames();
	void clearHoverText();
	/** Shows or hides the hit rectangles and outlines of the objects over the picture. Returns the new state. */
	bool toggleOutlines() { return _showOutlines = !_showOutlines; }
};

extern TesoroEngine *g_engine;

} // End of namespace Tesoro

#endif // TESORO_H
