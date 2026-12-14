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

	for (int y = top; y <= bottom; y++) {
		for (int x = left; x <= right; x++) {
			const double eAB = edgeFunction(a, b, x, y);
			const double eBC = edgeFunction(b, c, x, y);
			const double eCA = edgeFunction(c, a, x, y);

			if (eAB < 0.0 || eBC < 0.0 || eCA < 0.0)
				continue;

			if ((eAB == 0.0 && !tlAB) || (eBC == 0.0 && !tlBC) || (eCA == 0.0 && !tlCA))
				continue;

			const double la = eBC / area;
			const double lb = eCA / area;
			const double lc = eAB / area;
			const double u = la * a._u + lb * b._u + lc * c._u;
			const double v = la * a._v + lb * b._v + lc * c._v;
			const int tx = wrap((int)floor(u * texture._width), texture._width);
			const int ty = wrap((int)floor(v * texture._height), texture._height);
			const uint32 texel = texture.pixel(tx, ty);

			// stage 0: colour and alpha MODULATE (texture, diffuse)
			uint channels[4];

			for (int i = 0; i < 4; i++) {
				const int shift = 24 - 8 * i;
				const double diffuse = la * ((a._diffuse >> shift) & 0xFF) + lb * ((b._diffuse >> shift) & 0xFF) +
				                       lc * ((c._diffuse >> shift) & 0xFF);

				channels[i] = (uint)(((texel >> shift) & 0xFF) * (int)(diffuse + 0.5) / 255);
			}

			// SRCALPHA, INVSRCALPHA: a transparent texel leaves the pixel as it is
			const uint alpha = channels[0];

			if (!alpha)
				continue;

			uint32 *dest = reinterpret_cast<uint32 *>(screen.getBasePtr(x, y));
			const byte da = format.aLoss == 8 ? 0xFF : (*dest >> format.aShift) & 0xFF;
			const byte dr = (*dest >> format.rShift) & 0xFF;
			const byte dg = (*dest >> format.gShift) & 0xFF;
			const byte db = (*dest >> format.bShift) & 0xFF;

			*dest = format.ARGBToColor(da, (channels[1] * alpha + dr * (255 - alpha) + 127) / 255,
			                           (channels[2] * alpha + dg * (255 - alpha) + 127) / 255,
			                           (channels[3] * alpha + db * (255 - alpha) + 127) / 255);

			changed.extend(Common::Rect(x, y, x + 1, y + 1));
		}
	}
}

} // End of anonymous namespace

// IDirect3DDevice8::DrawPrimitiveUP (vtable 288) of a strip of two triangles
void dxDrawStrip(const DxTexture &texture, const DxVertex *vertices) {
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;

	if (texture._pixels.empty() || screen.format.bytesPerPixel != 4)
		return;

	Common::Rect changed;

	drawTriangle(screen, texture, vertices[0], vertices[1], vertices[2], changed);
	drawTriangle(screen, texture, vertices[2], vertices[1], vertices[3], changed);

	if (!changed.isEmpty())
		g_ngi->presentRect(changed.left, changed.top, changed.width(), changed.height());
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
		const Graphics::PixelFormat argb(4, 8, 8, 8, 8, 16, 8, 0, 24);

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
		warning("STUB/untested: dxCreateTextureFromFile: %s is not a TGA picture", name.c_str());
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
