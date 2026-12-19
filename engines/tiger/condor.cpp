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

/** g_emptyLocationScenes: nobody, or nothing new, in the compartment (S13_x) */
const byte kEmptyLocationScenes[11] = { 153, 158, 159, 163, 161, 162, 160, 154, 155, 156, 157 };

/** g_searchScenes1/2/3 (S11_x_y). The tables overlap in the original: 1 has 8 entries. */
const byte kSearchScenes[32] = {
	112, 115, 118, 121, 124, 127, 130, 135,			// S11_x_1
	113, 116, 119, 122, 125, 128, 131, 136, 133, 138, 140, 0,	// S11_x_2
	114, 117, 120, 123, 126, 129, 132, 137, 134, 139, 141, 0	// S11_x_3
};
const int kSearch1 = 0, kSearch2 = 8, kSearch3 = 20;

/**
 * g_accuseScenesInit: accusation scene for each suspect and each combination
 * of unlocked notebook entries (clueBits); 0xFF = nothing happens.
 * Entry 8 replaces an entry once it has been played.
 */
const int16 kAccuseScenesInit[11][9] = {
	{  99,  97, 255, 255,  98,  96, 255, 255, 100 },
	{ 110, 255, 255, 255, 255, 255, 255, 255, 111 },
	{  75,  70,  71,  72, 255,  74,  73,  69,  76 },
	{  89, 255,  87, 255,  88, 255,  86, 255,  90 },
	{  84, 255, 255, 255, 255, 255, 255, 255,  85 },
	{  82,  80, 255, 255,  81,  79, 255, 255,  83 },
	{  77, 255, 255, 255, 255, 255, 255, 255,  78 },
	{ 104, 102, 103, 101, 255, 255, 255, 255, 105 },
	{ 108, 255, 255, 255, 255, 255, 223, 255, 109 },
	{  94,  92,  93,  91, 255, 255, 255, 255,  95 },
	{  67, 255, 255,  65,  66, 255, 255,  64,  68 }
};

enum {
	kAccuseNothing = 0xFF,
	kAccuseSpecial = 0xDF,
	kAccuseEnd1    = 64,	///< S10_1_1
	kAccuseEnd2    = 69		///< S10_1_6
};

/** g_notebookScenes1..4 (sound only); 255 = none */
const byte kNotebookScenes[4][11] = {
	{ 207, 210, 201, 205, 204, 203, 202, 208, 209, 206, 200 },
	{ 194, 255, 185, 255, 255, 188, 255, 196, 255, 192, 182 },
	{ 255, 255, 186, 190, 255, 255, 255, 197, 198, 193, 183 },
	{ 195, 255, 187, 191, 255, 189, 255, 255, 199, 255, 184 }
};

/**
 * g_autopilotSteps: for each chapter, the scenes the autopilot picks from at
 * random ({chapter, scene, location})
 */
struct AutopilotChoice {
	byte _chapter;
	byte _scene;
	byte _location;
};

struct AutopilotStep {
	int _count;
	AutopilotChoice _choices[9];
};

const AutopilotStep kAutopilotSteps[10] = {
	{ 7, { { 0,   0,  0 }, { 0,   9,  1 }, { 0,  16,  2 }, { 0,  24,  3 }, { 0,  32,  4 }, { 0,  38,  5 }, { 0,  46,  6 } } },
	{ 4, { { 1,   1,  0 }, { 1,  10,  1 }, { 1,  25,  3 }, { 1,  39,  5 } } },
	{ 4, { { 2,   2,  0 }, { 2,  17,  2 }, { 2,  26,  3 }, { 2,  33,  4 } } },
	{ 5, { { 3,   3,  0 }, { 3,  11,  1 }, { 3,  27,  3 }, { 3,  40,  5 }, { 3,  47,  6 } } },
	{ 4, { { 4,  18,  2 }, { 4,  34,  4 }, { 4,  41,  5 }, { 4,  49,  7 } } },
	{ 5, { { 5,   4,  0 }, { 5,  12,  1 }, { 5,  19,  2 }, { 5,  28,  3 }, { 5,  42,  5 } } },
	{ 4, { { 6,   5,  0 }, { 6,  20,  2 }, { 6,  29,  3 }, { 6,  35,  4 } } },
	{ 7, { { 7,   6,  0 }, { 7,  13,  1 }, { 7,  21,  2 }, { 7,  30,  3 }, { 7,  36,  4 }, { 7,  43,  5 }, { 7,  48,  6 } } },
	{ 7, { { 8,   7,  0 }, { 8,  14,  1 }, { 8,  22,  2 }, { 8,  31,  3 }, { 8,  37,  4 }, { 8,  44,  5 }, { 8,  50,  7 } } },
	{ 4, { { 9,   8,  0 }, { 9,  15,  1 }, { 9,  23,  2 }, { 9,  45,  5 } } }
};

