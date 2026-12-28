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

#include "director/director.h"
#include "director/flash/movie.h"

namespace Director {

namespace Flash {

const uint32 kMaxMovieSize = 256 * 1024 * 1024;

enum TagType {
	kTagShowFrame = 1,
	kTagPlaceObject = 4,
	kTagRemoveObject = 5,
	kTagDefineBits = 6,
	kTagDefineButton = 7,
	kTagJPEGTables = 8,
	kTagDefineFont = 10,
	kTagDefineText = 11,
	kTagDoAction = 12,
	kTagDefineFontInfo = 13,
	kTagDefineSound = 14,
	kTagStartSound = 15,
	kTagDefineButtonSound = 17,
	kTagSoundStreamHead = 18,
	kTagSoundStreamBlock = 19,
	kTagDefineBitsLossless = 20,
	kTagDefineBitsJPEG2 = 21,
	kTagDefineButtonColors = 23,
	kTagProtect = 24,
	kTagPlaceObject2 = 26,
	kTagRemoveObject2 = 28,
	kTagDefineText2 = 33,
	kTagDefineButton2 = 34,
	kTagDefineEditText = 37,
	kTagDefineBitsJPEG3 = 35,
	kTagDefineBitsLossless2 = 36,
	kTagDefineSprite = 39,
	kTagFrameLabel = 43,
	kTagSoundStreamHead2 = 45,
	kTagDefineFont2 = 48,
	kTagDefineFontInfo2 = 62,
	kTagFileAttributes = 69,
	kTagDefineFontAlignZones = 73,
	kTagDefineFont3 = 75,
	kTagMetadata = 77,
	kTagDefineFontName = 88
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
	placement.character = findCharacter(id);
	if (placement.character && placement.character->type >= Character::kFont)
		placement.character = nullptr;
}

const Character *Movie::findCharacter(uint16 id) const {
	return _characters.contains(id) ? _characters[id].get() : nullptr;
}

const Bitmap *Movie::findBitmap(uint16 id) const {
	const Character *character = findCharacter(id);
	return character && !character->bitmap.pixels.empty() ? &character->bitmap : nullptr;
}

static void readBytes(Common::SWFReader &reader, uint32 end, Common::Array<byte> &bytes) {
	bytes.resize(end > reader.pos() ? end - reader.pos() : 0);
	for (byte &value : bytes)
		value = reader.readByte();
}

void Movie::readButton(Common::SWFReader &reader, const Common::SWFTag &tag, Character &button) {
	const uint32 end = tag.offset + tag.size;
	const bool isNew = tag.type == kTagDefineButton2;
	button.isMenu = isNew && (reader.readByte() & 1);
	uint32 actionsPos = reader.pos();
	if (isNew) {
		const uint16 offset = reader.readUint16LE();
		actionsPos = offset ? actionsPos + offset : end;
	}
	while (reader.pos() < end) {
		ButtonPart part;
		part.states = reader.readByte();
		if (!part.states)
			break;
		part.placement.flags = Placement::kCharacter | Placement::kMatrix | Placement::kColors;
		part.placement.character = findCharacter(reader.readUint16LE());
		part.placement.depth = reader.readUint16LE();
		part.placement.matrix = reader.readMatrix();
		if (isNew)
			part.placement.colors = readColors(reader, true);
		reader.align();
		button.parts.push_back(part);
	}

	if (!isNew) {
		ButtonAction action;
		action.conditions = 1 << kOverDownToOverUp;
		readBytes(reader, end, action.actions);
		button.buttonActions.push_back(action);
	}
	while (isNew && actionsPos < end) {
		reader.seek(actionsPos);
		const uint16 size = reader.readUint16LE();
		const uint32 next = size ? actionsPos + size : end;
		ButtonAction action;
		action.conditions = reader.readUint16LE();
		readBytes(reader, MIN(next, end), action.actions);
		button.buttonActions.push_back(action);
		actionsPos = next;
	}
}

void Movie::readFont(Common::SWFReader &reader, const Common::SWFTag &tag, Character &font) {
	enum { kWideOffsets = 1 << 3 };
	bool isWide = false;
	uint count = 0;
	if (tag.type != kTagDefineFont) {
		isWide = reader.readByte() & kWideOffsets;
		reader.readByte();		// The language
		reader.skip(reader.readByte());	// The name
		count = reader.readUint16LE();
	}
	if (tag.type == kTagDefineFont3)
		font.glyphHeight *= 20;
	const uint32 offsetsPos = reader.pos(), end = tag.offset + tag.size;
	Common::Array<uint32> offsets;
	for (uint i = 0; (i < count || (tag.type == kTagDefineFont && (!i || i < offsets[0] / 2))) && reader.pos() < end; i++)
		offsets.push_back(isWide ? reader.readUint32LE() : reader.readUint16LE());
	font.glyphs.resize(offsets.size());
	for (uint i = 0; i < offsets.size(); i++) {
		reader.seek(offsetsPos);
		reader.skip(offsets[i]);
		font.glyphs[i].readRecords(reader, 1, false);
	}
}

void Movie::readText(Common::SWFReader &reader, const Common::SWFTag &tag, Character &text) {
	enum { kX = 1 << 0, kY = 1 << 1, kColor = 1 << 2, kFont = 1 << 3 };
	text.shape.bounds = reader.readRect();
	text.textMatrix = reader.readMatrix();
	reader.align();
	const uint indexBits = reader.readByte(), widthBits = reader.readByte();
	TextRun run;
	while (reader.pos() < tag.offset + tag.size) {
		const byte flags = reader.readByte();
		if (!flags)
			break;
		if (flags & kFont)
			run.font = findCharacter(reader.readUint16LE());
		run.hasNewColor = flags & kColor;
		if (run.hasNewColor)
			run.color = reader.readColor(tag.type == kTagDefineText2);
		if (flags & kX)
			run.place.x = (int16)reader.readUint16LE();
		if (flags & kY)
			run.place.y = (int16)reader.readUint16LE();
		if (flags & kFont)
			run.height = reader.readUint16LE();
		run.glyphs.resize(reader.readByte());
		int width = 0;
		for (auto &glyph : run.glyphs) {
			glyph.index = reader.getBits(indexBits);
			glyph.width = reader.getSignedBits(widthBits);
			width += glyph.width;
		}
		reader.align();
		text.runs.push_back(run);
		run.place.x += width;
	}
}

void Movie::readBitmap(Common::SWFReader &reader, const Common::SWFTag &tag, Bitmap &bitmap) {
	const uint32 end = tag.offset + tag.size;
	bool isValid = false;
	if (tag.type == kTagDefineBitsLossless || tag.type == kTagDefineBitsLossless2) {
		isValid = bitmap.readLossless(reader, end - reader.pos(), tag.type == kTagDefineBitsLossless2);
	} else {
		uint32 alphaPos = end;
		if (tag.type == kTagDefineBitsJPEG3) {
			const uint32 size = reader.readUint32LE();
			alphaPos = MIN(reader.pos() + MIN(size, tag.size), end);
		}
		Common::Array<byte> picture, alpha;
		readBytes(reader, alphaPos, picture);
		readBytes(reader, end, alpha);
		isValid = bitmap.readJPEG(tag.type == kTagDefineBits ? _jpegTables : Common::Array<byte>(), picture.data(), picture.size());
		if (isValid && tag.type == kTagDefineBitsJPEG3)
			bitmap.readAlpha(alpha.data(), alpha.size());
	}
	if (!isValid) {
		warning("Movie::readBitmap(): A picture is damaged");
		bitmap.pixels.clear();
	}
}

void Movie::readSoundStart(Common::SWFReader &reader, SoundStart &start) {
	const uint16 id = reader.readUint16LE();
	if (!id)
		return;
	start.read(reader);
	const Character *character = findCharacter(id);
	if (character && character->type == Character::kSound && character->sound.getCompression() < Sound::kUnsupported)
		start.sound = &character->sound;
}

void Movie::readTimeline(Common::SWFReader &reader, Timeline &frames, int depth) {
	const bool hasFlash8 = g_director->getVersion() >= 1100;	// Older ones do not know its shapes and fonts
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
			frame.actions.push_back(Common::Array<byte>());
			readBytes(reader, tag.offset + tag.size, frame.actions.back());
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
			if (tag.type == Common::kSWFDefineShape4 && !hasFlash8)
				break;
			character.reset(new Character());
			character->type = Character::kShape;
			const int version = tag.type == Common::kSWFDefineShape ? 1 : tag.type == Common::kSWFDefineShape2 ? 2 : tag.type == Common::kSWFDefineShape3 ? 3 : 4;
			if (!character->shape.read(reader, version))
				warning("Movie::readTimeline(): Shape %d is damaged", character->shape.id);
			break;
		}
		case Common::kSWFDefineMorphShape: {
			character.reset(new Character());
			character->type = Character::kMorphShape;
			Common::SWFMorphShape morph;
			if (!morph.read(reader))
				warning("Movie::readTimeline(): Morph shape %d is damaged", morph.id);
			character->shape = morph.start;
			character->endShape = morph.end;
			break;
		}
		case kTagDefineFont:
		case kTagDefineFont2:
		case kTagDefineFont3:
			if (tag.type == kTagDefineFont3 && !hasFlash8)
				break;
			character.reset(new Character());
			character->type = Character::kFont;
			reader.readUint16LE();	// The id
			readFont(reader, tag, *character);
			break;
		case kTagDefineText:
		case kTagDefineText2:
			character.reset(new Character());
			character->type = Character::kText;
			reader.readUint16LE();
			readText(reader, tag, *character);
			break;
		case kTagDefineButton:
		case kTagDefineButton2:
			character.reset(new Character());
			character->type = Character::kButton;
			_isAnimated = true;
			reader.readUint16LE();
			readButton(reader, tag, *character);
			break;
		case kTagDefineButtonColors: {
			const uint16 id = reader.readUint16LE();
			if (_characters.contains(id))
				for (auto &part : _characters[id]->parts)
					part.placement.colors = readColors(reader, false);
			break;
		}
		case kTagJPEGTables:
			readBytes(reader, tag.offset + tag.size, _jpegTables);
			break;
		case kTagDefineBits:
		case kTagDefineBitsLossless:
		case kTagDefineBitsJPEG2:
		case kTagDefineBitsJPEG3:
		case kTagDefineBitsLossless2:
			character.reset(new Character());
			character->type = Character::kBitmap;
			reader.readUint16LE();
			readBitmap(reader, tag, character->bitmap);
			break;
		case kTagDefineSound: {
			character.reset(new Character());
			character->type = Character::kSound;
			reader.readUint16LE();
			Sound &sound = character->sound;
			sound.format = reader.readByte();
			sound.count = reader.readUint32LE();
			if (sound.getCompression() == Sound::kMP3)
				sound.delay = (int16)reader.readUint16LE();
			else if (sound.getCompression() >= Sound::kUnsupported)
				_missing += Common::String::format(" sound format %d,", sound.getCompression());
			readBytes(reader, tag.offset + tag.size, sound.data);
			break;
		}
		case kTagStartSound:
			frame.sounds.push_back(SoundStart());
			readSoundStart(reader, frame.sounds.back());
			break;
		case kTagDefineButtonSound: {
			static const ButtonChange changes[] = { kOverUpToIdle, kIdleToOverUp, kOverUpToOverDown, kOverDownToOverUp };
			const uint16 id = reader.readUint16LE();
			for (int i = 0; i < 4 && _characters.contains(id); i++)
				readSoundStart(reader, _characters[id]->buttonSounds[changes[i]]);
			break;
		}
		case kTagSoundStreamHead:
		case kTagSoundStreamHead2:
			reader.readByte();	// For the player
			frames.stream.format = reader.readByte();
			frames.stream.count = reader.readUint16LE();
			break;
		case kTagSoundStreamBlock:
			readBytes(reader, tag.offset + tag.size, frame.streamBlock);
			break;
		case kTagDefineSprite:
			if (depth)
				break;	// Not allowed
			character.reset(new Character());
			character->type = Character::kSprite;
			break;
		case Common::kSWFEnd:
			return;
		case kTagDefineFontInfo:	// Only for texts which can be changed
		case kTagDefineFontInfo2:
		case kTagDefineFontAlignZones:
		case kTagDefineFontName:
		case kTagProtect:
		case kTagFileAttributes:
		case kTagMetadata:
			break;
		case kTagDefineEditText:
			if (_editTextFrame < 0)
				_editTextFrame = frames.size();
			// fall through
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
	_isAnimated |= _frames.size() > 1;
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
