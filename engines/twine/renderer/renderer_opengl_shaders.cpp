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

#include "twine/renderer/renderer_opengl_shaders.h"

#ifdef USE_OPENGL_SHADERS

#include "backends/graphics/opengl/pipelines/pipeline.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/managed_surface.h"
#include "graphics/opengl/context.h"
#include "graphics/opengl/shader.h"
#include "math/vector2d.h"
#include "math/vector4d.h"

namespace TwinE {

namespace {

const char *const kShaderAttributes[] = {
	"aPos",
	"aValue",
	"aTexCoord",
	"aParams",
	"aMaterial",
	nullptr
};

void configureTexture(GLuint texture, GLenum wrapMode) {
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
}

} // namespace

OpenGLShaderRenderer::OpenGLShaderRenderer(Graphics::ManagedSurface &target, const byte *palette) : GLSceneRenderer(target, true), _palette(palette) {}

OpenGLShaderRenderer::~OpenGLShaderRenderer() {
	delete _batchShader;
	delete _shader;
	if (OpenGLContext.type == OpenGL::kContextNone) {
		return;
	}
	if (_vbo) {
		OpenGL::Shader::freeBuffer(_vbo);
	}
	if (_framebuffer) {
		glDeleteFramebuffers(1, &_framebuffer);
	}
	const GLuint textures[] = {_colorTexture, _indexTexture, _paletteTexture, _bgTexture, _teleTexture, _holomapTexture, _bodyAtlasTexture, _bodyClutTexture};
	glDeleteTextures(ARRAYSIZE(textures), textures);
}

bool OpenGLShaderRenderer::isAvailable() {
	return OpenGLContext.enginesShadersSupported && OpenGLContext.framebufferObjectSupported;
}

bool OpenGLShaderRenderer::init() {
	if (MAX(_target.w, _target.h) > OpenGLContext.maxTextureSize) {
		return false;
	}

	_shader = new OpenGL::Shader();
	if (!_shader->loadFromFiles("twine", "twine", kShaderAttributes)) {
		warning("TwinE: failed to compile OpenGL shader: %s", _shader->getError().c_str());
		return false;
	}

	saveState();
#if !USE_FORCED_GLES2 || defined(USE_GLAD)
	if (OpenGLContext.type == OpenGL::kContextGL && OpenGLContext.isGLVersionOrHigher(2, 1)) {
		glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
	}
#endif
	_vbo = OpenGL::Shader::createBuffer(GL_ARRAY_BUFFER, 0, nullptr, GL_STREAM_DRAW);
	_shader->enableVertexAttribute("aPos", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, x));
	_shader->enableVertexAttribute("aValue", _vbo, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, value));
	_shader->enableVertexAttribute("aTexCoord", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, u));

	// Both layouts share the program and VBO. Keep screen quads and masks compact.
	const float zero[4] = {};
	_shader->disableVertexAttribute("aParams", 4, zero);
	_shader->disableVertexAttribute("aMaterial", 4, zero);
	_batchShader = _shader->clone();
	_batchShader->enableVertexAttribute("aPos", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(BatchVertex), offsetof(Vertex, x));
	_batchShader->enableVertexAttribute("aValue", _vbo, 1, GL_FLOAT, GL_FALSE, sizeof(BatchVertex), offsetof(Vertex, value));
	_batchShader->enableVertexAttribute("aTexCoord", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(BatchVertex), offsetof(Vertex, u));
	_batchShader->enableVertexAttribute("aParams", _vbo, 4, GL_SHORT, GL_FALSE, sizeof(BatchVertex), offsetof(BatchVertex, params));
	_batchShader->enableVertexAttribute("aMaterial", _vbo, 4, GL_UNSIGNED_BYTE, GL_FALSE, sizeof(BatchVertex), offsetof(BatchVertex, mode));

	initSceneTextures(_target.w, _target.h);
	glGenTextures(1, &_colorTexture);
	configureTexture(_colorTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, _target.w, _target.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenFramebuffers(1, &_framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _colorTexture, 0);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		warning("TwinE: OpenGL framebuffer incomplete");
		restoreState();
		return false;
	}

	glGenTextures(1, &_paletteTexture);
	configureTexture(_paletteTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 256, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);

	glGenTextures(1, &_bgTexture);
	configureTexture(_bgTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, _target.w, _target.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	Common::Array<byte> telePixels(256 * 256 * 4, 0);
	uint16 acc = 17371;
	for (int y = 0; y < 256; ++y) {
		for (int x = 0; x < 256; ++x) {
			const uint16 col = (uint16)((x + acc) & 0xFF03);
			acc = (uint16)(((acc << 2) | (acc >> 14)) + 1);
			const int idx = (y * 256 + x) * 4;
			telePixels[idx] = (byte)(col & 0x03);
			telePixels[idx + 3] = 255;
		}
	}
	glGenTextures(1, &_teleTexture);
	configureTexture(_teleTexture, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, telePixels.data());

	glGenTextures(1, &_holomapTexture);
	configureTexture(_holomapTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kHolomapTextureSize, kHolomapTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenTextures(1, &_bodyAtlasTexture);
	configureTexture(_bodyAtlasTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenTextures(1, &_bodyClutTexture);
	configureTexture(_bodyClutTexture, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	// The two vertex layouts share these uniforms for the lifetime of the FBO.
	OpenGL::Pipeline::disable();
	_shader->use(true);
	_shader->setUniform("uViewport", Math::Vector2d((float)_target.w, (float)_target.h));
	_shader->setUniform("uTex", 0u);
	_shader->setUniform("uClut", 1u);
	_shader->setUniform("uBackground", 2u);
	_shader->unbind();
	restoreState();
	return true;
}

void OpenGLShaderRenderer::saveState() {
#if !USE_FORCED_GLES2 || defined(USE_GLAD)
	if (OpenGLContext.isGLVersionOrHigher(3, 0)) {
		glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &_prevDrawFramebuffer);
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &_prevReadFramebuffer);
	} else
#endif
	{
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
	glGetBooleanv(GL_COLOR_WRITEMASK, _prevColorMask);
	glGetFloatv(GL_COLOR_CLEAR_VALUE, _prevClearColor);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &_prevActiveTexture);
	glActiveTexture(GL_TEXTURE1);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &_prevTexture2DUnit1);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &_prevTexture2D);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &_prevArrayBuffer);
	glGetIntegerv(GL_PACK_ALIGNMENT, &_prevPackAlignment);
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &_prevUnpackAlignment);
#if !USE_FORCED_GLES2 || defined(USE_GLAD)
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glGetIntegerv(GL_PACK_ROW_LENGTH, &_prevPackRowLength);
		glGetIntegerv(GL_UNPACK_ROW_LENGTH, &_prevUnpackRowLength);
		if (OpenGLContext.isGLVersionOrHigher(2, 1)) {
			glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &_prevPackBuffer);
			glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &_prevUnpackBuffer);
		}
	}
