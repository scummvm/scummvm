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

#include "twine/renderer/renderer_software.h"
#include "common/util.h"
#include "graphics/managed_surface.h"
#include "twine/scene/grid.h"

namespace TwinE {

SoftwareRenderer::SoftwareRenderer(Graphics::ManagedSurface &target, int32 *depthBuffer, bool writeDepth) : _target(target), _depthBuffer(depthBuffer), _writeDepth(writeDepth),
											   _depthLeft(depthBuffer ? target.h : 0), _depthRight(depthBuffer ? target.h : 0),
																	   _tabVerticG(target.h, 0), _tabVerticD(target.h, 0),
																	   _tabCoulG(target.h, 0), _tabCoulD(target.h, 0),
																	   _taby0(target.h, 0), _taby1(target.h, 0) {
	assert(target.format.isCLUT8());
}

void SoftwareRenderer::begin(const Common::Rect &clip) {
	_clip = clip;
}

void SoftwareRenderer::setPrimitiveDepth(int32 start, int32 end) {
	_primitiveDepthStart = start;
	_primitiveDepthEnd = end;
}

bool SoftwareRenderer::drawLine(int x1, int y1, int x2, int y2, byte color) {
	int32 x0 = x1;
	int32 y0 = y1;
	int32 lx1 = x2;
	int32 ly1 = y2;

	// always from left to right
	if (x0 > lx1) {
		SWAP(x0, lx1);
		SWAP(y0, ly1);
	}

	const int32 cright = _clip.right;
	const int32 cleft = _clip.left;
	const int32 cbottom = _clip.bottom;
	const int32 ctop = _clip.top;

	uint16 clipFlags;
	do {
		if (x0 > cright || lx1 < cleft) {
			return false;
		}

		int32 dx = lx1 - x0;
		int32 dy = ly1 - y0;

		clipFlags = 0;

		if (x0 < cleft) {
			clipFlags |= 0x100;
		}

		if (y0 < ctop) {
			clipFlags |= 0x800;
		} else if (y0 > cbottom) {
			clipFlags |= 0x400;
		}

		if (lx1 > cright) {
			clipFlags |= 0x2;
		}

		if (ly1 < ctop) {
			clipFlags |= 0x8;
		} else if (ly1 > cbottom) {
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
				ly1 = (((cright - x0) * dy) / dx) + y0;
				lx1 = cright;
			} else if (clipFlags & 0x8) {
				lx1 = (((ctop - y0) * dx) / dy) + x0;
				ly1 = ctop;
			} else if (clipFlags & 0x4) {
				lx1 = (((cbottom - y0) * dx) / dy) + x0;
				ly1 = cbottom;
			}
		}
	} while (clipFlags);

	const int32 sx0 = x0;
	const int32 sy0 = y0;
	const int32 sx1 = lx1;
	const int32 sy1 = ly1;

	int16 lineOffset = (int16)_target.pitch;
	lx1 -= x0;
	ly1 -= y0;
	if (ly1 < 0) {
		lineOffset = -lineOffset;
		ly1 = -ly1;
	}

	byte *out = (byte *)_target.getBasePtr(x0, y0);
	const bool useX = ABS(x2 - x1) >= ABS(y2 - y1);
	const int start = useX ? x1 : y1;
	const int end = useX ? x2 : y2;
	const byte *pixels = (const byte *)_target.getBasePtr(0, 0);
	const auto plot = [&](byte *pixel) {
		if (_depthBuffer) {
			const int offset = pixel - pixels;
			const int py = offset / _target.pitch;
			const int px = offset % _target.pitch;
			const int pos = useX ? px : py;
			const int32 z = start == end ? _primitiveDepthStart :
				_primitiveDepthStart + int64(_primitiveDepthEnd - _primitiveDepthStart) * (pos - start) / (end - start);
			int32 &depth = _depthBuffer[py * _target.w + px];
			if (z > depth) {
				return;
			}
			if (_writeDepth) {
				depth = z;
			}
		}
		*pixel = color;
	};

	if (lx1 < ly1) {
		// vertical
		SWAP(lx1, ly1);

		int32 dy = lx1 << 1;
		y0 = lx1;
		ly1 <<= 1;
		lx1++;

		do {
			plot(out);
			y0 -= ly1;
			out += lineOffset;
			if (y0 < 0) {
				y0 += dy;
				out++;
			}
		} while (--lx1);
	} else {
		// horizontal
		int32 dy = lx1 << 1;
		y0 = lx1;
		ly1 <<= 1;
		lx1++;

		do {
			plot(out++);
			y0 -= ly1;
			if (y0 < 0) {
				y0 += dy;
				out += lineOffset;
			}
		} while (--lx1);
	}

	_target.addDirtyRect(Common::Rect(MIN<int32>(sx0, sx1), MIN<int32>(sy0, sy1), MAX<int32>(sx0, sx1) + 1, MAX<int32>(sy0, sy1) + 1));

	return true;
}

void SoftwareRenderer::drawBox(const Common::Rect &rect, byte color) {
	if (!rect.isValidRect()) {
		return;
	}
	Common::Rect clipped(rect.left, rect.top, rect.right + 1, rect.bottom + 1);
	if (_clip.isValidRect()) {
		clipped.clip(Common::Rect(_clip.left, _clip.top, _clip.right + 1, _clip.bottom + 1));
	}
	clipped.clip(_target.w, _target.h);
	if (!clipped.isEmpty()) {
		_target.fillRect(clipped, color);
	}
}

