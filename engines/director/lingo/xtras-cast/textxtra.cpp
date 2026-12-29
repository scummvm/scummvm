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
#include "common/memstream.h"
#include "common/compression/unzip.h"

#include "graphics/fonts/ttf.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#ifdef USE_DIRECTOR_3D
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#endif
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/quad.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"

namespace Director {

namespace TextXtra {

// An XMED resource is a Paige document. Each of its records has a key (4 hex
// digits), the size of its data and a count (8 hex digits each). The data are
// packed numbers and strings.
enum {
	kXMEDDocument = 0,
	kXMEDText = 2,
	kXMEDStyleRuns = 4,
	kXMEDParagraphRuns = 5,
	kXMEDStyles = 6,
	kXMEDParagraphs = 7,
	kXMEDFonts = 8,
	kXMEDSelections = 12,
	kXMEDLinks = 0x128,
	kXMEDLinkTargets = 0x129,
	kXMEDEnd = 0xffff
};

// The count of the numbers of a font, a style and a paragraph without tabs
enum {
	kXMEDFontSize = 17,
	kXMEDStyleSize = 77,
	kXMEDParagraphSize = 54
};

class XMEDReader {
public:
	XMEDReader(const byte *data, uint size) : _data(data), _end(data + size) {}

	int32 readHex(int maxDigits = 8) {
		const bool isNegative = _data < _end && *_data == '-';
		if (isNegative)
			_data++;
		uint32 value = 0;
		for (; maxDigits > 0 && _data < _end && Common::isXDigit(*_data); maxDigits--, _data++)
			value = value << 4 | (*_data <= '9' ? *_data - '0' : (*_data & 0xf) + 9);
		return isNegative ? -(int32)value : (int32)value;
	}

	// The low bits of the first byte are the size of the number, which does not
	// matter here. The high ones repeat the last number, once or more often.
	int32 readNumber() {
		if (_repeat) {
			_repeat--;
			return _last;
		}

		if (_data >= _end || ((*_data & 0xf) != 1 && (*_data & 0xf) != 2))
			return 0;

		const byte code = *_data++;
		if (!(code & 0x80))
			_last = readHex();
		else if ((code & 0x40) && _data < _end)
			_repeat = MAX<int>(*_data++, 1) - 1;

		return _last;
	}

	void skipNumbers(int count) {
		while (count--)
			readNumber();
	}

	Common::String readString() {
		if (_data >= _end || *_data != 0)
			return Common::String();

		_data++;
		const uint32 size = readHex();
		if (_data >= _end || *_data != ',' || size > (uint32)(_end - _data - 1))
			return Common::String();

		_data += size + 1;
		return Common::String((const char *)_data - size, size);
	}

	const byte *_data, *_end;

private:
	int32 _last = 0;
	int _repeat = 0;
};

static StyleRun readStyle(XMEDReader &reader, const Common::Array<Common::String> &fonts) {
	StyleRun style;
	const uint font = reader.readNumber();
	if (font < fonts.size())
		style.font = fonts[font];
	reader.skipNumbers(8);		// metrics
	for (auto &it : style.color)
		it = reader.readNumber();

	reader.skipNumbers(1 + 4 + 1);	// background color, width
	style.size = reader.readNumber() >> 16;
	reader.skipNumbers(5);
	style.charSpacing = reader.readNumber() >> 16;
	reader.skipNumbers(6 + 8);

	for (int i = 0; i < 32; i++)
		if (reader.readNumber() && i < kStyleCount)
			style.slant |= 1 << i;
	reader.skipNumbers(5);
	style.namedStyle = reader.readNumber();
	return style;
}

static Common::Array<Common::String> readFonts(XMEDReader reader, uint count, Common::CodePage encoding) {
	Common::Array<Common::String> fonts;
	for (uint i = 0; i < count; i++) {
		// 64 bytes with the length and the name, and another name
		const Common::String name = reader.readString();
		reader.readString();
		reader.skipNumbers(kXMEDFontSize);
		fonts.push_back(name.empty() ? name : Common::U32String(name.c_str() + 1, MIN<uint>((byte)name[0], strlen(name.c_str() + 1)), encoding).encode(Common::kUtf8));
	}

	return fonts;
}

static ParagraphStyle readParagraphStyle(XMEDReader &r) {
	ParagraphStyle format;
	format.alignment = CLIP<int>(r.readNumber(), 0, 3);
	r.skipNumbers(2);
	format.leftIndent = r.readNumber();
	format.rightIndent = r.readNumber();
	format.firstIndent = r.readNumber();

	r.skipNumbers(2);
	format.lineHeight = CLIP<int32>(r.readNumber(), 0, 1000);
	r.skipNumbers(1);
	format.topSpacing = r.readNumber();
	format.bottomSpacing = r.readNumber();
	r.skipNumbers(9 + 8);

	for (int tabs = MIN<int>(r.readNumber(), r._end - r._data); tabs > 0; tabs--) {
		Tab tab;
		tab.type = r.readNumber() & 7;
		tab.position = r.readNumber();
		r.skipNumbers(2);
		format.tabs.push_back(tab);
	}

	r.skipNumbers(1 + 6 + 9 + 1 + 7);

	return format;
}

bool StyleRun::isSame(const StyleRun &other) const {
	return font == other.font && size == other.size && slant == other.slant && color[0] == other.color[0] && color[1] == other.color[1] && color[2] == other.color[2] && charSpacing == other.charSpacing;
}

bool decodeXMED(const Common::Array<byte> &data, Document &document, Common::CodePage encoding) {
	if (data.size() < 4 || memcmp(data.data(), "FFFF", 4) != 0)
		return false;

	// The runs are before the records they refer to
	XMEDReader records[kXMEDFonts + 1] = { {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0} };
	uint counts[kXMEDFonts + 1] = {};
	XMEDReader reader(data.data(), data.size());
	XMEDReader links(nullptr, 0);
	uint linkCount = 0;
	Common::String text;

	while (reader._end - reader._data >= 20) {
		const uint key = reader.readHex(4);
		uint size = reader.readHex();
		const uint count = reader.readHex();

		// Director often writes the last record without its end, and ignores that
		size = MIN<uint>(size, reader._end - reader._data);

		if (key == kXMEDText) {
			// Long texts have several blocks
			text += XMEDReader(reader._data, size).readString();
		} else if (key <= kXMEDFonts && !records[key]._data) {
			records[key] = XMEDReader(reader._data, size);
			counts[key] = MIN(count, size);
		} else if (key == kXMEDLinks) {
			links = XMEDReader(reader._data, size);
			linkCount = MIN(count, size);
		}

		reader._data += size;
	}

	document.text = Common::U32String(text, encoding);

	// The runs count bytes
	const auto getPosition = [&](uint offset) {
		return encoding == Common::kUtf8 ? Common::U32String(text.c_str(), MIN(offset, text.size()), encoding).size() : offset;
	};

	records[kXMEDDocument].skipNumbers(30);
	for (auto &it : document.bgColor)
		it = records[kXMEDDocument].readNumber() >> 8;

	const Common::Array<Common::String> fonts = readFonts(records[kXMEDFonts], counts[kXMEDFonts], encoding);

	Common::Array<StyleRun> styles;
	records[kXMEDStyles].readNumber();
	for (uint i = 0; i < counts[kXMEDStyles]; i++)
		styles.push_back(readStyle(records[kXMEDStyles], fonts));

	document.styles.clear();

	for (uint i = 0; i < counts[kXMEDStyleRuns]; i++) {
		const uint start = records[kXMEDStyleRuns].readNumber(), index = records[kXMEDStyleRuns].readNumber();

		// The last one is only the end of the text
		if (index >= styles.size() || (i && start >= text.size()))
			continue;

		styles[index].start = getPosition(start);
		document.styles.push_back(styles[index]);
	}

	if (document.styles.empty())
		document.styles.push_back(StyleRun());
	if (!styles.empty())
		document.defaultStyle = styles[0];

	Common::Array<ParagraphStyle> formats;
	for (uint i = 0; i < counts[kXMEDParagraphs]; i++) {
		formats.push_back(readParagraphStyle(records[kXMEDParagraphs]));
	}

	// The format of a paragraph is that of its first character
	document.paragraphs.resize(1);
	Common::Array<uint> starts(1);
	for (uint i = 0; i < text.size(); i++) {
		if (isLineBreak(text[i])) {
			starts.push_back(i + 1);
			document.paragraphs.push_back(ParagraphStyle());
		}
	}

	for (uint i = 0, paragraph = 0; i < counts[kXMEDParagraphRuns]; i++) {
		const uint start = records[kXMEDParagraphRuns].readNumber(), index = records[kXMEDParagraphRuns].readNumber();
		if (index >= formats.size() || (i && start >= text.size()))
			continue;
		while (paragraph < starts.size() && starts[paragraph] < start)
			paragraph++;
		for (uint j = paragraph; j < starts.size(); j++)
			document.paragraphs[j] = formats[index];
	}

	document.links.clear();

	// The last one is only the end of the text
	for (uint i = 1; i < linkCount; i++) {
		Link link;
		link.start = getPosition(links.readNumber());
		link.end = MIN<uint>(getPosition(links.readNumber()), document.text.size());

		const int32 style = links.readNumber();
		links.readNumber();		// Style of the state #normal
		link.state = style == links.readNumber() ? kLinkActive : kLinkNormal;
		if (style == links.readNumber())
			link.state = kLinkVisited;

		links.skipNumbers(5);	// Number, type, target, value of the program, length
		link.data = links.readString().decode(encoding).encode(Common::kUtf8);
		if (link.start < link.end)
			document.links.push_back(link);
	}

	return true;
}

class XMEDWriter {
public:
	void writeNumber(int32 value) {
		_data.push_back(2);
		const Common::String text = value < 0 ? Common::String::format("-%X", (uint32)-value) : Common::String::format("%X", value);
		_data.push_back(Common::Array<byte>((const byte *)text.c_str(), text.size()));
	}

	void writeNumbers(const Common::Array<int32> &values) {
		for (const auto &it : values)
			writeNumber(it);
	}

	void writeString(const Common::String &text) {
		if (text.empty())
			return;
		const Common::String size = Common::String::format("%X,", text.size());
		_data.push_back(0);
		_data.push_back(Common::Array<byte>((const byte *)size.c_str(), size.size()));
		_data.push_back(Common::Array<byte>((const byte *)text.c_str(), text.size()));
	}

