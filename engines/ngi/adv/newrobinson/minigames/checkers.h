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


#ifndef NGI_NEWROBINSON_MINIGAMES_CHECKERS_H
#define NGI_NEWROBINSON_MINIGAMES_CHECKERS_H

#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

/** The board has 6 x 6 cells, the move that is made at once has at most 12 points */
enum {
	kCheckersSize = 6,
	kCheckersPath = 12,
	kCheckersRing = 50,
	kCheckersSlots = 10
};

/** The checkers (game 2): 6 men a side, a capture is a must, kings fly, the player loses twice */
class Checkers : public MiniGame {
public:
	Checkers(Game &game, MiniGameMemory &memory, int param) : MiniGame(game, memory, param) {
	}

	/** The animation of a move: the piece is lifted, moves to the next point and is put down */
	enum Animation {
		kAnimationNone = 0,
		kAnimationLift = 1,
		kAnimationMove = 2,
		kAnimationDrop = 3
	};

	// Checkers_init (10003AC0)
	void init() override;
	// Checkers_idle (10003960)
	void idle() override;
	// Checkers_onKeyDown (10003FC0)
	void keyDown(int key) override;
	// Checkers_onLButtonDown (10003EB0)
	void leftButtonDown(const Common::Point &point) override;

	/** Checkers_click (100045D0): a click on a cell by the player or the computer; true if used */
	bool click(int x, int y);
	/** Checkers_canSelect (10004FF0): the piece in the cell can start a move */
	bool canSelect(int x, int y);
	/** Checkers_canStep (10004840): the piece that starts the path can step or fly to the cell */
	bool canStep(int x, int y) const;
	/** Checkers_canJump (10004A00): the next point of the path is a legal capture hop */
	bool canJump(int x, int y) const;
	/** Checkers_canCapture (100052A0): the piece in the cell can capture something */
	bool canCapture(int x, int y) const;

	int cell(int x, int y) const { return _board[kCheckersSize * y + x]; }

	/** The state that the self tests read: the board (0 empty, 1 and 2 men, 3 and 4 kings) */
	int _board[kCheckersSize * kCheckersSize] = {};
	/** The points of the move, x and y; the pieces that were taken follow from point 6 on */
	int _path[2 * kCheckersPath] = {};
	int _length = 0;
	int _step = 0;
	int _captures = 0;
	bool _mustCapture = false;
	/** The side of the player (1 goes up from the bottom, 2 down from the top) and the turn */
	int _side = 1;
	bool _turn = true;
	bool _enabled = true;
	int _animation = kAnimationNone;
	int _movie = 10;
	/** The movies that wait for their turn (a ring of 50) */
	int _ring[kCheckersRing] = {};
	int _ringWrite = 0;
	int _ringRead = 0;

private:
	NgbPtr _background;
	NgbPtr _pieces[5];
	NgbPtr _mark;
	NgbPtr _overlay;
	Common::SharedPtr<MovieSlot> _slots[kCheckersSlots];
	SoundPtr _soundEat;
	SoundPtr _soundLady;
	SoundPtr _soundMoveLady;
	SoundPtr _soundMove;
	Common::Array<byte> _savedPalette;
	int _counter = 14;
	int _thinkCounter = 32;
	int _drawX = 0;
	int _drawY = 0;
	uint64 _lastStep = 0;

	// Checkers_reset (10004270): the pieces in their places, side 1 or 2 for the player
	void reset(int side);
	// Checkers_drawBoard (10004380)
	void drawBoard();
	// the picture of the idle pass: the board, the movie of the character and the pieces
	void drawScene();
	// Checkers_canContinue (10004E60): the piece at the end of the path can jump again
	bool canContinue() const;
	// Checkers_hasMove (100051C0): the piece can step or jump somewhere
	bool hasMove(int x, int y);
	// Checkers_noteCaptured (10005690): the piece that the last hop takes
	void noteCaptured();
	// Checkers_animate (100058F0): the animation of a move and the end of a game
	void animate();
	// Checkers_think (100065B0): the computer chooses its clicks
	void think();
	// Checkers_result (10006760): 0 the game goes on, 1 or 2 the side that has won
	int result();
	// Checkers_movies (10006940): the movies of the characters
	void movies();
	// Checkers_fadeOut (10006020) and Checkers_fadeIn (10006180): the palette goes down and up
	void fadeOut();
	void fadeIn();
	void pushCommand(int command);
	bool nextCommand(int command);
	/** The last point of the path (the cells 34 and 35 of the board when it is empty) */
	int lastX() const;
	int lastY() const;
	bool alreadyTaken(int x, int y) const;
	static bool isSide(int piece, int side);
};

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
