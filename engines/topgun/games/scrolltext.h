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

#ifndef TOPGUN_GAMES_SCROLLTEXT_H
#define TOPGUN_GAMES_SCROLLTEXT_H

#include "common/rect.h"
#include "common/scummsys.h"

#include "graphics/palette.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kScrollTextMaxFonts = 6,
	kScrollTextNoFontSlot = 0xFFFF,
	kScrollTextArgumentCount = 10,
	kScrollTextUnboundedBottom = 0x7D00,
	kScrollTextWholeString = 0xFFFF,
	kScrollTextMeasureOnly = 0xFFFF,
	kScrollTextTabIndent = 24,
	kScrollTextBoldWeight = 700,
	kScrollTextScreenDpi = 96,
	kScrollTextPointsPerInch = 72,
	kScrollTextDefaultFontHeight = 16,
	kScrollTextDefaultFontAscent = 13,
	kScrollTextPaletteMaskedColors = 10,
	kScrollTextHighlight = 0xFE,
	kScrollTextWhite = 0xFF,
	kScrollTextNonZeroResult = 1,
	kScrollTextPageMarginPoints = 20,
	kScrollTextMaxPrintPages = 5
};

enum ScrollTextDrawFlags {
	kScrollTextDrawCenter = 0x0001,
	kScrollTextDrawAlignMask = 0x0003,
	kScrollTextDrawWordBreak = 0x0010,
	kScrollTextDrawFormat = 0x0110,
	kScrollTextDrawExternalLeading = 0x0200,
	kScrollTextDrawNothing = 0x0400
};

enum ScrollTextCreateFlags {
	kScrollTextCreateRight = 1,
	kScrollTextCreateCenter = 2,
	kScrollTextCreateKeepHeight = 4
};

enum ScrollTextAlignment {
	kScrollTextAlignCenter = 1,
	kScrollTextAlignRight = 2,
	kScrollTextAlignVerticalCenter = 4,
	kScrollTextAlignBottom = 8
};

enum ScrollTextCommand {
	kScrollTextUp = 0,
	kScrollTextDown = 1,
	kScrollTextPageUp = 2,
	kScrollTextPageDown = 3,
	kScrollTextHome = 4,
	kScrollTextEnd = 5
};

struct ScrollTextFontDescription {
	const char *face;
	int16 size;
	uint16 weight;
	bool italic;
	bool underline;
};

struct ScrollTextFont {
	uint16 handle = 0;
	bool underline = false;
};

struct ScrollTextRect {
	int16 left = 0;
	int16 top = 0;
	int16 right = 0;
	int16 bottom = 0;
};

struct ScrollTextContext {
	Graphics::ManagedSurface *surface = nullptr;
	ScrollTextFont font;
	uint32 textColor = 0;
	uint32 backColor = kScrollTextWhite;
	int16 originY = 0;
};

struct ScrollText {
	uint16 sprite = 0;
	uint16 spriteHandle = 0;
	uint16 bitmap = 0;
	uint16 x = 0;
	uint16 y = 0;
	uint16 width = 0;
	uint16 height = 0;
	Graphics::ManagedSurface *surface = nullptr;
	uint16 alignment = 0;
	int16 lineHeight = 0;
	int16 top = 0;
	int16 total = 0;
	int16 visible = 0;
};

class ScrollTextWindow {
protected:
	ScrollTextWindow(PluginHost *host, const ScrollTextFontDescription *fontDescriptions, uint16 fontCount, bool indentsTabs, bool loadsSprite);
	virtual ~ScrollTextWindow();

	// Settings
	uint16 _lineFont = 0;
	uint16 _windowFontSlot = kScrollTextNoFontSlot;

	bool _paletteDevice = false;
	bool _printing = false;

	ScrollTextFont _fonts[kScrollTextMaxFonts];
	ScrollText *_scrollText = nullptr;
	bool _hasArticlePalette = false;

	// Contents
	virtual void formatText(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) = 0;
	virtual void fillColorTable(byte *table) const;

	// Drawing
	void selectFont(ScrollTextContext &context, uint16 slot) const;
	void getTextMetrics(uint16 font, int16 &height, int16 &ascent) const;
	byte getNearestPaletteIndex(byte red, byte green, byte blue) const;

	// Text layout
	int16 drawWrappedText(ScrollTextContext &context, const byte *buffer, uint16 text, uint16 length, const ScrollTextRect &rect, uint16 flags, int16 offsetY, const Common::Point &limits);
	void initTextLayout(const ScrollTextContext &context, const ScrollTextRect &rect);

	// Display objects
	bool initDisplayObjects(bool &initialized);
	void freeDisplayObjects(bool &initialized);
	void releaseDisplayObjects();
	uint16 createArticleFonts(uint16 dpi = kScrollTextScreenDpi);
	void deleteArticleFonts();
	void createArticlePalette();
	void setArticleTextColor(ScrollTextContext &context, byte red, byte green, byte blue, bool highlight = false) const;

	// Printing
	Graphics::ManagedSurface *createPrintBitmap(uint16 resource);
	void printTextPages(const Graphics::ManagedSurface *bitmap, const Common::String &jobName, bool landscape);

	// Scroll text
	void deleteScrollText();
	uint16 updateScrollText(ScrollText *scrollText);
	uint16 scrollTextCreate(const uint16 *arguments);
	uint16 scrollTextDestroy();
	uint16 scrollTextGetScrollState() const;
	uint16 scrollTextScroll(uint16 command);
	uint16 scrollTextSetText();

private:
	PluginHost *_windowHost;
	const ScrollTextFontDescription *_fontDescriptions;
	uint16 _fontCount;
	bool _indentsTabs;
	bool _loadsSprite;

	Graphics::Palette _articlePalette;

	int16 _layoutLeft = 0;
	int16 _layoutWidth = 0;
	int16 _layoutMaxRight = 0;
	int16 _layoutLineHeight = 0;
	int16 _layoutY = 0;
	int16 _layoutX = 0;

	// Drawing
	static void fillSurface(Graphics::ManagedSurface *surface, int left, int top, int right, int bottom, uint32 color);
	int16 textExtent(const ScrollTextContext &context, const byte *text, uint16 length) const;
	void textOut(ScrollTextContext &context, int16 x, int16 y, const byte *text, uint16 length) const;

	// Text layout
	uint16 findNextWordBreak(const byte *buffer, uint16 start, uint16 end, bool wordBreak) const;
	int16 drawTextSegment(ScrollTextContext &context, int16 x, int16 y, const byte *buffer, uint16 start, uint16 end, uint16 flags, int16 overhang);

	// Scroll text
	void adjustBitmapHotSpot(const ScrollText *scrollText, byte *bitmap) const;
	Graphics::ManagedSurface *createScrollTextBitmap(const ScrollText *scrollText) const;
	Graphics::ManagedSurface *drawScrollTextBitmap(ScrollTextContext &context, ScrollText *scrollText);
	byte *renderScrollTextDib(ScrollText *scrollText);
	void replaceScrollTextBitmap(const ScrollText *scrollText, byte *oldBitmap, byte *newBitmap);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_SCROLLTEXT_H
