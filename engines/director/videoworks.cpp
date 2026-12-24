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

#include "common/macresman.h"
#include "common/memstream.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/stxt.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/text.h"

/*
 * Movies of VideoWorks and VideoWorks II have the cast list and the score in the data fork:
 *
 *  4 bytes        sounds in use
 * 38 bytes        header
 * 38 bytes * n    cast members
 *  4 bytes        tempo, black or white stage
 *  4 bytes        signature, the original does not check it
 * the rest        score, in the same format as VWSC of Director 1
 *
 * The data of the members is in the resources BITD and TEXT.
 */

namespace Director {

enum {
	kVWHeaderPos = 4,
	kVWRecordSize = 38,
	kVWFrameSize = 400,		// 16 bytes for the main channels, 24 sprites
	kVWNumSprites = 24,
	kVWBlack = 0x7f,		// Director 1 has the colors as signed numbers
	kVWWhite = 0x80
};

// The version in the header. VideoWorks 1 had none, there it is garbage
static uint16 getVWVersion(Common::SeekableReadStream &stream, uint16 version) {
	if (version == kFileVer010)
		return 1000;

	stream.seek(kVWHeaderPos + 10);
	uint16 res = stream.readUint16BE();
	return (res < 1003 || res > 1099) ? 1002 : res;
}

static uint32 getVWTempoPos(Cast *cast) {
	return kVWHeaderPos + kVWRecordSize * (cast->_castArrayEnd - cast->_castArrayStart + 2);
}

bool Cast::loadConfigVW() {
	// VideoWorks II also plays the movies of VideoWorks 1
	Common::MacFinderInfo info;
	const bool hasInfo = Common::MacResManager::getFileFinderInfo(_castArchive->getPathName(), info);
	if (g_director->getVersion() < 20 || (hasInfo && info.type == MKTAG('V', 'W', 'S', 'C')))
		_version = kFileVer010;
	else
		_version = kFileVer020;

	_frameRate = 15;
	_movieRect = Common::Rect(512, 342);
	_bitdepth = 1;
	_castArrayStart = 1;
	_castArrayEnd = 0;

	Common::ScopedPtr<Common::SeekableReadStream> stream(_castArchive->getDataFork());
	if (!stream || stream->size() < kVWHeaderPos + kVWRecordSize) {
		warning("Cast::loadConfigVW(): The movie has no data fork");
		return true;
	}

	const uint16 vwVersion = getVWVersion(*stream, _version);

	if (_version == kFileVer020) {
		_movieRect = Common::Rect(640, 480);
		if (vwVersion >= 1009) {
			stream->seek(kVWHeaderPos + 24);
			Common::Rect rect;
			rect.top = stream->readSint16BE();
			rect.left = stream->readSint16BE();
			rect.bottom = stream->readSint16BE();
			rect.right = stream->readSint16BE();
			if (rect.isValidRect() && !rect.isEmpty())
				_movieRect = rect;
		}
	}

	stream->seek(kVWHeaderPos + 32);
	int start = stream->readSint16BE();
	const int end = stream->readSint16BE();
	if (vwVersion < 1004 || start <= 0 || end < start)
		start = 1;
	if (end >= start) {
		_castArrayStart = start;
		_castArrayEnd = end;
	}

	stream->seek(getVWTempoPos(this));
	_readRate = stream->readUint16BE();
	_frameRate = getFrameRateD2(_readRate & 0xf);
	_stageColor = stream->readByte() ? 255 : 0;

	debugC(1, kDebugLoading, "Cast::loadConfigVW(): version: %d, members: %d-%d, frame rate: %d", vwVersion, _castArrayStart, _castArrayEnd, _frameRate);

	return true;
}

// A TEXT resource only has the changes of the style, the font and its size are in the cast
static Stxt *loadVWText(Cast *cast, Common::SeekableReadStream &text, uint16 fontId, uint16 fontSize) {
	const uint32 textLen = text.readUint32BE();
	const uint32 styleLen = text.readUint32BE();
	if (text.size() < 8 || textLen > text.size() - 8 || styleLen > text.size() - 8 - textLen) {
		warning("loadVWText(): Invalid text");
		return nullptr;
	}

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	out.writeUint32BE(12);
	out.writeUint32BE(textLen);
	const uint32 numStyles = styleLen / 4;
	out.writeUint32BE(0);
	for (uint32 i = 0; i < textLen; i++)
		out.writeByte(text.readByte());

	Common::MemoryWriteStreamDynamic styles(DisposeAfterUse::YES);
	uint16 count = 0;
	uint16 prevStart = 0;
	for (uint32 i = 0; i < numStyles; i++) {
		const uint16 start = text.readUint16BE();
		const byte face = text.readByte();
		text.readByte();
		if (start > textLen || start < prevStart)	// The last one has 0x7fff
			break;
		prevStart = start;
		styles.writeUint32BE(start);
		styles.writeUint16BE(fontSize);		// height
		styles.writeUint16BE(fontSize);		// ascent
		styles.writeUint16BE(fontId);
		styles.writeByte(face);
		styles.writeByte(0);
		styles.writeUint16BE(fontSize);
		for (int c = 0; c < 3; c++)
			styles.writeUint16BE(0);
		count++;
	}
	out.writeUint16BE(count);
	out.write(styles.getData(), styles.size());

	Common::MemoryReadStreamEndian stream(out.getData(), out.size(), true);
	return new Stxt(cast, stream);
}

void Cast::loadCastDataVW() {
	Common::ScopedPtr<Common::SeekableReadStream> stream(_castArchive->getDataFork());

	_castIDoffset = 1024;
	if (!_loadedCast)
		_loadedCast = new Common::HashMap<int, CastMember *>();

	if (!stream)
		return;

	for (int id = _castArrayStart; id <= _castArrayEnd; id++) {
		byte record[kVWRecordSize];
		stream->seek(kVWHeaderPos + kVWRecordSize * (id - _castArrayStart + 1));
		if (stream->read(record, sizeof(record)) != sizeof(record)) {
			warning("Cast::loadCastDataVW(): The cast ends before member %d", id);
			break;
		}

		const byte type = record[0];
		const byte flags = record[1];

		if (type == 1) {
			if (!_castArchive->hasResource(MKTAG('B', 'I', 'T', 'D'), id + _castIDoffset))
				continue;	// An empty bitmap

			// The same as in Director 1: row bytes, two rects, registration point and depth. The palette is new there
			byte data[26];
			memcpy(data, record + 14, 24);
			WRITE_BE_UINT16(data + 24, 0);

			if (_version == kFileVer010 || (flags & 1)) {
				// The registration point is in the middle
				WRITE_BE_INT16(data + 18, ((int16)READ_BE_UINT16(data + 2) + (int16)READ_BE_UINT16(data + 6)) >> 1);
				WRITE_BE_INT16(data + 20, ((int16)READ_BE_UINT16(data + 4) + (int16)READ_BE_UINT16(data + 8)) >> 1);
			}

			Common::MemoryReadStreamEndian member(data, sizeof(data), true);
			setCastMember(id, new BitmapCastMember(this, id, member, MKTAG('B', 'I', 'T', 'D'), _version, flags));
		} else if (type == 3) {
			byte data[28];
			memset(data, 0, sizeof(data));
			memcpy(data + 4, record + 14, 2);		// alignment
			memset(data + 6, 0xff, 6);				// white background
			memcpy(data + 14, record + 24, 8);		// rect

			Common::MemoryReadStreamEndian member(data, sizeof(data), true);
			setCastMember(id, new TextCastMember(this, id, member, _version, flags));

			if (_castArchive->hasResource(MKTAG('T', 'E', 'X', 'T'), id + _castIDoffset)) {
				Common::ScopedPtr<Common::SeekableReadStreamEndian> text(_castArchive->getResource(MKTAG('T', 'E', 'X', 'T'), id + _castIDoffset));
				const Stxt *stxt = loadVWText(this, *text, READ_BE_UINT16(record + 10), READ_BE_UINT16(record + 12));
				if (stxt)
					_loadedStxts.setVal(id, stxt);
			}
		} else if (type != 0) {
			warning("Cast::loadCastDataVW(): Unhandled member %d of type %d", id, type);
		}
	}
}

// Changes a frame of VideoWorks to the one of Director 1
static void convertVWFrame(const byte *src, byte *dst, uint16 vwVersion, bool resetColors, Movie *movie) {
	memset(dst, 0, kMainChannelSizeD2 + kVWNumSprites * kSprChannelSizeD2);
	memcpy(dst, src, 8);		// The rest of the main channels is something else

	for (int i = 0; i < kVWNumSprites; i++) {
		byte *sprite = dst + kMainChannelSizeD2 + i * kSprChannelSizeD2;
		memcpy(sprite, src + (i + 1) * kSprChannelSizeD2, kSprChannelSizeD2);

		// The colors only count for shapes: black and white bitmaps are converted while loading, texts are black
		const byte type = sprite[1];
		if (vwVersion < 1008) {
			// Flags in place of the colors
			if (sprite[3] & 2)
				sprite[5] |= 0x40;		// trails
			if (sprite[3] & 4)
				sprite[5] |= 0x80;		// stretch
			sprite[2] = kVWBlack;
			sprite[3] = kVWWhite;
		} else if (type == kBitmapSprite || type == kTextSprite || type == kButtonSprite || (resetColors && type >= 2 && type <= 10)) {
			sprite[2] = kVWBlack;
			sprite[3] = kVWWhite;
		}

		if (type == kButtonSprite)	// Drawn like other texts
			sprite[1] = kTextSprite;

		if (type == kCheckboxSprite) {
			// With a bitmap this is drawn like one, but it has the position of the corner
			const uint16 id = READ_BE_UINT16(sprite + 6);
			CastMember *member = id ? movie->getCastMember(CastMemberID(id, DEFAULT_CAST_LIB)) : nullptr;
			if (member && member->_type == kCastBitmap) {
				const Common::Point offset = member->getRegistrationOffset(READ_BE_INT16(sprite + 14), READ_BE_INT16(sprite + 12));
				sprite[1] = kBitmapSprite;
				sprite[2] = kVWBlack;
				sprite[3] = kVWWhite;
				sprite[5] |= 0x80;		// stretch
				WRITE_BE_INT16(sprite + 8, READ_BE_INT16(sprite + 8) + offset.y);
				WRITE_BE_INT16(sprite + 10, READ_BE_INT16(sprite + 10) + offset.x);
			}
		}

		if (vwVersion == 1000) {
			// VideoWorks 1 has the rect: top, left, bottom, right
			const int16 top = READ_BE_INT16(sprite + 8);
			const int16 left = READ_BE_INT16(sprite + 10);
			const int16 bottom = READ_BE_INT16(sprite + 12);
			const int16 right = READ_BE_INT16(sprite + 14);
			if (type == kBitmapSprite) {
				WRITE_BE_INT16(sprite + 8, (top + bottom) >> 1);
				WRITE_BE_INT16(sprite + 10, (left + right) >> 1);
			}
			WRITE_BE_INT16(sprite + 12, bottom - top);
			WRITE_BE_INT16(sprite + 14, right - left);
		}
	}
}

Common::SeekableReadStreamEndian *Cast::getScoreVW() {
	Common::ScopedPtr<Common::SeekableReadStream> stream(_castArchive->getDataFork());
	if (!stream)
		return nullptr;

	const uint16 vwVersion = getVWVersion(*stream, _version);

	bool resetColors = false;
	for (int id = _castArrayStart; id <= _castArrayEnd; id++) {
		stream->seek(kVWHeaderPos + kVWRecordSize * (id - _castArrayStart + 1));
		const byte type = stream->readByte();
		stream->skip(13);
		if (type == 1 && !(stream->readByte() & 0x80))
			resetColors = true;
	}

	stream->seek(getVWTempoPos(this) + 8);
	const int64 start = stream->pos();
	const uint32 size = stream->readUint32BE();
	if (stream->eos() || size <= 4)
		return nullptr;
	const int64 end = MIN<int64>(start + size, stream->size());

	byte frame[kVWFrameSize];
	byte current[kMainChannelSizeD2 + kVWNumSprites * kSprChannelSizeD2];
	byte previous[sizeof(current)];
	memset(frame, 0, sizeof(frame));
	memset(previous, 0, sizeof(previous));

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::NO);
	out.writeUint32BE(0);

