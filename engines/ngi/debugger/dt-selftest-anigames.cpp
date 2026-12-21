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

#include "common/array.h"
#include "common/debug.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/hashmap.h"
#include "common/random.h"
#include "common/savefile.h"
#include "common/str.h"

#include "graphics/managed_surface.h"

#include "common/system.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/ngi32.h"
#include "ngi/ngi32vrt.h"
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/client/client.h"
#include "ngi/adv/anigames/client/foto.h"
#include "ngi/adv/anigames/client/lists.h"
#include "ngi/adv/anigames/client/office.h"
#include "ngi/adv/anigames/client/sea.h"
#include "ngi/adv/anigames/client/sealaunch.h"
#include "ngi/adv/anigames/client/talks.h"
#include "ngi/adv/anigames/client/speechwin.h"
#include "ngi/adv/anigames/sound.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/anigames/scene.h"
#include "ngi/debugger/dt-internal.h"

namespace NGI {
namespace DT {

namespace {

// ---- Ngi32 of the 2002 DLL: dttest=agngi32, the lines of the log ----

enum {
	kWidth = 48,
	kHeight = 40
};

const uint32 kTypeRb = MKTAG('R', 'B', 0, 0);
const uint32 kTypeCb = MKTAG('C', 'B', 0, 0);
const uint32 kTypeCb565 = MKTAG('C', 'B', 5, 'e');
const uint32 kTypeUnknown = MKTAG('X', 'B', 0, 0);

uint32 fnv(const byte *data, uint size, uint32 hash = 0x811C9DC5) {
	for (uint i = 0; i < size; i++)
		hash = (hash ^ data[i]) * 0x01000193;

	return hash;
}

typedef Common::Array<byte> Bytes;

void append(Bytes &out, const char *values, int count) {
	for (int i = 0; i < count; i++)
		out.push_back(values[i]);
}

Bytes makeRb(int w, int h) {
	Bytes out;

	for (int r = 0; r < h; r++) {
		const int n = 3 + r % 4;
		const int lit = 3 + r % 3;
		const int rest = w - n - 2 - lit;
		const byte fill = rest > 0 ? rest : 1;

		out.push_back(n);
		out.push_back(10 + r);
		out.push_back(2);
		out.push_back(1);
		out.push_back(0);
		out.push_back(lit);

		for (int i = 0; i < lit; i++)
			out.push_back((r * 17 + i * 5 + 1) & 0xFF);

		if (lit & 1)
			out.push_back(0);

		if (r % 4 == 1) {
			append(out, "\0\2\1\0\1\1", 6);
		} else if (r == 6) {
			append(out, "\0\2\2\1", 4);
			out.push_back(fill);
			out.push_back(99);
		} else {
			out.push_back(fill);
			out.push_back(99);
		}

		out.push_back(0);
		out.push_back(0);
	}

	out.push_back(0);
	out.push_back(1);

	return out;
}

Bytes makeCb(int w, int h) {
	const int stride = (w + 3) & ~3;
	Bytes out(stride * h);

	for (int r = 0; r < h; r++) {
		for (int i = 0; i < w; i++)
			out[stride * r + i] = (r + i) % 3 ? (r * 31 + i * 7) % 6 : (r * 3 + i) & 0xFF;
	}

	return out;
}

Bytes make565(int w, int h) {
	const int stride = (2 * w + 3) & ~3;
	Bytes out(stride * h);

	for (int r = 0; r < h; r++) {
		for (int i = 0; i < w; i++)
			WRITE_LE_UINT16(&out[stride * r + 2 * i], (r + i) % 4 ? (r * 977 + i * 131) & 0xFFFF : 0);
	}

	return out;
}

Bytes makeFont() {
	Bytes f(0x810 + 256);

	f[0] = 'E';
	f[1] = 'f';
	f[2] = 'n';
	f[3] = 't';
	WRITE_LE_UINT32(&f[4], 5);
	WRITE_LE_UINT32(&f[8], 1);

	int offset = 0;

	for (int ch = 65; ch < 69; ch++) {
		const int width = ch - 62;

		WRITE_LE_UINT32(&f[16 + 8 * ch], offset);
		WRITE_LE_UINT32(&f[16 + 8 * ch + 4], width);

		for (int r = 0; r < 5; r++) {
			for (int c = 0; c < width; c++)
				f[0x810 + offset + r * width + c] = (r * 3 + c * 5 + ch) % 3 ? 1 : 0;
		}

		offset += width * 5;
	}

	return f;
}

Dib16 makeDib(uint32 type, const Bytes &data, int w, int h, int x, int y, uint32 flags = 0) {
	Dib16 dib;

	dib._x = x;
	dib._y = y;
	dib._width = w;
	dib._height = h;
	dib._data = data.data();
	dib._size = data.size();
	dib._type = type;
	dib._flags = flags;

	return dib;
}

Bytes ngbHeader(int x0, int y0, int x1, int y1, int key, int keyed, uint32 tag) {
	Bytes out(16);

	WRITE_LE_UINT16(&out[0], x0);
	WRITE_LE_UINT16(&out[2], y0);
	WRITE_LE_UINT16(&out[4], x1);
	WRITE_LE_UINT16(&out[6], y1);
	out[8] = key;
	out[9] = keyed;
	WRITE_LE_UINT32(&out[12], tag);

	return out;
}

void appendBytes(Bytes &out, const Bytes &more) {
	for (uint i = 0; i < more.size(); i++)
		out.push_back(more[i]);
}

Bytes ngbRle(int x0, int y0, int w, int h, int key = 0, int keyed = 0) {
	Bytes table;
	Bytes body;
	const int base = 16 + 4 * h;

	for (int r = 0; r < h; r++) {
		const int skips[3] = {1 + r % 3, 2, 1 + r % 2};
		const int counts[3] = {3, 2 + r % 4, 3};

		Bytes offset(4);

		WRITE_LE_UINT32(&offset[0], base + body.size());
		appendBytes(table, offset);

		for (int k = 0; k < 3; k++) {
			Bytes span(4);

			WRITE_LE_UINT16(&span[0], skips[k]);
			WRITE_LE_UINT16(&span[2], counts[k]);
			appendBytes(body, span);

			for (int j = 0; j < counts[k]; j++)
				body.push_back((r * 29 + k * 13 + j * 7 + 3) & 0xFF);
		}

		Bytes end(4);

		WRITE_LE_UINT16(&end[0], 0x8000);
		appendBytes(body, end);
	}

	Bytes out = ngbHeader(x0, y0, x0 + w - 1, y0 + h - 1, key, keyed, 0x01EFCDAB);

	appendBytes(out, table);
	appendBytes(out, body);

	return out;
}

Bytes ngbFlat8(int x0, int y0, int w, int h, int key = 0, int keyed = 0) {
	Bytes out = ngbHeader(x0, y0, x0 + w - 1, y0 + h - 1, key, keyed, 0x01F0CDAB);

	for (int r = 0; r < h; r++) {
		for (int x = 0; x < w; x++)
			out.push_back((r * 31 + x * 11) % 7);
	}

	return out;
}

Bytes ngbFlat565(int x0, int y0, int w, int h, int key = 0, int keyed = 0) {
	Bytes out = ngbHeader(x0, y0, x0 + w - 1, y0 + h - 1, key, keyed, 0x01F0CD16);

	for (int r = 0; r < h; r++) {
		for (int x = 0; x < w; x++) {
			Bytes pixel(2);

			WRITE_LE_UINT16(&pixel[0], (r + x) % 5 ? (r * 977 + x * 131 + 5) & 0xFFFF : 0);
			appendBytes(out, pixel);
		}
	}

	return out;
}

class AgNgi32 {
public:
	AgNgi32() : _rb(makeRb(20, 9)), _cb(makeCb(21, 9)), _565(make565(13, 7)), _font(makeFont()) {
		_surface.create(kWidth, kHeight, Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0));
	}

	void run() {
		dibs();
		rectangles();
		texts();
		clipStack();
		lines();
		ngbs();
		stretches();
		fades();
	}

private:
	Graphics::ManagedSurface _surface;
	Bytes _rb;
	Bytes _cb;
	Bytes _565;
	Bytes _font;

	// the screen of the test: the background and the palette
	void reset() {
		vrtBind16(kWidth, kHeight);

		uint32 palette[256];

		for (int i = 0; i < 256; i++)
			palette[i] = (i * 2113 + i * i * 7 + 99) & 0xFFFF;

		ngiSetPalettePointer(palette);

		for (int y = 0; y < kHeight; y++) {
			uint16 *row = reinterpret_cast<uint16 *>(_surface.getBasePtr(0, y));

			for (int x = 0; x < kWidth; x++)
				row[x] = (x * 2531 + y * 7919 + x * y * 31 + 12345) & 0xFFFF;
		}
	}

	void emit(const char *name, const Common::Rect &area) {
		const uint32 hash = fnv(static_cast<const byte *>(_surface.getBasePtr(0, 0)), 2 * kWidth * kHeight);

		if (area.isEmpty())
			debug("DT agngi32 %s %08x -", name, hash);
		else
			debug("DT agngi32 %s %08x %d,%d,%d,%d", name, hash, area.left, area.top, area.right, area.bottom);
	}

	void dibs() {
		reset();
		emit("dib_rb", vrtPutDib16(_surface, makeDib(kTypeRb, _rb, 20, 9, 5, 7), 0, 255));
		reset();
		emit("dib_rb_a", vrtPutDib16(_surface, makeDib(kTypeRb, _rb, 20, 9, 5, 7), 1, 100));
		reset();
		vrtSetClipRect(8, 9, 30, 13);
		emit("dib_rb_clip", vrtPutDib16(_surface, makeDib(kTypeRb, _rb, 20, 9, 5, 7), 0, 255));
		reset();
		vrtSetClipRect(2, 2, 12, 39);
		emit("dib_rb_clip2", vrtPutDib16(_surface, makeDib(kTypeRb, _rb, 20, 9, -6, -3), 1, 150));
		reset();
		vrtSetOrigin(4, 2);
		emit("dib_rb_origin", vrtPutDib16(_surface, makeDib(kTypeRb, _rb, 20, 9, 3, 3), 0, 255));
		reset();
		emit("dib_rb_out", vrtPutDib16(_surface, makeDib(kTypeRb, _rb, 20, 9, 60, 7), 0, 255));
		reset();
		emit("dib_cb", vrtPutDib16(_surface, makeDib(kTypeCb, _cb, 21, 9, 4, 6), 0, 255));
		reset();
		emit("dib_cb_key", vrtPutDib16(_surface, makeDib(kTypeCb, _cb, 21, 9, 4, 6, 0x1000002), 0, 255));
		reset();
		emit("dib_cb_a", vrtPutDib16(_surface, makeDib(kTypeCb, _cb, 21, 9, 4, 6), 1, 77));
		reset();
		emit("dib_cb_keya", vrtPutDib16(_surface, makeDib(kTypeCb, _cb, 21, 9, 4, 6, 0x1000002), 1, 77));
		reset();
		vrtSetClipRect(7, 8, 15, 12);
		emit("dib_cb_clip", vrtPutDib16(_surface, makeDib(kTypeCb, _cb, 21, 9, 4, 6), 0, 255));
		reset();
		emit("dib_565", vrtPutDib16(_surface, makeDib(kTypeCb565, _565, 13, 7, 30, 20), 0, 255));
		reset();
		emit("dib_565_key", vrtPutDib16(_surface, makeDib(kTypeCb565, _565, 13, 7, 30, 20, 0x1000000), 0, 255));
		reset();
		emit("dib_565_a", vrtPutDib16(_surface, makeDib(kTypeCb565, _565, 13, 7, 30, 20), 1, 200));
		reset();
		emit("dib_565_keya", vrtPutDib16(_surface, makeDib(kTypeCb565, _565, 13, 7, 30, 20, 0x1000000), 1, 200));
		reset();
		vrtSetClipRect(33, 22, 40, 25);
		emit("dib_565_clip", vrtPutDib16(_surface, makeDib(kTypeCb565, _565, 13, 7, 30, 20), 0, 255));
		reset();
		emit("dib_unknown", vrtPutDib16(_surface, makeDib(kTypeUnknown, _cb, 21, 9, 4, 6), 0, 255));
	}

	void rectangles() {
		reset();
		emit("rect_0", vrtRectangle16(_surface, 0xA0C0E0, 5, 6, 20, 14, 0, 255));
		reset();
		emit("rect_a", vrtRectangle16(_surface, 0xFF8040, 5, 6, 20, 14, 1, 90));
		reset();
		emit("rect_a255", vrtRectangle16(_surface, 0xFFFFFF, 5, 6, 20, 14, 1, 255));
		reset();
		vrtSetClipRect(8, 8, 15, 12);
		emit("rect_clip", vrtRectangle16(_surface, 0x102030, 2, 2, 40, 30, 0, 255));
		reset();
		vrtSetOrigin(3, 4);
		emit("rect_origin", vrtRectangle16(_surface, 0x30FF10, -1, -2, 9, 5, 1, 128));
		reset();
		emit("rect_out", vrtRectangle16(_surface, 0x30FF10, 60, 2, 70, 5, 0, 255));
	}

	void texts() {
		FontInfo info;

		ngiGetFntInfo(_font.data(), &info);
		reset();
		emit("text_a", vrtPutText16(_surface, &info, "ABCD", 3, 4));
		reset();
		info._color = 0x07E0;
		emit("text_b", vrtPutText16(_surface, &info, "DCB AB", 2, 20));
	}

	void clip(const char *name) {
		int rect[4];

		vrtGetClipRect(rect);
		debug("DT agngi32 %s %d %d %d %d", name, rect[0], rect[1], rect[2], rect[3]);
	}

	void clipStack() {
		reset();
		clip("clip_0");
		vrtPushClipRect(5, 6, 30, 20);
		clip("clip_push_rect");
		vrtPushClipY(8, 15);
		clip("clip_push_y");
		vrtPushClipY(0, 100);
		clip("clip_push_y2");
		vrtPushClipRect(-3, -3, 100, 100);
		clip("clip_push_rect2");
		vrtPopClipRect();
		clip("clip_pop_rect");
		vrtPopClipY();
		clip("clip_pop_y");
		vrtPopClipY();
		clip("clip_pop_y2");
		vrtPopClipRect();
		clip("clip_pop_rect2");
		vrtSetOrigin(1, 1);
		vrtSetClipRect(2, 3, 40, 30);

		int rect[4];

		vrtGetClipRect(rect);
		debug("DT agngi32 clip_set %d %d %d %d", rect[0], rect[1], rect[2], rect[3]);
	}

	static Ngb frame(const Bytes &file) {
		Ngb ngb;

		ngb.load(file.data(), file.size());

		return ngb;
	}

	void pixelGrid(const char *name, const Ngb &ngb) {
		Bytes values;
		int count = 0;

		for (int y = ngb._y0 - 1; y <= ngb._y1 + 1; y++) {
			for (int x = ngb._x0 - 1; x <= ngb._x1 + 1; x++) {
				Bytes value(4);

				WRITE_LE_UINT32(&value[0], ngiGetNgbPixel(ngb, x, y));
				appendBytes(values, value);
				count++;
			}
		}

		debug("DT agngi32 %s %08x %d", name, fnv(values.data(), values.size()), count);
	}

	void origin(const char *name, const Ngb &ngb) {
		debug("DT agngi32 %s (%d, %d, %d, %d)", name, ngb._x0, ngb._y0, ngb._x1, ngb._y1);
	}

