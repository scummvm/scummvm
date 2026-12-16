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

#ifndef TIGER_CONDOR_H
#define TIGER_CONDOR_H

#include "tiger/game.h"
#include "tiger/resource.h"
#include "tiger/tiger.h"

namespace Tiger {

/** The Case of the Cautious Condor */
class CondorGame : public Game {
public:
	CondorGame(TigerEngine *vm);

	void run() override;
	void onGadgetClick(uint16 id) override;
	void onGadgetEnter(uint16 id) override;
	void onTimerExpired() override;

private:
	/** The cursors of UI/CURSORS.DAT, in file order */
	enum GameCursor {
		kCursorArrow = 0,
		kCursorA     = 1,	///< accuse
		kCursorR     = 2,	///< return (notebook)
		kCursorT     = 3,	///< time
		kCursorCheck = 4,	///< notebook entries
		kCursorN     = 5,	///< notebook (suspect portraits)
		kCursorS     = 6,	///< search
		kCursorHelp  = 7,	///< ?
		kCursorWait  = 8,	///< hand
		kCursorQ     = 9	///< quit
	};

	/** g_uiNames indices */
	enum Ui {
		kUiTitle     = 0,
		kUiMain      = 1,
		kUiNotebook1 = 20	///< 20..30: UI2_01..UI2_11
	};

	void setGameCursor(GameCursor cursor, const CursorColor &color);
	void setWaitCursor();
	void refreshCursor();
	void playScene(int index);
	void loadUi(int ui, int actionSet);
	void freeScreens();

	void showTitle();
	void showMain();
	void showAction(ShowOp op, uint16 arg);

	void showLocation(int location);
	void hideLocation(int location);
	void showSuspects(uint16 mask);
	void hideSuspects(uint16 mask);
	void setLocation(int location);
	void showLocationState();
	void hideHover();

	void prologueButton();
	void startButton();
	void quitToTitle();
	void locationClick(int location);
	void locationEnter(int cel);
	void suspectEnter(uint16 maskBit);

	void startClock();
	void moveMouseToLocation(int location);
	void playStoryEvent(int event);
	bool playEventScene(int location, int scene, int checkLocation, int checkScene);
	bool cancelAccuseMode();
	void searchButton();
	void timeButton();
	void accuseButton();
	void helpButton();

	void autopilotStep();
	void stopAutopilot();

	int clueBits(int suspect) const;
	void setGadgetEnabled(uint16 id, bool enabled);
	void playMusic(int trackIndex);
	void suspectClick(int suspect, uint16 maskBit);
	void accuse(int suspect, uint16 maskBit);
	void openNotebook(int suspect, uint16 maskBit);
	void notebookEntry(int entry);

	enum {
		kChapters  = 10,
		kLocations = 11
	};

	/** g_storyTable flags */
	enum {
		kCellPlayed   = 1,
		kCellDescSeen = 2,
		kCellSearched1 = 4,
		kCellSearched2 = 8
	};

	ScreenResource _mainScreen;		///< 3FC0h
	int _uiMode;
	bool _accuseMode;
	bool _roomDesc;					///< g_roomDesc, cleared by "no-room-desc" in the original
	int _chapter;
	int _location;
	int _prevLocation;
	int _hoverCel;					///< byte_24752: hover overlay shown with action 3
	byte _cellFlags[kChapters][kLocations];
	bool _clockPlaysScene;			///< g_clockPhase: the next 15 s plays the location scene
	int _clockSeconds;				///< g_clockSeconds
	int _musicTrack;				///< track of g_cdMusicRtf, replayed after the time scenes
	/** g_suspectClues[suspect][3]: bits 1/2/4 from the story; 7 = notebook entry unlocked */
	byte _clues[33];
	int _suspect;					///< g_suspect: suspect of the open notebook
	bool _autopilot;				///< g_autopilot
	bool _autopilotPending;			///< g_autopilotPending: the next step plays the chosen scene
	int _autopilotStep;				///< g_autopilotStep: 0..9, one per chapter
	int _autopilotSceneStep;		///< step and choice of the scene to play next
	int _autopilotSceneChoice;
	/** g_accuseScenes[suspect][9]: indexed by clueBits(); entry 8 replaces a used one */
	int16 _accuseScenes[11][9];
};

} // End of namespace Tiger

#endif // TIGER_CONDOR_H
