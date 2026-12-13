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

#include "backends/graphics/opengl/pipelines/pipeline.h"
#include "common/algorithm.h"
#ifdef USE_OPENGL_SHADERS
#include "common/system.h"
#include "graphics/opengl/shader.h"
#endif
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

OpenGLRenderer::OpenGLRenderer(Graphics::ManagedSurface &target) : GLSceneRenderer(target, false) {}

OpenGLRenderer::~OpenGLRenderer() {
#ifdef USE_OPENGL_SHADERS
	delete _paletteShader;
#endif
	if (OpenGLContext.type != OpenGL::kContextGL) {
		return;
	}
	clearBodyTileCache();
#ifdef USE_OPENGL_SHADERS
	glDeleteTextures(1, &_backgroundTexture);
	glDeleteTextures(1, &_paletteTexture);
#endif
	if (_framebuffer) {
#ifdef USE_GLAD
		if (_useExtFramebuffer) {
			glDeleteFramebuffersEXT(1, &_framebuffer);
		} else
#endif
		{
			glDeleteFramebuffers(1, &_framebuffer);
		}
	}
	const GLuint textures[] = {_colorTexture, _holomapTexture, _teleTexture, _copperTexture, _bayerTexture};
	glDeleteTextures(ARRAYSIZE(textures), textures);
}

bool OpenGLRenderer::isAvailable() {
	if (OpenGLContext.type != OpenGL::kContextGL || !OpenGLContext.isGLVersionOrHigher(1, 3)) {
		return false;
	}
#ifdef USE_GLAD
	if (GLAD_GL_EXT_framebuffer_object) {
		return true;
	}
#endif
	return OpenGLContext.framebufferObjectSupported;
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
	configureTexture(_copperTexture, GL_CLAMP_TO_EDGE);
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
	configureTexture(_holomapTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kHolomapTextureSize, kHolomapTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
}

#ifdef USE_OPENGL_SHADERS
// Keep compatibility-profile rasterization. Only resolve indexed colors and
// destination-dependent effects in a fragment program when GLSL is available.
bool OpenGLRenderer::initPaletteShader(const byte *palette) {
	static const char *const attributes[] = {nullptr};
	static const char vertex[] =
		"void main() { gl_Position = ftransform(); gl_TexCoord[0] = gl_MultiTexCoord0; }";
	static const char fragment[] = R"(
		uniform sampler2D page, lookup, sprite;
		uniform int mode, color;
		uniform vec2 size;
		void main() {
			vec4 p = texture2D(page, gl_FragCoord.xy / size);
			float idx = floor(p.r * 255.0 + 0.5);
			if (p.b > 0.15)
				idx = min(255.0, idx + floor((p.g * 255.0 + 0.5) / 16.0));
			float low = mod(idx, 16.0);
			if (mode == 0) {
				gl_FragColor = texture2D(lookup, vec2((idx + 0.5) / 256.0, 0.5));
			} else if (mode == 3) {
				vec4 src = texture2D(sprite, gl_TexCoord[0].xy);
				if (src.a < 0.5)
					discard;
				vec2 uv = (vec2(idx, floor(src.r * 255.0 + 0.5)) + 0.5) / 256.0;
				gl_FragColor = vec4(texture2D(lookup, uv).a, 0.0, 0.0, 1.0);
			} else {
				idx = mode == 1 ? float(color) + low : idx - min(low, float(color));
				gl_FragColor = vec4(idx / 255.0, 0.0, 0.0, 1.0);
			}
		})";
	_paletteShader = new OpenGL::Shader();
	if (!_paletteShader->loadFromStrings("TwinE palette", vertex, fragment, attributes))
		return false;
	_paletteShader->use();
	_paletteShader->setUniform("page", 0u);
	_paletteShader->setUniform("lookup", 1u);
	_paletteShader->setUniform("sprite", 2u);
	_paletteShader->setUniform("size", Math::Vector2d(_textureWidth, _textureHeight));
	_paletteShader->unbind();
	_palette = palette;
	_gpuMaterials = true;
	glGenTextures(1, &_paletteTexture);
	configureTexture(_paletteTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 256, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
	return true;
}

void OpenGLRenderer::bindBackground(const Common::Rect &area) {
	if (!_backgroundTexture) {
		glGenTextures(1, &_backgroundTexture);
		configureTexture(_backgroundTexture, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, _textureWidth, _textureHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	}
	glBindTexture(GL_TEXTURE_2D, _backgroundTexture);
	const int bottom = _target.h - area.bottom;
	glCopyTexSubImage2D(GL_TEXTURE_2D, 0, area.left, bottom, area.left, bottom, area.width(), area.height());
	_paletteShader->use();
}

void OpenGLRenderer::drawTranslucent(GLuint texture, const Vertex *vertices, const Common::Rect &area, const byte *table, uint32 generation) {
	bindBackground(area);
	_paletteShader->setUniform("mode", 3u);
	glActiveTexture(GL_TEXTURE1);
	bindTranslucencyTable(table, generation);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, texture);
	glActiveTexture(GL_TEXTURE0);
	glBegin(GL_TRIANGLES);
	for (int i = 0; i < 6; ++i) {
		glTexCoord2f(vertices[i].u, vertices[i].v);
		glVertex2f(vertices[i].x, vertices[i].y);
	}
	glEnd();
	_paletteShader->unbind();
}
#endif

bool OpenGLRenderer::init(const byte *palette) {
	const int w = OpenGLContext.NPOTSupported ? _target.w : Common::nextHigher2<int>(_target.w);
	const int h = OpenGLContext.NPOTSupported ? _target.h : Common::nextHigher2<int>(_target.h);
	if (MAX(w, h) > OpenGLContext.maxTextureSize) {
		return false;
	}

	auto genFramebuffers = glGenFramebuffers;
	auto framebufferTexture2D = glFramebufferTexture2D;
	auto checkFramebufferStatus = glCheckFramebufferStatus;
#ifdef USE_GLAD
	_useExtFramebuffer = !OpenGLContext.framebufferObjectSupported;
	if (_useExtFramebuffer) {
		genFramebuffers = glGenFramebuffersEXT;
		framebufferTexture2D = glFramebufferTexture2DEXT;
		checkFramebufferStatus = glCheckFramebufferStatusEXT;
	}
#endif

	glPushAttrib(GL_TEXTURE_BIT);
	glActiveTexture(GL_TEXTURE0);
	initSceneTextures(w, h);
	glGenTextures(1, &_colorTexture);
	configureTexture(_colorTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	// Read back palette indices and coverage without drawing into the window.
	genFramebuffers(1, &_framebuffer);
	bindFramebuffer();
	framebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _colorTexture, 0);
	const bool complete = checkFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	restoreFramebuffer();

	if (complete) {
		createEffectTextures();
	} else {
		warning("TwinE: OpenGL framebuffer incomplete");
	}
#ifdef USE_OPENGL_SHADERS
	if (complete && palette && !initPaletteShader(palette)) {
		glPopAttrib();
		return false;
	}
#endif
	glPopAttrib();
	return complete;
}

void OpenGLRenderer::bindFramebuffer() {
#ifdef USE_GLAD
	if (_useExtFramebuffer) {
		glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &_prevDrawFramebuffer);
		glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, _framebuffer);
		return;
	}
