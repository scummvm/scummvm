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


#ifndef NGI_ANIGAMES_UI_TEXTINPUT_H
#define NGI_ANIGAMES_UI_TEXTINPUT_H

#include "ngi/adv/anigames/ui/button.h"

namespace NGI {

namespace AniGames {

// A line of text that the player edits (TextInput_ctor 409C20, vtable 46CF68, caret at +88)
class TextInput : public Widget {
public:
	TextInput(Control *parent, const Area &area, const char *tooltipKey, const char *textKey);

	// slot 0, the thunk at 40A380: the caret blinks while the line is edited
	void tick() override;
	// TextInput_paint (409DA0)
	void paint() override;
	// TextInput_onLButtonDown (409F60), TextInput_onRButtonDown (40A370)
	bool onLeftDown(const MouseEvent &event) override;
	bool onRightDown(const MouseEvent &event) override;
	// TextInput_onChar (40A040), TextInput_onKeyDown (40A160)
	bool onChar(const KeyEvent &event) override;
	bool onKeyDown(const KeyEvent &event) override;

	// TextInput_beginEdit (40A000)
	void beginEdit();

	bool editing() const { return _editing; }
	int caretPos() const { return _caretPos; }
	// 0 starts at the left, 1 ends at the right, else the line is centred
	void setAlign(int align) { _align = align; }
	// only digits are taken
	void setNumeric(bool numeric) { _numeric = numeric; }
	void setMaxLength(int length) { _maxLength = length; }

private:
	// the caret asks for a redraw when it changes (TextInput_nullsub 40A3A0)
	class Caret : public BlinkCaret {
	public:
		Caret(TextInput *input, float period) : BlinkCaret(period), _input(input) {}

		void onToggle() override { _input->_dirty = true; }

	private:
		TextInput *_input;
	};

	// the end of the edit: the capture goes, the parent hears the code
	void endEdit(int code);

	Caret _caret;
	int _align = 0;
	bool _editing = false;
	bool _numeric = false;
	int _maxLength = -1;
	int _caretPos = -1;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
