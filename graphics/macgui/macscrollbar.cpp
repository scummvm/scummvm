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

#include "graphics/macgui/macscrollbar.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"

namespace Graphics {

enum {
	kMacOS9ThumbHeight = 17,
	kMacOS9ArrowHeight = 15
};

bool MacScrollBar::isMacOS9() const {
	return _wm->_mode & kWMModeMacOS9;
}

void MacScrollBar::update(const Common::Rect &bar, int pos, int range) {
	_bar = bar;
	_pos = pos;
	_range = MAX(range, 0);
}

int MacScrollBar::getStart() const {
	return isMacOS9() ? 0 : kWidth;	// Below the upper arrow
}

int MacScrollBar::getWay() const {
	// The lines of the thumb and of the arrows of Mac OS 9 cover each other
	return MAX(_bar.height() - (isMacOS9() ? 2 * kMacOS9ArrowHeight + kMacOS9ThumbHeight : 3 * kWidth), 0);
}

Common::Rect MacScrollBar::getThumb() const {
	const int way = getWay();
	if (!way || (!_range && !_isWindows))	// Director for Windows always shows one
		return Common::Rect();

	const int top = _bar.top + getStart() + (_range ? (way * CLIP(_pos, 0, _range) + _range / 2) / _range : 0);
	return Common::Rect(_bar.left, top, _bar.right, top + (isMacOS9() ? (int)kMacOS9ThumbHeight : (int)kWidth));
}

bool MacScrollBar::draw(ManagedSurface *g, const Common::Point &origin) const {
	if (_bar.height() < 2 * kWidth)
		return false;

	if (isMacOS9())
		drawMacOS9(g);
	else if (_isWindows)
		drawWindows(g, origin);
	else
		drawSystem7(g, origin);

	return true;
}

void MacScrollBar::drawSystem7(ManagedSurface *g, const Common::Point &origin) const {
	static const uint16 arrow[] = { 0x0100, 0x0280, 0x0440, 0x0820, 0x1010, 0x2008, 0x783c, 0x0820, 0x0820, 0x0820, 0x0fe0 };

	const uint32 black = _wm->_colorBlack, white = _wm->_colorWhite;
	const Common::Rect &bar = _bar, thumb = getThumb();
	g->fillRect(bar, white);
	g->frameRect(bar, black);
	g->hLine(bar.left, bar.top + kWidth - 1, bar.right - 1, black);
	g->hLine(bar.left, bar.bottom - kWidth, bar.right - 1, black);

	for (int y = 0; y < ARRAYSIZE(arrow); y++) {
		for (int x = 0; x < kWidth; x++) {
			const uint16 bit = 0x8000 >> x;
			const bool isInside = arrow[y] >= bit && (arrow[y] & (bit | (bit - 1)));	// A pressed arrow is filled
			if ((arrow[y] & bit) || (isInside && _pressedArrow == -1))
				g->setPixel(bar.left + x, bar.top + 2 + y, black);
			if ((arrow[y] & bit) || (isInside && _pressedArrow == 1))
				g->setPixel(bar.left + x, bar.bottom - 3 - y, black);
		}
	}

	if (thumb.isEmpty())
		return;

	for (int y = bar.top + kWidth; y < bar.bottom - kWidth; y++)
		for (int x = bar.left + 1; x < bar.right - 1; x++)
			if (((origin.x + x) & 3) == ((origin.y + y) & 1 ? 2 : 0))
				g->setPixel(x, y, black);

	g->fillRect(thumb, black);
	g->fillRect(Common::Rect(thumb.left + 2, thumb.top + 1, thumb.right - 2, thumb.bottom - 1), white);

	if (_dragPos == -1)
		return;

	// The place where it will go: a gray outline, inverted
	const Common::Rect ghost(bar.left + 1, bar.top + _dragPos, bar.right - 1, bar.top + _dragPos + kWidth);
	for (int y = ghost.top; y < ghost.bottom; y++)
		for (int x = ghost.left; x < ghost.right; x++)
			if ((x == ghost.left || x == ghost.right - 1 || y == ghost.top || y == ghost.bottom - 1) && ((origin.x + x + origin.y + y) & 1))
				g->setPixel(x, y, g->getPixel(x, y) == black ? white : black);
}

// A thumb of Mac OS 9 with its ridges. The colors are the edge at the top left, the face, the edge at the
// bottom right, the corner, the light and the dark ridges
static void drawMacOS9Thumb(ManagedSurface *g, const Common::Rect &thumb, const uint32 *colors) {
	const Common::Rect face(thumb.left + 1, thumb.top + 1, thumb.right - 1, thumb.bottom - 1);
	g->fillRect(face, colors[1]);
	g->hLine(face.left, face.bottom - 1, face.right - 1, colors[2]);
	g->vLine(face.right - 1, face.top, face.bottom - 1, colors[2]);
	g->hLine(face.left, face.top, face.right - 2, colors[0]);
	g->vLine(face.left, face.top, face.bottom - 2, colors[0]);
	g->setPixel(face.left, face.top, colors[3]);
	g->setPixel(face.right - 1, face.top, colors[1]);
	g->setPixel(face.left, face.bottom - 1, colors[1]);

	for (int y = face.top + 3; y < face.top + 11; y += 2) {
		g->hLine(face.left + 3, y, face.left + 9, colors[0]);
		g->setPixel(face.left + 3, y, colors[3]);
		g->hLine(face.left + 4, y + 1, face.left + 10, colors[4]);
	}
}

void MacScrollBar::drawWindows(ManagedSurface *g, const Common::Point &origin) const {
	const Common::Rect &bar = _bar, thumb = getThumb();
	auto gray = [this](byte level) { return _wm->findBestColor(level, level, level); };
	const uint32 black = gray(0), dark = gray(0x80), face = gray(0xc0), edge = gray(0xdf), light = gray(0xff);
	auto drawRaised = [&](const Common::Rect &r) {
		g->fillRect(r, face);
		g->hLine(r.left, r.top, r.right - 2, edge);
		g->vLine(r.left, r.top, r.bottom - 2, edge);
		g->hLine(r.left, r.bottom - 1, r.right - 1, black);
		g->vLine(r.right - 1, r.top, r.bottom - 1, black);
		g->hLine(r.left + 1, r.bottom - 2, r.right - 2, dark);
		g->vLine(r.right - 2, r.top + 1, r.bottom - 2, dark);
		g->hLine(r.left + 1, r.top + 1, r.right - 3, light);
		g->vLine(r.left + 1, r.top + 1, r.bottom - 3, light);
	};

	for (int y = bar.top + kWidth; y < bar.bottom - kWidth; y++)
		for (int x = bar.left; x < bar.right; x++)
			g->setPixel(x, y, (origin.x + x + origin.y + y) & 1 ? light : face);

	for (int i = 0; i < 2; i++) {
		const int top = i ? bar.bottom - kWidth : bar.top;
		const Common::Rect button(bar.left, top, bar.right, top + kWidth);
		const int isPressed = _pressedArrow == (i ? 1 : -1);
		if (isPressed) {
			g->fillRect(button, face);
			g->frameRect(button, dark);
		} else {
			drawRaised(button);
		}

		for (int y = 0; y < 4; y++)
			g->hLine(button.left + 7 - y + isPressed, top + (i ? 9 - y : 6 + y) + isPressed, button.left + 7 + y + isPressed, black);
	}

	if (!thumb.isEmpty())
		drawRaised(thumb);
}

// Both arrows are at the lower end
void MacScrollBar::drawMacOS9(ManagedSurface *g) const {
	const Common::Rect &bar = _bar, thumb = getThumb();
	const bool active = !thumb.isEmpty();
	const uint32 black = _wm->findBestColor(0, 0, 0);
	auto gray = [this](byte level) { return _wm->findBestColor(level, level, level); };
	const int arrows[2] = { bar.bottom - 1 - 2 * kMacOS9ArrowHeight, bar.bottom - 1 - kMacOS9ArrowHeight };

	g->fillRect(bar, gray(active ? 0xaa : 0xee));

	if (active) {
		// Shadows where the shaft starts, behind the thumb once more
		for (int i = 0; i < 2; i++) {
			const int top = (i ? thumb.bottom : bar.top + 1), bottom = i ? arrows[0] : thumb.top;
			if (top >= bottom)
				continue;

			g->vLine(bar.left + 2, top, bottom - 1, gray(0x88));
			g->vLine(bar.right - 3, top, bottom - 1, gray(0xbb));
			if (top + 1 < bottom)
				g->hLine(bar.left + 2, top + 1, bar.right - 4, gray(0x88));

			g->hLine(bar.left + 1, top, bar.right - 3, gray(0x77));
			g->vLine(bar.left + 1, top, bottom - 1, gray(0x77));
			g->vLine(bar.right - 2, top, bottom - 1, gray(0xcc));
		}
	}

	for (int i = 0; i < 2; i++) {
		const Common::Rect face(bar.left + 1, arrows[i] + 1, bar.right - 1, arrows[i] + kMacOS9ArrowHeight);
		if (active) {
			const bool isPressed = _pressedArrow == (i ? 1 : -1);
			g->fillRect(face, gray(isPressed ? 0x77 : 0xdd));
			g->hLine(face.left, face.bottom - 1, face.right - 1, gray(isPressed ? 0x99 : 0xbb));
			g->vLine(face.right - 1, face.top, face.bottom - 1, gray(isPressed ? 0x99 : 0xbb));
			g->hLine(face.left, face.top, face.right - 2, gray(isPressed ? 0x55 : 0xff));
			g->vLine(face.left, face.top, face.bottom - 2, gray(isPressed ? 0x55 : 0xff));
			g->setPixel(face.right - 1, face.top, gray(isPressed ? 0x77 : 0xdd));
			g->setPixel(face.left, face.bottom - 1, gray(isPressed ? 0x77 : 0xdd));
		}

		for (int y = 0; y < 4; y++)
			g->hLine(face.left + 6 - y, face.top + (i ? 8 - y : 5 + y), face.left + 7 + y, active ? black : gray(0x88));
	}

	g->hLine(bar.left, bar.top, bar.right - 1, active ? black : gray(0x55));
	g->hLine(bar.left, arrows[0], bar.right - 1, active ? black : gray(0x55));
	g->hLine(bar.left, arrows[1], bar.right - 1, active ? black : gray(0x88));
	g->hLine(bar.left, bar.bottom - 1, bar.right - 1, black);
	g->vLine(bar.left, bar.top, bar.bottom - 1, black);
	g->vLine(bar.right - 1, bar.top, bar.bottom - 1, black);
	if (!active)
		return;

	const uint32 normal[] = { _wm->findBestColor(0xcc, 0xcc, 0xff), _wm->findBestColor(0x99, 0x99, 0xff), _wm->findBestColor(0x66, 0x66, 0xcc), gray(0xee), _wm->findBestColor(0x33, 0x33, 0x99) };
	const uint32 pressed[] = { normal[1], normal[2], normal[4], normal[0], _wm->findBestColor(0, 0, 0x55) };
	g->hLine(bar.left, thumb.top, bar.right - 1, black);
	g->hLine(bar.left, thumb.bottom - 1, bar.right - 1, black);
	drawMacOS9Thumb(g, thumb, _thumbOffset != -1 ? pressed : normal);

	if (_dragPos == -1 || bar.top + _dragPos == thumb.top)
		return;

	// The place where it will go
	const Common::Rect ghost(bar.left + 1, bar.top + _dragPos, bar.right - 1, bar.top + _dragPos + kMacOS9ThumbHeight);
	g->fillRect(ghost, gray(0xbb));
	g->vLine(ghost.left, ghost.top, ghost.bottom - 1, gray(0x99));
	g->vLine(ghost.left + 1, ghost.top, ghost.bottom - 1, gray(0xaa));
	g->vLine(ghost.right - 2, ghost.top, ghost.bottom - 1, gray(0xcc));
	g->vLine(ghost.right - 1, ghost.top, ghost.bottom - 1, gray(0xdd));

	for (int y = ghost.top + 4; y < ghost.top + 12; y += 2) {
		g->hLine(ghost.left + 3, y, ghost.left + 9, gray(0xdd));
		g->hLine(ghost.left + 4, y + 1, ghost.left + 10, gray(0x99));
	}

	for (int i = 0; i < 2; i++) {
		const int y = i ? ghost.bottom - 1 : ghost.top;
		g->hLine(ghost.left + 2, y, ghost.right - 3, gray(0x77));
		g->setPixel(ghost.left, y, gray(0x44));
		g->setPixel(ghost.left + 1, y, gray(0x55));
		g->setPixel(ghost.right - 2, y, gray(0x99));
		g->setPixel(ghost.right - 1, y, gray(0xbb));
	}
}

MacScrollBar::Part MacScrollBar::press(int y) {
	const Common::Rect thumb = getThumb();
	const bool isOS9 = isMacOS9();
	if (isOS9 && thumb.isEmpty())
		return kPartNone;

	const int upTop = isOS9 ? _bar.bottom - 1 - 2 * kMacOS9ArrowHeight : _bar.top;
	const int downTop = _bar.bottom - kWidth;
	const bool showsArrow = isOS9 || _isWindows || _isScrolledOnRelease;
	if (y >= upTop && y < (isOS9 ? downTop : upTop + kWidth)) {
		_pressedArrow = showsArrow ? -1 : 0;
		return kPartUp;
	}

	if (y >= downTop) {
		_pressedArrow = showsArrow ? 1 : 0;
		return kPartDown;
	}

	if (thumb.isEmpty())
		return kPartNone;
	if (y < thumb.top)
		return kPartPageUp;
	if (y >= thumb.bottom)
		return kPartPageDown;

	_thumbOffset = y - thumb.top;
	if (_isScrolledOnRelease)
		_dragPos = thumb.top - _bar.top;
	return kPartThumb;
}

int MacScrollBar::drag(int y, bool isReleased) {
	const int start = getStart(), way = getWay();
	const int offset = CLIP(y - _thumbOffset - _bar.top - start, 0, way);
	const bool isLate = isMacOS9() || _isScrolledOnRelease;
	if (isLate)
		_dragPos = start + offset;
	if (isReleased)
		_thumbOffset = _dragPos = -1;
	return way && (isReleased || !isLate) ? offset * _range / way : -1;
}

bool MacScrollBar::releaseArrow() {
	const bool wasPressed = _pressedArrow;
	_pressedArrow = 0;
	return wasPressed;
}

} // End of namespace Graphics
