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
#include "graphics/primitives.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/ngi32.h"

namespace NGI {

namespace {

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

				// every pixel of the run, whatever its alpha is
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
	// Array::resize does not grow geometrically: reserve the worst case, or every put copies it
	rle.reserve(width * height * 8 + height * 16 + 16);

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
	info->_header12 = READ_LE_UINT32(file + 12);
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
	// guard: a text that starts beyond the right edge has nothing to show
	if (MIN(x, right + 1) > first)
		g_ngi->presentRect(first, y, MIN(x, right + 1) - first, info->_height);
}

// vrtDrawLine (10005500): the pixels whose bit (x + y) & 31 is set in the pattern
namespace {

class PatternPrimitives : public Graphics::Primitives {
public:
	PatternPrimitives(Graphics::ManagedSurface &surface, uint32 color, uint32 pattern, bool alongX, int startX, int startY)
			: _surface(surface), _pattern(pattern), _alongX(alongX), _base(alongX ? startX : startY), _origin(startX + startY),
			_pixel(surface.format.RGBToColor((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF)), _drawn(false) {}

	// the pixel when it is on the screen and its pattern bit is set
	void drawPoint(int x, int y, uint32 color, void *data) override {
		const int bit = _origin + (_alongX ? x : y) - _base;

		if (!(_pattern & (1u << (bit & 0x1F))))
			return;

		if (x < 0 || x >= _surface.w || y < 0 || y >= _surface.h)
			return;

		*reinterpret_cast<uint32 *>(_surface.getBasePtr(x, y)) = _pixel;

		const Common::Rect pixel(x, y, x + 1, y + 1);

		if (_drawn) {
			_area.extend(pixel);
		} else {
			_area = pixel;
			_drawn = true;
		}
	}

	bool drawn() const {
		return _drawn;
	}

	const Common::Rect &area() const {
		return _area;
	}

private:
	Graphics::ManagedSurface &_surface;
	const uint32 _pattern;
	const bool _alongX;
	const int _base;
	const int _origin;
	const uint32 _pixel;
	Common::Rect _area;
	bool _drawn;
};

// drawn from the end with the larger long-axis coordinate; the pattern starts at the other end
bool drawPatternLine(Graphics::ManagedSurface &surface, uint32 color, uint32 pattern, int x1, int y1, int x2, int y2, Common::Rect &area) {
	const bool alongX = ABS(x2 - x1) >= ABS(y2 - y1);

	if (alongX ? x1 < x2 : y1 < y2) {
		SWAP(x1, x2);
		SWAP(y1, y2);
	}

	// a horizontal or vertical line only runs over the rows or columns of the screen
	if (y1 == y2) {
		if (y1 < 0 || y1 >= surface.h || x1 < 0 || x2 >= surface.w)
			return false;

		x1 = MIN(x1, surface.w - 1);
		x2 = MAX(x2, 0);
	} else if (x1 == x2) {
		if (x1 < 0 || x1 >= surface.w || y1 < 0 || y2 >= surface.h)
			return false;

		y1 = MIN(y1, surface.h - 1);
		y2 = MAX(y2, 0);
	}

	PatternPrimitives line(surface, color, pattern, alongX, x2, y2);
	line.drawLine(x1, y1, x2, y2, 0, nullptr);

	area = line.area();
	return line.drawn();
}

} // End of anonymous namespace

// vrtPutPixel (import of vladimir, 502892)
void vrtPutPixel(uint32 color, int mode, int x, int y) {
	warning("STUB/untested: vrtPutPixel");
}

// vrtLine (Ngi32 10005970): the screen is the clip rectangle, the origin is 0, 0
void vrtLine(uint32 color, uint32 pattern, int x1, int y1, int x2, int y2) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	Common::Rect area;

