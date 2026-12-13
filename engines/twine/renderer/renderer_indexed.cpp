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

#include "twine/renderer/renderer_indexed.h"
#include "common/algorithm.h"
#include "common/textconsole.h"
#include "graphics/managed_surface.h"
#include "math/utils.h"

namespace TwinE {

IndexedGLRenderer::IndexedGLRenderer(Graphics::ManagedSurface &target) : _target(target) {}

void IndexedGLRenderer::begin(const Common::Rect &clip) {
	assert(!_active && (_scene || _dirty.isEmpty()));
	if (!clip.isValidRect()) {
		_clip = Common::Rect();
		_active = false;
		return;
	}
	_clip = clip;
	++_clip.right;
	++_clip.bottom;
	_clip.clip(_target.w, _target.h);
	_active = !_clip.isEmpty() && beginDraw(_clip);
}

bool IndexedGLRenderer::computeClippedBounds(int left, int top, int right, int bottom, Common::Rect &bounds) const {
	left = MAX<int>(left, _clip.left);
	top = MAX<int>(top, _clip.top);
	right = MIN<int>(right + 1, _clip.right);
	bottom = MIN<int>(bottom + 1, _clip.bottom);
	if (left >= right || top >= bottom) {
		return false;
	}
	bounds = Common::Rect(left, top, right, bottom);
	return true;
}

void IndexedGLRenderer::extendDirty(const Common::Rect &bounds) {
	if (_dirty.isEmpty()) {
		_dirty = bounds;
	} else {
		_dirty.extend(bounds);
	}
}

static bool isConvex(const ComputedVertex *vertices, int count) {
	int direction = 0;
	for (int i = 0; i < count; ++i) {
		const ComputedVertex &a = vertices[i];
		const ComputedVertex &b = vertices[(i + 1) % count];
		const ComputedVertex &c = vertices[(i + 2) % count];
		const int64 cross = (int64)(b.x - a.x) * (c.y - b.y) - (int64)(b.y - a.y) * (c.x - b.x);
		if (cross != 0) {
			const int turn = cross > 0 ? 1 : -1;
			if (direction && direction != turn) {
				return false;
			}
			direction = turn;
		}
	}
	return direction != 0;
}

static float edgeCross(const IndexedGLRenderer::Vertex &a, const IndexedGLRenderer::Vertex &b, const IndexedGLRenderer::Vertex &c) {
	return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static bool pointInTriangle(const IndexedGLRenderer::Vertex &p, const IndexedGLRenderer::Vertex &a, const IndexedGLRenderer::Vertex &b, const IndexedGLRenderer::Vertex &c, float orient) {
	const float c0 = edgeCross(a, b, p) * orient;
	const float c1 = edgeCross(b, c, p) * orient;
	const float c2 = edgeCross(c, a, p) * orient;
	return c0 >= -1e-4f && c1 >= -1e-4f && c2 >= -1e-4f;
}

static void triangulatePolygon(const ComputedVertex *vertices, int count, bool smooth, byte flatColor, Common::Array<IndexedGLRenderer::Vertex> &out) {
	out.resize(0);
	if (count < 3) {
		return;
	}

	if (isConvex(vertices, count)) {
		out.reserve((count - 2) * 3);
		const auto makeVert = [&](const ComputedVertex &cv) -> IndexedGLRenderer::Vertex {
			const byte idx = smooth ? (byte)cv.intensity : flatColor;
			return {cv.x + 0.5f, cv.y + 0.5f, (float)idx, 0.0f, 0.0f};
		};
		const IndexedGLRenderer::Vertex v0 = makeVert(vertices[0]);
		for (int i = 1; i + 1 < count; ++i) {
			out.push_back(v0);
			out.push_back(makeVert(vertices[i]));
			out.push_back(makeVert(vertices[i + 1]));
		}
		return;
	}

	Common::Array<IndexedGLRenderer::Vertex> poly;
	poly.reserve(count);
	for (int i = 0; i < count; ++i) {
		const byte idx = smooth ? (byte)vertices[i].intensity : flatColor;
		const IndexedGLRenderer::Vertex v = {vertices[i].x + 0.5f, vertices[i].y + 0.5f, (float)idx, 0.0f, 0.0f};
		if (poly.empty() || fabsf(poly.back().x - v.x) >= 0.01f || fabsf(poly.back().y - v.y) >= 0.01f) {
			poly.push_back(v);
		}
	}
	if (poly.size() > 1 && fabsf(poly.front().x - poly.back().x) < 0.01f && fabsf(poly.front().y - poly.back().y) < 0.01f) {
		poly.pop_back();
	}
	if (poly.size() < 3) {
		return;
	}

	float area2 = 0.0f;
	for (uint i = 0; i < poly.size(); ++i) {
		const IndexedGLRenderer::Vertex &a = poly[i];
		const IndexedGLRenderer::Vertex &b = poly[(i + 1) % poly.size()];
		area2 += a.x * b.y - b.x * a.y;
	}
	if (fabsf(area2) < 1e-4f) {
		return;
	}
	const float orient = area2 > 0.0f ? 1.0f : -1.0f;

	Common::Array<int> indices(poly.size());
	for (uint i = 0; i < poly.size(); ++i) {
		indices[i] = i;
	}

	out.reserve((poly.size() - 2) * 3);
	while (indices.size() > 3) {
		const int n = indices.size();
		int earIdx = -1;
		for (int i = 0; i < n; ++i) {
			const int prev = indices[(i + n - 1) % n];
			const int curr = indices[i];
			const int next = indices[(i + 1) % n];
			const IndexedGLRenderer::Vertex &a = poly[prev];
			const IndexedGLRenderer::Vertex &b = poly[curr];
			const IndexedGLRenderer::Vertex &c = poly[next];
			if (edgeCross(a, b, c) * orient <= 1e-4f) {
				continue;
			}
			bool containsOther = false;
			for (int j = 0; j < n; ++j) {
				const int pIdx = indices[j];
				if (pIdx == prev || pIdx == curr || pIdx == next) {
					continue;
				}
				if (pointInTriangle(poly[pIdx], a, b, c, orient)) {
					containsOther = true;
					break;
				}
			}
			if (!containsOther) {
				earIdx = i;
				break;
			}
		}

		if (earIdx < 0) {
			for (int i = 1; i + 1 < n; ++i) {
				out.push_back(poly[indices[0]]);
				out.push_back(poly[indices[i]]);
				out.push_back(poly[indices[i + 1]]);
			}
			return;
		}

		const int prev = indices[(earIdx + n - 1) % n];
		const int curr = indices[earIdx];
		const int next = indices[(earIdx + 1) % n];
		out.push_back(poly[prev]);
		out.push_back(poly[curr]);
		out.push_back(poly[next]);
		indices.remove_at(earIdx);
	}

	if (indices.size() == 3) {
		out.push_back(poly[indices[0]]);
		out.push_back(poly[indices[1]]);
		out.push_back(poly[indices[2]]);
	}
}

namespace {

struct SlabEdge {
	float x0, x1;
	float c0, c1;
	float xm;
};

} // namespace

static void decomposeTrapezoids(const ComputedVertex *vertices, int count, Common::Array<IndexedGLRenderer::Trapezoid> &out) {
	out.resize(0);
	if (count < 3) {
		return;
	}

	Common::Array<int16> ys;
	ys.reserve(count);
	for (int i = 0; i < count; ++i) {
		ys.push_back(vertices[i].y);
	}
	Common::sort(ys.begin(), ys.end());

	Common::Array<int16> uniqueY;
	uniqueY.reserve(ys.size());
	for (int16 y : ys) {
		if (uniqueY.empty() || uniqueY.back() != y) {
			uniqueY.push_back(y);
		}
	}
	if (uniqueY.size() < 2) {
		return;
	}

	Common::Array<SlabEdge> crossings;
	for (uint s = 0; s + 1 < uniqueY.size(); ++s) {
		const float y0 = (float)uniqueY[s];
		const float y1 = (float)uniqueY[s + 1];
		const float ym = 0.5f * (y0 + y1);
		crossings.resize(0);

		for (int i = 0; i < count; ++i) {
			const ComputedVertex &a = vertices[i];
			const ComputedVertex &b = vertices[(i + 1) % count];
			if ((a.y < ym && b.y > ym) || (b.y < ym && a.y > ym)) {
				const float dy = (float)(b.y - a.y);
				const float t0 = (y0 - a.y) / dy;
				const float t1 = (y1 - a.y) / dy;
				const float x0 = a.x + t0 * (b.x - a.x);
				const float x1 = a.x + t1 * (b.x - a.x);
				const float c0 = a.intensity + t0 * (b.intensity - a.intensity);
				const float c1 = a.intensity + t1 * (b.intensity - a.intensity);
				crossings.push_back({x0, x1, c0, c1, 0.5f * (x0 + x1)});
			}
		}

		if (crossings.size() < 2) {
			continue;
		}
		Common::sort(crossings.begin(), crossings.end(), [](const SlabEdge &l, const SlabEdge &r) {
			if (l.xm != r.xm) {
				return l.xm < r.xm;
			}
			return l.x0 < r.x0;
		});

		for (uint k = 0; k + 1 < crossings.size(); k += 2) {
			const SlabEdge &left = crossings[k];
			const SlabEdge &right = crossings[k + 1];
			out.push_back({y0, y1, left.x0, right.x0, left.x1, right.x1, left.c0, left.c1});
		}
	}
}

static bool clipLineToRect(const Common::Rect &inclusiveClip, int32 &x0, int32 &y0, int32 &x1, int32 &y1) {
	if (x0 > x1) {
		SWAP(x0, x1);
		SWAP(y0, y1);
	}

	const int32 cleft = inclusiveClip.left;
	const int32 ctop = inclusiveClip.top;
	const int32 cright = inclusiveClip.right;
	const int32 cbottom = inclusiveClip.bottom;

	uint16 clipFlags;
	do {
		if (x0 > cright || x1 < cleft) {
			return false;
		}

		const int32 dx = x1 - x0;
		const int32 dy = y1 - y0;

		clipFlags = 0;
		if (x0 < cleft) {
			clipFlags |= 0x100;
		}
		if (y0 < ctop) {
			clipFlags |= 0x800;
		} else if (y0 > cbottom) {
			clipFlags |= 0x400;
		}
		if (x1 > cright) {
			clipFlags |= 0x2;
		}
		if (y1 < ctop) {
			clipFlags |= 0x8;
		} else if (y1 > cbottom) {
			clipFlags |= 0x4;
		}

		if (clipFlags & (clipFlags >> 8)) {
			return false;
		}

		if (clipFlags) {
			if (clipFlags & 0x100) {
				y0 += ((cleft - x0) * dy) / dx;
				x0 = cleft;
			} else if (clipFlags & 0x800) {
				x0 += ((ctop - y0) * dx) / dy;
				y0 = ctop;
			} else if (clipFlags & 0x400) {
				x0 += ((cbottom - y0) * dx) / dy;
				y0 = cbottom;
			} else if (clipFlags & 0x2) {
				y1 = (((cright - x0) * dy) / dx) + y0;
				x1 = cright;
			} else if (clipFlags & 0x8) {
				x1 = (((ctop - y0) * dx) / dy) + x0;
				y1 = ctop;
			} else if (clipFlags & 0x4) {
				x1 = (((cbottom - y0) * dx) / dy) + x0;
				y1 = cbottom;
			}
		}
	} while (clipFlags);

	return true;
}

static bool mapRenderType(uint8 renderType, int details, bool isSphere, IndexedGLRenderer::MaterialMode &mode, bool &isTriche) {
	isTriche = false;
	switch (renderType) {
	case POLYGONTYPE_FLAT:
		mode = IndexedGLRenderer::kMatFlat;
		return true;
	case POLYGONTYPE_TELE:
		mode = details == 0 ? IndexedGLRenderer::kMatFlat : IndexedGLRenderer::kMatTele;
		return true;
	case POLYGONTYPE_COPPER:
		mode = IndexedGLRenderer::kMatCopper;
		return true;
	case POLYGONTYPE_BOPPER:
		mode = IndexedGLRenderer::kMatBopper;
		return true;
	case POLYGONTYPE_TRANS:
		mode = IndexedGLRenderer::kMatTrans;
		return true;
	case POLYGONTYPE_TRAME:
		mode = IndexedGLRenderer::kMatTrame;
		return true;
	case POLYGONTYPE_GOURAUD:
		if (details == 0) {
			if (isSphere) {
				mode = IndexedGLRenderer::kMatFlat;
			} else {
				mode = IndexedGLRenderer::kMatGouraud;
				isTriche = true;
			}
		} else {
			mode = IndexedGLRenderer::kMatGouraud;
		}
		return true;
	case POLYGONTYPE_DITHER:
		if (details == 0) {
			if (isSphere) {
				mode = IndexedGLRenderer::kMatFlat;
			} else {
				mode = IndexedGLRenderer::kMatGouraud;
				isTriche = true;
			}
		} else if (details == 1) {
			mode = IndexedGLRenderer::kMatGouraud;
		} else {
			mode = IndexedGLRenderer::kMatDither;
		}
		return true;
	case POLYGONTYPE_MARBLE:
		mode = IndexedGLRenderer::kMatMarble;
		return true;
	default:
		warning("RENDER WARNING: Unsupported render type %d", renderType);
		return false;
	}
}

void IndexedGLRenderer::drawPolygon(const CmdRenderPolygon &polygon, const ComputedVertex *vertices, int details) {
	if (!_active || polygon.numVertices < 3) {
		return;
	}

	MaterialMode mode = kMatFlat;
	bool isTriche = false;
	if (!mapRenderType(polygon.renderType, details, false, mode, isTriche)) {
		return;
	}

	int minX = vertices[0].x;
	int maxX = vertices[0].x;
	int minY = vertices[0].y;
	int maxY = vertices[0].y;
	for (int i = 1; i < polygon.numVertices; ++i) {
		minX = MIN<int>(minX, vertices[i].x);
		maxX = MAX<int>(maxX, vertices[i].x);
		minY = MIN<int>(minY, vertices[i].y);
		maxY = MAX<int>(maxY, vertices[i].y);
	}

	Common::Rect bounds;
	if (!computeClippedBounds(minX, minY, maxX, maxY, bounds)) {
		return;
	}

	if (mode == kMatTrans) {
		flush();
	}
	extendDirty(bounds);

	DrawParams params;
	params.mode = mode;
	params.color = (uint16)polygon.colorIndex;
	params.vtop = MAX<int>(minY, _clip.top);
	params.bounds = bounds;

	if (mode == kMatMarble || isTriche) {
		decomposeTrapezoids(vertices, polygon.numVertices, _scratchTraps);
		if (!_scratchTraps.empty()) {
			if (mode == kMatMarble) {
				drawMarbleTrapezoids(_scratchTraps.data(), (int)_scratchTraps.size(), params);
			} else {
				_scratchVerts.resize(0);
				_scratchVerts.reserve(_scratchTraps.size() * 6);
				for (const Trapezoid &t : _scratchTraps) {
					const float c0 = (float)(byte)t.cL0;
					const float c1 = (float)(byte)t.cL1;
					const Vertex vTL = {t.xL0 + 0.5f, t.y0 + 0.5f, c0, 0.0f, 0.0f};
					const Vertex vTR = {t.xR0 + 0.5f, t.y0 + 0.5f, c0, 0.0f, 0.0f};
					const Vertex vBR = {t.xR1 + 0.5f, t.y1 + 0.5f, c1, 0.0f, 0.0f};
					const Vertex vBL = {t.xL1 + 0.5f, t.y1 + 0.5f, c1, 0.0f, 0.0f};
					_scratchVerts.push_back(vTL);
					_scratchVerts.push_back(vTR);
					_scratchVerts.push_back(vBR);
					_scratchVerts.push_back(vTL);
					_scratchVerts.push_back(vBR);
					_scratchVerts.push_back(vBL);
				}
				drawPrimitive(kTriangles, _scratchVerts.data(), (int)_scratchVerts.size(), params);
			}
		}
	} else {
		const bool smooth = (mode == kMatGouraud || mode == kMatDither);
		triangulatePolygon(vertices, polygon.numVertices, smooth, (byte)polygon.colorIndex, _scratchVerts);
		if (!_scratchVerts.empty()) {
			drawPrimitive(kTriangles, _scratchVerts.data(), (int)_scratchVerts.size(), params);
		}
	}

	if (mode == kMatTrans) {
		flush();
	}
}

bool IndexedGLRenderer::drawLine(int x1, int y1, int x2, int y2, byte color) {
	if (!_active) {
		return false;
	}
	int32 cx0 = x1;
	int32 cy0 = y1;
	int32 cx1 = x2;
	int32 cy1 = y2;
	const Common::Rect inclusiveClip(_clip.left, _clip.top, _clip.right - 1, _clip.bottom - 1);
	if (!clipLineToRect(inclusiveClip, cx0, cy0, cx1, cy1)) {
		return false;
	}

	Common::Rect bounds;
	if (!computeClippedBounds(MIN(cx0, cx1), MIN(cy0, cy1), MAX(cx0, cx1), MAX(cy0, cy1), bounds)) {
		return false;
	}

	extendDirty(bounds);
	DrawParams params;
	params.mode = kMatFlat;
	params.color = color;
	params.bounds = bounds;

	const float value = (float)color;
	const Vertex line[] = {{cx0 + 0.5f, cy0 + 0.5f, value, 0.0f, 0.0f}, {cx1 + 0.5f, cy1 + 0.5f, value, 0.0f, 0.0f}};
	drawPrimitive(kLines, line, 2, params);
	// The GL line rasterizers omit the final pixel.
	drawPrimitive(kPoints, line + 1, 1, params);
	return true;
}

void IndexedGLRenderer::drawSphere(int x, int y, int radius, uint8 renderType, uint16 color, int details) {
	if (!_active || radius <= 0) {
		return;
	}

	MaterialMode mode = kMatFlat;
	bool isTriche = false;
	if (!mapRenderType(renderType, details, true, mode, isTriche)) {
		return;
	}

	Common::Rect bounds;
	if (!computeClippedBounds(x - radius, y - radius, x + radius, y + radius, bounds)) {
		return;
	}

	if (mode == kMatTrans) {
		flush();
	}
	extendDirty(bounds);

	DrawParams params;
	params.mode = mode;
	params.color = color;
	params.vtop = MAX<int>(y - radius, _clip.top);
	params.isSphere = true;
	params.sphereX = x;
	params.sphereY = y;
	params.sphereRadius = radius;
	params.bounds = bounds;

	drawSpherePrimitive(params);

	if (mode == kMatTrans) {
		flush();
	}
}

void IndexedGLRenderer::drawBox(const Common::Rect &rect, byte color) {
	if (!_active || !rect.isValidRect()) {
		return;
	}
	Common::Rect bounds;
	if (!computeClippedBounds(rect.left, rect.top, rect.right, rect.bottom, bounds)) {
		return;
	}
	extendDirty(bounds);

	const float l = (float)bounds.left;
	const float t = (float)bounds.top;
	const float r = (float)bounds.right;
	const float b = (float)bounds.bottom;
	const float val = (float)color;
	const Vertex quad[6] = {
		{l, t, val, 0.0f, 0.0f},
		{r, t, val, 0.0f, 0.0f},
		{r, b, val, 0.0f, 0.0f},
		{l, t, val, 0.0f, 0.0f},
		{r, b, val, 0.0f, 0.0f},
		{l, b, val, 0.0f, 0.0f}
	};

	DrawParams params;
	params.mode = kMatFlat;
	params.color = color;
	params.bounds = bounds;
	drawPrimitive(kTriangles, quad, 6, params);
}

void IndexedGLRenderer::shadeBox(const Common::Rect &rect, int32 colorAdj) {
	if (!_active || !rect.isValidRect()) {
		return;
	}
	Common::Rect bounds;
	if (!computeClippedBounds(rect.left, rect.top, rect.right, rect.bottom, bounds)) {
		return;
	}

	flush();
	extendDirty(bounds);

	const float l = (float)bounds.left;
	const float t = (float)bounds.top;
	const float r = (float)bounds.right;
	const float b = (float)bounds.bottom;
	const float adj = (float)CLIP<int32>(colorAdj, 0, 15);
	const Vertex quad[6] = {
		{l, t, adj, 0.0f, 0.0f},
		{r, t, adj, 0.0f, 0.0f},
		{r, b, adj, 0.0f, 0.0f},
		{l, t, adj, 0.0f, 0.0f},
		{r, b, adj, 0.0f, 0.0f},
		{l, b, adj, 0.0f, 0.0f}
	};

	DrawParams params;
	params.mode = kMatShadeBox;
	params.color = (uint16)adj;
	params.bounds = bounds;
	drawPrimitive(kTriangles, quad, 6, params);
	flush();
}

void IndexedGLRenderer::copyIndexedRow(const byte *src, int x, int y, int width) {
	// Red carries the palette index. Alpha distinguishes index zero from untouched pixels.
	byte *dst = (byte *)_target.getBasePtr(x, y);
	for (int col = 0; col < width; ++col, src += 4) {
		if (src[3]) {
			dst[col] = src[0];
		}
	}
}

void IndexedGLRenderer::flush() {
	if (!_dirty.isEmpty() && !(_scene && _gpuMaterials)) {
		readback(_dirty);
		_target.addDirtyRect(_dirty);
		_dirty = Common::Rect();
	}
}

void IndexedGLRenderer::end() {
	if (_active) {
		if (!_scene)
			flush();
		endDraw();
		_active = false;
	}
}

void IndexedGLRenderer::beginHolomap(const byte *image, uint32 size) {
	const uint texels = kHolomapTextureSize * kHolomapTextureSize;
	if (!image || size < texels) {
		return;
	}

	begin(Common::Rect(_target.w - 1, _target.h - 1));
	if (!_active) {
		return;
	}

	Common::Array<byte> pixels(texels * 4, 0);
	for (uint i = 0; i < texels; ++i) {
		pixels[i * 4] = image[i];
		pixels[i * 4 + 3] = 255;
	}
	setHolomapTexture(pixels.data());
}

void IndexedGLRenderer::drawHolomapTriangle(const ComputedVertex *vertices, const ComputedVertex *texCoords) {
	if (!_active) {
		return;
	}
	int minX = vertices[0].x;
	int maxX = vertices[0].x;
	int minY = vertices[0].y;
	int maxY = vertices[0].y;
	for (int i = 1; i < 3; ++i) {
		minX = MIN<int>(minX, vertices[i].x);
		maxX = MAX<int>(maxX, vertices[i].x);
		minY = MIN<int>(minY, vertices[i].y);
		maxY = MAX<int>(maxY, vertices[i].y);
	}
	Common::Rect bounds;
	if (!computeClippedBounds(minX, minY, maxX, maxY, bounds)) {
		return;
	}
	extendDirty(bounds);

	Vertex triangle[3];
	for (int i = 0; i < 3; ++i) {
		triangle[i] = {vertices[i].x + 0.5f, vertices[i].y + 0.5f, 0.0f,
					   (uint16)texCoords[i].x / 65536.0f, (uint16)texCoords[i].y / 65536.0f};
	}
	DrawParams params;
	params.mode = kMatHolomap;
	params.bounds = bounds;
	drawPrimitive(kTriangles, triangle, ARRAYSIZE(triangle), params);
}

void IndexedGLRenderer::endHolomap() {
	end();
}

void IndexedGLRenderer::setBodyTexture(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) {
	setBodyTextureData(atlas, atlasSize, atlasGeneration, clut, clutSize, clutGeneration);
}

void IndexedGLRenderer::drawTexturedPolygon(const CmdRenderTexturedPolygon &polygon, const ComputedVertex *vertices) {
	if (!_active || polygon.numVertices < 3) {
		return;
	}

	int minX = vertices[0].x;
	int maxX = vertices[0].x;
	int minY = vertices[0].y;
	int maxY = vertices[0].y;
	for (uint8 i = 1; i < polygon.numVertices; ++i) {
		minX = MIN<int>(minX, vertices[i].x);
		maxX = MAX<int>(maxX, vertices[i].x);
		minY = MIN<int>(minY, vertices[i].y);
		maxY = MAX<int>(maxY, vertices[i].y);
	}
	Common::Rect bounds;
	if (!computeClippedBounds(minX, minY, maxX, maxY, bounds)) {
		return;
	}
	extendDirty(bounds);

	_scratchVerts.resize(0);
	_scratchVerts.reserve((polygon.numVertices - 2) * 3);
	const uint8 triIndices[3] = {0, 1, 2};
	for (uint8 i = 1; i + 1 < polygon.numVertices; ++i) {
		const uint8 idx[3] = {triIndices[0], i, (uint8)(i + 1)};
		for (int k = 0; k < 3; ++k) {
			const ComputedVertex &src = vertices[idx[k]];
			const float val = (polygon.renderType == kTexturedGouraud) ? (float)src.intensity : (float)polygon.flatIntensity;
			_scratchVerts.push_back({src.x + 0.5f, src.y + 0.5f, val, src.u / 256.0f, src.v / 256.0f});
		}
	}

	DrawParams params;
	params.mode = kMatBodyTex;
	params.bounds = bounds;
	params.texRenderType = polygon.renderType;
	params.chromaKey = polygon.chromaKey != 0;
	params.flatLight = polygon.flatIntensity;
	params.texOffset = polygon.texOffset;
	params.repMask = polygon.repMask;
	drawPrimitive(kTriangles, _scratchVerts.data(), (int)_scratchVerts.size(), params);
}

} // namespace TwinE
