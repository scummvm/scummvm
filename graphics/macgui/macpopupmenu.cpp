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
	kLineHeight = 9,		// With a font of its own
	kSubMenuOverlap = 4,
	kScrollDelay = 100,
	kBlinks = 3,
	kBlinkDelay = 15
};

MacPopUp::MacPopUp(MacWindowManager *wm, const Common::String &items) : MacMenu(-1, wm->getScreenBounds(), wm) {
	_textColor = _wm->_colorBlack;
	_backColor = _wm->_colorWhite;
	addMenuItem(nullptr, "");
	addSubMenu(nullptr, 0);
	appendItems(items);
}

void MacPopUp::appendItems(const Common::String &items) {
	appendMarkedItems(getMenu(), items);
}

void MacPopUp::setStyle(const MacFont &font, uint32 textColor, uint32 backColor) {
	_hasStyle = true;
	_itemFont = font;
	_textColor = textColor;
	_backColor = backColor;
}

MacMenuItem *MacPopUp::getItem(int item) const {
	const ItemArray &items = getMenu()->items;
	return item > 0 && item <= (int)items.size() ? items[item - 1] : nullptr;
}

MacMenuItem *MacPopUp::getItem(const Level &level, int item) {
	const ItemArray &items = level.menu->items;
	return item > 0 && item <= (int)items.size() ? items[item - 1] : nullptr;
}

const Font *MacPopUp::getItemFont(int style) {
	return _hasStyle ? _wm->_fontMan->getFont(MacFont(_itemFont.getId(), _itemFont.getSize(), style)) : getMenuFont(style);
}

int MacPopUp::getHeight(const MacMenuItem *item) const {
	if (!_hasStyle)
		return getItemHeight(item);
	return item->text.empty() ? kLineHeight : _wm->_fontMan->getFont(MacFont(_itemFont.getId(), _itemFont.getSize(), item->style))->getFontHeight();
}

Common::Rect MacPopUp::getItemRect(const Level &level, int item) const {
	int top = level.rect.top;
	for (int i = 1; i < item; i++)
		top += getHeight(getItem(level, i));
	const Common::Rect r(level.rect.left, top, level.rect.right, top + getHeight(getItem(level, item)));

	// The arrows are in the place of items
	const int first = level.visible.top + (level.rect.top < level.visible.top ? kPlainHeight : 0);
	const int last = level.visible.bottom - (level.rect.bottom > level.visible.bottom ? kPlainHeight : 0);
	return r.top >= first && r.bottom <= last ? r : Common::Rect();
}

int MacPopUp::getItemAt(const Level &level, const Common::Point &pos) const {
	for (int i = 1; getItem(level, i); i++) {
		if (getItemRect(level, i).contains(pos))
			return getItem(level, i)->enabled && !getItem(level, i)->text.empty() ? i : 0;
	}
	return 0;
}

bool MacPopUp::scroll(const Common::Point &pos) {
	Level &level = _levels.back();
	const int oldTop = level.rect.top;

	if (level.visible.contains(pos)) {
		if (level.rect.top < level.visible.top && pos.y < level.visible.top + kPlainHeight)
			level.rect.translate(0, MIN<int>(kPlainHeight, level.visible.top - level.rect.top));
		else if (level.rect.bottom > level.visible.bottom && pos.y >= level.visible.bottom - kPlainHeight)
			level.rect.translate(0, -MIN<int>(kPlainHeight, level.rect.bottom - level.visible.bottom));
	}

	return level.rect.top != oldTop;
}

