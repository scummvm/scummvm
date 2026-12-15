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


#include "common/debug.h"
#include "common/system.h"

#include "graphics/cursorman.h"

#include "tiger/condor.h"
#include "tiger/graphics.h"
#include "tiger/scene.h"

namespace Tiger {

namespace {

/**
 * ptr_sceneFilenames. S16_1..S16_12, S_REAL_DEAD, S_COND_DEAD and DUNN_SCN
 * are not on the disc.
 */
const char *const kSceneNames[] = {
	"S1_1", "S1_2", "S1_3", "S1_4", "S1_5", "S1_6", "S1_7", "S1_8",
	"S1_9", "S2_1", "S2_2", "S2_3", "S2_4", "S2_5", "S2_6", "S2_7",
	"S3_1", "S3_2", "S3_3", "S3_4", "S3_5", "S3_6", "S3_7", "S3_8",
	"S4_1", "S4_2", "S4_3", "S4_4", "S4_5", "S4_6", "S4_7", "S4_8",
	"S5_1", "S5_2", "S5_3", "S5_4", "S5_5", "S5_6", "S6_1", "S6_2",
	"S6_3", "S6_4", "S6_5", "S6_6", "S6_7", "S6_8", "S7_1", "S7_2",
	"S7_3", "S8_1", "S8_2", "S9_1_1", "S9_1_2", "S9_2_1", "S9_2_2", "S9_2_3",
	"S9_2_4", "S9_2_5", "S9_3_1", "S9_4_1", "S9_4_2", "S9_5_1", "S9_6_1", "S9_7_1",
	"S10_1_1", "S10_1_2", "S10_1_3", "S10_1_4", "S10_1_5", "S10_1_6", "S10_1_7", "S10_1_8",
	"S10_1_9", "S10_1_10", "S10_1_11", "S10_1_12", "S10_1_13", "S10_3_1", "S10_3_2", "S10_4_1",
	"S10_4_2", "S10_4_3", "S10_4_4", "S10_4_5", "S10_5_1", "S10_5_2", "S10_6_1", "S10_6_2",
	"S10_6_3", "S10_6_4", "S10_6_5", "S10_7_1", "S10_7_2", "S10_7_3", "S10_7_4", "S10_7_5",
	"S10_8_1", "S10_8_2", "S10_8_3", "S10_8_4", "S10_8_5", "S10_9_1", "S10_9_2", "S10_9_3",
	"S10_9_4", "S10_9_5", "S10_10_1", "S10_10_2", "S10_10_3", "S10_10_4", "S10_11_1", "S10_11_2",
	"S11_1_1", "S11_1_2", "S11_1_3", "S11_2_1", "S11_2_2", "S11_2_3", "S11_3_1", "S11_3_2",
	"S11_3_3", "S11_4_1", "S11_4_2", "S11_4_3", "S11_5_1", "S11_5_2", "S11_5_3", "S11_6_1",
	"S11_6_2", "S11_6_3", "S11_7_1", "S11_7_2", "S11_7_3", "S11_8_2", "S11_8_3", "S11_9_1",
	"S11_9_2", "S11_9_3", "S11_10_2", "S11_10_3", "S11_11_2", "S11_11_3", "S12_1", "S12_8",
	"S12_9", "S12_11", "S12_12", "S12_13", "S12_10", "S12_2", "S12_3", "S12_5",
	"S12_6", "S13_1", "S13_2", "S13_3", "S13_5", "S13_6", "S13_8", "S13_9",
	"S13_10", "S13_11", "S13_12", "S13_13", "S14", "S15_1", "S15_2", "S16_1",
	"S16_2", "S16_3", "S16_4", "S16_5", "S16_6", "S16_7", "S16_8", "S16_9",
	"S16_10", "S16_11", "S16_12", "S17_1", "S17_2", "S17_3", "S18_1_1", "S18_1_2",
	"S18_1_3", "S18_2_1", "S18_2_2", "S18_2_3", "S18_3_1", "S18_3_2", "S18_4_1", "S18_4_2",
	"S18_5_1", "S18_5_2", "S18_6_1", "S18_6_2", "S18_7_1", "S18_7_2", "S18_8_1", "S18_8_2",
	"S19_1", "S19_2", "S19_3", "S19_4", "S19_5", "S19_6", "S19_7", "S19_8",
	"S19_9", "S19_10", "S19_11", "S20_30", "S20_27", "S20_24", "S20_21", "S20_18",
	"S20_15", "S20_12", "S20_9", "S20_6", "S20_3", "S_REAL_DEAD", "S_COND_DEAD", "DUNN_SCN",
	"S17_0"
};

enum {
	kSceneIntro1   = 224,	///< S17_0
	kSceneIntro2   = 180,	///< S17_2
	kScenePrologue = 179	///< S17_1
};

/** g_uiNames */
const char *const kUiNames[] = {
	"UI0.DAT", "UI1.DAT", "UI2.DAT", "CURSORS.DAT",
	"ROOM1.DAT", "ROOM4.DAT", "ROOM5.DAT", "ROOM2.DAT", "ROOM3.DAT", "ROOM6.DAT", "ROOM8.DAT", "ROOM7.DAT",
	"ROOM12.DAT", "ROOM11.DAT", "ROOM10.DAT", "ROOM9.DAT", "ROOM15.DAT", "ROOM14.DAT", "ROOM16.DAT", "ROOM13.DAT",
	"UI2_01.DAT", "UI2_02.DAT", "UI2_03.DAT", "UI2_04.DAT", "UI2_05.DAT", "UI2_06.DAT",
	"UI2_07.DAT", "UI2_08.DAT", "UI2_09.DAT", "UI2_10.DAT", "UI2_11.DAT"
};

/** g_showActionSets */
const ShowAction kShowActionSet0[] = { { kShowClut, 1 }, { kShowCel, 1 }, { kShowGadgets, 1 } };
const ShowAction kShowActionSet1[] = { { kShowClut, 2 }, { kShowCel, 36 }, { kShowGadgets, 2 } };

struct ShowActionSet {
	const ShowAction *_actions;
	uint _count;
};

const ShowActionSet kShowActionSets[] = {
	{ kShowActionSet0, ARRAYSIZE(kShowActionSet0) },
	{ kShowActionSet1, ARRAYSIZE(kShowActionSet1) }
};

/**
 * g_storyTable: for each chapter and location, the suspects present
 * (bit 0x8000 >> i = suspect i), the scene that plays there, and the story
 * event function (-1 = none; step 3).
 */
struct StoryCell {
	uint16 _suspects;
	byte _scene;		///< 255 = none: g_emptyLocationScenes
	int8 _event;
};

const StoryCell kStoryTable[10][11] = {
	{ { 0x0120,   0, -1 }, { 0x0040,   9, -1 }, { 0x3800,  16,  0 }, { 0x8080,  24, -1 }, { 0x0400,  32,  1 }, { 0x0200,  38, -1 }, { 0x4000,  46,  2 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 0
	{ { 0x0100,   1, -1 }, { 0x8040,  10,  3 }, { 0x3800,  16,  0 }, { 0x0600,  25, -1 }, { 0x0400,  32,  1 }, { 0x0020,  39,  4 }, { 0x4000,  46,  2 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 1
	{ { 0x8000,   2, -1 }, { 0x8040,  10,  3 }, { 0x2A80,  17,  5 }, { 0x4140,  26,  6 }, { 0x00A0,  33,  7 }, { 0x0020,  39,  4 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 2
	{ { 0x6080,   3,  8 }, { 0x1400,  11,  9 }, { 0x2A80,  17,  5 }, { 0x0200,  27, 10 }, { 0x00A0,  33,  7 }, { 0x8900,  40, 11 }, { 0x0040,  47, 12 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 3
	{ { 0x6080,   3,  8 }, { 0x1400,  11,  9 }, { 0x1020,  18, -1 }, { 0x0200,  27, 10 }, { 0x4240,  34, 13 }, { 0x4800,  41, -1 }, { 0x0040,  47, 12 }, { 0x0400,  49, 14 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 4
	{ { 0x0420,   4, -1 }, { 0x8000,  12, 15 }, { 0x2100,  19, -1 }, { 0x1000,  28, -1 }, { 0x4240,  34, 13 }, { 0x2000,  42, 16 }, { 0x0000, 255, -1 }, { 0x0400,  49, 14 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 5
	{ { 0x1300,   5, 17 }, { 0x8000,  12, 15 }, { 0x4020,  20, -1 }, { 0x00C0,  29, 18 }, { 0x0400,  35, -1 }, { 0x2000,  42, 16 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 6
	{ { 0x6000,   6, -1 }, { 0x0200,  13, -1 }, { 0x0500,  21, 19 }, { 0x8020,  30, -1 }, { 0x1080,  36, -1 }, { 0x0840,  43, 20 }, { 0x0080,  48, 21 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 7
	{ { 0x4000,   7, -1 }, { 0x0060,  14, -1 }, { 0x0300,  22, -1 }, { 0xA800,  31, 22 }, { 0x1400,  37, 23 }, { 0x0080,  44, -1 }, { 0x0080,  48, 21 }, { 0x0400,  50, 24 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 8
	{ { 0xB200,   8, -1 }, { 0x0180,  15, -1 }, { 0x1800,  23, -1 }, { 0xA800,  31, 22 }, { 0x1400,  37, 23 }, { 0x4060,  45, -1 }, { 0x0000, 255, -1 }, { 0x0400,  50, 24 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 }, { 0x0000, 255, -1 } },  // chapter 9
};

/** g_locationDescScenes: first visit of a compartment (S12_x) */
const byte kLocationDescScenes[11] = { 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152 };

/** g_musicTracks */
const byte kMusicTracks[9] = { 2, 3, 4, 5, 6, 7, 8, 9, 10 };

/** VGA colour 31, set with each cursor */
const CursorColor kColorBlue   = { 0x00, 0x00, 0xFF };
const CursorColor kColorRed    = { 0xFF, 0x00, 0x00 };
const CursorColor kColorYellow = { 0xFF, 0xFF, 0x00 };

/** Cels of UI1 */
enum {
	kCelSuspect1  = 2,	///< 2..12: colour portraits (suspect present)
	kCelLocation1 = 14,	///< 14..24: current compartment
	kCelHover1    = 25	///< 25..35: compartment under the pointer
};

const int kStartLocation = 8;

enum {
	kGadgetLocation1 = 1,	///< 1..11: compartments of the map
	kGadgetSuspect1  = 12,	///< 12..22: suspect portraits
	kGadgetSearch    = 23,
	kGadgetTime      = 24,
	kGadgetAccuse    = 25,
	kGadgetHelp      = 26,
	kGadgetPrologue  = 27,
	kGadgetStart     = 28,
	kGadgetQuit      = 29,
	kGadgetAutopilot = 30,
	kGadgetMainQuit  = 36
};

} // End of anonymous namespace

CondorGame::CondorGame(TigerEngine *vm) : Game(vm), _uiMode(kUiTitle), _accuseMode(false), _roomDesc(true),
		_chapter(0), _location(kStartLocation), _prevLocation(kStartLocation), _hoverCel(0) {
	memset(_cellFlags, 0, sizeof(_cellFlags));
}

void CondorGame::run() {
	refreshCursor();

	// app_main: the intro scenes, then the title screen.
	// game_playSceneList parks the pointer off-screen (api_mouseSetPos(5000, 5000)).
	// TODO: the original skips them with the "skip" argument
	CursorMan.showMouse(false);
	playScene(kSceneIntro1);
	if (!_vm->shouldQuit())
		playScene(kSceneIntro2);

	CursorMan.showMouse(true);
	showTitle();
	_vm->mainLoop();

	freeScreens();
}

void CondorGame::setGameCursor(GameCursor cursor, const CursorColor &color) {
	_vm->setCursor(cursor, color);
}

void CondorGame::setWaitCursor() {
	// game_setWaitCursor doesn't change the colour
	_vm->setCursor(kCursorWait, _accuseMode ? kColorRed : kColorBlue);
}

void CondorGame::refreshCursor() {
	if (_accuseMode)
		setGameCursor(kCursorA, kColorRed);
	else
		setGameCursor(kCursorArrow, kColorBlue);
}

void CondorGame::playScene(int index) {
	if (index < 0 || index >= ARRAYSIZE(kSceneNames))
		return;
	setWaitCursor();
	_vm->stopCd();
	_vm->playRtf(Common::Path(Common::String(kSceneNames[index]) + ".RTF"));
}

void CondorGame::freeScreens() {
	_vm->_activeGadgets = nullptr;
	_mainScreen.clear();
}

void CondorGame::loadUi(int ui, int actionSet) {
	freeScreens();
	setWaitCursor();
	_vm->stopCd();
	_uiMode = ui;

	if (!_mainScreen.load(kUiNames[ui]))
		warning("Tiger: couldn't load UI[%d] %s", ui, kUiNames[ui]);
	_vm->_gfx->clearScreen();
	_vm->showScreen(_mainScreen, kShowActionSets[actionSet]._actions, kShowActionSets[actionSet]._count);
	refreshCursor();
	_vm->_lastGadget = 0;
}

void CondorGame::showAction(ShowOp op, uint16 arg) {
	const ShowAction action = { (uint16)op, arg };
	_vm->showScreen(_mainScreen, &action, 1);
}

void CondorGame::showTitle() {
	_vm->stopTimer();
	loadUi(kUiTitle, 0);

	_hoverCel = 0;
	_accuseMode = false;
	_location = _prevLocation = kStartLocation;
	_chapter = 0;
	// The original only resets the first 100 cells (chapter 9 keeps its flags for
	// locations 1-10 from a previous game)
	byte *flags = &_cellFlags[0][0];
	memset(flags, 0, 100);
	// TODO (step 3/4): clues, accusations

	_vm->playCdTrack(kMusicTracks[0]);
}

void CondorGame::showMain() {
	loadUi(kUiMain, 0);

	showLocation(_location);
	if (!(_cellFlags[_chapter][_location] & kCellPlayed))
		showSuspects(kStoryTable[_chapter][_location]._suspects);

	_vm->playCdTrack(kMusicTracks[_vm->_rnd.getRandomNumber(8)]);
	// TODO (step 3): 1-second clock unless autopilot
}

void CondorGame::showLocation(int location) {
	showAction(kShowCelSave, kCelLocation1 + location);
}

void CondorGame::hideLocation(int location) {
	showAction(kShowCelHide, kCelLocation1 + location);
}

void CondorGame::showSuspects(uint16 mask) {
	for (int i = 0; i < 11; ++i) {
		if (mask & (0x8000 >> i))
			showAction(kShowCelSave, kCelSuspect1 + i);
	}
}

void CondorGame::hideSuspects(uint16 mask) {
	for (int i = 0; i < 11; ++i) {
		if (mask & (0x8000 >> i))
			showAction(kShowCelHide, kCelSuspect1 + i);
	}
}

void CondorGame::hideHover() {
	if (_hoverCel) {
		showAction(kShowCelHide, _hoverCel);
		_hoverCel = 0;
	}
}

void CondorGame::setLocation(int location) {
	_prevLocation = _location;
	_location = location;
	hideHover();
	hideLocation(_prevLocation);
	hideSuspects(kStoryTable[_chapter][_prevLocation]._suspects);
}

void CondorGame::showLocationState() {
	showLocation(_location);
	if (!(_cellFlags[_chapter][_location] & kCellPlayed))
		showSuspects(kStoryTable[_chapter][_location]._suspects);
}

void CondorGame::locationClick(int location) {
	// TODO (step 5): stop the autopilot
	if (_accuseMode) {
		// A click outside the portraits cancels the accusation
		_accuseMode = false;
		refreshCursor();
		// TODO (step 3): restart the clock
		return;
	}

	setLocation(location);
	showLocationState();

	// First visit: the description of the compartment
	if (!(_cellFlags[_chapter][location] & kCellDescSeen) && _roomDesc) {
		setWaitCursor();
		freeScreens();
		playScene(kLocationDescScenes[location]);
		for (int c = 0; c < kChapters; ++c)
			_cellFlags[c][location] |= kCellDescSeen;
		showMain();
	}
}

void CondorGame::locationEnter(int cel) {
	refreshCursor();
	if (cel != _hoverCel)
		showAction(kShowCelHide, _hoverCel);
	_hoverCel = cel;
	showAction(kShowCelSave, cel);
}

void CondorGame::suspectEnter(uint16 maskBit) {
	// In accuse mode, a suspect who is present turns the cursor red
	if (_accuseMode && (kStoryTable[_chapter][_location]._suspects & maskBit))
		_vm->setCursor(kCursorA, kColorRed);
	hideHover();
	if (!_accuseMode)
		setGameCursor(kCursorN, kColorRed);
}

void CondorGame::prologueButton() {
	freeScreens();
	playScene(kScenePrologue);
	showMain();
}

void CondorGame::startButton() {
	freeScreens();
	showMain();
}

void CondorGame::quitToTitle() {
	freeScreens();
	showTitle();
}

void CondorGame::onGadgetClick(uint16 id) {
	if (id >= kGadgetLocation1 && id < kGadgetLocation1 + kLocations) {
		locationClick(id - kGadgetLocation1);
		return;
	}

	switch (id) {
	case kGadgetPrologue:
		prologueButton();
		break;

	case kGadgetStart:
		startButton();
		break;

	case kGadgetQuit:
		_running = false;
		break;

	case kGadgetMainQuit:
		quitToTitle();
		break;

	default:
		debugC(1, kDebugGeneral, "Gadget %d: not implemented yet", id);
		break;
	}
}

void CondorGame::onGadgetEnter(uint16 id) {
	if (id >= kGadgetLocation1 && id < kGadgetLocation1 + kLocations) {
		locationEnter(kCelHover1 + id - kGadgetLocation1);
		return;
	}
	if (id >= kGadgetSuspect1 && id < kGadgetSuspect1 + 11) {
		suspectEnter(0x8000 >> (id - kGadgetSuspect1));
		return;
	}

	switch (id) {
	case kGadgetSearch:
		hideHover();
		if (!_accuseMode)
			setGameCursor(kCursorS, kColorRed);
		break;

	case kGadgetTime:
		hideHover();
		if (!_accuseMode)
			setGameCursor(kCursorT, kColorRed);
		break;

	case kGadgetAccuse:
		hideHover();
		setGameCursor(kCursorA, kColorYellow);
		break;

	case kGadgetHelp:
		hideHover();
		if (!_accuseMode)
			setGameCursor(kCursorHelp, kColorRed);
		break;

	case kGadgetMainQuit:
		if (!_accuseMode)
			setGameCursor(kCursorQ, kColorRed);
		break;

	default:
		// No onEnter handler: game_refreshCursor
		refreshCursor();
		break;
	}
}

void CondorGame::onTimerExpired() {
	// TODO (step 3): story clock; (step 5): autopilot
}

} // End of namespace Tiger
