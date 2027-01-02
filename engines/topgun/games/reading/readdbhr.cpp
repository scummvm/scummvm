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
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/reading/readdbhr.h"

namespace Topgun {

enum {
	kFunctionReadDbHrInit,
	kFunctionReadDbHrTerm,
	kFunctionReadDbHrCreateList,
	kFunctionReadDbHrDeleteList,
	kFunctionReadDbHrEmptyList,
	kFunctionReadDbHrRandomizeList,
	kFunctionReadDbHrQuery,
	kFunctionReadDbHrGetListTitle,
	kFunctionReadDbHrGetNumSentences,
	kFunctionReadDbHrGetNumQuestions,
	kFunctionReadDbHrGetListSentence,
	kFunctionReadDbHrGetListQuestions,
	kFunctionReadDbHrGetParaWave,
	kFunctionReadDbHrGetQuesWave,
	kFunctionReadDbHrReadParagraph,
	kFunctionReadDbHrGetNumLines,
	kFunctionReadDbHrGetDisplayLines,
	kFunctionReadDbHrDisplayNext,
	kFunctionReadDbHrClear,
	kFunctionReadDbHrCreateScroll,
	kFunctionReadDbHrDestroyScroll,
	kFunctionReadDbHrGetScrollState,
	kFunctionReadDbHrScroll,
	kFunctionCount
};

static const ReadDbLayout kReadDbHrLayout = { "READDBHR.DB", 434, 0xFFFE, 5, kReadDbHrDataSize, 0, 0 };

static const ScrollTextFontDescription kReadDbHrFontDescriptions[kReadDbHrFontCount] = {
	{ "Arial Bold", 12, 400, false, false },
	{ "Arial", 24, 700, false, false },
	{ "Arial Bold", 16, 400, true, false },
	{ "Arial Bold", 16, 700, false, false }
};

ReadDbHrPlugin::ReadDbHrPlugin(PluginHost *host, const Common::String &fileName) : ReadDatabasePlugin(host, fileName, kReadDbHrLayout), ScrollTextWindow(host, kReadDbHrFontDescriptions, kReadDbHrFontCount, true, true) {
}

ReadDbHrPlugin::~ReadDbHrPlugin() {
	releaseDisplayObjects();
}

bool ReadDbHrPlugin::init() {
	if (!ReadDatabasePlugin::init())
		return false;

	_paletteDevice = _host->isPaletteDevice();

	return true;
}

int ReadDbHrPlugin::findFunction(const Common::String &name) const {
	if (name.equalsIgnoreCase("ReadDBHR_Init"))
		return kFunctionReadDbHrInit;
	if (name.equalsIgnoreCase("ReadDBHR_Term"))
		return kFunctionReadDbHrTerm;
	if (name.equalsIgnoreCase("ReadDBHR_CreateList"))
		return kFunctionReadDbHrCreateList;
	if (name.equalsIgnoreCase("ReadDBHR_DeleteList"))
		return kFunctionReadDbHrDeleteList;
	if (name.equalsIgnoreCase("ReadDBHR_EmptyList"))
		return kFunctionReadDbHrEmptyList;
	if (name.equalsIgnoreCase("ReadDBHR_RandomizeList"))
		return kFunctionReadDbHrRandomizeList;
	if (name.equalsIgnoreCase("ReadDB_Query"))
		return kFunctionReadDbHrQuery;
	if (name.equalsIgnoreCase("ReadDBHR_GetListTitle"))
		return kFunctionReadDbHrGetListTitle;
	if (name.equalsIgnoreCase("ReadDBHR_GetNumSentences"))
		return kFunctionReadDbHrGetNumSentences;
	if (name.equalsIgnoreCase("ReadDBHR_GetNumQuestions"))
		return kFunctionReadDbHrGetNumQuestions;
	if (name.equalsIgnoreCase("ReadDBHR_GetListSentence"))
		return kFunctionReadDbHrGetListSentence;
	if (name.equalsIgnoreCase("ReadDBHR_GetListQuestions"))
		return kFunctionReadDbHrGetListQuestions;
	if (name.equalsIgnoreCase("ReadDBHR_GetParaWave"))
		return kFunctionReadDbHrGetParaWave;
	if (name.equalsIgnoreCase("ReadDBHR_GetQuesWave"))
		return kFunctionReadDbHrGetQuesWave;
	if (name.equalsIgnoreCase("ReadDBHR_ReadParagraph"))
		return kFunctionReadDbHrReadParagraph;
	if (name.equalsIgnoreCase("ReadDBHR_GetNumLines"))
		return kFunctionReadDbHrGetNumLines;
	if (name.equalsIgnoreCase("ReadDBHR_GetDisplayLines"))
		return kFunctionReadDbHrGetDisplayLines;
	if (name.equalsIgnoreCase("ReadDBHR_DisplayNext"))
		return kFunctionReadDbHrDisplayNext;
	if (name.equalsIgnoreCase("ReadDBHR_Clear"))
		return kFunctionReadDbHrClear;
	if (name.equalsIgnoreCase("ReadDBHR_CreateScroll"))
		return kFunctionReadDbHrCreateScroll;
	if (name.equalsIgnoreCase("ReadDBHR_DestroyScroll"))
		return kFunctionReadDbHrDestroyScroll;
	if (name.equalsIgnoreCase("ReadDBHR_GetScrollState"))
		return kFunctionReadDbHrGetScrollState;
	if (name.equalsIgnoreCase("ReadDBHR_Scroll"))
		return kFunctionReadDbHrScroll;

	return -1;
}

uint16 ReadDbHrPlugin::callFunction(int function, const uint16 *arguments, uint16 count) {
	if (function < 0 || function >= kFunctionCount) {
		warning("ReadDbHrPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint16 expected = 0;
	switch (function) {
	case kFunctionReadDbHrCreateList:
	case kFunctionReadDbHrDeleteList:
	case kFunctionReadDbHrEmptyList:
	case kFunctionReadDbHrRandomizeList:
	case kFunctionReadDbHrQuery:
	case kFunctionReadDbHrDisplayNext:
	case kFunctionReadDbHrClear:
	case kFunctionReadDbHrDestroyScroll:
		expected = 1;
		break;
	case kFunctionReadDbHrGetNumSentences:
	case kFunctionReadDbHrGetNumQuestions:
	case kFunctionReadDbHrGetParaWave:
	case kFunctionReadDbHrReadParagraph:
	case kFunctionReadDbHrScroll:
		expected = 2;
		break;
	case kFunctionReadDbHrGetQuesWave:
		expected = 3;
		break;
	case kFunctionReadDbHrGetListTitle:
	case kFunctionReadDbHrGetListSentence:
		expected = 4;
		break;
	case kFunctionReadDbHrGetListQuestions:
		expected = 7;
		break;
	case kFunctionReadDbHrCreateScroll:
		expected = kScrollTextArgumentCount;
		break;
	}

	if (count < expected)
		warning("ReadDbHrPlugin::callFunction(): function %d expects %d arguments, got %d", function, expected, count);

	uint16 values[kScrollTextArgumentCount];
	for (int i = 0; i < kScrollTextArgumentCount; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionReadDbHrInit:
		return databaseInit();
	case kFunctionReadDbHrTerm:
		return databaseTerm();
	case kFunctionReadDbHrCreateList:
		if (_records.empty())
			return 0;
		return createList(values);
	case kFunctionReadDbHrDeleteList:
		return deleteList(values[0]);
	case kFunctionReadDbHrEmptyList:
		return emptyList(values[0]);
	case kFunctionReadDbHrRandomizeList:
		return randomizeList(values[0]);
	case kFunctionReadDbHrQuery:
		return query(values[0]);
	case kFunctionReadDbHrGetListTitle:
		return getListTitle(values[0], values[1], values[2], values[3]);
	case kFunctionReadDbHrGetNumSentences:
		return getNumSentences(values[0], values[1]);
	case kFunctionReadDbHrGetNumQuestions:
		return getNumQuestions(values[0], values[1]);
	case kFunctionReadDbHrGetListSentence:
		return getListSentence(values[0], values[1], values[2], values[3]);
	case kFunctionReadDbHrGetListQuestions:
		return getListQuestions(values);
	case kFunctionReadDbHrGetParaWave:
		return getParaWave(values[0], values[1]);
	case kFunctionReadDbHrGetQuesWave:
		return getQuesWave(values[0], values[1], values[2]);
	case kFunctionReadDbHrReadParagraph:
		return readParagraph(values[0], values[1]);
	case kFunctionReadDbHrGetNumLines:
		return getNumLines();
	case kFunctionReadDbHrGetDisplayLines:
		return getDisplayLines();
	case kFunctionReadDbHrDisplayNext:
		return displayNext(values[0]);
	case kFunctionReadDbHrClear:
		return clear();
	case kFunctionReadDbHrCreateScroll:
		return scrollTextCreate(values);
	case kFunctionReadDbHrDestroyScroll:
		return scrollTextDestroy();
	case kFunctionReadDbHrGetScrollState:
		return scrollTextGetScrollState();
	case kFunctionReadDbHrScroll:
		return scrollTextScroll(values[1]);
	}

	return 0;
}

void ReadDbHrPlugin::freeCurrentState() {
	releaseDisplayObjects();

	_paragraph.clear();
	_currentList = 0;
	_currentIndex = 0;
	_shown = 0;
	_word = 0;
	_baseRed = 0;
	_baseGreen = 0;
	_baseBlue = 0;
	_highlightRed = 0;
	_highlightGreen = 0;
	_highlightBlue = 0;

	ReadDatabasePlugin::freeCurrentState();
}

uint16 ReadDbHrPlugin::databaseInit() {
	if (!initDisplayObjects(_initialized)) {
		showLoadError(_resources, _layout.databaseName);
		return 0;
	}

	return ReadDatabasePlugin::databaseInit();
}

uint16 ReadDbHrPlugin::databaseTerm() {
	freeDisplayObjects(_initialized);

	return unloadDatabase();
}

uint16 ReadDbHrPlugin::unloadDatabase() {
	if (_initialized)
		_paragraph.clear();

	return ReadDatabasePlugin::unloadDatabase();
}

bool ReadDbHrPlugin::matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const {
	return (record[kReadDbHrMask] & (byte)list.criteria[0]) != 0;
}

uint16 ReadDbHrPlugin::getListTitle(uint16 list, uint16 mode, uint16 index, uint16 stringId) {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	ReadDbList &source = _lists[list - 1];
	uint16 count = (uint16)source.entries.size();

	if (count == 0)
		return kReadDbInvalidEntry;

	if (mode == kReadDbPickRandom) {
		index = (uint16)(g_system->getMillis() % count);
	} else if (mode == kReadDbPickNext) {
		index = (uint16)(source.cursor % count);
		source.cursor = (uint16)((uint16)(source.cursor + 1) % count);
	}

	if (count <= index)
		return kReadDbInvalidEntry;

	const byte *record = getRecord(source.entries[index]);

	_host->setString(stringId, getTextPointer(READ_LE_UINT32(record + kReadDbHrTitle)));

	return index;
}

uint16 ReadDbHrPlugin::getNumSentences(uint16 list, uint16 index) const {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	return getRecord(source.entries[index])[kReadDbHrSentenceCount];
}

uint16 ReadDbHrPlugin::getNumQuestions(uint16 list, uint16 index) const {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	return getRecord(source.entries[index])[kReadDbHrQuestionCount];
}

uint16 ReadDbHrPlugin::getListSentence(uint16 list, uint16 index, uint16 sentence, uint16 stringId) {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	const byte *record = getRecord(source.entries[index]);

	if (record[kReadDbHrSentenceCount] <= sentence)
		return kReadDbInvalidEntry;

	if (sentence >= kReadDbHrMaxSentences) {
		warning("ReadDbHrPlugin::getListSentence(): the sentence %d is past the record", sentence);
		return kReadDbInvalidEntry;
	}

	_host->setString(stringId, getTextPointer(READ_LE_UINT32(record + kReadDbHrSentences + 4 * sentence)));

	return 0;
}

uint16 ReadDbHrPlugin::getListQuestions(const uint16 *arguments) {
	uint16 list = arguments[0];
	uint16 index = arguments[1];
	uint16 question = arguments[2];

	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	const byte *record = getRecord(source.entries[index]);

	if (record[kReadDbHrQuestionCount] <= question)
		return kReadDbInvalidEntry;

	if (question >= kReadDbHrMaxQuestions) {
		warning("ReadDbHrPlugin::getListQuestions(): the question %d is past the record", question);
		return kReadDbInvalidEntry;
	}

	const byte *entry = record + kReadDbHrQuestions + question * kReadDbHrQuestionSize;

	_host->setString(arguments[3], getTextPointer(READ_LE_UINT32(entry + kReadDbHrQuestionText)));

	for (uint16 i = 0; i < kReadDbHrQuestionAnswerCount; i++)
		_host->setString(arguments[4 + i], getTextPointer(READ_LE_UINT32(entry + kReadDbHrQuestionAnswers + 4 * i)));

	return entry[kReadDbHrQuestionCode];
}

uint16 ReadDbHrPlugin::getParaWave(uint16 list, uint16 index) const {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	return READ_LE_UINT16(getRecord(source.entries[index]) + kReadDbHrParagraphWave);
}

uint16 ReadDbHrPlugin::getQuesWave(uint16 list, uint16 index, uint16 question) const {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	const byte *record = getRecord(source.entries[index]);

	if (record[kReadDbHrQuestionCount] <= question)
		return kReadDbInvalidEntry;

	if (question >= kReadDbHrMaxQuestions) {
		warning("ReadDbHrPlugin::getQuesWave(): the question %d is past the record", question);
		return kReadDbInvalidEntry;
	}

	return READ_LE_UINT16(record + kReadDbHrQuestions + question * kReadDbHrQuestionSize + kReadDbHrQuestionWave);
}

uint16 ReadDbHrPlugin::readParagraph(uint16 list, uint16 index) {
	if (!isValidList(list) || !_scrollText)
		return kReadDbInvalidEntry;

	_currentList = list;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	_currentIndex = index;

	const byte *record = getRecord(source.entries[index]);

	_paragraph.clear();
	_paragraph.resize(READ_LE_UINT32(record + kReadDbHrDataSize));

	_shown = 0;
	_word = 0;

	return 0;
}

uint16 ReadDbHrPlugin::getNumLines() const {
	if (!_scrollText) {
		warning("ReadDbHrPlugin::getNumLines(): there is no scroll text");
		return 0;
	}

	return (uint16)(_scrollText->total - 1);
}

uint16 ReadDbHrPlugin::getDisplayLines() const {
	if (!_scrollText) {
		warning("ReadDbHrPlugin::getDisplayLines(): there is no scroll text");
		return 0;
	}

	return (uint16)(_scrollText->visible - 1);
}

uint16 ReadDbHrPlugin::displayNext(uint16 mode) {
	if (!isValidList(_currentList))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[_currentList - 1];

	_baseRed = 0;
	_baseGreen = 0;
	_baseBlue = 0;
	_highlightRed = 0;
	_highlightGreen = 0;
	_highlightBlue = 0xFF;

	if (source.entries.size() <= _currentIndex || _paragraph.empty() || !_scrollText) {
		warning("ReadDbHrPlugin::displayNext(): there is no paragraph or no scroll text");
		return kReadDbInvalidEntry;
	}

	const byte *record = getRecord(source.entries[_currentIndex]);
	uint16 sentences = record[kReadDbHrSentenceCount];

	uint32 room = 0;
	const char *text = getTextPointer(READ_LE_UINT32(record + kReadDbHrSentences), &room);
	uint32 position = 0;
	uint32 destination = 0;
	bool done = false;

	if (sentences <= _shown) {
		_word = 0;
		_shown = 0;

		do {
			if (position >= room || destination + 2 > _paragraph.size()) {
				warning("ReadDbHrPlugin::displayNext(): the paragraph does not fit");
				if (destination < _paragraph.size())
					_paragraph[destination] = 0;
				break;
			}

			if (text[position] == 0) {
				_shown++;

				if (sentences <= _shown) {
					_paragraph[destination] = 0;
					done = true;
				} else {
					_paragraph[destination++] = ' ';
					position++;
				}
			} else {
				_paragraph[destination++] = (byte)text[position++];
			}
		} while (!done);

		scrollTextScroll(kScrollTextEnd);

		return kReadDbInvalidEntry;
	}

	uint16 revealed = 0;
	uint16 words = 0;
	uint16 sentence = 0;

	if (_word == 0 && _shown == 0)
		_paragraph[destination++] = kReadDbHrHighlightMarker;

	_word++;

	do {
		if (position >= room || destination + 2 > _paragraph.size()) {
			warning("ReadDbHrPlugin::displayNext(): the paragraph does not fit");
			if (destination < _paragraph.size())
				_paragraph[destination] = 0;
			break;
		}

		if (text[position] == 0) {
			words = 0;
			sentence++;

			if (sentence > _shown) {
				_shown++;
				revealed++;

				if (mode == kReadDbHrDisplayAll && sentences > _shown) {
					_paragraph[destination++] = ' ';
					position++;
				} else {
					_paragraph[destination] = 0;
					_word = 0;
					done = true;
				}
			} else {
				if (_word == 1 && sentence == _shown)
					_paragraph[destination++] = kReadDbHrHighlightMarker;

				_paragraph[destination++] = ' ';
				revealed++;
				position++;
			}
		} else if (text[position] == ' ') {
			revealed++;
			words++;

			if (words == _word && sentence == _shown && mode == kReadDbHrDisplayWord) {
				_paragraph[destination++] = (byte)text[position];
				_paragraph[destination] = 0;
				done = true;
			} else if ((uint16)(_word - words - 1) == 0 && sentence == _shown) {
				_paragraph[destination++] = (byte)text[position++];
				_paragraph[destination++] = kReadDbHrHighlightMarker;
			} else {
				_paragraph[destination++] = (byte)text[position++];
			}
		} else {
			_paragraph[destination++] = (byte)text[position++];
		}
	} while (!done);

	_scrollText->total = 0;
	updateScrollText(_scrollText);
	scrollTextScroll(kScrollTextEnd);

	return revealed;
}

uint16 ReadDbHrPlugin::clear() {
	_baseRed = 0;
	_baseGreen = 0;
	_baseBlue = 0;

	for (uint16 i = 0; i < kReadDbHrClearSteps; i++) {
		_baseRed += kReadDbHrClearRedStep;
		_baseGreen += kReadDbHrClearGreenStep;
		_baseBlue += kReadDbHrClearBlueStep;

		scrollTextScroll(kScrollTextEnd);
	}

	return 0;
}

void ReadDbHrPlugin::formatText(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) {
	if (!isValidList(_currentList))
		return;

	if (_lists[_currentList - 1].entries.size() <= _currentIndex)
		return;

	if (_paragraph.empty()) {
		warning("ReadDbHrPlugin::formatText(): there is no paragraph");
		return;
	}

	const byte *buffer = _paragraph.data();
	uint16 text = 0;
	ScrollTextRect textRect = rect;

	ScrollTextFont previousFont = context.font;
	selectFont(context, 0);
	setArticleTextColor(context, _baseRed, _baseGreen, _baseBlue);
	initTextLayout(context, rect);

	textRect.bottom = kScrollTextUnboundedBottom;

	if (buffer[text] <= kReadDbHrFontMarkerLimit) {
		if (buffer[text] == kReadDbHrHighlightMarker)
			setArticleTextColor(context, _highlightRed, _highlightGreen, _highlightBlue, true);
		else if (buffer[text] > kReadDbHrFontCount)
			warning("ReadDbHrPlugin::formatText(): the font %d does not exist", buffer[text]);
		else if (buffer[text] != 0)
			selectFont(context, buffer[text] - 1);

		text++;
	}

	if (text >= _paragraph.size()) {
		warning("ReadDbHrPlugin::formatText(): there is no text after the font");
		context.font = previousFont;
		return;
	}

	int16 drawnHeight = 0;
	const char *start = (const char *)buffer + text;
	const char *highlight = strchr(start, kReadDbHrHighlightMarker);

	if (highlight) {
		uint16 length = (uint16)(highlight - start);
		drawWrappedText(context, buffer, text, length, textRect, flags | kScrollTextDrawFormat, 0, limits);

		setArticleTextColor(context, _highlightRed, _highlightGreen, _highlightBlue, true);

		text = (uint16)(text + length + 1);
		drawnHeight = drawWrappedText(context, buffer, text, kScrollTextWholeString, textRect, flags | kScrollTextDrawFormat, 0, limits);
	} else {
		drawnHeight = drawWrappedText(context, buffer, text, kScrollTextWholeString, textRect, flags | kScrollTextDrawFormat, 0, limits);
	}

	rect.bottom = drawnHeight;
	context.font = previousFont;
}

void ReadDbHrPlugin::fillColorTable(byte *table) const {
	table[kScrollTextHighlight] = getNearestPaletteIndex(0xFF, 0, 0);
	table[kScrollTextWhite] = getNearestPaletteIndex(_baseRed, _baseGreen, _baseBlue);
}

} // End of namespace Topgun
