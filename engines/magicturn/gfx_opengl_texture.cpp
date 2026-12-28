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
#include "graphics/opengl/context.h"

#include "magicturn/gfx_opengl_texture.h"

namespace MagicTurn {

OpenGLTexture::OpenGLTexture(const Graphics::ManagedSurface *mipmaps, uint levelCount, bool filtered) : _filtered(filtered) {
	glGenTextures(1, &_id);
	glBindTexture(GL_TEXTURE_2D, _id);
	for (uint level = 0; level < levelCount; level++) {
		const Graphics::ManagedSurface &surface = mipmaps[level];
		glTexImage2D(GL_TEXTURE_2D, level, GL_RGBA, surface.w, surface.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, surface.getPixels());
	}

	GLint filter = filtered ? GL_LINEAR : GL_NEAREST;
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
#ifdef GL_TEXTURE_MAX_LEVEL
	// The mipmaps do not go down to a single pixel, so the maximum level has to be specified
	if (levelCount > 1 && OpenGLContext.textureMaxLevelSupported) {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, levelCount - 1);
		filter = GL_LINEAR_MIPMAP_LINEAR;
	}
#endif
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
}

OpenGLTexture::~OpenGLTexture() {
	glDeleteTextures(1, &_id);
}

void OpenGLTexture::bind(bool scaled) const {
	glBindTexture(GL_TEXTURE_2D, _id);
	if (!_filtered)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, scaled ? GL_LINEAR : GL_NEAREST);
}

} // End of namespace MagicTurn
