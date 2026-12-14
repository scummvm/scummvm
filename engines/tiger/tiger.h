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


#ifndef TIGER_TIGER_H
#define TIGER_TIGER_H

#include "common/platform.h"
#include "common/random.h"

#include "engines/engine.h"

#include "tiger/detection.h"
#include "tiger/resource.h"

struct ADGameDescription;

namespace Tiger {

class GfxManager;
class ScenePlayer;

/** show_screen actions (TIGER_SHOW_OP); arg is a 1-based index into the screen's list */
enum ShowOp {
	kShowClut     = 1,
	kShowCel      = 2,
	kShowCelSave  = 3,
	kShowCelHide  = 4,
	kShowGadgets  = 5,
	kShowCursor   = 6
};

struct ShowAction {
	uint16 _op;
	uint16 _arg;
};

/** g_screenMode */
enum ScreenMode {
	kModeTitle  = 0,	///< UI0
	kModeMap    = 1,	///< UI1
	kModeSolve1 = 2,	///< UI2
	kModeSolve2 = 3		///< UI3
};

/**
 * Scene numbers, as in the original table: 0..223 are (hour - 1) * 16 + room
 * (empty cells point to placeholder names), then the special scenes.
 */
enum SceneIndex {
	kSceneGridCount = 224,
	kScene15F       = 224,	///< SOLVE intro
	kScene15F2      = 225,	///< wrong answer, step 1
	kScene15F3      = 226,	///< right answer, step 1
	kScene15F4      = 227,	///< wrong answer, step 2
	kScene15F5      = 228,	///< right answer, step 2
	kScene15F6      = 229,	///< game lost
	kScene15E       = 230,	///< game won
	kSceneP1        = 231,	///< P1..P14
	kScenePrologue  = 245,
	kSceneIntro     = 246,
	kSceneLogo      = 247,
	kSceneRS1       = 248,	///< RS1..RS8
	kSceneP15       = 256,
	kSceneCount     = 257
};

/** The three cursors of UI/CURSORS.DAT, in file order */
enum GameCursor {
	kCursorDefault = 0,		///< g_defaultCursor (skull)
	kCursorBig     = 1,		///< g_bigCursor
	kCursorWait    = 2,		///< g_waitCursor (hand)
	kCursorNone    = -1
};

class TigerEngine : public Engine {
public:
	TigerEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~TigerEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	const char *getGameId() const;
	Common::Platform getPlatform() const;

	Common::RandomSource _rnd;

	GfxManager *_gfx;
	ScenePlayer *_scene;

	/** show_screen: runs a list of actions on a loaded screen. Returns false on an invalid action. */
	bool showScreen(const ScreenResource &screen, const ShowAction *actions, uint count);
	/** The usual full-screen request: (1,1) palette, (2,1) picture, (5,1) gadgets */
	bool showFullScreen(const ScreenResource &screen);
	/** game_refreshCursor / game_setBigCursor / game_setWaitCursor */
	void setGameCursor(GameCursor cursor);
	/** api_setCursor */
	void setCursor(const Cursor &cursor);

	/** Processes pending events. Returns false when the engine should quit. */
	bool pollEvents();
	/** Escape or a double click skips the current scene (g_rtfAbort) */
	bool isSkipRequested() const { return _skipRequested; }
	void clearSkipRequest() { _skipRequested = false; }

	/** game_init: UI/LOGO.DAT with CD track 2, two pictures for 9 seconds each */
	void playLogo();
	void playScene(int index);
	/** Waits ms milliseconds, processing events. Returns false on quit or skip. */
	bool waitMillis(uint32 ms);

	/** Plays a whole CD-DA track (g_cdMusicRtf with start = end = track) */
	void playCdTrack(int track);

	// Game layer (seg000/seg001)
	void showTitle();
	void showMap();
	void mainLoop();
	void onGadgetClick(uint16 id);
	void onGadgetEnter(uint16 id);
	void refreshCursor();
	void roomClick(int room);
	void showRoom(int room);
	void afterSceneContinue();
	void professorButton();
	void solveButton();
	void showSolve1();
	void showSolve2();
	void solveRoomClick(int room);
	void solveRoomEnter(int labelSlot);
	void leaveLabel();
	void solve1Correct();
	void endWrongStep1();
	void endWrongStep2();
	void endWin();
	void onTimerExpired();
	void startTimer(uint32 ms);
	void stopTimer();
	bool hasScene(int hour, int room) const;
	void playGameButton();
	void quitButton();
	void playPrologueButton();
	void ghostPlayStep();
	void roomEnter(int labelSlot);
	void buttonEnter(int labelSlot);
	void showAction(ShowOp op, uint16 arg);

private:
	const ADGameDescription *_gameDescription;

	ScreenResource _curScreen;
	ScreenResource _cursorScreen;
	int _gameCursor;
	bool _skipRequested;
	uint32 _lastClickTime;
	const GadgetList *_activeGadgets;
	uint16 _lastGadget;

	int _screenMode;
	int _highlightSlot;
	int _hour;
	int _rsIndex;
	bool _gameRunning;
	bool _endLost;
	bool _endWon;
	bool _labelSaveNext;
	int _savedLabelSlot;
	uint32 _timerEnd;			///< 0 when the timer is off
	bool _ghostPlaying;
	bool _ghostFinished;
	int _ghostStep;
	int _ghostPart;
};

} // End of namespace Tiger

#endif // TIGER_TIGER_H
