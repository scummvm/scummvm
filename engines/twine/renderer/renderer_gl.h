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

#ifndef TWINE_RENDERER_RENDERER_GL_H
#define TWINE_RENDERER_RENDERER_GL_H

#include "common/hashmap.h"
#include "graphics/opengl/system_headers.h"
#include "twine/renderer/renderer_gl_scene.h"

namespace OpenGL {
class Shader;
}

namespace TwinE {

class OpenGLRenderer : public GLSceneRenderer {
public:
	explicit OpenGLRenderer(Graphics::ManagedSurface &target);
	~OpenGLRenderer() override;

	static bool isAvailable();
	bool init(const byte *palette = nullptr);

private:
	void uploadSurface(GLuint texture, const Graphics::ManagedSurface &surface) override;
	void drawTexture(GLuint texture, const Vertex *vertices, int count, bool masked) override;
	void syncBuffers(bool workOnly) override;
	bool presentScene() override;
	bool beginDraw(const Common::Rect &clip) override;
	void drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) override;
	void drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) override;
	void drawSpherePrimitive(const DrawParams &params) override;
	void readback(const Common::Rect &bounds) override;
	void endDraw() override;
	void setHolomapTexture(const byte *rgba) override;
	void setBodyTextureData(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) override;

	void createEffectTextures();
	void clearBodyTileCache();
	GLuint getBodyTileTexture(uint16 texOffset, uint16 repMask, uint8 lightRow);
	void applyClipScissor(const Common::Rect &rect) const;
	void bindFramebuffer();
	void restoreFramebuffer() const;

#ifdef USE_OPENGL_SHADERS
	bool initPaletteShader(const byte *palette);
	void bindBackground(const Common::Rect &area);
	void drawTranslucent(GLuint texture, const Vertex *vertices, const Common::Rect &area, const byte *table, uint32 generation) override;
	OpenGL::Shader *_paletteShader = nullptr;
	const byte *_palette = nullptr;
	GLuint _paletteTexture = 0;
	GLuint _backgroundTexture = 0;
#endif
	bool _useExtFramebuffer = false;
	GLuint _framebuffer = 0;
	GLuint _holomapTexture = 0;
	GLuint _teleTexture = 0;
	GLuint _copperTexture = 0;
	GLuint _bayerTexture = 0;
	byte _trameMaskEven[128]{};
	byte _trameMaskOdd[128]{};
	GLint _prevDrawFramebuffer = 0;
	GLint _prevReadFramebuffer = 0;

	Common::Rect _clip;
	Common::Array<byte> _pixels;
	Common::Array<Vertex> _scratchVerts;
	const byte *_bodyAtlas = nullptr;
	uint32 _bodyAtlasGen = 0;
	const byte *_bodyClut = nullptr;
	uint32 _bodyClutGen = 0;
	Common::HashMap<uint64, GLuint> _bodyTileCache;
};

} // namespace TwinE

#endif
