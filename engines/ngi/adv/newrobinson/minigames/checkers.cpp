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


#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/adv/newrobinson/minigames/checkers.h"

namespace NGI {

namespace Newrobinson {

namespace {

enum {
	// the members of CHESS.DAT: the palette, the board, the pieces, the mark of the path, the base
	kMemberPalette = 0,
	kMemberBoard = 1,
	kMemberPiece = 2,
	kMemberMark = 6,
	kMemberOverlay = 7,
	// the scripts of MINIGAME.SDT of the ten movies
	kScriptFirst = 4,
	// the sounds of MINIGAME.WDT
	kSoundEat = 7,
	kSoundLady = 8,
	kSoundMoveLady = 9,
	kSoundMove = 10,
	kSoundWinFirst = 11,
	kSoundWinSecond = 12,
	// the movie of the character while nothing happens, and the movies that end a game
	kMovieIdle = 10,
	kMovieLostFirst = 8,
	kMovieLostSecond = 9
};

const int kFadePictures = 128;
const uint32 kFadeTime = 400;

// the n-th shown picture of a fade is due at n/128 of its time; a slower host does not wait
void waitFadePicture(uint32 start, int shown) {
	uint32 due = start + shown * kFadeTime / kFadePictures;
	uint32 now = g_system->getMillis();

	if (now < due)
		g_system->delayMillis(due - now);
}

} // End of anonymous namespace

// Checkers_init (10003AC0)
void Checkers::init() {
	openLibrary(_wdt, "minigame.wdt");
	openLibrary(_sdt, "minigame.sdt");

	NlLibrary lib(Common::Path("chess.dat"));

	if (!lib.isOpen())
		error("Checkers: CHESS.DAT does not open");

	lib.load(kMemberPalette, _palette);

	// the palette has 256 entries of 4 bytes
	if (_palette.size() < 1024)
		_palette.resize(1024, 0);

	_background = picture(lib, kMemberBoard);

	for (int i = 0; i < 4; i++)
		_pieces[i + 1] = picture(lib, kMemberPiece + i);

	_mark = picture(lib, kMemberMark);
	_overlay = picture(lib, kMemberOverlay);

	// Checkers_loadPictures (100040C0): the movies of the two characters and of the end of the game
	for (int i = 0; i < kCheckersSlots; i++) {
		_slots[i].reset(new MovieSlot(*this));

		if (_sdt)
			_slots[i]->loadScript(*_sdt, kScriptFirst + i);

		_slots[i]->setOrigin(0, 8);
	}

	_main.reset(new Vrt(0, 0, 640, 400, 0));

	if (_overlay)
		_main->putNgb(*_overlay);

	_soundEat = loadSound(kSoundEat, 2);
	_soundLady = loadSound(kSoundLady, 2);
	_soundMoveLady = loadSound(kSoundMoveLady, 2);
	_soundMove = loadSound(kSoundMove, 2);

	_state = kRunning;
	_ringWrite = 0;
	_ringRead = 0;
	_dirty = true;
	reset(1);
}

// Checkers_reset (10004270): six men in the two top rows and six in the two bottom rows
void Checkers::reset(int side) {
	for (int i = 0; i < kCheckersSize * kCheckersSize; i++)
		_board[i] = 0;

	static const int kTop[] = { 1, 3, 5, 6, 8, 10 };
	static const int kBottom[] = { 25, 27, 29, 30, 32, 34 };

	for (int i = 0; i < 6; i++) {
		_board[kTop[i]] = 2;
		_board[kBottom[i]] = 1;
	}

	_captures = 0;
	_length = 0;
	_animation = kAnimationNone;
	_ringRead = 0;
	_ringWrite = 0;
	_side = side;
	_turn = side == 1;
	_enabled = true;
	_thinkCounter = 32;
	_counter = 14;
	_movie = kMovieIdle;
}

// Checkers_onKeyDown (10003FC0): ESC leaves the game, F1 sets the pieces again
void Checkers::keyDown(int key) {
	if (key == 27) {
		_state = kCancelled;
	} else if (key == 112) {
		_state = kRunning;
		reset(1);
		_dirty = true;
	}
}

// Checkers_onLButtonDown (10003EB0): the board is 6 x 6 cells of 43 pixels
void Checkers::leftButtonDown(const Common::Point &point) {
	if (_state)
		return;

	if (!Common::Rect(364, 71, 621, 328).contains(point))
		return;

	click((point.x - 364) / 43, (point.y - 71) / 43);
	animate();
	_dirty = true;
}

// Checkers_idle (10003960): the animation goes on every 1/100 s, the movies and the picture follow
void Checkers::idle() {
	if (_state)
		return;

	const uint64 now = counter();

	_now = _game.timeNow();

	if (static_cast<int64>(now - _lastStep) > static_cast<int64>(_period)) {
		animate();
		_lastStep = now;
	}

	movies();

	if (!_dirty)
		return;

	drawScene();
	_game.flush(*_main);
	_dirty = false;
}

// the board, the movie of the character and the pieces (the idle pass and after a game)
void Checkers::drawScene() {
	if (_background)
		_main->putNgb(*_background);

	MovieSlot *slot;

	if (_movie == kMovieIdle) {
		slot = _slots[_side != 1 ? 6 : 4].get();
		slot->start(0);
	} else {
		slot = _slots[_movie].get();
	}

	slot->draw();
	drawBoard();
}

// Checkers_drawBoard (10004380): the marks of the path, the pieces, the piece in the air last
void Checkers::drawBoard() {
	for (int i = 0; i < _length; i++) {
		if (!_mark)
			break;

		_mark->setOrigin(43 * _path[2 * i] + 361, 43 * _path[2 * i + 1] + 68);
		_main->putNgb(*_mark);
	}

	NgbPtr moving;

	for (int row = 0; row < kCheckersSize; row++) {
		for (int col = 0; col < kCheckersSize; col++) {
			const int piece = cell(col, row);

			if (!piece || !_pieces[piece])
				continue;

			if (_animation && col == _path[2 * _step] && row == _path[2 * _step + 1]) {
				moving = _pieces[piece];
			} else {
				_pieces[piece]->setOrigin(369 + 43 * col, 40 + 43 * row);
				_main->putNgb(*_pieces[piece]);
			}
		}
	}

	if (_animation && moving) {
		moving->setOrigin(_drawX, _drawY);
		_main->putNgb(*moving);
	}
}

// the sides of the pieces: 1 and 3 belong to the side 1, 2 and 4 to the side 2
bool Checkers::isSide(int piece, int side) {
	if (side == 1)
		return piece == 1 || piece == 3;

	return piece == 2 || piece == 4;
}

int Checkers::lastX() const {
	return _length > 0 ? _path[2 * _length - 2] : _board[34];
}

int Checkers::lastY() const {
	return _length > 0 ? _path[2 * _length - 1] : _board[35];
}

// the pieces that the hops before have taken are in the path from the point 6 on
bool Checkers::alreadyTaken(int x, int y) const {
	for (int i = 0; i < _length - 1; i++) {
		// auto-accepted crash guard: the path has room for more than the longest move
		if (6 + i >= kCheckersPath)
			break;

		if (_path[2 * (6 + i)] == x && _path[2 * (6 + i) + 1] == y)
			return true;
	}

	return false;
}

// Checkers_click (100045D0)
bool Checkers::click(int x, int y) {
	if (_animation)
		return false;

	if (_length > 0 && _path[0] == x && _path[1] == y) {
		_captures = 0;
		_length = 0;

		return false;
	}

	if (_length || !canSelect(x, y)) {
		const int base = _turn ? -4 : 0;

		if (!canJump(x, y)) {
			if (_length == 1 && !_mustCapture && canStep(x, y)) {
				_length++;
				_path[2] = x;
				_path[3] = y;
				_step = 0;
				_animation = kAnimationLift;
				pushCommand(_side == 1 ? base + 4 : base + 6);

				return true;
			}

			return false;
		}

		// auto-accepted crash guard: the path has room for more than the longest move
		if (_length >= kCheckersPath)
			return false;

		_path[2 * _length] = x;
		_path[2 * _length + 1] = y;
		_length++;
		noteCaptured();

		if (!canContinue()) {
			_animation = kAnimationLift;
			_step = 0;

			for (int i = _length - 1; i > 0; i--)
				pushCommand(_side == 1 ? base + 5 : base + 7);
		}

		return true;
	}

	_path[0] = x;
	_path[1] = y;
	_length = 1;

	return true;
}

// Checkers_canStep (10004840): a man goes one cell forward, a king flies over empty cells
bool Checkers::canStep(int x, int y) const {
	if (cell(x, y))
		return false;

	const int fromX = _path[0];
	const int fromY = _path[1];
	const int dx = x - fromX;
	const int dy = y - fromY;

	switch (cell(fromX, fromY)) {
	case 1:
		return (dx == 1 && dy == -1) || (dx == -1 && dy == -1);

	case 2:
		return (dx == 1 && dy == 1) || (dx == -1 && dy == 1);

	case 3:
	case 4: {
		const int distance = ABS(dx);

		if (distance != ABS(dy))
			return false;

		bool blocked = false;

		for (int m = 1; m < distance; m++) {
			const int cx = dx >= 0 ? x - m : x + m;
			const int cy = dy >= 0 ? y - m : y + m;

			if (cell(cx, cy))
				blocked = true;
		}

		return !blocked;
	}

	default:
		return false;
	}
}

// Checkers_canJump (10004A00): the hop from the last point of the path over one enemy piece
bool Checkers::canJump(int x, int y) const {
	if (cell(x, y))
		return false;

	for (int i = 0; i < _length; i++) {
		if (_path[2 * i] == x && _path[2 * i + 1] == y)
			return false;
	}

	const int fromX = lastX();
	const int fromY = lastY();
	const int piece = cell(_path[0], _path[1]);

	switch (piece) {
	case 1:
	case 2: {
		if (ABS(fromX - x) != 2 || ABS(fromY - y) != 2)
			return false;

		const int midX = (fromX + x) / 2;
		const int midY = (fromY + y) / 2;

		if (alreadyTaken(midX, midY))
			return false;

		return isSide(cell(midX, midY), piece == 1 ? 2 : 1);
	}

	case 3:
	case 4: {
		const int side = piece == 3 ? 1 : 2;
		const int dx = x - fromX;
		const int dy = y - fromY;
		const int distance = ABS(dx);

		if (distance != ABS(dy) || distance <= 1)
			return false;

		int others = 0;
		int own = 0;
		int takenX = 0;
		int takenY = 0;

		for (int m = 0; m < distance - 1; m++) {
			const int cx = dx >= 0 ? x - 1 - m : x + 1 + m;
			const int cy = dy >= 0 ? y - 1 - m : y + 1 + m;
			const int between = cell(cx, cy);

			if (isSide(between, side))
				own++;

			if (isSide(between, 3 - side)) {
				takenX = cx;
				takenY = cy;
				others++;
			}
		}

		if (others != 1 || own)
			return false;

		return !alreadyTaken(takenX, takenY);
	}

	default:
		return false;
	}
}

// Checkers_canContinue (10004E60): the piece at the end of the path can hop again
bool Checkers::canContinue() const {
	const int x = lastX();
	const int y = lastY();

	switch (cell(_path[0], _path[1])) {
	case 1:
	case 2:
		if (x - 2 >= 0 && y - 2 >= 0 && canJump(x - 2, y - 2))
			return true;

		if (x + 2 <= 5 && y + 2 <= 5 && canJump(x + 2, y + 2))
			return true;

		if (x - 2 >= 0 && y + 2 <= 5 && canJump(x - 2, y + 2))
			return true;

		return x + 2 <= 5 && y - 2 >= 0 && canJump(x + 2, y - 2);

	case 3:
	case 4:
		for (int i = 0; i < kCheckersSize; i++) {
			for (int j = 0; j < kCheckersSize; j++) {
				const int distance = ABS(j - x);

				if (distance == ABS(i - y) && distance > 1 && canJump(j, i))
					return true;
			}
		}

		return false;

	default:
		return false;
	}
}

// Checkers_canSelect (10004FF0): a piece of the side that moves; a possible capture is a must
bool Checkers::canSelect(int x, int y) {
	_mustCapture = false;

	const int piece = cell(x, y);

	if (!piece)
		return false;

	if (piece == 2 || piece == 4) {
		if (_turn) {
			if (_side == 1)
				return false;
		} else if (_side == 2 && _enabled) {
			return false;
		}
	}

	if (piece == 1 || piece == 3) {
		if (_turn) {
			if (_side == 2)
				return false;
		} else if (_side == 1 && _enabled) {
			return false;
		}
	}

	for (int row = 0; row < kCheckersSize; row++) {
		for (int col = 0; col < kCheckersSize; col++) {
			if (_mustCapture)
				break;

			const int other = cell(col, row);

			if (isSide(piece, 1) ? isSide(other, 1) : isSide(other, 2)) {
				if (canCapture(col, row))
					_mustCapture = true;
			}
		}
	}

	if (!_mustCapture || canCapture(x, y))
		return hasMove(x, y);

	return false;
}

// Checkers_hasMove (100051C0): the piece can step or hop to some cell
bool Checkers::hasMove(int x, int y) {
	const int length = _length;
	const int savedX = _path[0];
	const int savedY = _path[1];
	bool found = false;

	_path[0] = x;
	_path[1] = y;
	_length = 1;

	for (int row = 0; row < kCheckersSize; row++) {
		for (int col = 0; col < kCheckersSize; col++) {
			if (found)
				break;

			if ((col != x || row != y) && (canStep(col, row) || canJump(col, row)))
				found = true;
		}
	}

	_path[0] = savedX;
	_path[1] = savedY;
	_length = length;

	return found;
}

// Checkers_canCapture (100052A0): the piece in the cell can take a piece of the other side
bool Checkers::canCapture(int x, int y) const {
	const int piece = cell(x, y);

	switch (piece) {
	case 1:
	case 2: {
		const int side = piece == 1 ? 2 : 1;

		if (y > 1) {
			if (x < 4 && isSide(cell(x + 1, y - 1), side) && !cell(x + 2, y - 2))
				return true;

			if (x > 1 && isSide(cell(x - 1, y - 1), side) && !cell(x - 2, y - 2))
				return true;
		}

		if (y >= 4)
			return false;

		if (x < 4 && isSide(cell(x + 1, y + 1), side) && !cell(x + 2, y + 2))
			return true;

		return x > 1 && isSide(cell(x - 1, y + 1), side) && !cell(x - 2, y + 2);
	}

	case 3:
	case 4: {
		const int side = piece == 3 ? 1 : 2;

		for (int ty = 0; ty < kCheckersSize; ty++) {
			for (int tx = 0; tx < kCheckersSize; tx++) {
				const int dx = tx - x;
				const int dy = ty - y;
				const int distance = ABS(dx);

				if (distance != ABS(dy) || distance <= 1 || cell(tx, ty))
					continue;

				int others = 0;
				int own = 0;

				for (int m = 1; m < distance; m++) {
					const int between = cell(dx > 0 ? x + m : x - m, dy > 0 ? y + m : y - m);

					if (isSide(between, 3 - side))
						others++;

					if (isSide(between, side))
						own++;
				}

				if (others == 1 && !own)
					return true;
			}
		}

		return false;
	}

	default:
		return false;
	}
}

// Checkers_noteCaptured (10005690): the cell of the piece that the last hop takes is noted
void Checkers::noteCaptured() {
	const int fromX = _path[2 * _length - 4];
	const int fromY = _path[2 * _length - 3];
	const int toX = _path[2 * _length - 2];
	const int toY = _path[2 * _length - 1];
	const int piece = cell(_path[0], _path[1]);
	int takenX = 0;
	int takenY = 0;

	if (piece == 1 || piece == 2) {
		takenX = (fromX + toX) / 2;
		takenY = (fromY + toY) / 2;
	} else if (piece == 3 || piece == 4) {
		const int dx = toX - fromX;
		const int dy = toY - fromY;
		const int distance = ABS(dx);
		bool found = false;

		for (int m = 1; m < distance && !found; m++) {
			const int cx = dx > 0 ? fromX + m : fromX - m;
			const int cy = dy > 0 ? fromY + m : fromY - m;

			if (isSide(cell(cx, cy), piece == 3 ? 2 : 1)) {
				takenX = cx;
				takenY = cy;
				found = true;
			}
		}

		if (!found) {
			takenX = distance;
			takenY = distance;
		}
	}

	// auto-accepted crash guard: the path has room for more than the longest move
	if (_length + 4 < kCheckersPath) {
		_path[2 * (_length + 4)] = takenX;
		_path[2 * (_length + 4) + 1] = takenY;
	}

	_captures++;
}

void Checkers::pushCommand(int command) {
	_ring[_ringWrite] = command;
	_ringWrite++;

	if (_ringWrite == kCheckersRing)
		_ringWrite = 0;
}

// the next command of the ring is the one asked for: it is taken
bool Checkers::nextCommand(int command) {
	if (_ringWrite == _ringRead || _ring[_ringRead] != command)
		return false;

	_ringRead++;

	if (_ringRead == kCheckersRing)
		_ringRead = 0;

	return true;
}

// Checkers_think (100065B0): every 32 passes the computer clicks a piece, then cells until used
void Checkers::think() {
	if (_turn || !_enabled)
		return;

	_thinkCounter--;

	if (_thinkCounter > 0)
		return;

	_thinkCounter = 32;

	if (_animation)
		return;

	if (_length > 0) {
		int x;
		int y;
		int tries = 0;

		do {
			do {
				x = rand15() % 6;
				y = rand15() % 6;
			} while (x == _path[0] && y == _path[1]);

			// auto-accepted crash guard: the original asks until a cell is used
			if (++tries > 100000) {
				warning("Checkers: the computer finds no cell to click");

				return;
			}
		} while (!click(x, y));
	} else {
		int pieces[2 * kCheckersSize * kCheckersSize];
		int count = 0;

		for (int i = 0; i < kCheckersSize * kCheckersSize; i++) {
			if (canSelect(i % 6, i / 6)) {
				pieces[2 * count] = i % 6;
				pieces[2 * count + 1] = i / 6;
				count++;
			}
		}

		if (count <= 0)
			return;

		const int pick = rand15() % count;

		click(pieces[2 * pick], pieces[2 * pick + 1]);
	}

	animate();
	_dirty = true;
}

// Checkers_result (10006760): 0 while both sides can move, else the side that has won
int Checkers::result() {
	if (_animation)
		return 0;

	int pieces1 = 0;
	int pieces2 = 0;
	int moves1 = 0;
	int moves2 = 0;

	// the side that does not move counts as able to move
	if (_turn ? _side != 1 : _side == 1)
		moves1 = 1;
	else
		moves2 = 1;

	for (int row = 0; row < kCheckersSize; row++) {
		for (int col = 0; col < kCheckersSize; col++) {
			switch (cell(col, row)) {
			case 1:
			case 3:
				pieces1++;

				if (hasMove(col, row))
					moves1++;

				break;

			case 2:
			case 4:
				pieces2++;

				if (hasMove(col, row))
					moves2++;

				break;

			default:
				break;
			}
		}
	}

	if (pieces1 && moves1)
		return !pieces2 || !moves2;

	return 2;
}

// Checkers_animate (100058F0): a hop is lifted, moved and put down; then the game may be over
void Checkers::animate() {
	think();

	if (!_animation)
		return;

	switch (_animation) {
	case kAnimationLift:
		_counter--;

		if (_counter < 0) {
			_animation = kAnimationMove;
			_counter = 26;
		} else {
			_drawX = 43 * _path[2 * _step] + 369;
			_drawY = 43 * _path[2 * _step + 1] + 40 + 10 * (_counter - 14) / 14;
			_dirty = true;
		}

		break;

	case kAnimationMove:
		_counter--;

		if (_counter >= 0) {
			const int fromX = 43 * _path[2 * _step] + 369;
			const int fromY = 43 * _path[2 * _step + 1] + 30;
			const int step = 26 - _counter;

			_dirty = true;
			_drawX = fromX + step * (43 * _path[2 * _step + 2] - 43 * _path[2 * _step]) / 26;
			_drawY = fromY + step * (43 * _path[2 * _step + 3] + 30 - fromY) / 26;
		} else {
			const int fromX = _path[2 * _step];
			const int fromY = _path[2 * _step + 1];
			const int toX = _path[2 * _step + 2];
			const int toY = _path[2 * _step + 3];

			_animation = kAnimationDrop;
			_counter = 20;

			int &target = _board[kCheckersSize * toY + toX];

			target = cell(fromX, fromY);
			_board[kCheckersSize * fromY + fromX] = 0;

			// a man that ends its move on the far row becomes a king
			if (!toY && target == 1 && _step == _length - 2) {
				target = 3;
				playSound(_soundLady);
			} else if (toY == 5 && target == 2 && _step == _length - 2) {
				target = 4;
				playSound(_soundLady);
			} else if (target == 4 || target == 3) {
				playSound(_soundMoveLady);
			} else {
				playSound(_soundMove);
			}

			_step++;
		}

		break;

	case kAnimationDrop:
		_counter--;

		if (_counter < 0) {
			const int pending = _captures;

			_captures--;

			if (pending > 0) {
				// auto-accepted crash guard: the cell comes from the points that were noted
				const int takenX = _path[2 * (_step + 5)];
				const int takenY = _path[2 * (_step + 5) + 1];

				if (takenX >= 0 && takenX < kCheckersSize && takenY >= 0 && takenY < kCheckersSize)
					_board[kCheckersSize * takenY + takenX] = 0;

				playSound(_soundEat);
			}

			if (_step == _length - 1) {
				_animation = kAnimationNone;
				_counter = 14;
				_captures = 0;
				_length = 0;
				_turn = !_turn;
			} else if (_step >= _length - 1) {
				_counter = 20;
			} else {
				_animation = kAnimationLift;
				_counter = 14;
			}
		} else {
			_drawX = 43 * _path[2 * _step] + 369;
			_drawY = 43 * _path[2 * _step + 1] + 30 + 10 * (20 - _counter) / 20;
		}

		_dirty = true;
		break;

	default:
		break;
	}

	const int outcome = result();

	if (!outcome)
		return;

	if ((_side == 1 && outcome == 1) || (_side == 2 && outcome == 2)) {
		// the player has won: the game is set again for the same side, with a word of the character
		fadeOut();

		SoundPtr voice = loadSound(_side == 2 ? kSoundWinSecond : kSoundWinFirst, 2);

		playSound(voice);
		reset(_side);
		drawScene();
		fadeIn();
	} else if (_side == 1 && outcome == 2) {
		_ringRead = 0;
		_ringWrite = 0;
		pushCommand(kMovieLostFirst);
	} else if (_side == 2 && outcome == 1) {
		_ringRead = 0;
		_ringWrite = 0;
		pushCommand(kMovieLostSecond);
	}
}

// Checkers_movies (10006940): the movie goes on, the next command of the ring starts the next
void Checkers::movies() {
	if (_movie == kMovieIdle) {
		if (_ringWrite != _ringRead) {
			const int command = _ring[_ringRead];

			_ringRead++;

			if (_ringRead == kCheckersRing)
				_ringRead = 0;

			_movie = command;

			// auto-accepted crash guard: the ring holds the numbers of the ten movies
			if (command >= 0 && command < kCheckersSlots)
				_slots[command]->start(0);
		}

		return;
	}

	// auto-accepted crash guard: the state is one of the ten movies
	if (_movie < 0 || _movie >= kCheckersSlots)
		return;

	MovieSlot &slot = *_slots[_movie];

	slot.tick();

	// the hop movies (1, 3, 5) go on from frame 1 at the last frame if the next command is the same
	const int lastFrame = _movie == 3 ? 15 : 19;

	if ((_movie == 1 || _movie == 3 || _movie == 5) && slot.current() == lastFrame && nextCommand(_movie)) {
		slot.start(1);

		return;
	}

	int finished = slot.finishedCount();

	if (finished)
		slot.setFinished(finished - 1);

	if (!finished)
		return;

	switch (_movie) {
	case 7:
		if (nextCommand(7))
			slot.start(1);
		else
			_movie = kMovieIdle;

		break;

	case kMovieLostFirst:
		fadeOut();
		reset(2);
		drawScene();
		fadeIn();
		break;

	case kMovieLostSecond:
		_state = kWon;
		break;

	default:
		_movie = kMovieIdle;
		break;
	}
}

// Checkers_fadeOut (10006020): every step takes one off every colour, every second step is shown
void Checkers::fadeOut() {
	_savedPalette = _palette;

	Common::Array<byte> colors = _palette;
	Common::Array<byte> frame;
	Ngb snapshot;

	_main->getCmp(frame);
	snapshot.load(frame.data(), frame.size());

	const uint32 start = g_system->getMillis();
	int shown = 0;

	for (int i = 0; i < 256; i++) {
		for (int n = 0; n < 256; n++) {
			byte *color = &colors[4 * n];

			if (color[2])
				color[2]--;

			if (color[1])
				color[1]--;

			if (color[0])
				color[0]--;
		}

		_game.setPalette(colors);

		if (i % 2) {
			_main->putNgb(snapshot);
			_game.redraw(*_main, 0, 0, 640, 480);
			_game.flush(*_main);
			g_system->updateScreen();
			waitFadePicture(start, ++shown);
		}
	}

	_palette = colors;
}

// Checkers_fadeIn (10006180): the colours of the saved palette come back, the brightest first
void Checkers::fadeIn() {
	const Common::Array<byte> &saved = _savedPalette;
	Common::Array<byte> colors(1024, 0);
	Common::Array<byte> chroma(1024, 0);

	if (saved.size() < 1024)
		_savedPalette.resize(1024, 0);

	for (int n = 0; n < 256; n++) {
		const byte *orig = &saved[4 * n];
		const byte least = MIN(orig[0], MIN(orig[1], orig[2]));

		chroma[4 * n + 2] = orig[2] - least;
		chroma[4 * n + 1] = orig[1] - least;
		chroma[4 * n] = orig[0] - least;
	}

	Common::Array<byte> frame;
	Ngb snapshot;

	_main->getCmp(frame);
	snapshot.load(frame.data(), frame.size());

	const uint32 start = g_system->getMillis();
	int shown = 0;

	for (int i = 255; i >= 0; i--) {
		for (int n = 0; n < 256; n++) {
			const byte *orig = &saved[4 * n];
			const byte *chr = &chroma[4 * n];
			byte *c = &colors[4 * n];

			if (MAX(orig[0], MAX(orig[1], orig[2])) < i)
				continue;

			bool changed = false;
			bool flat = false;

			if (!chr[0] && c[2] - c[1] == chr[2] - chr[1])
				flat = true;
			else if (!chr[1] && c[2] - c[0] == chr[2] - chr[0])
				flat = true;
			else if (!chr[2] && c[1] - c[0] == chr[1] - chr[0])
				flat = true;

			if (flat) {
				if (c[2] < chr[2]) {
					c[2]++;
					changed = true;
				}

				if (c[1] < chr[1]) {
					c[1]++;
					changed = true;
				}

				if (c[0] < chr[0]) {
					c[0]++;
					changed = true;
				}
			} else if (c[2] < chr[2] || c[1] < chr[1] || c[0] < chr[0]) {
				if (chr[2] > chr[1] && chr[2] > chr[0])
					c[2]++;
				else if (chr[1] > chr[0])
					c[1]++;
				else
					c[0]++;

				changed = true;
			}

			if (!changed && c[2] < orig[2]) {
				c[2]++;
				c[1]++;
				c[0]++;
			}
		}

		_game.setPalette(colors);

		if (!(i % 2)) {
			_main->putNgb(snapshot);
			_game.redraw(*_main, 0, 0, 640, 480);
			_game.flush(*_main);
			g_system->updateScreen();
			waitFadePicture(start, ++shown);
		}
	}

	_palette = _savedPalette;
}

MiniGame *createCheckers(Game &game, MiniGameMemory &memory, int param) {
	return new Checkers(game, memory, param);
}

} // End of namespace Newrobinson

} // End of namespace NGI
