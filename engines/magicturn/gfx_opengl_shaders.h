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

#ifndef MAGICTURN_GFX_OPENGL_SHADERS_H
#define MAGICTURN_GFX_OPENGL_SHADERS_H

#include "common/array.h"
#include "common/ptr.h"

#include "graphics/opengl/shader.h"

#include "magicturn/gfx.h"
#include "magicturn/gfx_opengl_texture.h"

namespace MagicTurn {

class ShaderRenderer : public Renderer {
public:
	explicit ShaderRenderer(OSystem *system);
	~ShaderRenderer() override;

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
	struct Vertex {
		Math::Vector3d position;
		Math::Vector2d texCoord;
		Color color;
		Color specularColor;
	};

	void setViewProjectionMatrix(const Math::Matrix4 &matrix);
	void flushBatch();

	Common::ScopedPtr<OpenGL::Shader> _triangleShader;
	GLuint _vertexBuffer;
	Common::ScopedPtr<OpenGLTexture> _whiteTexture;
	Math::Matrix4 _modelMatrix;
	bool _depthTest;

	// Consecutive triangles with the same state are drawn together
	RenderState _batchState;
	Common::Array<Vertex> _batch;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_GFX_OPENGL_SHADERS_H