	void addRecord(Common::Array<byte> &data, uint key, uint count) {
		_data.push_back(3);
		const Common::String header = Common::String::format("%04X%08X%08X", key, _data.size(), count);
		data.push_back(Common::Array<byte>((const byte *)header.c_str(), header.size()));
		data.push_back(_data);
	}

private:
	Common::Array<byte> _data;
};

static Common::Array<int32> readNumbers(XMEDReader &reader, uint count) {
	Common::Array<int32> values;
	while (count--)
		values.push_back(reader.readNumber());
	return values;
}

static void addRun(XMEDWriter &writer, uint &count, uint start, uint index) {
	writer.writeNumber(start);
	writer.writeNumber(index);
	count++;
}

// What is not known stays as it is in the original document, which is empty for new ones
Common::Array<byte> encodeXMED(const Common::Array<byte> &original, const Document &document, Common::CodePage encoding, bool isMac, int32 version) {
	struct Record {
		uint key, count;
		XMEDReader reader;
		Common::Array<byte> data;
	};

	Common::Array<Record> records;
	Record none = { 0, 0, XMEDReader(nullptr, 0), Common::Array<byte>() };
	Record oldFonts = none, oldStyles = none, oldParagraphs = none, oldDocument = none;
	XMEDReader reader(original.data(), original.size());
	while (reader._end - reader._data >= 20) {
		Record record = none;
		const byte *start = reader._data;

		record.key = reader.readHex(4);
		const uint size = reader.readHex();
		record.count = reader.readHex();

		if (size > (uint)(reader._end - reader._data)) {
			// Known ones are made anew
			if (record.key != kXMEDLinks && record.key != kXMEDLinkTargets)
				warning("TextXtra::encodeXMED(): Record %d is not complete", record.key);
			break;
		}

		record.reader = XMEDReader(reader._data, size);
		reader._data += size;
		record.data = Common::Array<byte>(start, reader._data - start);

		if (record.key == kXMEDFonts)
			oldFonts = record;
		else if (record.key == kXMEDStyles)
			oldStyles = record;
		else if (record.key == kXMEDParagraphs)
			oldParagraphs = record;
		else if (record.key == kXMEDDocument)
			oldDocument = record;
		else if (record.key > kXMEDFonts && record.key != kXMEDSelections && record.key != kXMEDLinks && record.key != kXMEDLinkTargets && record.key != kXMEDEnd)
			records.push_back(record);
	}

	const Common::String text = document.text.encode(encoding);
	const auto getOffset = [&](uint position) {
		return encoding == Common::kUtf8 ? document.text.substr(0, position).encode(encoding).size() : position;
	};
	const uint end = text.size() + 2;

	Common::Array<Common::String> fonts;
	Common::Array<Common::Array<int32> > fontNumbers;
	{
		const Common::Array<Common::String> names = readFonts(oldFonts.reader, oldFonts.count, encoding);
		for (const auto &it : names) {
			oldFonts.reader.readString();
			oldFonts.reader.readString();
			fonts.push_back(it);
			fontNumbers.push_back(readNumbers(oldFonts.reader, kXMEDFontSize));
		}
	}

	Common::Array<StyleRun> styles;
	Common::Array<Common::Array<int32> > styleNumbers;
	oldStyles.reader.readNumber();

	for (uint i = 0; i < oldStyles.count; i++) {
		XMEDReader copy = oldStyles.reader;
		styles.push_back(readStyle(oldStyles.reader, fonts));
		styleNumbers.push_back(readNumbers(copy, kXMEDStyleSize));
	}

	const auto getStyle = [&](const StyleRun &style) {
		for (uint i = 0; i < styles.size(); i++)
			if (styleNumbers[i][8] <= 0 && styles[i].namedStyle == style.namedStyle && styles[i].isSame(style))	// Not the definition of a named style
				return i;

		uint font = 0;
		while (font < fonts.size() && !fonts[font].equalsIgnoreCase(style.font))
			font++;

		if (font == fonts.size()) {
			fonts.push_back(style.font);
			Common::Array<int32> numbers(kXMEDFontSize);
			numbers[15] = isMac ? 1 : 2;	// Platform
			fontNumbers.push_back(numbers);
		}

		Common::Array<int32> numbers(kXMEDStyleSize);
		numbers[0] = font;
		numbers[3] = style.size;			// Ascent
		numbers[4] = (style.size + 3) / 4;	// Descent
		for (int i = 0; i < 3; i++) {
			numbers[9 + i] = style.color[i];
			numbers[13 + i] = 0xffff;	// Background
		}

		numbers[18] = style.size << 16;
		numbers[21] = 1;
		numbers[24] = style.charSpacing << 16;
		for (int i = 0; i < kStyleCount; i++)
			numbers[39 + i] = style.slant >> i & 1;

		numbers[76] = style.namedStyle;
		styles.push_back(style);
		styleNumbers.push_back(numbers);
		return styles.size() - 1;
	};

	Common::Array<ParagraphStyle> formats;
	Common::Array<Common::Array<int32> > formatNumbers;
	for (uint i = 0; i < oldParagraphs.count; i++) {
		XMEDReader copy = oldParagraphs.reader;
		formats.push_back(readParagraphStyle(oldParagraphs.reader));
		formatNumbers.push_back(readNumbers(copy, kXMEDParagraphSize + 4 * formats.back().tabs.size()));
	}

	const auto getFormat = [&](const ParagraphStyle &format) {
		for (uint i = 0; i < formats.size(); i++)
			if (formats[i].isSame(format))
				return i;

		Common::Array<int32> numbers(kXMEDParagraphSize);
		numbers[0] = format.alignment;
		numbers[3] = format.leftIndent;
		numbers[4] = format.rightIndent;
		numbers[5] = format.firstIndent;
		numbers[8] = format.lineHeight;
		numbers[10] = format.topSpacing;
		numbers[11] = format.bottomSpacing;
		numbers[20] = 1;
		numbers[29] = format.tabs.size();
		numbers[30] = 36;	// Default distance of tabs

		for (uint i = 0; i < format.tabs.size(); i++) {
			const int32 tab[] = { format.tabs[i].type, format.tabs[i].position, 0, 0 };
			numbers.insert_at(30 + i * 4, Common::Array<int32>(tab, 4));
		}

		formats.push_back(format);
		formatNumbers.push_back(numbers);
		return formats.size() - 1;
	};

	getStyle(document.defaultStyle);
	getFormat(ParagraphStyle());

	XMEDWriter styleRuns, paragraphRuns;
	uint styleRunCount = 0, paragraphRunCount = 0, last = 0;
	for (uint i = 0; i < document.styles.size(); i++) {
		last = getStyle(document.styles[i]);
		addRun(styleRuns, styleRunCount, i ? getOffset(document.styles[i].start) : 0, last);
	}

	addRun(styleRuns, styleRunCount, end, last);

	uint format = 0;
	for (uint i = 0, start = 0; i < document.paragraphs.size() && start <= document.text.size(); i++) {
		const uint next = getFormat(document.paragraphs[i]);
		if (!i || next != format)
			addRun(paragraphRuns, paragraphRunCount, getOffset(start), next);

		format = next;
		while (start < document.text.size() && !isLineBreak(document.text[start]))
			start++;
		start++;
	}

	addRun(paragraphRuns, paragraphRunCount, end, 0);

	// The states of a link have styles with a number, which only change the color and the underline
	XMEDWriter links;
	int32 linkStyles[3];

	if (!document.links.empty()) {
		for (int i = 0; i < 3; i++) {
			const int32 red = i == kLinkNormal ? 0 : 0xe000, blue = i == kLinkActive ? 0 : 0xe000;
			int32 number = 0, lastNumber = 0;
			for (const auto &it : styleNumbers) {
				if (it[8] > 0 && it[9] == red && !it[10] && it[11] == blue && it[42] == -1)
					number = it[8];
				lastNumber = MAX(lastNumber, it[8]);
			}

			if (!number) {
				number = lastNumber + 1;
				Common::Array<int32> numbers(kXMEDStyleSize);
				numbers[3] = 12;
				numbers[4] = 3;
				numbers[5] = 1;
				numbers[8] = number;
				numbers[9] = red;
				numbers[11] = blue;
				numbers[30] = 1;
				numbers[42] = -1;

				styles.push_back(StyleRun());
				styleNumbers.push_back(numbers);
			}

			linkStyles[i] = number;
		}
	}

	for (uint i = 0; i < document.links.size(); i++) {
		const Link &link = document.links[i];
		const Common::String url = Common::U32String(link.data, Common::kUtf8).encode(encoding);
		const int32 values[] = { (int32)getOffset(link.start), (int32)getOffset(link.end), linkStyles[link.state], linkStyles[0], linkStyles[1], linkStyles[2],
			(int32)i + 1, 0x40000001, 0, 0, (int32)url.size() };
		links.writeNumbers(Common::Array<int32>(values, ARRAYSIZE(values)));
		links.writeString(url);
	}

	Common::Array<int32> linkEnd(11);
	linkEnd[0] = linkEnd[1] = end;
	links.writeNumbers(linkEnd);

	Common::Array<int32> numbers(44);
	if (oldDocument.count || !oldDocument.data.empty()) {
		numbers = readNumbers(oldDocument.reader, 44);
	} else {
		numbers[0] = version;
		numbers[1] = isMac ? 1 : 2;
		numbers[2] = -0x7fff6fe0;
		numbers[7] = 0x480048;	// Resolution
		numbers[8] = -1;
		numbers[36] = 1;
	}

	Common::Array<byte> data;
	XMEDWriter signature;
	signature.writeNumber(0x77aa);
	signature.addRecord(data, kXMEDEnd, numbers[0]);

	for (int i = 0; i < 3; i++)
		numbers[30 + i] = document.bgColor[i] * 0x101;
	XMEDWriter header;
	header.writeNumbers(numbers);
	header.addRecord(data, kXMEDDocument, 0);

	// One block without lines, which are made again
	Common::Array<int32> block(22);
	block[1] = text.size();
	block[2] = 0x4081;
	XMEDWriter blocks;
	blocks.writeNumbers(block);
	blocks.addRecord(data, 1, 1);

	XMEDWriter textWriter;
	textWriter.writeString(text);
	textWriter.addRecord(data, kXMEDText, 0);
	styleRuns.addRecord(data, kXMEDStyleRuns, styleRunCount);
	paragraphRuns.addRecord(data, kXMEDParagraphRuns, paragraphRunCount);

	XMEDWriter styleWriter;
	styleWriter.writeNumber(last);	// Of new text
	for (const auto &it : styleNumbers)
		styleWriter.writeNumbers(it);

	styleWriter.addRecord(data, kXMEDStyles, styles.size());
	XMEDWriter formatWriter;
	for (const auto &it : formatNumbers)
		formatWriter.writeNumbers(it);
	formatWriter.addRecord(data, kXMEDParagraphs, formats.size());

	XMEDWriter fontWriter;
	for (uint i = 0; i < fonts.size(); i++) {
		byte name[64] = {};
		const Common::String encoded = Common::U32String(fonts[i], Common::kUtf8).encode(encoding);
		name[0] = MIN<uint>(encoded.size(), 62);

		memcpy(name + 1, encoded.c_str(), name[0]);
		fontWriter.writeString(Common::String((const char *)name, sizeof(name)));
		memset(name, 0, sizeof(name));
		fontWriter.writeString(Common::String((const char *)name, sizeof(name)));
		fontWriter.writeNumbers(fontNumbers[i]);
	}

	fontWriter.addRecord(data, kXMEDFonts, fonts.size());

	for (const auto &it : records)
		data.push_back(it.data);
	if (!document.links.empty())
		links.addRecord(data, kXMEDLinks, document.links.size() + 1);
	return data;
}

// 19 numbers of 32 bits, older versions may have written fewer
void parseXtraData(const Common::Array<byte> &data, int32 (&settings)[kSettingCount]) {
	for (uint i = 0; i < kSettingCount && i * 4 + 4 <= data.size(); i++)
		settings[i] = READ_BE_INT32(&data[i * 4]);
	settings[kBoxType] = CLIP<int32>(settings[kBoxType], kBoxAdjust, kBoxFixed);
	settings[kAntiAliasThreshold] = CLIP<int32>(settings[kAntiAliasThreshold], 0, 1000);
	settings[kKerningThreshold] = CLIP<int32>(settings[kKerningThreshold], 0, 1000);
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new TextXtraCastMember(cast, castId, *xtra);
}

} // End of namespace TextXtra

// In the order of the bits
static const char *const fontStyles[TextXtra::kStyleCount] = {
	"bold", "italic", "underline", "outline", "shadow", "condense", "extend", "DoubleUnderline", "WordUnderline", "DottedUnderline",
	"HiddenText", "StrikeOut", "SuperScript", "SubScript", nullptr, "AllCaps", "AllLower", "SmallCaps", "Overline", "Boxed"
};

static const char *const alignmentNames[] = { "left", "center", "right", "Full" };

static const char *const boxTypeNames[] = { "adjust", "scroll", "fixed" };

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

static Datum getStyleNames(uint32 slant) {
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	if (!slant)
		d.u.farr->arr.push_back(makeSymbol("plain"));
	for (int i = 0; i < TextXtra::kStyleCount; i++)
		if ((slant & (1 << i)) && fontStyles[i])
			d.u.farr->arr.push_back(makeSymbol(fontStyles[i]));

	return d;
}

// Unknown names are ignored
static uint32 parseStyleNames(const FArray &names) {
	uint32 slant = 0;
	for (auto &it : names.arr) {
		if (it.type != SYMBOL)
			continue;
		if (it.u.s->equalsIgnoreCase("plain"))
			return 0;
		for (int i = 0; i < TextXtra::kStyleCount; i++)
			if (fontStyles[i] && it.u.s->equalsIgnoreCase(fontStyles[i]))
				slant |= 1 << i;
	}

	return slant;
}

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId) {
	// Not kCastText: the engine casts kCastText members to TextCastMember
	_type = kCastXtra;

	if (source.getXtraData().empty()) {
		const bool isMac = g_director->getPlatform() == Common::kPlatformMacintosh;
		_initialRect = Common::Rect(500, isMac ? 16 : 15);
		_styles.resize(1);
		_styles[0].font = isMac ? "Geneva" : "Arial";
		_defaultStyle = _styles[0];
		_appendedStyle = _defaultStyle;
		_paragraphs.resize(1);

		if (g_director->getVersion() >= 1100) {
			_settings[TextXtra::kAntiAlias] = TextXtra::kAliasAuto;
			_settings[TextXtra::kAntiAliasThreshold] = 0;
		}

		_loaded = true;
		return;
	}

	_data3D = source.getXtraData();

	// Movies of Director 11.5 have the hinting before the 3D mode
	const uint hintingStart = TextXtra::k3DDataStart;
	if (cast->_version >= kFileVer1150 && _data3D.size() >= hintingStart + 4 && READ_BE_UINT32(&_data3D[hintingStart]) != MKTAG('3', 'T', 'E', 'X')) {
		_isHinted = READ_BE_UINT32(&_data3D[hintingStart]) != 0;
		_data3D.erase(_data3D.begin() + hintingStart, _data3D.begin() + hintingStart + 4);
	}

	const Common::Array<byte> &data = _data3D;
	const bool is3D = data.size() >= TextXtra::k3DDataSize && READ_BE_UINT32(&data[TextXtra::k3DDataStart]) == MKTAG('3', 'T', 'E', 'X') &&
		READ_BE_UINT32(&data[TextXtra::k3DDisplayMode]) == 1;
#ifdef USE_DIRECTOR_3D
	_is3D = is3D;
#else
	if (is3D)
		warning("TextXtraCastMember::TextXtraCastMember(): The text of member %d is shown without its 3D mode, this build has neither TinyGL nor OpenGL", castId);
#endif

	TextXtra::parseXtraData(_data3D, _settings);
	const int width = _settings[TextXtra::kTextRight] - _settings[TextXtra::kTextLeft], height = _settings[TextXtra::kTextBottom] - _settings[TextXtra::kTextTop];
	if (width > 0 && height > 0 && width <= 0x4000 && height <= 0x4000)
		_initialRect = Common::Rect(width, height);
}

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, TextXtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_text = source._text;
	_styles = source._styles;
	_paragraphs = source._paragraphs;
	_links = source._links;
	_defaultStyle = source._defaultStyle;
	_appendedStyle = source._appendedStyle;
	memcpy(_bgColor, source._bgColor, sizeof(_bgColor));

	for (int i = 0; i < TextXtra::kSettingCount; i++)
		_settings[i] = source._settings[i];
	_isHinted = source._isHinted;
	_wordWrap = source._wordWrap;
	_loaded = source._loaded;
	_isUndecoded = source._isUndecoded;
	if (cast == source._cast)
		_children = source._children;

#ifdef USE_DIRECTOR_3D
	_is3D = source._is3D;
	_isAutoCamera = source._isAutoCamera;
	_data3D = source._data3D;
	_extruder = source._extruder;

	if (source._member3D) {
		_member3D = new Shockwave3DXtraCastMember(cast, castId, *source._member3D);
		_member3D->incRefCount();
	}
#endif
}

TextXtraCastMember::~TextXtraCastMember() {
#ifdef USE_DIRECTOR_3D
	if (_member3D)
		_member3D->decRefCount();
#endif
}

bool TextXtraCastMember::canWriteCastData() {
	return !_isUndecoded;
}

void TextXtraCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	int32 settings[TextXtra::kSettingCount] = {};
	TextXtra::parseXtraData(_data3D, settings);
	if (_initialRect.width() != settings[TextXtra::kTextRight] - settings[TextXtra::kTextLeft])
		_settings[TextXtra::kTextRight] = _settings[TextXtra::kTextLeft] + _initialRect.width();
	if (_initialRect.height() != settings[TextXtra::kTextBottom] - settings[TextXtra::kTextTop])
		_settings[TextXtra::kTextBottom] = _settings[TextXtra::kTextTop] + _initialRect.height();

	Common::Array<byte> data = _data3D;
	if (data.size() < TextXtra::kSettingCount * 4)
		data.resize(TextXtra::kSettingCount * 4);
	for (int i = 0; i < TextXtra::kSettingCount; i++) {
		if (_settings[i] != settings[i] || _data3D.empty())
			WRITE_BE_UINT32(&data[i * 4], _settings[i]);
	}

	if (_cast->_version >= kFileVer1150) {
		byte hinting[4] = { 0, 0, 0, _isHinted };
		data.insert_at(TextXtra::k3DDataStart, Common::Array<byte>(hinting, 4));
	}
#ifdef USE_DIRECTOR_3D
	if (_member3D && isEdited())
		warning("STUB: TextXtraCastMember::writeCastData(): Changes of the 3D mode of cast member %d are not saved", _castId);
#endif

	writeStream->writeUint32BE(4);
	writeStream->writeUint32BE(MKTAG('t', 'e', 'x', 't'));
	writeStream->writeUint32BE(data.size());
	writeStream->write(data.data(), data.size());
}

void TextXtraCastMember::writeMedia(Common::Array<SavedChunk> &media) {
	Common::Array<byte> original;
	for (const auto &it : _mediaArchive ? _mediaChildren : _children) {
		Archive *archive = _mediaArchive ? _mediaArchive.get() : _cast->getArchive().get();
		if (it.tag != MKTAG('X', 'M', 'E', 'D') || !archive->hasResource(it.tag, it.index))
			continue;

		Common::SeekableReadStreamEndian *stream = archive->getResource(it.tag, it.index);
		original.resize(stream->size());
		stream->read(original.data(), original.size());
		delete stream;
	}
	SavedChunk chunk;
	chunk.tag = MKTAG('X', 'M', 'E', 'D');
	const Common::CodePage encoding = _cast->getFileEncoding() == Common::kUtf8 ? Common::kUtf8 : g_director->getPlatformEncoding();
	chunk.data = TextXtra::encodeXMED(original, getDocument(), encoding, _cast->_platform == Common::kPlatformMacintosh,
		_cast->_version >= kFileVer1100 ? 0x40003 : 0x40001);
	media.push_back(chunk);
}

#ifdef USE_DIRECTOR_3D
// The part of the data which describes the 3D mode, all numbers have 32 bits
void TextXtraCastMember::read3DData() {
	if (_data3D.size() < TextXtra::k3DDataSize || READ_BE_UINT32(&_data3D[TextXtra::k3DDataStart]) != MKTAG('3', 'T', 'E', 'X'))
		return;

	Common::MemoryReadStream stream(&_data3D[0], _data3D.size());
	stream.seek(TextXtra::k3DDataStart + 8);
	const uint32 faces = stream.readUint32BE();
	_extruder.faces = (faces & 1 ? kW3DExtruderFront : 0) | (faces & 2 ? kW3DExtruderTunnel : 0) | (faces & 4 ? kW3DExtruderBack : 0);
	_extruder.tunnelDepth = stream.readSint32BE() / 65536.0f;
	_extruder.bevelType = (W3DBevelType)MIN<uint32>(stream.readUint32BE(), kW3DBevelRound);
	_extruder.bevelDepth = stream.readSint32BE() / 65536.0f;

	stream.readUint32BE();
	_extruder.smoothness = CLIP<int>(stream.readSint32BE(), 1, 10);
	stream.readUint32BE();
	stream.readUint32BE();	// The display mode

	static const char *const presets[] = {
		"none", "topLeft", "topCenter", "topRight", "middleLeft", "middleCenter", "middleRight", "bottomLeft", "bottomCenter", "bottomRight"
	};

	static const char *const textureTypes[] = { "none", "default", "member" };
	const uint32 preset = stream.readUint32BE(), textureType = stream.readUint32BE();
	_member3D->setProp("reflectivity", Datum((double)stream.readSint32BE()));

	for (const char *name : { "directionalColor", "ambientColor", "specularColor" }) {
		const byte red = stream.readByte(), green = stream.readByte(), blue = stream.readByte();
		stream.readByte();
		_member3D->setProp(name, Datum(new ColorObject(red, green, blue)));
	}

	for (const char *name : { "cameraPosition", "cameraRotation" }) {
		float xyz[4];
		for (float &f : xyz)
			f = stream.readFloatBE();
		_member3D->setProp(name, Datum(new VectorObject(Math::Vector3d(xyz[0], xyz[1], xyz[2]))));
	}

	_member3D->setProp("directionalPreset", makeSymbol(presets[preset < ARRAYSIZE(presets) ? preset : 0]));
	_member3D->setProp("textureMember", Datum(stream.readString(0, 256)));
	_member3D->setProp("textureType", makeSymbol(textureTypes[textureType < ARRAYSIZE(textureTypes) ? textureType : 0]));
	_isAutoCamera = !READ_BE_UINT32(&_data3D[TextXtra::k3DCameraFlags]);
	_member3D->setProp("directToStage", Datum((int)(READ_BE_UINT32(&_data3D[16]) != 0)));
}

Shockwave3DXtraCastMember *TextXtraCastMember::make3DMember() {
	if (_member3D)
		return _member3D;

	XtraCastMember source(_cast, _castId, "shockwave3d");
	_member3D = new Shockwave3DXtraCastMember(_cast, _castId, source);
	_member3D->incRefCount();
	_member3D->setProp("ambientColor", Datum(new ColorObject(255, 255, 255)));
	_member3D->setProp("bgColor", Datum(new ColorObject(255, 255, 255)));
	_member3D->setProp("reflectivity", Datum(30.0));
	_member3D->setProp("textureType", makeSymbol("none"));
	_member3D->setProp("directToStage", Datum(0));

	read3DData();
	load();
	_member3D->setProp("diffuseColor", getProp("color"));

	return _member3D;
}

Shockwave3DXtraCastMember *TextXtraCastMember::get3DMember() {
	if (!_is3D)
		return nullptr;
	load();
	if (_model3D.type == VOID)
		start3D();
	return _member3D;
}

void TextXtraCastMember::start3D() {
	if (_settings[TextXtra::kBoxType] == TextXtra::kBoxScroll)
		_settings[TextXtra::kBoxType] = TextXtra::kBoxFixed;	// There are no scroll bars in the 3D mode
	make3DMember()->resetWorld();
	_extruder.glyphs = getGlyphs();
	_isNew3DText = false;
	_model3D = Shockwave3DObject::createExtruder(_member3D->_world, _extruder);

	Common::Array<Datum> args;
	args.push_back(Datum(Common::String("Text")));
	args.push_back(_model3D);
	Shockwave3DObject::create(_member3D->_world, Shockwave3DObject::kModel, args);
}

bool TextXtraCastMember::isDirectToStage() {
	return _is3D && get3DMember()->isDirectToStage();
}
#endif

void TextXtraCastMember::load() {
	if (_loaded)
		return;

	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D'))
			continue;

		if (!_cast->getArchive()->hasResource(it.tag, it.index)) {
			warning("TextXtraCastMember::load(): XMED %d not found", it.index);
			break;
		}
		Common::SeekableReadStreamEndian *r = _cast->getArchive()->getResource(it.tag, it.index);
		Common::Array<byte> data(r->size());
		r->read(data.data(), r->size());
		delete r;

		TextXtra::Document document;
		if (TextXtra::decodeXMED(data, document, _cast->getFileEncoding() == Common::kUtf8 ? Common::kUtf8 : g_director->getPlatformEncoding())) {
			setDocument(document);
			debugC(3, kDebugText, "TextXtraCastMember::load(): XMED %d: '%s', %s %d", it.index, document.text.encode().c_str(), _styles[0].font.c_str(), _styles[0].size);
		} else {
			warning("TextXtraCastMember::load(): XMED %d not decoded", it.index);
			_isUndecoded = true;
		}
		break;
	}

	if (_styles.empty())
		_styles.resize(1);
	_paragraphs.resize(getParagraph(_text.size()) + 1);
	_spriteRect = getInitialRect();
	centerRegPoint();

	_loaded = true;
}

void TextXtraCastMember::setDocument(const TextXtra::Document &document) {
	_text = document.text;
	_styles = document.styles;
	_paragraphs = document.paragraphs;
	_links = document.links;
	_pressedLink = -1;
	_defaultStyle = document.defaultStyle;
	_appendedStyle = _defaultStyle;
	memcpy(_bgColor, document.bgColor, sizeof(_bgColor));
	_selectionStart = _selectionEnd = _caret = _text.size();
}

