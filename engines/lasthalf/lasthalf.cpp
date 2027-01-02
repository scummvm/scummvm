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

#include "lasthalf/lasthalf.h"
#include "lasthalf/command.h"
#include "lasthalf/font.h"
#include "lasthalf/graphics.h"
#include "lasthalf/room.h"
#include "lasthalf/sound.h"

#include "common/system.h"
#include "common/events.h"
#include "common/file.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/serializer.h"
#include "common/util.h"
#include "engines/util.h"
#include "graphics/palette.h"
#include "graphics/paletteman.h"
#include "graphics/pixelformat.h"
#include "graphics/fontman.h"
#include "graphics/surface.h"

namespace Lasthalf {

// Standard EGA 16-color palette (RGB triplets)
static const byte kEGAPalette[16 * 3] = {
	0x00, 0x00, 0x00,  // 0: black
	0x00, 0x00, 0xAA,  // 1: blue
	0x00, 0xAA, 0x00,  // 2: green
	0x00, 0xAA, 0xAA,  // 3: cyan
	0xAA, 0x00, 0x00,  // 4: red
	0xAA, 0x00, 0xAA,  // 5: magenta
	0xAA, 0x55, 0x00,  // 6: brown
	0xAA, 0xAA, 0xAA,  // 7: light gray
	0x55, 0x55, 0x55,  // 8: dark gray
	0x55, 0x55, 0xFF,  // 9: light blue
	0x55, 0xFF, 0x55,  // 10: light green
	0x55, 0xFF, 0xFF,  // 11: light cyan
	0xFF, 0x55, 0x55,  // 12: light red
	0xFF, 0x55, 0xFF,  // 13: light magenta
	0xFF, 0xFF, 0x55,  // 14: yellow
	0xFF, 0xFF, 0xFF,  // 15: white
};

// Message texts for timed events (the death-scene texts live with the
// death rooms in rooms.cpp)
static const char kMsgScream[] = "You hear a loud scream in the distance.";
static const char kMsgBarkingDog[] = "You can hear a barking dog in the distance.";
static const char kMsgPlayAgain[] = "Would you like to play again? [Y/N]";

// Savegame payload version. Bump when the serialized layout changes.
// Backwards compatibility is not supported at this stage.
static const uint32 kSaveVersion = 0;

// Animation ticks in milliseconds. The original engine's animation
// speed was tied to CPU cycles and varied between machines.
// This value is chosen more or less arbitrarily.
static const uint32 kAnimTickMs = 2;

// Speed of the ghost animation
static const uint32 kGhostFrameMs = 100;

LasthalfEngine::LasthalfEngine(OSystem *syst, const LasthalfGameDescription *gameDesc)
	: Engine(syst),
	  _gameDescription(gameDesc),
	  _graphics(nullptr),
	  _currentScreen(kScreenTitle),
	  _running(false),
	  _needRedraw(true),
	  _cursorX(320),
	  _cursorY(175),
	  _armedCommand(kCmdNone),
	  _bookPage(-1),
	  _speakInput(false),
	  _speakX(0),
	  _speakY(0),
	  _accessInput(false),
	  _deathQuery(false),
	  _endingTimer(0),
	  _nextAnimTick(0) {
	// Build the room registry
	_rooms = buildRoomRegistry(&_gameState, &_sound);
}

LasthalfEngine::~LasthalfEngine() {
	freePixCache();
	delete _graphics;
	for (auto &entry : _rooms)
		delete entry._value;
}

Room *LasthalfEngine::getRoom(int id) {
	return _rooms.contains(id) ? _rooms.getVal(id) : nullptr;
}

Common::Error LasthalfEngine::run() {
	// Load the optional voice lines (lh1sounds.ogg) into memory once;
	// silent when the file is absent or Vorbis support is disabled.
	_sound.init();

	// Initialize graphics: 640x350, 8bpp CLUT (EGA palette indexes)
	Graphics::PixelFormat format = Graphics::PixelFormat::createFormatCLUT8();
	initGraphics(kScreenWidth, kScreenHeight, &format);

	// Set EGA palette via PaletteManager
	_system->getPaletteManager()->setPalette(kEGAPalette, 0, 16);

	// Register our bitmap font with FontMan
	LasthalfFont *font = new LasthalfFont();
	FontMan.assignFontToName("lasthalf_font", font);

	// Create graphics manager
	_graphics = new GraphicsManager(this);
	if (!_graphics->init()) {
		warning("Failed to initialize graphics manager");
		return Common::kUnknownError;
	}

	// Reset game state
	_gameState.reset();

	// Start at title screen
	_currentScreen = kScreenTitle;
	_needRedraw = true;

	// Play title voice (if present)
	_sound.playLH1Sound(Sound::kVoiceWelcome);

	_running = true;

	// Main game loop
	while (_running && !shouldQuit()) {

		// check inputs
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			switch (event.type) {
			case Common::EVENT_KEYDOWN:
				handleKeyDown(event.kbd);
				break;
			case Common::EVENT_MOUSEMOVE:
				handleMouseMove(event.mouse.x, event.mouse.y);
				break;
			case Common::EVENT_LBUTTONDOWN:
				handleMouseClick(event.mouse.x, event.mouse.y);
				break;
			default:
				break;
			}
		}

		// Advance animation ticker while in game and not waiting for input
		if (_currentScreen == kScreenGame && !_deathQuery && _bookPage < 0
			&& !_speakInput && !_accessInput && !_endingTimer) {
			
			const uint32 now = _system->getMillis();
			int catchUp = 0;
			while (now >= _nextAnimTick && catchUp++ < 50) {
				_nextAnimTick += kAnimTickMs;
				if (++_gameState.animCounter == 200) _gameState.animCounter = 1;
			}

			// Special animation counter for the matchbox sliding animation
			if (++_gameState.slideCounter == 100) _gameState.slideCounter = 1;
			
			_needRedraw = true;
		} else {
			_nextAnimTick = _system->getMillis() + kAnimTickMs;
		}

		// Pause between the last room and the ending screen
		if (_endingTimer && _system->getMillis() >= _endingTimer) {
			_endingTimer = 0;
			setScreen(kScreenEnding);
		}

		if (_needRedraw) {
			updateDisplay();
			_needRedraw = false;
		}

		_system->delayMillis(10);
	}