#endif
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &_prevDrawFramebuffer);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &_prevReadFramebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
}

void OpenGLRenderer::restoreFramebuffer() const {
#ifdef USE_GLAD
	if (_useExtFramebuffer) {
		glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, _prevDrawFramebuffer);
		return;
	}
#endif
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _prevDrawFramebuffer);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, _prevReadFramebuffer);
}

void OpenGLRenderer::applyClipScissor(const Common::Rect &rect) const {
	glScissor(rect.left, _target.h - rect.bottom, rect.width(), rect.height());
}

bool OpenGLRenderer::beginDraw(const Common::Rect &clip) {
	OpenGL::Pipeline::disable();
	glPushAttrib(GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LINE_BIT |
	             GL_POINT_BIT | GL_POLYGON_STIPPLE_BIT | GL_SCISSOR_BIT | GL_TEXTURE_BIT |
	             GL_TRANSFORM_BIT | GL_VIEWPORT_BIT);
	glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
	bindFramebuffer();

	_clip = clip;
	glActiveTexture(GL_TEXTURE0);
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
	glPixelStorei(GL_PACK_ROW_LENGTH, 0);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0.0, (GLdouble)_target.w, (GLdouble)_target.h, 0.0, -1.0, 1.0);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_SCISSOR_TEST);
	applyClipScissor(_clip);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	if (!_scene)
		glClear(GL_COLOR_BUFFER_BIT);
	return true;
}

void OpenGLRenderer::uploadSurface(GLuint texture, const Graphics::ManagedSurface &surface) {
	_pixels.resize(surface.w * surface.h);
	for (int y = 0; y < surface.h; ++y)
		memcpy(_pixels.data() + (surface.h - 1 - y) * surface.w, surface.getBasePtr(0, y), surface.w);
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, surface.w, surface.h, GL_RED, GL_UNSIGNED_BYTE, _pixels.data());
}

