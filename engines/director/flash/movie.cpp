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

#include "common/compression/deflate.h"
#include "common/endian.h"
#include "common/memstream.h"

#include "director/flash/movie.h"

namespace Director {

namespace Flash {

const uint32 kMaxMovieSize = 256 * 1024 * 1024;

enum TagType {
	kTagShowFrame = 1,
	kTagPlaceObject = 4,
	kTagRemoveObject = 5,
	kTagDoAction = 12,
	kTagProtect = 24,
	kTagPlaceObject2 = 26,
	kTagRemoveObject2 = 28,
	kTagDefineSprite = 39,
	kTagFrameLabel = 43,
	kTagFileAttributes = 69,
	kTagMetadata = 77
};

static ColorTransform readColors(Common::SWFReader &reader, bool hasAlpha) {
	ColorTransform colors;
	reader.align();
	const bool hasSums = reader.getBits(1), hasFactors = reader.getBits(1);
	const uint size = reader.getBits(4);
	int *const values[2] = { colors.factors, colors.sums };
	const bool isPresent[2] = { hasFactors, hasSums };
	for (int i = 0; i < 2; i++) {
		for (int channel = 1; isPresent[i] && channel < 4; channel++)
			values[i][channel] = reader.getSignedBits(size);
		if (isPresent[i] && hasAlpha)
			values[i][0] = reader.getSignedBits(size);
	}
	return colors;
}

void Movie::readPlacement(Common::SWFReader &reader, const Common::SWFTag &tag, Placement &placement) {
	uint16 id = 0;
	if (tag.type == kTagPlaceObject) {
		id = reader.readUint16LE();
		placement.flags = Placement::kCharacter | Placement::kMatrix;
		placement.depth = reader.readUint16LE();
		placement.matrix = reader.readMatrix();
		if (reader.pos() < tag.offset + tag.size) {
			placement.flags |= Placement::kColors;
			placement.colors = readColors(reader, false);
		}
	} else {
		placement.flags = reader.readByte();
		placement.depth = reader.readUint16LE();
		if (placement.flags & Placement::kCharacter)
			id = reader.readUint16LE();
		if (placement.flags & Placement::kMatrix)
			placement.matrix = reader.readMatrix();
		if (placement.flags & Placement::kColors)
			placement.colors = readColors(reader, true);
		if (placement.flags & Placement::kRatio)
			placement.ratio = reader.readUint16LE();
		if (placement.flags & Placement::kName)
			placement.name = reader.readString();
		if (placement.flags & Placement::kMask)
			placement.maskDepth = reader.readUint16LE();
	}
	if (_characters.contains(id))
		placement.character = _characters[id].get();
}

void Movie::readTimeline(Common::SWFReader &reader, Timeline &frames, int depth) {
	Frame frame;
	Common::SWFTag tag;
	while (reader.readTag(tag)) {
		Common::SharedPtr<Character> character;
		switch (tag.type) {
		case kTagShowFrame:
			frames.push_back(frame);
			frame = Frame();
			break;
		case Common::kSWFSetBackgroundColor:
			_backgroundColor = reader.readColor(false);
			break;
		case kTagFrameLabel:
			if (frame.label.empty())
				frame.label = reader.readString();
			break;
		case kTagDoAction: {
			Common::Array<byte> actions(tag.size);
			for (uint32 i = 0; i < tag.size; i++)
				actions[i] = reader.readByte();
			frame.actions.push_back(actions);
			break;
		}
		case kTagPlaceObject:
		case kTagPlaceObject2: {
			Placement placement;
			readPlacement(reader, tag, placement);
			if (placement.character || !(placement.flags & Placement::kCharacter))
				frame.placements.push_back(placement);
			break;
		}
		case kTagRemoveObject:
		case kTagRemoveObject2: {
			Placement placement;
			if (tag.type == kTagRemoveObject)
				reader.readUint16LE();
			placement.depth = reader.readUint16LE();
			frame.placements.push_back(placement);
			break;
		}
		case Common::kSWFDefineShape:
		case Common::kSWFDefineShape2:
		case Common::kSWFDefineShape3:
		case Common::kSWFDefineShape4: {
			character.reset(new Character());
			character->type = Character::kShape;
			const int version = tag.type == Common::kSWFDefineShape ? 1 : tag.type == Common::kSWFDefineShape2 ? 2 : tag.type == Common::kSWFDefineShape3 ? 3 : 4;
			if (!character->shape.read(reader, version))
				warning("Movie::readTimeline(): Shape %d is damaged", character->shape.id);
			break;
		}
		case kTagDefineSprite:
			if (depth)
				break;	// Not allowed
			character.reset(new Character());
			character->type = Character::kSprite;
			break;
		case Common::kSWFEnd:
			return;
		case kTagProtect:
		case kTagFileAttributes:
		case kTagMetadata:
			break;
		default:
			if (!_missing.contains(Common::String::format(" %d,", tag.type)))
				_missing += Common::String::format(" %d,", tag.type);
			break;
		}

		if (character) {
			reader.seek(tag.offset);
			const uint16 id = reader.readUint16LE();
			if (character->type == Character::kSprite) {
				reader.readUint16LE();	// How many frames it has
				readTimeline(reader, character->frames, depth + 1);
			}
			character->tag = tag.type;
			if (!_characters.contains(id))
				_characters[id] = character;
		}
		reader.seek(tag.offset + tag.size);
	}
}

bool Movie::load(const Common::Array<byte> &data, bool canBeCompressed) {
	if (data.size() < 21)
		return false;
	_size = READ_LE_UINT32(&data[4]);
	const bool isCompressed = data[0] == 'C';
	if ((data[0] != 'F' && !(isCompressed && canBeCompressed)) || data[1] != 'W' || data[2] != 'S')
		return false;
	_version = data[3];

	Common::Array<byte> content;
	if (isCompressed) {
		if (_size < 8 || _size > kMaxMovieSize) {
			warning("Movie::load(): The unpacked size %u is not valid", _size);
			return false;
		}
		Common::ScopedPtr<Common::SeekableReadStream> packed(Common::wrapCompressedReadStream(new Common::MemoryReadStream(data.data() + 8, data.size() - 8), DisposeAfterUse::YES, _size - 8));
		content.resize(_size - 8);
		content.resize(packed ? packed->read(content.data(), content.size()) : 0);
	} else {
		content = Common::Array<byte>(data.data() + 8, data.size() - 8);
	}

	Common::SWFReader reader(content.data(), content.size());
	_rect = reader.readRect();
	_frameRate = reader.readUint16LE() / 256.0;
	_frameCount = reader.readUint16LE();
	if (reader.err() || _rect.left > _rect.right || _rect.top > _rect.bottom)
		return false;
	readTimeline(reader, _frames);
	_isAnimated = _frames.size() > 1;
	for (auto &character : _characters)
		_isAnimated |= character._value->frames.size() > 1;
	return true;
}

int Movie::findLabel(const Timeline &frames, const Common::String &label) const {
	for (uint i = 0; i < frames.size(); i++)
		if (frames[i].label.equalsIgnoreCase(label) && !label.empty())
			return i;
	return -1;
}

} // End of namespace Flash

} // End of namespace Director
