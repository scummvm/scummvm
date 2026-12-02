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

#include "common/archive.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/str.h"
#include "common/textconsole.h"
#include "common/ustr.h"

#include "graphics/font.h"
#include "graphics/fontman.h"
#include "graphics/managed_surface.h"
#ifdef USE_FREETYPE2
#include "graphics/fonts/ttf.h"
#endif

#include "topgun/display.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

TextObject_v1_2::TextObject_v1_2() : handle(0), id(0), font(nullptr), fontOwned(false), fontHandle(0), color(0), leadByteBuffered(false), leadByte(0), revealLastChar(false) {
	for (uint16 i = 0; i < TG_TEXT_V2_0_6_EDIT_RECORD_SIZE; i++)
		edit[i] = 0;

	for (uint16 i = 0; i < TG_TEXT_V2_0_6_HEADER_SIZE; i++)
		data[i] = 0;

	for (uint16 i = 0; i < TG_TEXT_V2_0_7_TEXT_SIZE; i++) {
		text[i] = 0;
		undo[i] = 0;
	}

	for (uint16 i = 0; i < TG_TEXT_V2_0_7_NUM_SPRITES; i++)
		sprites[i] = 0;
}

TextObject_v1_2::~TextObject_v1_2() {
	if (fontOwned)
		delete font;
}

bool TopgunEngine_v1_2::ensureTextObjectResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureTextObjectResourceLoaded"))
		return false;

	if (_records[index].object != 0)
		return true;

	byte *data = loadResourceWithProcessingPause(id, nullptr);
	if (!data)
		return false;

	uint16 handle = createTextObject(id, data);
	_records[index].object = handle;

	return handle != 0;
}

bool TopgunEngine_v1_2::destroyTextObjectResource(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroyTextObjectResource"))
		return true;

	ResourceRecord &record = _records[index];

	if (record.data && record.refCount == 0) {
		utilsLibrary()->tgFree(record.data);
		record.data = nullptr;

		record.object = destroyTextObject(record.object);
	}

	return true;
}

TextObject_v1_2 *TopgunEngine_v1_2::textObjectFromHandle(uint16 handle) {
	if (handle == 0 || handle > _textObjects.size())
		return nullptr;

	return _textObjects[handle - 1];
}

uint16 TopgunEngine_v1_2::createTextObject(int32 id, const byte *data) {
	TextObject_v1_2 *object = new TextObject_v1_2();

	uint16 handle = 0;
	for (uint32 i = 0; i < _textObjects.size(); i++) {
		if (!_textObjects[i]) {
			_textObjects[i] = object;
			handle = (uint16)(i + 1);
			break;
		}
	}

	if (handle == 0) {
		_textObjects.push_back(object);
		handle = (uint16)_textObjects.size();
	}

	object->handle = handle;
	object->id = wrapValue(id);
	uint16 headerSize = TG_TEXT_V1_2_DATA_SIZE;
	if (is32Bit())
		headerSize = TG_TEXT_V2_0_6_HEADER_SIZE;
	else if (_version >= kVersionV2_0_2)
		headerSize = TG_TEXT_V2_0_2_HEADER_SIZE;
	else if (_version >= kVersionV1_2_5)
		headerSize = TG_TEXT_V1_2_4_HEADER_SIZE;
	else if (_version >= kVersionV1_2_3_2)
		headerSize = TG_TEXT_V1_2_4_SHORT_HEADER_SIZE;
	else if (_version >= kVersionV1_2_1)
		headerSize = TG_TEXT_V1_2_1_HEADER_SIZE;

	memcpy(object->data, data, headerSize);

	if (is32Bit())
		object->color = (int32)READ_LE_UINT32(object->data + TG_TEXT_V2_0_6_HEADER_COLOR);
	else if (_version >= kVersionV1_2_3_2)
		object->color = READ_LE_UINT16(object->data + TG_TEXT_V1_2_4_HEADER_COLOR);
	else if (_version >= kVersionV1_2_1)
		object->color = READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_COLOR);

	uint16 textOffset = (_version >= kVersionV1_2_3_2) ? TG_TEXT_V1_2_4_HEADER_TEXT : TG_TEXT_V1_2_DATA_TEXT;
	if (is32Bit())
		textOffset = TG_TEXT_V2_0_6_HEADER_TEXT;

	const char *initialText = getStringFromId(readResourceField(data + textOffset));
	if (initialText) {
		if (is32Bit() && strlen(initialText) >= textBufferSize())
			warning("TopgunEngine_v1_2::createTextObject(): the text does not fit in the object");

		Common::strlcpy(object->text, initialText, textBufferSize());
	}

	if (_version >= kVersionV1_2_1)
		refreshTextObjectFont(object);
	else
		createTextObjectFont(object);

	if (!refreshTextObjectBitmap(handle))
		return destroyTextObject(handle);

	return handle;
}

uint16 TopgunEngine_v1_2::destroyTextObject(uint16 handle) {
	TextObject_v1_2 *object = textObjectFromHandle(handle);
	if (!object)
		return 0;

	if (_version >= kVersionV1_2_1 && object->fontHandle != 0) {
		deleteTextObjectFont(object->fontHandle);
		object->fontHandle = 0;
	}

	int32 index = operandValue(object->id);
	if (isRecordIndexValid(index, "destroyTextObject")) {
		if (_records[index].data) {
			// The record must not keep the freed block
			_records[index].data = utilsLibrary()->tgFree(_records[index].data);
		}
	}

	if (_textEditObjectId == object->id)
		_textEditObjectId = 0;

	_textObjects[handle - 1] = nullptr;
	delete object;

	return 0;
}

void TopgunEngine_v1_2::destroyAllTextObjects() {
	for (uint32 i = 0; i < _textObjects.size(); i++)
		delete _textObjects[i];

	_textObjects.clear();

	for (uint32 i = 0; i < _textFonts.size(); i++) {
		if (_textFonts[i].owned)
			delete _textFonts[i].font;
	}

	_textFonts.clear();
}

