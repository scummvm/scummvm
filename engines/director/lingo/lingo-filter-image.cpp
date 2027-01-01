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
#include "director/lingo/lingo-filter.h"
#include "director/lingo/lingo-matrix.h"

namespace Director {

// The filters of Director work on bitmaps with the last line first. Everything here
// counts the lines from there.

// Largest side of the mask of a shadow or bevel
static const int kMaxMaskSize = 2880;

static uint32 multiply255(uint32 value, uint32 alpha) {
	const uint32 product = value * alpha + 127;
	return (product + (product >> 8) + 1) >> 8;
}

static uint32 scaleAlpha(uint32 argb, uint32 alpha) {
	if (alpha == 0)
		return 0;
	return alpha == 255 ? argb : (argb & 0xffffff) | multiply255(argb >> 24, alpha) << 24;
}

// The color over the destination, for an opaque one
static uint32 blendOver(uint32 dst, uint32 src) {
	const uint32 alpha = src >> 24;
	const uint32 rest = 256 - (alpha << 8) / 255;
	uint32 result = 0;
	for (int shift = 0; shift < 32; shift += 8) {
		const uint32 color = shift == 24 ? alpha : multiply255(src >> shift & 0xff, alpha);
		result |= MIN<uint32>(255, color + (rest * (dst >> shift & 0xff) >> 8)) << shift;
	}

	return result;
}

static uint32 weighColor(uint32 color, uint32 weight) {
	uint32 product = color * weight;
	if ((product & 0xff) > 0x7f && (product & 0xff00) != 0xff00)
		product += 256;
	return product >> 8;
}

// The color over a transparent destination, the alphas are added
static uint32 drawOver(uint32 dst, uint32 src) {
	const uint32 alpha = src >> 24;
	if (!(dst >> 24) || alpha == 255)
		return src;
	if (!alpha)
		return dst;

	const uint32 weight = (alpha << 8) / 255;
	uint32 result = MIN<uint32>(255, alpha + (dst >> 24)) << 24;
	for (int shift = 0; shift < 24; shift += 8) {
		const uint32 sum = weighColor(src >> shift & 0xff, weight) + weighColor(dst >> shift & 0xff, 256 - weight);
		result |= MIN<uint32>(255, sum) << shift;
		if (sum > 255)
			result |= 0x100 << shift;	// The carry gets into the next channel
	}

	return result;
}

// Blurs every step-th byte
static void blurLine(byte *line, int count, int step, double width, int passes, bool isMask, Common::Array<byte> &buffer) {
	width = MIN(MIN(width, 254.0), count * 0.5);
	if (width <= 1)
		return;

	int bits = 1;
	while (bits < 8 && (1 << bits) <= width)
		bits++;

	const int shift = bits == 8 ? 0 : (isMask ? 8 : 7) - bits;
	const int one = 1 << shift;
	const double radius = width * 0.5 - 0.5;
	const int full = (int)radius;
	const int fraction = (int)(one * radius - full * one);
	const int total = one + 2 * (fraction + one * full);
	const uint64 factor = 0x1000000 / total + 1;

	buffer.resize(count);
	auto pixel = [&](int x) { return (int)buffer[CLIP(x, 0, count - 1)]; };
	while (passes--) {
		for (int x = 0; x < count; x++)
			buffer[x] = line[x * step];

		int sum = 0;
		for (int x = -full; x <= full; x++)
			sum += pixel(x);
		for (int x = 0; x < count; x++) {
			line[x * step] = (byte)((factor * (uint)(one * sum + fraction * (pixel(x - full - 1) + pixel(x + full + 1)))) >> 24);
			sum += pixel(x + full + 1) - pixel(x - full);
		}
	}
}

// The alpha of a part of the picture and its surroundings
struct FilterMask {
	FilterMask(const FilterImage &image, int left, int top, int width, int height, bool isInverted) : w(width), h(height), levels(width * height) {
		for (int y = 0; y < h; y++) {
			for (int x = 0; x < w; x++) {
				const int imageX = left + x, imageY = top + y;
				const byte alpha = imageX >= 0 && imageY >= 0 && imageX < image.w && imageY < image.h ? image.at(imageX, imageY) >> 24 : 0;
				levels[y * w + x] = isInverted ? 255 - alpha : alpha;
			}
		}
	}

