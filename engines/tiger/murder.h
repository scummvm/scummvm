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

#ifndef TIGER_MURDER_H
#define TIGER_MURDER_H

#include "tiger/game.h"
#include "tiger/resource.h"
#include "tiger/tiger.h"

namespace Tiger {

/** Murder Makes Strange Deadfellows */
class MurderGame : public Game {
public:
	MurderGame(TigerEngine *vm);

	void run() override;
	void onGadgetClick(uint16 id) override;
	void onGadgetEnter(uint16 id) override;
	void onTimerExpired() override;

private:
	enum ScreenMode {
		kModeTitle  = 0,	///< UI0
		kModeMap    = 1,	///< UI1
		kModeSolve1 = 2,	///< UI2
		kModeSolve2 = 3		///< UI3
	};

	enum GameCursor {
		kCursorDefault = 0,		///< g_defaultCursor (skull)
		kCursorBig     = 1,		///< g_bigCursor
		kCursorWait    = 2,		///< g_waitCursor (hand)
		kCursorNone    = -1
	};

	void setGameCursor(GameCursor cursor);
	/** game_init: UI/LOGO.DAT with CD track 2, two pictures for 9 seconds each */
	void playLogo();
	void playScene(int index);
	void showAction(ShowOp op, uint16 arg);

	void showTitle();
	void showMap();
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
	bool hasScene(int hour, int room) const;
	void playGameButton();
	void quitButton();
	void playPrologueButton();
	void ghostPlayStep();
	void roomEnter(int labelSlot);
	void buttonEnter(int labelSlot);

	ScreenResource _curScreen;
	int _screenMode;
	int _highlightSlot;
	int _hour;
	int _rsIndex;
	bool _endLost;
	bool _endWon;
	bool _labelSaveNext;
	int _savedLabelSlot;
	bool _ghostPlaying;
	bool _ghostFinished;
	int _ghostStep;
	int _ghostPart;
};

} // End of namespace Tiger

#endif // TIGER_MURDER_H
