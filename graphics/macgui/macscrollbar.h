/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.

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

#ifndef GRAPHICS_MACGUI_MACSCROLLBAR_H
#define GRAPHICS_MACGUI_MACSCROLLBAR_H

#include "common/rect.h"

namespace Graphics {

class MacWindowManager;
class ManagedSurface;

/**
 * The vertical scroll bar of a text, in the look of System 7, Mac OS 9 or Windows 95.
 * What it scrolls has to call update() before it uses the bar.
 */
class MacScrollBar {
public:
	enum { kWidth = 16 };
	enum Part { kPartNone, kPartUp, kPartDown, kPartPageUp, kPartPageDown, kPartThumb };

	MacScrollBar(MacWindowManager *wm) : _wm(wm) {}

	void setWindowsStyle(bool isWindows) { _isWindows = isWindows; }
	/** The text only moves when the thumb is let go. Always so with Mac OS 9 */
	void setScrollOnRelease(bool isOnRelease) { _isScrolledOnRelease = isOnRelease; }

	/** @param range the highest position */
	void update(const Common::Rect &bar, int pos, int range);
	/** @param origin where the surface is on the screen, for the patterns. @return false if there is no room */
	bool draw(ManagedSurface *g, const Common::Point &origin) const;

	/** @return what is there and has to be done. An arrow and the thumb stay pressed */
	Part press(int y);
	bool isDragged() const { return _thumbOffset != -1; }
	bool isPressed() const { return isDragged() || _pressedArrow; }
	/** @return the new position, -1 if it stays */
	int drag(int y, bool isReleased);
	/** @return if one was pressed */
	bool releaseArrow();

private:
	bool isMacOS9() const;
	int getStart() const;
	int getWay() const;
	Common::Rect getThumb() const;	// Empty without one
	void drawSystem7(ManagedSurface *g, const Common::Point &origin) const;
	void drawWindows(ManagedSurface *g, const Common::Point &origin) const;
	void drawMacOS9(ManagedSurface *g) const;

	MacWindowManager *_wm;
	bool _isWindows = false;
	bool _isScrolledOnRelease = false;
	Common::Rect _bar;
	int _pos = 0, _range = 0;
	int _thumbOffset = -1;	// Where the thumb is dragged at
	int _dragPos = -1;	// Where a dragged thumb will go, in pixels from the top of the bar
	int _pressedArrow = 0;	// -1 up, 1 down
};

} // End of namespace Graphics

#endif
