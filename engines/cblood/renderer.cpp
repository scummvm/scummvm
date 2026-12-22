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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "cblood/renderer.h"
#include "common/endian.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/paletteman.h"
#include "graphics/scaler/aspect.h"

namespace CBlood {

static void decodeColor(uint16 color, byte *rgb) {
	rgb[0] = ((color >> 8) & 7) * 0x22;
	rgb[1] = ((color >> 4) & 7) * 0x22;
	rgb[2] = (color & 7) * 0x22;
}

Renderer::Renderer(OSystem &system)
	: showBorder(false),
	  shownImage(Planar::kTitle),
	  splitPalette(false),
	  rasterActive(false),
	  _system(&system) {
	memset(rasterRows, 0, sizeof(rasterRows));
	memset(screen, 0, sizeof(screen));
	memset(creature, 0, sizeof(creature));
	memset(cockpit, 0, sizeof(cockpit));
	memset(backup, 0, sizeof(backup));
	memset(palettes, 0, sizeof(palettes));
	memset(currentPalette, 0, sizeof(currentPalette));
}

void Renderer::present() {
	const int pitch = showBorder ? kOutputWidth : 320;
	byte *pixels = _pixels + (showBorder ? kBorderTop * pitch + kBorderX : 0);
	decodeScreen(shownImage == Planar::kCreature ? creature : screen, pixels, pitch);

	if (rasterActive) {
		presentRaster(pixels, pitch);
	} else {
		memset(_borderRows, 0, sizeof(_borderRows));

		if (splitPalette) {
			for (int y = splitFirstRow; y < splitEndRow; ++y) {
				_borderRows[y] = 16;
				byte *row = pixels + y * pitch;

				for (int x = 0; x < 320; ++x)
					row[x] |= 16;
			}
		}
	}

	if (showBorder)
		presentBorder();
	else
		_system->copyRectToScreen(pixels, pitch, 0, 0, 320, 200);
	_system->updateScreen();
}

void Renderer::publishPalette(const byte *rgb, uint start, uint count) {
	memcpy(_rgbPalette + start * 3, rgb, count * 3);

	if (_system->getScreenFormat().bytesPerPixel == 1)
		_system->getPaletteManager()->setPalette(rgb, start, count);
}

void Renderer::presentBorder() {
	memset(_pixels, _borderRows[0], kBorderTop * kOutputWidth);

	for (int y = 0; y < 200; ++y) {
		byte *row = _pixels + (y + kBorderTop) * kOutputWidth;
		memset(row, _borderRows[y], kBorderX);
		memset(row + kBorderX + 320, _borderRows[y], kBorderX);
	}

	memset(_pixels + (kBorderTop + 200) * kOutputWidth, _borderRows[199], kBorderTop * kOutputWidth);

	const Graphics::PixelFormat format = _system->getScreenFormat();
	byte *output = _pixels;
	int pitch = kOutputWidth;

	if (format.bytesPerPixel == 2) {
		uint16 colors[256];
		for (uint i = 0; i < 256; ++i)
			colors[i] = format.RGBToColor(_rgbPalette[i * 3], _rgbPalette[i * 3 + 1], _rgbPalette[i * 3 + 2]);

		for (uint i = 0; i < kOutputWidth * kOutputHeight; ++i)
			_rgbPixels[i] = colors[_pixels[i]];

		output = reinterpret_cast<byte *>(_rgbPixels);
		pitch *= 2;
	}
#ifdef USE_ASPECT
	if (stretchBorder())
		stretch200To240(output, pitch, kOutputWidth, kOutputHeight, 0, 0, 0,
				_system->getFeatureState(OSystem::kFeatureFilteringMode), format);
#endif
	_system->copyRectToScreen(output, pitch, 0, 0, kOutputWidth, outputHeight());
}

void Renderer::clearRasterPalette() {
	rasterActive = false;
	setPalette(currentPalette);
}

void Renderer::presentRaster(byte *pixels, int pitch) {
	int16 indices[512];
	memset(indices, -1, sizeof(indices));
	byte rgb[256 * 3];
	uint count = 0;

	for (int row = 0; row < 200; ++row) {
		byte mapping[16];
		for (int entry = 0; entry < 16; ++entry) {
			const uint16 color = rasterRows[row][entry] & 0x777;
			const uint index = ((color & 0x700) >> 2) | ((color & 0x70) >> 1) | (color & 7);

			if (indices[index] < 0) {
				if (count == 256)
					error("CBlood: raster palette exceeds 256 colors");

				indices[index] = count;
				decodeColor(color, rgb + count * 3);
				++count;
			}

			mapping[entry] = (byte)indices[index];
		}

		_borderRows[row] = mapping[0];

		for (int x = 0; x < 320; ++x)
			pixels[x] = mapping[pixels[x]];

		pixels += pitch;
	}

	publishPalette(rgb, 0, count);
}

void Renderer::setPalette(const uint16 *colors) {
	byte rgb[48];

	for (int i = 0; i < 16; ++i) {
		currentPalette[i] = colors[i];
		decodeColor(colors[i], rgb + i * 3);
	}

	publishPalette(rgb, 0, 16);
}

void Renderer::decodeScreen(const byte *src, byte *dst, int pitch) const {
	for (int y = 0; y < 200; ++y) {
		for (int x = 0; x < 320; x += 16, src += 8) {
			const uint16 p0 = READ_BE_UINT16(src);
			const uint16 p1 = READ_BE_UINT16(src + 2);
			const uint16 p2 = READ_BE_UINT16(src + 4);
			const uint16 p3 = READ_BE_UINT16(src + 6);

			for (int i = 0; i < 16; ++i) {
				const int bit = 15 - i;
				dst[x + i] = ((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1) |
						(((p2 >> bit) & 1) << 2) | (((p3 >> bit) & 1) << 3);
			}
		}

		dst += pitch;
	}
}

void Renderer::setPlanetPalette(const byte *colors) {
	setAlternatePalette(colors + 32, 18, 144);
}

void Renderer::setAlternatePalette(const byte *colors, int firstRow, int endRow) {
	if (firstRow < 0 || endRow < firstRow || endRow > 200)
		error("CBlood: invalid split palette range");

	splitFirstRow = firstRow;
	splitEndRow = endRow;
	byte rgb[48];

	for (int i = 0; i < 16; ++i)
		decodeColor(READ_BE_UINT16(colors + i * 2), rgb + i * 3);

	publishPalette(rgb, 16, 16);
}

} // namespace CBlood
