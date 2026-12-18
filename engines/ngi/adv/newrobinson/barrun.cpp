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

#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

// Bar_create (402F50): the pictures of BAR.DAT and the context of the bar
bool Bar::create(Game &game) {
	if (_started || (!_loaded && !parse(game, "bar")))
		return false;

	NlLibrary lib(game._barDir.join(_barData));

	if (!lib.isOpen()) {
		warning("Bar::create: cannot open \"%s\"", _barData.c_str());

		return false;
	}

	_ctx.reset(new Vrt(_barLTWH._a, _barLTWH._b, _barLTWH._c, _barLTWH._d, 0));
	_ctx->setBuffer(1);

	_strip = loadPicture(lib, 0);

	if (_strip) {
		_strip->setOrigin(_barLTWH._a, _barLTWH._b);
		_ctx->putNgb(*_strip);
	}

	for (int i = 0; i < 3; i++) {
		_faces[i] = loadPicture(lib, 1 + i);

		if (_faces[i])
			_faces[i]->setOrigin(_characterBox._a, _characterBox._b);
	}

	_textWindow = loadPicture(lib, 4);

	if (_textWindow)
		_textWindow->setOrigin(_textBox._a, _textBox._b);

	int index = 6;

	_invMask = loadPicture(lib, 5);

	if (_invMask)
		_invMask->setOrigin(_invMaskLeft, _invMaskTop);

	for (uint i = 0; i < _items.size(); i++) {
		_items[i]._normal = loadPicture(lib, index);
		_items[i]._highlight = loadPicture(lib, index + 1);
		index += 2;
		_items[i]._cursor = game.loadCursor(_items[i]._name);
	}

	for (uint i = 0; i < _advancedItems.size(); i++)
		_advancedItems[i]._cursor = game.loadCursor(_advancedItems[i]._name);

	game._activeItem = 0;
	game._barFirstItem = 0;

	for (int i = 0; i < 3; i++) {
		_map[i] = loadPicture(lib, index + i);

		if (_map[i])
			_map[i]->setOrigin(_scisorsBox._a, _scisorsBox._b);
	}

	for (int i = 0; i < 2; i++) {
		_menu[i] = loadPicture(lib, index + 3 + i);

		if (_menu[i])
			_menu[i]->setOrigin(_saveBox._a, _saveBox._b);
	}

	for (int i = 0; i < 3; i++) {
		_left[i] = loadPicture(lib, index + 5 + i);

		if (_left[i])
			_left[i]->setOrigin(_leftArrowBox._a, _leftArrowBox._b);
	}

	for (int i = 0; i < 3; i++) {
		_right[i] = loadPicture(lib, index + 8 + i);

		if (_right[i])
			_right[i]->setOrigin(_rightArrowBox._a, _rightArrowBox._b);
	}

	lib.load(index + 11, _font);
	lib.load(index + 12, _palette);

	_started = true;
	_loaded = true;
	_leftState = 0;
	_rightState = 0;
	_mapState = 0;
	_menuState = 0;
	_faceState = 0;
	_scrollDir = 0;
	_scrollStep = 0;
	game._barRedrawFlag = 1;
	_textOffset = 0;
	_textActive = 0;
	_textEnd = game._now;
	_textRedraw = 0;
	_scrollTime = 0;
	_text = "Text Window";

	return true;
}

// Bar_layoutInventory (4044E0)
void Bar::layoutInventory(Game &game) {
	if (game._characters.empty())
		return;

	const Character &person = game.current();
	const int count = person._items.size();

	// auto-accepted crash guard: the count of the items on show is not tested in the original
	const int divisor = _itemsDisplayed - 1;
	const int spacing = divisor ? (_inventoryLTWH._c - _itemWidth * _itemsDisplayed) / divisor + _itemWidth : _itemWidth;

	_scrollSpacing = spacing;

	// auto-accepted crash guard: the size of a step is not tested in the original
	_scrollSteps = _scrollDescret ? spacing / _scrollDescret : 0;

	int x = _inventoryLTWH._a;
	const int y = _inventoryLTWH._b;

	for (uint i = 0; i < _items.size(); i++)
		_items[i]._flag = 0;

	_shown.clear();
	game._barFirstItem = 0;

	for (int j = 0; j < count; j++) {
		const int which = person._items[j];

		// auto-accepted crash guard: the number of the item is not tested in the original
		if (which < 0 || which >= static_cast<int>(_items.size()))
			continue;

		BarItem &master = _items[which];
		BarItem entry = master;

		master._flag = 1;
		entry._x = x;
		entry._y = y;
		_shown.push_back(entry);

		if (master._normal)
			master._normal->setOrigin(x, y);

		if (master._highlight)
			master._highlight->setOrigin(x, y);

		x += spacing;
	}

	if (game._activeItem >= static_cast<int>(_shown.size()))
		game._activeItem = 0;
}

