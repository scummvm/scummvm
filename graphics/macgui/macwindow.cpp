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

#include "graphics/font.h"
#include "graphics/primitives.h"
#include "common/events.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macwindow.h"
#include "graphics/macgui/macwidget.h"
#include "image/bmp.h"

namespace Graphics {

BaseMacWindow::BaseMacWindow(int id, bool editable, MacWindowManager *wm) :
	MacWidget(nullptr, 0, 0, 0, 0, wm, true), _id(id), _editable(editable) {
	_callback = 0;
	_dataPtr = 0;

	_contentIsDirty = true;

	_type = kWindowUnknown;

	_visible = true;

	_draggable = true;
}

void BaseMacWindow::setVisible(bool visible, bool silent) { _visible = visible; _wm->setFullRefresh(true); }

bool BaseMacWindow::isVisible() { return _visible; }

MacWindow::MacWindow(int id, bool scrollable, bool resizable, bool editable, MacWindowManager *wm) :
		BaseMacWindow(id, editable, wm), _scrollable(scrollable), _resizable(resizable) {
	_borderIsDirty = true;

	_pattern = 0;
	_hasPattern = false;

	_highlightedPart = kBorderNone;

	_beingDragged = false;
	_beingResized = false;

	_draggedX = _draggedY = 0;

	_type = kWindowWindow;

	_closeable = false;
	_isTitleVisible = true;

	_borderType = -1;
	_borderWidth = kBorderWidth;

	_macBorder.setWindow(this);
	_macBorder.setWindowManager(wm);

	_hasScrollBar = false;

	_mode = 0;
}

MacWindow::MacWindow(const MacWindow &source) :
	BaseMacWindow(source),

	_borderIsDirty(source._borderIsDirty),
	_innerDims(source._innerDims),
	_dirtyRects(source._dirtyRects),
	_hasScrollBar(source._hasScrollBar),
	_mode(source._mode),

	_macBorder(source._macBorder),
	_pattern(source._pattern),
	_hasPattern(source._hasPattern),
	_scrollable(source._scrollable),
	_resizable(source._resizable),
	_sizeBox(source._sizeBox),
	_resizeDistance(source._resizeDistance),
	_hasSizingFrame(source._hasSizingFrame),
	_zoomable(source._zoomable),
	_minimizable(source._minimizable),
	_unzoomedDims(source._unzoomedDims),
	_closeable(source._closeable),
	_isTitleVisible(source._isTitleVisible),
	_borderWidth(source._borderWidth),

	_beingDragged(source._beingDragged),
	_beingResized(source._beingResized),
	_draggedX(source._draggedX),
	_draggedY(source._draggedY),
	_highlightedPart(source._highlightedPart),