void TextXtraCastMember::importFile(const Common::Array<byte> &data) {
	TextXtra::Document document;
	TextXtra::readFile(data, document);
	setDocument(document);
	setTextModified();

	// A text which is higher than the stage gets a scroll bar, but keeps its height
	if (_initialRect.height() > g_director->getStage()->getMacWindow()->getInnerDimensions().height())
		_settings[TextXtra::kBoxType] = TextXtra::kBoxScroll;
}

TextXtra::Document TextXtraCastMember::getDocument() const {
	TextXtra::Document document;
	document.text = _text;
	document.styles = _styles;
	document.paragraphs = _paragraphs;
	document.links = _links;
	document.defaultStyle = _defaultStyle;
	memcpy(document.bgColor, _bgColor, sizeof(_bgColor));
	return document;
}

static const int kJapaneseFamily = 3;

// The Liberation fonts are as wide as the usual ones of Windows
static const struct {
	const char *name;
	int family;
} fontFamilies[] = {
	{ "Times New Roman", 1 },
	{ "Times", 1 },
	{ "Courier New", 2 },
	{ "Courier", 2 },
	// The usual Japanese ones of Windows and of the Mac, in UTF-8
	{ "\xef\xbc\xad\xef\xbc\xb3 \xe3\x82\xb4\xe3\x82\xb7\xe3\x83\x83\xe3\x82\xaf", kJapaneseFamily },
	{ "\xef\xbc\xad\xef\xbc\xb3 \xef\xbc\xb0\xe3\x82\xb4\xe3\x82\xb7\xe3\x83\x83\xe3\x82\xaf", kJapaneseFamily },
	{ "\xef\xbc\xad\xef\xbc\xb3 \xe6\x98\x8e\xe6\x9c\x9d", kJapaneseFamily },
	{ "\xef\xbc\xad\xef\xbc\xb3 \xef\xbc\xb0\xe6\x98\x8e\xe6\x9c\x9d", kJapaneseFamily },
	{ "MS Gothic", kJapaneseFamily },
	{ "MS PGothic", kJapaneseFamily },
	{ "MS UI Gothic", kJapaneseFamily },
	{ "MS Mincho", kJapaneseFamily },
	{ "MS PMincho", kJapaneseFamily },
	{ "Osaka", kJapaneseFamily },
	{ "Osaka\xef\xbc\x8d\xe7\xad\x89\xe5\xb9\x85", kJapaneseFamily }
};

// What comes with Windows
static const char *const systemFonts[] = {
	"Arial", "Arial Black", "Comic Sans MS", "Courier", "Courier New", "Georgia", "Helvetica", "Impact", "Lucida Console", "MS Sans Serif", "MS Serif",
	"Symbol", "System", "Tahoma", "Times", "Times New Roman", "Trebuchet MS", "Verdana", "Webdings", "Wingdings"
};

// shortcut: other fonts look like Arial, also if the system has them
static int getFontFamily(const Common::String &name) {
	for (const auto &it : fontFamilies)
		if (name.equalsIgnoreCase(it.name))
			return it.family;
	return 0;
}

bool hasSystemFont(const Common::String &name) {
	// With those of the browsers
	static const char *const macFonts[] = {
		"Apple Chancery", "Arial", "Capitals", "Charcoal", "Chicago", "Courier", "Gadget", "Geneva", "Georgia", "Helvetica", "Hoefler Text",
		"Monaco", "New York", "Palatino", "Sand", "Skia", "Symbol", "Techno", "Textile", "Times", "Zapf Dingbats", nullptr
	};

	// The first three have only bitmaps, which the text engine of Director 11.5 does not use
	static const char *const windowsFonts[] = {
		"FixedSys", "MS Serif", "Terminal", "Arial", "Arial Black", "Arial Narrow", "Comic Sans MS", "Courier", "Courier New", "Georgia", "Helv",
		"Helvetica", "Impact", "Lucida Console", "Modern", "MS Sans Serif", "Palatino Linotype", "Small Fonts", "Symbol", "System", "Tahoma", "Times",
		"Times New Roman", "Tms Rmn", "Trebuchet MS", "Verdana", "Webdings", "Wingdings", nullptr
	};

	const char *const *font = g_director->getPlatform() == Common::kPlatformMacintosh ? macFonts : windowsFonts + (g_director->getVersion() < 1150 ? 0 : 3);
	for (; *font; font++)
		if (name.equalsIgnoreCase(*font))
			return true;

	return g_director->getLanguage() == Common::JA_JPN && getFontFamily(name) == kJapaneseFamily;
}

static Common::String getFontFile(const Common::String &name, bool isBold, bool isItalic) {
	// shortcut: Mincho and the proportional fonts look like Gothic, and none is bold or italic
	if (getFontFamily(name) == kJapaneseFamily)
		return "VL-Gothic-Regular.ttf";

	// The fonts of Windows, if the user has them
	static const char *const windowsFiles[] = { "arial", "times", "cour" };
	const Common::String file = Common::String::format("%s%s.ttf", windowsFiles[getFontFamily(name)], isBold ? isItalic ? "bi" : "bd" : isItalic ? "i" : "");
	if (SearchMan.hasFile(Common::Path(file)))
		return file;

	static const char *const files[] = { "LiberationSans", "LiberationSerif", "LiberationMono" };
	return Common::String::format("%s-%s.ttf", files[getFontFamily(name)], isBold ? isItalic ? "BoldItalic" : "Bold" : isItalic ? "Italic" : "Regular");
}

Common::SeekableReadStream *openSystemFont(const Common::String &name, int slant) {
	for (const char *font : systemFonts) {
		if (name != font)
			continue;

		const Common::Path file(getFontFile(name, slant & Graphics::kMacFontBold, slant & Graphics::kMacFontItalic));
		if (Common::SeekableReadStream *stream = SearchMan.createReadStreamForMember(file))
			return stream;

		Common::ScopedPtr<Common::Archive> fonts(Common::makeZipArchive("fonts.dat"));
		return fonts ? fonts->createReadStreamForMember(file) : nullptr;
	}

	return nullptr;
}

// Also a font which an embedded one was made from is replaced by it, if the system does not have it
static Common::String getUsedFont(const Common::String &name) {
	for (const char *font : systemFonts)
		if (name.equalsIgnoreCase(font))
			return name;
	const Common::String embedded = g_director->_wm->_fontMan->getEmbeddedFontName(name);
	return embedded.empty() ? name : embedded;
}

// nullptr if no font member of the movie has it
static const Graphics::Font *getEmbeddedFont(const TextXtra::StyleRun &style, bool isSmooth) {
#ifdef USE_FREETYPE2
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;

	// The text engine of Director 11 does not use the bitmaps and does not make bold and italic ones, that of 11.5 does not use the kerning either
	const int version = g_director->getVersion();
	const int flags = version < 1100 ? Graphics::MacFontManager::kEmbeddedFontBitmaps | Graphics::MacFontManager::kEmbeddedFontKerning | Graphics::MacFontManager::kEmbeddedFontMatchCase
		: version < 1150 ? Graphics::MacFontManager::kEmbeddedFontKerning : 0;

	return fontMan->getEmbeddedFont(getUsedFont(style.font), MAX(style.size, 1), version < 1100 ? style.slant : (int)Graphics::kMacFontRegular,
		isSmooth ? Graphics::kTTFRenderModeNormal : fontMan->getTTFRenderMode(), flags);
#else
	return nullptr;
#endif
}

static int getFontId(const Common::String &name) {
	const Common::String regular = getFontFile(name, false, false), bold = getFontFile(name, true, false), italic = getFontFile(name, false, true), boldItalic = getFontFile(name, true, true);
	const Graphics::TTFMap fonts[] = {
		{ regular.c_str(), Graphics::kMacFontRegular },
		{ bold.c_str(), Graphics::kMacFontBold },
		{ italic.c_str(), Graphics::kMacFontItalic },
		{ boldItalic.c_str(), Graphics::kMacFontBold | Graphics::kMacFontItalic },
		{ nullptr, Graphics::kMacFontRegular }
	};

	return g_director->_wm->_fontMan->registerTTFFont(fonts);
}

const Graphics::Font *getSystemFont(const Common::String &name, int size, int slant) {
	return g_director->_wm->_fontMan->getFont(Graphics::MacFont(getFontId(name), size, slant));
}

// The heights of lines in Windows, from size 4 to 72. They do not follow from
// the outlines, as each font has its own list for small sizes.
static const byte fontHeights[12][69] = {
	{	// Arial
		5, 6, 6, 7, 10, 12, 13, 14, 15, 16, 16, 17, 19, 20, 22, 23, 24, 25, 26, 27, 28, 29, 32,
		33, 33, 34, 36, 36, 37, 39, 40, 41, 42, 43, 44, 45, 46, 48, 48, 50, 51, 51, 54, 55, 57, 58,
		59, 60, 62, 62, 63, 65, 67, 67, 68, 68, 69, 70, 71, 73, 74, 75, 76, 77, 78, 79, 81, 82, 83
	}, {	// Arial bold
		5, 6, 6, 7, 10, 11, 12, 14, 15, 16, 16, 18, 20, 20, 22, 23, 25, 25, 27, 28, 30, 31, 31,
		33, 34, 35, 36, 37, 38, 39, 41, 42, 44, 45, 46, 46, 47, 48, 50, 52, 52, 54, 56, 57, 58, 58,
		61, 62, 63, 64, 65, 66, 67, 68, 69, 71, 72, 73, 74, 75, 77, 79, 80, 80, 81, 82, 83, 83, 86
	}, {	// Arial italic
		5, 6, 6, 7, 11, 12, 13, 14, 15, 16, 16, 17, 20, 21, 23, 24, 25, 25, 27, 29, 29, 30, 31,
		32, 32, 35, 36, 37, 38, 39, 40, 41, 42, 44, 45, 46, 46, 48, 49, 51, 51, 53, 55, 56, 57, 58,
		59, 60, 63, 63, 64, 65, 66, 66, 67, 69, 70, 70, 71, 72, 76, 76, 78, 78, 79, 79, 81, 82, 83
	}, {	// Arial bold italic
		5, 6, 6, 7, 10, 11, 11, 13, 15, 16, 16, 17, 19, 20, 22, 24, 25, 25, 26, 27, 29, 29, 31,
		33, 33, 35, 35, 36, 37, 39, 40, 41, 42, 43, 44, 45, 47, 48, 49, 50, 51, 52, 54, 56, 57, 58,
		59, 61, 61, 62, 63, 65, 67, 67, 68, 69, 70, 70, 73, 74, 76, 77, 77, 78, 79, 81, 82, 83, 84
	}, {	// Times New Roman
		5, 5, 6, 8, 10, 12, 12, 14, 16, 16, 17, 18, 20, 20, 21, 22, 23, 24, 26, 27, 28, 30, 30,
		32, 34, 34, 35, 36, 37, 38, 40, 41, 43, 44, 45, 45, 48, 49, 50, 51, 53, 54, 55, 55, 57, 58,
		59, 59, 62, 63, 63, 64, 66, 67, 69, 70, 71, 72, 73, 74, 76, 77, 78, 79, 80, 81, 83, 84, 84
	}, {	// Times New Roman bold
		5, 5, 6, 8, 11, 12, 12, 13, 16, 16, 18, 18, 20, 20, 21, 23, 24, 25, 26, 26, 27, 30, 31,
		32, 33, 33, 36, 37, 37, 38, 39, 41, 43, 44, 45, 46, 47, 49, 50, 51, 53, 54, 55, 55, 57, 58,
		59, 60, 62, 63, 64, 64, 65, 67, 69, 70, 71, 72, 72, 75, 76, 76, 77, 79, 80, 81, 82, 84, 84
	}, {	// Times New Roman italic
		5, 5, 6, 8, 9, 10, 12, 14, 16, 16, 17, 18, 20, 20, 21, 22, 23, 24, 26, 27, 28, 30, 30,
		32, 34, 35, 36, 37, 38, 39, 41, 42, 44, 45, 46, 46, 49, 50, 50, 51, 53, 54, 55, 55, 57, 57,
		59, 60, 62, 63, 63, 64, 66, 67, 68, 70, 71, 72, 73, 74, 76, 77, 78, 79, 80, 81, 83, 84, 84
	}, {	// Times New Roman bold italic
		5, 5, 6, 8, 11, 11, 11, 14, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 29, 31, 31,
		32, 33, 34, 35, 37, 37, 39, 40, 42, 43, 45, 46, 46, 48, 49, 49, 51, 53, 54, 54, 54, 56, 56,
		59, 60, 60, 63, 63, 64, 65, 67, 67, 69, 70, 70, 72, 74, 75, 75, 76, 78, 80, 80, 81, 82, 84
	}, {	// Courier New
		4, 6, 7, 8, 8, 12, 12, 14, 15, 16, 17, 17, 18, 20, 20, 21, 22, 23, 24, 25, 27, 29, 29,
		30, 31, 32, 33, 33, 36, 36, 37, 39, 39, 39, 40, 42, 42, 44, 45, 46, 47, 47, 49, 50, 50, 51,
		53, 56, 57, 58, 59, 60, 60, 62, 62, 63, 65, 66, 67, 68, 69, 70, 71, 71, 73, 74, 75, 76, 77
	}, {	// Courier New bold
		4, 6, 7, 8, 11, 12, 13, 14, 16, 16, 16, 17, 18, 20, 21, 22, 23, 23, 25, 27, 27, 29, 30,
		31, 31, 33, 34, 34, 36, 37, 37, 40, 41, 41, 43, 46, 46, 47, 49, 49, 50, 52, 52, 53, 54, 55,
		56, 57, 59, 60, 60, 62, 63, 63, 64, 67, 67, 68, 70, 72, 73, 75, 75, 76, 77, 78, 79, 80, 82
	}, {	// Courier New italic
		4, 6, 7, 8, 8, 12, 12, 15, 16, 17, 17, 18, 19, 20, 20, 21, 23, 24, 25, 25, 27, 29, 29,
		30, 31, 33, 34, 34, 35, 36, 37, 38, 38, 40, 44, 44, 45, 47, 48, 49, 49, 51, 52, 53, 54, 54,
		56, 56, 57, 59, 60, 61, 62, 62, 64, 64, 65, 67, 67, 72, 73, 73, 74, 76, 76, 78, 78, 80, 81
	}, {	// Courier New bold italic
		4, 6, 7, 8, 11, 12, 13, 14, 16, 16, 17, 18, 19, 20, 20, 22, 23, 23, 25, 27, 28, 30, 30,
		31, 31, 33, 34, 34, 37, 38, 38, 40, 41, 41, 44, 46, 46, 47, 50, 50, 51, 53, 53, 54, 55, 56,
		57, 58, 60, 61, 61, 63, 64, 64, 65, 67, 68, 69, 71, 71, 74, 76, 76, 77, 78, 80, 81, 82, 83
	}
};

static const byte fontDescents[12][69] = {
	{	// Arial
		1, 1, 1, 1, 2, 3, 3, 3, 3, 3, 3, 3, 4, 5, 5, 5, 5, 6, 6, 6, 7, 6, 7,
		7, 7, 7, 8, 8, 8, 8, 8, 9, 9, 9, 10, 10, 10, 10, 10, 11, 11, 11, 12, 12, 12, 13,
		13, 13, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18
	}, {	// Arial bold
		1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7,
		8, 8, 8, 8, 8, 8, 8, 9, 10, 10, 10, 10, 10, 10, 10, 11, 12, 12, 12, 13, 13, 13, 13,
		14, 14, 14, 15, 15, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18, 18, 18, 18, 18, 19
	}, {	// Arial italic
		1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 4, 5, 6, 6, 6, 6, 7, 7, 7, 7, 7,
		7, 7, 8, 8, 8, 9, 9, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 11, 12, 13, 13, 13, 13,
		13, 13, 15, 15, 15, 15, 15, 15, 15, 16, 16, 16, 16, 16, 17, 17, 18, 17, 17, 17, 18, 18, 18
	}, {	// Arial bold italic
		1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 5, 5, 6, 6, 6, 6, 6, 7, 6, 7,
		7, 7, 8, 8, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 11, 12, 12, 12, 13,
		13, 14, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15, 16, 16, 17, 17, 17, 17, 17, 17, 18, 18, 18
	}, {	// Times New Roman
		1, 2, 1, 2, 2, 2, 2, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7,
		8, 8, 8, 8, 8, 9, 9, 9, 9, 11, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13, 13, 14, 14,
		14, 14, 15, 15, 15, 15, 16, 16, 16, 17, 17, 18, 18, 18, 18, 19, 19, 19, 19, 20, 20, 20, 20
	}, {	// Times New Roman bold
		1, 1, 1, 2, 2, 2, 2, 2, 4, 4, 4, 4, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 7,
		7, 7, 7, 8, 8, 8, 8, 8, 9, 10, 10, 10, 11, 11, 11, 11, 11, 12, 12, 12, 12, 13, 13,
		13, 13, 14, 14, 14, 14, 14, 14, 15, 16, 16, 16, 16, 17, 17, 17, 17, 18, 18, 18, 18, 19, 19
	}, {	// Times New Roman italic
		1, 1, 1, 2, 2, 2, 2, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7,
		8, 8, 8, 8, 8, 9, 9, 9, 9, 11, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13, 13, 14, 14,
		14, 14, 15, 15, 15, 15, 16, 16, 16, 17, 17, 18, 18, 18, 18, 19, 19, 19, 19, 20, 20, 20, 20
	}, {	// Times New Roman bold italic
		1, 1, 1, 2, 3, 2, 2, 3, 4, 5, 5, 5, 5, 6, 6, 7, 7, 6, 6, 7, 7, 7, 7,
		7, 7, 7, 7, 8, 8, 8, 8, 9, 10, 10, 10, 10, 11, 11, 11, 11, 12, 12, 12, 12, 13, 13,
		13, 13, 13, 14, 14, 14, 14, 15, 15, 16, 16, 16, 16, 17, 17, 17, 17, 17, 18, 18, 18, 18, 19
	}, {	// Courier New
		1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7,
		7, 8, 8, 8, 8, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13, 13,
		14, 14, 14, 15, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18, 18, 19, 19, 19, 19, 20
	}, {	// Courier New bold
		1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8,
		8, 8, 9, 9, 9, 10, 10, 10, 11, 11, 11, 11, 12, 12, 12, 13, 13, 13, 14, 14, 14, 14, 15,
		15, 15, 16, 16, 16, 17, 17, 17, 17, 18, 18, 18, 19, 19, 19, 20, 20, 20, 20, 21, 21, 21, 22
	}, {	// Courier New italic
		1, 2, 2, 2, 2, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7,
		7, 8, 8, 8, 8, 8, 9, 9, 9, 9, 10, 11, 11, 11, 12, 12, 12, 12, 12, 13, 13, 13, 13,
		14, 14, 14, 14, 15, 15, 15, 15, 16, 16, 16, 16, 16, 18, 18, 18, 18, 19, 19, 19, 19, 20, 20
	}, {	// Courier New bold italic
		1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8,
		8, 8, 9, 9, 9, 10, 10, 10, 11, 11, 11, 11, 12, 12, 12, 13, 13, 13, 14, 14, 14, 14, 15,
		15, 15, 16, 16, 16, 17, 17, 17, 17, 18, 18, 18, 19, 19, 19, 20, 20, 20, 20, 21, 21, 21, 22
	}
};

