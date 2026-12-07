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

#ifdef USE_OPENGL_SHADERS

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
	nullptr
};

const char *const kVertexShader =
	"uniform vec2 uViewport;\n"
	"in vec2 aPos;\n"
	"in float aValue;\n"
	"in vec2 aTexCoord;\n"
	"out vec2 vScreenPos;\n"
	"out float vValue;\n"
	"out vec2 vTexCoord;\n"
	"void main() {\n"
	"	vScreenPos = aPos;\n"
	"	vValue = aValue;\n"
	"	vTexCoord = aTexCoord;\n"
	"	vec2 ndc = vec2((aPos.x / uViewport.x) * 2.0 - 1.0, 1.0 - (aPos.y / uViewport.y) * 2.0);\n"
	"	gl_Position = vec4(ndc, 0.0, 1.0);\n"
	"#ifdef GL_ES\n"
	"	gl_PointSize = 1.0;\n"
	"#endif\n"
	"}\n";

const char *const kFragmentShader =
	"OUTPUT\n"
	"uniform int uMode;\n"
	"uniform vec2 uViewport;\n"
	"uniform vec4 uParams;\n"
	"uniform vec4 uSphere;\n"
	"uniform vec4 uTexParams;\n"
	"uniform sampler2D uTex;\n"
	"uniform sampler2D uClut;\n"
	"in vec2 vScreenPos;\n"
	"in float vValue;\n"
	"in vec2 vTexCoord;\n"
	"void main() {\n"
	"	vec2 fragPos = floor(vScreenPos);\n"
	"	float val = vValue;\n"
	"	float sphereT = 0.5;\n"
	"	if (uSphere.w > 0.5) {\n"
	"		vec2 d = fragPos - uSphere.xy;\n"
	"		if (dot(d, d) > uSphere.z) {\n"
	"			discard;\n"
	"		}\n"
	"		float hw = max(0.5, sqrt(max(0.0, uSphere.z - 0.25 - d.y * d.y)));\n"
	"		sphereT = clamp(0.5 + d.x / (2.0 * hw), 0.0, 1.0);\n"
	"		val = mix(uParams.x, uParams.y, sphereT);\n"
	"	}\n"
	"	float idx = 0.0;\n"
	"	if (uMode == 0) {\n"
	"		idx = floor(val + 0.001);\n"
	"	} else if (uMode == 1) {\n"
	"		float x0 = mod(fragPos.x, 2.0);\n"
	"		float y0 = mod(fragPos.y, 2.0);\n"
	"		float x1 = floor(mod(fragPos.x, 4.0) * 0.5);\n"
	"		float y1 = floor(mod(fragPos.y, 4.0) * 0.5);\n"
	"		float bayer = 8.0 * abs(x0 - y0) + 4.0 * y0 + 2.0 * abs(x1 - y1) + x1;\n"
	"		float threshold = (bayer + 0.5) / 16.0;\n"
	"		float baseIdx = floor(val + 0.001);\n"
	"		float fracVal = val - baseIdx;\n"
	"		float shade = mod(baseIdx, 16.0);\n"
	"		float stepUp = (fracVal > threshold && shade < 14.5) ? 1.0 : 0.0;\n"
	"		idx = baseIdx + stepUp;\n"
	"	} else if (uMode == 2) {\n"
	"		vec2 teleUV = (fragPos + 0.5) / 256.0;\n"
	"		float offset = floor(texture(uTex, teleUV).r * 255.0 + 0.5);\n"
	"		idx = uParams.x + offset;\n"
	"	} else if (uMode == 3) {\n"
	"		float dy = max(0.0, fragPos.y - uParams.z);\n"
	"		float stepVal = floor(dy * uParams.w);\n"
	"		float pos = mod(uParams.y + stepVal, 31.0);\n"
	"		float shade = (pos < 16.0) ? pos : (31.0 - pos);\n"
	"		idx = uParams.x + shade;\n"
	"	} else if (uMode == 4) {\n"
	"		float t = (uSphere.w > 0.5) ? sphereT : clamp((vScreenPos.x - vTexCoord.x) / max(1.0, vTexCoord.y - vTexCoord.x), 0.0, 1.0);\n"
	"		idx = floor(mix(uParams.x, uParams.y, t) + 0.001);\n"
	"	} else if (uMode == 5) {\n"
	"		if (mod(fragPos.x + fragPos.y - uParams.z, 2.0) < 0.5) {\n"
	"			discard;\n"
	"		}\n"
	"		idx = uParams.x;\n"
	"	} else if (uMode == 6) {\n"
	"		vec2 bgUV = (fragPos + 0.5) / uViewport;\n"
	"		float dstIdx = floor(texture(uTex, bgUV).r * 255.0 + 0.5);\n"
	"		idx = uParams.x + mod(dstIdx, 16.0);\n"
	"	} else if (uMode == 7) {\n"
	"		vec2 bgUV = (fragPos + 0.5) / uViewport;\n"
	"		float dstIdx = floor(texture(uTex, bgUV).r * 255.0 + 0.5);\n"
	"		float bank = floor(dstIdx / 16.0) * 16.0;\n"
	"		float low = max(0.0, (dstIdx - bank) - uParams.x);\n"
	"		idx = bank + low;\n"
	"	} else if (uMode == 9) {\n"
	"		float tu = floor(mod(vTexCoord.x, uParams.z + 1.0));\n"
	"		float tv = floor(mod(vTexCoord.y, uParams.w + 1.0));\n"
	"		float lin = mod(uParams.y * 256.0 + uParams.x + tv * 256.0 + tu, 65536.0);\n"
	"		vec2 atlasUV = vec2((mod(lin, 256.0) + 0.5) / 256.0, (floor(lin / 256.0) + 0.5) / 256.0);\n"
	"		float texel = floor(texture(uTex, atlasUV).r * 255.0 + 0.5);\n"
	"		if (uTexParams.y > 0.5 && texel < 0.5) {\n"
	"			discard;\n"
	"		}\n"
	"		if (uTexParams.x > 0.5 && uTexParams.w > 0.5) {\n"
	"			float lightRow = clamp(floor(((uTexParams.x > 1.5) ? val : uTexParams.z) + 0.5), 0.0, 15.0);\n"
	"			idx = floor(texture(uClut, vec2((texel + 0.5) / 256.0, (lightRow + 0.5) / 16.0)).r * 255.0 + 0.5);\n"
	"		} else {\n"
	"			idx = texel;\n"
	"		}\n"
	"	} else {\n"
	"		idx = floor(texture(uTex, vTexCoord).r * 255.0 + 0.5);\n"
	"	}\n"
	"	outColor = vec4(clamp(idx, 0.0, 255.0) / 255.0, 0.0, 0.0, 1.0);\n"
	"}\n";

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
	return OpenGLContext.enginesShadersSupported && OpenGLContext.framebufferObjectSupported;
}

