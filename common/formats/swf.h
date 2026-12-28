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

#ifndef COMMON_FORMATS_SWF_H
#define COMMON_FORMATS_SWF_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

namespace Common {

/**
 * @defgroup common_swf SWF files
 * @ingroup common
 *
 * @brief API for reading Flash movies: numbers, tags and shapes.
 *
 * All sizes and places are twips, 1/20 of a pixel.
 * @{
 */

/** Tags which are of use for more than one engine. */
enum SWFTagType {
	kSWFEnd = 0,
	kSWFDefineShape = 2,
	kSWFSetBackgroundColor = 9,
	kSWFDefineShape2 = 22,
	kSWFDefineShape3 = 32,
	kSWFDefineMorphShape = 46,
	kSWFDefineShape4 = 83
};

struct SWFTag {
	uint16 type = kSWFEnd;
	uint32 offset = 0;	///< Of its content
	uint32 size = 0;
};

/** x' = x * scaleX + y * skewY + x0, y' = x * skewX + y * scaleY + y0. */
struct SWFMatrix {
	double scaleX = 1, skewX = 0, skewY = 0, scaleY = 1;
	int32 x = 0, y = 0;
};

/** Reads the numbers of a SWF file. Behind the end there are only zeros. */
class SWFReader {
public:
	SWFReader(const byte *data, uint32 size) : _data(data), _size(size) {}

	uint32 getBits(uint count);
	int32 getSignedBits(uint count);
	/** Goes on with the next whole byte. */
	void align() { _bitsLeft = 0; }

	byte readByte();
	uint16 readUint16LE();
	uint32 readUint32LE();
	String readString();
	Rect32 readRect();
	SWFMatrix readMatrix();
	/** The color is 0xAARRGGBB. */
	uint32 readColor(bool hasAlpha);
	/** @return False behind the last tag. */
	bool readTag(SWFTag &tag);

	uint32 pos() const { return _pos; }
	uint32 size() const { return _size; }
	void seek(uint32 pos);
	void skip(uint32 count) { seek(count > _size - _pos ? _size : _pos + count); }
	/** Tells if something was read behind the end. */
	bool err() const { return _isPastEnd; }

private:
	const byte *_data;
	uint32 _size;
	uint32 _pos = 0;
	byte _bits = 0;
	uint _bitsLeft = 0;
	bool _isPastEnd = false;
};

struct SWFGradientStop {
	byte ratio = 0;
	uint32 color = 0;
};

struct SWFFillStyle {
	enum Type {
		kSolid = 0x00,
		kLinearGradient = 0x10,
		kRadialGradient = 0x12,
		kFocalGradient = 0x13,
		kRepeatedBitmap = 0x40,
		kClippedBitmap = 0x41,
		kRepeatedHardBitmap = 0x42,	///< Without smoothing
		kClippedHardBitmap = 0x43
	};

	byte type = kSolid;
	uint32 color = 0;
	uint16 bitmapId = 0;
	SWFMatrix matrix;	///< Of a gradient or bitmap
	Array<SWFGradientStop> stops;
	byte spread = 0;	///< 0 stays at the last color, 1 mirrored, 2 repeated
	bool isLinearRGB = false;
	double focus = 0;

	bool isGradient() const { return type >= kLinearGradient && type <= kFocalGradient; }
	bool isBitmap() const { return type >= kRepeatedBitmap && type <= kClippedHardBitmap; }

	/** Unknown types are read as a color. */
	bool read(SWFReader &reader, int shapeVersion);
};

struct SWFLineStyle {
	enum Flags {
		kNoClose = 1 << 2,
		kPixelHinting = 1 << 8,
		kNoVerticalScale = 1 << 9,
		kNoHorizontalScale = 1 << 10
	};

	uint16 width = 0;
	uint32 color = 0;
	uint16 flags = 0;	///< Since DefineShape4
	byte startCap = 0, endCap = 0;	///< 0 round, 1 none, 2 square
	byte join = 0;		///< 0 round, 1 bevel, 2 miter
	double miterLimit = 0;
	bool hasFill = false;
	SWFFillStyle fill;

	bool read(SWFReader &reader, int shapeVersion);
};

struct SWFEdge {
	bool isCurve = false;
	Point32 control;	///< Only of a curve
	Point32 to;
};

/** Edges with the same styles. Styles count from 1, 0 is none. */
struct SWFPath {
	uint fill0 = 0;		///< On the left side
	uint fill1 = 0;		///< On the right side
	uint line = 0;
	Point32 from;
	Array<SWFEdge> edges;
};

/** Styles in the middle of a shape begin a new layer, which lies over the others. */
struct SWFShapeLayer {
	Array<SWFFillStyle> fills;
	Array<SWFLineStyle> lines;
	Array<SWFPath> paths;
};

struct SWFShape {
	uint16 id = 0;
	Rect32 bounds;
	Array<SWFShapeLayer> layers;

	/**
	 * Reads the content of a DefineShape tag.
	 * @param shapeVersion  1 to 4, for DefineShape to DefineShape4
	 * @return False if the shape is damaged. The layers before that place are there.
	 */
	bool read(SWFReader &reader, int shapeVersion);

	/** Reads what follows the bounds. Characters of fonts have no styles of their own. */
	bool readRecords(SWFReader &reader, int shapeVersion, bool hasStyles = true);
};

/** Shapes with the same number of edges and styles. All of them move from the first to the second one. */
struct SWFMorphShape {
	uint16 id = 0;
	SWFShape start, end;

	/** Reads the content of a DefineMorphShape tag. */
	bool read(SWFReader &reader);
};

/** @} */

} // End of namespace Common

#endif
