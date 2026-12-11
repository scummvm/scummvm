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

#ifdef USE_OPENGL_GAME

#include "common/textconsole.h"
#include "graphics/managed_surface.h"
#include "graphics/opengl/context.h"
#include "math/utils.h"

namespace TwinE {

namespace {

void configureTexture(GLuint texture, GLenum wrapMode) {
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
}

} // namespace

OpenGLRenderer::OpenGLRenderer(Graphics::ManagedSurface &target) : IndexedGLRenderer(target) {}

OpenGLRenderer::~OpenGLRenderer() {
	destroyResources();
}

bool OpenGLRenderer::isAvailable() {
	return OpenGLContext.type == OpenGL::kContextGL && OpenGLContext.framebufferObjectSupported;
}

GLenum OpenGLRenderer::wrapClamp() const {
	return OpenGLContext.textureEdgeClampSupported ? GL_CLAMP_TO_EDGE : GL_CLAMP;
}

void OpenGLRenderer::destroyResources() {
	if (OpenGLContext.type != OpenGL::kContextNone) {
		clearBodyTileCache();
		if (_framebuffer) {
			glDeleteFramebuffers(1, &_framebuffer);
		}
		if (_colorTexture) {
			glDeleteTextures(1, &_colorTexture);
		}
		if (_holomapTexture) {
			glDeleteTextures(1, &_holomapTexture);
		}
		if (_teleTexture) {
			glDeleteTextures(1, &_teleTexture);
		}
		if (_copperTexture) {
			glDeleteTextures(1, &_copperTexture);
		}
		if (_bayerTexture) {
			glDeleteTextures(1, &_bayerTexture);
		}
	}
	_framebuffer = 0;
	_colorTexture = 0;
	_holomapTexture = 0;
	_teleTexture = 0;
	_copperTexture = 0;
	_bayerTexture = 0;
	_initialized = false;
}

void OpenGLRenderer::clearBodyTileCache() {
	if (_bodyTileCache.empty()) {
		return;
	}
	for (Common::HashMap<uint64, GLuint>::iterator it = _bodyTileCache.begin(); it != _bodyTileCache.end(); ++it) {
		GLuint tex = it->_value;
		if (tex) {
			glDeleteTextures(1, &tex);
		}
	}
	_bodyTileCache.clear();
}

GLuint OpenGLRenderer::getBodyTileTexture(uint16 texOffset, uint16 repMask, uint8 lightRow) {
	const uint64 key = ((uint64)texOffset << 32) | ((uint64)repMask << 16) | (uint64)lightRow;
	if (_bodyTileCache.contains(key)) {
		return _bodyTileCache.getVal(key);
	}

	const uint32 maskX = repMask & 0xFF;
	const uint32 maskY = (repMask >> 8) & 0xFF;
	Common::Array<byte> rgba(256 * 256 * 4, 0);
	for (uint32 y = 0; y < 256; ++y) {
		const uint32 tv = y & maskY;
		for (uint32 x = 0; x < 256; ++x) {
			const uint32 tu = x & maskX;
			const byte texel = _bodyAtlas[(texOffset + (tv << 8) + tu) & 0xFFFF];
			const byte outIdx = (lightRow == 255 || !_bodyClut) ? texel : _bodyClut[(lightRow << 8) | texel];
			const int dstIdx = (y * 256 + x) * 4;
			rgba[dstIdx] = outIdx;
			rgba[dstIdx + 3] = (texel == 0) ? 128 : 255;
		}
	}

	GLuint tex = 0;
	glGenTextures(1, &tex);
	configureTexture(tex, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	_bodyTileCache.setVal(key, tex);
	return tex;
}

void OpenGLRenderer::createEffectTextures() {
	Common::Array<byte> tele(256 * 256 * 4, 0);
	uint16 acc = 17371;
	for (int y = 0; y < 256; ++y) {
		for (int x = 0; x < 256; ++x) {
			const uint16 col = (uint16)((x + acc) & 0xFF03);
			acc = (uint16)(((acc << 2) | (acc >> 14)) + 1);
			const int idx = (y * 256 + x) * 4;
			tele[idx] = (byte)(col & 0x03);
			tele[idx + 3] = 255;
		}
	}
	glGenTextures(1, &_teleTexture);
	configureTexture(_teleTexture, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, tele.data());

	Common::Array<byte> copper(4 * 256 * 4, 0);
	for (int y = 0; y < 256; ++y) {
		const int pos = y % 31;
		const byte shade = (byte)(pos < 16 ? pos : 31 - pos);
		for (int x = 0; x < 4; ++x) {
			const int idx = (y * 4 + x) * 4;
			copper[idx] = shade;
			copper[idx + 3] = 255;
		}
	}
	glGenTextures(1, &_copperTexture);
	configureTexture(_copperTexture, wrapClamp());
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 4, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, copper.data());

	static const byte bayer4x4[4][4] = {
		{ 0,  8,  2, 10},
		{12,  4, 14,  6},
		{ 3, 11,  1,  9},
		{15,  7, 13,  5}
	};
	Common::Array<byte> bayer(256 * 256 * 4, 0);
	for (int y = 0; y < 256; ++y) {
		for (int x = 0; x < 256; ++x) {
			const int idx = (y * 256 + x) * 4;
			bayer[idx + 1] = 15 - bayer4x4[y & 3][x & 3];
			bayer[idx + 3] = 255;
		}
	}
	glGenTextures(1, &_bayerTexture);
	configureTexture(_bayerTexture, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, bayer.data());

	for (int row = 0; row < 32; ++row) {
		const byte evenByte = (row & 1) ? 0x55 : 0xAA;
		const byte oddByte = (row & 1) ? 0xAA : 0x55;
		for (int col = 0; col < 4; ++col) {
			_trameMaskEven[row * 4 + col] = evenByte;
			_trameMaskOdd[row * 4 + col] = oddByte;
		}
	}

	glGenTextures(1, &_holomapTexture);
	configureTexture(_holomapTexture, wrapClamp());
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kHolomapTextureSize, kHolomapTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
}

bool OpenGLRenderer::ensureResources() {
	if (_initialized) {
		return true;
	}
	if (_initFailed) {
		return false;
	}
	if (_target.w > OpenGLContext.maxTextureSize || _target.h > OpenGLContext.maxTextureSize) {
		_initFailed = true;
		return false;
	}

	glGenTextures(1, &_colorTexture);
	configureTexture(_colorTexture, wrapClamp());
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, _target.w, _target.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenFramebuffers(1, &_framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _colorTexture, 0);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		warning("TwinE: OpenGL framebuffer incomplete");
		_initFailed = true;
		destroyResources();
		return false;
	}