// The metrics of the outlines, in 2048ths of the size
static const int fontAscents[4] = { 1854, 1825, 1705, 1760 };
static const int outlineDescents[4] = { 434, 443, 615, 288 };
static const int outlineLineGaps[4] = { 67, 87, 0, 0 };

// How far the characters are moved down
static int getBaselineShift(const TextXtra::StyleRun &style) {
	const int distance = 3;
	return (style.slant & (1 << TextXtra::kStyleSubScript) ? distance : 0) - (style.slant & (1 << TextXtra::kStyleSuperScript) ? distance : 0);
}

static Common::u32char_type_t getDrawnChar(Common::u32char_type_t c, const TextXtra::StyleRun &style) {
	const bool isLower = (c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7);
	return isLower && (style.slant & (1 << TextXtra::kStyleAllCaps)) ? c - 0x20 : c;
}

static void getFontMetrics(const TextXtra::StyleRun &style, int &ascent, int &descent, int &descent3D) {
	// The text engine of Director 11
	if (g_director->getVersion() >= 1100) {
		const int family = getFontFamily(style.font), size = MAX(style.size, 1);
		int unitsPerEm = 2048, up = fontAscents[family], down = outlineDescents[family], lineGap = outlineLineGaps[family];
		g_director->_wm->_fontMan->getEmbeddedFontMetrics(getUsedFont(style.font), Graphics::kMacFontRegular, unitsPerEm, up, down, lineGap);

		if (g_director->getVersion() < 1150) {
			// Without the gap, but the characters can make a line higher
			descent = down * size / unitsPerEm;
			ascent = up * size / unitsPerEm;
		} else {
			descent = (down + lineGap) * size / unitsPerEm;
			ascent = ((up + down + lineGap) * size + unitsPerEm / 2) / unitsPerEm + 1 - descent;
		}

		descent3D = descent - ascent - 1 + (size * up + unitsPerEm / 2) / unitsPerEm;
		return;
	}

	if (const Graphics::Font *font = getEmbeddedFont(style, false)) {
		ascent = font->getFontAscent();
		descent = font->getFontHeight() - ascent;
		descent3D = descent - 1;
		return;
	}

	const int family = getFontFamily(style.font), size = MAX(style.size, 1), entry = CLIP(size, 4, 72);
	if (family == kJapaneseFamily) {
		ascent = (size * fontAscents[family] + 1024) / 2048;
		descent = size - ascent;
		descent3D = descent - 1;
		return;
	}

	const int row = family * 4 + (style.slant & Graphics::kMacFontBold ? 1 : 0) + (style.slant & Graphics::kMacFontItalic ? 2 : 0);
	descent = (fontDescents[row][entry - 4] * size + entry / 2) / entry;
	ascent = (fontHeights[row][entry - 4] * size + entry / 2) / entry - descent;

	// Director moves 3D text down by twice the ascent, but only the one of the
	// outlines was taken away before
	descent3D = descent - ascent - 1 + (size * fontAscents[family] + 1024) / 2048;
}

// Gets the keys which the scripts of the movie have passed
class TextXtraWidget : public XtraWidget {
public:
	TextXtraWidget(TextXtraCastMember *member, const Common::Rect &bbox, bool isEditable) : XtraWidget(bbox), _member(member) {
		_editable = isEditable;
	}

	bool processEvent(Common::Event &event) override {
		return event.type == Common::EVENT_KEYDOWN && _editable && _member->handleKey(event.kbd);
	}

private:
	TextXtraCastMember *_member;
};

Graphics::MacWidget *TextXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (bbox.width() <= 0 || bbox.height() <= 0)	// The space above the lines can be negative
		return nullptr;

#ifdef USE_DIRECTOR_3D
	if (Shockwave3DXtraCastMember *member3D = get3DMember()) {
		// Director also waits until the text is drawn
		if (_isNew3DText)
			static_cast<Shockwave3DObject *>(_model3D.u.obj)->setGlyphs(getGlyphs());
		_isNew3DText = false;
		return member3D->createWidget(bbox, channel, spriteType);
	}
#endif

	load();
	Graphics::MacWindowManager *wm = g_director->_wm;
	Movie *movie = g_director->getCurrentMovie();
	const bool hasFocus = channel && movie->_keyboardFocusSprite > 0 && movie->getScore()->getChannelById(movie->_keyboardFocusSprite) == channel;
	TextXtraWidget *widget = new TextXtraWidget(this, bbox, hasFocus);
	if (hasFocus)
		wm->setActiveWidget(widget);

	// The other inks leave out what is beside the characters
	const bool isDirect = _settings[TextXtra::kDirectToStage];
	const bool isCopy = !channel || channel->_sprite->_ink == kInkTypeCopy || isDirect || hasFocus;
	widget->_usesInk = !isDirect;
	if (channel && !isDirect && !hasFocus)
		widget->_ink = channel->_sprite->_ink;

	// The quad stretches the text, which has its own size
	const bool isTurned = channel && channel->_sprite->isDistorted();
	const Common::Rect box(getInitialRect().width(), getInitialRect().height());
	Graphics::ManagedSurface flat, flatMask;
	Graphics::ManagedSurface *surface = widget->getSurface(), *mask = nullptr;

	if (!isCopy) {
		widget->createMask();
		mask = widget->_mask;
	}

	if (isTurned) {
		flat.create(box.width(), box.height(), surface->format);
		surface = &flat;
		if (mask) {
			flatMask.create(box.width(), box.height(), mask->format);
			mask = &flatMask;
		}
	}

	const int top = getScrollTop();
	if (mask) {
		Graphics::Surface *image = getRGBImage();
		for (int y = 0; y < MIN<int>(image->h - top, surface->h); y++) {
			for (int x = 0; x < MIN<int>(image->w, surface->w); x++) {
				byte a, r, g, b;
				image->format.colorToARGB(image->getPixel(x, y + top), a, r, g, b);
				if (!a)
					continue;

				surface->setPixel(x, y, wm->findBestColor(r, g, b));
				mask->setPixel(x, y, a);
			}
		}

		image->free();
		delete image;
	} else {
		surface->clear(wm->findBestColor(_bgColor[0], _bgColor[1], _bgColor[2]));

		if (!top && !hasFocus && !hasScrollBar()) {
			drawText(*surface, false);
		} else {
			// Drawn as a whole and then moved, the bar is beside it
			Graphics::ManagedSurface text(_initialRect.width(), top + surface->h, surface->format);
			text.clear(surface->getPixel(0, 0));

			drawText(text, false, hasFocus);
			if (hasFocus)
				drawCaret(text);

			surface->simpleBlitFrom(text, Common::Rect(0, top, MIN<int>(text.w, surface->w), top + surface->h), Common::Point(0, 0));
		}
	}

	if (hasScrollBar()) {
		drawScrollBar(*surface);
		if (mask)
			mask->fillRect(Common::Rect(_initialRect.width(), 0, box.right, box.bottom), 255);
	}

	if (isTurned) {
		double quad[8];
		channel->_sprite->getQuad(quad);
		const Common::Point origin(bbox.left, bbox.top);
		drawSurfaceQuad(flat.surfacePtr(), *widget->getSurface()->surfacePtr(), quad, origin, movie->_useFastQuads);
		if (mask)
			drawSurfaceQuad(flatMask.surfacePtr(), *widget->_mask->surfacePtr(), quad, origin, movie->_useFastQuads);
	}

	return widget;
}

const Graphics::Font *TextXtraCastMember::getOutlineFont(const TextXtra::StyleRun &style, bool isSmooth) const {
#ifdef USE_FREETYPE2
	const Common::String file = getFontFile(style.font, style.slant & Graphics::kMacFontBold, style.slant & Graphics::kMacFontItalic);
	Common::SharedPtr<Graphics::Font> &font = _smoothFonts[Common::String::format("%s %d %d %d", file.c_str(), style.size, _isHinted, isSmooth)];

	// Since Director 11 the hinting works in both directions
	if (!font)
		font.reset(Graphics::loadTTFFontFromArchive(file, style.size, _isHinted ? Graphics::kTTFSizeModeCharacter : Graphics::kTTFSizeModeCharacterUnhintedKerned,
			0, 0, !isSmooth ? Graphics::kTTFRenderModeMonochrome : _isHinted && g_director->getVersion() >= 1100 ? Graphics::kTTFRenderModeNormalWithGridFitting : Graphics::kTTFRenderModeNormal));

	return font.get();
#else
	return nullptr;
#endif
}

// The fonts of Windows tell which sizes look better without smooth edges: those between 8 and these ones
static bool isRoughSize(const TextXtra::StyleRun &style) {
	static const int maxSizes[][4] = {	// Regular, bold, italic, both
		{ 17, 10, 17, 11 },		// Arial
		{ 17, 13, 20, 17 },		// Times New Roman
		{ 36, 15, 36, 16 }		// Courier New
	};

	const int family = getFontFamily(style.font);
	const int look = (style.slant & Graphics::kMacFontBold ? 1 : 0) + (style.slant & Graphics::kMacFontItalic ? 2 : 0);
	return family < ARRAYSIZE(maxSizes) && style.size > 8 && style.size <= maxSizes[family][look];
}

// nullptr if it has no smooth edges
const Graphics::Font *TextXtraCastMember::getSmoothFont(const TextXtra::StyleRun &style) const {
#ifdef USE_FREETYPE2
	const int type = _settings[TextXtra::kAntiAlias];
	const int threshold = type == TextXtra::kAliasLargerThan ? _settings[TextXtra::kAntiAliasThreshold] : 0;
	if (type == TextXtra::kAliasNone || style.size < threshold || style.size < 1)
		return nullptr;
	if (const Graphics::Font *embedded = getEmbeddedFont(style, true))
		return style.size > threshold ? embedded : nullptr;
	if (type == TextXtra::kAliasAuto && _isHinted && isRoughSize(style))
		return nullptr;

	return getOutlineFont(style);
#else
	return nullptr;
#endif
}

// A selection is painted in the color of the system. On Windows its characters are white then
void TextXtraCastMember::drawText(Graphics::ManagedSurface &surface, bool isBlack, bool showsSelection) const {
	Graphics::MacWindowManager *wm = g_director->_wm;
	Common::Array<const Graphics::Font *> fonts, smoothFonts;
	for (auto &style : _styles)
		smoothFonts.push_back(getSmoothFont(style));

	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	const bool isWindows = g_director->getPlatform() == Common::kPlatformWindows;
	for (auto &line : lines) {
		const uint next = line.end < _text.size() && TextXtra::isLineBreak(_text[line.end]) ? line.end + 1 : line.end;
		if (showsSelection && _selectionStart < _selectionEnd && _selectionStart < next && _selectionEnd > line.start) {
			// Also the space beside the line, if the selection goes on in the next one or to the end of the text
			const int first = _selectionStart > line.start ? line.positions[_selectionStart - line.start] : 0;
			const int last = _selectionEnd >= next ? _initialRect.width() : line.positions[_selectionEnd - line.start];
			Common::Rect rect(first, line.top, MAX(first, last), line.bottom);
			rect.clip(Common::Rect(_initialRect.width(), surface.h));
			surface.fillRect(rect, isWindows ? wm->findBestColor(10, 36, 106) : wm->findBestColor(204, 204, 255));
		}

		int left = 0;	// How far the characters are away from their places

		for (uint i = line.start; i < line.end; i++) {
			const uint run = findStyle(i);
			const TextXtra::StyleRun style = getDrawnStyle(i);
			const Graphics::Font *font = smoothFonts[run] ? smoothFonts[run] : fonts[i];
			const bool isWhite = showsSelection && isWindows && i >= _selectionStart && i < _selectionEnd;
			const uint32 color = isWhite ? wm->_colorWhite : isBlack ? wm->findBestColor(0, 0, 0) : wm->findBestColor(style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8);
			const int baseline = line.baseline + getBaselineShift(style);
			const int x = line.positions[i - line.start], right = MAX(x, line.positions[i - line.start + 1]);	// The spacing can be negative

			if (i == line.start || run != findStyle(i - 1))
				left = 0;
			if (_text[i] >= ' ')
				font->drawChar(&surface, getDrawnChar(_text[i], style), x - left, baseline - font->getFontAscent(), color);

			// Bold characters of embedded fonts get wider places, but smooth ones are not bold
			if ((style.slant & Graphics::kMacFontBold) && smoothFonts[run] && getEmbeddedFont(style, true))
				left += fonts[i]->getCharWidth(getDrawnChar(_text[i], style)) - font->getCharWidth(getDrawnChar(_text[i], style));
			if (style.slant & Graphics::kMacFontUnderline) {
				const int thickness = MAX(style.size / 14, 1), y = baseline + MAX(style.size / 10, 1);
				surface.fillRect(Common::Rect(x, y, right, y + thickness), color);
			}

			if (style.slant & (1 << TextXtra::kStyleStrikeOut)) {
				const int y = baseline - style.size * 7 / 32;
				surface.fillRect(Common::Rect(x, y, right, y + MAX(style.size / 14, 1)), color);
			}
		}
	}
}

Datum TextXtraCastMember::getPicture(bool isShape) {
	load();
	// The shape is only that of the box
	const int height = isShape ? _initialRect.height() : getTextHeight();
	Graphics::ManagedSurface drawn(MAX<int>(_initialRect.width(), 1), MAX(height, 1), g_director->_wm->_pixelformat);
	drawn.clear(isShape ? g_director->_wm->_colorWhite : g_director->_wm->findBestColor(_bgColor[0], _bgColor[1], _bgColor[2]));
	drawText(drawn, isShape);

	Datum picture;
	picture.type = PICTUREREF;
	picture.u.picture = new PictureReference;
	picture.u.picture->_picture = new Picture();
	picture.u.picture->_picture->_surface.copyFrom(*drawn.surfacePtr());
	return picture;
}

Datum TextXtraCastMember::getMissingFonts() const {
	Datum fonts;
	fonts.type = ARRAY;
	fonts.u.farr = new FArray;

	for (auto &style : _styles) {
		bool isKnown = hasSystemFont(style.font) || g_director->_wm->_fontMan->hasEmbeddedFont(style.font);
		for (auto &font : fonts.u.farr->arr)
			isKnown |= style.font.equalsIgnoreCase(font.asString());
		if (!isKnown)
			fonts.u.farr->arr.push_back(style.font);
	}

	return fonts;
}

// The color of the text, with its shape in the alpha channel
Graphics::Surface *TextXtraCastMember::getRGBImage() {
	load();
	const int width = MAX<int>(_initialRect.width(), 1), height = MAX(getTextHeight(), 1);
	Graphics::ManagedSurface drawn(width, height, Graphics::PixelFormat::createFormatRGBA32());
	drawn.clear(drawn.format.RGBToColor(255, 255, 255));
	drawText(drawn, true);

	Graphics::Surface *image = new Graphics::Surface();
	image->create(width, height, Graphics::PixelFormat::createFormatRGBA32());
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	for (int y = 0; y < height; y++) {
		uint line = 0;
		while (line + 1 < lines.size() && lines[line].bottom <= y)
			line++;

		uint i = lines[line].start;
		for (int x = 0; x < width; x++) {
			while (i + 1 < lines[line].end && lines[line].positions[i + 1 - lines[line].start] <= x)
				i++;
			const TextXtra::StyleRun style = getDrawnStyle(i);
			byte r, g, b;
			drawn.format.colorToRGB(drawn.getPixel(x, y), r, g, b);

			if (g == 255 && g_director->getVersion() >= 1100)
				image->setPixel(x, y, image->format.ARGBToColor(0, _bgColor[0], _bgColor[1], _bgColor[2]));
			else
				image->setPixel(x, y, image->format.ARGBToColor(255 - g, style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8));
		}
	}

	return image;
}

uint TextXtraCastMember::getParagraph(uint position) const {
	uint result = 0;
	for (uint i = 0; i < MIN<uint>(position, _text.size()); i++)
		result += TextXtra::isLineBreak(_text[i]);
	return result;
}

// Where the text after a tab starts
// The next stop is more than a pixel away, a left one set in Director 11 can be at the same place
// shortcut: Director 11 has other positions if the text before a right or centered stop does not fit, needs a movie which has that
static int getTabPosition(const TextXtra::ParagraphStyle &paragraph, int x, int lineStart, int right, int width, int decimalWidth) {
	const uint16 version = g_director->getVersion();
	const bool isDirector110 = version >= 1100 && version < 1150;
	const int first = version >= 1100 ? x : x + 2;
	const TextXtra::Tab *next = nullptr;
	for (auto &tab : paragraph.tabs)
		if (tab.position >= first + (version >= 1100 && tab.type != TextXtra::kTabLeft) && (tab.position < right || isDirector110) && (!next || tab.position < next->position))
			next = &tab;

	// A hanging indent is a stop too
	const int indent = paragraph.leftIndent + MAX(paragraph.firstIndent, 0);
	if (!isDirector110 && indent > 0 && indent >= first && (!next || next->position > indent))
		return indent;

	if (!next) {
		const int base = isDirector110 ? lineStart : 0;
		return ((version >= 1100 ? x : x + 1) - base) / TextXtra::kDefaultTabWidth * TextXtra::kDefaultTabWidth + TextXtra::kDefaultTabWidth + base;
	}

	switch (next->type) {
	case TextXtra::kTabCenter:
		return MAX(next->position - width / 2, x);
	case TextXtra::kTabRight:
		return MAX(next->position - width, x);
	case TextXtra::kTabDecimal:
		return MAX(next->position - decimalWidth, x);
	default:
		return next->position;
	}
}

