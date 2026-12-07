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

#include "twine/renderer/renderer_tinygl.h"
#include "graphics/managed_surface.h"

namespace TwinE {

TinyGLRenderer::TinyGLRenderer(Graphics::ManagedSurface &target) : IndexedGLRenderer(target) {
	_context = TinyGL::createContext(target.w, target.h, Graphics::PixelFormat::createFormatRGBA32(), kHolomapTextureSize, false, false);
	TinyGL::getSurfaceRef(_canvas);

	tglViewport(0, 0, target.w, target.h);
	tglMatrixMode(TGL_PROJECTION);
	tglLoadIdentity();
	tglOrthof(0, target.w, target.h, 0, -1, 1);
	tglMatrixMode(TGL_MODELVIEW);
	tglLoadIdentity();
	// Primitives arrive in TwinE's painter order, including software materials.
	tglDisable(TGL_DEPTH_TEST);
	tglDepthMask(TGL_FALSE);
	tglEnable(TGL_SCISSOR_TEST);
}

TinyGLRenderer::~TinyGLRenderer() {
	if (_holomapTexture) {
		TinyGL::setContext(_context);
		tglDeleteTextures(1, &_holomapTexture);
	}
	TinyGL::destroyContext(_context);
}

bool TinyGLRenderer::beginDraw(const Common::Rect &clip) {
	TinyGL::setContext(_context);
	tglScissor(clip.left, _canvas.h - clip.bottom, clip.width(), clip.height());
	return true;
}

void TinyGLRenderer::drawVertices(Primitive mode, const Vertex *vertices, int count) {
	static const TGLenum modes[] = {TGL_LINES, TGL_POINTS, TGL_TRIANGLE_FAN, TGL_TRIANGLES};
	tglBegin(modes[mode]);
	for (int i = 0; i < count; ++i) {
		const Vertex &vertex = vertices[i];
		tglColor3f(vertex.index, 0, 0);
		tglTexCoord2f(vertex.u, vertex.v);
		tglVertex2f(vertex.x, vertex.y);
	}
	tglEnd();
}

void TinyGLRenderer::readback(const Common::Rect &bounds) {
	TinyGL::presentBuffer();
	for (int y = bounds.top; y < bounds.bottom; ++y) {
		byte *src = (byte *)_canvas.getBasePtr(bounds.left, y);
		copyIndexedRow(src, bounds.left, y, bounds.width());
		memset(src, 0, bounds.width() * 4);
	}
}

void TinyGLRenderer::endDraw() {
	tglDisable(TGL_TEXTURE_2D);
}

void TinyGLRenderer::setHolomapTexture(const byte *rgba) {
	if (!_holomapTexture) {
		tglGenTextures(1, &_holomapTexture);
	}
	tglBindTexture(TGL_TEXTURE_2D, _holomapTexture);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MIN_FILTER, TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MAG_FILTER, TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_S, TGL_CLAMP_TO_EDGE);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_T, TGL_CLAMP_TO_EDGE);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_REPLACE);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, kHolomapTextureSize, kHolomapTextureSize, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, rgba);
	tglEnable(TGL_TEXTURE_2D);
}

} // namespace TwinE