	return Common::kNoError;
}

bool LasthalfEngine::hasFeature(EngineFeature f) const {
	switch (f) {
	case kSupportsReturnToLauncher:
	case kSupportsSavingDuringRuntime:
	case kSupportsLoadingDuringRuntime:
		return true;
	default:
		return false;
	}
}


// Using ScummVM for saving/loading instead of the original system.
// ScummVM handles slots, filenames (lasthalf1.NNN) and the extended
// header; the engine serializes the payload. 
void LasthalfEngine::saveLoadState(Common::Serializer &ser) {
	// Collect GameState variables
	_gameState.saveLoad(ser);

	// Engine-level state. Enum members go through int32 temps so the same
	// code path works in both directions: on save the temp carries the
	// current value out; on load the sync overwrites it and the assign
	// applies the loaded value.
	int32 screen = (int32)_currentScreen;
	ser.syncAsSint32LE(screen);
	_currentScreen = (GameScreen)screen;
	int32 armed = (int32)_armedCommand;
	ser.syncAsSint32LE(armed);
	_armedCommand = (CommandId)armed;
	ser.syncAsSint32LE(_cursorX);
	ser.syncAsSint32LE(_cursorY);
	ser.syncAsSint32LE(_bookPage);
	ser.syncAsByte(_speakInput);
	ser.syncAsSint32LE(_speakX);
	ser.syncAsSint32LE(_speakY);
	ser.syncString(_speakSentence);
	ser.syncAsByte(_accessInput);
	ser.syncString(_accessCode);
	ser.syncAsByte(_deathQuery);
	ser.syncString(_message);
}

Common::Error LasthalfEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	Common::Serializer ser(nullptr, stream);
	ser.syncVersion(kSaveVersion);
	saveLoadState(ser);
	return ser.err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error LasthalfEngine::loadGameStream(Common::SeekableReadStream *stream) {
	Common::Serializer ser(stream, nullptr);
	if (!ser.syncVersion(kSaveVersion) || ser.getVersion() != kSaveVersion)
		return Common::kReadingFailed;
	saveLoadState(ser);
	if (ser.err())
		return Common::kReadingFailed;
	
	// Reset ending and animation timers which aren't saved.
	_endingTimer = 0;
	_nextAnimTick = _system->getMillis() + kAnimTickMs;
	_needRedraw = true;
	return Common::kNoError;
}

