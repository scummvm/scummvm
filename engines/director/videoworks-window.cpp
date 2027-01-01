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

#include "graphics/font.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/videoworks-window.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"

namespace Director {

enum {
	kBarSize = 16,		// With the frame, which is shared with the border of the window
	kSizeBoxSize = 15,
	kInfoHeight = 21,
	kStepDelay = 35		// Measured
};

WindowVW::WindowVW(Graphics::MacWindowManager *wm) : MacWindow(wm->getNextId(), false, false, false, wm) {
	setVisible(false);
}

void WindowVW::reset(int style, bool hasCloseBox, bool hasInfo, int items, int used, int available) {
	hide();
	setBorderType(CLIP(style, 0, 16));
	_hasScrollBars = style == 0 || style == 8;
	_hasCloseBox = hasCloseBox;
	_hasInfo = hasInfo;
	_info[0] = items;
	_info[1] = used;
	_info[2] = available;

	_bars[0] = _bars[1] = ScrollBar();
	setSizeBox(_hasScrollBars ? kSizeBoxSize : 0);
	setMember(nullptr);

	// The first ranges of the scroll bars come from this size, not from the sprite
	setInnerDimensions(Common::Rect(50, 50, 200, 200));
	updatePages();
}

void WindowVW::show(const Common::Rect &rect) {
	const Common::Rect &stage = g_director->getStage()->getMacWindow()->getInnerDimensions();
	Common::Rect dims(rect);
	dims.translate(stage.left, stage.top);
	if ((isVisible() && dims == _innerDims) || _wm->_mouseDown)
		return;

	setInnerDimensions(dims);
	updatePages();
	setVisible(true);
	_wm->setActiveWindow(getId());
}

void WindowVW::hide() {
	_part = kPartNone;
	_closing = false;
	if (!isVisible())
		return;
	setVisible(false);
	_wm->setActiveWindow(g_director->getStage()->getMacWindow()->getId());
}

void WindowVW::setMember(BitmapCastMember *member) {
	_picture.free();
	_areaSize = Common::Point();

	if (member) {
		member->load();
		const Common::Rect &image = member->_initialRect, &area = member->_boundingRect;
		Common::Rect size(image.width(), image.height());
		Graphics::MacWidget *widget = member->createWidget(size, nullptr, kBitmapSprite);
		if (widget)
			_picture.copyFrom(*widget->getSurface());

		delete widget;
		_pictureRect = size;
		_pictureRect.translate(image.left - area.left, image.top - area.top);
		_areaSize = Common::Point(area.width(), area.height());
		updateRanges();
	}

	setContentDirty(true);
}

Common::Rect WindowVW::getContentRect() const {
	const int border = _hasScrollBars ? kSizeBoxSize : 0;
	const int top = _hasInfo ? kInfoHeight : 0;
	return Common::Rect(0, top, MAX(_innerDims.width() - border, 0), MAX(_innerDims.height() - border, top));
}

Common::Rect WindowVW::getBarRect(bool vertical) const {
	const int w = _innerDims.width(), h = _innerDims.height();
	const int top = _hasInfo ? kInfoHeight - 1 : -1;
	if (vertical)
		return Common::Rect(w - kSizeBoxSize, top, w + 1, MAX(h - kSizeBoxSize + 1, top));
	return Common::Rect(-1, h - kSizeBoxSize, MAX(w - kSizeBoxSize + 1, -1), h + 1);
}

void WindowVW::updatePages() {
	const Common::Rect content = getContentRect();
	_bars[0].page = content.width() / 2;
	_bars[1].page = content.height() / 2;
	setContentDirty(true);
}

// Not called when the sprite changes the size: the bars keep their state until the next click
void WindowVW::updateRanges() {
	const int hidden[] = { _areaSize.x - (_innerDims.width() - kSizeBoxSize), _areaSize.y - (_innerDims.height() - kSizeBoxSize) };
	for (int i = 0; i < 2; i++) {
		const int range = MAX(hidden[i], _bars[i].value);
		_bars[i].active = range > 0;
		if (range > 0)
			_bars[i].max = range;
	}

	setContentDirty(true);
}

void WindowVW::resize(int w, int h) {
	MacWindow::resize(w, h);
	updatePages();
	updateRanges();
}

int WindowVW::getThumbPos(bool vertical) const {
	const Common::Rect rect = getBarRect(vertical);
	const ScrollBar &bar = _bars[vertical];
	const int way = MAX(0, (vertical ? rect.height() : rect.width()) - 3 * kBarSize);
	return kBarSize + (bar.max ? way * CLIP(bar.value, 0, bar.max) / bar.max : 0);
}

WindowVW::Part WindowVW::getPart(bool vertical, int pos) const {
	const Common::Rect rect = getBarRect(vertical);
	const int length = vertical ? rect.height() : rect.width(), thumb = getThumbPos(vertical);
	if (!_bars[vertical].active || pos < 0 || pos >= length)
		return kPartNone;
	if (pos < kBarSize)
		return kPartLineBack;
	if (pos >= length - kBarSize)
		return kPartLineForward;

	return pos < thumb ? kPartPageBack : pos >= thumb + kBarSize ? kPartPageForward : kPartThumb;
}

void WindowVW::scrollStep() {
	ScrollBar &bar = _bars[_partVertical];
	const bool isPage = _part == kPartPageBack || _part == kPartPageForward;
	const int step = isPage ? bar.page : MAX(1, bar.page / 8);
	const int direction = _part == kPartLineBack || _part == kPartPageBack ? -1 : 1;
	bar.value = CLIP(bar.value + direction * step, 0, bar.max);
	_nextStep = g_system->getMillis() + kStepDelay;
	setContentDirty(true);
}

bool WindowVW::processEvent(Common::Event &event) {
	if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP)	// They are for the movie
		return g_director->getStage()->getMacWindow()->processEvent(event);