	createEffectTextures();
	_initialized = true;
	return true;
}

void OpenGLRenderer::saveState() {
	if (OpenGLContext.isGLVersionOrHigher(3, 0)) {
		glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &_prevDrawFramebuffer);
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &_prevReadFramebuffer);
	} else {
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &_prevDrawFramebuffer);
	}
	glGetIntegerv(GL_VIEWPORT, _prevViewport);
	glGetIntegerv(GL_SCISSOR_BOX, _prevScissorBox);
	_prevScissorTest = glIsEnabled(GL_SCISSOR_TEST);
	_prevBlend = glIsEnabled(GL_BLEND);
	_prevDepthTest = glIsEnabled(GL_DEPTH_TEST);
	_prevStencilTest = glIsEnabled(GL_STENCIL_TEST);
	_prevCullFace = glIsEnabled(GL_CULL_FACE);
	_prevDither = glIsEnabled(GL_DITHER);
	_prevTexture2D = glIsEnabled(GL_TEXTURE_2D);
	_prevAlphaTest = glIsEnabled(GL_ALPHA_TEST);
	_prevPolygonStipple = glIsEnabled(GL_POLYGON_STIPPLE);
	glGetBooleanv(GL_COLOR_WRITEMASK, _prevColorMask);
	glGetFloatv(GL_COLOR_CLEAR_VALUE, _prevClearColor);
	glGetIntegerv(GL_MATRIX_MODE, &_prevMatrixMode);
	glGetFloatv(GL_PROJECTION_MATRIX, _prevProjection);
	glGetFloatv(GL_MODELVIEW_MATRIX, _prevModelview);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &_prevTextureBinding);
	glGetIntegerv(GL_PACK_ALIGNMENT, &_prevPackAlignment);
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &_prevUnpackAlignment);
	if (OpenGLContext.shadersSupported) {
		glGetIntegerv(GL_CURRENT_PROGRAM, &_prevProgram);
	}
}