#endif
}

void OpenGLShaderRenderer::restoreState() const {
#if !USE_FORCED_GLES2 || defined(USE_GLAD)
	if (OpenGLContext.isGLVersionOrHigher(3, 0)) {
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _prevDrawFramebuffer);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, _prevReadFramebuffer);
	} else
#endif
	{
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

	glColorMask(_prevColorMask[0], _prevColorMask[1], _prevColorMask[2], _prevColorMask[3]);
	glClearColor(_prevClearColor[0], _prevClearColor[1], _prevClearColor[2], _prevClearColor[3]);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, _prevTexture2DUnit1);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, _prevTexture2D);
	glActiveTexture(_prevActiveTexture);
	glBindBuffer(GL_ARRAY_BUFFER, _prevArrayBuffer);
	glPixelStorei(GL_PACK_ALIGNMENT, _prevPackAlignment);
	glPixelStorei(GL_UNPACK_ALIGNMENT, _prevUnpackAlignment);
#if !USE_FORCED_GLES2 || defined(USE_GLAD)
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glPixelStorei(GL_PACK_ROW_LENGTH, _prevPackRowLength);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, _prevUnpackRowLength);
		if (OpenGLContext.isGLVersionOrHigher(2, 1)) {
			glBindBuffer(GL_PIXEL_PACK_BUFFER, _prevPackBuffer);
			glBindBuffer(GL_PIXEL_UNPACK_BUFFER, _prevUnpackBuffer);
		}
	}
#endif
}

bool OpenGLShaderRenderer::beginDraw(const Common::Rect &clip) {
	OpenGL::Pipeline::disable();
	saveState();

	_clip = clip;
	glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
	glViewport(0, 0, _target.w, _target.h);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DITHER);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glLineWidth(1.0f);