bool TopgunEngine_v1_2::registerTextObjectSpriteUse(uint16 object, uint16 sprite) {
	TextObject_v1_2 *textObject = textObjectFromHandle(object);
	if (!textObject) {
		warning("TopgunEngine_v1_2::registerTextObjectSpriteUse(): the text object %d does not exist", object);
		return false;
	}

	unregisterTextObjectSpriteUse(object, sprite);

	for (uint16 i = 0; i < textSpriteCount(); i++) {
		if (textObject->sprites[i] == 0) {
			textObject->sprites[i] = sprite;
			return true;
		}
	}

	return false;
}

void TopgunEngine_v1_2::unregisterTextObjectSpriteUse(uint16 object, uint16 sprite) {
	TextObject_v1_2 *textObject = textObjectFromHandle(object);
	if (!textObject) {
		if (object != 0)
			warning("TopgunEngine_v1_2::unregisterTextObjectSpriteUse(): the text object %d does not exist", object);

		return;
	}

	for (uint16 i = 0; i < textSpriteCount(); i++) {
		if (textObject->sprites[i] == sprite)
			textObject->sprites[i] = 0;
	}
}

void TopgunEngine_v1_2::loadGameFonts() {
	_gameFontsLoaded = true;

	Common::ArchiveMemberList members;
	SearchMan.listMatchingMembers(members, "*.ttf");

	for (Common::ArchiveMemberList::const_iterator it = members.begin(); it != members.end(); ++it) {
		Common::SeekableReadStream *stream = (*it)->createReadStream();
		if (!stream)
			continue;

		Common::String fullName;
		uint16 numTables = 0;

		if (stream->size() >= 12) {
			stream->skip(4);
			numTables = stream->readUint16BE();
			stream->skip(6);
		}

		uint32 nameOffset = 0;
		uint32 cmapOffset = 0;
		for (uint16 i = 0; i < numTables; i++) {
			uint32 tag = stream->readUint32BE();
			stream->skip(4);
			uint32 offset = stream->readUint32BE();
			stream->skip(4);

			if (tag == MKTAG('n', 'a', 'm', 'e'))
				nameOffset = offset;
			else if (tag == MKTAG('c', 'm', 'a', 'p'))
				cmapOffset = offset;
		}

		if (nameOffset != 0 && stream->seek(nameOffset + 2)) {
			uint16 count = stream->readUint16BE();
			uint16 stringOffset = stream->readUint16BE();

			for (uint16 i = 0; i < count && fullName.empty(); i++) {
				uint16 platform = stream->readUint16BE();
				stream->skip(4);
				uint16 nameId = stream->readUint16BE();
				uint16 length = stream->readUint16BE();
				uint16 offset = stream->readUint16BE();

				if (nameId != TG_TEXT_V1_2_FONT_FULL_NAME || (platform != 1 && platform != 3))
					continue;

				int32 next = stream->pos();
				if (!stream->seek(nameOffset + stringOffset + offset))
					break;

				for (uint16 j = 0; j < length; j += (platform == 3) ? 2 : 1) {
					byte first = stream->readByte();
					byte character = (platform == 3) ? stream->readByte() : first;

					fullName += (char)character;
				}

				stream->seek(next);
			}
		}

		bool symbol = false;

		if (cmapOffset != 0 && stream->seek(cmapOffset + 2)) {
			uint16 count = stream->readUint16BE();

			for (uint16 i = 0; i < count && !symbol; i++) {
				uint16 platform = stream->readUint16BE();
				uint16 encoding = stream->readUint16BE();
				stream->skip(4);

				symbol = (platform == 3 && encoding == 0);
			}
		}

		if (!fullName.empty()) {
			_gameFonts.setVal(fullName, (*it)->getPathInArchive());
			_symbolGameFonts.setVal(fullName, symbol);
		}

		delete stream;
	}
}

Graphics::Font *TopgunEngine_v1_2::createGameFont(const Common::String &face, int size, bool cell) {
#ifdef USE_FREETYPE2
	if (!_gameFontsLoaded)
		loadGameFonts();

	if (!_gameFonts.contains(face))
		return nullptr;

	Common::File *file = new Common::File();
	if (!file->open(_gameFonts[face])) {
		delete file;
		return nullptr;
	}

	uint32 mapping[TG_TEXT_V1_2_SYMBOL_COUNT];
	const uint32 *characters = nullptr;

	if (_symbolGameFonts.getValOrDefault(face, false)) {
		for (uint32 i = 0; i < TG_TEXT_V1_2_SYMBOL_COUNT; i++)
			mapping[i] = TG_TEXT_V1_2_SYMBOL_BASE + i;

		characters = mapping;
	}

	return Graphics::loadTTFFont(file, DisposeAfterUse::YES, size, cell ? Graphics::kTTFSizeModeCell : Graphics::kTTFSizeModeCharacter, 0, 0, Graphics::kTTFRenderModeMonochrome, characters);
#else
	return nullptr;
#endif
}

Common::CodePage TopgunEngine_v1_2::getTextCodePage() const {
	if (_gameDescription->language == Common::JA_JPN)
		return Common::kWindows932;

	if (_version >= kVersionV2_0_1 && _gameDescription->language == Common::PL_POL)
		return Common::kWindows1250;

	if (_version >= kVersionV2_0_1 && _gameDescription->language == Common::RU_RUS)
		return Common::kWindows1251;

	return Common::kWindows1252;
}

void TopgunEngine_v1_2::createTextObjectFont(TextObject_v1_2 *object) {
	const char *face = getStringFromId(READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_FACE));

	if (object->fontOwned)
		delete object->font;

	object->font = nullptr;
	object->fontOwned = false;

	Common::String name;
	if (face)
		name = face;

	bool bold = name.hasSuffixIgnoreCase(" Bold");
	bool serif = name.hasPrefixIgnoreCase("Times");

	const char *file;
	if (serif)
		file = bold ? "LiberationSerif-Bold.ttf" : "LiberationSerif-Regular.ttf";
	else
		file = bold ? "LiberationSans-Bold.ttf" : "LiberationSans-Regular.ttf";

#ifdef USE_FREETYPE2
	// A positive height is the height of the cell, a negative one the height of the characters
	int16 height = (int16)operandValue(READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_HEIGHT));
	int size = (height != 0) ? ABS((int)height) : TG_TEXT_V1_2_DEFAULT_HEIGHT;
	Graphics::TTFSizeMode sizeMode = (height < 0) ? Graphics::kTTFSizeModeCharacter : Graphics::kTTFSizeModeCell;

	object->font = createGameFont(name, size, height >= 0);
	if (!object->font)
		object->font = Graphics::loadTTFFontFromArchive(file, size, sizeMode, 0, 0, Graphics::kTTFRenderModeMonochrome);

	if (object->font)
		object->fontOwned = true;
