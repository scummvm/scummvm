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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/ngi32.h"

namespace NGI {

namespace {

bool g_warnedOpaqueFills = false;

// the surface of the decoded pictures: 0xAARRGGBB
const Graphics::PixelFormat kPictureFormat(4, 8, 8, 8, 8, 16, 8, 0, 24);

// the 32 bit virtual screen of Ngi32 (ngiTuneDirectDraw), in the format of the host
class Screen {
public:
	explicit Screen(Graphics::ManagedSurface &surface) : _surface(surface), _format(surface.format) {}

	bool isSupported() const {
		return _format.bytesPerPixel == 4 && _format.rBits() == 8 && _format.gBits() == 8 && _format.bBits() == 8;
	}

	// sub_10003D40 and the copy of sub_10003FA0: the whole pixel
	void copy(int x, int y, uint32 picture) {
		uint32 *dest = reinterpret_cast<uint32 *>(_surface.getBasePtr(x, y));

		*dest = _format.ARGBToColor(picture >> 24, (picture >> 16) & 0xFF, (picture >> 8) & 0xFF, picture & 0xFF);
	}

	// vrtBlendRow*32: (screen * (255 - alpha) + picture * alpha) >> 8, the alpha stays
	void blend(int x, int y, uint32 picture, uint alpha) {
		uint32 *dest = reinterpret_cast<uint32 *>(_surface.getBasePtr(x, y));
		byte a, r, g, b;

		_format.colorToARGB(*dest, a, r, g, b);

		r = (r * (255 - alpha) + ((picture >> 16) & 0xFF) * alpha) >> 8;
		g = (g * (255 - alpha) + ((picture >> 8) & 0xFF) * alpha) >> 8;
		b = (b * (255 - alpha) + (picture & 0xFF) * alpha) >> 8;
		*dest = _format.ARGBToColor(a, r, g, b);
	}

private:
	Graphics::ManagedSurface &_surface;
	const Graphics::PixelFormat &_format;
};

// A DIB_8888 pixel: vrtBlendRowPixelAlpha32 (blend mode 0), vrtBlendRowPixelAlphaMode1_32 (mode 1)
void putPixel8888(Screen &screen, int x, int y, uint32 pixel, bool blendMode, byte alpha) {
	const uint pixelAlpha = pixel >> 24;

	if (blendMode)
		screen.blend(x, y, pixel, (pixelAlpha * alpha) >> 8);
	else if (pixelAlpha == 0xFF)
		screen.copy(x, y, pixel);
	else if (pixelAlpha)
		screen.blend(x, y, pixel, pixelAlpha);
}

} // End of anonymous namespace

// vrtPutDib (Ngi32 10006450): the part src of the picture at (x, y), blend mode 1 if alpha < 255
bool vrtPutDib(Graphics::ManagedSurface &surface, const Bitmap &bitmap, const Common::Rect &src, int x, int y, byte alpha) {
	Screen screen(surface);

	if (!screen.isSupported() || !bitmap._surface || bitmap._surface->format != kPictureFormat || bitmap._flipping)
		return false;

	const bool blendMode = alpha != 0xFF;
	// 200601 on: sub_100040D0 copies a fill of alpha 255 (200502 blends it with >> 8)
	const bool opaqueFills = g_ngi->_gameVersion >= 200601;
	const Graphics::ManagedSurface &picture = *bitmap._surface;

	if (opaqueFills && !g_warnedOpaqueFills) {
		warning("STUB/untested: Ngi32 200601 RLE fills");
		g_warnedOpaqueFills = true;
	}

	if (bitmap._type == MKTAG('C', 'B', 0x80, 0x08)) {
		const byte *data = bitmap._argbRle.data();
		const byte *end = data + bitmap._argbRle.size();
		int row = 0;
		int column = 0;

		// the first row of the stream is the bottom one of the picture
		while (row < bitmap._height && data + 4 <= end) {
			const uint32 command = READ_LE_UINT32(data);
			const uint type = command & 0xFFFF;
			const int count = command >> 16;
			const int pictureY = bitmap._height - 1 - row;
			const bool visible = pictureY >= src.top && pictureY < src.bottom;
			const int from = MAX(column, static_cast<int>(src.left));
			const int to = MIN(column + count, static_cast<int>(src.right));

			data += 4;

			if (type == 1) {
				column += count;
			} else if (type == 2) {
				if (data + 4 > end)
					break;

				const uint32 pixel = READ_LE_UINT32(data);

				data += 4;

				// sub_10003E70 for every pixel of the run, whatever its alpha is
				if (visible) {
					const uint pixelAlpha = blendMode ? ((pixel >> 24) * alpha) >> 8 : pixel >> 24;

					for (int i = from; i < to; i++) {
						if (opaqueFills && pixelAlpha == 0xFF)
							screen.copy(x + i - src.left, y + pictureY - src.top, pixel);
						else
							screen.blend(x + i - src.left, y + pictureY - src.top, pixel, pixelAlpha);
					}
				}

				column += count;
			} else if (type == 3) {
				if (data + 4 * count > end)
					break;

				if (visible) {
					for (int i = from; i < to; i++)
						putPixel8888(screen, x + i - src.left, y + pictureY - src.top, READ_LE_UINT32(data + 4 * (i - column)), blendMode, alpha);
				}

				data += 4 * count;
				column += count;
			} else if (type == 4) {
				column = 0;
				row++;
			}
		}

		return true;
	}

	for (int py = src.top; py < src.bottom; py++) {
		const uint32 *pixels = reinterpret_cast<const uint32 *>(picture.getBasePtr(0, py));

		for (int px = src.left; px < src.right; px++) {
			const int dx = x + px - src.left;
			const int dy = y + py - src.top;

			if (bitmap._type == MKTAG('C', 'B', 0x08, 0x88)) {
				// DIB_888: sub_10003D40 copies, sub_10003F00 blends with the alpha
				if (blendMode)
					screen.blend(dx, dy, pixels[px], alpha);
				else
					screen.copy(dx, dy, pixels[px] | 0xFF000000);
			} else {
				putPixel8888(screen, dx, dy, pixels[px], blendMode, alpha);
			}
		}
	}

	return true;
}

// ngiDibRleTo8888 (Ngi32 10002D10): the pixels in memory order, the rows follow each other
void ngiDibRleTo8888(const byte *rle, int size, int width, int height, uint32 *pixels) {
	const byte *end = rle + size;
	const int total = width * height;
	int position = 0;
	int rows = height;

	memset(pixels, 0, 4 * total);

	while (rows > 0 && rle + 4 <= end) {
		const uint32 command = READ_LE_UINT32(rle);
		const int count = command >> 16;

		rle += 4;

		switch (command & 0xFFFF) {
		case 1:
			position += count;
			break;
		case 2:
			if (rle + 4 > end)
				return;

			for (int i = 0; i < count && position + i < total; i++)
				pixels[position + i] = READ_LE_UINT32(rle);

			rle += 4;
			position += count;
			break;
		case 3:
			if (rle + 4 * count > end)
				return;

			for (int i = 0; i < count && position + i < total; i++)
				pixels[position + i] = READ_LE_UINT32(rle + 4 * i);

			rle += 4 * count;
			position += count;
			break;
		case 4:
			rows--;
			break;
		default:
			break;
		}
	}
}

// ngiDib8888ToRle (Ngi32 10002BF0), sub_10002A20 of every row: runs of clear pixels (alpha 0) are
// skipped, 4 or more equal pixels are a fill, the rest are literals
void ngiDib8888ToRle(const uint32 *pixels, int width, int height, Common::Array<byte> &rle) {
	rle.clear();

	auto put = [&rle](uint32 value) {
		const uint size = rle.size();

		rle.resize(size + 4);
		WRITE_LE_UINT32(&rle[size], value);
	};

	for (int y = 0; y < height; y++) {
		const uint32 *row = pixels + width * y;
		const uint32 *end = row + width;
		const uint32 *pixel = row;
		int literalHeader = -1;
		uint literalCount = 0;

		for (;;) {
			uint32 command = 4;

			if (pixel < end) {
				const uint32 *p = pixel;

				while (p < end && (*p >> 24) == 0)
					p++;

				if (p - pixel > 0) {
					command = ((p - pixel) << 16) | 1;
				} else {
					p = pixel;

					while (p < end && *p == *pixel)
						p++;

					if (p - pixel >= 4) {
						command = ((p - pixel) << 16) | 2;
					} else {
						p = pixel;

						for (;;) {
							const uint32 *next = p + 1;

							if (!(*p >> 24) || (p != pixel && next < end && *p == *next))
								break;

							p = next;

							if (next >= end)
								break;
						}

						command = p - pixel > 0 ? ((p - pixel) << 16) | 3 : 0;
					}
				}
			}

			const uint count = command >> 16;

			switch (command & 0xFFFF) {
			case 1:
				put(command);
				literalHeader = -1;
				break;
			case 2:
				put(command);
				put(*pixel);
				literalHeader = -1;
				break;
			case 3:
				if (literalHeader < 0) {
					literalHeader = rle.size();
					literalCount = count;
					put(command);
				} else {
					literalCount += count;
					WRITE_LE_UINT32(&rle[literalHeader], (literalCount << 16) | 3);
				}

				for (uint i = 0; i < count; i++)
					put(pixel[i]);

				break;
			default:
				break;
			}

			if ((command & 0xFFFF) == 4) {
				put(command);
				break;
			}

			pixel += count;
		}
	}
}

// FONTnn.EFT: "Efnt", height, spacing, unknown, 256 {offset, width} records, glyph bytes from 0x810

enum {
	kRecords = 0x10,
	kGlyphs = 0x810
};

// ngiGetFntInfo (Ngi32 100010F0)
void ngiGetFntInfo(const byte *file, FontInfo *info) {
	info->_file = file;
	info->_height = READ_LE_UINT32(file + 4);
	info->_spacing = READ_LE_UINT32(file + 8);
	info->_color = 0xFFFF;
	info->_field4 = READ_LE_UINT32(file + 12);
}

// ngiGetTextWidth (Ngi32 10006F20)
int ngiGetTextWidth(const FontInfo *info, const char *text) {
	int width = 0;

	for (; *text; text++) {
		const byte *record = info->_file + kRecords + 8 * (byte)text[0];

		width += READ_LE_UINT32(record + 4) + info->_spacing;
	}

	return width;
}

// vrtPutText (Ngi32 10006DF0): a line or glyph that does not fit the clip is skipped
void vrtPutText(const FontInfo *info, const char *text, int x, int y) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const uint32 color = surface.format.RGBToColor((info->_color >> 16) & 0xFF, (info->_color >> 8) & 0xFF, info->_color & 0xFF);
	const int right = surface.w - 1;
	const int bottom = surface.h - 1;