	if (drawPatternLine(surface, color, pattern, x1, y1, x2, y2, area))
		g_ngi->presentRect(area.left, area.top, area.width(), area.height());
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

// The 16 bit virtual screen of Ngi32 (ngiTuneDirectDraw 0x1004), docs/pilot7-ngi32.md

namespace {

enum {
	kScreenWidth = 800,
	kScreenHeight = 600,
	kColorKey = 0x1000000
};

const uint32 kTypeRB = MKTAG('R', 'B', 0, 0);
const uint32 kTypeCB = MKTAG('C', 'B', 0, 0);
const uint32 kTypeCB565 = MKTAG('C', 'B', 5, 'e');

// the context of vrtBind (10004D00) and the palette pointer (100130B8)
struct Screen16 {
	int _originX = 0;
	int _originY = 0;
	int _clipLeft = 0;
	int _clipTop = 0;
	int _clipRight = kScreenWidth - 1;
	int _clipBottom = kScreenHeight - 1;
	uint32 _palette[256] = {};
};

Screen16 g_screen16;

// vrtColorTo565 (100053C0)
uint16 colorTo565(uint32 color) {
	return ((color & 0xF8) | (((color & 0xFC00) | ((color >> 3) & 0x1F0000)) >> 2)) >> 3;
}

// vrtAlphaFillPrepare565 (10003310), vrtAlphaFillRow565 (10003370): the 16 bit blend
struct Blend565 {
	uint16 _blue = 0;
	uint16 _green = 0;
	uint16 _red = 0;
	uint16 _inverse = 0;

	void prepare(uint color, byte alpha) {
		_blue = ((color & 0x1F) << 3) * alpha;
		_green = ((color & 0x7E0) >> 3) * alpha;
		_red = ((color & 0xF800) >> 8) * alpha;
		_inverse = 255 - alpha;
	}

