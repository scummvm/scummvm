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
	kColorKey = 0x1000000
};

const uint32 kTypeRB = MKTAG('R', 'B', 0, 0);
const uint32 kTypeCB = MKTAG('C', 'B', 0, 0);
const uint32 kTypeCB565 = MKTAG('C', 'B', 5, 'e');

// the context of vrtBind (10004D00) and the palette pointer (100130B8)
struct Screen16 {
	int _width = 800;
	int _height = 600;
	int _originX = 0;
	int _originY = 0;
	int _clipLeft = 0;
	int _clipTop = 0;
	int _clipRight = 799;
	int _clipBottom = 599;
	// the stack of the pushed clip rectangles (+80, +84): the pointer counts down from 32
	int _clipSp = 32;
	int _clipStack[32][4] = {};
	uint32 _palette[256] = {};
	// the gamma ramp factor of vrtFade
	float _fade = 1.0f;
};

Screen16 g_screen16;

// the 2002 Ngi32.dll differs from the one of pilot7 in a few functions
bool isDll2002() {
	return g_ngi && g_ngi->usesEngine2002();
}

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

	// vrtRectangle of the 2002 DLL (10002CA0): the colour 0x00RRGGBB is blended as it is
	void prepareRaw(uint32 color, byte alpha) {
		_blue = (color & 0xFF) * alpha;
		_green = ((color >> 8) & 0xFF) * alpha;
		_red = ((color >> 16) & 0xFF) * alpha;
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
			surface.w >= g_screen16._width && surface.h >= g_screen16._height;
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

// vrtBind (10004D00): the clip rectangle is the whole screen, the origin 0, 0
void vrtBind16(int width, int height) {
	g_screen16._width = width;
	g_screen16._height = height;
	g_screen16._originX = g_screen16._originY = 0;
	g_screen16._clipLeft = g_screen16._clipTop = 0;
	g_screen16._clipRight = width - 1;
	g_screen16._clipBottom = height - 1;
	g_screen16._clipSp = 32;
	g_screen16._fade = 1.0f;
	memset(g_screen16._clipStack, 0, sizeof(g_screen16._clipStack));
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
	screen._clipRight = MIN(screen._width - 1, screen._originX + right);
	screen._clipTop = MAX(0, screen._originY + top);
	screen._clipBottom = MIN(screen._height - 1, screen._originY + bottom);
}

// vrtGetClipRect (10004F40)
void vrtGetClipRect(int *rect) {
	rect[0] = g_screen16._clipLeft - g_screen16._originX;
	rect[1] = g_screen16._clipTop - g_screen16._originY;
	rect[2] = g_screen16._clipRight - g_screen16._originX;
	rect[3] = g_screen16._clipBottom - g_screen16._originY;
}

// vrtPutDib (10006340) and vrtPutDib16 (10005B20)
Common::Rect vrtPutDib16(Graphics::ManagedSurface &surface, const Dib16 &dib, int blendMode, byte alpha) {
	const Screen16 &screen = g_screen16;

	// the 2002 DLL draws every other type as CB 00 00
	if ((!isDll2002() && dib._type != kTypeRB && dib._type != kTypeCB && dib._type != kTypeCB565) || !dib._data || !isScreen16(surface)) {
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

	// the DLL calls a null row function (RB: it stops with this text)
	if (blendMode != 0 && blendMode != 1) {
		if (dib._type == kTypeRB)
			error("vrtPutDib : RLE Fill : Invalid alpha blend mode");

		error("vrtPutDib: invalid alpha blend mode");
	}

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
					fillRow(screenLine(surface, y) + start, count, screen._palette[word >> 8], blendMode == 1, alpha);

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
Common::Rect vrtRectangle16(Graphics::ManagedSurface &surface, uint32 color, int x1, int y1, int x2, int y2, int blendMode, byte alpha) {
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

	if (blendMode != 0 && blendMode != 1)
		error("vrtRectangle : Invalid alpha blend mode");

	if (blendMode == 1 && isDll2002()) {
		// 10002CA0, 10002D40: the 2002 DLL blends the colour 0x00RRGGBB, not its 565 value
		Blend565 blend;

		blend.prepareRaw(color, alpha);

		for (int y = top; y <= bottom; y++) {
			uint16 *dest = screenLine(surface, y) + left;

			for (int x = 0; x < right - left + 1; x++)
				dest[x] = blend.blend(dest[x]);
		}

		return Common::Rect(left, top, right + 1, bottom + 1);
	}

	for (int y = top; y <= bottom; y++)
		fillRow(screenLine(surface, y) + left, right - left + 1, colorTo565(color), blendMode == 1, alpha);

	return Common::Rect(left, top, right + 1, bottom + 1);
}

// vrtPutText (10006CE0): no clip, the glyph bytes that are not 0 get the colour
Common::Rect vrtPutText16(Graphics::ManagedSurface &surface, const FontInfo *info, const char *text, int x, int y) {
	if (!isScreen16(surface))
		return Common::Rect();

	// the 2002 DLL stores the colour as the word that is drawn
	const uint16 color = isDll2002() ? info->_color : colorTo565(info->_color);
	const int first = x;

	for (; *text; text++) {
		const byte *record = info->_file + kRecords + 8 * static_cast<byte>(*text);
		const int width = READ_LE_UINT32(record + 4);
		const byte *glyph = info->_file + kGlyphs + READ_LE_UINT32(record);

		// sub_100034E0 of the 2002 DLL: a glyph of the width 0 draws one pixel in every row
		const int columns = isDll2002() ? MAX(width, 1) : width;

		for (int row = 0; row < info->_height; row++) {
			for (int column = 0; column < columns; column++) {
				const int px = x + column;
				const int py = y + row;

				if (glyph[row * columns + column] && px >= 0 && px < g_screen16._width && py >= 0 && py < g_screen16._height)
					screenLine(surface, py)[px] = color;
			}
		}

		x += width + info->_spacing;
	}

	return Common::Rect(MAX(first, 0), MAX(y, 0), MIN<int>(x, g_screen16._width), MIN<int>(y + info->_height, g_screen16._height));
}

// vrtPushClipRect (10006640)
void vrtPushClipRect(int left, int top, int right, int bottom) {
	Screen16 &screen = g_screen16;

	// guard: the DLL writes below the stack of the context
	if (screen._clipSp <= 0) {
		warning("vrtPushClipRect: the clip stack is full");

		return;
	}

	int *slot = screen._clipStack[--screen._clipSp];

	slot[0] = screen._clipLeft;
	slot[1] = screen._clipTop;
	slot[2] = screen._clipRight;
	slot[3] = screen._clipBottom;
	screen._clipLeft = MAX(0, left);
	screen._clipTop = MAX(0, top);
	screen._clipRight = MIN(screen._width - 1, right);
	screen._clipBottom = MIN(screen._height - 1, bottom);
}

// vrtPopClipRect (100066B0)
void vrtPopClipRect() {
	Screen16 &screen = g_screen16;

	// guard: the DLL reads beyond the stack of the context
	if (screen._clipSp >= 32) {
		warning("vrtPopClipRect: the clip stack is empty");

		return;
	}

	const int *slot = screen._clipStack[screen._clipSp++];

	screen._clipLeft = slot[0];
	screen._clipTop = slot[1];
	screen._clipRight = slot[2];
	screen._clipBottom = slot[3];
}

// vrtPushClipY (100066E0): only the rows of the slot are kept
void vrtPushClipY(int top, int bottom) {
	Screen16 &screen = g_screen16;

	if (screen._clipSp <= 0) {
		warning("vrtPushClipY: the clip stack is full");

		return;
	}

	int *slot = screen._clipStack[--screen._clipSp];

	slot[1] = screen._clipTop;
	slot[3] = screen._clipBottom;
	screen._clipTop = MAX(slot[1], top);
	screen._clipBottom = MIN(slot[3], bottom);
}

// vrtPopClipY (10006730)
void vrtPopClipY() {
	Screen16 &screen = g_screen16;

	if (screen._clipSp >= 32) {
		warning("vrtPopClipY: the clip stack is empty");

		return;
	}

	const int *slot = screen._clipStack[screen._clipSp++];

	screen._clipTop = slot[1];
	screen._clipBottom = slot[3];
}

namespace {

// sub_10004E90 of the line and the pixel: the pixel and the area it makes
class Plotter16 {
public:
	Plotter16(Graphics::ManagedSurface &surface, uint16 pixel) : _surface(surface), _pixel(pixel) {}

	void plot(int x, int y) {
		const Common::Rect pixel(x, y, x + 1, y + 1);

		screenLine(_surface, y)[x] = _pixel;

		if (_drawn)
			_area.extend(pixel);
		else
			_area = pixel;

		_drawn = true;
	}

	const Common::Rect &area() const {
		return _area;
	}

private:
	Graphics::ManagedSurface &_surface;
	const uint16 _pixel;
	Common::Rect _area;
	bool _drawn = false;
};

bool inClip16(int x, int y) {
	const Screen16 &screen = g_screen16;

	return x <= screen._clipRight && x >= screen._clipLeft && y <= screen._clipBottom && y >= screen._clipTop;
}

} // End of anonymous namespace

// vrtLine (100052E0): sub_10004EB0 of the 2002 DLL
Common::Rect vrtLine16(Graphics::ManagedSurface &surface, uint32 color, uint32 pattern, int x1, int y1, int x2, int y2) {
	const Screen16 &screen = g_screen16;

	if (!isScreen16(surface))
		return Common::Rect();

	Plotter16 line(surface, colorTo565(color));
	int ax = screen._originX + x1;
	int bx = screen._originX + x2;
	int ay = screen._originY + y1;
	int by = screen._originY + y2;

	if (ax == bx) {
		if (ax >= screen._clipLeft && ax <= screen._clipRight) {
			if (ay > by)
				SWAP(ay, by);

			if (ay <= screen._clipBottom && by >= screen._clipTop) {
				ay = MAX(ay, screen._clipTop);
				by = MIN(by, screen._clipBottom);

				for (int y = ay; y <= by; y++) {
					if ((1u << ((ax + y) & 0x1F)) & pattern)
						line.plot(ax, y);
				}
			}
		}
	} else if (ay == by) {
		if (ay >= screen._clipTop && ay <= screen._clipBottom) {
			if (ax > bx)
				SWAP(ax, bx);

			if (ax <= screen._clipRight && bx >= screen._clipLeft) {
				ax = MAX(ax, screen._clipLeft);
				bx = MIN(bx, screen._clipRight);

				for (int x = ax; x <= bx; x++) {
					if ((1u << ((x + ay) & 0x1F)) & pattern)
						line.plot(x, ay);
				}
			}
		}
	} else {
		const int dx = ABS(bx - ax);
		const int dy = ABS(by - ay);

		if (dx < dy) {
			if (ay > by) {
				SWAP(ay, by);
				SWAP(ax, bx);
			}

			const int step = 2 * (bx > ax) - 1;
			int slope = 2 * dx - dy;
			int counter = ax + ay + 1;

			if (((1u << ((ax + ay) & 0x1F)) & pattern) && inClip16(ax, ay))
				line.plot(ax, ay);

			for (int y = ay + 1; y <= by; y++) {
				if (slope < 0) {
					slope += 2 * dx;
				} else {
					ax += step;
					slope += 2 * (dx - dy);
				}

				if (((1u << (counter++ & 0x1F)) & pattern) && inClip16(ax, y))
					line.plot(ax, y);
			}
		} else {
			if (ax > bx) {
				SWAP(ay, by);
				SWAP(ax, bx);
			}

			const int step = 2 * (by > ay) - 1;
			int slope = 2 * dy - dx;
			int counter = ax + ay + 1;

			if (((1u << ((ax + ay) & 0x1F)) & pattern) && inClip16(ax, ay))
				line.plot(ax, ay);

			for (int x = ax + 1; x <= bx; x++) {
				if (slope < 0) {
					slope += 2 * dy;
				} else {
					ay += step;
					slope += 2 * (dy - dx);
				}

				if (((1u << (counter++ & 0x1F)) & pattern) && inClip16(x, ay))
					line.plot(x, ay);
			}
		}
	}

	return line.area();
}

// vrtPutPixel (100049B0)
Common::Rect vrtPutPixel16(Graphics::ManagedSurface &surface, uint32 color, int x, int y) {
	const int px = g_screen16._originX + x;
	const int py = g_screen16._originY + y;

	if (!isScreen16(surface) || !inClip16(px, py))
		return Common::Rect();

	Plotter16 pixel(surface, colorTo565(color));

	pixel.plot(px, py);

	return pixel.area();
}

// vrtPutNgb (10004A40): the spans or rows of the frame cut by the clip rectangle
Common::Rect vrtPutNgb16(Graphics::ManagedSurface &surface, const Ngb &ngb, int blendMode, byte alpha) {
	const Screen16 &screen = g_screen16;
	const byte *data = ngb._data.data();
	const uint32 size = ngb._data.size();

	if (size < 16 || !isScreen16(surface))
		return Common::Rect();

	const int left = screen._originX + ngb._x0;
	const int right = screen._originX + ngb._x1;
	const int top = screen._originY + ngb._y0;
	const int bottom = screen._originY + ngb._y1;

	if (left > screen._clipRight || right < screen._clipLeft || top > screen._clipBottom || bottom < screen._clipTop)
		return Common::Rect();

	const int first = MAX(screen._clipTop, top);
	const int last = MIN(screen._clipBottom, bottom);

	if (first > last)
		return Common::Rect();

	// the DLL calls a null row function
	if (blendMode != 0 && blendMode != 1)
		error("vrtPutNgb: invalid alpha blend mode");

	const Common::Rect changed(MAX(left, screen._clipLeft), first, MIN(right, screen._clipRight) + 1, last + 1);

	if (!ngb._raw) {
		int y = first;
		int x = left;
		uint32 pos = 0;

		if (static_cast<uint32>(16 + 4 * (first - top) + 4) <= size)
			pos = READ_LE_UINT32(data + 16 + 4 * (first - top));

		while (pos + 4 <= size) {
			const uint32 command = READ_LE_UINT32(data + pos);
			uint32 source = pos + 4;

			if (command & 0x8000) {
				if (++y > last || static_cast<uint32>(16 + 4 * (y - top) + 4) > size)
					break;

				x = left;
				pos = READ_LE_UINT32(data + 16 + 4 * (y - top));
				continue;
			}

			int start = x + static_cast<int>(command & 0xFFFF);
			int count = static_cast<int16>(command >> 16);
			const int end = start + count;

			x = end;
			pos = source + count;

			if (source + count > size)
				break;

			if (screen._clipLeft - start > 0) {
				count -= screen._clipLeft - start;

				if (count <= 0)
					continue;

				source += screen._clipLeft - start;
				start = screen._clipLeft;
			}

			if (end - 1 > screen._clipRight) {
				count += screen._clipRight - end + 1;

				if (count <= 0)
					continue;
			}

			if (blendMode)
				rowPaletteAlpha(screenLine(surface, y) + start, data + source, count, alpha, -1);
			else
				rowPalette(screenLine(surface, y) + start, data + source, count);
		}

		return changed;
	}

	// 8 bit and 565 rows, the key byte makes both tags go through the palette
	const bool is565 = ngb._is565;
	const int bytes = is565 ? 2 : 1;
	const int stride = bytes * (right - left + 1);
	int xs = left;
	uint32 row = 16 + stride * (first - top);

	if (screen._clipLeft - left > 0) {
		row += bytes * (screen._clipLeft - left);
		xs = screen._clipLeft;
	}

	const int count = MIN(right, screen._clipRight) - xs + 1;

	for (int y = first; y <= last; y++, row += stride) {
		if (row + (ngb._keyed ? 1 : bytes) * count > size)
			break;

		uint16 *dest = screenLine(surface, y) + xs;

		if (ngb._keyed) {
			if (blendMode)
				rowPaletteAlpha(dest, data + row, count, alpha, ngb._key);
			else
				rowPaletteKey(dest, data + row, count, ngb._key);
		} else if (is565) {
			if (blendMode)
				row565Alpha(dest, data + row, count, alpha, false);
			else
				row565(dest, data + row, count, false);
		} else if (blendMode) {
			rowPaletteAlpha(dest, data + row, count, alpha, -1);
		} else {
			rowPalette(dest, data + row, count);
		}
	}

	return changed;
}

// vrtGetCmp (10006410)
void vrtGetCmp16(const Graphics::ManagedSurface &surface, Ngb &frame) {
	const int width = g_screen16._width;
	const int height = g_screen16._height;

	frame = Ngb();
	frame._x1 = width - 1;
	frame._y1 = height - 1;
	frame._raw = true;
	frame._is565 = true;
	frame._data.resize(16 + 2 * width * height);

	byte *head = frame._data.data();

	memset(head, 0, 16);
	WRITE_LE_UINT16(head + 4, frame._x1);
	WRITE_LE_UINT16(head + 6, frame._y1);
	WRITE_LE_UINT32(head + 12, 0x01F0CD16);

	for (int y = 0; y < height && y < surface.h; y++)
		memcpy(head + 16 + 2 * width * y, surface.getBasePtr(0, y), 2 * MIN(width, static_cast<int>(surface.w)));
}

// vrtPutNgbWithShadow (10004E80)
void vrtPutNgbWithShadow16() {
	error("vrtPutNgbWithShadow is not implemented");
}

// vrtPutShadedDib (10005A00), vrtPutDibWithShadow (10005A10)
void vrtPutShadedDib16() {
	error("vrtPutShadedDib is not implemented");
}

void vrtPutDibWithShadow16() {
	error("vrtPutDibWithShadow is not implemented");
}

namespace {

// sub_100033B0, sub_10003400, sub_10003450, sub_10003490: the pixel is at position >> 16
void stretchRow(uint16 *dest, const byte *src, int count, uint32 position, uint32 step, bool is565, bool key, byte keyIndex) {
	for (int i = 0; i < count; i++, position += step) {
		const uint index = position >> 16;

		if (is565) {
			const uint16 pixel = READ_LE_UINT16(src + 2 * index);

			if (!key || pixel)
				dest[i] = pixel;
		} else if (!key || src[index] != keyIndex) {
			dest[i] = g_screen16._palette[src[index]];
		}
	}
}

} // End of anonymous namespace

// vrtStretchDib (10005D60): the nearest pixel in 16.16 steps; the RLE pictures are not drawn
Common::Rect vrtStretchDib16(Graphics::ManagedSurface &surface, const Dib16 &dib, int width, int height) {
	const Screen16 &screen = g_screen16;

	if (!dib._data || !isScreen16(surface))
		return Common::Rect();

	int left = dib._x + screen._originX;
	int right = left + width - 1;
	int top = dib._y + screen._originY;
	int bottom = top + height - 1;

	if (left > screen._clipRight)
		return Common::Rect();

	if (right < screen._clipLeft || top > screen._clipBottom || bottom < screen._clipTop || top > bottom)
		return Common::Rect();

	// guard: the DLL divides by zero
	if (width <= 0)
		return Common::Rect();

	int count = width;
	uint32 position = 0;
	const int stepX = (dib._width << 16) / width;

	if (screen._clipLeft - left > 0) {
		count = width - (screen._clipLeft - left);
		position = stepX * (screen._clipLeft - left);
		left = screen._clipLeft;
	}

	if (right - screen._clipRight > 0) {
		count -= right - screen._clipRight;
		right = screen._clipRight;
	}

	bottom = MIN(bottom, screen._clipBottom);

	const int stepY = (dib._height << 16) / height;
	int source = stepY >> 1;

	if (screen._clipTop - top > 0) {
		source += (screen._clipTop - top) * stepY;
		top = screen._clipTop;
	}

	if (dib._type == kTypeRB)
		error("vrtStretchDib: DIB_RLE is not implemented");

	const bool is565 = dib._type == kTypeCB565;
	const bool key = (dib._flags & kColorKey) != 0;
	const int pitch = ((is565 ? 2 : 1) * dib._width + 3) & ~3;
	const byte *last = dib._data + pitch * (dib._height - 1);

	if (count <= 0)
		return Common::Rect();

	for (int y = top; y <= bottom; y++, source += stepY) {
		const byte *row = last - pitch * (source >> 16);

		// guard: the rows are read from the data of the picture
		if (row < dib._data || row + (is565 ? 2 : 1) * dib._width > dib._data + dib._size)
			continue;

		stretchRow(screenLine(surface, y) + left, row, count, position, stepX, is565, key, dib._flags & 0xFF);
	}

	return Common::Rect(left, top, right + 1, bottom + 1);
}

// vrtApplyFX (10006770): sub_10003530 and sub_100035A0 on the pixels of the rectangle
Common::Rect vrtApplyFX16(Graphics::ManagedSurface &surface, int fx, int x1, int y1, int x2, int y2) {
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

	// the DLL calls a null row function
	if (fx != 0 && fx != 1)
		error("vrtApplyFX: unknown fx %d", fx);

	for (int y = top; y <= bottom; y++) {
		uint16 *row = screenLine(surface, y);

		for (int x = left; x <= right; x++) {
			const uint pixel = row[x];

			if (fx == 0) {
				const uint sum = 2 * ((pixel & 0x1F) << 3) + 4 * ((pixel & 0x7E0) >> 3) + 2 * ((pixel & 0xF800) >> 8);
				const uint level = sum >> 4;

				row[x] = ((level << 8) & 0xF800) | ((level << 3) & 0x7E0) | (level >> 3);
			} else if (static_cast<int>((pixel & 0x7E0) >> 2) - 8 * static_cast<int>(pixel & 0x1F) - static_cast<int>((pixel & 0xF800) >> 8) >= 80) {
				const uint level = MIN<uint>(((pixel & 0x7E0) >> 3) + 80, 255);

				row[x] = ((level << 8) & 0xF800) | ((level << 3) & 0x7E0) | (level >> 3);
			}
		}
	}

	return Common::Rect(left, top, right + 1, bottom + 1);
}

// vrtFade (10006880): the factor of the gamma ramp at the time, < 0 when there is nothing to do
float vrtFadeFactor(int mode, uint32 elapsed, float seconds, bool *last) {
	double start;
	double span;

	*last = false;

	if (!(seconds > 0.0f))
		return -1.0f;

	if (mode == 2) {
		start = 1.0;
		span = -1.0;
	} else if (mode == 1) {
		start = 0.0;
		span = 1.0;
	} else {
		return -1.0f;
	}

	const float rate = 1.0f / seconds;
	const double time = static_cast<double>(elapsed) * 0.001 * rate;
	float step = static_cast<float>(time);

	if (!(time < 1.0))
		step = 1.0f;

	*last = !(step < 1.0f);

	return static_cast<float>(step * span + start);
}

// the entry of the ramp scaled by the factor
uint16 vrtFadeRamp(uint16 value, float factor) {
	return static_cast<uint16>(static_cast<int>(static_cast<double>(value) * factor));
}

float vrtGetFade() {
	return g_screen16._fade;
}

void vrtSetFade(float factor) {
	g_screen16._fade = factor;
}

// the channel after the ramp: it starts as value * 257, the display takes the high byte
byte vrtGammaChannel(byte value) {
	return vrtFadeRamp(value * 257, g_screen16._fade) >> 8;
}

void vrtFade(int mode, float seconds) {
	const uint32 start = g_system->getMillis();

	for (;;) {
		bool last;
		const float factor = vrtFadeFactor(mode, g_system->getMillis() - start, seconds, &last);

		if (factor < 0.0f)
			return;

		g_screen16._fade = factor;
		g_ngi->presentRect(0, 0, g_screen16._width, g_screen16._height);
		g_system->updateScreen();

		if (last)
			return;

		Common::Event event;

		while (g_system->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_QUIT || event.type == Common::EVENT_RETURN_TO_LAUNCHER)
				return;
		}

		g_system->delayMillis(10);
	}
}

// The 8 bit virtual screen of the 1997 builds (Ngi32 of 199705)

namespace {

// the shade tables of vrtSetFadeTable, 256 bytes for every level
Common::Array<byte> &fadeTables() {
	static Common::Array<byte> tables;

	return tables;
}

// the rows of a DIB are written inside the screen, the key is not copied
void copyRow8(Graphics::ManagedSurface &surface, int x, int y, const byte *source, int count, int keyColor) {
	if (y < 0 || y >= surface.h)
		return;

	byte *dest = static_cast<byte *>(surface.getBasePtr(0, y));

	for (int i = 0; i < count; i++) {
		const int column = x + i;

		if (column < 0 || column >= surface.w)
			continue;

		if (keyColor >= 0 && source[i] == keyColor)
			continue;

		dest[column] = source[i];
	}
}

void fillRow8(Graphics::ManagedSurface &surface, int x, int y, byte value, int count) {
	if (y < 0 || y >= surface.h)
		return;

	byte *dest = static_cast<byte *>(surface.getBasePtr(0, y));

	for (int i = 0; i < count; i++) {
		const int column = x + i;

		if (column >= 0 && column < surface.w)
			dest[column] = value;
	}
}

} // End of anonymous namespace

// rsLoadFadeTable and vrtSetFadeTable: the tables of the member, one after the other
void ngiSetFadeTables(const byte *data, uint size) {
	fadeTables().clear();

	if (data && size >= 256) {
		fadeTables().resize(size);
		memcpy(fadeTables().data(), data, size);
	}
}

// the level is round_half_even((count - 1) * ratio), 0 up to count - 1
const byte *ngiGetFadeTable(float ratio) {
	const int count = fadeTables().size() >> 8;

	if (!count)
		return nullptr;

	// the Ngi32 of 199705 rounds the product to a float first (sub_1000BF50), later ones do not
	const float product = static_cast<float>(count - 1) * ratio;
	const double value = g_ngi->_gameVersion >= 199907 ? static_cast<double>(count - 1) * ratio : product;
	int level = static_cast<int>(value);
	const double fraction = value - level;

	if (fraction > 0.5 || (fraction == 0.5 && (level & 1)))
		level++;

	level = CLIP(level, 0, count - 1);

	return &fadeTables()[256 * level];
}

// vrtPutDib (10007AE0), 8 bit: the rows are stored from the bottom
Common::Rect vrtPutDib8(Graphics::ManagedSurface &surface, const Dib16 &dib, int keyColor) {
	const int width = dib._width;
	const int height = dib._height;
	const byte *data = dib._data;
	const uint32 size = dib._size;

	if (!width || !height || !data)
		return Common::Rect();

	if (dib._type == kTypeCB) {
		const int stride = 4 * ((width + 3) / 4);

		for (int row = 0; row < height; row++) {
			if (static_cast<uint32>(stride) * (row + 1) > size)
				break;

			copyRow8(surface, dib._x, dib._y + height - 1 - row, data + stride * row, width, keyColor);
		}
	} else if (dib._type == kTypeRB) {
		// the opcodes of the run length of Windows, a delta leaves the screen as it is
		uint32 pos = 0;
		int column = 0;
		int row = 0;

		while (pos + 1 < size) {
			const uint count = data[pos];

			if (count) {
				fillRow8(surface, dib._x + column, dib._y + height - 1 - row, data[pos + 1], count);
				column += count;
				pos += 2;
				continue;
			}

			const uint code = data[pos + 1];

			pos += 2;

			if (code == 0) {
				column = 0;
				row++;
			} else if (code == 1) {
				break;
			} else if (code == 2) {
				if (pos + 1 >= size)
					break;

				column += data[pos];
				row += data[pos + 1];
				pos += 2;
			} else {
				if (pos + code > size)
					break;

				copyRow8(surface, dib._x + column, dib._y + height - 1 - row, data + pos, code, -1);
				column += code;
				pos += code;

				if (pos & 1)
					pos++;
			}
		}
	} else {
		warning("STUB/untested: vrtPutDib: the picture tag %08x", dib._type);
		return Common::Rect();
	}

	return Common::Rect(dib._x, dib._y, dib._x + width, dib._y + height).findIntersectingRect(surface.getBounds());
}

// vrtPutShadedDib (10007C20): the colours of the picture go through the table, the key stays
Common::Rect vrtPutShadedDib8(Graphics::ManagedSurface &surface, const Dib16 &dib, const byte *table) {
	if (!table || !dib._data)
		return vrtPutDib8(surface, dib, -1);

	Common::Array<byte> shaded(dib._size);

	if (dib._size)
		memcpy(shaded.data(), dib._data, dib._size);

	Dib16 copy = dib;

	copy._data = shaded.data();

	if (dib._type == kTypeCB) {
		const int stride = 4 * ((dib._width + 3) / 4);
		const bool keyed = (dib._flags & 0x1000000) != 0;
		const byte key = dib._flags & 0xFF;

		for (int row = 0; row < dib._height && static_cast<uint32>(stride) * (row + 1) <= static_cast<uint32>(dib._size); row++) {
			for (int i = 0; i < dib._width; i++) {
				byte &pixel = shaded[stride * row + i];

				if (!keyed || pixel != key)
					pixel = table[pixel];
			}
		}

		return vrtPutDib8(surface, copy, keyed ? key : -1);
	}

	// run length: the runs and the literals go through the table, the opcodes stay
	uint32 pos = 0;

	while (pos + 1 < static_cast<uint32>(dib._size)) {
		const uint count = shaded[pos];

		if (count) {
			shaded[pos + 1] = table[shaded[pos + 1]];
			pos += 2;
			continue;
		}

		const uint code = shaded[pos + 1];

		pos += 2;

		if (code == 1)
			break;

		if (code == 2) {
			pos += 2;
		} else if (code >= 3) {
			for (uint i = 0; i < code && pos + i < static_cast<uint32>(dib._size); i++)
				shaded[pos + i] = table[shaded[pos + i]];

			pos += code;

			if (pos & 1)
				pos++;
		}
	}

	return vrtPutDib8(surface, copy, -1);
}

// FlipVerticalCmp (4181A0) and FlipVerticalRle (418080): the rows in the reverse order
void ngiFlipDibVertical(const Dib16 &dib, Common::Array<byte> &flipped) {
	flipped.clear();

	if (!dib._data || dib._size <= 0)
		return;

	flipped.resize(dib._size);
	memcpy(flipped.data(), dib._data, dib._size);

	if (dib._type == kTypeCB) {
		const int stride = 4 * ((dib._width + 3) / 4);

		for (int row = 0; row < dib._height && stride * (row + 1) <= dib._size; row++)
			memcpy(&flipped[stride * (dib._height - 1 - row)], dib._data + stride * row, stride);

		return;
	}

	// the first word of the first row stays behind, as in the original
	const int words = dib._size / 2;

	if (words < 3)
		return;

	WRITE_LE_UINT16(&flipped[2 * (words - 1)], 0x100);

	int target = 0;
	int begin = words - 3;
	int end = words - 2;

	while (begin > 0) {
		while (begin > 0 && READ_LE_UINT16(dib._data + 2 * begin) != 0)
			begin--;

		const int count = end - begin;

		memcpy(&flipped[2 * target], dib._data + 2 * (begin + 1), 2 * count);
		target += count;
		end = begin;
		begin--;
	}
}

// ngiGetNgbWidth/Height, ngiSetNgbOrigin and ngiShiftNgbOrigin work on the header of the frame
bool Ngb::load(const byte *file, uint size) {
	if (size < 16)
		return false;

	_x0 = READ_LE_INT16(&file[0]);
	_y0 = READ_LE_INT16(&file[2]);
	_x1 = READ_LE_INT16(&file[4]);
	_y1 = READ_LE_INT16(&file[6]);
	_key = file[8];
	_keyed = file[9];

	const uint32 magic = READ_LE_UINT32(&file[12]);

	_is565 = false;

	if (magic == 0x01EFCDAB) {
		_raw = false;
	} else if (magic == 0x01F0CDAB) {
		_raw = true;
	} else if (magic == 0x01F0CD16) {
		_raw = true;
		_is565 = true;
	} else {
		return false;
	}

	_data.resize(size);
	memcpy(_data.data(), file, size);

	return true;
}

void Ngb::setOrigin(int x, int y) {
	_x1 += x - _x0;
	_x0 = x;
	_y1 += y - _y0;
	_y0 = y;
}

void Ngb::shiftOrigin(int dx, int dy) {
	_x0 += dx;
	_x1 += dx;
	_y0 += dy;
	_y1 += dy;
}

// ngiSetNgbOriginX (10001080), ngiSetNgbOriginY (100010A0)
void Ngb::setOriginX(int x) {
	_x1 += x - _x0;
	_x0 = x;
}

void Ngb::setOriginY(int y) {
	_y1 += y - _y0;
	_y0 = y;
}

// vrtPutNgb (10006490) and vrtPutNgbWithShadow: the clip is the screen
Common::Rect vrtPutNgb8(Graphics::ManagedSurface &surface, const Ngb &ngb, const byte *shadowTable) {
	const int x0 = ngb._x0;
	const int x1 = ngb._x1;
	const int y0 = ngb._y0;
	const int y1 = ngb._y1;
	const int clipRight = surface.w - 1;
	const int clipBottom = surface.h - 1;

	if (clipRight < x0 || x1 < 0 || y0 > clipBottom || y1 < 0)
		return Common::Rect();

	const int top = MAX(0, y0);
	const int bottom = MIN(clipBottom, y1);
	const uint32 size = ngb._data.size();
	const byte *data = ngb._data.data();

	for (int y = top; y <= bottom; y++) {
		byte *row = static_cast<byte *>(surface.getBasePtr(0, y));

		if (ngb._raw) {
			const int width = x1 - x0 + 1;
			const int start = MAX(x0, 0);
			const int end = MIN(x1, clipRight);
			const uint32 offset = 16 + static_cast<uint32>(width) * (y - y0) + (start - x0);

			if (offset + (end - start + 1) > size)
				continue;

			for (int x = start; x <= end; x++) {
				const byte source = data[offset + x - start];

				if (!shadowTable) {
					if (!ngb._keyed || source != ngb._key)
						row[x] = source;
				} else if (!ngb._keyed || source != 0) {
					row[x] = source == 1 ? shadowTable[row[x]] : source;
				}
			}

			continue;
		}

		const uint32 rowOffsetPos = 16 + 4 * (y - y0);

		if (rowOffsetPos + 4 > size)
			continue;

		uint32 pos = READ_LE_UINT32(&data[rowOffsetPos]);
		int x = x0;

		while (pos + 4 <= size) {
			const uint32 value = READ_LE_UINT32(&data[pos]);

			if (value & 0x8000)
				break;

			const int skip = value & 0xFFFF;
			const int count = value >> 16;
			const int spanStart = x + skip;

			pos += 4;

			if (pos + count > size)
				break;

			const byte *source = data + pos;

			pos += count;
			x = spanStart + count;

			for (int i = 0; i < count; i++) {
				const int column = spanStart + i;

				if (column < 0 || column > clipRight)
					continue;

				row[column] = !shadowTable ? source[i] : (source[i] == 1 ? shadowTable[row[column]] : source[i]);
			}
		}
	}

	return Common::Rect(MAX(0, x0), top, MIN(clipRight, x1) + 1, bottom + 1);
}

// vrtRectangle (10007230), 8 bit: the colour goes through the table of the shade, no alpha
Common::Rect vrtRectangle8(Graphics::ManagedSurface &surface, int color, int x1, int y1, int x2, int y2, const byte *table) {
	const Common::Rect area = Common::Rect(x1, y1, x2 + 1, y2 + 1).findIntersectingRect(surface.getBounds());

	if (area.isEmpty())
		return Common::Rect();

	// a colour with the bit 0x10000 is never mapped, the bit is dropped
	const byte value = (table && !(color & 0x10000)) ? table[color & 0xFF] : (color & 0xFF);

	for (int y = area.top; y < area.bottom; y++)
		fillRow8(surface, area.left, y, value, area.width());

	return area;
}

// vrtTextOut (the import 21): every glyph is a DIB of the font, drawn at x, then x advances
Common::Rect vrtTextOut8(Graphics::ManagedSurface &surface, const Dib16 &font, const uint32 *offsets, const byte *advances, const byte *text, int length, int x, int y) {
	static bool warned = false;

	if (!warned) {
		warning("STUB/untested: vrtTextOut8");
		warned = true;
	}

	Common::Rect area;

	for (int i = 0; i < length; i++) {
		Dib16 glyph = font;

		glyph._x = x;
		glyph._y = y;
		glyph._data = font._data + offsets[text[i]];
		glyph._size = MAX<int>(0, font._size - static_cast<int>(offsets[text[i]]));

		const Common::Rect drawn = vrtPutDib8(surface, glyph, -1);

		if (!drawn.isEmpty())
			area.extend(drawn);

		x += advances[text[i]];
	}

	return area;
}

} // End of namespace NGI