#endif

	if (!object->font) {
		warning("TopgunEngine_v1_2::createTextObjectFont(): the font %s is not available", file);
		object->font = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);
	}
}

uint16 TopgunEngine_v1_2::createTextObjectFont(int32 height, const char *face) {
	for (uint32 i = 0; i < _textFonts.size(); i++) {
		if (_textFonts[i].height == height && scumm_stricmp(_textFonts[i].face, face) == 0) {
			_textFonts[i].refCount++;
			return _textFonts[i].handle;
		}
	}

	if (_textFonts.size() >= TG_TEXT_V1_2_4_MAX_FONTS)
		return 0;

	TextFont_v1_2 entry;

	Common::String name(face);

	bool bold = name.hasSuffixIgnoreCase(" Bold");
	bool italic = _version >= kVersionV2_0 && name.hasSuffixIgnoreCase(" Italic");
	if (_version >= kVersionV2_0_3 && name.hasSuffixIgnoreCase(" Kursiv"))
		italic = true;

	bool serif = name.hasPrefixIgnoreCase("Times") || (_version >= kVersionV2_0_1 && name.hasPrefixIgnoreCase("Book Antiqua"));

	// The Japanese games ask for the fonts of Japanese Windows, such as MS Mincho and MS Gothic
	bool japanese = _gameDescription->language == Common::JA_JPN && !serif && !name.hasPrefixIgnoreCase("Arial");

	const char *file;
	if (japanese)
		file = bold ? "NotoSansJP-Bold.otf" : "NotoSansJP-Regular.otf";
	else if (italic)
		file = serif ? "LiberationSerif-Italic.ttf" : "LiberationSans-Italic.ttf";
	else if (serif)
		file = bold ? "LiberationSerif-Bold.ttf" : "LiberationSerif-Regular.ttf";
	else
		file = bold ? "LiberationSans-Bold.ttf" : "LiberationSans-Regular.ttf";

#ifdef USE_FREETYPE2
	// A positive height is the height of the cell, a negative one the height of the characters
	int size = (height != 0) ? ABS((int)height) : TG_TEXT_V1_2_DEFAULT_HEIGHT;
	Graphics::TTFSizeMode sizeMode = (height < 0 || japanese) ? Graphics::kTTFSizeModeCharacter : Graphics::kTTFSizeModeCell;

	entry.font = createGameFont(name, size, height >= 0);
	entry.symbol = entry.font && _symbolGameFonts.getValOrDefault(name, false);

	if (!entry.font) {
		entry.font = Graphics::loadTTFFontFromArchive(file, size, sizeMode, 0, 0, Graphics::kTTFRenderModeMonochrome);

		if (entry.font && japanese) {
			// The cell of those fonts is as tall as the characters, with 220 of its 256 units above the baseline
			entry.lineHeight = size;
			entry.lineOffset = size * 220 / 256 - entry.font->getFontAscent();
		}
	}

	if (entry.font)
		entry.owned = true;
#endif

	if (!entry.font) {
		warning("TopgunEngine_v1_2::createTextObjectFont(): the font %s is not available", file);
		entry.font = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);
	}

	entry.handle = _nextTextFontHandle;
	_nextTextFontHandle++;
	if (_nextTextFontHandle == 0)
		_nextTextFontHandle = 1;

	entry.refCount = 1;
	entry.height = height;
	Common::strlcpy(entry.face, face, TG_TEXT_V1_2_4_FACE_SIZE);

	_textFonts.push_back(entry);
	return entry.handle;
}

const Graphics::Font *TopgunEngine_v1_2::getTextFont(uint16 font) const {
	for (uint32 i = 0; i < _textFonts.size(); i++) {
		if (_textFonts[i].handle == font)
			return _textFonts[i].font;
	}

	return nullptr;
}

void TopgunEngine_v1_2::deleteTextObjectFont(uint16 font) {
	for (uint32 i = 0; i < _textFonts.size(); i++) {
		if (_textFonts[i].handle != font)
			continue;

		_textFonts[i].refCount--;
		if (_textFonts[i].refCount != 0)
			return;

		if (_textFonts[i].owned)
			delete _textFonts[i].font;

		_textFonts.remove_at(i);
		return;
	}
}

void TopgunEngine_v1_2::refreshTextObjectFont(TextObject_v1_2 *object) {
	uint16 faceOffset = (_version >= kVersionV1_2_3_2) ? TG_TEXT_V1_2_4_HEADER_FACE : TG_TEXT_V1_2_DATA_FACE;
	uint16 heightOffset = (_version >= kVersionV1_2_3_2) ? TG_TEXT_V1_2_4_HEADER_HEIGHT : TG_TEXT_V1_2_DATA_HEIGHT;
	uint16 variableOffset = TG_TEXT_V2_0_HEADER_HEIGHT_VARIABLE;

	if (is32Bit()) {
		faceOffset = TG_TEXT_V2_0_6_HEADER_FACE;
		heightOffset = TG_TEXT_V2_0_6_HEADER_HEIGHT;
		variableOffset = TG_TEXT_V2_0_6_HEADER_HEIGHT_VARIABLE;
	}

	const char *face = getStringFromId(readResourceField(object->data + faceOffset));
	if (!face)
		return;

	if (object->fontHandle != 0) {
		deleteTextObjectFont(object->fontHandle);
		object->fontHandle = 0;
	}

	int32 height = operandValue(readResourceField(object->data + heightOffset));

	if (_version >= kVersionV2_0)
		height = static_cast<TopgunEngine_v2_0 *>(this)->resolveScriptOperand(height, object->data[variableOffset]);

	object->fontHandle = createTextObjectFont(signedValue(height), face);
}