// Only the size and the color can be different
static bool isKernedWith(const TextXtra::StyleRun &style, const TextXtra::StyleRun &next) {
	const int mask = 0x7f;	// Bold to extended
	return style.font == next.font && (style.slant & mask) == (next.slant & mask);
}

Common::Array<TextXtra::Line> TextXtraCastMember::getLines(Common::Array<const Graphics::Font *> &fonts, bool hasOutlines) const {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	Common::Array<const Graphics::Font *> runFonts, widthFonts;
	for (auto &style : _styles) {
		const int slant = style.slant & (Graphics::kMacFontBold | Graphics::kMacFontItalic);
		const Graphics::Font *font = getEmbeddedFont(style, false), *embeddedFont = font;
		if (!font && !_isHinted)
			font = getOutlineFont(style, false);
		if (!font)
			font = fontMan->getFont(Graphics::MacFont(getFontId(style.font), MAX(style.size, 1), slant));

		Common::Array<Graphics::GlyphContour> outline;
		if (hasOutlines && !font->getGlyphOutline('A', outline))
			font = fontMan->getFont(Graphics::MacFont(getFontId("Arial"), MAX(style.size, 1), slant));
		runFonts.push_back(font);

		// Characters with smooth edges have other widths, also if they are drawn without, but not in Director 11
		// There the ones without hinting do
		const Graphics::Font *smoothFont = g_director->getVersion() < 1100 ? getSmoothFont(style) : _isHinted ? nullptr : getOutlineFont(style);
		widthFonts.push_back(embeddedFont ? embeddedFont : smoothFont ? smoothFont : font);
	}

	Common::Array<int> widths, kerning, runs;
	for (uint i = 0, run = 0; i < _text.size(); i++) {
		while (run + 1 < _styles.size() && _styles[run + 1].start <= i)
			run++;

		runs.push_back(run);
		fonts.push_back(runFonts[run]);
		int width = TextXtra::isLineBreak(_text[i]) ? 0 : widthFonts[run]->getCharWidth(getDrawnChar(_text[i], _styles[run])) + _styles[run].charSpacing;
		int exactKerning = 0;
		if (_settings[TextXtra::kKerning] && i + 1 < _text.size()) {
			const int threshold = _settings[TextXtra::kKerningThreshold];
			if (g_director->getVersion() >= 1100) {
				// Only the sum is rounded. Director 11.5 kerns large characters twice
				const int passes = (_styles[run].size > threshold) + (g_director->getVersion() >= 1150 && _styles[run].size >= threshold);
				exactKerning = passes * widthFonts[run]->getExactKerningOffset(_text[i], _text[i + 1]);
			} else if (_styles[run].size >= threshold && (run + 1 == _styles.size() || _styles[run + 1].start > i + 1 || isKernedWith(_styles[run], _styles[run + 1]))) {
				width += (widthFonts[run]->getExactKerningOffset(_text[i], _text[i + 1]) + 0x8000) >> 16;
			}
		}

		widths.push_back(width);
		kerning.push_back(exactKerning);
	}

	Common::Array<TextXtra::Line> lines;
	const bool isDirector110 = g_director->getVersion() >= 1100 && g_director->getVersion() < 1150;
	int bottom = 0;
	uint paragraph = 0;
	bool isFirst = true;	// In its paragraph
	for (uint i = 0; i <= _text.size();) {
		const TextXtra::ParagraphStyle &format = _paragraphs[MIN(paragraph, _paragraphs.size() - 1)];
		const int left = format.leftIndent + (isFirst ? format.firstIndent : 0), right = _initialRect.width() - format.rightIndent;
		TextXtra::Line line;
		line.start = i;

		// The lines are broken after the last space which fits, spaces may be outside.
		// Before Director 11 a tab stays with the word behind it
		const bool keepsTabs = g_director->getVersion() < 1100;
		bool isBehindTab = false;
		uint next = i, lastSpace = i;
		int unkerned = left, exactKerning = 0, x = left;
		for (; next < _text.size() && !TextXtra::isLineBreak(_text[next]); next++) {
			line.positions.push_back(x);

			if (_text[next] == '\t') {
				int width = 0, decimalWidth = -1;
				for (uint j = next + 1; j < _text.size() && _text[j] != '\t' && !TextXtra::isLineBreak(_text[j]); j++) {
					if (_text[j] == '.' && decimalWidth < 0)
						decimalWidth = width;
					width += widths[j];
				}

				// Director 11.0 forgets the fraction of the kerning here
				const int start = isDirector110 ? x : unkerned + (exactKerning >> 16);
				const int stop = getTabPosition(format, start, left, right, width, decimalWidth < 0 ? width : decimalWidth);

				// and moves the tab to the next line if there is no room
				if (isDirector110 && stop >= right && next > i) {
					line.positions.pop_back();
					lastSpace = next;
					break;
				}

				unkerned = isDirector110 ? stop : unkerned + stop - start;
				if (isDirector110)
					exactKerning = 0;
				x = unkerned + ((exactKerning + 0x8000) >> 16);
				isBehindTab = keepsTabs && next > i;
				lastSpace = isBehindTab ? next : next + 1;
				continue;
			}

			if (_wordWrap && _text[next] != ' ' && x + widths[next] >= right && next > i) {
				line.positions.pop_back();
				break;
			}

			unkerned += widths[next];
			exactKerning += kerning[next];
			x = unkerned + ((exactKerning + 0x8000) >> 16);
			if (_text[next] != ' ')
				isBehindTab = false;
			else if (!isBehindTab)
				lastSpace = next + 1;
		}

		const bool isLast = next == _text.size() || TextXtra::isLineBreak(_text[next]);
		if (!isLast && lastSpace > i)
			next = lastSpace;
		line.end = next;
		if (line.positions.size() > next - i)
			x = line.positions[next - i];
		line.positions.resize(next - i);
		line.positions.push_back(x);

		// The spaces at the end of a broken line don't count, except for centered lines since Director 11.5.
		// Those at the end of a paragraph do, except for right aligned ones since Director 11
		const uint16 version = g_director->getVersion();
		const bool countsSpaces = isLast ? format.alignment != TextXtra::kAlignRight || version < 1100 : format.alignment == TextXtra::kAlignCenter && version >= 1150;
		uint visible = next;
		while (visible > i && _text[visible - 1] == ' ' && !countsSpaces)
			visible--;

		int space = right - line.positions[visible - i];
		if (format.alignment != TextXtra::kAlignRight || version < 1100)
			space = MAX(space, 0);

		if (format.alignment == TextXtra::kAlignFull && !isLast) {
			int spaces = 0, count = 0;
			for (uint j = i; j < visible; j++)
				spaces += _text[j] == ' ';
			for (uint j = i; j <= next; j++) {
				line.positions[j - i] += spaces ? (int)((int64)space * 65536 / spaces * count >> 16) : 0;	// Rounds like Director
				count += j < visible && _text[j] == ' ';
			}
		} else if (format.alignment == TextXtra::kAlignCenter || format.alignment == TextXtra::kAlignRight) {
			for (auto &it : line.positions)
				it += format.alignment == TextXtra::kAlignRight ? space : space / 2;
			for (uint j = visible; !countsSpaces && version >= 1100 && format.alignment == TextXtra::kAlignRight && j <= next; j++)
				line.positions[j - i] = MIN(line.positions[j - i], MAX(right, line.positions[visible - i]));
		}

		int ascent = 0, descent = 0;
		int descent3D = -1;
		int minHeight = 0;
		for (uint j = i; j < MAX(next, i + 1); j++) {
			int a, d, d3D;
			const uint run = j < _text.size() ? runs[j] : _styles.size() - 1;
			getFontMetrics(_styles[run], a, d, d3D);

			if (isDirector110 && j < next) {
				const Common::Rect box = runFonts[run]->getBoundingBox(getDrawnChar(_text[j], _styles[run]));
				if (!box.isEmpty()) {
					a = MAX(a, runFonts[run]->getFontAscent() - box.top);
					d = MAX(d, box.bottom - runFonts[run]->getFontAscent());
				}
			}

			minHeight = MAX(minHeight, _styles[run].size + 1);
			const int shift = getBaselineShift(_styles[run]);
			ascent = MAX(ascent, a - MIN(shift, 0));
			descent = MAX(descent, d + MAX(shift, 0));
			descent3D = MAX(descent3D, d3D + MAX(shift, 0));
		}

		// shortcut: the caret of wrapped lines is not moved down, visible only for some small sizes
		if (isDirector110 && isLast)
			descent = MAX(descent, minHeight - ascent);
		line.top = bottom;

		// An empty last line has only its own height. The one of an empty text is
		// like others in Director 11.0, before that it has the space above
		const bool isEnd = next == _text.size() && isLast;
		const bool isEmptyEnd = isEnd && i == next && (i || !isDirector110);
		if (isFirst && (!isEmptyEnd || (!i && g_director->getVersion() < 1100)))
			bottom += format.topSpacing;

		bottom += format.lineHeight && !isEmptyEnd ? format.lineHeight : ascent + descent;
		line.baseline = bottom - descent;
		line.baseline3D = bottom - descent3D;
		if (isEnd ? isDirector110 && !isEmptyEnd : isLast)
			bottom += format.bottomSpacing;
		line.bottom = bottom;
		lines.push_back(line);

		if (isEnd)
			break;

		i = next + isLast;
		paragraph += isLast;
		isFirst = isLast;
	}

	return lines;
}

int TextXtraCastMember::getTextHeight() const {
	Common::Array<const Graphics::Font *> fonts;
	return getLines(fonts, false).back().bottom;
}

// Characters and lines are counted from 1
static uint findLine(const Common::Array<TextXtra::Line> &lines, uint position) {
	uint line = 0;
	while (line + 1 < lines.size() && lines[line + 1].start <= position)
		line++;
	return line;
}

Common::Point TextXtraCastMember::getCharLocation(int position) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	const uint i = CLIP<int>(position - 1, 0, _text.size());
	const uint line = findLine(lines, i);
	int bottom = lines[line].bottom;

	// Director 11.5 does not count the space below the paragraph
	if (g_director->getVersion() >= 1150 && lines[line].end < _text.size() && TextXtra::isLineBreak(_text[lines[line].end]))
		bottom -= _paragraphs[MIN<uint>(getParagraph(lines[line].start), _paragraphs.size() - 1)].bottomSpacing;

	return Common::Point(lines[line].positions[i - lines[line].start], bottom - 1);
}

int TextXtraCastMember::getCharAt(const Common::Point &location) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	const int version = g_director->getVersion();
	uint line = 0;
	while (line < lines.size() && lines[line].bottom + (version >= 1100 && version < 1150) <= location.y)
		line++;

	if (line == lines.size()) {
		if (version < 1100)
			return _text.size() + 1;

		line--;
	}

	if (location.y < 0)
		return 1;
	if (version >= 1150 && lines[line].start == lines[line].end)
		return lines[line].start + 2;

	uint i = 0;
	while (i + 1 < lines[line].positions.size() && lines[line].positions[i + 1] <= location.x)
		i++;

	return lines[line].start + i + 1;
}

int TextXtraCastMember::getLineLocation(int number) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	return number < 1 ? 0 : lines[MIN<uint>(number, lines.size()) - 1].bottom;
}

int TextXtraCastMember::getLineAt(int y) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	uint line = 0;
	while (line + 1 < lines.size() && lines[line].bottom < y)
		line++;
	return line + 1;
}

uint TextXtraCastMember::findStyle(uint position) const {
	uint i = 0;
	while (i + 1 < _styles.size() && _styles[i + 1].start <= position)
		i++;
	return i;
}

int TextXtraCastMember::findLink(uint position) const {
	for (uint i = 0; i < _links.size(); i++)
		if (_links[i].start <= position && position < _links[i].end)
			return i;
	return -1;
}

TextXtra::StyleRun TextXtraCastMember::getDrawnStyle(uint position) const {
	TextXtra::StyleRun style = _styles[findStyle(position)];
	const int link = _settings[TextXtra::kHypertextStyles] ? findLink(position) : -1;
	if (link >= 0) {
		const int state = _links[link].state;
		style.slant |= Graphics::kMacFontUnderline;
		style.color[0] = state == TextXtra::kLinkNormal ? 0 : 0xe0e0;
		style.color[1] = 0;
		style.color[2] = state == TextXtra::kLinkActive ? 0 : 0xe0e0;
	}

	return style;
}

int TextXtraCastMember::getLinkAt(const Common::Point &location) {
	return findLink(getCharAt(location) - 1);
}

void TextXtraCastMember::setLinkState(int link, int state) {
	if (link >= 0 && link < (int)_links.size() && _links[link].state != state) {
		_links[link].state = state;
		setModified(true);
	}
}

int TextXtraCastMember::getPartAt(const Common::Point &location, PointPart part) {
	if (part == kPointHyperlink)
		return getLinkAt(location) >= 0;
	const int position = getCharAt(location);
	if (part == kPointChar)
		return position;

	int result = part != kPointWord;
	for (int i = 0; i < MIN<int>(position, _text.size()); i++) {
		if (part == kPointWord)
			result += !Common::isSpace(_text[i]) && (!i || Common::isSpace(_text[i - 1]));
		else if (i + 1 < position)
			result += part == kPointItem ? _text[i] == (uint32)g_lingo->_itemDelimiter : TextXtra::isLineBreak(_text[i]);
	}

	return result;
}

Common::Point TextXtra::getTextLocation(Channel *channel, const Common::Point &location) {
	const Common::Rect bbox = channel->getBbox();
	if (!channel->_sprite->isDistorted())
		return location - Common::Point(bbox.left, bbox.top);

	double quad[8], u, v;
	channel->_sprite->getQuad(quad);
	if (!getPlaceInQuad(quad, location.x, location.y, u, v))
		return Common::Point(-1, -1);
	const Common::Rect rect = channel->_sprite->_cast->getInitialRect();
	return Common::Point((int16)(u * rect.width()), (int16)(v * rect.height()));
}

static void clickHyperlink(uint16 spriteId, const Common::Point &location, bool isDown) {
	Channel *channel = spriteId ? g_director->getCurrentMovie()->getScore()->getChannelById(spriteId) : nullptr;
	TextXtraCastMember *member = channel ? dynamic_cast<TextXtraCastMember *>(channel->_sprite->_cast) : nullptr;
	if (!member || member->_links.empty())
		return;

	const Common::Point point = TextXtra::getTextLocation(channel, location);
	const Common::Rect rect = member->getInitialRect();
	const int link = Common::Rect(rect.width(), rect.height()).contains(point) ? member->getLinkAt(point + Common::Point(0, member->getScrollTop())) : -1;
	if (isDown) {
		member->_pressedLink = link;
		member->setLinkState(link, TextXtra::kLinkActive);
		return;
	}

	const int pressed = member->_pressedLink;
	member->_pressedLink = -1;
	member->setLinkState(pressed, TextXtra::kLinkNormal);
	if (link < 0 || link != pressed)
		return;

	Datum range;
	range.type = ARRAY;
	range.u.farr = new FArray;
	range.u.farr->arr.push_back((int)member->_links[link].start + 1);
	range.u.farr->arr.push_back((int)member->_links[link].end);

	g_lingo->push((int)spriteId);
	g_lingo->push(makeSymbol("hyperlinkClicked"));
	g_lingo->push(member->_links[link].data);
	g_lingo->push(range);
	g_lingo->push(0);	// Without a result
	LB::b_sendSprite(4);
}

static TextXtraCastMember *getTextMember(Channel *channel) {
	TextXtraCastMember *member = channel ? dynamic_cast<TextXtraCastMember *>(channel->_sprite->_cast) : nullptr;
	return member && !member->is3D() ? member : nullptr;
}

enum {
	kScrollBarWidth = 16,
	kCaretBlinkTime = 530	// In milliseconds
};

static bool canUseKeys(Channel *channel) {
	if (!channel || !channel->_sprite->_cast)
		return false;
	if (getTextMember(channel) || channel->_sprite->_cast->_type == kCastText)
		return channel->_sprite->getEditable();
#ifdef USE_DIRECTOR_3D
	return dynamic_cast<Shockwave3DXtraCastMember *>(channel->_sprite->_cast) != nullptr;
#else
	return false;
#endif
}

void TextXtra::setKeyboardFocus(int spriteId, bool isAllSelected) {
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	Channel *channel = spriteId > 0 ? score->getChannelById(spriteId) : nullptr;
	if (spriteId == movie->_keyboardFocusSprite || (spriteId > 0 && !canUseKeys(channel)))
		return;

	TextXtraCastMember *last = movie->_keyboardFocusSprite > 0 ? getTextMember(score->getChannelById(movie->_keyboardFocusSprite)) : nullptr;
	if (last)
		last->setModified(true);
	movie->_keyboardFocusSprite = MAX(spriteId, -1);

	const bool isField = channel && channel->_sprite->_cast->_type == kCastText;

	// The one of a text member is made when it is drawn
	g_director->_wm->setActiveWidget(isField ? channel->_widget : nullptr);

	if (TextXtraCastMember *member = getTextMember(channel)) {
		if (isAllSelected) {
			member->load();
			member->setSelection(0, member->_text.size());
		}

		member->setModified(true);
	}

	if (channel) {
		movie->_currentKeyDownCastID = channel->_sprite->_castId;
		movie->_currentKeyDownSpriteScriptID = channel->_sprite->_scriptId;
	}
}

