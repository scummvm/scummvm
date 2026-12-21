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
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

// Label_ctor (40DF70)
Label::Label(Control *parent, const char *text) : Control(parent, text) {
	_font = ui()->resources().getFont(0);
}

// AutoLabel_ctor (40E110)
AutoLabel::AutoLabel(Control *parent, const char *text, MinWidthSink *menu) : Label(parent, text) {
	_font = ui()->resources().getFont(1);

	if (menu)
		menu->setMinWidth(ui()->screen().textWidth(_font, _text.c_str()) + 16);
	else
		warning("STUB/untested: ListMenu_setMinWidth (parent menu)");
}

// Label_paint (40E050)
void Label::paint() {
	Screen &screen = ui()->screen();
	const int y = (_area._top + _area._bottom - _font->_info._height - 1) / 2;
	int x;

	if (_align == kLeft)
		x = _area._left + 8;
	else if (_align == kRight)
		x = _area._right - screen.textWidth(_font, _text.c_str()) - 8;
	else
		x = (_area._left + _area._right - screen.textWidth(_font, _text.c_str())) / 2;

	_font->_info._color = _color;
	screen.text(_font, _text.c_str(), x, y + 2);

	Control::paint();
}

} // End of namespace AniGames

} // End of namespace NGI
