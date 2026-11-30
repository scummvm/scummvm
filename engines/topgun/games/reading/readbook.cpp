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
#include "common/path.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"

#include "graphics/managed_surface.h"

#include "topgun/games/reading/readbook.h"
#include "topgun/games/reading/readdatabase.h"

namespace Topgun {

enum {
	kFunctionReadBookInit,
	kFunctionReadBookTerm,
	kFunctionReadBookGetType,
	kFunctionReadBookGetBookTitle,
	kFunctionReadBookLoadBook,
	kFunctionReadBookCopy,
	kFunctionReadBookPrint,
	kFunctionReadBookCreateScroll,
	kFunctionReadBookDestroyScroll,
	kFunctionReadBookGetScrollState,
	kFunctionReadBookScroll,
	kFunctionCount
};

static const char *const kReadBookDatabaseName = "READBOOK.DB";

static const ScrollTextFontDescription kReadBookFontDescriptions[kReadBookFontCount] = {
	{ "Times New Roman", 12, 400, false, false },
	{ "Arial", 24, 700, false, false },
	{ "Times New Roman", 12, 400, true, false },
	{ "Times New Roman", 12, 700, false, false }
};

ReadBookPlugin::ReadBookPlugin(PluginHost *host, const Common::String &fileName) : ScrollTextWindow(host, kReadBookFontDescriptions, kReadBookFontCount, true, true), _host(host), _fileName(fileName) {
}

ReadBookPlugin::~ReadBookPlugin() {
	releaseDisplayObjects();
}

bool ReadBookPlugin::init() {
	freeCurrentState();

	if (!_resources.loadFromEXE(Common::Path(_fileName)))
		return false;

	_paletteDevice = _host->isPaletteDevice();

	return true;
}

void ReadBookPlugin::free() {
	freeCurrentState();
}

int ReadBookPlugin::findFunction(const Common::String &name) const {
	if (name.equalsIgnoreCase("ReadBook_Init"))
		return kFunctionReadBookInit;
	if (name.equalsIgnoreCase("ReadBook_Term"))
		return kFunctionReadBookTerm;
	if (name.equalsIgnoreCase("ReadBook_GetType"))
		return kFunctionReadBookGetType;
	if (name.equalsIgnoreCase("ReadBook_GetBookTitle"))
		return kFunctionReadBookGetBookTitle;
	if (name.equalsIgnoreCase("ReadBook_LoadBook"))
		return kFunctionReadBookLoadBook;
	if (name.equalsIgnoreCase("ReadBook_Copy"))
		return kFunctionReadBookCopy;
	if (name.equalsIgnoreCase("ReadBook_Print"))
		return kFunctionReadBookPrint;
	if (name.equalsIgnoreCase("ReadBook_CreateScroll"))
		return kFunctionReadBookCreateScroll;
	if (name.equalsIgnoreCase("ReadBook_DestroyScroll"))
		return kFunctionReadBookDestroyScroll;
	if (name.equalsIgnoreCase("ReadBook_GetScrollState"))
		return kFunctionReadBookGetScrollState;
	if (name.equalsIgnoreCase("ReadBook_Scroll"))
		return kFunctionReadBookScroll;

	return -1;
}

uint16 ReadBookPlugin::callFunction(int function, const uint16 *arguments, uint16 count) {
	if (function < 0 || function >= kFunctionCount) {
		warning("ReadBookPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint16 expected = 0;
	switch (function) {
	case kFunctionReadBookDestroyScroll:
		expected = 1;
		break;
	case kFunctionReadBookGetType:
	case kFunctionReadBookLoadBook:
	case kFunctionReadBookScroll:
		expected = 2;
		break;
	case kFunctionReadBookGetBookTitle:
	case kFunctionReadBookPrint:
		expected = 3;
		break;
	case kFunctionReadBookCreateScroll:
		expected = kScrollTextArgumentCount;
		break;
	}

	if (count < expected)
		warning("ReadBookPlugin::callFunction(): function %d expects %d arguments, got %d", function, expected, count);

	uint16 values[kScrollTextArgumentCount];
	for (int i = 0; i < kScrollTextArgumentCount; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionReadBookInit:
		return readBookInit();
	case kFunctionReadBookTerm:
		return readBookTerm();
	case kFunctionReadBookGetType:
		return getType(values[0], values[1]);
	case kFunctionReadBookGetBookTitle:
		return getBookTitle(values[0], values[1], values[2]);
	case kFunctionReadBookLoadBook:
		return loadBook(values[0], values[1]);
	case kFunctionReadBookCopy:
		return readBookCopy();
	case kFunctionReadBookPrint:
		return readBookPrint(values[0], values[1], values[2]);
	case kFunctionReadBookCreateScroll:
		return scrollTextCreate(values);
	case kFunctionReadBookDestroyScroll:
		return scrollTextDestroy();
	case kFunctionReadBookGetScrollState:
		return scrollTextGetScrollState();
	case kFunctionReadBookScroll:
		return scrollTextScroll(values[1]);
	}

	return 0;
}

void ReadBookPlugin::freeCurrentState() {
	unloadBooks();
	releaseDisplayObjects();

	_file.close();
	_index.clear();
	_text.clear();
	_typeCount = 0;
	_bookCount = 0;
	_textSize = 0;
}

const char *ReadBookPlugin::getRecordString(uint32 record, uint32 field) const {
	return (const char *)_index.data() + record * kReadBookRecordSize + field;
}

uint16 ReadBookPlugin::readBookInit() {
	if (!initDisplayObjects(_initialized)) {
		ReadDatabasePlugin::showLoadError(_resources, kReadBookDatabaseName);
		return 0;
	}

	Common::Path path(kReadBookDatabaseName);
	if (!Common::File::exists(path)) {
		ReadDatabasePlugin::showLoadError(_resources, kReadBookDatabaseName);
		return 0;
	}

	_file.close();

	if (!_file.open(path)) {
		ReadDatabasePlugin::showLoadError(_resources, kReadBookDatabaseName);
		return 0;
	}

	if (_file.size() < kReadBookHeaderSize) {
		warning("ReadBookPlugin::readBookInit(): the file '%s' has no header", kReadBookDatabaseName);
		return 0;
	}

	_typeCount = _file.readUint32LE();
	_bookCount = _file.readUint32LE();

	uint32 room = ((uint32)_file.size() - kReadBookHeaderSize) / kReadBookRecordSize;
	if (_bookCount > room) {
		warning("ReadBookPlugin::readBookInit(): %u books do not fit in the file", _bookCount);
		_bookCount = room;
	}

	_index.clear();
	_index.resize(_bookCount * kReadBookRecordSize + 1);

	if (_bookCount != 0)
		_file.read(_index.data(), _bookCount * kReadBookRecordSize);

	_text.clear();
	_textSize = 0;

	return 1;
}

uint16 ReadBookPlugin::readBookTerm() {
	unloadBooks();

	return 1;
}

void ReadBookPlugin::unloadBooks() {
	if (!_initialized)
		return;

	_index.clear();
	_text.clear();
	_file.close();

	freeDisplayObjects(_initialized);
}

uint16 ReadBookPlugin::getType(uint16 index, uint16 stringId) {
	if (stringId == 0)
		return (uint16)_typeCount;

	if (_index.empty() || _typeCount <= index)
		return 0;

	uint32 type = 0;
	uint32 record = 0;
	uint16 remaining = index;

	while (remaining != 0) {
		if (record >= _bookCount) {
			warning("ReadBookPlugin::getType(): the type %d does not exist", index);
			return 0;
		}

		if (_host->compareStringsIgnoreCase(getRecordString(record, kReadBookType), getRecordString(type, kReadBookType)) != 0) {
			remaining--;
			type = record;
		}

		record++;
	}

	_host->setString(stringId, getRecordString(type, kReadBookType));

	return 1;
}

uint16 ReadBookPlugin::getBookTitle(uint16 typeString, uint16 index, uint16 stringId) {
	if (typeString == 0 || _index.empty())
		return 0;

	const char *type = _host->getString(typeString);
	if (!type) {
		warning("ReadBookPlugin::getBookTitle(): string %d does not exist", typeString);
		return 0;
	}

	uint32 first = 0;
	while (first < _bookCount && _host->compareStringsIgnoreCase(type, getRecordString(first, kReadBookType)) != 0)
		first++;

	if (stringId == 0) {
		uint32 next = first + 1;
		while (next < _bookCount && _host->compareStringsIgnoreCase(type, getRecordString(next, kReadBookType)) == 0)
			next++;

		return (uint16)(next - first);
	}

	uint16 record = (uint16)(first + index);

	if (record >= _bookCount || _host->compareStringsIgnoreCase(type, getRecordString(record, kReadBookType)) != 0)
		return 0;

	_host->setString(stringId, getRecordString(record, kReadBookTitle));

	return 1;
}

uint16 ReadBookPlugin::loadBook(uint16 typeString, uint16 titleString) {
	if (_index.empty() || !_scrollText)
		return 0;

	const char *type = _host->getString(typeString);
	const char *title = _host->getString(titleString);
	if (!type || !title) {
		warning("ReadBookPlugin::loadBook(): string %d or %d does not exist", typeString, titleString);
		return 0;
	}

	for (uint32 i = 0; i < _bookCount; i++) {
		if (_host->compareStringsIgnoreCase(type, getRecordString(i, kReadBookType)) != 0 || _host->compareStringsIgnoreCase(title, getRecordString(i, kReadBookTitle)) != 0)
			continue;

		const byte *record = _index.data() + i * kReadBookRecordSize;
		uint32 offset = READ_LE_UINT32(record + kReadBookTextOffset);
		uint32 size = READ_LE_UINT32(record + kReadBookTextSize);

		if (size > kReadBookMaxTextSize) {
			warning("ReadBookPlugin::loadBook(): %u bytes of text do not fit", size);
			size = kReadBookMaxTextSize;
		}

		_textSize = size;
		_text.clear();
		_text.resize(size + 1);

		if (offset > (uint32)_file.size()) {
			warning("ReadBookPlugin::loadBook(): the text of book %u is past the end of the file", i);
		} else if (size != 0) {
			_file.seek(offset);
			_file.read(_text.data(), size);
		}

		break;
	}

	scrollTextSetText();

	return 1;
}

uint16 ReadBookPlugin::readBookCopy() {
	if (!_initialized || _text.empty())
		return 0;

	uint32 size = _textSize + kReadBookClipboardMargin;
	Common::String text;
	uint16 position = 0;
	uint16 end = (uint16)_textSize;
	uint16 column = 0;

	if (end > position) {
		do {
			if (_text[position] <= kReadBookFontCount)
				position++;

			if (_text[position] != 0) {
				do {
					if (column >= kReadBookClipboardColumns) {
						text += "\r\n";
						column = 0;
					}

					while (_text[position] != ' ' && _text[position] != '\n' && (int8)_text[position] > '\n') {
						text += (char)_text[position];
						column++;
						position++;
					}

					if (_text[position] != 0) {
						if (_text[position] == '\n') {
							text += "\r\n";
							column = 0;
						} else if ((int8)_text[position] > '\n') {
							text += ' ';
							column++;
						}

						position++;
					}
				} while (_text[position] != 0);
			}

			position++;
		} while (position < end);
	}

	if (text.size() >= size)
		warning("ReadBookPlugin::readBookCopy(): the text is longer than the block of the clipboard");

	return g_system->setTextInClipboard(Common::U32String(text.c_str(), Common::kWindows1252)) ? 1 : 0;
}

uint16 ReadBookPlugin::readBookPrint(uint16 resource, uint16 bitmapOnly, uint16 orientation) {
	if (_printing || resource == 0)
		return 0;

	if (bitmapOnly == 0 && (!_initialized || _text.empty()))
		return 0;

	bool landscape = (orientation != 0);

	Common::String jobName = _resources.loadString(kReadDbStringTitle);
	if (jobName.size() >= kReadDbTitleSize)
		jobName = jobName.substr(0, kReadDbTitleSize - 1);

	_printing = true;

	Graphics::ManagedSurface *bitmap = createPrintBitmap(resource);

	if (bitmapOnly != 0) {
		if (bitmap)
			_host->showPrintDialog(*bitmap, jobName, landscape);
	} else {
		int16 pageWidth = landscape ? kReadBookPageLongSide : kReadBookPageShortSide;
		int16 pageHeight = landscape ? kReadBookPageShortSide : kReadBookPageLongSide;

		Graphics::PixelFormat format(4, 8, 8, 8, 8, 16, 8, 0, 24);
		Graphics::ManagedSurface page(pageWidth, pageHeight, format);
		uint32 white = format.RGBToColor(0xFF, 0xFF, 0xFF);
		page.fillRect(page.getBounds(), white);

		int16 bitmapHeight = 0;
		if (bitmap)
			bitmapHeight = stretchBitmapToPage(*bitmap, page, kReadBookPageOffset);

		int16 margin = (int16)((kReadBookPageMarginPoints * kReadBookPrinterDpi + kScrollTextPointsPerInch / 2) / kScrollTextPointsPerInch);
		int16 textTop = (int16)(margin + kReadBookPageOffset + bitmapHeight);
		int16 pageBottom = (int16)(pageHeight - kReadBookPageOffset);

		deleteArticleFonts();
		createArticleFonts(kReadBookPrinterDpi);

		ScrollTextContext context;
		context.surface = &page;
		context.backColor = white;

		ScrollTextRect rect;
		rect.left = kReadBookPageOffset;
		rect.right = (int16)(pageWidth - kReadBookPageOffset);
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
				limits.y = (int16)(drawn - kReadBookPageOffset + pageBottom);
			}

			rect.bottom = kScrollTextUnboundedBottom;
			context.originY = originY;
			formatText(context, rect, 0, limits);
			drawn = rect.bottom;

			_host->showPrintDialog(page, jobName, landscape);

			originY = (int16)(originY + pageBottom - kReadBookPageOffset);
			pageNumber++;
		} while (pageNumber <= kReadBookMaxPrintPages && total > drawn);

		deleteArticleFonts();
		createArticleFonts();
	}

	delete bitmap;
	_printing = false;

	return 1;
}

void ReadBookPlugin::formatText(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) {
	if (_text.empty())
		return;

	const byte *buffer = _text.data();
	uint16 end = (uint16)_textSize;
	ScrollTextRect textRect = rect;
	int16 drawnHeight = 0;

	ScrollTextFont previousFont = context.font;
	selectFont(context, 0);
	setArticleTextColor(context, 0, 0, 0);
	initTextLayout(context, rect);

	uint16 text = 0;
	if (buffer[text] == 0)
		text++;

	while (text < end) {
		textRect.bottom = kScrollTextUnboundedBottom;

		if (buffer[text] <= kReadBookFontCount) {
			if (buffer[text] != 0)
				selectFont(context, buffer[text] - 1);

			text++;
		}

		drawnHeight = drawWrappedText(context, buffer, text, kScrollTextWholeString, textRect, flags | kScrollTextDrawFormat, 0, limits);

		text = (uint16)(text + strlen((const char *)buffer + text) + 1);
	}

	rect.bottom = drawnHeight;
	context.font = previousFont;
}

} // End of namespace Topgun