bool LasthalfEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	// Do not save on a death screen, the ending screen,
	// or while querying keyboard input
	const char *why = nullptr;
	if (_deathQuery)
		why = "Cannot save during the death dialog.";
	else if (_endingTimer || _currentScreen == kScreenEnding)
		why = "Cannot save during the ending.";
	else if (_bookPage >= 0)
		why = "Cannot save while reading the book.";
	else if (_speakInput || _accessInput)
		why = "Cannot save during text input.";
	if (why) {
		if (msg)
			*msg = Common::U32String(why);
		return false;
	}
	return true;
}

bool LasthalfEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	// Loading is always allowed.
	return true;
}

void LasthalfEngine::setScreen(GameScreen screen) {
	// Stop title sound when leaving title screen
	if (_currentScreen == kScreenTitle && screen != kScreenTitle)
		_sound.stop();

	_currentScreen = screen;
	_needRedraw = true;

	if (screen == kScreenGame) {
		startNewGame();
	}
}

void LasthalfEngine::enterRoom(int roomId) {
	_gameState.currentRoom = roomId;
	_message.clear();
	_needRedraw = true;
}

void LasthalfEngine::updateDisplay() {
	if (!_graphics)
		return;

	switch (_currentScreen) {
	case kScreenTitle:
		renderTitleScreen();
		break;
	case kScreenGame:
		renderGameScreen();
		break;
	case kScreenEnding:
		renderEndingScreen();
		break;
	}

	_graphics->flushToScreen();
}

void LasthalfEngine::renderTitleScreen() {
	_graphics->renderTitle();
}

void LasthalfEngine::renderEndingScreen() {
	// A single ending screen showing an image and text
	_graphics->clear(0);

	PixImage *rose = getPix("ROSE.PIX");
	if (rose)
		_graphics->blitPix(rose, 10, 1, false);

	static const char *const kEndingLines[11] = {
		"The girl opens the locked box",
		"and reads the letter inside:",
		"I leave to you my fortune and home",
		"for the life you saved and",
		"your very own. Although it's alot,",
		"alot indeed. If you wish to",
		"spend it, I suggest you leave!",
		"",
		"The girl looks in horror as the plank",
		"vanishes! She quickly grabs your hand",
		"and pulls you through a stone doorway..."
	};
	for (int i = 0; i < 11; i++) _graphics->drawText(0, 142 + 14 * i, kEndingLines[i], 15);
}

void LasthalfEngine::renderGameScreen() {
	_graphics->renderGameFrame();

	// Get pointer to current room
	const Room *room = getRoom(_gameState.currentRoom);
	if (!room) {
		warning("Room %d not found", _gameState.currentRoom);
		return;
	}

	// Room name
	_graphics->renderRoomName(room->getName() ? room->getName() : "Unknown");

	// Room picture
	const char *pixFile = room->getPixFile();
	if (pixFile) {
		PixImage *pic = getPix(pixFile);
		_graphics->renderRoomPicture(pic);
	}

	// Draw rectangle around the view screen
	_graphics->drawRect(kRoomPicX, kRoomPicY, kRoomPicW, kRoomPicH, 15);

	// State-dependent sprites (items, open doors, scenery) of the current room
	room->drawSprites(*_graphics);

	// Draw the room's exits on the exit map
	room->drawExitGlyphs(*_graphics);

	// Inventory items held in the panel box
	drawInventory();

	// Command list
	_graphics->renderCommands((int)_armedCommand - 1);

	// Render message or room description
	if (!_message.empty()) {
		_graphics->renderDescription(_message);
	} else if (room->getDescription()) {
		_graphics->renderDescription(room->getDescription());
	}

	// Render score counter (dollar bills) below the view screen
	if (_gameState.scoreCount > 0) {
		PixImage *bill = getPix("dollar.pix");
		if (bill) {
			for (int i = 0; i < _gameState.scoreCount; i++)
				_graphics->blitPix(bill, 2 + 10 * i, 200, false);
		}
	}

	// Render cursor
	PixImage *cursorPix = getPix("cursor.pix");
	_graphics->renderCursor(cursorPix, _cursorX, _cursorY);
}