	const Common::Point pos(event.mouse.x - _innerDims.left, event.mouse.y - _innerDims.top);
	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		_closing = _hasCloseBox && isInBorder(event.mouse.x, event.mouse.y) == Graphics::kBorderCloseButton;

		for (int i = 0; i < 2 && _hasScrollBars; i++) {
			const Common::Rect rect = getBarRect(i);
			if (!rect.contains(pos))
				continue;

			const int offset = i ? pos.y - rect.top : pos.x - rect.left;
			_part = getPart(i, offset);
			_partVertical = i;
			_thumbOffset = offset - getThumbPos(i);

			if (_part != kPartNone && _part != kPartThumb)
				scrollStep();
			if (_part != kPartNone)
				return true;
		}
		break;

	case Common::EVENT_MOUSEMOVE:
		if (_part == kPartThumb) {
			const Common::Rect rect = getBarRect(_partVertical);
			const int offset = _partVertical ? pos.y - rect.top : pos.x - rect.left;
			const int way = (_partVertical ? rect.height() : rect.width()) - 3 * kBarSize;
			ScrollBar &bar = _bars[_partVertical];
			if (way > 0)
				bar.value = CLIP(offset - _thumbOffset - kBarSize, 0, way) * bar.max / way;
			setContentDirty(true);
		}

		if (_part != kPartNone)
			return true;
		break;

	case Common::EVENT_LBUTTONUP:
		if (_part != kPartNone) {
			_part = kPartNone;
			updateRanges();
			return true;
		}

		if (_closing && isInBorder(event.mouse.x, event.mouse.y) == Graphics::kBorderCloseButton) {
			setHighlight(Graphics::kBorderNone);
			hide();
			return true;
		}

		_closing = false;
		break;

	default:
		break;
	}

	MacWindow::processEvent(event);

	return true;
}

void WindowVW::drawInfo() {
	static const char *const names[] = { " items", "K in disk", "K available" };
	const int w = _innerDims.width();
	const Graphics::MacFont macFont(Graphics::kMacFontGeneva, 9);
	const Graphics::Font *font = _wm->_fontMan->getFont(macFont);
	for (int i = 0; i < 3; i++) {
		const Common::String text = Common::String::format("%d%s", _info[i], names[i]);
		const int width = font->getStringWidth(text);
		const int x = i == 0 ? 5 : i == 1 ? w / 2 - width / 2 : w - width - 5;
		font->drawString(_composeSurface, text, x, 12 - font->getFontAscent(), width, _wm->_colorBlack);
	}

	_composeSurface->hLine(0, kInfoHeight - 3, w - 1, _wm->_colorBlack);
	_composeSurface->hLine(0, kInfoHeight - 1, w - 1, _wm->_colorBlack);
}

void drawMacScrollBar(Graphics::ManagedSurface *surface, const Common::Rect &rect, bool vertical, int thumb, bool isEnabled, bool isActive, int pressedArrow, const Common::Point &pattern) {
	static const uint16 arrow[] = { 0x0100, 0x0280, 0x0440, 0x0820, 0x1010, 0x2008, 0x783c, 0x0820, 0x0820, 0x0820, 0x0fe0 };
	static const uint16 fullArrow[] = { 0x0100, 0x0380, 0x07c0, 0x0fe0, 0x1ff0, 0x3ff8, 0x7ffc, 0x0fe0, 0x0fe0, 0x0fe0, 0x0fe0 };
	Graphics::MacWindowManager *wm = g_director->_wm;
	const int length = vertical ? rect.height() : rect.width();
	const bool active = isEnabled && isActive;

	for (int along = 0; along < length; along++) {
		for (int across = 0; across < kBarSize; across++) {
			const bool atEdge = across == 0 || across == kBarSize - 1 || along == 0 || along == length - 1;
			const int inThumb = along - thumb;
			bool black = atEdge || along == kBarSize - 1 || along == length - kBarSize;
			if (!isActive) {
				black = atEdge;
			} else if (along < kBarSize || along >= length - kBarSize) {
				const int row = MIN(along, length - 1 - along) - 2;
				const uint16 *rows = pressedArrow == (along < kBarSize ? -1 : 1) ? fullArrow : arrow;
				if (row >= 0 && row < ARRAYSIZE(arrow))
					black |= (rows[row] & (0x8000 >> across)) != 0;
			} else if (active && inThumb >= 0 && inThumb < kBarSize) {
				black |= inThumb == 0 || inThumb == kBarSize - 1 || across == 1 || across == kBarSize - 2;
			} else if (active) {
				const int x = pattern.x + (vertical ? across : along), y = pattern.y + (vertical ? along : across);
				black |= (x & 3) == (y & 1 ? 2 : 0);
			}

			const int x = rect.left + (vertical ? across : along), y = rect.top + (vertical ? along : across);
			if (surface->getBounds().contains(x, y))
				surface->setPixel(x, y, black ? wm->_colorBlack : wm->_colorWhite);
		}
	}
}

