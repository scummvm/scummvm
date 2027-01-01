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

#include "graphics/macgui/macbutton.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/overview.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/stxt.h"
#include "director/window.h"
#include "director/deskacc/deskacc.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-codegen.h"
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
 *                score, in the same format as VWSC of Director 1
 * the rest        list of actions (VideoWorks II)
 *
 * The data of the members is in the resources BITD and TEXT, MARK has the markers.
 */

namespace Director {

enum {
	kVWHeaderPos = 4,
	kVWRecordSize = 38,
	kVWFrameSize = 400,		// 16 bytes for the main channels, 24 sprites
	kVWNumSprites = 24,
	kVWMaxFrame = 0x3fff,
	kVWContinue = 1,
	kVWFramePause = 14,		// Not in the files: code 1 of a frame
	kVWNumColors = 16,
	kVWBlack = 0x7f,		// Director 1 has the colors as signed numbers
	kVWWhite = 0x80
};

enum {
	kVWColorCycle,
	kVWColorRange,
	kVWColorShift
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

// The player has its own resources open and those of the files next to it: fonts, pointers (VWIR) and color tables (VWCO)
static void openResFilesVW(const Common::Path &movie) {
	Common::ArchiveMemberList files;
	SearchMan.listMatchingMembers(files, movie.getParent().appendComponent("*"));

	for (auto &it : files) {
		const Common::Path path = it->getPathInArchive();
		Common::MacFinderInfo info;
		if (g_director->_allSeenResFiles.contains(path) || !Common::MacResManager::getFileFinderInfo(path, info))
			continue;
		if (info.type != MKTAG('V', 'W', 'I', 'R') && info.type != MKTAG('V', 'W', 'C', 'O') && (info.type != MKTAG('A', 'P', 'P', 'L') || info.creator != MKTAG('M', 'M', 'T', 'E')))
			continue;

		Common::SharedPtr<Archive> archive(new MacArchive());
		if (!archive->openFile(path))
			continue;

		debugC(1, kDebugLoading, "openResFilesVW(): %s", path.toString().c_str());
		g_director->_allSeenResFiles.setVal(path, archive);
		g_director->addArchiveToOpenList(path);
		g_director->_wm->_fontMan->loadFonts(path);
	}
}

// Movies with 4-bit bitmaps may have a color table of their own
static void loadColorTableVW(uint16 id) {
	const uint32 tag = MKTAG('c', 'l', 'u', 't');
	for (auto &it : g_director->_allSeenResFiles) {
		if (id < 128 || !it._value->hasResource(tag, id))
			continue;

		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(it._value->getResource(tag, id));
		byte palette[16 * 3];
		if (stream->size() < 8 + 16 * 8)
			break;

		stream->skip(8);

		for (int i = 0; i < 16; i++) {
			stream->skip(2);
			for (int j = 0; j < 3; j++)
				palette[i * 3 + j] = stream->readUint16() >> 8;
		}

		g_director->setMac16Palette(palette);
		return;
	}

	g_director->setMac16Palette(nullptr);
}

bool Cast::loadConfigVW() {
	// VideoWorks II also plays the movies of VideoWorks 1
	Common::MacFinderInfo info;
	const bool hasInfo = Common::MacResManager::getFileFinderInfo(_castArchive->getPathName(), info);
	if (g_director->getVersion() < 20 || (hasInfo && info.type == MKTAG('V', 'W', 'S', 'C')))
		_version = kFileVer010;
	else
		_version = kFileVer020;

	openResFilesVW(_castArchive->getPathName());

	_frameRate = 15;
	_movieRect = Common::Rect(512, 342);
	_bitdepth = 1;
	_castArrayStart = 1;
	_castArrayEnd = 0;

	Common::ScopedPtr<Common::SeekableReadStream> stream(_castArchive->getDataFork());
	if (hasInfo && info.type == MKTAG('V', 'W', 'O', 'V')) {
		_movieRect = Overview::getStageRect(_castArchive->getPathName());
		return true;
	}

	if (!stream || stream->size() < kVWHeaderPos + kVWRecordSize) {
		warning("Cast::loadConfigVW(): The movie has no data fork");
		return true;
	}

	const uint16 vwVersion = getVWVersion(*stream, _version);

	if (_version == kFileVer020) {
		stream->seek(kVWHeaderPos + 2);
		const uint16 colorTable = stream->readUint16BE();
		stream->seek(kVWHeaderPos + 12);
		loadColorTableVW(stream->readUint16BE() == 4 ? colorTable : 0);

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

	if (getVWTempoPos(this) + 8 > stream->size()) {
		warning("Cast::loadConfigVW(): The cast list is longer than the file");
		return false;
	}

	stream->seek(getVWTempoPos(this));
	_readRate = stream->readUint16BE();
	_frameRate = getFrameRateD2(_readRate & 0xf);
	_frameTicks = 16 - (_readRate & 0xf);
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
			setCastMember(id, new BitmapCastMember(this, id, member, MKTAG('B', 'I', 'T', 'D'), _version, flags))->_index = id + _castIDoffset;
		} else if (type == 3) {
			byte data[28];
			memset(data, 0, sizeof(data));
			memcpy(data + 4, record + 14, 2);		// alignment
			memset(data + 6, 0xff, 6);				// white background
			memcpy(data + 14, record + 24, 8);		// rect

			Common::MemoryReadStreamEndian member(data, sizeof(data), true);
			setCastMember(id, new TextCastMember(this, id, member, _version, flags))->_index = id + _castIDoffset;

			if (_castArchive->hasResource(MKTAG('T', 'E', 'X', 'T'), id + _castIDoffset)) {
				Common::ScopedPtr<Common::SeekableReadStreamEndian> text(_castArchive->getResource(MKTAG('T', 'E', 'X', 'T'), id + _castIDoffset));
				const Stxt *stxt = loadVWText(this, *text, READ_BE_UINT16(record + 10), READ_BE_UINT16(record + 12));
				if (stxt) {
					_loadedStxts.setVal(id, stxt);
					if (!stxt->_ptext.empty() && stxt->_ptext[0] == '#')
						loadMacroVW(stxt->_ptext, id);
				}
			}
		} else if (type != 0 && type != 2) {	// 2 is a part of a score in SCVW, but no score uses it
			warning("Cast::loadCastDataVW(): Unhandled member %d of type %d", id, type);
		}
	}
}

// The nearest colors of the Mac palette to the 16 of mac16Palette
static const byte vw16Colors[kVWNumColors] = { 0, 247, 5, 249, 78, 131, 197, 83, 67, 104, 34, 16, 235, 181, 129, 255 };

// Shapes, and bitmaps with 1 bit, have the colors of the sprite
static bool hasSpriteColorsVW(byte type, uint16 id, Movie *movie) {
	if (type != kBitmapSprite)
		return type >= 2 && type <= 10 && type != kTextSprite && type != kButtonSprite;

	CastMember *member = id ? movie->getCastMember(CastMemberID(id, DEFAULT_CAST_LIB)) : nullptr;
	return member && member->_type == kCastBitmap && ((BitmapCastMember *)member)->_bitsPerPixel == 1;
}

// Changes a frame of VideoWorks to the one of Director 1
static void convertVWFrame(const byte *src, byte *dst, uint16 vwVersion, bool resetColors, bool has16Colors, Movie *movie) {
	memset(dst, 0, kMainChannelSizeD2 + kVWNumSprites * kSprChannelSizeD2);
	memcpy(dst, src, 8);
	if (g_director->getVersion() < 100) {	// Vertical and horizontal place of the sound. VideoWorks 1 uses the right side of a rect
		memcpy(dst + 8, src + 8, 2);
		memcpy(dst + 10, src + (vwVersion == 1000 ? 14 : 10), 2);
	}

	if (dst[0] == kVWContinue)		// Goes on for a sprite, but waits for a frame
		dst[0] = kVWFramePause;
	if (dst[2] & 0x80)		// Transitions always change the whole stage, and do not wait if the time is negative
		dst[2] = 0;
	if (!dst[3])
		dst[3] = 16;

	for (int i = 0; i < kVWNumSprites; i++) {
		byte *sprite = dst + kMainChannelSizeD2 + i * kSprChannelSizeD2;
		memcpy(sprite, src + (i + 1) * kSprChannelSizeD2, kSprChannelSizeD2);

		if (sprite[1] > kRadioButtonSprite)		// Not drawn, for example cells of the sound channel
			sprite[1] = kInactiveSprite;

		const byte type = sprite[1];
		if (vwVersion < 1008) {
			// Flags in place of the colors
			if (sprite[3] & 2)
				sprite[5] |= 0x40;		// trails
			if (sprite[3] & 4)
				sprite[5] |= 0x80;		// stretch

			sprite[2] = kVWBlack;
			sprite[3] = kVWWhite;
		} else if (resetColors || (type == kBitmapSprite && vwVersion < 1012) || !hasSpriteColorsVW(type, READ_BE_UINT16(sprite + 6), movie)) {
			sprite[2] = kVWBlack;
			sprite[3] = kVWWhite;
		} else if (has16Colors) {
			for (int j = 2; j < 4; j++)
				sprite[j] = vw16Colors[MIN<byte>(sprite[j] ^ 0x80, kVWNumColors - 1)] ^ 0x80;
		}

		// Texts are always copied with their white background
		if (type == kTextSprite || type == kButtonSprite)
			sprite[5] &= ~0x3f;

		if (isButtonSprite((SpriteType)type)) {
			// With a bitmap it is drawn like one, but it has the position of the corner
			const uint16 id = READ_BE_UINT16(sprite + 6);
			const byte ink = sprite[5] & 0x3f;
			CastMember *member = id ? movie->getCastMember(CastMemberID(id, DEFAULT_CAST_LIB)) : nullptr;
			if (member && member->_type == kCastBitmap && ink != kInkTypeMask && ink != 11) {
				const Common::Point offset = member->getRegistrationOffset(READ_BE_INT16(sprite + 14), READ_BE_INT16(sprite + 12));

				sprite[1] = kBitmapSprite;
				sprite[2] = kVWBlack;
				sprite[3] = kVWWhite;
				sprite[5] = (sprite[5] & ~0x3f) | 0x80;		// copy, stretch
				WRITE_BE_INT16(sprite + 8, READ_BE_INT16(sprite + 8) + offset.y);
				WRITE_BE_INT16(sprite + 10, READ_BE_INT16(sprite + 10) + offset.x);
			}
		}

		if (type == kButtonSprite) {
			// Without text there is only the frame, what is below stays visible
			const uint16 id = READ_BE_UINT16(sprite + 6);
			CastMember *member = id ? movie->getCastMember(CastMemberID(id, DEFAULT_CAST_LIB)) : nullptr;
			if (member && member->_type == kCastText && ((TextCastMember *)member)->_ptext.empty())
				sprite[5] = (sprite[5] & ~0x3f) | kInkTypeBackgndTrans;
		}

		if (type == kBitmapSprite && ((sprite[5] & 0x3f) == kInkTypeMatte || (sprite[5] & 0x3f) == kInkTypeMask)) {
			// Only bitmaps with 1 bit have masks, all white pixels of the others are transparent
			const uint16 id = READ_BE_UINT16(sprite + 6);
			CastMember *member = id ? movie->getCastMember(CastMemberID(id, DEFAULT_CAST_LIB)) : nullptr;
			if (member && member->_type == kCastBitmap && ((BitmapCastMember *)member)->_bitsPerPixel > 1)
				sprite[5] = (sprite[5] & ~0x3f) | kInkTypeBackgndTrans;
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
	if (!stream || stream->size() < kVWHeaderPos + kVWRecordSize)
		return nullptr;

	const uint16 vwVersion = getVWVersion(*stream, _version);

	// Movies with nothing but 1-bit bitmaps are black and white, the colors of their sprites are garbage
	bool hasMono = false, hasColor = false;
	Cast *casts[] = { this, _movie->getSharedCast() };
	for (Cast *cast : casts) {
		Common::ScopedPtr<Common::SeekableReadStream> records(cast && cast->_castArchive ? cast->_castArchive->getDataFork() : nullptr);
		for (int id = 0; records && id <= cast->_castArrayEnd - cast->_castArrayStart; id++) {
			records->seek(kVWHeaderPos + kVWRecordSize * (id + 1));
			const byte type = records->readByte();
			records->skip(13);
			const bool pixmap = records->readByte() & 0x80;
			if (type == 1 && !records->eos())
				(pixmap ? hasColor : hasMono) = true;
		}
	}

	const bool resetColors = hasMono && !hasColor;

	stream->seek(getVWTempoPos(this) + 8);
	const int64 start = stream->pos();
	const uint32 size = stream->readUint32BE();
	if (stream->eos() || size <= 4)
		return nullptr;
	const int64 end = MIN<int64>(start + size, stream->size());

	Common::Array<byte> frames;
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
		frames.push_back(Common::Array<byte>(frame, sizeof(frame)));
	}

	// Nothing tells how many colors the movie was made for. With 16 colors the last one is black, with 256 it is just another one
	bool has15 = false, has255 = false;
	for (uint pos = 0; pos < frames.size() && !resetColors; pos += kVWFrameSize) {
		for (int i = 1; i <= kVWNumSprites; i++) {
			const byte *sprite = &frames[pos + i * kSprChannelSizeD2];
			if (((sprite[2] ^ 0x80) == 15 || sprite[2] == kVWBlack) && hasSpriteColorsVW(sprite[1], READ_BE_UINT16(sprite + 6), _movie))
				(sprite[2] == kVWBlack ? has255 : has15) = true;
		}
	}

	for (uint pos = 0; pos < frames.size(); pos += kVWFrameSize) {
		convertVWFrame(&frames[pos], current, vwVersion, resetColors, has15 && !has255, _movie);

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

void Score::loadLabelsVW(Common::SeekableReadStreamEndian &stream) {
	_labels = new Common::SortedArray<Label *>(compareLabels);

	const uint16 count = stream.readUint16();
	for (uint i = 0; i < count; i++) {
		const uint16 mark = stream.readUint16();
		const uint16 frame = mark & kVWMaxFrame;
		if (stream.eos())
			break;

		// The two high bits are flags. Some files begin with garbage
		if ((mark & 0xc000) != 0x8000 && frame > 0 && frame <= getFramesNum())
			_labels->insert(new Label("", frame, ""));
	}
}

/*
 * The actions of a movie are in a language of their own. They are translated into Lingo:
 *
 *  &a, $A        variables          ->  the globals vwNum_a, vwStr_a
 *  A11 ... H88   a cast member      ->  its number, 64 per letter
 *  check(A11)    state of a button  ->  the global vwCheck_1
 *  call A11      runs the text of a cast member  ->  the macro vwMacro_1
 */
enum {
	kVWLoop = 10000		// Added to the line number of a SKIP backwards
};

class VWTranslator {
public:
	// All of these return nothing if there is something unknown
	Common::String statement(const Common::String &text, int lineNum = -1);
	Common::String action(const Common::String &text);
	Common::String macro(const Common::String &text, int id);

private:
	Common::String expression(const Common::String &text);
	Common::String jump(const Common::String &command, const Common::String &target);
	Common::String laterTransition(const Common::String &command, const Common::String &text);
	Common::String variable(const Common::String &name);
	Common::String globalsLine() const;

	Common::StringArray _globals;
	bool _loops = false;
};

static Common::String cutVWComment(const Common::String &text) {
	Common::String res = text.substr(0, text.findFirstOf('#'));
	res.trim();
	return res;
}

// Cuts off the first word, a variable may follow without a space
static Common::String nextVWWord(Common::String &text) {
	uint pos = 0;
	while (pos < text.size() && !Common::isSpace(text[pos]) && (!pos || (text[pos] != '&' && text[pos] != '$')))
		pos++;
	Common::String word = text.substr(0, pos);
	text = text.substr(pos);
	text.trim();
	return word;
}

static bool isVWCastName(const Common::String &name) {
	return name.size() == 3 && Common::isAlpha(name[0]) && toupper(name[0]) <= 'H'
		&& name[1] >= '1' && name[1] <= '8' && name[2] >= '1' && name[2] <= '8';
}

static int getVWCastNumber(const Common::String &name) {
	return (toupper(name[0]) - 'A') * 64 + (name[1] - '1') * 8 + name[2] - '0';
}

Common::String VWTranslator::variable(const Common::String &name) {
	if (Common::find(_globals.begin(), _globals.end(), name) == _globals.end())
		_globals.push_back(name);
	return name;
}

Common::String VWTranslator::globalsLine() const {
	Common::String res;
	for (auto &it : _globals)
		res += (res.empty() ? "global " : ", ") + it;
	return res.empty() ? res : res + "\n";
}

Common::String VWTranslator::expression(const Common::String &text) {
	static const char *const sameWords[] = { "and", "or", "not", "contains", "starts", "true", "false", "abs", "length",
		"constrainh", "constrainv", "return", "tab", "enter", "backspace" };
	static const char *const properties[] = { "mouseh", "mousev", "clickon", "doubleclick", "stilldown", "shiftdown", "optiondown",
		"commanddown", "frame" };
	static const char *const secondTimers[] = { "timer", "lastclick", "lastroll", "lastevent", "lastkey" };
	static const char *const functions[][2] = { { "rnd", "random" }, { "numtostring", "string" }, { "stringtonum", "value" } };
	static const char *const spriteProps[][2] = { { "spriteh", "locH" }, { "spritev", "locV" }, { "spriteid", "castNum" },
		{ "spritesizeh", "width" }, { "spritesizev", "height" }, { "spriteink", "ink" }, { "spriteactor", "type" },
		{ "spritethick", "lineSize" } };

	// The screen of the Mac is the Stage here
	static const char *const machine[][2] = { { "&environs", "the machineType" }, { "&video", "the colorDepth" }, { "colormode", "(the colorDepth > 1)" },
		{ "heapsize", "the memorySize" }, { "sound", "the soundEnabled" }, { "screent", "the stageTop" }, { "screenl", "the stageLeft" },
		{ "screenb", "the stageBottom" }, { "screenr", "the stageRight" }, { "leftarrow", "numToChar(28)" }, { "rightarrow", "numToChar(29)" },
		{ "uparrow", "numToChar(30)" }, { "downarrow", "numToChar(31)" }, { "position", "offset" }, { "mactype", "3" /* Macintosh II */ } };

	Common::String res;
	uint pos = 0;
	while (pos < text.size()) {
		const char c = text[pos];

		if (c == '\'') {
			const size_t end = text.findFirstOf('\'', pos + 1);
			if (end == Common::String::npos)
				return "";

			Common::String str = text.substr(pos + 1, end - pos - 1);
			const bool hasQuotes = str.contains('"');
			Common::replace(str, "\"", "\" & QUOTE & \"");
			res += hasQuotes ? "(\"" + str + "\")" : "\"" + str + "\"";
			pos = end + 1;
			continue;
		}

		if (!Common::isAlpha(c) && c != '&' && c != '$') {
			if (!Common::isSpace(c) && !Common::isDigit(c) && !strchr("+-*/=<>()[],", c))
				return "";

			res += c == '[' ? '(' : c == ']' ? ')' : c;
			pos++;
			continue;
		}

		const uint start = pos++;
		while (pos < text.size() && Common::isAlnum(text[pos]))
			pos++;
		Common::String word = text.substr(start, pos - start);
		word.toLowercase();

		bool isMachine = false;
		for (auto &it : machine) {
			if (word == it[0]) {
				res += it[1];
				isMachine = true;
			}
		}

		if (isMachine)
			continue;

		if (c == '&' || c == '$') {
			res += variable((c == '&' ? "vwNum_" : "vwStr_") + word.substr(1));
			continue;
		}

		if (isVWCastName(word)) {
			res += Common::String::format("%d", getVWCastNumber(word));
			continue;
		}

		if (word == "thechar") {
			res += "the key";
			continue;
		}

		if (word == "button") {
			res += "the mouseDown";
			continue;
		}

		if (word == "rollover") {
			Common::String rest = text.substr(pos);
			rest.trim();

			uint len = 0;
			if (rest.hasPrefix("(")) {
				len = rest.findFirstOf(')') + 1;
			} else {
				while (len < rest.size() && (Common::isAlnum(rest[len]) || (!len && rest[len] == '&')))
					len++;
			}

			const Common::String sprite = expression(rest.substr(0, len));
			if (sprite.empty())
				return "";

			res += "rollOver(" + sprite + ")";
			pos = text.size() - (rest.size() - len);
			continue;
		}

		if (word == "concat") {
			// The two texts, they may contain others
			while (pos < text.size() && Common::isSpace(text[pos]))
				pos++;

			uint comma = 0, end = pos;
			int depth = 0;
			bool quoted = false;
			for (; end < text.size(); end++) {
				if (text[end] == '\'')
					quoted = !quoted;
				else if (quoted)
					continue;
				else if (text[end] == '(')
					depth++;
				else if (text[end] == ')' && --depth <= 0)
					break;
				else if (text[end] == ',' && depth == 1)
					comma = end;
			}

			if (!comma || end >= text.size())
				return "";

			const Common::String first = expression(text.substr(pos + 1, comma - pos - 1));
			const Common::String second = expression(text.substr(comma + 1, end - comma - 1));
			if (first.empty() || second.empty())
				return "";

			res += "(" + first + " & " + second + ")";
			pos = end + 1;
			continue;
		}

		if (word == "sprite") {
			Common::String rest = text.substr(pos);
			rest.trim();

			const Common::String sprite1 = expression(nextVWWord(rest));
			Common::String test = nextVWWord(rest);
			test.toLowercase();
			const Common::String sprite2 = expression(nextVWWord(rest));
			if (sprite1.empty() || sprite2.empty() || (test != "intersects" && test != "within"))
				return "";

			// While puppets are dragged they do not touch each other
			res += Common::String::format("(sprite %s %s %s and not (the puppet of sprite %s and the puppet of sprite %s and the mouseDown))",
					sprite1.c_str(), test.c_str(), sprite2.c_str(), sprite1.c_str(), sprite2.c_str());
			pos = text.size();

			if (!rest.empty()) {
				const Common::String more = expression(rest);
				if (more.empty())
					return "";

				res += " " + more;
			}

			continue;
		}

		if (word == "check" || word == "cast" || word == "selcast") {
			// Only with a fixed member
			const size_t end = text.findFirstOf(')', pos);
			if (end == Common::String::npos)
				return "";

			Common::String member = text.substr(pos, end - pos);
			member.trim();
			if (!member.hasPrefix("("))
				return "";

			member.deleteChar(0);
			member.trim();
			if (!isVWCastName(member))
				return "";

			const int id = getVWCastNumber(member);
			if (word == "selcast")		// The marked text, only one field can have it
				res += "the selection";
			else
				res += word == "cast" ? Common::String::format("the text of cast %d", id) : variable(Common::String::format("vwCheck_%d", id));

			pos = end + 1;
			continue;
		}

		Common::String found;
		for (auto &it : sameWords)
			if (word == it)
				found = word;
		for (auto &it : secondTimers)
			if (word == it)
				found = "(the " + word + " / 60)";
		for (auto &it : properties)
			if (word == it)
				found = "the " + word;
		for (auto &it : functions)
			if (word == it[0])
				found = it[1];
		for (auto &it : spriteProps)
			if (word == it[0])
				found = Common::String::format("the %s of sprite ", it[1]);
		if (found.empty())
			return "";

		res += found;
	}

	res.trim();
	return res;
}

// The part of a jump after the command: [frame] [movie]
Common::String VWTranslator::jump(const Common::String &command, const Common::String &target) {
	uint pos = 0;
	while (pos < target.size() && Common::isDigit(target[pos]))
		pos++;

	const Common::String frame = target.substr(0, pos);
	Common::String movie = target.substr(pos);
	movie.trim();

	// A later player sets the depth of the monitor before the name of the movie: COLOR 8, GRAY 4, UNCHANGED
	Common::String rest(movie);
	const Common::String mode = nextVWWord(rest);
	const Common::String depth = nextVWWord(rest);
	if ((mode.equalsIgnoreCase("color") || mode.equalsIgnoreCase("gray")) && (depth == "1" || depth == "4" || depth == "8")) {
		const Common::String go = jump(command, frame + " " + rest);
		return go.empty() ? "" : Common::String::format("set the colorDepth to %s\n%s", depth.c_str(), go.c_str());
	}

	if (mode.equalsIgnoreCase("unchanged"))
		movie = movie.substr(mode.size());
	movie.trim();

	if (movie.empty())
		return frame.empty() ? "" : command + " " + frame;
	if (frame.empty())
		return Common::String::format("%s movie \"%s\"", command.c_str(), movie.c_str());
	return Common::String::format("%s %s of movie \"%s\"", command.c_str(), frame.c_str(), movie.c_str());
}

// BLINDS, WIPE and FADE of later players: words in a fixed order, all of them can be left out
Common::String VWTranslator::laterTransition(const Common::String &command, const Common::String &text) {
	Common::String args(text), word;
	auto isNext = [&](const char *name) {
		Common::String rest(args);
		if (!nextVWWord(rest).equalsIgnoreCase(name))
			return false;

		args = rest;
		return true;
	};

	// A number, or what is there without one
	auto number = [&](const char *value) {
		if (args.empty() || !(Common::isDigit(args[0]) || args[0] == '&' || args[0] == '-'))
			return Common::String(value);

		return expression(nextVWWord(args));
	};

	if (command == "fade") {
		Common::String res = "vwFade " + (isNext("rate") ? number("1") : Common::String("4"));
		const bool hasColor = isNext("color");
		for (int i = 0; i < 3; i++)
			res += ", " + (hasColor ? number("0") : Common::String("0"));

		if (isNext("range")) {
			const Common::String first = number("0");
			res += ", " + first + ", " + number(first.c_str());
		} else {
			res += ", 0, 255";
		}

		return res + ", " + (isNext("palette") ? number("0") : Common::String("-1"));
	}

	if (command == "dissolve") {	// -1 is what is left out
		const bool isRandom = isNext("random");
		isNext("pattern");
		Common::String res = isRandom ? "vwDissolve 1" : "vwDissolve 0";
		for (int i = 0; i < 3; i++)
			res += ", " + number("-1");
		return res;
	}

	int type = kTransVerticalBinds;
	if (command == "wipe") {
		// The direction is the side where it begins
		type = isNext("right") ? kTransWipeLeft : isNext("up") ? kTransWipeUp : isNext("down") ? kTransWipeDown : kTransWipeRight;
		isNext("left");
	} else {
		if (isNext("horizontal"))
			type = kTransVenetianBlind;
		isNext("vertical");
	}

	const char *const defaultRate = command == "wipe" ? "4" : "1";
	const Common::String rate = isNext("rate") ? number(defaultRate) : Common::String(defaultRate);

	return Common::String::format("vwTransition %d, %s, %s", type, rate.c_str(), (isNext("bands") ? number("16") : Common::String("16")).c_str());
}

// lineNum is the number of the line in a macro
Common::String VWTranslator::statement(const Common::String &text, int lineNum) {
	Common::String args = cutVWComment(text);
	if (args.empty())
		return "";
	if (Common::isDigit(args[0]))
		return jump("go", args);

	Common::String command = nextVWWord(args);
	command.toLowercase();

	// A number may follow without a space
	uint letters = 0;
	while (letters < command.size() && Common::isAlpha(command[letters]))
		letters++;

	if (letters < command.size() && Common::isDigit(command[letters])) {
		args = command.substr(letters) + " " + args;
		args.trim();
		command = command.substr(0, letters);
	}

	if (command == "continue" || command == "pause" || command == "quit" || command == "restart" || command == "shutdown" || command == "exit")
		return command;
	if (command == "goto")
		return jump("go", args);
	if (command == "gosub")
		return jump("play", args);
	if (command == "return" || command == "return+1")
		return command == "return" ? "vwReturn 0" : "vwReturn 1";
	if (command == "savevars" || command == "loadvars")
		return command == "savevars" ? "vwSaveVars" : "vwLoadVars";
	if (command == "sysbeep")
		return "beep";
	if (command == "da")
		return args.empty() || args.contains('"') ? "" : Common::String::format("vwOpenDA \"%s\"", args.c_str());
	if (command == "dissolve" || command == "blinds" || command == "wipe" || command == "fade")
		return laterTransition(command, args);

	if (command == "colorcycle" || command == "colrange" || command == "colorshift") {
		Common::String res = Common::String::format("vwColors %d", command == "colorcycle" ? kVWColorCycle : command == "colrange" ? kVWColorRange : kVWColorShift);
		for (int i = 0; i < 3; i++) {
			// "31 -2" is one number, too
			Common::String number = nextVWWord(args);
			while (!args.empty() && strchr("+-*/", args[0]))
				number += nextVWWord(args);

			const Common::String value = expression(number);
			if (value.empty())
				return "";

			res += ", " + value;
		}

		return res;
	}

	if (command == "fastdraw")
		return args.empty() || args.contains('"') ? "" : Common::String::format("vwFastDraw \"%s\"", args.c_str());

	if (command == "palette" || command == "fastrepeat" || command == "note" || command == "invertstyle" || command == "volume") {
		const Common::String value = expression(args);
		if (value.empty())
			return "";
		if (command == "palette")
			return "vwPalette " + value;
		if (command == "note" || command == "invertstyle" || command == "fastrepeat")
			return Common::String::format("set %s to %s", variable(command == "note" ? "vwNote" : command == "invertstyle" ? "vwInvertStyle" : "vwFastRepeat").c_str(), value.c_str());

		return Common::String::format("vwVolume %s", value.c_str());
	}

	if (command == "startsound" || command == "stopsound")
		return Common::String("set the soundEnabled to ") + (command == "startsound" ? "TRUE" : "FALSE");
	if (command == "savevolume")
		return Common::String::format("set %s to the soundLevel", variable("vwVolume").c_str());
	if (command == "restorevolume")
		return Common::String::format("set the soundLevel to %s", variable("vwVolume").c_str());
	if (command == "launch" || command == "doclaunch")
		return args.empty() || args.contains('"') ? "" : Common::String::format("open \"%s\"", args.c_str());

	if (command == "print") {		// PICT first last name, PICT FILE name: pictures of frames, or a file with one
		const Common::String pict = nextVWWord(args), first = nextVWWord(args), last = nextVWWord(args);
		if (!pict.equalsIgnoreCase("pict"))
			return "printFrom the frame";
		if (first.equalsIgnoreCase("file"))
			return "nothing";

		const Common::String from = expression(first), to = expression(last);
		return from.empty() ? "" : "printFrom " + from + (to.empty() ? "" : ", " + to);
	}

	if (command == "close" && args.equalsIgnoreCase("da"))
		return "closeDA";
	if (command == "tour" && args.equalsIgnoreCase("off"))
		return "vwHideWindow";

	// These only free memory, turn off Cmd-., do nothing at all, or call code which no known file has
	if (command == "purgesound" || command == "safety" || command == "show" || command == "cluge")
		return "nothing";

	if (command == "installmenu") {
		if (args.contains('"'))
			return "";
		return args.empty() ? "installMenu 0" : Common::String::format("installMenu \"%s\"", args.c_str());
	}

	if (command == "start")
		return args.equalsIgnoreCase("timer") ? "startTimer" : "";
	if (command == "call")
		return isVWCastName(args) ? Common::String::format("vwMacro_%d", getVWCastNumber(args)) : "";

	if (command == "delay" || command == "tempo" || command == "marker" || command == "govar") {
		const Common::String value = expression(args);
		if (value.empty())
			return "";
		if (command == "delay")		// In seconds
			return Common::String::format("delay 60 * (%s)", value.c_str());
		if (command == "tempo")
			return "puppetTempo " + (value == "0" || value[0] == '-' ? "60" : value);	// As fast as possible
		if (command == "govar")
			return Common::String::format("go frame %s", value.c_str());

		return Common::String::format("go marker(%s)", value.c_str());
	}

	if (command == "checkboxstyle") {
		// What a click does, and how the ticks look. Both also count for the next movies
		static const char *const names[] = { "checkBoxAccess", "checkBoxType" };
		static const char *const globals[] = { "vwCheckBoxStyle", "vwCheckBoxType" };
		Common::String res;

		for (int i = 0; i < 2; i++) {
			const Common::String value = args.empty() ? "0" : expression(nextVWWord(args));
			if (value.empty())
				return "";

			res += Common::String::format("set the %s to %s\nset %s to the %s\n", names[i], value.c_str(), variable(globals[i]).c_str(), names[i]);
		}

		return res;
	}

	if (command == "dialogstyle") {
		// Typing, frame, selection. What is left out is 0
		static const char *const names[] = { "vwDialogStyle 0,", "vwDialogStyle 1,", "set the selStart to", "set the selEnd to" };
		Common::String res;
		for (int i = 0; i < 4; i++) {
			const Common::String value = args.empty() ? "0" : expression(nextVWWord(args));
			if (value.empty())
				return "";

			res += Common::String::format("%s %s\n", names[i], value.c_str());
		}

		return res;
	}

	if (command == "windowstyle") {
		Common::String res;
		for (int i = 0; i < 6 && !args.empty(); i++) {
			const Common::String value = expression(nextVWWord(args));
			if (value.empty())
				return "";

			res += (i ? ", " : "vwWindowStyle ") + value;
		}

		return res;
	}

	if (command == "windowtitle") {
		const Common::String title = expression(args);
		return title.empty() ? "" : "vwWindowTitle " + title;
	}

	if (command == "display") {
		if (!args.hasPrefixIgnoreCase("cast"))
			return "";

		args = args.substr(4);
		args.trim();
		const Common::String member = expression(args);
		return member.empty() ? "" : "vwDisplayCast " + member;
	}

	if (command == "zoombox") {
		const Common::String start = expression(nextVWWord(args));
		const Common::String end = expression(args);
		return start.empty() || end.empty() ? "" : Common::String::format("zoomBox %s, %s", start.c_str(), end.c_str());
	}

	if (command == "spritebox") {
		Common::String res = "spriteBox ";
		for (int i = 0; i < 5; i++) {
			const Common::String value = expression(nextVWWord(args));
			if (value.empty())
				return "";

			res += (i ? ", " : "") + value;
		}

		return res;
	}

	if (command == "puppet" || command == "immediate") {
		if (!nextVWWord(args).equalsIgnoreCase("sprite"))
			return "";

		const Common::String sprite = expression(nextVWWord(args));
		const Common::String value = expression(args);
		if (sprite.empty() || value.empty())
			return "";

		return Common::String::format("%sSprite %s, %s", command.c_str(), sprite.c_str(), value.c_str());
	}

	if (command == "cursor") {
		const Common::String cursor = expression(nextVWWord(args));
		const int channel = atoi(args.c_str());
		if (cursor.empty() || args.empty() || !Common::isDigit(args[0]))
			return "";

		return channel ? Common::String::format("set the cursor of sprite %d to %s", channel, cursor.c_str()) : "cursor " + cursor;
	}

	if (command == "set") {
		const size_t equal = args.findFirstOf('=');
		if (equal == Common::String::npos)
			return "";

		Common::String name = args.substr(0, equal);
		name.trim();

		if (name.equalsIgnoreCase("timeoutaction")) {
			Common::String then = args.substr(equal + 1);
			then.trim();
			if (then.size() < 2 || then[0] != '\'' || then.lastChar() != '\'')
				return "";

			return statement("when timeOut then " + then.substr(1, then.size() - 2));
		}

		if (name.equalsIgnoreCase("timeoutlength")) {		// In seconds
			const Common::String length = expression(args.substr(equal + 1));
			return length.empty() ? "" : Common::String::format("set the timeoutLength to 60 * (%s)", length.c_str());
		}

		const Common::String target = expression(args.substr(0, equal));
		const Common::String value = expression(args.substr(equal + 1));
		if (target.empty() || value.empty())
			return "";

		return Common::String::format("set %s to %s", target.c_str(), value.c_str());
	}

	if (command == "skip" && lineNum >= 0) {
		if (args.empty() || (!Common::isDigit(args[0]) && args[0] != '-'))
			return "";

		// 0 is the same line. To go back, macro() runs the lines again
		const int count = atoi(args.c_str());
		_loops |= count <= 0;
		return Common::String::format("set vwLine to %d", MAX(lineNum + count, 0) + (count > 0 ? 0 : kVWLoop));
	}

	if (command == "if") {
		Common::String lower(args);
		lower.toLowercase();
		const size_t then = lower.find("then ");
		if (then == Common::String::npos || !then || Common::isAlnum(lower[then - 1]))
			return "";

		const Common::String condition = expression(args.substr(0, then));
		const Common::String rest = statement(args.substr(then + 5), lineNum);
		if (condition.empty() || rest.empty())
			return "";

		return Common::String::format("if %s then\n%s\nend if", condition.c_str(), rest.c_str());
	}

	if (command == "when") {
		static const char *const events[] = { "mouseDown", "mouseUp", "keyDown", "timeOut" };
		const Common::String event = nextVWWord(args);
		if (!nextVWWord(args).equalsIgnoreCase("then"))
			return "";

		for (auto &it : events) {
			if (!event.equalsIgnoreCase(it))
				continue;

			// This is compiled when the event happens, without the globals
			VWTranslator inner;
			Common::String then = inner.statement(args);

			// It has to be a single line
			if (then.hasPrefix("if ") && then.hasSuffix("\nend if")) {
				then = then.substr(0, then.size() - 7);
				then.setChar(' ', then.findFirstOf('\n'));
			}

			if ((then.empty() && !args.empty()) || then.contains('\n') || !inner._globals.empty())
				return "";

			return Common::String::format("when %s then %s", it, then.empty() ? "nothing" : then.c_str());
		}
	}

	return "";
}

Common::String VWTranslator::action(const Common::String &text) {
	const Common::String res = statement(text);
	return res.empty() ? res : globalsLine() + res;
}

Common::String VWTranslator::macro(const Common::String &text, int id) {
	Common::String body;
	int lineNum = 0;
	uint pos = 0;
	while (pos < text.size()) {
		const size_t end = MIN<size_t>(text.findFirstOf('\r', pos), text.size());
		const Common::String line = text.substr(pos, end - pos);
		pos = end + 1;

		const Common::String script = statement(line, lineNum);
		if (!script.empty())
			body += Common::String::format("if vwLine <= %d then\n%s\nend if\n", lineNum, script.c_str());
		else if (!cutVWComment(line).empty())
			warning("VWTranslator::macro(): Unhandled line in member %d: '%s'", id, line.c_str());

		lineNum++;
	}

	if (_loops)
		body = Common::String::format("repeat while vwLine >= 0\n%sif vwLine >= %d then\nset vwLine to vwLine - %d\nelse\nset vwLine to -1\nend if\nend repeat\n", body.c_str(), kVWLoop, kVWLoop);
	return Common::String::format("macro vwMacro_%d\n%sset vwLine to 0\n%s", id, globalsLine().c_str(), body.c_str());
}

void LingoArchive::setSourceVW(ScriptType type, uint16 id, const Common::String &source) {
	ScriptContext *context = getScriptContext(type, id);
	if (context)
		context->_sourceVW = source;
}

void Cast::loadMacroVW(const Common::U32String &text, int id) {
	const Common::String script = VWTranslator().macro(text.encode(Common::kUtf8), id);
	debugC(3, kDebugLoading, "Cast::loadMacroVW(): %d: %s", id, script.c_str());
	_lingoArchive->addCode(script.decode(Common::kUtf8), kMovieScript, id, nullptr, kLPPForceD2 | kLPPTrimGarbage);
	_lingoArchive->patchScriptHandler(kMovieScript, CastMemberID(id, _castLibID));
	_lingoArchive->setSourceVW(kMovieScript, id, text.encode(Common::kUtf8));
}

// Turns a line of a menu into the format of Director 2
Common::String Cast::loadMenuLineVW(const Common::String &line, int &numCommands) {
	const int kFirstCommandId = 1000;		// After all cast members
	const char kSeparator = '\xC5';

	if (line.hasPrefixIgnoreCase("USER MENU:"))
		return line.substr(5) + '\r';

	const size_t separator = line.findFirstOf(kSeparator);
	Common::String item = line.substr(0, separator);
	item.trim();

	if (item.empty())
		item = " ";
	else if (item[0] == '-')
		item = "(-";
	if (separator == Common::String::npos)
		return item + '\r';

	const Common::String text = line.substr(separator + 1);
	const Common::String script = VWTranslator().action(text);
	debugC(3, kDebugLoading, "Cast::loadMenuLineVW(): '%s': '%s' -> '%s'", item.c_str(), text.c_str(), script.c_str());
	if (script.empty()) {
		if (!cutVWComment(text).empty())
			warning("Cast::loadMenuLineVW(): Unhandled command '%s'", text.c_str());
		return item + '\r';
	}

	const int id = kFirstCommandId + numCommands++;
	const Common::String name = Common::String::format("vwMenu_%d", id);
	_lingoArchive->addCode(decodeString("macro " + name + "\n" + script), kMovieScript, id, nullptr, kLPPForceD2 | kLPPTrimGarbage);
	_lingoArchive->patchScriptHandler(kMovieScript, CastMemberID(id, _castLibID));
	_lingoArchive->setSourceVW(kMovieScript, id, decodeString(text).encode(Common::kUtf8));
	return item + kSeparator + name + '\r';
}

// All variables, they also live on in the next movie
static void copyVarsVW(const char *from, const char *to) {
	DatumHash &vars = g_lingo->_globalvars;
	DatumHash copies;
	for (auto &it : vars)
		if (it._key.hasPrefixIgnoreCase(from))
			copies[to + it._key.substr(strlen(from))] = it._value;
	if (copies.empty())
		return;

	for (auto &it : vars)
		if (it._key.hasPrefixIgnoreCase(to))
			it._value = Datum();
	for (auto &it : copies)
		vars[it._key] = it._value;
}

void LB::b_vwSaveVars(int nargs) {
	copyVarsVW("vwNum_", "vwSavedNum_");
	copyVarsVW("vwStr_", "vwSavedStr_");
}

void LB::b_vwLoadVars(int nargs) {
	copyVarsVW("vwSavedNum_", "vwNum_");
	copyVarsVW("vwSavedStr_", "vwStr_");
}

// Players can contain desk accessories, which read and change the saved variables
void LB::b_vwOpenDA(int nargs) {
	openDeskAccessory(g_lingo->pop().asString());
}

// The color tables of a player are in a file next to it. Without one it is the table of the system
static void getPaletteVW(int id, byte *palette) {
	const uint32 tag = MKTAG('c', 'l', 'u', 't');
	memcpy(palette, g_director->getPalette(CastMemberID(kClutSystemMac, -1))->palette, 768);
	for (auto &it : g_director->_allSeenResFiles) {
		if (id < 128 || id > 0x3ff || !it._value->hasResource(tag, id))
			continue;

		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(it._value->getResource(tag, id));
		if (stream->size() < 8 + 256 * 8)
			return;

		stream->skip(8);

		for (int i = 0; i < 256; i++) {
			stream->skip(2);
			for (int j = 0; j < 3; j++)
				palette[i * 3 + j] = stream->readUint16() >> 8;
		}

		return;
	}
}

// COLORCYCLE first last count, COLRANGE first last color, COLORSHIFT first last destination. The changes add up until the next PALETTE
void LB::b_vwColors(int nargs) {
	const int value = g_lingo->pop().asInt();
	const int last = g_lingo->pop().asInt();
	const int first = g_lingo->pop().asInt();
	const int mode = g_lingo->pop().asInt();

	byte palette[768], old[768];
	memcpy(old, g_director->getPalette(), sizeof(old));
	memcpy(palette, old, sizeof(palette));
	auto copy = [&](int to, const byte *table, int from) {
		if (to >= 0 && to < 256 && from >= 0 && from < 256)
			memmove(palette + to * 3, table + from * 3, 3);
	};

	switch (mode) {
	case kVWColorCycle:
		if (value > 0) {
			for (int i = MAX(first, 0); i <= MIN(last, 255); i++)
				copy(i, old, i - value >= first ? i - value : i - value + last - first + 1);
		} else if (value < 0) {		// Not the other direction, the original repeats the colors before the range
			for (int i = MAX(first, 0); i <= MIN(last - value, 255); i++)
				copy(i, palette, i + value);
		}
		break;

	case kVWColorRange:
		for (int i = MAX(first, 0); i <= MIN(last, 255); i++)
			copy(i, old, value);
		break;

	case kVWColorShift:
		// The range may go on at the beginning of the table, as well as its copy
		for (int i = 0; i <= ((last - first) & 0xff); i++)
			copy((value + i) & 0xff, old, (first + i) & 0xff);
		break;

	default:
		break;
	}

	g_director->setPalette(palette, 256);
}

void LB::b_vwPalette(int nargs) {
	byte palette[768];
	getPaletteVW(g_lingo->pop().asInt(), palette);
	g_director->setPalette(palette, 256);
}

void LB::b_vwVolume(int nargs) {
	const int level = g_lingo->pop().asInt();
	DirectorSound *sound = g_director->getCurrentWindow()->getSoundManager();
	if (level >= 0 && level <= 7)
		sound->setChannelVolume(-1, level * 32);
	sound->setSoundEnabled(true);
}

// The original does an empty loop for each pixel, the time is the one of a Macintosh IIcx (16 MHz)
void LB::b_vwTransition(int nargs) {
	const int bands = CLIP(g_lingo->pop().asInt(), 1, 64);
	const int rate = CLIP(g_lingo->pop().asInt(), 1, 16);
	const TransitionType type = (TransitionType)g_lingo->pop().asInt();
	Window *window = g_director->getCurrentWindow();
	delete window->_puppetTransition;
	window->_puppetTransition = new TransParams(300 + 190 * rate, 0, 1, type);
	window->_puppetTransition->blinds = bands;
}

// DISSOLVE: a sprite, or the whole Stage, appears in this way when it changes the next time
void LB::b_vwDissolve(int nargs) {
	DissolveVW dissolve;
	const int amount = g_lingo->pop().asInt();
	const int rate = g_lingo->pop().asInt();
	int channel = g_lingo->pop().asInt();
	dissolve.isRandom = g_lingo->pop().asInt();

	const int maxRate = dissolve.isRandom ? 100 : 10;
	if (channel != -1)
		dissolve.rate = rate >= 1 && rate <= maxRate ? rate : dissolve.isRandom ? 1 : 10;
	if (dissolve.isRandom && amount >= 0 && amount <= 100)
		dissolve.amount = amount;
	if (channel < 1 || channel > 31)
		channel = 0;

	Common::HashMap<int, DissolveVW> &dissolves = g_director->getCurrentWindow()->_dissolvesVW;
	if (!channel || dissolves.contains(0))
		dissolves.clear();
	dissolves[channel] = dissolve;
}
void LB::b_vwFade(int nargs) {
	FadeVW &fade = g_director->getCurrentMovie()->getScore()->_fadeVW;
	const int palette = g_lingo->pop().asInt();
	fade.last = CLIP(g_lingo->pop().asInt(), 0, 255);
	fade.first = CLIP(g_lingo->pop().asInt(), 0, 255);
	for (int i = 2; i >= 0; i--)
		fade.color[i] = CLIP(g_lingo->pop().asInt(), 0, 0xffff) >> 8;

	fade.steps = CLIP(g_lingo->pop().asInt(), 1, 16) * 16;
	if (palette < 0)
		memcpy(fade.target, g_director->getPalette(), sizeof(fade.target));
	else
		getPaletteVW(palette, fade.target);
}

void Score::playFadeVW(bool isOut) {
	const int kStepMillis = 17;		// Each step waits for the screen
	byte start[768], palette[768];
	if (isOut)
		memcpy(start, g_director->getPalette(), sizeof(start));
	else
		memcpy(start, _fadeVW.target, sizeof(start));

	for (int step = 0; step <= _fadeVW.steps; step++) {
		const int part = isOut ? step : _fadeVW.steps - step;
		for (int i = 0; i < 256; i++) {
			// With the last one below the first one these are the colors outside
			const bool isChanged = _fadeVW.first <= _fadeVW.last ? i >= _fadeVW.first && i <= _fadeVW.last : i >= _fadeVW.first || i <= _fadeVW.last;
			for (int j = 0; j < 3; j++) {
				const int color = start[i * 3 + j];
				palette[i * 3 + j] = isChanged ? color + (_fadeVW.color[j] - color) * part / _fadeVW.steps : color;
			}
		}

		g_director->setPalette(palette, 256);
		g_director->draw();
		if (g_director->processSysEvents(true))
			break;

		g_director->delayMillis(kStepMillis);
	}

	if (!isOut) {
		g_director->setPalette(_fadeVW.target, 256);
		_fadeVW.steps = 0;
	}
}

// The state of the buttons does not belong to a movie, a chapter could tick the menu of another one
bool Score::isCheckedVW(int member) const {
	const Common::String name = Common::String::format("vwCheck_%d", member);
	return g_lingo->_globalvars.contains(name) && g_lingo->_globalvars[name].asInt();
}

// SET CHECK also changes the buttons on the screen
void Score::updateButtonsVW() {
	for (auto &it : _channels) {
		const Sprite *sprite = it->_sprite;

		// The widget is still a text if the type of the sprite has just changed
		const Graphics::MacButton *button = dynamic_cast<Graphics::MacButton *>(it->_widget);
		if (button && sprite->_cast && sprite->_cast->_type == kCastText && isButtonSprite(sprite->_spriteType) &&
				button->isHilited() != isCheckedVW(sprite->_castId.member))
			sprite->_cast->setModified(true);
	}
}

// INVERTSTYLE: 0 the sprite under the pressed pointer is inverted and gets the release, 1 only the one which was pressed first, 2 none
int Movie::getInvertStyleVW() const {
	return _vm->getVersion() < 100 && g_lingo->_globalvars.contains("vwInvertStyle") ? g_lingo->_globalvars["vwInvertStyle"].asInt() : 0;
}

void Score::clickButtonVW(uint16 spriteId) {
	Sprite *sprite = _channels[spriteId]->_sprite;
	const int access = _movie->_checkBoxAccess;
	if (!isButtonSprite(sprite->_spriteType) || access == 2)		// The actions do it
		return;

	const int member = sprite->_castId.member;
	g_lingo->_globalvars[Common::String::format("vwCheck_%d", member)] = Datum(access == 1 || !isCheckedVW(member));
	if (sprite->_cast)
		sprite->_cast->setModified(true);
}

bool Score::hasContinueButtonVW() {
	for (auto &it : _channels)
		if (it->_sprite->_scriptId.member == kVWContinue && !it->getBbox().isEmpty())
			return true;
	return false;
}

// The first player has "COMMAND:value", letters for the channels and "item=action"
static Common::String convertFirstVWAction(const Common::String &text, bool isMenu) {
	Common::String res(text);
	const size_t mark = res.findFirstOf(isMenu ? '=' : ':');
	if (mark != Common::String::npos)
		res.setChar(isMenu ? '\xC5' : ' ', mark);

	char channel1[2], channel2[2];
	char test[11];
	int len = 0;
	Common::String upper(text);
	upper.toUppercase();
	if (sscanf(upper.c_str(), "IF SPRITE %1[A-X] %10s %1[A-X] THEN %n", channel1, test, channel2, &len) == 3 && len)
		// Nothing is tested while the button is down
		res = Common::String::format("IF SPRITE %d %s %d AND NOT BUTTON THEN %s", *channel1 - 'A' + 1, test, *channel2 - 'A' + 1, text.c_str() + len);

	return res;
}

void Score::loadActionsVW() {
	Cast *cast = _movie->getCast();
	Common::ScopedPtr<Common::SeekableReadStream> data(cast->getArchive()->getDataFork());
	if (!data || data->size() < kVWHeaderPos + kVWRecordSize)
		return;
	Common::SeekableReadStream &stream = *data;

	stream.seek(14);
	const bool isFirstPlayer = stream.readUint16BE() < 1000;

	stream.seek(getVWTempoPos(cast) + 8);
	const int64 start = stream.pos();
	const uint32 size = stream.readUint32BE();
	if (stream.eos() || size > stream.size() - start)
		return;
	stream.seek(start + MAX<uint32>(size, 4));

	if (g_lingo->_globalvars.contains("vwCheckBoxStyle"))
		_movie->_checkBoxAccess = g_lingo->_globalvars["vwCheckBoxStyle"].asInt();
	if (g_lingo->_globalvars.contains("vwCheckBoxType"))
		_movie->_checkBoxType = g_lingo->_globalvars["vwCheckBoxType"].asInt();

	// All text of a field is marked
	_movie->_selStart = 0;
	_movie->_selEnd = 0x7fff;

	// Codes below 16 are commands, for the others the list has the text
	_actions[kVWContinue] = "continue";
	_actions[2] = "vwReturn 0";
	_actions[3] = "quit";
	_actions[4] = "vwReturn 1";
	_actions[5] = "shutDown";
	_actions[10] = "vwHideWindow";
	_actions[12] = "go marker(0)";
	_actions[13] = "go marker(1)";
	_actions[kVWFramePause] = "pause";

	Common::HashMap<uint16, Common::String> sources;
	Common::String menuBar;
	bool inMenus = false;
	int numCommands = 0;
	int block = 0;
	int line = 0;

	while (stream.pos() < stream.size()) {
		Common::String text;
		while (stream.pos() < stream.size()) {
			const char c = stream.readByte();
			if (c == '\r')
				break;
			if (c)
				text += c;
		}

		if (isFirstPlayer && !text.hasPrefixIgnoreCase("MENU:") && !text.hasPrefixIgnoreCase("USER MENU"))
			text = convertFirstVWAction(text, inMenus);

		if (text.hasPrefixIgnoreCase("USER MENUBAR:")) {
			menuBar = cast->decodeString(text.substr(13)).encode(Common::kUtf8);
			menuBar.trim();
			_menusVW[menuBar].clear();
			inMenus = true;
			continue;
		}

		if (inMenus) {
			_menusVW[menuBar] += cast->loadMenuLineVW(text, numCommands);
			continue;
		}

		if (text.hasPrefixIgnoreCase("MENU:")) {
			block++;
			line = 0;
			continue;
		}

		if (block < 1 || block > 15 || line > 15)
			continue;

		const int code = block * 16 + line++;
		const Common::String script = VWTranslator().action(text);
		debugC(3, kDebugLoading, "Score::loadActionsVW(): %d: '%s' -> '%s'", code, text.c_str(), script.c_str());

		if (!script.empty()) {
			_actions[code] = cast->decodeString(script).encode(Common::kUtf8);
			sources[code] = cast->decodeString(text).encode(Common::kUtf8);
		} else if (!cutVWComment(text).empty()) {
			warning("Score::loadActionsVW(): Unhandled action %d: '%s'", code, text.c_str());
		}
	}

	compileActions();
	for (auto &it : sources)
		_movie->getMainLingoArch()->setSourceVW(kScoreScript, it._key, it._value);
}

// To the frame of GOSUB or the next one. Without a GOSUB it goes to the start of the first movie
void LB::b_vwReturn(int nargs) {
	const int offset = g_lingo->pop().asInt();
	Window *window = g_director->getCurrentWindow();
	Datum frame, movie;
	if (window->_movieStack.empty()) {
		frame = 1 + offset;
		movie = window->_startMovieVW;
		g_lingo->func_goto(frame, movie);
	} else {
		window->_movieStack.back().frameI += offset;
		frame = Common::String("done");
		frame.type = SYMBOL;
		g_lingo->func_play(frame, movie);
	}
}

void LB::b_vwDialogStyle(int nargs) {
	const bool value = g_lingo->pop().asInt();
	Score *score = g_director->getCurrentMovie()->getScore();
	(g_lingo->pop().asInt() ? score->_hasFieldFrameVW : score->_acceptsKeysVW) = value;
}

// A text field gets a frame above all sprites when it becomes the active one. It stays until the sprite is gone
// or has another size or place, also if it is not a field any more
void Window::drawFieldFramesVW(Graphics::ManagedSurface *blitTo) {
	Score *score = _currentMovie->getScore();
	uint16 active = score->getSpriteIDOfActiveWidget();
	if (!score->_channels[active]->_sprite->_editable)
		active = 0;
	const Common::Rect field = active ? score->_channels[active]->getBbox() : Common::Rect();
	const bool isNew = active != score->_activeFieldVW || field != score->_activeFieldRectVW;
	score->_activeFieldVW = active;
	score->_activeFieldRectVW = field;

	for (uint i = 0; i < score->_channels.size(); i++) {
		Channel *channel = score->_channels[i];
		Common::Rect frame = channel->getBbox();
		if (!frame.isEmpty())
			frame = Common::Rect(frame.left - 4, frame.top - 2, frame.right + 4, frame.bottom + 2);

		Common::Rect &shown = channel->_fieldFrameVW;
		if (!shown.isEmpty() && shown != frame) {
			renderChannel(channel, shown, blitTo, false, true);
			shown = Common::Rect();
		}

		if (isNew && i == active && active && score->_hasFieldFrameVW) {
			shown = frame;
			addDirtyRect(frame);
		}
	}

	for (auto &channel : score->_channels)
		if (!channel->_fieldFrameVW.isEmpty())
			blitTo->frameRect(channel->_fieldFrameVW, g_director->_wm->_colorBlack);
}

} // End of namespace Director