/** g_timeScenes: S20_3 ... S20_30 */
const byte kTimeScenes[10] = { 220, 219, 218, 217, 216, 215, 214, 213, 212, 211 };

/** game_moveMouseToLocation: mouse positions (0..10000) of the compartments */
const int16 kLocationMouse[11][2] = {
	{ 6614, 3806 }, { 3476, 4362 }, { 6549, 5288 }, { 4921, 5411 }, { 5000, 6131 }, { 3632, 6008 },
	{ 6575, 5946 }, { 5625, 3559 }, { 5703, 5000 }, { 4453, 3786 }, { 4544, 4567 }
};

enum {
	kSceneHelp      = 164,	///< S14
	kSceneChapter7  = 165,	///< S15_1, after the chapter 7 scene
	kSceneTimeUp    = 166,	///< S15_2
	kSceneDead      = 181	///< S17_3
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
	kGadgetNotebookReturn = 31,
	kGadgetNotebookEntry1 = 32,	///< 32..35: background and the three clue entries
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
		_chapter(0), _location(kStartLocation), _prevLocation(kStartLocation), _hoverCel(0),
		_clockPlaysScene(true), _clockSeconds(0), _musicTrack(0), _suspect(0),
		_autopilot(false), _autopilotPending(false), _autopilotStep(0), _autopilotSceneStep(0), _autopilotSceneChoice(0) {
	memset(_cellFlags, 0, sizeof(_cellFlags));
	memset(_clues, 0, sizeof(_clues));
	memcpy(_accuseScenes, kAccuseScenesInit, sizeof(_accuseScenes));
}

void CondorGame::run() {
	refreshCursor();

	// app_main: the intro scenes, then the title screen.
	// api_init hides the pointer; the first api_cursorReset (game_loadUi) shows it again.
	// game_playSceneList centres it.
	// TODO: the original skips the intro with the "skip" argument
	CursorMan.showMouse(false);
	_vm->centerMouse();
	playScene(kSceneIntro1);
	if (!_vm->shouldQuit())
		playScene(kSceneIntro2);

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
	// delete_screen also drops the screen's cels from the display list
	_vm->_gfx->clearSavedAreas();
	_mainScreen.clear();
}

void CondorGame::loadUi(int ui, int actionSet) {
	CursorMan.showMouse(true);	// api_cursorReset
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
	_clockPlaysScene = true;
	_chapter = 0;
	_clockSeconds = 0;
	memset(_clues, 0, sizeof(_clues));
	memcpy(_accuseScenes, kAccuseScenesInit, sizeof(_accuseScenes));
	// The original only resets the first 100 cells (chapter 9 keeps its flags for
	// locations 1-10 from a previous game)
	byte *flags = &_cellFlags[0][0];
	memset(flags, 0, 100);
	_musicTrack = kMusicTracks[0];
	_vm->playCdTrack(_musicTrack);
}

void CondorGame::showMain() {
	loadUi(kUiMain, 0);

	showLocation(_location);
	if (!(_cellFlags[_chapter][_location] & kCellPlayed))
		showSuspects(kStoryTable[_chapter][_location]._suspects);

	playMusic(_vm->_rnd.getRandomNumber(8));
	if (!_autopilot)
		startClock();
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
	if (cancelAccuseMode())
		return;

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

bool CondorGame::cancelAccuseMode() {
	// Every button first leaves accuse mode, and does nothing else
	if (!_accuseMode)
		return false;
	_accuseMode = false;
	refreshCursor();
	startClock();
	return true;
}

void CondorGame::startClock() {
	_vm->startTimer(1000);
}

void CondorGame::moveMouseToLocation(int location) {
	// mouse_setPos: 0..10000 on both axes
	g_system->warpMouse(kLocationMouse[location][0] * 320 / 10000, kLocationMouse[location][1] * 240 / 10000);
}

void CondorGame::onTimerExpired() {
	if (_autopilot) {
		autopilotStep();
		return;
	}

	// The clock only runs on the main screen (the notebook stops it)
	if (_uiMode != kUiMain)
		return;

	if (_clockSeconds < 15) {
		++_clockSeconds;
		startClock();
		return;
	}
	_clockSeconds = 0;

	if (_clockPlaysScene) {
		// What happens now where the player is
		locationEnter(kCelHover1 + _location);
		moveMouseToLocation(_location);
		setWaitCursor();
		_clockPlaysScene = false;
		freeScreens();

		const StoryCell &cell = kStoryTable[_chapter][_location];
		if (cell._scene == 255)
			playScene(kEmptyLocationScenes[_location]);
		else if (cell._event >= 0)
			playStoryEvent(cell._event);
		else if (_cellFlags[_chapter][_location] & kCellPlayed)
			playScene(kEmptyLocationScenes[_location]);
		else
			playScene(cell._scene);

		if (_chapter == 7)
			playScene(kSceneChapter7);
		showMain();
		return;
	}

	// Next chapter
	_clockPlaysScene = true;
	if (_chapter == 9) {
		// Time is up
		setWaitCursor();
		freeScreens();
		playScene(kSceneTimeUp);
		showTitle();
		// The original goes on with the end of the chapter below, after the reset:
		// the next game starts in chapter 1
	} else {
		hideSuspects(kStoryTable[_chapter][_location]._suspects);
		if (!(_cellFlags[_chapter + 1][_location] & kCellPlayed))
			showSuspects(kStoryTable[_chapter + 1][_location]._suspects);
		startClock();
	}
	_cellFlags[_chapter][_location] |= kCellPlayed;
	++_chapter;
}

bool CondorGame::playEventScene(int location, int scene, int checkLocation, int checkScene) {
	// Common part of the story events: the scene plays once. When the next chapter
	// has the same scene there, it is marked as played too.
	if (_cellFlags[_chapter][location] & kCellPlayed) {
		playScene(kEmptyLocationScenes[location]);
		return false;
	}
	if (_chapter + 1 < kChapters && kStoryTable[_chapter + 1][checkLocation]._scene == checkScene)
		_cellFlags[_chapter + 1][checkLocation] |= kCellPlayed;
	playScene(scene);
	return true;
}

void CondorGame::playStoryEvent(int event) {
	// cb_storyEvent_*: _clues[suspect * 3 + k]
	switch (event) {
	case 0:		// chapters 0-1, location 2
		_clues[10] |= 7;
		_clues[11] |= 7;
		playEventScene(2, 16, 2, 16);
		break;
	case 1:		// chapters 0-1, location 4
		playEventScene(4, 32, 4, 32);
		break;
	case 2:		// chapters 0-1, location 6
		_clues[6] |= 1;
		_clues[15] |= 6;
		_clues[17] |= 6;
		_clues[27] |= 6;
		_clues[0] |= 6;
		_clues[21] |= 6;
		_clues[25] |= 6;
		_clues[26] |= 6;
		playEventScene(6, 46, 6, 46);
		break;
	case 3:		// chapters 1-2, location 1
		playEventScene(1, 10, 1, 10);
		break;
	case 4:		// chapters 1-2, location 5
		playEventScene(5, 39, 5, 39);
		break;
	case 5:		// chapters 2-3, location 2
		_clues[6] |= 2;
		playEventScene(2, 17, 2, 17);
		break;
	case 6:		// chapter 2, location 3
		_clues[21] |= 1;
		if (playEventScene(3, 26, 3, 26) && _clues[21] == 7)
			playScene(59);
		break;
	case 7:		// chapters 2-3, location 4
		playEventScene(4, 33, 4, 33);
		break;
	case 8:		// chapters 3-4, location 0
		_clues[25] |= 1;
		_clues[26] |= 1;
		if (playEventScene(0, 3, 0, 3) && _clues[25] == 7)
			playScene(58);
		break;
	case 9:		// chapters 3-4, location 1
		_clues[17] |= 7;
		_clues[11] = 7;
		playEventScene(1, 11, 1, 11);
		break;
	case 10:	// chapters 3-4, location 3 (the original checks location 4 of the next chapter)
		playEventScene(3, 27, 4, 27);
		break;
	case 11:	// chapter 3, location 5
		_clues[22] |= 1;
		if (playEventScene(5, 40, 5, 40) && _clues[22] == 7)
			playScene(60);
		break;
	case 12:	// chapters 3-4, location 6
		playEventScene(6, 47, 6, 47);
		break;
	case 13:	// chapters 4-5, location 4
		_clues[7] |= 4;
		playEventScene(4, 34, 4, 34);
		break;
	case 14:	// chapters 4-5, location 7
		_clues[28] |= 7;
		playEventScene(7, 49, 7, 49);
		break;
	case 15:	// chapters 5-6, location 1
		_clues[6] |= 4;
		_clues[0] |= 1;
		if (playEventScene(1, 12, 1, 12)) {
			if (_clues[0] == 7)
				playScene(62);
			if (_clues[6] == 7) {
				_clues[30] |= 6;
				playScene(54);
			}
		}
		break;
	case 16:	// chapters 5-6, location 5
		playEventScene(5, 42, 5, 42);
		break;
	case 17:	// chapter 6, location 0
		_clues[31] |= 1;
		_clues[30] |= 1;
		if (_clues[32] == 7)
			_clues[8] = 7;
		if (playEventScene(0, 5, 0, 5) && _clues[6] == 7 && _clues[30] == 7)
			playScene(51);
		break;
	case 18:	// chapter 6, location 3
		_clues[27] |= 1;
		if (playEventScene(3, 29, 3, 29) && _clues[27] == 7)
			playScene(63);
		break;
	case 19:	// chapter 7, location 2
		_clues[15] |= 1;
		if (playEventScene(2, 21, 2, 21) && _clues[15] == 7)
			playScene(61);
		break;
	case 20:	// chapter 7, location 5 (the original checks scene 37 in the next chapter)
		_clues[7] |= 2;
		if (playEventScene(5, 43, 5, 37) && _clues[7] == 6)
			playScene(55);
		break;
	case 21:	// chapters 7-8, location 6
		playEventScene(6, 48, 6, 48);
		break;
	case 22:	// chapters 8-9, location 3
		_clues[2] |= 7;
		playEventScene(3, 31, 3, 31);
		break;
	case 23:	// chapters 8-9, location 4
		_clues[7] |= 1;
		if (playEventScene(4, 37, 4, 37)) {
			if (_clues[7] == 5) {
				playScene(56);
			} else if (_clues[7] == 7) {
				_clues[31] |= 6;
				playScene(57);
				playScene(53);
				playScene(52);
			}
		}
		break;
	case 24:	// chapters 8-9, location 7
		playEventScene(7, 50, 7, 50);
		break;
	default:
		break;
	}
}

void CondorGame::searchButton() {
	if (cancelAccuseMode())
		return;

	setWaitCursor();
	freeScreens();

	const int loc = _location;
	if (kStoryTable[_chapter][loc]._suspects) {
		// Somebody is there
		if (_cellFlags[_chapter][loc] & (kCellSearched1 | kCellSearched2)) {
			playScene(kSearchScenes[kSearch3 + loc]);
		} else {
			playScene(kSearchScenes[kSearch1 + loc]);
			for (int c = 0; c < kChapters; ++c)
				_cellFlags[c][loc] |= kCellSearched1;
		}
	} else if (_cellFlags[_chapter][loc] & kCellSearched2) {
		playScene(kSearchScenes[kSearch3 + loc]);
	} else {
		playScene(kSearchScenes[kSearch2 + loc]);
		if (loc == 7) {
			playScene(kSceneDead);
			showTitle();
			return;
		}
		if (loc == 6) {
			_clues[22] |= 6;
			if (_clues[22] == 7)
				playScene(60);
		}
		if (loc == 10) {
			_clues[22] |= 2;
			if (_clues[22] == 7)
				playScene(60);
		}
		for (int c = 0; c < kChapters; ++c)
			_cellFlags[c][loc] |= kCellSearched2;
	}
	showMain();
}

void CondorGame::timeButton() {
	if (cancelAccuseMode())
		return;

	// The time scenes are sound only: the map stays, then the music starts again
	playScene(kTimeScenes[_chapter]);
	refreshCursor();
	startClock();
	_vm->playCdTrack(_musicTrack);
}

void CondorGame::accuseButton() {
	if (cancelAccuseMode())
		return;

	// The clock stops while accusing
	_accuseMode = true;
	_vm->setCursor(kCursorA, kColorRed);
	_vm->stopTimer();
	_vm->playCdTrack(_musicTrack);
}

void CondorGame::helpButton() {
	if (cancelAccuseMode())
		return;

	setWaitCursor();
	freeScreens();
	playScene(kSceneHelp);
	showMain();
}

void CondorGame::stopAutopilot() {
	_autopilot = false;
}

void CondorGame::autopilotStep() {
	_autopilot = true;

	if (_autopilotPending) {
		// Play the scene chosen 15 seconds ago
		setWaitCursor();
		freeScreens();
		playScene(kAutopilotSteps[_autopilotSceneStep]._choices[_autopilotSceneChoice]._scene);
		_autopilotPending = false;
		showMain();
	} else {
		// Pick one of this chapter's scenes and go there
		const AutopilotStep &step = kAutopilotSteps[_autopilotStep];
		const int choice = _vm->_rnd.getRandomNumber(step._count - 1);
		if (_uiMode == kUiMain)
			setLocation(_location);
		_location = step._choices[choice]._location;
		_chapter = step._choices[choice]._chapter;
		if (_uiMode != kUiMain) {
			setWaitCursor();
			freeScreens();
			showMain();
		} else {
			showLocationState();
		}

		_autopilotSceneStep = _autopilotStep;
		_autopilotSceneChoice = choice;
		if (++_autopilotStep > 9) {
			_autopilotStep = 0;
			_chapter = 0;
		}
		_autopilotPending = true;
	}

	moveMouseToLocation(_location);
	_vm->startTimer(15 * 1000);
}

int CondorGame::clueBits(int suspect) const {
	int bits = 0;
	for (int k = 0; k < 3; ++k) {
		if (_clues[suspect * 3 + k] == 7)
			bits |= 1 << k;
	}
	return bits;
}

void CondorGame::setGadgetEnabled(uint16 id, bool enabled) {
	// gadget_setFlags
	for (uint i = 0; i < _mainScreen._gadgetLists.size(); ++i) {
		Common::Array<Gadget> &gadgets = _mainScreen._gadgetLists[i]->_gadgets;
		for (uint j = 0; j < gadgets.size(); ++j) {
			if (gadgets[j]._id == id) {
				if (enabled)
					gadgets[j]._flags |= 1;
				else
					gadgets[j]._flags &= ~1;
			}
		}
	}
}

void CondorGame::playMusic(int trackIndex) {
	_musicTrack = kMusicTracks[trackIndex];
	_vm->playCdTrack(_musicTrack);
}

void CondorGame::suspectClick(int suspect, uint16 maskBit) {
	_suspect = suspect;
	if (_accuseMode)
		accuse(suspect, maskBit);
	else
		openNotebook(suspect, maskBit);
}

void CondorGame::accuse(int suspect, uint16 maskBit) {
	_accuseMode = false;
	startClock();
	refreshCursor();

	// Only a suspect who is present can be accused
	const uint16 present = kStoryTable[_chapter][_location]._suspects;
	if (!(present & maskBit))
		return;
	const int bits = clueBits(suspect);
	const int scene = _accuseScenes[suspect][bits];
	if (scene == kAccuseNothing)
		return;

	setWaitCursor();
	freeScreens();
	if (scene == kAccuseSpecial) {
		playScene(present > 0x80 ? 106 : 107);	// S10_10_1 / S10_10_2
		_clues[32] = 7;
		_clues[2] = 7;
		_clues[17] = 7;
	} else {
		playScene(scene);
	}

	if (scene == kAccuseEnd1 || scene == kAccuseEnd2) {
		// The culprit: the ending
		playScene(kSceneDead);
		showTitle();
		return;
	}

	// The same accusation now gives the suspect's last scene
	_accuseScenes[suspect][bits] = _accuseScenes[suspect][8];
	showMain();
}

void CondorGame::openNotebook(int suspect, uint16 maskBit) {
	freeScreens();
	loadUi(kUiNotebook1 + suspect, 0);

	setGadgetEnabled(kGadgetNotebookEntry1 + 1, false);
	setGadgetEnabled(kGadgetNotebookEntry1 + 2, false);
	setGadgetEnabled(kGadgetNotebookEntry1 + 3, false);

	// The portrait, then each unlocked entry
	showAction(kShowCel, 2);
	const int bits = clueBits(suspect);
	for (int k = 0; k < 3; ++k) {
		if (bits & (1 << k)) {
			showAction(kShowCel, 3 + k);
			setGadgetEnabled(kGadgetNotebookEntry1 + 1 + k, true);
		}
	}

	// Two suspects have their own music
	if (maskBit == 0x800)
		playMusic(7);
	else if (maskBit == 0x400)
		playMusic(2);
	else
		playMusic(_vm->_rnd.getRandomNumber(8));
}

void CondorGame::notebookEntry(int entry) {
	// Sound only: the page stays, then the music starts again
	const int scene = kNotebookScenes[entry][_suspect];
	if (scene != 255)
		playScene(scene);
	CursorMan.showMouse(true);	// api_cursorReset
	_vm->playCdTrack(_musicTrack);
}

void CondorGame::onGadgetClick(uint16 id) {
	// The main screen handlers stop the autopilot; AUTOPILOT itself starts it
	if (id != kGadgetAutopilot)
		stopAutopilot();

	if (id >= kGadgetLocation1 && id < kGadgetLocation1 + kLocations) {
		locationClick(id - kGadgetLocation1);
		return;
	}
	if (id >= kGadgetSuspect1 && id < kGadgetSuspect1 + 11) {
		suspectClick(id - kGadgetSuspect1, 0x8000 >> (id - kGadgetSuspect1));
		return;
	}
	if (id >= kGadgetNotebookEntry1 && id < kGadgetNotebookEntry1 + 4) {
		notebookEntry(id - kGadgetNotebookEntry1);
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

	case kGadgetAutopilot:
		autopilotStep();
		break;

	case kGadgetMainQuit:
			if (!cancelAccuseMode())
			quitToTitle();
		break;

	case kGadgetSearch:
		searchButton();
		break;

	case kGadgetTime:
		timeButton();
		break;

	case kGadgetAccuse:
		accuseButton();
		break;

	case kGadgetHelp:
		helpButton();
		break;

	case kGadgetNotebookReturn:
		freeScreens();
		showMain();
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

	case kGadgetNotebookReturn:
		setGameCursor(kCursorR, kColorRed);
		break;

	case kGadgetNotebookEntry1:
	case kGadgetNotebookEntry1 + 1:
	case kGadgetNotebookEntry1 + 2:
	case kGadgetNotebookEntry1 + 3:
		setGameCursor(kCursorCheck, kColorRed);
		break;

	default:
		// No onEnter handler: game_refreshCursor
		refreshCursor();
		break;
	}
}


} // End of namespace Tiger
