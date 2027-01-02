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
#include "common/array.h"
#include "common/endian.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/str-enc.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"

#include "graphics/fonts/pfr.h"

namespace Graphics {

namespace {

// A Portable Font Resource has one or more logical fonts, each a style of a physical font. The physical
// font lists the characters with their widths, and where in the common part for all fonts their glyph
// programs are. These draw lines and cubic curves, with coordinates relative to each other or to the
// edges of the stems. PFR0 is made of bytes, PFR1 has shorter programs of nibbles.

enum {
	kUnitsPerEm = 2048
};

// Reads bytes and nibbles, after the end only zeros
class PFRData {
public:
	PFRData() : _data(nullptr), _size(0), _pos(0), _low(false), _failed(false) {}
	PFRData(const byte *data, uint32 size) : _data(data), _size(size), _pos(0), _low(false), _failed(false) {}

	bool failed() const { return _failed; }
	bool eos() const { return _pos >= _size; }
	uint32 pos() const { return _pos; }
	uint32 size() const { return _size; }

	// Another part of the same data. Broken ones are empty, and make the reader fail
	PFRData part(uint32 offset, uint32 size) {
		if (offset > _size || size > _size - offset) {
			_failed = true;
			return PFRData();
		}
		return PFRData(_data + offset, size);
	}

	void skip(uint32 size) {
		if (size > _size - _pos) {
			_pos = _size;
			_failed = true;
		} else {
			_pos += size;
		}
	}

	byte readByte() {
		if (_pos >= _size) {
			_failed = true;
			return 0;
		}
		return _data[_pos++];
	}

	int8 readSByte() { return (int8)readByte(); }
	uint16 readUint16() { const byte high = readByte(); return (high << 8) | readByte(); }
	int16 readSint16() { return (int16)readUint16(); }
	uint32 readUint24() { const uint16 high = readUint16(); return (high << 8) | readByte(); }
	uint32 readUint32() { const uint32 high = readUint16(); return (high << 16) | readUint16(); }
	uint16 readNumber(bool isLong) { return isLong ? readUint16() : readByte(); }
	uint32 readOffset(bool isLong) { return isLong ? readUint24() : readUint16(); }

	void skipExtraItems() {
		for (uint count = readByte(); count > 0; count--) {
			const byte size = readByte();
			skip(size + 1);
		}
	}

	// The high nibble of a byte is the first one
	byte readNibble() {
		if (_pos >= _size) {
			_failed = true;
			return 0;
		}
		_low = !_low;
		return _low ? _data[_pos] >> 4 : _data[_pos++] & 15;
	}

	uint readNibbles(uint count) {
		uint value = 0;
		while (count--)
			value = (value << 4) | readNibble();
		return value;
	}

	int readSignedNibbles(uint count) {
		const int value = readNibbles(count), sign = 1 << (4 * count - 1);
		return (value ^ sign) - sign;
	}

	// Whether there is more than the nibble which fills the last byte
	bool hasNibbles() const { return _pos + 1 < _size || (_pos < _size && !_low); }

	void alignToByte() {
		if (_low)
			_pos++;
		_low = false;
	}

	const byte *data() const { return _data; }

private:
	const byte *_data;
	uint32 _size;
	uint32 _pos;
	bool _low;
	bool _failed;
};

// Changes of the coordinates which a compound glyph makes in its parts, nibbles from the end of the glyph to its start
struct PFRAdjustments {
	const byte *_data;
	uint32 _pos;	// In nibbles, of the last one read
	int _zeros;		// Number of values which are left out

	explicit PFRAdjustments(const PFRData &glyph) : _data(glyph.data()), _pos(glyph.size() * 2), _zeros(0) {}

	int readNibble() {
		if (!_pos)
			return 0;
		_pos--;
		return _pos & 1 ? _data[_pos / 2] & 15 : _data[_pos / 2] >> 4;
	}

	int readNibbles(int count) {
		int value = 0;
		while (count--)
			value = (value << 4) | readNibble();
		return value;
	}

	int readValue() {
		if (_zeros > 0) {
			_zeros--;
			return 0;
		}

		const int code = readNibble();
		switch (code) {
		case 0:
			return 0;
		case 1:
			_zeros = readNibble() + 2;
			return 0;
		case 2:
		case 3:
		case 4:
			return code - 5;
		case 5:
		case 6:
		case 7:
			return code - 4;
		case 8:
			return readNibble() - 35;
		case 9:
			return readNibble() - 19;
		case 10:
			return readNibble() + 4;
		case 11:
			return readNibble() + 20;
		case 12:
			return readNibbles(2) - 291;
		case 13:
			return readNibbles(2) + 36;
		case 14:
			return (readNibbles(3) ^ 0x800) - 0x800;
		default:
			return (int16)readNibbles(4);
		}
	}
};

struct PFRPoint {
	int x, y;
	bool onCurve;
};

struct PFRGlyph {
	Common::Array<PFRPoint> points;
	Common::Array<uint16> ends;	// The last point of each contour
	int minX, minY, maxX, maxY;

	PFRGlyph() : minX(0), minY(0), maxX(0), maxY(0) {}
};

struct PFRChar {
	uint16 code;
	int width;
	uint32 size, offset;
};

struct PFRBitmap {
	uint16 glyph;
	int x, y;	// Of the bottom left corner
	int width, height;
	int advance;
	Common::Array<byte> pixels;	// 1 bit each, rows from the top, whole bytes
};

struct PFRStrike {
	uint16 xppem, yppem;
	Common::Array<PFRBitmap> bitmaps;
};

struct PFRKerningPair {
	uint16 left, right;
	int amount;
};

struct PFRElement {
	double xScale, yScale;
	int x, y;
	bool adjustX, adjustY;
	uint32 size, offset;

	PFRElement() : xScale(1), yScale(1), x(0), y(0), adjustX(false), adjustY(false), size(0), offset(0) {}
};

// One of the two dimensions while the outline of a glyph is read
struct PFRAxis {
	// The coordinates of the stems, sorted
	Common::Array<int16> edges, adjustedEdges;
	int16 value, previous;
	int16 lastOriginal, adjustment;

	PFRAxis() : value(0), previous(0), lastOriginal(0), adjustment(0) {}

	void set(int16 newValue) {
		previous = value;
		value = newValue;
	}

