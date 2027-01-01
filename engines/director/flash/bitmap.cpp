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
#include "common/memstream.h"
#include "common/ptr.h"

#include "graphics/surface.h"
#include "image/jpeg.h"

#include "director/flash/raster.h"

namespace Director {

namespace Flash {

static void unpack(const byte *data, uint32 size, Common::Array<byte> &result) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::wrapCompressedReadStream(new Common::MemoryReadStream(data, size), DisposeAfterUse::YES, result.size()));
	if (!stream || stream->read(result.data(), result.size()) != result.size())
		warning("Bitmap: The data ends too early");
}

// The tables can be in a tag of their own. Both parts are complete files, their ends and starts in the middle are left out
bool Bitmap::readJPEG(const Common::Array<byte> &tables, const byte *data, uint32 size) {
	Common::Array<byte> file(tables);
	const uint tableSize = tables.size();
	file.resize(tableSize + size);
	if (size)
		memcpy(file.data() + tableSize, data, size);

	uint length = 0;
	for (uint i = 0; i < file.size(); i++) {
		if (i + 3 < file.size() && file[i] == 0xff && file[i + 1] == 0xd9 && file[i + 2] == 0xff && file[i + 3] == 0xd8)
			i += 3;
		else
			file[length++] = file[i];
	}

	Common::MemoryReadStream stream(file.data(), length);
	Image::JPEGDecoder decoder;
	if (!decoder.loadStream(stream) || !decoder.getSurface())
		return false;

	const Graphics::Surface &surface = *decoder.getSurface();
	width = surface.w;
	height = surface.h;
	pixels.resize(width * height);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			byte r, g, b;
			surface.format.colorToRGB(surface.getPixel(x, y), r, g, b);
			pixels[y * width + x] = 0xff000000 | r << 16 | g << 8 | b;
		}
	}

	return true;
}

// The original does not multiply the colors, they are only not larger than alpha
bool Bitmap::readAlpha(const byte *data, uint32 size) {
	if (pixels.empty())
		return false;

	Common::Array<byte> values(pixels.size());
	unpack(data, size, values);
	hasAlpha = true;
	for (uint i = 0; i < pixels.size(); i++) {
		const uint32 alpha = values[i], color = pixels[i];
		pixels[i] = alpha << 24 | MIN(color >> 16 & 0xff, alpha) << 16 | MIN(color >> 8 & 0xff, alpha) << 8 | MIN(color & 0xff, alpha);
	}

	return true;
}

bool Bitmap::readLossless(Common::SWFReader &reader, uint32 size, bool hasAlphaChannel) {
	enum { kIndexed = 3, kHighColor = 4, kTrueColor = 5 };
	const uint32 end = reader.pos() + size;
	const byte format = reader.readByte();
	width = reader.readUint16LE();
	height = reader.readUint16LE();
	hasAlpha = hasAlphaChannel;
	if (format < kIndexed || format > kTrueColor || width * height > 1 << 26)
		return false;

	const uint colorSize = format == kIndexed ? (hasAlpha ? 4 : 3) : 0, colors = colorSize ? reader.readByte() + 1 : 0;
	const uint rowSize = format == kIndexed ? (width + 3) & ~3 : format == kHighColor ? (width * 2 + 3) & ~3 : width * 4;

	Common::Array<byte> packed(end > reader.pos() ? end - reader.pos() : 0), data(colors * colorSize + rowSize * height);
	for (byte &value : packed)
		value = reader.readByte();
	unpack(packed.data(), packed.size(), data);
	pixels.resize(width * height);

	for (int y = 0; y < height; y++) {
		const byte *source = data.data() + colors * colorSize + y * rowSize;
		for (int x = 0; x < width; x++) {
			uint32 color = 0xff000000;
			if (format == kIndexed) {
				if (source[x] < colors) {
					const byte *entry = &data[source[x] * colorSize];
					color = (hasAlpha ? entry[3] : 255) << 24 | entry[0] << 16 | entry[1] << 8 | entry[2];
				}
			} else if (format == kHighColor) {
				const uint value = source[x * 2] << 8 | source[x * 2 + 1];
				for (int i = 0; i < 3; i++) {
					uint part = value >> (i * 5) & 0x1f;
					if ((part & 0xf) == 12)		// Two mistakes in the table of the original
						part--;
					color |= (part ? part << 3 | 7 : 0) << (i * 8);
				}
			} else {
				const byte *entry = source + x * 4;
				color = (hasAlpha ? entry[0] : 255) << 24 | entry[1] << 16 | entry[2] << 8 | entry[3];
			}

			pixels[y * width + x] = color;
		}
	}

	return true;
}

// Clipped ones go on with the color of their edge, others are repeated
static int limitIndex(int index, int count, bool isClipped) {
	if (isClipped)
		return CLIP(index, 0, count - 1);
	index %= count;
	return index < 0 ? index + count : index;
}

uint32 Bitmap::getPixel(int x, int y, bool isClipped) const {
	return pixels[limitIndex(y, height, isClipped) * width + limitIndex(x, width, isClipped)];
}

// Mixes four pixels. Their parts are multiples of 1/8, of which the largest one gets what is left by rounding
uint32 Bitmap::getSmoothPixel(const Common::Point32 &place, bool isClipped) const {
	const int x = place.x >> 16, y = place.y >> 16, partX = place.x >> 13 & 7, partY = place.y >> 13 & 7;
	int parts[4] = { (8 - partX) * (8 - partY), partX * (8 - partY), (8 - partX) * partY, partX * partY };
	int largest = 0, sum = 0;
	for (int i = 0; i < 4; i++) {
		parts[i] = (parts[i] + 4) / 8;
		sum += parts[i];
		if (parts[i] > parts[largest])
			largest = i;
	}

	parts[largest] += 8 - sum;

	uint32 low = 0, high = 0;
	for (int i = 0; i < 4; i++) {
		if (!parts[i])
			continue;

		const uint32 color = getPixel(x + (i & 1), y + (i >> 1), isClipped);
		low += (color & 0xff00ff) * parts[i];
		high += (color >> 8 & 0xff00ff) * parts[i];
	}

	return (low >> 3 & 0xff00ff) | (high << 5 & 0xff00ff00);
}

} // End of namespace Flash

} // End of namespace Director
