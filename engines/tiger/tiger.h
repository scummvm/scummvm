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

class Game;
class GfxManager;
class ScenePlayer;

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

/** Cursor colours (VGA colour 31 in Condor, set together with the cursor) */
struct CursorColor {
	byte _r, _g, _b;

	bool operator==(const CursorColor &c) const { return _r == c._r && _g == c._g && _b == c._b; }
};

class TigerEngine : public Engine {
public:
	TigerEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~TigerEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	const char *getGameId() const;
	Common::Platform getPlatform() const;
	bool isCondor() const;

	Common::RandomSource _rnd;

	GfxManager *_gfx;
	ScenePlayer *_scene;
	Game *_game;

	/** The gadget list activated by show_screen action 5 */
	const GadgetList *_activeGadgets;
	/** Gadget under the pointer, for the "enter" events */
	uint16 _lastGadget;

	/** show_screen: runs a list of actions on a loaded screen. Returns false on an invalid action. */
	bool showScreen(const ScreenResource &screen, const ShowAction *actions, uint count);
	/** The usual full-screen request: (1,1) palette, (2,1) picture, (5,1) gadgets */
	bool showFullScreen(const ScreenResource &screen);

	/** api_setCursor with cursor #index of UI/CURSORS.DAT; only when the cursor or its colour changes */
	void setCursor(int index, const CursorColor &color);
	/** api_setCursor */
	void setCursor(const Cursor &cursor, const CursorColor &color);

	/** api_mouseSetPos(5000, 5000): positions are 0..10000 on both axes */
	void centerMouse();

	/** Processes pending events. Returns false when the engine should quit. */
	bool pollEvents();
	/** Escape or a double click skips the current scene (g_rtfAbort) */
	bool isSkipRequested() const { return _skipRequested; }
	void clearSkipRequest() { _skipRequested = false; }
	/** Waits ms milliseconds, processing events. Returns false on quit or skip. */
	bool waitMillis(uint32 ms);

	/** Plays an RTF scene file over the current screen */
	void playRtf(const Common::Path &filename);

	/** Plays a whole CD-DA track (g_cdMusicRtf with start = end = track) */
	void playCdTrack(int track);
	void stopCd();

	/** The game timer (api_timerSet): event 8 after ms milliseconds */
	void startTimer(uint32 ms);
	void stopTimer();

	/** game_mainLoop + game_dispatchEvent, until the game stops running */
	void mainLoop();

private:
	const ADGameDescription *_gameDescription;

	ScreenResource _cursorScreen;
	int _cursorIndex;
	CursorColor _cursorColor;
	bool _skipRequested;
	uint32 _lastClickTime;
	uint32 _timerEnd;			///< 0 when the timer is off
};

} // End of namespace Tiger

#endif // TIGER_TIGER_H
