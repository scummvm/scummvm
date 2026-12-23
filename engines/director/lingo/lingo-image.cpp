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

#include "director/director.h"
#include "director/lingo/lingo-values.h"

namespace Director {

// The source pixels which make one row or column
struct ImageSpan {
	int start;
	int count;
};

typedef Common::Array<ImageSpan> ImageSpans;

class ImageCopier {
public:
	ImageCopier(ImageObject &dst, const ImageObject &src, const ImageCopyOptions &options);

	void copyRect(const int *dstRect, const int *srcRect);
	void copyQuad(const double *quad, const int *srcRect);

private:
	byte combine(byte s, byte d, byte fore, byte back) const;
	uint32 combineColors(uint32 s, uint32 d) const;
	bool useIndexes(bool isAveraging) const;
	void setup(bool isAveraging);

	uint32 getColor(const ImageObject &image, int x, int y) const;
	uint32 getSourceIndex(const ImageSpan &column, int y);
	uint32 getSourceColor(const ImageSpan &column, int y);
	uint32 getSourceColor(const ImageSpan &column, const ImageSpan &row);
	uint32 getMask(const ImageSpan &column, int y) const;
	uint32 findIndex(uint32 color);
	void store(int x, int y, uint32 color);
	void drawPixel(int x, int y, const ImageSpan &column, const ImageSpan &row);
	void drawAffineQuad(const double *quad, const int *srcRect);
	void drawPerspectiveQuad(const double *quad, const int *srcRect);

