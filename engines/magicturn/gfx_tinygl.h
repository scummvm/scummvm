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

#ifndef MAGICTURN_GFX_TINYGL_H
#define MAGICTURN_GFX_TINYGL_H

#include "graphics/tinygl/tinygl.h"

#include "magicturn/gfx.h"

namespace MagicTurn {

class TinyGLRenderer : public Renderer {
public:
	explicit TinyGLRenderer(OSystem *system);
	~TinyGLRenderer() override;

	void init() override;
	void clear() override;
	void clearDepthBuffer() override;
	void flipBuffer() override;
	Graphics::Surface *getScreenshot() override;

	Texture *createTexture(const Graphics::ManagedSurface *mipmaps, uint levelCount, bool filtered) override;

	void setupCameraPerspective(const Math::Matrix4 &cameraMatrix, float fov, float nearClipPlane, float farClipPlane) override;
	void setupCameraOrtho() override;
	void setModelMatrix(const Math::Matrix4 &modelMatrix) override;
	void drawTriangles(const RenderState &state, const VertexArrays &vertices, const uint16 *indices, uint indexCount) override;

private:
	void drawSpecularColors(const RenderState &state, const VertexArrays &vertices, const uint16 *indices, uint indexCount);

	TinyGL::ContextHandle *_context;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_GFX_TINYGL_H
