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


#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/system.h"

#include "engines/advancedDetector.h"
#include "engines/util.h"

#include "graphics/cursorman.h"
#include "graphics/paletteman.h"

#include "backends/audiocd/audiocd.h"

#include "tiger/graphics.h"
#include "tiger/scene.h"
#include "tiger/tiger.h"

namespace Tiger {

TigerEngine::TigerEngine(OSystem *syst, const ADGameDescription *gameDesc) :
		Engine(syst), _gameDescription(gameDesc), _rnd("tiger"), _gfx(nullptr), _scene(nullptr),
		_gameCursor(kCursorNone), _activeGadgets(nullptr), _lastGadget(0), _screenMode(kModeTitle),
		_highlightSlot(0), _hour(1), _rsIndex(0), _gameRunning(true),
		_endLost(false), _endWon(false), _labelSaveNext(true), _savedLabelSlot(0), _timerEnd(0),
		_ghostPlaying(false), _ghostFinished(false), _ghostStep(0), _ghostPart(1), _skipRequested(false), _lastClickTime(0) {
	// The game data lives in SCENE/ and UI/ below the game directory
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(gameDataDir, "scene");
	SearchMan.addSubDirectoryMatching(gameDataDir, "ui");
}

TigerEngine::~TigerEngine() {
	delete _scene;
	delete _gfx;
}

bool TigerEngine::hasFeature(EngineFeature f) const {
	return f == kSupportsReturnToLauncher;
}

Common::Error TigerEngine::run() {
	// The original runs in VGA mode X, 320x240x256
	initGraphics(320, 240);
	_gfx = new GfxManager(this);
	_scene = new ScenePlayer(this);

	// Music is CD audio (tracks or ripped files)
	g_system->getAudioCDManager()->open();

	debugC(1, kDebugGeneral, "Tiger engine started for '%s'", getGameId());

	// game_init: the three cursors come from a screen file
	if (!_cursorScreen.load("CURSORS.DAT") || _cursorScreen._cursors.size() < 3)
		warning("Tiger: can't load the cursors from UI/CURSORS.DAT");
	setGameCursor(kCursorDefault);

	// app_main: game_init (logo), then the scene list (INTRO), then the title screen
	CursorMan.showMouse(false);
	playLogo();
	if (!shouldQuit())
		playScene(kSceneIntro);

	CursorMan.showMouse(true);
	showTitle();
	mainLoop();

	// game_shutdown
	_curScreen.clear();
	g_system->getAudioCDManager()->stop();
	return Common::kNoError;
}

bool TigerEngine::pollEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_KEYDOWN:
			if (event.kbd.keycode == Common::KEYCODE_ESCAPE)
				_skipRequested = true;
			break;
		case Common::EVENT_LBUTTONDOWN: {
			const uint32 now = g_system->getMillis();
			if (now - _lastClickTime < 500)
				_skipRequested = true;
			_lastClickTime = now;
			break;
		}
		default:
			break;
		}
	}
	g_system->getAudioCDManager()->update();
	return !shouldQuit();
}

bool TigerEngine::waitMillis(uint32 ms) {
	const uint32 end = g_system->getMillis() + ms;
	while (g_system->getMillis() < end) {
		if (!pollEvents() || _skipRequested)
			return false;
		g_system->updateScreen();
		g_system->delayMillis(10);
	}
	return true;
}

void TigerEngine::playLogo() {
	ScreenResource logo;
	if (!logo.load("LOGO.DAT"))
		return;

	playCdTrack(2);

	// show_screen (1,1)(2,1): palette and first picture, then a 9 second timer
	if (!logo._cluts.empty())
		_gfx->setPalette(*logo._cluts[0]);
	if (!logo._cels.empty())
		_gfx->drawCel(*logo._cels[0], kTransitionDraw);
	if (waitMillis(9000) && logo._cels.size() > 1) {
		// show_screen (2,2): second picture, 9 more seconds
		_gfx->drawCel(*logo._cels[1], kTransitionDraw);
		waitMillis(9000);
	}

	clearSkipRequest();
	g_system->getAudioCDManager()->stop();
}

namespace {

/**
 * Room letters, in room index order:
 *   A  Foyer           J  Drawing Room
 *   B  Parlor          K  Gallery
 *   C  Conservatory    L  West Hall
 *   D  Library         M  East Hall
 *   E  Trophy Room     N  Blue Room
 *   F  Dining Room     P  Green Room
 *   G  Kitchen         Q  Yellow Room
 *   H  Wine Cellar     R  Red Room
 */
const char kRoomLetters[] = "ABCDEFGHJKLMNPQR";

} // End of anonymous namespace

