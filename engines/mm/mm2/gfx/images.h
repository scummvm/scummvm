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

#ifndef MM_MM2_GFX_IMAGES_H
#define MM_MM2_GFX_IMAGES_H

#include "common/array.h"
#include "common/scummsys.h"
#include "graphics/managed_surface.h"

namespace MM {
namespace MM2 {
namespace Gfx {

enum ImageFormat {
	kImageFormatCGA4 = 2,
	kImageFormatEGA16 = 4
};

struct ImageFrame {
	uint _index = 0;
	uint _chunk = 0;
	uint16 _maskOffset = 0;
	Graphics::ManagedSurface _surface;
	Graphics::ManagedSurface _mask;
};

class ImageResource {
public:
	void clear() { _frames.clear(); }

	static bool decodeMonsterFrame(const byte *src, uint32 size, uint16 frame, ImageFormat format,
			const byte *background, uint backgroundSize, Common::Array<byte> &pixels);

	bool loadData(const byte *src, uint32 size, ImageFormat format);

	static bool loadMonsterData(const byte *src, uint32 size, uint16 pictureIndex,
			Common::Array<byte> &decoded, uint16 &resolvedIndex);

	static bool prepareMonsterMetadata(const byte *src, uint32 size, uint16 pictureId,
			ImageFormat format, byte *metadata, uint metadataSize, uint16 &frameCount, uint16 &metadataLength);

	bool empty() const { return _frames.empty(); }

	const ImageFrame *find(uint index, uint chunk = 0) const;

	ImageFormat format() const { return _format; }

	const Common::Array<ImageFrame> &frames() const { return _frames; }

	uint size() const { return _frames.size(); }

private:
	Common::Array<ImageFrame> _frames;
	ImageFormat _format = kImageFormatEGA16;

	void decodeChunk(const Common::Array<byte> &decoded, uint chunkIndex);

	static Common::Array<Common::Array<byte> > decompressChunks(const byte *src, uint32 size);
};

class MonsterAnimationResource {
public:
	ImageFormat format() const { return _format; }

	const Common::Array<byte> *frame(uint16 index) const;

	uint16 frameCount() const { return _frames.size(); }

	const byte *metadata() const { return _metadata; }

	uint16 metadataLength() const { return _metadataLength; }

	uint16 pictureId() const { return _pictureId; }

	bool prepare(const byte *archive, uint32 archiveSize, uint16 pictureId, ImageFormat format,
			const byte *background, uint backgroundSize);

	uint16 resolvedIndex() const { return _resolvedIndex; }

private:
	Common::Array<Common::Array<byte> > _frames;
	byte _metadata[300] = {};
	uint16 _metadataLength = 0;
	uint16 _resolvedIndex = 0;
	uint16 _pictureId = 0;
	ImageFormat _format = kImageFormatEGA16;
};

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