void LasthalfEngine::drawInventory() {
	// Draw held items into the inventory
	// The original engine has a quirk where item states distinguish between
	// 0 (not held), 1 (picked up) and 2 (drawn) and the draw function increments
	// from 1 to 2 after pickup. It's not required here but retained for correctness
	// in case it has any side effects.
	for (int i = 0; i < GameState::kNumInventorySlots; i++) {
		const GameState::InventorySlot &slot = GameState::kInventorySlots[i];
		int state = _gameState.*slot.var;
		if (state <= 0)
			// item not held
			continue;

		int visual = (state & 1) ? state + 1 : state;
		const GameState::InventorySlotState *best = nullptr;
		for (int j = 0; j < slot.numStates; j++) {
			if (slot.states[j].state > visual)
				break;
			best = &slot.states[j];
		}
		if (best) {
			PixImage *pix = getPix(best->pix);
			if (pix) _graphics->blitPix(pix, best->x, best->y, false);
		}
		// Promote pending states only where the original has a pending draw
		// for the transition (i.e. a sprite entry for the next even state).
		if ((state & 1) && best && best->state == state + 1)
			_gameState.*slot.var = state + 1;
	}
}

void LasthalfEngine::handleKeyDown(const Common::KeyState &kbd) {
	
	// No input captured during the ending transition
	if (_endingTimer) return;

	// On the title screen, any key will advance to the game
	if (_currentScreen == kScreenTitle) {
		setScreen(kScreenGame);
		return;
	}

	// On the ending screen, key will end the game
	if (_currentScreen == kScreenEnding) {
		_running = false;
		return;
	}

	// Process death query ("would you like to play again?")
	if (_deathQuery) {
		if (kbd.ascii == 'y' || kbd.ascii == 'Y') {
			_sound.stop();  // interrupt the death melody on restart
			startNewGame();
		} else if (kbd.ascii == 'n' || kbd.ascii == 'N') {
			_running = false;
		}
		_needRedraw = true;
		return;
	}

	// Process input for the Speak command
	if (_speakInput) {
		if (kbd.keycode == Common::KEYCODE_RETURN || kbd.keycode == Common::KEYCODE_KP_ENTER) {
			_speakInput = false;
			CommandResult res;
			Command::runSpeak(_gameState, getRoom(_gameState.currentRoom), _speakX, _speakY, _speakSentence, res);

			if (res.message) showMessage(res.message);

			if (res.targetRoom >= 0) enterRoom(res.targetRoom);

			applyPostAction(res);
		} else if (kbd.keycode == Common::KEYCODE_ESCAPE) {
			_speakInput = false;
			_message.clear();
		} else if (kbd.keycode == Common::KEYCODE_BACKSPACE) {
			if (!_speakSentence.empty())
				_speakSentence.erase(_speakSentence.size() - 1);
			_message = Common::String(Command::kSpeakPrompt) + _speakSentence;
		} else if (kbd.ascii >= 32 && kbd.ascii < 127 && _speakSentence.size() < 80) {
			_speakSentence += (char)kbd.ascii;
			_message = Common::String(Command::kSpeakPrompt) + _speakSentence;
		}
		_needRedraw = true;
		return;
	}

	// Process computer access code input
	if (_accessInput) {
		if (kbd.keycode == Common::KEYCODE_RETURN || kbd.keycode == Common::KEYCODE_KP_ENTER) {
			submitAccessCode();
		} else if (kbd.keycode == Common::KEYCODE_ESCAPE) {
			_accessInput = false;
			_accessCode.clear();
			_message.clear();
		} else if (kbd.keycode == Common::KEYCODE_BACKSPACE) {
			if (!_accessCode.empty())
				_accessCode.erase(_accessCode.size() - 1);
			_message = Common::String(Command::kAccessCodePrompt) + _accessCode;
		} else if (kbd.ascii >= 32 && kbd.ascii < 127 && _accessCode.size() < 5) {
			_accessCode += (char)kbd.ascii;
			_message = Common::String(Command::kAccessCodePrompt) + _accessCode;
			if (_accessCode.size() == 5)
				submitAccessCode();
		}
		_needRedraw = true;
		return;
	}

	// Process input when reading the book (t to advance, q to quit)
	if (_bookPage >= 0 && kbd.keycode != Common::KEYCODE_ESCAPE) {
		if (kbd.ascii == 't' || kbd.ascii == 'T') {
			if (_bookPage < 3) {
				_bookPage++;
				showBookPage();
				if (_bookPage == 3)
					// last page: leave reading mode
					_bookPage = -1;
			}
		} else if (kbd.ascii == 'q' || kbd.ascii == 'Q') {
			_bookPage = -1;
		}
		_needRedraw = true;
		return;
	}

	switch (kbd.keycode) {
	case Common::KEYCODE_ESCAPE:
		_running = false;
		break;
	case Common::KEYCODE_F1:  armCommand(kCmdExamine); break;
	case Common::KEYCODE_F2:  armCommand(kCmdGo);      break;
	case Common::KEYCODE_F3:  armCommand(kCmdOpen);    break;
	case Common::KEYCODE_F4:  armCommand(kCmdClose);   break;
	case Common::KEYCODE_F5:  armCommand(kCmdHit);     break;
	case Common::KEYCODE_F6:  armCommand(kCmdTake);    break;
	case Common::KEYCODE_F7:  armCommand(kCmdSpeak);   break;
	case Common::KEYCODE_F8:  armCommand(kCmdOperate); break;
	case Common::KEYCODE_F9:  saveGameDialog(); break;
	case Common::KEYCODE_F10: loadGameDialog(); break;
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_d:
		// execute armed command at current cursor position
		if (_armedCommand != kCmdNone)
			executeArmedCommand();
		break;
	default:
		break;
	}
}

