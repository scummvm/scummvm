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

#include <cstdint>

namespace GK3 {

class BinaryReader;
class BinaryWriter;

namespace PNG
{
    enum class CodecResult
    {
        Success,
        Error
    };

    // When encoding, provides the input image data to the encoder.
    // When decoding, provides the decoded image data.
    struct ImageData
    {
        // Width and height of the image.
        uint32_t width = 0;
        uint32_t height = 0;

        // The number of bytes per pixel in the pixel data.
        // Common/expected values here could be 3 for RGB or 4 for RGBA.
        int bytesPerPixel = 0;

        // Uncompressed RGBA pixel data.
        // On encode, this data is encoded to PNG. On decode, the decoded data is returned here.
        // The caller always owns this data and is responsible for it.
        uint8_t* pixelData = nullptr;
    };

    // Encode to file, byte array, or binary writer.
    CodecResult Encode(const ImageData& input, const char* filePath);
    CodecResult Encode(const ImageData& input, uint8_t* pngData, uint32_t pngDataBufferSize, uint32_t& outPngDataLength);
    CodecResult Encode(const ImageData& input, BinaryWriter& writer);

    // Decode from file, byte array, or binary reader.
    CodecResult Decode(const char* filePath, ImageData& result);
    CodecResult Decode(uint8_t* pngData, uint32_t pngDataLength, ImageData& result);
    CodecResult Decode(BinaryReader& reader, ImageData& result);
}

} // namespace GK3

#endif
