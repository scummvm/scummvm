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

#ifndef TIGER_RESOURCE_H
#define TIGER_RESOURCE_H

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/stream.h"

#include "graphics/surface.h"

namespace Audio {
class SeekableAudioStream;
}

namespace Tiger {

/**
 * Every object in the data files starts with a 16-bit magic number.
 * Headers are raw C structures dumped from the original authoring
 * system (little-endian); their pointer fields are garbage on disk.
 */
enum ObjectMagic {
	kMagicSound   = 0x0514,
	kMagicRtf     = 0x08F7,
	kMagicCel     = 0x091E,
	kMagicClut    = 0x09E4,
	kMagicCursor  = 0x0AD4,
	kMagicGadgets = 0x140E
};

/**
 * Positions are stored in a centred, normalised space:
 * x in [-4166.67, 4166.67] maps to 0..320, y in [-4938.27, 4938.27] maps to 0..240.
 */
int16 normToX(int32 x);
int16 normToY(int32 y);
int16 normToWidth(int32 w);
int16 normToHeight(int32 h);

class TigerObject {
public:
	explicit TigerObject(uint16 magic) : _magic(magic) {}
	virtual ~TigerObject() {}

	uint16 getMagic() const { return _magic; }

private:
	uint16 _magic;
};

/** 0x09E4 - palette: count, then R[count], G[count], B[count] as 6-bit values */
class Clut : public TigerObject {
public:
	Clut() : TigerObject(kMagicClut), _count(0) { memset(_palette, 0, sizeof(_palette)); }

	bool load(Common::SeekableReadStream &s);

	uint16 _count;
	byte _palette[256 * 3];		///< 8-bit RGB triplets
};

/** 0x091E - bitmap stored as 4 mode-X planes, optionally PackBits-compressed */
class Cel : public TigerObject {
public:
	Cel() : TigerObject(kMagicCel), _flags(0), _keyColor(0) {}

	enum {
		kFlagTransparent = 0x8000	///< pixels of _keyColor are not drawn (cel_blit)
	};

	bool isTransparent() const { return (_flags & kFlagTransparent) != 0; }
	~Cel() override { _surface.free(); }

	bool load(Common::SeekableReadStream &s);

	uint16 _flags;
	byte _keyColor;				///< transparent colour, used with kFlagTransparent
	Common::Point _pos;			///< top-left corner, in pixels
	Graphics::Surface _surface;	///< CLUT8
};

/** 0x0514 - 8-bit unsigned PCM sample, 11111 Hz */
class Sound : public TigerObject {
public:
	Sound() : TigerObject(kMagicSound), _durationMs(0) {}

	bool load(Common::SeekableReadStream &s);
	/** Returns a new stream on a copy of the sample data. */
	Audio::SeekableAudioStream *createStream() const;

	static const int kSampleRate = 11111;

	uint32 _durationMs;
	Common::Array<byte> _data;
};

/** 0x0AD4 - 16x16 monochrome cursor (AND/XOR masks, big-endian) */
class Cursor : public TigerObject {
public:
	Cursor() : TigerObject(kMagicCursor), _hotX(0), _hotY(0) {
		memset(_andMask, 0, sizeof(_andMask));
		memset(_xorMask, 0, sizeof(_xorMask));
	}

	bool load(Common::SeekableReadStream &s);

	static const int kSize = 16;

	uint16 _hotX, _hotY;
	uint16 _andMask[kSize];
	uint16 _xorMask[kSize];
};

struct Gadget {
	uint16 _id;
	byte _type;					///< 2 = rectangle
	byte _flags;				///< bit 0 = enabled
	Common::Rect _rect;			///< in pixels
	uint16 _links[5];			///< unknown, maybe keyboard navigation
};

/** 0x140E - list of clickable rectangles (a header node followed by the gadgets) */
class GadgetList : public TigerObject {
public:
	GadgetList() : TigerObject(kMagicGadgets), _id(0) {}

	bool load(Common::SeekableReadStream &s);
	/** Returns the id of the enabled gadget under pos, or 0. */
	uint16 hitTest(const Common::Point &pos) const;

	uint16 _id;
	Common::Array<Gadget> _gadgets;
};

/** 0x08F7 - scene: either a bytecode script (type 0x20) or a CD-DA segment (type 0x10) */
class Rtf : public TigerObject {
public:
	enum {
		kTypeCdAudio = 0x10,
		kTypeScript  = 0x20
	};

	Rtf() : TigerObject(kMagicRtf), _type(0), _startTrack(0), _endTrack(0) {
		memset(_startMsf, 0, sizeof(_startMsf));
		memset(_endMsf, 0, sizeof(_endMsf));
	}

	bool load(Common::SeekableReadStream &s);

	uint16 _type;
	byte _startTrack, _endTrack;
	byte _startMsf[3], _endMsf[3];
	Common::Array<uint32> _code;
};

/**
 * Reads the object at the current stream position.
 * Returns nullptr at end of stream or on error (unknown magic, truncated data).
 */
TigerObject *loadObject(Common::SeekableReadStream &s);

/** A screen file (UI/xxx.DAT): palettes, cels, gadget lists and cursors, in file order */
class ScreenResource {
public:
	~ScreenResource() { clear(); }

	bool load(const Common::Path &filename);
	void clear();

	Common::Array<Clut *> _cluts;
	Common::Array<Cel *> _cels;
	Common::Array<GadgetList *> _gadgetLists;
	Common::Array<Cursor *> _cursors;
};

/** Loads a single cursor file (UI/xxx.CRS) */
Cursor *loadCursorFile(const Common::Path &filename);

} // End of namespace Tiger

#endif // TIGER_RESOURCE_H