void LasthalfEngine::handleMouseMove(int x, int y) {
	if (_currentScreen == kScreenGame && !_endingTimer) {
		_cursorX = x;
		_cursorY = y;
		// confine the in-game cursor to the screen borders
		_gameState.cursorX = x < 2 ? 2 : (x > 600 ? 600 : x);
		_gameState.cursorY = y < 2 ? 2 : (y > 330 ? 330 : y);
		_needRedraw = true;
	}
}

void LasthalfEngine::handleMouseClick(int x, int y) {
	// No clicks registered while transitioning to the ending screen
	if (_endingTimer)
		return;

	if (_currentScreen == kScreenTitle) {
		// Any click advances from title to game
		setScreen(kScreenGame);
		return;
	}

	// FIXME: Should we deviate from the original engine here and end the game on click?
	// No clicks registered on ending screen (any key will end)
	if (_currentScreen == kScreenEnding) {
		_needRedraw = true;
		return;
	}

	// No clicks registered while waiting for "play again?" input
	if (_deathQuery) {
		_needRedraw = true;
		return;
	}
	// No clicks registered while reading the book
	if (_bookPage >= 0) {
		_needRedraw = true;
		return;
	}

	// No clicks registered during spoken command input
	if (_speakInput || _accessInput) {
		_needRedraw = true;
		return;
	}

	// Clicks on the command list arm the clicked command / open the clicked dialog
	if (x >= 460 && x < 640 && y >= 25 && y < 184) {
		int cmdIndex = (y - 30) / 14;
		if (cmdIndex >= 0 && cmdIndex < 8) {
			armCommand((CommandId)(cmdIndex + 1));
			return;
		}
		if (cmdIndex == 8) { saveGameDialog(); return; }
		if (cmdIndex == 9) { loadGameDialog(); return; }
		if (cmdIndex == 10) { openMainMenuDialog(); return; }
	}

	// If a command is armed, execute it at this position
	if (_armedCommand != kCmdNone) {
		executeArmedCommand();
	}

	_needRedraw = true;
}