	if (y < 0 || info->_height + y >= bottom)
		return;

	const int first = MAX(x, 0);

	for (; *text; text++) {
		const byte *record = info->_file + kRecords + 8 * (byte)text[0];
		const uint32 offset = READ_LE_UINT32(record);
		const int width = READ_LE_UINT32(record + 4);
		const byte *glyph = info->_file + kGlyphs + offset;

		if (x >= 0 && width + x < right) {
			for (int row = 0; row < info->_height; row++) {
				for (int col = 0; col < width; col++) {
					if (glyph[row * width + col])
						surface.setPixel(x + col, y + row, color);
				}
			}
		}

		x += width + info->_spacing;
	}

	// the screen shows what a drawing call changed
	if (x > first)
		g_ngi->presentRect(first, y, MIN(x, right + 1) - first, info->_height);
}

// vrtRectangle (Ngi32 100059B0): mode 0 fills, mode 1 blends with sub_10003E10
void vrtRectangle(uint32 color, int x1, int y1, int x2, int y2, byte alpha) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const Common::Rect area = Common::Rect(x1, y1, x2 + 1, y2 + 1).findIntersectingRect(Common::Rect(0, 0, surface.w, surface.h));

	if (area.isEmpty())
		return;

	if (alpha == 0xFF) {
		surface.fillRect(area, surface.format.RGBToColor((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF));
	} else {
		for (int y = area.top; y < area.bottom; y++) {
			for (int x = area.left; x < area.right; x++) {
				byte a, r, g, b;

				surface.format.colorToARGB(surface.getPixel(x, y), a, r, g, b);

				// (screen * (255 - alpha) + colour * alpha) >> 8 of each channel
				r = (r * (255 - alpha) + ((color >> 16) & 0xFF) * alpha) >> 8;
				g = (g * (255 - alpha) + ((color >> 8) & 0xFF) * alpha) >> 8;
				b = (b * (255 - alpha) + (color & 0xFF) * alpha) >> 8;
				surface.setPixel(x, y, surface.format.ARGBToColor(a, r, g, b));
			}
		}
	}

	g_ngi->presentRect(area.left, area.top, area.width(), area.height());
}

} // End of namespace NGI
