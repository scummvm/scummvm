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
#include "common/util.h"
#include "hollywood/runaway/graphics.h"

namespace Hollywood {

void createRunawayThumbnail(const Graphics::ManagedSurface &screen, Graphics::Surface &thumbnail) {
	thumbnail.create(160, 100, screen.format);
	for (int y = 0; y < thumbnail.h; ++y) {
		uint16 *out = (uint16 *)thumbnail.getBasePtr(0, y);
		for (int x = 0; x < thumbnail.w; ++x)
			out[x] = *(const uint16 *)screen.getBasePtr(x * screen.w / thumbnail.w, kRunawayViewportTop + y * 600 / thumbnail.h);
	}
}

bool decodeRunawaySurface(const Common::Array<byte> &pixels, int width, int height, Graphics::ManagedSurface &surface) {
	if (width <= 0 || height <= 0 || pixels.size() != (uint64)width * height * 2)
		return false;
	surface.create(width, height, kRunawayRGB565);
	for (int y = 0; y < height; ++y) {
		uint16 *out = (uint16 *)surface.getBasePtr(0, y);
		for (int x = 0; x < width; ++x)
			out[x] = READ_LE_UINT16(pixels.data() + (y * width + x) * 2);
	}
	return true;
}

bool readRunawayIndexedChunk(Common::SeekableReadStream &file, uint headerSize, uint count, uint chunk, Common::Array<byte> &data) {
	if (chunk >= count || !file.seek(headerSize + chunk * 4))
		return false;
	const uint32 offset = file.readUint32LE();
	if (!file.seek(headerSize + (count + chunk) * 4))
		return false;
	const uint32 size = file.readUint32LE();
	if (file.err() || !size || size > 16 * 1024 * 1024 || offset < headerSize + count * 8 ||
			offset > file.size() || size > file.size() - offset || !file.seek(offset))
		return false;
	data.resize(size);
	return file.read(data.data(), size) == size;
}

byte findRunawayLight(Common::Point position, int width, const Common::Array<byte> &mask, const Common::Array<byte> &maps) {
	if (width <= 0 || mask.size() % width || maps.size() != 1536) {
		return 0;
	}
	const int height = mask.size() / width;
	if (position.x < 0 || position.x >= width || position.y < 0 || position.y >= height) {
		return 0;
	}
	// Match the original fallback for gaps in the lighting map: search the
	// column down/up, then the top row right/left.
	for (int y = position.y; y < height; ++y) {
		const byte light = maps[768 + mask[y * width + position.x]];
		if (light) {
			return light;
		}
	}
	for (int y = position.y - 1; y >= 0; --y) {
		const byte light = maps[768 + mask[y * width + position.x]];
		if (light) {
			return light;
		}
	}
	for (int x = position.x + 1; x < width; ++x) {
		const byte light = maps[768 + mask[x]];
		if (light) {
			return light;
		}
	}
	for (int x = position.x - 1; x >= 0; --x) {
		const byte light = maps[768 + mask[x]];
		if (light) {
			return light;
		}
	}
	return 0;
}

void dimRunawayViewport(Graphics::ManagedSurface &screen, uint brightness, uint maximum) {
	Graphics::Surface viewport = screen.getSubArea(Common::Rect(0, kRunawayViewportTop, screen.w, kRunawayViewportTop + kRunawayViewportHeight));
	dimRunawaySurface(viewport, brightness, maximum);
}

void dimRunawaySurface(Graphics::Surface &surface, uint brightness, uint maximum) {
	if (brightness >= maximum)
		return;
	for (int y = 0; y < surface.h; ++y) {
		uint16 *pixels = (uint16 *)surface.getBasePtr(0, y);
		for (int x = 0; x < surface.w; ++x) {
			const uint16 p = pixels[x];
			pixels[x] = (((p >> 11) * brightness / maximum) << 11) |
				((((p >> 5) & 63) * brightness / maximum) << 5) | ((p & 31) * brightness / maximum);
		}
	}
}

void drawRunawayCreditsRoll(Graphics::ManagedSurface &screen, const Graphics::ManagedSurface &roll, uint first) {
	screen.copyRectToSurface(roll, 312, kRunawayViewportTop, Common::Rect(0, first, 400, first + 600));
	// Native 0x42c8d0 fades thirty rows at each end of the scrolling strip.
	for (uint y = 0; y < 600; ++y) {
		const uint level = MIN<uint>(30, MIN(y, 599 - y));
		if (level == 30)
			continue;
		uint16 *pixels = (uint16 *)screen.getBasePtr(312, kRunawayViewportTop + y);
		for (uint x = 0; x < 400; ++x) {
			const uint16 p = pixels[x];
			pixels[x] = (((p >> 11) * level / 30) << 11) |
				((((p >> 5) & 63) * level / 30) << 5) | ((p & 31) * level / 30);
		}
	}
}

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
		static const int sizes[] = {2, 3, 0, 0, 1, 4, 3, 4, 0};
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

void RoomGraphic::getCoverageMask(uint frame, Common::Array<byte> &mask, uint width, uint height) const {
	mask.resize(width * height);
	memset(mask.data(), 0, mask.size());
	if (_format != kAnimation || frame >= frameCount())
		return;
	uint at = _offsets[frame];
	for (uint i = 0; i < _runs[frame]; ++i) {
		const byte *span = &_data[at];
		const uint x = READ_LE_UINT16(span), y = READ_LE_UINT16(span + 2);
		if (x < width && y < height)
			memset(mask.data() + y * width + x, 1, MIN<uint>(span[5], width - x));
		at += 6 + span[5] * (2 + span[4]);
	}
}

static bool isShadow(byte mode) {
	return mode == 3 || mode == 4 || mode == 8;
}

// Player frames are composed before scaling. Keep the edges and the
// projected shadow translucent until the finished actor is drawn.
static void drawSpriteSpan(uint32 *dst, const Graphics::PixelFormat &format, const byte *src, uint count, byte mode, byte opacity) {
	for (uint i = 0; i < count; ++i, ++dst) {
		if (isShadow(mode)) {
			const byte shadow = mode == 3 ? 128 : mode == 4 ? *src++ : 255;
			if (!*dst) {
				*dst = format.ARGBToColor(shadow, 0, 0, 0);
			} else if (shadow) {
				// Shadow spans follow the body but show through its translucent edges.
				byte alpha, r, g, b;
				format.colorToARGB(*dst, alpha, r, g, b);
				if (alpha == 255)
					continue;
				// Keep straight alpha for the scaled blit. Only the body contributes color.
				const uint body = alpha * 255;
				const uint combined = body + (255 - alpha) * shadow;
				*dst = format.ARGBToColor((combined + 127) / 255,
					(r * body + combined / 2) / combined,
					(g * body + combined / 2) / combined,
					(b * body + combined / 2) / combined);
			}
		} else if (mode == 0 || mode == 1) {
			byte r, g, b;
			kRunawayRGB565.colorToRGB(READ_LE_UINT16(src), r, g, b);
			src += 2;
			const byte alpha = mode == 0 ? 255 : *src++;
			if (alpha)
				*dst = format.ARGBToColor(alpha, r, g, b);
		} else if (mode == 6 || mode == 7) {
			// 24-bit colors are stored as blue, green, red and an optional straight alpha.
			const byte alpha = (mode == 6 ? 255 : src[3]) * opacity / 255;
			if (alpha == 255) {
				*dst = format.ARGBToColor(alpha, src[2], src[1], src[0]);
			} else if (alpha) {
				byte under, r, g, b;
				format.colorToARGB(*dst, under, r, g, b);
				const uint top = alpha * 255, bottom = (255 - alpha) * under, total = top + bottom;
				*dst = format.ARGBToColor((total + 127) / 255, (src[2] * top + r * bottom) / total,
					(src[1] * top + g * bottom) / total, (src[0] * top + b * bottom) / total);
			}
			src += mode == 6 ? 3 : 4;
		}
	}
}

void RoomGraphic::draw(Graphics::ManagedSurface &surface, Common::Point origin, uint frame, const Graphics::ManagedSurface *background,
		Part part, byte opacity) const {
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
			if (part != kWhole && isShadow(mode) != (part == kShadow))
				continue;
			drawSpriteSpan((uint32 *)surface.getBasePtr(x + first, y), surface.format, pixels + first * stride, last - first, mode, opacity);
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

} // End of namespace Hollywood
