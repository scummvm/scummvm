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
#include "lasthalf/rooms.h"

#include "common/system.h"
#include "common/events.h"
#include "common/file.h"
#include "common/hashmap.h"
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

// Timed-event message texts (lasthalf.exe data segment: scream DS:0x296a,
// barking dog DS:0x2996), printed by the composer's timed-event block
// (lm0x4933 / lm0x498d). Like every original print they follow a message-
// window reset (RT3F_188), so they replace the current message.
static const char kMsgScream[] = "You hear a loud scream in the distance.";
static const char kMsgBarkingDog[] = "You can hear a barking dog in the distance.";

// Death-mechanic texts. The room-20/22/28/78/79 death texts are those rooms'
// own descriptions (text.dat pool lines 18/21/23/56/57); these two are the
// state-dependent variants (lines 49/58, verbatim incl. original spacing),
// and the play-again query (lasthalf.exe DS:0x3650).
static const char kMsgDeathTardy[] = "Your tardiness has cost the life of your subject. You have failed your aunt's   request. For shame!";
static const char kMsgDeathSnake[] = "It looks as though one of your strange aunt's experiments was trapped within thefile cabinet. The large snake rewards your rescue by turning your head into a   pin cushion with each strike to the head.";
static const char kMsgPlayAgain[] = "Would you like to play again? [Y/N]";

// Room data: id -> PIX filename (subset, expanded later)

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
	  _deathQuery(false) {
}

LasthalfEngine::~LasthalfEngine() {
	freePixCache();
	delete _graphics;
}