int TextXtra::getKeyboardFocus() {
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	if (!movie->_keyboardFocusSprite)
		return 0;

	// Fields get it from the window manager
	const uint16 active = score->getSpriteIDOfActiveWidget();
	Channel *channel = active ? score->getChannelById(active) : nullptr;
	if (channel && channel->_sprite->_cast && channel->_sprite->_cast->_type == kCastText)
		return movie->_keyboardFocusSprite = active;

	if (movie->_keyboardFocusSprite > 0 && canUseKeys(score->getChannelById(movie->_keyboardFocusSprite)))
		return movie->_keyboardFocusSprite;

	for (uint i = 1; i < score->_channels.size(); i++) {
		if (canUseKeys(score->_channels[i])) {
			setKeyboardFocus(i, true);
			return i;
		}
	}

	setKeyboardFocus(-1, false);

	return -1;
}

void TextXtra::handleMouse(uint16 spriteId, const Common::Point &location, bool isDown) {
	Movie *movie = g_director->getCurrentMovie();
	Channel *channel = spriteId ? movie->getScore()->getChannelById(spriteId) : nullptr;
	TextXtraCastMember *member = getTextMember(channel);
	if (isDown) {
		setKeyboardFocus(spriteId ? spriteId : movie->_keyboardFocusSprite, false);
		if (member) {
			const bool isDoubleClick = movie->_lastClickTime - movie->_lastClickTime2 <= 25;	// See kTheDoubleClick
			member->clickText(getTextLocation(channel, location), channel->_sprite->getEditable(), isDoubleClick, g_director->_keyFlags & Common::KBD_SHIFT);
		}
	} else if (member) {
		member->releaseMouse();
	}

	clickHyperlink(spriteId, location, isDown);
}

void TextXtra::dragMouse(uint16 spriteId, const Common::Point &location) {
	Channel *channel = spriteId ? g_director->getCurrentMovie()->getScore()->getChannelById(spriteId) : nullptr;
	if (TextXtraCastMember *member = getTextMember(channel))
		member->dragText(getTextLocation(channel, location));
}

// The index of the style which begins there
uint TextXtraCastMember::splitStyle(uint position) {
	const uint i = findStyle(position);
	if (_styles[i].start == position)
		return i;
	TextXtra::StyleRun style = _styles[i];
	style.start = position;
	_styles.insert_at(i + 1, style);
	return i + 1;
}

void TextXtraCastMember::replaceText(uint start, uint end, const Common::U32String &text, bool useDefaultStyle) {
	load();
	start = MIN<uint>(start, _text.size());
	end = CLIP<uint>(end, start, _text.size());
	TextXtra::StyleRun style = _styles[findStyle(end > start || !start ? start : start - 1)];
	if (useDefaultStyle && start)
		style = _appendedStyle;
	style.start = start;

	Common::Array<TextXtra::StyleRun> styles;
	if (start) {
		const uint last = findStyle(start - 1);
		for (uint i = 0; i <= last; i++)
			styles.push_back(_styles[i]);
	}

	if (!text.empty() || (!start && end == _text.size()))
		styles.push_back(style);
	for (uint i = end < _text.size() ? findStyle(end) : _styles.size(); i < _styles.size(); i++) {
		styles.push_back(_styles[i]);
		styles.back().start = MAX(_styles[i].start, end) - end + start + text.size();
	}

	_styles = styles;

	// Text at the start or end of a link does not belong to it
	Common::Array<TextXtra::Link> links;
	for (auto link : _links) {
		if (link.start >= start)
			link.start = MAX(link.start, end) - end + start + text.size();
		if (link.end > end)
			link.end = link.end - end + start + text.size();
		else if (link.end > start)
			link.end = start;
		if (link.start < link.end)
			links.push_back(link);
	}

	_links = links;
	_pressedLink = -1;

	// The format of a paragraph is that of its first character
	const uint first = getParagraph(start), last = getParagraph(end);
	const bool isAtStart = !start || TextXtra::isLineBreak(_text[start - 1]);
	const TextXtra::ParagraphStyle format = _paragraphs[first], nextFormat = _paragraphs[last];
	Common::Array<TextXtra::ParagraphStyle> paragraphs;
	for (uint i = 0; i < first; i++)
		paragraphs.push_back(_paragraphs[i]);

	paragraphs.push_back(isAtStart && text.empty() ? nextFormat : format);
	for (uint i = 0; i < text.size(); i++)
		if (TextXtra::isLineBreak(text[i]))
			paragraphs.push_back(i + 1 == text.size() && end < _text.size() ? nextFormat : format);
	for (uint i = last + 1; i < _paragraphs.size(); i++)
		paragraphs.push_back(_paragraphs[i]);
	_paragraphs = paragraphs;

	_text = _text.substr(0, start) + text + _text.substr(end);
	_selectionStart = _selectionEnd = _caret = start + text.size();
	mergeStyles();
	setTextModified();
}

void TextXtraCastMember::mergeStyles() {
	for (uint i = _styles.size() - 1; i > 0; i--)
		if (_styles[i].isSame(_styles[i - 1]))
			_styles.remove_at(i);
}

static int TextXtra::ParagraphStyle::*findParagraphNumber(const Common::String &propName) {
	static const struct {
		const char *name;
		int TextXtra::ParagraphStyle::*value;
	} numbers[] = {
		{ "topSpacing", &TextXtra::ParagraphStyle::topSpacing },
		{ "bottomSpacing", &TextXtra::ParagraphStyle::bottomSpacing },
		{ "firstIndent", &TextXtra::ParagraphStyle::firstIndent },
		{ "leftIndent", &TextXtra::ParagraphStyle::leftIndent },
		{ "rightIndent", &TextXtra::ParagraphStyle::rightIndent },
		{ "fixedLineSpace", &TextXtra::ParagraphStyle::lineHeight }
	};

	for (auto &it : numbers)
		if (propName.equalsIgnoreCase(it.name))
			return it.value;

	return nullptr;
}

static const char *const linkStateNames[] = { "normal", "Active", "Visited" };

static const char *const tabTypeNames[] = { "none", "left", "center", "right", "Decimal" };

static bool parseTabs(const Datum &value, Common::Array<TextXtra::Tab> &tabs) {
	if (value.type != ARRAY)
		return false;

	for (auto &it : value.u.farr->arr) {
		if (it.type != PARRAY)
			return false;

		TextXtra::Tab tab;
		for (auto &cell : it.u.parr->arr) {
			const Common::String name = cell.p.asString();
			if (name.equalsIgnoreCase("position") && cell.v.isNumeric())
				tab.position = cell.v.asInt();
			for (int i = 1; i < ARRAYSIZE(tabTypeNames); i++)
				if (name.equalsIgnoreCase("type") && cell.v.type == SYMBOL && cell.v.u.s->equalsIgnoreCase(tabTypeNames[i]))
					tab.type = i;
		}

		tabs.push_back(tab);
	}

	return true;
}

static Datum getTabs(const Common::Array<TextXtra::Tab> &tabs) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;

	for (auto &tab : tabs) {
		Datum item;
		item.type = PARRAY;
		item.u.parr = new PArray;
		item.u.parr->arr.push_back(PCell(makeSymbol("type"), makeSymbol(tabTypeNames[tab.type < ARRAYSIZE(tabTypeNames) ? tab.type : 0])));
		item.u.parr->arr.push_back(PCell(makeSymbol("position"), Datum(tab.position)));
		result.u.farr->arr.push_back(item);
	}

	return result;
}

// preRender and saveBitmap are only stored, as they do not change the look
static const struct {
	const char *name;
	int setting;
	int minimum, maximum;
} settingNames[] = {
	{ "editable",			TextXtra::kEditable,			0, 1 },
	{ "autoTab",			TextXtra::kAutoTab,				0, 1 },
	{ "scrollTop",			TextXtra::kScrollTop,			-0x8000, 0x7fff },
	{ "antiAlias",			TextXtra::kAntiAlias,			0, 1 },
	{ "antiAliasThreshold",	TextXtra::kAntiAliasThreshold,	0, 1000 },
	{ "kerning",			TextXtra::kKerning,				0, 1 },
	{ "kerningThreshold",	TextXtra::kKerningThreshold,	0, 1000 },
	{ "useHypertextStyles",	TextXtra::kHypertextStyles,		0, 1 },
	{ "centerRegPoint",		TextXtra::kCenterRegPoint,		0, 1 },
	{ "saveBitmap",			TextXtra::kSaveBitmap,			0, 1 }
};

static int findSetting(const Common::String &propName) {
	for (int i = 0; i < ARRAYSIZE(settingNames); i++)
		if (propName.equalsIgnoreCase(settingNames[i].name))
			return i;
	return -1;
}

static const char *const preRenderNames[] = { "none", "CopyInk", "OtherInk" };

static const struct {
	const char *name;
	int type;
} aliasNames[] = {
	{ "NoneAlias",					TextXtra::kAliasNone },
	{ "GrayscaleLargerThanAlias",	TextXtra::kAliasLargerThan },
	{ "AutoAlias",					TextXtra::kAliasAuto },
	{ "GrayscaleAllAlias",			TextXtra::kAliasGrayscale },
	{ "SubpixelAllAlias",			TextXtra::kAliasSubpixel }	// Looks like GrayscaleAllAlias
};

bool TextXtraCastMember::isStyleProp(const Common::String &propName) {
	for (const char *name : { "font", "fontSize", "fontStyle", "color", "charSpacing", "alignment", "tabs", "tabCount", "hyperlink", "hyperlinkRange", "hyperlinkState" })
		if (propName.equalsIgnoreCase(name))
			return true;
	return findParagraphNumber(propName);
}

Datum TextXtraCastMember::getStyleProp(uint start, uint end, const Common::String &propName) const {
	const TextXtra::StyleRun &style = _styles[findStyle(start)];
	if (propName.equalsIgnoreCase("font"))
		return style.font;
	if (propName.equalsIgnoreCase("fontSize"))
		return style.size;
	if (propName.equalsIgnoreCase("fontStyle"))
		return getStyleNames(style.slant);
	if (propName.equalsIgnoreCase("color"))
		return Datum(new ColorObject(style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8));
	if (propName.equalsIgnoreCase("foreColor"))
		return g_director->findColorIndex(style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8);
	if (propName.equalsIgnoreCase("charSpacing"))
		return style.charSpacing;

	const int link = findLink(start);
	if (propName.equalsIgnoreCase("hyperlink"))
		return link < 0 ? Common::String() : _links[link].data;
	if (propName.equalsIgnoreCase("hyperlinkState"))
		return makeSymbol(linkStateNames[link < 0 ? 0 : _links[link].state]);

	if (propName.equalsIgnoreCase("hyperlinkRange")) {
		Datum range;
		range.type = ARRAY;
		range.u.farr = new FArray;
		range.u.farr->arr.push_back(link < 0 ? 0 : (int)_links[link].start + 1);
		range.u.farr->arr.push_back(link < 0 ? 0 : (int)_links[link].end);
		return range;
	}

	const uint paragraph = getParagraph(start);
	const TextXtra::ParagraphStyle &format = _paragraphs[paragraph];
	if (propName.equalsIgnoreCase("alignment"))
		return makeSymbol(alignmentNames[format.alignment]);
	if (propName.equalsIgnoreCase("tabs"))
		return getTabs(format.tabs);
	if (propName.equalsIgnoreCase("tabCount"))
		return (int)format.tabs.size();

	if (int TextXtra::ParagraphStyle::*number = findParagraphNumber(propName)) {
		// Only this one tells that the paragraphs are different
		for (uint i = paragraph + 1; end > start && number == &TextXtra::ParagraphStyle::lineHeight && i <= getParagraph(end - 1); i++)
			if (_paragraphs[i].lineHeight != format.lineHeight)
				return 0;

		return format.*number;
	}

	g_lingo->lingoError("Property not found");

	return Datum();
}

// Since Director 11 the size 0 is the default size
static int getFontSizeToSet(int size) {
	return !size && g_director->getVersion() >= 1100 ? 12 : size;
}

void TextXtraCastMember::setStyleProp(uint start, uint end, const Common::String &propName, const Datum &value) {
	if (propName.equalsIgnoreCase("foreColor")) {
		if (!value.isNumeric())
			g_lingo->lingoError("Property not found");
		else
			setStyleProp(start, end, "color", Datum(new ColorObject((byte)value.asInt())));

		return;
	}

	end = MIN<uint>(end, _text.size());
	const bool isWhole = !start && end == _text.size();
	if (start >= end && !isWhole)
		return;

	if (propName.equalsIgnoreCase("hyperlink") && value.type == STRING) {
		// It replaces all links it touches, also outside of the part
		TextXtra::Link link = { start, end, value.asString(), TextXtra::kLinkNormal };
		Common::Array<TextXtra::Link> links;
		uint index = 0;
		for (auto &it : _links) {
			if (it.end <= start || it.start >= end) {
				links.push_back(it);
				index += it.end <= start;
			} else {
				link.start = MIN(link.start, it.start);
				link.end = MAX(link.end, it.end);
			}
		}

		if (!link.data.empty() && link.start < link.end)
			links.insert_at(index, link);
		_links = links;
		_pressedLink = -1;
		setTextModified();
		return;
	}

	if (propName.equalsIgnoreCase("hyperlinkState") && value.type == SYMBOL) {
		int state = 0;
		for (int i = 0; i < ARRAYSIZE(linkStateNames); i++)
			if (value.u.s->equalsIgnoreCase(linkStateNames[i]))
				state = i;
		for (uint i = 0; i < _links.size(); i++)
			if (_links[i].end > start && _links[i].start < end)
				setLinkState(i, state);

		return;
	}

	const int number = value.isNumeric() ? (int)floor(value.asFloat() + 0.5) : 0;
	TextXtra::ParagraphStyle format;
	int TextXtra::ParagraphStyle::*field = value.isNumeric() ? findParagraphNumber(propName) : nullptr;

	const bool isAlignment = propName.equalsIgnoreCase("alignment") && value.type == SYMBOL;
	const bool isTabs = propName.equalsIgnoreCase("tabs") && parseTabs(value, format.tabs);
	if (field || isAlignment || isTabs) {
		for (int i = 0; isAlignment && i < ARRAYSIZE(alignmentNames); i++)
			if (value.u.s->equalsIgnoreCase(alignmentNames[i]))
				format.alignment = i;

		const bool isPositive = field == &TextXtra::ParagraphStyle::leftIndent || field == &TextXtra::ParagraphStyle::rightIndent || field == &TextXtra::ParagraphStyle::lineHeight;
		for (uint i = getParagraph(start); i <= getParagraph(isWhole ? end : end - 1); i++) {
			if (field)
				_paragraphs[i].*field = isPositive ? MAX(number, 0) : number;
			else if (isAlignment)
				_paragraphs[i].alignment = format.alignment;
			else
				_paragraphs[i].tabs = format.tabs;
		}

		setTextModified();
		return;
	}

	TextXtra::StyleRun style;
	const bool isFont = propName.equalsIgnoreCase("font") && value.type == STRING, isSize = propName.equalsIgnoreCase("fontSize") && value.isNumeric();
	const bool isStyle = propName.equalsIgnoreCase("fontStyle") && value.type == ARRAY, isColor = propName.equalsIgnoreCase("color") && LingoValues::toColor(value);
	const bool isSpacing = propName.equalsIgnoreCase("charSpacing") && value.isNumeric();
	if (isStyle) {
		style.slant = parseStyleNames(*value.u.farr);
	} else if (isColor) {
		byte rgb[3];
		LingoValues::toColor(value)->getRGB(rgb[0], rgb[1], rgb[2]);
		for (int i = 0; i < 3; i++)
			style.color[i] = rgb[i] * 0x101;
	} else if (!isFont && !isSize && !isSpacing) {
		g_lingo->lingoError("Property not found");
		return;
	}

	const uint first = splitStyle(start), last = end < _text.size() ? splitStyle(end) : _styles.size();
	for (uint i = first; i < last; i++) {
		if (isFont)
			_styles[i].font = getUsedFont(value.asString());
		else if (isSize)
			_styles[i].size = getFontSizeToSet(number);
		else if (isSpacing)
			_styles[i].charSpacing = number;
		else if (isStyle)
			_styles[i].slant = style.slant;
		else
			for (int j = 0; j < 3; j++)
				_styles[i].color[j] = style.color[j];
	}

	mergeStyles();
	setTextModified();
}

void TextXtraCastMember::setTextModified() {
	if (_settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust)
		_initialRect.setHeight(MIN(getTextHeight(), 0x7fff));
	centerRegPoint();
#ifdef USE_DIRECTOR_3D
	_isNew3DText = true;
#endif

	// Sprites which are not stretched follow
	const Common::Rect rect = getInitialRect();
	if (rect != _spriteRect && !_is3D && g_director->getCurrentMovie()) {
		for (auto &channel : g_director->getCurrentMovie()->getScore()->_channels) {
			if (channel->_sprite->_cast != this || channel->_sprite->_width != _spriteRect.width() || channel->_sprite->_height != _spriteRect.height())
				continue;

			channel->_sprite->_width = rect.width();
			channel->_sprite->_height = rect.height();
			channel->setDirty();
		}
	}

	_spriteRect = rect;
	setModified(true);
}

#ifdef USE_DIRECTOR_3D
Common::Array<W3DGlyph> TextXtraCastMember::getGlyphs() {
	load();

	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, true);
	Common::Array<W3DGlyph> result;

	for (auto &line : lines) {
		for (uint i = line.start; i < line.end; i++) {
			W3DGlyph glyph;
			const TextXtra::StyleRun &style = _styles[findStyle(i)];
			const Common::u32char_type_t c = getDrawnChar(_text[i], style);
			glyph.position = Math::Vector2d(line.positions[i - line.start], lines.back().bottom - line.baseline3D - getBaselineShift(style));
			if (c >= ' ' && !fonts[i]->getGlyphOutline(c, glyph.outline))
				warning("TextXtraCastMember::getGlyphs(): No outline for character %d", _text[i]);

			result.push_back(glyph);
		}
	}

	return result;
}
#endif

static void scrollMember(void (TextXtraCastMember::*scroll)(int)) {
	const Datum count = g_lingo->pop();
	if (count.isNumeric())
		(static_cast<TextXtraCastMember *>(g_lingo->_state->me.u.obj)->*scroll)(count.asInt());
	else
		g_lingo->lingoError("Integer expected");
	g_lingo->pushVoid();
}

static void m_scrollByLine(int nargs) {
	scrollMember(&TextXtraCastMember::scrollByLine);
}

static void m_scrollByPage(int nargs) {
	scrollMember(&TextXtraCastMember::scrollByPage);
}

