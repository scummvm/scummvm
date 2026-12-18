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

#ifndef NGI_NEWROBINSON_MINIGAMES_HOUSE_H
#define NGI_NEWROBINSON_MINIGAMES_HOUSE_H

#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

/** The parts of the house */
enum {
	kHousePieces = 17
};

/** A part of the house (80 bytes at 1002F5E8): the centre, order, turn and a picture per turn */
struct HousePiece {
	int _x = 0;
	int _y = 0;
	int _z = 0;
	int _rotation = 0;
	NgbPtr _ngb[4];
	int _width[4] = {};
	int _height[4] = {};
	/** Where the part was drawn last */
	int _lastX = -1;
	int _lastY = -1;
	bool _placed = false;
};

/** The house (game 1): the parts lie on the right and are built on the left, from the floor up */
class House : public MiniGame {
public:
	House(Game &game, MiniGameMemory &memory, int param) : MiniGame(game, memory, param) {
	}

	/** What the hand holds */
	enum Mode {
		kModeFree = 0,
		kModeHeld = 1,
		kModeFalling = 2,
		kModeBuilt = 3
	};

	// House_init (10009DC0)
	void init() override;
	// House_idle (100099C0)
	void idle() override;
	// House_onKeyDown (1000A6F0)
	void keyDown(int key) override;
	// House_onLButtonDown (1000A1A0)
	void leftButtonDown(const Common::Point &point) override;
	// House_onRButtonDown (1000A580)
	void rightButtonDown(const Common::Point &point) override;
	// House_onMouseMove (1000A650)
	void mouseMove(const Common::Point &point) override;

	/** The topmost part with a picture at the point, -1 when there is none */
	int pieceAt(const Common::Point &point) const;
	/** The place of the part in the house: the centre of the part when it is turned up (10029F10) */
	Common::Point target(int piece) const;
	/** The parts that must be in the house before this one can go in (House_canPlace, 1000A890) */
	bool canPlace(int piece) const;

	/** The state that the self tests read */
	HousePiece _pieces[kHousePieces];
	int _mode = kModeFree;
	int _held = 0;

private:
	NgbPtr _background;
	Common::Rect _exit;
	Common::Point _last;
	int _fallTarget = 0;
	uint64 _lastFall = 0;
	uint64 _fallPeriod = 0;
	bool _jingleStarted = false;
	SoundPtr _soundFloor;
	SoundPtr _soundGood;
	SoundPtr _soundTake;
	SoundPtr _soundTurn;
	SoundPtr _soundBack;
	SoundPtr _jingle;

	// House_shuffle (1000A720)
	void shuffle();
	// House_Piece_moveTo (1000AB00)
	void moveTo(HousePiece &piece, int x, int y);
};

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