	while (stream->pos() + 2 <= end) {
		// A frame only has the changes, in pairs of bytes
		const int64 frameStart = stream->pos();
		const int64 frameEnd = frameStart + stream->readUint16BE();
		if (frameEnd < stream->pos() || frameEnd > end) {
			warning("Cast::getScoreVW(): Invalid frame at 0x%x", (uint32)stream->pos() - 2);
			break;
		}
		while (stream->pos() < frameEnd) {
			const uint count = stream->readByte() * 2;
			const uint offset = stream->readByte() * 2;
			for (uint i = offset; i < offset + count; i++) {
				const byte b = stream->readByte();
				if (i < sizeof(frame))
					frame[i] = b;
			}
		}
		stream->seek(frameEnd);

		convertVWFrame(frame, current, vwVersion, resetColors, _movie);

		uint16 length = 2;
		for (uint i = 0; i < sizeof(current); i += 16)
			if (memcmp(current + i, previous + i, 16))
				length += 18;
		out.writeUint16BE(length);
		for (uint i = 0; i < sizeof(current); i += 16) {
			if (memcmp(current + i, previous + i, 16)) {
				out.writeByte(8);
				out.writeByte(i / 2);
				out.write(current + i, 16);
			}
		}
		memcpy(previous, current, sizeof(current));
	}

	WRITE_BE_UINT32(out.getData(), out.size());
	return new Common::MemoryReadStreamEndian(out.getData(), out.size(), true, DisposeAfterUse::YES);
}

} // End of namespace Director