bool MacPopUp::openLevel(MacMenuSubMenu *menu, int x, int y, int item, const Common::Rect *parent) {
	Level level;
	level.menu = menu;
	level.selected = 0;

	int width = 0, height = 0, top = y;
	for (int i = 1; getItem(level, i); i++) {
		const MacMenuItem *info = getItem(level, i);
		width = MAX(width, getItemFont(info->style)->getStringWidth(info->text) + (info->iconId ? kMenuIconSize : 0) + (info->shortcut || info->submenu ? kMenuAcceleratorWidth : 0));
		if (i < item)
			top -= getHeight(info);
		height += getHeight(info);
	}

	if (!height)
		return false;

	width += kTextLeft + kTextRight;

	if (parent) {
		// On the other side if there is no place, and higher if it does not fit
		if (x + width + 2 > _background.w)
			x = parent->left + kSubMenuOverlap - width;
		top = MAX(1, MIN<int>(top, _background.h - height - 2));
	}

	x = CLIP(x, 1, MAX(1, _background.w - width - 2));
	level.rect = Common::Rect(x, top, x + width, top + height);
	level.visible = Common::Rect(x, MAX(top, 1), x + width, MIN<int>(top + height, _background.h));
	if (level.visible.height() < MIN<int>(height, 2 * kPlainHeight))
		return false;

	_levels.push_back(level);

	return true;
}

bool MacPopUp::contains(const Common::Point &pos) const {
	for (const Level &level : _levels)
		if (level.visible.contains(pos))
			return true;
	return false;
}

bool MacPopUp::select(const Common::Point &pos) {
	// The last one is above the others
	int index = (int)_levels.size() - 1;
	while (index > 0 && !_levels[index].visible.contains(pos))
		index--;

	if (!_levels[index].visible.contains(pos)) {
		if (!_levels.back().selected)
			return false;
		_levels.back().selected = 0;
		return true;
	}

	const int selected = getItemAt(_levels[index], pos);
	const bool isParent = index + 1 < (int)_levels.size();
	if (_levels[index].selected == selected && (!isParent || !_levels.back().selected))
		return false;

	if (_levels[index].selected == selected) {	// Back to the item of an open submenu
		_levels.resize(index + 2);
		_levels.back().selected = 0;
		return true;
	}

	_levels.resize(index + 1);
	_levels[index].selected = selected;
	const MacMenuItem *item = getItem(_levels[index], selected);
	if (item && item->submenu) {
		const Common::Rect r = getItemRect(_levels[index], selected);
		const Common::Rect parent = _levels[index].rect;
		openLevel(item->submenu, r.right - kSubMenuOverlap, r.top, 0, &parent);
	}

	return true;
}

bool MacPopUp::isSelected() const {
	const MacMenuItem *item = getItem(_levels.back(), _levels.back().selected);
	return item && !item->submenu;
}

int MacPopUp::run(int x, int y, int item) {
	_selection.clear();
	_levels.clear();

	_wm->draw();	// Without the menu bar's open menu
	_background.copyFrom(*_wm->_screen);

	if (!openLevel(getMenu(), x, y, item))
		return 0;

	_wm->pushCursor(kMacCursorArrow, nullptr);
	select(g_system->getEventManager()->getMousePos());
	drawPopUp();

	uint32 nextScroll = 0;
	bool isCanceled = false;
	for (bool isOpen = true; isOpen;) {
		Common::Event event;
		while (isOpen && g_system->getEventManager()->pollEvent(event)) {
			switch (event.type) {
			case Common::EVENT_QUIT:
			case Common::EVENT_RETURN_TO_LAUNCHER:
				isCanceled = true;
				isOpen = false;
				break;

			case Common::EVENT_KEYDOWN:
				if (_staysOpen && event.kbd.keycode == Common::KEYCODE_ESCAPE) {
					isCanceled = true;
					isOpen = false;
				}
				break;

			case Common::EVENT_LBUTTONDOWN:
				if (!contains(event.mouse))
					isOpen = false;
				// fall through
			case Common::EVENT_MOUSEMOVE:
				if (select(event.mouse))
					drawPopUp();
				break;

			case Common::EVENT_LBUTTONUP:
				if (select(event.mouse))
					drawPopUp();
				isOpen = _staysOpen && !isSelected();
				break;

			default:
				break;
			}
		}

		if (isOpen && g_system->getMillis() >= nextScroll) {
			if (scroll(g_system->getEventManager()->getMousePos()))
				drawPopUp();
			nextScroll = g_system->getMillis() + kScrollDelay;
		}

		g_system->updateScreen();
		g_system->delayMillis(10);
	}

	if (!isCanceled && isSelected()) {
		for (const Level &level : _levels)
			_selection.push_back(level.selected);

		const int result = _levels.back().selected;
		for (int i = 0; i < 2 * kBlinks; i++) {
			_levels.back().selected = i & 1 ? result : 0;
			drawPopUp();
			g_system->updateScreen();
			g_system->delayMillis(kBlinkDelay);
		}
	}

	_wm->_screen->blitFrom(_background);
	g_system->copyRectToScreen(_background.getPixels(), _background.pitch, 0, 0, _background.w, _background.h);
	_wm->popCursor();
	return _selection.empty() ? 0 : _selection[0];
}