#if !USE_FORCED_GLES2 || defined(USE_GLAD)
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glPointSize(1.0f);
		glPixelStorei(GL_PACK_ROW_LENGTH, 0);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		if (OpenGLContext.isGLVersionOrHigher(2, 1)) {
			glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
			glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
		}
	}
#endif
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glEnable(GL_SCISSOR_TEST);
	applyScissor(_clip);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	if (!_scene)
		glClear(GL_COLOR_BUFFER_BIT);

	if (_pendingBodyAtlas && _pendingBodyAtlasSize >= 65536 &&
	    (_pendingBodyAtlas != _uploadedBodyAtlas || _pendingBodyAtlasGen != _uploadedBodyAtlasGen)) {
		Common::Array<byte> atlasRgba(256 * 256 * 4, 0);
		for (int i = 0; i < 65536; ++i) {
			atlasRgba[i * 4] = _pendingBodyAtlas[i];
			atlasRgba[i * 4 + 3] = 255;
		}
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, _bodyAtlasTexture);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 256, GL_RGBA, GL_UNSIGNED_BYTE, atlasRgba.data());
		_uploadedBodyAtlas = _pendingBodyAtlas;
		_uploadedBodyAtlasGen = _pendingBodyAtlasGen;
	}
	if (_pendingBodyClut && _pendingBodyClutSize >= 16 * 256 && _pendingBodyClutGen != _uploadedBodyClutGen) {
		Common::Array<byte> clutRgba(16 * 256 * 4, 0);
		for (int i = 0; i < 16 * 256; ++i) {
			clutRgba[i * 4] = _pendingBodyClut[i];
			clutRgba[i * 4 + 3] = 255;
		}
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, _bodyClutTexture);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 16, GL_RGBA, GL_UNSIGNED_BYTE, clutRgba.data());
		glActiveTexture(GL_TEXTURE0);
		_uploadedBodyClutGen = _pendingBodyClutGen;
		_hasBodyClut = true;
	}
	return true;
}

void OpenGLShaderRenderer::applyScissor(const Common::Rect &rect) const {
	glScissor(rect.left, _target.h - rect.bottom, rect.width(), rect.height());
}

void OpenGLShaderRenderer::uploadBackground(const Common::Rect &bounds) {
	if (_scene) {
		glBindTexture(GL_TEXTURE_2D, _bgTexture);
		const int bottom = _target.h - bounds.bottom;
		glCopyTexSubImage2D(GL_TEXTURE_2D, 0, bounds.left, bottom, bounds.left, bottom, bounds.width(), bounds.height());
		return;
	}
	uploadIndices(_target, bounds);
}

void OpenGLShaderRenderer::applyMaterial(const DrawParams &params) {
	flushBatch();
	unsigned int shaderMode = 0;
	Math::Vector4d uParams(0.0f, 0.0f, 0.0f, 0.0f);
	Math::Vector4d uSphere(0.0f, 0.0f, 0.0f, 0.0f);
	Math::Vector4d uTexParams(0.0f, 0.0f, 0.0f, 0.0f);

	if (params.isSphere) {
		const float r = (float)params.sphereRadius;
		uSphere = Math::Vector4d((float)params.sphereX, (float)params.sphereY, r, 1.0f);
	}

	switch (params.mode) {
	case kMatFlat:
		shaderMode = 0;
		uParams = Math::Vector4d((float)(params.color & 0xFF), (float)(params.color & 0xFF), 0.0f, 0.0f);
		break;
	case kMatTele:
		shaderMode = 2;
		uParams = Math::Vector4d((float)(params.color & 0xFF), 0.0f, 0.0f, 0.0f);
		glBindTexture(GL_TEXTURE_2D, _teleTexture);
		break;
	case kMatCopper:
		shaderMode = 3;
		uParams = Math::Vector4d((float)(params.color & 0xF0), (float)(params.color & 0x0F), (float)params.vtop, 1.0f);
		break;
	case kMatBopper:
		shaderMode = 3;
		uParams = Math::Vector4d((float)(params.color & 0xF0), (float)(params.color & 0x0F), (float)params.vtop, 0.5f);
		break;
	case kMatMarble:
		shaderMode = 4;
		uParams = Math::Vector4d((float)(params.color & 0xFF), (float)((params.color >> 8) & 0xFF), 0.0f, 0.0f);
		break;
	case kMatTrame:
		shaderMode = 5;
		uParams = Math::Vector4d((float)(params.color & 0xFF), 0.0f, (float)params.vtop, 0.0f);
		break;
	case kMatTrans:
		shaderMode = 6;
		uParams = Math::Vector4d((float)(params.color & 0xF0), 0.0f, 0.0f, 0.0f);
		uploadBackground(params.bounds);
		break;
	case kMatShadeBox:
		shaderMode = 7;
		uParams = Math::Vector4d((float)params.color, 0.0f, 0.0f, 0.0f);
		uploadBackground(params.bounds);
		break;
	case kMatHolomap:
		shaderMode = 8;
		glBindTexture(GL_TEXTURE_2D, _holomapTexture);
		break;
	case kMatGouraud:
	case kMatDither:
	case kMatBodyTex:
		error("TwinE: expected batched material");
	}

	if (_scene && (params.mode == kMatTrans || params.mode == kMatShadeBox))
		uTexParams = Math::Vector4d(0, 0, 0, 1);
	_shader->setUniform("uMode", shaderMode);
	_shader->setUniform("uParams", uParams);
	_shader->setUniform("uSphere", uSphere);
	_shader->setUniform("uTexParams", uTexParams);
}

