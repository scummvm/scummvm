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

#include "common/textconsole.h"
#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/repository.h"

namespace NGI {

namespace Vladimir {

namespace {

// the largest texture of the device (D3DCAPS8 MaxTextureWidth/Height, the exe asks the device)
const int kMaxTextureSize = 4096;

// dword_531044: the bytes of the textures of the device
int g_textureMemory = 0;

} // End of anonymous namespace

CDxTexture::CDxTexture(const CDxTexture &src) {
	assign(src);
}

CDxTexture::CDxTexture(Texture *texture) {
	reset();
	create(texture);
}

CDxTexture::~CDxTexture() {
	if (!_texture)
		return;

	// the texture of the device goes with its last reference
	if (_texture.unique())
		g_textureMemory -= 4 * _textureWidth * _textureHeight;

	_texture.reset();
}

void CDxTexture::assign(const CDxTexture &src) {
	_width = src._width;
	_height = src._height;
	_offsetX = src._offsetX;
	_offsetY = src._offsetY;
	_u0 = src._u0;
	_u1 = src._u1;
	_v0 = src._v0;
	_v1 = src._v1;
	_texture = src._texture;
	_textureWidth = src._textureWidth;
	_textureHeight = src._textureHeight;
}

void CDxTexture::reset() {
	_width = 0.0f;
	_height = 0.0f;
	_offsetX = 0.0f;
	_offsetY = 0.0f;
	_u0 = 0.0f;
	_u1 = 1.0f;
	_v0 = 0.0f;
	_v1 = 1.0f;
	_texture.reset();
	_textureWidth = 0;
	_textureHeight = 0;
}

bool CDxTexture::create(Texture *texture) {
	const Bitmap *pixels = texture->getPixelData();

	// guard: the original reads the pixel data without a test
	if (!pixels) {
		reset();

		return false;
	}

	bool runLength = false;

	if (pixels->_type == (int)MKTAG('C', 'B', 0x80, 0x08)) {
		texture->toRaw();
		runLength = true;
	}

	if (pixels->_type != (int)MKTAG('C', 'B', 0x88, 0x88) || !Lostpilots::getProjectFlags() || !pixels->_surface) {
		reset();

		return false;
	}

	const int width = pixels->_width;
	const int height = pixels->_height;
	const int textureWidth = Lostpilots::nextPowerOfTwo(width);
	const int textureHeight = Lostpilots::nextPowerOfTwo(height);

	_width = (float)textureWidth;
	_height = (float)textureHeight;

	if (_width <= 0.0f || textureWidth > kMaxTextureSize || _height <= 0.0f || textureHeight > kMaxTextureSize) {
		reset();

		return false;
	}

	Lostpilots::DxTexturePtr dxTexture(new Lostpilots::DxTexture(textureWidth, textureHeight));

	g_textureMemory = (int)(int64)((double)(_width * _height * 4.0f) + (double)g_textureMemory);

	_texture = dxTexture;
	_offsetX = 0.0f;
	_offsetY = 0.0f;
	_u0 = 0.0f;
	_v0 = 0.0f;
	_u1 = (float)((double)width / (double)_width);
	_v1 = (float)((double)height / (double)_height);

	// the rows of the bitmap, top first, as texels
	const Graphics::ManagedSurface &surface = *pixels->_surface;
	const bool argb = surface.format == Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24);

	for (int y = 0; y < height; y++) {
		uint32 *dest = dxTexture->_pixels.data() + y * textureWidth;
		const uint32 *src = reinterpret_cast<const uint32 *>(surface.getBasePtr(0, y));

		for (int x = 0; x < width; x++) {
			if (argb) {
				dest[x] = Lostpilots::dxTexelFromColor(src[x]);
			} else {
				byte a, r, g, b;

				surface.format.colorToARGB(src[x], a, r, g, b);
				dest[x] = Lostpilots::dxTexelFromColor(((uint32)a << 24) | ((uint32)r << 16) | ((uint32)g << 8) | b);
			}
		}
	}

	if (runLength)
		texture->toRle();

	_textureHeight = (int)_height;
	_textureWidth = (int)_width;
	_width = (float)width;
	_height = (float)height;

	return true;
}

// CDxTexture draw (466260): a strip of two triangles with the states of Ngi32 vrtBind
void CDxTexture::draw(int x, int y) const {
	const float px = (float)x;
	const float py = (float)y;
	const float x0 = (float)((double)_offsetX - 0.5 + px);
	const float x1 = (float)((double)px + _width + _offsetX + 0.5);
	const float y0 = (float)((double)_offsetY - 0.5 + py);
	const float y1 = (float)((double)_height + _offsetY + py + 0.5);
	Lostpilots::DxVertex vertices[4];

	Lostpilots::dxQuad(vertices, x0, y0, x1, y1, _u0, _v0, _u1, _v1);

	if (_texture)
		Lostpilots::dxDrawStrip(*_texture, vertices);
}

// gfx_createTextureFromRepoFile (4A11F0)
bool gfxCreateTextureFromRepoFile(const Common::String &name, Lostpilots::DxTexturePtr &texture) {
	if (!Lostpilots::getProjectFlags())
		return false;

	Lostpilots::DxTexturePtr loaded = Lostpilots::dxCreateTextureFromFile(name);

	if (!loaded)
		return false;

	texture = loaded;

	return true;
}

// gfx_copyTextureLevelToSurface (4A1330): the texture has the level 0 only (one mip level)
bool gfxCopyTextureLevelToSurface(const Lostpilots::DxTexture &texture, int level, Lostpilots::DxTexturePtr &surface) {
	if (level != 0)
		return false;

	surface = Lostpilots::DxTexturePtr(new Lostpilots::DxTexture(texture));

	return true;
}

// gfx_scaleSurfaceAlpha (4A1410)
bool gfxScaleSurfaceAlpha(const Lostpilots::DxTexture *surface, float alpha, int level, Lostpilots::DxTexture *texture) {
	if (!texture || !surface || level != 0)
		return false;

	const uint count = MIN(texture->_pixels.size(), surface->_pixels.size());

	for (uint i = 0; i < count; i++) {
		const double value = (double)Lostpilots::dxTexelAlpha(surface->_pixels[i]) * alpha;

		texture->_pixels[i] = Lostpilots::dxTexelSetAlpha(texture->_pixels[i], (uint32)(int64)(value + (value < 0.0 ? -0.5 : 0.5)));
	}

	return true;
}

} // End of namespace Vladimir

} // End of namespace NGI