void TigerEngine::playScene(int index) {
	static const char *const kSpecialScenes[] = {
		"15F", "15F2", "15F3", "15F4", "15F5", "15F6", "15E",
		"P1", "P2", "P3", "P4", "P5", "P6", "P7", "P8", "P9", "P10", "P11", "P12", "P13", "P14",
		"PROLOGUE", "INTRO", "LOGO",
		"RS1", "RS2", "RS3", "RS4", "RS5", "RS6", "RS7", "RS8",
		"P15"
	};

	Common::String name;
	if (index >= 0 && index < kSceneGridCount)
		name = Common::String::format("%d%c", index / 16 + 1, kRoomLetters[index % 16]);
	else if (index >= kSceneGridCount && index < kSceneCount)
		name = kSpecialScenes[index - kSceneGridCount];
	else
		return;

	// TODO: when a scene can't be loaded, the original shows UI/TGRWORK.CEL for a moment (not on this CD)
	setGameCursor(kCursorWait);
	g_system->getAudioCDManager()->stop();
	_gfx->clearScreen();
	_scene->play(Common::Path(name + ".RTF"));
	_lastGadget = 0;
}

bool TigerEngine::showScreen(const ScreenResource &screen, const ShowAction *actions, uint count) {
	for (uint i = 0; i < count; ++i) {
		const uint16 op = actions[i]._op;
		const uint16 index = actions[i]._arg - 1;	// 1-based in the original requests

		switch (op) {
		case kShowClut:
			if (index >= screen._cluts.size())
				break;
			_gfx->setPalette(*screen._cluts[index]);
			break;

		case kShowCel:
			// api_celShow
			if (index >= screen._cels.size())
				break;
			_gfx->drawCel(*screen._cels[index], kTransitionDraw);
			break;

		case kShowCelSave:
			// api_celShowSaveBg: keeps what is under the cel for a later kShowCelHide
			if (index >= screen._cels.size())
				break;
			_gfx->showCel(*screen._cels[index]);
			break;

		case kShowCelHide:
			if (index >= screen._cels.size())
				break;
			_gfx->hideCel(*screen._cels[index]);
			break;

		case kShowGadgets:
			if (index >= screen._gadgetLists.size())
				break;
			_activeGadgets = screen._gadgetLists[index];
			break;

		case kShowCursor:
			if (index >= screen._cursors.size())
				break;
			setCursor(*screen._cursors[index]);
			break;

		default:
			// show_screen reports "Invalid Action" and stops
			warning("Tiger: show_screen: invalid action %d", op);
			return false;
		}

		debugC(2, kDebugGraphics, "show_screen: op %d, arg %d", op, actions[i]._arg);
	}
	return true;
}

bool TigerEngine::showFullScreen(const ScreenResource &screen) {
	static const ShowAction kFullScreen[] = {
		{ kShowClut, 1 },
		{ kShowCel, 1 },
		{ kShowGadgets, 1 }
	};
	return showScreen(screen, kFullScreen, ARRAYSIZE(kFullScreen));
}

void TigerEngine::setGameCursor(GameCursor cursor) {
	// Only calls api_setCursor when the cursor actually changes
	if (cursor == _gameCursor || cursor == kCursorNone || (uint)cursor >= _cursorScreen._cursors.size())
		return;
	setCursor(*_cursorScreen._cursors[cursor]);
	_gameCursor = cursor;
}

void TigerEngine::setCursor(const Cursor &cursor) {
	// INT 33h semantics: screen = (screen AND andMask) XOR xorMask.
	// Indices: 0 = transparent, 1 = white, 2 = black.
	static const byte cursorPalette[] = {
		0x00, 0x00, 0x00,
		0xFF, 0xFF, 0xFF,
		0x00, 0x00, 0x00
	};

	byte pixels[Cursor::kSize * Cursor::kSize];
	for (int y = 0; y < Cursor::kSize; ++y) {
		for (int x = 0; x < Cursor::kSize; ++x) {
			const bool andBit = (cursor._andMask[y] >> (15 - x)) & 1;
			const bool xorBit = (cursor._xorMask[y] >> (15 - x)) & 1;
			byte color;
			if (andBit)
				color = xorBit ? 1 : 0;	// invert is approximated with white
			else
				color = xorBit ? 1 : 2;
			pixels[y * Cursor::kSize + x] = color;
		}
	}

	CursorMan.replaceCursorPalette(cursorPalette, 0, 3);
	CursorMan.disableCursorPalette(false);
	CursorMan.replaceCursor(pixels, Cursor::kSize, Cursor::kSize, cursor._hotX, cursor._hotY, 0);
}

