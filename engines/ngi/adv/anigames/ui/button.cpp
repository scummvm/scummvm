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
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

// Button_ctor (408480)
Button::Button(Control *parent, const Area &area, const char *tooltipKey, const char *textKey) : Widget(parent, area, tooltipKey, textKey, false) {
}

// Button_setPicture (408680)
void Button::setPicture(int image, int frameHeight) {
	_picture = ui()->resources().getImage(image);
	_frameHeight = frameHeight;
	_area._bottom = _area._top + frameHeight + 4;
}

// Button_getState (408580)
int Button::state() const {
	if (_enabled)
		return _pressed ? kPressed : kNormal;

	return kDisabled;
}

// Button_paint (408510)
void Button::paint() {
	Screen &screen = ui()->screen();

	_picture->setOriginX(_area._left);
	_stripTop = _area._top;

	const int frame = state();

	screen.pushClipY(_stripTop, _frameHeight + _stripTop - 1);
	_picture->setOriginY(_stripTop - frame * _frameHeight);
	screen.putPicture(_picture);
	screen.popClipY();

	Control::paint();
}

// Button_onLButtonDown (4085A0)
bool Button::onLeftDown(const MouseEvent &event) {
	if (!_enabled || !hitTest(event._x, event._y))
		return false;

	ui()->dispatcher().setCapture(this);

	if (!_pressed) {
		_pressed = true;
		onPress();
		ui()->playSound(16, true);
		_dirty = true;
	}

	return true;
}

// Button_onLButtonUp (408610)
bool Button::onLeftUp(const MouseEvent &event) {
	if (static_cast<InputListener *>(this) != event._capture)
		return false;

	ui()->dispatcher().setCapture(nullptr);

	if (_pressed) {
		_pressed = false;
		onRelease();
		_dirty = true;
	}

	if (hitTest(event._x, event._y)) {
		onClick();
		notifyParent(0);
	}

	return true;
}

// ToggleButton_ctor (4086F0)
ToggleButton::ToggleButton(Control *parent, const Area &area, const char *tooltipKey, const char *textKey) : Button(parent, area, tooltipKey, textKey) {
}

// ToggleButton_getState (408770)
int ToggleButton::state() const {
	if (!_enabled)
		return kDisabled;

	if (_pressed)
		return !_on;

	return _on;
}

// ToggleButton_setState (4087A0)
void ToggleButton::setState(bool on) {
	if (_on != on) {
		_on = on;
		_dirty = true;
	}
}

// ToggleButton_toggle (4087C0)
void ToggleButton::onClick() {
	_on = !_on;
	_dirty = true;
}

namespace {

const uint kFrameHigh[3] = {11301418, 11301418, 10588799};
const uint kFrameBorder[3] = {9722386, 9722386, 9338732};
const uint kFrameFace[3] = {15704127, 15177792, 12890008};
const uint kImageTextColor[3] = {31168, 31168, 33808};
const uint kBoxFill[3] = {16777215, 16771271, 14735567};
const uint kBoxTop[3] = {0, 0, 0};
const uint kBoxBottom[3] = {15790320, 15790320, 14406346};

}

// FramedButton_ctor (40A660)
FramedButton::FramedButton(Control *parent, const Area &area, const char *tooltipKey, const char *textKey) : Button(parent, area, tooltipKey, textKey) {
}

// FramedButton_paint (40A6E0)
void FramedButton::paint() {
	Screen &screen = ui()->screen();
	const int s = state();
	const uint outer = kFrameBorder[s];
	const uint inner = kFrameHigh[s];
	const uint face = kFrameFace[s];
	int left = _area._left;
	int top = _area._top;
	int right = _area._right - 1;
	int bottom = _area._bottom - 1;

	if (_pressed) {
		left++;
		top++;
		right++;
		bottom++;
	}

	screen.line(outer, left, top, right, top);
	screen.line(outer, left, bottom, right, bottom);
	screen.line(outer, left, top, left, bottom);
	screen.line(outer, right, top, right, bottom);
	screen.line(inner, left + 1, top + 1, right - 1, top + 1);
	screen.line(inner, left + 1, bottom - 1, right - 1, bottom - 1);
	screen.line(inner, left + 1, top + 1, left + 1, bottom - 1);
	screen.line(inner, right - 1, top + 1, right - 1, bottom - 1);

	if (_pressed) {
		screen.line(_highlight, left - 1, top - 1, right - 1, top - 1);
		screen.line(_highlight, left - 1, top - 1, left - 1, bottom - 1);
	} else {
		screen.line(0, left + 1, bottom + 1, right + 1, bottom + 1);
		screen.line(0, right + 1, top + 1, right + 1, bottom);
	}

	screen.rectangle(face, left + 2, top + 2, right - 2, bottom - 2);
	drawFace(left, top, right, bottom);

	Control::paint();
}