	void blur(double blurX, double blurY, int quality) {
		Common::Array<byte> buffer;
		for (int y = 0; y < h; y++)
			blurLine(&levels[y * w], w, 1, blurX, quality, true, buffer);
		for (int x = 0; x < w; x++)
			blurLine(&levels[x], h, w, blurY, quality, true, buffer);
	}

	// Between the pixel and its neighbors in the direction of the steps, by fractions of 256
	int sample(int x, int y, int stepX, int stepY, int fractionX, int fractionY) const {
		if (x < 0 || y < 0 || x >= w || y >= h || x + stepX < 0 || y + stepY < 0 || x + stepX >= w || y + stepY >= h)
			return 0;
		const int weight = (256 - fractionX) * (256 - fractionY) / 256;
		const int weightX = fractionX * (256 - fractionY) / 256;
		const int weightY = fractionY * (256 - fractionX) / 256;
		return (weight * at(x, y) + weightX * at(x + stepX, y) + weightY * at(x, y + stepY) +
			(256 - weight - weightX - weightY) * at(x + stepX, y + stepY)) >> 8;
	}

	int at(int x, int y) const { return levels[y * w + x]; }

	int w, h;
	Common::Array<byte> levels;
};

// The distance as full pixels and fractions of 256
void FilterObject::getShift(int &x, int &y, int &fractionX, int &fractionY) const {
	x = y = fractionX = fractionY = 0;
	if (!findProp("angle"))
		return;

	// A right angle can give a little less than 0, which counts as one step in Director 11.5
	const double angle = getInt("angle") * M_PI / 180 + M_PI / 2;
	const double tolerance = g_director->getVersion() < 1150 ? 1e-6 : 0;
	const int fixedX = (int)floor(getInt("distance") * sin(angle) * 256 + tolerance) + 65536;
	const int fixedY = (int)floor(getInt("distance") * -cos(angle) * 256 + tolerance) + 65536;

	x = fixedX / 256 - 256;
	y = fixedY / 256 - 256;
	fractionX = fixedX & 0xff;
	fractionY = fixedY & 0xff;
}

// How far the blur gets out of the picture
void FilterObject::getMargin(int &x, int &y) const {
	static const double factors[] = { 0, 1, 2.1, 2.7, 3.1, 3.5, 3.8, 4, 4.2, 4.4, 4.6 };
	const int quality = getInt("quality");
	const double factor = quality < ARRAYSIZE(factors) ? factors[quality] : quality / 2;
	x = (int)((factor * MAX(1, getInt("blurX")) + 1) * 0.5);
	y = (int)((factor * MAX(1, getInt("blurY")) + 1) * 0.5);
}

static void grow(Common::Rect &rect, int x, int y) {
	rect.left -= x;
	rect.top -= y;
	rect.right += x;
	rect.bottom += y;
}

Common::Rect FilterObject::growRect(const Common::Rect &rect) const {
	Common::Rect result = rect;
	int marginX, marginY, x, y, fractionX, fractionY;
	if (rect.isEmpty() || _type == kFilterAdjustColor || _type == kFilterConvolution || _type == kFilterDisplacement)
		return result;

	getMargin(marginX, marginY);
	if (_type == kFilterBlur) {
		if (getInt("quality"))
			grow(result, marginX, marginY);
		return result;
	}

	getShift(x, y, fractionX, fractionY);
	if (getInt("inner") == 1)
		return result;

	if (_type == kFilterBevel || _type == kFilterGradientBevel) {
		grow(result, marginX + ABS(x), marginY + ABS(y));
	} else {
		result.left += MIN(0, x - marginX);
		result.right += MAX(0, x + marginX);
		result.top -= MAX(0, y + marginY);
		result.bottom -= MIN(0, y - marginY);
	}

	return result;
}

void FilterObject::apply(FilterImage &image, const Common::Rect &rect) const {
	Common::Rect area = growRect(rect);
	area.clip(image.w, image.h);
	if (area.isEmpty())
		return;
	area = Common::Rect(area.left, image.h - area.bottom, area.right, image.h - area.top);

	switch (_type) {
	case kFilterBlur:
		applyBlur(image, area);
		break;
	case kFilterDropShadow:
	case kFilterGlow:
	case kFilterGradientGlow:
		applyShadow(image, area);
		break;
	case kFilterBevel:
	case kFilterGradientBevel:
		applyBevel(image, area);
		break;
	case kFilterAdjustColor:
		applyColorMatrix(image, area);
		break;
	case kFilterConvolution:
		applyConvolution(image, area);
		break;
	case kFilterDisplacement:
		applyDisplacement(image, area);
		break;
	default:
		break;
	}
}

// Only the last step of the first direction multiplies with the alpha, and only the one of
// the second direction divides. A direction with a width of 1 does nothing at all.
void FilterObject::applyBlur(FilterImage &image, const Common::Rect &area) const {
	const int blurX = getInt("blurX"), blurY = getInt("blurY"), quality = getInt("quality");
	if (!quality || (blurX <= 1 && blurY <= 1))
		return;

	const int w = area.width(), h = area.height();
	Common::Array<byte> channels[4], buffer;	// Blue, green, red and alpha
	for (int i = 0; i < 4; i++)
		channels[i].resize(w * h);

	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			const uint32 pixel = image.at(area.left + x, area.top + y);
			const uint32 alpha = pixel >> 24;
			for (int i = 0; i < 4; i++) {
				const uint32 value = pixel >> (i * 8) & 0xff;
				channels[i][y * w + x] = i < 3 && alpha != 255 && MIN<double>(blurX, w * 0.5) > 1 ? value * alpha >> 8 : value;
			}
		}
	}

	for (auto &channel : channels) {
		for (int y = 0; y < h; y++)
			blurLine(&channel[y * w], w, 1, blurX, quality, false, buffer);
		for (int x = 0; x < w; x++)
			blurLine(&channel[x], h, w, blurY, quality, false, buffer);
	}

	const bool isDivided = MIN<double>(blurY, h * 0.5) > 1;
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			const uint32 alpha = channels[3][y * w + x];
			uint32 pixel = alpha << 24;
			for (int i = 0; i < 3; i++) {
				uint32 value = channels[i][y * w + x];
				if (isDivided && alpha && alpha != 255)
					value = MIN<uint32>(255, (value << 8) / alpha);
				pixel |= value << (i * 8);
			}

			image.at(area.left + x, area.top + y) = pixel;
		}
	}
}