Graphics::ManagedSurface *TopgunEngine_v1_2::renderTextToBitmap(uint16 color, const char *text, const Graphics::Font *font) {
	Common::U32String string(text, Common::kWindows1252);

	int width = font->getStringWidth(string);
	int height = font->getFontHeight();

	// A surface without pixels cannot be created
	if (width <= 0 || height <= 0)
		return nullptr;

	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface(width, height, Graphics::PixelFormat::createFormatCLUT8());

	surface->clear(0);

	uint32 textColor = display()->hasPalette() ? (color & 0xFF) : TG_TEXT_V1_2_SOLID_COLOR;

	if (_version >= kVersionV1_2_12 && display()->hasPalette()) {
		// Black turns into the transparent index, matched on the color of the entry without fades
		byte entry[TG_DISPLAY_PALETTE_ENTRY_SIZE];
		spriteLib()->spriteGetPalette(entry, (byte)color, 1);
		textColor = display()->getDeviceColorIndex((byte)color, entry);
	}

	font->drawString(surface, string, 0, 0, width, textColor, Graphics::kTextAlignLeft, 0, false, true);

	return surface;
}

Graphics::ManagedSurface *TopgunEngine_v1_2::renderTextToBitmap(const TextObject_v1_2 *object) {
	const Graphics::Font *font = nullptr;
	int lineHeight = 0;
	int lineOffset = 0;
	Common::CodePage codePage = getTextCodePage();

	for (uint32 i = 0; i < _textFonts.size(); i++) {
		if (_textFonts[i].handle == object->fontHandle) {
			font = _textFonts[i].font;
			lineHeight = _textFonts[i].lineHeight;
			lineOffset = _textFonts[i].lineOffset;

			if (_textFonts[i].symbol)
				codePage = Common::kISO8859_1;
		}
	}

	if (!font)
		font = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);

	uint32 flags;
	int32 boxWidth;
	int32 boxHeight;

	if (is32Bit()) {
		flags = READ_LE_UINT32(object->data + TG_TEXT_V2_0_6_HEADER_FLAGS) | TG_TEXT_V1_2_4_FLAG_NO_PREFIX;
		boxWidth = (int32)READ_LE_UINT32(object->data + TG_TEXT_V2_0_6_HEADER_BOX_WIDTH);
		boxHeight = (int32)READ_LE_UINT32(object->data + TG_TEXT_V2_0_6_HEADER_BOX_HEIGHT);
	} else if (_version >= kVersionV1_2_3_2) {
		flags = READ_LE_UINT16(object->data + TG_TEXT_V1_2_4_HEADER_FLAGS);
		if (_version < kVersionV1_2_5) {
			flags &= 0xFF;

			if (_version >= kVersionV1_2_4)
				flags |= TG_TEXT_V1_2_4_FLAG_NO_PREFIX;
		}

		if (_version >= kVersionV2_0_3)
			flags |= TG_TEXT_V1_2_4_FLAG_NO_PREFIX;

		boxWidth = (int16)READ_LE_UINT16(object->data + TG_TEXT_V1_2_4_HEADER_BOX_WIDTH);
		boxHeight = (int16)READ_LE_UINT16(object->data + TG_TEXT_V1_2_4_HEADER_BOX_HEIGHT);
	} else {
		flags = object->data[TG_TEXT_V1_2_1_HEADER_FLAGS];
		boxWidth = (int16)READ_LE_UINT16(object->data + TG_TEXT_V1_2_1_HEADER_BOX_WIDTH);
		boxHeight = (int16)READ_LE_UINT16(object->data + TG_TEXT_V1_2_1_HEADER_BOX_HEIGHT);
	}

	bool hasBox = (boxWidth != 0 && boxHeight != 0);
	bool wordBreak = hasBox;

	if (_version >= kVersionV2_0_2) {
		uint16 noWordBreakOffset = TG_TEXT_V2_0_2_HEADER_NO_WORD_BREAK;
		if (is32Bit())
			noWordBreakOffset = TG_TEXT_V2_0_6_HEADER_NO_WORD_BREAK;

		wordBreak = (object->data[noWordBreakOffset] == 0);
	}

	if (wordBreak)
		flags |= TG_TEXT_V1_2_4_FLAG_WORD_BREAK;

	const char *text = (object->text[0] != '\0') ? object->text : " ";

	Common::String masked;
	if (is32Bit() && object->text[0] != '\0' && object->data[TG_TEXT_V2_0_6_HEADER_MASK] != 0) {
		masked = object->text;

		uint32 hidden = masked.size();
		if (hidden != 0 && object->revealLastChar)
			hidden--;

		for (uint32 i = 0; i < hidden; i++)
			masked.setChar('*', i);

		text = masked.c_str();
	}

	Common::String visible;
	for (const char *c = text; *c != '\0'; c++) {
		// The underline of the prefix character is not drawn
		if (*c == '&' && (flags & TG_TEXT_V1_2_4_FLAG_NO_PREFIX) == 0) {
			c++;

			if (*c == '\0')
				break;
		}

		visible += *c;
	}

	Common::U32String string(visible.c_str(), codePage);
	Common::Array<Common::U32String> lines;

	if ((flags & TG_TEXT_V1_2_4_FLAG_SINGLE_LINE) != 0)
		lines.push_back(string);
	else
		font->wordWrapText(string, (flags & TG_TEXT_V1_2_4_FLAG_WORD_BREAK) != 0 ? boxWidth : TG_TEXT_V1_2_4_UNLIMITED_WIDTH, lines);

	if (lineHeight == 0)
		lineHeight = font->getFontHeight();

	int width = 0;

	for (uint32 i = 0; i < lines.size(); i++)
		width = MAX(width, font->getStringWidth(lines[i]));

	int height = (int)lines.size() * lineHeight;

	if (hasBox) {
		if (_version >= kVersionV1_2_12) {
			width = boxWidth;
			height = boxHeight;
		} else {
			width = MIN<int>(boxWidth, width);
			height = MIN<int>(boxHeight, height);
		}
	}

	int surfaceWidth = width + 1;
	int surfaceHeight = height + 1;

	if (is32Bit() && (surfaceWidth <= 0 || surfaceHeight <= 0 || surfaceWidth > TG_TEXT_V2_0_6_MAX_SURFACE_SIZE || surfaceHeight > TG_TEXT_V2_0_6_MAX_SURFACE_SIZE)) {
		warning("TopgunEngine_v1_2::renderTextToBitmap(): cannot create a %dx%d bitmap", surfaceWidth, surfaceHeight);
		return nullptr;
	}

	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface(surfaceWidth, surfaceHeight, Graphics::PixelFormat::createFormatCLUT8());

	surface->clear(0);

	uint32 textColor = display()->hasPalette() ? (object->color & 0xFF) : TG_TEXT_V1_2_SOLID_COLOR;

	if (_version >= kVersionV1_2_12 && _version < kVersionV2_0_2 && display()->hasPalette()) {
		byte entry[TG_DISPLAY_PALETTE_ENTRY_SIZE];
		spriteLib()->spriteGetPalette(entry, (byte)object->color, 1);
		textColor = display()->getDeviceColorIndex((byte)object->color, entry);
	}

	int top = 0;

	if ((flags & TG_TEXT_V1_2_4_FLAG_SINGLE_LINE) != 0) {
		if ((flags & TG_TEXT_V1_2_4_FLAG_BOTTOM) != 0)
			top = surfaceHeight - lineHeight;
		else if ((flags & TG_TEXT_V1_2_4_FLAG_VERTICAL_CENTER) != 0)
			top = (surfaceHeight - lineHeight) / 2;
	}

	for (uint32 i = 0; i < lines.size(); i++) {
		int lineWidth = font->getStringWidth(lines[i]);
		int x = 0;

		if ((flags & TG_TEXT_V1_2_4_FLAG_RIGHT) != 0)
			x = surfaceWidth - lineWidth;
		else if ((flags & TG_TEXT_V1_2_4_FLAG_CENTER) != 0)
			x = (surfaceWidth - lineWidth) / 2;

		if (lineWidth > 0)
			font->drawString(surface, lines[i], x, top + (int)i * lineHeight + lineOffset, lineWidth, textColor, Graphics::kTextAlignLeft, 0, false, true);
	}

	return surface;
}