void OpenGLRenderer::restoreState() {
	if (OpenGLContext.shadersSupported) {
		glUseProgram(_prevProgram);
	}

	if (OpenGLContext.isGLVersionOrHigher(3, 0)) {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _prevDrawFramebuffer);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, _prevReadFramebuffer);
	} else {
		glBindFramebuffer(GL_FRAMEBUFFER, _prevDrawFramebuffer);
	}

	glViewport(_prevViewport[0], _prevViewport[1], _prevViewport[2], _prevViewport[3]);
	glScissor(_prevScissorBox[0], _prevScissorBox[1], _prevScissorBox[2], _prevScissorBox[3]);
	if (_prevScissorTest) {
		glEnable(GL_SCISSOR_TEST);
	} else {
		glDisable(GL_SCISSOR_TEST);
	}
	if (_prevBlend) {
		glEnable(GL_BLEND);
	} else {
		glDisable(GL_BLEND);
	}
	if (_prevDepthTest) {
		glEnable(GL_DEPTH_TEST);
	} else {
		glDisable(GL_DEPTH_TEST);
	}
	if (_prevStencilTest) {
		glEnable(GL_STENCIL_TEST);
	} else {
		glDisable(GL_STENCIL_TEST);
	}
	if (_prevCullFace) {
		glEnable(GL_CULL_FACE);
	} else {
		glDisable(GL_CULL_FACE);
	}
	if (_prevDither) {
		glEnable(GL_DITHER);
	} else {
		glDisable(GL_DITHER);
	}
	if (_prevTexture2D) {
		glEnable(GL_TEXTURE_2D);
	} else {
		glDisable(GL_TEXTURE_2D);
	}
	if (_prevAlphaTest) {
		glEnable(GL_ALPHA_TEST);
	} else {
		glDisable(GL_ALPHA_TEST);
	}
	if (_prevPolygonStipple) {
		glEnable(GL_POLYGON_STIPPLE);
	} else {
		glDisable(GL_POLYGON_STIPPLE);
	}

	glColorMask(_prevColorMask[0], _prevColorMask[1], _prevColorMask[2], _prevColorMask[3]);
	glClearColor(_prevClearColor[0], _prevClearColor[1], _prevClearColor[2], _prevClearColor[3]);
	glBindTexture(GL_TEXTURE_2D, _prevTextureBinding);
	glPixelStorei(GL_PACK_ALIGNMENT, _prevPackAlignment);
	glPixelStorei(GL_UNPACK_ALIGNMENT, _prevUnpackAlignment);

	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(_prevProjection);
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(_prevModelview);
	glMatrixMode(_prevMatrixMode);
}

void OpenGLRenderer::applyClipScissor(const Common::Rect &rect) const {
	glScissor(rect.left, _target.h - rect.bottom, rect.width(), rect.height());
}

bool OpenGLRenderer::beginDraw(const Common::Rect &clip) {
	if (!isAvailable()) {
		return false;
	}

	saveState();
	if (!ensureResources()) {
		restoreState();
		return false;
	}

	_clip = clip;
	if (OpenGLContext.shadersSupported) {
		glUseProgram(0);
	}
	glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
	glViewport(0, 0, _target.w, _target.h);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DITHER);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_POLYGON_STIPPLE);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glLineWidth(1.0f);
	glPointSize(1.0f);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0.0, (GLdouble)_target.w, (GLdouble)_target.h, 0.0, -1.0, 1.0);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glEnable(GL_SCISSOR_TEST);
	applyClipScissor(_clip);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	return true;
}

