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

#ifndef NGI_NEWROBINSON_MINIGAMES_MAP_H
#define NGI_NEWROBINSON_MINIGAMES_MAP_H

#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

/** The pieces of the torn map */
enum {
	kMapPieces = 12
};

/** A piece of the map (72 bytes at 1002FCB8): the centre, order, turn and a picture per turn */
struct MapPiece {
	int _x = 0;
	int _y = 0;
	int _z = 0;
	int _rotation = 0;
	NgbPtr _ngb[4];
	int _width[4] = {};
	int _height[4] = {};
	/** Where the piece was drawn last */
	int _lastX = 0;
	int _lastY = 0;
};

/** The map (game 0): the pieces that were found are put together again */
class Map : public MiniGame {
public:
	Map(Game &game, MiniGameMemory &memory, int param) : MiniGame(game, memory, param) {
	}

	// Map_init (1000AF90)
	void init() override;
	// Map_idle (1000AD20)
	void idle() override;
	// Map_onKeyDown (1000BA10)
	void keyDown(int key) override;
	// Map_onLButtonDown (1000B320)
	void leftButtonDown(const Common::Point &point) override;
	// Map_onRButtonDown (1000B870)
	void rightButtonDown(const Common::Point &point) override;
	// Map_onMouseMove (1000B940)
	void mouseMove(const Common::Point &point) override;

	/** The topmost piece with a picture at the point, -1 when there is none */
	int pieceAt(const Common::Point &point) const;

	/** The state that the self tests read */
	MapPiece _pieces[kMapPieces];
	bool _selected[kMapPieces] = {};
	bool _dragging = false;
	bool _solved = false;
	/** The place of a piece in the finished map, relative to piece 10 (1002A250) */
	static const int kTarget[kMapPieces][2];
	/** The pieces that touch (1002A010) */
	static const byte kAdjacent[kMapPieces][kMapPieces];

private:
	int _count = 0;
	int _picked = 0;
	Common::Point _last;
	NgbPtr _background;
	Common::Rect _exit;
	bool _jingleStarted = false;
	SoundPtr _sounds[4];
	SoundPtr _jingle;

	// Map_shuffle (1000BA40)
	void shuffle();
	// Map_checkSolved (1000BC00)
	void checkSolved();
	// Map_collectGroup (1000BCF0): the pieces that are joined to the piece move with it
	void collectGroup(int piece);
	// Map_Piece_moveBy (1000BFB0)
	void moveBy(MapPiece &piece, int dx, int dy);
};

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