byte *TopgunEngine_v1_2::createDIBFromBitmapHandle(const Graphics::ManagedSurface *bitmap, bool remap, byte color) {
	uint16 width = (uint16)bitmap->w;
	uint16 height = (uint16)bitmap->h;

	byte *dib = spriteLib()->spriteDibCreate(width, height, 0);
	if (!dib)
		return nullptr;

	byte *pixels = dib + READ_LE_UINT16(dib);
	uint16 pitchOffset = TG_SPR_V1_2_BITMAP_PITCH_OFFSET;
	if (is32Bit())
		pitchOffset = TG_HOST_V2_0_6_BITMAP_PITCH;

	uint32 pitch = readResourceField(dib + pitchOffset);

	for (uint16 y = 0; y < height; y++) {
		byte *row = pixels + (uint32)(height - 1 - y) * pitch;

		memcpy(row, bitmap->getBasePtr(0, y), width);

		for (uint32 x = width; x < pitch; x++)
			row[x] = 0;
	}

	if (remap)
		warning("remapDIBToCurrentPalette UNIMPLEMENTED");

	return dib;
}

byte *TopgunEngine_v1_2::buildTextObjectBitmap(TextObject_v1_2 *object) {
	Graphics::ManagedSurface *surface;
	uint16 color;

	if (_version >= kVersionV1_2_1) {
		color = object->color;
		surface = renderTextToBitmap(object);
	} else {
		const char *text = (object->text[0] != '\0') ? object->text : " ";

		color = READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_COLOR);
		surface = renderTextToBitmap(color, text, object->font);
	}

	byte *bitmap = nullptr;
	if (surface)
		bitmap = createDIBFromBitmapHandle(surface, false, 0);

	if (bitmap && !display()->hasPalette()) {
		byte table[256];
		for (uint16 i = 0; i < 256; i++)
			table[i] = 0;

		table[TG_TEXT_V1_2_SOLID_COLOR] = (byte)color;

		uint16 pitchOffset = TG_SPR_V1_2_BITMAP_PITCH_OFFSET;
		uint16 heightOffset = TG_SPR_BITMAP_HEIGHT_OFFSET;

		if (is32Bit()) {
			for (uint16 i = 1; i < 256; i++)
				table[i] = (byte)color;

			pitchOffset = TG_HOST_V2_0_6_BITMAP_PITCH;
			heightOffset = TG_HOST_V2_0_6_BITMAP_HEIGHT;
		}

		uint32 count = (uint32)readResourceField(bitmap + pitchOffset) * (uint32)readResourceField(bitmap + heightOffset);
		utilsLibrary()->mapBytes(bitmap + READ_LE_UINT16(bitmap), count, table);
	}

	delete surface;
	return bitmap;
}

void TopgunEngine_v1_2::positionTextObject(byte *bitmap, const TextObject_v1_2 *object) {
	uint32 hotX;
	uint32 hotY;
	uint16 widthOffset = TG_SPR_BITMAP_WIDTH_OFFSET;
	uint16 heightOffset = TG_SPR_BITMAP_HEIGHT_OFFSET;

	if (is32Bit()) {
		widthOffset = TG_HOST_V2_0_6_BITMAP_WIDTH;
		heightOffset = TG_HOST_V2_0_6_BITMAP_HEIGHT;
	}

	uint32 width = readResourceField(bitmap + widthOffset);

	if (_version >= kVersionV1_2_1) {
		uint32 height = readResourceField(bitmap + heightOffset);
		byte flags;

		if (is32Bit()) {
			flags = object->data[TG_TEXT_V2_0_6_HEADER_FLAGS];
			hotX = READ_LE_UINT32(object->data + TG_TEXT_V2_0_6_HEADER_HOT_X);
			hotY = READ_LE_UINT32(object->data + TG_TEXT_V2_0_6_HEADER_HOT_Y);
		} else if (_version >= kVersionV1_2_3_2) {
			flags = object->data[TG_TEXT_V1_2_4_HEADER_FLAGS];
			hotX = READ_LE_UINT16(object->data + TG_TEXT_V1_2_4_HEADER_HOT_X);
			hotY = READ_LE_UINT16(object->data + TG_TEXT_V1_2_4_HEADER_HOT_Y);
		} else {
			flags = object->data[TG_TEXT_V1_2_1_HEADER_FLAGS];
			hotX = READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_X);
			hotY = READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_Y);
		}

		if ((flags & TG_TEXT_V1_2_4_FLAG_RIGHT) != 0)
			hotX -= width >> 1;
		else if ((flags & TG_TEXT_V1_2_4_FLAG_CENTER) == 0)
			hotX += (uint32)wrapSize(width - 1) >> 1;

		if ((flags & TG_TEXT_V1_2_4_FLAG_BOTTOM) != 0)
			hotY -= height >> 1;
		else if ((flags & TG_TEXT_V1_2_4_FLAG_VERTICAL_CENTER) == 0)
			hotY += (uint32)wrapSize(height - 1) >> 1;
	} else {
		byte alignment = object->data[TG_TEXT_V1_2_DATA_ALIGNMENT];

		hotX = READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_X);
		hotY = READ_LE_UINT16(object->data + TG_TEXT_V1_2_DATA_Y);

		if (alignment == TG_TEXT_V1_2_ALIGN_CENTER)
			hotX += (uint32)wrapSize(width - 1) >> 1;
		else if (alignment == TG_TEXT_V1_2_ALIGN_RIGHT)
			hotX -= width >> 1;
	}

	uint16 hotXOffset = TG_SPR_BITMAP_HOT_X_OFFSET;
	uint16 hotYOffset = TG_SPR_BITMAP_HOT_Y_OFFSET;

	if (is32Bit()) {
		hotXOffset = TG_HOST_V2_0_6_BITMAP_HOT_X;
		hotYOffset = TG_HOST_V2_0_6_BITMAP_HOT_Y;
	}

	writeResourceField(bitmap + hotXOffset, hotX);
	writeResourceField(bitmap + hotYOffset, hotY);
}

