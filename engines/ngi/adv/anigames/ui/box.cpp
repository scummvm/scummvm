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
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

// TextBox_ctor (40BC10)
TextBox::TextBox(Control *parent, const Area &area, const char *textKey) : Widget(parent, area, nullptr, nullptr, false) {
	_font = ui()->resources().getFont(0);

	if (textKey)
		setText(ui()->resources().getText(textKey).c_str());
}

void TextBox::updateHeight() {
	if (_multiline)
		_textHeight = _lines.size() * (_lineGap + _font->_info._height) - _lineGap;
	else
		_textHeight = _font->_info._height;
}

// TextBox_wrapText (40C050)
void TextBox::onTextChanged() {
	if (_multiline) {
		const int width = _area._right - _padRight - _padLeft - _area._left;

		_lines.clear();
		wrapWords(ui()->screen(), _font, _text, width, _lines);
		_text.clear();
	}

	updateHeight();
}

// the code at 40C130
void TextBox::addLine(const Common::String &line) {
	if (!_multiline)
		return;

	_lines.push_back(line);
	updateHeight();
}

// TextBox_paint (40BE70)
void TextBox::paint() {
	if (_background)
		ui()->screen().rectangle(_backgroundColor, _area._left, _area._top, _area._right, _area._bottom);

	_font->_info._color = _textColor;

	if (_multiline)
		drawWrapped();
	else
		drawSingleLine();

	Control::paint();
}

// TextBox_drawSingleLine (40BED0)
void TextBox::drawSingleLine() {
	if (_text.empty())
		return;

	Screen &screen = ui()->screen();
	const int width = screen.textWidth(_font, _text.c_str());
	int x;
	int y;

	if (_align == 0)
		x = _area._left + _padLeft;
	else if (_align == 1)
		x = _area._right - _padRight - width;
	else
		x = (_area._right + _padLeft + _area._left - _padRight - width) / 2;

	if (_vcenter)
		y = (_area._top + _area._bottom - _font->_info._height) / 2 + 1;
	else
		y = _area._top;

	if (_shadow) {
		const uint color = _font->_info._color;
		const int offset = _font->_shadowOffset;

		_font->_shadowColor = _shadowColor;
		_font->_info._color = _font->_shadowColor;
		screen.text(_font, _text.c_str(), x + offset, y + offset);
		_font->_info._color = color;
	}

	screen.text(_font, _text.c_str(), x, y);
}

// TextBox_drawLines (40BFE0)
void TextBox::drawWrapped() {
	int y;

	if (_vcenter)
		y = (2 * _area._top + _padTop - _padBottom) / 2;
	else
		y = _area._top + _padTop;

	const int width = _align == 2 ? _area._right - _padRight : 0;

	drawLines(ui()->screen(), _font, _area._left + _padLeft, width, y, _lineGap + _font->_info._height, _lines);
}

// BevelBox_ctor (40B800)
BevelBox::BevelBox(Control *parent, const Area &area) : TextBox(parent, area, nullptr) {
	_background = true;
	_backgroundColor = 16771264;
}

// BevelBox_paint (40B880)
void BevelBox::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right - 1;
	const int bottom = _area._bottom - 1;

	TextBox::paint();

	screen.line(16773077, left, top, right - 1, top);
	screen.line(16773077, left, bottom - 1, right - 1, bottom - 1);
	screen.line(16773077, left, top, left, bottom - 1);
	screen.line(16773077, right - 1, top, right - 1, bottom - 1);
	screen.line(15452323, left + 1, top + 1, right - 2, top + 1);
	screen.line(15452323, left, bottom, right, bottom);
	screen.line(15452323, left + 1, top + 2, left + 1, bottom - 2);
	screen.line(15452323, right, top, right, bottom);
}

// LinkTextBox_ctor (40CF40)
LinkTextBox::LinkTextBox(Control *parent, const Area &area, const char *textKey) : TextBox(parent, area, textKey) {
	_background = true;
	_backgroundColor = 16769471;
	_textColor = 255;
	_font = ui()->resources().getFont(1);
}

// LinkTextBox_paint (40D100)
void LinkTextBox::paint() {
	TextBox::paint();

	if (_hover)
		ui()->screen().rectangle(_textColor, _area._left, _area._bottom, _area._right, _area._bottom);
}

// LinkTextBox_onLButtonDown (40D130)
bool LinkTextBox::onLeftDown(const MouseEvent &event) {
	if (!_enabled || !_hover)
		return true;

	if (hitTest(event._x, event._y))
		_pressed = true;

	return true;
}

// LinkTextBox_onLButtonUp (40D170)
bool LinkTextBox::onLeftUp(const MouseEvent &event) {
	if (static_cast<InputListener *>(this) != event._capture)
		return false;

	if (_hover && _pressed) {
		if (hitTest(event._x, event._y)) {
			setHover(false);
			ui()->playSound(16, true);
			notifyParent(0);
		}
	}

	_pressed = false;

	return true;
}

// LinkTextBox_setHot (40D1E0)
void LinkTextBox::onHoverChanged() {
	if (_hover) {
		ui()->dispatcher().setCapture(this);
		ui()->cursors().push(CursorStack::kFinger, true);
	} else {
		ui()->dispatcher().setCapture(nullptr);
		ui()->cursors().pop();
	}

	_dirty = true;
}

// PictureBox_ctor (40B9A0)
PictureBox::PictureBox(Control *parent, const Area &area) : Control(parent, area) {
}

// PictureBox_dtor (40BA00)
PictureBox::~PictureBox() {
	releasePicture();
}

void PictureBox::releasePicture() {
	if (_image == -1)
		delete _picture;
	else
		ui()->resources().releaseImage(_image);

	_picture = nullptr;
}

// PictureBox_setPicture (40BB20)
void PictureBox::setPicture(int image) {
	releasePicture();
	_image = image;
	_picture = ui()->resources().getImage(image);
	_dirty = true;
}

// PictureBox_setPictureByName (40BB80)
void PictureBox::setPictureByName(const char *file, const char *palette) {
	releasePicture();
	_image = -1;
	_picture = ui()->resources().loadPictureByName(file, palette);
	_dirty = true;
}

// PictureBox_paint (40BAC0)
void PictureBox::paint() {
	if (_background)
		ui()->screen().rectangle(_backgroundColor, _area._left, _area._top, _area._right, _area._bottom);

	if (_picture) {
		_picture->setOrigin(_area._left, _area._top);
		ui()->screen().putPicture(_picture);
	}

	Control::paint();
}

} // End of namespace AniGames

} // End of namespace NGI
