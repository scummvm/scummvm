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

#include "twine/renderer/renderer_gl.h"
#include "graphics/opengl/context.h"

namespace TwinE {

OpenGLRenderer::OpenGLRenderer(Graphics::ManagedSurface &target) : IndexedGLRenderer(target) {}

bool OpenGLRenderer::isAvailable() {
	if (OpenGLContext.type != OpenGL::kContextGL || !OpenGLContext.isGLVersionOrHigher(2, 1) ||
		!OpenGLContext.framebufferObjectSupported) {
		return false;
	}
	if (OpenGLContext.isGLVersionOrHigher(3, 2)) {
		GLint profile = 0;
		glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
		return (profile & GL_CONTEXT_COMPATIBILITY_PROFILE_BIT) != 0;
	}
	return true;
}

static void bindNearestTexture(GLuint texture) {
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

bool OpenGLRenderer::createFramebuffer() {
	glGenTextures(1, &_colorTexture);
	bindNearestTexture(_colorTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, _clip.width(), _clip.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenFramebuffers(1, &_framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _colorTexture, 0);
	return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

bool OpenGLRenderer::beginDraw(const Common::Rect &clip) {
	if (!isAvailable() || clip.width() > OpenGLContext.maxTextureSize || clip.height() > OpenGLContext.maxTextureSize) {
		return false;
	}

	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &_drawFramebuffer);
	if (OpenGLContext.isGLVersionOrHigher(3, 0)) {
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &_readFramebuffer);
	}
	glPushAttrib(GL_ALL_ATTRIB_BITS);
	glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
	glActiveTexture(GL_TEXTURE0);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
	_clip = clip;
	if (!createFramebuffer()) {
		restoreState();
		return false;
	}

	glViewport(0, 0, _clip.width(), _clip.height());

	glGetIntegerv(GL_CURRENT_PROGRAM, &_program);
	glUseProgram(0);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(_clip.left, _clip.right, _clip.bottom, _clip.top, -1, 1);
	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_COLOR_LOGIC_OP);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DITHER);
	glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glDisable(GL_LINE_SMOOTH);
	glDisable(GL_POINT_SMOOTH);
	glDisable(GL_POLYGON_SMOOTH);
	GLint textureUnits = 0;
	glGetIntegerv(GL_MAX_TEXTURE_UNITS, &textureUnits);
	for (int unit = textureUnits - 1; unit >= 0; --unit) {
		glActiveTexture(GL_TEXTURE0 + unit);
		glDisable(GL_TEXTURE_2D);
	}
	glLineWidth(1);
	glPointSize(1);
	glShadeModel(GL_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_PACK_ROW_LENGTH, 0);
	glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
	glPixelStorei(GL_PACK_SKIP_ROWS, 0);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
	glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
	glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);

	glEnable(GL_SCISSOR_TEST);
	applyScissor(_clip);
	glClearColor(0, 0, 0, 0);
	glClear(GL_COLOR_BUFFER_BIT);
	return true;
}

void OpenGLRenderer::applyScissor(const Common::Rect &rect) const {
	glScissor(rect.left - _clip.left, _clip.bottom - rect.bottom, rect.width(), rect.height());
}

void OpenGLRenderer::restoreState() {
	if (OpenGLContext.isGLVersionOrHigher(3, 0)) {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _drawFramebuffer);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, _readFramebuffer);
	} else {
		glBindFramebuffer(GL_FRAMEBUFFER, _drawFramebuffer);
	}
	glDeleteFramebuffers(1, &_framebuffer);
	glDeleteTextures(1, &_colorTexture);
	glDeleteTextures(1, &_holomapTexture);
	_framebuffer = _holomapTexture = _colorTexture = 0;
	glPopClientAttrib();
	glPopAttrib();
}

void OpenGLRenderer::drawVertices(Primitive mode, const Vertex *vertices, int count) {
	static const GLenum modes[] = {GL_LINES, GL_POINTS, GL_TRIANGLE_FAN, GL_TRIANGLES};
	glBegin(modes[mode]);
	for (int i = 0; i < count; ++i) {
		const Vertex &vertex = vertices[i];
		glColor4f(vertex.index, 0, 0, 1);
		glTexCoord2f(vertex.u, vertex.v);
		glVertex2f(vertex.x, vertex.y);
	}
	glEnd();
}

void OpenGLRenderer::readback(const Common::Rect &bounds) {
	const int pitch = bounds.width() * 4;
	_pixels.resize(pitch * bounds.height());
	glReadPixels(bounds.left - _clip.left, _clip.bottom - bounds.bottom, bounds.width(), bounds.height(), GL_RGBA, GL_UNSIGNED_BYTE, _pixels.data());
	for (int y = bounds.top; y < bounds.bottom; ++y) {
		copyIndexedRow(_pixels.data() + (bounds.bottom - 1 - y) * pitch, bounds.left, y, bounds.width());
	}
	applyScissor(bounds);
	glClear(GL_COLOR_BUFFER_BIT);
	applyScissor(_clip);
}

void OpenGLRenderer::endDraw() {
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glUseProgram(_program);
	restoreState();
}

void OpenGLRenderer::setHolomapTexture(const byte *rgba) {
	glGenTextures(1, &_holomapTexture);
	bindNearestTexture(_holomapTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kHolomapTextureSize, kHolomapTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
	glEnable(GL_TEXTURE_2D);
}

} // namespace TwinE
