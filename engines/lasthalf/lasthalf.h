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
#include "audio/mixer.h"

namespace Common { class Serializer; }

#include "lasthalf/detection.h"
#include "lasthalf/pix.h"
#include "lasthalf/graphics.h"
#include "lasthalf/room.h"
#include "lasthalf/gamestate.h"
#include "lasthalf/command.h"

/**
 * This is the namespace of the Lasthalf engine.
 *
 * Status of this engine: Work in progress
 *
 * Games using this engine:
 * - Last Half of Darkness (1996, Froggy Software)
 */
namespace Lasthalf {

// Screen dimensions: EGA mode 0x10
static const int kScreenWidth  = 640;
static const int kScreenHeight = 350;

// Screen states
enum GameScreen {
	kScreenTitle,
	kScreenGame,
	// Ending sequence: the original CHAINs from lasthalf.exe to quest.exe
	// (composer ending block lm0x475a-0x47d7) — quest.exe shows the
	// ROSE.PIX scroll letter, then exits to DOS with "Register to
	// receive PART 2."; the engine stops at the scroll letter and quits
	// on the next key (that final screen is not reproduced).
	kScreenEnding
};

// Forward declarations for planned subsystems
struct ItemDef;
class  SoundPlayer;

class LasthalfEngine : public Engine {
public:
	LasthalfEngine(OSystem *syst, const LasthalfGameDescription *gameDesc);
	~LasthalfEngine() override;

	// Engine API
	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	// Savegame support (ScummVM framework). The framework handles slots,
	// filenames and the extended header (description, play time,
	// thumbnail); the engine serializes its state to/from the stream.
	// The original game also had Save (F9) / Load (F10) menu entries
	// (lasthalf.exe DS:0x289a/0x28b0) with its own name-prompt + text-file
	// routine (lm0xf2db+); the engine uses ScummVM's dialogs and binary
	// format instead. Payload version: kSaveVersion in lasthalf.cpp.
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;

	// Public accessors for subsystems
	OSystem *getSystem() const { return _system; }
	PixImage *getPix(const Common::String &filename);

	// Screen management
	void setScreen(GameScreen screen);
	GameScreen getScreen() const { return _currentScreen; }

	// Room management (basic, expanded later)
	void enterRoom(int roomId);

private:
	const LasthalfGameDescription *_gameDescription;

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

	// Optional voice lines: plays one part of the concatenated Ogg Vorbis
	// file lh1sounds.ogg (game directory) on the mixer; part indexes the
	// kVoiceLine enum in lasthalf.cpp. The files are optional content — a
	// missing or undecodable file is silent by design (no warning spam, no
	// error), and builds without Vorbis support (USE_VORBIS undefined) are
	// silent too. When handle is given, the playback is registered under
	// it so it can be stopped later.
	void playSound(int part, Audio::SoundHandle *handle = nullptr);

	// Mixer handle of the title voice line, so leaving the title screen can
	// interrupt it (any key/click advances into the game).
	Audio::SoundHandle _titleSoundHandle;

	// Savegame payload: GameState vars plus the engine-level state, in a
	// fixed order shared by saveGameStream and loadGameStream (the
	// Serializer direction handles save vs load). Transient state that is
	// deliberately NOT serialized: _endingChainAt and _nextAnimTick
	// (wall-clock deadlines), _needRedraw, _running, the PIX cache.
	void saveLoadState(Common::Serializer &ser);

	// Post-action event passes: applies the original goto-target semantics
	// of a command result (hub lm0x8ba / postfe8 lm0x0fe8 / postfe2 lm0x0fe2
	// / mainloop lm0x4acb) and runs the event passes those gotos trigger —
	// the hub tail (turn counter increment lm0x097b, plant-growth counter
	// lm0x0997-0x09c4) and the composer-pass timed events (lm0x4900-0x4a0f).
	// Mainloop gotos trigger neither.
	void applyPostAction(const CommandResult &res);
	// Composer-pass timed events (the doom clock): girlState transitions at
	// turns 40/100/1000, the turn-150 dog, the girls16 recompute, the
	// studySelect promotion (which re-enters the event hub in the original,
	// lm0x49d9), the room-43 closet girl transition (lm0x258c/0x25ab) and
	// the dog-fed counter. Returns true when the original re-enters the hub.
	bool runTimedEvents();

	// Death mechanic (original composer death cases chaining to the modal
	// dialog at lm0xebf8). deathText() returns the death text when the
	// current room/state is fatal, nullptr otherwise; showDeathQuery()
	// displays it with the "Would you like to play again? [Y/N]" query and
	// arms the modal key loop (_deathQuery): Y/y restarts via startNewGame(),
	// N/n quits (original RT3E_1 EXIT).
	const char *deathText() const;
	void showDeathQuery(const char *text);
	bool _deathQuery;

	// Ending chain delay (original: after the ending block prints
	// "'Thank You!'" it busy-waits at lm0x479b-0x47b2 before the CHAIN
	// to quest.exe — terminal, like the death cases). Non-zero while the
	// wait runs; holds the system timestamp at which the engine switches
	// to kScreenEnding. The engine renders the quest.exe ending screen
	// itself and does not create END.LST (the original's chain flag file
	// — no observable effect inside the engine).
	uint32 _endingChainAt;

	// Animation tick pacing (original lm0x4cb1-0x55ac: the main loop
	// increments the v18fa frame counter once per iteration in rooms with
	// animated features). Wall-clock deadline of the next tick; the engine
	// paces the counter with kAnimTickMs (lasthalf.cpp) since the original's
	// iteration speed was never measured. Transient, not serialized.
	uint32 _nextAnimTick;

	// Fresh start / play-again restart (original lm0x766 init after the
	// new-game reset at lm0xec85): all variables zeroed, room 0 (Front
	// Yard), cursor (50,50), then the initial event-hub pass (the turn
	// counter reads 1 when the player gains control).
	void startNewGame();

	// Book reader mode (examine special): current page, -1 = inactive
	void showBookPage();
	int _bookPage;

	// Speak sentence input mode (original: the speak handler prints
	// "Enter your sentence:" and reads a line, lm0xe87f-e8b5). The click
	// position is frozen while input is active.
	bool _speakInput;
	Common::String _speakSentence;
	int _speakX, _speakY;

	// Access-code dialog input mode (original: examine.exe lm 0x6bc4 — the
	// room 49 computer operated while commandMode == 2). Up to 5 keys are
	// read one at a time and echoed after the prompt; Enter submits early
	// and the 5th key submits automatically. Clicks are swallowed while
	// input is active, like the speak input.
	void submitAccessCode();
	bool _accessInput;
	Common::String _accessCode;

	// Screen rendering
	void updateDisplay();
	void renderTitleScreen();
	void renderGameScreen();
	void renderEndingScreen();
	void drawInventory();

	// Cursor position (for game screen)
	int _cursorX;
	int _cursorY;

	// Armed command (0 = none)
	CommandId _armedCommand;

	// Current message to display (empty = none). Messages persist until replaced,
	// matching the original (the message window is only cleared by the next print).
	Common::String _message;
};

} // End of namespace Lasthalf

#endif // LASTHALF_LASTHALF_H