	uint16 blend(uint16 screen) const {
		const uint16 red = (uint16)(((screen & 0xF800) >> 8) * _inverse + _red) & 0xF800;
		const uint16 green = (uint16)(((screen & 0x7E0) >> 3) * _inverse + _green) & 0xFC00;
		const uint16 blue = (uint16)(((screen & 0x1F) << 3) * _inverse + _blue) & 0xF800;

		return red | (green >> 5) | (blue >> 11);
	}
};

uint16 *screenLine(Graphics::ManagedSurface &surface, int y) {
	return reinterpret_cast<uint16 *>(surface.getBasePtr(0, y));
}

// sub_10003060: the palette colour of every byte
void rowPalette(uint16 *dest, const byte *src, int count) {
	for (int i = 0; i < count; i++)
		dest[i] = g_screen16._palette[src[i]];
}

// sub_100030A0: the same without the bytes of the key
void rowPaletteKey(uint16 *dest, const byte *src, int count, byte key) {
	for (int i = 0; i < count; i++) {
		if (src[i] != key)
			dest[i] = g_screen16._palette[src[i]];
	}
}

// sub_100036B0 (key == -1) and sub_100037A0: the palette colour blended with the alpha
void rowPaletteAlpha(uint16 *dest, const byte *src, int count, byte alpha, int key) {
	Blend565 blend;

	for (int i = 0; i < count; i++) {
		if (src[i] == key)
			continue;

		blend.prepare(g_screen16._palette[src[i]], alpha);
		dest[i] = blend.blend(dest[i]);
	}
}

// sub_10002F80 / sub_10002FB0 (copy), sub_10003030 (without the pixels 0)
void row565(uint16 *dest, const byte *src, int count, bool key) {
	for (int i = 0; i < count; i++) {
		const uint16 pixel = READ_LE_UINT16(src + 2 * i);

		if (!key || pixel)
			dest[i] = pixel;
	}
}

// sub_100034E0 and sub_100035C0 (without the pixels 0): the pixels blended with the alpha
void row565Alpha(uint16 *dest, const byte *src, int count, byte alpha, bool key) {
	Blend565 blend;

	for (int i = 0; i < count; i++) {
		const uint16 pixel = READ_LE_UINT16(src + 2 * i);

		if (key && !pixel)
			continue;

		blend.prepare(pixel, alpha);
		dest[i] = blend.blend(dest[i]);
	}
}

// vrtFillRow565 (10002F50) and vrtAlphaFill565 (10003400)
void fillRow(uint16 *dest, int count, uint color, bool blendMode, byte alpha) {
	if (!blendMode) {
		for (int i = 0; i < count; i++)
			dest[i] = color;

		return;
	}

	Blend565 blend;

	blend.prepare(color, alpha);

	for (int i = 0; i < count; i++)
		dest[i] = blend.blend(dest[i]);
}

bool isScreen16(const Graphics::ManagedSurface &surface) {
	return surface.format.bytesPerPixel == 2 && surface.format.rBits() == 5 && surface.format.gBits() == 6 && surface.format.bBits() == 5 &&
			surface.w >= kScreenWidth && surface.h >= kScreenHeight;
}

} // End of anonymous namespace

// ngiSetPalettePointer (10001270)
void ngiSetPalettePointer(const uint32 *palette) {
	memcpy(g_screen16._palette, palette, sizeof(g_screen16._palette));
}

// ngiGetPalettePointer (10001280)
const uint32 *ngiGetPalettePointer() {
	return g_screen16._palette;
}

// vrtBind (10004D00): the clip rectangle is the screen, the origin 0, 0
void vrtBind16() {
	g_screen16._originX = g_screen16._originY = 0;
	g_screen16._clipLeft = g_screen16._clipTop = 0;
	g_screen16._clipRight = kScreenWidth - 1;
	g_screen16._clipBottom = kScreenHeight - 1;
}

// vrtSetOrigin (10004E90)
void vrtSetOrigin(int x, int y) {
	g_screen16._originX = x;
	g_screen16._originY = y;
}

// vrtSetClipRect (10004ED0)
void vrtSetClipRect(int left, int top, int right, int bottom) {
	Screen16 &screen = g_screen16;

	screen._clipLeft = MAX(0, screen._originX + left);
	screen._clipRight = MIN(kScreenWidth - 1, screen._originX + right);
	screen._clipTop = MAX(0, screen._originY + top);
	screen._clipBottom = MIN(kScreenHeight - 1, screen._originY + bottom);
}

// vrtGetClipRect (10004F40)
void vrtGetClipRect(int *rect) {
	rect[0] = g_screen16._clipLeft - g_screen16._originX;
	rect[1] = g_screen16._clipTop - g_screen16._originY;
	rect[2] = g_screen16._clipRight - g_screen16._originX;
	rect[3] = g_screen16._clipBottom - g_screen16._originY;
}

// vrtPutDib (10006340) and vrtPutDib16 (10005B20)
Common::Rect vrtPutDib16(Graphics::ManagedSurface &surface, const Dib16 &dib, bool blendMode, byte alpha) {
	const Screen16 &screen = g_screen16;

	if ((dib._type != kTypeRB && dib._type != kTypeCB && dib._type != kTypeCB565) || !dib._data || !isScreen16(surface)) {
		warning("vrtPutDib: Supported: DIB_RLE, DIB_CMP, DIB_565");

		return Common::Rect();
	}

	const int left = dib._x + screen._originX;
	const int top = dib._y + screen._originY;
	const int right = dib._width + left - 1;
	const int bottom = dib._height + top - 1;

	if (left > screen._clipRight || right < screen._clipLeft || top > screen._clipBottom || bottom < screen._clipTop)
		return Common::Rect();

	const int firstRow = MAX(top, screen._clipTop);
	const int lastRow = MIN(screen._clipBottom, bottom);

	if (firstRow > lastRow)
		return Common::Rect();

	const Common::Rect changed(MAX(left, screen._clipLeft), firstRow, MIN(right, screen._clipRight) + 1, lastRow + 1);
	const byte *data = dib._data;
	const byte *end = data + dib._size;

	if (dib._type == kTypeRB) {
		// bottom row first: 0 ends a row, 0x100 the picture, 0x200 skips, else a fill or bytes
		int x = left;
		int y = bottom;

		for (;;) {
			uint word = 0x100;

			if (data + 2 <= end) {
				word = READ_LE_UINT16(data);
				data += 2;
			}

			if (!word) {
				if (--y < firstRow)
					return changed;

				x = left;
				continue;
			}

			if (word == 0x100)
				return changed;

			if (word == 0x200) {
				if (data + 2 > end)
					return changed;

				const uint skip = READ_LE_UINT16(data);

				data += 2;
				x += skip & 0xFF;

				if (skip >> 8) {
					y -= skip >> 8;

					if (y < firstRow)
						return changed;
				}

				continue;
			}

			int start = x;
			int count = word & 0xFF;

			if (count) {
				x += count;

				if (screen._clipLeft - start > 0) {
					count -= screen._clipLeft - start;

					if (count <= 0)
						continue;

					start = screen._clipLeft;
				}

				if (x > screen._clipRight + 1) {
					count += screen._clipRight - x + 1;

					if (count <= 0)
						continue;
				}

				if (y <= lastRow)
					fillRow(screenLine(surface, y) + start, count, screen._palette[word >> 8], blendMode, alpha);

				continue;
			}

			count = word >> 8;

			const byte *pixels = data;

			x += count;
			data += ((count + 1) >> 1) * 2;

			if (data > end)
				return changed;

			if (screen._clipLeft - start > 0) {
				count -= screen._clipLeft - start;

				if (count <= 0)
					continue;

				pixels += screen._clipLeft - start;
				start = screen._clipLeft;
			}

			if (x > screen._clipRight + 1) {
				count += screen._clipRight - x + 1;

				if (count <= 0)
					continue;
			}

			if (y <= lastRow) {
				if (blendMode)
					rowPaletteAlpha(screenLine(surface, y) + start, pixels, count, alpha, -1);
				else
					rowPalette(screenLine(surface, y) + start, pixels, count);
			}
		}
	}

	// CB 00 00 (1 byte per pixel) and CB 05 65 (2): rows padded to 4 bytes, the bottom row first
	const bool is565 = dib._type == kTypeCB565;
	const int bytes = is565 ? 2 : 1;
	const int pitch = (bytes * dib._width + 3) & ~3;
	const byte *row = data + pitch * (bottom - firstRow);
	int first = left;
	int last = MIN(right, screen._clipRight);

	if (screen._clipLeft - first > 0) {
		row += bytes * (screen._clipLeft - first);
		first = screen._clipLeft;
	}

	const bool key = (dib._flags & kColorKey) != 0;
	const byte keyIndex = dib._flags & 0xFF;

	for (int y = firstRow; y <= lastRow; y++, row -= pitch) {
		if (row < data || row + bytes * (last - first + 1) > end)
			continue;

		uint16 *dest = screenLine(surface, y) + first;
		const int count = last - first + 1;

		if (is565) {
			if (blendMode)
				row565Alpha(dest, row, count, alpha, key);
			else
				row565(dest, row, count, key);
		} else if (blendMode) {
			rowPaletteAlpha(dest, row, count, alpha, key ? keyIndex : -1);
		} else if (key) {
			rowPaletteKey(dest, row, count, keyIndex);
		} else {
			rowPalette(dest, row, count);
		}
	}

	return changed;
}

// Bitmap_reverseImage (431440): Bitmap_reverseImageCB (4310C0), RB (4311E0) and CB05 (431310)
void ngiReverseDib(const Dib16 &dib, int size, Common::Array<byte> &mirrored) {
	mirrored.clear();

	if (!dib._data || size <= 0)
		return;

	mirrored.resize(size);
	memcpy(mirrored.data(), dib._data, size);

	if (dib._type == kTypeRB) {
		// the commands of every row in the opposite order: a command is one word, the skip two
		const int words = size / 2;
		int index = 0;

		if (words > 0 && READ_LE_UINT16(dib._data) != 0x100) {
			do {
				int next = index;
				int row = index;

				while (next < words && READ_LE_UINT16(dib._data + 2 * next))
					next++;

				if (next >= words)
					break;

				WRITE_LE_UINT16(&mirrored[2 * next], READ_LE_UINT16(dib._data + 2 * next));

				int out = next;

				while (row != next) {
					const int length = 2 - ((READ_LE_UINT16(dib._data + 2 * row) & 0xFF) != 0);

					out -= length;

					if (out < 0 || row + length > next)
						break;

					memcpy(&mirrored[2 * out], dib._data + 2 * row, 2 * length);
					row += length;
				}

				index = next + 1;
			} while (index < words && READ_LE_UINT16(dib._data + 2 * index) != 0x100);
		}

		if (index < words)
			WRITE_LE_UINT16(&mirrored[2 * index], 0x100);
	} else if (dib._type == kTypeCB || dib._type == kTypeCB565) {
		const bool is565 = dib._type == kTypeCB565;
		const int bytes = is565 ? 2 : 1;
		const int pitch = (bytes * dib._width + 3) & ~3;

		for (int y = 0; y < dib._height && (y + 1) * pitch <= size; y++) {
			const byte *src = dib._data + y * pitch;
			byte *dest = &mirrored[y * pitch];

			for (int x = 0; x < dib._width; x++)
				memcpy(dest + bytes * x, src + bytes * (dib._width - 1 - x), bytes);
		}
	} else {
		mirrored.clear();
	}
}

// vrtRectangle (10005980)
Common::Rect vrtRectangle16(Graphics::ManagedSurface &surface, uint32 color, int x1, int y1, int x2, int y2, bool blendMode, byte alpha) {
	const Screen16 &screen = g_screen16;
	int left = screen._originX + x1;
	int right = screen._originX + x2;
	int top = screen._originY + y1;
	int bottom = screen._originY + y2;

	if (!isScreen16(surface) || left > screen._clipRight || right < screen._clipLeft || top > screen._clipBottom || bottom < screen._clipTop)
		return Common::Rect();

	left = MAX(left, screen._clipLeft);
	right = MIN(right, screen._clipRight);
	top = MAX(top, screen._clipTop);
	bottom = MIN(bottom, screen._clipBottom);

	if (right - left + 1 <= 0)
		return Common::Rect();

	for (int y = top; y <= bottom; y++)
		fillRow(screenLine(surface, y) + left, right - left + 1, colorTo565(color), blendMode, alpha);

	return Common::Rect(left, top, right + 1, bottom + 1);
}

// vrtPutText (10006CE0): no clip, the glyph bytes that are not 0 get the colour
Common::Rect vrtPutText16(Graphics::ManagedSurface &surface, const FontInfo *info, const char *text, int x, int y) {
	if (!isScreen16(surface))
		return Common::Rect();

	const uint16 color = colorTo565(info->_color);
	const int first = x;

	for (; *text; text++) {
		const byte *record = info->_file + kRecords + 8 * static_cast<byte>(*text);
		const int width = READ_LE_UINT32(record + 4);
		const byte *glyph = info->_file + kGlyphs + READ_LE_UINT32(record);

		for (int row = 0; row < info->_height; row++) {
			for (int column = 0; column < width; column++) {
				const int px = x + column;
				const int py = y + row;

				if (glyph[row * width + column] && px >= 0 && px < kScreenWidth && py >= 0 && py < kScreenHeight)
					screenLine(surface, py)[px] = color;
			}
		}

		x += width + info->_spacing;
	}

	return Common::Rect(MAX(first, 0), MAX(y, 0), MIN<int>(x, kScreenWidth), MIN<int>(y + info->_height, kScreenHeight));
}

} // End of namespace NGI