	void ngbs() {
		const Bytes rleFile = ngbRle(6, 5, 17, 8);
		const Bytes rleKeyFile = ngbRle(6, 5, 17, 8, 4, 1);
		const Bytes f8File = ngbFlat8(7, 6, 14, 6);
		const Bytes f8KeyFile = ngbFlat8(7, 6, 14, 6, 3, 1);
		const Bytes f565File = ngbFlat565(20, 12, 11, 5);
		const Bytes f565KeyFile = ngbFlat565(20, 12, 11, 5, 5, 1);
		const Ngb rle = frame(rleFile);
		const Ngb f8 = frame(f8File);
		const Ngb f8Key = frame(f8KeyFile);
		const Ngb f565 = frame(f565File);
		const Ngb f565Key = frame(f565KeyFile);

		reset();
		emit("ngb_rle", vrtPutNgb16(_surface, rle, 0, 255));
		reset();
		emit("ngb_rle_a", vrtPutNgb16(_surface, rle, 1, 120));
		reset();
		emit("ngb_f8", vrtPutNgb16(_surface, f8, 0, 255));
		reset();
		emit("ngb_f8_a", vrtPutNgb16(_surface, f8, 1, 90));
		reset();
		emit("ngb_f8_key", vrtPutNgb16(_surface, f8Key, 0, 255));
		reset();
		emit("ngb_f8_keya", vrtPutNgb16(_surface, f8Key, 1, 90));
		reset();
		emit("ngb_565", vrtPutNgb16(_surface, f565, 0, 255));
		reset();
		emit("ngb_565_a", vrtPutNgb16(_surface, f565, 1, 180));
		reset();
		emit("ngb_565_key", vrtPutNgb16(_surface, f565Key, 0, 255));
		reset();
		emit("ngb_565_keya", vrtPutNgb16(_surface, f565Key, 1, 180));
		reset();
		vrtSetClipRect(9, 7, 18, 10);
		emit("ngb_rle_clip", vrtPutNgb16(_surface, rle, 0, 255));
		reset();
		vrtSetClipRect(0, 0, 10, 6);
		emit("ngb_rle_clip2", vrtPutNgb16(_surface, rle, 0, 255));
		reset();
		vrtSetClipRect(10, 8, 17, 9);
		emit("ngb_f8_clip", vrtPutNgb16(_surface, f8, 0, 255));
		reset();
		vrtSetClipRect(22, 13, 28, 15);
		emit("ngb_565_clip", vrtPutNgb16(_surface, f565, 0, 255));
		reset();
		vrtSetOrigin(3, 2);
		emit("ngb_rle_origin", vrtPutNgb16(_surface, rle, 1, 200));
		reset();
		emit("ngb_out", vrtPutNgb16(_surface, frame(ngbFlat8(60, 5, 6, 6)), 0, 255));

		pixelGrid("ngb_px_rle", rle);
		pixelGrid("ngb_px_rle_k", frame(rleKeyFile));
		pixelGrid("ngb_px_f8", f8);
		pixelGrid("ngb_px_f8_k", f8Key);
		pixelGrid("ngb_px_565", f565);

		Ngb moved = rle;

		moved.setOrigin(30, 20);
		origin("ngb_origin", moved);
		moved.setOriginX(3);
		moved.setOriginY(4);
		origin("ngb_origin_xy", moved);
		moved.shiftOrigin(-2, 7);
		debug("DT agngi32 ngb_origin_shift (%d, %d, %d, %d) %d %d", moved._x0, moved._y0, moved._x1, moved._y1, moved.width(), moved.height());
		pixelGrid("ngb_px_shifted", moved);

		reset();

		Ngb cmp;

		vrtGetCmp16(_surface, cmp);
		debug("DT agngi32 getcmp %08x %u (%d, %d, %d, %d)", fnv(cmp._data.data(), cmp._data.size()), cmp._data.size(), cmp._x0, cmp._y0, cmp._x1, cmp._y1);
		pixelGrid("ngb_px_cmp", cmp);
		memset(_surface.getBasePtr(0, 0), 0, 2 * kWidth * kHeight);
		vrtSetClipRect(4, 3, 40, 30);
		cmp.setOrigin(2, 1);
		emit("getcmp_back", vrtPutNgb16(_surface, cmp, 1, 128));
	}

	void stretches() {
		struct Stretch {
			const char *_name;
			const Bytes *_data;
			uint32 _type;
			int _w;
			int _h;
			uint32 _flags;
			int _width;
			int _height;
			int _x;
			int _y;
			int _clip[4];
		};
		const Bytes unknown = _cb;
		const Stretch cases[] = {
			{"stretch_cb_up", &_cb, kTypeCb, 21, 9, 0, 38, 17, 4, 3, {-1, 0, 0, 0}},
			{"stretch_cb_down", &_cb, kTypeCb, 21, 9, 0, 10, 4, 20, 20, {-1, 0, 0, 0}},
			{"stretch_cb_key", &_cb, kTypeCb, 21, 9, 0x1000002, 30, 14, 9, 10, {-1, 0, 0, 0}},
			{"stretch_cb_clip", &_cb, kTypeCb, 21, 9, 0, 38, 17, -6, -4, {3, 2, 20, 11}},
			{"stretch_565_up", &_565, kTypeCb565, 13, 7, 0, 26, 14, 10, 5, {-1, 0, 0, 0}},
			{"stretch_565_down", &_565, kTypeCb565, 13, 7, 0, 6, 3, 30, 30, {-1, 0, 0, 0}},
			{"stretch_565_key", &_565, kTypeCb565, 13, 7, 0x1000000, 30, 20, 12, 14, {-1, 0, 0, 0}},
			{"stretch_565_clip", &_565, kTypeCb565, 13, 7, 0, 26, 14, 30, 28, {32, 30, 40, 34}},
			{"stretch_out", &_cb, kTypeCb, 21, 9, 0, 10, 4, 70, 2, {-1, 0, 0, 0}},
			{"stretch_unk", &unknown, 0x58420000, 21, 9, 0, 24, 12, 3, 20, {-1, 0, 0, 0}}
		};

		for (uint i = 0; i < ARRAYSIZE(cases); i++) {
			const Stretch &c = cases[i];

			reset();

			if (c._clip[0] >= 0)
				vrtSetClipRect(c._clip[0], c._clip[1], c._clip[2], c._clip[3]);

			emit(c._name, vrtStretchDib16(_surface, makeDib(c._type, *c._data, c._w, c._h, c._x, c._y, c._flags), c._width, c._height));
		}

		reset();
		vrtSetOrigin(3, 4);
		emit("stretch_origin", vrtStretchDib16(_surface, makeDib(kTypeCb565, _565, 13, 7, 2, 2), 20, 11));

		reset();
		emit("fx_0", vrtApplyFX16(_surface, 0, 4, 4, 30, 20));
		reset();
		emit("fx_1", vrtApplyFX16(_surface, 1, 4, 4, 30, 20));
		reset();
		vrtSetClipRect(6, 7, 22, 25);
		emit("fx_0_clip", vrtApplyFX16(_surface, 0, -5, -5, 60, 60));
		reset();
		emit("fx_out", vrtApplyFX16(_surface, 1, 60, 60, 70, 70));

		for (int fx = 1; fx >= 0; fx--) {
			reset();

			for (int y = 0; y < kHeight; y++) {
				uint16 *row = reinterpret_cast<uint16 *>(_surface.getBasePtr(0, y));

				for (int x = 0; x < kWidth; x++)
					row[x] = (((x * 5) & 0x1F) << 11) | (((x * 3 + y * 5) & 0x3F) << 5) | ((y * 3) & 0x1F);
			}

			emit(fx ? "fx_1_gradient" : "fx_0_gradient", vrtApplyFX16(_surface, fx, 0, 0, kWidth - 1, kHeight - 1));
		}
	}

	static uint32 floatBits(float value) {
		uint32 bits;

		memcpy(&bits, &value, sizeof(bits));

		return bits;
	}

	void fades() {
		const int modes[] = {1, 2, 0, 3};
		const float seconds[] = {1.5f, 0.25f, 0.0f};
		const uint32 times[] = {0, 1, 100, 749, 1000, 1499, 1500, 1501, 4000};

		for (uint m = 0; m < ARRAYSIZE(modes); m++) {
			for (uint s = 0; s < ARRAYSIZE(seconds); s++) {
				Common::String line = Common::String::format("fade_%d_%s", modes[m], seconds[s] == 1.5f ? "1.5" : seconds[s] == 0.25f ? "0.25" : "0.0");

				for (uint t = 0; t < ARRAYSIZE(times); t++) {
					bool last;
					const float factor = vrtFadeFactor(modes[m], times[t], seconds[s], &last);

					if (factor < 0.0f)
						line += " -";
					else
						line += Common::String::format(" %08x:%d", floatBits(factor), last ? 1 : 0);
				}

				debug("DT agngi32 %s", line.c_str());
			}
		}

		const float factors[] = {1.0f, 0.5f, 0.3333333f, 0.0f};
		const char *names[] = {"1.0", "0.5", "0.3333333", "0.0"};
		const uint16 values[] = {0, 1, 257, 32768, 65535};

		for (uint f = 0; f < ARRAYSIZE(factors); f++) {
			Bytes table;
			Common::String line = Common::String::format("ramp_%s [", names[f]);

			for (uint v = 0; v < ARRAYSIZE(values); v++)
				line += Common::String::format(v ? ", %u" : "%u", vrtFadeRamp(values[v], factors[f]));

			for (int i = 0; i < 256; i++)
				table.push_back(vrtFadeRamp(i * 257, factors[f]) >> 8);

			debug("DT agngi32 %s] %08x", line.c_str(), fnv(table.data(), table.size()));
		}
	}

	void lines() {
		static const uint32 patterns[] = {0xFFFFFFFF, 0x0F0F3333, 0xAAAAAAAA, 0x81234567};
		static const int coordinates[10][4] = {
			{2, 3, 40, 12}, {5, 30, 14, 2}, {3, 3, 30, 30}, {40, 35, 4, 6}, {3, 10, 44, 10},
			{44, 12, 3, 12}, {9, 2, 9, 36}, {9, 36, 9, 1}, {-5, -3, 55, 44}, {20, 30, 21, 2}
		};

		for (int i = 0; i < 10; i++) {
			const Common::String name = Common::String::format("line_%d", i);

			reset();
			emit(name.c_str(), vrtLine16(_surface, 0xE0A040 + i * 0x101, patterns[i % 4], coordinates[i][0], coordinates[i][1], coordinates[i][2], coordinates[i][3]));
		}

		reset();
		vrtSetClipRect(10, 8, 33, 25);
		emit("line_clip_a", vrtLine16(_surface, 0x40E0A0, 0xFFFFFFFF, 2, 2, 45, 38));
		emit("line_clip_b", vrtLine16(_surface, 0xC040E0, 0x55555555, 40, 5, 12, 30));
		reset();
		vrtSetOrigin(2, 3);
		emit("line_origin", vrtLine16(_surface, 0x808080, 0xF0F0F0F0, 0, 0, 20, 9));
		reset();
		emit("pixel_a", vrtPutPixel16(_surface, 0xFF2040, 10, 11));
		emit("pixel_out", vrtPutPixel16(_surface, 0xFF2040, 60, 11));
		vrtSetOrigin(5, 5);
		emit("pixel_origin", vrtPutPixel16(_surface, 0x20FF40, 10, 11));
	}
};

// ---- the scenes of the project: dttest=anigamesload ----

// file counts of a scene: animations, queues, fa lists, movements, phases, commands, statics
struct SceneCounts {
	int _scene;
	uint _anis;
	uint _queues;
	uint _faLists;
	uint _movements;
	uint _phases;
	uint _commands;
	uint _statics;
};

const SceneCounts kSceneCounts[] = {
	{1, 4, 0, 0, 29, 221, 0, 15},
	{55, 4, 0, 0, 28, 232, 0, 15},
	{77, 8, 0, 0, 59, 617, 0, 25},
	{168, 1, 0, 0, 27, 93, 0, 11},
	{205, 1, 1, 0, 2, 21, 6, 3},
	{241, 0, 0, 0, 0, 0, 0, 0},
	{243, 0, 0, 0, 0, 0, 0, 0},
	{247, 0, 0, 0, 0, 0, 0, 0},
	{251, 0, 0, 0, 0, 0, 0, 0},
	{272, 0, 0, 0, 0, 0, 0, 0},
	{273, 0, 0, 0, 0, 0, 0, 0},
	{277, 0, 0, 0, 0, 0, 0, 0},
	{288, 0, 0, 0, 0, 0, 0, 0},
	{294, 3, 0, 0, 19, 130, 0, 14},
	{324, 0, 0, 0, 0, 0, 0, 0},
	{325, 0, 0, 0, 0, 0, 0, 0},
	{328, 2, 0, 0, 2, 6, 0, 4},
	{334, 5, 0, 0, 8, 412, 0, 9},
	{335, 5, 0, 0, 11, 467, 0, 10},
	{336, 1, 0, 0, 1, 80, 0, 1},
	{337, 1, 0, 0, 3, 121, 0, 2},
	{338, 1, 0, 0, 1, 89, 0, 2},
	{339, 1, 0, 0, 2, 46, 0, 4},
	{448, 1, 0, 0, 25, 167, 0, 11},
	{468, 1, 0, 0, 16, 114, 0, 7},
	{572, 0, 0, 0, 0, 0, 0, 0},
	{575, 0, 0, 0, 0, 0, 0, 0}
};

// the counts of the files: the load adds the phase that ends a movement and the mirrored statics
void checkSceneCounts(uint &failed) {
	GameLoader *loader = g_ngi->_gameLoader.get();

	for (uint i = 0; i < ARRAYSIZE(kSceneCounts); i++) {
		const SceneCounts &expected = kSceneCounts[i];
		SceneTag *tag = nullptr;

		if (loader->getSceneTagBySceneId(expected._scene, &tag) && !tag->_scene)
			loader->loadScene(expected._scene);

		if (!tag || !tag->_scene) {
			failed++;
			debug("DT anigamesload FAILED scene %d is not loaded", expected._scene);

			continue;
		}

		const Scene *scene = tag->_scene;
		SceneCounts got = {expected._scene, scene->_aniObjects.size(), scene->_messageQueues.size(), scene->_faObjects.size(), 0, 0, 0, 0};

		for (uint a = 0; a < scene->_aniObjects.size(); a++) {
			const AniObject *ani = scene->_aniObjects[a];

			for (uint s = 0; s < ani->_staticsList.size(); s++)
				got._statics += (ani->_staticsList[s]->_id & 0x4000) == 0;

			got._movements += ani->_movements.size();

			for (uint m = 0; m < ani->_movements.size(); m++) {
				const Movement *mov = ani->_movements[m];

				got._phases += mov->_phases.size() - (!mov->_currMovement && mov->_nextStatic != nullptr);
			}
		}

		for (uint q = 0; q < scene->_messageQueues.size(); q++)
			got._commands += scene->_messageQueues[q]->getCount();

		if (got._anis != expected._anis || got._queues != expected._queues || got._faLists != expected._faLists || got._movements != expected._movements ||
				got._phases != expected._phases || got._commands != expected._commands || got._statics != expected._statics) {
			failed++;
			debug("DT anigamesload FAILED scene %d ani %u/%u qu %u/%u fa %u/%u mov %u/%u phases %u/%u cmd %u/%u statics %u/%u", expected._scene, got._anis,
				expected._anis, got._queues, expected._queues, got._faLists, expected._faLists, got._movements, expected._movements, got._phases, expected._phases,
				got._commands, expected._commands, got._statics, expected._statics);
		}
	}
}

// the 2002 step at the scale 1.0 is the step of the other builds; a scaled step runs
void checkMovementSteps(uint &checked, uint &failed, uint &hash) {
	GameLoader *loader = g_ngi->_gameLoader.get();

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		SceneTag *tag = nullptr;

		loader->getSceneTagBySceneId(it->_sceneId, &tag);

		if (!tag->_scene)
			continue;

		for (uint a = 0; a < tag->_scene->_aniObjects.size(); a++) {
			AniObject *ani = tag->_scene->_aniObjects[a];

			for (uint m = 0; m < ani->_movements.size(); m++) {
				Movement *mov = ani->_movements[m];

				if (mov->_curFrame != 0 || !mov->_curPhase)
					continue;

				const uint count = mov->_currMovement ? mov->_currMovement->_phases.size() : mov->_phases.size();
				Common::Array<int> countdowns;
				const PointList offsets = mov->_framePosOffsets;

				for (uint i = 0; i < count; i++)
					countdowns.push_back((mov->_currMovement ? mov->_currMovement->_phases[i] : mov->_phases[i])->_countdown);

				Common::Array<Common::Point> path[3];

				for (int pass = 0; pass < 3; pass++) {
					for (uint i = 0; i < count; i++)
						(mov->_currMovement ? mov->_currMovement->_phases[i] : mov->_phases[i])->_countdown = countdowns[i];

					mov->_curFrame = 0;
					mov->updateCurrDynamicPhase();
					mov->_x = 1000;
					mov->_y = 1000;
					mov->_scale = pass == 2 ? 0.5f : 1.0f;

					if (pass == 2 && !mov->_currMovement)
						mov->scaleOffsets();

					for (uint guard = 0; guard < 10000 && mov->_curFrame != static_cast<int>(count) - 1; guard++) {
						if (pass == 0)
							mov->setNextUnscaled(nullptr, nullptr);
						else
							mov->setNextScaled(nullptr, nullptr);

						path[pass].push_back(Common::Point(mov->_x, mov->_y));
					}
				}

				// back to the loaded state
				mov->_scale = 1.0f;
				mov->_framePosOffsets = offsets;
				mov->_cumulative.clear();
				mov->_scaledCenters.clear();
				mov->_curFrame = 0;
				mov->updateCurrDynamicPhase();

				for (uint i = 0; i < count; i++)
					(mov->_currMovement ? mov->_currMovement->_phases[i] : mov->_phases[i])->_countdown = countdowns[i];

				checked++;

				if (path[0] != path[1]) {
					failed++;
					debug("DT anigamesload FAILED movement %d of the animation %d: the step at the scale 1.0 differs", mov->_id, ani->_id);
				}

				for (uint i = 0; i < path[2].size(); i++)
					hash = (hash ^ static_cast<uint>(path[2][i].x * 31 + path[2][i].y)) * 0x01000193;
			}
		}
	}
}

// ---- the scenes on the 565 screen: dttest=agdraw ----

uint hashScreen() {
	const Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	uint hash = 0x811C9DC5;

	for (int y = 0; y < screen.h; y++)
		hash = fnv(static_cast<const byte *>(screen.getBasePtr(0, y)), screen.w * screen.format.bytesPerPixel, hash);

	return hash;
}

// the palette of an animation as the log prints it: the 256 words of the table, little endian
uint hashPalette(const AniGames::Palette &palette) {
	Bytes words;

	for (int i = 0; i < 256; i++) {
		words.push_back(palette._table[i] & 0xFF);
		words.push_back(palette._table[i] >> 8);
	}

	return fnv(words.data(), words.size());
}

void drawScenes(uint &failed) {
	AniGames::Core *core = AniGames::core();
	GameLoader *loader = g_ngi->_gameLoader.get();
	uint palettes = 0;
	uint anis = 0;

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;
		Barmalei::Scene *scene = core->sceneById(id);

		if (!scene) {
			debug("DT agdraw FAILED scene %d is not loaded", id);
			failed++;

			continue;
		}

		for (uint i = 0; i < scene->_aniObjects.size(); i++) {
			const AniObject *ani = scene->_aniObjects[i];
			const AniGames::Palette *palette = core->_palettes.find(ani->_id);

			anis++;

			if (!palette) {
				debug("DT agdraw FAILED scene %d ani %d has no palette", id, ani->_id);
				failed++;

				continue;
			}

			palettes++;
			debug("DT agdraw palette %d %d %08x", id, ani->_id, hashPalette(*palette));
		}

		// the first frame: the view at the origin, what the objects show as they are loaded
		uint visible = 0;

		core->_scene = scene;
		scene->reset();
		g_ngi->_backgroundSurface.clear();
		scene->render();

		for (uint i = 0; i < scene->_renderableAnis.size(); i++)
			visible += (scene->_renderableAnis[i]->_flags & 4) ? 1 : 0;

		for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
			Bitmap *bitmap = const_cast<Bitmap *>(scene->_pictureObjects[i]->_picture->getPixelData());

			debug("DT agdraw picture %d %u flags %x z %d type %s bflags %08x", id, i, scene->_pictureObjects[i]->_flags, static_cast<int>(scene->_pictureObjects[i]->_z),
			      bitmap ? Common::tag2string(bitmap->_type).c_str() : "-", bitmap ? bitmap->_flags : 0);
		}