	// The edge in a number of steps from here, 0: the next one in the direction of the last movement
	int getEdge(int steps) const {
		if (!steps)
			steps = value > previous ? 1 : value < previous ? -1 : 0;

		const int count = edges.size();
		if (steps > 0) {
			for (int i = 0; i < count; i++) {
				if (edges[i] > value)
					return edges[MIN(i + steps - 1, count - 1)];
			}
		} else if (steps < 0) {
			for (int i = count - 1; i >= 0; i--) {
				if (edges[i] < value)
					return edges[MAX(i + steps + 1, 0)];
			}
		}

		return value;
	}

	void adjustEdges(PFRAdjustments *adjustments) {
		adjustedEdges = edges;
		int16 sum = 0;
		for (uint i = 0; adjustments && i < edges.size(); i++) {
			sum += adjustments->readValue();
			adjustedEdges[i] += sum;
		}
	}

	int adjust(int16 original, PFRAdjustments &adjustments) {
		int result = original;
		if (!edges.empty()) {
			uint i = 0;
			while (i < edges.size() - 1 && original > edges[i])
				i++;

			if (i > 0 && original < edges[i]) {
				const int range = edges[i] - edges[i - 1];
				result = adjustedEdges[i - 1] + (int)(((int64)(original - edges[i - 1]) * (adjustedEdges[i] - adjustedEdges[i - 1]) + (range >> 1)) / range);
			} else {
				result += adjustedEdges[i] - edges[i];
			}
		}

		if (original != lastOriginal) {
			lastOriginal = original;
			adjustment += adjustments.readValue();
		}

		return result + adjustment;
	}
};

class PFRConverter {
public:
	PFRConverter(const byte *data, uint32 size) : _file(data, size) {}

	Common::SeekableReadStream *convert();

private:
	PFRData _file;
	PFRData _glyphData;	// The glyph programs of all fonts
	bool _isCompressed = false;	// PFR1 and PFR2
	bool _isShortScale = false;

	int _outlineResolution = 0, _metricsResolution = 0;
	int _ascent = 0, _descent = 0, _lineGap = 0;
	int _averageWidth = 0;
	int _underlinePosition = 0, _underlineThickness = 0;
	uint16 _weight = 400;
	bool _italic = false;
	Common::CodePage _encoding = Common::kWindows1252;	// Of the kerning pairs

	Common::Array<PFRChar> _chars;
	Common::Array<PFRGlyph> _glyphs;	// 0: missing characters, then one for each of _chars
	Common::Array<PFRStrike> _strikes;
	Common::Array<PFRKerningPair> _kerningPairs;

	// The glyph which is read
	PFRGlyph *_glyph = nullptr;
	PFRElement _element;
	int _startX = 0, _startY = 0, _x = 0, _y = 0;
	bool _isOpen = false;

	int scaleMetric(int value) const { return divide((int64)value * kUnitsPerEm, _metricsResolution); }
	static int divide(int64 value, int64 divisor) { return (int)((value * 2 + (value < 0 ? -divisor : divisor)) / (divisor * 2)); }

	bool readFont();
	void readAttributes(PFRData data);
	void readKerning(PFRData data);
	void readChars(PFRData &font, uint count, byte format, int standardWidth);
	void readStrikes(PFRData items, uint32 fontEnd, byte flags);
	static bool readBitmap(PFRData data, byte flags, PFRBitmap &bitmap);

	bool readGlyph(const PFRChar &chr, PFRGlyph &glyph);
	PFRElement readElement(PFRData &data, uint32 &lastOffset) const;
	bool readOutline(PFRData data);
	bool readCompressedOutline(PFRData data, PFRAdjustments *adjustments);

	static void readCoordinate(PFRData &data, PFRAxis &axis, uint type, int &value);
	static int readLong(PFRData &data);

	void addSegment(uint count, const int *coordinates);
	void closeContour();
	void addPoint(double x, double y, bool onCurve);