// Bar_update (403BC0)
void Bar::update(Game &game) {
	if (!_started || !_drawBar || !_ctx)
		return;

	if (_textActive || _textRedraw) {
		game._barRedrawFlag = 1;
		_textRedraw = 0;
	}

	if (game._mouseDown && !game._barLocked)
		updateHover(game);

	if (_leftState && !_scrollDir && game._barFirstItem > 0) {
		_scrollDir = 4;
		game._barFirstItem--;
	}

	if (_rightState && !_scrollDir && _itemsDisplayed + game._barFirstItem < static_cast<int>(_shown.size())) {
		_scrollDir = 6;
		game._barFirstItem++;
	}

	if (_scrollDir && _scrollTime < game.timeNow()) {
		_scrollTime = game.timeNow() + 20;

		for (uint i = 0; i < _shown.size(); i++) {
			if (_scrollDir == 6)
				_shown[i]._x -= _scrollDescret;
			else
				_shown[i]._x += _scrollDescret;

			if (_shown[i]._normal)
				_shown[i]._normal->setOrigin(_shown[i]._x, _shown[i]._y);

			if (_shown[i]._highlight)
				_shown[i]._highlight->setOrigin(_shown[i]._x, _shown[i]._y);
		}

		if (++_scrollStep >= _scrollSteps) {
			_scrollDir = 0;
			_scrollStep = 0;
		}

		game._barRedrawFlag = 1;
	}

	if (game._barRedrawFlag == 1) {
		if (_strip)
			_ctx->putNgb(*_strip);

		const int face = game._otherChar >= 0 && game._otherChar < 3 ? game._otherChar : 0;

		if (_faces[face])
			_ctx->putNgb(*_faces[face]);

		const NgbPtr &map = game._mapEnabled ? _map[_mapState] : _map[2];

		if (map)
			_ctx->putNgb(*map);

		if (_menu[_menuState])
			_ctx->putNgb(*_menu[_menuState]);

		_ctx->setClipRect(_inventoryLTWH._a, _inventoryLTWH._b, _inventoryLTWH._c + _inventoryLTWH._a,
				_inventoryLTWH._d + _inventoryLTWH._b);

		for (uint j = 0; j < _shown.size(); j++) {
			const NgbPtr &picture = static_cast<int>(j) == game._activeItem ? _shown[j]._highlight : _shown[j]._normal;

			if (picture)
				_ctx->putNgb(*picture);
		}

		_ctx->setClipRect(_barLTWH._a, _barLTWH._b, _barLTWH._c + _barLTWH._a, _barLTWH._d + _barLTWH._b);

		if (_invMask)
			_ctx->putNgb(*_invMask);

		if (_left[_leftState])
			_ctx->putNgb(*_left[_leftState]);

		if (_right[_rightState])
			_ctx->putNgb(*_right[_rightState]);
	}

	if (_textActive) {
		if (_textEnd >= game._now) {
			drawText(game, 0);
		} else {
			_textEnd = _textDuration + game._now;
			drawText(game, 1);

			if (_pagesLeft <= 1) {
				_textActive = 0;
				_textRedraw = 1;
			}
		}
	}
}