		debug("DT agdraw scene %d pictures %u anis %u visible %u screen %08x", id, scene->_pictureObjects.size(), scene->_aniObjects.size(), visible, hashScreen());

		core->presentDrawn();
		g_system->updateScreen();
		testShotNow();
	}

	debug("DT agdraw palettes %u of %u animations", palettes, anis);
}

// an animation at the scale 0.15: input and result go to a file
void drawScaled(uint &failed) {
	AniGames::Core *core = AniGames::core();
	GameLoader *loader = g_ngi->_gameLoader.get();
	uint done = 0;

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end() && !done; ++it) {
		Barmalei::Scene *scene = core->sceneById(it->_sceneId);

		for (uint i = 0; scene && i < scene->_aniObjects.size() && !done; i++) {
			AniObject *ani = scene->_aniObjects[i];
			Statics *statics = ani->_staticsList.empty() ? nullptr : ani->_staticsList[0];
			const AniGames::Palette *palette = core->_palettes.find(ani->_id);

			if (!statics || !palette || !statics->getPixelData())
				continue;

			core->activatePalette(palette);
			core->setScale(ani, 0.15f);

			const Bitmap *bitmap = statics->getPixelData();
			Dib16 dib;

			if (!Barmalei::makeDib(bitmap, dib))
				continue;

			g_ngi->_backgroundSurface.clear();
			core->_owner = ani;
			core->drawTexture(statics->getTexture(), 100, 60, 0, 0);
			core->_owner = nullptr;

			Common::DumpFile file;

			if (!file.open(Common::Path(ConfMan.get("savepath")).appendComponent("agdraw_scaled.bin"))) {
				debug("DT agdraw FAILED the scaled file is not written");
				failed++;

				return;
			}

			file.writeUint32LE(dib._width);
			file.writeUint32LE(dib._height);
			file.writeUint32LE(dib._type);
			file.writeUint32LE(dib._flags);
			file.writeUint32LE(dib._size);
			file.write(dib._data, dib._size);

			for (int j = 0; j < 256; j++)
				file.writeUint16LE(palette->_table[j]);

			file.writeUint32LE(ani->_staticsList.size() ? 100 : 0);
			file.writeUint32LE(60);
			file.writeUint32LE(hashScreen());
			debug("DT agdraw scaled ani %d scene %d size %dx%d type %s flags %08x screen %08x", ani->_id, it->_sceneId, dib._width, dib._height,
			      Common::tag2string(dib._type).c_str(), dib._flags, hashScreen());
			done++;
		}
	}

	if (!done) {
		debug("DT agdraw FAILED no animation for the scaled picture");
		failed++;
	}
}

// ---- the client without the server: dttest=agclient_base ----

class FakeSound : public AniGames::ISound {
public:
	FakeSound(const Common::String &name, Common::Array<Common::String> &log) : _name(name), _log(log) {}

	void play(bool loop) override {
		_log.push_back(Common::String::format("%s%s", _name.c_str(), loop ? " loop" : ""));
	}

	void stop() override {}
	void setVolume(float volume) override {}
	bool isPlaying() override { return false; }

private:
	Common::String _name;
	Common::Array<Common::String> &_log;
};

// the advisers of the office: every one works as a solver and has the answers 0, 2 and 3
class FakeAdviser : public AniGames::IAdviser {
public:
	explicit FakeAdviser(int index) : _index(index) {}

	void setMode(int mode) override {
		_mode = mode;
		_modes.push_back(mode);
	}
	int mode() override { return _mode; }
	int salary() override { return 100 + _index; }
	Common::String description() override { return Common::String::format("description %d", _index); }
	Common::String greeting() override { return Common::String::format("greeting %d", _index); }
	Common::String text() override { return Common::String::format("text %d", _index); }
	bool isAnswerAvailable(int index) override { return index == 0 || index == 2 || index == 3; }
	Common::String answerText(int index) override { return Common::String::format("answer %d.%d", _index, index); }

	int _index;
	int _mode = 1;
	Common::Array<int> _modes;
};

class FakeServer : public AniGames::IGameServer {
public:
	AniGames::SoundManager *soundManager() override { return nullptr; }
	Common::String rootFolder() override { return Common::String(); }
	Common::String text(const Common::String &key) override { return key; }
	// the EFT files of fnt.pak
	const byte *font(const Common::String &name) override {
		_fonts.push_back(name);

		if (!_fontFiles.contains(name)) {
			NlLibrary pak(Common::Path("data/fnt.pak"));

			if (!pak.isOpen() || !pak.loadByName(name, _fontFiles[name]))
				return nullptr;
		}

		return _fontFiles[name].data();
	}

	AniGames::ISound *loadWave(const Common::String &name, bool flag) override {
		_waves.push_back(name);

		return new FakeSound(name, _played);
	}

	AniGames::IAdviser *adviser(int index) override {
		if (index < 0 || index >= 8)
			return nullptr;

		while (_advisers.size() <= (uint)index)
			_advisers.push_back(new FakeAdviser(_advisers.size()));

		return _advisers[index];
	}

	void finish(int kind, int result) override {
		_finished.push_back(Common::String::format("%d,%d", kind, result));
	}

	~FakeServer() override {
		for (uint i = 0; i < _advisers.size(); i++)
			delete _advisers[i];
	}

	Common::Array<FakeAdviser *> _advisers;
	Common::Array<Common::String> _fonts;
	Common::HashMap<Common::String, Common::Array<byte> > _fontFiles;
	Common::Array<Common::String> _waves;
	Common::Array<Common::String> _played;
	Common::Array<Common::String> _finished;
};

// scenes that write down the messages they get
class RecordingScene : public AniGames::MScene {
public:
	RecordingScene(AniGames::GameSystem *system, const uint16 *scenes, Common::Array<int> &log) : MScene(system, scenes), _log(log) {}

	void handleMessage(const Message *message) override {
		_log.push_back(message->_cmd);
	}

private:
	Common::Array<int> &_log;
};

class RecordingFactory : public AniGames::SceneFactory {
public:
	AniGames::ClientScene *create(AniGames::SceneSlot slot, AniGames::GameSystem *system) override {
		return new RecordingScene(system, AniGames::sceneDataScenes(slot), _log);
	}

	Common::Array<int> _log;
};

void check2(bool condition, uint &failed, const char *test, const char *what) {
	if (condition)
		return;

	debug("DT %s FAILED %s", test, what);
	failed++;
}

void check(bool condition, uint &failed, const char *what) {
	check2(condition, failed, "agclient_base", what);
}

Common::String listLine(int kind, FakeServer &server) {
	AniGames::ParamList params(&server);
	AniGames::PlayList plays(&server);

	server._waves.clear();
	params.reload(kind);
	plays.reload(kind);

	Common::String line = Common::String::format("list %d %s sets", kind, AniGames::ListBase::sectionName(kind));

	for (uint i = 0; i < params.size(); i++)
		line += Common::String::format(" %s=%d", params.at(i)._name.c_str(), params.at(i)._value);

	line += " plays";

	for (uint i = 0; i < plays.size(); i++)
		line += Common::String::format(" %s@%d", server._waves[i].c_str(), plays.at(i)._frame);

	return line;
}

void agClientBase(uint &failed) {
	AniGames::Core *core = AniGames::core();
	FakeServer server;

	// the processor maps the kinds of the server to the codes and starts the scene of the table
	static const int codes[] = { 2, 3, 4, 9, 10, 11, 12, 17, 30, 31, 32 };
	static const AniGames::SceneSlot slots[] = {
		AniGames::kSlotOffice, AniGames::kSlotOffice, AniGames::kSlotFotoPanorama, AniGames::kSlotSea, AniGames::kSlotTalks,
		AniGames::kSlotTalks, AniGames::kSlotTalks, AniGames::kSlotRussia, AniGames::kSlotOutroWin, AniGames::kSlotOutroLose,
		AniGames::kSlotSummer
	};
	static const int dataScenes[] = { 1, 55, 205, 294, 168, 448, 468, 324, 572, 575, 336 };

	for (int kind = 1; kind <= 11; kind++) {
		AniGames::Client client(&server, core, nullptr);

		server._finished.clear();
		check(AniGames::Processor::processCode(kind) == codes[kind - 1], failed, "process code of a kind");
		client.start(kind);

		AniGames::ClientScene *active = client.processor().activeScene();

		check(active && active == client.processor().scene(slots[kind - 1]), failed, "scene of a kind");
		check(active && active->kind() == codes[kind - 1] && active->dataScene() == dataScenes[kind - 1], failed, "code and data scene of a kind");
		check(active && active->status() == AniGames::ClientScene::kActive && client.processor().gameKind() == kind, failed, "kind is running");
		debug("DT agclient_base start %d code %d scene %d status %d", kind, active ? active->kind() : -1, active ? active->dataScene() : -1,
		      active ? active->status() : -1);

		// escape gives the control to the server with the scene result; office and sea after 3 frames
		uint32 clock = 0;

		client.pulser().useClock(&clock);

		for (int frame = 1; (kind <= 2 || kind == 4) && frame <= 4; frame++) {
			clock = frame * 83;
			client.tick();
		}

		client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);

		// the panorama leaves for the photos, the second escape gives the control back
		if (kind == 3) {
			check(server._finished.empty() && client.processor().activeScene() == client.processor().scene(AniGames::kSlotFotoResult), failed, "escape in the panorama");
			client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
		}

		check(server._finished.size() == 1 && server._finished[0] == Common::String::format("%d,%d", kind, kind <= 2 ? -1 : 0), failed, "finish after escape");
		check(!client.processor().hasActiveScene() && !client.processor().gameKind(), failed, "processor idle after finish");
	}

	check(AniGames::Processor::processCode(0) == 0 && AniGames::Processor::processCode(12) == 0, failed, "unknown kinds");

	// the pulser: 83 ms, the clock is ours
	{
		AniGames::Pulser pulser(83);
		uint32 clock = 0;
		Common::String pattern;

		pulser.useClock(&clock);

		static const uint32 times[] = { 0, 82, 83, 84, 165, 166, 200, 249, 250 };

		for (uint i = 0; i < ARRAYSIZE(times); i++) {
			clock = times[i];
			pattern += pulser.pulse() ? '1' : '0';
		}

		debug("DT agclient_base pulser %s", pattern.c_str());
		check(pattern == "001001010", failed, "pulser pattern");
	}

	// the first three frames swallow what is sent, the loop comes with 5014 before it
	{
		RecordingFactory factory;
		AniGames::Client client(&server, core, &factory);
		uint32 clock = 0;

		client.pulser().useClock(&clock);
		server._played.clear();
		client.start(8);

		for (int i = 1; i <= 8; i++) {
			clock = i * 83;
			client.tick();
		}

		client.processMessage(AniGames::kWmMouseMove, 0, 100 | (200 << 16));
		client.processMessage(AniGames::kWmKeyDown, AniGames::kVkLeft, 0);
		client.processMessage(AniGames::kWmKeyDown, AniGames::kVkUp, 0);
		client.processMessage(AniGames::kWmKeyUp, AniGames::kVkSpace, 0);
		client.processMessage(AniGames::kWmLeftDown, 1, 5 | (6 << 16));
		client.processMessage(AniGames::kWmLeftUp, 0, 5 | (6 << 16));

		Common::String sequence;

		for (uint i = 0; i < factory._log.size(); i++)
			sequence += Common::String::format(i ? " %d" : "%d", factory._log[i]);

		debug("DT agclient_base messages %s", sequence.c_str());
		debug("DT agclient_base frames %u mouse %d,%d played %s", client.frames(), client.processor().activeScene()->mouseX(),
		      client.processor().activeScene()->mouseY(), server._played.empty() ? "-" : server._played[0].c_str());
		check(client.frames() == 8, failed, "frames");
		check(client.processor().activeScene()->mouseX() == 100 && client.processor().activeScene()->mouseY() == 200, failed, "mouse position");
		check(!client.processMessage(AniGames::kWmMouseMove, 0, 0) && client.processMessage(AniGames::kWmLeftDown, 0, 0), failed, "message results");
		check(!client.processMessage(AniGames::kWmChar, 65, 0) && !client.processMessage(AniGames::kWmRightDown, 0, 0), failed, "unknown messages");
		client.processMessage(AniGames::kWmKeyUp, AniGames::kVkF10, 0);
		check(!client.processor().hasActiveScene(), failed, "F10 ends the game");
	}

	// ani_moves.ini: the 16 sections, the lines of the log
	{
		uint found = 0;

		for (int kind = 1; kind <= 40; kind++) {
			if (!AniGames::ListBase::sectionName(kind))
				continue;

			found++;
			debug("DT agclient_base %s", listLine(kind, server).c_str());
		}

		debug("DT agclient_base sections %u fonts %u", found, server._fonts.size());
		check(found == 16, failed, "sections");
	}
}

