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

#include "common/memstream.h"
#include "graphics/managed_surface.h"
#include "image/tga.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/render.h"

namespace NGI {

namespace Lostpilots {

DxTexture::DxTexture(int width, int height) : _width(width), _height(height) {
	_pixels.resize(width * height);
}

int roundUpPowerOfTwo(int value) {
	int result = 1;

	while (result < value)
		result <<= 1;

	return result;
}

DxTexturePtr dxPadToPowerOfTwo(const DxTexture &src) {
	return dxCopyRect(src, 0, 0, src._width, src._height, roundUpPowerOfTwo(src._width), roundUpPowerOfTwo(src._height));
}

void dxQuad(DxVertex *vertices, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, uint32 diffuse, float z) {
	const float xs[4] = { x0, x0, x1, x1 };
	const float ys[4] = { y1, y0, y1, y0 };
	const float us[4] = { u0, u0, u1, u1 };
	const float vs[4] = { v1, v0, v1, v0 };

	for (int i = 0; i < 4; i++) {
		vertices[i]._x = xs[i];
		vertices[i]._y = ys[i];
		vertices[i]._z = z;
		vertices[i]._diffuse = diffuse;
		vertices[i]._u = us[i];
		vertices[i]._v = vs[i];
	}
}

namespace {

int wrap(int value, int size) {
	value %= size;

	return value < 0 ? value + size : value;
}

double edgeFunction(const DxVertex &p, const DxVertex &q, double x, double y) {
	return ((double)q._x - p._x) * (y - p._y) - ((double)q._y - p._y) * (x - p._x);
}

// An edge function of 0 counts when the edge is a top or a left one (clockwise on screen)
bool isTopLeft(const DxVertex &p, const DxVertex &q) {
	const double dx = (double)q._x - p._x;
	const double dy = (double)q._y - p._y;

	return (dy == 0.0 && dx > 0.0) || dy < 0.0;
}

// One triangle: counter clockwise ones are culled (D3DCULL_CCW), pixel centres at integer
// coordinates, top left fill rule, linear u, v and diffuse
void drawTriangle(Graphics::ManagedSurface &screen, const DxTexture &texture, const DxVertex &a, const DxVertex &b,
                  const DxVertex &c, Common::Rect &changed) {
	const double area = edgeFunction(a, b, c._x, c._y);

	if (area <= 0.0)
		return;

	const int left = MAX(0, (int)ceil(MIN(a._x, MIN(b._x, c._x))));
	const int right = MIN(screen.w - 1, (int)floor(MAX(a._x, MAX(b._x, c._x))));
	const int top = MAX(0, (int)ceil(MIN(a._y, MIN(b._y, c._y))));
	const int bottom = MIN(screen.h - 1, (int)floor(MAX(a._y, MAX(b._y, c._y))));
	const bool tlAB = isTopLeft(a, b);
	const bool tlBC = isTopLeft(b, c);
	const bool tlCA = isTopLeft(c, a);
	const Graphics::PixelFormat &format = screen.format;
	const uint rShift = format.rShift;
	const uint gShift = format.gShift;
	const uint bShift = format.bShift;
	// the alpha of the screen is kept as it is, or 0xFF without alpha bits
	const uint32 aMask = format.aLoss == 8 ? 0 : (0xFFu << format.aShift);

	// the edge functions as edgeFunction() computes them, with the per row part taken out of the loop
	const double abDx = (double)b._x - a._x;
	const double abDy = (double)b._y - a._y;
	const double bcDx = (double)c._x - b._x;
	const double bcDy = (double)c._y - b._y;
	const double caDx = (double)a._x - c._x;
	const double caDy = (double)a._y - c._y;
	const int texWidth = texture._width;
	const int texHeight = texture._height;
	const uint32 *pixels = texture._pixels.data();
	// the texels have the format of the screen: alpha, red, green, blue
	const int texelShifts[4] = { 0, 24, 16, 8 };
	bool flatDiffuse = true;

	for (int i = 0; i < 4; i++) {
		const int shift = 24 - 8 * i;

		if (((a._diffuse >> shift) & 0xFF) != ((b._diffuse >> shift) & 0xFF) ||
		    ((a._diffuse >> shift) & 0xFF) != ((c._diffuse >> shift) & 0xFF))
			flatDiffuse = false;
	}

	for (int y = top; y <= bottom; y++) {
		const double abRow = abDx * ((double)y - a._y);
		const double bcRow = bcDx * ((double)y - b._y);
		const double caRow = caDx * ((double)y - c._y);
		uint32 *destRow = reinterpret_cast<uint32 *>(screen.getBasePtr(0, y));
		int rowLeft = right + 1;
		int rowRight = -1;

		for (int x = left; x <= right; x++) {
			const double eAB = abRow - abDy * ((double)x - a._x);
			const double eBC = bcRow - bcDy * ((double)x - b._x);
			const double eCA = caRow - caDy * ((double)x - c._x);

			if (eAB < 0.0 || eBC < 0.0 || eCA < 0.0)
				continue;

			if ((eAB == 0.0 && !tlAB) || (eBC == 0.0 && !tlBC) || (eCA == 0.0 && !tlCA))
				continue;

			const double la = eBC / area;
			const double lb = eCA / area;
			const double lc = eAB / area;
			const double u = la * a._u + lb * b._u + lc * c._u;
			const double v = la * a._v + lb * b._v + lc * c._v;
			int tx = (int)floor(u * texWidth);
			int ty = (int)floor(v * texHeight);

			if (tx < 0 || tx >= texWidth)
				tx = wrap(tx, texWidth);

			if (ty < 0 || ty >= texHeight)
				ty = wrap(ty, texHeight);

			const uint32 texel = pixels[ty * texWidth + tx];

			// stage 0: colour and alpha MODULATE (texture, diffuse)
			uint channels[4];

			for (int i = 0; i < 4; i++) {
				const int shift = 24 - 8 * i;
				int diffuse;

				if (flatDiffuse) {
					// the weights add up to 1, so the rounded sum is the vertex value
					diffuse = (a._diffuse >> shift) & 0xFF;
				} else {
					diffuse = (int)(la * ((a._diffuse >> shift) & 0xFF) + lb * ((b._diffuse >> shift) & 0xFF) +
					                lc * ((c._diffuse >> shift) & 0xFF) + 0.5);
				}

				channels[i] = (uint)(((texel >> texelShifts[i]) & 0xFF) * diffuse / 255);
			}

			// SRCALPHA, INVSRCALPHA: a transparent texel leaves the pixel as it is
			const uint alpha = channels[0];

			if (!alpha)
				continue;

			uint32 *dest = destRow + x;

			if (alpha == 255) {
				// (c * 255 + d * 0 + 127) / 255 is c
				*dest = (*dest & aMask) | (channels[1] << rShift) | (channels[2] << gShift) | (channels[3] << bShift);
			} else {
				const uint dr = (*dest >> rShift) & 0xFF;
				const uint dg = (*dest >> gShift) & 0xFF;
				const uint db = (*dest >> bShift) & 0xFF;

				*dest = (*dest & aMask) | (((channels[1] * alpha + dr * (255 - alpha) + 127) / 255) << rShift) |
				        (((channels[2] * alpha + dg * (255 - alpha) + 127) / 255) << gShift) |
				        (((channels[3] * alpha + db * (255 - alpha) + 127) / 255) << bShift);
			}

			if (x < rowLeft)
				rowLeft = x;

			rowRight = x;
		}

		if (rowRight >= rowLeft)
			changed.extend(Common::Rect(rowLeft, y, rowRight + 1, y + 1));
	}
}

} // End of anonymous namespace

namespace {

// A strip made by dxQuad() with one diffuse colour and the texture used once: the pixels of the
// rectangle (pixel centres at integer coordinates, left and top edge in) go to the blit code of
// ScummVM. Returns false when the quad needs the triangle fill.
bool drawQuadBlit(Graphics::ManagedSurface &screen, const DxTexture &texture, const DxVertex *v) {
	const float x0 = v[1]._x;
	const float x1 = v[2]._x;
	const float y0 = v[1]._y;
	const float y1 = v[0]._y;
	const float u0 = v[1]._u;
	const float u1 = v[2]._u;
	const float v0 = v[1]._v;
	const float v1 = v[0]._v;

	if (v[0]._x != x0 || v[3]._x != x1 || v[2]._y != y1 || v[3]._y != y0 || v[0]._u != u0 || v[3]._u != u1 ||
	    v[0]._v != v1 || v[2]._v != v1 || v[3]._v != v0 || v[2]._u != u1 || v[3]._v != v0)
		return false;

	if (x1 <= x0 || y1 <= y0 || u0 < 0.0f || v0 < 0.0f || u1 > 1.0f || v1 > 1.0f || u1 <= u0 || v1 <= v0)
		return false;

	for (int i = 1; i < 4; i++) {
		if (v[i]._diffuse != v[0]._diffuse)
			return false;
	}

	const int dx0 = (int)ceil(x0);
	const int dx1 = (int)ceil(x1);
	const int dy0 = (int)ceil(y0);
	const int dy1 = (int)ceil(y1);

	if (dx1 <= dx0 || dy1 <= dy0)
		return true;

	// the texel of every column and row (point sampling), as runs that step one texel per pixel
	struct Run {
		int _dest;
		int _src;
		int _length;
	};

	Common::Array<Run> columns, rows;

	for (int pass = 0; pass < 2; pass++) {
		const int d0 = pass ? dy0 : dx0;
		const int d1 = pass ? dy1 : dx1;
		const float p0 = pass ? y0 : x0;
		const float p1 = pass ? y1 : x1;
		const float t0 = pass ? v0 : u0;
		const float t1 = pass ? v1 : u1;
		const int size = pass ? texture._height : texture._width;
		const int limit = pass ? screen.h : screen.w;
		Common::Array<Run> &runs = pass ? rows : columns;

		for (int d = MAX(d0, 0); d < MIN(d1, limit); d++) {
			const int t = (int)floor((t0 + (d - p0) / (p1 - p0) * (t1 - t0)) * size);

			if (t < 0 || t >= size)
				return false;

			if (!runs.empty() && runs.back()._src + runs.back()._length == t && runs.back()._dest + runs.back()._length == d) {
				runs.back()._length++;
			} else {
				if (runs.size() >= 4)
					return false;

				Run run = { d, t, 1 };

				runs.push_back(run);
			}
		}
	}

	if (columns.empty() || rows.empty())
		return true;

	const Graphics::PixelFormat argb = dxFormat();
	Graphics::Surface surface;

	surface.init(texture._width, texture._height, texture._width * 4, const_cast<uint32 *>(texture._pixels.data()), argb);

	const uint32 diffuse = v[0]._diffuse;
	const uint colorMod = MS_ARGB(diffuse >> 24, (diffuse >> 16) & 0xFF, (diffuse >> 8) & 0xFF, diffuse & 0xFF);

	// an opaque texture drawn opaque is copied, the blending of the blit code would take a level off
	bool opaque = (diffuse >> 24) == 0xFF;

	for (uint k = 0; opaque && k < columns.size(); k++) {
		for (uint r = 0; opaque && r < rows.size(); r++) {
			for (int y = rows[r]._src; opaque && y < rows[r]._src + rows[r]._length; y++) {
				const uint32 *line = texture._pixels.data() + y * texture._width + columns[k]._src;

				for (int x = 0; x < columns[k]._length; x++) {
					if (dxTexelAlpha(line[x]) != 0xFF) {
						opaque = false;
						break;
					}
				}
			}
		}
	}

	for (uint r = 0; r < rows.size(); r++) {
		for (uint c = 0; c < columns.size(); c++) {
			const Common::Rect src(columns[c]._src, rows[r]._src, columns[c]._src + columns[c]._length, rows[r]._src + rows[r]._length);

			screen.blendBlitFrom(surface, src, Common::Point(columns[c]._dest, rows[r]._dest), Graphics::FLIP_NONE, colorMod,
			                     Graphics::BLEND_NORMAL, opaque ? Graphics::ALPHA_OPAQUE : Graphics::ALPHA_FULL);
		}
	}

	return true;
}

} // End of anonymous namespace

// IDirect3DDevice8::DrawPrimitiveUP (vtable 288) of a strip of two triangles
void dxDrawStrip(const DxTexture &texture, const DxVertex *vertices) {
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;

	if (texture._pixels.empty() || screen.format.bytesPerPixel != 4)
		return;

	if (drawQuadBlit(screen, texture, vertices))
		return;

	Common::Rect changed;

	drawTriangle(screen, texture, vertices[0], vertices[1], vertices[2], changed);
	drawTriangle(screen, texture, vertices[2], vertices[1], vertices[3], changed);

}

// D3DXCreateTextureFromFileInMemoryEx of a repository file (TGA only)
DxTexturePtr dxCreateTextureFromFile(const Common::String &name) {
	int size = 0;
	byte *data = loadRepositoryFile(name.c_str(), &size);

	if (!data)
		return DxTexturePtr();

	Common::MemoryReadStream stream(data, size, DisposeAfterUse::NO);
	Image::TGADecoder decoder;
	DxTexturePtr texture;

	if (decoder.loadStream(stream) && decoder.getSurface()) {
		const Graphics::Surface &surface = *decoder.getSurface();
		const Graphics::PixelFormat argb = dxFormat();

		texture.reset(new DxTexture(surface.w, surface.h));

		for (int y = 0; y < surface.h; y++) {
			for (int x = 0; x < surface.w; x++) {
				byte a, r, g, b;
				const uint32 pixel = surface.getPixel(x, y);

				surface.format.colorToARGB(pixel, a, r, g, b);
				texture->_pixels[y * surface.w + x] = argb.ARGBToColor(surface.format.aBits() ? a : 0xFF, r, g, b);
			}
		}
	} else {
		warning("STUB/untested: dxCreateTextureFromFile: %s is not a TGA picture", transCyrillic(name));
	}

	freeRepositoryFile(data);

	return texture;
}

// D3DXLoadSurfaceFromSurface (D3DX_FILTER_NONE) of a rectangle into a texture of width x height
DxTexturePtr dxCopyRect(const DxTexture &src, int left, int top, int right, int bottom, int width, int height) {
	DxTexturePtr texture(new DxTexture(width, height));

	for (int y = top; y < bottom && y - top < height; y++) {
		for (int x = left; x < right && x - left < width; x++) {
			if (x >= 0 && y >= 0 && x < src._width && y < src._height)
				texture->_pixels[(y - top) * width + (x - left)] = src.pixel(x, y);
		}
	}

	return texture;
}

} // End of namespace Lostpilots

} // End of namespace NGI
