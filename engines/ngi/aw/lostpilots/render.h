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

#ifndef NGI_LOSTPILOTS_RENDER_H
#define NGI_LOSTPILOTS_RENDER_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/scummsys.h"

// The Direct3D 8 draws of lostpilots.exe as software.
// Everything the exe draws with IDirect3DDevice8 is a triangle strip of four vertices with one
// texture, into the same back buffer as the Ngi32 32 bit virtual screen.

namespace NGI {

namespace Lostpilots {

/** The format of texels and screen: the one of the blit code of ScummVM */
inline Graphics::PixelFormat dxFormat() {
	return Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0);
}

/** A D3DCOLOR 0xAARRGGBB as a texel */
inline uint32 dxTexelFromColor(uint32 color) {
	return (color << 8) | (color >> 24);
}

inline byte dxTexelAlpha(uint32 texel) {
	return texel & 0xFF;
}

inline uint32 dxTexelSetAlpha(uint32 texel, uint32 alpha) {
	return (texel & 0xFFFFFF00) | (alpha & 0xFF);
}

/** A Direct3D 8 texture of the exe: A8R8G8B8, size as created (powers of two for tiles) */
struct DxTexture {
	int _width = 0;
	int _height = 0;
	/** 0xAARRGGBB */
	Common::Array<uint32> _pixels;

	DxTexture(int width, int height);
	uint32 pixel(int x, int y) const { return _pixels[y * _width + x]; }
};

typedef Common::SharedPtr<DxTexture> DxTexturePtr;

/** CAwPicture tile record (36 bytes): the part of the picture in one texture */
struct DxTile {
	float _x = 0;
	float _y = 0;
	float _width = 0;
	float _height = 0;
	float _u0 = 0;
	float _v0 = 0;
	float _u1 = 1.0f;
	float _v1 = 1.0f;
	DxTexturePtr _texture;
};

/** A vertex of the exe: FVF 322 (x, y, z, diffuse, u, v) and 324 (x, y, z, rhw, diffuse, u, v) */
struct DxVertex {
	float _x = 0;
	float _y = 0;
	float _z = 0.1f;
	uint32 _diffuse = 0xFFFFFFFF;
	float _u = 0;
	float _v = 0;
};

// DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices) with the states of Ngi32 vrtBind (10005540):
// alpha blend (SRCALPHA, INVSRCALPHA), no lighting, MODULATE, point filter, no depth test

void dxDrawStrip(const DxTexture &texture, const DxVertex *vertices);

/** The four vertices of a quad in the order of the exe (x0,y1) (x0,y0) (x1,y1) (x1,y0) */
void dxQuad(DxVertex *vertices, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, uint32 diffuse = 0xFFFFFFFF, float z = 0.1f);

/** D3DXCreateTextureFromFileInMemoryEx: the TGA of a repository file (alpha 255 if none) */
DxTexturePtr dxCreateTextureFromFile(const Common::String &name);

/** D3DXLoadSurfaceFromSurface (D3DX_FILTER_NONE) of a rectangle of src into a new texture */
DxTexturePtr dxCopyRect(const DxTexture &src, int left, int top, int right, int bottom, int width, int height);

/** The size D3DXCreateTexture gives a texture: the next power of two that is not smaller */
int roundUpPowerOfTwo(int value);
/** The texture of a file as D3DXCreateTextureFromFileInMemoryEx makes it (power of two size) */
DxTexturePtr dxPadToPowerOfTwo(const DxTexture &src);

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
