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

#include "common/debug.h"
#include "common/endian.h"
#include "common/stream.h"
#include "common/substream.h"
#include "common/textconsole.h"
#include "graphics/surface.h"

namespace Image {

// Broken data must not lead to huge surfaces
static const int kMaxPixels = 0x2000000;

// The PICT code is based off of the QuickDraw specs:
// https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-461.html
// https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-269.html

PICTDecoder::PICTDecoder() : _outputSurface(nullptr), _palette(0), _opcode(0), _isQuickTime(false), _version(2) {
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
}

#define OPCODE(a, b, c) _opcodes.push_back(PICTOpcode(a, &PICTDecoder::b, c))

void PICTDecoder::setupOpcodes() {
	OPCODE(0x0000, o_nop, "NOP");
	OPCODE(0x0001, o_clip, "Clip");
	OPCODE(0x0003, o_txFont, "TxFont");
	OPCODE(0x0004, o_txFace, "TxFace");
	OPCODE(0x0007, o_pnSize, "PnSize");
	OPCODE(0x0009, o_pnPat, "PnPat");
	OPCODE(0x000D, o_txSize, "TxSize");
	OPCODE(0x0010, o_txRatio, "TxRatio");
	OPCODE(0x0011, o_versionOp, "VersionOp");
	OPCODE(0x001E, o_nop, "DefHilite");
	OPCODE(0x0022, o_shortLine, "ShortLine");
	OPCODE(0x0023, o_shortLineFrom, "ShortLineFrom");
	OPCODE(0x0028, o_longText, "LongText");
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
	OPCODE(0x1101, o_versionOp1, "VersionOp1");
	OPCODE(0x8200, o_compressedQuickTime, "CompressedQuickTime");
}

#undef OPCODE

void PICTDecoder::o_nop(Common::SeekableReadStream &) {
	// Nothing to do
}

// The data of the drawing opcodes which are not supported must not be taken for further opcodes
void PICTDecoder::skipDrawingOpcode(Common::SeekableReadStream &stream, uint16 opcode) {
	int size = 0;

	switch (opcode) {
	case 0x0005:	// TxMode
	case 0x0008:	// PnMode
	case 0x0015:	// PnLocHFrac
	case 0x0016:	// ChExtra
		size = 2;
		break;
	case 0x0006:	// SpExtra
	case 0x000B:	// OvSize
	case 0x000C:	// Origin
	case 0x000E:	// FgColor
	case 0x000F:	// BkColor
	case 0x0021:	// LineFrom
		size = 4;
		break;
	case 0x001A:	// RGBFgCol
	case 0x001B:	// RGBBkCol
	case 0x001D:	// HiliteColor
	case 0x001F:	// OpColor
		size = 6;
		break;
	case 0x0002:	// BkPat
	case 0x000A:	// FillPat
	case 0x0020:	// Line
		size = 8;
		break;
	case 0x0029:	// DHText
	case 0x002A:	// DVText
		stream.skip(1);
		size = stream.readByte();
		break;
	case 0x002B:	// DHDVText
		stream.skip(2);
		size = stream.readByte();
		break;
	case 0x002C:	// FontName
	case 0x002D:	// LineJustify
	case 0x002E:	// GlyphState
		size = stream.readUint16BE();
		break;
	default:
		if (opcode >= 0x0030 && opcode < 0x0090) {
			// Eight opcodes with a new shape, then eight with the same one as before
			const bool isSame = opcode & 8;
			if (opcode < 0x0060)		// Rectangle, round rectangle, oval
				size = isSame ? 0 : 8;
			else if (opcode < 0x0070)	// Arc, the angles are always there
				size = isSame ? 4 : 12;
			else if (!isSame)		// Polygon, region
				size = MAX<int>(stream.readUint16BE() - 2, 0);
		}
		break;
	}

	stream.skip(MIN<int64>(size, stream.size() - stream.pos()));
}

void PICTDecoder::o_clip(Common::SeekableReadStream &stream) {
	// Ignore
	int size = stream.readUint16BE();
	debugC(3, kDebugLevelGGraphics, "CLIP: size is %d", size);
	if (size >= 10) {
		int x1 = stream.readSint16BE();
		int y1 = stream.readSint16BE();
		int x2 = stream.readSint16BE();
		int y2 = stream.readSint16BE();
		debugC(3, kDebugLevelGGraphics, "CLIP: RECT encountered: %d %d %d %d", x1, y1, x2, y2);
		stream.skip(size - 10);
		debugC(3, kDebugLevelGGraphics, "CLIP: skipped %d bytes", size - 10);
	} else {
		stream.skip(size - 2);
		debugC(3, kDebugLevelGGraphics, "CLIP: skipped %d bytes", size - 2);
	}
}

void PICTDecoder::o_txFont(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
}

void PICTDecoder::o_txFace(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readByte();
}

void PICTDecoder::o_pnSize(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
	stream.readUint16BE();
}

void PICTDecoder::o_pnPat(Common::SeekableReadStream &stream) {
	for (int i = 0; i < 8; i++) {
		_penPattern[i] = stream.readByte();
	}
}

void PICTDecoder::o_txSize(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
}

void PICTDecoder::o_txRatio(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
	stream.readUint16BE();
	stream.readUint16BE();
	stream.readUint16BE();
}

void PICTDecoder::o_versionOp(Common::SeekableReadStream &stream) {
	// We only support v2 extended
	if (stream.readUint16BE() != 0x02FF)
		error("Unknown PICT version");
	else
		_version = 2;
}

void PICTDecoder::o_versionOp1(Common::SeekableReadStream& stream) {
	_version = 1;
}

void PICTDecoder::o_shortLine(Common::SeekableReadStream &stream) {
	// Read the pen location (pnLoc)
	int16 pnLocX = stream.readSint16BE();
	int16 pnLocY = stream.readSint16BE();

	// Update the current pen position
	_currentPenPosition.x = pnLocX;
	_currentPenPosition.y = pnLocY;

	// Read the relative coordinates for the end of the line (dh, dv)
	int8 dh = stream.readByte(); // Delta horizontal
	int8 dv = stream.readByte(); // Delta vertical

	// Calculate the end position of the line
	int16 endX = pnLocX + dh;
	int16 endY = pnLocY + dv;

	// Draw the line from the current pen location to the new position
	//drawLine(pnLocX, pnLocY, endX, endY);

	// Update the pen position
	_currentPenPosition.x = endX;
	_currentPenPosition.y = endY;
}

void PICTDecoder::o_shortLineFrom(Common::SeekableReadStream &stream) {
	// Read the relative coordinates (dh, dv)
	int8 dh = stream.readByte(); // Delta horizontal
	int8 dv = stream.readByte(); // Delta vertical

	// Calculate the new pen position
	int16 newX = _currentPenPosition.x + dh;
	int16 newY = _currentPenPosition.y + dv;

	// Draw the line from the current pen position to the new position
	//drawLine(_currentPenPosition.x, _currentPenPosition.y, newX, newY);

	// Update the pen position
	_currentPenPosition.x = newX;
	_currentPenPosition.y = newY;
}

void PICTDecoder::o_longText(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
	stream.readUint16BE();
	stream.skip(stream.readByte());
}

void PICTDecoder::o_shortComment(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
}

void PICTDecoder::o_longComment(Common::SeekableReadStream &stream) {
	// Ignore
	stream.readUint16BE();
	stream.skip(stream.readUint16BE());
}

void PICTDecoder::o_opEndPic(Common::SeekableReadStream &stream) {
	// We've reached the end of the picture
	_continueParsing = false;
}

void PICTDecoder::o_headerOp(Common::SeekableReadStream &stream) {
	// Read the basic header, but we don't really have to do anything with it
	/* uint16 version = */ stream.readUint16BE();
	stream.readUint16BE(); // Reserved
	/* uint32 hRes = */ stream.readUint32BE();
	/* uint32 vRes = */ stream.readUint32BE();
	Common::Rect origResRect;
	origResRect.top = stream.readUint16BE();
	origResRect.left = stream.readUint16BE();
	origResRect.bottom = stream.readUint16BE();
	origResRect.right = stream.readUint16BE();
	stream.readUint32BE(); // Reserved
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
	/* uint16 mode = */ stream.readUint16BE();

	if (_opcode & 1)	// Region
		stream.skip(MAX<int>(stream.readUint16BE() - 2, 0));

	Graphics::Surface *pixels = readPixels(stream, pixMap, srcRect, _opcode >= 0x0098);
	if (!pixels)
		return;

	if (_isQuickTime) {
		// Only there for systems without QuickTime
	} else if (isBitMap) {
		if (!_outputSurface) {
			_outputSurface = new Graphics::Surface();
			_outputSurface->create(_imageRect.width(), _imageRect.height(), Graphics::PixelFormat::createFormatCLUT8());
		}

		const Common::Rect outputRect(_outputSurface->w, _outputSurface->h);
		const int xOff = dstRect.left - _imageRect.left;
		const int yOff = dstRect.top - _imageRect.top;
		for (int y = 0; y < pixels->h; y++)
			for (int x = 0; x < pixels->w; x++)
				if (outputRect.contains(x + xOff, y + yOff))
					_outputSurface->setPixel(x + xOff, y + yOff, pixels->getPixel(x, y));
	} else {
		destroy();
		_outputSurface = pixels;
		_palette = palette;
		return;
	}

	pixels->free();
	delete pixels;
}

void PICTDecoder::o_compressedQuickTime(Common::SeekableReadStream &stream) {
	// OK, here's the fun. We get to completely change how QuickDraw draws
	// the data in PICT files: what follows is only for systems without QuickTime.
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
	_version = 2;

	uint16 fileSize = stream.readUint16BE();

	// If we have no file size here, we probably have a PICT from a file
	// and not a resource. The other two bytes are the fileSize which we
	// don't actually need (and already read if from a resource).
	if (!fileSize)
		stream.seek(512 + 2);

	_imageRect = readRect(stream);
	_imageRect.debugPrintC(8, kDebugLevelGGraphics, "PICTDecoder::loadStream(): loaded rect: ");

	// NOTE: This is only a subset of the full PICT format.
	//     - Only V2 (Extended) Images Supported
	//     - CompressedQuickTime compressed data is supported
	//     - DirectBitsRect/PackBitsRect compressed data is supported
	for (uint32 opNum = 0; !stream.eos() && !stream.err() && stream.pos() < stream.size() && _continueParsing; opNum++) {
		// PICT v2 opcodes are two bytes
		uint16 opcode;

		if (_version != 1)
			opcode = stream.readUint16BE();
		else
			opcode = stream.readByte();

		if (opNum == 0 && (opcode != 0x0011 && opcode != 0x1101)) {
			warning("Cannot find PICT version opcode");
			return false;
		} else if (opNum == 1 && _version == 2 && opcode != 0x0C00) {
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
				skipDrawingOpcode(stream, opcode);
			}
		}

		// Align
		if (_version == 2)
			stream.skip((stream.pos() - startPos) & 1);
	}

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

