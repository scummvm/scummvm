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

#include "common/events.h"
#include "common/system.h"

#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macpopupmenu.h"
#include "graphics/macgui/macwindowmanager.h"

namespace Graphics {

enum {
	kTextLeft = 14,			// From the inner side of the frame
	kTextRight = 10,
	kMarkLeft = 2,
	kPlainHeight = 16,
	kIconSize = 32,
	kIconText = 36,			// From the icon to the text
	kIconHeight = 34,
	kScrollDelay = 100,
	kBlinks = 3,
	kBlinkDelay = 15
};

MacPopUp::MacPopUp(MacWindowManager *wm, const Common::String &items) : MacMenu(-1, wm->getScreenBounds(), wm) {
	addMenuItem(nullptr, "");
	createSubMenuFromString(0, items.c_str(), 0);
}

void MacPopUp::appendItems(const Common::String &items) {
	appendMenu(_items[0]->submenu, items, 0);
}

MacMenuItem *MacPopUp::getItem(int item) const {
	const ItemArray &items = _items[0]->submenu->items;
	return item > 0 && item <= (int)items.size() ? items[item - 1] : nullptr;
}

int MacPopUp::getItemHeight(int item) const {
	// Shadows and outlines make a font higher
	const int style = getItem(item)->style;
	const int height = kPlainHeight + (style & kMacFontShadow ? 3 : style & kMacFontOutline ? 2 : 0);
	return hasIcon(item) ? MAX<int>(kIconHeight, height) : height;
}

Common::Rect MacPopUp::getItemRect(int item) const {
	int top = _rect.top;
	for (int i = 1; i < item; i++)
		top += getItemHeight(i);
	const Common::Rect r(_rect.left, top, _rect.right, top + getItemHeight(item));

	// The arrows are in the place of items
	const int first = _visible.top + (_rect.top < _visible.top ? kPlainHeight : 0);
	const int last = _visible.bottom - (_rect.bottom > _visible.bottom ? kPlainHeight : 0);
	return r.top >= first && r.bottom <= last ? r : Common::Rect();
}

int MacPopUp::getItemAt(const Common::Point &pos) const {
	for (int i = 1; getItem(i); i++) {
		if (getItemRect(i).contains(pos))
			return getItem(i)->enabled && !getItem(i)->text.empty() ? i : 0;
	}
	return 0;
}

void MacPopUp::scroll(const Common::Point &pos) {
	if (!_visible.contains(pos))
		return;
	if (_rect.top < _visible.top && pos.y < _visible.top + kPlainHeight)
		_rect.translate(0, MIN<int>(kPlainHeight, _visible.top - _rect.top));
	else if (_rect.bottom > _visible.bottom && pos.y >= _visible.bottom - kPlainHeight)
		_rect.translate(0, -MIN<int>(kPlainHeight, _rect.bottom - _visible.bottom));
}

int MacPopUp::run(int x, int y, int item) {
	int width = 0, height = 0, top = y;
	for (int i = 1; getItem(i); i++) {
		width = MAX(width, getMenuFont(getItem(i)->style)->getStringWidth(getItem(i)->text) + (hasIcon(i) ? kIconSize : 0));
		if (i < item)
			top -= getItemHeight(i);
		height += getItemHeight(i);
	}
	if (!height)
		return 0;

	_wm->draw();	// Without the menu bar's open menu
	_background.copyFrom(*_wm->_screen);

	width += kTextLeft + kTextRight;
	x = CLIP(x, 1, MAX(1, _background.w - width - 2));
	_rect = Common::Rect(x, top, x + width, top + height);
	_visible = Common::Rect(x, MAX(top, 1), x + width, MIN<int>(top + height, _background.h));
	if (_visible.height() < 2 * kPlainHeight)
		return 0;

	_wm->pushCursor(kMacCursorArrow, nullptr);
	_selected = getItemAt(g_system->getEventManager()->getMousePos());
	drawPopUp();

	uint32 nextScroll = 0;
	for (bool isOpen = true; isOpen;) {
		Common::Event event;
		while (isOpen && g_system->getEventManager()->pollEvent(event)) {
			switch (event.type) {
			case Common::EVENT_QUIT:
			case Common::EVENT_RETURN_TO_LAUNCHER:
				_selected = 0;
				isOpen = false;
				break;
			case Common::EVENT_LBUTTONUP:
				isOpen = false;
				// fall through
			case Common::EVENT_MOUSEMOVE:
				if (_selected != getItemAt(event.mouse)) {
					_selected = getItemAt(event.mouse);
					drawPopUp();
				}
				break;
			default:
				break;
			}
		}

		const int oldTop = _rect.top;
		if (isOpen && g_system->getMillis() >= nextScroll) {
			scroll(g_system->getEventManager()->getMousePos());
			nextScroll = g_system->getMillis() + kScrollDelay;
		}
		if (oldTop != _rect.top)
			drawPopUp();

		g_system->updateScreen();
		g_system->delayMillis(10);
	}

	const int result = _selected;
	for (int i = 0; result && i < 2 * kBlinks; i++) {
		_selected = i & 1 ? result : 0;
		drawPopUp();
		g_system->updateScreen();
		g_system->delayMillis(kBlinkDelay);
	}

	_wm->_screen->blitFrom(_background);
	g_system->copyRectToScreen(_background.getPixels(), _background.pitch, 0, 0, _background.w, _background.h);
	_wm->popCursor();
	return result;
}

void MacPopUp::drawPopUp() {
	ManagedSurface *screen = _wm->_screen;
	const uint32 black = _wm->_colorBlack;
	Common::Rect frame(_visible);
	frame.grow(1);

	screen->fillRect(_visible, _wm->_colorWhite);
	screen->frameRect(frame, black);
	screen->vLine(frame.right, frame.top + 3, frame.bottom, black);
	screen->hLine(frame.left + 3, frame.bottom, frame.right, black);

	for (int i = 1; getItem(i); i++) {
		const Common::Rect r = getItemRect(i);
		if (!r.isEmpty())
			drawItem(i, r);
	}
	if (_rect.top < _visible.top)
		drawArrow(Common::Rect(_visible.left, _visible.top, _visible.right, _visible.top + kPlainHeight), true);
	if (_rect.bottom > _visible.bottom)
		drawArrow(Common::Rect(_visible.left, _visible.bottom - kPlainHeight, _visible.right, _visible.bottom), false);

	g_system->copyRectToScreen(screen->getPixels(), screen->pitch, 0, 0, screen->w, screen->h);
}

void MacPopUp::drawItem(int item, const Common::Rect &r) {
	ManagedSurface *screen = _wm->_screen;
	const MacMenuItem *info = getItem(item);
	const uint32 white = _wm->_colorWhite;
	const uint32 color = item == _selected ? white : _wm->_colorBlack;

	if (info->text.empty()) {
		for (int x = r.left; x < r.right; x += 2)
			screen->setPixel(x, r.top + r.height() / 2, color);
		return;
	}

	if (item == _selected)
		screen->fillRect(r, _wm->_colorBlack);

	int x = r.left + kTextLeft;
	int y = r.top;
	if (hasIcon(item)) {
		const Common::Array<uint32> &icon = _icons[item];
		for (int row = 0; row < kIconSize; row++) {
			for (int column = 0; column < kIconSize; column++) {
				if (icon[row] & (0x80000000 >> column))
					screen->setPixel(x + column, r.top + 1 + row, color);
			}
		}
		x += kIconText;
		y += (r.height() - kPlainHeight) / 2;
	}
	getMenuFont(info->style)->drawString(screen, info->text, x, y, r.right - x, color);

	if (info->checked && info->checkSymbol) {
		const bool isCheckMark = info->checkSymbol == 18 && _wm->_fontMan->hasBuiltInFonts();
		getMenuFont()->drawChar(screen, isCheckMark ? 0xD7 : info->checkSymbol, r.left + kMarkLeft, y, color);
	}

	if (!info->enabled) {
		for (int py = r.top; py < r.bottom; py++) {
			for (int px = r.left + ((r.left + py) & 1); px < r.right; px += 2)
				screen->setPixel(px, py, white);
		}
	}
}

void MacPopUp::drawArrow(const Common::Rect &r, bool up) {
	for (int i = 0; i < 6; i++) {
		const int y = up ? r.top + 5 + i : r.bottom - 6 - i;
		_wm->_screen->hLine(r.left + kTextLeft + 5 - i, y, r.left + kTextLeft + 5 + i, _wm->_colorBlack);
	}
}

} // End of namespace Graphics
