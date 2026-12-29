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
#include "director/quad.h"
#include "director/lingo/lingo-values.h"

namespace Director {

// The source pixels which make one row or column
struct ImageSpan {
	int start;
	int count;
};

typedef Common::Array<ImageSpan> ImageSpans;

class ImageCopier : public QuadPainter {
public:
	ImageCopier(ImageObject &dst, const ImageObject &src, const ImageCopyOptions &options);

	void copyRect(const int *dstRect, const int *srcRect);
	void copyQuad(const double *quad, const int *srcRect);

private:
	byte combine(byte s, byte d, byte fore, byte back) const;
	uint32 combineColors(uint32 s, uint32 d) const;
	bool useIndexes(bool isAveraging) const;
	void setup(bool isAveraging);
	void setupDither(int left, int right);

	uint32 getColor(const ImageObject &image, int x, int y) const;
	uint32 getSourceIndex(const ImageSpan &column, int y);
	uint32 getSourceColor(const ImageSpan &column, int y);
	uint32 getSourceColor(const ImageSpan &column, const ImageSpan &row);
	uint32 getMask(const ImageSpan &column, int y) const;
	uint32 findIndex(uint32 color);
	void store(int x, int y, uint32 color);
	void drawPixel(int x, int y, const ImageSpan &column, const ImageSpan &row);
	void drawQuadPixel(int x, int y, int srcX, int srcY) override;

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
	byte _palette[256 * 3];			// Of the destination, when it is dithered
	Common::ScopedPtr<ColorDither> _dither;
	int _ditherLeft = 0;
};

// The last table is kept, as it takes a while to make one
static const byte *getInverseTable(const ImageObject &image, byte *palette) {
	const int size = 1 << image.getDepth();
	for (int i = 0; i < size; i++) {
		const uint32 color = image.getPaletteColor(i);
		palette[i * 3] = color >> 16;
		palette[i * 3 + 1] = color >> 8;
		palette[i * 3 + 2] = color;
	}

	return g_director->_imageInverseTable.update(palette, size);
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
	case kInkTypeDarken:
		return tintColor((InkType)_ink, s, fore, back);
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
	if (_options.isDithered && !_src.hasSamePalette(_dst))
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

void ImageCopier::setupDither(int left, int right) {
	if (!_options.isDithered || !(_dst.getDepth() == 8 || (_dst.getDepth() == 16 && _src.getDepth() != 16)))
		return;
	if (_dst.isIndexed())
		_indexes = getInverseTable(_dst, _palette);
	_dither.reset(new ColorDither(right - left, _indexes, _palette));
	_ditherLeft = left;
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
		_indexes = getInverseTable(_dst, _palette);
	return _indexes[r << 10 | g << 5 | b];
}

void ImageCopier::store(int x, int y, uint32 color) {
	if (_dither)
		_dst.storePixel(x, y, _dither->convert(x - _ditherLeft, color));
	else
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
	} else if (_dither) {
		// The hidden pixels pass on their error as well, with a soft mask that of what is there
		if (_options.mask->getDepth() == 1)
			_dither->convert(x - _ditherLeft, color);
		else
			store(x, y, old);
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

	setupDither(clipped[0], clipped[2]);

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
	setupDither(0, _dst.getSurface().w);

	drawQuad(quad, src, _dst.getSurface().w, _dst.getSurface().h, _options.useFastQuads);
}

void ImageCopier::drawQuadPixel(int x, int y, int srcX, int srcY) {
	drawPixel(x, y, { srcX, 1 }, { srcY, 1 });
}

void ImageObject::copyPixels(const ImageObject &src, const int *dstRect, const int *srcRect, const ImageCopyOptions &options) {
	if (options.blend) {
		// Newer versions copy overlapping areas correctly: D11 with inks and blends in 32 bits,
		// D12 also without them in all depths
		const int version = g_director->getVersion();
		const bool isPlain = options.ink == kInkTypeCopy && options.blend == 256;
		if (&src.getSurface() == &getSurface() && (isPlain ? version >= 1200 : version >= 1100 && _depth == 32))
			ImageCopier(*this, ImageObject(src), options).copyRect(dstRect, srcRect);
		else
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