void WindowVW::drawScrollBar(bool vertical) {
	drawMacScrollBar(_composeSurface, getBarRect(vertical), vertical, getThumbPos(vertical), _bars[vertical].active, isActive());
}

void WindowVW::drawSizeBox() {
	const int x = _innerDims.width() - kSizeBoxSize, y = _innerDims.height() - kSizeBoxSize;
	_composeSurface->hLine(x, y, x + kSizeBoxSize - 1, _wm->_colorBlack);
	_composeSurface->vLine(x, y, y + kSizeBoxSize - 1, _wm->_colorBlack);
	if (!isActive())
		return;

	const Common::Rect small(x + 3, y + 3, x + 10, y + 10), large(x + 5, y + 5, x + 13, y + 13);
	_composeSurface->frameRect(large, _wm->_colorBlack);
	_composeSurface->fillRect(small, _wm->_colorWhite);
	_composeSurface->frameRect(small, _wm->_colorBlack);
}

bool WindowVW::draw(bool forceRedraw) {
	if (_part != kPartNone && _part != kPartThumb && g_system->getMillis() >= _nextStep) {
		// Only while the pointer is on this part
		const Common::Point mouse = g_system->getEventManager()->getMousePos();
		const Common::Rect rect = getBarRect(_partVertical);
		const Common::Point pos(mouse.x - _innerDims.left, mouse.y - _innerDims.top);
		if (rect.contains(pos) && getPart(_partVertical, _partVertical ? pos.y - rect.top : pos.x - rect.left) == _part)
			scrollStep();
	}

	const bool redraw = _contentIsDirty || _borderIsDirty || forceRedraw;
	if (!MacWindow::draw(forceRedraw))
		return false;
	if (!redraw || !_innerDims.width() || !_innerDims.height())
		return true;

	_composeSurface->clear(_wm->_colorWhite);
	const Common::Rect content = getContentRect();
	if (!content.isEmpty() && _picture.w && _picture.h) {
		Graphics::ManagedSurface area(*_composeSurface, content);
		area.blitFrom(_picture, Common::Point(_pictureRect.left - _bars[0].value, _pictureRect.top - _bars[1].value));
	}

	if (_hasInfo)
		drawInfo();

	if (_hasScrollBars) {
		drawScrollBar(false);
		drawScrollBar(true);
		drawSizeBox();
	}

	return true;
}

WindowVW *DirectorEngine::getWindowVW() {
	if (!_windowVW) {
		_windowVW = new WindowVW(_wm);		// Belongs to the window manager
		_wm->addWindowInitialized(_windowVW);
	}
	return _windowVW;
}

void LB::b_vwWindowStyle(int nargs) {
	int args[6] = { 0, 0, 0, 0, 0, 0 };
	while (nargs > 0) {
		const Datum d = g_lingo->pop();
		if (--nargs < ARRAYSIZE(args))
			args[nargs] = d.asInt();
	}
	g_director->getWindowVW()->reset(args[0], args[1], args[2], args[3], args[4], args[5]);
}

void LB::b_vwWindowTitle(int nargs) {
	g_director->getWindowVW()->setTitle(g_lingo->pop().asString());
}

void LB::b_vwDisplayCast(int nargs) {
	const CastMemberID id(g_lingo->pop().asInt(), DEFAULT_CAST_LIB);
	CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
	if (!member || member->_type != kCastBitmap) {
		warning("LB::b_vwDisplayCast(): %s is not a bitmap", id.asString().c_str());
		return;
	}
	g_director->getWindowVW()->setMember((BitmapCastMember *)member);
}

void LB::b_vwHideWindow(int nargs) {
	g_director->getWindowVW()->hide();
}

void Score::showWindowVW() {
	const int kShowWindow = 9;
	for (auto &channel : _channels)
		if (channel->_sprite->_scriptId.member == kShowWindow && channel->_sprite->_spriteType != kInactiveSprite)
			g_director->getWindowVW()->show(channel->getBbox());
}

} // End of namespace Director
