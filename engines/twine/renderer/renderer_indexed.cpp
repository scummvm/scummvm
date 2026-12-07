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
#include "graphics/managed_surface.h"
#include "math/utils.h"

namespace TwinE {

IndexedGLRenderer::IndexedGLRenderer(Graphics::ManagedSurface &target) : _target(target), _software(target) {}

void IndexedGLRenderer::begin(const Common::Rect &clip) {
	assert(!_active && _dirty.isEmpty());
	_software.begin(clip);
	_clip = clip;
	++_clip.right;
	++_clip.bottom;
	_clip.clip(_target.w, _target.h);
	_active = !_clip.isEmpty() && beginDraw(_clip);
}

bool IndexedGLRenderer::extendBounds(int left, int top, int right, int bottom) {
	left = MAX<int>(left, _clip.left);
	top = MAX<int>(top, _clip.top);
	right = MIN<int>(right + 1, _clip.right);
	bottom = MIN<int>(bottom + 1, _clip.bottom);
	if (left >= right || top >= bottom) {
		return false;
	}

	const Common::Rect bounds(left, top, right, bottom);
	if (_dirty.isEmpty()) {
		_dirty = bounds;
	} else {
		_dirty.extend(bounds);
	}
	return true;
}

bool IndexedGLRenderer::extendBounds(const ComputedVertex *vertices, int count) {
	Common::Rect bounds(vertices[0].x, vertices[0].y, vertices[0].x, vertices[0].y);
	for (int i = 1; i < count; ++i) {
		bounds.extend(Common::Point(vertices[i].x, vertices[i].y));
	}
	return extendBounds(bounds.left, bounds.top, bounds.right, bounds.bottom);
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

static bool usesFlatColor(uint8 renderType, int details) {
	return renderType == POLYGONTYPE_FLAT || (renderType == POLYGONTYPE_TELE && details == 0);
}

static bool usesSmoothColor(uint8 renderType, int details) {
	return (renderType == POLYGONTYPE_GOURAUD && details != 0) || (renderType == POLYGONTYPE_DITHER && details == 1);
}

void IndexedGLRenderer::drawPolygon(const CmdRenderPolygon &polygon, const ComputedVertex *vertices, int details) {
	const bool flat = usesFlatColor(polygon.renderType, details);
	const bool smooth = usesSmoothColor(polygon.renderType, details);
	Vertex fan[16];
	if (!_active || (!flat && !smooth) || polygon.numVertices < 3 || polygon.numVertices > ARRAYSIZE(fan) || !isConvex(vertices, polygon.numVertices)) {
		flush();
		_software.drawPolygon(polygon, vertices, details);
		return;
	}
	if (!extendBounds(vertices, polygon.numVertices)) {
		return;
	}

	for (int i = 0; i < polygon.numVertices; ++i) {
		const ComputedVertex &vertex = vertices[i];
		const byte index = smooth ? vertex.intensity : polygon.colorIndex;
		fan[i] = {vertex.x + 0.5f, vertex.y + 0.5f, index / 255.0f, 0, 0};
	}
	drawVertices(kTriangleFan, fan, polygon.numVertices);
}

void IndexedGLRenderer::drawLine(int x1, int y1, int x2, int y2, byte color) {
	if (!_active) {
		_software.drawLine(x1, y1, x2, y2, color);
		return;
	}
	if (!extendBounds(MIN(x1, x2), MIN(y1, y2), MAX(x1, x2), MAX(y1, y2))) {
		return;
	}
	const float index = color / 255.0f;
	const Vertex line[] = {{x1 + 0.5f, y1 + 0.5f, index, 0, 0}, {x2 + 0.5f, y2 + 0.5f, index, 0, 0}};
	drawVertices(kLines, line, 2);
	// The GL line rasterizers omit the final pixel.
	drawVertices(kPoints, line + 1, 1);
}

void IndexedGLRenderer::drawSphere(int x, int y, int radius, uint8 renderType, uint16 color, int details) {
	const bool smooth = usesSmoothColor(renderType, details);
	if (!_active || (!usesFlatColor(renderType, details) && !smooth)) {
		flush();
		_software.drawSphere(x, y, radius, renderType, color, details);
		return;
	}
	if (radius <= 0 || !extendBounds(x - radius, y - radius, x + radius, y + radius)) {
		return;
	}
	const int segments = 32;
	const float first = (color & 0xFF) / 255.0f;
	const float last = smooth ? (color >> 8) / 255.0f : first;
	const float middle = (first + last) * 0.5f;
	Vertex fan[segments + 2];
	fan[0] = {x + 0.5f, y + 0.5f, middle, 0, 0};
	for (int i = 0; i <= segments; ++i) {
		const float angle = i * (2.0f * M_PI / segments);
		const float dx = cosf(angle);
		fan[i + 1] = {
			x + 0.5f + radius * dx,
			y + 0.5f + radius * sinf(angle),
			middle + (last - first) * 0.5f * dx, 0, 0};
	}
	drawVertices(kTriangleFan, fan, ARRAYSIZE(fan));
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
	if (!_dirty.isEmpty()) {
		readback(_dirty);
		_dirty = Common::Rect();
	}
}

void IndexedGLRenderer::end() {
	if (_active) {
		flush();
		endDraw();
		_active = false;
	}
}

void IndexedGLRenderer::beginHolomap(const byte *image, uint32 size) {
	_software.beginHolomap(image, size);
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
		_software.drawHolomapTriangle(vertices, texCoords);
		return;
	}
	if (extendBounds(vertices, 3)) {
		Vertex triangle[3];
		for (int i = 0; i < 3; ++i) {
			triangle[i] = {vertices[i].x + 0.5f, vertices[i].y + 0.5f, 0,
						   (uint16)texCoords[i].x / 65536.0f, (uint16)texCoords[i].y / 65536.0f};
		}
		drawVertices(kTriangles, triangle, ARRAYSIZE(triangle));
	}
}

void IndexedGLRenderer::endHolomap() {
	end();
	_software.endHolomap();
}

} // namespace TwinE
