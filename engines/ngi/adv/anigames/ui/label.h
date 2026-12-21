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


#ifndef NGI_ANIGAMES_UI_LABEL_H
#define NGI_ANIGAMES_UI_LABEL_H

#include "ngi/adv/anigames/ui/control.h"

namespace NGI {

namespace AniGames {

// What a menu takes from the labels it holds (ListMenu_setMinWidth)
class MinWidthSink {
public:
	virtual ~MinWidthSink() {}

	virtual void setMinWidth(int width) = 0;
};

// A line of text, left, right or centred (Label_ctor 40DF70, vtable 46D5B0)
class Label : public Control {
public:
	enum Align {
		kLeft = 0,
		kRight = 1,
		kCenter = 2
	};

	Label(Control *parent, const char *text);

	// Label_paint (40E050)
	void paint() override;

	void setAlign(Align align) { _align = align; }
	void setColor(uint color) { _color = color; }
	void setFont(FontData *font) { _font = font; }

protected:
	int _align = kLeft;
	uint _color = 0;
};

// A label of the font 1 that tells the menu its width (AutoLabel_ctor 40E110, vtable 46D5EC)
class AutoLabel : public Label {
public:
	AutoLabel(Control *parent, const char *text, MinWidthSink *menu);
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
