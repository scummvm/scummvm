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
#include "ngi/adv/anigames/ui/tooltip.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kBackground = 6250335,
	kBorder = 9868950,
	kTextColor = 0xFFFF,
	kRightLimit = 1016,
	kBottomLimit = 760
};

}

// Tooltip_ctor (40E220)
Tooltip::Tooltip() {
	_visible = false;
	_font = ui()->resources().getFont(4);
}

// Tooltip_setTarget (40E3D0)
void Tooltip::setTarget(Control *target) {
	if (_target == target)
		return;

	if (_target)
		hide();

	_target = target;
}

// Tooltip_onMouse (40E3F0)
void Tooltip::clearTarget() {
	if (_target) {
		hide();
		_target = nullptr;
	}
}

void Tooltip::onHide() {
	ui()->app().redrawMain();
}

// Tooltip_layout (40E410)
void Tooltip::layout() {
	_lines.clear();
	splitText(_target->tooltipText(), "\n", _lines);

	int width = 0;
	int height = 0;

	for (uint i = 0; i < _lines.size(); i++) {
		width = MAX(width, ui()->screen().textWidth(_font, _lines[i].c_str()));
		height += _font->_info._height + 1;
	}

	width += 15;
	height += 11;

	int x = ui()->dispatcher().mouseX();
	int y = ui()->dispatcher().mouseY();

	if (x + width >= kRightLimit)
		x = x - width - 1;

	if (y + height + 20 >= kBottomLimit)
		y = y - height - 1;
	else
		y = y + 20;

	_area = Area(x, y, x + width, y + height);
}

// Tooltip_tick (40E5F0)
void Tooltip::tick() {
	if (_target) {
		if (_target->hitTest(ui()->dispatcher().mouseX(), ui()->dispatcher().mouseY())) {
			if (!_visible && ui()->dispatcher().secondsSinceMouse() > ui()->dispatcher().tooltipDelay()) {
				layout();
				show();
			}
		} else {
			hide();
			_target = nullptr;
		}
	}

	redraw();
}

// Tooltip_paint (40E4F0)
void Tooltip::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;

	screen.rectangle(kBackground, left, top, right, bottom);
	screen.setScan(true);
	screen.line(kBorder, left, top, right, top);
	screen.line(kBorder, left, bottom, right, bottom);
	screen.line(kBorder, left, top, left, bottom);
	screen.line(kBorder, right, top, right, bottom);
	_font->_info._color = kTextColor;
	drawLines(screen, _font, left + 9, 0, top + 6, _font->_info._height + 1, _lines);
	screen.setScan(false);

	Control::paint();
}

} // End of namespace AniGames

} // End of namespace NGI