// ---- the office and the talks: dttest=agoffice, dttest=agtalks ----
// the lines of the log

uint32 point(int x, int y) {
	return static_cast<uint32>(x) | (static_cast<uint32>(y) << 16);
}

void agShot() {
	g_system->updateScreen();
	testShotNow();
}

void agTick(AniGames::Client &client, uint32 &clock, int count) {
	for (int i = 0; i < count; i++) {
		clock += 83;
		client.tick();
	}
}

void agClick(AniGames::Client &client, uint32 &clock, int x, int y) {
	client.processMessage(AniGames::kWmMouseMove, 0, point(x, y));
	client.processMessage(AniGames::kWmLeftDown, 1, point(x, y));

	if (client.processor().hasActiveScene())
		client.processMessage(AniGames::kWmLeftUp, 0, point(x, y));

	// the blank is drawn again in the loop
	if (client.processor().hasActiveScene())
		agTick(client, clock, 1);
}

// the frames until the window of the speaker is drawn
void agWaitWindow(AniGames::Client &client, uint32 &clock, AniGames::SpeechWin *window) {
	for (int i = 0; i < 80 && client.processor().hasActiveScene() && !window->isShown(); i++)
		agTick(client, clock, 1);
}

// the first point of the rectangle that shows the object
bool agFind(AniGames::Client &client, int id, int left, int top, int right, int bottom, int &x, int &y) {
	for (y = top; y < bottom; y += 2) {
		for (x = left; x < right; x += 2) {
			if (client.gameSystem().objectAtPoint(x, y) == id)
				return true;
		}
	}

	return false;
}

// the rows of the tables that are not empty, as the replays of the original read them
void agTableLines(const char *test, const char *kind, int count, int perObject, const AniGames::AutoMoveRow *rows) {
	for (int e = 0; e < count; e++) {
		for (int i = 0; i < perObject; i++) {
			const AniGames::AutoMoveRow &row = rows[e * perObject + i];

			if (row._id)
				debug("DT %s %s %d move %d from %d id %d min %d max %d w %d", test, kind, e, i, row._from, row._id, row._minDelay, row._maxDelay, row._weight);
		}
	}
}

// the weighted pick of the next movement on the sequence of the generator
void agPicks(const char *test, const char *kind, int count, int perObject, const AniGames::AutoMoveRow *rows, uint32 seed) {
	g_ngi->_rnd.setSeed(seed);

	for (int e = 0; e < count; e++) {
		AniGames::AutoObject object(nullptr);
		int first = -1;

		for (int i = 0; i < perObject; i++) {
			const AniGames::AutoMoveRow &row = rows[e * perObject + i];

			if (!row._id)
				continue;

			object.add(new AniGames::AutoMove(nullptr, row._from, row._id, row._minDelay, row._maxDelay, row._weight));

			if (first < 0)
				first = i;
		}

		if (first < 0)
			continue;

		Common::String picks;
		AniGames::AutoMove *from = object.move(0);

		for (int i = 0; i < 40; i++) {
			const int next = object.pickNext(from);

			picks += Common::String::format(" %d", next);
			from = object.move(next);
		}

		debug("DT %s %s %d picks%s", test, kind, e, picks.c_str());
	}
}

void agStream(const char *test, uint32 seed, int count) {
	Common::RandomSource clone("agstream");
	Common::String line;

	clone.setSeed(seed);

	for (int i = 0; i < count; i++) {
		line += Common::String::format(" %u", clone.getRandomNumber(32767));

		if (i % 30 == 29) {
			debug("DT %s stream%s", test, line.c_str());
			line.clear();
		}
	}
}

Common::String officeLine(AniGames::Office *office) {
	AniGames::OfficeBlank *blank = office->blank();
	Common::String line = Common::String::format("sel %u open %d speaker %u modes", blank->selected(), blank->isOpen(), office->speaker());

	for (uint i = 0; i < 4; i++)
		line += Common::String::format(" %d", office->current(i)->workMode());

	line += " bg";

	for (uint i = 0; i < 6; i++)
		line += Common::String::format(" %d,%d,%d", (int)blank->background(i)->_x, (int)blank->background(i)->_y, (int)blank->background(i)->_z);

	line += " cards";

	for (uint i = 0; i < blank->pictureCount(); i++) {
		if ((int)blank->picture(i)->_x != -10000)
			line += Common::String::format(" %u:%d,%d,%d", i, (int)blank->picture(i)->_x, (int)blank->picture(i)->_y, (int)blank->picture(i)->_z);
	}

	return line + Common::String::format(" marker %d,%d", (int)blank->marker()->_x, (int)blank->marker()->_y);
}

void agOfficeScene(FakeServer &server, int kind, uint &failed) {
	AniGames::Client client(&server, AniGames::core(), nullptr);
	uint32 clock = 0;

	client.pulser().useClock(&clock);
	server._finished.clear();
	client.start(kind);
	agTick(client, clock, 6);

	AniGames::Office *office = static_cast<AniGames::Office *>(client.processor().activeScene());

	check2(office && office->kind() == (kind == 1 ? 2 : 3), failed, "agoffice", "the scene of the office");

	if (!office)
		return;

	debug("DT agoffice kind %d advisers %d %d %d %d", kind, office->current(0)->adviserIndex(), office->current(1)->adviserIndex(), office->current(2)->adviserIndex(),
	      office->current(3)->adviserIndex());
	debug("DT agoffice kind %d start %s", kind, officeLine(office).c_str());

	// the buttons of the ways to work, the card of another employee, the fold card and the open card
	agClick(client, clock, 145, 695);
	debug("DT agoffice kind %d button 0 %s", kind, officeLine(office).c_str());
	agClick(client, clock, 246, 695);
	debug("DT agoffice kind %d button 2 %s", kind, officeLine(office).c_str());
	agClick(client, clock, 296, 695);
	debug("DT agoffice kind %d button 3 %s", kind, officeLine(office).c_str());
	int x;
	int y;

	// a point where nothing is
	check2(agFind(client, 0, 700, 0, 1024, 100, x, y), failed, "agoffice", "a free point");
	agClick(client, clock, x, y);
	debug("DT agoffice kind %d far click %s", kind, officeLine(office).c_str());

	if (agFind(client, office->current(2)->blank(2), 330, 580, 700, 768, x, y)) {
		agClick(client, clock, x, y);
		debug("DT agoffice kind %d card of 2 at %d,%d %s", kind, x, y, officeLine(office).c_str());
	} else {
		debug("DT agoffice FAILED no card of 2");
		failed++;
	}

	if (agFind(client, 113, 300, 570, 420, 700, x, y)) {
		agClick(client, clock, x, y);
		debug("DT agoffice kind %d fold at %d,%d %s", kind, x, y, officeLine(office).c_str());
		agTick(client, clock, 2);
	} else {
		debug("DT agoffice FAILED no fold card");
		failed++;
	}

	if (agFind(client, 111, 0, 700, 400, 768, x, y)) {
		agClick(client, clock, x, y);
		debug("DT agoffice kind %d open at %d,%d %s", kind, x, y, officeLine(office).c_str());
	} else {
		debug("DT agoffice FAILED no open card");
		failed++;
	}

	// the greeting: the card of the selected employee
	agTick(client, clock, 1);
	agClick(client, clock, 40, 620);
	agWaitWindow(client, clock, office->window());
	debug("DT agoffice kind %d greeting %s variants %u shown %d", kind, officeLine(office).c_str(), office->window()->variantCount(), office->window()->isShown());
	agShot();
	client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
	debug("DT agoffice kind %d escape closes %s shown %d finished %u", kind, officeLine(office).c_str(), office->window()->isShown(), server._finished.size());

	// an employee asks for the answers
	for (int pick = 0; pick < 4; pick++) {
		AniGames::Employee *employee = office->current(pick);
		const int id = employee->ani()->_id;

		if (!agFind(client, id, 0, 0, 1024, 680, x, y)) {
			debug("DT agoffice kind %d employee %d is not on the screen", kind, pick);
			continue;
		}

		agClick(client, clock, x, y);
		agWaitWindow(client, clock, office->window());
		debug("DT agoffice kind %d employee %d at %d,%d %s variants %u shown %d", kind, pick, x, y, officeLine(office).c_str(),
		      office->window()->variantCount(), office->window()->isShown());

		if (pick == 0)
			agShot();

		// a click on the answer that is under the cursor ends the scene
		const uint place = pick % 3;

		if (office->window()->variantCount() > place) {
			const Common::Rect &rect = office->window()->variantRect(place);

			client.processMessage(AniGames::kWmMouseMove, 0, point(rect.left + rect.width() / 2, rect.top + rect.height() / 2));
			agClick(client, clock, rect.left + rect.width() / 2, rect.top + rect.height() / 2);
			debug("DT agoffice kind %d employee %d adviser %d place %u hovered result %s", kind, pick, employee->adviserIndex(), place,
			      server._finished.empty() ? "-" : server._finished.back().c_str());
		}

		if (!server._finished.empty())
			break;

		client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
	}

}

void agOfficeExit(FakeServer &server, int kind, uint &failed) {
	AniGames::Client client(&server, AniGames::core(), nullptr);
	uint32 clock = 0;

	client.pulser().useClock(&clock);
	server._finished.clear();
	client.start(kind);
	agTick(client, clock, 6);

	const int left = kind == 1 ? 332 : 5;
	const int top = kind == 1 ? 102 : 91;
	const int right = kind == 1 ? 452 : 81;
	const int bottom = kind == 1 ? 384 : 416;
	int x = 0;
	int y = 0;
	bool found = false;

	for (y = top; y < bottom && !found; y += 3) {
		for (x = left; x < right && !found; x += 3)
			found = client.gameSystem().objectAtPoint(x, y) == 0;
	}

	check2(found, failed, "agoffice", "a free point in the exit rectangle");

	// the picture 561 follows the mouse there
	client.processMessage(AniGames::kWmMouseMove, 0, point(x, y));
	agTick(client, clock, 2);
	agShot();
	agClick(client, clock, x, y);
	debug("DT agoffice kind %d exit at %d,%d finished %u result %s", kind, x, y, server._finished.size(), server._finished.empty() ? "-" : server._finished[0].c_str());
	check2(server._finished.size() == 1 && server._finished[0] == Common::String::format("%d,-1", kind), failed, "agoffice", "the exit rectangle ends the office");

	// escape without a window ends it the same way
	AniGames::Client second(&server, AniGames::core(), nullptr);

	second.pulser().useClock(&clock);
	server._finished.clear();
	second.start(kind);
	agTick(second, clock, 6);
	second.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
	debug("DT agoffice kind %d escape finished %u result %s", kind, server._finished.size(), server._finished.empty() ? "-" : server._finished[0].c_str());
	check2(server._finished.size() == 1 && server._finished[0] == Common::String::format("%d,-1", kind), failed, "agoffice", "escape ends the office");
}

void agOffice(uint &failed) {
	FakeServer server;

	for (int i = 0; i < AniGames::kEmployeeCount; i++) {
		const AniGames::EmployeeRow &row = AniGames::kEmployeeRows[i];

		debug("DT agoffice employee %d scene %d ani %d z %d exception %d,%d speech %d blank %d,%d,%d,%d adviser %d name %s", i, row._scene, row._ani, row._z,
		      row._exceptionMovement, row._exceptionStatics, row._speechPicture, row._blank[0], row._blank[1], row._blank[2], row._blank[3], row._adviser, row._name);
	}

	agTableLines("agoffice", "employee", AniGames::kEmployeeCount, AniGames::kOfficeMoveCount, &AniGames::kOfficeMoves[0][0]);
	agStream("agoffice", 4711, 1500);
	agPicks("agoffice", "employee", AniGames::kEmployeeCount, AniGames::kOfficeMoveCount, &AniGames::kOfficeMoves[0][0], 4711);

	agOfficeScene(server, 1, failed);
	agOfficeScene(server, 2, failed);
	agOfficeExit(server, 1, failed);
	agOfficeExit(server, 2, failed);
}

// the talk files, the kinds of the server and the people
const char *const kTalkFiles[] = { "AniGames/talk_bil.ini", "AniGames/talk_ber.ini", "AniGames/talk_mad.ini" };

void agTalkNodes(AniGames::TalkWin &win, int kind) {
	debug("DT agtalks kind %d nodes %u", kind, win.nodeCount());

	for (uint i = 1; i <= win.nodeCount(); i++) {
		const AniGames::TalkNode &node = win.node(i);
		Common::String line = Common::String::format("DT agtalks kind %d node %u name %s q %s answers", kind, i, node.name().empty() ? "-" : node.name().c_str(),
		                                              node.question().empty() ? "-" : node.question().c_str());

		for (uint j = 0; j < node.answerCount(); j++)
			line += Common::String::format(" %s>%s", node.answerText(j).c_str(), node.answerTarget(j).c_str());

		debug("%s", line.c_str());
	}
}

// the file without a scene: the nodes and the shuffle of the answers on the stream of the generator
void agTalkFile(AniGames::GameSystem &system, int kind, uint &failed) {
	AniGames::TalkWin win(&system);

	win.setMaxBox(100, 100, 600, 500);
	win.attachObjects();
	win.setPicture(489 + kind, "title");
	win.load(kTalkFiles[kind - 5]);
	agTalkNodes(win, kind);

	static const uint expected[] = { 40, 32, 23 };

	check2(win.nodeCount() == expected[kind - 5], failed, "agtalks", "the number of nodes");

	for (uint i = 1; i <= win.nodeCount(); i++) {
		if (i > 1)
			win.startNode(i);

		Common::String order;

		for (uint k = 0; k < AniGames::SpeechWin::kMaxVariants; k++)
			order += Common::String::format(" %u", win.order(k));

		debug("DT agtalks kind %d shuffle node %u count %u order%s", kind, i, win.variantCount(), order.c_str());
	}

	win.detachObjects();
}

// the node that an answer enters (the first of the name), 0 for an answer that ends the talk
uint agTalkNext(AniGames::TalkWin &win, const Common::String &target) {
	for (uint k = 1; k <= win.nodeCount(); k++) {
		if (win.node(k).name() == target)
			return k;
	}

	return 0;
}

// the shortest way from the first node: the nodes and answers clicked, to a node of the name
// `want`, or to the answer that ends the talk (any other end than "win" for an empty `want`)
bool agTalkPath(AniGames::TalkWin &win, const Common::String &want, bool toNode, Common::Array<uint> &nodes, Common::Array<uint> &answers, Common::String &target) {
	Common::Array<uint> parent(win.nodeCount() + 1, 0);
	Common::Array<uint> via(win.nodeCount() + 1, 0);
	Common::Array<uint> queue;

	queue.push_back(1);
	parent[1] = 1;

	for (uint head = 0; head < queue.size(); head++) {
		const uint at = queue[head];
		const AniGames::TalkNode &node = win.node(at);
		bool found = toNode && node.name() == want;
		uint last = 0;

		for (uint j = 0; j < node.answerCount() && !found && !toNode; j++) {
			if (!agTalkNext(win, node.answerTarget(j)) && (want.empty() ? node.answerTarget(j) != "win" : node.answerTarget(j) == want)) {
				found = true;
				last = j + 1;
				target = node.answerTarget(j);
			}
		}

		if (found) {
			nodes.clear();
			answers.clear();

			if (last) {
				nodes.push_back(at);
				answers.push_back(last - 1);
			}

			for (uint walk = at; walk != 1; walk = parent[walk]) {
				nodes.insert(nodes.begin(), parent[walk]);
				answers.insert(answers.begin(), via[walk]);
			}

			if (toNode)
				target = want;

			return true;
		}

		for (uint j = 0; j < node.answerCount(); j++) {
			const uint next = agTalkNext(win, node.answerTarget(j));

			if (next && !parent[next]) {
				parent[next] = at;
				via[next] = j;
				queue.push_back(next);
			}
		}
	}

	return false;
}

// the click on the answer of the node: the place where the answer is shown now
void agTalkAnswer(AniGames::Client &client, uint32 &clock, AniGames::TalkWin *win, uint answer) {
	for (uint place = 0; place < win->variantCount(); place++) {
		if (win->order(place) != answer)
			continue;

		const Common::Rect &rect = win->variantRect(place);

		agClick(client, clock, rect.left + rect.width() / 2, rect.top + rect.height() / 2);

		return;
	}

	debug("DT agtalks FAILED the answer %u is not shown", answer);
}

