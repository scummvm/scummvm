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

#include "common/debug.h"
#include "common/file.h"
#include "common/textconsole.h"

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"

#include "tiger/detection.h"
#include "tiger/resource.h"

namespace Tiger {

// Header sizes, as read by the original loaders (api_load and the load_* functions)
enum {
	kClutHeaderSize   = 0x10,
	kCelHeaderSize    = 0x2E,
	kSoundHeaderSize  = 0x46,
	kRtfHeaderSize    = 0x1E,
	kCursorHeaderSize = 0x1C,
	kGadgetNodeSize   = 0x1E
};

// Normalised coordinate space (see load_celBody)
static const double kXHalfRange = 4166.666666666667;
static const double kXRange     = 8333.333333333334;
static const double kYHalfRange = 4938.271604938272;
static const double kYRange     = 9876.543209876543;

int16 normToX(int32 x) {
	return (int16)((x + kXHalfRange) * 320.0 / kXRange + 0.5);
}

int16 normToY(int32 y) {
	return (int16)((y + kYHalfRange) * 240.0 / kYRange + 0.5);
}

int16 normToWidth(int32 w) {
	return (int16)(w * 320.0 / kXRange + 0.5);
}

int16 normToHeight(int32 h) {
	return (int16)(h * 240.0 / kYRange + 0.5);
}

static bool readHeader(Common::SeekableReadStream &s, byte *buf, uint32 size, uint16 magic) {
	if (s.read(buf, size) != size) {
		warning("Tiger: truncated header for object 0x%04X", magic);
		return false;
	}
	if (READ_LE_UINT16(buf) != magic) {
		warning("Tiger: bad magic 0x%04X, expected 0x%04X", READ_LE_UINT16(buf), magic);
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------

bool Clut::load(Common::SeekableReadStream &s) {
	byte hdr[kClutHeaderSize];
	if (!readHeader(s, hdr, sizeof(hdr), kMagicClut))
		return false;

	_count = READ_LE_UINT16(hdr + 2);
	if (_count > 256) {
		warning("Tiger: palette with %d entries", _count);
		return false;
	}

	byte planes[3][256];
	for (int c = 0; c < 3; ++c) {
		if (s.read(planes[c], _count) != _count)
			return false;
	}

	for (int i = 0; i < _count; ++i) {
		for (int c = 0; c < 3; ++c)
			_palette[i * 3 + c] = (planes[c][i] & 0x3F) * 255 / 63;
	}

	debugC(2, kDebugResource, "CLUT: %d entries", _count);
	return true;
}

// ---------------------------------------------------------------------------

/**
 * PackBits line decoder (see blit_celModeX): control byte c < 0x80 copies c+1 literal
 * bytes, otherwise the next byte is repeated 257-c times.
 */
static void unpackLine(const byte *src, uint32 srcSize, byte *dst, int count) {
	uint32 pos = 0;
	int out = 0;

	while (out < count && pos < srcSize) {
		byte c = src[pos++];
		if (c < 0x80) {
			int len = c + 1;
			for (int i = 0; i < len && pos < srcSize; ++i, ++pos) {
				if (out < count)
					dst[out++] = src[pos];
			}
		} else {
			if (pos >= srcSize)
				break;
			byte v = src[pos++];
			int len = 257 - c;
			for (int i = 0; i < len && out < count; ++i)
				dst[out++] = v;
		}
	}
}

bool Cel::load(Common::SeekableReadStream &s) {
	byte hdr[kCelHeaderSize];
	if (!readHeader(s, hdr, sizeof(hdr), kMagicCel))
		return false;

	_flags = READ_LE_UINT16(hdr + 0x02);
	const uint16 height = READ_LE_UINT16(hdr + 0x08);
	const uint16 width = READ_LE_UINT16(hdr + 0x0A);
	const int16 x = (int16)READ_LE_UINT16(hdr + 0x0C);
	const int16 y = (int16)READ_LE_UINT16(hdr + 0x0E);
	_keyColor = hdr[0x10];
	const uint32 packedSize = READ_LE_UINT32(hdr + 0x12);
	uint16 planeSize[4];
	for (int p = 0; p < 4; ++p)
		planeSize[p] = READ_LE_UINT16(hdr + 0x16 + 2 * p);

	if (width == 0 || height == 0 || width > 640 || height > 480) {
		warning("Tiger: unexpected cel size %dx%d", width, height);
		return false;
	}

	// Same conversion and clamping as load_celBody
	int16 px = normToX(x);
	int16 py = normToY(y);
	px = CLIP<int16>(px, 0, MAX<int16>(0, 320 - width));
	py = CLIP<int16>(py, 0, MAX<int16>(0, 240 - height));
	_pos = Common::Point(px, py);

	_surface.create(width, height, Graphics::PixelFormat::createFormatCLUT8());

	const int rawPitch = (width + 3) / 4;
	Common::Array<byte> plane;
	Common::Array<byte> line(rawPitch);

	for (int p = 0; p < 4; ++p) {
		plane.resize(planeSize[p]);
		if (planeSize[p] && s.read(plane.data(), planeSize[p]) != planeSize[p]) {
			warning("Tiger: truncated cel plane %d", p);
			return false;
		}

		// Number of columns held by this plane: p, p+4, p+8...
		const int cols = (width > p) ? (width - p + 3) / 4 : 0;
		if (!cols)
			continue;

		for (int row = 0; row < height; ++row) {
			const byte *src;
			if (packedSize) {
				// u16 line offsets (relative to the plane start), then PackBits lines
				if ((uint32)(row + 1) * 2 > planeSize[p])
					break;
				uint16 offset = READ_LE_UINT16(plane.data() + row * 2);
				if (offset >= planeSize[p])
					continue;
				unpackLine(plane.data() + offset, planeSize[p] - offset, line.data(), cols);
				src = line.data();
			} else {
				if ((uint32)(row + 1) * rawPitch > planeSize[p])
					break;
				src = plane.data() + row * rawPitch;
			}

			byte *dst = (byte *)_surface.getBasePtr(p, row);
			for (int i = 0; i < cols; ++i)
				dst[i * 4] = src[i];
		}
	}

	debugC(2, kDebugResource, "Cel: %dx%d at (%d,%d), flags 0x%04X, %s", width, height,
		   _pos.x, _pos.y, _flags, packedSize ? "packed" : "raw");
	return true;
}

// ---------------------------------------------------------------------------

bool Sound::load(Common::SeekableReadStream &s) {
	byte hdr[kSoundHeaderSize];
	if (!readHeader(s, hdr, sizeof(hdr), kMagicSound))
		return false;

	_durationMs = READ_LE_UINT32(hdr + 0x04);
	const uint32 size = READ_LE_UINT32(hdr + 0x2C);
	if (size > s.size() - s.pos()) {
		warning("Tiger: truncated sound (%d bytes)", size);
		return false;
	}

	_data.resize(size);
	if (size && s.read(_data.data(), size) != size)
		return false;

	debugC(2, kDebugResource, "Sound: %d bytes, %d ms", size, _durationMs);
	return true;
}

Audio::SeekableAudioStream *Sound::createStream() const {
	if (_data.empty())
		return nullptr;

	byte *buf = (byte *)malloc(_data.size());
	memcpy(buf, _data.data(), _data.size());
	return Audio::makeRawStream(buf, _data.size(), kSampleRate, Audio::FLAG_UNSIGNED, DisposeAfterUse::YES);
}

// ---------------------------------------------------------------------------

bool Cursor::load(Common::SeekableReadStream &s) {
	byte hdr[kCursorHeaderSize];
	if (!readHeader(s, hdr, sizeof(hdr), kMagicCursor))
		return false;

	// Passed as BX/CX to INT 33h function 9 (see the cursor install routine sub_15CB6)
	_hotX = READ_LE_UINT16(hdr + 0x10);
	_hotY = READ_LE_UINT16(hdr + 0x12);

	// Masks are stored big-endian (the original loader byte-swaps them)
	for (int i = 0; i < kSize; ++i)
		_andMask[i] = s.readUint16BE();
	for (int i = 0; i < kSize; ++i)
		_xorMask[i] = s.readUint16BE();

	return !s.err();
}

// ---------------------------------------------------------------------------

bool GadgetList::load(Common::SeekableReadStream &s) {
	byte node[kGadgetNodeSize];
	if (!readHeader(s, node, sizeof(node), kMagicGadgets))
		return false;

	_id = READ_LE_UINT16(node + 0x04);
	const uint16 count = READ_LE_UINT16(node + 0x06);

	for (uint i = 0; i < count; ++i) {
		if (!readHeader(s, node, sizeof(node), kMagicGadgets))
			return false;

		Gadget g;
		g._type = node[0x02];
		g._flags = node[0x03];
		g._id = READ_LE_UINT16(node + 0x04);

		const int16 w = (int16)READ_LE_UINT16(node + 0x08);
		const int16 h = (int16)READ_LE_UINT16(node + 0x0A);
		const int16 x = (int16)READ_LE_UINT16(node + 0x0C);
		const int16 y = (int16)READ_LE_UINT16(node + 0x0E);
		// The original hit-tests in normalised units; converting once is close enough
		const int16 px = normToX(x);
		const int16 py = normToY(y);
		g._rect = Common::Rect(px, py, px + normToWidth(w), py + normToHeight(h));

		for (int l = 0; l < 5; ++l)
			g._links[l] = READ_LE_UINT16(node + 0x10 + 2 * l);

		_gadgets.push_back(g);
	}

	debugC(2, kDebugResource, "Gadget list %d: %d gadgets", _id, _gadgets.size());
	return true;
}

uint16 GadgetList::hitTest(const Common::Point &pos) const {
	for (uint i = 0; i < _gadgets.size(); ++i) {
		const Gadget &g = _gadgets[i];
		if ((g._flags & 1) && g._rect.contains(pos))
			return g._id;
	}
	return 0;
}

// ---------------------------------------------------------------------------

bool Rtf::load(Common::SeekableReadStream &s) {
	byte hdr[kRtfHeaderSize];
	if (!readHeader(s, hdr, sizeof(hdr), kMagicRtf))
		return false;

	_type = READ_LE_UINT16(hdr + 0x02);
	_startTrack = hdr[0x05];
	memcpy(_startMsf, hdr + 0x06, 3);
	_endTrack = hdr[0x0A];
	memcpy(_endMsf, hdr + 0x0B, 3);

	if (_type == kTypeScript) {
		const uint32 size = READ_LE_UINT32(hdr + 0x16);
		if (size > s.size() - s.pos()) {
			warning("Tiger: truncated script (%d bytes)", size);
			return false;
		}
		_code.resize(size / 4);
		for (uint i = 0; i < _code.size(); ++i)
			_code[i] = s.readUint32LE();
	}

	debugC(2, kDebugResource, "RTF: type 0x%02X, %d dwords", _type, _code.size());
	return !s.err();
}

// ---------------------------------------------------------------------------

template<class T>
static TigerObject *loadAs(Common::SeekableReadStream &s) {
	T *obj = new T();
	if (!obj->load(s)) {
		delete obj;
		return nullptr;
	}
	return obj;
}

TigerObject *loadObject(Common::SeekableReadStream &s) {
	if (s.pos() + 2 > s.size())
		return nullptr;

	const uint16 magic = s.readUint16LE();
	s.seek(-2, SEEK_CUR);

	switch (magic) {
	case kMagicClut:
		return loadAs<Clut>(s);
	case kMagicCel:
		return loadAs<Cel>(s);
	case kMagicSound:
		return loadAs<Sound>(s);
	case kMagicCursor:
		return loadAs<Cursor>(s);
	case kMagicGadgets:
		return loadAs<GadgetList>(s);
	case kMagicRtf:
		return loadAs<Rtf>(s);
	default:
		warning("Tiger: unknown object magic 0x%04X at offset %d", magic, (int)s.pos());
		return nullptr;
	}
}

// ---------------------------------------------------------------------------

bool ScreenResource::load(const Common::Path &filename) {
	clear();

	Common::File f;
	if (!f.open(filename)) {
		warning("Tiger: can't open screen '%s'", filename.toString().c_str());
		return false;
	}

	// Same as load_screen: read objects until EOF, only 4 types are allowed
	while (f.pos() < f.size()) {
		TigerObject *obj = loadObject(f);
		if (!obj)
			return false;

		switch (obj->getMagic()) {
		case kMagicClut:
			_cluts.push_back((Clut *)obj);
			break;
		case kMagicCel:
			_cels.push_back((Cel *)obj);
			break;
		case kMagicGadgets:
			_gadgetLists.push_back((GadgetList *)obj);
			break;
		case kMagicCursor:
			_cursors.push_back((Cursor *)obj);
			break;
		default:
			warning("Tiger: unexpected object 0x%04X in screen '%s'", obj->getMagic(), filename.toString().c_str());
			delete obj;
			return false;
		}
	}

	debugC(1, kDebugResource, "Screen '%s': %d CLUTs, %d cels, %d gadget lists, %d cursors",
		   filename.toString().c_str(), _cluts.size(), _cels.size(), _gadgetLists.size(), _cursors.size());
	return true;
}

void ScreenResource::clear() {
	for (uint i = 0; i < _cluts.size(); ++i)
		delete _cluts[i];
	for (uint i = 0; i < _cels.size(); ++i)
		delete _cels[i];
	for (uint i = 0; i < _gadgetLists.size(); ++i)
		delete _gadgetLists[i];
	for (uint i = 0; i < _cursors.size(); ++i)
		delete _cursors[i];
	_cluts.clear();
	_cels.clear();
	_gadgetLists.clear();
	_cursors.clear();
}

Cursor *loadCursorFile(const Common::Path &filename) {
	Common::File f;
	if (!f.open(filename)) {
		warning("Tiger: can't open cursor '%s'", filename.toString().c_str());
		return nullptr;
	}
	TigerObject *obj = loadObject(f);
	if (obj && obj->getMagic() != kMagicCursor) {
		delete obj;
		obj = nullptr;
	}
	return (Cursor *)obj;
}

} // End of namespace Tiger