// ImageButton_ctor (4096E0)
ImageButton::ImageButton(Control *parent, const Area &area, const char *tooltipKey, const char *textKey) : FramedButton(parent, area, tooltipKey, textKey) {
	_area._bottom = _area._top + 30;
	_font = ui()->resources().getFont(0);
}

// ImageButton_slot20 (4097F0)
void ImageButton::drawFace(int left, int top, int right, int bottom) {
	Screen &screen = ui()->screen();
	const int s = state();

	if (_text.empty()) {
		if (!_picture)
			return;

		const int width = _picture->width();

		_picture->setOriginX((right + left - width) / 2 + 1);

		const int y = bottom + top - _frameHeight;

		_stripTop = y / 2 + 1;
		screen.pushClipY(y / 2 + 1, _frameHeight + y / 2);
		_picture->setOriginY(_stripTop - s * _frameHeight);
		screen.putPicture(_picture);
		screen.popClipY();
	} else {
		const int width = screen.textWidth(_font, _text.c_str());
		const int height = _font->_info._height;

		_font->_info._color = kImageTextColor[s];
		screen.text(_font, _text.c_str(), (right + left - width) / 2 + 1, (bottom + top - height) / 2 + 1);
	}
}

// ZoomPicButton_ctor (40A8F0)
ZoomPicButton::ZoomPicButton(Control *parent, const Area &area) : ImageButton(parent, area, "tt_zoom_pic", nullptr) {
}

// ZoomPicButton_setPicture (40A960)
void ZoomPicButton::setPicture(Picture *picture) {
	_picture = picture;
	_frameHeight = picture->height();
}

// CheckBox_ctor (409920)
CheckBox::CheckBox(Control *parent, const Area &area, const char *tooltipKey, const char *textKey) : ToggleButton(parent, area, tooltipKey, textKey) {
	Button::setPicture(37, 13);
	_font = ui()->resources().getFont(1);

	const int width = _text.empty() ? 0 : ui()->screen().textWidth(_font, _text.c_str()) + 12;

	_area._bottom = _area._top + 13;
	_area._right = _area._left + width + 13;
}

// CheckBox_paint (409A10)
void CheckBox::paint() {
	Screen &screen = ui()->screen();
	const int s = state();
	const int left = _area._left;
	const int top = _area._top;

	screen.line(kBoxTop[s], left, top, left + 12, top);
	screen.line(kBoxTop[s], left, top + 1, left, top + 11);
	screen.line(kBoxBottom[s], left, top + 12, left + 12, top + 12);
	screen.line(kBoxBottom[s], left + 12, top + 1, left + 12, top + 11);
	screen.rectangle(kBoxFill[s], left + 1, top + 1, left + 11, top + 11);

	if (_on) {
		_picture->setOriginX(left);
		_stripTop = top;
		screen.pushClipY(top, top + _frameHeight - 1);
		_picture->setOriginY(_stripTop - s * _frameHeight);
		screen.putPicture(_picture);
		screen.popClipY();
	}

	_font->_info._color = 0;
	screen.text(_font, _text.c_str(), left + 24, (top + top + 12 - _font->_info._height) / 2 + 1);

	Control::paint();
}

// BlinkCaret_ctor (408800)
BlinkCaret::BlinkCaret(float period) : _period(period) {
}

// BlinkCaret_reset (408900)
void BlinkCaret::reset() {
	_stamp = ui()->app().timer().ticks();
	_shown = true;
}

// BlinkCaret_draw (408870)
void BlinkCaret::draw(int x, int y) {
	if (_shown)
		ui()->screen().rectangle(0, x, y - 3, x + 8, y);
}

// BlinkCaret_tick (4088A0)
void BlinkCaret::tick() {
	const HiResTimer &timer = ui()->app().timer();

	if (timer.secondsSince(_stamp) < _period)
		return;

	_shown = !_shown;
	_stamp = timer.ticks();
	onToggle();
}

} // End of namespace AniGames

} // End of namespace NGI
