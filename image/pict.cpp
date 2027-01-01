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

#include "image/pict.h"
#include "image/codecs/codec.h"

#include "common/algorithm.h"
#include "common/debug.h"
#include "common/endian.h"
#include "common/stream.h"
#include "common/substream.h"
#include "common/textconsole.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/surface.h"

namespace Image {

// Broken data must not lead to huge surfaces
static const int kMaxPixels = 0x2000000;

static bool isValidSize(int width, int height) {
	return width > 0 && height > 0 && width <= 0x7fff && height <= 0x7fff && width * height <= kMaxPixels;
}

// The transfer modes with a pattern as source are the same ones plus 8
enum {
	kModeCopy = 0,
	kModeOr = 1,
	kModeXor = 2,
	kModePatCopy = 8,
	kModeBlend = 32,
	kModeAddPin = 33,
	kModeAddOver = 34,
	kModeSubPin = 35,
	kModeTransparent = 36,
	kModeAdMax = 37,
	kModeSubOver = 38,
	kModeAdMin = 39
};

// The PICT code is based off of the QuickDraw specs:
// https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-461.html
// https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-269.html

PICTDecoder::PICTDecoder() : _outputSurface(nullptr), _drawn(nullptr), _onlyBitmaps(false), _palette(0), _opcode(0), _isQuickTime(false), _version(2),
		_isPixMapOnly(false), _pixMapMode(0), _penMode(kModePatCopy), _startAngle(0), _arcAngle(0),
		_fontManager(nullptr), _textFont(0), _textFace(0), _textSize(0), _textMode(kModeOr), _spaceExtra(0), _charExtra(0) {
}

PICTDecoder::~PICTDecoder() {
	destroy();
}

void PICTDecoder::destroy() {
	if (_outputSurface) {
		_outputSurface->free();
		delete _outputSurface;
		_outputSurface = nullptr;
	}

	_palette.clear();
	_mask.clear();
	if (_drawn) {
		_drawn->free();
		delete _drawn;
		_drawn = nullptr;
	}

	_isPixMapOnly = false;
}

#define OPCODE(a, b, c) _opcodes.push_back(PICTOpcode(a, &PICTDecoder::b, c))

void PICTDecoder::setupOpcodes() {
	OPCODE(0x0000, o_nop, "NOP");
	OPCODE(0x0001, o_clip, "Clip");
	OPCODE(0x0002, o_pattern, "BkPat");
	OPCODE(0x0003, o_txFont, "TxFont");
	OPCODE(0x0004, o_txFace, "TxFace");
	OPCODE(0x0005, o_txMode, "TxMode");
	OPCODE(0x0006, o_spExtra, "SpExtra");
	OPCODE(0x0007, o_pnSize, "PnSize");
	OPCODE(0x0008, o_pnMode, "PnMode");
	OPCODE(0x0009, o_pattern, "PnPat");
	OPCODE(0x000A, o_pattern, "FillPat");
	OPCODE(0x000B, o_ovSize, "OvSize");
	OPCODE(0x000C, o_origin, "Origin");
	OPCODE(0x000D, o_txSize, "TxSize");
	OPCODE(0x000E, o_oldColor, "FgColor");
	OPCODE(0x000F, o_oldColor, "BkColor");
	OPCODE(0x0010, o_txRatio, "TxRatio");
	OPCODE(0x0012, o_pixPat, "BkPixPat");
	OPCODE(0x0013, o_pixPat, "PnPixPat");
	OPCODE(0x0014, o_pixPat, "FillPixPat");
	OPCODE(0x0016, o_chExtra, "ChExtra");
	OPCODE(0x001A, o_rgbColor, "RGBFgCol");
	OPCODE(0x001B, o_rgbColor, "RGBBkCol");
	OPCODE(0x001C, o_nop, "HiliteMode");
	OPCODE(0x001E, o_nop, "DefHilite");
	OPCODE(0x001F, o_rgbColor, "OpColor");
	OPCODE(0x0020, o_line, "Line");
	OPCODE(0x0021, o_line, "LineFrom");
	OPCODE(0x0022, o_line, "ShortLine");
	OPCODE(0x0023, o_line, "ShortLineFrom");
	OPCODE(0x0028, o_text, "LongText");
	OPCODE(0x0029, o_text, "DHText");
	OPCODE(0x002A, o_text, "DVText");
	OPCODE(0x002B, o_text, "DHDVText");
	OPCODE(0x002C, o_fontName, "FontName");
	for (uint16 op = 0x0030; op < 0x0090; op++)
		OPCODE(op, o_shape, "Shape");

	OPCODE(0x0090, o_bits, "BitsRect");
	OPCODE(0x0091, o_bits, "BitsRgn");
	OPCODE(0x0098, o_bits, "PackBitsRect");
	OPCODE(0x0099, o_bits, "PackBitsRgn");
	OPCODE(0x009A, o_bits, "DirectBitsRect");
	OPCODE(0x009B, o_bits, "DirectBitsRgn");
	OPCODE(0x00A0, o_shortComment, "ShortComment");
	OPCODE(0x00A1, o_longComment, "LongComment");
	OPCODE(0x00FF, o_opEndPic, "OpEndPic");
	OPCODE(0x0C00, o_headerOp, "HeaderOp");
	OPCODE(0x8200, o_compressedQuickTime, "CompressedQuickTime");
}

#undef OPCODE

void PICTDecoder::o_nop(Common::SeekableReadStream &) {
	// Nothing to do
}

// Skips not more than there is, for broken data
static void skip(Common::SeekableReadStream &stream, int64 size) {
	stream.seek(MIN<int64>(stream.pos() + size, stream.size()));
}

// The data of an unsupported opcode must not be taken for further opcodes
void PICTDecoder::skipOpcode(Common::SeekableReadStream &stream) {
	int64 size = 0;

	switch (_opcode) {
	case 0x0015:	// PnLocHFrac
		size = 2;
		break;

	case 0x001D:	// HiliteColor
		size = 6;
		break;

	default:
		// The ranges are reserved, but the size of the data is defined
		if ((_opcode >= 0x0024 && _opcode <= 0x002F) || (_opcode >= 0x0092 && _opcode <= 0x00AF))
			size = stream.readUint16BE();
		else if ((_opcode >= 0x00D0 && _opcode <= 0x00FE) || _opcode >= 0x8100)
			size = stream.readUint32BE();
		else if (_opcode >= 0x0100 && _opcode < 0x8000)
			size = (_opcode >> 8) * 2;
		break;
	}

	skip(stream, size);
}

void PICTDecoder::o_clip(Common::SeekableReadStream &stream) {
	readRegion(stream, _clip);
}

void PICTDecoder::o_txFont(Common::SeekableReadStream &stream) {
	_textFont = stream.readUint16BE();
}

void PICTDecoder::o_txFace(Common::SeekableReadStream &stream) {
	_textFace = stream.readByte();
}

void PICTDecoder::o_txMode(Common::SeekableReadStream &stream) {
	_textMode = stream.readUint16BE();
}

void PICTDecoder::o_spExtra(Common::SeekableReadStream &stream) {
	_spaceExtra = stream.readSint32BE() / 65536.0;
}

void PICTDecoder::o_chExtra(Common::SeekableReadStream &stream) {
	// A part of the text size
	_charExtra = stream.readSint16BE() / 4096.0;
}

void PICTDecoder::o_fontName(Common::SeekableReadStream &stream) {
	// The font with this ID may have another one here
	const int64 end = stream.pos() + 2 + stream.readUint16BE();
	const uint16 id = stream.readUint16BE();
	const Common::String name = stream.readPascalString(false);
	if (_fontManager && !name.empty()) {
		const int newId = _fontManager->getFontIdByName(name);
		// The application font is for unknown names
		if (newId != Graphics::kMacFontApplication)
			_fontIds[id] = newId;
	}

	stream.seek(MIN<int64>(end, stream.size()));
}

void PICTDecoder::o_pnSize(Common::SeekableReadStream &stream) {
	_penSize = readPoint(stream);
}

void PICTDecoder::o_pnMode(Common::SeekableReadStream &stream) {
	_penMode = stream.readUint16BE();
}

void PICTDecoder::o_pattern(Common::SeekableReadStream &stream) {
	Pattern &pattern = (_opcode == 0x0002 || _opcode == 0x0012) ? _backPattern : (_opcode == 0x0009 || _opcode == 0x0013) ? _penPattern : _fillPattern;
	stream.read(pattern.data, sizeof(pattern.data));
}

void PICTDecoder::o_pixPat(Common::SeekableReadStream &stream) {
	// Draw with the pattern for black and white, which is always there too
	const uint16 type = stream.readUint16BE();
	o_pattern(stream);

	if (type == 2) {
		readColor(stream);
	} else {
		const PixMap pixMap = readPixMap(stream, false);
		Graphics::Palette palette(0);
		readColorTable(stream, palette);

		Graphics::Surface *pixels = readPixels(stream, pixMap, pixMap.bounds, true);
		if (pixels) {
			pixels->free();
			delete pixels;
		}
	}
}

void PICTDecoder::o_ovSize(Common::SeekableReadStream &stream) {
	_ovalSize = readPoint(stream);
}

void PICTDecoder::o_origin(Common::SeekableReadStream &stream) {
	const int16 dh = stream.readSint16BE();
	const int16 dv = stream.readSint16BE();
	_frame.translate(dh, dv);
}

void PICTDecoder::o_oldColor(Common::SeekableReadStream &stream) {
	// The colors of the original QuickDraw, as Color QuickDraw shows them
	Color color;
	const uint32 oldColor = stream.readUint32BE();

	switch (oldColor) {
	case 69:
		color = { 0xFC, 0xF3, 0x05 };
		break;

	case 137:
		color = { 0xF2, 0x08, 0x84 };
		break;

	case 205:
		color = { 0xDD, 0x08, 0x06 };
		break;

	case 273:
		color = { 0x02, 0xAB, 0xEA };
		break;

	case 341:
		color = { 0x00, 0x80, 0x11 };
		break;

	case 409:
		color = { 0x00, 0x00, 0xD4 };
		break;

	default:	// 33 is black and 30 is white. The first bit is the one for black and white screens
		color.r = color.g = color.b = (oldColor & 1) ? 0 : 0xFF;
		break;
	}

	if (_opcode == 0x000E)
		_foreColor = color;
	else
		_backColor = color;
}

void PICTDecoder::o_rgbColor(Common::SeekableReadStream &stream) {
	Color &color = (_opcode == 0x001A) ? _foreColor : (_opcode == 0x001B) ? _backColor : _opColor;
	color = readColor(stream);
}

void PICTDecoder::o_txSize(Common::SeekableReadStream &stream) {
	_textSize = stream.readUint16BE();
}

void PICTDecoder::o_txRatio(Common::SeekableReadStream &stream) {
	_textNumerator = readPoint(stream);
	_textDenominator = readPoint(stream);
}

void PICTDecoder::o_line(Common::SeekableReadStream &stream) {
	if (_opcode == 0x0020 || _opcode == 0x0022)
		_penPosition = readPoint(stream);

	Common::Point end;
	if (_opcode < 0x0022) {
		end = readPoint(stream);
	} else {
		end.x = _penPosition.x + stream.readSByte();
		end.y = _penPosition.y + stream.readSByte();
	}

	if (prepareSurface()) {
		drawLine(_penPosition, end);
		paintMask(_penPattern, _penMode);
	}

	_penPosition = end;
}

// Rectangles, round rectangles, ovals, arcs, polygons and regions
void PICTDecoder::o_shape(Common::SeekableReadStream &stream) {
	const int shape = _opcode >> 4;
	const int verb = _opcode & 7;
	const bool isSame = _opcode & 8;	// The same shape as last time

	if (shape <= 6) {
		if (!isSame)
			_lastRect = readRect(stream);
		if (shape == 6) {
			_startAngle = stream.readSint16BE();
			_arcAngle = stream.readSint16BE();
		}
	} else if (!isSame) {
		if (shape == 7) {
			const int size = stream.readUint16BE();
			readRect(stream);	// Bounds
			_lastPolygon.clear();
			for (int i = 10; i + 4 <= size && !stream.eos(); i += 4)
				_lastPolygon.push_back(readPoint(stream));
		} else {
			readRegion(stream, _lastRegion);
		}
	}

	if (verb > 4 || !prepareSurface())
		return;

	const bool isFrame = verb == 0;
	switch (shape) {
	case 3:
		drawRoundRect(Common::Point(), isFrame);
		break;

	case 4:
		drawRoundRect(_ovalSize, isFrame);
		break;

	case 5:
	case 6:
		drawRoundRect(Common::Point(0x7fff, 0x7fff), isFrame);
		if (shape == 6)
			cutArc();
		break;

	case 7:
		drawPolygon(isFrame);
		break;

	default:
		drawRegion(isFrame);
		break;
	}

	static const Pattern black = { { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff } };
	switch (verb) {
	case 0:	// Frame
	case 1:	// Paint
		paintMask(_penPattern, _penMode);
		break;
	case 2:	// Erase
		paintMask(_backPattern, kModePatCopy);
		break;
	case 3:	// Invert
		paintMask(black, kModeXor);
		break;
	default:	// Fill
		paintMask(_fillPattern, kModePatCopy);
		break;
	}
}

void PICTDecoder::o_text(Common::SeekableReadStream &stream) {
	// The position is relative to the start of the last text
	if (_opcode == 0x0028)
		_textPosition = readPoint(stream);
	if (_opcode == 0x0029 || _opcode == 0x002B)
		_textPosition.x += stream.readByte();
	if (_opcode == 0x002A || _opcode == 0x002B)
		_textPosition.y += stream.readByte();

	const Common::String text = stream.readPascalString(false);
	if (_fontManager && !text.empty() && prepareSurface())
		drawText(text);
}

void PICTDecoder::o_shortComment(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
}

void PICTDecoder::o_longComment(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
	skip(stream, stream.readUint16BE());
}

void PICTDecoder::o_opEndPic(Common::SeekableReadStream &stream) {
	// We've reached the end of the picture
	_continueParsing = false;
}

void PICTDecoder::o_headerOp(Common::SeekableReadStream &stream) {
	const uint16 version = stream.readUint16BE();
	stream.readUint16BE(); // Reserved
	const uint32 hRes = stream.readUint32BE();
	const uint32 vRes = stream.readUint32BE();
	const Common::Rect origResRect = readRect(stream);
	stream.readUint32BE(); // Reserved

	// The frame is always for 72 dpi, the drawing has the coordinates of the original resolution
	if (version == 0xFFFE && (hRes != 72 << 16 || vRes != 72 << 16) && !origResRect.isEmpty()) {
		_frame = origResRect;
		_clip = Region();
	}
}

// All CopyBits() opcodes: BitMaps, PixMaps with a palette and direct PixMaps, packed or not, with a region or not
void PICTDecoder::o_bits(Common::SeekableReadStream &stream) {
	const bool isDirect = _opcode >= 0x009A;
	PixMap pixMap = readRowBytes(stream, isDirect);
	const bool isBitMap = !isDirect && !(pixMap.rowBytes & 0x8000);
	pixMap.rowBytes &= 0x7fff;

	if (isBitMap) {
		pixMap.bounds = readRect(stream);
		pixMap.packType = 0;
		pixMap.pixelSize = 1;
	} else {
		const uint16 rowBytes = pixMap.rowBytes;
		pixMap = readPixMap(stream, false, false);
		pixMap.rowBytes = rowBytes;
	}

	Graphics::Palette palette(0);
	if (!isDirect && !isBitMap)
		readColorTable(stream, palette);

	const Common::Rect srcRect = readRect(stream);
	const Common::Rect dstRect = readRect(stream);
	const uint mode = stream.readUint16BE() & ~0x40; // Without dithering

	Region clip = _clip;
	if (_opcode & 1) {
		Region region;
		readRegion(stream, region);
		clip.intersect(region);
	}

	Graphics::Surface *pixels = readPixels(stream, pixMap, srcRect, _opcode >= 0x0098);
	if (!pixels)
		return;

	const Common::Rect dst = toSurface(dstRect);
	const Common::Rect all = toSurface(_frame);

	if (_isQuickTime || dst.isEmpty()) {
		// After QuickTime data it is only there for systems without QuickTime
	} else if (!isBitMap && (!_outputSurface || (mode == kModeCopy && dst.contains(all) && clip.isRect() && clip.bounds.contains(all)))) {
		// Nothing else can be seen. Leave it as it is, also its size, unless there is more to draw
		destroy();

		_outputSurface = pixels;
		_palette = palette;
		_isPixMapOnly = true;
		_pixMapRect = dst;
		_pixMapMode = mode;
		_pixMapClip = clip;
		return;
	} else if (prepareSurface()) {
		if (isBitMap)
			drawBitMap(*pixels, dst, mode, clip);
		else
			drawPixMap(*pixels, palette, dst, mode, clip);
	}

	pixels->free();
	delete pixels;
}

void PICTDecoder::o_compressedQuickTime(Common::SeekableReadStream &stream) {
	// OK, here's the fun. We get to completely change how QuickDraw draws
	// the data in PICT files: what follows is only for systems without QuickTime.
	if (_isPixMapOnly)
		prepareSurface();
	_isQuickTime = true;
	decodeCompressedQuickTime(stream);
}

bool PICTDecoder::loadStream(Common::SeekableReadStream &stream) {
	destroy();

	// Initialize opcodes to their normal state
	_opcodes.clear();
	setupOpcodes();

	_continueParsing = true;
	_isQuickTime = false;

	_clip = Region();
	_foreColor = _opColor = { 0, 0, 0 };
	_backColor = { 0xff, 0xff, 0xff };
	memset(_backPattern.data, 0, sizeof(_backPattern.data));
	memset(_penPattern.data, 0xff, sizeof(_penPattern.data));
	memset(_fillPattern.data, 0xff, sizeof(_fillPattern.data));

	_penPosition = _ovalSize = Common::Point();
	_penSize = Common::Point(1, 1);
	_penMode = kModePatCopy;
	_lastRect = Common::Rect();
	_lastPolygon.clear();
	_lastRegion = Region();

	_textFont = _textFace = _textSize = 0;
	_textMode = kModeOr;
	_spaceExtra = _charExtra = 0;
	_textPosition = _textNumerator = _textDenominator = Common::Point();
	_fontIds.clear();

	uint16 fileSize = stream.readUint16BE();
	readRect(stream);
	const uint16 version = stream.readUint16BE();

	// If we have no file size here, we probably have a PICT from a file
	// and not a resource. The other two bytes are the fileSize which we
	// don't actually need (and already read if from a resource).
	// The header of a file is not always empty, MacDraw stores its name there.
	const bool isResource = fileSize && (version == 0x0011 || version == 0x1101);
	stream.seek(MIN<int64>(isResource ? 2 : 512 + 2, stream.size()));

	_frame = _imageRect = readRect(stream);
	_imageRect.debugPrintC(8, kDebugLevelGGraphics, "PICTDecoder::loadStream(): loaded rect: ");

	// There may be NOPs before the version
	byte op = 0;
	while (op == 0 && !stream.eos())
		op = stream.readByte();
	_version = stream.readByte();

	if (op != 0x11 || (_version != 1 && (_version != 2 || stream.readByte() != 0xFF))) {
		warning("Cannot find PICT version opcode");
		return false;
	}

	for (uint32 opNum = 0; !stream.eos() && !stream.err() && stream.pos() < stream.size() && _continueParsing; opNum++) {
		// PICT v2 opcodes are two bytes
		uint16 opcode;

		if (_version != 1)
			opcode = stream.readUint16BE();
		else
			opcode = stream.readByte();

		if (opNum == 0 && _version == 2 && opcode != 0x0C00) {
			warning("Cannot find PICT header opcode");
			return false;
		}

		// Since opcodes are word-aligned, we need to mark our starting
		// position here.
		uint32 startPos = stream.pos();
		_opcode = opcode;

		for (uint32 i = 0; i < _opcodes.size(); i++) {
			if (_opcodes[i].op == opcode) {
				debugC(4, kDebugLevelGGraphics, "Running PICT opcode %04x '%s'", opcode, _opcodes[i].desc);
				(this->*(_opcodes[i].proc))(stream);
				break;
			} else if (i == _opcodes.size() - 1) {
				// Unknown opcode; attempt to continue forward
				warning("Unknown PICT opcode %04x", opcode);
				skipOpcode(stream);
			}
		}

		// Align
		if (_version == 2)
			skip(stream, (stream.pos() - startPos) & 1);
	}

	if (_isPixMapOnly && !_outputRect.isEmpty())
		prepareSurface();

	return _outputSurface;
}

PICTDecoder::PixMap PICTDecoder::readPixMap(Common::SeekableReadStream &stream, bool hasBaseAddr, bool hasRowBytes) {
	PixMap pixMap;

	if (hasRowBytes) {
		pixMap.baseAddr = hasBaseAddr ? stream.readUint32BE() : 0;
		uint16 rowBytes = stream.readUint16BE();
		pixMap.rowBytes = rowBytes & 0x7fff;
	}

	pixMap.bounds.top = stream.readUint16BE();
	pixMap.bounds.left = stream.readUint16BE();
	pixMap.bounds.bottom = stream.readUint16BE();
	pixMap.bounds.right = stream.readUint16BE();
	pixMap.pmVersion = stream.readUint16BE();
	pixMap.packType = stream.readUint16BE();
	pixMap.packSize = stream.readUint32BE();
	pixMap.hRes = stream.readUint32BE();
	pixMap.vRes = stream.readUint32BE();
	pixMap.pixelType = stream.readUint16BE();
	pixMap.pixelSize = stream.readUint16BE();
	pixMap.cmpCount = stream.readUint16BE();
	pixMap.cmpSize = stream.readUint16BE();
	pixMap.planeBytes = stream.readUint32BE();
	pixMap.pmTable = stream.readUint32BE();
	pixMap.pmReserved = stream.readUint32BE();
	return pixMap;
}

PICTDecoder::PixMap PICTDecoder::readRowBytes(Common::SeekableReadStream &stream, bool hasBaseAddr) {
	PixMap pixMap;
	pixMap.baseAddr = hasBaseAddr ? stream.readUint32BE() : 0;
	uint16 rowBytes = stream.readUint16BE();
	pixMap.rowBytes = rowBytes;
	return pixMap;
}

Common::Rect PICTDecoder::readRect(Common::SeekableReadStream &stream) {
	Common::Rect rect;
	rect.top = stream.readSint16BE();
	rect.left = stream.readSint16BE();
	rect.bottom = stream.readSint16BE();
	rect.right = stream.readSint16BE();
	return rect;
}

Common::Point PICTDecoder::readPoint(Common::SeekableReadStream &stream) {
	Common::Point point;
	point.y = stream.readSint16BE();
	point.x = stream.readSint16BE();
	return point;
}

PICTDecoder::Color PICTDecoder::readColor(Common::SeekableReadStream &stream) {
	Color color;
	color.r = stream.readUint16BE() >> 8;
	color.g = stream.readUint16BE() >> 8;
	color.b = stream.readUint16BE() >> 8;
	return color;
}

// Reads a region, which is a list of rows with the points where the inside changes
void PICTDecoder::readRegion(Common::SeekableReadStream &stream, Region &region) {
	const int64 start = stream.pos();
	const int size = stream.readUint16BE();
	const int64 end = MIN<int64>(start + MAX(size, 2), stream.size());
	const int width = _frame.right - _frame.left;
	const int height = _frame.bottom - _frame.top;

	region = Region();
	region.bounds = toSurface(readRect(stream));

	if (size > 10 && isValidSize(width, height) && isValidSize(getOutputWidth(), getOutputHeight())) {
		Common::Array<byte> row(width);
		region.width = width;
		region.mask.resize(width * height);

		int last = 0;
		while (stream.pos() < end) {
			const int16 y = stream.readSint16BE();
			for (const int next = (y == 0x7fff) ? height : MIN(y - _frame.top, height); last < next; last++)
				memcpy(&region.mask[last * width], row.data(), width);
			if (y == 0x7fff)
				break;

			while (stream.pos() < end) {
				const int16 left = stream.readSint16BE();
				if (left == 0x7fff)
					break;

				const int right = MIN(stream.readSint16BE() - _frame.left, width);
				for (int x = MAX(left - _frame.left, 0); x < right; x++)
					row[x] ^= 1;
			}
		}

		const int outputWidth = getOutputWidth();
		const int outputHeight = getOutputHeight();
		if (outputWidth != width || outputHeight != height) {
			Common::Array<byte> scaled(outputWidth * outputHeight);
			for (int y = 0; y < outputHeight; y++)
				for (int x = 0; x < outputWidth; x++)
					scaled[y * outputWidth + x] = region.mask[y * height / outputHeight * width + x * width / outputWidth];

			region.mask = scaled;
			region.width = outputWidth;
		}
	}

	stream.seek(end);
}

void PICTDecoder::Region::intersect(const Region &region) {
	if (!bounds.intersects(region.bounds)) {
		*this = Region();
		bounds = Common::Rect();
		return;
	}

	bounds.clip(region.bounds);
	if (isRect()) {
		mask = region.mask;
		width = region.width;
	} else if (!region.isRect()) {
		for (uint i = 0; i < mask.size(); i++)
			mask[i] &= region.mask[i];
	}
}

void PICTDecoder::readColorTable(Common::SeekableReadStream &stream, Graphics::Palette &palette) {
	// See https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-267.html
	stream.readUint32BE(); // seed
	stream.readUint16BE(); // flags
	const uint count = stream.readUint16BE() + 1;

	palette.resize(MIN<uint>(count, Graphics::PALETTE_COUNT), false);

	for (uint i = 0; i < count && !stream.eos(); i++) {
		stream.readUint16BE();
		byte r = stream.readUint16BE() >> 8;
		byte g = stream.readUint16BE() >> 8;
		byte b = stream.readUint16BE() >> 8;
		if (i < palette.size())
			palette.set(i, r, g, b);
	}
}

// Reads one row of PackBits data. The runs are of single bytes, or of words for 16-bit pixels
static void unpackRow(Common::SeekableReadStream &stream, uint count, byte *row, uint rowSize, uint unit) {
	const int64 end = MIN<int64>(stream.pos() + count, stream.size());
	uint pos = 0;

	while (stream.pos() < end) {
		const byte op = stream.readByte();
		const uint size = ((op & 0x80) ? 257 - op : op + 1) * unit;
		byte value[2] = { 0, 0 };

		if (op & 0x80)
			stream.read(value, unit);

		for (uint i = 0; i < size; i++, pos++) {
			const byte b = (op & 0x80) ? value[i % unit] : stream.readByte();
			if (pos < rowSize)
				row[pos] = b;
		}
	}

	stream.seek(end);
}

// Reads the pixels of a BitMap or PixMap within srcRect
Graphics::Surface *PICTDecoder::readPixels(Common::SeekableReadStream &stream, const PixMap &pixMap, const Common::Rect &srcRect, bool packed) {
	const int width = srcRect.right - srcRect.left;
	const int height = srcRect.bottom - srcRect.top;
	const int srcWidth = pixMap.bounds.right - pixMap.bounds.left;
	const int bits = pixMap.pixelSize;

	if (srcWidth <= 0 || !isValidSize(width, height)) {
		warning("PICTDecoder: Invalid size of a bitmap: %dx%d", width, height);
		_continueParsing = false;
		return nullptr;
	}

	Graphics::PixelFormat format;
	if (bits == 1 || bits == 2 || bits == 4 || bits == 8) {
		format = Graphics::PixelFormat::createFormatCLUT8();
	} else if (bits == 16) {
		format = Graphics::PixelFormat(2, 5, 5, 5, 0, 10, 5, 0, 0);
	} else if (bits == 32) {
		format = Graphics::PixelFormat::createFormatRGB24();
	} else {
		warning("PICTDecoder: Unsupported pixel size %d", bits);
		_continueParsing = false;
		return nullptr;
	}

	// The 32-bit pixels are split into planes when packed. The first component is
	// alpha if there are four. We ignore it since it seems to not be correct.
	// macOS does not ignore it, but then displays it incorrectly. Photoshop
	// does ignore it and displays it correctly.
	uint rowBytes = pixMap.rowBytes;
	int step = 4, first = 1, plane = 1;

	// NOTE: Compression 0 is "default". The format in SCI games is packed when 0
	// unless rowBytes is less than 8 in which case the pict can't be packed,
	// such as the shovel inventory icon in FPFP Mac. (bug #7059)
	if (pixMap.packType == 1 || rowBytes < 8)
		packed = false;

	if (bits == 32 && pixMap.packType == 2) { // Unpacked, no pad byte
		packed = false;
		rowBytes = rowBytes * 3 / 4;
		step = 3;
		first = 0;
	} else if (bits == 32 && packed) {
		step = 1;
		first = (pixMap.cmpCount == 4) ? srcWidth : 0;
		plane = srcWidth;
	}

	const uint rowSize = MAX<uint>(rowBytes, (srcWidth * bits + 7) / 8);
	Common::Array<byte> row(rowSize);

	Graphics::Surface *surface = new Graphics::Surface();
	surface->create(width, height, format);

	for (int y = pixMap.bounds.top; y < pixMap.bounds.bottom && !stream.eos(); y++) {
		memset(row.data(), 0, rowSize);

		if (packed)
			unpackRow(stream, (rowBytes > 250) ? stream.readUint16BE() : stream.readByte(), row.data(), rowSize, bits == 16 ? 2 : 1);
		else
			stream.read(row.data(), rowBytes);

		if (y < srcRect.top || y >= srcRect.bottom)
			continue;

		byte *dst = (byte *)surface->getBasePtr(0, y - srcRect.top);
		for (int i = 0; i < width; i++, dst += format.bytesPerPixel) {
			const int x = i + srcRect.left - pixMap.bounds.left;
			if (x < 0 || x >= srcWidth)
				continue;

			if (bits == 16) {
				WRITE_UINT16(dst, READ_BE_UINT16(&row[x * 2]));
			} else if (bits == 32) {
				for (int c = 0; c < 3; c++)
					dst[c] = row[x * step + first + c * plane];
			} else {
				*dst = (row[x * bits / 8] >> (8 - bits - x * bits % 8)) & ((1 << bits) - 1);
			}
		}
	}

	return surface;
}

double PICTDecoder::getScaleX() const {
	const int width = _frame.right - _frame.left;
	return width > 0 ? getOutputWidth() / (double)width : 1;
}

double PICTDecoder::getScaleY() const {
	const int height = _frame.bottom - _frame.top;
	return height > 0 ? getOutputHeight() / (double)height : 1;
}

// From the coordinates of the picture to those of the surface
int PICTDecoder::toSurfaceX(int x) const {
	return CLIP<int>((int)floor((x - _frame.left) * getScaleX() + 0.5), -0x8000, 0x7fff);
}

int PICTDecoder::toSurfaceY(int y) const {
	return CLIP<int>((int)floor((y - _frame.top) * getScaleY() + 0.5), -0x8000, 0x7fff);
}

// The size of the pen or of a corner. A pen does not vanish when it gets smaller
Common::Point PICTDecoder::toSurface(const Common::Point &size, bool isPen) const {
	Common::Point result(MIN<int>((int)floor(size.x * getScaleX() + 0.5), 0x7fff), MIN<int>((int)floor(size.y * getScaleY() + 0.5), 0x7fff));
	if (isPen && size.x > 0)
		result.x = MAX<int>(result.x, 1);
	if (isPen && size.y > 0)
		result.y = MAX<int>(result.y, 1);
	return result;
}

// Broken rectangles are empty
Common::Rect PICTDecoder::toSurface(const Common::Rect &rect) const {
	Common::Rect result;
	if (rect.isValidRect()) {
		result.left = toSurfaceX(rect.left);
		result.top = toSurfaceY(rect.top);
		result.right = toSurfaceX(rect.right);
		result.bottom = toSurfaceY(rect.bottom);
	}

	return result;
}

// Makes sure that there is a surface of the size of the picture to draw on. It has no palette
// as long as there are only BitMaps: 0 is white and 1 is black
bool PICTDecoder::prepareSurface() {
	if (_isQuickTime)
		return false;
	if (_outputSurface && !_isPixMapOnly)
		return true;

	const int width = getOutputWidth();
	const int height = getOutputHeight();
	if (!isValidSize(width, height)) {
		warning("PICTDecoder: Invalid size of the picture: %dx%d", width, height);
		return false;
	}

	const Common::Rect all(width, height);
	const bool hadPixMap = _isPixMapOnly;
	_isPixMapOnly = false;
	if (hadPixMap && _outputSurface->w == width && _outputSurface->h == height && _pixMapRect == all &&
			_pixMapMode == kModeCopy && _pixMapClip.isRect() && _pixMapClip.bounds.contains(all))
		return true;	// Everything is drawn

	Graphics::Surface *pixMap = _outputSurface;
	const Graphics::Palette palette = _palette;

	_outputSurface = new Graphics::Surface();
	_outputSurface->create(width, height, hadPixMap ? pixMap->format : Graphics::PixelFormat::createFormatCLUT8());
	_drawn = new Graphics::Surface();
	_drawn->create(width, height, Graphics::PixelFormat::createFormatCLUT8());

	if (hadPixMap) {
		// Not fillRect(), it does not know 24 bits
		// Without a white in a full palette the nearest one is enough, nothing is drawn there
		const bool isFull = _outputSurface->format.isCLUT8() && _palette.size() >= Graphics::PALETTE_COUNT;
		const uint32 white = isFull ? _palette.findBestColor(0xff, 0xff, 0xff) : findColor({ 0xff, 0xff, 0xff });
		for (int y = 0; y < height; y++)
			for (int x = 0; x < width; x++)
				_outputSurface->setPixel(x, y, white);

		drawPixMap(*pixMap, palette, _pixMapRect, _pixMapMode, _pixMapClip);
		pixMap->free();
		delete pixMap;
	}

	return true;
}

void PICTDecoder::createPalette() {
	if (_outputSurface->format.isCLUT8() && _palette.empty()) {
		_palette.resize(2, false);
		_palette.set(0, 0xff, 0xff, 0xff);
		_palette.set(1, 0, 0, 0);
	}
}

void PICTDecoder::convertToTrueColor() {
	createPalette();
	_outputSurface->convertToInPlace(Graphics::PixelFormat::createFormatRGB24(), _palette.data(), _palette.size());
	_palette.clear();
}

PICTDecoder::Color PICTDecoder::getColor(const Graphics::Surface &surface, const Graphics::Palette &palette, int x, int y) {
	const uint32 pixel = surface.getPixel(x, y);
	Color color;

	if (!surface.format.isCLUT8())
		surface.format.colorToRGB(pixel, color.r, color.g, color.b);
	else if (pixel < palette.size())
		palette.get(pixel, color.r, color.g, color.b);
	else
		color.r = color.g = color.b = pixel ? 0 : 0xff;

	return color;
}

// Returns the pixel for a color. The palette gets new colors, if it is full the picture becomes a true color one
uint32 PICTDecoder::findColor(const Color &color) {
	if (!_outputSurface->format.isCLUT8())
		return _outputSurface->format.RGBToColor(color.r, color.g, color.b);
	if (_palette.empty() && color.r == color.g && color.r == color.b && (color.r == 0 || color.r == 0xff))
		return color.r ? 0 : 1;

	createPalette();
	const uint pixel = _palette.find(color.r, color.g, color.b);
	if (pixel != Graphics::Palette::npos)
		return pixel;

	const uint size = _palette.size();
	if (size >= Graphics::PALETTE_COUNT) {
		convertToTrueColor();
		return _outputSurface->format.RGBToColor(color.r, color.g, color.b);
	}

	_palette.resize(size + 1, true);
	_palette.set(size, color.r, color.g, color.b);
	return size;
}

void PICTDecoder::setColor(int x, int y, const Color &color) {
	const uint32 pixel = findColor(color);	// May change the surface
	_outputSurface->setPixel(x, y, pixel);
	if (_drawn)
		_drawn->setPixel(x, y, 0xff);
}

static byte transfer(uint mode, byte src, byte dst, byte op) {
	switch (mode) {
	case kModeBlend:
		return (src * op + dst * (0xff - op)) / 0xff;

	case kModeAddPin:
		return MIN<int>(src + dst, op);

	case kModeAddOver:
		return src + dst;

	case kModeSubPin:
		return MAX<int>(dst - src, op);

	case kModeTransparent:
		return src;

	case kModeAdMax:
		return MAX(src, dst);

	case kModeSubOver:
		return dst - src;

	case kModeAdMin:
		return MIN(src, dst);

	default:
		break;
	}

	// The old modes are for bits which are set for black
	if (mode & 4)
		src = ~src;

	switch (mode & 3) {
	case 0:	// Copy
		return src;
	case 1:	// Or
		return src & dst;
	case 2:	// Xor
		return ~(src ^ dst);
	default:	// Bic
		return ~src | dst;
	}
}

void PICTDecoder::drawColor(int x, int y, const Color &src, uint mode) {
	if (mode == kModeTransparent && src.r == _backColor.r && src.g == _backColor.g && src.b == _backColor.b)
		return;

	const Color dst = getColor(*_outputSurface, _palette, x, y);
	const Color color = { transfer(mode, src.r, dst.r, _opColor.r), transfer(mode, src.g, dst.g, _opColor.g), transfer(mode, src.b, dst.b, _opColor.b) };
	setColor(x, y, color);
}

// Draws a pixel of a BitMap or a pattern, which takes the current colors
void PICTDecoder::drawBit(int x, int y, bool bit, uint mode) {
	if (mode >= kModeBlend && mode <= kModeAdMin) {
		drawColor(x, y, bit ? _foreColor : _backColor, mode);
		return;
	}

	if (mode & 4)
		bit = !bit;

	switch (mode & 3) {
	case 0:	// Copy
		setColor(x, y, bit ? _foreColor : _backColor);
		break;
	case 1:	// Or
		if (bit)
			setColor(x, y, _foreColor);
		break;
	case 2:	// Xor
		if (bit)
			drawColor(x, y, { 0, 0, 0 }, kModeXor);
		break;
	default:	// Bic
		if (bit)
			setColor(x, y, _backColor);
		break;
	}
}

void PICTDecoder::drawBitMap(const Graphics::Surface &bitMap, const Common::Rect &dst, uint mode, const Region &clip) {
	const int width = dst.right - dst.left;
	const int height = dst.bottom - dst.top;

	for (int y = MAX<int>(dst.top, 0); y < MIN<int>(dst.bottom, _outputSurface->h); y++)
		for (int x = MAX<int>(dst.left, 0); x < MIN<int>(dst.right, _outputSurface->w); x++)
			if (clip.contains(x, y))
				drawBit(x, y, bitMap.getPixel((x - dst.left) * bitMap.w / width, (y - dst.top) * bitMap.h / height), mode);
}

void PICTDecoder::drawPixMap(const Graphics::Surface &pixMap, const Graphics::Palette &palette, const Common::Rect &dst, uint mode, const Region &clip) {
	const int width = dst.right - dst.left;
	const int height = dst.bottom - dst.top;

	if (!pixMap.format.isCLUT8() && _outputSurface->format != pixMap.format)
		convertToTrueColor();

	// Strips of the same picture keep the pixels as they are
	const bool isSame = mode == kModeCopy && pixMap.format == _outputSurface->format && palette == _palette;

	for (int y = MAX<int>(dst.top, 0); y < MIN<int>(dst.bottom, _outputSurface->h); y++) {
		for (int x = MAX<int>(dst.left, 0); x < MIN<int>(dst.right, _outputSurface->w); x++) {
			if (!clip.contains(x, y))
				continue;

			const int srcX = (x - dst.left) * pixMap.w / width;
			const int srcY = (y - dst.top) * pixMap.h / height;
			if (isSame) {
				_outputSurface->setPixel(x, y, pixMap.getPixel(srcX, srcY));
				if (_drawn)
					_drawn->setPixel(x, y, 0xff);
			} else {
				drawColor(x, y, getColor(pixMap, palette, srcX, srcY), mode);
			}
		}
	}
}

// The shapes are drawn into a mask first, which is then painted with a pattern
void PICTDecoder::fillMask(int left, int top, int right, int bottom, byte value) {
	left = MAX(left, 0);
	top = MAX(top, 0);
	right = MIN<int>(right, _outputSurface->w);
	bottom = MIN<int>(bottom, _outputSurface->h);
	if (left >= right || top >= bottom)
		return;

	if (_mask.empty())
		_mask.resize(_outputSurface->w * _outputSurface->h);
	for (int y = top; y < bottom; y++)
		memset(&_mask[y * _outputSurface->w + left], value, right - left);

	const Common::Rect rect(left, top, right, bottom);
	if (_maskRect.isEmpty())
		_maskRect = rect;
	else
		_maskRect.extend(rect);
}

void PICTDecoder::paintMask(const Pattern &pattern, uint mode) {
	createPalette();

	for (int y = _maskRect.top; y < _maskRect.bottom; y++) {
		byte *mask = &_mask[y * _outputSurface->w];
		for (int x = _maskRect.left; x < _maskRect.right; x++) {
			if (mask[x] && !_onlyBitmaps && _clip.contains(x, y))
				drawBit(x, y, pattern.data[(y + _outputRect.top) & 7] & (0x80 >> ((x + _outputRect.left) & 7)), mode);
			mask[x] = 0;
		}
	}

	_maskRect = Common::Rect();
}

// The pen hangs to the right and below the points of a line. Like in QuickDraw a row gets the pixel at the middle
// of its part of the line. In flat lines it gets the pixels up to the step, which belongs to the lower row
void PICTDecoder::drawLine(const Common::Point &start, const Common::Point &end) {
	int x1 = toSurfaceX(start.x), y1 = toSurfaceY(start.y), x2 = toSurfaceX(end.x), y2 = toSurfaceY(end.y);
	if (y1 > y2) {
		SWAP(x1, x2);
		SWAP(y1, y2);
	}

	const Common::Point pen = toSurface(_penSize, true);
	const int left = MIN(x1, x2), right = MAX(x1, x2);
	if (y1 == y2) {
		fillMask(left, y1, right + pen.x, y1 + pen.y);
		return;
	}

	const int64 slope = (int64)(x2 - x1) * 65536 / (y2 - y1);
	const int64 half = slope >> 1;
	for (int y = MAX(y1, -pen.y); y <= MIN<int>(y2, _outputSurface->h - 1); y++) {
		const int64 middle = (int64)x1 * 65536 + 32768 + slope * (y - y1);
		int from = (middle + half) >> 16, to = from;
		if (slope >= 65536) {
			from = (middle - half) >> 16;
			to--;
		} else if (slope < -65536) {
			from++;
			to = (middle - half) >> 16;
		}

		fillMask(MAX(from, left), y, MIN(to, right) + pen.x, y + pen.y);
	}
}

// Draws the last rectangle with corners of an oval of the given size. If this is as large as the rectangle, it is an oval.
// Graphics::Primitives has only circles for corners, and its ellipses overflow when they are large
void PICTDecoder::drawRoundRect(const Common::Point &ovalSize, bool isFrame) {
	const Common::Rect rect = toSurface(_lastRect);
	int left = rect.left, top = rect.top, right = rect.right, bottom = rect.bottom;
	const Common::Point corner = toSurface(ovalSize, false), pen = toSurface(_penSize, true);
	int ovalWidth = MIN<int>(corner.x, right - left);
	int ovalHeight = MIN<int>(corner.y, bottom - top);

	// A frame is what the pen leaves when the inside is cut out
	for (int i = 0; i < (isFrame ? 2 : 1); i++) {
		for (int y = MAX(top, 0); y < MIN<int>(bottom, _outputSurface->h); y++) {
			// Twice the distance of the middle of the row to the middle of the oval, if the row has corners
			const int row = MIN(y - top, bottom - 1 - y);
			const double distance = ovalHeight - 1 - 2 * row;
			int inset = 0;
			if (ovalWidth > 0 && distance > 0) {
				// QuickDraw takes the pixels whose middle is in the oval, and a little more
				const double limit = ((double)ovalHeight * ovalHeight - distance * distance + 1) * ovalWidth * ovalWidth;
				inset = (int)(ovalWidth / 2.0 * (1 - sqrt(1 - distance * distance / ((double)ovalHeight * ovalHeight))));
				inset = MAX(inset - 1, 0);
				for (double x = ovalWidth - 1 - 2 * inset; x > 0 && x * x * ovalHeight * ovalHeight > limit; x -= 2)
					inset++;
			}

			fillMask(left + inset, y, right - inset, y + 1, !i);
		}

		left += pen.x;
		top += pen.y;
		right -= pen.x;
		bottom -= pen.y;
		ovalWidth -= 2 * pen.x;
		ovalHeight -= 2 * pen.y;
	}
}

// Leaves only the part of an oval between two angles, which start at the top and go clockwise.
// 45 degrees are always at the corner of the rectangle
// and the edges go through its middle in whole pixels
void PICTDecoder::cutArc() {
	const Common::Rect rect = toSurface(_lastRect);
	int start = ((_arcAngle < 0) ? _startAngle + _arcAngle : _startAngle) % 360;
	if (start < 0)
		start += 360;
	const int end = start + ABS<int>(_arcAngle);
	if (end - start >= 360 || rect.isEmpty())
		return;

	const int middleX = rect.left + (rect.right - rect.left) / 2;
	const int middleY = rect.top + (rect.bottom - rect.top) / 2;
	const int64 ratio = (int64)(rect.right - rect.left) * 65536 / (rect.bottom - rect.top);	// 16.16 like in QuickDraw
	for (int y = _maskRect.top; y < _maskRect.bottom; y++) {
		byte *mask = &_mask[y * _outputSurface->w];

		// Half of the oval, 180 degrees around the top or the bottom. The arc can begin and end in the same one.
		// Clockwise is to the left in the lower half
		const bool isUpper = y < middleY;
		int left[3], right[3], count = 0;
		for (int center = isUpper ? 0 : 180; center - 90 < end; center += 360) {
			const int from = MAX(start, center - 90) - center, to = MIN(end, center + 90) - center;
			if (from >= to)
				continue;

			int edges[2];
			for (int i = 0; i < 2; i++) {
				const int angle = i ? to : from;
				if (ABS(angle) == 90) {
					edges[i] = (angle < 0) == isUpper ? _maskRect.left : _maskRect.right;
				} else {
					const int64 slope = ((int64)floor(tan(angle * M_PI / 180) * 65536 + 0.5) * ratio + 0x8000) >> 16;
					edges[i] = (int)CLIP<int64>(middleX + ((slope * (middleY - y)) >> 16), _maskRect.left, _maskRect.right);
				}
			}

			left[count] = edges[isUpper ? 0 : 1];
			right[count++] = edges[isUpper ? 1 : 0];
		}

		for (int x = _maskRect.left; x < _maskRect.right; x++) {
			bool isInside = false;
			for (int i = 0; i < count; i++)
				isInside |= x >= left[i] && x < right[i];
			if (!isInside)
				mask[x] = 0;
		}
	}
}

void PICTDecoder::drawPolygon(bool isFrame) {
	if (_lastPolygon.empty())
		return;

	if (isFrame) {
		for (uint i = 1; i < _lastPolygon.size(); i++)
			drawLine(_lastPolygon[i - 1], _lastPolygon[i]);
		return;
	}

	// The edges are at the middle of the rows. Unlike in Graphics::Primitives,
	// the pixels to the right and below of the last point do not belong to the polygon
	Common::Array<Common::Point> points;
	for (const Common::Point &point : _lastPolygon)
		points.push_back(Common::Point(toSurfaceX(point.x), toSurfaceY(point.y)));

	Common::Array<int> nodes;
	for (int y = 0; y < _outputSurface->h; y++) {
		nodes.clear();

		for (uint i = 0; i < points.size(); i++) {
			Common::Point a = points[i], b = points[(i + 1) % points.size()];
			if (a.y > b.y)
				SWAP(a, b);
			if (y < a.y || y >= b.y)
				continue;

			// QuickDraw takes the next row for the steep edges which go to the right, and one more pixel for the flat ones to the left
			const int64 slope = (int64)(b.x - a.x) * 65536 / (b.y - a.y);
			const int64 offset = (slope >> 1) + ((slope > 0 && slope < 65536) ? slope : (slope < -65536) ? 65536 : 0);
			nodes.push_back((int)(((int64)a.x * 65536 + 32768 + slope * (y - a.y) + offset) >> 16));
		}

		Common::sort(nodes.begin(), nodes.end());
		for (uint i = 0; i + 1 < nodes.size(); i += 2)
			fillMask(nodes[i], y, nodes[i + 1], y + 1);
	}
}

void PICTDecoder::drawRegion(bool isFrame) {
	// shortcut: the frame of a region is at most 16 pixels thick, use the distance to the edge if there are thicker ones
	const Common::Point pen = toSurface(_penSize, true);
	const int penWidth = isFrame ? CLIP<int>(pen.x, 0, 16) : 0;
	const int penHeight = isFrame ? CLIP<int>(pen.y, 0, 16) : 0;

	for (int y = 0; y < _outputSurface->h; y++) {
		for (int x = 0; x < _outputSurface->w; x++) {
			if (!_lastRegion.contains(x, y))
				continue;

			bool isInside = isFrame;
			for (int dy = -penHeight; dy <= penHeight && isInside; dy++)
				for (int dx = -penWidth; dx <= penWidth && isInside; dx++)
					isInside = _lastRegion.contains(x + dx, y + dy);

			if (!isInside)
				fillMask(x, y, x + 1, y + 1);
		}
	}
}

void PICTDecoder::drawText(const Common::String &text) {
	if (_onlyBitmaps)
		return;

	double scaleX = getScaleX(), scaleY = getScaleY();
	if (_textNumerator.x > 0 && _textDenominator.x > 0)
		scaleX = scaleX * _textNumerator.x / _textDenominator.x;
	if (_textNumerator.y > 0 && _textDenominator.y > 0)
		scaleY = scaleY * _textNumerator.y / _textDenominator.y;
	const int size = CLIP((int)((_textSize ? _textSize : 12) * scaleY), 1, 512);

	// The height makes the size of the font, for another ratio of the width the text is stretched
	const double stretch = CLIP(scaleX / scaleY, 0.01, 100.0);

	const int id = _fontIds.getValOrDefault(_textFont, _textFont);
	const Graphics::Font *font = _fontManager->getFont(Graphics::MacFont(id, size, _textFace & ~Graphics::kMacFontUnderline));
	if (!font)
		return;

	const Common::U32String chars = text.decode(Common::kMacRoman);
	const bool isUnicode = _fontManager->isUnicodeFont(font);
	const int left = toSurfaceX(_textPosition.x);
	const int baseLine = toSurfaceY(_textPosition.y);
	const int top = baseLine - font->getFontAscent();
	const int bottom = top + font->getFontHeight();
	if (bottom <= 0 || top >= _outputSurface->h)
		return;

	// The characters are one more mask, outlines and italics may leave the box of the text
	fillMask(0, top - size, _outputSurface->w, bottom + size, 0);
	Graphics::Surface mask;
	mask.init(_outputSurface->w, _outputSurface->h, _outputSurface->w, _mask.data(), Graphics::PixelFormat::createFormatCLUT8());

	const bool isStretched = fabs(stretch - 1) > 0.001;
	Graphics::Surface unstretched;
	if (isStretched)
		unstretched.create(CLIP((int)ceil(mask.w / stretch), 1, 0x7fff), mask.h, mask.format);
	Graphics::Surface *target = isStretched ? &unstretched : &mask;

	double x = left / stretch;
	uint32 last = 0;
	for (uint i = 0; i < text.size(); i++) {
		const uint32 c = isUnicode ? (uint32)chars[i] : (byte)text[i];
		x += font->getKerningOffset(last, c);
		if (x > -0x4000 && x < target->w)
			font->drawChar(target, c, (int)floor(x), top, 1);
		x += font->getCharWidth(c) + ((text[i] == ' ') ? _spaceExtra * scaleY : _charExtra * size);
		last = c;
	}

	if (isStretched) {
		x *= stretch;
		for (int y = MAX(top - size, 0); y < MIN<int>(bottom + size, mask.h); y++)
			for (int col = 0; col < mask.w; col++)
				mask.setPixel(col, y, unstretched.getPixel(MIN<int>((int)(col / stretch), unstretched.w - 1), y));

		unstretched.free();
	}

	// The line goes through the extra space too, which the font does not know
	if (_textFace & Graphics::kMacFontUnderline)
		fillMask(left, baseLine + 1, (int)CLIP<double>(x, 0, mask.w), baseLine + 2);

	// These two modes draw the background of the text too
	if (_textMode == kModeCopy || _textMode == (kModeCopy | 4)) {
		const int right = (int)CLIP<double>(x, 0, mask.w);
		for (int y = MAX(top, 0); y < MIN<int>(bottom, mask.h); y++)
			for (int col = MAX(left, 0); col < right; col++)
				if (!mask.getPixel(col, y) && _clip.contains(col, y))
					drawBit(col, y, false, _textMode);
	}

	static const Pattern solid = { { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff } };
	paintMask(solid, _textMode);
}

// Compressed QuickTime details can be found here:
// https://developer.apple.com/library/archive/documentation/QuickTime/RM/CompressDecompress/ImageComprMgr/B-Chapter/2TheImageCompression.html
// https://developer.apple.com/library/archive/documentation/QuickTime/RM/CompressDecompress/ImageComprMgr/F-Chapter/6WorkingwiththeImage.html
void PICTDecoder::decodeCompressedQuickTime(Common::SeekableReadStream &stream) {
	// First, read all the fields from the opcode
	uint32 dataSize = stream.readUint32BE();
	uint32 startPos = stream.pos();

	/* uint16 version = */ stream.readUint16BE();

	// Read in the display matrix
	uint32 matrix[3][3];
	for (uint32 i = 0; i < 3; i++)
		for (uint32 j = 0; j < 3; j++)
			matrix[i][j] = stream.readUint32BE();

	// We currently only support offseting images vertically from the matrix
	const int yOffset = (int16)(matrix[2][1] >> 16) - _imageRect.top;

	uint32 matteSize = stream.readUint32BE();
	skip(stream, 8); // matte rect
	/* uint16 transferMode = */ stream.readUint16BE();
	skip(stream, 8); // src rect
	/* uint32 accuracy = */ stream.readUint32BE();
	uint32 maskSize = stream.readUint32BE();

	// Skip the matte and mask
	skip(stream, (int64)matteSize + maskSize);

	// Now we've reached the image descriptor, so read the relevant data from that
	uint32 idStart = stream.pos();
	uint32 idSize = stream.readUint32BE();
	uint32 codecTag = stream.readUint32BE();
	skip(stream, 24); // miscellaneous stuff

	uint16 width = stream.readUint16BE();
	uint16 height = stream.readUint16BE();
	skip(stream, 8); // resolution, dpi
	uint32 imageSize = stream.readUint32BE();
	skip(stream, 34);
	uint16 bitsPerPixel = stream.readUint16BE();
	skip(stream, MAX<int64>(idSize - (stream.pos() - idStart), 0)); // more useless stuff

	Common::SeekableSubReadStream imageStream(&stream, stream.pos(), MIN<int64>(stream.pos() + imageSize, stream.size()));

	Codec *codec = isValidSize(width, height) ? createQuickTimeCodec(codecTag, width, height, bitsPerPixel) : nullptr;
	const Graphics::Surface *surface = codec ? codec->decodeFrame(imageStream) : nullptr;

	if (surface && !_outputSurface && isValidSize(_imageRect.right - _imageRect.left, _imageRect.bottom - _imageRect.top)) {
		_outputSurface = new Graphics::Surface();
		_outputSurface->create(_imageRect.width(), _imageRect.height(), surface->format);
	}

	if (!surface || !_outputSurface || (surface->format.isCLUT8() && !_outputSurface->format.isCLUT8())) {
		warning("PICTDecoder::decodeCompressedQuickTime(): Could not decode data");
		destroy();
		delete codec;
		_continueParsing = false;
		return;
	}

	if (_outputSurface->format != surface->format) {
		// Something was drawn before
		createPalette();
		_outputSurface->convertToInPlace(surface->format, _palette.data(), _palette.size());
		_palette.clear();
	}

	const int copyWidth = MIN<int>(surface->w, _outputSurface->w);
	for (int y = MAX(-yOffset, 0); y < surface->h && y + yOffset < _outputSurface->h; y++)
		memcpy(_outputSurface->getBasePtr(0, y + yOffset), surface->getBasePtr(0, y), copyWidth * surface->format.bytesPerPixel);

	stream.seek(MIN<int64>((int64)startPos + dataSize, stream.size()));
	delete codec;
}

} // End of namespace Image