void LasthalfEngine::armCommand(CommandId cmd) {
	// When switching away from Operate, reset the selected item
	if (cmd != kCmdOperate) _gameState.selectedItem = 0;
	// set the given command as armed
	_armedCommand = cmd;
	// redraw for highlighting
	_needRedraw = true;
}

void LasthalfEngine::executeArmedCommand() {
	if (_armedCommand == kCmdNone)
		return;

	processCommand(_armedCommand);

	_needRedraw = true;
}

void LasthalfEngine::showMessage(const Common::String &msg) {
	_message = msg;
	_needRedraw = true;
}

void LasthalfEngine::showBookPage() {
	Common::String msg = Command::kBookReaderPages[_bookPage];
	if (_bookPage < 3) {
		// Pages 1-3 wait for T/Q with the prompt
		msg += "\n";
		msg += Command::kBookReaderPrompt;
	}
	showMessage(msg);
}

void LasthalfEngine::submitAccessCode() {
	_accessInput = false;
	// Check computer access code and print either secret message or access denied message
	if (_accessCode == Command::kAccessCodeUpper || _accessCode == Command::kAccessCodeLower) {
		showMessage(Common::String(Command::kAccessCodeSuccessLine1) + "\n" + Command::kAccessCodeSuccessLine2);
	} else {
		// Print "Access Denied!" below user input (deviates from original engine
		// which puts it in the same line)
		showMessage(Common::String(Command::kAccessCodePrompt) + _accessCode + "\n" + Command::kAccessCodeDenied);
	}
	_accessCode.clear();
}

void LasthalfEngine::applyPostAction(const CommandResult &res) {

	// Run through some post-action cases, increment turn counter
	bool hubPass = res.incrementTurn;
	bool composerPass = res.incrementTurn || res.graphicsReload || res.graphicsCounter;
	bool reenterHub;
	do {
		reenterHub = false;
		if (hubPass) {
			_gameState.incrementTurn();
			// increase counter for watered plant in room 52
			if (_gameState.room52PlantWatered == 1)
				_gameState.plantGrowCounter += 1;
			if (_gameState.plantGrowCounter == 5)
				_gameState.room52Plant = 1;
		}
		if (composerPass) {
			// draw ghost animation when platter is opened in room 39
			if (_gameState.currentRoom == 39 && _gameState.room39PlatterCover == 1) {
				static const struct {
					const char *file;
					int x, y;
				} kGhostFrames[4] = {
					{ "GHOST1.PIX", 156, 99 },
					{ "GHOST2.PIX", 153, 66 },
					{ "GHOST3.PIX", 155, 23 },
					{ "GHOST4.PIX", 155, 24 },
				};
				renderGameScreen();
				for (int i = 0; i < 4; i++) {
					_graphics->drawSprite(kGhostFrames[i].file, kGhostFrames[i].x, kGhostFrames[i].y);
					_graphics->flushToScreen();
					if (i < 3)
						_system->delayMillis(kGhostFrameMs);
				}
				_gameState.room39PlatterCover = 2;
				_needRedraw = true;
			}

			// post-ghost state
			if (_gameState.currentRoom == 39 && _gameState.room39PlatterCover == 3)
				_gameState.room39PlatterCover = 2;

			// Some inventory actions increase the score counter
			if (_gameState.inventoryChanged == 1) {
				_gameState.inventoryChanged = 0;
				_gameState.scoreCount += 1;
			}

			// check if actions in the current room resulted in death
			Room *deathRoom = getRoom(_gameState.currentRoom);
			if (deathRoom && deathRoom->death()) {
				const char *text = deathRoom->deathText();
				showDeathQuery(text ? text : deathRoom->getDescription());
				return;
			}

			// check if the ending sequence was triggered and set timer
			// (two seconds until ending screen displays)
			if (_gameState.currentRoom == 74 && _gameState.girlState == 4) {
				showMessage("'Thank You!'");
				_endingTimer = _system->getMillis() + 2000;
				return;
			}
			reenterHub = runTimedEvents();
		}
		
		// some events require another pass (mostly original engine quirks)
		hubPass = reenterHub;
		composerPass = reenterHub;
	} while (hubPass || composerPass);
}

