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
#include "ngi/adv/anigames/ui/tabbar.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

// TextItem_ctor (40F030)
TextItem::TextItem(FontData *font, const char *text) : _text(text), _font(font) {
}

// TextItem_getHeight (40F1B0)
int TextItem::width() {
	return ui()->screen().textWidth(_font, _text.c_str());
}

// TextItem_draw (40F1C0)
void TextItem::draw(int x, int y, int frame) {
	ui()->screen().text(_font, _text.c_str(), x, y);
}

// ImageItem_ctor (40F1F0)
ImageItem::ImageItem(Picture *picture, int frameHeight) : _picture(picture), _frameHeight(frameHeight) {
}

int ImageItem::width() {
	return _picture->width();
}

// ImageItem_draw (40F260)
void ImageItem::draw(int x, int y, int frame) {
	Screen &screen = ui()->screen();

	_picture->setOriginX(x);
	_stripTop = y - 8;
	screen.pushClipY(y - 8, _frameHeight + y - 8 - 1);
	_picture->setOriginY(_stripTop - frame * _frameHeight);
	screen.putPicture(_picture);
	screen.popClipY();
}

// TabBar_ctor (40C380)
TabBar::TabBar(Control *parent) : Widget(parent, Area(), nullptr, nullptr, false) {
	_selectedRight = ui()->resources().getImage(45);
	_selectedLeft = ui()->resources().getImage(46);
	_idleRight = ui()->resources().getImage(47);
	_idleLeft = ui()->resources().getImage(48);
	_font = ui()->resources().getFont(1);

	const int top = parent->area()._top;
	const int left = parent->area()._left + 11;

	_area = Area(left, top + 11, left, top + 50);
}

// the code at 40C5D0
TabBar::~TabBar() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

int TabBar::tabWidth(uint index) const {
	return _items[index]->width() + 2 * _selectedLeft->width() + 14;
}

int TabBar::addItem(TabItem *item) {
	_items.push_back(item);
	_area._right += tabWidth(_items.size() - 1);
	_last = _items.size() - 1;

	return _last;
}

// TabBar_addTextTab (40C930)
int TabBar::addTextTab(const char *textKey) {
	return addItem(new TextItem(_font, ui()->resources().getText(textKey).c_str()));
}

// TabBar_addImageTab (40CA70)
int TabBar::addImageTab(int image, int frameHeight) {
	return addItem(new ImageItem(ui()->resources().getImage(image), frameHeight));
}

// TabBar_setCurrent (40CBB0)
bool TabBar::setCurrent(int index) {
	if (_current == index)
		return false;

	_current = index;
	_dirty = true;
	notifyParent(index);

	return true;
}

// TabBar_hitTab (40CBE0)
int TabBar::hitTab(const MouseEvent &event) const {
	int x = _area._left;

	for (uint i = 0; i < _items.size(); i++) {
		const int width = tabWidth(i);

		if (event._x >= x && event._x <= x + width)
			return i;

		x += width;
	}

	return 0;
}

// TabBar_onLButtonDown (40C8D0)
bool TabBar::onLeftDown(const MouseEvent &event) {
	if (!_enabled || !hitTest(event._x, event._y))
		return false;

	const int tab = hitTab(event);

	if (_current != tab) {
		_current = tab;
		_dirty = true;
		notifyParent(tab);
		ui()->playSound(16, true);
	}

	return true;
}

// TabBar_paint (40C6A0)
void TabBar::paint() {
	Screen &screen = ui()->screen();
	int x = _area._left;
	const int top = _area._top;
	const int cap = _selectedLeft->width();

	_font->_info._color = 0;

	for (uint i = 0; i < _items.size(); i++) {
		const bool selected = static_cast<int>(i) == _current;
		Picture *left = selected ? _selectedLeft : _idleLeft;
		Picture *right = selected ? _selectedRight : _idleRight;
		const int width = _items[i]->width();
		const int y = selected ? top : top + 4;

		screen.rectangle(16769471, x + 2, top + 2, x + width + 2 * cap + 16, top + 13);
		screen.rectangle(selected ? 16769471 : 8866561, x + 2, top + 37, width + 2 * cap + x + 15, top + 38);

		left->setOrigin(x, y);
		screen.putPicture(left);

		const int edge = cap + width + x + 16;

		right->setOrigin(edge, y);
		screen.putPicture(right);

		if (!selected) {
			screen.rectangle(8866561, cap + x, y, edge, y + 1);
			screen.rectangle(16769471, x + 3, top + 39, x + 12, top + 42);
		}

		screen.rectangle(selected ? 16769471 : 14270371, cap + x, y + 2, edge, top + 36);
		_items[i]->draw(cap + x + 9, y + 10, !selected);

		x += width + 2 * cap + 14;
	}

	screen.rectangle(8866561, x, top + 37, _parent->area()._right - 13, top + 38);

	Control::paint();
}

} // End of namespace AniGames

} // End of namespace NGI
