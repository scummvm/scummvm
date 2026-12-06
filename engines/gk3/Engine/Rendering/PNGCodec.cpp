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

#include "common/stream.h"
#include "graphics/pixelformat.h"
#include "graphics/surface.h"
#include "image/png.h"

#include "gk3/Engine/Rendering/PNGCodec.h"

#include "gk3/Engine/Util/Log.h"

namespace GK3 {

using namespace PNG;

CodecResult PNG::Encode(const ImageData &input, Common::WriteStream &writer) {
	if (input.pixelData == nullptr || input.width == 0 || input.height == 0) {
		return CodecResult::Error;
	}

	// Assuming either 24-bit RGB or 32-bit RGBA, with bytes in R, G, B, (A) order.
	Graphics::PixelFormat format = input.bytesPerPixel == 4 ? Graphics::PixelFormat::createFormatRGBA32() : Graphics::PixelFormat::createFormatRGB24();

	// The surface only views the caller's pixel data; we never free it.
	Graphics::Surface surface;
	surface.init(input.width, input.height, input.width * format.bytesPerPixel, input.pixelData, format);

	if (!Image::writePNG(writer, surface)) {
		Logf("PNG encode failed.");
		return CodecResult::Error;
	}
	return CodecResult::Success;
}

CodecResult PNG::Decode(Common::SeekableReadStream &stream, ImageData &result) {
	Image::PNGDecoder decoder;
	if (!decoder.loadStream(stream)) {
		Logf("PNG decode failed.");
		return CodecResult::Error;
	}

	// We want the decoded image data to always be RGBA.
	const Graphics::Surface *decoded = decoder.getSurface();
	Graphics::PixelFormat rgba = Graphics::PixelFormat::createFormatRGBA32();
	Graphics::Surface *converted = nullptr;
	if (decoded->format != rgba) {
		const Graphics::Palette &palette = decoder.getPalette();
		converted = decoded->convertTo(rgba, palette.data(), palette.size());
		decoded = converted;
	}

	result.width = decoded->w;
	result.height = decoded->h;
	result.bytesPerPixel = 4;

	// Copy row by row, since the decoded surface's pitch may differ from the tightly packed pixel data we return.
	size_t bytesPerRow = static_cast<size_t>(decoded->w) * 4;
	result.pixelData = new uint8_t[bytesPerRow * decoded->h];
	for (int y = 0; y < decoded->h; ++y) {
		memcpy(result.pixelData + y * bytesPerRow, decoded->getBasePtr(0, y), bytesPerRow);
	}

	if (converted != nullptr) {
		converted->free();
		delete converted;
	}
	return CodecResult::Success;
}

} // namespace GK3