#ifdef USE_DIRECTOR_3D
// member.extrude3D(member("3D")) returns the new model resource
static void m_extrude3D(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	TextXtraCastMember *text = static_cast<TextXtraCastMember *>(g_lingo->_state->me.u.obj);
	Shockwave3DXtraCastMember *world = nargs && args[0].isCastRef() ? Shockwave3DXtraCastMember::from(g_director->getCurrentMovie()->getCastMember(*args[0].u.cast)) : nullptr;
	W3DModelResource extruder;
	extruder.glyphs = text->getGlyphs();

	if (!world || extruder.glyphs.empty()) {
		g_lingo->lingoError("Cast member not found");
		g_lingo->pushVoid();
		return;
	}

	world->load();
	g_lingo->push(Shockwave3DObject::createExtruder(world->_world, extruder));
}

static void m_resetWorld(int nargs) {
	static_cast<TextXtraCastMember *>(g_lingo->_state->me.u.obj)->start3D();
	g_lingo->pushVoid();
}
#endif

static const MethodProto methods[] = {
#ifdef USE_DIRECTOR_3D
	{ "extrude3D",		m_extrude3D,	0, 1, 850 },
	{ "resetWorld",		m_resetWorld,	0, 0, 850 },
#endif
	{ "scrollByLine",	m_scrollByLine,	1, 1, 700 },
	{ "scrollByPage",	m_scrollByPage,	1, 1, 700 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol TextXtraCastMember::getMethod(const Common::String &methodName) {
	for (const MethodProto *p = methods; p->name; p++) {
		if (!methodName.equalsIgnoreCase(p->name) || g_director->getVersion() < p->version)
			continue;
#ifdef USE_DIRECTOR_3D
		if (p->func == m_resetWorld && !_is3D)
			continue;
#endif
		Symbol sym;
		sym.name = new Common::String(p->name);
		sym.type = HBLTIN;
		sym.nargs = p->minArgs;
		sym.maxArgs = p->maxArgs;
		sym.u.bltin = p->func;
		sym.target = this;

		return sym;
	}
#ifdef USE_DIRECTOR_3D
	if (Shockwave3DXtraCastMember *member3D = get3DMember())
		return member3D->getMethod(methodName);
#endif
	return CastMember::getMethod(methodName);
}

#ifdef USE_DIRECTOR_3D
static bool isExtruderProp(const Common::String &propName) {
	for (const char *name : { "displayFace", "bevelType", "bevelDepth", "tunnelDepth", "smoothness" })
		if (propName.equalsIgnoreCase(name))
			return true;
	return false;
}

bool TextXtraCastMember::hasSpriteProp(const Common::String &propName) {
	return _is3D && get3DMember()->hasSpriteProp(propName);
}

Datum TextXtraCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	return get3DMember()->getSpriteProp(spriteId, propName);
}

void TextXtraCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	get3DMember()->setSpriteProp(spriteId, propName, value);
}

Symbol TextXtraCastMember::getSpriteMethod(const Common::String &methodName) {
	return _is3D ? get3DMember()->getSpriteMethod(methodName) : Symbol();
}
#endif

void TextXtraCastMember::runEvents() {
#ifdef USE_DIRECTOR_3D
	if (_is3D) {
		if (_model3D.type != VOID)
			_member3D->runEvents();
		return;
	}
#endif
	Movie *movie = g_director->getCurrentMovie();
	const int focus = TextXtra::getKeyboardFocus();
	const bool hasCaret = focus > 0 && movie->getScore()->getChannelById(focus)->_sprite->_cast == this && _selectionStart == _selectionEnd;
	const bool isCaretShown = hasCaret && g_system->getMillis() / kCaretBlinkTime % 2 == 0;
	if (isCaretShown != _isCaretShown) {
		_isCaretShown = isCaretShown;
		setModified(true);
	}
}

Common::Rect TextXtraCastMember::getInitialRect() {
	Common::Rect rect = _initialRect;
	if (hasScrollBar())
		rect.right += kScrollBarWidth;
	return rect;
}

Common::Point TextXtraCastMember::getRegistrationOffset() {
	return Common::Point(_settings[TextXtra::kRegPointX], _settings[TextXtra::kRegPointY]);
}

Common::Point TextXtraCastMember::getRegistrationOffset(int16 width, int16 height) {
	const Common::Rect rect = getInitialRect();
	const Common::Point offset = getRegistrationOffset();
	return Common::Point(offset.x * width / MAX<int>(rect.width(), 1), offset.y * height / MAX<int>(rect.height(), 1));
}

Common::Rect TextXtraCastMember::getBbox(int16 currentWidth, int16 currentHeight) {
	// Text is not stretched, whatever the size of the sprite is
	const Common::Rect rect = getInitialRect();
	return _is3D ? CastMember::getBbox(currentWidth, currentHeight) : CastMember::getBbox(rect.width(), rect.height());
}

void TextXtraCastMember::centerRegPoint() {
	if (!_settings[TextXtra::kCenterRegPoint])
		return;
	const Common::Rect rect = getInitialRect();
	_settings[TextXtra::kRegPointX] = rect.width() / 2;
	_settings[TextXtra::kRegPointY] = rect.height() / 2;
}

Common::Rect TextXtraCastMember::getBbox() {
	const Common::Rect rect = getInitialRect();
	return getBbox(rect.width(), rect.height());
}

void TextXtraCastMember::setSelection(int start, int end) {
	_selectionStart = CLIP<int>(MIN(start, end), 0, _text.size());
	_selectionEnd = _caret = CLIP<int>(MAX(start, end), 0, _text.size());
	setModified(true);
}

void TextXtraCastMember::moveCaret(uint position, bool isExtended) {
	const uint anchor = !isExtended ? position : _caret == _selectionStart ? _selectionEnd : _selectionStart;
	setSelection(anchor, position);
	_caret = position;
	scrollToCaret();
}

// The place between two characters which is closest
uint TextXtraCastMember::getCaretAt(const Common::Point &location) {
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	if (location.y < 0)
		return 0;

	for (auto &line : lines) {
		if (location.y >= line.bottom)
			continue;

		// The end of a line without a line break is the start of the next one
		const uint end = line.end < _text.size() && !TextXtra::isLineBreak(_text[line.end]) ? line.end - 1 : line.end;
		uint i = line.start;
		while (i < end && (line.positions[i - line.start] + line.positions[i + 1 - line.start]) / 2 <= location.x)
			i++;
		return i;
	}

	return _text.size();
}

static bool isWordChar(uint32 c) {
	return c == '\'' || c == '-' || (c >= '0' && c <= '9') || (c >= 'A' && c != 0x201c && c != 0x201d);
}

void TextXtraCastMember::findWord(uint position, uint &start, uint &end) const {
	start = end = position;
	while (start && isWordChar(_text[start - 1]))
		start--;
	while (end < _text.size() && isWordChar(_text[end]))
		end++;
	if (start == end && end < _text.size())
		end++;
}

bool TextXtraCastMember::handleKey(const Common::KeyState &key) {
	const bool isExtended = key.flags & Common::KBD_SHIFT, isSelected = _selectionStart != _selectionEnd;

	if (key.flags & (Common::KBD_CTRL | Common::KBD_META)) {
		// shortcut: without undo, and pasted text has no styles
		switch (key.keycode) {
		case Common::KEYCODE_a:
			setSelection(0, _text.size());
			return true;

		case Common::KEYCODE_c:
		case Common::KEYCODE_x:
			if (isSelected)
				g_system->setTextInClipboard(_text.substr(_selectionStart, _selectionEnd - _selectionStart));
			if (isSelected && key.keycode == Common::KEYCODE_x)
				replaceText(_selectionStart, _selectionEnd, Common::U32String());
			break;

		case Common::KEYCODE_v: {
			// Line breaks are a single character
			const Common::U32String pasted = g_system->getTextFromClipboard();
			Common::U32String text;
			for (uint i = 0; i < pasted.size(); i++)
				if (pasted[i] != '\n' || !i || pasted[i - 1] != '\r')
					text += pasted[i] == '\n' ? (Common::u32char_type_t)'\r' : pasted[i];
			if (!text.empty())
				replaceText(_selectionStart, _selectionEnd, text);
			break;
		}

		default:
			return false;
		}

		scrollToCaret();

		return true;
	}

	switch (key.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_RIGHT: {
		// The end of a selection is left, not only the selection
		const bool isLeft = key.keycode == Common::KEYCODE_LEFT;
		const int position = isExtended ? _caret : isLeft ? _selectionStart : _selectionEnd;
		moveCaret(CLIP<int>(position + (isLeft ? -1 : 1), 0, _text.size()), isExtended);
		return true;
	}

	case Common::KEYCODE_UP:
	case Common::KEYCODE_DOWN: {
		const bool isUp = key.keycode == Common::KEYCODE_UP;
		const uint position = isExtended ? _caret : isUp ? _selectionStart : _selectionEnd;
		Common::Array<const Graphics::Font *> fonts;
		const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
		const uint line = findLine(lines, position);
		if (isUp ? !line : line + 1 == lines.size())
			moveCaret(isUp ? 0 : _text.size(), isExtended);
		else
			moveCaret(getCaretAt(Common::Point(lines[line].positions[position - lines[line].start], lines[isUp ? line - 1 : line + 1].top)), isExtended);

		return true;
	}

	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_DELETE: {
		const bool isBack = key.keycode == Common::KEYCODE_BACKSPACE;
		const uint start = !isSelected && isBack && _selectionStart ? _selectionStart - 1 : _selectionStart;
		const uint end = !isSelected && !isBack ? _selectionEnd + 1 : _selectionEnd;
		replaceText(start, end, Common::U32String());
		break;
	}

	case Common::KEYCODE_TAB:
		if (_settings[TextXtra::kAutoTab]) {
			// The next text which can be edited gets the keys
			Movie *movie = g_director->getCurrentMovie();
			const Common::Array<Channel *> &channels = movie->getScore()->_channels;
			for (uint i = 1; i < channels.size(); i++) {
				const uint next = (movie->_keyboardFocusSprite + i) % channels.size();
				CastMember *member = channels[next]->_sprite->_cast;
				if (!member || !channels[next]->_sprite->getEditable() || (member->_type != kCastText && !getTextMember(channels[next])))
					continue;

				TextXtra::setKeyboardFocus(next, true);
				break;
			}

			return true;
		}

		replaceText(_selectionStart, _selectionEnd, Common::U32String("\t"));
		break;

	case Common::KEYCODE_RETURN:
		replaceText(_selectionStart, _selectionEnd, Common::U32String("\r"));
		break;

	default:
		if (key.ascii < ' ' || key.ascii == 0x7f || key.ascii > 0xff)
			return false;

		replaceText(_selectionStart, _selectionEnd, Common::U32String((Common::u32char_type_t)key.ascii));
		break;
	}

	scrollToCaret();

	return true;
}

int TextXtraCastMember::getMaxScroll() const {
	return _settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust ? 0 : MAX(getTextHeight() - _initialRect.height(), 0);
}

int TextXtraCastMember::getScrollTop() const {
	return _is3D || !_settings[TextXtra::kScrollTop] ? 0 : CLIP<int>(_settings[TextXtra::kScrollTop], 0, getMaxScroll());
}

void TextXtraCastMember::setScrollTop(int top) {
	_settings[TextXtra::kScrollTop] = CLIP(top, 0, getMaxScroll());
	setModified(true);
}

// From an edge of the box to the edge of the line which should get there, or 0.
// Only an eighth of the box is searched on the other side.
int TextXtraCastMember::getLineDistance(int edge, bool isBottom, bool isInside) const {
	const int margin = _initialRect.height() / 8;
	Common::Array<const Graphics::Font *> fonts;
	int result = 0;
	for (auto &line : getLines(fonts, false)) {
		if (isBottom ? line.top < edge - margin : line.bottom > edge + margin)
			continue;

		const int distance = isBottom != isInside ? line.bottom - edge : edge - line.top;
		if (distance > (isInside ? (line.bottom - line.top) / 2 : 0) && (!result || distance < result))
			result = distance;
	}

	return result;
}

void TextXtraCastMember::scrollByLine(int count) {
	load();
	setScrollTop(_settings[TextXtra::kScrollTop]);

	for (; count; count += count < 0 ? 1 : -1) {
		const int top = _settings[TextXtra::kScrollTop];
		if (count < 0 ? !top : top == getMaxScroll())
			break;

		const int distance = getLineDistance(count < 0 ? top : top + _initialRect.height(), count > 0, false);
		setScrollTop(top + (distance ? distance : 16) * (count < 0 ? -1 : 1));
	}
}

void TextXtraCastMember::scrollByPage(int count) {
	load();
	setScrollTop(_settings[TextXtra::kScrollTop]);
	const int height = _initialRect.height();
	for (; count; count += count < 0 ? 1 : -1) {
		const int top = _settings[TextXtra::kScrollTop];
		if (count < 0 ? !top : top == getMaxScroll())
			break;

		// A line which is cut stays
		const int distance = height - getLineDistance(count < 0 ? top + height : top, count < 0, true);
		setScrollTop(top + distance * (count < 0 ? -1 : 1));
	}
}

void TextXtraCastMember::scrollToCaret() {
	if (_settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust)
		return;
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	const TextXtra::Line &line = lines[findLine(lines, _caret)];
	const int top = getScrollTop();
	setScrollTop(line.top < top ? line.top : MAX<int>(line.bottom - _initialRect.height(), top));
}

void TextXtraCastMember::clickText(const Common::Point &location, bool isEditable, bool isDoubleClick, bool isExtended) {
	load();
	_mouseMode = kMouseNone;

	if (hasScrollBar() && location.x >= _initialRect.width()) {
		const Common::Rect thumb = getThumb();
		if (location.y < kScrollBarWidth) {
			scrollByLine(-1);
		} else if (location.y >= _initialRect.height() - kScrollBarWidth) {
			scrollByLine(1);
		} else if (!thumb.isEmpty() && location.y >= thumb.top && location.y < thumb.bottom) {
			_mouseMode = kMouseThumb;
			_thumbOffset = location.y - thumb.top;
		} else if (!thumb.isEmpty()) {
			scrollByPage(location.y < thumb.top ? -1 : 1);
		}

		return;
	}

	if (!isEditable)
		return;

	const uint position = getCaretAt(location + Common::Point(0, getScrollTop()));
	_mouseMode = isDoubleClick ? kMouseSelectWords : kMouseSelect;

	if (isDoubleClick) {
		findWord(position, _dragStart, _dragEnd);
		setSelection(_dragStart, _dragEnd);
	} else {
		moveCaret(position, isExtended);
		_dragStart = _dragEnd = _caret == _selectionStart ? _selectionEnd : _selectionStart;
	}
}

void TextXtraCastMember::dragText(const Common::Point &location) {
	if (_mouseMode == kMouseThumb) {
		const int range = _initialRect.height() - 3 * kScrollBarWidth;
		setScrollTop((location.y - _thumbOffset - kScrollBarWidth) * getMaxScroll() / range);
	} else if (_mouseMode != kMouseNone) {
		uint start, end;
		start = end = getCaretAt(location + Common::Point(0, getScrollTop()));
		if (_mouseMode == kMouseSelectWords)
			findWord(start, start, end);

		setSelection(MIN(start, _dragStart), MAX(end, _dragEnd));
		_caret = start < _dragStart ? _selectionStart : _selectionEnd;
		scrollToCaret();
	}
}

void TextXtraCastMember::releaseMouse() {
	_mouseMode = kMouseNone;
}

Common::Rect TextXtraCastMember::getThumb() const {
	const int range = _initialRect.height() - 3 * kScrollBarWidth, maximum = getMaxScroll();
	if (range <= 0 || !maximum)
		return Common::Rect();
	const int left = _initialRect.width(), top = kScrollBarWidth + range * getScrollTop() / maximum;
	return Common::Rect(left, top, left + kScrollBarWidth, top + kScrollBarWidth);
}

void TextXtraCastMember::drawScrollBar(Graphics::ManagedSurface &surface) const {
	Graphics::MacWindowManager *wm = g_director->_wm;
	const uint32 light = wm->findBestColor(255, 255, 255), face = wm->findBestColor(192, 192, 192), dark = wm->findBestColor(128, 128, 128), black = wm->findBestColor(0, 0, 0);
	const int left = _initialRect.width(), right = left + kScrollBarWidth, bottom = _initialRect.height();
	surface.fillRect(Common::Rect(left, 0, right, bottom), wm->findBestColor(224, 224, 224));

	const int arrow = MIN<int>(kScrollBarWidth, bottom / 2);
	const Common::Rect buttons[3] = { Common::Rect(left, 0, right, arrow), Common::Rect(left, bottom - arrow, right, bottom), getThumb() };
	for (int i = 0; i < 3; i++) {
		const Common::Rect &button = buttons[i];
		if (button.isEmpty())
			continue;

		surface.fillRect(button, face);
		surface.hLine(button.left, button.top, button.right - 1, light);
		surface.vLine(button.left, button.top, button.bottom - 1, light);
		surface.hLine(button.left, button.bottom - 1, button.right - 1, dark);
		surface.vLine(button.right - 1, button.top, button.bottom - 1, dark);

		const int x = left + kScrollBarWidth / 2 - 1, y = (button.top + button.bottom) / 2;
		for (int j = 0; i < 2 && j < 4; j++)
			surface.hLine(x - j, i ? y + 1 - j : y - 2 + j, x + j, buttons[2].isEmpty() ? dark : black);
	}
}

void TextXtraCastMember::drawCaret(Graphics::ManagedSurface &surface) const {
	if (_selectionStart != _selectionEnd || !_isCaretShown)
		return;

	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	const TextXtra::Line &line = lines[findLine(lines, _caret)];

	// At the right border it would be outside
	const int x = MIN<int>(line.positions[_caret - line.start], _initialRect.width() - 1);
	surface.vLine(x, line.top, line.bottom - 1, g_director->_wm->_colorBlack);
}

