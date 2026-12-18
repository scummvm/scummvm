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

#include "ngi/adv/newrobinson/minigames/house.h"

namespace NGI {

namespace Newrobinson {

namespace {

enum {
	kMemberBackground = 68,
	kMemberPalette = 69,
	// the sounds of MINIGAME.WDT
	kSoundBack = 0,
	kSoundFloor = 1,
	kSoundGood = 2,
	kSoundTake = 3,
	kSoundTurn = 4,
	kSoundFinal = 5
};

// the place of every part in the house (10029F10)
const int kTarget[kHousePieces][2] = {
	{ 150, 61 }, { 129, 97 }, { 77, 138 }, { 45, 185 }, { 186, 182 }, { 41, 231 },
	{ 174, 222 }, { 257, 210 }, { 38, 257 }, { 39, 285 }, { 80, 289 }, { 40, 328 },
	{ 41, 379 }, { 272, 348 }, { 273, 285 }, { 11, 22 }, { 175, 50 }
};

} // End of anonymous namespace

void House::init() {
	_jingleStarted = false;
	_jingle.reset();

	NlLibrary lib(Common::Path("house.dat"));

	if (!lib.isOpen())
		error("House: HOUSE.DAT does not open");

	for (int k = 0; k < kHousePieces; k++) {
		for (int r = 0; r < 4; r++) {
			HousePiece &piece = _pieces[k];

			piece._ngb[r] = picture(lib, 4 * k + r);

			if (piece._ngb[r]) {
				piece._width[r] = piece._ngb[r]->width();
				piece._height[r] = piece._ngb[r]->height();
			}
		}
	}

	_background = picture(lib, kMemberBackground);
	lib.load(kMemberPalette, _palette);

	openLibrary(_wdt, "minigame.wdt");

	_soundFloor = loadSound(kSoundFloor, 2);
	_soundGood = loadSound(kSoundGood, 2);
	_soundTake = loadSound(kSoundTake, 2);
	_soundTurn = loadSound(kSoundTurn, 2);
	_soundBack = loadSound(kSoundBack, 2);

	_main.reset(new Vrt(0, 0, 640, 480, 0));
	shuffle();
	_fallPeriod = frequency() / 30;
	_exit = Common::Rect(565, 406, 633, 472);
}

// House_idle (100099C0): the part in the air falls 20 pixels every 1/30 s, the parts are drawn
void House::idle() {
	if (_state)
		return;

	const uint64 now = counter();

	if (_mode == kModeFalling && now - _lastFall > _fallPeriod) {
		HousePiece &piece = _pieces[_held];
		const int x = piece._x;
		int y = piece._y + 20;

		if (y > _fallTarget) {
			_mode = kModeFree;
			y = _fallTarget;
			playSound(piece._placed ? _soundGood : _soundFloor);
		}

		moveTo(piece, x, y);
		_lastFall = now;
	}

	if (_mode == kModeFree && _pieces[15]._placed && _pieces[16]._placed)
		_mode = kModeBuilt;

	if (_mode == kModeBuilt) {
		if (_jingleStarted) {
			if (!_jingle || !_jingle->isPlaying())
				_state = kWon;
		} else {
			_jingle = loadSound(kSoundFinal, 2);
			playSound(_jingle);
			_jingleStarted = true;
		}
	}

	if (!_dirty)
		return;

	if (_background)
		_main->putNgb(*_background);

	bool pending[kHousePieces];

	for (int i = 0; i < kHousePieces; i++)
		pending[i] = true;

	for (int n = 0; n < kHousePieces; n++) {
		int best = 0;
		int bestZ = -1;

		for (int i = 0; i < kHousePieces; i++) {
			if (pending[i] && _pieces[i]._z > bestZ) {
				best = i;
				bestZ = _pieces[i]._z;
			}
		}

		pending[best] = false;

		const HousePiece &piece = _pieces[best];
		const NgbPtr &ngb = piece._ngb[piece._rotation];

		if (ngb) {
			ngb->setOrigin(piece._x - piece._width[piece._rotation] / 2, piece._y - piece._height[piece._rotation] / 2);
			_main->putNgb(*ngb);
		}
	}

	_game.flush(*_main);
	_dirty = false;
}

// House_onKeyDown (1000A6F0): F1 mixes the parts again
void House::keyDown(int key) {
	if (key == 27)
		_state = kCancelled;
	else if (key == 112)
		shuffle();
}

// House_shuffle (1000A720): every part gets a turn of 0 to 2 and a place on the right
void House::shuffle() {
	bool pending[kHousePieces];

	for (int i = 0; i < kHousePieces; i++) {
		HousePiece &piece = _pieces[i];

		pending[i] = true;

		const int turn = rand15() % 3;

		piece._rotation = turn;

		const int pieceWidth = piece._width[turn];
		const int pieceHeight = piece._height[turn];
		const int x = rand15() % (315 - pieceWidth - 8) + 324;
		const int y = rand15() % (479 - pieceHeight - 8);

		piece._x = pieceWidth / 2 + x + 4;
		piece._y = pieceHeight / 2 + y + 4;

		if (piece._x != piece._lastX || piece._y != piece._lastY)
			_dirty = true;

		piece._lastX = piece._x;
		piece._lastY = piece._y;
		piece._placed = false;
	}

	for (int n = 0; n < kHousePieces; n++) {
		int pick = 0;

		do {
			pick = rand15() % kHousePieces;
		} while (!pending[pick]);

		pending[pick] = false;
		_dirty = true;
		_pieces[pick]._z = pick;
	}

	_state = kRunning;
	_mode = kModeFree;
}

// House_Piece_moveTo (1000AB00)
void House::moveTo(HousePiece &piece, int x, int y) {
	piece._x = x;
	piece._y = y;

	if (x != piece._lastX || y != piece._lastY)
		_dirty = true;

	piece._lastX = x;
	piece._lastY = y;
}

Common::Point House::target(int piece) const {
	const HousePiece &p = _pieces[piece];

	return Common::Point(p._width[p._rotation] / 2 + kTarget[piece][0], p._height[p._rotation] / 2 + kTarget[piece][1]);
}

// House_canPlace (1000A890)
bool House::canPlace(int piece) const {
	const HousePiece *p = _pieces;

	switch (piece) {
	case 0:
		return p[1]._placed;
	case 1:
		return p[2]._placed;
	case 2:
		return p[3]._placed && p[4]._placed;
	case 3:
		return p[5]._placed && p[6]._placed;
	case 4:
		return p[6]._placed && p[7]._placed;
	case 5:
	case 6:
		return p[8]._placed;
	case 7:
		return p[14]._placed;
	case 8:
		return p[9]._placed && p[10]._placed;
	case 9:
		return p[11]._placed;
	case 10:
		return p[11]._placed && p[9]._placed;
	case 11:
	case 13:
		return p[12]._placed;
	case 12:
		return true;
	case 14:
		return p[13]._placed;
	case 15:
	case 16:
		return p[0]._placed;
	default:
		return false;
	}
}

// the topmost part at the point (the first loop of House_onLButtonDown)
int House::pieceAt(const Common::Point &point) const {
	int found = -1;
	int bestZ = 100;

	for (int i = 0; i < kHousePieces; i++) {
		const HousePiece &piece = _pieces[i];
		const NgbPtr &ngb = piece._ngb[piece._rotation];

		if (ngb && static_cast<int32>(ngiGetNgbPixel(*ngb, point.x, point.y)) > 0 && piece._z < bestZ) {
			bestZ = piece._z;
			found = i;
		}
	}

	return found;
}

// House_onLButtonDown (1000A1A0): a part is taken with the first click and let go with the second
void House::leftButtonDown(const Common::Point &point) {
	if (_mode == kModeHeld) {
		HousePiece &piece = _pieces[_held];

		_mode = kModeFree;

		const Common::Rect shelf(324, 0, 639, 479);

		if (shelf.contains(point)) {
			// put back on the shelf
			piece._placed = false;
			playSound(_soundBack);
		} else {
			const Common::Point goal = target(_held);

			_mode = kModeFalling;

			if (piece._rotation != 0 || !canPlace(_held) || ABS(piece._x - goal.x) > 20 || ABS(piece._y - goal.y) > 280 || piece._y > goal.y) {
				_fallTarget = rand15() % 50 + 400;
				piece._placed = false;
			} else {
				_fallTarget = goal.y;
				moveTo(piece, goal.x, piece._y);
				piece._placed = true;
			}
		}
	} else if (_mode == kModeFree) {
		const int found = pieceAt(point);

		if (found >= 0 && !_pieces[found]._placed) {
			playSound(_soundTake);

			const int z = _pieces[found]._z;

			_mode = kModeHeld;
			_held = found;

			for (int i = 0; i < kHousePieces; i++) {
				if (_pieces[i]._z < z)
					_pieces[i]._z++;
			}

			_pieces[found]._z = 0;
			_dirty = true;
			_last = point;
		}
	}

	if (_exit.contains(point))
		_state = kCancelled;
}

// House_onRButtonDown (1000A580): the part in the hand turns about the cursor
void House::rightButtonDown(const Common::Point &point) {
	if (_mode != kModeHeld)
		return;

	HousePiece &piece = _pieces[_held];
	const int oldX = piece._x;

	_dirty = true;
	piece._x = point.y + point.x - piece._y;
	piece._y = oldX + (point.y - point.x);
	piece._rotation = (piece._rotation + 1) & 3;
	playSound(_soundTurn);
}

// House_onMouseMove (1000A650): the part in the hand follows the mouse
void House::mouseMove(const Common::Point &point) {
	if (_mode == kModeHeld) {
		HousePiece &piece = _pieces[_held];

		moveTo(piece, piece._x + point.x - _last.x, piece._y + point.y - _last.y);
	}

	_last = point;
}

MiniGame *createHouse(Game &game, MiniGameMemory &memory, int param) {
	return new House(game, memory, param);
}

} // End of namespace Newrobinson

} // End of namespace NGI