void SoftwareRenderer::shadeBox(const Common::Rect &rect, int32 colorAdj) {
	if (!rect.isValidRect()) {
		return;
	}
	int32 left = MAX<int32>(rect.left, 0);
	int32 top = MAX<int32>(rect.top, 0);
	int32 right = MIN<int32>(rect.right, _target.w - 1);
	int32 bottom = MIN<int32>(rect.bottom, _target.h - 1);
	if (_clip.isValidRect()) {
		left = MAX<int32>(left, _clip.left);
		top = MAX<int32>(top, _clip.top);
		right = MIN<int32>(right, _clip.right);
		bottom = MIN<int32>(bottom, _clip.bottom);
	}
	if (left > right || top > bottom) {
		return;
	}

	uint8 *pos = (uint8 *)_target.getBasePtr(0, top);
	for (int32 y = top; y <= bottom; ++y) {
		for (int32 x = left; x <= right; ++x) {
			const int8 color = (pos[x] & 0x0F) - colorAdj;
			const int8 color2 = pos[x] & 0xF0;
			if (color < 0) {
				pos[x] = color2;
			} else {
				pos[x] = color + color2;
			}
		}
		pos += _target.pitch;
	}
	_target.addDirtyRect(Common::Rect(left, top, right + 1, bottom + 1));
}

int16 SoftwareRenderer::leftClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices) {
	const Common::Rect &clip = _clip;
	ComputedVertex *pTabPolyClip = offTabPoly[1];
	ComputedVertex *pTabPoly = offTabPoly[0];
	int16 newNbPoints = 0;

	// invert the pointers to continue on the clipped vertices in the next method
	offTabPoly[0] = pTabPolyClip;
	offTabPoly[1] = pTabPoly;

	for (; numVertices > 0; --numVertices, pTabPoly++) {
		const ComputedVertex *p0 = pTabPoly;
		const ComputedVertex *p1 = p0 + 1;

		// clipFlag :
		// 0x00 : none clipped
		// 0x01 : point 0 clipped
		// 0x02 : point 1 clipped
		// 0x03 : both clipped
		uint8 clipFlag = (p1->x < clip.left) ? 2 : 0;

		if (p0->x < clip.left) {
			if (clipFlag) {
				continue; // both clipped, skip point 0
			}
			clipFlag |= 1;
		} else {
			// point 0 not clipped, store it
			*pTabPolyClip++ = *pTabPoly;
			++newNbPoints;
		}

		if (clipFlag) {
			// point 0 or 1 is clipped, apply clipping
			if (p1->x >= p0->x) {
				p0 = p1;
				p1 = pTabPoly;
			}

			const int32 dx = p1->x - p0->x;
			const int32 dy = p1->y - p0->y;
			const int32 dxClip = clip.left - p0->x;

			pTabPolyClip->y = (int16)(p0->y + ((dxClip * dy) / dx));
			pTabPolyClip->x = (int16)clip.left;
			if (_depthBuffer) {
				pTabPolyClip->depth = p0->depth + int64(p1->depth - p0->depth) * dxClip / dx;
			}

			if (polyRenderType >= POLYGONTYPE_GOURAUD) {
				pTabPolyClip->intensity = (int16)(p0->intensity + (((p1->intensity - p0->intensity) * dxClip) / dx));
			}

			++pTabPolyClip;
			++newNbPoints;
		}
	}

	// copy first vertex to the end
	*pTabPolyClip = *offTabPoly[0];
	return newNbPoints;
}

int16 SoftwareRenderer::rightClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices) {
	const Common::Rect &clip = _clip;
	ComputedVertex *pTabPolyClip = offTabPoly[1];
	ComputedVertex *pTabPoly = offTabPoly[0];
	int16 newNbPoints = 0;

	// invert the pointers to continue on the clipped vertices in the next method
	offTabPoly[0] = pTabPolyClip;
	offTabPoly[1] = pTabPoly;

	for (; numVertices > 0; --numVertices, pTabPoly++) {
		const ComputedVertex *p0 = pTabPoly;
		const ComputedVertex *p1 = p0 + 1;

		// clipFlag :
		// 0x00 : none clipped
		// 0x01 : point 0 clipped
		// 0x02 : point 1 clipped
		// 0x03 : both clipped
		uint8 clipFlag = (p1->x > clip.right) ? 2 : 0;

		if (p0->x > clip.right) {
			if (clipFlag) {
				continue; // both clipped, skip point 0
			}
			clipFlag |= 1;
		} else {
			// point 0 not clipped, store it
			*pTabPolyClip++ = *pTabPoly;
			++newNbPoints;
		}

		if (clipFlag) {
			// point 0 or 1 is clipped, apply clipping
			if (p1->x >= p0->x) {
				p0 = p1;
				p1 = pTabPoly;
			}

			const int32 dx = p1->x - p0->x;
			const int32 dy = p1->y - p0->y;
			const int32 dxClip = clip.right - p0->x;

			pTabPolyClip->y = (int16)(p0->y + ((dxClip * dy) / dx));
			pTabPolyClip->x = (int16)clip.right;
			if (_depthBuffer) {
				pTabPolyClip->depth = p0->depth + int64(p1->depth - p0->depth) * dxClip / dx;
			}

			if (polyRenderType >= POLYGONTYPE_GOURAUD) {
				pTabPolyClip->intensity = (int16)(p0->intensity + (((p1->intensity - p0->intensity) * dxClip) / dx));
			}

			++pTabPolyClip;
			++newNbPoints;
		}
	}

	// copy first vertex to the end
	*pTabPolyClip = *offTabPoly[0];
	return newNbPoints;
}

