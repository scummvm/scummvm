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

#include "common/timer.h"
#include "common/system.h"

#include "graphics/primitives.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macmenu.h"
#include "graphics/macgui/macbutton.h"
#include "graphics/macgui/macwidget.h"
#include "graphics/macgui/macwindow.h"

namespace Graphics {

MacButton::MacButton(MacButtonType buttonType, TextAlign textAlignment, MacWidget *parent, int x, int y, int w, int h, MacWindowManager *wm, const Common::U32String &s, const MacFont *macFont, int fgcolor, int bgcolor) :
	MacText(parent, x, y, w, h, wm, s, macFont, fgcolor, bgcolor, w, textAlignment), _pd(Graphics::MacPlotData(_composeSurface, nullptr, &_wm->getPatterns(), 1, 0, 0, {1, 1}, bgcolor, true)) {

	_buttonType = buttonType;
	init();
}

void MacButton::init() {
	_invertInner = false;
	_checkBoxType = 0;
	_checkBoxAccess = 0;

	switch (_buttonType) {
	case kCheckBox:
		_dims.right += 16;
		break;
	case kRound:
		_dims.right += 4;
		_dims.bottom += 4;
		break;
	case kRadio:
		_dims.right += 16;
		break;
	}

	_composeSurface->create(_dims.width(), _dims.height(), _wm->_pixelformat);
	_composeSurface->clear(_bgcolor);
}

// The right and bottom edges belong to the button. No pixel is drawn twice, as it can be inverted.
void MacButton::drawPushButton(const Common::Rect &r, uint32 color, bool filled, MacPlotData *pd) {
	// The first pixels of QuickDraw's round corners with a diameter of 10 and 12
	static const int kCornerRows = 5;
	static const int corners[2][kCornerRows] = { { 3, 1, 1, 0, 0 }, { 4, 2, 1, 1, 0 } };
	const int *corner = corners[_isOldStyle ? 1 : 0];

	Primitives &primitives = _wm->getDrawPrimitives();
	for (int y = r.top; y <= r.bottom; y++) {
		const int row = MIN(y - r.top, r.bottom - y);
		const int start = row < kCornerRows ? corner[row] : 0;
		if (filled || row == 0) {
			primitives.drawHLine(r.left + start, r.right - start, y, color, pd);
		} else {
			// Up to the start of the row above, so that the line has no gaps
			const int end = row < kCornerRows ? MAX(start, corner[row - 1] - 1) : 0;
			primitives.drawHLine(r.left + start, r.left + end, y, color, pd);
			primitives.drawHLine(r.right - end, r.right - start, y, color, pd);
		}
	}
}

void MacButton::setActive(bool active) {
	if (active == _active)
		return;

	MacWidget::setActive(active);
	if (_composeSurface)
		_contentIsDirty = true;
}

// whether to use getDrawPrimitives or getDrawInvertPrimitives to draw invert pixel, maybe depends on the pattle we are using
void MacButton::invertOuter() {
	Common::Rect r(_dims.width() - 1, _dims.height() - 1);

	Primitives &primitives = _wm->getDrawPrimitives();

	switch (_buttonType) {
	case kCheckBox: {
		Common::Rect c = Common::Rect(r.left + 1, r.top + 3, r.left + 10, r.top + 12);
		primitives.drawRect1(c, _wm->_colorWhite, &_pd);
		break;
	}
	case kRound:
		// VideoWorks keeps the frame
		if (_isOldStyle)
			r.grow(-1);
		drawPushButton(r, _wm->_colorWhite, true, &_pd);
		break;
	case kRadio:
		primitives.drawEllipse(r.left + 1, r.top + 3, r.left + 10, r.top + 12, _wm->_colorWhite, false, &_pd);

		// Together with the frame it is a ring of two pixels without gaps
		primitives.drawPoint(r.left + 2, r.top + 4, _wm->_colorWhite, &_pd);
		primitives.drawPoint(r.left + 9, r.top + 4, _wm->_colorWhite, &_pd);
		primitives.drawPoint(r.left + 2, r.top + 11, _wm->_colorWhite, &_pd);
		primitives.drawPoint(r.left + 9, r.top + 11, _wm->_colorWhite, &_pd);
		break;
	}
}

void MacButton::setCheckBoxType(int type) {
	// Boxes on the screen keep their look until they are drawn the next time
	_checkBoxType = type;
}

void MacButton::invertInner() {
	Common::Rect r(_dims.width() - 1, _dims.height() - 1);
	Common::Rect checkbox;

	Primitives &primitives = _wm->getDrawPrimitives();

	switch (_buttonType) {
	case kCheckBox:
		switch (_checkBoxType) {
		case kCBNormal:
			primitives.drawLine(r.left + 1, r.top + 3, r.left + 10, r.top + 12, _wm->_colorWhite, &_pd);
			primitives.drawLine(r.left + 1, r.top + 12, r.left + 10, r.top + 3, _wm->_colorWhite, &_pd);
			break;
		case kCBInsetBlack:
			checkbox = Common::Rect(r.left + 2, r.top + 4, r.left + 2 + 7, r.top + 4 + 7);
			primitives.drawFilledRect1(checkbox, _wm->_colorWhite, &_pd);
			break;
		case kCBFilledBlack:
			checkbox = Common::Rect(r.left + 1, r.top + 3, r.left + 1 + 9, r.top + 3 + 9);
			primitives.drawFilledRect1(checkbox, _wm->_colorWhite, &_pd);
			break;
		}
		break;
	case kRound:
		break;
	case kRadio:
		// An oval of 6x6, each pixel is inverted once
		for (int y = 0; y < 6; y++) {
			const int inset = y == 0 || y == 5 ? 1 : 0;
			primitives.drawHLine(r.left + 3 + inset, r.left + 8 - inset, r.top + 5 + y, 0, &_pd);
		}
		break;
	}
}

void MacButton::setHilite(bool hilite) {
	if (hilite == _invertInner)
		return;
	_invertInner = hilite;
	_contentIsDirty = true;
}

ManagedSurface *MacButton::getOutlineMask() {
	if (_buttonType != kRound)
		return nullptr;

	if (_outlineMask.w != _dims.width() || _outlineMask.h != _dims.height()) {
		// The primitives draw in the format of the window manager only
		ManagedSurface shape(_dims.width(), _dims.height(), _wm->_pixelformat);
		shape.clear(_wm->_colorWhite);
		MacPlotData pd(&shape, nullptr, &_wm->getPatterns(), 1, 0, 0, {1, 1}, 0);
		drawPushButton(Common::Rect(_dims.width() - 1, _dims.height() - 1), _wm->_colorBlack, true, &pd);

		_outlineMask.create(_dims.width(), _dims.height(), PixelFormat::createFormatCLUT8());
		for (int y = 0; y < shape.h; y++)
			for (int x = 0; x < shape.w; x++)
				_outlineMask.setPixel(x, y, shape.getPixel(x, y) == _wm->_colorWhite ? 0 : 0xff);
	}
	return &_outlineMask;
}

bool MacButton::draw(bool forceRedraw) {
	if (!_contentIsDirty && !forceRedraw)
		return false;

	MacText::draw();
	Common::Rect r(_dims.width() - 1, _dims.height() - 1);
	Graphics::MacPlotData pd(_composeSurface, nullptr, &_wm->getPatterns(), 1, 0, 0, {1, 1}, 0);

	Primitives &primitives = _wm->getDrawPrimitives();

	switch (_buttonType) {
	case kCheckBox: {
		Common::Rect c = Common::Rect(r.left, r.top + 2, r.left + 11, r.top + 2 + 11);
		primitives.drawRect1(c, _wm->_colorBlack, &pd);
		break;
	}
	case kRound:
		drawPushButton(r, _wm->_colorBlack, false, &pd);
		break;
	case kRadio:
		primitives.drawEllipse(r.left, r.top + 2, r.left + 11, r.top + 13, _wm->_colorBlack, false, &pd);
		break;
	}

	if (_active && !_editable)	// Fields which look like a button are active while they are edited
		invertOuter();
	if (_invertInner)
		invertInner();

	return true;
}

bool MacButton::draw(ManagedSurface *g, bool forceRedraw) {
	if (!MacButton::draw(forceRedraw))
		return false;

	g->transBlitFrom(*_composeSurface, _composeSurface->getBounds(), Common::Point(_dims.left, _dims.top), _wm->_colorGreen2);

	return true;
}

bool MacButton::processEvent(Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		if (_wm->_mouseDown) {
			if (_wm->_mode & kWMModeButtonDialogStyle)
				return true;
			else if (!_wm->_hilitingWidget)
				return true;
			// hovered widget in macwindow will help us set the button status to non-active.
			// so we only care about setting active here is ok.

			setActive(true);
		}
		break;
	case Common::EVENT_LBUTTONDOWN:
		setActive(true);
		_wm->_hilitingWidget = true;
		break;
	case Common::EVENT_LBUTTONUP:
		setActive(false);

		switch (_checkBoxAccess) {
		case 0:
			_invertInner = !_invertInner;
			break;
		case 1:
			_invertInner = true;
			break;
		case 2:
			// no op, type 2 will prevent user from setting checkboxes
			break;
		default:
			warning("MacButton::processEvent can not handle checkBoxAccess with type %d", _checkBoxAccess);
			break;
		}

		_contentIsDirty = true;

		_wm->_hilitingWidget = false;
		break;
	default:
		warning("MacButton:: processEvent: Event not handled");
	}
	return false;
}

// we won't have the text with _border and _gutter in macbutton now.
// so for the override of calculateOffset, we are passing the border and gutter which depends on buttonType
// maybe we can cache this for optimization
Common::Point MacButton::calculateOffset() {
	int x = 0, y = 0;
	switch (_buttonType) {
	case kCheckBox:
		x = 16;
		break;
	case kRound:
		x = 2;
		y = 2;
		break;
	case kRadio:
		x = 16;
		break;
	}
	return Common::Point(x, y);
}

} // End of namespace Graphics