bool TextXtraCastMember::hasProp(const Common::String &propName) {
#ifdef USE_DIRECTOR_3D
	if ((g_director->getVersion() >= 850 && (propName.equalsIgnoreCase("autoCameraPosition") || isExtruderProp(propName) || Shockwave3DXtraCastMember::isWorldProp(propName))) ||
			(_is3D && propName.equalsIgnoreCase("state")))
		return true;
#endif
	return propName.equalsIgnoreCase("boxType") || propName.equalsIgnoreCase("pageHeight") || isStyleProp(propName) || findSetting(propName) >= 0 || propName.equalsIgnoreCase("wordWrap") || propName.equalsIgnoreCase("preRender") || propName.equalsIgnoreCase("hyperlinks") ||
		propName.equalsIgnoreCase("bgColor") || propName.equalsIgnoreCase("html") || propName.equalsIgnoreCase("rtf") ||
		propName.equalsIgnoreCase("selection") || propName.equalsIgnoreCase("selectedText") ||
		propName.equalsIgnoreCase("regPoint") || propName.equalsIgnoreCase("picture") || propName.equalsIgnoreCase("alpha") || propName.equalsIgnoreCase("missingFonts") ||
		(g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image")) || CastMember::hasProp(propName) ||
		(g_director->getVersion() >= 1100 && propName.equalsIgnoreCase("antiAliasType")) || (g_director->getVersion() >= 1150 && propName.equalsIgnoreCase("hinting")) ||
		(g_director->getVersion() >= 850 && propName.equalsIgnoreCase("displayMode"));
}

Datum TextXtraCastMember::getProp(const Common::String &propName) {
	if (isStyleProp(propName)) {
		load();
		return getStyleProp(0, _text.size(), propName);
	}

	if (propName.equalsIgnoreCase("hyperlinks")) {
		Datum result;
		result.type = ARRAY;
		result.u.farr = new FArray;
		for (auto &link : _links)
			result.u.farr->arr.push_back(getStyleProp(link.start, link.end, "hyperlinkRange"));
		return result;
	}

	if (propName.equalsIgnoreCase("html") || propName.equalsIgnoreCase("rtf")) {
		load();
		return propName.equalsIgnoreCase("html") ? TextXtra::writeHTML(getDocument()) : TextXtra::writeRTF(getDocument());
	}

	if (propName.equalsIgnoreCase("bgColor") && !_is3D) {
		load();
		return Datum(new ColorObject(_bgColor[0], _bgColor[1], _bgColor[2]));
	}

	if (propName.equalsIgnoreCase("selection")) {
		load();
		Datum result;
		result.type = ARRAY;
		result.u.farr = new FArray;
		result.u.farr->arr.push_back((int)_selectionStart);
		result.u.farr->arr.push_back((int)_selectionEnd);
		return result;
	}

	if (propName.equalsIgnoreCase("selectedText")) {
		load();
		Datum result;
		result.type = CHUNKREF;
		result.u.cref = new ChunkReference(CastMemberID(_castId, _cast->_castLibID), kChunkChar, _selectionStart + 1, _selectionEnd, _selectionStart, _selectionEnd);
		return result;
	}

	if (propName.equalsIgnoreCase("regPoint")) {
		load();
		return Datum(getRegistrationOffset());
	}

	if (propName.equalsIgnoreCase("picture") || propName.equalsIgnoreCase("alpha"))
		return getPicture(propName.equalsIgnoreCase("alpha"));

	if (propName.equalsIgnoreCase("missingFonts")) {
		load();
		return getMissingFonts();
	}

	const int setting = findSetting(propName);
	if (setting >= 0)
		return settingNames[setting].setting == TextXtra::kAntiAlias ? _settings[TextXtra::kAntiAlias] != 0 : (int)_settings[settingNames[setting].setting];
	if (propName.equalsIgnoreCase("wordWrap"))
		return (int)_wordWrap;

	if (propName.equalsIgnoreCase("antiAliasType")) {
		for (auto &it : aliasNames)
			if (_settings[TextXtra::kAntiAlias] == it.type)
				return makeSymbol(it.name);

		return makeSymbol("GrayscaleAllAlias");
	}

	if (propName.equalsIgnoreCase("hinting"))
		return makeSymbol(_isHinted ? "auto" : "none");
	if (propName.equalsIgnoreCase("preRender"))
		return makeSymbol(preRenderNames[CLIP<int32>(_settings[TextXtra::kPreRender], 0, ARRAYSIZE(preRenderNames) - 1)]);
	if (propName.equalsIgnoreCase("boxType"))
		return makeSymbol(boxTypeNames[_settings[TextXtra::kBoxType]]);

	if (propName.equalsIgnoreCase("pageHeight")) {
		load();
		return Datum(_initialRect.height());
	}

	if (propName.equalsIgnoreCase("displayMode"))
		return makeSymbol(_is3D ? "mode3D" : "modeNormal");
#ifdef USE_DIRECTOR_3D
	if (propName.equalsIgnoreCase("autoCameraPosition")) {
		make3DMember();
		return Datum((int)_isAutoCamera);
	}

	if (isExtruderProp(propName)) {
		make3DMember();
		_extruder.type = kW3DResourceExtruder;
		return Shockwave3DObject(_member3D->_world, Shockwave3DObject::kModelResource, Common::SharedPtr<W3DItem>(new W3DModelResource(_extruder))).getProp(propName);
	}

	if (Shockwave3DXtraCastMember::isWorldProp(propName) || propName.equalsIgnoreCase("state"))
		return (_is3D ? get3DMember() : make3DMember())->getProp(propName);
#endif
	if (g_director->getVersion() < 800 || !propName.equalsIgnoreCase("image"))
		return CastMember::getProp(propName);

	// What the box shows
	Graphics::Surface *image = getRGBImage();
	Graphics::ManagedSurface shown(image->w, MAX<int>(_initialRect.height(), 1), image->format);
	shown.simpleBlitFrom(*image, Common::Rect(0, MIN<int>(getScrollTop(), image->h), image->w, MIN<int>(getScrollTop() + shown.h, image->h)), Common::Point(0, 0));
	const Datum result(new ImageObject(shown.rawSurface()));
	image->free();
	delete image;

	return result;
}

bool TextXtraCastMember::hasField(int field) {
	switch (field) {
	case kTheText:
	case kTheTextAlign:
	case kTheTextFont:
	case kTheTextSize:
	case kTheTextStyle:
	case kTheHeight:
	case kTheRect:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum TextXtraCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheBackColor:
	case kTheForeColor: {
		const Datum color = getProp(field == kTheBackColor ? "bgColor" : "color");
		byte r = 0, g = 0, b = 0;
		if (const ColorObject *rgb = LingoValues::toColor(color))
			rgb->getRGB(r, g, b);
		d = g_director->findColorIndex(r, g, b);
		break;
	}

	case kTheCastType:
	case kTheType:
		d = Common::String("text");
		d.type = SYMBOL;
		break;
	case kTheText:
		load();
		d = _text.encode(Common::kUtf8);
		break;

	case kTheHeight:
	case kTheRect: {
		// Not of the box, this is the pageHeight. Only the rect of fixed boxes is, since Director 11
		load();

		const bool isBox = _settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust ||
			(field == kTheRect && _settings[TextXtra::kBoxType] == TextXtra::kBoxFixed && g_director->getVersion() >= 1100);
		const int height = isBox ? _initialRect.height() : getTextHeight();
		if (field == kTheHeight)
			d = height;
		else
			d = Datum(Common::Rect(_initialRect.width(), height));
		break;
	}

	case kTheTextAlign:
		load();
		d = getStyleProp(0, 0, "alignment");
		break;

	case kTheTextFont:
		load();
		if (!_styles.empty())
			d = _styles[0].font;
		break;

	case kTheTextSize:
		load();
		if (!_styles.empty())
			d = _styles[0].size;
		break;

	case kTheTextStyle:
		load();
		d = getStyleNames(_styles.empty() ? 0 : _styles[0].slant);
		break;

	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

void TextXtraCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheBackColor:
	case kTheForeColor:
		setProp(field == kTheBackColor ? "bgColor" : "color", Datum(new ColorObject((byte)d.asInt())));
		break;

	case kTheText:
		load();
		_text = Common::U32String(d.asString(), Common::kUtf8);

		// The first style is that of the new text
		if (_styles.size() > 1)
			_styles.resize(1);
		_appendedStyle = _styles[0];
		_links.clear();
		_pressedLink = -1;

		// but the paragraphs are like the last one
		if (_paragraphs.size() > 1)
			_paragraphs[0] = _paragraphs.back();

		_paragraphs.resize(1);
		_paragraphs.resize(getParagraph(_text.size()) + 1, _paragraphs[0]);
		_selectionStart = _selectionEnd = _caret = _text.size();
		if (_settings[TextXtra::kBoxType] != TextXtra::kBoxAdjust && (_initialRect.height() > getTextHeight() || _settings[TextXtra::kScrollTop] > _initialRect.height()))
			_settings[TextXtra::kScrollTop] = 0;
		_loaded = true;
		break;

	case kTheTextAlign:
		if (d.type != SYMBOL) {
			g_lingo->lingoError("Symbol expected");
			return;
		}

		load();
		setStyleProp(0, _text.size(), "alignment", d);
		break;

	case kTheTextFont:
		load();
		for (auto &style : _styles)
			style.font = getUsedFont(d.asString());
		break;

	case kTheTextSize:
		load();
		for (auto &style : _styles)
			style.size = getFontSizeToSet((int)floor(d.asFloat() + 0.5));
		break;

	case kTheTextStyle: {
		if (d.type != ARRAY) {
			g_lingo->lingoError("Value out of range");
			return;
		}

		load();
		for (auto &style : _styles)
			style.slant = parseStyleNames(*d.u.farr);
		break;
	}

	case kTheWidth:
		load();
		_initialRect.setWidth(CLIP(d.asInt(), 1, 0x4000));
		break;

	case kTheRect:
		if (d.type != RECT) {
			g_lingo->lingoError("Rect expected");
			return;
		}

		load();

		// Only the width can be changed with it
		_initialRect.setWidth(CLIP(d.u.farr->arr[2].asInt() - d.u.farr->arr[0].asInt(), 1, 0x4000));
		break;

	case kTheHeight:
		if (_settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust)
			return;	// It follows the text

		load();
		_initialRect.setHeight(CLIP(d.asInt(), 1, 0x4000));
		break;

	default:
		CastMember::setField(field, d);
		return;
	}

	setTextModified();
}

void TextXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("displayMode")) {
		const bool is3D = value.type == SYMBOL && value.u.s->equalsIgnoreCase("mode3D");
		if (!is3D && !(value.type == SYMBOL && value.u.s->equalsIgnoreCase("modeNormal"))) {
			g_lingo->lingoError("Property not found");
			return;
		}

		load();
#ifdef USE_DIRECTOR_3D
		_is3D = is3D;
		if (_is3D)
			start3D();
		setModified(true);
#else
		if (is3D)
			warning("TextXtraCastMember::setProp(): No 3D mode, this build has neither TinyGL nor OpenGL");
#endif
		return;
	}

	if (propName.equalsIgnoreCase("pageHeight") || propName.equalsIgnoreCase("hyperlinks") || propName.equalsIgnoreCase("selectedText") ||
			propName.equalsIgnoreCase("picture") || propName.equalsIgnoreCase("alpha") || propName.equalsIgnoreCase("image") || propName.equalsIgnoreCase("missingFonts")) {
		g_lingo->lingoError("Cannot set this property");
		return;
	}

	if (propName.equalsIgnoreCase("regPoint")) {
		if (value.type != POINT) {
			g_lingo->lingoError("Point expected");
			return;
		}

		load();
		_settings[TextXtra::kRegPointX] = (int)floor(value.u.farr->arr[0].asFloat() + 0.5);
		_settings[TextXtra::kRegPointY] = (int)floor(value.u.farr->arr[1].asFloat() + 0.5);
		_settings[TextXtra::kCenterRegPoint] = 0;
		setTextModified();
		return;
	}

	if (propName.equalsIgnoreCase("bgColor") && LingoValues::toColor(value)) {
		load();
		LingoValues::toColor(value)->getRGB(_bgColor[0], _bgColor[1], _bgColor[2]);
#ifdef USE_DIRECTOR_3D
		if (_member3D)
			_member3D->setProp(propName, value);
#endif
		setModified(true);
		return;
	}
#ifdef USE_DIRECTOR_3D
	if (propName.equalsIgnoreCase("autoCameraPosition")) {
		make3DMember();
		_isAutoCamera = value.asInt() != 0;
		return;
	}

	if (isExtruderProp(propName)) {
		make3DMember();
		_extruder.type = kW3DResourceExtruder;

		Common::SharedPtr<W3DModelResource> changed(new W3DModelResource(_extruder));
		changed->glyphs.clear();
		Shockwave3DObject(_member3D->_world, Shockwave3DObject::kModelResource, changed).setProp(propName, value);
		_extruder = *changed;
		if (_is3D && _model3D.type == OBJECT)
			_model3D.u.obj->setProp(propName, value);
		return;
	}

	if (Shockwave3DXtraCastMember::isWorldProp(propName) && !CastMember::hasProp(propName)) {
		(_is3D ? get3DMember() : make3DMember())->setProp(propName, value, force);
		if (propName.equalsIgnoreCase("cameraPosition") || propName.equalsIgnoreCase("cameraRotation"))
			_isAutoCamera = false;
		if (!propName.equalsIgnoreCase("diffuseColor") || !LingoValues::toColor(value))
			return;
	}
#endif

	if (isStyleProp(propName) && !propName.equalsIgnoreCase("color")) {
		load();
		setStyleProp(0, _text.size(), propName, value);
		return;
	}

	if (propName.equalsIgnoreCase("selection")) {
		if (value.type != ARRAY || value.u.farr->arr.size() < 2) {
			g_lingo->lingoError("Value out of range");
		} else if (!value.u.farr->arr[0].isNumeric() || !value.u.farr->arr[1].isNumeric()) {
			g_lingo->lingoError("Integer expected");
		} else {
			load();
			setSelection(value.u.farr->arr[0].asInt(), value.u.farr->arr[1].asInt());
		}

		return;
	}

	const bool isHTML = propName.equalsIgnoreCase("html");
	if (isHTML || propName.equalsIgnoreCase("rtf")) {
		if (value.type != STRING) {
			g_lingo->lingoError("String expected");
			return;
		}

		load();
		TextXtra::Document document;
		const Common::U32String text(value.asString(), Common::kUtf8);
		if (isHTML)
			TextXtra::readHTML(text, document);
		else
			TextXtra::readRTF(text, document);

		setDocument(document);
		setTextModified();
		return;
	}

	if (hasProp(propName) && (propName.equalsIgnoreCase("antiAliasType") || propName.equalsIgnoreCase("hinting"))) {
		load();

		if (propName.equalsIgnoreCase("hinting")) {
			if (value.type == SYMBOL && (value.u.s->equalsIgnoreCase("none") || value.u.s->equalsIgnoreCase("auto")))
				_isHinted = value.u.s->equalsIgnoreCase("auto");
			else
				g_lingo->lingoError("Invalid parameter");
		} else if (value.type == SYMBOL || value.type == INT) {
			int type = TextXtra::kAliasGrayscale;
			for (int i = 0; i < ARRAYSIZE(aliasNames); i++)
				if (value.type == SYMBOL ? value.u.s->equalsIgnoreCase(aliasNames[i].name) : value.u.i == i && i < 3)
					type = aliasNames[i].type;

			_settings[TextXtra::kAntiAlias] = type;
			if (value.type == INT)
				return;

			if (type == TextXtra::kAliasLargerThan && !_settings[TextXtra::kAntiAliasThreshold])
				_settings[TextXtra::kAntiAliasThreshold] = 14;
			else if (type != TextXtra::kAliasLargerThan)
				_settings[TextXtra::kAntiAliasThreshold] = 0;
		}

		return;
	}

	const int setting = findSetting(propName);
	const bool isPreRender = propName.equalsIgnoreCase("preRender");
	if (isPreRender ? value.type != SYMBOL : (setting >= 0 || propName.equalsIgnoreCase("wordWrap")) && !value.isNumeric()) {
		g_lingo->lingoError(isPreRender ? "Symbol expected" : "Integer expected");
		return;
	}

	if (setting >= 0) {
		load();
		_settings[settingNames[setting].setting] = CLIP((int)floor(value.asFloat() + 0.5), settingNames[setting].minimum, settingNames[setting].maximum);
		if (settingNames[setting].setting == TextXtra::kScrollTop && _settings[TextXtra::kBoxType] != TextXtra::kBoxAdjust)
			setScrollTop(_settings[TextXtra::kScrollTop]);
	} else if (propName.equalsIgnoreCase("wordWrap")) {
		load();
		_wordWrap = value.asInt() != 0;
	} else if (isPreRender) {
		_settings[TextXtra::kPreRender] = 0;
		for (int i = 0; i < ARRAYSIZE(preRenderNames); i++)
			if (value.u.s->equalsIgnoreCase(preRenderNames[i]))
				_settings[TextXtra::kPreRender] = i;

		return;
	} else if (propName.equalsIgnoreCase("boxType")) {
		load();

		int boxType = 0;
		while (boxType < ARRAYSIZE(boxTypeNames) && !(value.type == SYMBOL && value.u.s->equalsIgnoreCase(boxTypeNames[boxType])))
			boxType++;
		if (boxType == ARRAYSIZE(boxTypeNames)) {
			g_lingo->lingoError("Invalid parameter");
			return;
		}

		_settings[TextXtra::kBoxType] = boxType == TextXtra::kBoxScroll && _is3D ? (int)TextXtra::kBoxFixed : boxType;	// See start3D()
	} else if ((propName.equalsIgnoreCase("color") || propName.equalsIgnoreCase("diffuseColor")) && LingoValues::toColor(value)) {
		load();
		byte rgb[3];
		LingoValues::toColor(value)->getRGB(rgb[0], rgb[1], rgb[2]);
		for (auto &style : _styles)
			for (int i = 0; i < 3; i++)
				style.color[i] = rgb[i] * 0x101;
#ifdef USE_DIRECTOR_3D
		if (_member3D)
			_member3D->setProp("diffuseColor", value);
#endif
	} else {
		CastMember::setProp(propName, value, force);
		return;
	}

	setTextModified();
}

Common::String TextXtraCastMember::formatInfo() {
	return Common::String::format("initialRect: %dx%d, text: \"%s\"",
		_initialRect.width(), _initialRect.height(), Common::toPrintable(_text.encode()).c_str());
}

} // End of namespace Director