// ---------------------------------------------------------------------------
// Game layer
// ---------------------------------------------------------------------------

namespace {

/** CD tracks picked at random for the map and room screens (g_roomMusic) */
const byte kRoomMusic[8] = { 6, 7, 8, 9, 10, 11, 12, 13 };

/**
 * Map gadgets (UI1): gadget id -> room index (cb_roomClick_*) and label cel slot (cb_roomEnter_*).
 * Some rooms have two areas.
 */
struct MapGadget {
	uint16 _id;
	int8 _room;
	int8 _labelSlot;
};

const MapGadget kMapGadgets[] = {
	{  1, 12,  2 }, {  2,  8,  3 }, {  3, 13,  4 }, {  4, 10,  5 }, {  5, 11,  6 },
	{  6, 14,  7 }, {  7,  9,  8 }, {  8, 15,  9 }, {  9,  5, 10 }, { 10,  5, 10 },
	{ 11,  6, 11 }, { 12,  7, 12 }, { 13,  7, 12 }, { 14,  3, 13 }, { 15,  3, 13 },
	{ 16,  4, 14 }, { 17,  4, 14 }, { 18,  2, 15 }, { 19,  2, 15 },
	{ 63,  0, 16 }, { 64,  1, 17 }, { 65,  1, 17 }
};

const MapGadget *findMapGadget(uint16 id) {
	for (uint i = 0; i < ARRAYSIZE(kMapGadgets); ++i) {
		if (kMapGadgets[i]._id == id)
			return &kMapGadgets[i];
	}
	return nullptr;
}

/** UI/ROOMn.DAT number for each room index */
const byte kRoomScreens[16] = { 1, 4, 5, 2, 3, 6, 8, 7, 12, 11, 10, 9, 15, 14, 16, 13 };

/**
 * Rooms that have a scene, per hour (1..14), as room letters (see kRoomLetters
 * for their meaning): hour 1 has 1B.RTF, 1C.RTF... The original stores the opposite,
 * a 14x16 table of flags set when a (hour, room) has no scene.
 */
const char *const kHourScenes[14] = {
	"BCDEFGHKLNQ", "BCDFGJPR", "ACEFGHKMN", "ABDGJLM", "CDEGHJPQ", "DEGHJNP", "BFGN",
	"F", "ABCDEFHKQ", "ABCEFHKR", "ABCDGHKLM", "ABDFGJKL", "BCDEKMNPQ", "CDEGJLQ"
};

const int kLastHour = 15;

/** Professor scene for each hour (1..15) */
const int kProfessorScenes[16] = {
	0, kSceneP1, kSceneP1 + 1, kSceneP1 + 2, kSceneP1 + 3, kSceneP1 + 4, kSceneP1 + 5, kSceneP1 + 6,
	kSceneP1 + 7, kSceneP1 + 8, kSceneP1 + 9, kSceneP1 + 10, kSceneP1 + 11, kSceneP1 + 12, kSceneP1 + 13, kSceneP15
};

/**
 * Ghost play: the game playing itself. Each step shows the map with a room
 * label for 15 seconds, then plays the scene. The SOLVE screen is offered at
 * the end of each part.
 */
struct GhostStep {
	int _part;
	int _scene;
	int _labelSlot;
};

const GhostStep kGhostScript[] = {
	{ 1, 245,  3 }, { 1,   2, 15 }, { 1,   3, 13 }, { 1,   6, 11 },
	{ 1,  14,  7 }, { 1,   5, 10 }, { 1,  31,  9 }, { 1,  12,  2 },
	{ 1,  10,  5 }, { 2, 249,  6 }, { 2,  17, 17 }, { 2,  21, 10 },
	{ 2,   7, 12 }, { 2,  18, 15 }, { 2,  22, 11 }, { 2,  19, 13 },
	{ 2,  72,  3 }, { 2,  38, 11 }, { 2,  48, 16 }, { 2,  39, 12 },
	{ 2,  34, 15 }, { 2,  24,  3 }, { 2,  51, 13 }, { 2,  43,  6 },
	{ 3,  32, 16 }, { 3,  86, 11 }, { 3,  97, 17 }, { 3, 250,  8 },
	{ 3,  77,  4 }, { 3,  49, 17 }, { 3,  71, 12 }, { 3, 101, 10 },
	{ 3, 117, 10 }, { 4,  78,  7 }, { 4, 128, 16 }, { 4, 129, 17 },
	{ 4, 132, 14 }, { 4, 133, 10 }, { 4, 251,  2 }, { 4, 145, 17 },
	{ 4, 148, 14 }, { 4, 149, 10 }, { 4, 171,  6 }, { 4, 166, 11 },
	{ 4, 184,  3 }, { 4, 108,  2 }, { 4, 179, 13 }, { 4, 205,  4 },
	{ 5, 130, 15 }, { 5, 160, 16 }, { 5, 185,  8 }, { 5, 201,  8 },
	{ 5, 176, 16 }, { 5, 194, 16 }, { 5, 186,  5 }, { 5, 204,  2 },
	{ 5, 206,  7 }, { 5, 203, 16 }, { 5, 222,  7 }, { 5, 210, 15 },
	{ 5, 218,  5 }, { 5, 214, 11 }
};

/** SOLVE step 1 (UI2): room areas 20..41 are in the same order as the map ones */
const MapGadget *findSolveRoomGadget(uint16 id) {
	if (id >= 20 && id <= 38)
		return findMapGadget(id - 19);
	if (id >= 39 && id <= 41)
		return findMapGadget(id - 39 + 63);
	return nullptr;
}

// Gadget ids of the title screen (UI0) and of the map buttons (UI1)
enum {
	kGadgetPortraitFirst = 42,	///< UI2 portraits: 42..46 and 70..75
	kGadgetPortraitLast  = 46,
	kGadgetPortraitRight = 44,
	kGadgetPersonFirst   = 47,	///< UI3 people: 47..57
	kGadgetPersonRight   = 55,
	kGadgetPersonLast    = 57,
	kGadgetPortraitFirst2 = 70,
	kGadgetPortraitLast2  = 75,
	kGadgetPlayGame     = 58,
	kGadgetPlayPrologue = 59,
	kGadgetStop         = 60,
	kGadgetGhostPlay    = 61,
	kGadgetContinue     = 62,
	kGadgetProfessor    = 66,
	kGadgetSolve1       = 67,
	kGadgetSolve2       = 68,
	kGadgetQuit         = 69
};

// Label slots of the map buttons
enum {
	kSlotProfessor = 18,
	kSlotSolve     = 19,
	kSlotQuit      = 20
};

} // End of anonymous namespace

