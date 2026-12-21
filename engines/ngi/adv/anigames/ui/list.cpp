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
#include "ngi/adv/anigames/ui/list.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

// ScrollList_ctor (40D250)
ScrollList::ScrollList(Control *parent, const Area &area, const char *tooltipKey) : Widget(parent, area, tooltipKey, nullptr, false) {
}

// the code at 40D2F0
ScrollList::~ScrollList() {
	_top = 0;
	_selected = -1;

	while (_firstChild)
		delete _firstChild;

	_dirty = true;
}

// ScrollList_clear (40D580)
void ScrollList::clear() {
	_top = 0;
	_selected = -1;

	while (_firstChild)
		delete _firstChild;

	_dirty = true;
}

// ScrollList_nullsub (40D740)
void ScrollList::onChildAdded(Control *child) {
	_max = _childCount - 1;
}

// ScrollList_dtorThunk (40D750)
void ScrollList::onChildRemoved() {
	_max = MAX(_childCount - 1, 0);
}

// ScrollList_visibleCount (40D5B0)
int ScrollList::visibleCount() const {
	if (_vertical)
		return (_area._bottom - _area._top) / _rowSize;

	return (_area._right - _area._left) / _rowSize;
}

// ScrollList_paint (40D3B0)
void ScrollList::paint() {
	Screen &screen = ui()->screen();

	if (_background)
		screen.rectangle(_backgroundColor, _area._left, _area._top, _area._right, _area._bottom);

	if (_striped) {
		const int rows = (_vertical ? _area._bottom - _area._top : _area._right - _area._left) / _rowSize;

		for (int row = 0; row < rows; row += 2) {
			const int y = _area._top + row * _rowSize;

			screen.rectangle(16632467, _area._left + 3, y + 3, _area._right - 2, _rowSize + y - 1);
		}
	}

	const int first = _top;
	const int visible = visibleCount();
	const int last = _childCount >= first + visible ? first + visible : _childCount;
	int index = 0;

	for (Control *c = _firstChild; c; c = c->nextSibling(), index++) {
		if (index < first || index >= last) {
			c->hide();
		} else {
			int x = _area._left;
			int y = _area._top;

			if (_vertical)
				y += (index - first) * _rowSize;
			else
				x += (index - first) * _rowSize;

			c->show();
			c->move(x, y);

			if (_stretch)
				c->resize(_area._right - _area._left, _rowSize);
		}
	}

	Control::paint();

	for (uint i = 0; i < _dividers.size(); i++)
		screen.rectangle(11173973, _area._left + _dividers[i], _area._top, _area._left + _dividers[i] + 1, _area._bottom);
}

// the select of 40D5E0 as the keys and the wheel do it inline
void ScrollList::pick(int row) {
	if (_selected == row || row >= _childCount)
		return;

	Control *c = child(row);

	// crash guard: the original reads the child without a test
	if (c && c->enabled()) {
		_selected = row;
		_dirty = true;
		scrollTo(row);
		notifyParent(_selected);
	}
}

// ScrollList_select (40D5E0)
void ScrollList::select(int row) {
	pick(CLIP(row, _min, _max));
}

// ScrollList_scrollTo (40D640)
void ScrollList::scrollTo(int row) {
	row = CLIP(row, _min, _max);

	if (row < _top) {
		_top = row;
		_dirty = true;

		return;
	}

	const int visible = visibleCount();

	if (row < _top + visible)
		return;

	const int first = row - visible;

	if (_min > first + 1)
		_top = _min;
	else
		_top = row - visible + 1;

	_dirty = true;
}

// ScrollList_rowAt (40D6F0)
int ScrollList::rowAt(const MouseEvent &event) const {
	return _top + (event._y - _area._top) / _rowSize;
}

// ScrollList_setTop (40D710)
void ScrollList::setTop(int row) {
	row = CLIP(row, _min, _max);

	if (_top != row) {
		_top = row;
		_dirty = true;
	}
}

// the code at 40DA10
void ScrollList::addDivider(int offset) {
	if (!_dividers.empty())
		offset += _dividers.back();

	_dividers.push_back(offset);
}

