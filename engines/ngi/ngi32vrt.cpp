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
#include "common/util.h"

#include "ngi/ngi32vrt.h"

namespace NGI {

// ---- the shade tables (rsLoadFadeTable) ----

bool FadeTable::load(const byte *data, uint size) {
	clear();

	if (!data || size < 256)
		return false;

	_count = size >> 8;
	_tables.resize(256 * _count);
	memcpy(_tables.data(), data, _tables.size());

	return true;
}

void FadeTable::clear() {
	_tables.clear();
	_count = 0;
}

const byte *FadeTable::table(int level) const {
	if (level < 0 || level >= _count)
		return nullptr;

	return &_tables[256 * level];
}

// the 1999 DLL: fild(N - 1), fmul the ratio, fistp (round to nearest even); a double is exact
int FadeTable::levelFor(int count, float ratio) {
	const double value = static_cast<double>(count - 1) * static_cast<double>(ratio);

	if (value <= 0.0)
		return 0;

	if (value >= count - 1)
		return count - 1;

	int level = static_cast<int>(value);
	const double fraction = value - level;

	if (fraction > 0.5 || (fraction == 0.5 && (level & 1)))
		level++;

	return CLIP(level, 0, count - 1);
}

const byte *FadeTable::tableFor(float ratio) const {
	if (!_count)
		return nullptr;

	return table(levelFor(_count, ratio));
}

// ---- the context ----

// vrtBind (10008F20)
Vrt::Vrt(int x, int y, int w, int h, uint32 flags) {
	if ((x & 3) || (w & 3) || x < 0 || y < 0 || w <= 0 || h <= 0)
		error("Vrt: the area %d, %d, %d, %d is not valid", x, y, w, h);

	_area = Common::Rect(x, y, x + w, y + h);
	_clip = _area;
	_originX = (flags & kFlagOrigin) ? x : 0;
	_originY = (flags & kFlagOrigin) ? y : 0;
	_hasCompare = !(flags & kFlagSingleBuffer);
	_drawn = static_cast<int32>(0x80000000u);

	_surface.create(w, h, Graphics::PixelFormat::createFormatCLUT8());
	_surface.clear(0);

	if (_hasCompare)
		_shown.copyFrom(_surface);
}

// vrtSetClipRect (the exe: inventory and bar boxes)
bool Vrt::setClipRect(int left, int top, int right, int bottom) {
	const int l = MAX<int>(_area.left, _originX + left);
	const int r = MIN<int>(_area.right - 1, _originX + right);
	const int t = MAX<int>(_area.top, _originY + top);
	const int b = MIN<int>(_area.bottom - 1, _originY + bottom);

	_clip = Common::Rect(l, t, r + 1, b + 1);

	// an empty clip rectangle culls every draw (the rectangle may be inverted)
	const int shiftedLeft = _originX + left;
	const int shiftedRight = _originX + right;
	const int shiftedTop = _originY + top;
	const int shiftedBottom = _originY + bottom;

	return shiftedLeft <= _area.right - 1 && shiftedRight >= _area.left && shiftedTop <= _area.bottom - 1 && shiftedBottom >= _area.top;
}

// vrtSetBuffer: 1 frees the compare buffer, 2 makes it from the picture
void Vrt::setBuffer(int mode) {
	if (mode == 1 && _hasCompare) {
		_hasCompare = false;
		_shown.free();
	} else if (mode == 2 && !_hasCompare) {
		_hasCompare = true;
		_shown.copyFrom(_surface);
	}
}

void Vrt::setFadeTable(const FadeTable *fade) {
	_fade = fade;
}

bool Vrt::pointVisible(int x, int y) const {
	return x >= _clip.left && x < _clip.right && y >= _clip.top && y < _clip.bottom;
}

void Vrt::put(int x, int y, int color, const byte *table) {
	if (!pointVisible(x, y))
		return;

	byte *dest = static_cast<byte *>(_surface.getBasePtr(x - _area.left, y - _area.top));

	*dest = table ? table[*dest] : color;
}

// vrtPutNgb (10006490), vrtPutNgbWithShadow, vrtPutShadedNgb (1000B070): frame + context origin
Common::Rect Vrt::putCore(const Ngb &ngb, PutMode mode) {
	const byte *table = nullptr;

	if (mode != kPut) {
		if (_fade)
			table = _fade->tableFor(_ratio);

		// no fade table: the plain vrtPutNgb
		if (!table)
			mode = kPut;
	}

	const int x0 = ngb._x0 + _originX;
	const int x1 = ngb._x1 + _originX;
	const int y0 = ngb._y0 + _originY;
	const int y1 = ngb._y1 + _originY;
	const int left = _clip.left;
	const int right = _clip.right - 1;

	if (x0 > right || x1 < left || y0 > _clip.bottom - 1 || y1 < _clip.top)
		return Common::Rect();

	const int top = MAX<int>(y0, _clip.top);
	const int bottom = MIN<int>(y1, _clip.bottom - 1);
	const uint32 size = ngb._data.size();
	const byte *data = ngb._data.data();

	for (int y = top; y <= bottom; y++) {
		byte *line = static_cast<byte *>(_surface.getBasePtr(0, y - _area.top));
		byte *row = line - _area.left;

		if (ngb._raw) {
			const int width = x1 - x0 + 1;
			const int start = MAX(x0, left);
			const int end = MIN(x1, right);
			const uint32 offset = 16 + static_cast<uint32>(width) * (y - y0) + (start - x0);

			if (offset + (end - start + 1) > size)
				continue;

			for (int x = start; x <= end; x++) {
				const byte source = data[offset + x - start];

				switch (mode) {
				case kPut:
					if (!ngb._keyed || source != ngb._key)
						row[x] = source;
					break;

				case kPutShadow:
					if (!ngb._keyed || source != 0)
						row[x] = source == 1 ? table[row[x]] : source;
					break;

				case kPutShaded:
					if (!ngb._keyed || source != ngb._key)
						row[x] = table[source];
					break;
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

				if (column < left || column > right)
					continue;

				switch (mode) {
				case kPut:
					row[column] = source[i];
					break;

				case kPutShadow:
					row[column] = source[i] == 1 ? table[row[column]] : source[i];
					break;

				case kPutShaded:
					row[column] = table[source[i]];
					break;
				}
			}
		}
	}

	_drawn++;

	return Common::Rect(MAX(x0, left), top, MIN(x1, right) + 1, bottom + 1);
}

Common::Rect Vrt::putNgb(const Ngb &ngb) {
	return putCore(ngb, kPut);
}

Common::Rect Vrt::putNgbWithShadow(const Ngb &ngb) {
	return putCore(ngb, kPutShadow);
}

Common::Rect Vrt::putShadedNgb(const Ngb &ngb) {
	return putCore(ngb, kPutShaded);
}

// vrtStretchNgb (1000E1B0): 16.16 integer arithmetic, the source row starts at half a row
Common::Rect Vrt::stretchNgb(const Ngb &ngb, int x, int y, int w, int h) {
	const int srcW = ngb.width();
	const int srcH = ngb.height();
	int dx0 = _originX + x;
	int dy0 = _originY + y;
	int dx1 = dx0 + w - 1;
	int dy1 = dy0 + h - 1;
	const int left = _clip.left;
	const int top = _clip.top;
	const int right = _clip.right - 1;
	const int bottom = _clip.bottom - 1;

	if (!(dx0 <= right && dx1 >= left && dy0 <= bottom && dy1 >= top))
		return Common::Rect();

	// auto-accepted crash guard: the DLL divides by w and h
	if (dy0 > dy1 || w <= 0 || h <= 0 || srcW <= 0 || srcH <= 0)
		return Common::Rect();

	const int32 xstep = (srcW << 16) / w;
	int count = w;
	uint32 start = 0;

	if (left > dx0) {
		count -= left - dx0;
		start = static_cast<uint32>(xstep) * static_cast<uint32>(left - dx0);
		dx0 = left;
	}

	if (dx1 > right) {
		count -= dx1 - right;
		dx1 = right;
	}

	if (dy1 > bottom)
		dy1 = bottom;

	const byte *table = (_fade) ? _fade->tableFor(_ratio) : nullptr;
	int32 ystep = (srcH << 16) / h;
	int32 acc = ystep >> 1;

	if (top > dy0) {
		acc = static_cast<int32>(static_cast<uint32>(acc) + static_cast<uint32>(ystep) * static_cast<uint32>(top - dy0));
		dy0 = top;
	}

	const uint32 size = ngb._data.size();
	const byte *data = ngb._data.data();

	for (int dy = dy0; dy <= dy1; dy++, acc += ystep) {
		const int srow = acc >> 16;

		if (srow < 0 || srow >= srcH)
			continue;

		byte *dst = static_cast<byte *>(_surface.getBasePtr(dx0 - _area.left, dy - _area.top));

		if (ngb._raw) {
			const uint32 rowStart = 16 + static_cast<uint32>(srcW) * srow;

			if (rowStart + srcW > size)
				continue;

			const byte *row = data + rowStart;
			uint32 pos = start;

			for (int i = 0; i < count; i++, pos += xstep) {
				const uint32 column = pos >> 16;

				if (column >= static_cast<uint32>(srcW))
					continue;

				const byte source = row[column];

				// the colour 0 is the key of a stretched raw frame
				if (ngb._keyed && source == 0)
					continue;

				dst[i] = table ? table[source] : source;
			}

			continue;
		}

		const uint32 offsetPos = 16 + 4 * static_cast<uint32>(srow);

		if (offsetPos + 4 > size)
			continue;

		uint32 p = READ_LE_UINT32(&data[offsetPos]);
		uint32 pos = start;
		int spanBegin = 0;
		int spanCount = 0;
		uint32 spanData = 0;
		bool more = true;

		// the spans of the row, the destination pixels walk over them
		for (int i = 0; i < count; i++, pos += xstep) {
			const int column = static_cast<int32>(pos) >> 16;

			while (more && column >= spanBegin + spanCount) {
				if (p + 4 > size) {
					more = false;
					break;
				}

				const uint32 header = READ_LE_UINT32(&data[p]);

				if (header & 0x8000) {
					more = false;
					break;
				}

				spanBegin += spanCount + (header & 0xFFFF);
				spanCount = header >> 16;
				spanData = p + 4;
				p += 4 + spanCount;

				if (p > size) {
					more = false;
					break;
				}
			}

			if (!more)
				break;

			if (column < spanBegin)
				continue;

			const byte source = data[spanData + column - spanBegin];

			dst[i] = table ? table[source] : source;
		}
	}

	_drawn++;

	return Common::Rect(MAX<int>(dx0, left), dy0, dx1 + 1, dy1 + 1).findIntersectingRect(_clip);
}

// vrtRectangle with a fade table: the colour goes through the table of the shade
Common::Rect Vrt::rectangle(int color, int x1, int y1, int x2, int y2) {
	const Common::Rect part = Common::Rect(x1 + _originX, y1 + _originY, x2 + _originX + 1, y2 + _originY + 1).findIntersectingRect(_clip);

	if (part.isEmpty())
		return Common::Rect();

	const byte *table = _fade ? _fade->tableFor(_ratio) : nullptr;
	// a colour with the bit 0x10000 is never mapped, the bit is dropped
	const byte value = (table && !(color & 0x10000)) ? table[color & 0xFF] : (color & 0xFF);

	for (int y = part.top; y < part.bottom; y++)
		memset(_surface.getBasePtr(part.left - _area.left, y - _area.top), value, part.width());

	_drawn++;

	return part;
}

// sub_10016080 of the 1997 DLL: fistp, the nearest integer with ties to the even one
static int fistp(double value) {
	if (value >= 2147483647.5 || value < -2147483648.0)
		return static_cast<int>(0x80000000u);

	const double whole = floor(value);
	const double fraction = value - whole;
	int result = static_cast<int>(whole);

	if (fraction > 0.5 || (fraction == 0.5 && (result & 1)))
		result++;

	return result;
}

static const uint32 kDibTypeRB = MKTAG('R', 'B', 0, 0);
static const uint32 kDibTypeCB = MKTAG('C', 'B', 0, 0);
static const uint32 kDibTypeFB = MKTAG('F', 'B', 0, 0);

// the row routines of the render modules: slots 9, 17, 112, 113 (shadow), the copy and the key copy
static void shadowRun(byte *dest, const byte *table, int count) {
	for (int i = 0; i < count; i++)
		dest[i] = table[dest[i]];
}

static void tableRow(byte *dest, const byte *source, const byte *table, int count) {
	for (int i = 0; i < count; i++)
		dest[i] = table[source[i]];
}

static void shadowRow(byte *dest, const byte *source, const byte *table, int count, bool keyed) {
	for (int i = 0; i < count; i++) {
		if (keyed && source[i] == 0)
			continue;

		dest[i] = source[i] == 1 ? table[dest[i]] : source[i];
	}
}

// vrtPutDib (10011E80), vrtPutDibWithShadow (100129D0): pictures are bottom up, the origin is added
Common::Rect Vrt::putDibCore(const Dib16 &dib, const byte *table, bool shaded, const byte *runTable) {
	// the type of the picture decides first: a fill goes to vrtRectangle
	if (dib._type == kDibTypeFB)
		return rectangle(dib._flags, dib._x, dib._y, dib._x + dib._width - 1, dib._y + dib._height - 1);

	if (dib._type != kDibTypeRB && dib._type != kDibTypeCB) {
		warning("Vrt::putDib: the picture tag %08x is not known", dib._type);

		return Common::Rect();
	}

	const int left = _clip.left;
	const int right = _clip.right - 1;
	const int x0 = dib._x + _originX;
	const int x1 = x0 + dib._width - 1;
	const int y0 = dib._y + _originY;
	const int y1 = y0 + dib._height - 1;

	if (!(x0 <= right && x1 >= left && y0 <= _clip.bottom - 1 && y1 >= _clip.top))
		return Common::Rect();

	const int top = MAX<int>(y0, _clip.top);
	const int bottom = MIN<int>(y1, _clip.bottom - 1);
	const byte *data = dib._data;
	const int size = dib._size;

	if (top <= bottom && data) {
		auto linePtr = [this](int x, int y) {
			return static_cast<byte *>(_surface.getBasePtr(x - _area.left, y - _area.top));
		};

		if (dib._type == kDibTypeRB) {
			int pos = 0;
			int x = x0;
			int y = y1;

			// the words: 0 end of row, 0x100 end, 0x200 a delta, low byte a run, high byte a literal
			while (pos + 2 <= size && y >= top) {
				const uint32 word = READ_LE_UINT16(data + pos);

				pos += 2;

				if (word == 0) {
					y--;
					x = x0;
				} else if (word == 0x100) {
					break;
				} else if (word == 0x200) {
					if (pos + 2 > size)
						break;

					x += data[pos];
					y -= data[pos + 1];
					pos += 2;
				} else if (word & 0xFF) {
					const int colour = word >> 8;
					int start = x;
					int count = word & 0xFF;
					const int end = x + count;

					x = end;

					if (y > bottom)
						continue;

					if (start < left) {
						count -= left - start;
						start = left;
					}

					if (count > 0 && (end <= right + 1 || (count += right - end + 1) > 0)) {
						if (table && shaded)
							memset(linePtr(start, y), table[colour], count);
						else if (table && colour == 1)
							shadowRun(linePtr(start, y), runTable ? runTable : table, count);
						else
							memset(linePtr(start, y), colour, count);
					}
				} else {
					int count = word >> 8;
					int start = x;
					int source = pos;
					const int end = x + count;

					x = end;
					pos += (count + 1) & ~1;

					if (y > bottom)
						continue;

					if (start < left) {
						source += left - start;
						count -= left - start;
						start = left;
					}

					if (count > 0 && (end <= right + 1 || (count += right - end + 1) > 0) && source + count <= size) {
						if (table && shaded)
							tableRow(linePtr(start, y), data + source, table, count);
						else if (table)
							shadowRow(linePtr(start, y), data + source, table, count, false);
						else
							memcpy(linePtr(start, y), data + source, count);
					}
				}
			}
		} else {
			const int stride = (dib._width + 3) & ~3;
			const int start = MAX(x0, left);
			const int count = MIN(x1, right) - start + 1;
			const bool keyed = (dib._flags & 0x1000000) != 0;
			const byte key = dib._flags & 0xFF;

			for (int y = top; y <= bottom; y++) {
				const int source = stride * (y1 - y) + (start - x0);

				// guard: the original reads the rows without a test of the size
				if (source + count > size)
					continue;

				byte *dest = linePtr(start, y);

				if (table && shaded) {
					for (int i = 0; i < count; i++) {
						if (!keyed || data[source + i] != key)
							dest[i] = table[data[source + i]];
					}
				} else if (table) {
					shadowRow(dest, data + source, table, count, keyed);
				} else if (keyed) {
					for (int i = 0; i < count; i++) {
						if (data[source + i] != key)
							dest[i] = data[source + i];
					}
				} else {
					memcpy(dest, data + source, count);
				}
			}
		}
	}

	_drawn++;

	if (top > bottom)
		return Common::Rect();

	return Common::Rect(MAX(x0, left), top, MIN(x1, right) + 1, bottom + 1);
}

Common::Rect Vrt::putDib(const Dib16 &dib) {
	return putDibCore(dib, nullptr);
}

// vrtPutShadedDib (100123E0): colours go through the shade table, without one vrtPutDib
Common::Rect Vrt::putShadedDib(const Dib16 &dib) {
	return putDibCore(dib, _fade ? _fade->tableFor(_ratio) : nullptr, true);
}

// vrtPutDibWithShadow (100129D0)
Common::Rect Vrt::putDibWithShadow(const Dib16 &dib) {
	// without a fade block it is vrtPutDib
	if (!_fade || !_fade->count())
		return putDibCore(dib, nullptr);

	// a run of the colour 1 uses the next table (offset 1 << 8), literals and CB rows this one
	// crash guard: the last level has no next table, the original reads what follows the block
	const int level = FadeTable::levelFor(_fade->count(), _ratio);

	return putDibCore(dib, _fade->table(level), false, _fade->table(MIN(level + 1, _fade->count() - 1)));
}

// the rows of the ellipse: the left and right column of every row of the clip (sub_10013820)
struct EllipseRow {
	int _left;
	int _right;
};

// sub_100138C0: the scan of the ellipse (integer midpoint) into rows with the texture of every row
Common::Rect Vrt::rotateImageOld(const byte *texture, uint32 textureSize, int size, int row, int x, int y, const float cs[2], int w, int h) {
	// the exe passes the height negated first
	h = -h;

	const float inverseWidth = static_cast<float>(1.0 / static_cast<double>(w));
	const float inverseHeight = static_cast<float>(1.0 / static_cast<double>(h));
	const int width = ABS(w);
	const int height = ABS(h);
	const double scale = static_cast<double>(size) * 65536.0;
	const float half = static_cast<float>(scale * 0.5);
	const uint32 mask = static_cast<uint32>(size - 1) | (static_cast<uint32>(size + 0xFFFFFF) << 8);
	const float sinFactor = static_cast<float>(cs[1] * scale);
	const float cosFactor = static_cast<float>(scale * cs[0]);
	const int stepA = fistp(static_cast<double>(sinFactor) * inverseWidth);
	const int stepB = fistp(static_cast<double>(cosFactor) * inverseWidth);
	const byte *table = _fade ? _fade->tableFor(_ratio) : nullptr;
	const int left = _clip.left;
	const int top = _clip.top;
	const int right = _clip.right - 1;
	const int bottom = _clip.bottom - 1;
	const int originX = x + _originX;
	const int originY = y + _originY;
	Common::Rect changed;

	// the wrapper counts the call whatever the clip says
	_drawn++;

	if (!(originX <= right && originX + width - 1 >= left && originY <= bottom && originY + height - 1 >= top))
		return changed;

	int b = height >> 1;
	const int a = width >> 1;
	const int centreX = originX + a;
	const int centreY = b + originY;
	const int a2 = a * a;
	const int b2 = b * b;
	Common::Array<EllipseRow> rows(bottom + 1);
	Common::Array<bool> seen(bottom + 1, false);
	int minY = 2147483646;
	int maxY = -2147483647;
	int dx = 0;
	int acc = 0;
	int t22 = 2 * a2 * b;
	int d = b2 + a2 / 4 - a2 * b;

	// sub_10013820: the span of both rows, cut to the clip
	auto plot = [&](int cx, int dy) {
		const int spanRight = MIN(centreX + cx, right);
		const int spanLeft = MAX(centreX - cx, left);

		if (spanLeft > spanRight)
			return;

		const int upper = centreY - dy;

		if (upper > bottom)
			return;

		if (upper >= top) {
			minY = MIN(minY, upper);
			maxY = MAX(maxY, upper);
			rows[upper]._left = spanLeft;
			rows[upper]._right = spanRight;
			seen[upper] = true;
		}

		const int lower = centreY + dy;

		if (lower <= bottom && lower >= top) {
			minY = MIN(minY, lower);
			maxY = MAX(maxY, lower);
			rows[lower]._left = spanLeft;
			rows[lower]._right = spanRight;
			seen[lower] = true;
		}
	};

	if (t22 > 0) {
		do {
			if (d > 0) {
				plot(dx, b);
				b--;
				t22 -= 2 * a2;
				d -= t22;
			}

			dx++;
			d += 2 * b2 + acc + b2;
			acc += 2 * b2;
		} while (acc < t22);
	}

	int e = (3 * (a2 - b2) / 2 - acc - t22) / 2 + d;

	while (b >= 0) {
		plot(dx, b);

		if (e < 0) {
			dx++;
			acc += 2 * b2;
			e += acc;
		}

		t22 -= 2 * a2;
		b--;
		e += a2 - t22;
	}

	if (minY > maxY)
		return changed;

	// the start of the texture of every row, then the rows
	for (int line = minY; line <= maxY; line++) {
		if (!seen[line])
			continue;

		const double u = static_cast<double>(rows[line]._left - centreX) * inverseWidth;
		const double v = static_cast<double>(centreY - line) * inverseHeight;
		const int u0 = fistp(v * cosFactor + u * sinFactor + half);
		const int v0 = fistp(u * cosFactor + half - v * sinFactor);
		const int count = rows[line]._right - rows[line]._left + 1;
		const uint32 base = static_cast<uint32>(size) * row;
		byte *dest = static_cast<byte *>(_surface.getBasePtr(rows[line]._left - _area.left, line - _area.top));

		// slot 114 of the render modules: two 24 bit positions in one 64 bit number, colour 0 is skipped
		uint32 high = (static_cast<uint32>(u0) << 8) | ((static_cast<uint32>(v0) >> 16) & 0xFF);
		uint32 low = static_cast<uint32>(v0) << 16;
		const uint32 stepHigh = (static_cast<uint32>(stepA) << 8) | ((static_cast<uint32>(stepB) >> 16) & 0xFF);
		const uint32 stepLow = static_cast<uint32>(stepB) << 16;
		const uint32 rotated = (mask >> 8) | (mask << 24);

		for (int i = 0; i < count; i++) {
			uint32 index = rotated & high;

			index = (index << 8) | (index >> 24);

			uint64 sum = static_cast<uint64>(low) + stepLow;

			low = static_cast<uint32>(sum);
			high = high + stepHigh + static_cast<uint32>(sum >> 32);

			// guard: the original reads the texture without a test of its size
			if (base + index >= textureSize)
				continue;

			const byte texel = texture[base + index];

			if (texel)
				dest[i] = table ? table[texel] : texel;
		}

		changed.extend(Common::Rect(rows[line]._left, line, rows[line]._right + 1, line + 1));
	}

	return changed;
}

// vrtLine (1000BF70, 1000BAE0): the pattern bit of an oblique line counts steps on the long axis
void Vrt::line(int color, const byte *table, uint32 pattern, int x1, int y1, int x2, int y2) {
	x1 += _originX;
	x2 += _originX;
	y1 += _originY;
	y2 += _originY;

	const int left = _clip.left;
	const int top = _clip.top;
	const int right = _clip.right - 1;
	const int bottom = _clip.bottom - 1;

	if (x1 == x2) {
		if (x1 < left || x1 > right)
			return;

		const int from = MAX(MIN(y1, y2), top);
		const int to = MIN(MAX(y1, y2), bottom);

		for (int y = from; y <= to; y++) {
			if ((pattern >> ((y + x1) & 31)) & 1)
				put(x1, y, color, table);
		}

		_drawn++;

		return;
	}

	if (y1 == y2) {
		if (y1 < top || y1 > bottom)
			return;

		const int a = MIN(x1, x2);
		const int b = MAX(x1, x2);

		if (a > right || b < left)
			return;

		for (int x = MAX(a, left); x <= MIN(b, right); x++) {
			if ((pattern >> ((x + y1) & 31)) & 1)
				put(x, y1, color, table);
		}

		_drawn++;

		return;
	}

	const int dx = ABS(x2 - x1);
	const int dy = ABS(y2 - y1);

	if (dx < dy) {
		if (y1 > y2) {
			SWAP(x1, x2);
			SWAP(y1, y2);
		}

		const int step = x2 <= x1 ? -1 : 1;
		int err = 2 * dx - dy;
		int x = x1;
		int bit = y1 + x1;

		if ((pattern >> (bit & 31)) & 1)
			put(x, y1, color, table);

		bit++;

		for (int y = y1 + 1; y <= y2; y++) {
			if (err < 0) {
				err += 2 * dx;
			} else {
				x += step;
				err += 2 * (dx - dy);
			}

			if ((pattern >> (bit & 31)) & 1)
				put(x, y, color, table);

			bit++;
		}
	} else {
		if (x1 > x2) {
			SWAP(x1, x2);
			SWAP(y1, y2);
		}

		const int step = y2 <= y1 ? -1 : 1;
		int err = 2 * dy - dx;
		int y = y1;
		int bit = y1 + x1;

		if ((pattern >> (bit & 31)) & 1)
			put(x1, y, color, table);

		bit++;

		for (int x = x1 + 1; x <= x2; x++) {
			if (err < 0) {
				err += 2 * dy;
			} else {
				y += step;
				err += 2 * (dy - dx);
			}

			if ((pattern >> (bit & 31)) & 1)
				put(x, y, color, table);

			bit++;
		}
	}

	_drawn++;
}

// vrtGetCmp (1000EDA0): the head has the area of the context, the key 0 and the raw magic
void Vrt::getCmp(Common::Array<byte> &frame) const {
	const int w = _surface.w;
	const int h = _surface.h;

	frame.resize(16 + w * h);
	WRITE_LE_INT16(&frame[0], _area.left);
	WRITE_LE_INT16(&frame[2], _area.top);
	WRITE_LE_INT16(&frame[4], _area.right - 1);
	WRITE_LE_INT16(&frame[6], _area.bottom - 1);
	WRITE_LE_UINT32(&frame[8], 0);
	WRITE_LE_UINT32(&frame[12], 0x01F0CDAB);

	for (int y = 0; y < h; y++)
		memcpy(&frame[16 + w * y], _surface.getBasePtr(0, y), w);
}

Common::Rect Vrt::copyToScreen(const Graphics::ManagedSurface &source, const Common::Rect &part, Graphics::ManagedSurface &screen) const {
	const Common::Rect target = part.findIntersectingRect(screen.getBounds());

	if (target.isEmpty())
		return Common::Rect();

	for (int y = target.top; y < target.bottom; y++)
		memcpy(screen.getBasePtr(target.left, y), source.getBasePtr(target.left - _area.left, y - _area.top), target.width());

	return target;
}

// vrtFlush (the software mode of the DLL): a single buffered picture shows what is in it
Common::Rect Vrt::flush(Graphics::ManagedSurface &screen) {
	if (!_drawn)
		return Common::Rect();

	const Common::Rect changed = copyToScreen(_surface, _area, screen);

	if (_hasCompare)
		_shown.copyFrom(_surface);

	_drawn = 0;

	return changed;
}

// vrtRedrawRect (1000A630): the rectangle is sent again; the compare buffer is the last flush
Common::Rect Vrt::redrawRect(int x1, int y1, int x2, int y2, Graphics::ManagedSurface &screen) {
	x1 = MAX<int>(x1, _area.left);
	x2 = MIN<int>(x2, _area.right - 1);
	y1 = MAX<int>(y1, _area.top);
	y2 = MIN<int>(y2, _area.bottom - 1);

	if (x1 > x2 || y1 > y2)
		return Common::Rect();

	// the windowed mode sends whole groups of 4 columns
	x1 &= ~3;
	x2 |= 3;

	return copyToScreen(_hasCompare ? _shown : _surface, Common::Rect(x1, y1, x2 + 1, y2 + 1).findIntersectingRect(_area), screen);
}

// vrtTextOut: a glyph is a run length DIB of the font (first word the offset, second the advance)
Common::Rect Vrt::textOut(const Common::Array<byte> &font, const char *text, int len, int x, int y) {
	if (_clip.isEmpty() || font.size() < 32)
		return Common::Rect();

	Common::Rect visible = _clip.findIntersectingRect(_area);

	visible.translate(-_area.left, -_area.top);

	Graphics::ManagedSurface part(_surface, visible);
	const int fontWidth = READ_LE_UINT32(&font[8]);
	const int fontHeight = READ_LE_UINT32(&font[12]);
	const int left = _clip.left - _area.left;
	const int top = _clip.top - _area.top;
	int penX = _originX + x - _area.left - left;
	const int penY = _originY + y - _area.top - top;
	Common::Rect changed;

	for (int i = 0; i < len; i++) {
		const uint32 pos = 32 + 8 * static_cast<byte>(text[i]);

		if (pos + 8 > font.size())
			break;

		const uint32 offset = READ_LE_UINT32(&font[pos]);
		const uint32 advance = READ_LE_UINT32(&font[pos + 4]);

		if (offset < font.size()) {
			Dib16 glyph;

			glyph._x = penX;
			glyph._y = penY;
			glyph._width = fontWidth;
			glyph._height = fontHeight;
			glyph._data = font.data() + offset;
			glyph._size = font.size() - offset;
			glyph._type = MKTAG('R', 'B', 0, 0);

			const Common::Rect drawn = vrtPutDib8(part, glyph, -1);

			if (!drawn.isEmpty())
				changed.extend(drawn);
		}

		penX += advance;
	}

	if (changed.isEmpty())
		return changed;

	_drawn++;
	changed.translate(left + _area.left, top + _area.top);

	return changed;
}

// ---- the functions without a context ----

// ngiGetNgbPixel (1000F7F0): palette index; key | 0x80000000 outside the frame, in a gap, on a key
uint32 ngiGetNgbPixel(const Ngb &ngb, int x, int y) {
	const uint32 none = ngb._key | 0x80000000;
	int dx = x - ngb._x0;
	const int dy = y - ngb._y0;
	const int w = ngb.width();
	const int h = ngb.height();

	if (dx < 0 || dx >= w || dy < 0 || dy >= h)
		return none;

	const uint32 size = ngb._data.size();
	const byte *data = ngb._data.data();

	// the 565 frames of the 2002 Ngi32.dll: the word of the pixel
	if (ngb._is565) {
		const uint32 offset = 16 + 2 * (dx + static_cast<uint32>(dy) * w);

		return offset + 2 <= size ? READ_LE_UINT16(&data[offset]) : none;
	}

	if (ngb._raw) {
		const uint32 offset = 16 + dx + static_cast<uint32>(dy) * w;

		if (offset >= size)
			return none;

		const byte value = data[offset];

		return value != ngb._key ? value : none;
	}

	if (16 + 4 * static_cast<uint32>(dy) + 4 > size)
		return none;

	uint32 p = READ_LE_UINT32(&data[16 + 4 * dy]);

	for (;;) {
		if (p + 4 > size)
			return none;

		const uint32 header = READ_LE_UINT32(&data[p]);

		if (header & 0x8000)
			return none;

		const int d = dx - static_cast<int>(header & 0xFFFF);

		if (d < 0)
			return none;

		const int count = header >> 16;

		if (d < count) {
			if (p + 4 + d >= size)
				return none;

			return data[p + 4 + d];
		}

		p += 4 + count;
		dx = d - count;
	}
}

// ngiGetSinCos (10027520): fsincos, the results are stored as float32
void ngiGetSinCos(double angle, float out[2]) {
	out[0] = static_cast<float>(sin(angle));
	out[1] = static_cast<float>(cos(angle));
}

// ngiFixedMemMaxBlock (1000B830): the free physical memory; the host does not tell, so a constant
uint32 ngiFixedMemMaxBlock() {
	return 0x10000000;
}

// ngiStrLength (the import 38): the advance of a glyph is the second dword of its entry at +32
int ngiStrLength(const Common::Array<byte> &font, const char *text, int len) {
	int sum = 0;

	for (int i = 0; i < len; i++) {
		const uint32 pos = 36 + 8 * static_cast<byte>(text[i]);

		// auto-accepted crash guard: a font that ends inside the table
		if (pos + 4 > font.size())
			break;

		sum += READ_LE_UINT32(&font[pos]);
	}

	return sum;
}

// ngiProcessError (100035F0), text path: strcpy into 512 bytes (auto-accepted crash guard: clipped)
Common::String ngiProcessErrorText(const char *text) {
	Common::String result(text ? text : "");

	if (result.size() > 511)
		result = result.substr(0, 511);

	return result;
}

// ngiProcessError (100035F0): the message box and exit(4) of the DLL end in error()
void ngiProcessError(const char *text) {
	error("Nikita Game Interface Error: %s", ngiProcessErrorText(text).c_str());
}

} // End of namespace NGI
