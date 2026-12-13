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

#ifndef TWINE_RENDERER_RENDERER_OPENGL_SHADERS_H
#define TWINE_RENDERER_RENDERER_OPENGL_SHADERS_H

#include "graphics/opengl/system_headers.h"
#include "twine/renderer/renderer_indexed.h"

namespace OpenGL {
class Shader;
}

namespace TwinE {

class OpenGLShaderRenderer : public IndexedGLRenderer {
public:
	explicit OpenGLShaderRenderer(Graphics::ManagedSurface &target);
	~OpenGLShaderRenderer() override;

	static bool isAvailable();

private:
	bool beginDraw(const Common::Rect &clip) override;
	void drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) override;
	void drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) override;
	void drawSpherePrimitive(const DrawParams &params) override;
	void readback(const Common::Rect &bounds) override;
	void endDraw() override;
	void setHolomapTexture(const byte *rgba) override;
	void setBodyTextureData(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) override;

	bool ensureResources();
	void destroyResources();
	void saveState();
	void restoreState();
	void applyMaterial(const DrawParams &params);
	void uploadAndDraw(Primitive mode, const Vertex *vertices, int count);
	void uploadBackground(const Common::Rect &bounds);
	void applyScissor(const Common::Rect &rect) const;

	OpenGL::Shader *_shader = nullptr;
	GLuint _vbo = 0;
	GLuint _framebuffer = 0;
	GLuint _colorTexture = 0;
	GLuint _bgTexture = 0;
	GLuint _teleTexture = 0;
	GLuint _holomapTexture = 0;
	GLuint _bodyAtlasTexture = 0;
	GLuint _bodyClutTexture = 0;
	const byte *_pendingBodyAtlas = nullptr;
	uint32 _pendingBodyAtlasSize = 0;
	uint32 _pendingBodyAtlasGen = 0;
	const byte *_pendingBodyClut = nullptr;
	uint32 _pendingBodyClutSize = 0;
	uint32 _pendingBodyClutGen = 0;
	const byte *_uploadedBodyAtlas = nullptr;
	uint32 _uploadedBodyAtlasGen = 0;
	uint32 _uploadedBodyClutGen = 0;
	bool _hasBodyClut = false;
	bool _initialized = false;
	bool _initFailed = false;

	GLint _prevDrawFramebuffer = 0;
	GLint _prevReadFramebuffer = 0;
	GLint _prevViewport[4] = {0, 0, 0, 0};
	GLint _prevScissorBox[4] = {0, 0, 0, 0};
	GLboolean _prevScissorTest = GL_FALSE;
	GLboolean _prevBlend = GL_FALSE;
	GLboolean _prevDepthTest = GL_FALSE;
	GLboolean _prevStencilTest = GL_FALSE;
	GLboolean _prevCullFace = GL_FALSE;
	GLboolean _prevDither = GL_FALSE;
	GLboolean _prevColorMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
	GLfloat _prevClearColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	GLint _prevProgram = 0;
	GLint _prevActiveTexture = GL_TEXTURE0;
	GLint _prevTexture2D = 0;
	GLint _prevArrayBuffer = 0;
	GLint _prevPackAlignment = 4;
	GLint _prevUnpackAlignment = 4;
	GLint _prevPackRowLength = 0;
	GLint _prevUnpackRowLength = 0;
	GLint _prevPackBuffer = 0;
	GLint _prevUnpackBuffer = 0;

	Common::Rect _clip;
	Common::Array<byte> _pixels;
	Common::Array<byte> _bgPixels;
	Common::Array<Vertex> _scratchVerts;
};

} // namespace TwinE

#endif
