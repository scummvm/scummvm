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

#include "graphics/views/gfx_surface.h"
#include "graphics/views/events.h"

namespace Graphics {
namespace Views {

GfxSurface::GfxSurface() : Graphics::ManagedSurface() {
	_font = Common::SharedPtr<Graphics::Font>(g_events->createFont());
}

GfxSurface::GfxSurface(Graphics::ManagedSurface &surf, const Common::Rect &bounds) : Graphics::ManagedSurface(surf, bounds) {
	_font = Common::SharedPtr<Graphics::Font>(g_events->createFont());
}

GfxSurface::GfxSurface(const GfxSurface &surf) : Graphics::ManagedSurface(),
		_font(surf._font), _textPos(surf._textPos), _textColor(surf._textColor),
		_bgColor(surf._bgColor), _scrollable(surf._scrollable) {
	copyFrom(surf);
}

GfxSurface &GfxSurface::operator=(const GfxSurface &surf) {
	if (this != &surf) {
		copyFrom(surf);
		_font = surf._font;
		_textPos = surf._textPos;
		_textColor = surf._textColor;
		_bgColor = surf._bgColor;
		_scrollable = surf._scrollable;
	}

	return *this;
}

void GfxSurface::writeString(const Common::Point &pt, const Common::String &str,
		Graphics::TextAlign align) {
	_textPos = pt;
	writeString(str, align);
}

void GfxSurface::writeString(const Common::String &str, Graphics::TextAlign align) {
	size_t strSize = 0;
	for (const char *p = str.c_str(); *p; ++p)
		strSize += Common::isPrint(*p) ? 1 : 0;

	switch (align) {
	case Graphics::kTextAlignCenter:
		_textPos.x -= strSize / 2;
		break;
	case Graphics::kTextAlignRight:
		_textPos.x -= strSize;
		break;
	case Graphics::kTextAlignLeft:
	default:
		break;
	}

	for (const char *p = str.c_str(); *p; ++p) {
		if (*p == '\n') {
			assert(align == Graphics::kTextAlignLeft);
			newLine();
		} else {
			writeChar(*p);
		}
	}
}

void GfxSurface::writeString(const Common::Point &pt, const char *str, ...) {
	va_list alist;

	// Start reading values
	va_start(alist, str);
	Common::String msg = Common::String::vformat(str, alist);
	va_end(alist);

	writeString(pt, msg, Graphics::kTextAlignLeft);
}

void GfxSurface::writeString(const char *str, ...) {
	va_list alist;

	// Start reading values
	va_start(alist, str);
	Common::String msg = Common::String::vformat(str, alist);
	va_end(alist);

	writeString(msg, Graphics::kTextAlignLeft);
}

void GfxSurface::writeChar(uint32 chr) {
	const int fontW = _font->getMaxCharWidth();
	const int fontH = _font->getFontHeight();
	const int textW = this->w / fontW;

	if (chr != '\n') {
		fillRect(Common::Rect(_textPos.x * fontW, _textPos.y * fontH, (_textPos.x + 1) * fontW, (_textPos.y + 1) * fontH), _bgColor);

		_font->drawChar(this, chr, _textPos.x * fontW, _textPos.y * fontH, _textColor);
		_textPos.x++;
	}

	if (_textPos.x >= textW || chr == '\n') {
		newLine();
	}
}

void GfxSurface::writeChar(const Common::Point &pt, uint32 chr) {
	setTextPos(pt);
	writeChar(chr);
}

void GfxSurface::newLine() {
	_textPos.x = 0;
	_textPos.y++;

	const int fontH = _font->getFontHeight();
	const int textH = this->h / fontH;
	if (_textPos.y >= textH) {
		_textPos.y = textH - 1;

		if (_scrollable) {
			// Scroll the screen contents up
			blitFrom(*this, Common::Rect(0, fontH, this->w, this->h), Common::Point(0, 0));
			fillRect(Common::Rect(0, this->h - fontH, this->w, this->h), 0);
		}
	}
}

void GfxSurface::setTextPos(const Common::Point &pt) {
	_textPos = pt;
}

int GfxSurface::getStringWidth(const Common::String &str) const {
	return str.size() * _font->getMaxCharWidth();
}

byte GfxSurface::setColor(byte color) {
	byte oldColor = _textColor;
	_textColor = color;
	return oldColor;
}

void GfxSurface::setColor(byte fgColor, byte bgColor) {
	_textColor = fgColor;
	_bgColor = bgColor;
}

void GfxSurface::reverseColor() {
	SWAP(_textColor, _bgColor);
}

void GfxSurface::xorBlitFrom(const ManagedSurface &src, const Common::Point &destPos) {
	xorBlitFrom(src, Common::Rect(0, 0, src.w, src.h), destPos);
}

void GfxSurface::xorBlitFrom(const ManagedSurface &src, const Common::Rect &srcRect, const Common::Point &destPos) {
	Graphics::Surface area = getSubArea(Common::Rect(destPos.x, destPos.y,
		destPos.x + srcRect.width(), destPos.y + srcRect.height()));

	for (int yCtr = 0; yCtr < srcRect.height(); ++yCtr) {
		const byte *pSrc = (const byte *)src.getBasePtr(srcRect.left, srcRect.top + yCtr);
		byte *pDest = (byte *)area.getBasePtr(0, yCtr);

		for (int xCtr = 0; xCtr < srcRect.width(); ++xCtr, ++pSrc, ++pDest)
			*pDest ^= *pSrc;
	}
}

} // namespace Views
} // namespace Graphics