// 256 colors, multiplied with their alpha
Common::Array<uint32> FilterObject::getGradient() const {
	Common::Array<uint32> table(256, 0);
	Common::Array<const ColorRatioObject *> stops;
	for (auto &it : get("colorList").u.farr->arr)
		if (it.type == OBJECT)
			if (const ColorRatioObject *stop = dynamic_cast<const ColorRatioObject *>(it.u.obj))
				stops.push_back(stop);
	if (stops.empty())
		return table;

	uint next = 0;
	for (int i = 0; i < 256; i++) {
		while (next < stops.size() && stops[next]->_ratio <= i)
			next++;

		const ColorRatioObject *from = stops[next ? next - 1 : 0], *to = stops[MIN(next, stops.size() - 1)];
		const uint32 colors[2] = { from->_rgb | (uint32)from->_alpha << 24, to->_rgb | (uint32)to->_alpha << 24 };
		const int distance = to->_ratio - from->_ratio;
		uint32 color = 0;
		for (int shift = 0; shift < 32; shift += 8) {
			const int first = colors[0] >> shift & 0xff, last = colors[1] >> shift & 0xff;
			color |= (uint32)(first + (distance > 0 ? (int)floor((last - first) * (i - from->_ratio) / (double)distance) : 0)) << shift;
		}

		const uint32 alpha = color >> 24;
		if (alpha != 255) {
			uint32 multiplied = alpha << 24;
			for (int shift = 0; alpha && shift < 24; shift += 8)
				multiplied |= (color >> shift & 0xff) * (alpha + 1) >> 8 << shift;
			color = multiplied;
		}

		table[i] = color;
	}

	return table;
}

static uint32 drawInside(uint32 pixel, uint32 color, bool isAlone) {
	const uint32 alpha = pixel >> 24;
	if (isAlone)
		return scaleAlpha(color, alpha);
	return alpha == 255 ? blendOver(pixel, color) : scaleAlpha(blendOver(pixel | 0xff000000, color), alpha);
}

