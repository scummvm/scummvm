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

#include "common/formats/swf.h"
#include "common/util.h"

namespace Common {

uint32 SWFReader::getBits(uint count) {
	uint32 value = 0;
	while (count--) {
		if (!_bitsLeft) {
			_bits = readByte();
			_bitsLeft = 8;
		}

		value = (value << 1) | ((_bits >> --_bitsLeft) & 1);
	}

	return value;
}

int32 SWFReader::getSignedBits(uint count) {
	const uint32 value = getBits(count);
	if (count && count < 32 && (value >> (count - 1)))
		return (int32)(value | (0xffffffffu << count));
	return (int32)value;
}

byte SWFReader::readByte() {
	_bitsLeft = 0;
	if (_pos >= _size) {
		_isPastEnd = true;
		return 0;
	}
	return _data[_pos++];
}

uint16 SWFReader::readUint16LE() {
	const uint16 low = readByte();
	return low | (readByte() << 8);
}

uint32 SWFReader::readUint32LE() {
	const uint32 low = readUint16LE();
	return low | ((uint32)readUint16LE() << 16);
}

String SWFReader::readString() {
	String result;
	while (const byte c = readByte())
		result += (char)c;
	return result;
}

Rect32 SWFReader::readRect() {
	align();
	const uint count = getBits(5);
	Rect32 rect;
	rect.left = getSignedBits(count);
	rect.right = getSignedBits(count);
	rect.top = getSignedBits(count);
	rect.bottom = getSignedBits(count);
	align();
	return rect;
}

SWFMatrix SWFReader::readMatrix() {
	SWFMatrix matrix;
	align();

	if (getBits(1)) {
		const uint count = getBits(5);
		matrix.scaleX = getSignedBits(count) / 65536.0;
		matrix.scaleY = getSignedBits(count) / 65536.0;
	}

	if (getBits(1)) {
		const uint count = getBits(5);
		matrix.skewX = getSignedBits(count) / 65536.0;
		matrix.skewY = getSignedBits(count) / 65536.0;
	}

	const uint count = getBits(5);
	matrix.x = getSignedBits(count);
	matrix.y = getSignedBits(count);
	align();

	return matrix;
}

uint32 SWFReader::readColor(bool hasAlpha) {
	uint32 color = readByte() << 16;
	color |= readByte() << 8;
	color |= readByte();
	return color | ((hasAlpha ? (uint32)readByte() : 0xff) << 24);
}

bool SWFReader::readTag(SWFTag &tag) {
	if (_pos >= _size)
		return false;

	const uint16 head = readUint16LE();
	tag.type = head >> 6;
	tag.size = head & 0x3f;
	if (tag.size == 0x3f)
		tag.size = readUint32LE();
	tag.offset = _pos;
	tag.size = MIN(tag.size, _size - _pos);

	return tag.type != kSWFEnd && !_isPastEnd;
}

void SWFReader::seek(uint32 pos) {
	_bitsLeft = 0;
	_pos = MIN(pos, _size);
}

bool SWFFillStyle::read(SWFReader &reader, int shapeVersion) {
	type = reader.readByte();

	if (isGradient()) {
		matrix = reader.readMatrix();
		const byte info = reader.readByte();
		if (shapeVersion >= 4) {
			spread = info >> 6;
			isLinearRGB = (info >> 4) & 1;
		}

		stops.resize(info & 0xf);
		for (uint i = 0; i < stops.size(); i++) {
			stops[i].ratio = reader.readByte();
			stops[i].color = reader.readColor(shapeVersion >= 3);
		}

		if (type == kFocalGradient)
			focus = (int16)reader.readUint16LE() / 256.0;
	} else if (isBitmap()) {
		bitmapId = reader.readUint16LE();
		matrix = reader.readMatrix();
	} else {
		// Files of old programs have other numbers for it
		type = kSolid;
		color = reader.readColor(shapeVersion >= 3);
	}

	return !reader.err();
}

bool SWFLineStyle::read(SWFReader &reader, int shapeVersion) {
	width = reader.readUint16LE();
	if (shapeVersion < 4) {
		color = reader.readColor(shapeVersion >= 3);
		return !reader.err();
	}

	startCap = reader.getBits(2);
	join = reader.getBits(2);
	hasFill = reader.getBits(1);

	flags |= reader.getBits(1) ? kNoHorizontalScale : 0;
	flags |= reader.getBits(1) ? kNoVerticalScale : 0;
	flags |= reader.getBits(1) ? kPixelHinting : 0;
	reader.getBits(5);
	flags |= reader.getBits(1) ? kNoClose : 0;
	endCap = reader.getBits(2);

	if (join == 2)
		miterLimit = reader.readUint16LE() / 256.0;
	if (hasFill)
		return fill.read(reader, shapeVersion);

	color = reader.readColor(true);

	return !reader.err();
}

static uint readStyleCount(SWFReader &reader, int shapeVersion) {
	const uint count = reader.readByte();
	return count == 0xff && shapeVersion >= 2 ? reader.readUint16LE() : count;
}

static bool readStyles(SWFReader &reader, int shapeVersion, SWFShapeLayer &layer) {
	for (uint count = readStyleCount(reader, shapeVersion); count; count--) {
		layer.fills.push_back(SWFFillStyle());
		if (!layer.fills.back().read(reader, shapeVersion))
			return false;
	}

	for (uint count = readStyleCount(reader, shapeVersion); count; count--) {
		layer.lines.push_back(SWFLineStyle());
		if (!layer.lines.back().read(reader, shapeVersion))
			return false;
	}

	return true;
}

bool SWFShape::read(SWFReader &reader, int shapeVersion) {
	id = reader.readUint16LE();
	bounds = reader.readRect();
	if (shapeVersion >= 4) {
		reader.readRect();	// Without the lines
		reader.readByte();	// What kinds of lines there are
	}
	return readRecords(reader, shapeVersion);
}

bool SWFShape::readRecords(SWFReader &reader, int shapeVersion, bool hasStyles) {
	layers.clear();
	layers.push_back(SWFShapeLayer());
	if (hasStyles && !readStyles(reader, shapeVersion, layers.back()))
		return false;

	reader.align();
	uint fillBits = reader.getBits(4);
	uint lineBits = reader.getBits(4);
	SWFPath path;
	Point32 place;

	while (!reader.err()) {
		if (reader.getBits(1)) {
			SWFEdge edge;
			const bool isLine = reader.getBits(1);
			const uint count = reader.getBits(4) + 2;
			if (!isLine) {
				edge.isCurve = true;
				place.x += reader.getSignedBits(count);
				place.y += reader.getSignedBits(count);
				edge.control = place;
				place.x += reader.getSignedBits(count);
				place.y += reader.getSignedBits(count);
			} else if (reader.getBits(1)) {
				place.x += reader.getSignedBits(count);
				place.y += reader.getSignedBits(count);
			} else if (reader.getBits(1)) {
				place.y += reader.getSignedBits(count);
			} else {
				place.x += reader.getSignedBits(count);
			}

			edge.to = place;
			path.edges.push_back(edge);
			continue;
		}

		// Other styles or another place
		const uint changes = reader.getBits(5);
		if (!path.edges.empty())
			layers.back().paths.push_back(path);
		path.edges.clear();
		if (!changes)
			return true;

		if (changes & 1) {
			const uint count = reader.getBits(5);
			place.x = reader.getSignedBits(count);
			place.y = reader.getSignedBits(count);
		}

		if (changes & 2)
			path.fill0 = reader.getBits(fillBits);
		if (changes & 4)
			path.fill1 = reader.getBits(fillBits);
		if (changes & 8)
			path.line = reader.getBits(lineBits);

		if ((changes & 16) && hasStyles && shapeVersion >= 2) {
			layers.push_back(SWFShapeLayer());
			if (!readStyles(reader, shapeVersion, layers.back()))
				return false;

			reader.align();
			fillBits = reader.getBits(4);
			lineBits = reader.getBits(4);
		}

		path.from = place;
	}

	return false;
}

bool SWFMorphShape::read(SWFReader &reader) {
	id = reader.readUint16LE();
	start.bounds = reader.readRect();
	end.bounds = reader.readRect();
	const uint32 endOffset = reader.readUint32LE(), stylesPos = reader.pos();

	SWFShapeLayer startStyles, endStyles;
	for (uint count = readStyleCount(reader, 2); count && !reader.err(); count--) {
		SWFFillStyle from, to;
		from.type = to.type = reader.readByte();
		if (from.isBitmap())
			from.bitmapId = to.bitmapId = reader.readUint16LE();

		if (from.isBitmap() || from.isGradient()) {
			from.matrix = reader.readMatrix();
			to.matrix = reader.readMatrix();
		} else {
			from.type = to.type = SWFFillStyle::kSolid;
			from.color = reader.readColor(true);
			to.color = reader.readColor(true);
		}

		for (uint stops = from.isGradient() ? reader.readByte() & 0xf : 0; stops; stops--) {
			SWFGradientStop stop;
			stop.ratio = reader.readByte();
			stop.color = reader.readColor(true);

			from.stops.push_back(stop);
			stop.ratio = reader.readByte();
			stop.color = reader.readColor(true);
			to.stops.push_back(stop);
		}

		startStyles.fills.push_back(from);
		endStyles.fills.push_back(to);
	}

	for (uint count = readStyleCount(reader, 2); count && !reader.err(); count--) {
		SWFLineStyle from, to;
		from.width = reader.readUint16LE();
		to.width = reader.readUint16LE();

		from.color = reader.readColor(true);
		to.color = reader.readColor(true);
		startStyles.lines.push_back(from);
		endStyles.lines.push_back(to);
	}

	bool isComplete = start.readRecords(reader, 3, false);
	reader.seek(stylesPos);
	reader.skip(endOffset);
	isComplete &= end.readRecords(reader, 3, false);
	start.layers[0].fills = startStyles.fills;
	start.layers[0].lines = startStyles.lines;
	end.layers[0].fills = endStyles.fills;
	end.layers[0].lines = endStyles.lines;

	return isComplete;
}

} // End of namespace Common
