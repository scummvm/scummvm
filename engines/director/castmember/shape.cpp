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

#include "common/stream.h"
#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/castmember/shape.h"
#include "director/lingo/lingo-the.h"

namespace Director {

ShapeCastMember::ShapeCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {
	_type = kCastShape;

	_ink = kInkTypeCopy;

	if (debugChannelSet(5, kDebugLoading)) {
		debugC(5, kDebugLoading, "ShapeCastMember::ShapeCastMember(): Shape data");
		stream.hexdump(stream.size());
	}

	if (version < kFileVer400) {
		_shapeType = static_cast<ShapeType>(stream.readUint16BE());
		_initialRect = Movie::readRect(stream);
		_pattern = stream.readUint16BE();
		// Normalize D2 and D3 colors from -128 ... 127 to 0 ... 255.
		_fgCol = g_director->transformColor((128 + stream.readByte()) & 0xff);
		_bgCol = g_director->transformColor((128 + stream.readByte()) & 0xff);
		_fillType = stream.readByte();
		_ink = static_cast<InkType>(_fillType & 0x3f);
		_lineThickness = stream.readByte();
		_lineDirection = stream.readByte();
	} else if (version >= kFileVer400) {
		_shapeType = static_cast<ShapeType>(stream.readUint16BE());
		_initialRect = Movie::readRect(stream);
		_pattern = stream.readUint16BE();
		_fgCol = g_director->transformColor((uint8)stream.readByte());
		_bgCol = g_director->transformColor((uint8)stream.readByte());
		_fillType = stream.readByte();
		_ink = static_cast<InkType>(_fillType & 0x3f);
		_lineThickness = stream.readByte();
		_lineDirection = stream.readByte();
	}
	_modified = false;

	debugC(3, kDebugLoading, "ShapeCastMember: type: %d pat: %d fg: %d bg: %d fill: %d thick: %d dir: %d",
		_shapeType, _pattern, _fgCol, _bgCol, _fillType, _lineThickness, _lineDirection);

	if (debugChannelSet(3, kDebugLoading))
		_initialRect.debugPrint(0, "ShapeCastMember: rect:");
}

ShapeCastMember::ShapeCastMember(Cast *cast, uint16 castId, ShapeCastMember &source)
	: CastMember(cast, castId) {
	_type = kCastShape;
	_loaded = source._loaded;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;

	_shapeType = source._shapeType;
	_pattern = source._pattern;
	_fillType = source._fillType;
	_lineThickness = source._lineThickness;
	_lineDirection = source._lineDirection;
	_ink = source._ink;
}

void ShapeCastMember::setBackColor(uint32 bgCol) {
	_bgCol = bgCol;
	_modified = true;
}

void ShapeCastMember::setForeColor(uint32 fgCol) {
	_fgCol = fgCol;
	_modified = true;
}

bool ShapeCastMember::hasField(int field) {
	switch (field) {
	case kTheFilled:
	case kTheLineDirection:
	case kTheLineSize:
	case kThePattern:
	case kTheShapeType:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum ShapeCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheFilled:
		d = Datum((bool)_fillType);
		break;

	case kTheLineDirection:
		d = Datum(_lineDirection == 6 ? 1 : 0);
		break;

	case kTheLineSize:
		d = _lineThickness - 1;
		break;
	case kThePattern:
		d = Datum(_pattern);
		break;
	case kTheShapeType:
		switch (_shapeType) {
		case kShapeRectangle:
			d = Datum("rect");
			d.type = SYMBOL;
			break;
		case kShapeRoundRect:
			d = Datum("roundRect");
			d.type = SYMBOL;
			break;
		case kShapeOval:
			d = Datum("oval");
			d.type = SYMBOL;
			break;
		case kShapeLine:
			d = Datum("line");
			d.type = SYMBOL;
			break;
		default:
			break;
		}
		break;
	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

void ShapeCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheFilled:
		_fillType = d.asInt() ? 1 : 0;
		_modified = true;
		return;

	case kTheLineDirection:
		if (d.type != INT || (d.u.i != 0 && d.u.i != 1)) {
			g_lingo->lingoError("Cannot set this property");
			return;
		}

		_lineDirection = d.u.i ? 6 : 5;	// From the bottom left, or from the top left
		_modified = true;
		return;

	case kTheLineSize:
		_lineThickness = d.asInt() + 1;
		_modified = true;
		return;
	case kThePattern:
		_pattern = d.asInt();
		_modified = true;
		return;
	case kTheShapeType:
		if (d.type == SYMBOL) {
			Common::String name = *d.u.s;
			if (name.equalsIgnoreCase("rect")) {
				_shapeType = kShapeRectangle;
			} else if (name.equalsIgnoreCase("roundRect")) {
				_shapeType = kShapeRoundRect;
			} else if (name.equalsIgnoreCase("oval")) {
				_shapeType = kShapeOval;
			} else if (name.equalsIgnoreCase("line")) {
				_shapeType = kShapeLine;
			}

			_modified = true;
		}
		break;

	case kTheRect:
		if (d.type != RECT || g_director->getVersion() < 700)
			break;

		// Assigned one by one, a reversed rect is allowed
		_initialRect.left = d.u.farr->arr[0].asInt();
		_initialRect.top = d.u.farr->arr[1].asInt();
		_initialRect.right = d.u.farr->arr[2].asInt();
		_initialRect.bottom = d.u.farr->arr[3].asInt();
		_modified = true;
		return;

	default:
		break;
	}

	CastMember::setField(field, d);
}


Common::String ShapeCastMember::formatInfo() {
	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, foreColor: %d, backColor: %d, shapeType: %d, pattern: %d, fillType: %d, lineThickness: %d, lineDirection: %d, ink: %d",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		getForeColor(), getBackColor(),
		_shapeType, _pattern, _fillType,
		_lineThickness, _lineDirection, _ink
	);
}

bool ShapeCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer100;
}

void ShapeCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	writeStream->writeUint16BE((uint16)_shapeType);

	Movie::writeRect(writeStream, _initialRect);
	writeStream->writeUint16BE(_pattern);

	const byte firstColor = _cast->_version < kFileVer400 ? 128 : 0;	// They are signed there
	writeStream->writeByte(g_director->getColorIndex(_fgCol) - firstColor);
	writeStream->writeByte(g_director->getColorIndex(_bgCol) - firstColor);

	writeStream->writeByte(_fillType);
	writeStream->writeByte(_lineThickness);
	writeStream->writeByte(_lineDirection);
}

}	// End of namespace Director
