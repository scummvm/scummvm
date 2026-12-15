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

#include "common/algorithm.h"
#include "common/util.h"
#include "mm/mm2/gfx/text.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"

namespace MM {
namespace MM2 {

DisplayPages::DisplayPages(const Resources &resources) :
		_resources(resources), _displayDriver(resources.renderMode() == Common::kRenderCGA), _windows(_displayDriver) {
	Gfx::Windows &window = windows();
	window.setCachedFile(0, _resources.font());
	_mainTextWindow = window.createTextWindow(0, 0, 39, 23);
	_mainGraphicsWindow = window.createGraphicsWindow(0, 0, 319, 199);
	window.activateGraphicsWindow(_mainGraphicsWindow);
	window.activateTextWindow(_mainTextWindow);
	window.setTextWindowCachedFile(0);
}

Gfx::Windows &DisplayPages::windows() {
	_displayDriver.setTarget(&activeSurface());
	return _windows;
}

void DisplayPages::writeDisplayPixels(const byte *pixels, uint sourcePitch, int x, int y, int width, int height) {
	activeSurface().copyRectToSurface(pixels, sourcePitch, x, y, width, height);
}

void DisplayPages::drawSurface(const Graphics::ManagedSurface &surface, int x, int y,
		const Graphics::ManagedSurface *mask, bool updateScreen) {
	if (!surface.getPixels())
		return;

	drawSurfaceClipped(surface, x, y, Common::Rect(0, 0, g_system->getWidth(),
		g_system->getHeight()), mask, updateScreen);
}

void DisplayPages::drawSurfaceClipped(const Graphics::ManagedSurface &surface, int x, int y,
		const Common::Rect &clip, const Graphics::ManagedSurface *mask, bool updateScreen) {
	if (!surface.getPixels())
		return;

	const int screenWidth = g_system->getWidth();
	const int screenHeight = g_system->getHeight();
	const Common::Rect screenClip(0, 0, screenWidth, screenHeight);
	Common::Rect drawClip = clip;
	drawClip.clip(screenClip);
	if (drawClip.isEmpty())
		return;

	if (!mask || !mask->getPixels()) {
		int srcX = 0;
		int srcY = 0;
		int dstX = x;
		int dstY = y;
		int width = surface.w;
		int height = surface.h;

		if (dstX < 0) {
			srcX = -dstX;
			width += dstX;
			dstX = 0;
		}
		if (dstY < 0) {
			srcY = -dstY;
			height += dstY;
			dstY = 0;
		}
		if (dstX < drawClip.left) {
			srcX += drawClip.left - dstX;
			width -= drawClip.left - dstX;
			dstX = drawClip.left;
		}
		if (dstY < drawClip.top) {
			srcY += drawClip.top - dstY;
			height -= drawClip.top - dstY;
			dstY = drawClip.top;
		}
		if (dstX + width > screenWidth)
			width = screenWidth - dstX;
		if (dstY + height > screenHeight)
			height = screenHeight - dstY;
		if (dstX + width > drawClip.right)
			width = drawClip.right - dstX;
		if (dstY + height > drawClip.bottom)
			height = drawClip.bottom - dstY;
		if (width > 0 && height > 0) {
			writeDisplayPixels((const byte *)surface.getBasePtr(srcX, srcY),
				surface.pitch, dstX, dstY, width, height);
		}
	} else {
		const byte *src = (const byte *)surface.getPixels();
		const byte *maskSrc = (const byte *)mask->getPixels();

		for (int yy = 0; yy < surface.h; ++yy) {
			const int dstY = y + yy;
			if (dstY < drawClip.top || dstY >= drawClip.bottom)
				continue;

			int start = -1;

			for (int xx = 0; xx <= surface.w; ++xx) {
				const bool draw = xx < surface.w && maskSrc[yy * mask->pitch + xx] == 0;

				if (draw && start < 0) {
					start = xx;
				} else if (!draw && start >= 0) {
					int dstX = x + start;
					int srcX = start;
					int width = xx - start;

					if (dstX < 0) {
						srcX -= dstX;
						width += dstX;
						dstX = 0;
					}
					if (dstX < drawClip.left) {
						srcX += drawClip.left - dstX;
						width -= drawClip.left - dstX;
						dstX = drawClip.left;
					}
					if (dstX + width > screenWidth)
						width = screenWidth - dstX;
					if (dstX + width > drawClip.right)
						width = drawClip.right - dstX;
					if (width > 0) {
						writeDisplayPixels(src + yy * surface.pitch + srcX,
							surface.pitch, dstX, dstY, width, 1);
					}
					start = -1;
				}
			}
		}
	}

	if (updateScreen && visibleSelected())
		update();
}

void DisplayPages::drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		bool updateScreen) {
	drawTextAt(textX, textY, text, color, 0, updateScreen);
}

void DisplayPages::drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		byte background, bool updateScreen) {
	uint lineStart = 0;
	uint line = 0;
	const uint screenWidth = g_system->getWidth();
	const uint maxCharsPerLine = textX < screenWidth ?
		MAX<uint>(1, (screenWidth - textX) / Gfx::kTextCellWidth) : 0;

	while (lineStart <= text.size()) {
		uint lineEnd = lineStart;
		while (lineEnd < text.size() && text[lineEnd] != '\n')
			++lineEnd;

		uint segmentStart = lineStart;
		do {
			const uint segmentEnd = maxCharsPerLine == 0 ? segmentStart :
				MIN<uint>(lineEnd, segmentStart + maxCharsPerLine);
			const uint width = (segmentEnd - segmentStart) * Gfx::kTextCellWidth;
			if (width) {
				Graphics::ManagedSurface surface;
				Graphics::ManagedSurface mask;
				const bool transparent = background == 0xff && _resources.renderMode() != Common::kRenderCGA;
				surface.create(width, Gfx::kTextCellHeight, Graphics::PixelFormat::createFormatCLUT8());
				surface.clear(background == 0xff ? 0 : background);
				if (transparent) {
					mask.create(width, Gfx::kTextCellHeight, Graphics::PixelFormat::createFormatCLUT8());
					mask.clear(0xff);
				}

				for (uint i = segmentStart; i < segmentEnd; ++i) {
					const uint chr = (byte)text[i] & 0x7f;
					for (uint y = 0; y < Gfx::kTextCellHeight; ++y) {
						const byte rowBits = _resources.font()[chr * Gfx::kTextCellHeight + y];
						byte *dst = (byte *)surface.getBasePtr((i - segmentStart) * Gfx::kTextCellWidth, y);
						for (uint x = 0; x < Gfx::kTextCellWidth; ++x) {
							if (rowBits & (1 << (7 - x))) {
								dst[x] = color;
								if (transparent)
									*((byte *)mask.getBasePtr((i - segmentStart) * Gfx::kTextCellWidth + x, y)) = 0;
							}
						}
					}
				}

				drawSurface(surface, textX, textY + line * Gfx::kTextCellHeight,
					transparent ? &mask : nullptr, updateScreen);
			}

			segmentStart = segmentEnd;
			if (segmentStart < lineEnd)
				++line;
		} while (segmentStart < lineEnd && maxCharsPerLine != 0);

		if (lineEnd == text.size())
			break;

		lineStart = lineEnd + 1;
		++line;
	}
}

