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


#ifndef NGI_ANIGAMES_UI_LIST_H
#define NGI_ANIGAMES_UI_LIST_H

#include "common/array.h"

#include "ngi/adv/anigames/ui/control.h"
#include "ngi/adv/anigames/ui/text.h"

namespace NGI {

namespace AniGames {

// The children as rows, a part shown, one selected (ScrollList_ctor 40D250, vtable 46D4D0)
class ScrollList : public Widget {
public:
	ScrollList(Control *parent, const Area &area, const char *tooltipKey);
	// the code at 40D2F0: the children go
	~ScrollList() override;

	// ScrollList_paint (40D3B0)
	void paint() override;
	// ScrollList_onKeyDown (40D770), ScrollList_onMouseWheel (40D8E0)
	bool onKeyDown(const KeyEvent &event) override;
	bool onMouseWheel(const MouseEvent &event) override;
	// slots 13 and 14: the last row follows the count of the children
	void onChildAdded(Control *child) override;
	void onChildRemoved() override;

	// ScrollList_clear (40D580)
	void clear();
	// ScrollList_visibleCount (40D5B0)
	int visibleCount() const;
	// ScrollList_select 40D5E0, _scrollTo 40D640, _rowAt 40D6F0, _setTop 40D710
	void select(int row);
	void scrollTo(int row);
	int rowAt(const MouseEvent &event) const;
	void setTop(int row);
	// the code at 40DA10: a divider after the last one
	void addDivider(int offset);
	// ScrollList_getItem (40DB20): the x of a divider
	int divider(uint index) const { return _dividers[index]; }

	int selected() const { return _selected; }
	int top() const { return _top; }
	int rowSize() const { return _rowSize; }
	void setRowSize(int size) { _rowSize = size; }
	void setVertical(bool vertical) { _vertical = vertical; }
	void setStretch(bool stretch) { _stretch = stretch; }
	void setStriped(bool striped) { _striped = striped; }
	void setKeys(bool keys) { _keys = keys; }
	void setWheel(bool wheel) { _wheel = wheel; }
	void setBackground(bool on, uint color) {
		_background = on;
		_backgroundColor = color;
	}

protected:
	// the selection as the keys and the wheel make it: only an enabled row is taken
	void pick(int row);
	// the enabled row next to the selection, none for the same one
	int stepFrom(int row, int direction) const;

	int _min = 0;
	int _max = 0;
	int _top = 0;
	int _selected = -1;
	int _rowSize = 30;
	bool _vertical = true;
	bool _stretch = true;
	bool _striped = false;
	bool _keys = false;
	bool _wheel = false;
	bool _background = false;
	Common::Array<int> _dividers;
	uint _backgroundColor = 0;
};

// A list that tells its parent which row was picked (ItemList_ctor 409B80, vtable 46CEB8)
class ItemList : public ScrollList {
public:
	ItemList(Control *parent, const Area &area, const char *tooltipKey);

	// ItemList_slot11 (409BF0)
	void onCommand(Control *child, int code) override;
};

// A list with lines between the rows (StripedList_ctor 40A9A0, vtable 46D110)
class StripedList : public ScrollList {
public:
	StripedList(Control *parent, const Area &area, const char *tooltipKey);

	// StripedList_paint (40AA10), StripedList_onLButtonDown (40AC10)
	void paint() override;
	bool onLeftDown(const MouseEvent &event) override;
};

// The titles over the columns of a list (ListBox_ctor 40F310, vtable 46D6F8)
class ListBox : public Control {
public:
	ListBox(Control *parent, ScrollList *columns);

	// ListBox_paint (40F4B0)
	void paint() override;

	// String_fromCStr (40F540): another title
	void addTitle(const char *title) { _titles.push_back(title); }

private:
	ScrollList *_columns;
	TextLines _titles;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
