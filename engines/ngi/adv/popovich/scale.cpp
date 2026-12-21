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

#include "ngi/ngi.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	kModeBox = 0,
	kModeNearest = 1,
	kModeBilinear = 2
};

// The channels as the original splits them: 0 bits 16..23, 1 bits 8..15, 2 bits 0..7, 3 the top
void splitPixel(uint32 pixel, uint32 *channels) {
	channels[0] = (pixel >> 16) & 0xFF;
	channels[1] = (pixel >> 8) & 0xFF;
	channels[2] = pixel & 0xFF;
	channels[3] = pixel >> 24;
}

uint32 joinPixel(const uint32 *channels) {
	return channels[2] | ((channels[1] | ((channels[0] | (channels[3] << 8)) << 8)) << 8);
}

// guard: the original reads one pixel past the last row and column for the upscaling
uint32 sourcePixel(const uint32 *src, int width, int height, int row, int column) {
	int index = row * width + column;

	if (index >= width * height)
		index = width * height - 1;

	return src[index];
}

} // End of anonymous namespace

// bitmap_scaleRowNearest (43BFE0)
void bitmap_scaleRowNearest(uint32 *dst, const uint32 *src, int srcWidth, int dstWidth) {
	const int remainder = srcWidth % dstWidth;
	const int step = srcWidth / dstWidth;
	int error = 0;

	for (int i = 0; i < dstWidth; i++) {
		error += remainder;
		*dst++ = *src;
		src += step;

		if (error >= dstWidth) {
			error -= dstWidth;
			src++;
		}
	}
}

// bitmap_scaleNearest (43C040): a row that repeats is copied from the one before
void bitmap_scaleNearest(uint32 *dst, const uint32 *src, int width, int height, double scale) {
	const int newWidth = static_cast<int>(static_cast<double>(width) * scale);
	const int newHeight = static_cast<int>(static_cast<double>(height) * scale);

	// guard: the original divides by the new size
	if (newWidth <= 0 || newHeight <= 0)
		return;

	const int rowStep = width * (height / newHeight);
	const int remainder = height % newHeight;
	const uint32 *last = nullptr;
	int error = 0;

	for (int i = 0; i < newHeight; i++) {
		if (src == last) {
			memcpy(dst, dst - newWidth, newWidth * 4);
		} else {
			bitmap_scaleRowNearest(dst, src, width, newWidth);
			last = src;
		}

		dst += newWidth;
		src += rowStep;

		const int sum = remainder + error;

		error += remainder;

		if (error >= newHeight) {
			src += width;
			error = sum - newHeight;
		}
	}
}

// bitmap_scaleBox (43C130): the mean of the 2x2 pixels, nothing where all four are clear
void bitmap_scaleBox(uint32 *dst, const uint32 *src, int width, int height, float scale) {
	const double factor = scale;
	const int newWidth = static_cast<int>(static_cast<double>(width) * factor);
	const int newHeight = static_cast<int>(static_cast<double>(height) * factor);
	int offset = 0;

	for (int y = 0; y < newHeight; y++) {
		const int row = static_cast<int>(static_cast<double>(y) / factor);

		for (int x = 0; x < newWidth; x++) {
			const int column = static_cast<int>(static_cast<double>(x) / factor);
			uint32 first[4], second[4], third[4], fourth[4];
			uint32 result[4] = { 0, 0, 0, 0 };

			splitPixel(sourcePixel(src, width, height, row, column), first);
			splitPixel(sourcePixel(src, width, height, row, column + 1), second);
			splitPixel(sourcePixel(src, width, height, row + 1, column), third);
			splitPixel(sourcePixel(src, width, height, row + 1, column + 1), fourth);

			if (first[3] || second[3] || third[3] || fourth[3]) {
				for (int j = 0; j < 4; j++) {
					if (first[j] == second[j] && second[j] == third[j] && third[j] == fourth[j])
						result[j] = first[j];
					else
						result[j] = (((first[j] + second[j]) >> 1) + ((third[j] + fourth[j]) >> 1)) >> 1;
				}
			}

			dst[x + offset] = joinPixel(result);
		}

		offset += newWidth;
	}
}

