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

#include "common/system.h"
#include "common/events.h"
#include "common/file.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/serializer.h"
#include "common/util.h"
#ifdef USE_VORBIS
#include "audio/decoders/vorbis.h"
#endif
#include "audio/audiostream.h"
#include "audio/mixer.h"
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

// Savegame payload version. Bump when the serialized layout changes; loads
// of any other version are rejected in loadGameStream (strict equality —
// no backward-compat path exists for old layouts).
static const uint32 kSaveVersion = 3;

// Optional voice lines, concatenated into a single Ogg Vorbis file
// (lh1sounds.ogg) in the game directory, one part after another in
// kVoiceLine order. startMs/durationMs are the part boundaries in
// milliseconds (the cumulative durations of the source recordings,
// rounded); playback seeks to startMs and is cut off after durationMs.
// The boundaries were verified sample-exact against the source WAVs
// (waveform correlation, 0 diff at 48000 Hz). If lh1sounds.ogg is
// regenerated from new recordings, update this table to the new
// cumulative durations.
enum VoiceLine {
	kVoiceWelcome = 0,  // title screen
	kVoiceNoescape,     // attic/coffin death (room 28)
	kVoiceGoodEvening,  // porch front door (room 1)
	kVoiceOnlyFools,    // study bookcase secret door (room 32)
	kVoiceScream        // turn-40 death clock
};
struct VoicePart {
	uint32 startMs;
	uint32 durationMs;
};
static const VoicePart kVoiceParts[] = {
	{ 0,     22300 },  // kVoiceWelcome:    0.000s, 22.300s long
	{ 22300,  5737 },  // kVoiceNoescape:  22.300s,  5.737s long
	{ 28037,  4706 },  // kVoiceGoodEvening: 28.037s, 4.706s long
	{ 32743,  5883 },  // kVoiceOnlyFools: 32.743s,  5.883s long
	{ 38626,  4015 }   // kVoiceScream:    38.626s,  4.015s long
};

// Animation tick pacing (tunable). The original increments its v18fa frame
// counter once per main-loop iteration in rooms with animated features
// (lm0x4cb1-0x4e45) and blits keyframes at counter==1 and ==100, so one
// animation frame lasts 99 ticks. The original's iteration speed was never
// measured; a 20000-iteration busy-wait measured ~0.75-1.0s in DOSBox
// (ending delay lm0x479b-0x47b2), putting the main loop at roughly
// 200-1000 iterations/sec — this default lands in that range. One frame
// then lasts ~0.1-0.5s. Adjust to taste when comparing against the
// original.
static const uint32 kAnimTickMs = 2;

