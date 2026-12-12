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

#include "common/endian.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "graphics/palette.h"
#include "graphics/surface.h"

#include "topgun/display.h"
#include "topgun/games/barney/barny7th.h"
#include "topgun/libraries/resource/resource_v1_2_4.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

int32 Barny7thPlugin::fillRectRgb(int32 bitmap, int32 left, int32 top, int32 right, int32 bottom, int32 red, int32 green, int32 blue) {
	uint32 color = (byte)red | ((byte)green << 8) | ((byte)blue << 16);

	return fillRectBitmap(bitmap, left, top, right, bottom, color, false);
}

int32 Barny7thPlugin::fillRectBitmap(int32 bitmap, int32 left, int32 top, int32 right, int32 bottom, uint32 color, bool paletteIndex) {
	BarnyBitmapDib dib;
	if (!bitmapDibOpen(bitmap, dib))
		return 0;

	if (paletteIndex)
		color = dibColor(dib, color);

	byte brush = dibNearestColor(dib, color);

	if (left > right)
		SWAP(left, right);

	if (top > bottom)
		SWAP(top, bottom);

	left = MAX<int32>(left, 0);
	top = MAX<int32>(top, 0);
	right = MIN<int32>(right, dib.width);
	bottom = MIN<int32>(bottom, dib.height);

	if (left < right) {
		for (int32 y = top; y < bottom; y++)
			memset(&dib.pixels[(dib.height - 1 - y) * dib.width + left], brush, right - left);
	}

	bitmapDibClose(dib);
	return 1;
}

bool Barny7thPlugin::bitmapDibOpen(int32 bitmap, BarnyBitmapDib &dib) {
	ResourceRecord *record = _host->getResource(bitmap);
	if (!record)
		return false;

	byte *data = record->data;
	if (!data || (data[TG_HOST_V2_0_6_BITMAP_FLAGS] & TG_RES_V1_2_3_1_BITMAP_COMPRESSED_MASK) != 0)
		return false;

	if (READ_LE_UINT32(data) != TG_HOST_V2_0_6_BITMAP_HEADER_SIZE) {
		warning("Barny7thPlugin::bitmapDibOpen(): the resource %d is not a bitmap", bitmap);
		return false;
	}

	bitmapDibCreateInfo(data, dib);

	int32 width = READ_LE_INT32(data + TG_HOST_V2_0_6_BITMAP_WIDTH);
	if (width <= 0 || width > dib.width || dib.width > kBarny7thMaxDibSize || dib.height <= 0 || dib.height > kBarny7thMaxDibSize) {
		warning("Barny7thPlugin::bitmapDibOpen(): the size of the bitmap %d is not valid", bitmap);
		return false;
	}

	dib.bits = data + TG_HOST_V2_0_6_BITMAP_HEADER_SIZE;
	dib.pixels.clear();
	dib.pixels.resize(dib.width * dib.height);

	for (int32 row = 0; row < dib.height; row++)
		memcpy(&dib.pixels[row * dib.width], dib.bits + row * dib.width, width);

	return true;
}

void Barny7thPlugin::bitmapDibCreateInfo(const byte *bitmap, BarnyBitmapDib &dib) {
	dib.width = READ_LE_INT32(bitmap + TG_HOST_V2_0_6_BITMAP_PITCH);
	dib.height = READ_LE_INT32(bitmap + TG_HOST_V2_0_6_BITMAP_HEIGHT);

	byte entries[Graphics::PALETTE_COUNT * TG_DISPLAY_PALETTE_ENTRY_SIZE] = {};
	_host->getPalette(entries, 0, Graphics::PALETTE_COUNT);

	memset(dib.colors, 0, sizeof(dib.colors));
	memset(dib.colors, 0xFF, 3);

	for (int i = 1; i < Graphics::PALETTE_COUNT; i++)
		memcpy(dib.colors + 3 * i, entries + TG_DISPLAY_PALETTE_ENTRY_SIZE * i, 3);
}