// Bar_drawText (405560): the page of the text; returns where the next page begins
int Bar::drawText(Game &game, int advance) {
	if (!_drawBar)
		return 1;

	if (advance == 1)
		game._mouseMoved = 0;

	const int left = _textBox._a;
	const int top = _textBox._b;
	const int width = _textBox._c - _textBox._a;
	const int height = _textBox._d - _textBox._b;
	// the starts of the lines: [k] is where the line k begins and the line k - 1 ends
	int marks[50] = {};
	int lines;
	const char *text;
	int length;

	for (;;) {
		// auto-accepted crash guard: the page offset is not tested in the original
		const Common::String &whole = _text;
		const int offset = _textOffset < static_cast<int>(whole.size()) ? _textOffset : whole.size();

		text = whole.c_str() + offset;
		length = strlen(text);

		int last = 0;
		int mark = 1;

		marks[1] = 0;

		for (int i = 0; i < length; i++) {
			if (text[i] != ' ')
				continue;

			if (ngiStrLength(_font, text + marks[mark], i - marks[mark]) < width) {
				last = i;
			} else {
				// auto-accepted crash guard: more lines than the array holds are not tested in the original
				if (mark < 46)
					marks[mark + 1] = last;

				mark++;
				last = i;
			}
		}

		if (ngiStrLength(_font, text + marks[mark], length - marks[mark]) < width) {
			last = length;
		} else {
			if (mark < 46)
				marks[mark + 1] = last;

			mark++;
		}

		if (mark < 47)
			marks[mark + 1] = length;

		mark++;
		lines = mark - 1;

		if (!_textOffset) {
			_pagesLeft = lines / 4;

			if (lines % 4 > 0)
				_pagesLeft++;
		} else if (advance == 1) {
			_pagesLeft--;
		}

		// auto-accepted crash guard: the height of a line is not tested in the original
		const int perPage = _fontHeight ? height / _fontHeight : 1;

		if (lines - perPage > 0) {
			if (advance != 1) {
				lines = perPage;

				break;
			}

			_textOffset += marks[perPage + 1];
			advance = 0;

			continue;
		}

		break;
	}

	int y = top + 3;

	if (lines == 2)
		y = top + _fontHeight + 3;

	if (lines == 3)
		y = top + 10;

	for (int j = 0; j < lines && j < 46; j++) {
		const int length2 = marks[j + 2] - marks[j + 1];
		char line[640] = {};

		if (length2 < 0 || length2 >= 600)
			break;

		// the lines after the first begin at the blank and take the next end character
		if (j == 0)
			memcpy(line, text + marks[1], length2);
		else
			memcpy(line, text + marks[j + 1] + 1, length2);

		line[length2] = 0;

		const int shown = strlen(line);
		const int x = (width - ngiStrLength(_font, line, shown)) / 2 + left;

		if (lines == 1)
			y = top + _fontHeight + 8;

		_ctx->textOut(_font, line, shown, x, y);
		y += _fontHeight;
	}

	return _textOffset;
}

// Bar_setText (405C30)
void Bar::setText(Game &game, const Common::String &text, int mode) {
	if (mode != 1 || _textActive != 1 || game._mouseMoved) {
		if (mode)
			_textDuration = mode;
		else
			_textDuration = _textDelay;

		_text = text;
		_textActive = 1;
		_textEnd = _textDuration + game._now;
		_textOffset = 0;
	}
}