Common::Error LasthalfEngine::run() {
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

	// Reset game state (static class: all variables live in GameState)
	GameState::reset();

	// Start at title screen
	_currentScreen = kScreenTitle;
	_needRedraw = true;

	_running = true;

	while (_running && !shouldQuit()) {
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

void LasthalfEngine::setScreen(GameScreen screen) {
	_currentScreen = screen;
	_needRedraw = true;

	if (screen == kScreenGame) {
		startNewGame();  // Front Yard
	}
}

void LasthalfEngine::enterRoom(int roomId) {
	GameState::currentRoom = roomId;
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
	}

	_graphics->flushToScreen();
}

void LasthalfEngine::renderTitleScreen() {
	_graphics->renderTitle();
}

void LasthalfEngine::renderGameScreen() {
	_graphics->renderGameFrame();

	const Room *room = getRoom(GameState::currentRoom);
	if (!room) {
		warning("Room %d not found", GameState::currentRoom);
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

	// State-dependent sprites (items, open doors, scenery) — drawn by the
	// room class from GameState (original composer guarded draws)
	room->drawSprites(*_graphics);

	// Exit glyphs
	room->drawExitGlyphs(*_graphics);

	// Inventory items held in the panel box
	drawInventory();

	// Command list
	_graphics->renderCommands((int)_armedCommand - 1);

// Description and messages share one text slot: a message replaces the
	// description and persists until the next message or room change replaces
	// it (original: the message window is only cleared by the next print).
	if (!_message.empty()) {
		_graphics->renderDescription(_message);
	} else if (room->getDescription()) {
		// One description per room; every other text is the result of an
		// action and is shown through showMessage() instead.
		_graphics->renderDescription(room->getDescription());
	}

	// Cursor
	PixImage *cursorPix = getPix("cursor.pix");
	_graphics->renderCursor(cursorPix, _cursorX, _cursorY);
}

void LasthalfEngine::drawInventory() {
	// Inventory slot pass, replicating the original composer (lasthalf.exe
	// lm0x2c82-0x314a): each held item's sprite is drawn at its panel
	// position, and pending (odd) slot states are promoted to the steady
	// even state. The original draws only on the pending state and lets the
	// pixels persist in VRAM; this engine redraws the whole screen every
	// pass, so the sprite is derived from the current state each time —
	// pending states show the next even state's sprite (which is what the
	// original draws at promotion), and "used" states without their own
	// sprite (key==3, bone==3) keep showing their last sprite, matching the
	// original's persistent pixels.
	for (int i = 0; i < GameState::kNumInventorySlots; i++) {
		const GameState::InventorySlot &slot = GameState::kInventorySlots[i];
		int state = *slot.var;
		if (state <= 0)
			continue;  // item not held

		int visual = (state & 1) ? state + 1 : state;
		const GameState::InventorySlotState *best = nullptr;
		for (int j = 0; j < slot.numStates; j++) {
			if (slot.states[j].state > visual)
				break;
			best = &slot.states[j];
		}
		if (best) {
			PixImage *pix = getPix(best->pix);
			// Original PUT mode 0xff03 is opaque (see drawSprite); the
			// panel interior behind the slots is black, matching the
			// sprites' color-0 background.
			if (pix)
				_graphics->blitPix(pix, best->x, best->y, false);
		}
		// Promote pending states only where the original has a pending draw
		// for the transition (i.e. a sprite entry for the next even state).
		if ((state & 1) && best && best->state == state + 1)
			*slot.var = state + 1;
	}
}

void LasthalfEngine::handleKeyDown(const Common::KeyState &kbd) {
	if (_currentScreen == kScreenTitle) {
		// Any key advances from title to game
		setScreen(kScreenGame);
		return;
	}

	// Modal death dialog (original lm0xebf8): single keystrokes only — Y/y
	// restarts a new game, N/n quits (RT3E_1 EXIT), any other key keeps
	// waiting (the original loops back to the key read).
	if (_deathQuery) {
		if (kbd.ascii == 'y' || kbd.ascii == 'Y') {
			startNewGame();
		} else if (kbd.ascii == 'n' || kbd.ascii == 'N') {
			_running = false;
		}
		_needRedraw = true;
		return;
	}

	// Game screen
	// Speak sentence input mode: the original prints "Enter your sentence:"
	// and reads a line (lasthalf.exe lm0xe87f-e8b5, runtime RT3F_184 into
	// the string var v343e). Enter submits the sentence to Command::runSpeak,
	// Escape cancels, Backspace edits; printable keys echo into the message
	// window after the prompt.
	if (_speakInput) {
		if (kbd.keycode == Common::KEYCODE_RETURN || kbd.keycode == Common::KEYCODE_KP_ENTER) {
			_speakInput = false;
			CommandResult res;
			Command::runSpeak(_speakX, _speakY, _speakSentence, res);

			if (res.message)
				showMessage(res.message);

			if (res.targetRoom >= 0)
				enterRoom(res.targetRoom);

			// Same goto semantics as the other commands (postfe8 / postfe2 /
			// hub / mainloop) — see applyPostAction.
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

	// Book reader mode (examine special): T turns the page, Q stops reading.
	// Other keys are swallowed — the original waits in a key loop (examine.exe
	// lm 0x6b5e) until T or Q is pressed.
	if (_bookPage >= 0 && kbd.keycode != Common::KEYCODE_ESCAPE) {
		if (kbd.ascii == 't' || kbd.ascii == 'T') {
			if (_bookPage < 3) {
				_bookPage++;
				showBookPage();
				if (_bookPage == 3)
					_bookPage = -1;  // last page: original chains back immediately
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
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_d:
		// Confirm: execute armed command at current cursor position
		if (_armedCommand != kCmdNone)
			executeArmedCommand();
		break;
	default:
		break;
	}
}

void LasthalfEngine::handleMouseMove(int x, int y) {
	if (_currentScreen == kScreenGame && !_deathQuery) {
		_cursorX = x;
		_cursorY = y;
		// Original cursor-var space: screen pixels, clamped by the original
		// game to [2,600]x[2,330] (lasthalf.exe lm 0x4b20).
		GameState::cursorX = x < 2 ? 2 : (x > 600 ? 600 : x);
		GameState::cursorY = y < 2 ? 2 : (y > 330 ? 330 : y);
		_needRedraw = true;
	}
}

void LasthalfEngine::handleMouseClick(int x, int y) {
	if (_currentScreen == kScreenTitle) {
		// Any click advances from title to game
		setScreen(kScreenGame);
		return;
	}

	// Modal death dialog: the mouse does nothing (the original's dialog
	// loop reads keys only).
	if (_deathQuery) {
		_needRedraw = true;
		return;
	}

	// Game screen: update cursor position
	_cursorX = x;
	_cursorY = y;
	// Original cursor-var space: screen pixels clamped to [2,600]x[2,330]
	GameState::cursorX = x < 2 ? 2 : (x > 600 ? 600 : x);
	GameState::cursorY = y < 2 ? 2 : (y > 330 ? 330 : y);

	// While the book reader is active the original waits for T/Q keys only;
	// mouse clicks do nothing.
	if (_bookPage >= 0) {
		_needRedraw = true;
		return;
	}

	// Same while a speak sentence is being entered (the original's input
	// loop reads the keyboard only).
	if (_speakInput) {
		_needRedraw = true;
		return;
	}

	// Check if click is on the command list (right panel)
	// Command names at x=472, y=30+14*i, each row ~14px tall
	if (x >= 460 && x < 640 && y >= 25 && y < 175) {
		int cmdIndex = (y - 30) / 14;
		if (cmdIndex >= 0 && cmdIndex < 8) {
			armCommand((CommandId)(cmdIndex + 1));
			return;
		}
	}

	// If a command is armed, execute it at this position
	if (_armedCommand != kCmdNone) {
		executeArmedCommand();
	}

	_needRedraw = true;
}

void LasthalfEngine::armCommand(CommandId cmd) {
	// Original: selecting a command sets the command var (v1956)
	// unconditionally — re-clicking the same command keeps it armed;
	// there is no toggle-off (lasthalf.exe lm 0x5794..0x5dc6).
	_armedCommand = cmd;
	_needRedraw = true;
}

void LasthalfEngine::executeArmedCommand() {
	if (_armedCommand == kCmdNone)
		return;

	processCommand(_armedCommand);

	// Original: the command var (v1956) is never cleared after execution —
	// handlers return to the main loop (lm 0x4acb) with it intact, so the
	// command stays armed until the player arms another one.
	_needRedraw = true;
}

void LasthalfEngine::showMessage(const Common::String &msg) {
	// Messages persist until replaced — the original clears the message window
	// only when printing the next message (examine.exe callsub lm 0x6033).
	_message = msg;
	_needRedraw = true;
}

void LasthalfEngine::showBookPage() {
	Common::String msg = Command::kBookReaderPages[_bookPage];
	if (_bookPage < 3) {
		// Pages 1-3 wait for T/Q with the prompt; page 4 chains back immediately
		msg += "\n";
		msg += Command::kBookReaderPrompt;
	}
	showMessage(msg);
}

void LasthalfEngine::applyPostAction(const CommandResult &res) {
	// Original goto targets: postfe8 (lm0x0fe8) sets the reload flag and
	// bumps the graphics counter; postfe2 (lm0x0fe2) bumps the counter
	// only; hub (lm0x8ba) increments the turn counter at the hub tail;
	// mainloop (lm0x4acb) does none of these.
	if (res.graphicsReload) {
		GameState::graphicsReloadFlag = 1;
		GameState::incrementGraphicsCounter();
	} else if (res.graphicsCounter) {
		GameState::incrementGraphicsCounter();
	}

	// Hub, postfe8 and postfe2 all flow through the room-graphics composer,
	// whose tail runs the timed events; mainloop gotos bypass the composer
	// entirely. The hub tail (turn increment + plant-growth counter) runs
	// on hub passes only.
	bool hubPass = res.incrementTurn;
	bool composerPass = res.incrementTurn || res.graphicsReload || res.graphicsCounter;
	bool reenterHub;
	do {
		reenterHub = false;
		if (hubPass) {
			GameState::incrementTurn();
			// Hub tail lm0x0997-0x09c4: while the room-52 plant is watered,
			// count hub passes; at 5 the Gi-Gi blooms (plant52 = 1). The
			// ==5 check also runs on the unwatered path in the original.
			if (GameState::plant52Watered == 1)
				GameState::plantGrowCounter += 1;
			if (GameState::plantGrowCounter == 5)
				GameState::plant52 = 1;
		}
		if (composerPass) {
			// Composer description chain (lm0x2600-0x48fb): the death cases
			// chain to the modal death dialog (lm0xebf8) — when one fires,
			// the timed events below never run (the dialog does not return).
			const char *death = deathText();
			if (death) {
				showDeathQuery(death);
				return;
			}
			reenterHub = runTimedEvents();
		}
		// The studySelect promotion jumps back to the event hub (lm0x49d9):
		// the next iteration is a full hub pass (turn increment, hub tail
		// and composer timed events again). It terminates because the
		// promotion clears the condition.
		hubPass = reenterHub;
		composerPass = reenterHub;
	} while (hubPass || composerPass);
}

bool LasthalfEngine::runTimedEvents() {
	bool reenterHub = false;

	// Room-43 closet girl (composer sprite chain lm0x258c/0x25ab, runs
	// before the timed-event block within a pass): the pass after GIRL.PIX
	// was drawn in the closet, the girl is gone (girlState = 2).
	if (GameState::girlClosetFlag == 1) {
		GameState::girlClosetFlag = 0;
		GameState::girlState = 2;
	}
	if (GameState::currentRoom == 43 && GameState::girlState == 1)
		GameState::girlClosetFlag = 1;

	// Turn 40 (lm0x490c): the girl's scream. The whole block — message and
	// state change — is guarded by room != 63, so being in the bathroom at
	// turn 40 suppresses it entirely.
	if (GameState::turnCounter == 40 && GameState::currentRoom != 63) {
		showMessage(kMsgScream);
		GameState::girlState = 1;
		GameState::bedroomSelect = 0;
	}
	// Turn 100 (lm0x4951): the girl is dead on the slab.
	if (GameState::turnCounter == 100)
		GameState::girlState = 2;
	// Turn 1000 (lm0x4968): tardy — entering room 72 is now DEATH.
	if (GameState::turnCounter == 1000)
		GameState::girlState = 3;
	// Turn 150 (lm0x497f): the dog appears; room 4's exit branches on dog.
	if (GameState::turnCounter == 150) {
		showMessage(kMsgBarkingDog);
		GameState::dog = 1;
	}
	// girls16 recompute (lm0x49a2): 1 while turnCounter <= 100, else 0
	// (room 16's little girls are deadly only early in the game).
	GameState::girls16 = (GameState::turnCounter <= 100) ? 1 : 0;
	// studySelect promotion (lm0x49c3): 1 -> 2, then the original re-enters
	// the event hub (lm0x49d9 jmp 0x8ba) — one extra hub pass.
	if (GameState::studySelect == 1) {
		GameState::studySelect = 2;
		reenterHub = true;
	}
	// Dog-fed counter (lm0x49dc): while the dog is eating the bone, count
	// composer passes; at 5 it leaves (dog = 0). The ==5 check runs on both
	// paths in the original.
	if (GameState::dog == 2)
		GameState::dogFedCounter += 1;
	if (GameState::dogFedCounter == 5)
		GameState::dog = 0;

	return reenterHub;
}

const char *LasthalfEngine::deathText() const {
	// Fatal conditions from the original composer description cases that
	// chain to the death dialog (lm0xebf8): room 20 (lm0x40f2), room 22
	// (lm0x4181), room 28 (lm0x41d0), room 78 (lm0x4852), room 79 (lm0x4882),
	// room 72 with girlState==3 (lm0x468f) and room 49 with the file-cabinet
	// trap sprung (lm0x48b2). The first five death texts are the rooms' own
	// descriptions (text.dat lines 18/21/23/56/57); the last two are
	// state-dependent variants (lines 49/58).
	switch (GameState::currentRoom) {
	case 20:
	case 22:
	case 28:
	case 78:
	case 79: {
		const Room *room = getRoom(GameState::currentRoom);
		return room ? room->getDescription() : nullptr;
	}
	case 72:
		return GameState::girlState == 3 ? kMsgDeathTardy : nullptr;
	case 49:
		return GameState::fileCabinetTrap == 1 ? kMsgDeathSnake : nullptr;
	default:
		return nullptr;
	}
}

void LasthalfEngine::showDeathQuery(const char *text) {
	// Original: the composer death case prints the text and the scene player
	// (SUB lm0x5ac) re-renders it; then the dialog at lm0xebf8 prints
	// "Would you like to play again? [Y/N]" (DS:0x3650) at LOCATE 22/1 and
	// reads single keystrokes — Y/y restarts (jmp 0xec85, the new-game
	// reset), N/n quits (RT3E_1 EXIT), any other key keeps waiting. The
	// death music (PLAY string DS:0x3602, guarded by the unmapped sound flag
	// v19ba) is not ported — no sound system.
	showMessage(Common::String(text) + "\n" + kMsgPlayAgain);
	_deathQuery = true;
}

void LasthalfEngine::startNewGame() {
	// Original fresh start and "play again" restart (lm0x766 init after the
	// new-game reset at lm0xec85): all variables zeroed, room 0 (Front
	// Yard), cursor (50,50), then the initial event-hub pass (lm0x8ba) — the
	// turn counter reads 1 when the player gains control and the composer
	// timed events run once (girls16 = 1).
	GameState::reset();
	_armedCommand = kCmdNone;
	_bookPage = -1;
	_speakInput = false;
	_speakSentence.clear();
	_deathQuery = false;
	_cursorX = 50;
	_cursorY = 50;
	GameState::cursorX = 50;
	GameState::cursorY = 50;
	enterRoom(0);

	// Initial event-hub pass (turn increment + hub tail + composer timed
	// events), as the original's start flows through the hub at lm0x8ba.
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
	// Cursor vars hold the original game's coordinate space (screen pixels
	// clamped to [2,600]x[2,330]); the examine tables use the same space.
	ExamineResult res;
	Command::runExamine(GameState::cursorX, GameState::cursorY, res);

	switch (res.special) {
	case kExSpecialBookReader:
		_bookPage = 0;
		showBookPage();
		break;
	case kExSpecialAccessCode:
		// TODO: interactive dialog (original: examine.exe lm 0x6bc4). Mode 2 is
		// never set yet — the lasthalf room-49 rule that sets it is not ported.
		warning("Access-code dialog not yet implemented");
		showMessage(Command::kAccessCodePrompt);
		break;
	default:
		if (res.reply)
			showMessage(res.reply);
		break;
	}
	_needRedraw = true;
}

void LasthalfEngine::processGo() {
	// Cursor vars hold the original game's coordinate space (screen pixels
	// clamped to [2,600]x[2,330]); the go rules use the same space.
	CommandResult res;
	Command::runGo(GameState::cursorX, GameState::cursorY, res);

	if (res.message)
		showMessage(res.message);

	if (res.targetRoom >= 0)
		enterRoom(res.targetRoom);

	// Original goto targets (hub / postfe8 / postfe2 / mainloop) and the
	// event passes they trigger — see applyPostAction.
	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processTake() {
	// Cursor vars hold the original game's coordinate space (screen pixels
	// clamped to [2,600]x[2,330]); the take rules use the same space.
	CommandResult res;
	Command::runTake(GameState::cursorX, GameState::cursorY, res);

	if (res.message)
		showMessage(res.message);

	if (res.targetRoom >= 0)
		enterRoom(res.targetRoom);

	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processOpen() {
	// Cursor vars hold the original game's coordinate space (screen pixels
	// clamped to [2,600]x[2,330]); the open rules use the same space.
	CommandResult res;
	Command::runOpen(GameState::cursorX, GameState::cursorY, res);

	if (res.message)
		showMessage(res.message);

	if (res.targetRoom >= 0)
		enterRoom(res.targetRoom);

	// Door-state promotions 1→2 stay inline in the room open() methods
	// (PROMOTE_ON_OPEN); the studySelect promotion lives in runTimedEvents.
	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processClose() {
	// Cursor vars hold the original game's coordinate space (screen pixels
	// clamped to [2,600]x[2,330]); the close rules use the same space.
	CommandResult res;
	Command::runClose(GameState::cursorX, GameState::cursorY, res);

	if (res.message)
		showMessage(res.message);

	if (res.targetRoom >= 0)
		enterRoom(res.targetRoom);

	// postfe2 (lm0x0fe2) bumps the graphics counter only, without the
	// overlay reload flag (the room-46 drawer close rules); the room-52
	// drawer close promotion 3→0 stays inline in the room close() methods.
	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processHit() {
	// Cursor vars hold the original game's coordinate space (screen pixels
	// clamped to [2,600]x[2,330]); the hit rules use the same space.
	CommandResult res;
	Command::runHit(GameState::cursorX, GameState::cursorY, res);

	if (res.message)
		showMessage(res.message);
	else if (res.clearMessage)
		// Original handler-level CALL lmee8b (lm0xeac3): the message window
		// is cleared on the in-view path even when no rule prints.
		_message.clear();

	if (res.targetRoom >= 0)
		enterRoom(res.targetRoom);

	applyPostAction(res);
	_needRedraw = true;
}

void LasthalfEngine::processSpeak() {
	// Original speak handler entry (lm0xe866): the cursor must be inside
	// the view screen — outside, the boundary message is shown and no
	// sentence prompt follows.
	CommandResult res;
	if (Command::speakBoundary(GameState::cursorX, GameState::cursorY, res)) {
		showMessage(res.message);
		_needRedraw = true;
		return;
	}

	// In view: prompt for a sentence (original: lm0xe87f prints
	// "Enter your sentence:" and runtime RT3F_184 reads a line into the
	// string var v343e). The engine collects the line in _speakSentence
	// (handleKeyDown) and evaluates the rules on Enter. The click position
	// is frozen — the original's input loop does not update the cursor vars.
	_speakInput = true;
	_speakSentence.clear();
	_speakX = GameState::cursorX;
	_speakY = GameState::cursorY;
	showMessage(Command::kSpeakPrompt);
}

void LasthalfEngine::processOperate() {
	// Cursor vars hold the original game's coordinate space (screen pixels
	// clamped to [2,600]x[2,330]); the operate rules use the same space.
	// Two-phase command: the selection state (GameState::selectedItem)
	// persists across clicks — see Command::runOperate.
	CommandResult res;
	Command::runOperate(GameState::cursorX, GameState::cursorY, res);

	if (res.message)
		showMessage(res.message);
	else if (res.clearMessage)
		// Original bare CALL lmee8b (no print) in some operate rules:
		// the message window is cleared.
		_message.clear();

	if (res.targetRoom >= 0)
		enterRoom(res.targetRoom);

	applyPostAction(res);

	// Original: SHELL "EXAMINE.EXE" (operate handler lm0xd0d9, room-49
	// computer rule) — chain into the examine command at the same cursor
	// position. commandMode == 2 makes the examine computer entry fire
	// the access-code dialog.
	if (res.chainExamine)
		processExamine();

	_needRedraw = true;
}

void LasthalfEngine::processCommand(CommandId cmd) {
	if (cmd == kCmdExamine) {
		processExamine();
		return;
	}
	if (cmd == kCmdGo) {
		processGo();
		return;
	}
	if (cmd == kCmdTake) {
		processTake();
		return;
	}
	if (cmd == kCmdOpen) {
		processOpen();
		return;
	}
	if (cmd == kCmdClose) {
		processClose();
		return;
	}
	if (cmd == kCmdHit) {
		processHit();
		return;
	}
	if (cmd == kCmdSpeak) {
		processSpeak();
		return;
	}
	if (cmd == kCmdOperate) {
		processOperate();
		return;
	}
}

PixImage *LasthalfEngine::getPix(const Common::String &filename) {
	if (_pixCache.contains(filename))
		return _pixCache[filename];

	PixImage *pix = new PixImage();
	Common::String path = filename;
	if (!path.contains('.'))
		path += ".pix";

	if (!pix->loadFromFile(path)) {
		// Try lowercase (data tables use UPPERCASE, disk files are lowercase)
		Common::String lower = path;
		lower.toLowercase();
		if (!pix->loadFromFile(lower)) {
			warning("Failed to load PIX: %s", path.c_str());
			delete pix;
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