void OpenGLRenderer::drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) {
	static const GLenum modes[] = {GL_LINES, GL_POINTS, GL_TRIANGLES};
	const GLenum glMode = modes[mode];

	switch (params.mode) {
	case kMatFlat:
	case kMatGouraud:
		glDisable(GL_TEXTURE_2D);
		glBegin(glMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			glColor4f(v.value / 255.0f, 0.0f, 0.0f, 1.0f);
			glVertex2f(v.x, v.y);
		}
		glEnd();
		break;

	case kMatDither: {
		int minVal = 255;
		int maxVal = 0;
		for (int i = 0; i < count; ++i) {
			const int iv = CLIP<int>((int)vertices[i].value, 0, 255);
			minVal = MIN(minVal, iv);
			maxVal = MAX(maxVal, iv);
		}
		if (maxVal - minVal <= 15) {
			glBindTexture(GL_TEXTURE_2D, _bayerTexture);
			glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
			glEnable(GL_TEXTURE_2D);
			glBegin(glMode);
			for (int i = 0; i < count; ++i) {
				const Vertex &v = vertices[i];
				const float g = CLIP((v.value - minVal) * 16.0f, 0.0f, 240.0f);
				glColor4f(minVal / 255.0f, g / 255.0f, 85.0f / 255.0f, 1.0f);
				glTexCoord2f(v.x / 256.0f, v.y / 256.0f);
				glVertex2f(v.x, v.y);
			}
			glEnd();
			glDisable(GL_TEXTURE_2D);
		} else {
			glDisable(GL_TEXTURE_2D);
			glBegin(glMode);
			for (int i = 0; i < count; ++i) {
				const Vertex &v = vertices[i];
				glColor4f(v.value / 255.0f, 0.0f, 0.0f, 1.0f);
				glVertex2f(v.x, v.y);
			}
			glEnd();
		}
		break;
	}

	case kMatTele: {
		const float r = (params.color & 0xFF) / 255.0f;
		glBindTexture(GL_TEXTURE_2D, _teleTexture);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
		glEnable(GL_TEXTURE_2D);
		glBegin(glMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			glColor4f(r, 0.0f, 0.0f, 1.0f);
			glTexCoord2f(v.x / 256.0f, v.y / 256.0f);
			glVertex2f(v.x, v.y);
		}
		glEnd();
		glDisable(GL_TEXTURE_2D);
		break;
	}

	case kMatCopper:
	case kMatBopper: {
		const float baseBank = (params.color & 0xF0) / 255.0f;
		const float c0 = (float)(params.color & 0x0F);
		const float scale = (params.mode == kMatBopper) ? 0.5f : 1.0f;
		const int bandRows = (params.mode == kMatBopper) ? 434 : 217;
		const int yStart = params.bounds.top;
		const int yEnd = params.bounds.bottom;

		glBindTexture(GL_TEXTURE_2D, _copperTexture);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
		glEnable(GL_TEXTURE_2D);

		int bandIdx = 0;
		for (int bandTop = yStart; bandTop < yEnd; bandTop += bandRows, ++bandIdx) {
			const int bandBottom = MIN(bandTop + bandRows, yEnd);
			if (yEnd - yStart > bandRows) {
				applyClipScissor(Common::Rect(params.bounds.left, bandTop, params.bounds.right, bandBottom));
			}
			const float bandShift = bandIdx * 217.0f;
			glBegin(glMode);
			for (int i = 0; i < count; ++i) {
				const Vertex &v = vertices[i];
				const float tv = (c0 + (v.y - params.vtop) * scale - bandShift) / 256.0f;
				glColor4f(baseBank, 0.0f, 0.0f, 1.0f);
				glTexCoord2f(0.5f, tv);
				glVertex2f(v.x, v.y);
			}
			glEnd();
		}
		if (yEnd - yStart > bandRows) {
			applyClipScissor(_clip);
		}
		glDisable(GL_TEXTURE_2D);
		break;
	}

	case kMatTrame: {
		const float r = (params.color & 0xFF) / 255.0f;
		glDisable(GL_TEXTURE_2D);
		glPolygonStipple((params.vtop & 1) ? _trameMaskOdd : _trameMaskEven);
		glEnable(GL_POLYGON_STIPPLE);
		glBegin(glMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			glColor4f(r, 0.0f, 0.0f, 1.0f);
			glVertex2f(v.x, v.y);
		}
		glEnd();
		glDisable(GL_POLYGON_STIPPLE);
		break;
	}

	case kMatTrans: {
		const float r = (params.color & 0xF0) / 255.0f;
		glDisable(GL_TEXTURE_2D);
		glBegin(glMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			glColor4f(r, 0.0f, 1.0f, 1.0f);
			glVertex2f(v.x, v.y);
		}
		glEnd();
		break;
	}

	case kMatShadeBox: {
		const float g = (params.color & 0x0F) / 255.0f;
		glDisable(GL_TEXTURE_2D);
		glBegin(glMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			glColor4f(0.0f, g, 170.0f / 255.0f, 1.0f);
			glVertex2f(v.x, v.y);
		}
		glEnd();
		break;
	}

	case kMatHolomap:
		glBindTexture(GL_TEXTURE_2D, _holomapTexture);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
		glEnable(GL_TEXTURE_2D);
		glBegin(glMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			glColor4f(1.0f, 1.0f, 0.0f, 1.0f);
			glTexCoord2f(v.u, v.v);
			glVertex2f(v.x, v.y);
		}
		glEnd();
		glDisable(GL_TEXTURE_2D);
		break;

	case kMatBodyTex: {
		if (!_bodyAtlas) {
			break;
		}
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
		glEnable(GL_TEXTURE_2D);
		if (params.chromaKey) {
			glAlphaFunc(GL_GREATER, 0.75f);
			glEnable(GL_ALPHA_TEST);
		}
		for (int t = 0; t + 2 < count; t += 3) {
			uint8 lightRow = 255;
			if (params.texRenderType == kTexturedFlat && _bodyClut) {
				lightRow = (uint8)CLIP<int>(params.flatLight, 0, 15);
			} else if (params.texRenderType == kTexturedGouraud && _bodyClut) {
				const float avg = (vertices[t].value + vertices[t + 1].value + vertices[t + 2].value) / 3.0f;
				lightRow = (uint8)CLIP<int>((int)(avg + 0.5f), 0, 15);
			}
			const GLuint tex = getBodyTileTexture(params.texOffset, params.repMask, lightRow);
			glBindTexture(GL_TEXTURE_2D, tex);
			glBegin(GL_TRIANGLES);
			for (int k = 0; k < 3; ++k) {
				const Vertex &v = vertices[t + k];
				glTexCoord2f(v.u / 256.0f, v.v / 256.0f);
				glVertex2f(v.x, v.y);
			}
			glEnd();
		}
		if (params.chromaKey) {
			glDisable(GL_ALPHA_TEST);
		}
		glDisable(GL_TEXTURE_2D);
		break;
	}

	case kMatMarble:
		break;
	}
}