// Ghost sequence frame pause (tunable). The original pauses after each
// middle frame of the room-39 platter ghost with RT3F_111 (sleep service)
// plus a v1f9a busy-wait to 1000 (lm0x23bb-0x23da and lm0x23f2-0x2412).
// RT3F_111 takes a float count in SI — its other call site passes 11
// (lm0xee4b), which only makes sense as timer ticks (~55ms each at
// 18.2Hz), not seconds — so one pause is ~55ms + the busy-wait
// (~40ms calibrated from the ending's ~20000-iteration wait measuring
// 0.75-1.0s in DOSBox) ≈ 100ms: the original ghost is a quick flash.
// Adjust to taste when comparing against the original.
static const uint32 kGhostFrameMs = 100;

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
	  _accessInput(false),
	  _deathQuery(false),
	  _endingChainAt(0),
	  _nextAnimTick(0) {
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

	// Optional title voice line: the original queues its title tune (PLAY
	// string DS:0x1eaa) at lm0x72e-0x731, right before printing "Press Any
	// Key To Begin." (lm0x743). Missing file = silent. Registered under
	// _titleSoundHandle so setScreen() can interrupt it when the player
	// advances into the game.
	playSound(kVoiceWelcome, &_titleSoundHandle);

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

		// Main-loop animation tick (original lm0x4cb1-0x55ac): the original
		// increments its v18fa frame counter once per main-loop iteration
		// and blits keyframes at counter==1 and ==100 (wrap 200->1 at
		// lm0x4e48-0x4e5b). The engine paces the single global
		// GameState::animCounter with kAnimTickMs; rooms derive the visible
		// frame from the counter phase in drawSprites (generated from
		// ANIMATIONS in gen_rooms.mjs). The original suspends its main loop
		// during modals and on non-game screens, so the tick is gated the
		// same way.
		if (_currentScreen == kScreenGame && !_deathQuery && _bookPage < 0 &&
		    !_speakInput && !_accessInput && !_endingChainAt) {
			const uint32 now = _system->getMillis();
			int catchUp = 0;
			while (now >= _nextAnimTick && catchUp++ < 50) {
				_nextAnimTick += kAnimTickMs;
				if (++GameState::animCounter == 200)
					GameState::animCounter = 1;
			}
			// Room-60 matchbox slide counter (original v1966: incremented
			// once per main-loop iteration under guard room==60 &
			// matches==0 at lm0x4d80, wrap ==100->1 at lm0x4ef7).
			// The engine ticks GameState::slideCounter once per run-loop
			// iteration, globally (same deviation class as animCounter —
			// the original freezes it outside room 60, so its phase on
			// room entry is carried over while the engine's is
			// time-based). RoomGraphics::drawSlide (room.cpp, generated
			// from SLIDES in gen_rooms.mjs) derives the x position from
			// it. Ticked at loop rate (~100 steps/sec) for a smooth
			// slide; the original's exact step rate was never measured —
			// move this increment into the tick loop above for a faster
			// rattle if comparison shows the original is quicker.
			if (++GameState::slideCounter == 100)
				GameState::slideCounter = 1;
			// Redraw every loop iteration: the slide moves 1px per step
			// and needs per-step redraws to look smooth. The flicker
			// animations only change the picture at counter phase
			// boundaries, so the extra redraws are visually no-ops for
			// them (previously redraws happened on keyframe boundaries
			// only).
			_needRedraw = true;
		} else {
			_nextAnimTick = _system->getMillis() + kAnimTickMs;
		}

		// Ending chain delay: the original busy-waits (lm0x479b-0x47b2)
		// between the "'Thank You!'" print and the CHAIN to quest.exe
		// (~0.75-1.0s measured in DOSBox; the engine uses a fixed 2s).
		// When it elapses, the engine switches to the quest.exe ending
		// screen itself.
		if (_endingChainAt && _system->getMillis() >= _endingChainAt) {
			_endingChainAt = 0;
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

// ----- savegames (ScummVM framework) -----
// The framework handles slots, filenames (lasthalf.NNN) and the extended
// header; the engine serializes the payload. The original game had its own
// Save (F9) / Load (F10) menu entries with a name prompt and a text-file
// format (lasthalf.exe lm0xf2db+, DS:0x3882/0x38a6/0x38b8); the engine uses
// ScummVM's dialogs and binary format instead, so original save files are
// not readable.

void LasthalfEngine::saveLoadState(Common::Serializer &ser) {
	// All game vars (kGameVarDefs order — same table reset() walks).
	GameState::saveLoad(ser);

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
	// Strict version equality: syncVersion alone accepts older versions
	// (it only rejects newer ones), but the payload layout changed with
	// kSaveVersion 2 (GameState gained animCounter) and 3 (gained
	// slideCounter; v2 saves could also hold the transient platterCover
	// state 1, which nothing promoted before the ghost sequence was
	// implemented), so older saves would misparse instead of failing
	// cleanly.
	if (!ser.syncVersion(kSaveVersion) || ser.getVersion() != kSaveVersion)
		return Common::kReadingFailed;
	saveLoadState(ser);
	if (ser.err())
		return Common::kReadingFailed;
	// Transient state that is deliberately not serialized.
	_endingChainAt = 0;
	_nextAnimTick = _system->getMillis() + kAnimTickMs;
	_needRedraw = true;
	return Common::kNoError;
}

bool LasthalfEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	// Saving is blocked while a modal or transient state is active: those
	// states are either not serialized (the ending chain delay) or would
	// resume mid-input after a load.
	const char *why = nullptr;
	if (_deathQuery)
		why = "Cannot save during the death dialog.";
	else if (_endingChainAt || _currentScreen == kScreenEnding)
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
	// Loading replaces all serialized state; transients are cleared in
	// loadGameStream, so loading is always allowed.
	return true;
}

void LasthalfEngine::setScreen(GameScreen screen) {
	// Leaving the title screen (any key or click advances into the game)
	// interrupts the optional title voice line.
	if (_currentScreen == kScreenTitle && screen != kScreenTitle)
		_system->getMixer()->stopHandle(_titleSoundHandle);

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
	// quest.exe main (CHAINed from lasthalf.exe's ending block): LOADGFX
	// "ROSE.PIX", set draw pos (10,1) (RT3E_137 bx=0xa dx=1), blit
	// (RT3E_88 bx=buffer dx=4 — the mode value's exact meaning is
	// unknown; on the black screen opaque and transparent are
	// pixel-identical), LOCATE row 11 col 1 (RT3E_66 bx=0xb / RT3E_68
	// bx=1, 1-based) and print the 11 letter lines (descriptors
	// DS:0xf356-0xf4c4, lengths verified against the live DS dump).
	// Text cells are 8x14 (EGA mode 0x10); engine text y is the
	// capital-top line (cell top + 2), so line i sits at y = 142+14*i.
	// Layout verified pixel-exact against a DOSBox capture.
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
	for (int i = 0; i < 11; i++)
		_graphics->drawText(0, 142 + 14 * i, kEndingLines[i], 15);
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

	// View screen frame: white 1px outline around the room picture,
	// (1,20)-(289,186) inclusive = the kRoomPic rect. Original: composer
	// LINE box lm0x1ef0, drawn right after the room picture PUT (it
	// overwrites the picture's outermost pixel row/column) and before the
	// state sprite overlays — same order here.
	_graphics->drawRect(kRoomPicX, kRoomPicY, kRoomPicW, kRoomPicH, 15);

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

	// Score dollar bills (original composer bill block lm0x3172-0x317d:
	// PUT DOLLAR.PIX at (v19c2, 200) in opaque mode 0xff03, v19c2 starting
	// at 2 and advancing 10 px per bill — the 38px-wide bills overlap into
	// a stack, each covering the previous one's right side). The engine
	// redraws every frame, so all bills are derived from scoreCount: bill
	// i at (2 + 10*i, 200), drawn in order to reproduce the original's
	// incremental VRAM PUTs.
	if (GameState::scoreCount > 0) {
		PixImage *bill = getPix("DOLLAR.PIX");
		if (bill) {
			for (int i = 0; i < GameState::scoreCount; i++)
				_graphics->blitPix(bill, 2 + 10 * i, 200, false);
		}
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
	// Ending chain delay: the original busy-waits (lm0x479b-0x47b2)
	// between the "'Thank You!'" print and the CHAIN — no input is
	// processed, and quest.exe flushes the keyboard buffer (RT3D_6)
	// before its own key wait, so keys pressed now are discarded.
	if (_endingChainAt)
		return;

	if (_currentScreen == kScreenTitle) {
		// Any key advances from title to game
		setScreen(kScreenGame);
		return;
	}

	// Ending screen (quest.exe): the scroll letter waits in a key loop
	// (RT3F_97/RT3F_98 read-compare) — any key takes the exit path.
	// The original then leaves graphics mode, prints "Register to
	// receive PART 2." and EXITs to DOS; the engine quits straight
	// back to the launcher (that final screen is not reproduced).
	if (_currentScreen == kScreenEnding) {
		_running = false;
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

	// Access-code dialog input mode (original: examine.exe lm 0x6bc4-d5c).
	// Up to 5 keys are read one at a time and echoed after the prompt;
	// Enter submits early and the 5th key submits automatically. Escape
	// cancels and Backspace edits — engine conveniences the original does
	// not have (it counts both as ordinary characters).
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
	// Save (F9) / Load (F10): original menu entries 9/10 (lasthalf.exe
	// DS:0x289a/0x28b0, menu draw lm0x3ce7/0x3cff at LOCATE rows 11/12).
	// They open ScummVM's save/load dialogs (Engine::saveGameDialog /
	// loadGameDialog) instead of the original's name-prompt flow.
	case Common::KEYCODE_F9:  saveGameDialog(); break;
	case Common::KEYCODE_F10: loadGameDialog(); break;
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
	if (_currentScreen == kScreenGame && !_deathQuery && !_endingChainAt) {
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
	// Ending chain delay — see handleKeyDown.
	if (_endingChainAt)
		return;

	if (_currentScreen == kScreenTitle) {
		// Any click advances from title to game
		setScreen(kScreenGame);
		return;
	}

	// Ending screen: the original's key loop reads the keyboard only.
	if (_currentScreen == kScreenEnding) {
		_needRedraw = true;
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

	// Same while a speak sentence or an access code is being entered (the
	// original's input loops read the keyboard only).
	if (_speakInput || _accessInput) {
		_needRedraw = true;
		return;
	}

	// Check if click is on the command list (right panel)
	// Command names at x=472, y=30+14*i, each row ~14px tall
	if (x >= 460 && x < 640 && y >= 25 && y < 184) {
		int cmdIndex = (y - 30) / 14;
		if (cmdIndex >= 0 && cmdIndex < 8) {
			armCommand((CommandId)(cmdIndex + 1));
			return;
		}
		// Save/Load rows (original menu entries 9/10 at LOCATE rows 11/12,
		// engine y=142/156): instant actions, not armed commands.
		if (cmdIndex == 8) { saveGameDialog(); return; }
		if (cmdIndex == 9) { loadGameDialog(); return; }
		// Quit row (original menu entry 11 at LOCATE row 13, engine
		// y=170, no F-key): opens ScummVM's main menu dialog.
		if (cmdIndex == 10) { openMainMenuDialog(); return; }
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
	// Arming any command other than Operate also clears the operate item
	// selection: the main-loop input path zeroes v2b7a whenever the
	// command var != 8 (Operate) (lm 0x5dd2-0x5de6), so a selection only
	// survives while Operate stays armed.
	if (cmd != kCmdOperate)
		GameState::selectedItem = 0;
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

void LasthalfEngine::playSound(int part, Audio::SoundHandle *handle) {
#ifdef USE_VORBIS
	if (part < 0 || part >= ARRAYSIZE(kVoiceParts))
		return;
	const VoicePart &p = kVoiceParts[part];
	// Optional voice lines, concatenated into a single Ogg Vorbis file
	// (lh1sounds.ogg) in the game directory. Ownership: the File is handed
	// to the Vorbis stream chain (DisposeAfterUse::YES); the limiting
	// wrapper cuts playback at the part's end, and playStream's default
	// autofreeStream frees the whole chain when playback ends.
	Common::File *file = new Common::File();
	if (!file->open(Common::Path("lh1sounds.ogg", '/'))) {
		delete file;
		return;  // not present — silent by design
	}
	Audio::SeekableAudioStream *stream = Audio::makeVorbisStream(file, DisposeAfterUse::YES);
	if (!stream) {
		warning("playSound: cannot decode lh1sounds.ogg");
		return;  // makeVorbisStream already deleted the file
	}
	if (!stream->seek(Audio::Timestamp(p.startMs, 1000))) {
		warning("playSound: cannot seek to voice part %d", part);
		delete stream;  // the stream chain owns the file
		return;
	}
	Audio::AudioStream *limited = makeLimitingAudioStream(stream, Audio::Timestamp(p.durationMs, 1000), DisposeAfterUse::YES);
	_system->getMixer()->playStream(Audio::Mixer::kSFXSoundType, handle, limited);
#else
	// Built without Vorbis support: the optional voice lines are silent,
	// exactly like missing files.
	(void)part;
	(void)handle;
#endif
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

void LasthalfEngine::submitAccessCode() {
	_accessInput = false;
	// Original (examine.exe lm 0x6ccf-d5c): the collected keys are compared
	// against "EVARG" and "evarg" — exact, case-sensitive, no mixed case.
	// A match clears the window and prints the two spell lines; otherwise
	// "Access Denied!" is printed below the echoed input. Either way the
	// dialog returns to the game, and no game variable is set on success —
	// the spell words are player knowledge for the Speak command.
	if (_accessCode == Command::kAccessCodeUpper || _accessCode == Command::kAccessCodeLower) {
		showMessage(Common::String(Command::kAccessCodeSuccessLine1) + "\n" + Command::kAccessCodeSuccessLine2);
	} else {
		showMessage(Common::String(Command::kAccessCodePrompt) + _accessCode + "\n" + Command::kAccessCodeDenied);
	}
	_accessCode.clear();
}

void LasthalfEngine::applyPostAction(const CommandResult &res) {
	// Original goto targets: postfe8 (lm0x0fe8) sets the reload flag
	// (v192a) and bumps a runtime-internal counter (RT3E_20 — not a
	// data-segment variable); postfe2 (lm0x0fe2) bumps that internal
	// counter only; hub (lm0x8ba) increments the turn counter at the hub
	// tail; mainloop (lm0x4acb) does none of these. The engine keeps the
	// two graphics paths as composerPass markers only.
	if (res.graphicsReload)
		GameState::graphicsReloadFlag = 1;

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
			// Room-39 platter ghost (open rule lm0xb973 + composer
			// state-1 block lm0x237e-0x2430): opening the cover plays a
			// four-frame materialization — GHOST1 @(156,99) (blitted
			// inline in the open rule), then the composer blits GHOST2
			// @(153,66), GHOST3 @(155,23) and GHOST4 @(155,24) with a
			// pause after each of the first three frames (original:
			// RT3F_111 sleep + v1f9a busy-wait to 1000, lm0x23bb-0x23da
			// and lm0x23f2-0x2412) — the ghost rises out of the platter
			// and vanishes, leaving the empty platter (GHOST4 is the
			// empty frame; its 9 bright pixels vs GHOST3's 271 confirm
			// it). The composer then promotes platterCover 1->2
			// (lm0x242a). The frames overlay opaquely, each carrying its
			// background patch; verified pixel-identical (0 px diff)
			// that the accumulated result equals GHOST4 alone, which
			// Room39::drawSprites draws at platterCover >= 2. The
			// original busy-waits (input frozen during the pauses); the
			// engine blocks the same way.
			if (GameState::currentRoom == 39 && GameState::platterCover == 1) {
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
				GameState::platterCover = 2;
				_needRedraw = true;
			}
			// Composer state-3 block (lm0x2433-0x2475): open rule 2
			// (lm0xba3b) sets platterCover 3 and reloads graphics; the
			// block re-blits GHOST4 @(155,24) — a no-op here, drawSprites
			// already draws it at >= 2 — and promotes 3->2 (lm0x2470).
			if (GameState::currentRoom == 39 && GameState::platterCover == 3)
				GameState::platterCover = 2;
			// Composer bill block (lm0x3164-0x31ac): a pending score trigger
			// (v19be) draws a dollar bill at (scoreBillX, 200), advances
			// scoreBillX by 10, increments scoreCount and clears the trigger.
			// The block runs before the death cases (lm0x411e+), so a scoring
			// action that leads to death still counts its bill. The bill
			// pixels themselves are derived from scoreCount at render time
			// (renderGameScreen) — the engine redraws the whole screen each
			// frame instead of PUTing incrementally into persistent VRAM.
			if (GameState::inventoryChanged == 1) {
				GameState::inventoryChanged = 0;
				GameState::scoreBillX += 10;
				GameState::scoreCount += 1;
			}
			// Composer description chain (lm0x2600-0x48fb): the death cases
			// chain to the modal death dialog (lm0xebf8) — when one fires,
			// the timed events below never run (the dialog does not return).
			const char *death = deathText();
			if (death) {
				// Optional voice line for the attic/coffin death (room 28,
				// whose description is the death text). Silent if absent.
				if (GameState::currentRoom == 28)
					playSound(kVoiceNoescape);
				showDeathQuery(death);
				return;
			}
			// Ending block (lm0x475a-0x47d7; in the original chain order
			// it sits between the room-72 and room-78 death cases —
			// mutually exclusive by room): room 74 with the girl saved
			// (girlState 4) prints "'Thank You!'" (descriptor DS:0xffd6,
			// with the single quotes), busy-waits (lm0x479b-0x47b2),
			// creates END.LST and CHAINs to quest.exe — terminal like
			// the death cases, the timed events below never run. The
			// engine shows the quest.exe ending screen itself and skips
			// END.LST (see _endingChainAt).
			if (GameState::currentRoom == 74 && GameState::girlState == 4) {
				showMessage("'Thank You!'");
				_endingChainAt = _system->getMillis() + 2000;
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
		playSound(kVoiceScream);  // optional voice line, silent if absent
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
	_accessInput = false;
	_accessCode.clear();
	_deathQuery = false;
	_endingChainAt = 0;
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
		// Original: examine.exe lm 0x6bc4 — clear the message window, print
		// "Enter Access Code: " and read up to 5 keys (collected in
		// handleKeyDown, evaluated by submitAccessCode).
		_accessInput = true;
		_accessCode.clear();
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
	// Optional voice lines (parts of lh1sounds.ogg in the game dir; silent
	// when absent) play on the door-opening transitions, wherever the
	// command that caused them is evaluated: the porch front door (room 1
	// open rules lm0xb406/lm0xb467 set doorFront 0->1) and the study
	// bookcase secret door (room 32 open rule lm0xb08c and go rule
	// lm0x88e0 set studySelect 0->1 while moving to room 33). Snapshot the
	// two vars before the command runs and check the transition after it,
	// so each line plays exactly once even though the open rules can
	// re-fire on an already-open door (the "already open" rule returns
	// early without changing state, leaving the post-value at 1).
	// studySelect is checked against any nonzero post-value because the
	// composer promotes 1->2 inside applyPostAction (runTimedEvents) —
	// normally in the same command (both rules goto the hub), but the
	// death/ending early returns in applyPostAction can skip the promotion.
	// Save/Load/Quit bypass this dispatcher (they call the dialogs
	// directly), so loading a save cannot false-trigger a line.
	const int32 doorFrontBefore = GameState::doorFront;
	const int32 studySelectBefore = GameState::studySelect;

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

	if (doorFrontBefore == 0 && GameState::doorFront == 1)
		playSound(kVoiceGoodEvening);
	if (studySelectBefore == 0 && GameState::studySelect != 0)
		playSound(kVoiceOnlyFools);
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
			// Cache the failure: callers re-request every frame, and some
			// releases ship without optional files (e.g. the lasthaf*.pix
			// borders) — those must cost one attempt per session, not one
			// per frame. Callers render nothing (black) for nullptr.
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