// kind of the walk: 0 to the answer "win", 1 to an end that is not a win, 2 to the node g9
void agTalkWalk(FakeServer &server, int kind, int how, uint &failed) {
	AniGames::Client client(&server, AniGames::core(), nullptr);
	uint32 clock = 0;

	client.pulser().useClock(&clock);
	server._finished.clear();
	client.start(kind);
	agTick(client, clock, 4);

	AniGames::Talks *talks = static_cast<AniGames::Talks *>(client.processor().activeScene());
	AniGames::TalkWin *win = talks->window();

	agWaitWindow(client, clock, win);

	Common::Array<uint> nodes;
	Common::Array<uint> answers;
	Common::String target;
	const bool found = agTalkPath(*win, how == 0 ? "win" : (how == 1 ? "" : "g9"), how == 2, nodes, answers, target);

	if (!found) {
		debug("DT agtalks kind %d walk %d no way", kind, how);

		return;
	}

	if (how == 0)
		agShot();

	Common::String path;

	for (uint i = 0; i < nodes.size(); i++) {
		check2(win->currentNode() == nodes[i], failed, "agtalks", "the walk is on the node");
		path += Common::String::format(" %s:%u", win->node(nodes[i]).name().c_str(), answers[i]);
		agTalkAnswer(client, clock, win, answers[i]);
		agWaitWindow(client, clock, win);
	}

	if (how == 2) {
		agTick(client, clock, 2);
		agShot();
	}

	Common::String mark = "-";

	if (talks->hasWinMark() && client.processor().hasActiveScene()) {
		PictureObject *picture = client.gameSystem().pictureObject(73);

		mark = Common::String::format("%d,%d,%d", (int)picture->_x, (int)picture->_y, (int)picture->_z);
	}

	debug("DT agtalks kind %d walk %d path%s end %s finished %u result %s winmark %d at %s", kind, how, path.c_str(), target.c_str(), server._finished.size(),
	      server._finished.empty() ? "-" : server._finished[0].c_str(), talks->hasWinMark(), mark.c_str());
}

void agTalkClose(FakeServer &server, int kind) {
	AniGames::Client client(&server, AniGames::core(), nullptr);
	uint32 clock = 0;

	client.pulser().useClock(&clock);
	server._finished.clear();
	client.start(kind);
	agTick(client, clock, 4);

	AniGames::Talks *talks = static_cast<AniGames::Talks *>(client.processor().activeScene());

	agWaitWindow(client, clock, talks->window());

	const Common::Rect &rect = talks->window()->closeRect();

	agClick(client, clock, rect.left + rect.width() / 2, rect.top + rect.height() / 2);
	debug("DT agtalks kind %d close finished %u result %s", kind, server._finished.size(), server._finished.empty() ? "-" : server._finished[0].c_str());
}

void agTalks(uint &failed) {
	FakeServer server;
	RecordingFactory factory;
	AniGames::Client holder(&server, AniGames::core(), &factory);

	g_ngi->_rnd.setSeed(9000);
	holder.gameSystem().startScene(168);

	for (int kind = 5; kind <= 7; kind++)
		agTalkFile(holder.gameSystem(), kind, failed);

	holder.gameSystem().stopScene();

	for (int kind = 5; kind <= 7; kind++) {
		for (int how = 0; how < 3; how++)
			agTalkWalk(server, kind, how, failed);

		agTalkClose(server, kind);
	}

	agStream("agtalks", 9000, 4500);
}

// ---- the sound manager and the step sounds: dttest=agsound ----

void agSound(uint &failed) {
	AniGames::Core *core = AniGames::core();
	AniGames::SoundManager manager;
	NlLibrary pak(Common::Path("data/snd.pak"));
	uint loaded = 0;
	uint withVolume = 0;
	uint hash = 0x811C9DC5;

	check2(pak.isOpen(), failed, "agsound", "snd.pak is not open");

	for (int i = 0; pak.isOpen() && i < pak.count(); i++) {
		Common::Array<byte> data;
		Common::String name;
		uint32 size;

		pak.getInfo(i, size, name);
		pak.load(i, data);

		AniGames::ISound *plain = manager.create(data, 0);
		AniGames::ISound *volume = manager.create(data, AniGames::SoundManager::kControlVolume);

		if (!plain || !volume) {
			debug("DT agsound FAILED the wave %s does not load", name.c_str());
			failed++;
		} else {
			loaded++;
			withVolume += static_cast<AniGames::Wave *>(volume)->buffer().info()._rate > 0;
		}

		hash = fnv(reinterpret_cast<const byte *>(name.c_str()), name.size(), hash);
		delete plain;
		delete volume;
	}

	debug("DT agsound waves %u of %d loaded names %08x", loaded, pak.count(), hash);
	check2(loaded == 96 && withVolume == 96, failed, "agsound", "96 waves load");

	// a wave: loop, stop, volume (the buffer keeps the volume only when it was made with the control)
	Common::Array<byte> data;

	pak.loadByName("In_step1.wav", data);

	AniGames::Wave *plain = static_cast<AniGames::Wave *>(manager.create(data, 0));
	AniGames::Wave *volume = static_cast<AniGames::Wave *>(manager.create(data, AniGames::SoundManager::kControlVolume));

	check2(!plain->isPlaying(), failed, "agsound", "a new wave is silent");
	plain->play(true);
	check2(plain->isPlaying(), failed, "agsound", "play");
	plain->stop();
	check2(!plain->isPlaying(), failed, "agsound", "stop");
	plain->play(false);
	check2(plain->isPlaying(), failed, "agsound", "play once");
	plain->setVolume(0.5f);
	volume->setVolume(0.5f);
	debug("DT agsound volume plain %d with control %d", plain->buffer().volume(), volume->buffer().volume());
	check2(plain->buffer().volume() == 0 && volume->buffer().volume() == AniGames::volumeToDecibels(0.5f), failed, "agsound", "the volume control");

	// the lines of the log
	static const float volumes[] = { 0.0f, 0.001f, 0.01f, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1.0f };

	for (uint i = 0; i < ARRAYSIZE(volumes); i++)
		debug("DT agsound decibels %g %d", volumes[i], AniGames::volumeToDecibels(volumes[i]));

	delete plain;
	delete volume;

	// the step sounds: the message ids of the table, the others and a client that is silent
	FakeServer server;
	RecordingFactory factory;
	AniGames::Client client(&server, core, &factory);
	AniGames::StepSounds *steps = client.gameSystem().stepSounds();

	check2(steps != nullptr && server._waves.size() == 9, failed, "agsound", "nine step sounds are loaded");

	Common::String line;

	for (int id = 555; id <= 595; id++) {
		server._played.clear();
		core->post(new Message(0, id, 0, 0, 0, 1, 0, 0, 0), true);

		if (!server._played.empty())
			line += Common::String::format(" %d=%s", id, server._played[0].c_str());
	}

	debug("DT agsound steps%s", line.c_str());
	check2(line == " 557=In_step2.wav 558=In_step1.wav 559=In_jump1.wav 560=In_jump2.wav 590=In_leos3.wav 591=In_leos1.wav 592=In_leos5.wav 593=In_leos4.wav 594=In_leos2.wav",
	       failed, "agsound", "message ids of the step sounds");

	steps->setLoaded(false);
	server._played.clear();
	core->post(new Message(0, 557, 0, 0, 0, 1, 0, 0, 0), true);
	check2(server._played.empty(), failed, "agsound", "muted steps");
}

// ---- the cut scenes and the outros: dttest=agcut ----

struct CutStep {
	int _code;
	const char *_name;
	// the frame of the end: 12 * ms / 1000 of ani_moves.ini (START_FADE for the scenes that fade out)
	uint _frames;
	// where Space goes
	int _next;
};

// the chain of the kind 8
const CutStep kCutChain[] = {
	{ 17, "russia_map", 42, 19 }, { 19, "hasan_map", 48, 27 }, { 27, "winter_1", 168, 20 }, { 20, "scheme_1", 324, 24 },
	{ 24, "spring_1", 204, 21 }, { 21, "scheme_2", 60, 25 }, { 25, "spring_2", 300, 26 }, { 26, "summer", 204, 18 },
	{ 18, "autumn", 264, 22 }, { 22, "scheme_3", 48, 29 }, { 29, "winter_panorama", 480, 23 }, { 23, "scheme_4", 342, 28 },
	{ 28, "winter_2", 228, 1 }
};

const CutStep kOutros[] = {
	{ 30, "outro_win", 294, 1 }, { 31, "outro_lose", 390, 1 }, { 32, "outro_time", 228, 1 }
};

// the clock of the client and the shots at a tenth, a third and two thirds of the scene
bool tickScene(AniGames::Client &client, uint32 &clock, uint frames, const char *name, uint *shots) {
	AniGames::ClientScene *scene = client.processor().activeScene();

	clock += 83;
	client.tick();

	if (shots && scene && (scene->frame() == frames / 10 || scene->frame() == frames / 3 || scene->frame() == frames * 2 / 3) && client.processor().activeScene() == scene) {
		debug("DT agcut shot %s frame %u", name, scene->frame());
		g_system->updateScreen();
		testShotNow();
		(*shots)++;
	}

	return client.processor().activeScene() == scene;
}

void agCutRun(FakeServer &server, int kind, const CutStep *steps, uint count, uint &failed) {
	AniGames::Core *core = AniGames::core();
	AniGames::Client client(&server, core, nullptr);
	uint32 clock = 0;
	uint shots = 0;

	client.pulser().useClock(&clock);
	server._finished.clear();
	client.start(kind);

	for (uint i = 0; i < count; i++) {
		AniGames::ClientScene *scene = client.processor().activeScene();
		Common::String name = Common::String::format("kind %d %s", kind, steps[i]._name);

		check2(scene && scene->kind() == steps[i]._code, failed, "agcut", "the scene of the chain");

		if (!scene)
			return;

		uint ticks = 0;

		while (tickScene(client, clock, steps[i]._frames, steps[i]._name, &shots) && ++ticks < 1000) {
		}

		debug("DT agcut %s code %d finished at frame %u of %u", name.c_str(), steps[i]._code, scene->frame(), steps[i]._frames);
		check2(scene->frame() == steps[i]._frames, failed, "agcut", "the frame of the end of the scene");
	}

	debug("DT agcut kind %d finish %s shots %u", kind, server._finished.empty() ? "-" : server._finished[0].c_str(), shots);
	check2(server._finished.size() == 1 && server._finished[0] == Common::String::format("%d,0", kind), failed, "agcut", "the end of the chain");
}

void agCut(uint &failed) {
	AniGames::Core *core = AniGames::core();
	FakeServer server;

	agCutRun(server, 8, kCutChain, ARRAYSIZE(kCutChain), failed);

	for (uint i = 0; i < ARRAYSIZE(kOutros); i++)
		agCutRun(server, 9 + i, &kOutros[i], 1, failed);

	// Escape ends a scene, Space goes to the next one
	for (int key = 0; key < 2; key++) {
		for (uint i = 0; i < ARRAYSIZE(kCutChain) + ARRAYSIZE(kOutros); i++) {
			const CutStep &step = i < ARRAYSIZE(kCutChain) ? kCutChain[i] : kOutros[i - ARRAYSIZE(kCutChain)];
			AniGames::Client client(&server, core, nullptr);
			uint32 clock = 0;

			client.pulser().useClock(&clock);
			server._finished.clear();
			client.processor().startProcess(step._code);

			for (int tick = 0; tick < 4; tick++)
				tickScene(client, clock, step._frames, step._name, nullptr);

			client.processMessage(AniGames::kWmKeyUp, key ? AniGames::kVkSpace : AniGames::kVkEscape, 0);

			const int next = key ? step._next : 1;
			const bool ok = next == 1 ? server._finished.size() == 1 && !client.processor().hasActiveScene()
				: server._finished.empty() && client.processor().activeScene() && client.processor().activeScene()->kind() == next;

			debug("DT agcut %s %s goes to %d: %s", step._name, key ? "space" : "escape", next, ok ? "ok" : "FAILED");
			check2(ok, failed, "agcut", "the keys of a scene");
		}
	}
}

// ---- the text helpers, AniWin and SpeechWin: dttest=agtext ----
// the lines of the log

Common::String escapeText(const char *text) {
	Common::String result;

	for (; *text; text++) {
		if (*text == '\n')
			result += "\\n";
		else
			result += *text;
	}

	return result;
}

Common::String linesText(const Common::Array<Common::String> &lines) {
	Common::String result;

	for (uint i = 0; i < lines.size(); i++)
		result += "|" + lines[i];

	return result;
}

void agTextWrap(AniGames::GameSystem &system, uint &failed) {
	static const char *const names[] = { "comic", "compact", "thin", "small" };
	static const AniGames::FontKind kinds[] = { AniGames::kFontComic, AniGames::kFontCompact, AniGames::kFontThin, AniGames::kFontSmall };
	static const char *const texts[] = {
		"Hello",
		"The Far Eastern leopard is the rarest big cat of the planet and lives in the forests",
		"a  b   c d e f g h i j k l m n o p q r s t u v w x y z",
		"first line \nsecond line after a line feed token \n\n third",
		"averyveryveryveryverylongwordthatdoesnotfitanywhereinthebox and a short tail",
		"  leading and trailing spaces  ",
		"",
		"x"
	};
	static const int widths[] = { 0, 1, 40, 100, 177, 235, 300, 640 };
	uint cases = 0;

	for (int f = 0; f < 4; f++) {
		const AniGames::TextFont &font = *system.font(kinds[f]);
		Common::String line = Common::String::format("DT agtext font %s height %d spacing %d widths", names[f], font.height(), font._info._spacing);

		for (int c = 0; c < 256; c++) {
			const char text[2] = { static_cast<char>(c), 0 };

			line += Common::String::format(" %d", c ? ngiGetTextWidth(&font._info, text) - font._info._spacing : -1);
		}

		debug("%s", line.c_str());

		for (uint t = 0; t < ARRAYSIZE(texts); t++) {
			for (uint w = 0; w < ARRAYSIZE(widths); w++) {
				Common::Array<Common::String> lines;
				const uint count = AniGames::wrapText(font, texts[t], widths[w], lines);

				debug("DT agtext wrap %s %d \"%s\" => %u%s", names[f], widths[w], escapeText(texts[t]).c_str(), count, linesText(lines).c_str());
				cases++;
				check2(count == lines.size(), failed, "agtext", "the line count is the list size");
			}
		}
	}

	debug("DT agtext wrap cases %u", cases);
}

void agTextBox(AniGames::GameSystem &system, uint &failed) {
	AniGames::TextFont &font = *system.font(AniGames::kFontCompact);
	static const Common::Rect boxes[] = {
		Common::Rect(0, 0, 200, 40), Common::Rect(10, 20, 300, 31), Common::Rect(100, 100, 130, 160), Common::Rect(5, 5, 5, 5)
	};
	static const char *const texts[] = { "Yes", "A longer answer than the box", "" };
	uint cases = 0;

	for (int align = 0; align < 2; align++) {
		font._leftAlign = align != 0;

		for (uint b = 0; b < ARRAYSIZE(boxes); b++) {
			for (uint t = 0; t < ARRAYSIZE(texts); t++) {
				const AniGames::TextPlace place = AniGames::placeTextBox(font, boxes[b], texts[t]);

				debug("DT agtext box compact %d %d %d %d %d \"%s\" => %d %d %d %d %d", align, boxes[b].left, boxes[b].top, boxes[b].right, boxes[b].bottom,
				      texts[t], place._x, place._y, place._underlineX1, place._underlineX2, place._underlineY);
				cases++;
			}
		}
	}

	font._leftAlign = false;

	// the slots of the lines: the ring of the list with its end
	static const struct {
		uint _lines;
		Common::Rect _box;
		uint _start;
		int _gap;
	} slotCases[] = {
		{ 0, Common::Rect(0, 0, 100, 100), 0, 0 }, { 3, Common::Rect(10, 10, 200, 200), 0, 0 }, { 30, Common::Rect(10, 10, 200, 200), 0, 0 },
		{ 30, Common::Rect(10, 10, 200, 200), 5, 3 }, { 4, Common::Rect(0, 0, 100, 60), 2, 0 }, { 4, Common::Rect(0, 0, 100, 60), 4, 0 },
		{ 4, Common::Rect(0, 0, 100, 60), 7, 0 }, { 5, Common::Rect(0, 0, 100, 5), 0, 0 }
	};

	for (uint i = 0; i < ARRAYSIZE(slotCases); i++) {
		Common::Array<AniGames::LineSlot> slots;
		const uint result = AniGames::placeTextLines(font, slotCases[i]._lines, slotCases[i]._box, slotCases[i]._start, slotCases[i]._gap, slots);
		Common::String line;

		for (uint s = 0; s < slots.size(); s++)
			line += Common::String::format(" %u:%d,%d,%d,%d", slots[s]._line, slots[s]._box.left, slots[s]._box.top, slots[s]._box.right, slots[s]._box.bottom);

		debug("DT agtext slots %d %u %d %d %d %d %u %d => %u%s", font.height(), slotCases[i]._lines, slotCases[i]._box.left, slotCases[i]._box.top,
		      slotCases[i]._box.right, slotCases[i]._box.bottom, slotCases[i]._start, slotCases[i]._gap, result, line.c_str());
		cases++;
	}

	check2(cases == 32, failed, "agtext", "the box cases");
	debug("DT agtext box cases %u", cases);
}