void OpenGLRenderer::drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) {
	const float startVal = (float)(params.color & 0xFF);
	const float endVal = (float)((params.color >> 8) & 0xFF);
	_scratchVerts.clear();

	for (int i = 0; i < count; ++i) {
		const Trapezoid &t = traps[i];
		const int yStart = MAX<int>((int)t.y0, _clip.top);
		const int yEnd = MIN<int>((int)t.y1 - 1, _clip.bottom - 1);
		const float spanY = MAX(1.0f, t.y1 - t.y0);
		for (int y = yStart; y <= yEnd; ++y) {
			const float frac = ((y + 0.5f) - t.y0) / spanY;
			const float xL = t.xL0 + frac * (t.xL1 - t.xL0);
			const float xR = t.xR0 + frac * (t.xR1 - t.xR0) + 1.0f;
			const float y0 = (float)y;
			const float y1 = (float)(y + 1);
			const Vertex vTL = {xL, y0, startVal, 0.0f, 0.0f};
			const Vertex vTR = {xR, y0, endVal, 0.0f, 0.0f};
			const Vertex vBR = {xR, y1, endVal, 0.0f, 0.0f};
			const Vertex vBL = {xL, y1, startVal, 0.0f, 0.0f};
			_scratchVerts.push_back(vTL);
			_scratchVerts.push_back(vTR);
			_scratchVerts.push_back(vBR);
			_scratchVerts.push_back(vTL);
			_scratchVerts.push_back(vBR);
			_scratchVerts.push_back(vBL);
		}
	}

	if (!_scratchVerts.empty()) {
		DrawParams scanParams = params;
		scanParams.mode = kMatGouraud;
		drawPrimitive(kTriangles, _scratchVerts.data(), (int)_scratchVerts.size(), scanParams);
	}
}