// Bar_updateHover (404990)
void Bar::updateHover(Game &game) {
	const int x = game._cursorPos.x;
	const int y = game._cursorPos.y;
	bool free = true;

	game._barRedrawFlag = 1;

	for (uint i = 0; i < game._characters.size(); i++) {
		if (game._characters[i]._scriptActive && game._characters[i]._walking != 1) {
			free = false;

			break;
		}
	}

	if (Game::containsPoint(x, y, _characterBox._a, _characterBox._b, _characterBox._c, _characterBox._d)) {
		const int frid = game.characterFind("Frid");

		if (frid >= 0 && game._characters[frid]._hidden == 1)
			game._otherChar = 2;
		else if (game._otherChar == 2)
			game._otherChar = 0;
		else
			game._otherChar ^= 1;

		_faceState = 1;
	} else {
		_faceState = 0;
	}

	_leftState = Game::containsPoint(x, y, _leftArrowBox._a, _leftArrowBox._b, _leftArrowBox._c, _leftArrowBox._d) ? 1 : 0;
	_rightState = Game::containsPoint(x, y, _rightArrowBox._a, _rightArrowBox._b, _rightArrowBox._c, _rightArrowBox._d) ? 1 : 0;
	_mapState = Game::containsPoint(x, y, _scisorsBox._a, _scisorsBox._b, _scisorsBox._c, _scisorsBox._d) && free;
	_menuState = Game::containsPoint(x, y, _saveBox._a, _saveBox._b, _saveBox._c, _saveBox._d) && free;

	if (Game::containsPoint(x, y, _textBox._a, _textBox._b, _textBox._c, _textBox._d))
		setText(game, _text, 0);

	const int visible = MIN(_itemsDisplayed, static_cast<int>(_shown.size()));

	for (int i = 0; i < visible; i++) {
		const int index = i + game._barFirstItem;

		// auto-accepted crash guard: the item on show is not tested in the original
		if (index < 0 || index >= static_cast<int>(_shown.size()))
			break;

		const int left = _shown[index]._x;
		const int top = _shown[index]._y;

		if (Game::containsPoint(x, y, left, top, left + _itemWidth, top + _itemHeight) &&
				Game::containsPoint(x, y, _inventoryLTWH._a, _inventoryLTWH._b, _inventoryLTWH._c + _inventoryLTWH._a,
					_inventoryLTWH._d + _inventoryLTWH._b)) {
			game._activeItem = index;

			return;
		}
	}
}

// Bar_onClick (404DF0)
void Bar::onClick(Game &game) {
	game._barRedrawFlag = 1;

	if (game._otherChar != 2 && _faceState) {
		int tries = 0;

		do {
			if (++game._currentChar >= static_cast<int>(game._characters.size()))
				game._currentChar = 0;

			tries++;
		} while (tries <= static_cast<int>(game._characters.size()) && game.current()._hidden == 1);

		layoutInventory(game);
	}

	const int frid = game.characterFind("Frid");

	if (frid >= 0 && game._characters[frid]._hidden == 1)
		game._otherChar = 2;
	else
		game._otherChar = 1 - game._currentChar;

	if (_menuState == 1) {
		game._menuActive = 1;
		game._idleEnabled = false;
		game.runOptionsMenu();
		game._idleEnabled = true;
	}

	if (_mapState && game._mapEnabled)
		game.runStatement("GoScene", "MAPSCR, Roby, Roin0, Frid, Frin0, 0, 0", "Roby");

	_leftState = 0;
	_rightState = 0;
	_mapState = 0;
	_faceState = 0;
	_menuState = 0;
}

// Bar_addItem (405020)
int Bar::addItem(Game &game, const Common::String &item, const Common::String &owner) {
	const int which = game.itemFind(item, 1);

	if (which == -1)
		return -1;

	if (!owner.empty()) {
		const int person = game.characterFind(owner);

		// auto-accepted crash guard: the character is not tested in the original
		if (person >= 0)
			game._characters[person]._items.push_back(which);
	} else {
		game.current()._items.push_back(which);
	}

	layoutInventory(game);
	game._barRedrawFlag = 1;

	return 1;
}

// Bar_removeItem (405190)
void Bar::removeItem(Game &game, const Common::String &item, const Common::String &owner) {
	const int which = game.itemFind(item, 0);

	if (which == -1)
		return;

	if (game._activeItem == which)
		game._activeItem = 0;

	int person = game._currentChar;

	if (!owner.empty()) {
		person = game.characterFind(owner);

		// auto-accepted crash guard: the character is not tested in the original
		if (person < 0)
			return;
	}

	Common::Array<int> &items = game._characters[person]._items;

	if (which < static_cast<int>(items.size()))
		items.remove_at(which);

	layoutInventory(game);
	game._barRedrawFlag = 1;
}