void agTextSpeech(AniGames::Client &client, uint &failed) {
	AniGames::GameSystem &system = client.gameSystem();
	AniGames::Core *core = AniGames::core();
	AniGames::SpeechWin win(&system);

	// the box of the first talk
	win.setMaxBox(730, 37, 1005, 561);
	win.attachObjects();
	win.setPicture(494, "Billy");
	win.loadText("Hello! I am Billy, and I am glad that you came. The Far Eastern leopard needs your help, and there is not much time left.");
	win.addVariant("Tell me more about the leopards");
	win.addVariant("Yes");
	win.addVariant("I have no time for this, goodbye");
	win.layout();

	debug("DT agtext speech text lines %u height %d rect %d,%d,%d,%d text %d,%d,%d,%d close %d,%d,%d,%d", win.lineCount(), win.textHeight(), win.rect().left,
	      win.rect().top, win.rect().right, win.rect().bottom, win.textRect().left, win.textRect().top, win.textRect().right, win.textRect().bottom,
	      win.closeRect().left, win.closeRect().top, win.closeRect().right, win.closeRect().bottom);
	debug("DT agtext speech lines%s", linesText(win.lines()).c_str());

	for (uint i = 0; i < win.variantCount(); i++) {
		debug("DT agtext speech variant %u rect %d,%d,%d,%d lines%s", i, win.variantRect(i).left, win.variantRect(i).top, win.variantRect(i).right,
		      win.variantRect(i).bottom, linesText(win.variantLines(i)).c_str());
	}

	check2(win.variantCount() == 3 && win.isConstructed(), failed, "agtext", "the variants of the window");

	// the cursor and the close button
	win.processCursor(Common::Point(win.variantRect(1).left + 1, win.variantRect(1).top + 1));
	check2(win.hovered() == 2, failed, "agtext", "the answer under the cursor");
	win.processCursor(Common::Point(0, 0));
	check2(win.hovered() == 0, failed, "agtext", "no answer under the cursor");
	win.processCursor(Common::Point(win.variantRect(2).left + 3, win.variantRect(2).top + 3));

	// the window is drawn on the first scene of the talks
	system.startScene(168);

	if (system.scene()) {
		g_ngi->_backgroundSurface.clear();
		system.scene()->render();
	}

	win.pulse();
	check2(win.isShown(), failed, "agtext", "the window is shown");

	const Common::Point inside(win.closeRect().left + 2, win.closeRect().top + 2);

	check2(!win.processRelease(inside), failed, "agtext", "release without a press");
	win.processPress(inside);
	check2(win.processRelease(inside) && !win.processRelease(inside), failed, "agtext", "press and release of the close button");
	win.processPress(Common::Point(0, 0));
	check2(!win.processRelease(Common::Point(0, 0)), failed, "agtext", "press outside");

	core->presentDrawn();
	g_system->updateScreen();
	testShotNow();

	// the order of the answers: 20 swaps of the generator, a permutation of the places
	win.shuffleVariants(win.variantCount());

	uint seen = 0;

	for (uint i = 0; i < 5; i++)
		seen |= 1 << win.order(i);

	debug("DT agtext speech order %u %u %u %u %u", win.order(0), win.order(1), win.order(2), win.order(3), win.order(4));
	check2(seen == 31, failed, "agtext", "the order is a permutation");

	win.clearVariants();
	check2(win.variantCount() == 0 && win.order(4) == 4, failed, "agtext", "clear the variants");

	win.detachObjects();
	check2(!win.isConstructed() && !win.isShown(), failed, "agtext", "detach");
}

void agText(uint &failed) {
	AniGames::Core *core = AniGames::core();
	FakeServer server;
	RecordingFactory factory;
	AniGames::Client client(&server, core, &factory);

	agTextWrap(client.gameSystem(), failed);
	agTextBox(client.gameSystem(), failed);
	agTextSpeech(client, failed);
}


// ---- the photo hunt: dttest=agfoto, the lines of the log ----

uint32 floatBits(float value) {
	uint32 bits;

	memcpy(&bits, &value, sizeof(bits));

	return bits;
}

AniGames::Foto *fotoPanorama(AniGames::Client &client) {
	return static_cast<AniGames::Foto *>(client.processor().scene(AniGames::kSlotFotoPanorama));
}

AniGames::FotoZone *fotoZone(AniGames::Client &client) {
	return static_cast<AniGames::FotoZone *>(client.processor().scene(AniGames::kSlotFotoZone));
}

AniGames::FotoResult *fotoResult(AniGames::Client &client) {
	return static_cast<AniGames::FotoResult *>(client.processor().scene(AniGames::kSlotFotoResult));
}

void agFotoTables() {
	for (int i = 0; i < AniGames::kAnimalRowCount; i++) {
		const AniGames::AnimalRow &row = AniGames::kAnimalRows[i];

		debug("DT agfoto animal %d scene %u ani %u moves %u,%u,%u extra %u start %d,%d end %d z %d", i, row._scene, row._ani, row._move[0], row._move[1], row._move[2],
		      row._extra, row._startX, row._startY, row._endX, row._z);
	}

	for (int i = 0; i < AniGames::kActiveZoneCount; i++) {
		const AniGames::ActiveZoneRow &row = AniGames::kActiveZoneRows[i];

		debug("DT agfoto zone %d rect %d,%d,%d,%d scale %08x chance %d speed %d exit %d", i, row._x1, row._y1, row._x2, row._y2, floatBits(row._scale), row._chance,
		      row._speed, row._exitCode);
	}

	for (int i = 0; i < AniGames::kZoneObjectCount; i++) {
		const AniGames::ZoneObjectRow &row = AniGames::kZoneObjectRows[i];

		debug("DT agfoto object %d ani %u move %u weight %d zone %d scene %u", i, row._ani, row._move, row._weight, row._zone, row._scene);
	}
}

int fotoActiveIndex(AniGames::ActiveZone *zone) {
	AniGames::ZoneObject *active = zone->active();

	for (uint k = 0; active && k < zone->objectCount(); k++) {
		if (zone->object(k) == active)
			return k;
	}

	return -1;
}

// the zones of the panorama over some ticks: a line for every animal that starts or ends
void agFotoRun(FakeServer &server, const char *name, uint32 seed, int ticks, bool lock, uint &failed) {
	AniGames::Client client(&server, AniGames::core(), nullptr);
	uint32 clock = 0;
	int state[AniGames::Foto::kZoneCount];
	int most = 0;
	int starts = 0;

	client.pulser().useClock(&clock);
	server._finished.clear();
	client.start(3);

	AniGames::Foto *foto = fotoPanorama(client);

	check2(foto && client.processor().activeScene() == foto, failed, "agfoto", "the panorama runs");

	if (!foto)
		return;

	foto->ambient().enable(false);
	AniGames::ActiveZone::enableLock(lock);

	for (int i = 0; i < AniGames::Foto::kZoneCount; i++)
		state[i] = -1;

	const Common::Rect view = client.gameSystem().sceneRect();

	debug("DT agfoto %s start seed %u ticks %d lock %d view %d,%d,%d,%d bg %d", name, seed, ticks, lock, view.left, view.top, view.right, view.bottom,
	      client.gameSystem().scene()->_pictureObjects[0]->getFullSize().x);
	agTick(client, clock, 2);
	g_ngi->_rnd.setSeed(seed);
	agStream("agfoto", seed, ticks * 18);

	for (int t = 1; t <= ticks; t++) {
		int shown = 0;

		agTick(client, clock, 1);

		for (int z = 0; z < AniGames::Foto::kZoneCount; z++) {
			AniGames::ActiveZone *zone = foto->zone(z);
			const int now = fotoActiveIndex(zone);

			if (now >= 0)
				shown++;

			if (now == state[z])
				continue;

			if (now >= 0) {
				AniObject *ani = zone->active()->ani();
				const Common::Rect &rect = client.gameSystem().sceneRect();

				starts++;
				debug("DT agfoto %s tick %d zone %d start obj %d ani %d at %d,%d view %d,%d", name, t, z, now, ani->_id, ani->pivotX(), ani->pivotY(), rect.left, rect.right);
			} else {
				debug("DT agfoto %s tick %d zone %d end", name, t, z);
			}

			state[z] = now;
		}

		most = MAX(most, shown);
	}

	debug("DT agfoto %s summary starts %d most %d", name, starts, most);
	AniGames::ActiveZone::enableLock(false);
	check2(starts > 0 && (!lock || most <= 1), failed, "agfoto", "animals start, one at a time with the lock");
	agShot();
}

// the places around the shown animal where the lens counts as a hit
void agFotoPress(AniGames::ActiveZone *zone) {
	static const int offsets[][2] = {
		{ 0, 0 }, { 49, 0 }, { 50, 0 }, { -49, 0 }, { -50, 0 }, { 0, 49 }, { 0, 50 }, { 0, -49 }, { 0, -50 },
		{ 35, 35 }, { 36, 36 }, { -35, -35 }, { 35, -36 }, { 100, 100 }
	};
	AniObject *ani = zone->active()->ani();

	for (uint i = 0; i < ARRAYSIZE(offsets); i++) {
		const int x = ani->pivotX() + offsets[i][0];
		const int y = ani->pivotY() + offsets[i][1];

		debug("DT agfoto press ani %d at %d,%d offset %d,%d hit %d", ani->_id, ani->pivotX(), ani->pivotY(), offsets[i][0], offsets[i][1], zone->checkPress(x, y));
	}
}

// the panorama until an animal of the species is shown
AniGames::ActiveZone *agFotoWait(AniGames::Client &client, uint32 &clock, int species, int limit) {
	AniGames::Foto *foto = fotoPanorama(client);

	for (int t = 0; t < limit; t++) {
		agTick(client, clock, 1);

		for (int z = 0; z < AniGames::Foto::kZoneCount; z++) {
			AniGames::ActiveZone *zone = foto->zone(z);

			if (zone->active() && zone->active()->ani()->_id == species) {
				debug("DT agfoto wait species %d zone %d after %d ticks", species, z, t + 1);

				return zone;
			}
		}
	}

	return nullptr;
}

// the view is moved under the lens, the lens is put on the animal and the left button pressed
int agFotoClick(AniGames::Client &client, uint32 &clock, AniGames::ActiveZone *zone, int offsetX, int offsetY) {
	AniGames::Foto *foto = fotoPanorama(client);
	AniGames::GameSystem &system = client.gameSystem();
	AniObject *ani = zone->active()->ani();
	Common::Rect view = system.sceneRect();

	view.translate(ani->pivotX() + offsetX - 512 - view.left, 0);
	system.setSceneRect(view);

	const int mouseY = 384 + (ani->pivotY() + offsetY - 384) / 4;

	client.processMessage(AniGames::kWmMouseMove, 0, point(512, mouseY));
	agTick(client, clock, 1);

	const Common::Point lens = foto->pointer()->center();
	int index = -1;

	for (int z = 0; z < AniGames::Foto::kZoneCount; z++) {
		if (foto->zone(z) == zone)
			index = z;
	}

	debug("DT agfoto click zone %d lens %d,%d ani %d at %d,%d view %d offset %d,%d hit %d", index, lens.x, lens.y, ani->_id, ani->pivotX(), ani->pivotY(), system.sceneRect().left,
	      offsetX, offsetY, zone->checkPress(lens.x, lens.y));
	agShot();

	const int shown = ani->_id;

	client.processMessage(AniGames::kWmLeftDown, 1, point(512, mouseY));

	return shown;
}

// the scene that runs after a click, as the lines say it
void agFotoWhere(const char *what, AniGames::Client &client) {
	AniGames::ClientScene *scene = client.processor().activeScene();

	debug("DT agfoto %s -> scene %d data %d status %d", what, scene ? scene->kind() : -1, scene ? scene->dataScene() : -1, scene ? scene->status() : -1);
}

// the animal stays in the middle of its way
void agFotoKeep(AniGames::FotoZone *zone) {
	const AniGames::AnimalRow &row = AniGames::kAnimalRows[zone->animal()->row()];

	zone->animal()->ani()->setPos((row._startX + row._endX) / 2, row._startY);
}

// the four probes of the viewfinder for the animal and the answer of the port
void agFotoFrame(AniGames::Client &client, AniGames::FotoZone *zone, const char *what) {
	AniGames::GameSystem &system = client.gameSystem();
	AniObject *ani = zone->animal()->ani();
	const Common::Point corner = zone->look()->corner();
	const Common::Point frame = Common::Point(system.pictureObject(270, 77)->getFullSize());
	const Common::Rect view = system.sceneRect();
	const Common::Point size = Barmalei::Ani::currentSize(ani);
	const int ax = ani->pivotX();
	const int ay = ani->pivotY();
	const int farX = ax + size.x / 2 - view.left;
	const int farY = ay + size.y / 2;
	const int nearX = ax - size.x / 2 - view.left;
	const int nearY = ay - size.y / 2;
	const int halfX = (farX - nearX) / 2;
	const int halfY = (farY - nearY) / 2;
	const int probes[4][2] = { { nearX + halfX, nearY }, { nearX, nearY + halfY }, { farX - halfX, farY }, { farX, farY - halfY } };
	Common::String line;

	for (int i = 0; i < 4; i++) {
		const int id = system.objectAtPoint(probes[i][0] + view.left, probes[i][1] + view.top);

		line += Common::String::format(" %d,%d:%d:%d", probes[i][0], probes[i][1], id, id && id != 236 ? (int)system.pictureObject(id)->_z : 0);
	}

	debug("DT agfoto frame %s species %u corner %d,%d size %d,%d view %d,%d ani %d,%d z %d size %d,%d probes%s verdict %d", what, zone->data().species(), corner.x, corner.y,
	      frame.x, frame.y, view.left, view.top, ax, ay, (int)ani->_z, size.x, size.y, line.c_str(), zone->look()->isAnimalInFrame(ani));
}

// the mouse that puts the middle of the viewfinder at the scene x
Common::Point agFotoAim(AniGames::GameSystem &system, int sceneX, int top) {
	const Common::Point frame = Common::Point(system.pictureObject(270, 77)->getFullSize());
	const double ratio = 1.0 + (double)(system.scene()->_pictureObjects[0]->getFullSize().x - 1024) / (1024 - frame.x);
	const int x = CLIP((int)((sceneX - frame.x / 2) / ratio), 0, 1024 - frame.x);

	return Common::Point(CLIP((int)((x - 512) / 1.5) + 512, 0, 1023), CLIP((int)((top - 384) / 1.5) + 384, 0, 767));
}

// the viewfinder on the mouse, the animal on the pivot, the probes of the original and the answer
void agFotoCase(AniGames::Client &client, AniGames::FotoZone *zone, int ax, int ay, int z, const char *what) {
	AniGames::GameSystem &system = client.gameSystem();
	AniObject *ani = zone->animal()->ani();
	const Common::Point shape = Barmalei::Ani::currentSize(ani);
	const Common::Point mouse = agFotoAim(system, ax, (ay - shape.y / 2 + 160) / 2 - 80);

	zone->look()->update(mouse.x, mouse.y);
	ani->setPos(ax, ay);
	ani->_z = z;
	agFotoFrame(client, zone, what);
}

