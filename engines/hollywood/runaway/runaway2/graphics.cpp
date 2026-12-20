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

#include "common/endian.h"
#include "common/random.h"
#include "common/util.h"
#include "hollywood/runaway/runaway1/font.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway2/graphics.h"

namespace Hollywood {

bool RunawayFont::loadTurtleDemo(Common::Array<byte> pixels, const Common::Array<byte> &metrics) {
	static const byte glyphs[] = {
		190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190,
		190, 190, 92, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190,
		254, 83, 81, 89, 112, 180, 113, 90, 68, 69, 190, 71, 77, 70, 79, 75,
		58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 80, 78, 73, 72, 74, 85,
		118, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
		15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 87, 76, 88, 190, 107,
		190, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41,
		42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 190, 190, 190, 91, 190,
		190, 190, 190, 190, 190, 187, 190, 190, 190, 190, 190, 190, 153, 190, 190, 190,
		190, 90, 90, 190, 190, 190, 70, 190, 190, 190, 190, 190, 154, 190, 190, 190,
		190, 82, 190, 190, 115, 190, 190, 190, 190, 106, 190, 110, 190, 190, 114, 190,
		190, 190, 181, 190, 190, 190, 190, 117, 190, 190, 190, 111, 188, 190, 190, 84,
		155, 101, 182, 190, 144, 190, 190, 94, 156, 102, 183, 145, 157, 103, 184, 146,
		190, 86, 158, 104, 185, 190, 147, 190, 190, 159, 105, 186, 109, 190, 190, 93,
		96, 53, 148, 189, 139, 190, 190, 95, 97, 54, 149, 140, 98, 55, 150, 141,
		116, 40, 99, 56, 151, 190, 142, 190, 190, 100, 57, 152, 108, 190, 190, 143,
	};
	if (metrics.size() != 191 * 7 || !load(Common::move(pixels), metrics, 4, Common::EN_ANY, 30))
		return false;
	memcpy(_glyphMap, glyphs, sizeof(_glyphMap));
	_windowsGlyphs = true;
	byte high[128];
	for (uint i = 0; i < ARRAYSIZE(high); ++i)
		high[i] = 128 + i;
	_characters = Common::U32String((const char *)high, ARRAYSIZE(high), Common::kWindows1252);
	return true;
}

static uint turtleSpriteChunkCount(uint set) {
	switch (set) {
	case 1: return 203;
	case 2: return 406;
	case 3: return 404;
	case 4: case 5: return 202;
	default: return 0;
	}
}

bool RunawayActor::loadTurtle(uint set, uint base) {
	Common::File file;
	const uint count = turtleSpriteChunkCount(set);
	if (!file.open(Common::Path(Common::String::format("RESOURCE.SP%u", set))) || file.readUint32LE() != count * 4)
		return false;
	_turtleSet = set;
	Common::Array<byte> palette;
	if (!readRunawayIndexedChunk(file, 4, count, base, palette) || palette.size() % 2 || palette.size() > 0x20000 ||
			!readRunawayIndexedChunk(file, 4, count, base + 1, _descriptors) || _descriptors.size() != kFacings * kFrames * 32 ||
			!readRunawayIndexedChunk(file, 4, count, base + 10, _headDescriptors) || _headDescriptors.size() != kHeadFacings * 38 * 32)
		return false;
	for (uint i = 0; i < kFacings; ++i) {
		if (!readRunawayIndexedChunk(file, 4, count, base + 2 + i, _banks[i]))
			return false;
	}
	for (uint i = 0; i < kHeadFacings; ++i) {
		if (!readRunawayIndexedChunk(file, 4, count, base + 11 + i, _headBanks[i]))
			return false;
	}
	_width = _height = 600;
	_anchorX = 300;
	_anchorY = 485;
	_headFrames = 38;
	// SP1 head frames end at row 166. Keep the standing body's neck below it.
	_headHeight = set == 1 ? 167 : 176;
	_wideIndices = true;
	_loadedModel = base;
	_idleChunk = -1;
	_facing = _frame = _headFrame = -1;
	_palette.resize(palette.size() / 2);
	_litPalette.resize(_palette.size());
	_paletteLight = 0xffffffff;
	for (uint i = 0; i < _palette.size(); ++i)
		_palette[i] = READ_LE_UINT16(&palette[i * 2]);
	_pixels.resize(_width * _height);
	_opacity.resize(_width * _height);
	_shadow.resize(_width * _height);
	return setFrame(1, 0);
}

static const byte kActionFrames[] = {41, 19, 36, 11, 12, 12, 17};

static uint turtleActionLength(uint set, uint action) {
	if (action == 1 && set >= 3)
		return 39;
	if (action == 3 && set >= 3)
		return 38;
	return kActionFrames[action - 1];
}

bool RunawayActor::loadTurtleAction(byte facing, uint action, Common::Array<byte> &descriptors, Common::Array<byte> &bank) {
	// Each of six directions has seven action banks after the head sprites.
	static const byte directions[] = {0, 1, 0, 2, 3, 4, 0, 5};
	if (!_wideIndices || facing >= ARRAYSIZE(directions) || !action || action > ARRAYSIZE(kActionFrames))
		return false;
	const uint chunk = _loadedModel + 17 + 2 * (directions[facing] * 7 + action - 1);
	Common::File file;
	const uint count = turtleSpriteChunkCount(_turtleSet);
	if (!file.open(Common::Path(Common::String::format("RESOURCE.SP%u", _turtleSet))) || file.readUint32LE() != count * 4 ||
			!readRunawayIndexedChunk(file, 4, count, chunk, descriptors) || descriptors.size() != 100 * 32 ||
			!readRunawayIndexedChunk(file, 4, count, chunk + 1, bank))
		return false;
	descriptors.resize(turtleActionLength(_turtleSet, action) * 32);
	return true;
}

void RunawayActor::buildTurtleActionFrames(uint action, uint trim, Common::RandomSource &random, Common::Array<byte> &frames) const {
	// SP2 contains two extra scratch frames that the game never plays.
	const uint length = action == 1 && _turtleSet == 2 ? 39 : turtleActionLength(_turtleSet, action);
	assert(trim < length);
	const uint count = length - trim;
	frames.clear();
	if (action == 3) {
		// Thinking holds the pose before the blink cel. SP2 skips the hold.
		const uint blink = _turtleSet == 1 ? 20 : 22;
		for (uint i = 0; i < blink; ++i)
			frames.push_back(i);
		const uint hold = _turtleSet == 2 ? 0 : (1 + random.getRandomNumber(9)) * 10;
		for (uint i = 0; i < hold; ++i) {
			if (i && frames.back() != blink && !random.getRandomNumber(24)) {
				for (uint j = 0; j < 3; ++j)
					frames.push_back(blink);
			} else {
				frames.push_back(blink - 1);
			}
		}
		for (uint i = count - 15; i < count; ++i)
			frames.push_back(i);
		return;
	}
	for (uint i = 0; i < count; ++i)
		frames.push_back(i);
}

bool RunawayActor::loadTurtleReach(byte facing, uint action) {
	return loadTurtleAction(facing, action, _actionDescriptors, _actionBank);
}

namespace Runaway2 {

bool RoomGraphic::load(ChunkArchive &archive, uint chunk, Format format) {
	Common::Array<byte> data;
	if (!archive.readVariableChunk(chunk, data))
		return false;
	if (format == kAnimation) {
		Common::Array<byte> pixels;
		return archive.readVariableChunk(chunk + 1, pixels) && loadAnimation(data, Common::move(pixels));
	}
	if (format == kPackedAnimation || format == kWideAnimation)
		return loadPackedAnimation(Common::move(data), format == kWideAnimation);
	return loadPatch(Common::move(data), format);
}

bool RoomGraphic::loadPatch(Common::Array<byte> data, Format format) {
	assert(format == kPatch || format == kMask || format == kGlass || format == kWidePatch);
	if (data.size() < 2)
		return false;
	_format = format;
	_data = Common::move(data);
	_offsets.resize(1);
	_runs.resize(1);
	_offsets[0] = 2;
	_runs[0] = READ_LE_UINT16(_data.data());
	return validate();
}

bool RoomGraphic::loadInterface(Common::File &file, uint chunk) {
	Common::Array<byte> descriptors, pixels;
	return readRunawayIndexedChunk(file, 24, 312, chunk, descriptors) &&
		readRunawayIndexedChunk(file, 24, 312, chunk + 1, pixels) && loadAnimation(descriptors, Common::move(pixels));
}

bool RoomGraphic::loadAnimation(const Common::Array<byte> &descriptors, Common::Array<byte> pixels) {
	_format = kAnimation;
	_data = Common::move(pixels);
	if (descriptors.size() < 2)
		return false;
	const uint frames = READ_LE_UINT16(descriptors.data());
	if (!frames || descriptors.size() != 2 + 14 * frames)
		return false;
	return readFrames(descriptors.data() + 2, frames, 0);
}

bool RoomGraphic::loadPackedAnimation(Common::Array<byte> data, bool wide) {
	if (data.size() < 2)
		return false;
	const uint frames = READ_LE_UINT16(data.data());
	const uint start = 2 + 14 * frames;
	if (!frames || start > data.size())
		return false;
	_format = wide ? kWideAnimation : kAnimation;
	_data = Common::move(data);
	// The wide format counts offsets from the chunk, including the frame table.
	if (wide && READ_LE_UINT32(_data.data() + 2) != start)
		return false;
	return readFrames(_data.data() + 2, frames, wide ? 0 : start);
}

bool RoomGraphic::loadWideFrame(Common::Array<byte> data, uint runs) {
	if (runs > 0xffff)
		return false;
	_format = kWideAnimation;
	_data = Common::move(data);
	_offsets.resize(1);
	_runs.resize(1);
	_offsets[0] = 0;
	_runs[0] = runs;
	return validate();
}

int RoomGraphic::spanStride(byte mode) const {
	if (_format == kWideAnimation || _format == kWidePatch) {
		static const int sizes[] = {2, 3, 0, 0, 1, 4};
		return mode < ARRAYSIZE(sizes) ? sizes[mode] : -1;
	}
	return mode < 2 ? (_format == kMask ? 0 : 2) + mode : -1;
}

bool RoomGraphic::readFrames(const byte *descriptors, uint frames, uint start) {
	_offsets.resize(frames);
	_runs.resize(frames);
	for (uint i = 0; i < frames; ++i) {
		const byte *entry = descriptors + 14 * i;
		const uint32 offset = READ_LE_UINT32(entry);
		if (offset > _data.size() - start)
			return false;
		_offsets[i] = start + offset;
		_runs[i] = READ_LE_UINT16(entry + 12);
	}
	return validate();
}

bool RoomGraphic::validate() const {
	for (uint i = 0; i < _offsets.size(); ++i) {
		uint at = _offsets[i];
		const uint end = i + 1 < _offsets.size() ? _offsets[i + 1] : _data.size();
		if (at > end || end > _data.size())
			return false;
		for (uint j = 0; j < _runs[i]; ++j) {
			const uint header = _format == kAnimation ? 6 : 7;
			if (end - at < header)
				return false;
			const byte *span = &_data[at];
			const uint count = _format == kAnimation ? span[5] : READ_LE_UINT16(span + 5);
			const int stride = spanStride(span[4]);
			at += header;
			if (stride < 0 || count * stride > end - at)
				return false;
			at += count * stride;
		}
		if (at != end)
			return false;
	}
	return true;
}

Common::Rect RoomGraphic::bounds(uint frame) const {
	assert(_format == kAnimation && frame < frameCount());
	Common::Rect rect;
	uint at = _offsets[frame];
	for (uint i = 0; i < _runs[frame]; ++i) {
		const byte *span = &_data[at];
		const int x = READ_LE_UINT16(span), y = READ_LE_UINT16(span + 2);
		const Common::Rect run(x, y, x + span[5], y + 1);
		if (i == 0)
			rect = run;
		else
			rect.extend(run);
		at += 6 + span[5] * (2 + span[4]);
	}
	return rect;
}

bool RoomGraphic::covers(uint frame, int x, int y) const {
	if (_format != kAnimation || frame >= frameCount())
		return false;
	uint at = _offsets[frame];
	for (uint j = 0; j < _runs[frame]; ++j) {
		const byte *span = &_data[at];
		const int dx = x - READ_LE_UINT16(span);
		if (y == READ_LE_UINT16(span + 2) && dx >= 0 && dx < span[5])
			return true;
		at += 6 + span[5] * (2 + span[4]);
	}
	return false;
}

// Player frames are composed before scaling. Keep the edges and the
// projected shadow translucent until the finished actor is drawn.
static void drawSpriteSpan(uint32 *dst, const Graphics::PixelFormat &format, const byte *src, uint count, byte mode) {
	const Graphics::PixelFormat rgb565(2, 5, 6, 5, 0, 11, 5, 0, 0);
	for (uint i = 0; i < count; ++i, ++dst) {
		if (mode == 3 || mode == 4) {
			const byte alpha = mode == 3 ? 127 : *src++;
			if (!*dst)
				*dst = format.ARGBToColor(alpha, 0, 0, 0);
		} else if (mode == 0 || mode == 1) {
			byte r, g, b;
			rgb565.colorToRGB(READ_LE_UINT16(src), r, g, b);
			src += 2;
			const byte alpha = mode == 0 ? 255 : *src++;
			if (alpha)
				*dst = format.ARGBToColor(alpha, r, g, b);
		}
	}
}

void RoomGraphic::draw(Graphics::ManagedSurface &surface, Common::Point origin, uint frame, const Graphics::ManagedSurface *background) const {
	if (frame >= frameCount() || ((_format == kMask || _format == kGlass) && !background))
		return;
	uint at = _offsets[frame];
	for (uint j = 0; j < _runs[frame]; ++j) {
		const byte *span = &_data[at];
		const int roomX = READ_LE_UINT16(span), roomY = READ_LE_UINT16(span + 2);
		const int x = origin.x + roomX, y = origin.y + roomY;
		const byte mode = span[4];
		const bool alpha = mode == 1 || mode == 4;
		const int count = _format == kAnimation ? span[5] : READ_LE_UINT16(span + 5);
		const int stride = spanStride(mode);
		at += _format == kAnimation ? 6 : 7;
		const byte *pixels = _data.data() + at;
		at += count * stride;
		const int first = MAX(0, -x), last = MIN<int>(count, surface.w - x);
		if (y < 0 || y >= surface.h || first >= last)
			continue;
		if (surface.format.bytesPerPixel == 4) {
			assert(_format == kWideAnimation);
			drawSpriteSpan((uint32 *)surface.getBasePtr(x + first, y), surface.format, pixels + first * stride, last - first, mode);
			continue;
		}
		const uint16 *room = nullptr;
		const bool glass = _format == kGlass && alpha;
		const bool mask = _format == kMask || mode == 2 || mode == 4;
		if (mask || glass) {
			if (!background || roomY >= background->h || roomX + last > background->w)
				continue;
			room = (const uint16 *)background->getBasePtr(roomX, roomY);
		}
		uint16 *out = (uint16 *)surface.getBasePtr(x + first, y);
		if (mode == 3) {
			// Projected shadows have no pixel payload.
			for (int k = first; k < last; ++k, ++out)
				*out = blendRunaway565(0, *out, 80);
			continue;
		}
		if (mode == 5) {
			for (int k = first; k < last; ++k, ++out) {
				const byte *src = pixels + 4 * k;
				*out = blendRunaway565(surface.format.RGBToColor(src[2], src[1], src[0]), *out, src[3]);
			}
			continue;
		}
		if (!alpha) {
			if (room) {
				memcpy(out, room + first, (last - first) * sizeof(uint16));
				continue;
			}
#ifdef SCUMM_LITTLE_ENDIAN
			memcpy(out, pixels + first * 2, (last - first) * sizeof(uint16));
			continue;
#endif
		}
		for (int k = first; k < last; ++k, ++out) {
			// The background already includes the glass. Only tint pixels drawn over it.
			if (glass && *out == room[k])
				continue;
			const uint16 color = mask ? room[k] : READ_LE_UINT16(pixels + k * stride);
			*out = alpha ? blendRunaway565(color, *out, pixels[k * stride + stride - 1]) : color;
		}
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
