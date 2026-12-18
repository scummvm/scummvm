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

#ifndef NGI_NEWROBINSON_MINIGAMES_CRYPT_H
#define NGI_NEWROBINSON_MINIGAMES_CRYPT_H

#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

/** The cells of the board of the cryptogram: 26 columns of 10 rows */
enum {
	kCryptCells = 260
};

/** The cryptogram (game 5): the text with a glyph for every letter and the alphabet to put in */
class Crypt : public MiniGame {
public:
	Crypt(Game &game, MiniGameMemory &memory, int param) : MiniGame(game, memory, param) {
	}

	// Crypt_init (100071A0)
	void init() override;
	// Crypt_idle (10006F00)
	void idle() override;
	// the paint handler is MiniGame_paintTwoPalettes (10001FE0)
	void paint(const Common::Rect &clip) override { paintTwoPalettes(clip); }
	// Crypt_onLButtonDown (10007A50)
	void leftButtonDown(const Common::Point &point) override;
	// Crypt_onMouseMove (10007DB0)
	void mouseMove(const Common::Point &point) override;

	/** The state that the self tests read: the letters, the glyphs, the cells and the tray */
	int _size = 0;
	int _perm[32] = {};
	int _solution[kCryptCells];
	int _current[kCryptCells];
	Common::Array<int> _taken;
	int _trayLeft = 0;
	bool _solved = false;

private:
	// the alphabet in lower case and in capitals (1002F3E0, 1002F3DC)
	Common::String _lower;
	Common::String _upper;
	NgbPtr _board;
	// the letters of the tray, the cipher glyphs and the signs (1002EB60, 1002EBAC, 1002EB70)
	Common::Array<NgbPtr> _tray;
	Common::Array<NgbPtr> _cipher;
	Common::Array<NgbPtr> _signs;
	ButtonGroup _buttons;
	// the places of the two buttons (1002EB40)
	Common::Rect _boxes[2];
	bool _extraRedraw = false;
	bool _jingleStarted = false;
	uint64 _last = 0;
	SoundPtr _sounds[5];
	SoundPtr _jingle;

	void parseText(const char *text);
	void drawBoard();
	// Crypt_Board_takeBack (100084D0): the index of the letter that was put back, -1 for none
	int takeBack(const Common::Point &point);
	// Crypt_Board_placeLetter (10008670)
	bool placeLetter(int code, const Common::Point &point);
	// Crypt_Board_checkSolved (100085B0)
	void checkSolved();
	// the cell of a point of the board, -1 for a place that has no cell
	static int cellAt(const Common::Point &point);
};

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