void OpenGLRenderer::destroyResources() {
	if (OpenGLContext.type != OpenGL::kContextNone) {
		delete _shader;
		if (_vbo) {
			OpenGL::Shader::freeBuffer(_vbo);
		}
		if (_framebuffer) {
			glDeleteFramebuffers(1, &_framebuffer);
		}
		if (_colorTexture) {
			glDeleteTextures(1, &_colorTexture);
		}
		if (_bgTexture) {
			glDeleteTextures(1, &_bgTexture);
		}
		if (_teleTexture) {
			glDeleteTextures(1, &_teleTexture);
		}
		if (_holomapTexture) {
			glDeleteTextures(1, &_holomapTexture);
		}
		if (_bodyAtlasTexture) {
			glDeleteTextures(1, &_bodyAtlasTexture);
		}
		if (_bodyClutTexture) {
			glDeleteTextures(1, &_bodyClutTexture);
		}
	} else {
		delete _shader;
	}
	_shader = nullptr;
	_vbo = 0;
	_framebuffer = 0;
	_colorTexture = 0;
	_bgTexture = 0;
	_teleTexture = 0;
	_holomapTexture = 0;
	_bodyAtlasTexture = 0;
	_bodyClutTexture = 0;
	_uploadedBodyAtlas = nullptr;
	_uploadedBodyClutGen = 0;
	_hasBodyClut = false;
	_initialized = false;
}

