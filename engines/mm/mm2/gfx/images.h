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

/**
 * Pixel encoding of a game image before conversion to the display surface.
 */
enum ImageFormat {
	kImageFormatCGA4 = 2, ///< Four-color CGA image data.
	kImageFormatEGA16 = 4 ///< Sixteen-color EGA image data.
};

/**
 * One decoded frame owned by the image resource and looked up by index and chunk.
 */
struct ImageFrame {
	uint _index = 0;                   ///< Image index in the resource.
	uint _chunk = 0;                   ///< Source chunk within the image data.
	uint16 _maskOffset = 0;            ///< Offset recorded for the frame mask.
	Graphics::ManagedSurface _surface; ///< Decoded picture pixels.
	Graphics::ManagedSurface _mask;    ///< Mask used when compositing the picture.
};

/**
 * Owns decoded frames and masks for one image resource.
 */
class ImageResource {
public:
	/**
	 * Discard all decoded frames and masks without changing the selected image format.
	 */
	void clear() { _frames.clear(); }

	/**
	 * Composite frame zero and the requested overlay onto a 96 by 96 background. Clear the output
	 * on invalid frame data.
	 */
	static bool decodeMonsterFrame(const byte *src, uint32 size, uint16 frame, ImageFormat format,
			const byte *background, uint backgroundSize, Common::Array<byte> &pixels);

	/**
	 * Replace the resource with frames decoded from the supplied image bytes. Return true if at
	 * least one frame was recovered.
	 */
	bool loadData(const byte *src, uint32 size, ImageFormat format);

	/**
	 * Unpack a zero-based monster picture. Skip empty table entries cyclically and report the
	 * actual index used. Reject a mismatched decoded size.
	 */
	static bool loadMonsterData(const byte *src, uint32 size, uint16 pictureIndex,
			Common::Array<byte> &decoded, uint16 &resolvedIndex);

	/**
	 * Extract the frame count and sequence bytes into a buffer of at least 300 bytes, applying the
	 * picture 10 override. Reject malformed offsets or oversized metadata.
	 */
	static bool prepareMonsterMetadata(const byte *src, uint32 size, uint16 pictureId,
			ImageFormat format, byte *metadata, uint metadataSize, uint16 &frameCount, uint16 &metadataLength);

	/**
	 * Return whether the resource contains no decoded frames.
	 */
	bool empty() const { return _frames.empty(); }

	/**
	 * Find a frame by its index within a chunk, or return null if the pair is absent.
	 */
	const ImageFrame *find(uint index, uint chunk = 0) const;

	/**
	 * Return the source encoding used for the last image load.
	 */
	ImageFormat format() const { return _format; }

	/**
	 * Borrow all decoded frames in chunk traversal order.
	 */
	const Common::Array<ImageFrame> &frames() const { return _frames; }

	/**
	 * Count decoded frames across all chunks.
	 */
	uint size() const { return _frames.size(); }

private:
	Common::Array<ImageFrame> _frames;       ///< Decoded images and masks owned by this resource.
	ImageFormat _format = kImageFormatEGA16; ///< Graphics encoding of the source images.

	/**
	 * Append decodable images and their optional masks from one unpacked chunk, retaining its
	 * index for lookup.
	 */
	void decodeChunk(const Common::Array<byte> &decoded, uint chunkIndex);

	/**
	 * Unpack nonempty chunks using the offset table, falling back to one length-prefixed LZW
	 * stream when no valid table is present.
	 */
	static Common::Array<Common::Array<byte> > decompressChunks(const byte *src, uint32 size);
};

/**
 * Holds monster frames composited on the scene background and their playback sequence.
 */
class MonsterAnimationResource {
public:
	/**
	 * Return the source format of the prepared animation.
	 */
	ImageFormat format() const { return _format; }

	/**
	 * Borrow the composited pixels of a zero-based frame or return null for an invalid index.
	 */
	const Common::Array<byte> *frame(uint16 index) const;

	/**
	 * Count the frames available for playback after preparation.
	 */
	uint16 frameCount() const { return _frames.size(); }

	/**
	 * Borrow the fixed sequence buffer, padded with 0xff beyond the copied data.
	 */
	const byte *metadata() const { return _metadata; }

	/**
	 * Return the length of the sequence data derived from the frame table, in bytes.
	 */
	uint16 metadataLength() const { return _metadataLength; }

	/**
	 * Return the requested one-based picture ID, or zero when no animation is prepared.
	 */
	uint16 pictureId() const { return _pictureId; }

	/**
	 * Replace the animation with all frames composited on the supplied background. Leave the frame
	 * list empty if any stage fails.
	 */
	bool prepare(const byte *archive, uint32 archiveSize, uint16 pictureId, ImageFormat format,
			const byte *background, uint backgroundSize);

	/**
	 * Return the zero-based archive entry actually used, which may differ from the requested
	 * picture when entries are empty.
	 */
	uint16 resolvedIndex() const { return _resolvedIndex; }

private:
	Common::Array<Common::Array<byte> > _frames; ///< Indexed pixels for each 96 by 96 frame.
	byte _metadata[300] = {};                    ///< Animation instructions associated with the selected picture.
	uint16 _metadataLength = 0;                  ///< Number of valid bytes in the instruction buffer.
	uint16 _resolvedIndex = 0;                   ///< Archive index after resolving the requested picture.
	uint16 _pictureId = 0;                       ///< Picture requested by the encounter.
	ImageFormat _format = kImageFormatEGA16;     ///< Graphics encoding used to interpret the frames.
};

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
