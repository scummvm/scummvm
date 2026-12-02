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

#include "common/endian.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"

#include "graphics/font.h"
#include "graphics/managed_surface.h"

#include "topgun/games/scrolltext.h"
#include "topgun/libraries/resource/resource_v1_2_4.h"
#include "topgun/libraries/sprite/sprite_v1_2.h"
#include "topgun/printing.h"
#include "topgun/topgun_v1_2_4.h"

namespace Topgun {

ScrollTextWindow::ScrollTextWindow(PluginHost *host, const ScrollTextFontDescription *fontDescriptions, uint16 fontCount, bool indentsTabs, bool loadsSprite) : _windowHost(host), _fontDescriptions(fontDescriptions), _fontCount(fontCount), _indentsTabs(indentsTabs), _loadsSprite(loadsSprite), _articlePalette(Graphics::PALETTE_COUNT) {
}

ScrollTextWindow::~ScrollTextWindow() {
	deleteScrollText();
}

void ScrollTextWindow::fillColorTable(byte *table) const {
	table[kScrollTextWhite] = getNearestPaletteIndex(0, 0, 0);
}

void ScrollTextWindow::deleteScrollText() {
	if (!_scrollText)
		return;

	delete _scrollText->surface;
	delete _scrollText;
	_scrollText = nullptr;
}

void ScrollTextWindow::selectFont(ScrollTextContext &context, uint16 slot) const {
	if (_windowHost->getFont(_fonts[slot].handle))
		context.font = _fonts[slot];
}

void ScrollTextWindow::getTextMetrics(uint16 font, int16 &height, int16 &ascent) const {
	const Graphics::Font *face = _windowHost->getFont(font);

	if (!face) {
		height = kScrollTextDefaultFontHeight;
		ascent = kScrollTextDefaultFontAscent;
		return;
	}

	height = (int16)face->getFontHeight();
	ascent = (int16)face->getFontAscent();
}

int16 ScrollTextWindow::textExtent(const ScrollTextContext &context, const byte *text, uint16 length) const {
	const Graphics::Font *font = _windowHost->getFont(context.font.handle);
	if (!font) {
		warning("ScrollTextWindow::textExtent(): there is no font to measure the text with");
		return 0;
	}

	Common::U32String string((const char *)text, length, Common::kWindows1252);
	int16 width = 0;

	for (uint32 i = 0; i < string.size(); i++)
		width = (int16)(width + font->getCharWidth(string[i]));

	return width;
}

void ScrollTextWindow::fillSurface(Graphics::ManagedSurface *surface, int left, int top, int right, int bottom, uint32 color) {
	left = MAX(left, 0);
	top = MAX(top, 0);
	right = MIN<int>(right, surface->w);
	bottom = MIN<int>(bottom, surface->h);

	if (left < right && top < bottom)
		surface->fillRect(Common::Rect(left, top, right, bottom), color);
}

void ScrollTextWindow::textOut(ScrollTextContext &context, int16 x, int16 y, const byte *text, uint16 length) const {
	if (!context.surface)
		return;

	const Graphics::Font *font = _windowHost->getFont(context.font.handle);
	if (!font) {
		warning("ScrollTextWindow::textOut(): there is no font to draw the text with");
		return;
	}

	Common::U32String string((const char *)text, length, Common::kWindows1252);
	int16 top = (int16)(y - context.originY);
	int16 width = textExtent(context, text, length);

	fillSurface(context.surface, x, top, x + width, top + font->getFontHeight(), context.backColor);

	int left = x;
	for (uint32 i = 0; i < string.size(); i++) {
		font->drawChar(context.surface, string[i], left, top, context.textColor);
		left += font->getCharWidth(string[i]);
	}

	if (context.font.underline) {
		int line = top + font->getFontAscent() + 1;
		fillSurface(context.surface, x, line, x + width, line + 1, context.textColor);
	}
}

byte ScrollTextWindow::getNearestPaletteIndex(byte red, byte green, byte blue) const {
	if (!_hasArticlePalette)
		return kScrollTextWhite;

	return _articlePalette.findBestColor(red, green, blue, Graphics::kColorDistanceEuclidean);
}

uint16 ScrollTextWindow::findNextWordBreak(const byte *buffer, uint16 start, uint16 end, bool wordBreak) const {
	uint16 position = start;
	uint16 included = 1;

	if (end <= start)
		return position;

	do {
		byte character = buffer[position];

		if ((character == ' ' && wordBreak) || character == '\t')
			return (uint16)(position + included);

		if (character == '\n' || character == '\r')
			return position;

		included = 0;
		position++;
	} while (position < end);

	return position;
}

int16 ScrollTextWindow::drawTextSegment(ScrollTextContext &context, int16 x, int16 y, const byte *buffer, uint16 start, uint16 end, uint16 flags, int16 overhang) {
	int16 left = _layoutLeft;

	if (flags != kScrollTextMeasureOnly && (flags & kScrollTextDrawAlignMask) != 0) {
		int16 width = drawTextSegment(context, 0, 0, buffer, start, end, kScrollTextMeasureOnly, overhang);

		left = (int16)(_layoutWidth - width);
		if ((flags & kScrollTextDrawAlignMask) == kScrollTextDrawCenter)
			left >>= 1;

		left = (int16)(left + _layoutLeft);
	}

	int16 right = x;
	uint16 position = start;

	if (_indentsTabs && buffer[position] == '\t') {
		right = (int16)(right + kScrollTextTabIndent);

		if (position < end)
			position++;
		else
			warning("ScrollTextWindow::drawTextSegment(): the tab is past the end of the text");
	}

	uint16 length = (uint16)(end - position);

	if ((flags & kScrollTextDrawNothing) == 0)
		textOut(context, (int16)(left + right), y, buffer + position, length);

	right = (int16)(right + textExtent(context, buffer + position, length));

	if (_layoutMaxRight < right && flags != kScrollTextMeasureOnly)
		_layoutMaxRight = right;

	return right;
}

int16 ScrollTextWindow::drawWrappedText(ScrollTextContext &context, const byte *buffer, uint16 text, uint16 length, const ScrollTextRect &rect, uint16 flags, int16 offsetY, const Common::Point &limits) {
	_layoutWidth = (int16)(rect.right - rect.left);

	if (_layoutWidth == 0 || length == 0) {
		warning("ScrollTextWindow::drawWrappedText(): there is no room or no text");
		return 0;
	}

	if (length == kScrollTextWholeString)
		length = (uint16)strlen((const char *)buffer + text);

	int16 height = 0;
	int16 ascent = 0;
	getTextMetrics(context.font.handle, height, ascent);

	int16 overhang = 0;

	if ((flags & kScrollTextDrawExternalLeading) != 0)
		warning("ScrollTextWindow::drawWrappedText(): the external leading of the font is not known");

	int16 lineHeight = height;

	if (_layoutLineHeight != 0)
		lineHeight = MAX(_layoutLineHeight, lineHeight);

	_layoutLeft = rect.left;

	int16 lineX = _layoutX;
	uint16 end = (uint16)(text + length);
	int16 lineY = _layoutY;
	uint16 segmentEnd = text;
	uint16 lineStart = text;
	bool firstSegment = true;
	bool newLine = false;
	bool endedWithNewLine = false;

	if ((int16)(lineY + lineHeight) > limits.y)
		return (int16)(lineY - rect.top);

	if (end > text) {
		do {
			if (newLine) {
				_layoutY = (int16)(_layoutY + lineHeight);
				lineY = _layoutY;
				lineX = 0;
				_layoutX = 0;
				newLine = false;
				endedWithNewLine = false;

				if ((flags & kScrollTextDrawNothing) == 0 && (int16)(lineHeight + lineY) > limits.y)
					return (int16)(lineY - rect.top);
			}

			uint16 next = findNextWordBreak(buffer, text, end, (flags & kScrollTextDrawWordBreak) != 0);
			segmentEnd = next;

			if (firstSegment && _layoutX > 0) {
				if ((int16)(textExtent(context, buffer + text, (uint16)(next - text)) + _layoutX) > _layoutWidth) {
					const byte lineBreak[] = { '\r', '\n', 0 };
					drawTextSegment(context, _layoutX, 0, lineBreak, 0, 2, kScrollTextMeasureOnly, overhang);

					_layoutY = (int16)(_layoutY + lineHeight);
					lineY = _layoutY;
					lineX = 0;
					_layoutX = 0;
				}
			}

			_layoutX = (int16)(drawTextSegment(context, _layoutX, 0, buffer, text, next, kScrollTextMeasureOnly, overhang) - overhang);
			firstSegment = false;

			if ((flags & kScrollTextDrawWordBreak) != 0 && (int16)(overhang + _layoutX) > _layoutWidth && lineStart != text) {
				if ((flags & kScrollTextDrawAlignMask) == 0 && buffer[text] == ' ')
					text++;

				next = text;
				segmentEnd = text;
				newLine = true;
			} else if (end > next) {
				byte character = buffer[next];

				if (character == '\r' || character == '\n') {
					next++;

					if (next < end && buffer[next] == (character ^ 7))
						next++;

					newLine = true;
					endedWithNewLine = true;

					if ((flags & kScrollTextDrawAlignMask) == 0 && end > next && buffer[next] == ' ')
						next++;
				}
			}

			if (newLine) {
				if ((int16)(lineY + lineHeight) > limits.x)
					drawTextSegment(context, lineX, (int16)(lineY + offsetY), buffer, lineStart, segmentEnd, flags, overhang);

				segmentEnd = next;
				lineStart = next;
			}

			text = next;
		} while (end > text);
	}

	if ((int16)(lineY + lineHeight) > limits.x)
		drawTextSegment(context, lineX, (int16)(lineY + offsetY), buffer, lineStart, segmentEnd, flags, overhang);

	if (endedWithNewLine) {
		_layoutX = 0;
		_layoutY = (int16)(_layoutY + lineHeight);
		return (int16)(_layoutY - rect.top);
	}

	if ((int16)(lineY + lineHeight) > limits.y)
		return (int16)(lineY - rect.top);

	return (int16)(lineHeight - rect.top + lineY);
}

void ScrollTextWindow::initTextLayout(const ScrollTextContext &context, const ScrollTextRect &rect) {
	int16 height = 0;
	int16 ascent = 0;
	getTextMetrics(context.font.handle, height, ascent);

	_layoutLineHeight = height;
	_layoutY = rect.top;
	_layoutX = 0;
	_layoutMaxRight = 0;
}

bool ScrollTextWindow::initDisplayObjects(bool &initialized) {
	if (!initialized) {
		if (!createArticleFonts())
			return false;

		createArticlePalette();
		initialized = true;
	}

	return true;
}

void ScrollTextWindow::freeDisplayObjects(bool &initialized) {
	if (!initialized)
		return;

	deleteArticleFonts();
	_hasArticlePalette = false;
	initialized = false;
}

void ScrollTextWindow::releaseDisplayObjects() {
	deleteScrollText();
	deleteArticleFonts();
	_hasArticlePalette = false;
}

void ScrollTextWindow::deleteArticleFonts() {
	for (uint16 i = 0; i < _fontCount; i++) {
		if (_fonts[i].handle != 0)
			_windowHost->deleteFont(_fonts[i].handle);

		_fonts[i] = ScrollTextFont();
	}
}

uint16 ScrollTextWindow::createArticleFonts(uint16 dpi) {
	for (uint16 i = 0; i < _fontCount; i++) {
		const ScrollTextFontDescription &description = _fontDescriptions[i];

		Common::String face(description.face);
		if (description.weight >= kScrollTextBoldWeight)
			face += " Bold";
		if (description.italic)
			face += " Italic";

		int16 height = (int16)-((description.size * dpi + kScrollTextPointsPerInch / 2) / kScrollTextPointsPerInch);

		if (i == _windowFontSlot)
			deleteScrollText();

		_fonts[i].handle = _windowHost->createFont(height, face.c_str());
		_fonts[i].underline = description.underline;

		if (_fonts[i].handle == 0)
			return 0;
	}

	return 1;
}

void ScrollTextWindow::createArticlePalette() {
	if (_hasArticlePalette)
		return;

	byte entries[Graphics::PALETTE_COUNT * 4] = {};
	_windowHost->getPalette(entries, 0, Graphics::PALETTE_COUNT);

	for (uint16 i = 0; i < kScrollTextPaletteMaskedColors; i++) {
		entries[i * 4] = 0xFF;
		entries[i * 4 + 2] = 0xFF;
	}

	for (uint16 i = Graphics::PALETTE_COUNT - kScrollTextPaletteMaskedColors; i < Graphics::PALETTE_COUNT; i++) {
		entries[i * 4] = 0xFF;
		entries[i * 4 + 2] = 0xFF;
	}

	for (uint16 i = 0; i < Graphics::PALETTE_COUNT; i++)
		_articlePalette.set(i, entries[i * 4], entries[i * 4 + 1], entries[i * 4 + 2]);

	_hasArticlePalette = true;
}

void ScrollTextWindow::setArticleTextColor(ScrollTextContext &context, byte red, byte green, byte blue, bool highlight) const {
	if (_paletteDevice && !_printing)
		context.textColor = getNearestPaletteIndex(red, green, blue);
	else if (!_printing && highlight)
		context.textColor = kScrollTextHighlight;
	else if (!_printing)
		context.textColor = kScrollTextWhite;
	else if (context.surface)
		context.textColor = context.surface->format.RGBToColor(0, 0, 0);
}

Graphics::ManagedSurface *ScrollTextWindow::createPrintBitmap(uint16 resource) {
	_windowHost->loadResource(resource);

	ResourceRecord *record = _windowHost->getResource(resource);
	if (!record || !record->data)
		return nullptr;

	record->refCount++;

	byte *bitmap = record->data;
	byte *expanded = nullptr;

	if ((bitmap[TG_RES_V1_2_6_BITMAP_FLAGS_BYTE_OFFSET] & TG_RES_V1_2_3_1_BITMAP_COMPRESSED_MASK) != 0) {
		expanded = _windowHost->expandBitmap(bitmap);
		bitmap = expanded;
	}

	Graphics::ManagedSurface *surface = nullptr;

	if (bitmap) {
		byte palette[Graphics::PALETTE_COUNT * 4] = {};
		_windowHost->getPalette(palette, 0, Graphics::PALETTE_COUNT);
		memset(palette, kScrollTextWhite, 3);
		surface = createPrintSurface(bitmap, palette);
	}

	if (expanded)
		_windowHost->tgFree(expanded);

	record->refCount--;

	if (record->refCount == 0)
		_windowHost->unloadResource(resource);

	return surface;
}

void ScrollTextWindow::printTextPages(const Graphics::ManagedSurface *bitmap, const Common::String &jobName, bool landscape) {
	Graphics::ManagedSurface page;
	createPrintPage(page, landscape);
	uint32 white = page.format.RGBToColor(0xFF, 0xFF, 0xFF);

	int16 bitmapHeight = 0;
	if (bitmap)
		bitmapHeight = stretchBitmapToPage(*bitmap, page, TG_PRINT_PAGE_OFFSET);

	int16 margin = (int16)((kScrollTextPageMarginPoints * TG_PRINT_PAGE_DPI + kScrollTextPointsPerInch / 2) / kScrollTextPointsPerInch);
	int16 textTop = (int16)(margin + TG_PRINT_PAGE_OFFSET + bitmapHeight);
	int16 pageBottom = (int16)(page.h - TG_PRINT_PAGE_OFFSET);

	ScrollTextContext context;
	context.surface = &page;
	context.backColor = white;

	ScrollTextRect rect;
	rect.left = TG_PRINT_PAGE_OFFSET;
	rect.right = (int16)(page.w - TG_PRINT_PAGE_OFFSET);
	rect.bottom = kScrollTextUnboundedBottom;

	formatText(context, rect, kScrollTextDrawNothing, Common::Point(0, kScrollTextUnboundedBottom));

	int16 total = rect.bottom;
	int16 drawn = 0;
	int16 originY = (int16)-textTop;
	uint16 pageNumber = 1;

	do {
		Common::Point limits(drawn, 0);

		if (pageNumber == 1) {
			limits.y = (int16)(drawn - textTop + pageBottom);
		} else {
			page.fillRect(page.getBounds(), white);
			limits.y = (int16)(drawn - TG_PRINT_PAGE_OFFSET + pageBottom);
		}

		rect.bottom = kScrollTextUnboundedBottom;
		context.originY = originY;
		formatText(context, rect, 0, limits);
		drawn = rect.bottom;

		_windowHost->showPrintDialog(page, jobName, landscape);

		originY = (int16)(originY + pageBottom - TG_PRINT_PAGE_OFFSET);
		pageNumber++;
	} while (pageNumber <= kScrollTextMaxPrintPages && total > drawn);
}

void ScrollTextWindow::adjustBitmapHotSpot(const ScrollText *scrollText, byte *bitmap) const {
	uint16 width = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_WIDTH_OFFSET);
	uint16 height = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET);
	uint16 hotX = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HOT_X_OFFSET);
	uint16 hotY = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HOT_Y_OFFSET);

	if ((scrollText->alignment & kScrollTextAlignRight) != 0)
		hotX = (uint16)(hotX - (width >> 1));
	else if ((scrollText->alignment & kScrollTextAlignCenter) == 0)
		hotX = (uint16)(hotX + ((uint16)(width - 1) >> 1));

	if ((scrollText->alignment & kScrollTextAlignBottom) != 0)
		hotY = (uint16)(hotY - (height >> 1));
	else if ((scrollText->alignment & kScrollTextAlignVerticalCenter) == 0)
		hotY = (uint16)(hotY + ((uint16)(height - 1) >> 1));

	WRITE_LE_UINT16(bitmap + TG_SPR_BITMAP_HOT_X_OFFSET, hotX);
	WRITE_LE_UINT16(bitmap + TG_SPR_BITMAP_HOT_Y_OFFSET, hotY);
}

