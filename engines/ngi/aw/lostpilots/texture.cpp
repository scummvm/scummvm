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

#include "common/file.h"
#include "common/path.h"

#include "graphics/managed_surface.h"
#include "image/tga.h"

#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// The textures of the D3D pictures are TGA files in the .nl packs (D3DXCreateTextureFromFile);
// the pixels are 0xAARRGGBB, the format of the decoded pictures of the engine
Graphics::ManagedSurface *loadTga(Common::SeekableReadStream &stream) {
	Image::TGADecoder decoder;

	if (!decoder.loadStream(stream)) {
		warning("Lostpilots::loadTga: not a TGA file");
		return nullptr;
	}

	const Graphics::PixelFormat format(4, 8, 8, 8, 8, 16, 8, 0, 24);
	const Graphics::Surface *source = decoder.getSurface();
	Graphics::Surface *converted = source->convertTo(format, decoder.hasPalette() ? decoder.getPalette().data() : nullptr,
			decoder.hasPalette() ? decoder.getPalette().size() : 0);
	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface();

	surface->create(converted->w, converted->h, format);

	for (int y = 0; y < converted->h; y++)
		memcpy(surface->getBasePtr(0, y), converted->getBasePtr(0, y), 4 * converted->w);

	converted->free();
	delete converted;

	return surface;
}

Graphics::ManagedSurface *loadTga(const Common::Path &name) {
	Common::SeekableReadStream *stream = nullptr;

	if (g_ngi->_currArchive)
		stream = g_ngi->_currArchive->createReadStreamForMember(name);

	if (!stream)
		stream = SearchMan.createReadStreamForMember(name);

	if (!stream) {
		warning("Lostpilots::loadTga: cannot find %s", name.toString().c_str());
		return nullptr;
	}

	Graphics::ManagedSurface *surface = loadTga(*stream);

	delete stream;

	return surface;
}

} // End of namespace Lostpilots

} // End of namespace NGI
