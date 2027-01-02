/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Util/ImageResize.h"

#include "common/array.h"

#include "gk3/Engine/Math/MathUtil.h"

namespace GK3 {

namespace {
// The source pixels contributing to one destination pixel along one axis.
struct Contribution {
	uint32_t firstSource = 0;
	uint32_t count = 0;
	uint32_t weightsIndex = 0;
};

float CatmullRomKernel(float x) {
	x = fabsf(x);
	if (x < 1.0f) {
		return 1.5f * x * x * x - 2.5f * x * x + 1.0f;
	}
	if (x < 2.0f) {
		return -0.5f * x * x * x + 2.5f * x * x - 4.0f * x + 2.0f;
	}
	return 0.0f;
}

// Calculates, for each destination pixel along an axis, which source pixels contribute and by how much.
void CalculateContributions(uint32_t srcSize, uint32_t dstSize, float offset, ImageResize::Filter filter,
							Common::Array<Contribution> &contributions, Common::Array<float> &weights) {
	const float scale = static_cast<float>(dstSize) / static_cast<float>(srcSize);
	const int32_t maxSrc = static_cast<int32_t>(srcSize) - 1;

	contributions.resize(dstSize);
	weights.clear();

	for (uint32_t i = 0; i < dstSize; ++i) {
		Contribution &contribution = contributions[i];
		contribution.weightsIndex = weights.size();

		if (filter == ImageResize::Filter::Box) {
			// The destination pixel covers this range of the source image.
			float start = (static_cast<float>(i) - offset) / scale;
			float end = (static_cast<float>(i) + 1.0f - offset) / scale;
			start = CLIP(start, 0.0f, static_cast<float>(srcSize));
			end = CLIP(end, 0.0f, static_cast<float>(srcSize));

			if (end - start <= 0.0f) {
				// Nothing covered (offset pushed us off the image); fall back on the nearest edge pixel.
				contribution.firstSource = (start >= static_cast<float>(srcSize)) ? static_cast<uint32_t>(maxSrc) : 0;
				contribution.count = 1;
				weights.push_back(1.0f);
				continue;
			}

			int32_t first = static_cast<int32_t>(floorf(start));
			int32_t last = static_cast<int32_t>(ceilf(end)) - 1;
			first = CLIP(first, 0, maxSrc);
			last = CLIP(last, first, maxSrc);
			contribution.firstSource = first;
			contribution.count = last - first + 1;

			float total = 0.0f;
			for (int32_t j = first; j <= last; ++j) {
				float overlap = MIN(end, static_cast<float>(j + 1)) - MAX(start, static_cast<float>(j));
				overlap = MAX(overlap, 0.0f);
				weights.push_back(overlap);
				total += overlap;
			}
			for (uint32_t j = 0; j < contribution.count; ++j) {
				weights[contribution.weightsIndex + j] /= total;
			}
		} else {
			// Center of the destination pixel, in source pixel coordinates (where source pixel j has its center at j + 0.5).
			const float center = (static_cast<float>(i) + 0.5f - offset) / scale;

			// When downscaling, the filter is stretched so that all covered source pixels contribute.
			const float filterScale = MIN(scale, 1.0f);
			const float radius = 2.0f / filterScale;

			const int32_t first = static_cast<int32_t>(floorf(center - radius));
			const int32_t last = static_cast<int32_t>(ceilf(center + radius));

			// Gather weights for every tap, folding taps outside the image onto the edge pixels (edge clamp).
			// Taps are folded into a contiguous range of in-image pixels.
			const int32_t clampedFirst = CLIP(first, 0, maxSrc);
			const int32_t clampedLast = CLIP(last, 0, maxSrc);
			contribution.firstSource = clampedFirst;
			contribution.count = clampedLast - clampedFirst + 1;
			for (uint32_t j = 0; j < contribution.count; ++j) {
				weights.push_back(0.0f);
			}

			float total = 0.0f;
			for (int32_t j = first; j <= last; ++j) {
				float weight = CatmullRomKernel((static_cast<float>(j) + 0.5f - center) * filterScale);
				int32_t clampedIndex = CLIP(j, clampedFirst, clampedLast);
				weights[contribution.weightsIndex + (clampedIndex - clampedFirst)] += weight;
				total += weight;
			}

			if (total != 0.0f) {
				for (uint32_t j = 0; j < contribution.count; ++j) {
					weights[contribution.weightsIndex + j] /= total;
				}
			} else {
				weights[contribution.weightsIndex] = 1.0f;
			}
		}
	}
}
} // namespace

void ImageResize::Resize(const uint8_t *src, uint32_t srcWidth, uint32_t srcHeight,
						 uint8_t *dst, uint32_t dstWidth, uint32_t dstHeight,
						 uint32_t channels, Filter filter, float offsetX, float offsetY) {
	if (src == nullptr || dst == nullptr || srcWidth == 0 || srcHeight == 0 || dstWidth == 0 || dstHeight == 0 || channels == 0) {
		return;
	}

	Common::Array<Contribution> xContributions;
	Common::Array<float> xWeights;
	CalculateContributions(srcWidth, dstWidth, offsetX, filter, xContributions, xWeights);

	Common::Array<Contribution> yContributions;
	Common::Array<float> yWeights;
	CalculateContributions(srcHeight, dstHeight, offsetY, filter, yContributions, yWeights);

	// Horizontal pass: srcHeight rows of dstWidth pixels, stored as floats.
	Common::Array<float> temp;
	temp.resize(static_cast<size_t>(srcHeight) * dstWidth * channels);
	for (uint32_t y = 0; y < srcHeight; ++y) {
		const uint8_t *srcRow = src + static_cast<size_t>(y) * srcWidth * channels;
		float *tempRow = temp.data() + static_cast<size_t>(y) * dstWidth * channels;
		for (uint32_t x = 0; x < dstWidth; ++x) {
			const Contribution &contribution = xContributions[x];
			const float *w = &xWeights[contribution.weightsIndex];
			for (uint32_t c = 0; c < channels; ++c) {
				float sum = 0.0f;
				for (uint32_t j = 0; j < contribution.count; ++j) {
					sum += w[j] * srcRow[(contribution.firstSource + j) * channels + c];
				}
				tempRow[x * channels + c] = sum;
			}
		}
	}

	// Vertical pass: combine rows of the temp image into dst rows.
	const size_t tempStride = static_cast<size_t>(dstWidth) * channels;
	for (uint32_t y = 0; y < dstHeight; ++y) {
		const Contribution &contribution = yContributions[y];
		const float *w = &yWeights[contribution.weightsIndex];
		uint8_t *dstRow = dst + static_cast<size_t>(y) * tempStride;
		for (size_t i = 0; i < tempStride; ++i) {
			float sum = 0.0f;
			for (uint32_t j = 0; j < contribution.count; ++j) {
				sum += w[j] * temp[(contribution.firstSource + j) * tempStride + i];
			}
			dstRow[i] = static_cast<uint8_t>(CLIP(static_cast<int32_t>(sum + 0.5f), 0, 255));
		}
	}
}

} // namespace GK3