void OpenGLRenderer::drawSpherePrimitive(const DrawParams &params) {
	const int r = params.sphereRadius;
	const int cx = params.sphereX;
	const int cy = params.sphereY;

	if (params.mode == kMatMarble || params.mode == kMatGouraud || params.mode == kMatDither) {
		const float first = (float)(params.color & 0xFF);
		const float last = (float)((params.color >> 8) & 0xFF);
		_scratchVerts.clear();
		for (int dy = -r; dy <= r; ++dy) {
			const int y = cy + dy;
			if (y < _clip.top || y >= _clip.bottom) {
				continue;
			}
			const float hw = sqrtf(MAX(0.0f, (float)(r * r - dy * dy)));
			const float xL = cx - hw;
			const float xR = cx + hw + 1.0f;
			const float y0 = (float)y;
			const float y1 = (float)(y + 1);
			const Vertex vTL = {xL, y0, first, 0.0f, 0.0f};
			const Vertex vTR = {xR, y0, last, 0.0f, 0.0f};
			const Vertex vBR = {xR, y1, last, 0.0f, 0.0f};
			const Vertex vBL = {xL, y1, first, 0.0f, 0.0f};
			_scratchVerts.push_back(vTL);
			_scratchVerts.push_back(vTR);
			_scratchVerts.push_back(vBR);
			_scratchVerts.push_back(vTL);
			_scratchVerts.push_back(vBR);
			_scratchVerts.push_back(vBL);
		}
		if (!_scratchVerts.empty()) {
			DrawParams quadParams = params;
			if (params.mode == kMatMarble) {
				quadParams.mode = kMatGouraud;
			}
			drawPrimitive(kTriangles, _scratchVerts.data(), (int)_scratchVerts.size(), quadParams);
		}
		return;
	}

	const int segments = CLIP<int>(r * 2, 16, 64);
	const float val = (float)(params.color & 0xFF);
	_scratchVerts.clear();
	_scratchVerts.reserve(segments * 3);
	const Vertex center = {cx + 0.5f, cy + 0.5f, val, 0.0f, 0.0f};
	for (int i = 0; i < segments; ++i) {
		const float a0 = i * (2.0f * (float)M_PI / segments);
		const float a1 = (i + 1) * (2.0f * (float)M_PI / segments);
		_scratchVerts.push_back(center);
		_scratchVerts.push_back({cx + 0.5f + r * cosf(a0), cy + 0.5f + r * sinf(a0), val, 0.0f, 0.0f});
		_scratchVerts.push_back({cx + 0.5f + r * cosf(a1), cy + 0.5f + r * sinf(a1), val, 0.0f, 0.0f});
	}
	drawPrimitive(kTriangles, _scratchVerts.data(), (int)_scratchVerts.size(), params);
}

void OpenGLRenderer::readback(const Common::Rect &bounds) {
	const int pitch = bounds.width() * 4;
	_pixels.resize(pitch * bounds.height());
	glReadPixels(bounds.left, _target.h - bounds.bottom, bounds.width(), bounds.height(), GL_RGBA, GL_UNSIGNED_BYTE, _pixels.data());

	for (int y = bounds.top; y < bounds.bottom; ++y) {
		const byte *src = _pixels.data() + (bounds.bottom - 1 - y) * pitch;
		byte *dst = (byte *)_target.getBasePtr(bounds.left, y);
		for (int col = 0; col < bounds.width(); ++col) {
			const byte *px = src + col * 4;
			if (px[3]) {
				const byte mode = px[2];
				if (mode < 40) {
					dst[col] = px[0];
				} else if (mode < 128) {
					dst[col] = (byte)MIN<int>(255, px[0] + (px[1] >> 4));
				} else if (mode < 213) {
					const int low = (dst[col] & 0x0F) - px[1];
					dst[col] = (dst[col] & 0xF0) | (low > 0 ? low : 0);
				} else {
					dst[col] = (px[0] & 0xF0) | (dst[col] & 0x0F);
				}
			}
		}
	}

	applyClipScissor(bounds);
	glClear(GL_COLOR_BUFFER_BIT);
	applyClipScissor(_clip);
}

void OpenGLRenderer::endDraw() {
	restoreState();
}

void OpenGLRenderer::setHolomapTexture(const byte *rgba) {
	if (!_holomapTexture) {
		return;
	}
	configureTexture(_holomapTexture, wrapClamp());
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kHolomapTextureSize, kHolomapTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

void OpenGLRenderer::setBodyTextureData(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) {
	const byte *newAtlas = (atlas && atlasSize >= 65536) ? atlas : nullptr;
	const byte *newClut = (clut && clutSize >= 16 * 256) ? clut : nullptr;
	if (newAtlas != _bodyAtlas || atlasGeneration != _bodyAtlasGen || newClut != _bodyClut || clutGeneration != _bodyClutGen) {
		clearBodyTileCache();
		_bodyAtlas = newAtlas;
		_bodyAtlasGen = atlasGeneration;
		_bodyClut = newClut;
		_bodyClutGen = clutGeneration;
	}
}

} // namespace TwinE

#endif // USE_OPENGL_GAME