	ImageObject &_dst;
	const ImageObject &_src;
	const ImageCopyOptions &_options;
	int _ink;
	bool _isTransparent;		// Pixels with the background color are left out
	bool _hasColors = false;
	bool _useIndexes = false;	// Inks combine palette indexes instead of colors
	bool _averageColumns = false;
	bool _averageRows = false;
	bool _shrinkColumns = false;
	uint32 _fore, _back;		// Indexes or colors
	uint32 _transparent;
	const byte *_indexes = nullptr;
};

// The palette indexes for colors with 5 bits per component. Boxes around the colors
// of the palette grow in turn until they meet others, so it is not always the
// nearest color. The last table is kept, as it takes a while to make one.
static const byte *getInverseTable(const ImageObject &image) {
	static byte table[1 << 15];
	static uint32 palette[256];
	static int paletteSize = 0;

	const int size = 1 << image.getDepth();
	// The one which comes first has an advantage. Windows has the palette the other way around.
	const bool isReversed = g_director->getPlatform() == Common::kPlatformWindows;
	bool isSame = size == paletteSize;
	for (int i = 0; i < size; i++) {
		const uint32 color = image.getPaletteColor(i);
		isSame = isSame && palette[i] == color;
		palette[i] = color;
	}
	if (isSame)
		return table;
	paletteSize = size;

	struct Box {
		int low[3], high[3];
		bool isLowActive[3], isHighActive[3];
	};
	Common::Array<Box> boxes(size);
	Common::Array<bool> isUsed(ARRAYSIZE(table), false);
	auto paint = [&](const int *low, const int *high, byte index) {
		bool isPainted = false;
		for (int r = low[0]; r <= high[0]; r++) {
			for (int g = low[1]; g <= high[1]; g++) {
				for (int b = low[2]; b <= high[2]; b++) {
					const int pos = r << 10 | g << 5 | b;
					if (!isUsed[pos]) {
						isUsed[pos] = isPainted = true;
						table[pos] = index;
					}
				}
			}
		}
		return isPainted;
	};

	for (int i = 0; i < size; i++) {
		const byte index = isReversed ? size - 1 - i : i;
		Box &box = boxes[i];
		for (int axis = 0; axis < 3; axis++) {
			box.low[axis] = box.high[axis] = palette[index] >> (19 - axis * 8) & 31;
			box.isLowActive[axis] = box.isHighActive[axis] = true;
		}
		paint(box.low, box.high, index);
	}

	for (bool isActive = true; isActive;) {
		isActive = false;
		for (int i = 0; i < size; i++) {
			const byte index = isReversed ? size - 1 - i : i;
			Box &box = boxes[i];
			for (int axis = 0; axis < 3; axis++) {
				box.isLowActive[axis] = box.isLowActive[axis] && box.low[axis] > 0;
				box.isHighActive[axis] = box.isHighActive[axis] && box.high[axis] < 31;
				box.low[axis] -= box.isLowActive[axis];
				box.high[axis] += box.isHighActive[axis];
			}
			for (int axis = 0; axis < 3; axis++) {
				// Only the sides are new
				int side[3] = { box.high[0], box.high[1], box.high[2] };
				side[axis] = box.low[axis];
				box.isLowActive[axis] = box.isLowActive[axis] && paint(box.low, side, index);
				memcpy(side, box.low, sizeof(side));
				side[axis] = box.high[axis];
				box.isHighActive[axis] = box.isHighActive[axis] && paint(side, box.high, index);
				isActive = isActive || box.isLowActive[axis] || box.isHighActive[axis];
			}
		}
	}

	table[0] = size - 1;
	table[ARRAYSIZE(table) - 1] = 0;
	return table;
}

static inline byte component(uint32 color, int shift) {
	return color >> shift & 0xff;
}

// Before it is cut to 5 bits
static uint32 roundColor(uint32 color) {
	uint32 result = 0;
	for (int shift = 0; shift < 24; shift += 8)
		result |= MIN(component(color, shift) + 4, 255) << shift;
	return result;
}

static void addColor(uint *sums, uint32 color) {
	for (int i = 0; i < 4; i++)
		sums[i] += component(color, i * 8);
}

static uint32 divideColor(const uint *sums, int count) {
	return sums[3] / count << 24 | sums[2] / count << 16 | sums[1] / count << 8 | sums[0] / count;
}

ImageCopier::ImageCopier(ImageObject &dst, const ImageObject &src, const ImageCopyOptions &options) :
		_dst(dst), _src(src), _options(options), _ink(options.ink), _fore(options.foreColor), _back(options.backColor), _transparent(options.backColor) {
	_isTransparent = _ink == kInkTypeBackgndTrans;
	if (_ink == kInkTypeMatte || _ink == kInkTypeMask || _ink == kInkTypeBlend)
		_ink = kInkTypeCopy;
	// The blend replaces the ink
	if (_options.blend < 256)
		_ink = kInkTypeBlend;

	const bool hasFore = (_fore & 0xffffff) != 0, hasBack = (_back & 0xffffff) != 0xffffff;
	switch (_ink) {
	case kInkTypeCopy:
	case kInkTypeNotCopy:
	case kInkTypeBlend:
		_hasColors = hasFore || (hasBack && !_isTransparent);
		break;
	case kInkTypeTransparent:
	case kInkTypeNotTrans:
	case kInkTypeBackgndTrans:
		_hasColors = hasFore;
		break;
	case kInkTypeGhost:
	case kInkTypeNotGhost:
		_hasColors = hasBack;
		break;
	default:
		break;
	}
}

// Returns false if nothing is left
static bool clipRect(int *rect, int width, int height) {
	rect[0] = MAX(rect[0], 0);
	rect[1] = MAX(rect[1], 0);
	rect[2] = MIN(rect[2], width);
	rect[3] = MIN(rect[3], height);
	return rect[0] < rect[2] && rect[1] < rect[3];
}

static uint32 mix(byte old, byte color, uint alpha) {
	if (alpha == 0)
		return old;
	return (old * (255 - alpha) + color * alpha) >> 8;
}

// For one component of the colors
byte ImageCopier::combine(byte s, byte d, byte fore, byte back) const {
	if (_hasColors) {
		switch (_ink) {
		case kInkTypeTransparent:
			return (~s & fore) | (d & s);
		case kInkTypeNotTrans:
			return (s & fore) | (d & ~s);
		case kInkTypeGhost:
			return (s | back) & (d | ~s);
		case kInkTypeNotGhost:
			return (~s | back) & (d | s);
		case kInkTypeNotCopy:
			return (~s | fore) & (s | back);
		default:
			s = (s | fore) & (~s | back);
			break;
		}
	}

	switch (_ink) {
	case kInkTypeTransparent:
		return d & s;
	case kInkTypeReverse:
		return d ^ ~s;
	case kInkTypeGhost:
		return d | ~s;
	case kInkTypeNotCopy:
		return ~s;
	case kInkTypeNotTrans:
		return d & ~s;
	case kInkTypeNotReverse:
		return d ^ s;
	case kInkTypeNotGhost:
		return d | s;
	case kInkTypeBlend:
		return ((256 - _options.blend) * d + _options.blend * s) >> 8;
	case kInkTypeAddPin:
		return MIN(d + s, 255);
	case kInkTypeAdd:
		return d + s;
	case kInkTypeSubPin:
		return MAX(d - s, 0);
	case kInkTypeSub:
		return d - s;
	case kInkTypeLight:
		return MAX(d, s);
	case kInkTypeDark:
		return MIN(d, s);
	case kInkTypeLighten:
	case kInkTypeDarken: {
		const int scale = back == 255 ? 256 : back;
		return MIN((s * scale >> 8) + fore + (_ink == kInkTypeLighten ? 256 - scale : 0), 255);
	}
	default:
		return s;
	}
}

// The alpha is the one of the source
uint32 ImageCopier::combineColors(uint32 s, uint32 d) const {
	if (_isTransparent && ((s ^ _transparent) & 0xffffff) == 0)
		return d;
	uint32 result = s & 0xff000000;
	for (int shift = 0; shift < 24; shift += 8)
		result |= combine(component(s, shift), component(d, shift), component(_fore, shift), component(_back, shift)) << shift;
	return result;
}

// Most of the inks work with the indexes if both images have 8 bits, or
// the source has less. There the results depend on it.
bool ImageCopier::useIndexes(bool isAveraging) const {
	if (_dst.getDepth() != 8 || _src.getUseAlpha() || isAveraging || (_options.mask && _options.mask->getDepth() > 1))
		return false;
	switch (_ink) {
	case kInkTypeCopy:
		return !_hasColors || _src.getDepth() == 1;
	case kInkTypeBlend:
		return _isTransparent && !_hasColors;
	case kInkTypeTransparent:
	case kInkTypeReverse:
	case kInkTypeGhost:
	case kInkTypeNotTrans:
	case kInkTypeNotReverse:
	case kInkTypeNotGhost:
	case kInkTypeBackgndTrans:
		return true;
	default:
		return false;
	}
}

void ImageCopier::setup(bool isAveraging) {
	_useIndexes = useIndexes(isAveraging);
	if (_useIndexes) {
		_fore = _options.foreIndex >= 0 ? _options.foreIndex : findIndex(_fore);
		_back = _options.backIndex >= 0 ? _options.backIndex : findIndex(_back);
		if (_ink == kInkTypeGhost && _hasColors && g_director->getPlatform() == Common::kPlatformWindows)
			_ink = kInkTypeTransparent;	// Director does this only here
	} else if (_src.getDepth() == 16) {
		_transparent = (_back & 0xf8f8f8) | (_back >> 5 & 0x070707);
	}
}

uint32 ImageCopier::getColor(const ImageObject &image, int x, int y) const {
	const uint32 color = image.getColorAt(x, y);
	return image.getDepth() == 16 ? color & 0xffffff : color;	// They have no alpha
}

// If several pixels of a row become one, it is the darkest index or the average color.
// With _useIndexes it is an index of the destination.
uint32 ImageCopier::getSourceIndex(const ImageSpan &column, int y) {
	uint32 result = 0;
	for (int i = 0; i < (_shrinkColumns ? column.count : 1); i++) {
		uint32 pixel = 0;
		_src.getPixel(column.start + i, y, pixel);
		if (_useIndexes && !_src.hasSamePalette(_dst))
			pixel = findIndex(_src.getDepth() < 32 ? getColor(_src, column.start + i, y) : roundColor(getColor(_src, column.start + i, y)));
		result = MAX(result, pixel);
	}
	return result;
}

uint32 ImageCopier::getSourceColor(const ImageSpan &column, int y) {
	if (_src.isIndexed() && (!_averageColumns || _src.getDepth() < 8))
		return _src.getPaletteColor(getSourceIndex(column, y));
	if (!_averageColumns)
		return getColor(_src, column.start, y);

	uint sums[4] = { 0, 0, 0, 0 };
	for (int x = 0; x < column.count; x++)
		addColor(sums, getColor(_src, column.start + x, y));
	return divideColor(sums, column.count);
}

uint32 ImageCopier::getSourceColor(const ImageSpan &column, const ImageSpan &row) {
	if (!_averageRows || row.count == 1)
		return getSourceColor(column, row.start);

	uint sums[4] = { 0, 0, 0, 0 };
	for (int y = 0; y < row.count; y++)
		addColor(sums, getSourceColor(column, row.start + y));
	return divideColor(sums, row.count);
}

// How much of the source is visible, for each component
uint32 ImageCopier::getMask(const ImageSpan &column, int y) const {
	const ImageObject &mask = *_options.mask;
	const int x = column.start - _options.maskOffsetX;
	y -= _options.maskOffsetY;
	const int count = _shrinkColumns && mask.getDepth() > 1 ? column.count : 1;
	if (mask.getDepth() == 16)
		return 0xffffffff;	// Director ignores it
	if (!mask.isIndexed()) {
		uint sums[4] = { 0, 0, 0, 0 };
		for (int i = 0; i < count; i++)
			addColor(sums, mask.getColorAt(x + i, y));
		const uint32 color = divideColor(sums, count) & 0xffffff;
		return color ? ~color & 0xffffff : 0xffffffff;
	}

	uint32 result = 255;
	for (int i = 0; i < count; i++) {
		uint32 pixel = 0;
		mask.getPixel(x + i, y, pixel);
		result = MIN(result, pixel * 255 / ((1 << mask.getDepth()) - 1));
	}
	return result * 0x01010101;
}

uint32 ImageCopier::findIndex(uint32 color) {
	const int r = component(color, 16) >> 3, g = component(color, 8) >> 3, b = component(color, 0) >> 3;
	if (_dst.getDepth() == 1)
		return r + g + b < 47;
	if (!_indexes)
		_indexes = getInverseTable(_dst);
	return _indexes[r << 10 | g << 5 | b];
}

void ImageCopier::store(int x, int y, uint32 color) {
	_dst.storePixel(x, y, _dst.isIndexed() ? findIndex(roundColor(color)) : color);
}

void ImageCopier::drawPixel(int x, int y, const ImageSpan &column, const ImageSpan &row) {
	const uint32 mask = _options.mask ? getMask(column, row.start) : 0xffffffff;

	if (_useIndexes) {
		if (!mask)
			return;
		const uint32 source = getSourceIndex(column, row.start);
		if (_isTransparent && source == _back)
			return;
		uint32 pixel = 0;
		_dst.getPixel(x, y, pixel);
		if (_ink == kInkTypeBlend)
			_dst.storePixel(x, y, findIndex(combineColors(_dst.getPaletteColor(source), _dst.getPaletteColor(pixel))));
		else	// Here black is the largest one
			_dst.storePixel(x, y, (byte)~combine(~source, ~pixel, ~_fore, ~_back));
		return;
	}

	const uint32 old = getColor(_dst, x, y);
	uint32 color = combineColors(getSourceColor(column, row), old);
	if (_src.getUseAlpha()) {
		// The mask is ignored, but with one the colors are always mixed. Not if it has
		// 16 bits.
		const uint alpha = color >> 24;
		if (alpha == 255 || (_dst.getUseAlpha() && (!_options.mask || _options.mask->getDepth() == 16))) {
			store(x, y, color);
		} else if (alpha) {
			uint32 result = 0;
			for (int shift = 0; shift < 32; shift += 8)
				result |= mix(component(old, shift), component(color, shift), alpha) << shift;
			store(x, y, result);
		}
	} else if (mask && _options.mask && (_options.mask->getDepth() == 2 || _options.mask->getDepth() == 4)) {
		// These leave no alpha
		uint32 result = 0;
		for (int shift = 0; shift < 24; shift += 8)
			result |= mix(component(old, shift), component(color, shift), component(mask, shift)) << shift;
		store(x, y, mask == 0xffffffff ? color & 0xffffff : result);
	} else if (!_options.mask || mask == 0xffffffff) {
		store(x, y, color);
	} else if (mask) {
		// Masks with colors do not change the alpha
		uint32 result = _options.mask->isIndexed() ? 0 : old & 0xff000000;
		for (int shift = 0; shift < (_options.mask->isIndexed() ? 32 : 24); shift += 8)
			result |= mix(component(old, shift), component(color, shift), component(mask, shift)) << shift;
		store(x, y, result);
	}
}

// Distributes the source pixels like a line is drawn. The first pixels of the
// destination were clipped.
static ImageSpans getSpans(int start, int end, int count, int srcSize, int dstSize, int clipped) {
	ImageSpans spans(count);
	const int step = srcSize / dstSize, rest = srcSize % dstSize;
	const bool isStretched = end - start != count;
	int error = clipped * rest % dstSize;
	for (int i = 0, pos = start; i < count; i++) {
		int size = 1;
		if (isStretched) {
			size = step;
			error += rest;
			if (error >= dstSize) {
				error -= dstSize;
				size++;
			}
		}
		spans[i].start = MIN(pos, end - 1);
		spans[i].count = CLIP(size, 1, end - spans[i].start);
		pos += size;
	}
	return spans;
}

void ImageCopier::copyRect(const int *dstRect, const int *srcRect) {
	int src[4], dst[4], clipped[4];
	for (int i = 0; i < 4; i++) {
		src[i] = srcRect[i];
		dst[i] = dstRect[i];
	}
	const int64 srcSize[2] = { (int64)src[2] - src[0], (int64)src[3] - src[1] }, dstSize[2] = { (int64)dst[2] - dst[0], (int64)dst[3] - dst[1] };
	if (srcSize[0] <= 0 || srcSize[1] <= 0 || dstSize[0] <= 0 || dstSize[1] <= 0)
		return;

	if (!clipRect(src, _src.getSurface().w, _src.getSurface().h))
		return;
	if (_options.mask) {
		src[0] = MAX(src[0], _options.maskOffsetX);
		src[1] = MAX(src[1], _options.maskOffsetY);
		src[2] = MIN(src[2], _options.maskOffsetX + _options.mask->getSurface().w);
		src[3] = MIN(src[3], _options.maskOffsetY + _options.mask->getSurface().h);
		if (src[0] >= src[2] || src[1] >= src[3])
			return;
	}

	// Each clipping makes the other rectangle smaller, too
	for (int i = 0; i < 2; i++) {
		dst[i] += (src[i] - srcRect[i]) * dstSize[i] / srcSize[i];
		dst[i + 2] -= (srcRect[i + 2] - src[i + 2]) * dstSize[i] / srcSize[i];
		if (dst[i] >= dst[i + 2])
			return;
	}
	const int fullSrc[2] = { src[2] - src[0], src[3] - src[1] }, fullDst[2] = { dst[2] - dst[0], dst[3] - dst[1] };
	for (int i = 0; i < 4; i++)
		clipped[i] = dst[i];
	if (!clipRect(clipped, _dst.getSurface().w, _dst.getSurface().h))
		return;
	for (int i = 0; i < 2; i++) {
		src[i] += (clipped[i] - dst[i]) * srcSize[i] / dstSize[i];
		src[i + 2] -= (dst[i + 2] - clipped[i + 2]) * srcSize[i] / dstSize[i];
		if (src[i] >= src[i + 2])
			return;
	}

	// When it gets smaller the pixels are averaged, except for these
	const bool isSharp = _isTransparent || _options.mask;
	_shrinkColumns = fullSrc[0] > fullDst[0];
	_averageRows = fullSrc[1] > fullDst[1] && !isSharp;
	_averageColumns = _shrinkColumns && !(fullSrc[1] > fullDst[1] && isSharp);
	setup(_averageRows);

	const ImageSpans columns = getSpans(src[0], src[2], clipped[2] - clipped[0], fullSrc[0], fullDst[0], clipped[0] - dst[0]);
	const ImageSpans rows = getSpans(src[1], src[3], clipped[3] - clipped[1], fullSrc[1], fullDst[1], clipped[1] - dst[1]);
	// shortcut: an overlapping area is copied from the already changed pixels, one by one. Director does it in
	// blocks which depend on the depth, the ink and the processor. Change it if a movie depends on them.
	for (uint y = 0; y < rows.size(); y++)
		for (uint x = 0; x < columns.size(); x++)
			drawPixel(clipped[0] + x, clipped[1] + y, columns[x], rows[y]);
}

// The corners are the ones for left top, right top, right bottom and left bottom
void ImageCopier::copyQuad(const double *quad, const int *srcRect) {
	int src[4];
	for (int i = 0; i < 4; i++)
		src[i] = srcRect[i];
	if (!clipRect(src, _src.getSurface().w, _src.getSurface().h))
		return;
	if (_options.mask) {
		src[0] = MAX(src[0], _options.maskOffsetX);
		src[1] = MAX(src[1], _options.maskOffsetY);
		src[2] = MIN(src[2], _options.maskOffsetX + _options.mask->getSurface().w);
		src[3] = MIN(src[3], _options.maskOffsetY + _options.mask->getSurface().h);
		if (src[0] >= src[2] || src[1] >= src[3])
			return;
	}
	setup(false);

	double corners[8], lengths[4];
	for (int i = 0; i < 8; i++)
		corners[i] = CLIP(quad[i], -32000.0, 32000.0);
	for (int i = 0; i < 4; i++) {
		const int next = (i + 1) % 4 * 2;
		lengths[i] = (corners[next] - corners[i * 2]) * (corners[next] - corners[i * 2]) + (corners[next + 1] - corners[i * 2 + 1]) * (corners[next + 1] - corners[i * 2 + 1]);
	}
	// If the opposite sides have about the same length
	if (_options.useFastQuads || (lengths[0] * 0.95 <= lengths[2] && lengths[0] * 1.05 >= lengths[2] && lengths[1] * 0.95 <= lengths[3] && lengths[1] * 1.05 >= lengths[3]))
		drawAffineQuad(corners, src);
	else
		drawPerspectiveQuad(corners, src);
}

// One side of a quad in a row
struct QuadEdge {
	double x;
	int64 srcX, srcY;		// 16.16 fixed point
	int64 stepX, stepY;		// To the next row
	bool isRight, isBottom;	// Where it begins in the source
};

// The positions in the source are for the top of the row, so they are moved by
// half a step if they would be outside
void ImageCopier::drawAffineQuad(const double *quad, const int *srcRect) {
	int corners[8], top = INT_MAX, bottom = INT_MIN;
	for (int i = 0; i < 8; i++)
		corners[i] = (int)floor(quad[i] + 0.5);
	for (int i = 1; i < 8; i += 2) {
		top = MIN(top, corners[i]);
		bottom = MAX(bottom, corners[i]);
	}

	for (int y = MAX(top, 0); y < MIN<int>(bottom, _dst.getSurface().h); y++) {
		QuadEdge edges[2];
		int count = 0;
		for (int i = 0; i < 4 && count < 2; i++) {
			// Edges begin at the top
			int from = i, to = (i + 1) % 4;
			if (corners[from * 2 + 1] > corners[to * 2 + 1])
				SWAP(from, to);
			const int y1 = corners[from * 2 + 1], y2 = corners[to * 2 + 1];
			if (y < y1 || y >= y2)
				continue;
			QuadEdge &edge = edges[count++];
			edge.x = ceil(corners[from * 2] + (double)(corners[to * 2] - corners[from * 2]) * (y - y1) / (y2 - y1));
			edge.isRight = from == 1 || from == 2;
			edge.isBottom = from >= 2;
			const int64 srcX1 = srcRect[edge.isRight ? 2 : 0] * 65536, srcX2 = srcRect[to == 1 || to == 2 ? 2 : 0] * 65536;
			const int64 srcY1 = srcRect[edge.isBottom ? 3 : 1] * 65536, srcY2 = srcRect[to >= 2 ? 3 : 1] * 65536;
			edge.stepX = (srcX2 - srcX1) / (y2 - y1);
			edge.stepY = (srcY2 - srcY1) / (y2 - y1);
			edge.srcX = srcX1 + edge.stepX * (y - y1);
			edge.srcY = srcY1 + edge.stepY * (y - y1);
		}
		if (count < 2)
			continue;

		const QuadEdge &left = edges[edges[0].x < edges[1].x ? 0 : 1], &right = edges[edges[0].x < edges[1].x ? 1 : 0];
		const int x1 = (int)left.x, x2 = (int)right.x;
		if (x1 == x2)
			continue;
		const int64 stepX = (right.srcX - left.srcX) / (x2 - x1), stepY = (right.srcY - left.srcY) / (x2 - x1);
		int64 srcX = left.srcX + stepX / 2, srcY = left.srcY + stepY / 2;
		if (left.isRight && !stepX)
			srcX += left.stepX ? left.stepX / 2 : -0x8000;
		if (left.isBottom && !stepY)
			srcY += left.stepY ? left.stepY / 2 : -0x8000;

		for (int x = MAX(x1, 0); x < MIN<int>(x2, _dst.getSurface().w); x++) {
			const ImageSpan column = { CLIP<int>((srcX + stepX * (x - x1)) >> 16, srcRect[0], srcRect[2] - 1), 1 };
			const ImageSpan row = { CLIP<int>((srcY + stepY * (x - x1)) >> 16, srcRect[1], srcRect[3] - 1), 1 };
			drawPixel(x, y, column, row);
		}
	}
}

// The position in the unit square for a point of the quad, which is a bilinear mapping
static void mapToSquare(const double *q, double x, double y, double &u, double &v) {
	const double ax = q[0] - q[2] - q[6] + q[4], ay = q[1] - q[3] - q[7] + q[5];
	const double bx = q[2] - q[0], by = q[3] - q[1], cx = q[6] - q[0], cy = q[7] - q[1];
	const double dx = q[0] - x, dy = q[1] - y;

	// (a * u + c) * v + b * u + d = 0
	const double a = ax * by - bx * ay, b = ax * dy - dx * ay + cx * by - bx * cy, c = cx * dy - dx * cy;
	if (fabs(a) > 0.000005) {
		const double root = sqrt(MAX(b * b - 4 * a * c, 0.0));
		const double u1 = (-b - root) / (2 * a), u2 = (-b + root) / (2 * a);
		u = fabs(u1 - 0.5) <= fabs(u2 - 0.5) ? u1 : u2;
	} else {
		u = b != 0 ? -c / b : 0;
	}
	const double divX = ax * u + cx, divY = ay * u + cy;
	if (fabs(divX) > fabs(divY))
		v = -(bx * u + dx) / divX;
	else
		v = divY != 0 ? -(by * u + dy) / divY : 0;
}

void ImageCopier::drawPerspectiveQuad(const double *quad, const int *srcRect) {
	static const int kStep = 16;	// The positions between are interpolated
	double top = quad[1], bottom = quad[1];
	for (int i = 3; i < 8; i += 2) {
		top = MIN(top, quad[i]);
		bottom = MAX(bottom, quad[i]);
	}
	const int width = srcRect[2] - srcRect[0], height = srcRect[3] - srcRect[1];

	for (int y = MAX((int)top, 0); y < MIN<int>((int)ceil(bottom), _dst.getSurface().h); y++) {
		double left = 32001, right = -32001;
		for (int i = 0; i < 4; i++) {
			int from = i * 2, to = (i + 1) % 4 * 2;
			if (quad[from + 1] > quad[to + 1])
				SWAP(from, to);
			const double y1 = quad[from + 1], y2 = quad[to + 1];
			if (y1 == y2 || y < (int)y1 || y >= (int)ceil(y2))
				continue;
			const double x = quad[from] + (quad[to] - quad[from]) * CLIP((y - y1) / (y2 - y1), 0.0, 1.0);
			left = MIN(left, x);
			right = MAX(right, x);
		}
		const int x1 = (int)left, x2 = (int)(right + 0.99);

		double from[2], to[2];
		int start = 0, count = 0;
		for (int x = x1; x < MIN<int>(x2, _dst.getSurface().w); x++) {
			if (x - x1 == start + count || x == x1) {
				start = x - x1;
				count = MIN(kStep, x2 - x);
				// The last pixel is the one at the edge
				const bool isLast = x + count == x2;
				mapToSquare(quad, left + start, y, from[0], from[1]);
				mapToSquare(quad, isLast ? right : left + start + count, y, to[0], to[1]);
				from[0] = CLIP(from[0] * width, 0.0, width - 0.1);
				from[1] = CLIP(from[1] * height, 0.0, height - 0.1);
				to[0] = CLIP(to[0] * width, 0.1, width - 0.1);
				to[1] = CLIP(to[1] * height, 0.1, height - 0.1);
				if (isLast && count > 1)
					count--;
			}
			if (x < 0)
				continue;
			const double t = count ? (double)(x - x1 - start) / count : 0;
			const ImageSpan column = { srcRect[0] + (int)(from[0] + (to[0] - from[0]) * t), 1 };
			const ImageSpan row = { srcRect[1] + (int)(from[1] + (to[1] - from[1]) * t), 1 };
			drawPixel(x, y, column, row);
		}
	}
}

void ImageObject::copyPixels(const ImageObject &src, const int *dstRect, const int *srcRect, const ImageCopyOptions &options) {
	if (options.blend) {
		ImageCopier(*this, src, options).copyRect(dstRect, srcRect);
		setModified();
	}
}

void ImageObject::copyPixels(const ImageObject &src, const double *dstQuad, const int *srcRect, const ImageCopyOptions &options) {
	if (options.blend) {
		ImageCopier(*this, src, options).copyQuad(dstQuad, srcRect);
		setModified();
	}
}

} // End of namespace Director
