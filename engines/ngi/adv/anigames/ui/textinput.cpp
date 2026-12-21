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


#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/textinput.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

const uint kFill[3] = {12827779, 12827779, 15720651};
const uint kTopLeft[3] = {0, 0, 0};
const uint kBottomRight[3] = {15790320, 15790320, 15790320};
const uint kTextColor[3] = {0, 0, 33808};
const char *const kAllowed = " .,-()/@";

// IsCharAlphaA of the code page 1251
bool isAlpha(byte c) {
	if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c >= 0xC0)
		return true;

	// the letters of the code page between 0x80 and 0xBF
	static const byte kLetters[] = {
		0x80, 0x81, 0x83, 0x8A, 0x8C, 0x8D, 0x8E, 0x8F, 0x90, 0x9A, 0x9C, 0x9D, 0x9E, 0x9F, 0xA1, 0xA2,
		0xA3, 0xA5, 0xA8, 0xAA, 0xAF, 0xB2, 0xB3, 0xB4, 0xB8, 0xBA, 0xBC, 0xBD, 0xBE, 0xBF
	};

	for (uint i = 0; i < ARRAYSIZE(kLetters); i++) {
		if (kLetters[i] == c)
			return true;
	}

	return false;
}

// IsCharAlphaNumericA
bool isAlphaNumeric(byte c) {
	return (c >= '0' && c <= '9') || isAlpha(c);
}

}

// TextInput_ctor (409C20)
TextInput::TextInput(Control *parent, const Area &area, const char *tooltipKey, const char *textKey) : Widget(parent, area, tooltipKey, textKey, false), _caret(this, 0.5f) {
	_area._bottom = _area._top + 30;
	_font = ui()->resources().getFont(0);
}

// the thunk at 40A380
void TextInput::tick() {
	if (_editing)
		_caret.tick();

	Control::tick();
}

void TextInput::endEdit(int code) {
	_editing = false;
	_caretPos = -1;
	ui()->dispatcher().setCapture(nullptr);
	notifyParent(code);
	_dirty = true;
}

// TextInput_beginEdit (40A000)
void TextInput::beginEdit() {
	_editing = true;
	_caretPos = _text.size();
	ui()->dispatcher().setCapture(this);
	_dirty = true;
	_caret.reset();
}

// TextInput_onLButtonDown (409F60)
bool TextInput::onLeftDown(const MouseEvent &event) {
	if (!_enabled)
		return false;

	if (_editing) {
		endEdit(0);

		return true;
	}

	if (!hitTest(event._x, event._y))
		return false;

	beginEdit();

	return true;
}

// TextInput_onRButtonDown (40A370)
bool TextInput::onRightDown(const MouseEvent &event) {
	return _editing;
}

// TextInput_onChar (40A040)
bool TextInput::onChar(const KeyEvent &event) {
	if (!_editing)
		return false;

	const byte c = event._wParam;
	bool take;

	if (_numeric)
		take = isAlphaNumeric(c) && !isAlpha(c);
	else
		take = isAlphaNumeric(c) || (c && strchr(kAllowed, c));

	if (!take)
		return true;

	Screen &screen = ui()->screen();

	if (_font->_info._header12 + screen.textWidth(_font, _text.c_str()) + _area._left + 16 >= _area._right)
		return true;

	if (_maxLength != -1 && static_cast<int>(_text.size()) >= _maxLength)
		return true;

	// crash guard: the original throws for a caret behind the text
	if (_caretPos < 0 || _caretPos > static_cast<int>(_text.size()))
		return true;

	_text.insertChar(c, _caretPos);
	_caretPos++;
	_dirty = true;
	_caret.reset();

	return true;
}

// TextInput_onKeyDown (40A160)
bool TextInput::onKeyDown(const KeyEvent &event) {
	if (!_editing)
		return false;

	const int length = _text.size();

	switch (event._wParam) {
	case 8:
		if (_caretPos <= 0 || _caretPos > length)
			return true;

		_text.deleteChar(_caretPos - 1);
		_caretPos--;
		break;

	case 13:
		endEdit(1);

		return true;

	case 27:
		endEdit(0);

		return true;

	case 0x23:
		_caretPos = length;
		break;

	case 0x24:
		_caretPos = 0;
		break;

	case 0x25:
		if (_caretPos <= 0)
			return true;

		_caretPos--;
		break;

	case 0x27:
		if (_caretPos >= length)
			return true;

		_caretPos++;
		break;

	case 0x2E:
		if (_caretPos >= length)
			return true;

		_text.deleteChar(_caretPos);
		break;

	default:
		return false;
	}

	_dirty = true;
	_caret.reset();

	return true;
}

// TextInput_paint (409DA0)
void TextInput::paint() {
	Screen &screen = ui()->screen();
	const int s = _enabled ? (_editing ? 1 : 0) : 2;
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right - 1;
	const int bottom = _area._bottom - 1;

	screen.line(kTopLeft[s], left, top, right, top);
	screen.line(kTopLeft[s], left, top + 1, left, bottom - 1);
	screen.line(kBottomRight[s], left, bottom, right, bottom);
	screen.line(kBottomRight[s], right, top + 1, right, bottom - 1);
	screen.rectangle(kFill[s], left + 1, top + 1, right - 1, bottom - 1);

	int x;

	if (_align == 0)
		x = left + 8;
	else if (_align == 1)
		x = right - screen.textWidth(_font, _text.c_str()) - 8;
	else
		x = (right + left - screen.textWidth(_font, _text.c_str())) / 2;

	const int y = (top + bottom - _font->_info._height) / 2;

	_font->_info._color = kTextColor[s];
	screen.text(_font, _text.c_str(), x, y + 1);

	if (_editing) {
		const Common::String head = _text.substr(0, _caretPos);
		const int width = screen.textWidth(_font, head.c_str());

		_caret.draw(x + _font->_info._spacing + width, y + _font->_info._height);
	}

	Control::paint();
}

} // End of namespace AniGames

} // End of namespace NGI