void DisplayPages::drawText(uint col, uint row, const Common::String &text, byte color,
		bool updateScreen) {
	drawTextAt(col * Gfx::kTextCellWidth, row * Gfx::kTextCellHeight, text, color, updateScreen);
}

void DisplayPages::drawText(uint col, uint row, const Common::String &text, byte color,
		byte background, bool updateScreen) {
	drawTextAt(col * Gfx::kTextCellWidth, row * Gfx::kTextCellHeight, text, color, background,
		updateScreen);
}

void DisplayPages::drawCenteredText(uint row, const Common::String &text, byte color,
		bool updateScreen) {
	const uint col = text.size() >= 40 ? 0 : (40 - text.size()) / 2;
	drawText(col, row, text, color, updateScreen);
}

void DisplayPages::drawCenteredTextOpaque(uint row, const Common::String &text, byte color) {
	const uint col = text.size() >= 40 ? 0 : (40 - text.size()) / 2;
	if (!text.empty())
		fillPixelRectInclusive(col * Gfx::kTextCellWidth, row * Gfx::kTextCellHeight,
			(col + text.size()) * Gfx::kTextCellWidth - 1, (row + 1) * Gfx::kTextCellHeight - 1, 0);
	drawText(col, row, text, color, false);
}

bool DisplayPages::scrollPlayTextWindow(byte left, byte top, byte right, byte bottom, byte background) {
	const byte color = background & (_resources.renderMode() == Common::kRenderCGA ? 3 : 15);
	if (!visibleSelected()) {
		Graphics::ManagedSurface &back = activeSurface();
		return Gfx::scrollTextWindow((byte *)back.getPixels(), back.pitch,
			back.w, back.h, left, top, right, bottom, color);
	}
	Graphics::Surface *screen = surfacePtr();
	if (!screen)
		return false;
	const bool ok = screen->format.bytesPerPixel == 1 && Gfx::scrollTextWindow((byte *)screen->getPixels(),
		screen->pitch, screen->w, screen->h, left, top, right, bottom, color);
	markAllDirty();
	return ok;
}