void Barny7thPlugin::bitmapDibClose(const BarnyBitmapDib &dib) {
	memcpy(dib.bits, dib.pixels.data(), dib.pixels.size());
}

int32 Barny7thPlugin::fillRectPalIndex(int32 bitmap, int32 left, int32 top, int32 right, int32 bottom, uint32 color) {
	return fillRectBitmap(bitmap, left, top, right, bottom, color, true);
}

int32 Barny7thPlugin::floodFillRgb(int32 bitmap, int32 x, int32 y, uint32 type, int32 boundaryRed, int32 boundaryGreen, int32 boundaryBlue,
		int32 red, int32 green, int32 blue) {
	uint32 boundary = (byte)boundaryRed | ((byte)boundaryGreen << 8) | ((byte)boundaryBlue << 16);
	uint32 color = (byte)red | ((byte)green << 8) | ((byte)blue << 16);

	return floodFillBitmap(bitmap, x, y, boundary, color, type, false);
}

int32 Barny7thPlugin::floodFillBitmap(int32 bitmap, int32 x, int32 y, uint32 boundary, uint32 color, uint32 type, bool paletteIndex) {
	BarnyBitmapDib dib;
	if (!bitmapDibOpen(bitmap, dib))
		return 0;

	if (paletteIndex) {
		boundary = dibColor(dib, boundary);
		color = dibColor(dib, color);
	}

	byte brush = dibNearestColor(dib, color);
	bool surface = (type == kBarnyFloodFillSurface);

	if ((surface || type == kBarnyFloodFillBorder) && x >= 0 && x < dib.width && y >= 0 && y < dib.height) {
		if (surface)
			boundary = dibColor(dib, dib.pixels[(dib.height - 1 - y) * dib.width + x]);

		Graphics::Surface area;
		area.create(dib.width, dib.height, Graphics::PixelFormat::createFormatCLUT8());

		for (int32 row = 0; row < dib.height; row++) {
			const byte *source = &dib.pixels[(dib.height - 1 - row) * dib.width];
			byte *destination = (byte *)area.getBasePtr(0, row);

			for (int32 column = 0; column < dib.width; column++) {
				bool matches = (dibColor(dib, source[column]) == boundary);
				destination[column] = (matches == surface) ? kBarnyFloodFillInside : kBarnyFloodFillOutside;
			}
		}

		Graphics::FloodFill floodFill(&area, kBarnyFloodFillInside, kBarnyFloodFillDone);
		floodFill.addSeed(x, y);
		floodFill.fill();

		for (int32 row = 0; row < dib.height; row++) {
			const byte *source = (const byte *)area.getBasePtr(0, row);
			byte *destination = &dib.pixels[(dib.height - 1 - row) * dib.width];

			for (int32 column = 0; column < dib.width; column++) {
				if (source[column] == kBarnyFloodFillDone)
					destination[column] = brush;
			}
		}

		area.free();
	}

	bitmapDibClose(dib);
	return 1;
}

int32 Barny7thPlugin::floodFillPalIndex(int32 bitmap, int32 x, int32 y, uint32 type, uint32 boundary, uint32 color) {
	return floodFillBitmap(bitmap, x, y, boundary, color, type, true);
}

uint32 Barny7thPlugin::dibColor(const BarnyBitmapDib &dib, uint32 index) const {
	if (index >= kBarny7thDibColorCount) {
		warning("Barny7thPlugin::dibColor(): the color %u is outside the color table", index);
		return 0;
	}

	const byte *entry = dib.colors + 3 * index;

	return entry[0] | (entry[1] << 8) | (entry[2] << 16);
}

byte Barny7thPlugin::dibNearestColor(const BarnyBitmapDib &dib, uint32 color) const {
	Graphics::Palette palette(dib.colors, Graphics::PALETTE_COUNT);

	return palette.findBestColor((byte)color, (byte)(color >> 8), (byte)(color >> 16), Graphics::kColorDistanceEuclidean);
}

} // End of namespace Topgun