// The drop shadow, and the glow, which is one without a distance
void FilterObject::applyShadow(FilterImage &image, const Common::Rect &area) const {
	const bool isGradient = _type == kFilterGradientGlow;
	const int inner = getInt("inner");
	const bool isKnockout = getInt("knockout") != 0;
	const bool isHidden = _type == kFilterDropShadow && getInt("hideObject");
	const double strength = getFloat("strength");
	const uint32 color = isGradient ? 0 : getColor("color");
	const Common::Array<uint32> gradient = isGradient ? getGradient() : Common::Array<uint32>();

	int marginX, marginY, shiftX, shiftY, fractionX, fractionY;
	getMargin(marginX, marginY);
	getShift(shiftX, shiftY, fractionX, fractionY);
	const int w = area.width() + 2 * marginX + 1, h = area.height() + 2 * marginY + 1;
	if (w > kMaxMaskSize || h > kMaxMaskSize)
		return;

	FilterMask mask(image, area.left - shiftX - marginX - 1, area.top - shiftY - marginY - 1, w, h, inner && !isGradient);
	mask.blur(getInt("blurX"), getInt("blurY"), getInt("quality"));

	const FilterImage source = image;
	if (isHidden && isKnockout)
		for (auto &it : image.pixels)
			it = 0;

	for (int y = 0; y < area.height(); y++) {
		for (int x = 0; x < area.width(); x++) {
			const int level = (int)MIN(255.0, mask.sample(x + marginX + 1, y + marginY + 1, -1, -1, fractionX, fractionY) * strength);
			const uint32 pixel = source.at(area.left + x, area.top + y);
			uint32 result = isGradient ? gradient[level] : scaleAlpha(color, level);
			if (isGradient && inner == 2)
				result = isKnockout ? result : drawOver(pixel, result);
			else if (inner)
				result = drawInside(pixel, result, isHidden || isKnockout);
			else if (isKnockout)
				result = scaleAlpha(result, 255 - (pixel >> 24));
			else if (!isHidden)
				result = drawOver(result, pixel);

			image.at(area.left + x, area.top + y) = result;
		}
	}
}

void FilterObject::applyBevel(FilterImage &image, const Common::Rect &area) const {
	const bool isGradient = _type == kFilterGradientBevel;
	const int inner = getInt("inner");
	const bool isKnockout = getInt("knockout") != 0;
	const double strength = getFloat("strength");
	const uint32 highlight = isGradient ? 0 : scaleAlpha(getColor("highlightColor"), getInt("highlightAlpha"));
	const uint32 shadow = isGradient ? 0 : scaleAlpha(getColor("shadowColor"), getInt("shadowAlpha"));
	const Common::Array<uint32> gradient = isGradient ? getGradient() : Common::Array<uint32>();

	int marginX, marginY, shiftX, shiftY, fractionX, fractionY;
	getMargin(marginX, marginY);
	getShift(shiftX, shiftY, fractionX, fractionY);
	const int left = marginX + ABS(shiftX), top = marginY + ABS(shiftY);
	const int w = area.width() + 2 * left + 1, h = area.height() + 2 * top + 1;
	if (w > kMaxMaskSize || h > kMaxMaskSize)
		return;

	FilterMask mask(image, area.left - left, area.top - top, w, h, false);
	mask.blur(getInt("blurX"), getInt("blurY"), getInt("quality"));

	for (int y = 0; y < area.height(); y++) {
		for (int x = 0; x < area.width(); x++) {
			const int difference = mask.sample(left + x + shiftX, top + y + shiftY, 1, 1, fractionX, fractionY) -
				mask.sample(left + x - shiftX, top + y - shiftY, -1, -1, fractionX, fractionY);
			uint32 &pixel = image.at(area.left + x, area.top + y);
			uint32 color;
			if (isGradient)
				color = gradient[CLIP((int)(difference * strength + 256) / 2, 0, 255)];
			else
				color = scaleAlpha(difference >= 0 ? highlight : shadow, (int)MIN(255.0, ABS(difference) * strength));

			if (inner == 1)
				pixel = drawInside(pixel, color, isKnockout);
			else if (inner == 2)
				pixel = isKnockout ? color : drawOver(pixel, color);
			else
				pixel = isKnockout ? scaleAlpha(color, 255 - (pixel >> 24)) : drawOver(color, pixel);
		}
	}
}

