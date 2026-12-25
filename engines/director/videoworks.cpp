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

#include "backends/audiocd/audiocd.h"

#include "graphics/managed_surface.h"
#include "graphics/paletteman.h"
#include "graphics/macgui/macbutton.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/overview.h"
#include "director/score.h"
#include "director/stxt.h"
#include "director/window.h"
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
				if (stxt) {
					_loadedStxts.setVal(id, stxt);
					if (!stxt->_ptext.empty() && stxt->_ptext[0] == '#')
						loadMacroVW(stxt->_ptext, id);
				}
			}
		} else if (type != 0) {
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
	memcpy(dst, src, 8);		// The rest of the main channels is something else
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
		{ "spritesizeh", "width" }, { "spritesizev", "height" }, { "spriteink", "ink" }, { "spriteactor", "type" } };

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

	if (movie.empty())
		return frame.empty() ? "" : command + " " + frame;
	if (frame.empty())
		return Common::String::format("%s movie \"%s\"", command.c_str(), movie.c_str());
	return Common::String::format("%s %s of movie \"%s\"", command.c_str(), frame.c_str(), movie.c_str());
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
		return "play done";
	if (command == "savevars" || command == "loadvars")
		return command == "savevars" ? "vwSaveVars" : "vwLoadVars";
	if (command == "sysbeep")
		return "beep";
	if (command == "da")
		return args.empty() || args.contains('"') ? "" : Common::String::format("vwOpenDA \"%s\"", args.c_str());
	// Transitions of a later player. shortcut: always 12 blinds, RATE and BANDS are ignored, use them if a title needs it
	if (command == "blinds")
		return Common::String::format("puppetTransition %d, 2, 1, 0", args.hasPrefixIgnoreCase("horizontal") ? kTransVenetianBlind : kTransVerticalBinds);
	if (command == "dissolve")		// Of one sprite, the one which appears
		return Common::String::format("puppetTransition %d, 2, 1, 1", args.hasPrefixIgnoreCase("random") ? kTransDissolvePixels : kTransDissolvePatterns);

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
		// Also for the next movies. The second number is not used
		const Common::String access = expression(nextVWWord(args));
		if (access.empty())
			return "";
		return Common::String::format("set the checkBoxAccess to %s\nset %s to the checkBoxAccess", access.c_str(), variable("vwCheckBoxStyle").c_str());
	}

	if (command == "dialogstyle") {
		// Typing, frame, selection
		static const char *const names[] = { "", "", "selStart", "selEnd" };
		Common::String res;
		for (int i = 0; i < 4 && !args.empty(); i++) {
			const Common::String value = expression(nextVWWord(args));
			if (value.empty())
				return "";
			if (*names[i])
				res += Common::String::format("set the %s to %s\n", names[i], value.c_str());
		}
		return res.empty() ? "nothing" : res;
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

void Cast::loadMacroVW(const Common::U32String &text, int id) {
	const Common::String script = VWTranslator().macro(text.encode(Common::kUtf8), id);
	debugC(3, kDebugLoading, "Cast::loadMacroVW(): %d: %s", id, script.c_str());
	_lingoArchive->addCode(script.decode(Common::kUtf8), kMovieScript, id, nullptr, kLPPForceD2 | kLPPTrimGarbage);
	_lingoArchive->patchScriptHandler(kMovieScript, CastMemberID(id, _castLibID));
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

static const int kGustavoSteps = 30;

// A picture with 16 colors, 0 is white and 15 black. Each byte has an operation and a number of pixels
static bool loadPictureGustavo(int num, Graphics::Surface &picture) {
	Common::MacResManager player;
	if (!player.open(findPath(Common::Path(g_director->getCurrentWindow()->getCurrentPath() + "Tour Engine", g_director->_dirSeparator))))
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> stream(player.getResource(MKTAG('g', 'c', 'm', 'p'), -16001 + num));
	if (!stream)
		return false;

	const uint32 width = stream->readUint32BE(), height = stream->readUint32BE();
	if (!width || !height || width > 1024 || height > 1024)
		return false;

	picture.create(width, height, Graphics::PixelFormat::createFormatCLUT8());
	for (uint y = 0; y < height; y++) {
		byte *row = (byte *)picture.getBasePtr(0, y);
		for (uint x = 0; x < width && !stream->eos();) {
			const byte op = stream->readByte();
			uint count = (op & 0x3f) + 1;
			byte data = stream->readByte(), color = data >> 4;
			if ((op & 0xc0) == 0x40)
				count += (data & 0xf) << 6;

			int shift = (op & 0xc0) == 0xc0 ? 4 : (op & 0xc0) == 0x80 ? 4 : 8;
			for (uint i = 0; i < count && x < width; i++, x++) {
				byte pixel = color;
				switch (op & 0xc0) {
				case 0x00:		// The colors themselves
					if (i && !(i & 1))
						data = stream->readByte();
					pixel = i & 1 ? data & 0xf : data >> 4;
					break;
				case 0x80:		// Differences to the pixel before, or the color of the row above
					if (i) {
						if (!shift) {
							data = stream->readByte();
							shift = 8;
						}
						shift -= 2;
						const int diff = (data >> shift) & 3;
						if (diff == 3)
							color = y ? row[(int)x - picture.pitch] : 0;
						else
							color = (color + (diff == 1 ? 1 : diff == 2 ? -1 : 0)) & 0xf;
					}
					pixel = color;
					break;
				case 0xc0:		// This color or the next one
					if (!shift) {
						data = stream->readByte();
						shift = 8;
					}
					shift--;
					pixel = (color + ((data >> shift) & 1)) & 0xf;
					break;
				default:		// A run
					break;
				}
				row[x] = pixel;
			}
		}
	}
	return true;
}

// The original animates the palette: black is there at once, the grays come and go
static void drawPictureGustavo(const Graphics::Surface &picture, const Common::Rect &rect, int step) {
	Graphics::MacWindowManager *wm = g_director->_wm;
	Window *window = g_director->getCurrentWindow();
	uint32 colors[16];
	for (int i = 0; i < 16; i++) {
		const byte gray = i == 15 ? 0 : 255 - 255 * i * step / (14 * kGustavoSteps);
		colors[i] = wm->findBestColor(gray, gray, gray);
	}

	Graphics::ManagedSurface *surface = window->getSurface();
	Common::Rect clip(rect);
	clip.clip(Common::Rect(surface->w, surface->h));
	for (int y = clip.top; y < clip.bottom; y++)
		for (int x = clip.left; x < clip.right; x++)
			surface->setPixel(x, y, colors[*(const byte *)picture.getBasePtr(x - rect.left, y - rect.top)]);
	window->setDirty(true);
}

static bool waitTicksVW(int ticks) {
	g_director->draw();
	for (int i = 0; i < ticks; i++) {
		if (g_director->processSysEvents(true) || g_director->shouldQuit())
			return true;
		g_director->delayMillis(1000 / 60);
		g_system->updateScreen();		// The mouse pointer moves
	}
	return false;
}

// Only for the screen, the next pictures are still matched with the real palette
static void fadeScreenVW(bool in) {
	if (g_director->_pixelformat.bytesPerPixel != 1)
		return;

	byte full[768], pal[768];
	if (in)
		g_director->syncPalette();
	g_system->getPaletteManager()->grabPalette(full, 0, 256);
	for (int step = 0; step <= kGustavoSteps; step++) {
		for (int i = 0; i < 768; i++)
			pal[i] = full[i] * (in ? step : kGustavoSteps - step) / kGustavoSteps;
		g_system->getPaletteManager()->setPalette(pal, 0, 256);
		waitTicksVW(1);
	}
}

// Mac II Software Overview: the action is in w, the center of the picture in x and y
static void openGustavo(DatumHash &vars) {
	const int action = vars["vwSavedNum_w"].asInt();
	int x = vars["vwSavedNum_x"].asInt(), y = vars["vwSavedNum_y"].asInt();

	switch (action) {
	case 1:		// Is this a Mac II? Then it changes to 16 colors
		vars["vwSavedNum_w"] = 0;
		return;
	case 3:
	case 5:
		fadeScreenVW(false);
		return;
	case 4:
	case 6:
		fadeScreenVW(true);
		return;
	default:
		break;
	}

	const int kind = action / 10, first = action == 2 ? 1 : action % 10, last = action == 2 ? 9 : first;
	if ((action != 2 && (kind < 1 || kind > 5)) || !first) {
		warning("LB::b_vwOpenDA(): Unhandled action %d of 'Gustavo'", action);
		return;
	}

	Window *window = g_director->getCurrentWindow();
	const bool fades = action == 2 || kind == 1 || kind == 2;
	for (int num = first; num <= last; num++) {
		Graphics::Surface picture;
		if (!loadPictureGustavo(num, picture)) {
			warning("LB::b_vwOpenDA(): Picture %d of 'Gustavo' not found", num);
			picture.free();
			return;
		}

		if (action == 2) {		// The introduction shows all of them, left and right
			x = num & 1 ? 213 : 426;
			y = 270;
		}
		Common::Rect rect(picture.w, picture.h);
		rect.moveTo(x - picture.w / 2, y - picture.h / 2);

		bool stop = false;
		if (kind != 2 && kind != 4) {
			window->render(true);		// The one before is gone
			for (int step = fades ? 0 : kGustavoSteps; step <= kGustavoSteps && !stop; step++) {
				drawPictureGustavo(picture, rect, step);
				stop = waitTicksVW(1);
			}
		}
		if (action == 2 && !stop)
			stop = waitTicksVW(90);
		if (action == 2 || kind == 2 || kind == 4) {
			for (int step = fades ? kGustavoSteps : 0; step >= 0 && !stop; step--) {
				drawPictureGustavo(picture, rect, step);
				stop = waitTicksVW(1);
			}
			window->render(true);
			g_director->draw();
		}
		picture.free();
	}
}

// Each pattern has the pixels of the one before
static const uint64 kDissolvePatternsVW[] = {
	0x8000000000000000, 0x8000000008000000, 0x8800000088000000, 0x8800220088002200, 0xaa002200aa002200,
	0xaa00aa00aa00aa00, 0xaa44aa00aa44aa00, 0xaa44aa11aa44aa11, 0xaa55aa11aa55aa11, 0xaa55aa55aa55aa55,
	0xee55aa55ee55aa55, 0xee55bb55ee55bb55, 0xff55bb55ff55bb55, 0xff55ff55ff55ff55, 0xffddff55ffddff55,
	0xffddff77ffddff77, 0xffffff77ffffff77, 0xfffffff7ffffff7f, 0xffffffffffffff7f, 0xffffffffffffffff
};

// The Stage changes to a color or to a picture, but not inside of the rectangles. Returns true after a click
static bool dissolveStageVW(uint32 color, const Graphics::ManagedSurface *picture, const Common::Array<Common::Rect> &keep, int ticks) {
	Window *window = g_director->getCurrentWindow();
	Graphics::ManagedSurface *surface = window->getSurface();
	bool stop = false;

	for (uint step = 0; step < ARRAYSIZE(kDissolvePatternsVW); step++) {
		if (stop)
			step = ARRAYSIZE(kDissolvePatternsVW) - 1;
		for (int y = 0; y < surface->h; y++) {
			const byte row = kDissolvePatternsVW[step] >> (56 - 8 * (y & 7));
			for (int x = 0; x < surface->w; x++) {
				if (!(row & (0x80 >> (x & 7))))
					continue;
				bool kept = false;
				for (auto &rect : keep)
					kept |= rect.contains(x, y);
				if (!kept)
					surface->setPixel(x, y, picture ? picture->getPixel(x, y) : color);
			}
		}
		window->setDirty(true);
		stop |= waitTicksVW(ticks);
	}
	return stop;
}

// MacDraw II: the Stage dissolves to white
static void openEagle3() {
	dissolveStageVW(g_director->_wm->_colorWhite, nullptr, Common::Array<Common::Rect>(), 2);
}

// Scanner Tour: only up to five rectangles stay visible for some time
static void openEagle4(DatumHash &vars) {
	const int mode = vars["vwSavedNum_a"].asInt(), hold = vars["vwSavedNum_d"].asInt(), ticks = vars["vwSavedNum_f"].asInt();
	Common::Array<Common::Rect> keep;
	for (char c = 'g'; c <= 'w'; c += 4) {		// Left, top, right and bottom
		int side[4];
		for (int i = 0; i < 4; i++)
			side[i] = vars[Common::String::format("vwSavedNum_%c", c + i)].asInt();
		if (!side[3])
			break;
		if (side[0] < side[2] && side[1] < side[3])
			keep.push_back(Common::Rect(side[0], side[1], side[2], side[3]));
	}

	Graphics::MacWindowManager *wm = g_director->_wm;
	Graphics::ManagedSurface before;
	before.copyFrom(*g_director->getCurrentWindow()->getSurface());
	// The fastest speed was as fast as the Mac could draw
	bool stop = dissolveStageVW(vars["vwSavedNum_b"].asInt() ? wm->_colorBlack : wm->_colorWhite, nullptr, keep, MAX(ticks, 1));
	if (!stop)
		stop = waitTicksVW(hold);
	if (mode != 2)
		stop |= dissolveStageVW(0, &before, keep, stop || mode == 1 ? 0 : 1);
	if (stop)
		vars["vwSavedNum_e"] = 1;
}

// Players can contain desk accessories, which read and change the saved variables
void LB::b_vwOpenDA(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	DatumHash &vars = g_lingo->_globalvars;

	if (name.equalsIgnoreCase("Kerry")) {		// StarDate: plays an audio CD
		AudioCDManager *cd = g_system->getAudioCDManager();
		int result = 0;
		switch (vars["vwSavedNum_y"].asInt()) {
		case 1:		// The movies always have the same number for the first (w) and the last track (x)
			cd->open();
			if (!cd->play(vars["vwSavedNum_w"].asInt(), 1, 0, 0))
				result = -1;
			break;
		case 2:
			cd->stop();
			break;
		case 11:	// Status of the drive: playing or completed
			result = cd->isPlaying() ? 0 : 3;
			break;
		default:
			warning("LB::b_vwOpenDA(): Unhandled action %d of 'Kerry'", vars["vwSavedNum_y"].asInt());
			break;
		}
		vars["vwSavedNum_z"] = result;
	} else if (name.equalsIgnoreCase("Gustavo")) {
		openGustavo(vars);
	} else if (name.equalsIgnoreCase("Eagle3")) {
		openEagle3();
	} else if (name.equalsIgnoreCase("Eagle4")) {
		openEagle4(vars);
	} else if (!name.equalsIgnoreCase("SleepDA")) {		// Only keeps a portable awake
		warning("LB::b_vwOpenDA(): Unhandled desk accessory '%s'", name.c_str());
	}
}

// The state of the buttons does not belong to a movie, a chapter could tick the menu of another one
bool Score::isCheckedVW(int member) const {
	const Common::String name = Common::String::format("vwCheck_%d", member);
	return g_lingo->_globalvars.contains(name) && g_lingo->_globalvars[name].asInt();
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
	if (!data)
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

	_movie->_checkBoxType = Graphics::kCBInsetBlack;
	if (g_lingo->_globalvars.contains("vwCheckBoxStyle"))
		_movie->_checkBoxAccess = g_lingo->_globalvars["vwCheckBoxStyle"].asInt();

	// All text of a field is marked
	_movie->_selStart = 0;
	_movie->_selEnd = 0x7fff;

	// Codes below 16 are commands, for the others the list has the text
	_actions[kVWContinue] = "continue";
	_actions[2] = "play done";
	_actions[3] = "quit";
	_actions[4] = "play done";
	_actions[5] = "shutDown";
	_actions[12] = "go marker(0)";
	_actions[13] = "go marker(1)";
	_actions[kVWFramePause] = "pause";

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
		if (!script.empty())
			_actions[code] = cast->decodeString(script).encode(Common::kUtf8);
		else if (!cutVWComment(text).empty())
			warning("Score::loadActionsVW(): Unhandled action %d: '%s'", code, text.c_str());
	}

	compileActions();
}

} // End of namespace Director