int16 SoftwareRenderer::topClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices) {
	const Common::Rect &clip = _clip;
	ComputedVertex *pTabPolyClip = offTabPoly[1];
	ComputedVertex *pTabPoly = offTabPoly[0];
	int16 newNbPoints = 0;

	// invert the pointers to continue on the clipped vertices in the next method
	offTabPoly[0] = pTabPolyClip;
	offTabPoly[1] = pTabPoly;

	for (; numVertices > 0; --numVertices, pTabPoly++) {
		const ComputedVertex *p0 = pTabPoly;
		const ComputedVertex *p1 = p0 + 1;

		// clipFlag :
		// 0x00 : none clipped
		// 0x01 : point 0 clipped
		// 0x02 : point 1 clipped
		// 0x03 : both clipped
		uint8 clipFlag = (p1->y < clip.top) ? 2 : 0;

		if (p0->y < clip.top) {
			if (clipFlag) {
				continue; // both clipped, skip point 0
			}
			clipFlag |= 1;
		} else {
			// point 0 not clipped, store it
			*pTabPolyClip++ = *pTabPoly;
			++newNbPoints;
		}

		if (clipFlag) {
			// point 0 or 1 is clipped, apply clipping
			if (p1->y >= p0->y) {
				p0 = p1;
				p1 = pTabPoly;
			}

			const int32 dx = p1->x - p0->x;
			const int32 dy = p1->y - p0->y;
			const int32 dyClip = clip.top - p0->y;

			pTabPolyClip->x = (int16)(p0->x + ((dyClip * dx) / dy));
			pTabPolyClip->y = (int16)clip.top;
			if (_depthBuffer) {
				pTabPolyClip->depth = p0->depth + int64(p1->depth - p0->depth) * dyClip / dy;
			}

			if (polyRenderType >= POLYGONTYPE_GOURAUD) {
				pTabPolyClip->intensity = (int16)(p0->intensity + (((p1->intensity - p0->intensity) * dyClip) / dy));
			}

			++pTabPolyClip;
			++newNbPoints;
		}
	}

	// copy first vertex to the end
	*pTabPolyClip = *offTabPoly[0];
	return newNbPoints;
}

int16 SoftwareRenderer::bottomClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices) {
	const Common::Rect &clip = _clip;
	ComputedVertex *pTabPolyClip = offTabPoly[1];
	ComputedVertex *pTabPoly = offTabPoly[0];
	int16 newNbPoints = 0;

	// invert the pointers to continue on the clipped vertices in the next method
	offTabPoly[0] = pTabPolyClip;
	offTabPoly[1] = pTabPoly;

	for (; numVertices > 0; --numVertices, pTabPoly++) {
		const ComputedVertex *p0 = pTabPoly;
		const ComputedVertex *p1 = p0 + 1;

		// clipFlag :
		// 0x00 : none clipped
		// 0x01 : point 0 clipped
		// 0x02 : point 1 clipped
		// 0x03 : both clipped
		uint8 clipFlag = (p1->y > clip.bottom) ? 2 : 0;

		if (p0->y > clip.bottom) {
			if (clipFlag) {
				continue; // both clipped, skip point 0
			}
			clipFlag |= 1;
		} else {
			// point 0 not clipped, store it
			*pTabPolyClip++ = *pTabPoly;
			++newNbPoints;
		}

		if (clipFlag) {
			// point 0 or 1 is clipped, apply clipping
			if (p1->y >= p0->y) {
				p0 = p1;
				p1 = pTabPoly;
			}

			const int32 dx = p1->x - p0->x;
			const int32 dy = p1->y - p0->y;
			const int32 dyClip = clip.bottom - p0->y;

			pTabPolyClip->x = (int16)(p0->x + ((dyClip * dx) / dy));
			pTabPolyClip->y = (int16)clip.bottom;
			if (_depthBuffer) {
				pTabPolyClip->depth = p0->depth + int64(p1->depth - p0->depth) * dyClip / dy;
			}

			if (polyRenderType >= POLYGONTYPE_GOURAUD) {
				pTabPolyClip->intensity = (int16)(p0->intensity + (((p1->intensity - p0->intensity) * dyClip) / dy));
			}

			++pTabPolyClip;
			++newNbPoints;
		}
	}

	// copy first vertex to the end
	*pTabPolyClip = *offTabPoly[0];
	return newNbPoints;
}

int32 SoftwareRenderer::computePolyMinMax(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices, int16 &ymin, int16 &ymax) {
	int16 xmin = SCENE_SIZE_MAX;
	int16 xmax = SCENE_SIZE_MIN;

	ymin = SCENE_SIZE_MAX;
	ymax = SCENE_SIZE_MIN;

	ComputedVertex *pTabPoly = offTabPoly[0];
	for (int32 i = 0; i < numVertices; i++) {
		if (pTabPoly[i].x < xmin) {
			xmin = pTabPoly[i].x;
		}
		if (pTabPoly[i].x > xmax) {
			xmax = pTabPoly[i].x;
		}
		if (pTabPoly[i].y < ymin) {
			ymin = pTabPoly[i].y;
		}
		if (pTabPoly[i].y > ymax) {
			ymax = pTabPoly[i].y;
		}
	}

	const Common::Rect &clip = _clip;
	// no vertices
	if (ymin > ymax || xmax < clip.left || xmin > clip.right || ymax < clip.top || ymin > clip.bottom) {
		debug(10, "Clipped %i:%i:%i:%i, clip rect(%i:%i:%i:%i)", xmin, ymin, xmax, ymax, clip.left, clip.top, clip.right, clip.bottom);
		return 0;
	}

	pTabPoly[numVertices] = *offTabPoly[0];

	bool hasBeenClipped = false;

	int32 clippedNumVertices = numVertices;
	if (xmin < clip.left) {
		clippedNumVertices = leftClip(polyRenderType, offTabPoly, clippedNumVertices);
		if (!clippedNumVertices) {
			return 0;
		}

		hasBeenClipped = true;
	}

	if (xmax > clip.right) {
		clippedNumVertices = rightClip(polyRenderType, offTabPoly, clippedNumVertices);
		if (!clippedNumVertices) {
			return 0;
		}

		hasBeenClipped = true;
	}

	if (ymin < clip.top) {
		clippedNumVertices = topClip(polyRenderType, offTabPoly, clippedNumVertices);
		if (!clippedNumVertices) {
			return 0;
		}

		hasBeenClipped = true;
	}

	if (ymax > clip.bottom) {
		clippedNumVertices = bottomClip(polyRenderType, offTabPoly, clippedNumVertices);
		if (!clippedNumVertices) {
			return 0;
		}

		hasBeenClipped = true;
	}

	if (hasBeenClipped) {
		// search the new Ymin or Ymax
		ymin = 32767;
		ymax = -32768;

		for (int32 n = 0; n < clippedNumVertices; ++n) {
			if (offTabPoly[0][n].y < ymin) {
				ymin = offTabPoly[0][n].y;
			}

			if (offTabPoly[0][n].y > ymax) {
				ymax = offTabPoly[0][n].y;
			}
		}

		if (ymin >= ymax) {
			return 0; // No valid polygon after clipping
		}
	}

	return clippedNumVertices;
}