bool DisplayPages::drawPlayWrappedText(const char *text, byte left, byte top, byte right, byte bottom,
		byte column, byte row, byte alignment, byte color, byte background,
		Gfx::TextWindowState *result) {
	class Window : public Gfx::WrappedTextServices, public Gfx::TextWindowServices {
		DisplayPages &_display;
		Gfx::TextWindowState _state;
		byte _color, _background;
	public:
		Window(DisplayPages &display, byte left, byte top, byte right, byte bottom,
				byte column, byte row, byte color, byte background) : _display(display),
				_state{left, top, right, bottom, column, row, true}, _color(color), _background(background) {}
		byte cursorColumn() const override { return _state.column; }
		byte cursorRow() const override { return _state.row; }
		const Gfx::TextWindowState &state() const { return _state; }
		bool setCursor(byte column, byte row) override {
			_state.setCursor(column, row);
			return true;
		}
		bool writeCharacter(byte character) override {
			return _state.writeCharacter(character, *this);
		}
		bool drawCharacter(byte column, byte row, byte character) override {
			_display.drawText(_state.left + column, _state.top + row, Gfx::glyphString(character), _color, _background, false);
			return true;
		}
		bool scrollWindow() override {
			return _display.scrollPlayTextWindow(_state.left, _state.top, _state.right, _state.bottom, _background);
		}
	} window(*this, left, top, right, bottom, column, row, color, background);
	if (!text || right < left || bottom < top)
		return false;
	if (!Gfx::writeWrappedText(text, Common::String(text).size() + 1, right - left, alignment, window))
		return false;
	if (result)
		*result = window.state();
	return true;
}

void DisplayPages::drawCharacterFrame(byte color) {
	Gfx::Windows &window = windows();
	const byte saved = window.activeText().foreground;
	window.setTextColor(color);
	window.drawCharacterFrame();
	window.setTextColor(saved);
}

void DisplayPages::drawTextHorizontalBorder(uint left, uint right, uint row, byte color) {
	Gfx::Windows &window = windows();
	const byte saved = window.activeText().foreground;
	window.setTextColor(color);
	window.drawHorizontalBorder(left, right, row);
	window.setTextColor(saved);
}

void DisplayPages::drawTextVerticalBorder(uint top, uint bottom, uint col, byte color) {
	Gfx::Windows &window = windows();
	const byte saved = window.activeText().foreground;
	window.setTextColor(color);
	window.drawVerticalBorder(top, bottom, col);
	window.setTextColor(saved);
}

void DisplayPages::drawImageFrame(const Gfx::ImageFrame &frame, int16 x, int16 y, bool masked,
		bool updateScreen) {
	windows().clampPointToWindow(x, y);
	x &= _resources.renderMode() == Common::kRenderCGA ? ~3 : ~7;
	drawSurface(frame._surface, x, y, masked ? &frame._mask : nullptr, updateScreen);
}

void DisplayPages::openBackPage() {
	_back.create(w, h, Graphics::PixelFormat::createFormatCLUT8());
	_back.clear(0);
}

void DisplayPages::selectPage(int16 index) {
	if (index == 0 || index == 1)
		_selected = byte(index);
}

void DisplayPages::copyPage(int16 from, int16 to) {
	if (from < 0 || from > 1 || to < 0 || to > 1 || from == to)
		return;
	const Graphics::ManagedSurface &src = page(from);
	page(to).copyRectToSurface(src.getPixels(), src.pitch, 0, 0, src.w, src.h);
}

void DisplayPages::copyRegion(int16 from, int16 to, int16 left, int16 top, int16 right, int16 bottom,
		const Gfx::DisplayDriver &driver) {
	if (from >= 0 && from <= 1 && to >= 0 && to <= 1 && from != to)
		driver.copyRectangle(page(from), page(to), left, top, right, bottom);
}

void DisplayPages::copyDisplayPageRect(int16 source, int16 destination, int16 left, int16 top,
		int16 right, int16 bottom) {
	if (source < 0 || source > 1 || destination < 0 || destination > 1 || source == destination)
		return;
	Gfx::Windows &window = windows();
	window.clampPointToWindow(left, top);
	window.clampPointToWindow(right, bottom);
	window.normalizePixelRectangle(left, top, right, bottom);
	copyRegion(source, destination, left, top, right, bottom, _displayDriver);
}

