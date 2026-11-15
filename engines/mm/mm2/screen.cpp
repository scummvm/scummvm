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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

void MM2Engine::writeDisplayPixels(const byte *pixels, uint pitch, int x, int y, int width, int height) {
	if (_activeDisplayPage == 0) {
		g_engine->getScreen()->copyRectToSurface(pixels, pitch, x, y, width, height);
		return;
	}
	for (int row = 0; row < height; ++row) {
		byte *destination = (byte *)_playDisplayPage.getBasePtr(x, y + row);
		Common::copy(pixels + row * pitch, pixels + row * pitch + width, destination);
	}
}

void MM2Engine::drawSurface(const Graphics::ManagedSurface &surface, int x, int y,
		const Graphics::ManagedSurface *mask, bool updateScreen) {
	if (!surface.getPixels())
		return;

	drawSurfaceClipped(surface, x, y, Common::Rect(0, 0, g_system->getWidth(),
		g_system->getHeight()), mask, updateScreen);
}

void MM2Engine::drawSurfaceClipped(const Graphics::ManagedSurface &surface, int x, int y,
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

	if (updateScreen && _activeDisplayPage == 0)
		g_engine->updateScreen();
}

void MM2Engine::drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		bool updateScreen) {
	drawTextAt(textX, textY, text, color, 0, updateScreen);
}