bool OpenGLRenderer::ensureResources() {
	if (_initialized) {
		return true;
	}
	if (_initFailed) {
		return false;
	}

	_shader = new OpenGL::Shader();
	if (!_shader->loadFromStrings("twine", kVertexShader, kFragmentShader, kShaderAttributes, 120)) {
		warning("TwinE: failed to compile OpenGL shader: %s", _shader->getError().c_str());
		delete _shader;
		_shader = nullptr;
		_initFailed = true;
		return false;
	}

	_vbo = OpenGL::Shader::createBuffer(GL_ARRAY_BUFFER, 0, nullptr, GL_STREAM_DRAW);
	_shader->enableVertexAttribute("aPos", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, x));
	_shader->enableVertexAttribute("aValue", _vbo, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, value));
	_shader->enableVertexAttribute("aTexCoord", _vbo, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, u));

	glGenTextures(1, &_colorTexture);
	configureTexture(_colorTexture, GL_CLAMP_TO_EDGE);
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
	glGetBooleanv(GL_COLOR_WRITEMASK, _prevColorMask);
	glGetFloatv(GL_COLOR_CLEAR_VALUE, _prevClearColor);
	glGetIntegerv(GL_CURRENT_PROGRAM, &_prevProgram);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &_prevActiveTexture);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &_prevTexture2D);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &_prevArrayBuffer);
	glGetIntegerv(GL_PACK_ALIGNMENT, &_prevPackAlignment);
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &_prevUnpackAlignment);
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glGetIntegerv(GL_PACK_ROW_LENGTH, &_prevPackRowLength);
		glGetIntegerv(GL_UNPACK_ROW_LENGTH, &_prevUnpackRowLength);
		glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &_prevPackBuffer);
		glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &_prevUnpackBuffer);
	}
}

void OpenGLRenderer::restoreState() {
	_shader->unbind();
	glUseProgram(_prevProgram);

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

	glColorMask(_prevColorMask[0], _prevColorMask[1], _prevColorMask[2], _prevColorMask[3]);
	glClearColor(_prevClearColor[0], _prevClearColor[1], _prevClearColor[2], _prevClearColor[3]);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, _prevTexture2D);
	glActiveTexture(_prevActiveTexture);
	glBindBuffer(GL_ARRAY_BUFFER, _prevArrayBuffer);
	glPixelStorei(GL_PACK_ALIGNMENT, _prevPackAlignment);
	glPixelStorei(GL_UNPACK_ALIGNMENT, _prevUnpackAlignment);
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glPixelStorei(GL_PACK_ROW_LENGTH, _prevPackRowLength);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, _prevUnpackRowLength);
		glBindBuffer(GL_PIXEL_PACK_BUFFER, _prevPackBuffer);
		glBindBuffer(GL_PIXEL_UNPACK_BUFFER, _prevUnpackBuffer);
	}
}

bool OpenGLRenderer::beginDraw(const Common::Rect &clip) {
	if (!isAvailable() || _target.w > OpenGLContext.maxTextureSize || _target.h > OpenGLContext.maxTextureSize) {
		return false;
	}

	saveState();
	if (!ensureResources()) {
		restoreState();
		return false;
	}

	_clip = clip;
	glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
	glViewport(0, 0, _target.w, _target.h);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DITHER);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glLineWidth(1.0f);
		glPointSize(1.0f);
		glPixelStorei(GL_PACK_ROW_LENGTH, 0);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
		glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
	}
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glEnable(GL_SCISSOR_TEST);
	applyScissor(_clip);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	_shader->use(true);
	_shader->setUniform("uViewport", Math::Vector2d((float)_target.w, (float)_target.h));
	_shader->setUniform("uTex", 0u);
	_shader->setUniform("uClut", 1u);

	if (_pendingBodyAtlas && _pendingBodyAtlasSize >= 65536 && _pendingBodyAtlas != _uploadedBodyAtlas) {
		Common::Array<byte> atlasRgba(256 * 256 * 4, 0);
		for (int i = 0; i < 65536; ++i) {
			atlasRgba[i * 4] = _pendingBodyAtlas[i];
			atlasRgba[i * 4 + 3] = 255;
		}
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, _bodyAtlasTexture);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 256, GL_RGBA, GL_UNSIGNED_BYTE, atlasRgba.data());
		_uploadedBodyAtlas = _pendingBodyAtlas;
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

void OpenGLRenderer::applyScissor(const Common::Rect &rect) const {
	glScissor(rect.left, _target.h - rect.bottom, rect.width(), rect.height());
}

void OpenGLRenderer::uploadBackground(const Common::Rect &bounds) {
	const int w = bounds.width();
	const int h = bounds.height();
	_bgPixels.resize(w * h * 4);
	for (int row = 0; row < h; ++row) {
		const byte *src = (const byte *)_target.getBasePtr(bounds.left, bounds.top + row);
		byte *dst = _bgPixels.data() + row * w * 4;
		for (int col = 0; col < w; ++col, dst += 4) {
			dst[0] = src[col];
			dst[1] = 0;
			dst[2] = 0;
			dst[3] = 255;
		}
	}
	glBindTexture(GL_TEXTURE_2D, _bgTexture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, bounds.left, bounds.top, w, h, GL_RGBA, GL_UNSIGNED_BYTE, _bgPixels.data());
}

