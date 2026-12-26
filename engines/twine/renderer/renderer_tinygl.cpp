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
#include "math/utils.h"

namespace TwinE {

namespace {

void configureTinyGLTexture(TGLuint texture, TGLenum wrapMode) {
	tglBindTexture(TGL_TEXTURE_2D, texture);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MIN_FILTER, TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_MAG_FILTER, TGL_NEAREST);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_S, wrapMode);
	tglTexParameteri(TGL_TEXTURE_2D, TGL_TEXTURE_WRAP_T, wrapMode);
}

} // namespace

TinyGLRenderer::TinyGLRenderer(Graphics::ManagedSurface &target) : IndexedGLRenderer(target) {
	_context = TinyGL::createContext(target.w, target.h, Graphics::PixelFormat::createFormatRGBA32(), kHolomapTextureSize, false, false);
	TinyGL::setContext(_context);
	TinyGL::getSurfaceRef(_canvas);

	tglViewport(0, 0, target.w, target.h);
	tglMatrixMode(TGL_PROJECTION);
	tglLoadIdentity();
	tglOrthof(0, target.w, target.h, 0, -1, 1);
	tglMatrixMode(TGL_MODELVIEW);
	tglLoadIdentity();
	// Primitives arrive in TwinE's painter order.
	tglDisable(TGL_DEPTH_TEST);
	tglDepthMask(TGL_FALSE);
	tglEnable(TGL_SCISSOR_TEST);

	createEffectTextures();
}

TinyGLRenderer::~TinyGLRenderer() {
	TinyGL::setContext(_context);
	if (_holomapTexture) {
		tglDeleteTextures(1, &_holomapTexture);
	}
	if (_teleTexture) {
		tglDeleteTextures(1, &_teleTexture);
	}
	if (_copperTexture) {
		tglDeleteTextures(1, &_copperTexture);
	}
	if (_bayerTexture) {
		tglDeleteTextures(1, &_bayerTexture);
	}
	clearBodyTileCache();
	TinyGL::destroyContext(_context);
}

void TinyGLRenderer::clearBodyTileCache() {
	if (_bodyTileCache.empty()) {
		return;
	}
	TinyGL::setContext(_context);
	for (Common::HashMap<uint64, TGLuint>::iterator it = _bodyTileCache.begin(); it != _bodyTileCache.end(); ++it) {
		TGLuint tex = it->_value;
		if (tex) {
			tglDeleteTextures(1, &tex);
		}
	}
	_bodyTileCache.clear();
}

TGLuint TinyGLRenderer::getBodyTileTexture(uint16 texOffset, uint16 repMask, uint8 lightRow) {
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

	TGLuint tex = 0;
	tglGenTextures(1, &tex);
	configureTinyGLTexture(tex, TGL_REPEAT);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, 256, 256, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, rgba.data());
	_bodyTileCache.setVal(key, tex);
	return tex;
}

void TinyGLRenderer::createEffectTextures() {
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
	tglGenTextures(1, &_teleTexture);
	configureTinyGLTexture(_teleTexture, TGL_REPEAT);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, 256, 256, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, tele.data());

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
	tglGenTextures(1, &_copperTexture);
	configureTinyGLTexture(_copperTexture, TGL_CLAMP_TO_EDGE);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, 4, 256, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, copper.data());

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
	tglGenTextures(1, &_bayerTexture);
	configureTinyGLTexture(_bayerTexture, TGL_REPEAT);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, 256, 256, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, bayer.data());

	for (int row = 0; row < 32; ++row) {
		const byte evenByte = (row & 1) ? 0x55 : 0xAA;
		const byte oddByte = (row & 1) ? 0xAA : 0x55;
		for (int col = 0; col < 4; ++col) {
			_trameMaskEven[row * 4 + col] = evenByte;
			_trameMaskOdd[row * 4 + col] = oddByte;
		}
	}
}