void TopgunEngine_v1_2::replaceTextBitmapInSprites(byte *oldBitmap, byte *newBitmap, const TextObject_v1_2 *object) {
	if (!oldBitmap)
		return;

	uint16 bitmapResourceIdOffset = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_BITMAP_RESOURCE_ID : TG_HOST_V1_2_BITMAP_RESOURCE_ID;
	if (is32Bit())
		bitmapResourceIdOffset = TG_HOST_V2_0_6_BITMAP_RESOURCE_ID;

	CelReference oldCel(oldBitmap, readResourceField(oldBitmap + bitmapResourceIdOffset));
	CelReference newCel(newBitmap, readResourceField(newBitmap + bitmapResourceIdOffset));

	for (uint16 i = 0; i < textSpriteCount(); i++) {
		if (object->sprites[i] != 0)
			spriteLib()->spriteReplaceBitmap(object->sprites[i], oldCel, newCel);
	}

	utilsLibrary()->tgFree(oldBitmap);
}

bool TopgunEngine_v1_2::refreshTextObjectBitmap(uint16 handle) {
	TextObject_v1_2 *object = textObjectFromHandle(handle);
	if (!object) {
		warning("TopgunEngine_v1_2::refreshTextObjectBitmap(): the text object %d does not exist", handle);
		return false;
	}

	byte *bitmap = buildTextObjectBitmap(object);
	if (!bitmap)
		return false;

	uint16 bitmapResourceIdOffset = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_BITMAP_RESOURCE_ID : TG_HOST_V1_2_BITMAP_RESOURCE_ID;
	if (is32Bit())
		bitmapResourceIdOffset = TG_HOST_V2_0_6_BITMAP_RESOURCE_ID;

	writeResourceField(bitmap + bitmapResourceIdOffset, object->id);
	positionTextObject(bitmap, object);

	int32 index = operandValue(object->id);
	if (!isRecordIndexValid(index, "refreshTextObjectBitmap")) {
		utilsLibrary()->tgFree(bitmap);
		return false;
	}

	byte *oldBitmap = _records[index].data;
	_records[index].data = bitmap;

	replaceTextBitmapInSprites(oldBitmap, bitmap, object);
	return true;
}

uint16 TopgunEngine_v1_2::textBufferSize() const {
	if (_version >= kVersionV2_0_7)
		return TG_TEXT_V2_0_7_TEXT_SIZE;

	return is32Bit() ? TG_TEXT_V2_0_6_TEXT_SIZE : TG_TEXT_V1_2_TEXT_SIZE;
}

uint16 TopgunEngine_v1_2::textSpriteCount() const {
	if (_version >= kVersionV2_0_7)
		return TG_TEXT_V2_0_7_NUM_SPRITES;

	return TG_TEXT_V1_2_NUM_SPRITES;
}

bool TopgunEngine_v1_2::beginTextEdit(const byte *record) {
	if (_version >= kVersionV1_2_7)
		_hasPendingChar = false;

	uint16 handle = getTextObjectFromId(readResourceField(record + 2));
	TextObject_v1_2 *object = textObjectFromHandle(handle);
	if (!object)
		return false;

	uint16 editSize = (_version >= kVersionV1_2_3_2) ? TG_TEXT_V1_2_4_EDIT_RECORD_SIZE : TG_TEXT_V1_2_EDIT_RECORD_SIZE;
	if (_version >= kVersionV2_0_3)
		editSize = TG_TEXT_V2_0_3_EDIT_RECORD_SIZE;
	else if (_version >= kVersionV2_0_2)
		editSize = TG_TEXT_V2_0_2_EDIT_RECORD_SIZE;

	uint16 maxLengthOffset = TG_TEXT_V1_2_EDIT_MAX_LENGTH;
	byte defaultMaxLength = TG_TEXT_V1_2_DEFAULT_MAX_LENGTH;

	if (is32Bit()) {
		editSize = TG_TEXT_V2_0_6_EDIT_RECORD_SIZE;
		maxLengthOffset = TG_TEXT_V2_0_6_EDIT_MAX_LENGTH;
		defaultMaxLength = TG_TEXT_V2_0_6_DEFAULT_MAX_LENGTH;
	}

	memcpy(object->edit, record, editSize);

	if (_version >= kVersionV2_0_7) {
		if (READ_LE_UINT16(object->edit + maxLengthOffset) == 0)
			WRITE_LE_UINT16(object->edit + maxLengthOffset, TG_TEXT_V2_0_7_DEFAULT_MAX_LENGTH);
	} else if (object->edit[maxLengthOffset] == 0) {
		object->edit[maxLengthOffset] = defaultMaxLength;
	}

	if (_version >= kVersionV1_2_3_2)
		Common::strlcpy(_textEditUndo, object->text, textBufferSize());
	else
		memcpy(object->undo, object->text, strlen(object->text) + 1);

	if (_version >= kVersionV1_2_1)
		textEditAppendCaret(handle);

	_textEditObjectId = readResourceField(record + 2);
	return true;
}