// Multiplies with a step, whose missing last row is 0, 0, 0, 0, 1
static void multiplyColorMatrix(double *matrix, const double *step) {
	double result[20];
	for (int row = 0; row < 4; row++) {
		for (int column = 0; column < 5; column++) {
			double sum = column == 4 ? matrix[row * 5 + 4] : 0;
			for (int i = 0; i < 4; i++)
				sum += matrix[row * 5 + i] * step[i * 5 + column];
			result[row * 5 + column] = sum;
		}
	}

	memcpy(matrix, result, sizeof(result));
}

void FilterObject::updateColorMatrix() {
	// By the contrast
	static const float contrasts[] = {
		0, 0.01f, 0.02f, 0.04f, 0.05f, 0.06f, 0.07f, 0.08f, 0.1f, 0.11f, 0.12f, 0.14f, 0.15f, 0.16f, 0.17f, 0.18f, 0.2f, 0.21f, 0.22f, 0.24f,
		0.25f, 0.27f, 0.28f, 0.3f, 0.32f, 0.34f, 0.36f, 0.38f, 0.4f, 0.42f, 0.44f, 0.46f, 0.48f, 0.5f, 0.53f, 0.56f, 0.59f, 0.62f, 0.65f, 0.68f,
		0.71f, 0.74f, 0.77f, 0.8f, 0.83f, 0.86f, 0.89f, 0.92f, 0.95f, 0.98f, 1, 1.06f, 1.12f, 1.18f, 1.24f, 1.3f, 1.36f, 1.42f, 1.48f, 1.54f,
		1.6f, 1.66f, 1.72f, 1.78f, 1.84f, 1.9f, 1.96f, 2, 2.12f, 2.25f, 2.37f, 2.5f, 2.62f, 2.75f, 2.87f, 3, 3.2f, 3.4f, 3.6f, 3.8f,
		4, 4.3f, 4.7f, 4.9f, 5, 5.5f, 6, 6.5f, 6.8f, 7, 7.3f, 7.5f, 7.8f, 8, 8.4f, 8.7f, 9, 9.4f, 9.6f, 9.8f, 10
	};

	for (int i = 0; i < ARRAYSIZE(_colorMatrix); i++)
		_colorMatrix[i] = i % 6 == 0;
	if (_type != kFilterAdjustColor)
		return;

	if (const int hue = getInt("hue")) {
		const double c = cos(hue * M_PI / 180), s = sin(hue * M_PI / 180);
		const double step[20] = {
			0.787 * c - 0.213 * s + 0.213, 0.715 - 0.715 * (s + c), 0.928 * s - 0.072 * c + 0.072, 0, 0,
			0.143 * s - 0.213 * c + 0.213, 0.285 * c + 0.14 * s + 0.715, -0.072 * c - 0.283 * s + 0.072, 0, 0,
			-0.213 * c - 0.787 * s + 0.213, 0.715 * (s + 1) - 0.715 * c, 0.928 * c + 0.072 * (s + 1), 0, 0,
			0, 0, 0, 1, 0
		};

		multiplyColorMatrix(_colorMatrix, step);
	}

	if (const int contrast = getInt("contrast")) {
		const double value = contrast < 0 ? contrast * 1.27 + 127 : (contrasts[contrast] + 1) * 127;
		const double factor = value / 127, offset = (127 - value) * 0.5;
		const double step[20] = {
			factor, 0, 0, 0, offset,
			0, factor, 0, 0, offset,
			0, 0, factor, 0, offset,
			0, 0, 0, 1, 0
		};

		multiplyColorMatrix(_colorMatrix, step);
	}

	if (const int brightness = getInt("brightness")) {
		const double step[20] = {
			1, 0, 0, 0, (double)brightness,
			0, 1, 0, 0, (double)brightness,
			0, 0, 1, 0, (double)brightness,
			0, 0, 0, 1, 0
		};

		multiplyColorMatrix(_colorMatrix, step);
	}

	if (const int saturation = getInt("saturation")) {
		const double factor = 1 + saturation * (saturation > 0 ? 0.03 : 0.01);
		const double r = (1 - factor) * 0.3086, g = (1 - factor) * 0.6094, b = (1 - factor) * 0.082;
		const double step[20] = {
			r + factor, g, b, 0, 0,
			r, g + factor, b, 0, 0,
			r, g, b + factor, 0, 0,
			0, 0, 0, 1, 0
		};

		multiplyColorMatrix(_colorMatrix, step);
	}
}