void MacPopUp::drawPopUp() {
	ManagedSurface *screen = _wm->_screen;
	screen->blitFrom(_background);	// Submenus may have been closed
	for (const Level &level : _levels)
		drawLevel(level);
	g_system->copyRectToScreen(screen->getPixels(), screen->pitch, 0, 0, screen->w, screen->h);
}

void MacPopUp::drawLevel(const Level &level) {
	ManagedSurface *screen = _wm->_screen;
	Common::Rect frame(level.visible);
	frame.grow(1);

	screen->fillRect(level.visible, _backColor);
	screen->frameRect(frame, _textColor);
	screen->vLine(frame.right, frame.top + 3, frame.bottom, _textColor);
	screen->hLine(frame.left + 3, frame.bottom, frame.right, _textColor);

	for (int i = 1; getItem(level, i); i++) {
		const Common::Rect r = getItemRect(level, i);
		if (!r.isEmpty())
			drawItem(level, i, r);
	}

	if (level.rect.top < level.visible.top)
		drawArrow(Common::Rect(level.visible.left, level.visible.top, level.visible.right, level.visible.top + kPlainHeight), true);
	if (level.rect.bottom > level.visible.bottom)
		drawArrow(Common::Rect(level.visible.left, level.visible.bottom - kPlainHeight, level.visible.right, level.visible.bottom), false);
}

void MacPopUp::drawItem(const Level &level, int item, const Common::Rect &r) {
	ManagedSurface *screen = _wm->_screen;
	MacMenuItem *info = getItem(level, item);
	const bool isSelected = item == level.selected;
	const uint32 color = isSelected ? _backColor : info->enabled ? _textColor : _wm->_colorGray80;

	if (info->text.empty()) {
		screen->hLine(r.left, r.top + r.height() / 2, r.right - 1, _wm->_colorGray80);
		return;
	}

	if (isSelected)
		screen->fillRect(r, _textColor);

	int x = r.left + kTextLeft;
	int y = r.top;
	if (info->iconId) {
		drawIcon(screen, info, x, y + 1, color);
		x += kMenuIconText;
		y += (r.height() - kPlainHeight) / 2;
	}

	getItemFont(info->style)->drawString(screen, info->text, x, y, r.right - x, color);
	if (info->shortcut)
		getItemFont(0)->drawString(screen, getAcceleratorString(info, ""), r.right - kMenuAcceleratorWidth, y, kMenuAcceleratorWidth, color);

	if (info->submenu) {
		for (int i = 0; i < 5; i++)
			screen->vLine(r.right - 12 + i, r.top + r.height() / 2 - 4 + i, r.top + r.height() / 2 + 4 - i, color);
	}

	if (info->checked && info->checkSymbol) {
		const bool isCheckMark = (info->checkSymbol == 18 || info->checkSymbol == 0xc3) && _wm->_fontMan->hasBuiltInFonts();
		// The other fonts do not have the marks of the system font
		const Font *font = info->checkSymbol < 32 || isCheckMark ? _wm->_fontMan->getFont(MacFont()) : getItemFont(0);
		font->drawChar(screen, isCheckMark ? 0xD7 : info->checkSymbol, r.left + kMarkLeft, y, color);
	}
}

void MacPopUp::drawArrow(const Common::Rect &r, bool up) {
	for (int i = 0; i < 6; i++) {
		const int y = up ? r.top + 5 + i : r.bottom - 6 - i;
		_wm->_screen->hLine(r.left + kTextLeft + 5 - i, y, r.left + kTextLeft + 5 + i, _textColor);
	}
}

} // End of namespace Graphics