	if (width <= 0 || height <= 0 || srcWidth <= 0 || width * (int64)height > kMaxPixels) {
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
	uint16 xOffset = 0;
	uint16 yOffset = matrix[2][1] >> 16;

	uint32 matteSize = stream.readUint32BE();
	stream.skip(8); // matte rect
	/* uint16 transferMode = */ stream.readUint16BE();
	stream.skip(8); // src rect
	/* uint32 accuracy = */ stream.readUint32BE();
	uint32 maskSize = stream.readUint32BE();

	// Skip the matte and mask
	stream.skip(matteSize + maskSize);

	// Now we've reached the image descriptor, so read the relevant data from that
	uint32 idStart = stream.pos();
	uint32 idSize = stream.readUint32BE();
	uint32 codecTag = stream.readUint32BE();
	stream.skip(24); // miscellaneous stuff
	uint16 width = stream.readUint16BE();
	uint16 height = stream.readUint16BE();
	stream.skip(8); // resolution, dpi
	uint32 imageSize = stream.readUint32BE();
	stream.skip(34);
	uint16 bitsPerPixel = stream.readUint16BE();
	stream.skip(idSize - (stream.pos() - idStart)); // more useless stuff

	Common::SeekableSubReadStream imageStream(&stream, stream.pos(), stream.pos() + imageSize);

	Codec *codec = createQuickTimeCodec(codecTag, width, height, bitsPerPixel);
	if (!codec)
		error("Unhandled CompressedQuickTime format");

	const Graphics::Surface *surface = codec->decodeFrame(imageStream);

	if (!surface)
		error("PICTDecoder::decodeCompressedQuickTime(): Could not decode data");

	if (!_outputSurface) {
		_outputSurface = new Graphics::Surface();
		_outputSurface->create(_imageRect.width(), _imageRect.height(), surface->format);
	}
	assert(_outputSurface->format == surface->format);

	Common::Rect outputRect(surface->w, surface->h);
	outputRect.translate(xOffset, yOffset);
	outputRect.clip(_imageRect);

	for (uint16 y = 0; y < outputRect.height(); y++)
		memcpy(_outputSurface->getBasePtr(outputRect.left, y + outputRect.top), surface->getBasePtr(0, y), outputRect.width() * surface->format.bytesPerPixel);

	stream.seek(startPos + dataSize);
	delete codec;
}

} // End of namespace Image
