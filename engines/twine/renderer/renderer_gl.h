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

#include "graphics/opengl/system_headers.h"
#include "twine/renderer/renderer_indexed.h"

namespace TwinE {

class OpenGLRenderer : public IndexedGLRenderer {
public:
	explicit OpenGLRenderer(Graphics::ManagedSurface &target);

	static bool isAvailable();

private:
	bool beginDraw(const Common::Rect &clip) override;
	void drawVertices(Primitive mode, const Vertex *vertices, int count) override;
	void readback(const Common::Rect &bounds) override;
	void endDraw() override;
	void setHolomapTexture(const byte *rgba) override;

	bool createFramebuffer();
	void restoreState();
	void applyScissor(const Common::Rect &rect) const;

	GLuint _framebuffer = 0;
	GLuint _colorTexture = 0;
	GLuint _holomapTexture = 0;
	GLint _drawFramebuffer = 0;
	GLint _readFramebuffer = 0;
	GLint _program = 0;
	Common::Rect _clip;
	Common::Array<byte> _pixels;
};

} // namespace TwinE

#endif
