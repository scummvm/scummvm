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

#ifndef MAGICTURN_GFX_OPENGL_TEXTURE_H
#define MAGICTURN_GFX_OPENGL_TEXTURE_H

#include "graphics/opengl/system_headers.h"

#include "magicturn/gfx.h"

namespace MagicTurn {

class OpenGLTexture : public Texture {
public:
	OpenGLTexture(const Graphics::ManagedSurface *mipmaps, uint levelCount, bool filtered);
	~OpenGLTexture() override;

	/** @param scaled	the viewport does not have the original size, so all the textures need filtering */
	void bind(bool scaled) const;

private:
	GLuint _id;
	bool _filtered;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_GFX_OPENGL_TEXTURE_H