// bitmap_scaleBilinear (43C380): the source step is (w - 1) / (newW - 1)
void bitmap_scaleBilinear(uint32 *dst, const uint32 *src, int width, int height, float scale) {
	const double factor = scale;
	const int newWidth = static_cast<int>(static_cast<double>(width) * factor);
	const int newHeight = static_cast<int>(static_cast<double>(height) * factor);
	const double stepX = static_cast<double>(width - 1) / static_cast<double>(newWidth - 1);
	const double stepY = static_cast<double>(height - 1) / static_cast<double>(newHeight - 1);
	double posY = 0.0;

	for (int y = 0; y < newHeight; y++) {
		const int row = static_cast<int>(posY);
		const int nextRow = row >= height - 1 ? height - 1 : row + 1;
		const double fractionY = posY - static_cast<double>(row);
		double posX = 0.0;

		for (int x = 0; x < newWidth; x++) {
			const int column = static_cast<int>(posX);
			const int nextColumn = column >= width - 1 ? width - 1 : column + 1;
			uint32 first[4], second[4], third[4], fourth[4];
			uint32 result[4] = { 0, 0, 0, 0 };

			splitPixel(sourcePixel(src, width, height, row, column), first);
			splitPixel(sourcePixel(src, width, height, row, nextColumn), second);
			splitPixel(sourcePixel(src, width, height, nextRow, column), third);
			splitPixel(sourcePixel(src, width, height, nextRow, nextColumn), fourth);

			const double fractionX = posX - static_cast<double>(column);

			if (first[3] || second[3] || third[3] || fourth[3]) {
				for (int j = 0; j < 4; j++) {
					if (first[j] == second[j] && second[j] == third[j] && third[j] == fourth[j]) {
						result[j] = first[j];
					} else {
						result[j] = static_cast<uint32>((static_cast<double>(fourth[j]) * fractionX + static_cast<double>(third[j]) * (1.0 - fractionX))
								* fractionY
								+ (static_cast<double>(second[j]) * fractionX + static_cast<double>(first[j]) * (1.0 - fractionX))
								* (1.0 - fractionY));
					}
				}
			}

			*dst++ = joinPixel(result);
			posX += stepX;
		}

		posY += stepY;
	}
}

// bitmap_scale (43C6E0)
bool bitmap_scale(int x, int y, int width, int height, const uint32 *pixels, int type, float scale, int mode,
		ScaledBitmap *result) {
	if (type != kBitmapTypeARGB32)
		return false;

	const int newWidth = static_cast<int>(static_cast<double>(width) * scale);
	const int newHeight = static_cast<int>(static_cast<double>(height) * scale);
	const int size = 4 * newWidth * newHeight;

	uint32 *scaled = static_cast<uint32 *>(calloc(size > 0 ? size : 4, 1));

	if (mode == kModeNearest)
		bitmap_scaleNearest(scaled, pixels, width, height, scale);
	else if (mode == kModeBox)
		bitmap_scaleBox(scaled, pixels, width, height, scale);
	else if (mode == kModeBilinear)
		bitmap_scaleBilinear(scaled, pixels, width, height, scale);

	result->_pixels = scaled;
	result->_x = x;
	result->_y = y;
	result->_width = newWidth;
	result->_height = newHeight;
	result->_type = kBitmapTypeARGB32;
	result->_dataSize = size;

	return true;
}

// palette_rgb565to555_array (43AE90): 256 entries
void palette_rgb565to555_array(uint32 *palette) {
	for (int i = 0; i < 256; i++)
		palette[i] = color_rgb888to565(palette[i]);
}

// palette_rgb555to565_array (43AED0): 256 entries
void palette_rgb555to565_array(uint32 *palette) {
	for (int i = 0; i < 256; i++)
		palette[i] = color_rgb565to888(palette[i]);
}

// color_rgb565to888 (43AF10): the low bits are filled with 0x70307
uint32 color_rgb565to888(uint32 color) {
	return (8 * ((color & 0x1F) | (4 * ((color & 0x7E0) | (8 * (color & 0xF800)))))) | 0x70307;
}

// color_rgb888to565 (43AF40)
uint32 color_rgb888to565(uint32 color) {
	return ((color & 0xF8) | (((color & 0xFC00) | ((color >> 3) & 0x1F0000)) >> 2)) >> 3;
}

} // End of namespace Popovich

} // End of namespace NGI