bool SoftwareRenderer::computePoly(int16 polyRenderType, const ComputedVertex *vertices, int32 numVertices, int16 &vtop, int16 &vbottom) {
	assert(numVertices < ARRAYSIZE(_clippedPolygonVertices1));
	for (int i = 0; i < numVertices; ++i) {
		_clippedPolygonVertices1[i] = vertices[i];
	}

	ComputedVertex *offTabPoly[] = {_clippedPolygonVertices1, _clippedPolygonVertices2};

	numVertices = computePolyMinMax(polyRenderType, offTabPoly, numVertices, vtop, vbottom);
	if (numVertices == 0) {
		return false;
	}

	ComputedVertex *pTabPoly = offTabPoly[0];
	ComputedVertex *p0;
	ComputedVertex *p1;
	int16 *pVertic = nullptr;
	int16 *pCoul;
	int32 incY = -1;
	int32 dx, dy, x, y, dc;
	int32 step, reminder;

	// Drawing lines between vertices
	for (; numVertices > 0; --numVertices, pTabPoly++) {
		pCoul = nullptr;
		p0 = pTabPoly;
		p1 = p0 + 1;

		dy = p1->y - p0->y;
		const bool leftEdge = dy > 0;
		if (dy == 0) {
			// forget same Y points
			continue;
		} else if (dy > 0) {
			// Y therefore goes down left buffer
			if (p0->x <= p1->x) {
				incY = 1;
			} else {
				p0 = p1;
				p1 = pTabPoly;
				incY = -1;
			}

			pVertic = &_tabVerticG[p0->y];

			if (polyRenderType >= POLYGONTYPE_GOURAUD) {
				pCoul = &_tabCoulG[p0->y];
			}
		} else if (dy < 0) {
			dy = -dy;

			if (p0->x <= p1->x) {
				p0 = p1;
				p1 = pTabPoly;
				incY = 1;
			} else {
				incY = -1;
			}

			pVertic = &_tabVerticD[p0->y];

			if (polyRenderType >= POLYGONTYPE_GOURAUD) {
				pCoul = &_tabCoulD[p0->y];
			}
		}

		dx = (p1->x - p0->x) << 16;

		step = dx / dy;
		reminder = ((dx % dy) >> 1) + 0x7FFF;

		dx = step >> 16; // recovery part high division (entire)
		step &= 0xFFFF;  // preserves lower part (mantissa)
		x = p0->x;

		for (y = dy; y >= 0; --y) {
			*pVertic = (int16)x;
			pVertic += incY;
			x += dx;
			reminder += step;
			if (reminder & 0xFFFF0000) {
				x += reminder >> 16;
				reminder &= 0xFFFF;
			}
		}

		if (_depthBuffer) {
			int64 *span = leftEdge ? _depthLeft.data() : _depthRight.data();
			int64 z = int64(p0->depth) * 65536;
			const int64 dz = (int64(p1->depth) - p0->depth) * 65536 / dy;
			int32 row = p0->y;
			for (int i = 0; i <= dy; ++i, row += incY, z += dz) {
				span[row] = z;
			}
		}

		if (pCoul) {
			dc = (p1->intensity - p0->intensity) << 8;
			step = dc / dy;
			reminder = ((((dc % dy) >> 1) + 0x7F) & 0xFF) | (p0->intensity << 8);

			for (y = dy; y >= 0; --y) {
				*pCoul = (int16)reminder;
				pCoul += incY;
				reminder += step;
			}
		}
	}

	return true;
}

void SoftwareRenderer::svgaPolyCopper(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, y);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];
	int32 sens = 1;

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;

		for (; xMin <= xMax; xMin++) {
			*pDest++ = (byte)color;
		}

		color += sens;
		if (!(color & 0xF)) {
			sens = -sens;
			if (sens < 0) {
				color += sens;
			}
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::svgaPolyBopper(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, y);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];
	int32 sens = 1;
	int32 line = 2;

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;

		for (; xMin <= xMax; xMin++) {
			*pDest++ = (byte)color;
		}

		line--;
		if (!line) {
			line = 2;
			color += sens;
			if (!(color & 0xF)) {
				sens = -sens;
				if (sens < 0) {
					color += sens;
				}
			}
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::svgaPolyTriste(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, vtop);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;

		for (; xMin <= xMax; xMin++) {
			*pDest++ = (byte)color;
		}

		pDestLine += screenWidth;
	}
}

#define ROL8(x, b) (byte)(((x) << (b)) | ((x) >> (8 - (b))))
#define ROL16(x, b) (((x) << (b)) | ((x) >> (16 - (b))))