void OpenGLShaderRenderer::uploadAndDraw(Primitive mode, const void *vertices, int count, bool masked, uint stride) {
	static const GLenum modes[] = {GL_LINES, GL_POINTS, GL_TRIANGLES};
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);
	glBufferData(GL_ARRAY_BUFFER, count * stride, vertices, GL_STREAM_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	// Zero coverage must preserve the palette index of earlier primitives.
	if (masked) {
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glEnable(GL_BLEND);
	}
	glDrawArrays(modes[mode], 0, count);
	if (masked) {
		glDisable(GL_BLEND);
	}
}

void OpenGLShaderRenderer::flushBatch() {
	if (_batch.empty())
		return;
	if (_batchTextured) {
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, _bodyClutTexture);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, _bodyAtlasTexture);
	}
	_batchShader->setUniform("uMode", 15u);
	uploadAndDraw(_batchMode, _batch.data(), _batch.size(), _batchMasked, sizeof(BatchVertex));
	_batch.resize(0);
	_batchMasked = _batchTextured = false;
}

void OpenGLShaderRenderer::drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) {
	if (params.mode != kMatFlat && params.mode != kMatGouraud && params.mode != kMatDither && params.mode != kMatBodyTex) {
		applyMaterial(params);
		uploadAndDraw(mode, vertices, count, params.isSphere || params.mode == kMatTrame);
		return;
	}

	// Draw the missing endpoint as a one-pixel segment in the same line list.
	// This preserves the order even when differently colored lines intersect.
	if (mode == kPoints && count == 1 && !_batch.empty() && _batchMode == kLines) {
		BatchVertex point = {};
		point.vertex = vertices[0];
		_batch.push_back(point);
		point.vertex.x += point.vertex.x < _target.w - 1 ? 1 : -1;
		_batch.push_back(point);
		return;
	}

	// Rain and particles already arrive as a complete list of compact vertices.
	if (mode == kPoints) {
		applyMaterial(params);
		uploadAndDraw(mode, vertices, count);
		return;
	}

	if (mode != _batchMode || _batch.size() + count > 4096)
		flushBatch();
	_batchMode = mode;
	BatchVertex v = {};
	if (params.mode == kMatBodyTex) {
		v.mode = 9;
		v.chromaKey = params.chromaKey;
		v.useClut = _hasBodyClut && params.texRenderType != kTexturedSolid;
		v.params[0] = params.texOffset & 255;
		v.params[1] = params.texOffset >> 8;
		v.params[2] = params.repMask & 255;
		v.params[3] = params.repMask >> 8;
		_batchTextured = true;
		_batchMasked |= params.chromaKey;
	} else {
		v.mode = params.mode == kMatDither ? 1 : 0;
		if (params.isSphere) {
			v.sphere = 1;
			v.params[0] = params.sphereX;
			v.params[1] = params.sphereY;
			v.params[2] = params.sphereRadius;
			v.params[3] = params.mode == kMatFlat ? (params.color & 255) : (params.color >> 8);
			_batchMasked = true;
		}
	}
	for (int i = 0; i < count; ++i) {
		v.vertex = vertices[i];
		if (params.isSphere)
			v.vertex.value = params.color & 255;
		_batch.push_back(v);
	}
}