Graphics::ManagedSurface *ScrollTextWindow::createScrollTextBitmap(const ScrollText *scrollText) const {
	int16 width = (int16)(scrollText->width + 1);
	int16 height = (int16)(scrollText->height + 1);

	if (width <= 0 || height <= 0) {
		warning("ScrollTextWindow::createScrollTextBitmap(): invalid size %dx%d", width, height);
		return nullptr;
	}

	return new Graphics::ManagedSurface(width, height, Graphics::PixelFormat::createFormatCLUT8());
}

Graphics::ManagedSurface *ScrollTextWindow::drawScrollTextBitmap(ScrollTextContext &context, ScrollText *scrollText) {
	if (!scrollText->surface)
		return nullptr;

	ScrollTextRect rect;
	rect.right = (int16)(scrollText->width + 1);
	rect.bottom = (int16)(scrollText->height + 1);

	if (scrollText->total == 0) {
		Common::Point limits(0, kScrollTextUnboundedBottom);
		formatText(context, rect, kScrollTextDrawNothing, limits);

		if (scrollText->lineHeight != 0) {
			int16 lines = (int16)(rect.bottom / scrollText->lineHeight);
			if (lines < 0)
				lines = 0;

			scrollText->total = (int16)(lines + 1);
		} else {
			scrollText->total = 1;
		}

		rect.right = (int16)(scrollText->width + 1);
		rect.bottom = (int16)(scrollText->height + 1);
	}

	context.surface = scrollText->surface;

	fillSurface(context.surface, rect.left, rect.top, rect.right, rect.bottom, 0);
	context.backColor = 0;
	context.originY = (int16)(scrollText->lineHeight * scrollText->top);

	Common::Point limits(context.originY, (int16)(scrollText->lineHeight * scrollText->visible + context.originY));
	formatText(context, rect, 0, limits);

	context.surface = nullptr;

	return scrollText->surface;
}