void TigerEngine::playCdTrack(int track) {
	debugC(1, kDebugSound, "CD play track %d", track);
	g_system->getAudioCDManager()->play(track, 1, 0, 0);
}

void TigerEngine::showAction(ShowOp op, uint16 arg) {
	const ShowAction action = { (uint16)op, arg };
	showScreen(_curScreen, &action, 1);
}

void TigerEngine::showTitle() {
	_activeGadgets = nullptr;	// they belong to the screen about to be replaced
	setGameCursor(kCursorWait);
	g_system->getAudioCDManager()->stop();
	_screenMode = kModeTitle;

	if (_curScreen.load("UI0.DAT")) {
		_gfx->clearScreen();
		showFullScreen(_curScreen);
	} else {
		// The original goes straight to the map when the title can't be loaded
		_hour = 1;
		showMap();
		return;
	}

	if (_endLost)
		playCdTrack(4);
	else if (_endWon)
		playCdTrack(5);
	_endLost = _endWon = false;

	refreshCursor();
	_hour = 1;
	_rsIndex = _rnd.getRandomNumber(7);
	_lastGadget = 0;
}

void TigerEngine::showMap() {
	_activeGadgets = nullptr;	// they belong to the screen about to be replaced
	setGameCursor(kCursorWait);
	g_system->getAudioCDManager()->stop();
	_screenMode = kModeMap;

	if (!_curScreen.load("UI1.DAT")) {
		warning("Tiger: can't load the map");
		return;
	}
	_gfx->clearScreen();
	showFullScreen(_curScreen);

	playCdTrack(kRoomMusic[_rnd.getRandomNumber(7)]);

	refreshCursor();
	_highlightSlot = 0;
	_lastGadget = 0;
}