void TinyGLRenderer::applyClipScissor(const Common::Rect &rect) const {
	tglScissor(rect.left, _canvas.h - rect.bottom, rect.width(), rect.height());
}

bool TinyGLRenderer::beginDraw(const Common::Rect &clip) {
	TinyGL::setContext(_context);
	_clip = clip;
	applyClipScissor(_clip);
	return true;
}

void TinyGLRenderer::drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) {
	static const TGLenum modes[] = {TGL_LINES, TGL_POINTS, TGL_TRIANGLES};
	const TGLenum tglMode = modes[mode];

	switch (params.mode) {
	case kMatFlat:
	case kMatGouraud:
		tglDisable(TGL_TEXTURE_2D);
		tglBegin(tglMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			tglColor4f(v.value / 255.0f, 0.0f, 0.0f, 1.0f);
			tglVertex2f(v.x, v.y);
		}
		tglEnd();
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
			tglBindTexture(TGL_TEXTURE_2D, _bayerTexture);
			tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_ADD);
			tglEnable(TGL_TEXTURE_2D);
			tglBegin(tglMode);
			for (int i = 0; i < count; ++i) {
				const Vertex &v = vertices[i];
				const float g = CLIP((v.value - minVal) * 16.0f, 0.0f, 240.0f);
				tglColor4f(minVal / 255.0f, g / 255.0f, 85.0f / 255.0f, 1.0f);
				tglTexCoord2f(v.x / 256.0f, v.y / 256.0f);
				tglVertex2f(v.x, v.y);
			}
			tglEnd();
			tglDisable(TGL_TEXTURE_2D);
		} else {
			tglDisable(TGL_TEXTURE_2D);
			tglBegin(tglMode);
			for (int i = 0; i < count; ++i) {
				const Vertex &v = vertices[i];
				tglColor4f(v.value / 255.0f, 0.0f, 0.0f, 1.0f);
				tglVertex2f(v.x, v.y);
			}
			tglEnd();
		}
		break;
	}

	case kMatTele: {
		const float r = (params.color & 0xFF) / 255.0f;
		tglBindTexture(TGL_TEXTURE_2D, _teleTexture);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_ADD);
		tglEnable(TGL_TEXTURE_2D);
		tglBegin(tglMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			tglColor4f(r, 0.0f, 0.0f, 1.0f);
			tglTexCoord2f(v.x / 256.0f, v.y / 256.0f);
			tglVertex2f(v.x, v.y);
		}
		tglEnd();
		tglDisable(TGL_TEXTURE_2D);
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

		tglBindTexture(TGL_TEXTURE_2D, _copperTexture);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_ADD);
		tglEnable(TGL_TEXTURE_2D);

		int bandIdx = 0;
		for (int bandTop = yStart; bandTop < yEnd; bandTop += bandRows, ++bandIdx) {
			const int bandBottom = MIN(bandTop + bandRows, yEnd);
			if (yEnd - yStart > bandRows) {
				applyClipScissor(Common::Rect(params.bounds.left, bandTop, params.bounds.right, bandBottom));
			}
			const float bandShift = bandIdx * 217.0f;
			tglBegin(tglMode);
			for (int i = 0; i < count; ++i) {
				const Vertex &v = vertices[i];
				const float tv = (c0 + (v.y - params.vtop) * scale - bandShift) / 256.0f;
				tglColor4f(baseBank, 0.0f, 0.0f, 1.0f);
				tglTexCoord2f(0.5f, tv);
				tglVertex2f(v.x, v.y);
			}
			tglEnd();
		}
		if (yEnd - yStart > bandRows) {
			applyClipScissor(_clip);
		}
		tglDisable(TGL_TEXTURE_2D);
		break;
	}

	case kMatTrame: {
		const float r = (params.color & 0xFF) / 255.0f;
		tglDisable(TGL_TEXTURE_2D);
		tglPolygonStipple((params.vtop & 1) ? _trameMaskOdd : _trameMaskEven);
		tglEnable(TGL_POLYGON_STIPPLE);
		tglBegin(tglMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			tglColor4f(r, 0.0f, 0.0f, 1.0f);
			tglVertex2f(v.x, v.y);
		}
		tglEnd();
		tglDisable(TGL_POLYGON_STIPPLE);
		break;
	}

	case kMatTrans: {
		const float r = (params.color & 0xF0) / 255.0f;
		tglDisable(TGL_TEXTURE_2D);
		tglBegin(tglMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			tglColor4f(r, 0.0f, 1.0f, 1.0f);
			tglVertex2f(v.x, v.y);
		}
		tglEnd();
		break;
	}

	case kMatShadeBox: {
		const float g = (params.color & 0x0F) / 255.0f;
		tglDisable(TGL_TEXTURE_2D);
		tglBegin(tglMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			tglColor4f(0.0f, g, 170.0f / 255.0f, 1.0f);
			tglVertex2f(v.x, v.y);
		}
		tglEnd();
		break;
	}

	case kMatHolomap:
		tglBindTexture(TGL_TEXTURE_2D, _holomapTexture);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_REPLACE);
		tglEnable(TGL_TEXTURE_2D);
		tglBegin(tglMode);
		for (int i = 0; i < count; ++i) {
			const Vertex &v = vertices[i];
			tglColor4f(1.0f, 1.0f, 0.0f, 1.0f);
			tglTexCoord2f(v.u, v.v);
			tglVertex2f(v.x, v.y);
		}
		tglEnd();
		tglDisable(TGL_TEXTURE_2D);
		break;

	case kMatBodyTex: {
		if (!_bodyAtlas) {
			break;
		}
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_REPLACE);
		tglEnable(TGL_TEXTURE_2D);
		if (params.chromaKey) {
			tglAlphaFunc(TGL_GREATER, 0.75f);
			tglEnable(TGL_ALPHA_TEST);
		}
		for (int t = 0; t + 2 < count; t += 3) {
			uint8 lightRow = 255;
			if (params.texRenderType == kTexturedFlat && _bodyClut) {
				lightRow = (uint8)CLIP<int>(params.flatLight, 0, 15);
			} else if (params.texRenderType == kTexturedGouraud && _bodyClut) {
				const float avg = (vertices[t].value + vertices[t + 1].value + vertices[t + 2].value) / 3.0f;
				lightRow = (uint8)CLIP<int>((int)(avg + 0.5f), 0, 15);
			}
			const TGLuint tex = getBodyTileTexture(params.texOffset, params.repMask, lightRow);
			tglBindTexture(TGL_TEXTURE_2D, tex);
			tglBegin(TGL_TRIANGLES);
			for (int k = 0; k < 3; ++k) {
				const Vertex &v = vertices[t + k];
				tglTexCoord2f(v.u / 256.0f, v.v / 256.0f);
				tglVertex2f(v.x, v.y);
			}
			tglEnd();
		}
		if (params.chromaKey) {
			tglDisable(TGL_ALPHA_TEST);
		}
		tglDisable(TGL_TEXTURE_2D);
		break;
	}

	case kMatMarble:
		break;
	}
}

void TinyGLRenderer::drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) {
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

void TinyGLRenderer::drawSpherePrimitive(const DrawParams &params) {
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

void TinyGLRenderer::readback(const Common::Rect &bounds) {
	TinyGL::presentBuffer();
	for (int y = bounds.top; y < bounds.bottom; ++y) {
		byte *src = (byte *)_canvas.getBasePtr(bounds.left, y);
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
	configureTinyGLTexture(_holomapTexture, TGL_CLAMP_TO_EDGE);
	tglTexImage2D(TGL_TEXTURE_2D, 0, TGL_RGBA, kHolomapTextureSize, kHolomapTextureSize, 0, TGL_RGBA, TGL_UNSIGNED_BYTE, rgba);
}

void TinyGLRenderer::setBodyTextureData(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) {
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