byte *ScrollTextWindow::renderScrollTextDib(ScrollText *scrollText) {
	ScrollTextContext context;
	Graphics::ManagedSurface *surface = drawScrollTextBitmap(context, scrollText);

	byte *bitmap = nullptr;
	if (surface)
		bitmap = _windowHost->deviceBitmapToDibData(surface, false, 0);

	if (bitmap && !_paletteDevice) {
		byte table[256] = {};
		fillColorTable(table);

		uint32 size = (uint32)READ_LE_UINT16(bitmap + TG_SPR_V1_2_BITMAP_PITCH_OFFSET) * READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET);
		_windowHost->mapBytes(bitmap + READ_LE_UINT16(bitmap), size, table);
	}

	return bitmap;
}

void ScrollTextWindow::replaceScrollTextBitmap(const ScrollText *scrollText, byte *oldBitmap, byte *newBitmap) {
	if (!oldBitmap || scrollText->sprite == 0)
		return;

	_windowHost->replaceSpriteBitmap(scrollText->spriteHandle, oldBitmap, newBitmap);
	_windowHost->tgFree(oldBitmap);
}

uint16 ScrollTextWindow::updateScrollText(ScrollText *scrollText) {
	byte *bitmap = renderScrollTextDib(scrollText);
	if (!bitmap)
		return 0;

	WRITE_LE_UINT16(bitmap + TG_HOST_V1_2_4_BITMAP_RESOURCE_ID, scrollText->bitmap);
	WRITE_LE_UINT16(bitmap + TG_SPR_BITMAP_HOT_X_OFFSET, scrollText->x);
	WRITE_LE_UINT16(bitmap + TG_SPR_BITMAP_HOT_Y_OFFSET, scrollText->y);
	adjustBitmapHotSpot(scrollText, bitmap);

	ResourceRecord *record = _windowHost->getResource(scrollText->bitmap);
	if (!record) {
		warning("ScrollTextWindow::updateScrollText(): resource %d does not exist", scrollText->bitmap);
		_windowHost->tgFree(bitmap);
		return 0;
	}

	byte *oldBitmap = record->data;
	record->data = bitmap;

	replaceScrollTextBitmap(scrollText, oldBitmap, bitmap);

	return 1;
}