void TigerEngine::refreshCursor() {
	setGameCursor(kCursorDefault);
	if (_screenMode == kModeMap && _highlightSlot) {
		showAction(kShowCelHide, _highlightSlot);
		_highlightSlot = 0;
	}
}

void TigerEngine::mainLoop() {
	while (_gameRunning && !shouldQuit()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			switch (event.type) {
			case Common::EVENT_MOUSEMOVE: {
				// The runtime sends event 0x80 when the gadget under the pointer changes,
				// including when it leaves every gadget (id 0)
				const uint16 id = _activeGadgets ? _activeGadgets->hitTest(event.mouse) : 0;
				if (id != _lastGadget) {
					_lastGadget = id;
					onGadgetEnter(id);
				}
				break;
			}

			case Common::EVENT_LBUTTONDOWN: {
				// Event 0x10
				const uint16 id = _activeGadgets ? _activeGadgets->hitTest(event.mouse) : 0;
				debugC(1, kDebugGeneral, "Click at (%d,%d): gadget %d", event.mouse.x, event.mouse.y, id);
				if (id)
					onGadgetClick(id);
				break;
			}

			default:
				break;
			}
		}

		// Event 8
		if (_timerEnd && g_system->getMillis() >= _timerEnd)
			onTimerExpired();

		g_system->getAudioCDManager()->update();
		_system->updateScreen();
		_system->delayMillis(10);
	}
}

void TigerEngine::onGadgetClick(uint16 id) {
	// Every handler stops the ghost play, except STOP (which quits) and GHOST PLAY itself
	if (id != kGadgetStop && id != kGadgetGhostPlay)
		_ghostPlaying = false;

	const MapGadget *room = findMapGadget(id);
	if (room) {
		roomClick(room->_room);
		return;
	}
	room = findSolveRoomGadget(id);
	if (room) {
		solveRoomClick(room->_room);
		return;
	}
	if ((id >= kGadgetPortraitFirst && id <= kGadgetPortraitLast) || (id >= kGadgetPortraitFirst2 && id <= kGadgetPortraitLast2)) {
		if (id == kGadgetPortraitRight)
			solve1Correct();
		else
			endWrongStep1();
		return;
	}
	if (id >= kGadgetPersonFirst && id <= kGadgetPersonLast) {
		if (id == kGadgetPersonRight)
			endWin();
		else
			endWrongStep2();
		return;
	}

	switch (id) {
	case kGadgetPlayGame:
		playGameButton();
		break;

	case kGadgetPlayPrologue:
		playPrologueButton();
		break;

	case kGadgetStop:
		// Ignored on the CDTV
		_gameRunning = false;
		break;

	case kGadgetGhostPlay:
		ghostPlayStep();
		break;

	case kGadgetContinue:
		afterSceneContinue();
		break;

	case kGadgetProfessor:
		professorButton();
		break;

	case kGadgetSolve1:
	case kGadgetSolve2:
		solveButton();
		break;

	case kGadgetQuit:
		quitButton();
		break;

	default:
		debugC(1, kDebugGeneral, "Gadget %d: no handler", id);
		break;
	}
}

void TigerEngine::onGadgetEnter(uint16 id) {
	const MapGadget *room = findMapGadget(id);
	if (room) {
		roomEnter(room->_labelSlot);
		return;
	}
	room = findSolveRoomGadget(id);
	if (room) {
		solveRoomEnter(room->_labelSlot);
		return;
	}
	if ((id >= kGadgetPortraitFirst && id <= kGadgetPortraitLast) || (id >= kGadgetPortraitFirst2 && id <= kGadgetPortraitLast2)) {
		leaveLabel();
		return;
	}
	if (id >= kGadgetPersonFirst && id <= kGadgetPersonLast) {
		setGameCursor(kCursorBig);
		return;
	}

	switch (id) {
	case kGadgetPlayGame:
	case kGadgetPlayPrologue:
	case kGadgetStop:
	case kGadgetGhostPlay:
	case kGadgetContinue:
		setGameCursor(kCursorBig);
		break;

	case kGadgetProfessor:
		buttonEnter(kSlotProfessor);
		break;

	case kGadgetSolve1:
	case kGadgetSolve2:
		buttonEnter(kSlotSolve);
		break;

	case kGadgetQuit:
		buttonEnter(kSlotQuit);
		break;

	default:
		// No gadget, or no onEnter handler: game_dispatchEvent calls game_refreshCursor
		refreshCursor();
		break;
	}
}