void MM2Engine::drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		byte background, bool updateScreen) {
	uint lineStart = 0;
	uint line = 0;
	const uint screenWidth = g_system->getWidth();
	const uint maxCharsPerLine = textX < screenWidth ?
		MAX<uint>(1, (screenWidth - textX) / kTextCellWidth) : 0;

	while (lineStart <= text.size()) {
		uint lineEnd = lineStart;
		while (lineEnd < text.size() && text[lineEnd] != '\n')
			++lineEnd;

		uint segmentStart = lineStart;
		do {
			const uint segmentEnd = maxCharsPerLine == 0 ? segmentStart :
				MIN<uint>(lineEnd, segmentStart + maxCharsPerLine);
			const uint width = (segmentEnd - segmentStart) * kTextCellWidth;
			if (width) {
				Graphics::ManagedSurface surface;
				Graphics::ManagedSurface mask;
				const bool transparent = background == 0xff && _renderMode != Common::kRenderCGA;
				surface.create(width, kTextCellHeight, Graphics::PixelFormat::createFormatCLUT8());
				surface.clear(background == 0xff ? 0 : background);
				if (transparent) {
					mask.create(width, kTextCellHeight, Graphics::PixelFormat::createFormatCLUT8());
					mask.clear(0xff);
				}

				for (uint i = segmentStart; i < segmentEnd; ++i) {
					const uint chr = (byte)text[i] & 0x7f;
					for (uint y = 0; y < kTextCellHeight; ++y) {
						const byte rowBits = _fontData.empty() ?
							Graphics::DosFont::fontData_PCBIOS[chr * kTextCellHeight + y] :
							_fontData[chr * kTextCellHeight + y];
						byte *dst = (byte *)surface.getBasePtr((i - segmentStart) * kTextCellWidth, y);
						for (uint x = 0; x < kTextCellWidth; ++x) {
							if (rowBits & (1 << (7 - x))) {
								dst[x] = color;
								if (transparent)
									*((byte *)mask.getBasePtr((i - segmentStart) * kTextCellWidth + x, y)) = 0;
							}
						}
					}
				}

				drawSurface(surface, textX, textY + line * kTextCellHeight,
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

void MM2Engine::drawText(uint col, uint row, const Common::String &text, byte color,
		bool updateScreen) {
	drawTextAt(col * kTextCellWidth, row * kTextCellHeight, text, color, updateScreen);
}

void MM2Engine::drawText(uint col, uint row, const Common::String &text, byte color,
		byte background, bool updateScreen) {
	drawTextAt(col * kTextCellWidth, row * kTextCellHeight, text, color, background,
		updateScreen);
}

void MM2Engine::drawCenteredText(uint row, const Common::String &text, byte color,
		bool updateScreen) {
	const uint col = text.size() >= 40 ? 0 : (40 - text.size()) / 2;
	drawText(col, row, text, color, updateScreen);
}

void MM2Engine::drawCenteredTextOpaque(uint row, const Common::String &text, byte color) {
	const uint col = text.size() >= 40 ? 0 : (40 - text.size()) / 2;
	if (!text.empty())
		fillPixelRectInclusive(col * kTextCellWidth, row * kTextCellHeight,
			(col + text.size()) * kTextCellWidth - 1, (row + 1) * kTextCellHeight - 1, 0);
	drawText(col, row, text, color, false);
}

bool MM2Engine::scrollPlayTextWindow(byte left, byte top, byte right, byte bottom, byte background) {
	const byte color = background & (_renderMode == Common::kRenderCGA ? 3 : 15);
	if (_activeDisplayPage != 0)
		return Formats::scrollTextWindow((byte *)_playDisplayPage.getPixels(), _playDisplayPage.pitch,
			_playDisplayPage.w, _playDisplayPage.h, left, top, right, bottom, color);
	Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
	if (!screen)
		return false;
	const bool ok = screen->format.bytesPerPixel == 1 && Formats::scrollTextWindow((byte *)screen->getPixels(),
		screen->pitch, screen->w, screen->h, left, top, right, bottom, color);
	g_engine->getScreen()->markAllDirty();
	return ok;
}

bool MM2Engine::drawPlayWrappedText(const char *text, byte left, byte top, byte right, byte bottom,
		byte column, byte row, byte alignment, byte color, byte background,
		Formats::TextWindowState *result) {
	class Window : public Formats::WrappedTextServices, public Formats::TextWindowServices {
		MM2Engine &_engine;
		Formats::TextWindowState _state;
		byte _color, _background;
	public:
		Window(MM2Engine &engine, byte left, byte top, byte right, byte bottom,
				byte column, byte row, byte color, byte background) : _engine(engine),
				_state{left, top, right, bottom, column, row, true}, _color(color), _background(background) {}
		byte cursorColumn() const override { return _state.column; }
		byte cursorRow() const override { return _state.row; }
		const Formats::TextWindowState &state() const { return _state; }
		bool setCursor(byte column, byte row) override {
			_state.setCursor(column, row);
			return true;
		}
		bool writeCharacter(byte character) override {
			return _state.writeCharacter(character, *this);
		}
		bool drawCharacter(byte column, byte row, byte character) override {
			_engine.drawText(_state.left + column, _state.top + row, glyphString(character), _color, _background, false);
			return true;
		}
		bool scrollWindow() override {
			return _engine.scrollPlayTextWindow(_state.left, _state.top, _state.right, _state.bottom, _background);
		}
	} window(*this, left, top, right, bottom, column, row, color, background);
	if (!text || right < left || bottom < top)
		return false;
	if (!Formats::writeWrappedText(text, Common::String(text).size() + 1, right - left, alignment, window))
		return false;
	if (result)
		*result = window.state();
	return true;
}

void MM2Engine::drawWindowRecordFrame(uint left, uint top, uint right, uint bottom,
		byte color) {
	const uint widthDelta = right - left;
	const uint heightDelta = bottom - top;

	drawText(left, top, glyphString(0x01), color, false);
	if (widthDelta > 1) {
		for (uint i = 0; i < widthDelta - 1; ++i)
			drawText(left + 1 + i, top, glyphString(0x05), color, false);
	}
	drawText(right, top, glyphString(0x02), color, false);

	if (heightDelta > 1) {
		for (uint row = 1; row < heightDelta; ++row) {
			drawText(left, top + row, glyphString(0x0b), color, false);
			drawText(right, top + row, glyphString(0x0b), color, false);
		}
	}

	drawText(left, bottom, glyphString(0x03), color, false);
	if (widthDelta > 1) {
		for (uint i = 0; i < widthDelta - 1; ++i)
			drawText(left + 1 + i, bottom, glyphString(0x05), color, false);
	}
	drawText(right, bottom, glyphString(0x04), color, false);
}

void MM2Engine::drawTextHorizontalBorder(uint left, uint right, uint row, byte color) {
	drawText(left, row, glyphString(0x06), color, false);
	if (left + 1 < right) {
		for (uint col = left + 1; col < right; ++col)
			drawText(col, row, glyphString(0x05), color, false);
	}
	drawText(right, row, glyphString(0x07), color, false);
}

void MM2Engine::drawTextVerticalBorder(uint top, uint bottom, uint col, byte color) {
	drawText(col, top, glyphString(0x09), color, false);
	for (uint row = top + 1; row < bottom; ++row)
		drawText(col, row, glyphString(0x0b), color, false);
	drawText(col, bottom, glyphString(0x08), color, false);
}

void MM2Engine::fillPixelRectInclusive(int x1, int y1, int x2, int y2, byte color) {
	Common::Rect rect(x1, y1, x2 + 1, y2 + 1);
	if (_activeDisplayPage == 0) {
		g_engine->getScreen()->fillRect(rect, color);
	} else {
		rect.clip(Common::Rect(0, 0, _playDisplayPage.w, _playDisplayPage.h));
		if (!rect.isEmpty())
			_playDisplayPage.fillRect(rect, color);
	}
}

void MM2Engine::xorPixelRectInclusive(int x1, int y1, int x2, int y2, byte color) {
	if (_activeDisplayPage != 0) {
		x1 = CLIP<int>(x1, 0, _playDisplayPage.w - 1);
		y1 = CLIP<int>(y1, 0, _playDisplayPage.h - 1);
		x2 = CLIP<int>(x2, 0, _playDisplayPage.w - 1);
		y2 = CLIP<int>(y2, 0, _playDisplayPage.h - 1);
		for (int y = y1; y <= y2; ++y) {
			byte *dst = (byte *)_playDisplayPage.getBasePtr(x1, y);
			for (int x = x1; x <= x2; ++x)
				*dst++ ^= color;
		}
		return;
	}
	Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
	if (!screen || !screen->getPixels()) {
		if (screen)
			g_engine->getScreen()->markAllDirty();
		return;
	}

	x1 = CLIP<int>(x1, 0, screen->w - 1);
	y1 = CLIP<int>(y1, 0, screen->h - 1);
	x2 = CLIP<int>(x2, 0, screen->w - 1);
	y2 = CLIP<int>(y2, 0, screen->h - 1);
	if (x2 < x1 || y2 < y1) {
		g_engine->getScreen()->markAllDirty();
		return;
	}

	for (int y = y1; y <= y2; ++y) {
		byte *dst = (byte *)screen->getBasePtr(x1, y);
		for (int x = x1; x <= x2; ++x)
			*dst++ ^= color;
	}

	g_engine->getScreen()->markAllDirty();
}

void MM2Engine::clearMenu2Cells(uint x1, uint y1, uint x2, uint y2) {
	fillPixelRectInclusive(x1 * kTextCellWidth, y1 * kTextCellHeight,
		(x2 + 1) * kTextCellWidth - 1, (y2 + 1) * kTextCellHeight - 1, 0);
}

} // namespace MM2
} // namespace MM