uint16 ScrollTextWindow::scrollTextCreate(const uint16 *arguments) {
	deleteScrollText();
	_scrollText = new ScrollText();

	if (_windowFontSlot != kScrollTextNoFontSlot)
		_fonts[_windowFontSlot] = ScrollTextFont();

	ScrollText *scrollText = _scrollText;
	scrollText->sprite = arguments[0];

	if (_loadsSprite)
		_windowHost->loadResource(scrollText->sprite);

	const ResourceRecord *record = _windowHost->getResource(scrollText->sprite);
	if (record)
		scrollText->spriteHandle = record->handle;
	else
		warning("ScrollTextWindow::scrollTextCreate(): resource %d does not exist", scrollText->sprite);

	scrollText->bitmap = arguments[1];
	scrollText->x = arguments[2];
	scrollText->y = arguments[3];
	scrollText->width = arguments[4];
	scrollText->height = arguments[5];

	uint16 flags = arguments[9];

	if ((flags & kScrollTextCreateRight) != 0)
		scrollText->alignment = kScrollTextAlignRight;
	else if ((flags & kScrollTextCreateCenter) != 0)
		scrollText->alignment = kScrollTextAlignCenter;

	if (_fonts[_lineFont].handle != 0) {
		int16 height = 0;
		int16 ascent = 0;
		getTextMetrics(_fonts[_lineFont].handle, height, ascent);

		scrollText->lineHeight = height;

		if (height == 0) {
			warning("ScrollTextWindow::scrollTextCreate(): the font has no height");
		} else {
			scrollText->visible = (int16)(scrollText->height / (uint16)height);

			if ((flags & kScrollTextCreateKeepHeight) == 0)
				scrollText->height = (uint16)((uint16)height * (uint16)scrollText->visible);
		}
	}

	scrollText->surface = createScrollTextBitmap(scrollText);

	if (!updateScrollText(scrollText)) {
		scrollTextDestroy();
		return 0;
	}

	return 1;
}