void OpenGLShaderRenderer::drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) {
	_scratchVerts.resize(0);
	_scratchVerts.reserve(count * 6);
	for (int i = 0; i < count; ++i) {
		const Trapezoid &t = traps[i];
		const float xL0 = t.xL0 + 0.5f;
		const float xR0 = t.xR0 + 0.5f;
		const float xL1 = t.xL1 + 0.5f;
		const float xR1 = t.xR1 + 0.5f;
		const float y0 = t.y0 + 0.5f;
		const float y1 = t.y1 + 0.5f;
		const Vertex vTL = {xL0, y0, 0.0f, xL0, xR0};
		const Vertex vTR = {xR0, y0, 0.0f, xL0, xR0};
		const Vertex vBR = {xR1, y1, 0.0f, xL1, xR1};
		const Vertex vBL = {xL1, y1, 0.0f, xL1, xR1};
		_scratchVerts.push_back(vTL);
		_scratchVerts.push_back(vTR);
		_scratchVerts.push_back(vBR);
		_scratchVerts.push_back(vTL);
		_scratchVerts.push_back(vBR);
		_scratchVerts.push_back(vBL);
	}
	applyMaterial(params);
	uploadAndDraw(kTriangles, _scratchVerts.data(), (int)_scratchVerts.size());
}

void OpenGLShaderRenderer::drawSpherePrimitive(const DrawParams &params) {
	const float l = (float)(params.sphereX - params.sphereRadius);
	const float t = (float)(params.sphereY - params.sphereRadius);
	const float r = (float)(params.sphereX + params.sphereRadius + 1);
	const float b = (float)(params.sphereY + params.sphereRadius + 1);
	const Vertex quad[6] = {
		{l, t, 0.0f, 0.0f, 0.0f},
		{r, t, 0.0f, 0.0f, 0.0f},
		{r, b, 0.0f, 0.0f, 0.0f},
		{l, t, 0.0f, 0.0f, 0.0f},
		{r, b, 0.0f, 0.0f, 0.0f},
		{l, b, 0.0f, 0.0f, 0.0f}
	};
	drawPrimitive(kTriangles, quad, 6, params);
}

void OpenGLShaderRenderer::uploadIndices(const Graphics::ManagedSurface &surface, const Common::Rect &area) {
	assert(surface.format.isCLUT8());
	if (!_indexTexture) {
		glGenTextures(1, &_indexTexture);
		configureTexture(_indexTexture, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, surface.w, surface.h, 0, GL_ALPHA, GL_UNSIGNED_BYTE, nullptr);
	}
	glBindTexture(GL_TEXTURE_2D, _indexTexture);
	const void *pixels = surface.getBasePtr(area.left, area.top);
	if (surface.pitch != area.width()) {
		_pixels.resize(area.width() * area.height());
		for (int y = 0; y < area.height(); ++y)
			memcpy(_pixels.data() + y * area.width(), surface.getBasePtr(area.left, area.top + y), area.width());
		pixels = _pixels.data();
	}
	glTexSubImage2D(GL_TEXTURE_2D, 0, area.left, area.top, area.width(), area.height(), GL_ALPHA, GL_UNSIGNED_BYTE, pixels);
}

void OpenGLShaderRenderer::drawScreenQuad(bool flip) {
	const float w = _target.w, h = _target.h;
	const float top = flip ? 1.0f : 0.0f;
	const float bottom = 1.0f - top;
	const Vertex quad[] = {
		{0, 0, 0, 0, top}, {w, 0, 0, 1, top}, {w, h, 0, 1, bottom},
		{0, 0, 0, 0, top}, {w, h, 0, 1, bottom}, {0, h, 0, 0, bottom}
	};
	_shader->setUniform("uSphere", Math::Vector4d(0, 0, 0, 0));
	uploadAndDraw(kTriangles, quad, ARRAYSIZE(quad));
}

void OpenGLShaderRenderer::uploadSurface(GLuint texture, const Graphics::ManagedSurface &surface) {
	uploadIndices(surface, surface.getBounds());
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
	_shader->setUniform("uMode", 12u);
	drawScreenQuad(false);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _colorTexture, 0);
}