// the viewfinder follows the mouse, a photo is taken, the photos run out at 24
void agFotoZone(AniGames::Client &client, uint32 &clock, int shots, uint &failed) {
	AniGames::GameSystem &system = client.gameSystem();
	AniGames::FotoZone *zone = fotoZone(client);

	if (!zone || client.processor().activeScene() != zone) {
		debug("DT agfoto FAILED no zone scene");
		failed++;

		return;
	}

	zone->ambient().enable(false);
	agTick(client, clock, 3);

	const Common::Point frame = Common::Point(system.pictureObject(270, 77)->getFullSize());
	const Common::Rect view = system.sceneRect();
	const AniGames::AnimalRow &row = AniGames::kAnimalRows[zone->animal()->row()];
	const int middle = (row._startX + row._endX) / 2;

	debug("DT agfoto zone scene %d species %u row %d status %d bg %d,%d frame %d,%d look %d,%d view %d,%d,%d,%d", zone->dataScene(), zone->data().species(), zone->animal()->row(),
	      zone->animal()->status(), system.scene()->_pictureObjects[0]->getFullSize().x, system.scene()->_pictureObjects[0]->getFullSize().y, frame.x, frame.y, zone->look()->corner().x,
	      zone->look()->corner().y, view.left, view.top, view.right, view.bottom);
	agShot();

	static const int mouse[][2] = { { 512, 384 }, { 100, 100 }, { 900, 700 }, { 0, 0 }, { 1023, 767 }, { 300, 500 }, { 700, 100 } };

	for (uint i = 0; i < ARRAYSIZE(mouse); i++) {
		agFotoKeep(zone);
		client.processMessage(AniGames::kWmMouseMove, 0, point(mouse[i][0], mouse[i][1]));
		agTick(client, clock, 1);

		const Common::Rect &now = system.sceneRect();

		debug("DT agfoto look mouse %d,%d corner %d,%d view %d,%d,%d,%d", mouse[i][0], mouse[i][1], zone->look()->corner().x, zone->look()->corner().y, now.left, now.top, now.right,
		      now.bottom);

		if (i == 2)
			agShot();
	}

	// the animal around the middle of the frame and away from it
	const Common::Point aim = agFotoAim(system, middle, 384);
	const int places[][2] = { { 0, 0 }, { frame.x / 4, 0 }, { frame.x / 2, 0 }, { frame.x, 0 }, { 0, frame.y / 2 }, { 0, frame.y }, { -frame.x, -frame.y / 2 } };

	for (uint i = 0; i < ARRAYSIZE(places); i++) {
		agFotoKeep(zone);
		client.processMessage(AniGames::kWmMouseMove, 0, point(aim.x, aim.y));
		agTick(client, clock, 1);

		const Common::Point corner = zone->look()->corner();

		zone->animal()->ani()->setPos(system.sceneRect().left + corner.x + frame.x / 2 + places[i][0], corner.y + frame.y / 2 + places[i][1]);
		agFotoFrame(client, zone, Common::String::format("place %u", i).c_str());
	}

	// a point of a picture in front on each of the four edges, the animal behind it or before it
	Barmalei::Scene *scene = system.scene();
	const Common::Point shape = Barmalei::Ani::currentSize(zone->animal()->ani());
	int hitX = -1;
	int hitY = -1;

	for (uint k = 1; k < scene->_pictureObjects.size() && hitX < 0; k++) {
		PictureObject *picture = scene->_pictureObjects[k];
		const Common::Point size = Common::Point(picture->getFullSize());

		for (int y = picture->_y + size.y / 2; y < picture->_y + size.y && hitX < 0; y += 6) {
			for (int x = picture->_x + size.x / 2; x < picture->_x + size.x && hitX < 0; x += 6) {
				if (system.objectAtPoint(x, y) == picture->_id) {
					hitX = x;
					hitY = y;
				}
			}
		}
	}

	if (hitX >= 0) {
		static const int edges[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } };

		for (int e = 0; e < 4; e++) {
			for (int z = 200; z >= 50; z -= 150) {
				const int top = (hitY - frame.y / 2) / 2;

				agFotoCase(client, zone, hitX + edges[e][0] * shape.x / 2, hitY - top + edges[e][1] * shape.y / 2, z, Common::String::format("edge %d z %d", e, z).c_str());
			}
		}
	}

	agFotoKeep(zone);
	zone->animal()->ani()->_z = AniGames::kAnimalRows[zone->animal()->row()]._z;

	for (int shot = 1; shot <= shots; shot++) {
		agFotoKeep(zone);
		client.processMessage(AniGames::kWmMouseMove, 0, point(aim.x, aim.y));
		agTick(client, clock, 1);

		const Common::Point corner = zone->look()->corner();

		// the animal in the frame for most of the photos and under it for some
		const bool away = shot % 5 == 0;

		zone->animal()->ani()->setPos(system.sceneRect().left + corner.x + frame.x / 2, corner.y + frame.y / 2 + (away ? frame.y : 0));
		client.processMessage(AniGames::kWmLeftDown, 1, point(aim.x, aim.y));

		const uint before = zone->data().count();

		agTick(client, clock, 1);

		AniGames::ClientScene *now = client.processor().activeScene();

		// the photo is taken by the loop that follows the press
		if (now == zone)
			debug("DT agfoto shot %d away %d count %u good %d scene %d", shot, away, zone->data().count(), zone->data().good(zone->data().count() - 1), now->dataScene());
		else
			debug("DT agfoto shot %d away %d count %u of %u good %d scene %d,%d", shot, away, before + 1, before, zone->data().good(before), now ? now->kind() : -1,
			      now ? now->dataScene() : -1);

		if (shot == 1)
			agShot();

		if (now != zone)
			break;
	}
}

// the thumbnails of the photos, the choice of one and its file, the way out
void agFotoResult(FakeServer &server, AniGames::Client &client, uint32 &clock, uint &failed) {
	AniGames::FotoResult *result = fotoResult(client);

	if (!result || client.processor().activeScene() != result) {
		debug("DT agfoto FAILED no result scene");
		failed++;

		return;
	}

	agTick(client, clock, 4);

	Common::String flags;
	Common::String grabs;
	uint thumbs = 0;

	for (uint i = 0; i < 24; i++) {
		flags += result->data().good(i) ? '1' : '0';
		grabs += result->thumbnail(i) ? '1' : '0';
		thumbs += result->thumbnail(i) ? 1 : 0;
	}

	debug("DT agfoto result scene %d count %u good %s thumbs %s", result->dataScene(), result->data().count(), flags.c_str(), grabs.c_str());
	agShot();

	// the second photo of the first row, the click inside its place
	const Common::Point place = AniGames::FotoResult::thumbPlace(1);

	agClick(client, clock, place.x + 60, place.y + 40);
	debug("DT agfoto result pick at %d,%d selected %d index %u export %d", place.x + 60, place.y + 40, result->hasSelection(), result->selection(), result->exportEnabled());
	agShot();

	// the button of the file: the file of the save area, the header of the picture
	agClick(client, clock, 500, 583);

	const Common::String name = ConfMan.getActiveDomainName() + "-wwf_wallpaper.bmp";
	Common::InSaveFile *file = g_system->getSavefileManager()->openForLoading(name);

	if (file) {
		const int size = file->size();

		file->seek(2);

		const uint32 total = file->readUint32LE();

		file->seek(18);

		const uint32 width = file->readUint32LE();
		const uint32 height = file->readUint32LE();

		file->readUint16LE();

		const uint16 bits = file->readUint16LE();

		debug("DT agfoto result bitmap bytes %d total %u width %u height %u bits %u", size, total, width, height, bits);
		delete file;
	} else {
		debug("DT agfoto result bitmap missing");
	}

	debug("DT agfoto result export selected %d export %d", result->hasSelection(), result->exportEnabled());
	agClick(client, clock, 40, 500);
	debug("DT agfoto result off click selected %d export %d finished %u", result->hasSelection(), result->exportEnabled(), server._finished.size());
	agClick(client, clock, place.x + 60, place.y + 40);
	agClick(client, clock, 40, 500);
	agClick(client, clock, 960, 720);
	debug("DT agfoto result exit finished %s scene %d", server._finished.empty() ? "-" : server._finished.back().c_str(), client.processor().hasActiveScene());

	// thumbs counted
	debug("DT agfoto result thumbs %u", thumbs);
}

void agFoto(uint &failed) {
	FakeServer server;

	agFotoTables();
	agFotoRun(server, "free", 20211, 700, false, failed);
	agFotoRun(server, "lock", 20212, 400, true, failed);

	// escape in the panorama goes to the photos, escape there gives the control back
	{
		AniGames::Client client(&server, AniGames::core(), nullptr);
		uint32 clock = 0;

		client.pulser().useClock(&clock);
		server._finished.clear();
		client.start(3);
		agTick(client, clock, 4);
		client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
		agFotoWhere("escape in the panorama", client);
		agTick(client, clock, 4);
		agShot();
		client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
		debug("DT agfoto escape in the photos finished %s", server._finished.empty() ? "-" : server._finished[0].c_str());
	}

	// the hunt for the animal that counts: 24 photos
	{
		AniGames::Client client(&server, AniGames::core(), nullptr);
		uint32 clock = 0;

		client.pulser().useClock(&clock);
		server._finished.clear();
		client.start(3);
		fotoPanorama(client)->ambient().enable(false);
		agTick(client, clock, 2);
		g_ngi->_rnd.setSeed(777);

		AniGames::ActiveZone *zone = agFotoWait(client, clock, 236, 4000);

		check2(zone != nullptr, failed, "agfoto", "an animal of the species is shown");

		if (zone) {
			agFotoPress(zone);
			agShot();

			// off the animal first, then on it
			agFotoClick(client, clock, zone, 80, 0);
			agFotoWhere("click off the animal", client);
			agFotoClick(client, clock, zone, 0, 0);
			agFotoWhere("click on the animal", client);
			agFotoZone(client, clock, 30, failed);
			agFotoWhere("after the photos", client);
			agFotoResult(server, client, clock, failed);
		}
	}

	// a few photos of the other animal, back to the panorama and out
	{
		AniGames::Client client(&server, AniGames::core(), nullptr);
		uint32 clock = 0;

		client.pulser().useClock(&clock);
		server._finished.clear();
		client.start(3);
		fotoPanorama(client)->ambient().enable(false);
		agTick(client, clock, 2);
		g_ngi->_rnd.setSeed(4242);

		AniGames::ActiveZone *zone = agFotoWait(client, clock, 411, 4000);

		check2(zone != nullptr, failed, "agfoto", "an animal of the other species is shown");

		if (zone) {
			agFotoClick(client, clock, zone, 0, 0);
			agFotoWhere("click on the animal", client);
			agFotoZone(client, clock, 3, failed);
			client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
			agFotoWhere("escape in the zone", client);
			agTick(client, clock, 4);
			client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
			agFotoWhere("escape in the panorama", client);
			agFotoResult(server, client, clock, failed);
		}
	}
}

// ---- the boat raid: dttest=agsea, the lines of the log ----

AniGames::Sea *seaScene(AniGames::Client &client) {
	return static_cast<AniGames::Sea *>(client.processor().scene(AniGames::kSlotSea));
}

Common::String doubleBits(double value) {
	uint32 words[2];

	memcpy(words, &value, sizeof(words));

	return Common::String::format("%08x%08x", words[1], words[0]);
}

void agSeaTables() {
	Common::String line;

	for (int i = 0; i < AniGames::kSeaShipDirectionCount; i++)
		line += Common::String::format(" %u", AniGames::kSeaShipDirections[i]);

	debug("DT agsea table directions%s", line.c_str());
	debug("DT agsea table obstacles %u %u %u", AniGames::kSeaObstaclePictures[0], AniGames::kSeaObstaclePictures[1], AniGames::kSeaObstaclePictures[2]);
	debug("DT agsea table ships %u %u", AniGames::kSeaShipPictures[0], AniGames::kSeaShipPictures[1]);
	debug("DT agsea table sprites %u %u %u %u", AniGames::kSeaObstacleSprites[0], AniGames::kSeaObstacleSprites[1], AniGames::kSeaObstacleSprites[2], AniGames::kSeaObstacleSprites[3]);

	for (int i = 0; i < AniGames::kSeaRadarLineCount; i++)
		debug("DT agsea table line %d %d,%d,%d,%d", i, AniGames::kSeaRadarLines[i]._x1, AniGames::kSeaRadarLines[i]._y1, AniGames::kSeaRadarLines[i]._x2, AniGames::kSeaRadarLines[i]._y2);
}

// the objects of the world, one line each
void agSeaObjects(const char *name, AniGames::SeaWorld *world) {
	for (uint i = 0; i < AniGames::SeaWorld::kMaxObjects; i++) {
		AniGames::SeaObject *object = world->object(i);

		if (!object)
			continue;

		Common::String extra;

		if (object->_state == AniGames::kSeaObstacle)
			extra = Common::String::format(" picture %d sprite %d", object->_picture->_id, static_cast<AniGames::SeaObstacle *>(object)->sprite()->_id);
		else if (object->_state == AniGames::kSeaShip || object->_state == AniGames::kSeaTarget)
			extra = Common::String::format(" picture %d sprite %d", object->_picture->_id, static_cast<AniGames::SeaShip *>(object)->sprite());
		else
			extra = Common::String::format(" frames %d", static_cast<AniGames::SeaSeagull *>(object)->frames());

		debug("DT agsea %s object %u state %d at %d,%d%s", name, i, object->_state, object->_x, object->_y, extra.c_str());
	}
}

enum SeaAction {
	kSeaRightDown,
	kSeaRightUp,
	kSeaLeftDown,
	kSeaLeftUp,
	kSeaMouse,
	kSeaPlace,
	kSeaPlaceAtShip,
	kSeaPlaceAtTarget,
	kSeaPlaceByObstacle,
	kSeaPlaceAtFleeing,
	kSeaClick,
	kSeaSpace,
	kSeaEscape,
	kSeaShot
};

struct SeaInput {
	int _frame;
	SeaAction _action;
	int _x;
	int _y;
};

struct SeaSnapshot {
	int _state;
	int _x;
	int _y;
	int _extra;
};

int seaExtra(AniGames::SeaObject *object) {
	if (object->_state == AniGames::kSeaSeagull)
		return static_cast<AniGames::SeaSeagull *>(object)->frames();

	if (object->_state == AniGames::kSeaObstacle)
		return 0;

	return static_cast<AniGames::SeaShip *>(object)->sprite();
}

// the state of the boat and the objects that changed
void agSeaFrame(const char *name, AniGames::Client &client, AniGames::Sea *sea, Common::Array<SeaSnapshot> &before, uint &lines) {
	AniGames::SeaWorld *world = sea->world();
	AniGames::SeaLaunch *launch = world->launch();

	debug("DT agsea %s frame %u state %d counter %d at %d,%d heading %s,%s avoid %d target %d,%d,%d phase %d camera %d,%d view %d,%d pending %d,%d", name, sea->frame(), launch->state(),
	      launch->counter(), launch->x(), launch->y(), doubleBits(launch->headingX()).c_str(), doubleBits(launch->headingY()).c_str(), launch->avoiding(), launch->targetX(), launch->targetY(),
	      launch->targetIndex(), world->phase(), world->cameraX(), world->cameraY(), world->viewX(), world->viewY(), sea->pendingTurn(), sea->pendingState());

	AniObject *boat = launch->boat();
	AniObject *left = launch->crewLeft();
	AniObject *right = launch->crewRight();
	const float bobLast = AniGames::SeaLaunch::bobLast();
	uint32 bobBits;

	memcpy(&bobBits, &bobLast, sizeof(bobBits));
	debug("DT agsea %s frame %u bob up %d frame %u last %08x shift %d boat %d,%d z %d left %d,%d z %d right %d,%d z %d", name, sea->frame(), AniGames::SeaLaunch::bobUp(), AniGames::SeaLaunch::bobFrame(), bobBits,
	      launch->bobShift(), boat->pivotX(), boat->pivotY(), static_cast<int>(boat->_z), left->pivotX(), left->pivotY(), static_cast<int>(left->_z), right->pivotX(), right->pivotY(),
	      static_cast<int>(right->_z));

	for (uint i = 0; i < AniGames::SeaWorld::kMaxObjects; i++) {
		AniGames::SeaObject *object = world->object(i);

		if (!object)
			continue;

		SeaSnapshot now = { object->_state, object->_x, object->_y, seaExtra(object) };

		if (before[i]._state == now._state && before[i]._x == now._x && before[i]._y == now._y && (now._state == AniGames::kSeaSeagull || before[i]._extra == now._extra))
			continue;

		before[i] = now;
		debug("DT agsea %s frame %u object %u state %d at %d,%d extra %d", name, sea->frame(), i, now._state, now._x, now._y, now._extra);
		lines++;
	}
}