	_title(source._title),
	_shadowedTitle(source._shadowedTitle),
	_borderType(source._borderType) {

	// The copy constructor of ManagedSurface is deprecated
	// Need to use copyFrom
	_borderSurface.copyFrom(source._borderSurface);

}

void MacWindow::disableBorder() {
	_macBorder.disableBorder();
}

const Font *MacWindow::getTitleFont() {
	return _wm->_fontMan->getFont(Graphics::MacFont(kMacFontSystem, 12));
}

void MacWindow::setActive(bool active) {
	bool changed = (active != _active);

	MacWidget::setActive(active);

	_borderIsDirty = true;

	if (changed) {
		WindowClick click = active ? kBorderActivate : kBorderDeactivate;
		Common::Event event;
		if (_callback)
			_callback(click, event, _dataPtr);
	}
}

bool MacWindow::isActive() const { return _active; }

void MacWindow::resize(int w, int h) {
	w = MAX(w, (int)kWindowMinWidth);
	h = MAX(h, (int)kWindowMinHeight);
	if (_composeSurface->w == w && _composeSurface->h == h)
		return;

	_dims.setWidth(w);
	_dims.setHeight(h);
	updateInnerDims();

	rebuildSurface();
}

void MacWindow::resizeInner(int w, int h) {
	if (_composeSurface->w == w && _composeSurface->h == h)
		return;

	_innerDims.setWidth(w);
	_innerDims.setHeight(h);
	updateOuterDims();

	rebuildSurface();
}

void MacWindow::rebuildSurface() {
	_composeSurface->free();
	_composeSurface->create(_innerDims.width(), _innerDims.height(), _wm->_pixelformat);

	if (_hasPattern)
		drawPattern();

	_borderSurface.free();
	_borderSurface.create(_dims.width(), _dims.height(), _wm->_pixelformat);

	_contentIsDirty = true;
	_borderIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::move(int x, int y) {
	if (_dims.left == x && _dims.top == y)
		return;

	_dims.moveTo(x, y);
	updateInnerDims();

	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::setDimensions(const Common::Rect &r) {
	resize(r.width(), r.height());
	_dims.moveTo(r.left, r.top);
	updateInnerDims();

	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::setInnerDimensions(const Common::Rect &r) {
	resizeInner(r.width(), r.height());
	_innerDims.moveTo(r.left, r.top);
	updateOuterDims();

	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::setBackgroundPattern(int pattern) {
	_pattern = pattern;
	_hasPattern = true;
	drawPattern();
	_contentIsDirty = true;
}

bool MacWindow::draw(bool forceRedraw) {
	if (!_borderIsDirty && !_contentIsDirty && !forceRedraw)
		return false;

	if (_borderIsDirty || forceRedraw)
		drawBorder();

	_contentIsDirty = false;

	return true;
}

bool MacWindow::draw(ManagedSurface *g, bool forceRedraw) {
	if (!draw(forceRedraw))
		return false;

	if (!_isCollapsed)
		g->blitFrom(*_composeSurface, Common::Rect(0, 0, _composeSurface->w, _composeSurface->h), Common::Point(_innerDims.left, _innerDims.top));

	g->transBlitFrom(_borderSurface, Common::Rect(0, 0, _borderSurface.w, _borderSurface.h), Common::Point(_dims.left, _dims.top), _wm->_colorGreen);

	return true;
}

void MacWindow::blit(ManagedSurface *g, Common::Rect &dest) {
	// Only the inner surface is blitted here
	uint32 transcolor = _wm->_pixelformat.isCLUT8() ? _wm->_colorGreen2 : 0;

	g->transBlitFrom(*_composeSurface, _composeSurface->getBounds(), dest, transcolor);
}

uint32 MacWindow::getBorderFlags() const {
	uint32 flags = 0;
	if (_active)
		flags |= kWindowBorderActive;

	// The types 1 to 15 which have no title bar
	const bool hasNoTitleBar = _borderType == 0x01 || (_borderType >= 0 && _borderType < 0x10 && (_borderType & 2));
	if (!_title.empty() && !hasNoTitleBar)
		flags |= kWindowBorderTitle;
	if (_hasScrollBar)
		flags |= kWindowBorderScrollbar;
	return flags;
}

void MacWindow::center(bool toCenter) {
	if (!_wm)
		return;

	Common::Rect screen = _wm->getScreenBounds();

	uint32 flags = getBorderFlags();
	if (toCenter) {
		move((screen.width() - _dims.width()) / 2, (screen.height() - _dims.height()) / 2);
	} else if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
		move(_macBorder.getOffset().left, _macBorder.getOffset().top);
	} else {
		move(0, 0);
	}
}

void MacWindow::updateInnerDims() {
	// A minimized window remembers its place there
	if (_dims.isEmpty() || isMinimized())
		return;

	uint32 flags = getBorderFlags();

	if (_isCollapsed) {
		_innerDims.moveTo(_dims.left + _macBorder.getOffset().left, _dims.top + _macBorder.getOffset().top);
		return;
	}

	if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
		_innerDims = Common::Rect(
			_dims.left + _macBorder.getOffset().left,
			_dims.top + _macBorder.getOffset().top,
			_dims.right - _macBorder.getOffset().right,
			_dims.bottom - _macBorder.getOffset().bottom);
	} else {
		_innerDims = _dims;
		_innerDims.grow(-kBorderWidth);
	}
	// Prevent negative dimensions
	_innerDims.right = MAX(_innerDims.left, _innerDims.right);
	_innerDims.bottom = MAX(_innerDims.top, _innerDims.bottom);
}

void MacWindow::updateOuterDims() {
	if (_innerDims.isEmpty() || isMinimized())
		return;

	uint32 flags = getBorderFlags();

	if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
		_dims = Common::Rect(
			_innerDims.left - _macBorder.getOffset().left,
			_innerDims.top - _macBorder.getOffset().top,
			_innerDims.right + _macBorder.getOffset().right,
			_innerDims.bottom + _macBorder.getOffset().bottom);
	} else {
		_dims = _innerDims;
		_dims.grow(kBorderWidth);
	}

	// The title bar and the lower edge of the border
	if (_isCollapsed)
		_dims.bottom = _innerDims.top + 1;
}

void MacWindow::toggleCollapse() {
	_isCollapsed = !_isCollapsed;
	updateOuterDims();
	_borderIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::drawBorder() {
	resizeBorderSurface();

	_borderIsDirty = false;

	ManagedSurface *g = &_borderSurface;

	uint32 flags = getBorderFlags();

	if (_macBorder.hasBorder(flags)) {
		drawBorderFromSurface(g, flags);
	} else {
		warning("MacWindow: No Border Loaded");
		setBorderType(0xff);
		return;
	}

	if (_isBoxPressed && isTitleBox(_highlightedPart) && !_macBorder.isWindowsBorder() && getTitleBox(_highlightedPart).width() == 11) {
		const Common::Rect box = getTitleBox(_highlightedPart);
		_macBorder.drawPressedBox(g, Common::Point(box.left - _dims.left, box.top - _dims.top), _highlightedPart);
	}

	if (_highlightedPart == kBorderScrollUp || _highlightedPart == kBorderScrollDown) {
		_macBorder.drawScrollBar(g);

		_highlightedPart = kBorderNone;

		setHighlight(kBorderNone);
	}
}

void MacWindow::drawBorderFromSurface(ManagedSurface *g, uint32 flags) {
	g->clear(_wm->_colorGreen);

	if (_isCollapsed && !isMinimized()) {
		// The lowest line, its light and its shadow follow directly after the title bar
		const int edge = 3;
		ManagedSurface border(g->w, _innerDims.height() + _macBorder.getOffset().top + _macBorder.getOffset().bottom, g->format);
		border.clear(_wm->_colorGreen);

		_macBorder.blitBorderInto(border, flags);
		g->blitFrom(border, Common::Rect(0, 0, g->w, g->h - edge), Common::Point(0, 0));
		g->blitFrom(border, Common::Rect(0, border.h - edge, g->w, border.h), Common::Point(0, g->h - edge));
		return;
	}

	_macBorder.blitBorderInto(*g, flags);
}

void MacWindow::setTitle(const Common::String &title) {
	if (!_isTitleVisible) {
		// Title hidden right now, so don't propagate the change but just cache it up for later
		_shadowedTitle = title;
		return;
	}

	_title = title;
	_borderIsDirty = true;
	_macBorder.setTitle(title, _borderSurface.w);
}

void MacWindow::setTitleVisible(bool visible) {
	if (_isTitleVisible && !visible) {
		_shadowedTitle = _title;
		setTitle("");
		_isTitleVisible = visible;
	} else if (!_isTitleVisible && visible) {
		_title = _shadowedTitle;
		_isTitleVisible = visible;
		setTitle(_title);
	}
}

bool MacWindow::isTitleVisible() {
	return _isTitleVisible;
}

void MacWindow::drawPattern() {
	const byte *pat = _wm->getPatterns()[_pattern - 1];
	for (int y = 0; y < _composeSurface->h; y++) {
		for (int x = 0; x < _composeSurface->w; x++) {
			if (pat[y % 8] & (1 << (7 - (x % 8))))
				_composeSurface->setPixel(x, y, _wm->_colorBlack);
			else
				_composeSurface->setPixel(x, y, _wm->_colorWhite);
		}
	}
}

void MacWindow::setHighlight(WindowClick highlightedPart) {
	if (_highlightedPart == highlightedPart)
		return;

	_highlightedPart = highlightedPart;
	_borderIsDirty = true;
}

void MacWindow::setScroll(float scrollPos, float scrollSize) {
	_macBorder.setScroll(scrollPos, scrollSize);
	_borderIsDirty = true;
}

void MacWindow::loadBorder(Common::SeekableReadStream &file, uint32 flags, int lo, int ro, int to, int bo) {
	_macBorder.loadBorder(file, flags, lo, ro, to, bo);
}

void MacWindow::loadBorder(Common::SeekableReadStream &file, uint32 flags, const BorderOffsets &offsets) {
	_macBorder.loadBorder(file, flags, offsets);
}

void MacWindow::setBorder(Graphics::ManagedSurface *surface, uint32 flags, const BorderOffsets &offsets) {
	_macBorder.setBorder(surface, flags, offsets);
}

void MacWindow::resizeBorderSurface() {
	updateOuterDims();

	if (_borderSurface.w != _dims.width() || _borderSurface.h != _dims.height()) {
		_borderSurface.free();
		_borderSurface.create(_dims.width(), _dims.height(), _wm->_pixelformat);
	}
}

void MacWindow::setCloseable(bool closeable) {
	_closeable = closeable;
}

void MacWindow::drawBox(ManagedSurface *g, int x, int y, int w, int h) {
	Common::Rect r(x, y, x + w + 1, y + h + 1);

	g->fillRect(r, _wm->_colorWhite);
	g->frameRect(r, _wm->_colorBlack);
}

void MacWindow::fillRect(ManagedSurface *g, int x, int y, int w, int h, int color) {
	Common::Rect r(x, y, x + w, y + h);

	g->fillRect(r, color);
}

WindowClick MacWindow::isInBorder(int x, int y) const {
	if (isMacOS9Border() && _macBorder.getOffset().titleTop >= 0 && getTitleBox(kBorderCollapseButton).contains(x, y))
		return kBorderCollapseButton;

	if (_minimizable && _macBorder.isWindowsBorder() && getWindowsButton(2).contains(x, y))
		return kBorderCollapseButton;

	if (_isCollapsed)
		return isInCloseButton(x, y) ? kBorderCloseButton : _zoomable && isInZoomButton(x, y) ? kBorderMaximizeButton : kBorderBorder;

	if (getFrameEdges(x, y))
		return kBorderResizeButton;

	Common::Rect sizeBox(_innerDims.right - _sizeBox, _innerDims.bottom - _sizeBox, _innerDims.right, _innerDims.bottom);

	// It is a part of the border in Mac OS 9 and reaches to the edge of the window
	if (_sizeBox && isMacOS9Border()) {
		sizeBox.right = _dims.right;
		sizeBox.bottom = _dims.bottom;
	}

	if (sizeBox.contains(x, y))
		return kBorderResizeButton;

	if (_innerDims.contains(x, y))
		return kBorderInner;

	if (isInCloseButton(x, y))
		return kBorderCloseButton;

	if (_zoomable && isInZoomButton(x, y))
		return kBorderMaximizeButton;

	if (_resizable)
		if (isInResizeButton(x, y))
			return kBorderResizeButton;

	if (_scrollable)
	 	return isInScroll(x, y);

	return kBorderBorder;
}

enum {
	kFrameLeft = 1,
	kFrameTop = 2,
	kFrameRight = 4,
	kFrameBottom = 8
};

uint MacWindow::getFrameEdges(int x, int y) const {
	if (!_hasSizingFrame || !_macBorder.isWindowsBorder() || isMinimized() || isZoomed())
		return 0;

	const int frame = _macBorder.getOffset().left;
	Common::Rect inside(_dims);
	inside.grow(-frame);
	if (!_dims.contains(x, y) || inside.contains(x, y))
		return 0;

	// The corners reach as far as the title bar is high
	inside.grow(-18);
	return (x < inside.left ? kFrameLeft : x >= inside.right ? kFrameRight : 0) |
			(y < inside.top ? kFrameTop : y >= inside.bottom ? kFrameBottom : 0);
}

void MacWindow::dragFrame(const Common::Point &mouse) {
	const uint32 flags = getBorderFlags();
	const int minWidth = _macBorder.getMinWidth(flags), minHeight = _macBorder.getMinHeight(flags);
	const int dx = mouse.x - _draggedX, dy = mouse.y - _draggedY;
	Common::Rect dims(_dims);

	if (_frameEdges & kFrameLeft)
		dims.left = MIN(dims.left + dx, dims.right - minWidth);
	if (_frameEdges & kFrameTop)
		dims.top = MIN(dims.top + dy, dims.bottom - minHeight);
	if (_frameEdges & kFrameRight)
		dims.right = MAX(dims.right + dx, dims.left + minWidth);
	if (_frameEdges & kFrameBottom)
		dims.bottom = MAX(dims.bottom + dy, dims.top + minHeight);

	_draggedX += dims.left - _dims.left + dims.right - _dims.right;
	_draggedY += dims.top - _dims.top + dims.bottom - _dims.bottom;
	setDimensions(dims);
}

bool MacWindow::isInCloseButton(int x, int y) const {
	if (_macBorder.isWindowsBorder())
		return getWindowsButton(0).contains(x, y);

	int bLeft = kBorderWidth;
	int bTop = kBorderWidth;
	if (_macBorder.hasOffsets()) {
		bLeft = _macBorder.getOffset().left;
		bTop = _macBorder.getOffset().top;
	}

	if (_macBorder.getOffset().closeButtonTop > -1 && _macBorder.getOffset().closeButtonWidth > 0)
		return getTitleBox(kBorderCloseButton).contains(x, y);
	if (_macBorder.isInternalBorder())
		return false;

	return (x >= _innerDims.left - bLeft && x < _innerDims.left && y >= _innerDims.top - bTop && y < _innerDims.top);
}

// The mirror image of the close button on the Mac, to the left of it on Windows
bool MacWindow::isInZoomButton(int x, int y) const {
	if (_macBorder.isWindowsBorder())
		return getWindowsButton(1).contains(x, y);

	return getTitleBox(kBorderMaximizeButton).contains(x, y);
}

// From the right: close, maximize, minimize
Common::Rect MacWindow::getWindowsButton(int index) const {
	const BorderOffsets &offsets = _macBorder.getOffset();
	Common::Point pos(_innerDims.right - offsets.closeButtonLeft, _innerDims.top - offsets.closeButtonTop);
	if (isMinimized())
		pos = Common::Point(_dims.right - 3 - offsets.closeButtonLeft, _dims.top + 22 - offsets.closeButtonTop);
	if (index)
		pos.x -= offsets.closeButtonWidth * index + 2;
	return Common::Rect(pos, offsets.closeButtonWidth, offsets.closeButtonWidth - 2);
}

Common::Rect MacWindow::getTitleBox(WindowClick part) const {
	// Not all borders of Mac OS 9 have a close box
	if (part == kBorderCollapseButton)
		return Common::Rect(Common::Point(_innerDims.right - 10, _innerDims.top - 17), 11, 11);

	const BorderOffsets &offsets = _macBorder.getOffset();
	Common::Point pos(_innerDims.left + offsets.closeButtonLeft, _innerDims.top - offsets.closeButtonTop);
	if (part == kBorderMaximizeButton) {
		pos.x = _innerDims.right - offsets.closeButtonLeft - offsets.closeButtonWidth;
		if (isMacOS9Border())
			pos.x -= 16;	// The collapse box is to the right of it
	}

	return Common::Rect(pos, offsets.closeButtonWidth, offsets.closeButtonWidth);
}

void MacWindow::toggleMinimize() {
	_isCollapsed = !_isCollapsed;

	if (_isCollapsed) {
		// At the first free place from the left
		const int width = 160, height = 24;
		const Common::Rect screen = _wm->getScreenBounds();
		_dims = Common::Rect(Common::Point(screen.left, screen.bottom - height), width, height);

		for (bool isTaken = true; isTaken && _dims.right + width <= screen.right;) {
			isTaken = false;
			for (const auto &window : _wm->getWindowStack())
				isTaken |= window != this && window->isVisible() && window->getDimensions() == _dims;
			if (isTaken)
				_dims.translate(width, 0);
		}
	} else {
		updateOuterDims();
	}

	_borderIsDirty = true;
	_contentIsDirty = true;
	_wm->setFullRefresh(true);
}

void MacWindow::toggleZoom() {
	if (isMinimized()) {
		toggleMinimize();
		if (isZoomed())
			return;
	}

	Common::Rect dims = _unzoomedDims;
	_unzoomedDims = Common::Rect();

	if (dims.isEmpty()) {
		const BorderOffsets &offsets = _macBorder.getOffset();
		_unzoomedDims = _innerDims;
		dims = _wm->getScreenBounds();
		dims = Common::Rect(dims.left + offsets.left, dims.top + offsets.top, dims.right - offsets.right, dims.bottom - offsets.bottom);
	}

	setInnerDimensions(dims);
	setTitle(_title);
}

bool MacWindow::isInResizeButton(int x, int y) const {
	int bRight = kBorderWidth;
	int bBottom = kBorderWidth;
	if (_macBorder.hasOffsets()) {
		bRight = _macBorder.getOffset().right;
		bBottom = _macBorder.getOffset().bottom;
	}
	if (_macBorder.getOffset().resizeButtonTop > -1 && _macBorder.getOffset().resizeButtonHeight > 0) {
		int resizeButtonTop = _macBorder.getOffset().resizeButtonTop;
		int resizeHeight = _macBorder.getOffset().resizeButtonHeight;

		if (bBottom != resizeButtonTop) {
			return (x >= _innerDims.right && x < _innerDims.right + bRight && y >= _innerDims.bottom - resizeHeight && y < _innerDims.bottom);
		}
	}
	return (x >= _innerDims.right && x < _innerDims.right + bRight && y >= _innerDims.bottom && y < _innerDims.bottom + bBottom);
}

WindowClick MacWindow::isInScroll(int x, int y) const {
	int bTop = kBorderWidth;
	int bRight = kBorderWidth;
	int bBottom = kBorderWidth;
	if (_macBorder.hasOffsets()) {
		bTop = _macBorder.getOffset().top;
		bRight = _macBorder.getOffset().right;
		bBottom = _macBorder.getOffset().bottom;
	}

	if (x >= _innerDims.right && x < _innerDims.right + bRight) {
		if (y < _innerDims.top - bTop)
			return kBorderBorder;

		if (y >= _innerDims.bottom + bBottom)
			return kBorderBorder;

		if (y >= _innerDims.top + _innerDims.height() / 2)
			return kBorderScrollDown;

		return kBorderScrollUp;
	}

	if (y >= _innerDims.bottom && y < _innerDims.bottom + bBottom) {
		if (x < _innerDims.left - bTop)
			return kBorderBorder;

		if (x >= _innerDims.right + bRight)
			return kBorderBorder;

		if (x >= _innerDims.left + _innerDims.width() / 2)
			return kBorderScrollRight;

		return kBorderScrollLeft;
	}

	return kBorderBorder;
}

bool MacWindow::processEvent(Common::Event &event) {
	WindowClick click = _beingResized && (_sizeBox || _frameEdges) ? kBorderResizeButton : isInBorder(event.mouse.x, event.mouse.y);

	bool result = false;

	// The first click on a window of the Mac only activates it
	if (event.type == Common::EVENT_LBUTTONDOWN && !_wasActive && isTitleBox(click) && !_macBorder.isWindowsBorder())
		click = kBorderNone;

	if (isTitleBox(_highlightedPart)) {
		const bool isInside = click == _highlightedPart;
		if (event.type == Common::EVENT_MOUSEMOVE) {
			if (isInside != _isBoxPressed)
				_borderIsDirty = true;
			_isBoxPressed = isInside;
			return true;
		}

		if (event.type == Common::EVENT_LBUTTONUP && !isInside) {
			setHighlight(kBorderNone);
			return true;
		}
	}

	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		// Text fields keep the focus and the selection
		if (_wm->_mouseDown && _wm->_hoveredWidget && !_wm->_hoveredWidget->isEditable() && !_wm->_hoveredWidget->_dims.contains(event.mouse.x - _dims.left, event.mouse.y - _dims.top)) {
			_wm->_hoveredWidget->setActive(false);
			// since we de-active the hoveredWidget, so we need to check whether it's the activeWidget of wm
			if (_wm->getActiveWidget() == _wm->_hoveredWidget)
				_wm->setActiveWidget(nullptr);
			_wm->_hoveredWidget = nullptr;
		}

		if (_beingDragged && _draggable) {
			_dims.translate(event.mouse.x - _draggedX, event.mouse.y - _draggedY);
			updateInnerDims();

			_draggedX = event.mouse.x;
			_draggedY = event.mouse.y;

			_wm->setFullRefresh(true);
		}

		if (_beingResized && _frameEdges) {
			// shortcut: Windows only drags an outline, and the pointer shows the direction
			dragFrame(event.mouse);
			setTitle(_title);
			if (_callback)
				(*_callback)(click, event, _dataPtr);
		} else if (_beingResized) {
			int minWidth = _borderWidth * 4;
			int minHeight = minWidth;

			uint32 flags = getBorderFlags();
			if (_macBorder.hasBorder(flags) && _macBorder.hasOffsets()) {
				minWidth = MAX(minWidth, _macBorder.getMinWidth(flags));
				minHeight = MAX(minHeight, _macBorder.getMinHeight(flags));
			}

			resize(MAX(minWidth, _dims.width()  + event.mouse.x - _draggedX),
				   MAX(minHeight, _dims.height() + event.mouse.y - _draggedY));

			setTitle(_title);

			_draggedX = event.mouse.x;
			_draggedY = event.mouse.y;

			_wm->setFullRefresh(true);

			if (_callback)
				(*_callback)(click, event, _dataPtr);
		}
		break;
	case Common::EVENT_LBUTTONDOWN:
		setHighlight(click);
		_isBoxPressed = isTitleBox(click);

		if (click == kBorderBorder) {
			_beingDragged = true;
			_pressedPos = Common::Point(_dims.left, _dims.top);

			_draggedX = event.mouse.x;
			_draggedY = event.mouse.y;
		}

		if (click == kBorderResizeButton) {
			_beingResized = true;
			_frameEdges = getFrameEdges(event.mouse.x, event.mouse.y);
			_pressedPos = Common::Point(_dims.left, _dims.top);

			_draggedX = _resizeDistance < 0 || _frameEdges ? event.mouse.x : _innerDims.right - _resizeDistance;
			_draggedY = _resizeDistance < 0 || _frameEdges ? event.mouse.y : _innerDims.bottom - _resizeDistance;
		}

		if (click == kBorderCloseButton && _closeable) {
			_wm->removeWindow(this);
		}

		break;
	case Common::EVENT_LBUTTONUP:
		if (isTitleBox(click) && _highlightedPart != click)
			click = kBorderBorder;	// Pressed somewhere else

		// On Windows a click alone does not move the window
		if (_beingDragged && _macBorder.isWindowsBorder() && _pressedPos == Common::Point(_dims.left, _dims.top)) {
			_beingDragged = false;

			if (isMinimized() && click == kBorderBorder) {
				const uint32 now = g_system->getMillis();
				if (_lastBarClick && now - _lastBarClick < 500)
					click = kBorderCollapseButton;	// A double click brings it back
				_lastBarClick = click == kBorderBorder ? now : 0;
			}
		}

		if (click == kBorderMaximizeButton)
			toggleZoom();
		if (click == kBorderCollapseButton) {
			if (_macBorder.isWindowsBorder())
				toggleMinimize();
			else
				toggleCollapse();
		}

		if (_beingDragged || _beingResized) {
			WindowClick click1 = _beingDragged ? kBorderDragged : kBorderResized;
			if (_callback)
				_callback(click1, event, _dataPtr);
		}

		_beingDragged = false;
		_beingResized = false;
		_frameEdges = 0;

		setHighlight(kBorderNone);
		break;

	case Common::EVENT_KEYDOWN:
		if (_callback)
			result = _callback(kBorderNone, event, _dataPtr);

		if (!_editable && !(_wm->getActiveWidget() && _wm->getActiveWidget()->isEditable()))
			return result;

		if (_wm->getActiveWidget()) {
			if (_callback) {
				return result && _wm->getActiveWidget()->processEvent(event);
			} else {
				return _wm->getActiveWidget()->processEvent(event);
			}
		}

		return result;

	case Common::EVENT_WHEELUP:
	case Common::EVENT_WHEELDOWN:
		if (_callback)
			result = _callback(kBorderNone, event, _dataPtr);

		if (_wm->getActiveWidget() && _wm->getActiveWidget()->processEvent(event))
			return true;
		return result;

	default:
		if (_callback)
			return _callback(kBorderNone, event, _dataPtr);

		return false;
	}

	event.mouse.x -= _dims.left;
	event.mouse.y -= _dims.top;

	MacWidget *w = findEventHandler(event, -_dims.left + _innerDims.left, -_dims.top + _innerDims.top);
	MacWidget *active = _wm->getActiveWidget();
	if ((event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONUP) && active && active->isTrackingMouse()) {
		// Text is also selected while the mouse is outside of it, even in another window
		Common::Event ev(event);
		ev.mouse += Common::Point(_dims.left, _dims.top) - active->getAbsolutePos();
		result = active->processEvent(ev);
	} else if (w && w != this) {
		_wm->_hoveredWidget = w;

		if (w->processEvent(event))
			result = true;
	}

	if (_callback)
		result = (*_callback)(click, event, _dataPtr) || result;
	return result;
}

void MacWindow::setBorderType(int borderType) {
	_borderType = borderType;
	if (borderType < 0) {
		_macBorder.disableBorder();
	} else {
		_macBorder.setBorderType(borderType);
	}
	_borderIsDirty = true;
}

void MacWindow::loadInternalBorder(uint32 flags) {
	_macBorder.loadInternalBorder(flags);
}

void MacWindow::addDirtyRect(const Common::Rect &r) {
	if (!r.isValidRect())
		return;

	Common::Rect bounds = r;
	bounds.clip(Common::Rect(_innerDims.width(), _innerDims.height()));

	if (bounds.width() > 0 && bounds.height() > 0)
		_dirtyRects.push_back(bounds);
}

void MacWindow::markAllDirty() {
	_dirtyRects.clear();
	_dirtyRects.push_back(Common::Rect(_composeSurface->w, _composeSurface->h));
}

void MacWindow::mergeDirtyRects() {
	Common::List<Common::Rect>::iterator rOuter, rInner;

	// Process the dirty rect list to find any rects to merge
	for (rOuter = _dirtyRects.begin(); rOuter != _dirtyRects.end(); ++rOuter) {
		rInner = rOuter;
		while (++rInner != _dirtyRects.end()) {

			if (rOuter->intersects(*rInner)) {
				// These two rectangles overlap, so merge them
				rOuter->extend(*rInner);

				// remove the inner rect from the list
				_dirtyRects.erase(rInner);

				// move back to beginning of list
				rInner = rOuter;
			}
		}
	}
}

Common::Rect MacWindow::getDirtyRectBounds() {
	Common::Rect result;
	if (_dirtyRects.size() == 0)
		return result;
	result = Common::Rect(_dirtyRects.front());
	for (auto &r : _dirtyRects) {
		result.extend(r);
	}
	return result;
}

} // End of namespace Graphics
