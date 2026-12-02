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

#include "common/path.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"

#include "graphics/managed_surface.h"

#include "gui/message.h"

#include "topgun/games/virgil/re.h"
#include "topgun/printing.h"
#include "topgun/topgun.h"

namespace Topgun {

enum {
	kFunctionReInitEncyclopedia,
	kFunctionReLookup,
	kFunctionReClosestMatch,
	kFunctionReClosestMatchFree,
	kFunctionReCopy,
	kFunctionRePrint,
	kFunctionScrollTextCreate,
	kFunctionScrollTextDestroy,
	kFunctionScrollTextGetScrollState,
	kFunctionScrollTextScroll,
	kFunctionScrollTextSetText,
	kFunctionCount
};

static const char *const kReDatabaseFileName = "renef431.dat";

static const ScrollTextFontDescription kReFontDescriptions[kReFontCount] = {
	{ "Arial", 24, 700, false, false },
	{ "Times New Roman", 12, 400, false, false },
	{ "Times New Roman", 12, 400, true, false },
	{ "Times New Roman", 12, 500, false, false },
	{ "Times New Roman", 12, 400, false, true },
	{ "Times New Roman", 8, 400, false, false }
};

RePlugin::RePlugin(PluginHost *host, const Common::String &fileName, const TopgunEngine *engine) : ScrollTextWindow(host, kReFontDescriptions, kReFontCount, false, false), _host(host), _engine(engine), _fileName(fileName) {
	_lineFont = kReFontHeading;
	if (_engine->_version >= kVersionV2_0_3)
		_lineFont = kReFontText;

	if (_engine->_version < kVersionV2_0_3)
		_windowFontSlot = kReFontSmall;
}

RePlugin::~RePlugin() {
	delete _referenceEngine;
}

bool RePlugin::init() {
	freeCurrentState();

	if (!_resources.loadFromEXE(Common::Path(_fileName)))
		return false;

	_referenceEngine = new ReferenceEngine();
	initCurrentState();

	return true;
}

void RePlugin::free() {
	freeCurrentState();
}

int RePlugin::findFunction(const Common::String &name) const {
	if (name.equalsIgnoreCase("reInitEncyclopedia"))
		return kFunctionReInitEncyclopedia;
	if (name.equalsIgnoreCase("reLookup"))
		return kFunctionReLookup;
	if (name.equalsIgnoreCase("reClosestMatch"))
		return kFunctionReClosestMatch;
	if (name.equalsIgnoreCase("reClosestMatchFree"))
		return kFunctionReClosestMatchFree;
	if (name.equalsIgnoreCase("reCopy"))
		return kFunctionReCopy;
	if (name.equalsIgnoreCase("rePrint"))
		return kFunctionRePrint;
	if (name.equalsIgnoreCase("ScrollText_Create"))
		return kFunctionScrollTextCreate;
	if (name.equalsIgnoreCase("ScrollText_Destroy"))
		return kFunctionScrollTextDestroy;
	if (name.equalsIgnoreCase("ScrollText_GetScrollState"))
		return kFunctionScrollTextGetScrollState;
	if (name.equalsIgnoreCase("ScrollText_Scroll"))
		return kFunctionScrollTextScroll;
	if (name.equalsIgnoreCase("ScrollText_SetText"))
		return kFunctionScrollTextSetText;

	return -1;
}

uint16 RePlugin::callFunction(int function, const uint16 *arguments, uint16 count) {
	if (function < 0 || function >= kFunctionCount) {
		warning("RePlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint16 expected = 0;
	switch (function) {
	case kFunctionReClosestMatch:
	case kFunctionReClosestMatchFree:
	case kFunctionScrollTextDestroy:
	case kFunctionScrollTextSetText:
		expected = 1;
		break;
	case kFunctionScrollTextScroll:
		expected = 2;
		break;
	case kFunctionReLookup:
	case kFunctionRePrint:
		expected = 3;
		break;
	case kFunctionScrollTextCreate:
		expected = kScrollTextArgumentCount;
		break;
	}

	if (count < expected)
		warning("RePlugin::callFunction(): function %d expects %d arguments, got %d", function, expected, count);

	uint16 values[kScrollTextArgumentCount];
	for (int i = 0; i < kScrollTextArgumentCount; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionReInitEncyclopedia:
		return reInitEncyclopedia();
	case kFunctionReLookup:
		return reLookup(values[0], values[1], values[2]);
	case kFunctionReClosestMatch:
		return reClosestMatch(values[0]);
	case kFunctionReClosestMatchFree:
		return reClosestMatchFree(values[0]);
	case kFunctionReCopy:
		return reCopy();
	case kFunctionRePrint:
		return rePrint(values[0], values[1], values[2]);
	case kFunctionScrollTextCreate:
		return scrollTextCreate(values);
	case kFunctionScrollTextDestroy:
		return scrollTextDestroy();
	case kFunctionScrollTextGetScrollState:
		return scrollTextGetScrollState();
	case kFunctionScrollTextScroll:
		return scrollTextScroll(values[1]);
	case kFunctionScrollTextSetText:
		return scrollTextSetText();
	}

	return 0;
}

void RePlugin::freeCurrentState() {
	if (_open)
		closeEncyclopedia();

	deleteScrollText();

	for (uint16 i = 0; i < kReFontCount; i++)
		_fonts[i] = ScrollTextFont();

	_article.clear();
	_articleCapacity = 0;
	_articleLength = 0;
	_hasArticlePalette = false;

	delete _referenceEngine;
	_referenceEngine = nullptr;

	_application = nullptr;
	_database = nullptr;
	_entryList = nullptr;
	_indexList = nullptr;
}

void RePlugin::initCurrentState() {
	_open = false;
	_paletteDevice = _host->isPaletteDevice();
}

uint16 RePlugin::rePrint(uint16 resource, uint16 bitmapOnly, uint16 orientation) {
	if (_printing || resource == 0)
		return 0;

	if (bitmapOnly == 0 && (!_open || _article.empty()))
		return 0;

	bool landscape = (orientation != 0);

	Common::String jobName = _resources.loadString(kReStringTitle);
	if (jobName.size() >= kReTitleSize)
		jobName = jobName.substr(0, kReTitleSize - 1);

	_printing = true;

	Graphics::ManagedSurface *bitmap = createPrintBitmap(resource);

	if (bitmapOnly != 0) {
		if (bitmap)
			_host->showPrintDialog(*bitmap, jobName, landscape);
	} else {
		ScrollTextFont screenFonts[kReFontCount];
		for (uint16 i = 0; i < kReFontCount; i++)
			screenFonts[i] = _fonts[i];

		ScrollText *screenScrollText = _scrollText;
		_scrollText = nullptr;

		createArticleFonts(TG_PRINT_PAGE_DPI);

		printTextPages(bitmap, jobName, landscape);

		for (uint16 i = 0; i < kReFontCount; i++) {
			if (_fonts[i].handle != 0)
				_host->deleteFont(_fonts[i].handle);

			_fonts[i] = screenFonts[i];
		}

		_scrollText = screenScrollText;
	}

	delete bitmap;
	_printing = false;

	return 1;
}

void RePlugin::showEncyclopediaLoadError() {
	Common::String title = _resources.loadString(kReStringTitle);
	if (title.size() >= kReTitleSize)
		title = title.substr(0, kReTitleSize - 1);

	Common::String format = _resources.loadString(kReStringLoadError);
	if (format.size() >= kReMessageSize)
		format = format.substr(0, kReMessageSize - 1);

	Common::String message = Common::String::format(format.c_str(), kReDatabaseFileName);
	Common::String text = title + "\n\n" + message;

	GUI::MessageDialog dialog(Common::U32String(text.c_str(), Common::kWindows1252));
	dialog.runModal();
}

void RePlugin::appendArticleText(const char *text, uint16 length) {
	if (_articleLength + length > _articleCapacity) {
		_articleCapacity += kReArticleGrowSize;
		_article.resize(_articleCapacity);
	}

	uint16 position = (uint16)_articleLength;

	for (uint16 i = 0; i < length; i++)
		_article[(uint16)(position + i)] = (byte)text[i];

	_articleLength += length;
}

uint16 RePlugin::reClosestMatch(uint16 stringId) {
	if (!_open)
		return 0;

	const ReDatabase *database = static_cast<const ReDatabase *>(_database);

	_article.clear();
	_articleCapacity = 0;

	if (_referenceEngine->reMemory(_indexList, database, kReTypeIndexList, kReOperationOpen, kReClosestMatchTerms) == kReStatusFailed)
		return 0;

	ReIndexList *list = static_cast<ReIndexList *>(_indexList);

	const char *word = _host->getString(stringId);
	if (!word) {
		warning("RePlugin::reClosestMatch(): string %d does not exist", stringId);
		word = "";
	}

	list->word = word;
	list->database = database->id;
	list->unk_0D = 0;

	if (_referenceEngine->reIdxLst(list, kReOptionIndexList, kReOperationOpen) == kReStatusFailed) {
		_referenceEngine->reMemory(_indexList, database, kReTypeIndexList, kReOperationClose, 0);
		return 0;
	}

	_referenceEngine->reIdxLst(list, kReOptionIndexList, kReOperationClose);

	uint16 count = list->count;
	if (count == 0)
		return 0;

	const char *terms = (const char *)list->terms.data();
	uint16 half = count >> 1;

	for (uint16 i = 0; i < half; i++)
		terms += strlen(terms) + 1;

	uint32 size = 0;
	const char *term = terms;

	for (uint16 i = 0; i < half; i++) {
		uint16 length = (uint16)(strlen(term) + 1);
		size += (uint16)(length + 2);
		term += length;
	}

	uint16 handle = _host->globalAlloc(size + 1);

	if (handle != 0) {
		uint32 blockSize = 0;
		byte *block = _host->globalLock(handle, blockSize);
		uint32 position = 0;
		term = terms;

		for (uint16 i = 0; i < half; i++) {
			block[position++] = '.';
			block[position++] = '0';

			uint16 length = (uint16)(strlen(term) + 1);
			memcpy(block + position, term, length);
			position += length;
			term += length;
		}

		block[position] = 0;
	}

	_referenceEngine->reMemory(_indexList, database, kReTypeIndexList, kReOperationClose, 0);

	return handle;
}

uint16 RePlugin::reClosestMatchFree(uint16 handle) {
	if (handle == 0)
		return kReNonZeroResult;

	_host->globalFree(handle);
	return 0;
}

uint16 RePlugin::reLookup(uint16 stringId, uint16 unused, uint16 hit) {
	if (!_open)
		return 0;

	const ReDatabase *database = static_cast<const ReDatabase *>(_database);

	_article.clear();
	_articleCapacity = 0;

	if (_referenceEngine->reMemory(_entryList, database, kReTypeEntryList, kReOperationOpen, 0) == kReStatusFailed)
		return 0;

	ReEntryList *list = static_cast<ReEntryList *>(_entryList);

	const char *word = _host->getString(stringId);
	if (!word) {
		warning("RePlugin::reLookup(): string %d does not exist", stringId);
		word = "";
	}

	list->word = word;
	list->mode = 1;
	list->database = database->id;
	list->unk_09 = 0;

	if (_referenceEngine->reEntLst(list, kReOptionEntryList, kReOperationOpen) == kReStatusFailed) {
		_referenceEngine->reMemory(_entryList, database, kReTypeEntryList, kReOperationClose, 0);
		return 0;
	}

	uint16 hits = list->count;
	ReObject *tokenObject = nullptr;

	if (_referenceEngine->reMemory(tokenObject, database, kReTypeTokenSet, kReOperationOpen, 0) == kReStatusFailed) {
		_referenceEngine->reMemory(_entryList, database, kReTypeEntryList, kReOperationClose, 0);
		return 0;
	}

	ReTokenSet *tokenSet = static_cast<ReTokenSet *>(tokenObject);

	uint32 address = 0;
	if (hit < hits)
		address = list->entries[hit].address;
	else
		warning("RePlugin::reLookup(): hit %d does not exist", hit);

	tokenSet->entry = address;
	tokenSet->database = database->id;
	tokenSet->mode = 0;
	tokenSet->unk_0E = 0;

	_article.resize(kReArticleGrowSize);
	_articleCapacity = kReArticleGrowSize;
	_articleLength = 0;

	byte lastCharacter = ' ';
	uint16 upperCase = 0;
	byte previousType = 0;

	if (_referenceEngine->reToken(tokenSet, kReOptionTokens, kReOperationOpen) != kReStatusFailed) {
		do {
			bool hidden = false;

			for (int16 i = 0; i < tokenSet->count; i++) {
				ReToken &token = tokenSet->tokens[i];

				if ((token.flags & kReTokenNewField) != 0) {
					if (hidden && token.type == 7 && token.text[0] == ',') {
						appendArticleText(",", 1);
						token.text++;
						token.length--;
					}

					hidden = false;

					switch (token.type) {
					case 0:
					case 3:
						if (previousType != 0 && previousType != 3)
							appendArticleText("\n", 1);
						break;
					case 1:
					case 4:
					case 5:
					case 9:
						appendArticleText("\n", 1);
						break;
					case 2:
					case 15:
						hidden = true;
						break;
					case 7:
					case 8:
					case 17:
						if (previousType != 7 && previousType != 8 && previousType != 17)
							appendArticleText("\n", 1);
						break;
					default:
						break;
					}

					if (!hidden) {
						if (_articleLength != 0)
							appendArticleText("", 1);

						const char marker[2] = { kReMarkerStyle, (char)token.type };
						appendArticleText(marker, 2);

						previousType = token.type;
					}

					while (token.length != 0 && token.text[0] == ' ') {
						token.text++;
						token.length--;
					}

					lastCharacter = ' ';
				} else if (token.type == 15 || token.type == 2) {
					hidden = true;
				}

				if (hidden)
					continue;

				if ((token.flags & kReTokenAttribute) != 0 && token.type != 3) {
					if (_articleLength != 0)
						appendArticleText("", 1);

					const char marker[2] = { kReMarkerAttribute, (char)token.attribute };
					appendArticleText(marker, 2);

					upperCase = token.attribute & kReAttributeUpperCase;
				}

				if (upperCase != 0) {
					for (uint16 j = 0; j < token.length; j++) {
						if (token.text[j] >= 'a' && token.text[j] <= 'z')
							token.text[j] -= 'a' - 'A';
					}
				}

				if ((token.flags & kReTokenSpace) != 0 && lastCharacter != ' ' && token.text[0] != ' ')
					appendArticleText(" ", 1);

				if (token.length != 0) {
					appendArticleText(token.text, token.length);

					lastCharacter = _article[(uint16)(_articleLength - 1)];
					if (lastCharacter == 0)
						lastCharacter = ' ';
				}
			}
		} while (_referenceEngine->reToken(tokenSet, kReOptionTokens, kReOperationNext) != kReStatusFailed);
	}

	appendArticleText("", 1);

	_referenceEngine->reToken(tokenSet, kReOptionTokens, kReOperationClose);
	_referenceEngine->reMemory(tokenObject, database, kReTypeTokenSet, kReOperationClose, 0);
	_referenceEngine->reMemory(_entryList, database, kReTypeEntryList, kReOperationClose, 0);

	return hits;
}

uint16 RePlugin::reCopy() {
	if (!_open || _article.empty())
		return 0;

	uint32 size = _articleLength + kReClipboardMargin;
	Common::String text;
	uint16 position = 0;
	uint16 end = (uint16)_articleLength;
	uint16 column = 0;

	if (end > position) {
		do {
			if (_article[position] == kReMarkerStyle)
				position += 2;

			if (_article[position] == kReMarkerAttribute)
				position += 2;

			if (_article[position] != 0) {
				do {
					if (column >= kReClipboardColumns) {
						text += "\r\n";
						column = 0;
					}

					while (_article[position] != 0 && _article[position] != ' ' && _article[position] != '\n') {
						byte character = _article[position];

						if (character == 0x93 || character == 0x94) {
							text += '"';
						} else if (character == 0x96) {
							text += '-';
						} else if (character == 0x97) {
							text += "--";
							column++;
						} else {
							text += (char)character;
						}

						column++;
						position++;
					}

					if (_article[position] != 0) {
						if (_article[position] == '\n') {
							text += "\r\n";
							column = 0;
						} else {
							text += ' ';
							column++;
						}

						position++;
					}
				} while (_article[position] != 0);
			}

			position++;
		} while (position < end);
	}

	if (text.size() >= size)
		warning("RePlugin::reCopy(): the text is longer than the block of the clipboard");

	return g_system->setTextInClipboard(Common::U32String(text.c_str(), Common::kWindows1252)) ? 1 : 0;
}

void RePlugin::formatText(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) {
	reFormat(context, rect, flags, limits);
}

void RePlugin::reFormat(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) {
	if (_article.empty())
		return;

	const byte *buffer = _article.data();
	uint16 end = (uint16)_articleLength;
	ScrollTextRect textRect = rect;
	textRect.bottom = kScrollTextUnboundedBottom;
	int16 drawnHeight = 0;

	int16 height = 0;
	int16 smallAscent = 0;
	selectFont(context, kReFontSmall);
	getTextMetrics(context.font.handle, height, smallAscent);

	ScrollTextFont previousFont = context.font;
	int16 ascent = 0;
	selectFont(context, kReFontText);
	getTextMetrics(context.font.handle, height, ascent);

	int16 raise = (int16)(ascent - smallAscent);

	setArticleTextColor(context, 0, 0, 0);
	initTextLayout(context, rect);

	if (end > 0) {
		uint16 text = 0;

		do {
			textRect.bottom = kScrollTextUnboundedBottom;
			int16 offsetY = 0;

			if (buffer[text] == kReMarkerStyle) {
				text++;
				byte style = buffer[text];
				text++;

				switch (style) {
				case 0:
				case 3:
					selectFont(context, kReFontHeading);
					setArticleTextColor(context, 0, 0, 0);
					break;
				case 1:
				case 2:
				case 8:
					selectFont(context, kReFontItalic);
					setArticleTextColor(context, 0, 0, 0xFF);
					break;
				case 4:
					selectFont(context, kReFontMedium);
					setArticleTextColor(context, 0, 0xFF, 0);
					break;
				case 5:
					selectFont(context, kReFontMedium);
					setArticleTextColor(context, 0, 0, 0);
					break;
				case 7:
					selectFont(context, kReFontText);
					setArticleTextColor(context, 0, 0, 0);
					break;
				case 9:
					selectFont(context, kReFontItalic);
					setArticleTextColor(context, 0, 0, 0);
					break;
				default:
					break;
				}
			}

			if (buffer[text] == kReMarkerAttribute) {
				text++;
				byte attribute = buffer[text];

				if ((attribute & kReAttributeMedium) != 0) {
					selectFont(context, kReFontMedium);
				} else if ((attribute & kReAttributeItalic) != 0) {
					selectFont(context, kReFontItalic);
				} else if ((attribute & kReAttributeUnderline) != 0) {
					selectFont(context, kReFontUnderline);
				} else if ((attribute & kReAttributeSmall) != 0) {
					selectFont(context, kReFontSmall);
				} else if ((attribute & (kReAttributeRaised | kReAttributeUpperCase)) != 0) {
					selectFont(context, kReFontSmall);
					offsetY = raise;
				} else {
					selectFont(context, kReFontText);
				}

				text++;
			}

			drawnHeight = drawWrappedText(context, buffer, text, kScrollTextWholeString, textRect, flags | kScrollTextDrawFormat, offsetY, limits);

			text = (uint16)(text + strlen((const char *)buffer + text) + 1);
		} while (text < end);
	}

	rect.bottom = drawnHeight;
	context.font = previousFont;
}

uint16 RePlugin::reInitEncyclopedia() {
	return openEncyclopedia();
}

void RePlugin::closeEncyclopedia() {
	_referenceEngine->reDb(static_cast<ReDatabase *>(_database), kReOptionDefault, kReOperationClose);
	_referenceEngine->reMemory(_database, nullptr, kReTypeDatabase, kReOperationClose, 0);
	_referenceEngine->reApp(static_cast<ReApplication *>(_application), kReOptionDefault, kReOperationClose);
	_referenceEngine->reMemory(_application, nullptr, kReTypeApplication, kReOperationClose, 0);

	_article.clear();

	for (uint16 i = 0; i < kReFontCount; i++) {
		if (_fonts[i].handle != 0)
			_host->deleteFont(_fonts[i].handle);
	}

	_hasArticlePalette = false;
	_open = false;
}

uint16 RePlugin::openEncyclopedia() {
	_article.clear();

	if (_referenceEngine->reMemory(_application, nullptr, kReTypeApplication, kReOperationOpen, 0) == kReStatusFailed) {
		showEncyclopediaLoadError();
		return 0;
	}

	ReApplication *application = static_cast<ReApplication *>(_application);

	if (_referenceEngine->reApp(application, kReOptionDefault, kReOperationOpen) == kReStatusFailed) {
		showEncyclopediaLoadError();
		return 0;
	}

	if (_referenceEngine->reMemory(_database, application, kReTypeDatabase, kReOperationOpen, 0) == kReStatusFailed) {
		showEncyclopediaLoadError();
		return 0;
	}

	ReDatabase *database = static_cast<ReDatabase *>(_database);
	database->fileName = kReDatabaseFileName;
	database->attributes = 0x80;
	database->cookie = 0;

	if (_referenceEngine->reDb(database, kReOptionDefault, kReOperationOpen) == kReStatusFailed) {
		showEncyclopediaLoadError();
		return 0;
	}

	if (!createArticleFonts()) {
		showEncyclopediaLoadError();
		return 0;
	}

	_hasArticlePalette = false;
	createArticlePalette();

	_open = true;
	return 1;
}

} // End of namespace Topgun