void OpenGLShaderRenderer::drawTranslucent(GLuint texture, const Vertex *vertices, const Common::Rect &area, const byte *table, uint32 generation) {
	glActiveTexture(GL_TEXTURE2);
	GLint previous;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
	uploadBackground(area);
	glActiveTexture(GL_TEXTURE1);
	bindTranslucencyTable(table, generation);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture);
	_shader->setUniform("uMode", 14u);
	_shader->setUniform("uSphere", Math::Vector4d(0, 0, 0, 0));
	uploadAndDraw(kTriangles, vertices, 6, true);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, previous);
	glActiveTexture(GL_TEXTURE0);
}

void OpenGLShaderRenderer::drawTexture(GLuint texture, const Vertex *vertices, int count, bool masked) {
	glBindTexture(GL_TEXTURE_2D, texture);
	_shader->setUniform("uMode", masked ? 10u : 8u);
	_shader->setUniform("uSphere", Math::Vector4d(0, 0, 0, 0));
	uploadAndDraw(kTriangles, vertices, count, masked);
}

bool OpenGLShaderRenderer::presentScene() {
	if (!_palette) {
		// The event recorder captures the 2D screen via OSystem::lockScreen().
		if (_scene && !_dirty.isEmpty()) {
			beginDraw(_target.getBounds());
			readback(_dirty);
			_target.addDirtyRect(_dirty);
			_dirty = Common::Rect();
			endDraw();
		}
		return false;
	}
	beginDraw(_target.getBounds());
	glBindFramebuffer(GL_FRAMEBUFFER, _prevDrawFramebuffer);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, _paletteTexture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGB, GL_UNSIGNED_BYTE, _palette);
	glActiveTexture(GL_TEXTURE0);
	if (_scene)
		glBindTexture(GL_TEXTURE_2D, _colorTexture);
	else
		uploadIndices(_target, _target.getBounds());
	_shader->setUniform("uMode", _scene ? 11u : 13u);
	drawScreenQuad(_scene);
	endDraw();
	g_system->presentBuffer();
	_dirty = Common::Rect();
	return true;
}

void OpenGLShaderRenderer::syncBuffers(bool workOnly) {
	if (!_scene)
		return;
	const Common::Rect full = _target.getBounds();
	beginDraw(full);
	if (!workOnly) {
		readback(full);
		_target.addDirtyRect(full);
		_dirty = Common::Rect();
	}
	_pixels.resize(full.width() * full.height() * 4);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _workTexture, 0);
	glReadPixels(0, 0, full.width(), full.height(), GL_RGBA, GL_UNSIGNED_BYTE, _pixels.data());
	for (int y = 0; y < full.height(); ++y) {
		byte *dst = (byte *)_work->getBasePtr(0, y);
		const byte *src = _pixels.data() + (full.height() - y - 1) * full.width() * 4;
		for (int x = 0; x < full.width(); ++x)
			dst[x] = src[4 * x];
	}
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _colorTexture, 0);
	endDraw();
	if (!workOnly)
		_scene = false;
}

void OpenGLShaderRenderer::readback(const Common::Rect &bounds) {
	flushBatch();
	const int pitch = bounds.width() * 4;
	_pixels.resize(pitch * bounds.height());
	glReadPixels(bounds.left, _target.h - bounds.bottom, bounds.width(), bounds.height(), GL_RGBA, GL_UNSIGNED_BYTE, _pixels.data());
	for (int y = bounds.top; y < bounds.bottom; ++y) {
		copyIndexedRow(_pixels.data() + (bounds.bottom - 1 - y) * pitch, bounds.left, y, bounds.width());
	}

	if (!_scene) {
		applyScissor(bounds);
		glClear(GL_COLOR_BUFFER_BIT);
		applyScissor(_clip);
	}
}

void OpenGLShaderRenderer::endDraw() {
	flushBatch();
	_shader->unbind();
	restoreState();
}

void OpenGLShaderRenderer::setHolomapTexture(const byte *rgba) {
	glBindTexture(GL_TEXTURE_2D, _holomapTexture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kHolomapTextureSize, kHolomapTextureSize, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

void OpenGLShaderRenderer::setBodyTextureData(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) {
	_pendingBodyAtlas = atlas;
	_pendingBodyAtlasSize = atlasSize;
	_pendingBodyAtlasGen = atlasGeneration;
	_pendingBodyClut = clut;
	_pendingBodyClutSize = clutSize;
	_pendingBodyClutGen = clutGeneration;
}

} // namespace TwinE

#endif
