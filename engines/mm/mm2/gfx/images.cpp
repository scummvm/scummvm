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
 */

#include "common/array.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/memstream.h"
#include "common/textconsole.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/utils/lzw.h"

namespace MM {
namespace MM2 {
namespace Gfx {

namespace {

uint32 readUint32LE(const byte *src) {
	return READ_LE_UINT32(src);
}

uint16 readUint16LE(const byte *src) {
	return READ_LE_UINT16(src);
}

} // namespace

bool ImageResource::loadMonsterData(const byte *src, uint32 size, uint16 pictureIndex,
		Common::Array<byte> &decoded, uint16 &resolvedIndex) {
	decoded.clear();
	if (!src || size < 75 * 4 || pictureIndex >= 75)
		return false;
	uint16 index = pictureIndex;
	for (uint searched = 0; searched < 75; ++searched) {
		const uint32 offset = READ_LE_UINT32(src + index * 4);
		if (offset) {
			if (offset > size - 4)
				return false;
			const uint32 decodedSize = READ_LE_UINT32(src + offset);
			decoded = decompressLzw(src + offset + 4, size - offset - 4);
			if (decoded.size() != decodedSize) {
				decoded.clear();
				return false;
			}
			resolvedIndex = index;
			return true;
		}
		index = index == 74 ? 0 : index + 1;
	}
	return false;
}

static bool compositeMonsterFrame(const byte *src, uint32 size, uint16 frame, ImageFormat format,
		const byte *background, Common::Array<byte> &pixels) {
	static const byte egaColors[] = {0, 1, 2, 9, 6, 8, 10, 3, 4, 5, 7, 11, 12, 13, 14, 15};
	const uint table = 2 + uint(frame) * 2;
	if (table + 2 > size)
		return false;
	uint pos = READ_LE_UINT16(src + table);
	if (pos + 4 > size)
		return false;
	const uint x = format == kImageFormatCGA4 ? uint(src[pos]) + 3 : (uint(src[pos]) & ~1U) + 4 + (src[pos + 2] & 1);
	const uint y = uint(src[pos + 1]) + 7;
	const uint width = src[pos + 2], height = src[pos + 3];
	pos += 4;
	if (!width || !height || height > 128 || x + width > 96 || y + height > 96)
		return false;
	uint written = 0;
	const uint total = width * height;
	while (written < total) {
		if (pos >= size)
			return false;
		const byte run = src[pos++];
		const uint length = (run >> 4) + 1;
		const byte color = run & 15;
		for (uint i = 0; i < length && written < total; ++i, ++written) {
			const uint offset = (y + written / width) * 96 + x + written % width;
			if ((format == kImageFormatCGA4 && color >= 4) || (format == kImageFormatEGA16 && color == 5))
				pixels[offset] = background[offset];
			else
				pixels[offset] = format == kImageFormatCGA4 ? color : egaColors[color];
		}
	}
	return true;
}

bool ImageResource::decodeMonsterFrame(const byte *src, uint32 size, uint16 frame, ImageFormat format,
		const byte *background, uint backgroundSize, Common::Array<byte> &pixels) {
	pixels.clear();
	if (!src || size < 4 || !background || backgroundSize < 96 * 96 ||
			(format != kImageFormatCGA4 && format != kImageFormatEGA16))
		return false;
	const uint16 frameCount = READ_LE_UINT16(src);
	if (!frameCount || uint(frameCount) * 2 + 2 > size || frame >= frameCount)
		return false;
	pixels.resize(96 * 96);
	for (uint i = 0; i < pixels.size(); ++i)
		pixels[i] = background[i];
	if (!compositeMonsterFrame(src, size, 0, format, background, pixels) ||
			(frame && !compositeMonsterFrame(src, size, frame, format, background, pixels))) {
		pixels.clear();
		return false;
	}
	return true;
}

bool ImageResource::prepareMonsterMetadata(const byte *src, uint32 size, uint16 pictureId,
		ImageFormat format, byte *metadata, uint metadataSize, uint16 &frameCount, uint16 &metadataLength) {
	static const byte pictureTenOverride[] = {
		1, 1, 2, 1, 3, 1, 255, 1, 5, 2, 5, 1, 5, 0, 5, 255, 3, 5,
		4, 5, 5, 5, 0, 5, 5, 5, 0, 5, 255, 1, 5, 2, 5, 0, 5, 255
	};
	if (!src || size < 4 || !metadata || metadataSize < 300 ||
			(format != kImageFormatCGA4 && format != kImageFormatEGA16))
		return false;
	const uint16 count = READ_LE_UINT16(src);
	const uint tableEnd = (uint(count) + 1) * 2;
	const uint firstFrame = READ_LE_UINT16(src + 2);
	const uint adjustment = format == kImageFormatEGA16 ? 1 : 0;
	if (!count || tableEnd > size || firstFrame > size || firstFrame < tableEnd + adjustment)
		return false;
	const uint length = firstFrame - tableEnd - adjustment;
	if (length > 300)
		return false;
	for (uint i = 0; i < 300; ++i)
		metadata[i] = 0xff;
	for (uint i = 0; i < length; ++i)
		metadata[i] = src[tableEnd + i];
	if (pictureId == 10) {
		for (uint i = 0; i < sizeof(pictureTenOverride); ++i)
			metadata[i] = pictureTenOverride[i];
	}
	frameCount = count;
	metadataLength = length;
	return true;
}

bool MonsterAnimationResource::prepare(const byte *archive, uint32 archiveSize, uint16 pictureId,
		ImageFormat format, const byte *background, uint backgroundSize) {
	_frames.clear();
	_metadataLength = 0;
	_resolvedIndex = 0;
	_pictureId = 0;
	for (uint i = 0; i < sizeof(_metadata); ++i)
		_metadata[i] = 0xff;
	if (!pictureId)
		return false;
	Common::Array<byte> decoded;
	uint16 resolved, count, metadataLength;
	byte metadata[300];
	if (!ImageResource::loadMonsterData(archive, archiveSize, pictureId - 1, decoded, resolved) ||
			!ImageResource::prepareMonsterMetadata(decoded.data(), decoded.size(), pictureId, format,
				metadata, sizeof(metadata), count, metadataLength))
		return false;
	Common::Array<Common::Array<byte> > frames;
	for (uint16 i = 0; i < count; ++i) {
		Common::Array<byte> pixels;
		if (!ImageResource::decodeMonsterFrame(decoded.data(), decoded.size(), i, format,
				background, backgroundSize, pixels))
			return false;
		frames.push_back(pixels);
	}
	_frames = frames;
	for (uint i = 0; i < sizeof(_metadata); ++i)
		_metadata[i] = metadata[i];
	_metadataLength = metadataLength;
	_resolvedIndex = resolved;
	_pictureId = pictureId;
	_format = format;
	return true;
}

const Common::Array<byte> *MonsterAnimationResource::frame(uint16 index) const {
	return index < _frames.size() ? &_frames[index] : nullptr;
}

Common::Array<Common::Array<byte> > ImageResource::decompressChunks(const byte *src, uint32 size) {
	Common::Array<Common::Array<byte> > chunks;
	if (size < 4)
		return chunks;

	const uint32 first = readUint32LE(src);
	if (first >= 4 && first <= size && (first % 4) == 0) {
		const uint count = first / 4;
		bool hasOffsetTable = count > 0 && readUint32LE(src) == first;

		if (hasOffsetTable) {
			Common::Array<uint32> offsets;
			for (uint i = 0; i < count; ++i) {
				const uint32 off = readUint32LE(src + i * 4);
				offsets.push_back(off);
				if (off && off >= size)
					hasOffsetTable = false;
			}

			if (hasOffsetTable) {
				for (uint i = 0; i < offsets.size(); ++i) {
					const uint32 off = offsets[i];
					if (!off)
						continue;

					uint32 end = size;
					for (uint j = 0; j < offsets.size(); ++j) {
						const uint32 candidate = offsets[j];
						if (candidate > off && candidate < end)
							end = candidate;
					}

					if (end > off + 4)
						chunks.push_back(decompressLzw(src + off + 4, end - off - 4));
				}

				return chunks;
			}
		}
	}

	chunks.push_back(decompressLzw(src + 4, size - 4));
	return chunks;
}

bool ImageResource::loadFile(const Common::Path &filename) {
	Common::File f;
	if (!f.open(filename))
		return false;

	Common::Array<byte> data;
	data.resize(f.size());
	f.read(&data[0], data.size());

	ImageFormat format = kImageFormatEGA16;
	if (filename.toString().hasSuffixIgnoreCase(".4"))
		format = kImageFormatCGA4;

	return loadData(&data[0], data.size(), format);
}

bool ImageResource::loadData(const byte *src, uint32 size, ImageFormat format) {
	_frames.clear();
	_format = format;

	Common::Array<Common::Array<byte> > chunks = decompressChunks(src, size);
	for (uint i = 0; i < chunks.size(); ++i)
		decodeChunk(chunks[i], i);

	return !_frames.empty();
}

void ImageResource::decodeChunk(const Common::Array<byte> &decoded, uint chunkIndex) {
	if (decoded.size() < 2)
		return;

	const uint count = readUint16LE(&decoded[0]);
	for (uint i = 0; i < count; ++i) {
		const uint tableOffset = 2 + i * 4;
		if (tableOffset + 4 > decoded.size())
			break;

		const uint16 imageOffset = readUint16LE(&decoded[tableOffset]);
		const uint16 maskOffset = readUint16LE(&decoded[tableOffset + 2]);
		if (!imageOffset || (uint32)imageOffset + 4 > decoded.size())
			continue;

		const uint16 width = readUint16LE(&decoded[imageOffset]);
		const uint16 height = readUint16LE(&decoded[imageOffset + 2]);
		if (!width || !height)
			continue;

		uint stride = 0;
		if (_format == kImageFormatEGA16)
			stride = (((width + 1) / 2) + 3) & ~3;
		else
			stride = (width + 3) / 4;

		if ((uint32)imageOffset + 4 + stride * height > decoded.size())
			continue;

		ImageFrame frame;
		frame._index = i;
		frame._chunk = chunkIndex;
		frame._maskOffset = maskOffset;
		frame._surface.create(width, height, Graphics::PixelFormat::createFormatCLUT8());

		byte *dest = (byte *)frame._surface.getPixels();
		const byte *srcP = &decoded[imageOffset + 4];
		for (uint y = 0; y < height; ++y) {
			for (uint x = 0; x < width; ++x) {
				byte color;
				if (_format == kImageFormatEGA16) {
					const byte b = srcP[y * stride + (x >> 1)];
					color = (x & 1) ? (b & 0x0f) : (b >> 4);
				} else {
					const byte b = srcP[y * stride + (x >> 2)];
					color = (b >> (6 - ((x & 3) * 2))) & 3;
				}

				dest[y * frame._surface.pitch + x] = color;
			}
		}

		if (maskOffset) {
			const uint maskStride = (width + 7) / 8;
			if ((uint32)maskOffset + maskStride * height <= decoded.size()) {
				frame._mask.create(width, height, Graphics::PixelFormat::createFormatCLUT8());
				byte *maskDest = (byte *)frame._mask.getPixels();
				const byte *maskSrc = &decoded[maskOffset];

				for (uint y = 0; y < height; ++y) {
					for (uint x = 0; x < width; ++x) {
						const byte maskByte = maskSrc[y * maskStride + (x >> 3)];
						maskDest[y * frame._mask.pitch + x] = (maskByte & (0x80 >> (x & 7))) ? 1 : 0;
					}
				}
			}
		}

		_frames.push_back(Common::move(frame));
	}
}

const ImageFrame *ImageResource::find(uint index, uint chunk) const {
	for (uint i = 0; i < _frames.size(); ++i) {
		if (_frames[i]._index == index && _frames[i]._chunk == chunk)
			return &_frames[i];
	}

	return nullptr;
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
