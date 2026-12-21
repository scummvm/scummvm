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
#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

// ProgressBar_ctor (40AC70)
ProgressBar::ProgressBar(Control *parent, const Area &area, const char *tooltipKey) : Widget(parent, area, tooltipKey, nullptr, false) {
	_font = ui()->resources().getFont(1);
}

// the code at 40AEA0
void ProgressBar::setColors(uint field, uint bar, uint text) {
	_fieldColor = field;
	_barColor = bar;
	_textColor = text;
	_dirty = true;
}

// ProgressBar_paint (40AD90)
void ProgressBar::paint() {
	Screen &screen = ui()->screen();

	screen.rectangle(_fieldColor, _area._left, _area._top, _area._right, _area._bottom);

	const float shown = _max <= _value ? _max : _value;
	const double range = _max - _min;

	if (range != 0) {
		const int64 filled = static_cast<int64>((shown - _min) / range * (_area._right - _area._left - 4));

		if (filled > 0)
			screen.rectangle(_barColor, _area._left + 2, _area._top + 3, _area._left + filled + 2, _area._bottom - 3);
	}

	if (!_text.empty()) {
		const int width = screen.textWidth(_font, _text.c_str());

		_font->_info._color = _textColor;
		screen.text(_font, _text.c_str(), (_area._right + _area._left - width) / 2, (_area._bottom + _area._top - _font->_info._height) / 2 + 1);
	}

	Control::paint();
}

Slider::Slider(Control *parent, const Area &area, const char *tooltipKey, int maximum) : Widget(parent, area, tooltipKey, nullptr, false), _max(maximum) {
}

// Slider_onLButtonUp (40B6F0)
bool Slider::onLeftUp(const MouseEvent &event) {
	if (static_cast<InputListener *>(this) != event._capture)
		return false;

	ui()->dispatcher().setCapture(nullptr);

	return true;
}

bool Slider::grab(const MouseEvent &event) {
	if (!_enabled || !hitTest(event._x, event._y))
		return false;

	ui()->dispatcher().setCapture(this);

	return true;
}

void Slider::drag(int position, int low, int high, bool clampValue) {
	const int clamped = position < low ? low : (position > high ? high : position);
	const int span = high - low;
	int value = span ? ((clamped - low) * (_max - _min) / span + _step / 2) / _step : 0;

	if (clampValue)
		value = value < _min ? _min : (value > _max ? _max : value);

	if (_value != value) {
		_value = value;
		_dirty = true;
		notifyParent(value);
	}
}

// VSlider_ctor (40AEE0)
VSlider::VSlider(Control *parent, const Area &area, const char *tooltipKey) : Slider(parent, area, tooltipKey, 1) {
	_thumb = ui()->resources().getImage(42);
	ui()->resources().getImage(43);
	ui()->resources().getImage(44);
	_area._right = _area._left + 22;
}

// VSlider_setValue (40B350)
void VSlider::setValue(int value) {
	value = value < _min ? _min : (value > _max ? _max : value);

	if (_value != value) {
		_value = value;
		_dirty = true;
		notifyParent(value);
	}
}

// VSlider_paint (40B070)
void VSlider::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom - 1;
	const int inner = _area._bottom - 2;

	screen.line(15452323, left + 2, top, right - 3, top);
	screen.line(15452323, left + 2, inner, right - 3, inner);
	screen.line(15452323, left + 2, top, left + 2, inner);
	screen.line(15452323, right - 3, top, right - 3, inner);
	screen.rectangle(16632467, left + 3, top + 1, right - 4, bottom - 2);
	screen.line(16773077, right - 2, top, right - 2, bottom);
	screen.line(16773077, left + 2, bottom, right - 2, bottom);

	const int travel = bottom - _thumb->height() - 1;
	int y = top + 1;

	if (_max != _min)
		y += _value * (travel - (top + 1)) / (_max - _min);

	_thumb->setOrigin(left + 1, y);
	screen.putPicture(_thumb);

	Control::paint();
}

void VSlider::dragTo(const MouseEvent &event) {
	const int height = _thumb->height();

	drag(event._y - height / 2, _area._top + 1, _area._bottom - height - 1, true);
}

// VSlider_onLButtonDown (40B1D0)
bool VSlider::onLeftDown(const MouseEvent &event) {
	if (!grab(event))
		return false;

	dragTo(event);

	return true;
}

// VSlider_onMouseMove (40B2A0)
bool VSlider::onMouseMove(const MouseEvent &event) {
	if (static_cast<InputListener *>(this) == event._capture) {
		dragTo(event);

		return true;
	}

	return Widget::onMouseMove(event);
}

// HSlider_ctor (40B3B0)
HSlider::HSlider(Control *parent, const Area &area, const char *tooltipKey) : Slider(parent, area, tooltipKey, 100) {
	_rightEnd = ui()->resources().getImage(38);
	_thumb = ui()->resources().getImage(39);
	_leftTrack = ui()->resources().getImage(40);
	_rightTrack = ui()->resources().getImage(41);
	_area._bottom = _area._top + 58;

	_rightEnd->setOrigin(_area._right - _rightEnd->width() - 9, _area._top);
	_thumb->setOriginY(_area._top + 18);
	_leftTrack->setOrigin(_area._left, _area._top + 32);
	_rightTrack->setOrigin(_area._right - _rightTrack->width(), _area._top + 32);
}

// HSlider_paint (40B530)
void HSlider::paint() {
	Screen &screen = ui()->screen();
	const int top = _area._top;
	const int left = _area._left + 19;
	const int right = _area._right - 20;
	const int mid = top + 38;

	screen.rectangle(16769471, left, top + 18, right, _area._bottom - 1);
	screen.rectangle(0, left, mid, right, mid + 1);
	screen.rectangle(13085064, left, mid + 2, right, mid + 5);
	screen.rectangle(15190440, left, mid + 6, right, mid + 7);
	screen.putPicture(_leftTrack);
	screen.putPicture(_rightTrack);
	screen.putPicture(_rightEnd);

	const int scaled = _value * (_area._right - 1 - _thumb->width() - 19 - left);
	const int span = _max - _min;

	if (span) {
		_thumb->setOriginX(left + scaled / span);
		screen.putPicture(_thumb);
	}

	Control::paint();
}

void HSlider::dragTo(const MouseEvent &event) {
	const int width = _thumb->width();

	drag(event._x - width / 2, _area._left + 19, _area._right - width - 19, false);
}

// HSlider_onLButtonDown (40B630)
bool HSlider::onLeftDown(const MouseEvent &event) {
	if (!grab(event))
		return false;

	dragTo(event);

	return true;
}

// HSlider_onMouseMove (40B720)
bool HSlider::onMouseMove(const MouseEvent &event) {
	if (static_cast<InputListener *>(this) == event._capture) {
		dragTo(event);

		return true;
	}

	return Widget::onMouseMove(event);
}

} // End of namespace AniGames

} // End of namespace NGI