	Common::SeekableReadStream *writeFont();
	void writeGlyph(Common::WriteStream &stream, PFRGlyph &glyph) const;
	void writeBitmaps(Common::WriteStream &locations, Common::WriteStream &data) const;
	uint16 getGlyphIndex(uint16 code) const;
};

Common::SeekableReadStream *PFRConverter::convert() {
	if (!readFont())
		return nullptr;

	_glyphs.resize(_chars.size() + 1);
	for (uint i = 0; i < _chars.size(); i++) {
		if (!readGlyph(_chars[i], _glyphs[i + 1]) || _glyphs[i + 1].points.size() > 0xFFFF) {
			warning("PFR: The glyph of character %d is broken", _chars[i].code);
			_glyphs[i + 1] = PFRGlyph();
		}
	}

	return writeFont();
}

bool PFRConverter::readFont() {
	const uint32 signature = _file.readUint32();
	if (signature < MKTAG('P', 'F', 'R', '0') || signature > MKTAG('P', 'F', 'R', '2'))
		return false;
	_isCompressed = signature != MKTAG('P', 'F', 'R', '0');

	_file.skip(8);	// Version, line end, sizes of the header and the directory
	const uint32 directoryOffset = _file.readUint16();
	_file.skip(18);
	const uint32 glyphSize = _file.readUint24(), glyphOffset = _file.readUint24();
	_file.skip(4);
	const byte bitmapFlags = _file.readByte();
	_glyphData = _file.part(glyphOffset, glyphSize);

	// The logical font: a style of the physical one, which has the data
	// shortcut: only the first font, Director writes no others
	PFRData directory = _file.part(directoryOffset, 7);
	directory.skip(2);
	const uint32 logicalSize = directory.readUint16();
	PFRData logical = _file.part(directory.readUint24(), logicalSize);

	// shortcut: without the matrix and the thickness of strokes, which no known file changes
	logical.skip(12);
	const byte style = logical.readByte();
	if (style & 4)
		logical.skip((style & 8 ? 2 : 1) + (style & 3 ? 0 : 3));
	else if (style & 16)
		logical.skip(style & 32 ? 2 : 1);
	if (style & 64)
		logical.skipExtraItems();

	uint32 fontSize = logical.readUint16();
	const uint32 fontOffset = logical.readUint24();
	if (!logical.eos())
		fontSize |= logical.readByte() << 16;
	PFRData font = _file.part(fontOffset, fontSize);
	if (_file.failed() || logical.failed())
		return false;

	font.skip(2);
	_outlineResolution = font.readSint16();
	_metricsResolution = font.readSint16();
	if (_outlineResolution <= 0 || _metricsResolution <= 0)
		return false;
	_isShortScale = signature == MKTAG('P', 'F', 'R', '2') && _outlineResolution < 256;

	font.skip(2);
	_descent = -divide((int64)font.readSint16() * kUnitsPerEm, _outlineResolution);
	font.skip(2);
	_ascent = divide((int64)font.readSint16() * kUnitsPerEm, _outlineResolution);
	_averageWidth = kUnitsPerEm;
	const byte format = font.readByte();
	const int standardWidth = format & 4 ? 0 : font.readSint16();

	if (format & 128) {
		for (uint count = font.readByte(); count > 0; count--) {
			const byte size = font.readByte(), type = font.readByte();
			if (type == 1)
				readStrikes(font.part(font.pos(), size), fontOffset + fontSize, bitmapFlags);
			font.skip(size);
		}
	}

	const uint32 attributesSize = font.readUint24();
	readAttributes(font.part(font.pos(), attributesSize));
	font.skip(attributesSize);

	font.skip(2 * font.readByte());	// Heights which are aligned to pixels
	font.skip(6);
	const uint count = font.readUint16();
	readChars(font, count, format, standardWidth);
	return !font.failed();
}

void PFRConverter::readAttributes(PFRData data) {
	while (!data.eos()) {
		const uint32 start = data.pos();
		const uint16 size = data.readUint16(), type = data.readUint16();
		if (size < 4)
			break;

		PFRData block = data.part(start + 4, size - 4);
		if (type == 2 && block.size() >= 30) {	// The metrics in Windows
			block.skip(10);
			_ascent = scaleMetric(block.readUint16());
			_descent = scaleMetric(block.readUint16());

			block.skip(4);
			_lineGap = scaleMetric(block.readUint16());
			_averageWidth = scaleMetric(block.readUint16());
			block.skip(2);
			_weight = block.readUint16();
			_italic = block.readByte() != 0;

			if (block.readByte() == 2)
				_encoding = Common::kMacRoman;
		} else if (type == 5) {
			_underlinePosition = scaleMetric(block.readSint16());
			_underlineThickness = scaleMetric(block.readUint16());
		} else if (type == 0x8001) {
			readKerning(block);
		}

		data.skip(size - 4);
	}
}

void PFRConverter::readKerning(PFRData data) {
	if (data.readUint16() != 0x0307)
		return;

	const byte script = data.readByte();
	while (!data.eos() && data.readByte())
		;

	// The fonts for double-byte text have no pairs
	if (script || data.size() - data.pos() < 2)
		return;

	for (uint count = data.readUint16(); count > 0; count--) {
		byte chars[2];
		chars[0] = data.readByte();
		chars[1] = data.readByte();
		const int amount = data.readSint16();	// In 1/4096 of the font size
		if (data.failed())
			break;

		const Common::U32String text((const char *)chars, 2, _encoding);
		if (text.size() == 2 && chars[0] && chars[1]) {
			const PFRKerningPair pair = { (uint16)text[0], (uint16)text[1], amount * kUnitsPerEm / 4096 };
			_kerningPairs.push_back(pair);
		}
	}
}

// The characters of symbol fonts are at 0xF000 and used like those of the code page
static uint16 getUnicode(uint16 code) {
	if (code < 0xF020 || code > 0xF0FF)
		return code;
	const char character = code & 0xFF;
	const Common::U32String text(&character, 1, Common::kWindows1252);
	return text.size() == 1 ? text[0] : code;
}

void PFRConverter::readChars(PFRData &font, uint count, byte format, int standardWidth) {
	PFRChar chr = { 0xFFFF, 0, 0, 0 };
	int last = -1;
	for (uint i = 0; i < count && !font.failed(); i++) {
		if (_isCompressed) {
			// Differences to the previous character
			const byte type = font.readByte();

			chr.code++;
			if (type & 3)
				chr.code += font.readNumber((type & 3) == 2);

			switch ((type >> 2) & 3) {
			case 1:
				chr.width += font.readByte();
				break;

			case 2:
				chr.width -= font.readByte();
				break;

			case 3:
				chr.width = font.readSint16();
				break;

			default:
				break;
			}

			chr.offset += chr.size;
			const byte sizeType = (type >> 4) & 3;
			chr.size = sizeType == 3 ? font.readUint16() : font.readByte() + 256 * sizeType;

			switch (type >> 6) {
			case 1:
				chr.offset += font.readByte();
				break;

			case 2:
			case 3:
				chr.offset = font.readOffset((type >> 6) == 3);
				break;

			default:
				break;
			}
		} else {
			chr.code = font.readNumber(format & 2);
			chr.width = format & 4 ? font.readSint16() : standardWidth;
			if (format & 8)
				font.skip(1);
			chr.size = font.readNumber(format & 16);
			chr.offset = font.readOffset(format & 32);
		}

		if (chr.code <= last)
			break;
		last = chr.code;
		_chars.push_back(chr);
		_chars.back().code = getUnicode(chr.code);
	}

	Common::sort(_chars.begin(), _chars.end(), [](const PFRChar &a, const PFRChar &b) { return a.code < b.code; });
}

void PFRConverter::readStrikes(PFRData items, uint32 fontEnd, byte flags) {
	items.skip(3);
	const byte format = items.readByte();
	for (uint count = items.readByte(); count > 0; count--) {
		PFRStrike strike;
		strike.xppem = items.readNumber(format & 1);
		strike.yppem = items.readNumber(format & 2);

		const byte charFormat = items.readByte();
		const uint32 size = items.readOffset(format & 4), offset = items.readOffset(format & 8);
		uint chars = items.readNumber(format & 16);
		PFRData table = _file.part(fontEnd, _file.size() - fontEnd).part(offset, size);
		if (items.failed())
			return;

		for (; chars > 0 && !table.failed(); chars--) {
			PFRBitmap bitmap;
			bitmap.glyph = getUnicode(table.readNumber(charFormat & 1));	// The code of the character until the glyphs are known
			const uint32 glyphSize = table.readNumber(charFormat & 2), glyphOffset = table.readOffset(charFormat & 4);
			if (readBitmap(_glyphData.part(glyphOffset, glyphSize), flags, bitmap))
				strike.bitmaps.push_back(bitmap);
		}

		_strikes.push_back(strike);
	}
}

bool PFRConverter::readBitmap(PFRData data, byte flags, PFRBitmap &bitmap) {
	const byte format = data.readByte();
	switch (format & 3) {
	case 0:
		bitmap.x = data.readSignedNibbles(1);
		bitmap.y = data.readSignedNibbles(1);
		break;

	case 1:
		bitmap.x = data.readSByte();
		bitmap.y = data.readSByte();
		break;

	case 2:
		bitmap.x = data.readSint16() >> 8;
		bitmap.y = data.readSint16() >> 8;
		break;

	default:
		bitmap.x = (int16)data.readUint24();
		bitmap.y = (int16)data.readUint24();
		break;
	}

	switch ((format >> 2) & 3) {
	case 0:
		bitmap.width = bitmap.height = 0;
		break;

	case 1:
		bitmap.width = data.readNibble();
		bitmap.height = data.readNibble();
		break;

	default:
		bitmap.width = data.readNumber((format & 12) == 12);
		bitmap.height = data.readNumber((format & 12) == 12);
		break;
	}

	switch ((format >> 4) & 3) {
	case 1:
		bitmap.advance = data.readSByte();
		break;

	case 2:
		bitmap.advance = (data.readSint16() + 128) >> 8;
		break;

	case 3:
		bitmap.advance = (int)((data.readUint24() + 128) >> 8);
		break;

	default:
		bitmap.advance = -1;	// The width of the outline
		break;
	}

	// The bitmaps of TrueType have sizes of one byte
	if (data.failed() || bitmap.width > 255 || bitmap.height > 255)
		return false;

	const int pitch = (bitmap.width + 7) / 8, count = bitmap.width * bitmap.height;
	bitmap.pixels.resize(pitch * bitmap.height);
	const byte encoding = format >> 6;
	bool black = true;
	for (int i = 0, run = 0; i < count; i++) {
		if (encoding == 0) {
			if (!(i & 7))
				run = data.readByte();
			black = ((run >> (7 - (i & 7))) & 1) == (flags & 1);
		} else {
			// Lengths of white and black runs in turns
			while (!run && !data.failed()) {
				black = !black;
				run = encoding == 1 ? data.readNibble() : data.readByte();
			}

			run--;
		}

		if (data.failed())
			return false;

		if (black) {
			const int row = i / bitmap.width, column = i % bitmap.width;
			bitmap.pixels[(flags & 2 ? row : bitmap.height - 1 - row) * pitch + column / 8] |= 0x80 >> (column & 7);
		}
	}
	return true;
}

bool PFRConverter::readGlyph(const PFRChar &chr, PFRGlyph &glyph) {
	_glyph = &glyph;
	_isOpen = false;
	_element = PFRElement();
	if (!chr.size)
		return true;

	PFRData data = _glyphData.part(chr.offset, chr.size);
	if (data.failed() || !data.size())
		return false;

	PFRData program = data;
	const byte format = program.readByte();
	if (!(format & 128))
		return _isCompressed ? readCompressedOutline(data, nullptr) : readOutline(data);

	// Made of other glyphs
	if (format & 64)
		program.skipExtraItems();

	PFRAdjustments adjustments(data);
	uint32 lastOffset = chr.offset;
	for (uint count = format & 63; count > 0; count--) {
		_element = readElement(program, lastOffset);
		data = _glyphData.part(_element.offset, _element.size);
		if (program.failed() || !data.size())
			return false;
		if (!(_isCompressed ? readCompressedOutline(data, &adjustments) : readOutline(data)))
			return false;
	}

	return true;
}

PFRElement PFRConverter::readElement(PFRData &data, uint32 &lastOffset) const {
	PFRElement element;
	byte format = data.readByte();

	if (!_isCompressed) {
		if (format & 16)
			element.xScale = data.readSint16() / 4096.0;
		if (format & 32)
			element.yScale = data.readSint16() / 4096.0;
		if ((format & 3) != 3 && (format & 3))
			element.x = (format & 3) == 1 ? data.readSint16() : data.readSByte();
		if ((format & 12) != 12 && (format & 12))
			element.y = (format & 12) == 4 ? data.readSint16() : data.readSByte();

		element.size = data.readNumber(format & 64);
		element.offset = data.readOffset(format & 128);
		return element;
	}

	for (int i = 0; i < 2; i++) {
		const byte type = format % 6;
		format /= 6;
		double scale = 1;
		if (type == 3 || type == 4)
			scale = _isShortScale ? (data.readByte() + 1) / 128.0 : data.readSint16() / 4096.0;

		const int position = type == 1 || type == 3 ? data.readSByte() : type == 2 || type == 4 ? data.readSint16() : 0;
		if (i) {
			element.yScale = scale;
			element.y = position;
			element.adjustY = type == 5;
		} else {
			element.xScale = scale;
			element.x = position;
			element.adjustX = type == 5;
		}
	}

	uint32 value;
	switch (format) {
	case 0:
	case 1:
	case 2:
		element.size = format == 2 ? data.readUint16() : data.readByte() + 256 * format;
		element.offset = lastOffset -= element.size;
		break;

	case 3:
	case 4:
		value = data.readUint24();
		element.size = value >> 15;
		element.offset = value & 0x7FFF;
		if (format == 3)
			element.offset = lastOffset - element.offset;
		break;

	case 5:
		value = data.readUint32();
		element.size = value >> 23;
		element.offset = value & 0x7FFFFF;
		break;

	default:
		element.size = data.readUint16();
		element.offset = data.readUint24();
		break;
	}

	return element;
}

bool PFRConverter::readOutline(PFRData data) {
	const byte format = data.readByte();
	if (format & 128)
		return false;	// Compound glyphs in compound glyphs

	// The coordinates of the stems, which the outline refers to
	uint counts[2] = { 0, 0 };
	if (format & 4) {
		counts[1] = data.readNibble();
		counts[0] = data.readNibble();
	} else {
		if (format & 1)
			counts[0] = data.readByte();
		if (format & 2)
			counts[1] = data.readByte();
	}

	Common::Array<int16> edges[2];
	int16 edge = 0;
	for (uint i = 0, types = 0; i < counts[0] + counts[1]; i++, types >>= 1) {
		if (!(i & 7))
			types = data.readByte();
		edge = types & 1 ? data.readSint16() : edge + data.readByte();
		edges[i < counts[0] ? 0 : 1].push_back(edge);
	}

	if (format & 8)
		data.skipExtraItems();

	int16 position[2] = { 0, 0 };
	while (!data.failed()) {
		const byte instruction = data.readByte();
		const byte type = instruction >> 4;
		uint formats = instruction, count = 1;

		switch (type) {
		case 0:
			closeContour();
			return !data.failed();

		case 1:		// Line
		case 4:		// Start of a contour
		case 5:
			break;

		case 2:		// Horizontal and vertical line to a stem
		case 3:
			if ((instruction & 15u) >= edges[type - 2].size())
				return false;

			position[type - 2] = edges[type - 2][instruction & 15];
			formats = 15;
			break;

		case 6:		// Curves which start horizontally and vertically
			formats = 0xB8E;
			count = 3;
			break;

		case 7:
			formats = 0xE2B;
			count = 3;
			break;

		default:	// Other curves
			count = 3;
			break;
		}

		int coordinates[6];
		for (uint i = 0; i < count; i++, formats >>= 4) {
			if (i == 1 && type >= 8)
				formats = data.readByte();

			for (int axis = 0; axis < 2; axis++) {
				switch ((formats >> (2 * axis)) & 3) {
				case 0: {
					const byte index = data.readByte();
					if (index >= edges[axis].size())
						return false;

					position[axis] = edges[axis][index];
					break;
				}

				case 1:
					position[axis] = data.readSint16();
					break;

				case 2:
					position[axis] += data.readSByte();
					break;

				default:	// Unchanged
					break;
				}

				coordinates[2 * i + axis] = position[axis];
			}
		}

		addSegment(type == 4 || type == 5 ? 0 : count, coordinates);
	}

	return false;
}

bool PFRConverter::readCompressedOutline(PFRData data, PFRAdjustments *adjustments) {
	const byte format = data.readByte();
	if (format & 128)
		return false;	// Compound glyphs in compound glyphs

	PFRAxis axes[2];
	uint counts[2] = { 0, 0 };
	if ((format & 3) == 1) {
		counts[1] = data.readNibble();
		counts[0] = data.readNibble();
	} else if (format & 3) {
		counts[0] = data.readByte();
		counts[1] = data.readByte();
	}

	// The coordinates of the stems, as differences of 2 nibbles, or of more
	const uint longSize = (format & 3) == 3 ? 4 : 3;
	uint formats = 0, formatCount = 0;
	for (int axis = 0; axis < 2; axis++) {
		int16 edge = 0;

		for (uint i = 0; i < counts[axis]; i++) {
			bool isLong = false;
			if (!i) {
				isLong = (format & (16 << axis)) != 0;
			} else if (format & 64) {
				if (!formatCount) {
					formats = data.readNibble();
					formatCount = 4;
				}

				isLong = formats & 1;
				formats >>= 1;
				formatCount--;
			}

			edge += isLong ? data.readSignedNibbles(longSize) : data.readNibbles(2);
			axes[axis].edges.push_back(edge);
		}
	}

	data.alignToByte();

	// The other half of a stem without height
	Common::Array<int16> &rows = axes[1].edges;
	if ((format & 4) && !rows.empty())
		rows.insert_at(0, rows[0]);
	if (rows.size() & 1)
		rows.push_back(rows.back());

	if (format & 8)
		data.skipExtraItems();

	axes[0].adjustEdges(_element.adjustX ? adjustments : nullptr);
	axes[1].adjustEdges(_element.adjustX ? adjustments : nullptr);	// Really for both

	// The first instruction is a movement, without a number
	bool isFirst = true;
	while (data.hasNibbles()) {
		const byte opcode = isFirst ? 6 : data.readNibble();
		isFirst = false;

		// For each point the way to read x and y, 2 bits each
		uint types = 0;
		static const byte kFormats[] = { 1, 2, 4, 5, 6, 8, 9, 10 };
		static const uint16 kCurves[] = {
			0xFFF, 0x3AA, 0xCAA, 0xAA3, 0xAAC, 0xAAA, 0x2AA, 0x8AA, 0xAA2, 0xAA8, 0x0AA, 0x555, 0x155, 0x455, 0x551, 0x554
		};

		int coordinates[6] = { axes[0].value, axes[1].value, 0, 0, 0, 0 };
		uint count = 1;
		int firstAxis = -1;	// Of curves which start horizontally or vertically

		if (opcode < 5) {
			int axis;
			if (opcode == 0) {
				const byte steps = data.readNibble();
				axis = steps >> 3;
				coordinates[axis] = axes[axis].getEdge(steps & 4 ? (steps & 7) - 8 : (steps & 7) + 1);
			} else {
				axis = (opcode - 1) & 1;
				coordinates[axis] += opcode < 3 ? data.readSignedNibbles(2) : readLong(data);
			}

			axes[0].set(coordinates[0]);
			axes[1].set(coordinates[1]);
		} else {
			switch (opcode) {
			case 5:		// Line
			case 6:		// Movement
				types = data.readNibble();
				break;

			case 7:		// The most frequent curves have short codes
				types = 0x8A2;
				firstAxis = 0;
				break;

			case 8:
				types = 0x2A8;
				firstAxis = 1;
				break;

			case 9: {
				const byte bits = data.readNibble();
				types = (bits & 8 ? 0x800 : 0x400) | (bits & 4 ? 0x80 : 0x40) | (bits & 2 ? 0x20 : 0x10) | (bits & 1 ? 2 : 1);
				firstAxis = 0;
				break;
			}

			case 10: {
				const byte bits = data.readNibble();
				types = (bits & 8 ? 0x200 : 0x100) | (bits & 4 ? 0x80 : 0x40) | (bits & 2 ? 0x20 : 0x10) | (bits & 1 ? 8 : 4);
				firstAxis = 1;
				break;
			}

			case 11: {
				const byte bits = data.readNibbles(2);
				types = ((bits & 0xC0) << 4) | ((bits & 0x3C) << 2) | (bits & 3);
				firstAxis = 0;
				break;
			}

			case 12:
				types = data.readNibbles(2) << 2;
				firstAxis = 1;
				break;

			case 13:
				types = kCurves[data.readNibble()];
				break;

			case 14: {
				const byte bits = data.readNibbles(2);
				types = (kFormats[bits >> 5] << 8) | ((bits & 16 ? 8 : 4) << 4) | ((bits & 8 ? 2 : 1) << 4) | kFormats[bits & 7];
				break;
			}

			default:
				types = data.readNibbles(3);
				break;
			}

			if (opcode >= 7) {
				count = 3;
				if (firstAxis < 0) {
					coordinates[0] += axes[0].value - axes[0].previous;
					coordinates[1] += axes[1].value - axes[1].previous;
				}
			}

			for (uint i = 0; i < count; i++, types >>= 4) {
				int *point = coordinates + 2 * i;
				if (i) {
					// Without a value the curve goes on in its direction
					point[0] = point[-2];
					point[1] = point[-1];

					if (firstAxis >= 0) {
						const int axis = i == 1 ? firstAxis : 1 - firstAxis;
						point[axis] = axes[axis].getEdge(0);
					}
				}

				readCoordinate(data, axes[0], types & 3, point[0]);
				readCoordinate(data, axes[1], (types >> 2) & 3, point[1]);
			}
		}

		for (uint i = 0; i < count; i++) {
			if (_element.adjustX)
				coordinates[2 * i] = axes[0].adjust(coordinates[2 * i], *adjustments);
			if (_element.adjustY)
				coordinates[2 * i + 1] = axes[1].adjust(coordinates[2 * i + 1], *adjustments);
		}

		addSegment(opcode == 6 ? 0 : count, coordinates);
	}

	closeContour();

	return !data.failed();
}

void PFRConverter::readCoordinate(PFRData &data, PFRAxis &axis, uint type, int &value) {
	if (type == 1) {
		value = axis.value + data.readNibble() - 8;
	} else if (type == 2) {
		const int delta = data.readSignedNibbles(2);
		value = delta >= -8 && delta < 8 ? axis.getEdge(delta >= 0 ? delta + 1 : delta) : axis.value + delta;
	} else if (type == 3) {
		value = axis.value + readLong(data);
	}

	axis.set(value);
	value = axis.value;
}

int PFRConverter::readLong(PFRData &data) {
	const int value = data.readSignedNibbles(3);
	return value >= -128 && value < 128 ? value * 256 + (int)data.readNibbles(2) : value;
}

// Where the tangents of a curve cross. Without such a point, the middle
static void crossTangents(double x1, double y1, double dx1, double dy1, double x2, double y2, double dx2, double dy2, double &x, double &y) {
	const double divisor = dx1 * dy2 - dx2 * dy1;
	if (divisor != 0) {
		const double distance = ((x2 - x1) * dy2 - (y2 - y1) * dx2) / divisor;
		x = x1 + distance * dx1;
		y = y1 + distance * dy1;
		if (distance >= 0 && (x - x2) * dx2 + (y - y2) * dy2 >= 0)
			return;
	}

	x = (x1 + x2) / 2;
	y = (y1 + y2) / 2;
}

// A movement, a line or a cubic curve, which becomes two quadratic ones
void PFRConverter::addSegment(uint count, const int *coordinates) {
	int points[6];
	for (uint i = 0; i < MAX<uint>(count, 1); i++) {
		const double scale = (double)kUnitsPerEm / _outlineResolution;
		points[2 * i] = (int)floor((coordinates[2 * i] * _element.xScale + _element.x) * scale + 0.5);
		points[2 * i + 1] = (int)floor((coordinates[2 * i + 1] * _element.yScale + _element.y) * scale + 0.5);
	}

	if (!count) {
		closeContour();
		_startX = _x = points[0];
		_startY = _y = points[1];
		return;
	}

	_isOpen = true;
	const int endX = points[2 * count - 2], endY = points[2 * count - 1];
	if (count == 3) {
		const double x0 = _x, y0 = _y, x1 = points[0], y1 = points[1], x2 = points[2], y2 = points[3];
		const double middleX = (x0 + 3 * (x1 + x2) + endX) / 8, middleY = (y0 + 3 * (y1 + y2) + endY) / 8;
		const double dx = x2 + endX - x1 - x0, dy = y2 + endY - y1 - y0;
		const bool noStart = x1 == x0 && y1 == y0, noEnd = x2 == endX && y2 == endY;
		double x, y;
		crossTangents(x0, y0, (noStart ? x2 : x1) - x0, (noStart ? y2 : y1) - y0, middleX, middleY, -dx, -dy, x, y);

		addPoint(x, y, false);
		addPoint(middleX, middleY, true);
		crossTangents(endX, endY, (noEnd ? x1 : x2) - endX, (noEnd ? y1 : y2) - endY, middleX, middleY, dx, dy, x, y);
		addPoint(x, y, false);
	}

	addPoint(endX, endY, true);
	_x = endX;
	_y = endY;
}

void PFRConverter::closeContour() {
	if (_isOpen) {
		if (_x != _startX || _y != _startY)
			addPoint(_startX, _startY, true);
		_glyph->ends.push_back(_glyph->points.size() - 1);
	}
	_isOpen = false;
}

void PFRConverter::addPoint(double x, double y, bool onCurve) {
	// The differences of two points have to fit, too
	const PFRPoint point = { (int)CLIP<double>(floor(x + 0.5), -16383, 16383), (int)CLIP<double>(floor(y + 0.5), -16383, 16383), onCurve };
	_glyph->points.push_back(point);
}

void PFRConverter::writeGlyph(Common::WriteStream &stream, PFRGlyph &glyph) const {
	const Common::Array<PFRPoint> &points = glyph.points;
	if (points.empty())
		return;

	glyph.minX = glyph.maxX = points[0].x;
	glyph.minY = glyph.maxY = points[0].y;
	for (const PFRPoint &point : points) {
		glyph.minX = MIN(glyph.minX, point.x);
		glyph.maxX = MAX(glyph.maxX, point.x);
		glyph.minY = MIN(glyph.minY, point.y);
		glyph.maxY = MAX(glyph.maxY, point.y);
	}

	stream.writeSint16BE(glyph.ends.size());
	stream.writeSint16BE(glyph.minX);
	stream.writeSint16BE(glyph.minY);
	stream.writeSint16BE(glyph.maxX);
	stream.writeSint16BE(glyph.maxY);
	for (uint16 end : glyph.ends)
		stream.writeUint16BE(end);

	stream.writeUint16BE(0);	// Instructions
	for (const PFRPoint &point : points)
		stream.writeByte(point.onCurve ? 1 : 0);
	for (uint i = 0; i < points.size(); i++)
		stream.writeSint16BE(points[i].x - (i ? points[i - 1].x : 0));
	for (uint i = 0; i < points.size(); i++)
		stream.writeSint16BE(points[i].y - (i ? points[i - 1].y : 0));
	while (stream.pos() & 3)
		stream.writeByte(0);
}

void PFRConverter::writeBitmaps(Common::WriteStream &locations, Common::WriteStream &data) const {
	locations.writeUint32BE(0x00020000);
	locations.writeUint32BE(_strikes.size());
	data.writeUint32BE(0x00020000);

	// The list of the glyphs of each strike follows after all strikes
	uint32 listOffset = 8 + 48 * _strikes.size();
	for (const PFRStrike &strike : _strikes) {
		const uint32 listSize = 20 + 4 * (strike.bitmaps.size() + 1);
		int ascent = 0, descent = 0, width = 0;
		for (const PFRBitmap &bitmap : strike.bitmaps) {
			ascent = MAX(ascent, bitmap.y + bitmap.height);
			descent = MIN(descent, bitmap.y);
			width = MAX(width, bitmap.width);
		}

		locations.writeUint32BE(listOffset);
		locations.writeUint32BE(listSize);
		locations.writeUint32BE(1);
		locations.writeUint32BE(0);

		for (int i = 0; i < 2; i++) {	// Horizontal and vertical
			locations.writeSByte(ascent);
			locations.writeSByte(descent);
			locations.writeByte(width);
			for (int j = 0; j < 9; j++)
				locations.writeByte(0);
		}

		locations.writeUint16BE(strike.bitmaps[0].glyph);
		locations.writeUint16BE(strike.bitmaps.back().glyph);
		locations.writeByte(strike.xppem);
		locations.writeByte(strike.yppem);
		locations.writeByte(1);	// Bit depth
		locations.writeByte(1);	// Horizontal
		listOffset += listSize;
	}

	for (const PFRStrike &strike : _strikes) {
		locations.writeUint16BE(strike.bitmaps[0].glyph);
		locations.writeUint16BE(strike.bitmaps.back().glyph);
		locations.writeUint32BE(8);
		locations.writeUint16BE(4);	// Glyphs with gaps
		locations.writeUint16BE(6);	// Large metrics, whole bytes

		const uint32 start = data.pos();
		locations.writeUint32BE(start);
		locations.writeUint32BE(strike.bitmaps.size());

		for (const PFRBitmap &bitmap : strike.bitmaps) {
			locations.writeUint16BE(bitmap.glyph);
			locations.writeUint16BE(data.pos() - start);

			data.writeByte(bitmap.height);
			data.writeByte(bitmap.width);
			data.writeSByte(bitmap.x);
			data.writeSByte(bitmap.y + bitmap.height);
			data.writeByte(bitmap.advance);
			data.writeSByte(0);
			data.writeSByte(0);
			data.writeByte(0);
			data.write(bitmap.pixels.data(), bitmap.pixels.size());
		}

		locations.writeUint16BE(0);
		locations.writeUint16BE(data.pos() - start);
	}
}

uint16 PFRConverter::getGlyphIndex(uint16 code) const {
	uint low = 0, high = _chars.size();
	while (low < high) {
		const uint middle = (low + high) / 2;
		if (_chars[middle].code < code)
			low = middle + 1;
		else
			high = middle;
	}

	return low < _chars.size() && _chars[low].code == code ? low + 1 : 0;
}

Common::SeekableReadStream *PFRConverter::writeFont() {
	enum { kCmap, kEBDT, kEBLC, kGlyf, kHead, kHhea, kHmtx, kKern, kLoca, kMaxp, kOS2, kPost, kTableCount };
	static const uint32 kTags[kTableCount] = {
		MKTAG('c', 'm', 'a', 'p'), MKTAG('E', 'B', 'D', 'T'), MKTAG('E', 'B', 'L', 'C'), MKTAG('g', 'l', 'y', 'f'),
		MKTAG('h', 'e', 'a', 'd'), MKTAG('h', 'h', 'e', 'a'), MKTAG('h', 'm', 't', 'x'), MKTAG('k', 'e', 'r', 'n'),
		MKTAG('l', 'o', 'c', 'a'), MKTAG('m', 'a', 'x', 'p'), MKTAG('O', 'S', '/', '2'), MKTAG('p', 'o', 's', 't')
	};

	Common::Array<Common::SharedPtr<Common::MemoryWriteStreamDynamic>> tables;
	for (uint i = 0; i < kTableCount; i++)
		tables.push_back(Common::SharedPtr<Common::MemoryWriteStreamDynamic>(new Common::MemoryWriteStreamDynamic(DisposeAfterUse::YES)));

	// The glyphs and their widths
	int minX = 0, minY = 0, maxX = 0, maxY = 0, maxWidth = 0;
	uint maxPoints = 0, maxContours = 0;
	const bool hasMissingGlyph = !_chars.empty() && !_chars[0].code;
	if (hasMissingGlyph)
		_glyphs[0] = _glyphs[1];

	for (uint i = 0; i < _glyphs.size(); i++) {
		PFRGlyph &glyph = _glyphs[i];
		const int width = i || hasMissingGlyph ? CLIP(scaleMetric(_chars[i ? i - 1 : 0].width), 0, 0x7FFF) : kUnitsPerEm / 2;
		tables[kLoca]->writeUint32BE(tables[kGlyf]->pos());
		writeGlyph(*tables[kGlyf], glyph);
		tables[kHmtx]->writeUint16BE(width);
		tables[kHmtx]->writeSint16BE(glyph.minX);

		minX = MIN(minX, glyph.minX);
		minY = MIN(minY, glyph.minY);
		maxX = MAX(maxX, glyph.maxX);
		maxY = MAX(maxY, glyph.maxY);
		maxWidth = MAX(maxWidth, width);
		maxPoints = MAX(maxPoints, glyph.points.size());
		maxContours = MAX(maxContours, glyph.ends.size());
	}

	tables[kLoca]->writeUint32BE(tables[kGlyf]->pos());

	Common::WriteStream &cmap = *tables[kCmap];
	cmap.writeUint16BE(0);
	cmap.writeUint16BE(1);
	cmap.writeUint16BE(3);	// Windows, Unicode
	cmap.writeUint16BE(10);
	cmap.writeUint32BE(12);
	cmap.writeUint16BE(12);
	cmap.writeUint16BE(0);
	cmap.writeUint32BE(16 + 12 * _chars.size());
	cmap.writeUint32BE(0);
	cmap.writeUint32BE(_chars.size());

	for (uint i = 0; i < _chars.size(); i++) {
		cmap.writeUint32BE(_chars[i].code);
		cmap.writeUint32BE(_chars[i].code);
		cmap.writeUint32BE(i + 1);
	}

	const uint16 style = (_weight >= 500 ? 1 : 0) | (_italic ? 2 : 0);
	Common::WriteStream &head = *tables[kHead];
	head.writeUint32BE(0x00010000);
	head.writeUint32BE(0x00010000);
	head.writeUint32BE(0);
	head.writeUint32BE(0x5F0F3CF5);
	head.writeUint16BE(3);
	head.writeUint16BE(kUnitsPerEm);
	for (int i = 0; i < 4; i++)	// Dates
		head.writeUint32BE(0);

	head.writeSint16BE(minX);
	head.writeSint16BE(minY);
	head.writeSint16BE(maxX);
	head.writeSint16BE(maxY);
	head.writeUint16BE(style);
	head.writeUint16BE(8);	// The smallest readable size
	head.writeUint16BE(2);
	head.writeUint16BE(1);	// 4 bytes for the offsets of the glyphs
	head.writeUint16BE(0);

	Common::WriteStream &hhea = *tables[kHhea];
	hhea.writeUint32BE(0x00010000);
	hhea.writeSint16BE(_ascent);
	hhea.writeSint16BE(-_descent);
	hhea.writeSint16BE(_lineGap);
	hhea.writeUint16BE(maxWidth);
	hhea.writeSint16BE(minX);
	hhea.writeSint16BE(0);
	hhea.writeSint16BE(maxX);
	hhea.writeSint16BE(1);

	for (int i = 0; i < 7; i++)
		hhea.writeSint16BE(0);
	hhea.writeUint16BE(_glyphs.size());

	Common::WriteStream &maxp = *tables[kMaxp];
	maxp.writeUint32BE(0x00010000);
	maxp.writeUint16BE(_glyphs.size());
	maxp.writeUint16BE(maxPoints);
	maxp.writeUint16BE(maxContours);
	for (int i = 0; i < 11; i++)
		maxp.writeUint16BE(i == 2 ? 2 : 0);

	Common::WriteStream &os2 = *tables[kOS2];
	os2.writeUint16BE(0);
	os2.writeSint16BE(_averageWidth);
	os2.writeUint16BE(_weight);
	os2.writeUint16BE(5);

	for (int i = 0; i < 12; i++)	// Permissions, subscripts, superscripts, struck out text, class
		os2.writeUint16BE(0);
	for (int i = 0; i < 10; i++)	// Panose
		os2.writeByte(0);
	for (int i = 0; i < 5; i++)	// Unicode ranges and vendor
		os2.writeUint32BE(0);

	os2.writeUint16BE((_weight >= 500 ? 0x20 : 0) | (_italic ? 1 : 0) | (style ? 0 : 0x40));
	os2.writeUint16BE(_chars.empty() ? 0 : _chars[0].code);
	os2.writeUint16BE(_chars.empty() ? 0 : _chars.back().code);
	os2.writeSint16BE(_ascent);
	os2.writeSint16BE(-_descent);
	os2.writeSint16BE(_lineGap);
	os2.writeUint16BE(_ascent);
	os2.writeUint16BE(_descent);

	Common::WriteStream &post = *tables[kPost];
	post.writeUint32BE(0x00030000);
	post.writeUint32BE(0);
	post.writeSint16BE(_underlinePosition);
	post.writeSint16BE(_underlineThickness);
	for (int i = 0; i < 5; i++)
		post.writeUint32BE(0);

	// Only the pairs of known characters, sorted
	Common::Array<PFRKerningPair> pairs;
	for (PFRKerningPair pair : _kerningPairs) {
		pair.left = getGlyphIndex(pair.left);
		pair.right = getGlyphIndex(pair.right);
		if (pair.left && pair.right)
			pairs.push_back(pair);
	}

	if (!pairs.empty()) {
		Common::sort(pairs.begin(), pairs.end(), [](const PFRKerningPair &a, const PFRKerningPair &b) {
			return a.left != b.left ? a.left < b.left : a.right < b.right;
		});

		const uint count = MIN<uint>(pairs.size(), 10000);	// The size of the table has 16 bits
		Common::WriteStream &kern = *tables[kKern];
		kern.writeUint16BE(0);
		kern.writeUint16BE(1);
		kern.writeUint16BE(0);
		kern.writeUint16BE(14 + 6 * count);
		kern.writeUint16BE(1);
		kern.writeUint16BE(count);
		for (int i = 0; i < 3; i++)	// For the binary search
			kern.writeUint16BE(0);

		for (uint i = 0; i < count; i++) {
			kern.writeUint16BE(pairs[i].left);
			kern.writeUint16BE(pairs[i].right);
			kern.writeSint16BE(pairs[i].amount);
		}
	}

	// The bitmaps get the numbers of their glyphs
	for (int i = _strikes.size() - 1; i >= 0; i--) {
		PFRStrike &strike = _strikes[i];
		for (int j = strike.bitmaps.size() - 1; j >= 0; j--) {
			PFRBitmap &bitmap = strike.bitmaps[j];
			bitmap.glyph = getGlyphIndex(bitmap.glyph);
			if (!bitmap.glyph)
				strike.bitmaps.remove_at(j);
			else if (bitmap.advance < 0)
				bitmap.advance = divide((int64)_chars[bitmap.glyph - 1].width * strike.xppem, _metricsResolution);
		}

		Common::sort(strike.bitmaps.begin(), strike.bitmaps.end(), [](const PFRBitmap &a, const PFRBitmap &b) { return a.glyph < b.glyph; });
		if (strike.bitmaps.empty())
			_strikes.remove_at(i);
	}

	if (!_strikes.empty())
		writeBitmaps(*tables[kEBLC], *tables[kEBDT]);

	uint16 count = 0;
	for (uint i = 0; i < kTableCount; i++)
		count += tables[i]->size() ? 1 : 0;
	Common::MemoryWriteStreamDynamic font(DisposeAfterUse::NO);
	font.writeUint32BE(0x00010000);
	font.writeUint16BE(count);
	for (int i = 0; i < 3; i++)
		font.writeUint16BE(0);

	uint32 offset = 12 + 16 * count;
	for (uint i = 0; i < kTableCount; i++) {
		const uint32 size = tables[i]->size();
		if (size) {
			font.writeUint32BE(kTags[i]);
			font.writeUint32BE(0);
			font.writeUint32BE(offset);
			font.writeUint32BE(size);
			offset += (size + 3) & ~3;
		}
	}

	for (uint i = 0; i < kTableCount; i++) {
		font.write(tables[i]->getData(), tables[i]->size());
		while (font.pos() & 3)
			font.writeByte(0);
	}

	return new Common::MemoryReadStream(font.getData(), font.size(), DisposeAfterUse::YES);
}

} // End of anonymous namespace

Common::SeekableReadStream *convertPFRToTTF(Common::SeekableReadStream &stream) {
	const uint32 size = stream.size() - stream.pos();
	Common::Array<byte> data(size);
	if (!size || stream.read(data.data(), size) != size)
		return nullptr;
	return PFRConverter(data.data(), size).convert();
}

} // End of namespace Graphics