void OpenGLRenderer::applyMaterial(const DrawParams &params) {
	unsigned int shaderMode = 0;
	Math::Vector4d uParams(0.0f, 0.0f, 0.0f, 0.0f);
	Math::Vector4d uSphere(0.0f, 0.0f, 0.0f, 0.0f);
	Math::Vector4d uTexParams(0.0f, 0.0f, 0.0f, 0.0f);

	if (params.isSphere) {
		const float r = (float)params.sphereRadius;
		uSphere = Math::Vector4d((float)params.sphereX, (float)params.sphereY, r * r + 0.25f, 1.0f);
	}

	switch (params.mode) {
	case kMatFlat:
		shaderMode = 0;
		uParams = Math::Vector4d((float)(params.color & 0xFF), (float)(params.color & 0xFF), 0.0f, 0.0f);
		break;
	case kMatGouraud:
		shaderMode = 0;
		uParams = Math::Vector4d((float)(params.color & 0xFF), (float)((params.color >> 8) & 0xFF), 0.0f, 0.0f);
		break;
	case kMatDither:
		shaderMode = 1;
		uParams = Math::Vector4d((float)(params.color & 0xFF), (float)((params.color >> 8) & 0xFF), 0.0f, 0.0f);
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
	case kMatBodyTex:
		shaderMode = 9;
		uParams = Math::Vector4d((float)(params.texOffset & 0xFF), (float)((params.texOffset >> 8) & 0xFF),
		                         (float)(params.repMask & 0xFF), (float)((params.repMask >> 8) & 0xFF));
		uTexParams = Math::Vector4d((float)params.texRenderType, params.chromaKey ? 1.0f : 0.0f,
		                            (float)params.flatLight, _hasBodyClut ? 1.0f : 0.0f);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, _bodyClutTexture);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, _bodyAtlasTexture);
		break;
	}

	_shader->setUniform("uMode", shaderMode);
	_shader->setUniform("uParams", uParams);
	_shader->setUniform("uSphere", uSphere);
	_shader->setUniform("uTexParams", uTexParams);
}

void OpenGLRenderer::uploadAndDraw(Primitive mode, const Vertex *vertices, int count) {
	static const GLenum modes[] = {GL_LINES, GL_POINTS, GL_TRIANGLES};
	glBindBuffer(GL_ARRAY_BUFFER, _vbo);
	glBufferData(GL_ARRAY_BUFFER, count * sizeof(Vertex), vertices, GL_STREAM_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glDrawArrays(modes[mode], 0, count);
}

void OpenGLRenderer::drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) {
	applyMaterial(params);
	uploadAndDraw(mode, vertices, count);
}

void OpenGLRenderer::drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) {
	_scratchVerts.clear();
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

void OpenGLRenderer::drawSpherePrimitive(const DrawParams &params) {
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
	applyMaterial(params);
	uploadAndDraw(kTriangles, quad, 6);
}

void OpenGLRenderer::readback(const Common::Rect &bounds) {
	const int pitch = bounds.width() * 4;
	_pixels.resize(pitch * bounds.height());
	glReadPixels(bounds.left, _target.h - bounds.bottom, bounds.width(), bounds.height(), GL_RGBA, GL_UNSIGNED_BYTE, _pixels.data());
	for (int y = bounds.top; y < bounds.bottom; ++y) {
		copyIndexedRow(_pixels.data() + (bounds.bottom - 1 - y) * pitch, bounds.left, y, bounds.width());
	}
	applyScissor(bounds);
	glClear(GL_COLOR_BUFFER_BIT);
	applyScissor(_clip);
}

void OpenGLRenderer::endDraw() {
	restoreState();
}

void OpenGLRenderer::setHolomapTexture(const byte *rgba) {
	glBindTexture(GL_TEXTURE_2D, _holomapTexture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kHolomapTextureSize, kHolomapTextureSize, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

void OpenGLRenderer::setBodyTextureData(const byte *atlas, uint32 atlasSize, const byte *clut, uint32 clutSize, uint32 clutGeneration) {
	_pendingBodyAtlas = atlas;
	_pendingBodyAtlasSize = atlasSize;
	_pendingBodyClut = clut;
	_pendingBodyClutSize = clutSize;
	_pendingBodyClutGen = clutGeneration;
}

} // namespace TwinE

#endif