bool LasthalfEngine::runTimedEvents() {
	bool reenterHub = false;

	// Girl disappears from closet after discovery
	if (_gameState.girlClosetFlag == 1) {
		_gameState.girlClosetFlag = 0;
		_gameState.girlState = 2;
	}
	if (_gameState.currentRoom == 43 && _gameState.girlState == 1)
		_gameState.girlClosetFlag = 1;

	// Turn 40 - Scream, girl disappears from bathroom
	if (_gameState.turnCounter == 40 && _gameState.currentRoom != 63) {
		showMessage(kMsgScream);
		_sound.playLH1Sound(Sound::kVoiceScream);
		_gameState.girlState = 1;
		_gameState.bedroomSelect = 0;
	}
	// Turn 100 - girl appears on the slab
	if (_gameState.turnCounter == 100)
		_gameState.girlState = 2;
	// Turn 1000 — entering room 72 now results in death.
	if (_gameState.turnCounter == 1000)
		_gameState.girlState = 3;
	// Turn 150 - the dog appears; room 4's exit branches on dog.
	if (_gameState.turnCounter == 150) {
		showMessage(kMsgBarkingDog);
		_gameState.dog = 1;
	}
	// twins occupy their bedroom up to turn 100
	_gameState.twins = (_gameState.turnCounter <= 100) ? 1 : 0;
	// increment studySelect (opening the secret lab, quirk of the original engine)
	if (_gameState.studySelect == 1) {
		_gameState.studySelect = 2;
		reenterHub = true;
	}
	// the fed dog disappears after 5 turns
	if (_gameState.dog == 2)
		_gameState.dogFedCounter += 1;
	if (_gameState.dogFedCounter == 5)
		_gameState.dog = 0;

	return reenterHub;
}

void LasthalfEngine::showDeathQuery(const char *text) {
	showMessage(Common::String(text) + "\n" + kMsgPlayAgain);
	_deathQuery = true;
}

void LasthalfEngine::startNewGame() {
	// reset GameState and local state vars
	_gameState.reset();
	_armedCommand = kCmdNone;
	_bookPage = -1;
	_speakInput = false;
	_speakSentence.clear();
	_accessInput = false;
	_accessCode.clear();
	_deathQuery = false;
	_endingTimer = 0;
	_cursorX = 50;
	_cursorY = 50;
	_gameState.cursorX = 50;
	_gameState.cursorY = 50;
	enterRoom(0);

	CommandResult res;
	res.message = nullptr;
	res.targetRoom = -1;
	res.incrementTurn = true;
	res.graphicsReload = false;
	res.graphicsCounter = false;
	res.clearMessage = false;
	res.chainExamine = false;
	applyPostAction(res);
}

void LasthalfEngine::processExamine() {
	ExamineResult res;
	Command::runExamine(_gameState, getRoom(_gameState.currentRoom), _gameState.cursorX, _gameState.cursorY, res);

	// process special cases: reading the book and using the computer
	switch (res.special) {
	case kExSpecialBookReader:
		_bookPage = 0;
		showBookPage();
		break;
	case kExSpecialAccessCode:
		_accessInput = true;
		_accessCode.clear();
		showMessage(Command::kAccessCodePrompt);
		break;
	default:
		if (res.reply) showMessage(res.reply);
		break;
	}
	_needRedraw = true;
}

