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


#ifndef NGI_ANIGAMES_UI_BOX_H
#define NGI_ANIGAMES_UI_BOX_H

#include "ngi/adv/anigames/ui/control.h"
#include "ngi/adv/anigames/ui/text.h"

namespace NGI {

namespace AniGames {

struct Picture;

// A box with a text of one line or of wrapped lines (TextBox_ctor 40BC10, vtable 46D380)
class TextBox : public Widget {
public:
	TextBox(Control *parent, const Area &area, const char *textKey);

	// TextBox_paint (40BE70)
	void paint() override;
	// slot 12, TextBox_wrapText (40C050): a text of wrapped lines becomes the list of lines
	void onTextChanged() override;

	// the code at 40C130: another line of a wrapped text
	void addLine(const Common::String &line);

	// 0 starts at the left, 1 ends at the right, else the text is centred
	void setAlign(int align) { _align = align; }
	void setTextColor(uint color) { _textColor = color; }
	void setBackground(bool on, uint color) {
		_background = on;
		_backgroundColor = color;
	}
	void setShadow(bool on, uint color) {
		_shadow = on;
		_shadowColor = color;
	}
	void setMultiline(bool on) { _multiline = on; }
	void setVCenter(bool on) { _vcenter = on; }
	void setPadding(int left, int top, int right, int bottom) {
		_padLeft = left;
		_padTop = top;
		_padRight = right;
		_padBottom = bottom;
	}
	void setLineGap(int gap) { _lineGap = gap; }
	void setFont(FontData *font) { _font = font; }
	const TextLines &lines() const { return _lines; }
	int textHeight() const { return _textHeight; }

protected:
	// TextBox_drawSingleLine (40BED0), TextBox_drawLines (40BFE0)
	void drawSingleLine();
	void drawWrapped();
	void updateHeight();

	int _align = 0;
	uint _textColor = 60847;
	uint _backgroundColor = 16769471;
	uint _shadowColor = 39882;
	bool _background = false;
	bool _multiline = false;
	bool _shadow = false;
	bool _vcenter = false;
	TextLines _lines;
	int _padLeft = 0;
	int _padTop = 0;
	int _padRight = 0;
	int _padBottom = 0;
	int _lineGap = 2;
	int _textHeight = 0;
};

// A text box with a bevel (BevelBox_ctor 40B800, vtable 46D2D0)
class BevelBox : public TextBox {
public:
	BevelBox(Control *parent, const Area &area);

	// BevelBox_paint (40B880)
	void paint() override;
};

// A text box that is a link (LinkTextBox_ctor 40CF40, vtable 46D460)
class LinkTextBox : public TextBox {
public:
	LinkTextBox(Control *parent, const Area &area, const char *textKey);

	// LinkTextBox_paint (40D100)
	void paint() override;
	// LinkTextBox_onLButtonDown (40D130), LinkTextBox_onLButtonUp (40D170)
	bool onLeftDown(const MouseEvent &event) override;
	bool onLeftUp(const MouseEvent &event) override;
	// slot 15, LinkTextBox_setHot (40D1E0): the pointer is over the link
	void onHoverChanged() override;

	const Common::String &link() const { return _link; }
	void setLink(const Common::String &link) { _link = link; }

private:
	bool _pressed = false;
	Common::String _link;
};

// A picture of the table or of a file on a field (PictureBox_ctor 40B9A0, vtable 46D310)
class PictureBox : public Control {
public:
	PictureBox(Control *parent, const Area &area);
	// PictureBox_dtor (40BA00)
	~PictureBox() override;

	// PictureBox_paint (40BAC0)
	void paint() override;

	// PictureBox_setPicture (40BB20), PictureBox_setPictureByName (40BB80)
	void setPicture(int image);
	void setPictureByName(const char *file, const char *palette);
	void setBackground(bool on, uint color) {
		_background = on;
		_backgroundColor = color;
		_dirty = true;
	}
	Picture *picture() const { return _picture; }

private:
	void releasePicture();

	int _image = -1;
	Picture *_picture = nullptr;
	uint _backgroundColor = 16769471;
	bool _background = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