// the search of the keys and the wheel for an enabled row
int ScrollList::stepFrom(int row, int direction) const {
	if (_childCount <= 0)
		return row;

	for (int i = row + direction; direction < 0 ? i >= _min : i <= _max; i += direction) {
		Control *c = child(i);

		if (c && c->enabled())
			return i;
	}

	return row;
}

// ScrollList_onKeyDown (40D770)
bool ScrollList::onKeyDown(const KeyEvent &event) {
	if (!_enabled || !_keys)
		return false;

	switch (event._wParam) {
	case 0x23:
		pick(CLIP(_childCount - 1, _min, _max));
		return true;

	case 0x24: {
		int row = _min;

		if (row <= 0)
			row = _max >= 0 ? 0 : _max;

		pick(row);

		return true;
	}

	case 0x26:
		select(stepFrom(_selected, -1));
		return true;

	case 0x28:
		select(stepFrom(_selected, 1));
		return true;

	default:
		return false;
	}
}

// ScrollList_onMouseWheel (40D8E0)
bool ScrollList::onMouseWheel(const MouseEvent &event) {
	if (!_enabled || !_wheel)
		return false;

	const int delta = static_cast<int16>(event._wParam >> 16);

	if (delta > 0) {
		pick(CLIP(stepFrom(_selected, -1), _min, _max));

		return true;
	}

	if (delta < 0) {
		pick(CLIP(stepFrom(_selected, 1), _min, _max));

		return true;
	}

	return false;
}

// ItemList_ctor (409B80)
ItemList::ItemList(Control *parent, const Area &area, const char *tooltipKey) : ScrollList(parent, area, tooltipKey) {
}

// ItemList_slot11 (409BF0)
void ItemList::onCommand(Control *child, int code) {
	notifyParent(child->index());
}

// StripedList_ctor (40A9A0)
StripedList::StripedList(Control *parent, const Area &area, const char *tooltipKey) : ScrollList(parent, area, tooltipKey) {
}

// StripedList_onLButtonDown (40AC10)
bool StripedList::onLeftDown(const MouseEvent &event) {
	if (_enabled && hitTest(event._x, event._y))
		select(rowAt(event));

	return false;
}

// StripedList_paint (40AA10)
void StripedList::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right - 1;
	const int bottom = _area._bottom - 1;
	const int innerBottom = _area._bottom - 2;
	const int innerRight = _area._right - 2;

	screen.line(16773077, left, top, innerRight, top);
	screen.line(16773077, left, innerBottom, innerRight, innerBottom);
	screen.line(16773077, left, top, left, innerBottom);
	screen.line(16773077, innerRight, top, innerRight, innerBottom);
	screen.line(15452323, left + 1, top + 1, right - 2, top + 1);
	screen.line(15452323, left, bottom, right, bottom);
	screen.line(15452323, left + 1, top + 2, left + 1, bottom - 2);
	screen.line(15452323, right, top, right, bottom);
	screen.setScan(true);
	screen.rectangle(16771264, left + 2, top + 2, right - 2, bottom - 2);

	for (int y = top + _rowSize; y < innerBottom; y += _rowSize) {
		screen.line(16773077, left + 1, y, innerRight, y);
		screen.line(15452323, left + 2, y + 1, right - 2, y + 1);
	}

	const int first = _top;
	const int last = _childCount >= first + visibleCount() ? _top + visibleCount() : _childCount;

	if (_selected >= first && _selected < last)
		screen.rectangle(16632467, left + 3, top + _rowSize * (_selected - first) + 3, right - 2, _rowSize + top + _rowSize * (_selected - first) - 1);

	screen.setScan(false);
	ScrollList::paint();
}

// ListBox_ctor (40F310)
ListBox::ListBox(Control *parent, ScrollList *columns) : Control(parent, nullptr), _columns(columns) {
	_font = ui()->resources().getFont(1);
}

// ListBox_paint (40F4B0)
void ListBox::paint() {
	Screen &screen = ui()->screen();
	const int y = _columns->area()._top - _font->_info._height - 4;

	_font->_info._color = 0;

	for (uint i = 0; i < _titles.size(); i++) {
		int x = _columns->area()._left + 10;

		if (i > 0)
			x += _columns->divider(i - 1);

		screen.text(_font, _titles[i].c_str(), x, y);
	}

	Control::paint();
}

} // End of namespace AniGames

} // End of namespace NGI