// The argument is not used by the first version, the edit that is active is the one committed
void TopgunEngine_v1_2::commitTextEdit(uint16 cancel) {
	uint16 object = getTextObjectFromId(_textEditObjectId);

	if (_version >= kVersionV1_2_1) {
		if (object != 0)
			endTextEdit(object, cancel != 0);

		return;
	}

	if (object != 0) {
		if (endTextEdit(object, true))
			refreshTextObjectBitmap(object);
	}

	_textEditObjectId = 0;
}

void TopgunEngine_v1_2::textEditAppendCaret(uint16 handle) {
	TextObject_v1_2 *object = textObjectFromHandle(handle);
	if (!object)
		return;

	object->revealLastChar = true;

	uint16 length = (uint16)strlen(object->text);

	if (length + 1 >= textBufferSize()) {
		warning("TopgunEngine_v1_2::textEditAppendCaret(): the text does not fit in the object");
		return;
	}

	object->text[length] = '_';
	object->text[length + 1] = '\0';
}

bool TopgunEngine_v1_2::endTextEdit(uint16 handle, bool cancel) {
	TextObject_v1_2 *object = textObjectFromHandle(handle);
	if (!object)
		return false;

	if (is32Bit())
		object->leadByteBuffered = false;

	object->revealLastChar = false;

	if (cancel) {
		if (_version >= kVersionV1_2_3_2)
			Common::strlcpy(object->text, _textEditUndo, textBufferSize());
		else
			memcpy(object->text, object->undo, strlen(object->undo) + 1);
	} else if (_version >= kVersionV1_2_1) {
		uint16 length = (uint16)strlen(object->text);

		if (length == 0)
			warning("TopgunEngine_v1_2::endTextEdit(): the text has no caret to remove");
		else
			object->text[length - 1] = '\0';
	}

	uint16 stringOffset = TG_TEXT_V1_2_EDIT_STRING;
	uint16 scriptOffset = TG_TEXT_V1_2_EDIT_SCRIPT;

	if (_version >= kVersionV2_0) {
		stringOffset = TG_TEXT_V2_0_EDIT_STRING;
		scriptOffset = TG_TEXT_V2_0_EDIT_SCRIPT;
	}

	if (is32Bit()) {
		stringOffset = TG_TEXT_V2_0_6_EDIT_STRING;
		scriptOffset = TG_TEXT_V2_0_6_EDIT_SCRIPT;
	}

	int32 stringId = readResourceField(object->edit + stringOffset);

	char *destination = nullptr;
	if (!isConstantString(stringId))
		destination = getStringFromId(stringId);

	if (destination)
		Common::strlcpy(destination, object->text, stringSlotSize());

	uint16 accepted = 0;
	if (_version >= kVersionV2_0)
		accepted = cancel ? 0 : 1;
	else if (_version >= kVersionV1_2_12)
		accepted = (uint16)((cancel ? 0 : 1) - TG_HOST_V1_2_4_LITERAL_BIAS);

	int32 script = readResourceField(object->edit + scriptOffset);
	if (script != 0)
		postRunScript(script, accepted, 0);

	if (_version >= kVersionV1_2_1)
		refreshTextObjectBitmap(handle);

	_textEditObjectId = 0;
	return _version < kVersionV1_2_1;
}

bool TopgunEngine_v1_2::textEditBackspace(uint16 handle, bool clearAll) {
	TextObject_v1_2 *object = textObjectFromHandle(handle);
	if (!object)
		return false;

	uint16 length = (uint16)strlen(object->text);

	if (_version >= kVersionV1_2_8) {
		uint16 position = 0;

		if (!clearAll) {
			int16 caret = (int16)(length - 1);

			if (caret < 1) {
				warning("textEditBeep UNIMPLEMENTED");
				return false;
			}

			// The position of the character before the caret; a Shift-JIS character takes two bytes
			uint16 scan = 0;

			while (scan < (uint16)caret) {
				position = scan;

				byte current = (byte)object->text[scan];
				if (_version == kVersionV1_2_11 && _gameDescription->language == Common::JA_JPN &&
						((current >= 0x81 && current <= 0x9F) || (current >= 0xE0 && current <= 0xFC)) && object->text[scan + 1] != '\0')
					scan += 2;
				else
					scan++;
			}
		}

		object->text[position] = '\0';
		Common::strlcat(object->text, "_", textBufferSize());
		return true;
	}

	if (_version >= kVersionV1_2_1) {
		if ((int16)(length - 1) < 1) {
			if (_version >= kVersionV1_2_3_2)
				warning("textEditBeep UNIMPLEMENTED");

			return false;
		}

		object->text[length - 2] = '_';
		object->text[length - 1] = '\0';
		return true;
	}

	if (length < 1)
		return false;

	object->text[length - 1] = '\0';
	return true;
}