void FilterObject::applyColorMatrix(FilterImage &image, const Common::Rect &area) const {
	for (int y = area.top; y < area.bottom; y++) {
		for (int x = area.left; x < area.right; x++) {
			uint32 &pixel = image.at(x, y);
			const double source[5] = { (double)(pixel >> 16 & 0xff), (double)(pixel >> 8 & 0xff), (double)(pixel & 0xff), (double)(pixel >> 24), 1 };
			uint32 values[4];
			for (int row = 0; row < 4; row++) {
				double sum = 0;
				for (int i = 0; i < 5; i++)
					sum += _colorMatrix[row * 5 + i] * source[i];
				values[row] = (uint32)CLIP(sum, 0.0, 255.0);
			}

			pixel = scaleAlpha(0xff000000 | values[0] << 16 | values[1] << 8 | values[2], values[3]);
		}
	}
}

// The part of the matrix which has values, with the same size on both sides of the center.
// The sizes are mixed up as in Director, which only matters if the matrix is not a square,
// and one with an even size also gets the values of the next line.
static Common::Array<double> getKernel(const MatrixObject &matrix, int &width, int &height) {
	const int w = matrix._rows, h = matrix._columns;
	int sideX = 0, sideY = 0;
	auto value = [&](int index) { return index < w * h ? matrix.at(index / h, index % h) : 0; };
	for (int i = 0; i < w * h; i++) {
		if (value(i) != 0) {
			sideX = MAX(sideX, ABS(i % w - w / 2));
			sideY = MAX(sideY, ABS(i / w - h / 2));
		}
	}

	width = 2 * sideX + 1;
	height = 2 * sideY + 1;
	Common::Array<double> kernel(width * height, 0.0);
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
			kernel[y * width + x] = value(w / 2 - sideX + x + h * (h / 2 - sideY + y));

	return kernel;
}

// All results are one too low, as in Director
void FilterObject::applyConvolution(FilterImage &image, const Common::Rect &area) const {
	const MatrixObject *matrix = LingoMatrix::toMatrix(get("matrix"));
	int width, height;
	const Common::Array<double> kernel = getKernel(*matrix, width, height);
	const double divisor = getFloat("divisor"), bias = getFloat("bias");
	const bool isClamped = getInt("clamp") != 0, keepsAlpha = getInt("preserveAlpha") != 0;
	const uint32 outside = (getColor("color") & 0xffffff) | (uint32)getInt("alpha") << 24;

	const FilterImage source = image;
	for (int y = area.top; y < area.bottom; y++) {
		for (int x = area.left; x < area.right; x++) {
			double sums[4] = {};

			for (int row = 0; row < height; row++) {
				for (int column = 0; column < width; column++) {
					const double factor = kernel[row * width + column];
					if (factor == 0)
						continue;

					const int sourceX = x + column - width / 2, sourceY = y + row - height / 2;
					uint32 pixel = outside;
					if (isClamped || (sourceX >= 0 && sourceY >= 0 && sourceX < source.w && sourceY < source.h))
						pixel = source.at(CLIP(sourceX, 0, source.w - 1), CLIP(sourceY, 0, source.h - 1));
					for (int i = 0; pixel >> 24 && i < 4; i++)
						sums[i] += factor * (pixel >> (i * 8) & 0xff);
				}
			}

			uint32 result = keepsAlpha ? source.at(x, y) & 0xff000000 : 0;
			for (int i = 0; i < (keepsAlpha ? 3 : 4); i++)
				result |= (uint32)CLIP(trunc(sums[i] / divisor + bias - 0.499), 0.0, 255.0) << (i * 8);
			image.at(x, y) = result;
		}
	}
}