void SoftwareRenderer::svgaPolyTele(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	int16 acc = 17371;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, vtop);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];
	uint16 col;

	color &= 0xFF;

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;
		col = xMin;

		for (; xMin <= xMax; xMin++) {
			col = ((col + acc) & 0xFF03) + (uint16)color;
			acc = ROL16(acc, 2) + 1;

			*pDest++ = (byte)col;
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::svgaPolyTrans(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, vtop);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];

	color &= 0xF0;

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;

		for (; xMin <= xMax; xMin++) {
			*pDest = (byte)color | (*pDest & 0x0F);
			pDest++;
		}

		pDestLine += screenWidth;
	}
}

// Used e.g for the legs of the horse or the ears of most characters
void SoftwareRenderer::svgaPolyTrame(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, vtop);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];
	int32 pair = 0;

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;

		xMax = ((xMax - xMin) + 1) / 2;
		if (xMax > 0) {
			pair ^= 1; // paire/impair
			if ((xMin & 1) ^ pair) {
				pDest++;
			}

			for (; xMax > 0; xMax--) {
				*pDest = (byte)color;
				pDest += 2;
			}
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::svgaPolyGouraud(int16 vtop, int16 Ymax) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	int32 start, end, step;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, y);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];
	const int16 *pCoulG = &_tabCoulG[y];
	const int16 *pCoulD = &_tabCoulD[y];

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		start = *pCoulG++;
		end = *pCoulD++;
		if (_fogColorTable) {
			start = (uint16)start;
			end = (uint16)end;
		}
		pDest = pDestLine + xMin;

		xMax -= xMin;

		if (xMax == 0) {
			*pDest = fogColor((end + start) >> 9);
		} else if (xMax <= 2) {
			pDest[xMax--] = fogColor(end >> 8);
			if (xMax) {
				pDest[xMax--] = fogColor((end + start) >> 9);
			}
			*pDest = fogColor(start >> 8);
		} else {
			step = (end - start) / xMax;

			for (; xMax >= 0; xMax--) {
				*pDest++ = fogColor(start >> 8);
				start += step;
			}
		}

		pDestLine += screenWidth;
	}
}

