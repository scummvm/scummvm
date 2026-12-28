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

#ifndef LASTHALF_LASTHALF_H
#define LASTHALF_LASTHALF_H

#include "engines/engine.h"
#include "common/hashmap.h"
#include "common/str.h"
#include "common/keyboard.h"

namespace Common { class Serializer; }

#include "lasthalf/detection.h"
#include "lasthalf/pix.h"
#include "lasthalf/graphics.h"
#include "lasthalf/room.h"
#include "lasthalf/gamestate.h"
#include "lasthalf/command.h"
#include "lasthalf/sound.h"

/**
 * This is the namespace of the Lasthalf engine.
 *
 * Status of this engine: Work in progress
 *
 * Games using this engine:
 * - Last Half of Darkness (1990, SoftLab Laboratories)
 */
namespace Lasthalf {

// Screen dimensions: EGA mode 0x10
static const int kScreenWidth  = 640;
static const int kScreenHeight = 350;

// Screen states
enum GameScreen {
	kScreenTitle,
	kScreenGame,
	kScreenEnding
};

class LasthalfEngine : public Engine {
public:
	LasthalfEngine(OSystem *syst, const LasthalfGameDescription *gameDesc);
	~LasthalfEngine() override;

	// Engine API
	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	// Savegame support (replaces original engine's save/load feature)
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;

	// Public accessors for subsystems
	OSystem *getSystem() const { return _system; }
	PixImage *getPix(const Common::String &filename);
	// Game state access for subsystems
	GameState &gameState() { return _gameState; }

	// Screen management
	void setScreen(GameScreen screen);
	GameScreen getScreen() const { return _currentScreen; }

	// Room management (basic, expanded later)
	void enterRoom(int roomId);

private:
	const LasthalfGameDescription *_gameDescription;

	GameState _gameState;
	Sound _sound;

	// Room registry: owned by the engine, built at construction.
	// Rooms receive their context pointers (game state, sound) here.
	Common::HashMap<int, Room *> _rooms;
	Room *getRoom(int id);

	GraphicsManager *_graphics;

	// PIX image cache
	Common::HashMap<Common::String, PixImage *> _pixCache;
	void freePixCache();

	// Screen state
	GameScreen _currentScreen;

	// Event loop state
	bool _running;
	bool _needRedraw;

	// Input handling
	void handleKeyDown(const Common::KeyState &kbd);
	void handleMouseClick(int x, int y);
	void handleMouseMove(int x, int y);

	// Command system
	void armCommand(CommandId cmd);
	void executeArmedCommand();
	void processCommand(CommandId cmd);
	void processExamine();
	void processGo();
	void processTake();
	void processOpen();
	void processClose();
	void processHit();
	void processSpeak();
	void processOperate();
	void showMessage(const Common::String &msg);

	// Collects game state for saving/loading
	void saveLoadState(Common::Serializer &ser);

	// Execute events that happen after certain actions
	void applyPostAction(const CommandResult &res);

	// Execute events that depend on the turn counter (e.g. dog, twins, girl in the attic)
	bool runTimedEvents();

	// Show death text plus "play again" query (the death check itself
	// lives in the room classes, Room::death())
	void showDeathQuery(const char *text);
	bool _deathQuery;

	// Timer for the ending sequence
	uint32 _endingTimer;

	// Animation tick timer
	uint32 _nextAnimTick;

	// Reset and start game at the beginning
	void startNewGame();

	// Special examine case for the book in the laboratory
	// (requires user input to turn pages)
	void showBookPage();
	int _bookPage;

	// Handle user input for the Speak command
	bool _speakInput;
	Common::String _speakSentence;
	int _speakX, _speakY;

	// Handle user input for computer access code
	void submitAccessCode();
	bool _accessInput;
	Common::String _accessCode;

	// Screen rendering
	void updateDisplay();
	void renderTitleScreen();
	void renderGameScreen();
	void renderEndingScreen();
	void drawInventory();

	// Cursor position in screen space
	// (Cursor position in GameState represents the game's coordinate space)
	int _cursorX;
	int _cursorY;

	// Currently armed command (0 = none)
	CommandId _armedCommand;

	// Current message to display in the message window
	Common::String _message;
};

} // End of namespace Lasthalf

#endif // LASTHALF_LASTHALF_H