// Takes each pixel from a place which depends on the color of the map there
void FilterObject::applyDisplacement(FilterImage &image, const Common::Rect &area) const {
	const Datum &map = get("map");
	const ImageObject mapImage(map.isCastRef() ? *map.u.cast : CastMemberID());
	const Graphics::Surface &surface = mapImage.getSurface();
	if (!surface.getPixels())
		return;

	const int mapX = getInt("mapX"), mapY = getInt("mapY"), mode = getInt("mode");
	const uint32 outside = (getColor("color") & 0xffffff) | (uint32)getInt("alpha") << 24;
	int shifts[2], scales[2];
	for (int i = 0; i < 2; i++) {
		static const char *const names[] = { "none", "blue", "green", "red", "alpha" };
		const Common::String component = get(i ? "componentY" : "componentX").asString();
		shifts[i] = -1;

		for (int j = 1; j < ARRAYSIZE(names); j++)
			if (component.equalsIgnoreCase(names[j]))
				shifts[i] = (j - 1) * 8;

		scales[i] = (int)CLIP(getFloat(i ? "scaleY" : "scaleX") * 256, -8388608.0, 8388608.0);
	}

	// Here the lines count from the first one, but the ones of the area do not. The place of
	// the area is also added to the one of the source.
	const FilterImage source = image;
	const int size[2] = { source.w, source.h };
	auto pixel = [&](int x, int y) { return source.at(x, source.h - 1 - y); };

	for (int y = area.top; y < area.bottom; y++) {
		for (int x = area.left; x < area.right; x++) {
			const int64 fromX = (int64)x - mapX, fromY = (int64)y - mapY;
			if (fromX < 0 || fromY < 0 || fromX >= surface.w || fromY >= surface.h)
				continue;

			uint32 mapPixel = mapImage.getColorAt(fromX, fromY);
			if (!(mapPixel >> 24))
				mapPixel = 0;

			const int place[2] = { x + area.left, y + area.top }, own[2] = { x, y };
			int corners[2][2], fraction[2];
			bool isOutside[2][2];
			for (int i = 0; i < 2; i++) {
				const int distance = shifts[i] < 0 ? 0 : (scales[i] * ((int)(mapPixel >> shifts[i] & 0xff) - 128)) >> 8;
				fraction[i] = distance & 0xff;

				for (int j = 0; j < 2; j++) {
					int &corner = corners[i][j];
					corner = j && mode == 2 ? corners[i][0] + 1 : place[i] + (distance >> 8) + j;
					isOutside[i][j] = corner < 0 || corner >= size[i];
					if (!isOutside[i][j])
						continue;

					if (mode == 0)
						corner = ((corner % size[i]) + size[i]) % size[i];
					else if (mode == 2)
						corner = j ? corners[i][0] : own[i];
					else
						corner = CLIP(corner, 0, size[i] - 1);
				}
			}

			uint32 result = 0;
			for (int shift = 0; shift < 32; shift += 8) {
				uint32 sum = 0;
				for (int i = 0; i < 4; i++) {
					const int weightX = i & 1 ? fraction[0] : 256 - fraction[0], weightY = i >> 1 ? fraction[1] : 256 - fraction[1];
					const bool isColor = mode == 3 && (isOutside[0][i & 1] || isOutside[1][i >> 1]);
					const uint32 color = isColor ? outside : pixel(corners[0][i & 1], corners[1][i >> 1]);
					sum += (weightX * weightY >> 8) * (color >> shift & 0xff);
				}

				result |= (sum >> 8 & 0xff) << shift;
			}

			image.at(x, image.h - 1 - y) = result;
		}
	}
}

// Only 32-bit images are changed
void ImageObject::applyFilter(const FilterObject &filter, const Common::Rect &rect) {
	if (_depth != 32)
		return;

	FilterImage image(_surface->w, _surface->h);
	for (int y = 0; y < image.h; y++)
		for (int x = 0; x < image.w; x++)
			image.at(x, image.h - 1 - y) = getColorAt(x, y);

	filter.apply(image, rect);
	for (int y = 0; y < image.h; y++)
		for (int x = 0; x < image.w; x++)
			storePixel(x, y, image.at(x, image.h - 1 - y));

	setModified();
}

} // End of namespace Director
