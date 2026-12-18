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

#include "common/debug.h"
#include "common/textconsole.h"

#include "ngi/adv/newrobinson/minigames/crypt.h"

namespace NGI {

namespace Newrobinson {

namespace {

enum {
	kColumns = 26,
	kPunctuation = 5,
	// the members of CRYPT.DAT: the palette, the board, the bar, the two buttons and the text
	kMemberPalette = 0,
	kMemberBoard = 1,
	kMemberBar = 2,
	kMemberText = 5,
	// the sounds of MINIGAME.WDT
	kSoundTake = 13,
	kSoundPut = 14,
	kSoundBack = 15,
	kSoundAll = 16,
	kSoundError = 17,
	kSoundFinal = 18
};

// the picture of a glyph of a vector, null when the number is outside
NgbPtr glyph(const Common::Array<NgbPtr> &vector, int index) {
	if (index >= 0 && index < static_cast<int>(vector.size()))
		return vector[index];

	return NgbPtr();
}

} // End of anonymous namespace

// the index of the cell of the board that a click is on: x 48 .. 593 and y 84 .. 393
int Crypt::cellAt(const Common::Point &point) {
	const int index = 10 * ((point.x - 48) / 21) + (point.y - 84) / 30;

	// auto-accepted crash guard: the last cell is the pointer of the board picture in the original
	return index < kCryptCells ? index : -1;
}

void Crypt::init() {
	_extraRedraw = false;
	_solved = false;
	_size = _param;
	_boxes[0] = Common::Rect(6, 406, 76, 465);
	_boxes[1] = Common::Rect(550, 406, 633, 465);
	_trayLeft = (640 - 21 * _param) / 2;

	// auto-accepted crash guard: more letters than the tables of the DLL have
	if (_size < 0 || _size > 30) {
		warning("Crypt: %d letters are not possible", _size);
		_size = CLIP(_size, 0, 30);
	}

	// a glyph for every letter, every glyph once
	for (int i = 0; i < _size;) {
		const int value = rand15() % _size;

		_perm[i] = value;

		bool used = false;

		for (int j = 0; j < i; j++) {
			if (_perm[j] == value)
				used = true;
		}

		if (!used)
			i++;
	}

	NlLibrary lib(Common::Path("crypt.dat"));

	if (!lib.isOpen())
		error("Crypt: CRYPT.DAT does not open");

	lib.load(kMemberPalette, _palette);
	_barPalette = _palette;
	_board = picture(lib, kMemberBoard);

	for (int i = 0; i < kCryptCells; i++) {
		_solution[i] = -1;
		_current[i] = -1;
	}

	Common::Array<byte> text;

	lib.load(kMemberText, text);
	text.push_back(0);

	// strtok (text, "\n"), strtok (0, "\n"), strtok (0, "~")
	const char *data = reinterpret_cast<const char *>(text.data());
	const char *at = data;

	while (*at == '\n')
		at++;

	const char *end = at;

	while (*end && *end != '\n')
		end++;

	_lower = Common::String(at, end);
	at = *end ? end + 1 : end;

	while (*at == '\n')
		at++;

	end = at;

	while (*end && *end != '\n')
		end++;

	_upper = Common::String(at, end);
	at = *end ? end + 1 : end;

	while (*at == '~')
		at++;

	end = at;

	while (*end && *end != '~')
		end++;

	parseText(Common::String(at, end).c_str());

	_buttons.load(lib, kMemberBar, 2, _boxes);

	for (int i = 0; i < _size; i++)
		_tray.push_back(picture(lib, _size + 6 + i));

	_taken.resize(_size);

	for (int i = 0; i < _size; i++)
		_cipher.push_back(picture(lib, i + 6));

	for (int i = 0; i < kPunctuation; i++)
		_signs.push_back(picture(lib, 2 * _size + 6 + i));

	{
		Common::String letters;

		for (int i = 0; i < _size; i++)
			letters += Common::String::format(" %d", _perm[i]);

		debug(1, "Crypt: the glyphs of the letters:%s", letters.c_str());
	}

	_main.reset(new Vrt(0, 0, 640, 400, 0));
	_bar.reset(new Vrt(0, 400, 640, 80, Vrt::kFlagOrigin));
	_dirty = true;

	openLibrary(_wdt, "minigame.wdt");

	for (int i = 0; i < 5; i++)
		_sounds[i] = loadSound(kSoundTake + i, 2);
}

// Crypt_Board_parseText (10008170): 26 columns, a new row at every line end, signs and letters
void Crypt::parseText(const char *text) {
	int column = 0;
	int row = 0;
	const uint length = strlen(text);

	for (uint at = 0; at < length; at++) {
		const char c = text[at];

		if (c == 13 || c == 10) {
			if (column > 0) {
				row++;
				column = 0;
			}

			if (c == 13 && text[at + 1] == 10)
				at++;

			continue;
		}

		// auto-accepted crash guard: a text of more than 260 cells runs past the board in the original
		const int index = 260 + 10 * column + row;
		int code = 0;

		switch (c) {
		case '!':
			code = _size + 3;
			break;

		case ',':
			code = _size;
			break;

		case '-':
			code = _size + 2;
			break;

		case '.':
			code = _size + 1;
			break;

		default:
			code = _size + 4;

			for (int k = 0; k < _size; k++) {
				const char first = k < static_cast<int>(_lower.size()) ? _lower[k] : 0;
				const char second = k < static_cast<int>(_upper.size()) ? _upper[k] : 0;

				if (second == c || first == c) {
					code = _perm[k];

					break;
				}
			}

			break;
		}

		if (index - 260 < kCryptCells)
			_current[index - 260] = code;

		if (++column >= kColumns) {
			column = 0;
			row++;
		}
	}

	for (int i = 0; i < kCryptCells; i++)
		_solution[i] = _current[i];
}

// Crypt_Board_draw (10008370): the board picture and a glyph in every cell
void Crypt::drawBoard() {
	if (_board)
		_main->putNgb(*_board);

	int cell = 0;

	for (int x = 48; x < 594; x += 21) {
		for (int y = 84; y < 384; y += 30) {
			const int code = _current[cell++];
			NgbPtr ngb;

			if (code > -1 && code < _size)
				ngb = glyph(_cipher, code);

			if (code >= _size && code < _size + 5)
				ngb = glyph(_signs, code - _size);

			if (code >= _size + 5 && code < 2 * _size + 5)
				ngb = glyph(_tray, code - _size - 5);

			if (ngb) {
				ngb->setOrigin(x, y);
				_main->putNgb(*ngb);
			}
		}
	}
}

// Crypt_idle (10006F00): every 10 ms, and the jingle after the solution
void Crypt::idle() {
	if (_state)
		return;

	const uint64 now = counter();

	_now = _game.timeNow();

	if (now - _last <= _period)
		return;

	_last = now;

	if (!_dirty && !_solved)
		return;

	drawBoard();

	for (int i = 0; i < _size; i++) {
		if (!_taken[i] && _tray[i]) {
			_tray[i]->setOrigin(_trayLeft + 21 * i, 26);
			_main->putNgb(*_tray[i]);
		}
	}

	if (_memory._cryptHeld != -1) {
		NgbPtr held = glyph(_tray, _memory._cryptHeld);

		// auto-accepted crash guard: the letter in the hand has a picture in the original
		if (held) {
			held->setOrigin(_memory._cryptMouseX, _memory._cryptMouseY);
			_main->putNgb(*held);
		}
	}

	_buttons.draw(*_bar);
	_game.flush(*_main);
	_game.flush(*_bar);

	if (_extraRedraw)
		_extraRedraw = false;
	else
		_dirty = false;

	if (!_solved)
		return;

	if (_jingleStarted) {
		if (!_jingle || !_jingle->isPlaying())
			_state = kWon;
	} else {
		_jingle = loadSound(kSoundFinal, 2);
		playSound(_jingle);
		_jingleStarted = true;
	}
}

// Crypt_Board_takeBack (100084D0): a letter on the board goes back to the tray
int Crypt::takeBack(const Common::Point &point) {
	if (point.x < 48 || point.x >= 594 || point.y < 84 || point.y >= 394)
		return -1;

	const int cell = cellAt(point);

	if (cell < 0)
		return -1;

	const int code = _current[cell];

	if (code < _size + 5)
		return -1;

	for (int i = 0; i < kCryptCells; i++) {
		if (_current[i] == code)
			_current[i] = _solution[i];
	}

	return code - _size - 5;
}

// Crypt_Board_placeLetter (10008670): every cell with the glyph of the cell gets the letter
bool Crypt::placeLetter(int code, const Common::Point &point) {
	if (point.x < 48 || point.x >= 594 || point.y < 84 || point.y >= 394)
		return false;

	const int cell = cellAt(point);

	if (cell < 0)
		return false;

	const int glyphCode = _current[cell];

	if (glyphCode <= -1 || glyphCode >= _size)
		return false;

	for (int i = 0; i < kCryptCells; i++) {
		if (_current[i] == glyphCode)
			_current[i] = code;
	}

	checkSolved();

	return true;
}

// Crypt_Board_checkSolved (100085B0): every cell is a sign, a blank or the right letter
void Crypt::checkSolved() {
	for (int i = 0; i < kCryptCells; i++) {
		const int code = _current[i];

		if (code < _size && code > -1)
			return;

		if (code >= _size + 5) {
			const int letter = code - _size - 5;

			// auto-accepted crash guard: a letter outside the alphabet has no glyph
			if (letter >= 32 || _perm[letter] != _solution[i])
				return;
		}
	}

	_solved = true;
	_jingleStarted = false;
}

// Crypt_onLButtonDown (10007A50)
void Crypt::leftButtonDown(const Common::Point &point) {
	bool hit = false;

	// the loop of the original has a third box that is never hit
	for (int i = 0; i < 2; i++) {
		if (!_boxes[i].contains(point))
			continue;

		hit = true;
		_buttons._pressed = i;
		_extraRedraw = true;

		if (i == 1) {
			_state = kCancelled;
		} else {
			playSound(_sounds[kSoundAll - kSoundTake]);

			for (int j = 0; j < _size; j++)
				_taken[j] = 0;

			for (int j = 0; j < kCryptCells; j++)
				_current[j] = _solution[j];
		}
	}

	if (!hit) {
		int &held = _memory._cryptHeld;

		if (held == -1) {
			int picked = -1;

			if (point.x >= _trayLeft && point.x < _trayLeft + 21 * _size && point.y >= 26 && point.y < 47) {
				picked = (point.x - _trayLeft) / 21;

				if (_taken[picked])
					picked = -1;
				else
					_taken[picked] = 1;
			}

			held = picked;

			if (held != -1) {
				playSound(_sounds[kSoundTake - kSoundTake]);
				_dirty = true;

				return;
			}

			const int back = takeBack(point);

			if (back > -1) {
				// auto-accepted crash guard: the index is a letter of the alphabet
				if (back < _size)
					_taken[back] = 0;

				playSound(_sounds[kSoundBack - kSoundTake]);
				_dirty = true;

				return;
			}
		} else {
			if (placeLetter(_size + held + 5, point)) {
				playSound(_sounds[kSoundPut - kSoundTake]);
			} else {
				if (held < _size)
					_taken[held] = 0;

				playSound(_sounds[kSoundError - kSoundTake]);
			}

			held = -1;
		}
	}

	_dirty = true;
}

// Crypt_onMouseMove (10007DB0)
void Crypt::mouseMove(const Common::Point &point) {
	_memory._cryptMouseX = point.x;
	_memory._cryptMouseY = point.y;

	if (_memory._cryptHeld > -1)
		_dirty = true;
}

MiniGame *createCrypt(Game &game, MiniGameMemory &memory, int param) {
	return new Crypt(game, memory, param);
}

} // End of namespace Newrobinson

} // End of namespace NGI
