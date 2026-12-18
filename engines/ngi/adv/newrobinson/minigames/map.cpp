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

#include "common/textconsole.h"

#include "ngi/adv/newrobinson/minigames/map.h"

namespace NGI {

namespace Newrobinson {

namespace {

enum {
	kMemberBackground = 48,
	kMemberPalette = 49,
	// the sounds of MINIGAME.WDT
	kSoundTake = 20,
	kSoundTurn = 21,
	kSoundPut = 22,
	kSoundGood = 23,
	kSoundFinal = 19
};

} // End of anonymous namespace

// the pieces that touch (1002A010)
const byte Map::kAdjacent[kMapPieces][kMapPieces] = {
	{ 0, 1, 1, 0, 1, 1, 0, 0, 0, 1, 1, 1 },
	{ 1, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0 },
	{ 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1 },
	{ 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 1, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0 },
	{ 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 1, 1, 0, 1, 0, 1, 0, 0 },
	{ 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0 },
	{ 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0 },
	{ 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1 },
	{ 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0 }
};

const int Map::kTarget[kMapPieces][2] = {
	{ 111, 121 }, { 255, 79 }, { 163, 0 }, { 231, 0 }, { 141, 182 }, { 221, 161 },
	{ 164, 283 }, { 275, 243 }, { 0, 167 }, { 77, 185 }, { 0, 0 }, { 10, 0 }
};

void Map::init() {
	_dragging = false;
	_jingleStarted = false;
	_jingle.reset();

	// auto-accepted crash guard: the tables of the DLL have 12 pieces
	_count = CLIP<int>(_param, 0, kMapPieces);

	NlLibrary lib(Common::Path("map.dat"));

	if (!lib.isOpen())
		error("Map: MAP.DAT does not open");

	for (int k = 0; k < _count; k++) {
		for (int r = 0; r < 4; r++) {
			MapPiece &piece = _pieces[k];

			piece._ngb[r] = picture(lib, 4 * k + r);

			if (piece._ngb[r]) {
				piece._width[r] = piece._ngb[r]->width();
				piece._height[r] = piece._ngb[r]->height();
			}
		}
	}

	_background = picture(lib, kMemberBackground);
	lib.load(kMemberPalette, _palette);
	_main.reset(new Vrt(0, 0, 640, 480, 0));
	shuffle();
	_exit = Common::Rect(565, 406, 633, 472);

	openLibrary(_wdt, "minigame.wdt");

	for (int i = 0; i < 4; i++)
		_sounds[i] = loadSound(kSoundTake + i, 2);
}

// Map_idle (1000AD20): the pieces are drawn from the last one to the first, every pass
void Map::idle() {
	if (_state || (!_dirty && !_solved))
		return;

	if (_background)
		_main->putNgb(*_background);

	if (_solved) {
		if (_jingleStarted) {
			if (!_jingle || !_jingle->isPlaying())
				_state = kWon;
		} else {
			_jingle = loadSound(kSoundFinal, 2);
			playSound(_jingle);
			_jingleStarted = true;
		}
	}

	bool pending[kMapPieces];

	for (int i = 0; i < _count; i++)
		pending[i] = true;

	for (int n = 0; n < _count; n++) {
		int best = 0;
		int bestZ = -1;

		for (int i = 0; i < _count; i++) {
			if (pending[i] && _pieces[i]._z > bestZ) {
				best = i;
				bestZ = _pieces[i]._z;
			}
		}

		pending[best] = false;

		MapPiece &piece = _pieces[best];
		const NgbPtr &ngb = piece._ngb[piece._rotation];

		if (ngb) {
			ngb->setOrigin(piece._x - piece._width[piece._rotation] / 2, piece._y - piece._height[piece._rotation] / 2);
			_main->putNgb(*ngb);
		}
	}

	_dirty = false;
	_game.flush(*_main);
}

// Map_onKeyDown (1000BA10): F1 mixes the pieces again
void Map::keyDown(int key) {
	if (key == 27)
		_state = kCancelled;
	else if (key == 112)
		shuffle();
}

// Map_shuffle (1000BA40): a turn of 0 to 2 and a place for every piece, then a random order
void Map::shuffle() {
	const int width = 640;
	const int height = 480;
	bool pending[kMapPieces];

	for (int i = 0; i < _count; i++) {
		MapPiece &piece = _pieces[i];

		pending[i] = true;

		const int turn = rand15() % 3;

		piece._rotation = turn;

		const int pieceWidth = piece._width[turn];
		const int pieceHeight = piece._height[turn];
		const int x = rand15() % (width - pieceWidth - 8);
		const int y = rand15() % (height - pieceHeight - 8);

		piece._x = pieceWidth / 2 + x + 4;
		piece._y = pieceHeight / 2 + y + 4;

		if (piece._x != piece._lastX || piece._y != piece._lastY)
			_dirty = true;

		piece._lastX = piece._x;
		piece._lastY = piece._y;
	}

	for (int n = 0; n < _count; n++) {
		int pick = 0;

		do {
			pick = rand15() % _count;
		} while (!pending[pick]);

		pending[pick] = false;
		_pieces[pick]._z = pick;
		_dirty = true;
	}

	_dragging = false;
	_solved = false;
	_state = kRunning;
}

// Map_checkSolved (1000BC00): all pieces upright at their places, and there are 12 of them
void Map::checkSolved() {
	int matching = 0;
	const MapPiece &base = _pieces[10];

	for (int i = 0; i < _count; i++) {
		const MapPiece &piece = _pieces[i];

		if (piece._rotation)
			break;

		if (piece._x + base._width[base._rotation] / 2 - piece._width[0] / 2 - base._x != kTarget[i][0])
			break;

		if (piece._y + base._height[base._rotation] / 2 - piece._height[0] / 2 - base._y != kTarget[i][1])
			break;

		matching++;
	}

	_solved = matching == 12;
}

// Map_collectGroup (1000BCF0): the pieces that already lie as in the finished map join
void Map::collectGroup(int piece) {
	const MapPiece &from = _pieces[piece];

	for (int j = 0; j < _count; j++) {
		const MapPiece &other = _pieces[j];

		if (_selected[j] || !kAdjacent[piece][j] || other._rotation)
			continue;

		const int dy = other._height[0] / 2 + from._y - from._height[from._rotation] / 2 - other._y;
		const int dx = from._x + kTarget[j][0] + other._width[0] / 2 - kTarget[piece][0] - from._width[from._rotation] / 2 - other._x;

		if (dx == 0 && dy == kTarget[piece][1] - kTarget[j][1]) {
			_selected[j] = true;
			collectGroup(j);
		}
	}
}

// Map_Piece_moveBy (1000BFB0)
void Map::moveBy(MapPiece &piece, int dx, int dy) {
	piece._x += dx;
	piece._y += dy;

	if (piece._x != piece._lastX || piece._y != piece._lastY)
		_dirty = true;

	piece._lastX = piece._x;
	piece._lastY = piece._y;
}

// the topmost piece at the point (the first loop of Map_onLButtonDown)
int Map::pieceAt(const Common::Point &point) const {
	int found = -1;
	int bestZ = 100;

	for (int i = 0; i < _count; i++) {
		const MapPiece &piece = _pieces[i];
		const NgbPtr &ngb = piece._ngb[piece._rotation];

		if (ngb && static_cast<int32>(ngiGetNgbPixel(*ngb, point.x, point.y)) > 0 && piece._z < bestZ) {
			bestZ = piece._z;
			found = i;
		}
	}

	return found;
}

// Map_onLButtonDown (1000B320): the first click takes the piece, the second one puts it down
void Map::leftButtonDown(const Common::Point &point) {
	if (!_dragging) {
		const int found = pieceAt(point);

		if (found < 0) {
			if (_exit.contains(point))
				_state = kCancelled;

			return;
		}

		_picked = found;
		_dragging = true;

		for (int i = 0; i < kMapPieces; i++)
			_selected[i] = false;

		_selected[found] = true;

		if (!_pieces[found]._rotation)
			collectGroup(found);

		// the pieces that were above the picked piece move down one place
		for (int i = 0; i < _count; i++) {
			if (!_selected[i])
				continue;

			const int z = _pieces[_picked]._z;

			for (int j = 0; j < _count; j++) {
				if (!_selected[j] && _pieces[j]._z < z)
					_pieces[j]._z++;
			}

			_pieces[i]._z = 0;
			_dirty = true;
		}

		_last = point;
		playSound(_sounds[kSoundTake - kSoundTake]);

		return;
	}

	_dragging = false;

	bool snapped = false;
	int deltaX = 0;
	int deltaY = 0;

	if (_pieces[_picked]._rotation == 0) {
		for (int i = 0; i < _count && !snapped; i++) {
			if (!_selected[i])
				continue;

			for (int j = 0; j < _count && !snapped; j++) {
				const MapPiece &from = _pieces[i];
				const MapPiece &other = _pieces[j];

				if (!kAdjacent[i][j] || other._rotation || _selected[j])
					continue;

				const int wantX = kTarget[i][0] - kTarget[j][0];
				const int wantY = kTarget[i][1] - kTarget[j][1];
				const int haveX = from._x + other._width[0] / 2 - from._width[from._rotation] / 2 - other._x;
				const int haveY = from._y + other._height[0] / 2 - from._height[from._rotation] / 2 - other._y;

				if (ABS(haveX - wantX) < 10 && ABS(haveY - wantY) < 10) {
					deltaX = wantX - haveX;
					deltaY = wantY - haveY;
					snapped = true;
					playSound(_sounds[kSoundGood - kSoundTake]);
				}
			}
		}
	}

	if (snapped) {
		for (int k = 0; k < _count; k++) {
			if (_selected[k])
				moveBy(_pieces[k], deltaX, deltaY);
		}
	} else {
		playSound(_sounds[kSoundPut - kSoundTake]);
	}

	checkSolved();
}

// Map_onRButtonDown (1000B870): a single piece turns about the cursor
void Map::rightButtonDown(const Common::Point &point) {
	if (!_dragging)
		return;

	int count = 0;

	for (int i = 0; i < kMapPieces; i++) {
		if (_selected[i])
			count++;
	}

	if (count == 1) {
		MapPiece &piece = _pieces[_picked];
		const int oldX = piece._x;

		_dirty = true;
		piece._x = point.y + point.x - piece._y;
		piece._y = oldX + (point.y - point.x);
		piece._rotation = (piece._rotation + 1) & 3;
	}

	playSound(_sounds[kSoundTurn - kSoundTake]);
}

// Map_onMouseMove (1000B940): the picked pieces follow the mouse
void Map::mouseMove(const Common::Point &point) {
	if (_dragging) {
		const int dy = point.y - _last.y;
		const int dx = point.x - _last.x;

		for (int i = 0; i < _count; i++) {
			if (_selected[i])
				moveBy(_pieces[i], dx, dy);
		}
	}

	_last = point;
}

MiniGame *createMap(Game &game, MiniGameMemory &memory, int param) {
	return new Map(game, memory, param);
}

} // End of namespace Newrobinson

} // End of namespace NGI
