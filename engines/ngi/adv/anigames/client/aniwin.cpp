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



#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/adv/anigames/client/aniwin.h"
#include "ngi/adv/anigames/client/gamesystem.h"

namespace NGI {

namespace AniGames {

namespace {

// dword_10097E04, dword_10097E08 (10007EC0): the place of the extra picture in the right corner
const int kExtraX = 17;
const int kExtraY = 6;

// the scene of the pictures of the windows
const uint16 kWindowScene = 77;

enum {
	kCloseButton = 297,
	kRightCorner = 306,
	kLeftCorner = 378
};

} // End of anonymous namespace

AniWin::AniWin(GameSystem *system) : _system(system) {
}

AniWin::~AniWin() {
}

void AniWin::attachObjects() {
	if (_leftCorner || _rightCorner)
		error("Can't attach attached objects");

	_leftCorner = _system->pictureObject(kLeftCorner, kWindowScene);
	_rightCorner = _system->pictureObject(kRightCorner, kWindowScene);
	_closeButton = _system->pictureObject(kCloseButton, kWindowScene);
	_extra = nullptr;
	_cornerShift = _leftCorner->getFullSize().y - _rightCorner->getFullSize().y;
}

void AniWin::detachObjects() {
	_leftCorner = nullptr;
	_rightCorner = nullptr;
	_extra = nullptr;
	_closeButton = nullptr;
	_constructed = false;
	_shown = false;
}

void AniWin::setPicture(int id) {
	_extra = _system->pictureObject(id, kWindowScene);
}

void AniWin::construct(int x, int y, int width, int height, int extra) {
	_rect.left = x;
	_rect.right = x + width;
	_rect.top = y;
	_rect.bottom = y + height + extra + 72;
	_textHeight = height;
	_constructed = true;
}

void AniWin::hide() {
	if (_constructed)
		_shown = false;
}

void AniWin::setColors(uint32 lines, uint32 other) {
	_lineColor = lines;
	_otherColor = other;
}

// AniWin_show (100082A0): the frame, the corners, the box of the text
void AniWin::show() {
	if (!_constructed)
		error("Can't show undefined win");

	// the original reads the pictures without a test
	if (!_leftCorner || !_rightCorner || !_closeButton)
		error("The window has no pictures");

	Core *core = _system->core();
	const int left = _rect.left;
	const int top = _rect.top;
	const int right = _rect.right;
	const int bottom = _rect.bottom;
	const int leftWidth = _leftCorner->getFullSize().x;
	const int leftHeight = _leftCorner->getFullSize().y;
	const int rightWidth = _rightCorner->getFullSize().x;

	core->fillRect(0xE0D8A0, left + leftWidth, top, right - rightWidth, leftHeight + top);
	core->fillRect(0xFFE0BF, left, top + leftHeight, right, bottom);

	// the frame: the corners cut the top and the sides
	core->drawLine(_lineColor, _linePattern, left + leftWidth, top, right - rightWidth, top);
	core->drawLine(_lineColor, _linePattern, left + leftWidth, top + 1, right - rightWidth, top + 1);
	core->drawLine(_lineColor, _linePattern, left, bottom, right, bottom);
	core->drawLine(_lineColor, _linePattern, left, bottom - 1, right, bottom - 1);
	core->drawLine(_lineColor, _linePattern, left, top + leftHeight, left, bottom);
	core->drawLine(_lineColor, _linePattern, left + 1, top + leftHeight, left + 1, bottom);
	// the height of the left corner is taken for the right side, as in the original
	core->drawLine(_lineColor, _linePattern, right, top + leftHeight, right, bottom);
	core->drawLine(_lineColor, _linePattern, right - 1, top + leftHeight, right - 1, bottom);

	core->drawPicture(_leftCorner, left, top);
	core->drawPicture(_rightCorner, right - rightWidth + 1, top + _cornerShift);

	if (_extra)
		core->drawPicture(_extra, kExtraX - rightWidth + right + 1, top + kExtraY + _cornerShift + 1);

	core->drawPicture(_closeButton, right - 40, bottom - 40);

	// the box of the text
	core->fillRect(0xFFE8C0, left + 4, top + 34, right - 4, top + _textHeight + 32);
	core->drawLine(0xFFECD0, 0xFFFFFFFF, left + 2, top + 32, right - 2, top + 32);
	core->drawLine(0xEFC8A0, 0xFFFFFFFF, left + 2, top + 33, right - 2, top + 33);
	core->drawLine(0xFFECD0, 0xFFFFFFFF, left + 2, top + _textHeight + 32, right - 2, top + _textHeight + 32);
	core->drawLine(0xEFC8A0, 0xFFFFFFFF, left + 2, top + _textHeight + 33, right - 2, top + _textHeight + 33);
	core->drawLine(0xFFECD0, 0xFFFFFFFF, left + 2, top + 32, left + 2, top + _textHeight + 32);
	core->drawLine(0xEFC8A0, 0xFFFFFFFF, left + 3, top + 32, left + 3, top + _textHeight + 32);
	core->drawLine(0xFFECD0, 0xFFFFFFFF, right - 3, top + 32, right - 3, top + _textHeight + 32);
	core->drawLine(0xEFC8A0, 0xFFFFFFFF, right - 2, top + 32, right - 2, top + _textHeight + 32);

	_shown = true;
}

} // End of namespace AniGames

} // End of namespace NGI