uint16 ScrollTextWindow::scrollTextDestroy() {
	if (_scrollText) {
		deleteScrollText();
		return 0;
	}

	if (_windowFontSlot != kScrollTextNoFontSlot && _fonts[_windowFontSlot].handle != 0)
		warning("ScrollTextWindow::scrollTextDestroy(): there is no scroll text");

	return kScrollTextNonZeroResult;
}

uint16 ScrollTextWindow::scrollTextGetScrollState() const {
	if (!_scrollText) {
		warning("ScrollTextWindow::scrollTextGetScrollState(): there is no scroll text");
		return 0;
	}

	uint16 state = 0;

	if (_scrollText->top > 0)
		state = 1;

	if ((int16)(_scrollText->total - _scrollText->visible) > _scrollText->top)
		state |= 2;

	return state;
}

uint16 ScrollTextWindow::scrollTextScroll(uint16 command) {
	ScrollText *scrollText = _scrollText;
	if (!scrollText) {
		warning("ScrollTextWindow::scrollTextScroll(): there is no scroll text");
		return 0;
	}

	switch (command) {
	case kScrollTextUp:
		if (scrollText->top > 0)
			scrollText->top--;
		break;
	case kScrollTextDown:
		if ((int16)(scrollText->total - scrollText->visible) > scrollText->top)
			scrollText->top++;
		break;
	case kScrollTextPageUp:
		scrollText->top = (int16)(scrollText->top - scrollText->visible);
		if (scrollText->top < 0)
			scrollText->top = 0;
		break;
	case kScrollTextHome:
		scrollText->top = 0;
		break;
	case kScrollTextPageDown:
		scrollText->top = (int16)(scrollText->top + scrollText->visible);
		if ((int16)(scrollText->total - scrollText->visible) < scrollText->top)
			scrollText->top = MAX<int16>((int16)(scrollText->total - scrollText->visible), 0);
		break;
	case kScrollTextEnd:
		scrollText->top = MAX<int16>((int16)(scrollText->total - scrollText->visible), 0);
		break;
	default:
		break;
	}

	updateScrollText(scrollText);

	return (uint16)scrollText->top;
}

uint16 ScrollTextWindow::scrollTextSetText() {
	if (!_scrollText) {
		warning("ScrollTextWindow::scrollTextSetText(): there is no scroll text");
		return 0;
	}

	_windowHost->loadResource(_scrollText->bitmap);
	_scrollText->top = 0;
	_scrollText->total = 0;

	return updateScrollText(_scrollText);
}

} // End of namespace Topgun