void OpenGLRenderer::drawTexture(GLuint texture, const Vertex *vertices, int count, bool masked) {
	glBindTexture(GL_TEXTURE_2D, texture);
	if (texture == _imageTexture) {
		// Luminance replicates into RGB. Reserve green and blue for material codes.
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		glColor4f(1, 0, 0, 1);
	} else {
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
	}
	glEnable(GL_TEXTURE_2D);
	if (masked) {
		glAlphaFunc(GL_GREATER, 0.5f);
		glEnable(GL_ALPHA_TEST);
	}
	glBegin(GL_TRIANGLES);
	for (int i = 0; i < count; ++i) {
		glTexCoord2f(vertices[i].u, vertices[i].v);
		glVertex2f(vertices[i].x, vertices[i].y);
	}
	glEnd();
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_TEXTURE_2D);
}

void OpenGLRenderer::syncBuffers(bool workOnly) {
	if (!_scene)
		return;
	beginDraw(_target.getBounds());
	if (!workOnly && _gpuMaterials) {
		readback(_target.getBounds());
		_target.addDirtyRect(_target.getBounds());
		_dirty = Common::Rect();
	} else if (!workOnly) {
		flush();
	}
	// Only explicit CPU consumers need the work page, never presentation.
	glBindTexture(GL_TEXTURE_2D, _workTexture);
	_pixels.resize(_textureWidth * _textureHeight * 4);
	glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, _pixels.data());
	for (int y = 0; y < _work->h; ++y) {
		const byte *src = _pixels.data() + (_work->h - y - 1) * _textureWidth * 4;
		byte *dst = (byte *)_work->getBasePtr(0, y);
		for (int x = 0; x < _work->w; ++x, src += 4)
			dst[x] = src[2] < 40 ? src[0] : MIN<int>(255, src[0] + (src[1] >> 4));
	}
	endDraw();
	if (!workOnly)
		_scene = false;
}

bool OpenGLRenderer::presentScene() {
#ifdef USE_OPENGL_SHADERS
	if (_palette) {
		beginDraw(_target.getBounds());
		if (!_scene)
			uploadSurface(_colorTexture, _target);
		restoreFramebuffer();
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, _paletteTexture);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGB, GL_UNSIGNED_BYTE, _palette);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, _colorTexture);
		_paletteShader->use();
		_paletteShader->setUniform("mode", 0u);
		glRecti(0, 0, _target.w, _target.h);
		_paletteShader->unbind();
		endDraw();
		g_system->presentBuffer();
		_dirty = Common::Rect();
		return true;
	}
#endif
	if (_scene && !_dirty.isEmpty()) {
		beginDraw(_target.getBounds());
		flush();
		endDraw();
	}
	return false;
}

void OpenGLRenderer::drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) {
	static const GLenum modes[] = {GL_LINES, GL_POINTS, GL_TRIANGLES};
	const GLenum glMode = modes[mode];
#ifdef USE_OPENGL_SHADERS
	if (_scene && _gpuMaterials && (params.mode == kMatTrans || params.mode == kMatShadeBox)) {
		bindBackground(params.bounds);
		_paletteShader->setUniform("mode", params.mode == kMatTrans ? 1u : 2u);
		_paletteShader->setUniform("color", (unsigned int)(params.color & (params.mode == kMatTrans ? 0xf0 : 0x0f)));
		glBegin(glMode);
		for (int i = 0; i < count; ++i)
			glVertex2f(vertices[i].x, vertices[i].y);
		glEnd();
		_paletteShader->unbind();
		return;
	}
#endif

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
	_scratchVerts.resize(0);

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
		_scratchVerts.resize(0);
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
	_scratchVerts.resize(0);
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
	bool resolved = false;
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
				resolved |= mode >= 128;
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

	if (_scene) {
		// Destination-dependent materials are bracketed by flushes. Replace their
		// temporary codes before the next background copy or draw.
		if (resolved) {
			for (int y = 0; y < bounds.height(); ++y)
				memcpy(_pixels.data() + y * bounds.width(), _target.getBasePtr(bounds.left, bounds.bottom - y - 1), bounds.width());
			glBindTexture(GL_TEXTURE_2D, _colorTexture);
			glTexSubImage2D(GL_TEXTURE_2D, 0, bounds.left, _target.h - bounds.bottom, bounds.width(), bounds.height(), GL_RED, GL_UNSIGNED_BYTE, _pixels.data());
		}
		return;
	}
	applyClipScissor(bounds);
	glClear(GL_COLOR_BUFFER_BIT);
	applyClipScissor(_clip);
}

void OpenGLRenderer::endDraw() {
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	restoreFramebuffer();
	glPopClientAttrib();
	glPopAttrib();
}

void OpenGLRenderer::setHolomapTexture(const byte *rgba) {
	glBindTexture(GL_TEXTURE_2D, _holomapTexture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kHolomapTextureSize, kHolomapTextureSize, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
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