bool TigerEngine::hasScene(int hour, int room) const {
	if (hour < 1 || hour > ARRAYSIZE(kHourScenes) || room < 0 || room >= 16)
		return false;
	return strchr(kHourScenes[hour - 1], kRoomLetters[room]) != nullptr;
}

void TigerEngine::roomClick(int room) {
	debugC(1, kDebugGeneral, "Room %c clicked at hour %d", kRoomLetters[room], _hour);
	_activeGadgets = nullptr;
	_curScreen.clear();

	if (hasScene(_hour, room)) {
		playScene((_hour - 1) * 16 + room);
	} else if (_rnd.getRandomNumber(4) == 1) {
		// Nothing happens here at this hour: one time in five, a random scene (RS1..RS8, in turn)
		playScene(kSceneRS1 + _rsIndex);
		_rsIndex = (_rsIndex + 1) % 8;
	} else {
		// Otherwise only the room picture. The original skips the hour 15 check here:
		// it is done when the player leaves the picture (afterSceneContinue).
		++_hour;
		showRoom(room);
		return;
	}

	++_hour;
	if (_hour == kLastHour) {
		playScene(kProfessorScenes[_hour]);
		solveButton();
	} else {
		showMap();
	}
}

void TigerEngine::showRoom(int room) {
	_activeGadgets = nullptr;
	setGameCursor(kCursorWait);
	g_system->getAudioCDManager()->stop();

	if (!_curScreen.load(Common::Path(Common::String::format("ROOM%d.DAT", kRoomScreens[room])))) {
		afterSceneContinue();
		return;
	}
	_gfx->clearScreen();
	showFullScreen(_curScreen);	// the picture has a single full-screen gadget (Continue)

	playCdTrack(kRoomMusic[_rnd.getRandomNumber(7)]);
	refreshCursor();
	_lastGadget = 0;
}

void TigerEngine::afterSceneContinue() {
	_activeGadgets = nullptr;
	_curScreen.clear();

	if (_screenMode == kModeSolve1) {
		// Leaving a room picture opened from the SOLVE screen: the game is lost
		playScene(kScene15F2);
		playScene(kScene15F6);
		_endLost = true;
		showTitle();
	} else if (_hour == kLastHour) {
		playScene(kProfessorScenes[_hour]);
		solveButton();
	} else {
		showMap();
	}
}

void TigerEngine::professorButton() {
	_activeGadgets = nullptr;
	_curScreen.clear();
	playScene(kProfessorScenes[_hour]);
	showMap();
}

void TigerEngine::playGameButton() {
	_activeGadgets = nullptr;
	_curScreen.clear();
	showMap();
}

void TigerEngine::quitButton() {
	_activeGadgets = nullptr;
	_curScreen.clear();
	showTitle();
}

void TigerEngine::playPrologueButton() {
	_activeGadgets = nullptr;
	_curScreen.clear();
	playScene(kScenePrologue);
	playScene(kSceneP1);
	showMap();
}

void TigerEngine::ghostPlayStep() {
	_activeGadgets = nullptr;
	_curScreen.clear();
	_ghostPlaying = true;
	g_system->getAudioCDManager()->stop();

	if (_ghostFinished) {
		// End of the demo: back to the title, which restarts it after 3 minutes
		playScene(kScene15F6);
		showTitle();
		startTimer(3 * 60 * 1000);
		_ghostFinished = false;
		return;
	}

	playScene(kGhostScript[_ghostStep++]._scene);

	if (_ghostStep >= ARRAYSIZE(kGhostScript)) {
		_ghostStep = 0;
		_ghostPart = 1;
		playScene(kScene15F);
		showSolve1();
		_ghostFinished = true;
		return;
	}

	setGameCursor(kCursorWait);
	if (kGhostScript[_ghostStep]._part != _ghostPart) {
		// End of a part: SOLVE is offered (60 s), the timer then resumes the demo
		if (_ghostPart == 1)
			playScene(kScene15F);
		showSolve1();
		++_ghostPart;
	} else {
		showMap();
		showAction(kShowCel, kGhostScript[_ghostStep]._labelSlot);
		startTimer(15 * 1000);
	}
	refreshCursor();
}

