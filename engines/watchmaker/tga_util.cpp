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

#include "watchmaker/tga_util.h"
#include "common/memstream.h"
#include "image/tga.h"
#include "watchmaker/types.h"
#include "watchmaker/render.h"
#include "watchmaker/utils.h"

namespace Watchmaker {

Graphics::Surface *ReadTgaImage(const char *Name, Common::SeekableReadStream &stream, Graphics::PixelFormat format, unsigned int flag) {
	const uint32 kDescriptorOffset = 17;
	uint32 size = stream.size() - stream.pos();
	if (size <= kDescriptorOffset) {
		error("TGA too small: %s", Name);
	}
	Common::Array<byte> data(size);
	stream.read(data.data(), size);
	// The original ignores the origin bits and keeps the rows in file order,
	// so mark the image as top-left origin to make the decoder do the same.
	data[kDescriptorOffset] = (data[kDescriptorOffset] | 0x20) & ~0x10;
	Common::MemoryReadStream patchedStream(data.data(), size);

	Image::TGADecoder tgaDecoder;
	if (!tgaDecoder.loadStream(patchedStream)) {
		error("Failed to load TGA: %s", Name);
	}
	Graphics::Surface *surface = tgaDecoder.getSurface()->convertTo(format);
	if (flag & rSURFACEFLIP) {
		surface->flipVertical(Common::Rect(surface->w, surface->h));
	}
	return surface;
}

} // End of namespace Watchmaker