// FIXME: Avoid duplicate code
void LasthalfEngine::processGo() {
	CommandResult res;
	Command::runGo(_gameState, getRoom(_gameState.currentRoom), _gameState.cursorX, _gameState.cursorY, res);

	if (res.message) showMessage(res.message);
	if (res.targetRoom >= 0) enterRoom(res.targetRoom);

	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processTake() {
	CommandResult res;
	Command::runTake(_gameState, getRoom(_gameState.currentRoom), _gameState.cursorX, _gameState.cursorY, res);

	if (res.message) showMessage(res.message);
	if (res.targetRoom >= 0) enterRoom(res.targetRoom);

	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processOpen() {
	CommandResult res;
	Command::runOpen(_gameState, getRoom(_gameState.currentRoom), _gameState.cursorX, _gameState.cursorY, res);

	if (res.message) showMessage(res.message);
	if (res.targetRoom >= 0) enterRoom(res.targetRoom);

	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processClose() {
	CommandResult res;
	Command::runClose(_gameState, getRoom(_gameState.currentRoom), _gameState.cursorX, _gameState.cursorY, res);

	if (res.message) showMessage(res.message);
	if (res.targetRoom >= 0) enterRoom(res.targetRoom);

	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processHit() {
	CommandResult res;
	Command::runHit(_gameState, getRoom(_gameState.currentRoom), _gameState.cursorX, _gameState.cursorY, res);

	if (res.message) showMessage(res.message);
	else if (res.clearMessage) _message.clear();
	if (res.targetRoom >= 0) enterRoom(res.targetRoom);

	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processSpeak() {
	CommandResult res;
	// Command is not executed if the cursor is outside the view screen
	if (Command::speakBoundary(_gameState.cursorX, _gameState.cursorY, res)) {
		showMessage(res.message);
		_needRedraw = true;
		return;
	}

	// Prompt for a sentence - the cursor position is stored for the speak command
	// (FIXME: not sure if it's actually relevant anywhere)
	_speakInput = true;
	_speakSentence.clear();
	_speakX = _gameState.cursorX;
	_speakY = _gameState.cursorY;
	showMessage(Command::kSpeakPrompt);
}

void LasthalfEngine::processOperate() {
	// Two-phase command: the selection state (_gameState.selectedItem)
	// persists across clicks — see Command::runOperate.
	CommandResult res;
	Command::runOperate(_gameState, getRoom(_gameState.currentRoom), _gameState.cursorX, _gameState.cursorY, res);

	// Some operate rules clear the message window
	if (res.message) showMessage(res.message);
	else if (res.clearMessage) _message.clear();
	if (res.targetRoom >= 0) enterRoom(res.targetRoom);

	applyPostAction(res);

	// Original engine: Operating the computer chains an Examine command
	// at the same cursor position
	if (res.chainExamine) processExamine();

	_needRedraw = true;
}

void LasthalfEngine::processCommand(CommandId cmd) {
	// Watch for state changes where a sound is played on the first change
	const int32 doorFrontBefore = _gameState.doorFront;
	const int32 studySelectBefore = _gameState.studySelect;

	if (cmd == kCmdExamine)
		processExamine();
	else if (cmd == kCmdGo)
		processGo();
	else if (cmd == kCmdTake)
		processTake();
	else if (cmd == kCmdOpen)
		processOpen();
	else if (cmd == kCmdClose)
		processClose();
	else if (cmd == kCmdHit)
		processHit();
	else if (cmd == kCmdSpeak)
		processSpeak();
	else if (cmd == kCmdOperate)
		processOperate();
	else
		return;

	// Play sound when front door and secret lab are first opened
	if (doorFrontBefore == 0 && _gameState.doorFront == 1)
		_sound.playLH1Sound(Sound::kVoiceGoodEvening);
	if (studySelectBefore == 0 && _gameState.studySelect != 0)
		_sound.playLH1Sound(Sound::kVoiceOnlyFools);
}

PixImage *LasthalfEngine::getPix(const Common::String &filename) {
	
	// Return cached pic if it exists
	if (_pixCache.contains(filename))
		return _pixCache[filename];

	
	PixImage *pix = new PixImage();
	Common::String path = filename;
	if (!path.contains('.'))
		path += ".pix";

	if (!pix->loadFromFile(path)) {
		// Try all uppercase and all lowercase filenames
		Common::String lower = path;
		lower.toLowercase();
		Common::String upper = path;
		upper.toUppercase();
		bool loaded = (lower != path && pix->loadFromFile(lower)) ||
		              (upper != path && upper != lower && pix->loadFromFile(upper));
		if (!loaded) {
			warning("Failed to load PIX: %s", path.c_str());
			delete pix;
			// Cache the failure so a re-request doesn't trigger another file system search
			// (border graphics may not be present and are silently skipped )
			_pixCache[filename] = nullptr;
			return nullptr;
		}
	}

	_pixCache[filename] = pix;
	return pix;
}

void LasthalfEngine::freePixCache() {
	for (auto &entry : _pixCache)
		delete entry._value;
	_pixCache.clear();
}

} // End of namespace Lasthalf