void TigerEngine::solveButton() {
	_activeGadgets = nullptr;
	_curScreen.clear();
	playScene(kScene15F);
	showSolve1();
}

void TigerEngine::startTimer(uint32 ms) {
	_timerEnd = g_system->getMillis() + ms;
}

void TigerEngine::stopTimer() {
	_timerEnd = 0;
}

void TigerEngine::onTimerExpired() {
	stopTimer();
	if (_ghostPlaying) {
		ghostPlayStep();
		return;
	}

	if (_screenMode == kModeSolve1)
		endWrongStep1();
	else if (_screenMode == kModeSolve2)
		endWrongStep2();
}

void TigerEngine::showSolve1() {
	// "Who has the will?": 11 portraits, and the will with the house rooms to look at
	_activeGadgets = nullptr;
	setGameCursor(kCursorWait);
	_screenMode = kModeSolve1;
	g_system->getAudioCDManager()->stop();

	if (!_curScreen.load("UI2.DAT")) {
		_labelSaveNext = true;
		showMap();
		return;
	}
	_gfx->clearScreen();
	showFullScreen(_curScreen);

	playCdTrack(3);
	refreshCursor();
	_labelSaveNext = true;
	_lastGadget = 0;
	startTimer(60 * 1000);
}

void TigerEngine::showSolve2() {
	// The 11 people: pick the murderer
	_activeGadgets = nullptr;
	setGameCursor(kCursorWait);
	_screenMode = kModeSolve2;
	g_system->getAudioCDManager()->stop();
	startTimer(60 * 1000);

	if (!_curScreen.load("UI3.DAT")) {
		showMap();
		return;
	}
	_gfx->clearScreen();
	showFullScreen(_curScreen);

	playCdTrack(3);
	refreshCursor();
	_lastGadget = 0;
}

void TigerEngine::solveRoomClick(int room) {
	// The room picture keeps the SOLVE mode: leaving it loses the game (afterSceneContinue)
	stopTimer();
	_activeGadgets = nullptr;
	_curScreen.clear();
	showRoom(room);
}

void TigerEngine::solveRoomEnter(int labelSlot) {
	// The labels share one spot. Only the first one after a portrait was hovered
	// is saved, so that hovering a portrait again (leaveLabel) clears the spot.
	setGameCursor(kCursorBig);
	if (_labelSaveNext) {
		showAction(kShowCelSave, labelSlot);
		_savedLabelSlot = labelSlot;
		_labelSaveNext = false;
	} else {
		showAction(kShowCel, labelSlot);
	}
}

void TigerEngine::leaveLabel() {
	setGameCursor(kCursorBig);
	if (!_savedLabelSlot)
		return;
	showAction(kShowCelHide, _savedLabelSlot);
	_labelSaveNext = true;
}

void TigerEngine::solve1Correct() {
	stopTimer();
	_activeGadgets = nullptr;
	_curScreen.clear();
	playScene(kScene15F3);
	showSolve2();
}

void TigerEngine::endWrongStep1() {
	stopTimer();
	_activeGadgets = nullptr;
	_curScreen.clear();
	playScene(kScene15F2);
	playScene(kScene15F6);
	_endLost = true;
	showTitle();
}

void TigerEngine::endWrongStep2() {
	stopTimer();
	_activeGadgets = nullptr;
	_curScreen.clear();
	playScene(kScene15F4);
	playScene(kScene15F6);
	_endLost = true;
	showTitle();
}

void TigerEngine::endWin() {
	stopTimer();
	_activeGadgets = nullptr;
	_curScreen.clear();
	playScene(kScene15F5);
	playScene(kScene15E);
	_endWon = true;
	showTitle();
}

void TigerEngine::roomEnter(int labelSlot) {
	// game_roomEnter: hide the highlighted button, then show the room label (action 2, not saved)
	setGameCursor(kCursorBig);
	if (_highlightSlot) {
		showAction(kShowCelHide, _highlightSlot);
		_highlightSlot = 0;
	}
	showAction(kShowCel, labelSlot);
}

void TigerEngine::buttonEnter(int labelSlot) {
	// game_enterProfessor / game_enterSolve / game_enterQuit
	setGameCursor(kCursorBig);
	if (_highlightSlot == labelSlot)
		return;
	if (_highlightSlot)
		showAction(kShowCelHide, _highlightSlot);
	showAction(kShowCelSave, labelSlot);
	_highlightSlot = labelSlot;
}

} // End of namespace Tiger