int seaFirstOf(AniGames::SeaWorld *world, int state) {
	for (uint i = 0; i < AniGames::SeaWorld::kMaxObjects; i++) {
		if (world->object(i) && world->object(i)->_state == state)
			return i;
	}

	return -1;
}

// a game of the boat raid: the inputs of the script come before the frame they name
void agSeaRun(FakeServer &server, const char *name, uint32 seed, int frames, const SeaInput *inputs, uint inputCount, uint &failed) {
	AniGames::Client client(&server, AniGames::core(), nullptr);
	uint32 clock = 0;

	client.pulser().useClock(&clock);
	server._finished.clear();
	g_ngi->_rnd.setSeed(seed);
	agStream("agsea", seed, 12000);
	client.start(4);

	AniGames::Sea *sea = seaScene(client);

	check2(sea && client.processor().activeScene() == sea, failed, "agsea", "the boat raid runs");

	if (!sea)
		return;

	sea->ambient().enable(false);

	AniGames::SeaWorld *world = sea->world();

	debug("DT agsea %s start seed %u", name, seed);
	debug("DT agsea %s movements 296 %d 299 %d 301 %d 302 %d 304 %d 424 %d", name, AniGames::movementFrames(world->launch() ? client.gameSystem().aniObject(295) : nullptr, 296),
	      AniGames::movementFrames(client.gameSystem().aniObject(295), 299), AniGames::movementFrames(client.gameSystem().aniObject(295), 301),
	      AniGames::movementFrames(client.gameSystem().aniObject(295), 302), AniGames::movementFrames(client.gameSystem().aniObject(295), 304),
	      AniGames::movementFrames(client.gameSystem().aniObject(423), 424));
	agSeaObjects(name, world);

	Common::Array<SeaSnapshot> before;
	uint lines = 0;
	uint next = 0;

	before.resize(AniGames::SeaWorld::kMaxObjects);

	for (uint i = 0; i < before.size(); i++) {
		before[i]._state = -1;
		before[i]._x = 0;
		before[i]._y = 0;
		before[i]._extra = 0;
	}

	for (int f = 0; f < frames && client.processor().hasActiveScene(); f++) {
		while (next < inputCount && inputs[next]._frame == static_cast<int>(sea->frame())) {
			const SeaInput &input = inputs[next++];
			int x = input._x;
			int y = input._y;

			switch (input._action) {
			case kSeaRightDown:
				client.processMessage(AniGames::kWmKeyDown, AniGames::kVkRight, 0);
				break;

			case kSeaRightUp:
				client.processMessage(AniGames::kWmKeyUp, AniGames::kVkRight, 0);
				break;

			case kSeaLeftDown:
				client.processMessage(AniGames::kWmKeyDown, AniGames::kVkLeft, 0);
				break;

			case kSeaLeftUp:
				client.processMessage(AniGames::kWmKeyUp, AniGames::kVkLeft, 0);
				break;

			case kSeaMouse:
				client.processMessage(AniGames::kWmMouseMove, 0, point(x, y));
				break;

			case kSeaPlaceAtShip:
			case kSeaPlaceAtTarget:
			case kSeaPlaceByObstacle:
			case kSeaPlaceAtFleeing: {
				const int kinds[] = { AniGames::kSeaShip, AniGames::kSeaTarget, AniGames::kSeaObstacle, AniGames::kSeaFleeing };
				const int index = seaFirstOf(world, kinds[input._action - kSeaPlaceAtShip]);

				// the boat goes next to the object
				if (index >= 0) {
					x = world->object(index)->_x + input._x;
					y = world->object(index)->_y + input._y;
					world->launch()->setPlace(x, y);
				} else {
					x = world->launch()->x();
					y = world->launch()->y();
				}

				break;
			}

			case kSeaPlace:
				world->launch()->setPlace(x, y);
				break;

			case kSeaClick:
				client.processMessage(AniGames::kWmLeftDown, 1, point(512, 384));
				break;

			case kSeaSpace:
				client.processMessage(AniGames::kWmKeyUp, AniGames::kVkSpace, 0);
				break;

			case kSeaEscape:
				client.processMessage(AniGames::kWmKeyUp, AniGames::kVkEscape, 0);
				break;

			case kSeaShot:
				agShot();
				break;
			}

			debug("DT agsea %s input frame %u action %d at %d,%d", name, sea->frame(), input._action, x, y);
		}

		agTick(client, clock, 1);

		if (!client.processor().hasActiveScene())
			break;

		agSeaFrame(name, client, sea, before, lines);
	}

	Common::String finished;

	for (uint i = 0; i < server._finished.size(); i++)
		finished += (i ? ";" : "") + server._finished[i];

	debug("DT agsea %s summary frame %u lines %u finished %s", name, sea->frame(), lines, finished.empty() ? "-" : finished.c_str());
}

// the cases of SeaWorld_project, SeaWorld_isVisible and SeaRadar_mapToScreen
void agSeaProject(FakeServer &server, uint &failed) {
	AniGames::Client client(&server, AniGames::core(), nullptr);
	uint32 clock = 0;

	client.pulser().useClock(&clock);
	g_ngi->_rnd.setSeed(1);
	client.start(4);

	AniGames::Sea *sea = seaScene(client);

	check2(sea != nullptr, failed, "agsea", "the boat raid runs for the projection");

	if (!sea)
		return;

	AniGames::SeaWorld *world = sea->world();
	static const int cameras[][4] = {
		{ 0, 0, 1, 0 }, { 0, 0, 0, 1 }, { 100, -200, 3, 4 }, { -1500, 900, -5, 1 }, { 4000, 4000, -1, -1 }, { 0, 0, 10000, 0 }, { 7, 7, 1, 1 }
	};
	static const int places[][2] = {
		{ 100, 0 }, { 500, 20 }, { 1000, -300 }, { 1000, 300 }, { 2500, 1000 }, { 4000, 0 }, { 4999, 0 }, { 5001, 0 }, { 8, 0 }, { 11, 0 }, { -200, 0 }, { 3000, 3000 },
		{ 150, 3000 }, { -2000, -2500 }, { 700, -700 }, { 0, 0 }, { 3500, -3400 }, { 40, 30 }, { 1234, 567 }, { -1000, 1000 }
	};
	static const int kinds[] = { AniGames::kSeaSeagull, AniGames::kSeaObstacle, AniGames::kSeaShip };
	int cases = 0;

	for (uint c = 0; c < ARRAYSIZE(cameras); c++) {
		world->setCamera(cameras[c][0], cameras[c][1], cameras[c][2], cameras[c][3]);
		debug("DT agsea project camera %u set %d,%d,%d,%d at %d,%d view %d,%d", c, cameras[c][0], cameras[c][1], cameras[c][2], cameras[c][3], world->cameraX(), world->cameraY(), world->viewX(), world->viewY());

		for (uint k = 0; k < ARRAYSIZE(kinds); k++) {
			const int index = seaFirstOf(world, kinds[k]);

			if (index < 0)
				continue;

			AniGames::SeaObject *object = world->object(index);

			for (uint p = 0; p < ARRAYSIZE(places); p++) {
				// the camera is the origin of the place
				object->_x = world->cameraX() + places[p][0];
				object->_y = world->cameraY() + places[p][1];

				const bool visible = world->isVisible(index);

				debug("DT agsea project case camera %u kind %d at %d,%d visible %d", c, kinds[k], object->_x, object->_y, visible);
				cases++;

				if (!visible || object->_x == world->cameraX() + 8)
					continue;

				world->project(object->_x, object->_y, index);
				debug("DT agsea project result camera %u kind %d at %d,%d screen %d,%d z %d scale %08x", c, kinds[k], object->_x, object->_y, object->_screenX, object->_screenY, object->_picture ? object->_z : static_cast<int>(object->_ani->_z), floatBits(object->_scale));
			}
		}
	}

	// the radar
	static const int blips[][2] = { { 0, 0 }, { 100, 100 }, { -3000, 2000 }, { 4999, 0 }, { 4900, 4900 }, { 5000, 0 }, { -5000, 5000 }, { 4400, 0 }, { 4950, 100 }, { -5100, 0 }, { 0, -5200 }, { 0, 5200 } };
	static const int sizes[][2] = { { 4, 4 }, { 41, 17 }, { 1, 1 }, { 60, 80 } };

	world->setCamera(0, 0, 1, 0);

	for (uint b = 0; b < ARRAYSIZE(blips); b++) {
		for (uint s = 0; s < ARRAYSIZE(sizes); s++) {
			const Common::Point place = world->mapToScreen(blips[b][0], blips[b][1], sizes[s][0], sizes[s][1]);

			debug("DT agsea radar blip %d,%d size %d,%d place %d,%d", blips[b][0], blips[b][1], sizes[s][0], sizes[s][1], place.x, place.y);
		}
	}

	debug("DT agsea project cases %d", cases);
}

void agSea(uint &failed) {
	FakeServer server;

	agSeaTables();
	agSeaProject(server, failed);

	// the boat sails straight, turns with the keys and with the mouse
	static const SeaInput steering[] = {
		{ 20, kSeaRightDown, 0, 0 }, { 26, kSeaRightUp, 0, 0 }, { 40, kSeaLeftDown, 0, 0 }, { 60, kSeaLeftUp, 0, 0 }, { 80, kSeaMouse, 560, 384 }, { 82, kSeaMouse, 450, 384 },
		{ 100, kSeaRightDown, 0, 0 }, { 101, kSeaRightUp, 0, 0 }, { 110, kSeaLeftDown, 0, 0 }, { 111, kSeaLeftUp, 0, 0 }, { 120, kSeaMouse, 512, 380 }, { 122, kSeaMouse, 519, 380 },
		{ 130, kSeaShot, 0, 0 }
	};

	agSeaRun(server, "steer", 20212, 160, steering, ARRAYSIZE(steering), failed);

	// an obstacle ahead: the boat turns away from it, the target flees when the boat comes near
	static const SeaInput avoid[] = {
		{ 8, kSeaPlaceByObstacle, -350, 0 }, { 20, kSeaShot, 0, 0 }, { 90, kSeaPlaceAtTarget, -3000, 0 }
	};

	agSeaRun(server, "avoid", 5, 400, avoid, ARRAYSIZE(avoid), failed);

	// the obstacle is on the other side: the boat turns the other way
	static const SeaInput avoidOther[] = {
		{ 8, kSeaPlaceByObstacle, -300, 100 }, { 20, kSeaShot, 0, 0 }
	};

	agSeaRun(server, "avoidother", 6, 120, avoidOther, ARRAYSIZE(avoidOther), failed);

	// the target flees when the boat is near, the boat catches it while it flees
	static const SeaInput flee[] = {
		{ 8, kSeaPlaceAtTarget, -2000, 600 }, { 150, kSeaPlaceAtTarget, -300, 0 }, { 152, kSeaShot, 0, 0 }, { 180, kSeaPlaceAtFleeing, 5, 5 }, { 190, kSeaShot, 0, 0 }, { 194, kSeaClick, 0, 0 }
	};

	agSeaRun(server, "flee", 5, 240, flee, ARRAYSIZE(flee), failed);

	// a ship ahead of the boat, not yet near enough to be hit
	static const SeaInput ahead[] = {
		{ 8, kSeaPlaceAtShip, -500, 0 }, { 10, kSeaShot, 0, 0 }
	};

	agSeaRun(server, "ahead", 5, 12, ahead, ARRAYSIZE(ahead), failed);

	// a ship that is not the target ends the game, the click starts it again, the escape does too
	static const SeaInput lost[] = {
		{ 8, kSeaPlaceAtShip, 5, 5 }, { 12, kSeaShot, 0, 0 }, { 14, kSeaClick, 0, 0 }, { 30, kSeaPlaceAtShip, 5, 5 }, { 34, kSeaEscape, 0, 0 }, { 45, kSeaPlaceAtShip, 5, 5 }, { 49, kSeaSpace, 0, 0 },
		{ 60, kSeaEscape, 0, 0 }
	};

	agSeaRun(server, "lost", 77, 100, lost, ARRAYSIZE(lost), failed);

	// the target ship is caught: the click ends the game with the result 1
	static const SeaInput won[] = {
		{ 8, kSeaPlaceAtTarget, 5, 5 }, { 12, kSeaShot, 0, 0 }, { 14, kSeaClick, 0, 0 }
	};

	agSeaRun(server, "won", 78, 40, won, ARRAYSIZE(won), failed);

	static const SeaInput wonSpace[] = {
		{ 8, kSeaPlaceAtTarget, 5, 5 }, { 14, kSeaSpace, 0, 0 }
	};

	agSeaRun(server, "wonspace", 79, 40, wonSpace, ARRAYSIZE(wonSpace), failed);

	static const SeaInput wonEscape[] = {
		{ 8, kSeaPlaceAtTarget, 5, 5 }, { 14, kSeaEscape, 0, 0 }
	};

	agSeaRun(server, "wonescape", 80, 40, wonEscape, ARRAYSIZE(wonEscape), failed);

	// the time is over: no input for 2880 frames
	static const SeaInput timeout[] = {
		{ 2850, kSeaShot, 0, 0 }
	};

	agSeaRun(server, "timeout", 81, 2900, timeout, ARRAYSIZE(timeout), failed);

	// the escape in the game gives the control back with the result 0
	static const SeaInput escape[] = {
		{ 10, kSeaEscape, 0, 0 }
	};

	agSeaRun(server, "escape", 82, 40, escape, ARRAYSIZE(escape), failed);
}

} // End of anonymous namespace

void selfTestAniGames(const Common::String &tool) {
	if (tool == "anigamesload") {
		GameLoader *loader = g_ngi->_gameLoader.get();

		if (!loader || !loader->_gameProject || !loader->_gameProject->_sceneTagList) {
			debug("DT anigamesload FAILED: no project");

			return;
		}

		uint scenes = 0;
		uint faLists = 0;
		const bool ok = selfTestProjectScenes("anigamesload", &scenes, &faLists);
		const uint expected = loader->_gameProject->_sceneTagList->size();

		uint failed = scenes != expected ? 1 : 0;

		checkSceneCounts(failed);

		uint steps = 0;
		uint stepHash = 0x811C9DC5;

		checkMovementSteps(steps, failed, stepHash);
		debug("DT anigamesload movements checked %u scaled steps %08x", steps, stepHash);
		debug("DT anigamesload version %d scenes %u of %u fa lists %u checks failed %u (%s)", g_ngi->_gameVersion, scenes, expected, faLists, failed,
			ok ? "all pictures and records read" : "see the lines above");
	}

	if (tool == "agdraw") {
		uint failed = 0;

		drawScenes(failed);
		drawScaled(failed);
		debug("DT agdraw checks failed %u", failed);
	}

	if (tool == "agclient_base") {
		uint failed = 0;

		agClientBase(failed);
		debug("DT agclient_base checks failed %u", failed);
	}

	if (tool == "agoffice") {
		uint failed = 0;

		agOffice(failed);
		debug("DT agoffice checks failed %u", failed);
	}

	if (tool == "agtalks") {
		uint failed = 0;

		agTalks(failed);
		debug("DT agtalks checks failed %u", failed);
	}

	if (tool == "agsound") {
		uint failed = 0;

		agSound(failed);
		debug("DT agsound checks failed %u", failed);
	}

	if (tool == "agcut") {
		uint failed = 0;

		agCut(failed);
		debug("DT agcut checks failed %u", failed);
	}

	if (tool == "agfoto") {
		uint failed = 0;

		agFoto(failed);
		debug("DT agfoto checks failed %u", failed);
	}

	if (tool == "agsea") {
		uint failed = 0;

		agSea(failed);
		debug("DT agsea checks failed %u", failed);
	}

	if (tool == "agtext") {
		uint failed = 0;

		agText(failed);
		debug("DT agtext checks failed %u", failed);
	}

	if (tool == "agngi32") {
		AgNgi32 test;

		test.run();

		// the screen of the game again
		vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
	}
}

} // End of namespace DT
} // End of namespace NGI