bool TopgunEngine_v1_2::textEditAppendChar(uint16 handle, byte character) {
	TextObject_v1_2 *object = textObjectFromHandle(handle);
	if (!object)
		return false;

	if (_version >= kVersionV1_2_9) {
		uint16 value = character;

		if (object->leadByteBuffered) {
			value = (uint16)((object->leadByte << 8) | character);
		} else if (_version == kVersionV1_2_11 && _gameDescription->language == Common::JA_JPN &&
				((character >= 0x81 && character <= 0x9F) || (character >= 0xE0 && character <= 0xFC))) {
			object->leadByte = character;
			object->leadByteBuffered = true;
			return false;
		}

		uint16 maxLengthOffset = TG_TEXT_V1_2_EDIT_MAX_LENGTH;
		bool numeric = (object->edit[TG_TEXT_V1_2_4_EDIT_NUMERIC] != 0);

		if (_version >= kVersionV2_0 && _version < kVersionV2_0_2)
			numeric = ((object->edit[TG_TEXT_V1_2_4_EDIT_NUMERIC] & TG_TEXT_V2_0_EDIT_FLAG_NUMERIC) != 0);

		if (is32Bit()) {
			maxLengthOffset = TG_TEXT_V2_0_6_EDIT_MAX_LENGTH;
			numeric = (object->edit[TG_TEXT_V2_0_6_EDIT_NUMERIC] != 0);
		}

		if (_version >= kVersionV2_0_7)
			numeric = (object->edit[TG_TEXT_V2_0_7_EDIT_NUMERIC] != 0);

		if (numeric && (value < '0' || value > '9')) {
			warning("textEditBeep UNIMPLEMENTED");
			return false;
		}

		uint16 length = (uint16)strlen(object->text);

		if (length == 0) {
			warning("TopgunEngine_v1_2::textEditAppendChar(): the text has no caret");
			return false;
		}

		uint16 position = length - 1;

		int32 maxLength = (int16)object->edit[maxLengthOffset];
		if (_version >= kVersionV2_0_7)
			maxLength = READ_LE_UINT16(object->edit + maxLengthOffset);

		if (maxLength <= (int16)position) {
			warning("textEditBeep UNIMPLEMENTED");
			return false;
		}

		uint16 needed = 4;
		if (is32Bit() && !object->leadByteBuffered)
			needed = 3;

		if (position + needed > textBufferSize()) {
			warning("TopgunEngine_v1_2::textEditAppendChar(): the text does not fit in the object");
			return false;
		}

		if (object->leadByteBuffered) {
			object->text[position] = (char)(value >> 8);
			position++;
			object->leadByteBuffered = false;
		}

		object->text[position] = (char)(value & 0xFF);
		object->text[position + 1] = '\0';
		Common::strlcat(object->text, "_", textBufferSize());
		return true;
	}

	if (_version >= kVersionV1_2_1) {
		if (_version >= kVersionV1_2_3_3 && object->edit[TG_TEXT_V1_2_4_EDIT_NUMERIC] != 0 && (character < '0' || character > '9')) {
			warning("textEditBeep UNIMPLEMENTED");
			return false;
		}

		uint16 length = (uint16)strlen(object->text);

		if (length == 0) {
			warning("TopgunEngine_v1_2::textEditAppendChar(): the text has no caret");
			return false;
		}

		if ((int16)object->edit[TG_TEXT_V1_2_EDIT_MAX_LENGTH] <= (int16)(length - 1)) {
			if (_version >= kVersionV1_2_3_2)
				warning("textEditBeep UNIMPLEMENTED");

			return false;
		}

		object->text[length - 1] = (char)character;
		textEditAppendCaret(handle);
		return true;
	}

	uint16 length = (uint16)strlen(object->text);

	if (object->edit[TG_TEXT_V1_2_EDIT_MAX_LENGTH] <= length)
		return false;

	if (length + 1 >= TG_TEXT_V1_2_TEXT_SIZE) {
		warning("TopgunEngine_v1_2::textEditAppendChar(): the text does not fit in the object");
		return false;
	}

	object->text[length] = (char)character;
	object->text[length + 1] = '\0';
	return true;
}

bool TopgunEngine_v1_2::o_formatTextObject(const byte *record) {
	uint16 type = kResV1_2Text;
	if (_version >= kVersionV2_0_1)
		type = kResV2_0_1Text;
	else if (_version >= kVersionV1_2_12)
		type = kResV1_2_12Text;
	else if (_version >= kVersionV1_2_6)
		type = kResV1_2_6Text;
	else if (_version >= kVersionV1_2_3_1)
		type = kResV1_2_4Text;
	else if (_version >= kVersionV1_2_3)
		type = TG_TEXT_V1_2_3_RESOURCE_TYPE;
	else if (_version >= kVersionV1_2_1)
		type = kResV1_2_1Text;

	if (!validateAndGetResourceByType(readResourceField(record + 2), type))
		return false;

	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_formatTextObject"))
		return false;

	TextObject_v1_2 *object = textObjectFromHandle(_records[index].object);

	uint16 formatOffset = 4;
	uint16 valueOffset = 6;
	uint16 flagOffset = TG_SCRIPT_V2_0_3_TEXT_FORMAT_FLAG;

	if (_version >= kVersionV2_0) {
		formatOffset = 6;
		valueOffset = 4;
	}

	if (is32Bit()) {
		formatOffset = 0x0A;
		valueOffset = 6;
		flagOffset = TG_SCRIPT_V2_0_6_TEXT_FORMAT_FLAG;
	}

	const char *format = getStringFromId(readResourceField(record + formatOffset));
	if (!format)
		return false;

	if (!object) {
		warning("TopgunEngine_v1_2::o_formatTextObject(): the text object %d does not exist", _records[index].object);
		return false;
	}

	if (_version >= kVersionV2_0_3 && record[flagOffset] == 0) {
		if (strlen(format) >= textBufferSize())
			warning("TopgunEngine_v1_2::o_formatTextObject(): the text does not fit in the object");

		Common::strlcpy(object->text, format, textBufferSize());
	} else {
		FormatArgument_v1_2 argument;
		argument.value = operandValue(readResourceField(record + valueOffset));

		Common::String text = formatWindowsString(format, &argument, 1);
		Common::strlcpy(object->text, text.c_str(), textBufferSize());
	}

	return refreshTextObjectBitmap(object->handle);
}

void TopgunEngine_v1_2_4::o_setTextParam(const byte *record) {
	uint16 textType = kResV1_2_4Text;
	if (_version >= kVersionV2_0_1)
		textType = kResV2_0_1Text;
	else if (_version >= kVersionV1_2_12)
		textType = kResV1_2_12Text;
	else if (_version >= kVersionV1_2_6)
		textType = kResV1_2_6Text;

	if (!validateAndGetResourceByType(readResourceField(record + 2), textType))
		return;

	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_setTextParam"))
		return;

	TextObject_v1_2 *object = textObjectFromHandle(_records[index].object);
	if (!object) {
		warning("TopgunEngine_v1_2_4::o_setTextParam(): the text object %d does not exist", _records[index].object);
		return;
	}

	object->color = readResourceField(record + 2 + scriptFieldSize());
	refreshTextObjectBitmap(object->handle);
}

} // End of namespace Topgun