// used for the most of the heads of the characters and the horse body
void SoftwareRenderer::svgaPolyDith(int16 vtop, int16 Ymax) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	int32 start, end, step, delta;
	int16 impair;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, y);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];
	const int16 *pCoulG = &_tabCoulG[y];
	const int16 *pCoulD = &_tabCoulD[y];

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		start = *pCoulG++;
		end = *pCoulD++;
		if (_fogColorTable) {
			start = (uint16)start;
			end = (uint16)end;
		}
		pDest = pDestLine + xMin;

		xMax -= xMin;
		delta = _fogColorTable ? end - start : (int16)(end - start);

		if (xMax == 0) {
			// rcr ax,1
			*pDest = fogColor(((int32)end + start) >> 9);
		} else if (xMax <= 2) {
			step = start;

			if (xMax == 2) // if( !(xMax & 1) )
			{
				delta >>= 1;
				step &= 0xFF;
				step = start + ROL8(step, 1);
				*pDest++ = fogColor(step >> 8);
				start += delta;
			}

			step = start + (step & 0xFF);
			*pDest++ = fogColor(step >> 8);

			start += delta;
			step &= 0xFF;
			step = start + ROL8(step, 1);
			*pDest = fogColor(step >> 8);
		} else {
			delta /= xMax;
			step = start;
			impair = xMax & 1;
			xMax = (xMax + 1) >> 1;

			if (!impair) {
				step &= 0xFF;
				step = start + ROL8(step, xMax & 7);
				*pDest++ = fogColor(step >> 8);
				start += delta;
			}

			for (; xMax > 0; xMax--) {
				step &= 0xFF;
				step += start;
				*pDest++ = fogColor(step >> 8);
				start += delta;
				step &= 0xFF;
				step = start + ROL8(step, xMax & 7);
				*pDest++ = fogColor(step >> 8);
				start += delta;
			}
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::svgaPolyMarbre(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, y);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];

	// color contains 2 colors: 0xFF start, 0xFF00 end
	uint16 start = (color & 0xFF) << 8;
	uint16 end = color & 0xFF00;
	uint16 delta = end - start + 1; // delta intensity
	int32 step, dc;

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;

		dc = xMax - xMin;
		if (dc == 0) {
			// just one
			*pDest++ = (byte)(end >> 8);
		} else if (dc > 0) {
			step = delta / (dc + 1);
			color = start;

			for (; xMin <= xMax; xMin++) {
				*pDest++ = (byte)(color >> 8);
				color += step;
			}
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::svgaPolyTriche(int16 vtop, int16 Ymax, uint16 color) const {
	const int screenWidth = _target.pitch;
	int16 xMin, xMax;
	int16 y = vtop;
	byte *pDestLine = (uint8 *)_target.getBasePtr(0, y);
	byte *pDest;
	const int16 *pVerticG = &_tabVerticG[y];
	const int16 *pVerticD = &_tabVerticD[y];
	const int16 *pCoulG = &_tabCoulG[y];

	for (; y <= Ymax; y++) {
		xMin = *pVerticG++;
		xMax = *pVerticD++;
		pDest = pDestLine + xMin;

		color = fogColor((*pCoulG++) >> 8);
		for (; xMin <= xMax; xMin++) {
			*pDest++ = (byte)color;
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::drawPolygon(const CmdRenderPolygon &polygon, const ComputedVertex *vertices, int details) {
	int16 vtop, vbottom;
	if (computePoly(polygon.renderType, vertices, polygon.numVertices, vtop, vbottom)) {
		if (_depthBuffer) {
			fillDepthVertices(vtop, vbottom, polygon.renderType, polygon.colorIndex, details);
		} else {
			fillVertices(vtop, vbottom, polygon.renderType, polygon.colorIndex, details);
		}
	}
}

void SoftwareRenderer::fillDepthVertices(int16 vtop, int16 vbottom, uint8 renderType, uint16 color, int details) {
	_depthBackup.resize(_target.w * (vbottom - vtop + 1));
	for (int y = vtop; y <= vbottom; ++y) {
		const int left = _tabVerticG[y];
		const int right = _tabVerticD[y];
		if (left <= right) {
			memcpy(&_depthBackup[(y - vtop) * _target.w + left], _target.getBasePtr(left, y), right - left + 1);
		}
	}

	fillVertices(vtop, vbottom, renderType, color, details);

	for (int y = vtop; y <= vbottom; ++y) {
		const int left = _tabVerticG[y];
		const int right = _tabVerticD[y];
		if (left > right) {
			continue;
		}
		byte *pixel = (byte *)_target.getBasePtr(left, y);
		const byte *old = &_depthBackup[(y - vtop) * _target.w + left];
		int32 *depth = _depthBuffer + y * _target.w + left;
		int64 z = _depthLeft[y];
		const int64 dz = right > left ? (_depthRight[y] - z) / (right - left) : 0;
		for (int x = left; x <= right; ++x, ++pixel, ++old, ++depth, z += dz) {
			if ((z >> 16) > *depth) {
				*pixel = *old;
			} else if (_writeDepth && renderType != POLYGONTYPE_TRANS && (renderType != POLYGONTYPE_TRAME || *pixel != *old)) {
				*depth = z >> 16;
			}
		}
	}
}

void SoftwareRenderer::fillVertices(int16 vtop, int16 vbottom, uint8 renderType, uint16 color, int details) {
	switch (renderType) {
	case POLYGONTYPE_FLAT:
		svgaPolyTriste(vtop, vbottom, color);
		break;
	case POLYGONTYPE_TELE:
		if (details == 0) {
			svgaPolyTriste(vtop, vbottom, color);
		} else {
			svgaPolyTele(vtop, vbottom, color);
		}
		break;
	case POLYGONTYPE_COPPER:
		svgaPolyCopper(vtop, vbottom, color);
		break;
	case POLYGONTYPE_BOPPER:
		svgaPolyBopper(vtop, vbottom, color);
		break;
	case POLYGONTYPE_TRANS:
		svgaPolyTrans(vtop, vbottom, color);
		break;
	case POLYGONTYPE_TRAME: // raster
		svgaPolyTrame(vtop, vbottom, color);
		break;
	case POLYGONTYPE_GOURAUD:
		if (details == 0) {
			svgaPolyTriche(vtop, vbottom, color);
		} else {
			svgaPolyGouraud(vtop, vbottom);
		}
		break;
	case POLYGONTYPE_DITHER:
		if (details == 0) {
			svgaPolyTriche(vtop, vbottom, color);
		} else if (details == 1) {
			svgaPolyGouraud(vtop, vbottom);
		} else {
			svgaPolyDith(vtop, vbottom);
		}
		break;
	case POLYGONTYPE_MARBLE:
		svgaPolyMarbre(vtop, vbottom, color);
		break;
	default:
		warning("RENDER WARNING: Unsupported render type %d", renderType);
		break;
	}
}

bool SoftwareRenderer::computeSphere(int32 x, int32 y, int32 radius, int &vtop, int &vbottom) {
	if (radius <= 0) {
		return false;
	}
	int16 left = (int16)(x - radius);
	int16 right = (int16)(x + radius);
	int16 bottom = (int16)(y + radius);
	int16 top = (int16)(y - radius);
	const Common::Rect &clip = _clip;
	int16 cleft = clip.left;
	int16 cright = clip.right;
	int16 ctop = clip.top;
	int16 cbottom = clip.bottom;

	if (left <= cright && right >= cleft && bottom <= cbottom && top >= ctop) {
		if (left < cleft) {
			left = cleft;
		}
		if (bottom > cbottom) {
			bottom = cbottom;
		}
		if (right > cright) {
			right = cright;
		}
		if (top < ctop) {
			top = ctop;
		}

		int32 r = 0;
		int32 acc = -radius;

		while (r <= radius) {
			int32 x1 = x - radius;
			if (x1 < cleft) {
				x1 = cleft;
			}

			int32 x2 = x + radius;
			if (x2 > cright) {
				x2 = cright;
			}

			int32 ny = y - r;
			if ((ny >= ctop) && (ny <= cbottom)) {
				_tabVerticG[ny] = (int16)x1;
				_tabVerticD[ny] = (int16)x2;
			}

			ny = y + r;
			if ((ny >= ctop) && (ny <= cbottom)) {
				_tabVerticG[ny] = (int16)x1;
				_tabVerticD[ny] = (int16)x2;
			}

			if (acc < 0) {
				acc += r;
				if (acc >= 0) {
					x1 = x - r;
					if (x1 < cleft) {
						x1 = cleft;
					}

					x2 = x + r;
					if (x2 > cright) {
						x2 = cright;
					}

					ny = y - radius;
					if ((ny >= ctop) && (ny <= cbottom)) {
						_tabVerticG[ny] = (int16)x1;
						_tabVerticD[ny] = (int16)x2;
					}

					ny = y + radius;
					if ((ny >= ctop) && (ny <= cbottom)) {
						_tabVerticG[ny] = (int16)x1;
						_tabVerticD[ny] = (int16)x2;
					}

					--radius;
					acc -= radius;
				}
			}

			++r;
		}

		vtop = top;
		vbottom = bottom;

		return true;
	}

	return false;
}

void SoftwareRenderer::drawSphere(int x, int y, int radius, uint8 renderType, uint16 color, int details) {
	int vtop, vbottom;
	if (computeSphere(x, y, radius, vtop, vbottom)) {
		if (renderType == POLYGONTYPE_GOURAUD || renderType == POLYGONTYPE_DITHER) {
			for (int row = vtop; row <= vbottom; ++row) {
				_tabCoulG[row] = (color & 0xFF) << 8;
				_tabCoulD[row] = color & 0xFF00;
			}
		}
		if (_depthBuffer) {
			const int64 z = int64(_primitiveDepthStart) * 65536;
			for (int row = vtop; row <= vbottom; ++row) {
				_depthLeft[row] = z;
				_depthRight[row] = z;
			}
			fillDepthVertices(vtop, vbottom, renderType, color, details);
		} else {
			fillVertices(vtop, vbottom, renderType, color, details);
		}
	}
}

void SoftwareRenderer::fillHolomapTriangle(int16 *pDest, int32 x0, int32 y0, int32 x1, int32 y1) {
	uint32 dx, step, reminder;
	if (y0 > y1) {
		SWAP(x0, x1);
		SWAP(y0, y1);
	}

	y1 -= y0;
	pDest += y0;

	if (x0 <= x1) {
		dx = (x1 - x0) << 16;

		step = dx / y1;
		reminder = ((dx % y1) >> 1) + 0x7FFF;

		x1 = step >> 16;
		step &= 0xFFFF;

		for (; y1 >= 0; --y1) {
			*pDest++ = (int16)x0;
			x0 += x1;
			if (reminder & 0xFFFF0000) {
				x0 += reminder >> 16;
				reminder &= 0xFFFF;
			}
			reminder += step;
		}
	} else {
		dx = (x0 - x1) << 16;

		step = dx / y1;
		reminder = ((dx % y1) >> 1) + 0x7FFF;

		x1 = step >> 16;
		step &= 0xFFFF;

		for (; y1 >= 0; --y1) {
			*pDest++ = (int16)x0;
			x0 -= x1;
			if (reminder & 0xFFFF0000) {
				x0 += reminder >> 16;
				reminder &= 0xFFFF;
			}
			reminder -= step;
		}
	}
}

void SoftwareRenderer::fillHolomapTriangles(const ComputedVertex &vertex0, const ComputedVertex &vertex1, const ComputedVertex &texCoord0, const ComputedVertex &texCoord1, int32 &lymin, int32 &lymax) {
	const int32 y0 = vertex0.y;
	const int32 y1 = vertex1.y;

	if (y0 < y1) {
		if (y0 < lymin) {
			lymin = y0;
		}
		if (y1 > lymax) {
			lymax = y1;
		}
		fillHolomapTriangle(_tabVerticG.data(), vertex0.x, y0, vertex1.x, y1);
		fillHolomapTriangle(_tabCoulG.data(), (int32)(uint16)texCoord0.x, y0, (int32)(uint16)texCoord1.x, y1);
		fillHolomapTriangle(_taby0.data(), (int32)(uint16)texCoord0.y, y0, (int32)(uint16)texCoord1.y, y1);
	} else if (y0 > y1) {
		if (y0 > lymax) {
			lymax = y0;
		}
		if (y1 < lymin) {
			lymin = y1;
		}
		fillHolomapTriangle(_tabVerticD.data(), vertex0.x, y0, vertex1.x, y1);
		fillHolomapTriangle(_tabCoulD.data(), (int32)(uint16)texCoord0.x, y0, (int32)(uint16)texCoord1.x, y1);
		fillHolomapTriangle(_taby1.data(), (int32)(uint16)texCoord0.y, y0, (int32)(uint16)texCoord1.y, y1);
	}
}

void SoftwareRenderer::beginHolomap(const byte *image, uint32 size) {
	_holomapImage = size >= kHolomapTextureSize * kHolomapTextureSize ? image : nullptr;
}

void SoftwareRenderer::endHolomap() {
	_holomapImage = nullptr;
}

void SoftwareRenderer::drawHolomapTriangle(const ComputedVertex *vertexCoordinates, const ComputedVertex *textureCoordinates) {
	if (!_holomapImage) {
		return;
	}
	for (int i = 0; i < 3; ++i) {
		if (vertexCoordinates[i].y < 0 || vertexCoordinates[i].y >= _target.h) {
			return;
		}
	}
	int32 lymin = 32000;
	int32 lymax = -32000;
	fillHolomapTriangles(vertexCoordinates[0], vertexCoordinates[1], textureCoordinates[0], textureCoordinates[1], lymin, lymax);
	fillHolomapTriangles(vertexCoordinates[1], vertexCoordinates[2], textureCoordinates[1], textureCoordinates[2], lymin, lymax);
	fillHolomapTriangles(vertexCoordinates[2], vertexCoordinates[0], textureCoordinates[2], textureCoordinates[0], lymin, lymax);
	fillTextPolyNoClip(lymin, lymax);
}

void SoftwareRenderer::fillTextPolyNoClip(int32 yMin, int32 yMax) {
	if (yMin < 0 || yMin >= _target.h) {
		return;
	}
	const int screenWidth = _target.pitch;
	uint8 *pDestLine = (uint8 *)_target.getBasePtr(0, yMin);

	const int16 *pVerticG = &_tabVerticG[yMin];
	const int16 *pVerticD = &_tabVerticD[yMin];
	const uint16 *pU0 = (const uint16 *)&_tabCoulG[yMin];
	const uint16 *pV0 = (const uint16 *)&_taby0[yMin];
	const uint16 *pU1 = (const uint16 *)&_tabCoulD[yMin];
	const uint16 *pV1 = (const uint16 *)&_taby1[yMin];

	yMax -= yMin;

	for (; yMax >= 0; yMax--) {
		int16 xMin = *pVerticG++;
		int16 xMax = *pVerticD++;
		xMax -= xMin;

		uint32 u0, v0;
		int32 u, v;
		u = u0 = *pU0++;
		v = v0 = *pV0++;
		uint32 u1 = *pU1++;
		uint32 v1 = *pV1++;

		if (xMax > 0) {
			int32 ustep = ((int32)u1 - (int32)u0 + 1) / xMax;
			int32 vstep = ((int32)v1 - (int32)v0 + 1) / xMax;

			const int skip = MAX<int>(0, -xMin);
			const int end = MIN<int>(xMax, _target.w - xMin);
			u += skip * ustep;
			v += skip * vstep;
			for (int x = skip; x < end; ++x) {
				uint32 idx = ((u >> 8) & 0xFF) | (v & 0xFF00); // u0&0xFF00=column*256, v0&0xFF00 = line*256
				pDestLine[xMin + x] = _holomapImage[idx];

				u += ustep;
				v += vstep;
			}
		}

		pDestLine += screenWidth;
	}
}

void SoftwareRenderer::setBodyTexture(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) {
	_bodyAtlas = (atlas && atlasSize >= 65536) ? atlas : nullptr;
	_bodyClut = (clut && clutSize >= 16 * 256) ? clut : nullptr;
}

void SoftwareRenderer::drawTexturedPolygon(const CmdRenderTexturedPolygon &polygon, const ComputedVertex *vertices) {
	if (!_bodyAtlas || polygon.numVertices < 3) {
		return;
	}

	const int minClipX = MAX<int>(0, _clip.left);
	const int maxClipX = MIN<int>(_target.w - 1, _clip.right);
	const int minClipY = MAX<int>(0, _clip.top);
	const int maxClipY = MIN<int>(_target.h - 1, _clip.bottom);
	if (minClipX > maxClipX || minClipY > maxClipY) {
		return;
	}

	const uint32 maskX = polygon.repMask & 0xFF;
	const uint32 maskY = (polygon.repMask >> 8) & 0xFF;
	const int32 flatRow = CLIP<int32>(polygon.flatIntensity, 0, 15);
	const int32 pitch = _target.pitch;

	for (uint8 i = 1; i + 1 < polygon.numVertices; ++i) {
		const ComputedVertex &v0 = vertices[0];
		const ComputedVertex &v1 = vertices[i];
		const ComputedVertex &v2 = vertices[i + 1];

		const int32 area = (v0.x - v1.x) * (v2.y - v1.y) - (v0.y - v1.y) * (v2.x - v1.x);
		if (area == 0) {
			continue;
		}

		const int x0 = MAX<int>(minClipX, MIN<int>(v0.x, MIN<int>(v1.x, v2.x)));
		const int x1 = MIN<int>(maxClipX, MAX<int>(v0.x, MAX<int>(v1.x, v2.x)));
		const int y0 = MAX<int>(minClipY, MIN<int>(v0.y, MIN<int>(v1.y, v2.y)));
		const int y1 = MIN<int>(maxClipY, MAX<int>(v0.y, MAX<int>(v1.y, v2.y)));
		if (x0 > x1 || y0 > y1) {
			continue;
		}

		const int32 stepX0 = v2.y - v1.y;
		const int32 stepY0 = v1.x - v2.x;
		const int32 stepX1 = v0.y - v2.y;
		const int32 stepY1 = v2.x - v0.x;
		const int32 stepX2 = v1.y - v0.y;
		const int32 stepY2 = v0.x - v1.x;

		int32 w0Row = (x0 - v1.x) * (v2.y - v1.y) - (y0 - v1.y) * (v2.x - v1.x);
		int32 w1Row = (x0 - v2.x) * (v0.y - v2.y) - (y0 - v2.y) * (v0.x - v2.x);
		int32 w2Row = (x0 - v0.x) * (v1.y - v0.y) - (y0 - v0.y) * (v1.x - v0.x);

		byte *dstLine = (byte *)_target.getBasePtr(0, y0);
		for (int y = y0; y <= y1; ++y) {
			int32 w0 = w0Row;
			int32 w1 = w1Row;
			int32 w2 = w2Row;
			for (int x = x0; x <= x1; ++x) {
				const bool inside = (area > 0) ? (w0 >= 0 && w1 >= 0 && w2 >= 0) : (w0 <= 0 && w1 <= 0 && w2 <= 0);
				if (inside) {
					const int64 uFix = ((int64)w0 * v0.u + (int64)w1 * v1.u + (int64)w2 * v2.u) / area;
					const int64 vFix = ((int64)w0 * v0.v + (int64)w1 * v1.v + (int64)w2 * v2.v) / area;
					const uint32 tu = (uint32)(uFix >> 8) & maskX;
					const uint32 tv = (uint32)(vFix >> 8) & maskY;
					const byte texel = _bodyAtlas[(polygon.texOffset + (tv << 8) + tu) & 0xFFFF];
					int32 *depth = _depthBuffer ? &_depthBuffer[y * _target.w + x] : nullptr;
					const int32 z = depth ? (int64(w0) * v0.depth + int64(w1) * v1.depth + int64(w2) * v2.depth) / area : 0;
					if ((!polygon.chromaKey || texel != 0) && (!depth || z <= *depth)) {
						if (depth && _writeDepth) {
							*depth = z;
						}
						if (polygon.renderType == kTexturedSolid || !_bodyClut) {
							dstLine[x] = texel;
						} else if (polygon.renderType == kTexturedFlat) {
							dstLine[x] = _bodyClut[(flatRow << 8) | texel];
						} else {
							const int64 lSum = (int64)w0 * v0.intensity + (int64)w1 * v1.intensity + (int64)w2 * v2.intensity;
							const int32 lRow = CLIP<int32>((int32)((lSum + (area / 2)) / area), 0, 15);
							dstLine[x] = _bodyClut[(lRow << 8) | texel];
						}
					}
				}
				w0 += stepX0;
				w1 += stepX1;
				w2 += stepX2;
			}
			w0Row += stepY0;
			w1Row += stepY1;
			w2Row += stepY2;
			dstLine += pitch;
		}
	}
}

} // namespace TwinE
