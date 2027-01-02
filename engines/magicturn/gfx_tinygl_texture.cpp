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

#include "graphics/managed_surface.h"

#include "magicturn/gfx_tinygl_texture.h"

namespace MagicTurn {

TinyGLTexture::TinyGLTexture(const Graphics::ManagedSurface &surface, bool filtered) {
	const TGLint filter = filtered ? TGL_LINEAR : TGL_NEAREST;
	tglGenTextures(1, &_id);
	tglBindTexture(TGL_TEXTURE_2D, _id);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MIN_FILTER, filter);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MAG_FILTER, filter);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, surface.w, surface.h, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, surface.getPixels());
}

TinyGLTexture::~TinyGLTexture() {
	tglDeleteTextures(1, &_id);
}

void TinyGLTexture::bind() const {
	tglBindTexture(TGL_TEXTURE_2D, _id);
}

} // End of namespace MagicTurn