// Bar_scrollToItem (405D10)
void Bar::scrollToItem(Game &game, int item) {
	// auto-accepted crash guard: the item and the count on show are not tested in the original
	if (item < 0 || item >= static_cast<int>(_shown.size()) || _itemsDisplayed < 2)
		return;

	const int spacing = (_inventoryLTWH._c - _itemWidth * _itemsDisplayed) / (_itemsDisplayed - 1) + _itemWidth;

	_scrollSpacing = spacing;
	_scrollSteps = _scrollDescret ? spacing / _scrollDescret : 0;

	const int dx = _shown[item]._x - ((spacing + _inventoryLTWH._c - _itemWidth) / _itemsDisplayed + _inventoryLTWH._a - _itemWidth);
	const int dy = _shown[item]._y - ((_inventoryLTWH._d - _itemHeight) / 2 + _inventoryLTWH._b);

	for (uint i = 0; i < _shown.size(); i++) {
		_shown[i]._x -= dx;
		_shown[i]._y -= dy;

		if (_shown[i]._normal)
			_shown[i]._normal->setOrigin(_shown[i]._x, _shown[i]._y);

		if (_shown[i]._highlight)
			_shown[i]._highlight->setOrigin(_shown[i]._x, _shown[i]._y);
	}
}

// the cursor of a resource of the exe by its name; null when there is none
CursorPtr Game::loadCursor(const Common::String &name) {
	if (!_exeResources)
		return CursorPtr();

	Common::String upper = name;

	upper.toUppercase();

	Graphics::WinCursorGroup *group = Graphics::WinCursorGroup::createCursorGroup(_exeResources.get(), Common::WinResourceID(upper));

	if (!group || group->cursors.empty()) {
		delete group;
		warning("Game::loadCursor: no cursor \"%s\"", name.c_str());

		return CursorPtr();
	}

	return CursorPtr(group);
}

// the cursor of the resource 247 (the arrow with the hourglass)
void Game::setWaitCursor() {
	setCursor(_waitCursor);
}

// SetCursor
void Game::setCursor(const CursorPtr &cursor) {
	if (cursor && !cursor->cursors.empty())
		CursorMan.replaceCursor(cursor->cursors[0].cursor);
}

// Game_updateMouse (418C90): the edge scroll, the cursor and the text of the item under it
void Game::updateMouse() {
	if (!_loaded || !_bar._started)
		return;

	const int x = _cursorPos.x;
	const int y = _cursorPos.y;
	Scene &place = scene();
	int object;

	place.hitTest(*this, x, y, object);

	if (x <= place._screenWidth && y <= place._screenHeight) {
		if (x <= 10 && _mouseOn == 1) {
			if (place._scrollX - 5 >= 0) {
				place._targetX -= 5;
				place._scrollX -= 5;
			}
		} else if (x >= 630 && _mouseOn == 1 && place._scrollX + 5 <= place._screenWidth - 640) {
			place._targetX += 5;
			place._scrollX += 5;
		}

		if (_mouseInBar == 1) {
			_barRedrawFlag = 1;
			_bar.update(*this);
			_mouseInBar = 0;
		}

		if (_hoverCursor) {
			if (_mouseOn) {
				if (_hoverCursor < static_cast<int>(_bar._advancedItems.size()))
					setCursor(_bar._advancedItems[_hoverCursor]._cursor);

				return;
			}
		} else if (_mouseOn) {
			if (_activeItem < static_cast<int>(_bar._shown.size()))
				setCursor(_bar._shown[_activeItem]._cursor);

			return;
		}

		setWaitCursor();

		return;
	}

	if (_barLocked)
		return;

	for (int i = _barFirstItem; i < _bar._itemsDisplayed + _barFirstItem; i++) {
		// auto-accepted crash guard: the item on show is not tested in the original
		if (i < 0 || i >= static_cast<int>(_bar._shown.size()))
			break;

		const int left = _bar._shown[i]._x;
		const int top = _bar._shown[i]._y;

		if (containsPoint(x, y, left, top, left + _bar._itemWidth, top + _bar._itemHeight)) {
			if (_walkEnabled)
				_bar.setText(*this, _bar._shown[i]._text, 1);

			break;
		}
	}

	_barRedrawFlag = 1;
	_bar.update(*this);

	if (_mouseOn) {
		if (!_bar._advancedItems.empty())
			setCursor(_bar._advancedItems[0]._cursor);
	} else {
		setWaitCursor();
	}

	_mouseInBar = 1;
}

} // End of namespace Newrobinson

} // End of namespace NGI
