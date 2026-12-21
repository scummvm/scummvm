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
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/speechwin.h"

namespace NGI {

namespace AniGames {

namespace {

// dword_100992AC, dword_100992B0 (10014220): the place of the name inside the frame
const int kTitleX = 17;
const int kTitleY = 10;

// the scene of the pictures of the windows
const uint16 kWindowScene = 77;

enum {
	kCloseButton = 297,
	kClosePressed = 298
};

// the colours of the texts are the 565 words of the screen
const uint32 kTitleColor = 41730;
const uint32 kBlack = 0;
const uint32 kHoveredColor = 31;
const uint32 kHoveredLine = 255;

// three lines of the font for every line of the text, in halves
int lineSpace(const TextFont *font, uint lines) {
	return 3 * lines * font->height() / 2;
}

} // End of anonymous namespace

// SpeechWin_ctor (10014250): the box is the one of the globals dword_1009929C..A8, they are empty
SpeechWin::SpeechWin(GameSystem *system) : AniWin(system) {
	_comic = system->font(kFontComic);
	_thin = system->font(kFontThin);
	_compact = system->font(kFontCompact);

	for (uint i = 0; i < kMaxVariants; i++)
		_order[i] = i;
}

// SpeechWin_dtor (10014550)
SpeechWin::~SpeechWin() {
}

void SpeechWin::setMaxBox(int left, int top, int right, int bottom) {
	_maxBoxSet = true;
	_maxBox = Common::Rect(left, top, right, bottom);
}

void SpeechWin::setPicture(int id, const char *title) {
	AniWin::setPicture(id);
	_title = title;
}

void SpeechWin::resetVariants() {
	for (uint i = 0; i < kMaxVariants; i++) {
		_variants[i].clear();
		_order[i] = i;
	}

	_variantCount = 0;
	_y = _compact->height();
}

void SpeechWin::clearVariants() {
	resetVariants();
}

void SpeechWin::loadText(const char *text) {
	_lines.clear();
	resetVariants();

	if (!text || !*text) {
		warning("Can't load text");
		text = "Hi";
	}

	_lineCount = wrapText(*_thin, text, _maxBox.right - _maxBox.left - 40, _lines);
	_textHeight = _thin->height() / 2 + lineSpace(_thin, _lineCount);
}

void SpeechWin::addVariant(const char *text) {
	if (_variantCount == kMaxVariants)
		error("Out of variants num");

	const uint lines = wrapText(*_compact, text, _maxBox.right - _maxBox.left - 40, _variants[_variantCount]);
	const int height = _compact->height() + lineSpace(_compact, lines);

	_variantRects[_variantCount] = Common::Rect(_maxBox.left + 20, _y, _maxBox.right - 20, _y + height);
	_y += height;
	_variantCount++;
}

void SpeechWin::layout() {
	if (static_cast<uint>(_y + _textHeight) > static_cast<uint>(_maxBox.bottom - _maxBox.top))
		error("Out of box size");

	const int margin = static_cast<uint>(_maxBox.bottom - _maxBox.top - _textHeight - _y) >> 1;

	construct(_maxBox.left, _maxBox.top + margin, _maxBox.right - _maxBox.left, _textHeight, _y);

	const int shift = _textHeight + margin + _maxBox.top + 32;

	for (uint i = 0; i < _variantCount; i++) {
		_variantRects[i].top += shift;
		_variantRects[i].bottom += shift;
	}

	const int textTop = _maxBox.top + margin + 32;

	_textRect = Common::Rect(_maxBox.left + 20, textTop, _maxBox.right - 20, textTop + _textHeight);

	const Dims button = _closeButton->getFullSize();
	const int x = _rect.right - 40;
	const int y = _rect.bottom - 40;

	_closeRect = Common::Rect(x, y, x + button.x, y + button.y);
}

void SpeechWin::pulse() {
	if (!_maxBoxSet)
		error("Max box not seted");

	Core *core = _system->core();

	show();

	_comic->_info._color = kTitleColor;
	core->drawText(&_comic->_info, _title.c_str(), _rect.left + kTitleX, _rect.top + kTitleY);

	_thin->_info._color = kBlack;
	drawTextLines(core, *_thin, _lines, _textRect, 0, 0);

	_compact->_leftAlign = true;

	for (uint i = 0; i < _variantCount; i++) {
		if (i + 1 == _hovered) {
			_compact->_info._color = kHoveredColor;
			_compact->_underline = true;
			_compact->_underlineColor = kHoveredLine;
		} else {
			_compact->_info._color = kBlack;
		}

		drawTextLines(core, *_compact, _variants[i], _variantRects[i], 0, 0);
		_compact->_underline = false;
		_compact->_underlineColor = 0;
	}

	_compact->_leftAlign = false;
}

void SpeechWin::processCursor(const Common::Point &point) {
	_hovered = 0;

	for (uint i = 0; i < _variantCount; i++) {
		if (_variantRects[i].contains(point))
			_hovered = i + 1;
	}
}

void SpeechWin::processPress(const Common::Point &point) {
	if (!_shown || !_constructed || !_maxBoxSet)
		return;

	if (_closeRect.contains(point) && _closeButton->_id == kCloseButton)
		_closeButton = _system->pictureObject(kClosePressed, kWindowScene);
}

bool SpeechWin::processRelease(const Common::Point &point) {
	if (!_shown || !_constructed || !_maxBoxSet)
		return false;

	const bool pressed = _closeRect.contains(point) && _closeButton->_id == kClosePressed;

	_closeButton = _system->pictureObject(kCloseButton, kWindowScene);

	return pressed;
}

void SpeechWin::shuffleVariants(uint count) {
	// the original divides by the count and writes past the array without a test
	if (!count || count > kMaxVariants)
		return;

	for (int i = 0; i < 20; i++) {
		const uint first = Barmalei::randomNumber() % count;
		const uint second = Barmalei::randomNumber() % count;

		SWAP(_order[first], _order[second]);
	}
}

} // End of namespace AniGames

} // End of namespace NGI
