/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// A codec for encoding to PNG or decoding from PNG.
//
#ifndef GK3_ENGINE_RENDERING_PNGCODEC_H
#define GK3_ENGINE_RENDERING_PNGCODEC_H

#include "common/stream.h"

namespace GK3 {

namespace PNG {
enum class CodecResult {
	Success,
	Error
};

// When encoding, provides the input image data to the encoder.
// When decoding, provides the decoded image data.
struct ImageData {
	// Width and height of the image.
	uint32_t width = 0;
	uint32_t height = 0;

	// The number of bytes per pixel in the pixel data.
	// Common/expected values here could be 3 for RGB or 4 for RGBA.
	int bytesPerPixel = 0;

	// Uncompressed RGBA pixel data.
	// On encode, this data is encoded to PNG. On decode, the decoded data is returned here.
	// The caller always owns this data and is responsible for it.
	uint8_t *pixelData = nullptr;
};

// Encodes to the given stream.
CodecResult Encode(const ImageData &input, Common::WriteStream &writer);

// Decodes from the given stream's current position.
CodecResult Decode(Common::SeekableReadStream &reader, ImageData &result);
} // namespace PNG

} // namespace GK3

#endif