void DisplayPages::swapPages(int16 first, int16 second) {
	if (first < 0 || first > 1 || second < 0 || second > 1 || first == second)
		return;
	Graphics::ManagedSurface saved;
	saved.copyFrom(*this);
	copyPage(1, 0);
	_back.copyRectToSurface(saved.getPixels(), saved.pitch, 0, 0, saved.w, saved.h);
}

bool DisplayPages::copyScreenToBack() {
	const bool ok = format.bytesPerPixel == 1 && w >= 320 && h >= 200 && _back.w >= 320 && _back.h >= 200;
	if (ok)
		_back.copyRectToSurface(getPixels(), pitch, 0, 0, 320, 200);
	markAllDirty();
	return ok;
}

bool DisplayPages::captureRegion(const Common::Rect &rect, Common::Array<byte> &pixels, bool visible) {
	const bool front = visible || visibleSelected();
	const Graphics::ManagedSurface &surface = front ? page(0) : _back;
	const bool ok = surface.format.bytesPerPixel == 1 && !rect.isEmpty() && rect.left >= 0 &&
		rect.top >= 0 && rect.right <= surface.w && rect.bottom <= surface.h;
	if (ok) {
		pixels.resize(rect.width() * rect.height());
		for (int y = 0; y < rect.height(); ++y) {
			const byte *src = static_cast<const byte *>(surface.getBasePtr(rect.left, rect.top + y));
			Common::copy(src, src + rect.width(), pixels.begin() + y * rect.width());
		}
	}
	if (front)
		markAllDirty();
	return ok;
}

bool DisplayPages::canSavePages() const {
	return w == SavePayload::kWidth && h == SavePayload::kHeight && format.bytesPerPixel == 1 &&
		_back.w == w && _back.h == h && _back.format.bytesPerPixel == 1;
}

bool DisplayPages::writePages(Common::WriteStream &out) {
	if (!canSavePages())
		return false;
	for (uint i = 0; i < 2; ++i) {
		const Graphics::ManagedSurface &surface = page(i);
		for (int y = 0; y < h; ++y)
			if (out.write(surface.getBasePtr(0, y), w) != uint(w))
				return false;
	}
	return !out.err();
}

void DisplayPages::restorePages(const Common::Array<byte> &pixels) {
	if (!canSavePages() || pixels.size() != 2 * SavePayload::kPageSize)
		return;
	copyRectToSurface(pixels.data(), w, 0, 0, w, h);
	_back.copyRectToSurface(pixels.data() + SavePayload::kPageSize, w, 0, 0, w, h);
}

void DisplayPages::fillPixelRectInclusive(int x1, int y1, int x2, int y2, byte color) {
	Common::Rect rect(x1, y1, x2 + 1, y2 + 1);
	if (visibleSelected()) {
		fillRect(rect, color);
	} else {
		Graphics::ManagedSurface &back = activeSurface();
		rect.clip(Common::Rect(0, 0, back.w, back.h));
		if (!rect.isEmpty())
			back.fillRect(rect, color);
	}
}

void DisplayPages::xorPixelRectInclusive(int x1, int y1, int x2, int y2, byte color) {
	if (!visibleSelected()) {
		Graphics::ManagedSurface &back = activeSurface();
		x1 = CLIP<int>(x1, 0, back.w - 1);
		y1 = CLIP<int>(y1, 0, back.h - 1);
		x2 = CLIP<int>(x2, 0, back.w - 1);
		y2 = CLIP<int>(y2, 0, back.h - 1);
		for (int y = y1; y <= y2; ++y) {
			byte *dst = (byte *)back.getBasePtr(x1, y);
			for (int x = x1; x <= x2; ++x)
				*dst++ ^= color;
		}
		return;
	}
	Graphics::Surface *screen = surfacePtr();
	if (!screen || !screen->getPixels()) {
		if (screen)
			markAllDirty();
		return;
	}

	x1 = CLIP<int>(x1, 0, screen->w - 1);
	y1 = CLIP<int>(y1, 0, screen->h - 1);
	x2 = CLIP<int>(x2, 0, screen->w - 1);
	y2 = CLIP<int>(y2, 0, screen->h - 1);
	if (x2 < x1 || y2 < y1) {
		markAllDirty();
		return;
	}

	for (int y = y1; y <= y2; ++y) {
		byte *dst = (byte *)screen->getBasePtr(x1, y);
		for (int x = x1; x <= x2; ++x)
			*dst++ ^= color;
	}

	markAllDirty();
}

void DisplayPages::clearMenu2Cells(uint x1, uint y1, uint x2, uint y2) {
	windows().clearTextCells(x1, y1, x2, y2, _mainGraphicsWindow);
}

} // namespace MM2
} // namespace MM
