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

// Resizes 8-bit-per-channel images (any channel count) using a separable resampling filter.
//
#ifndef GK3_ENGINE_UTIL_IMAGERESIZE_H
#define GK3_ENGINE_UTIL_IMAGERESIZE_H

#include "common/scummsys.h"

namespace GK3 {

namespace ImageResize {
enum class Filter {
	// Averages the covered source pixels by area. Never interpolates colors when upscaling (nearest neighbor),
	// which keeps color key transparency intact.
	Box,

	// Smooth, slightly sharpening filter. Good for general purpose resizing.
	CatmullRom
};

/**
 * Resizes src to dst, using the given filter. All channels are treated equally (no alpha weighting). Edges are clamped.
 * The dst buffer must already be allocated with room for dstWidth * dstHeight * channels bytes.
 *
 * The optional offset shifts the sampled area in dst pixels. For downscaling, this chooses which subset of
 * source pixels contribute to each dst pixel. Positive values sample further up/left in the source image.
 */
void Resize(const uint8_t *src, uint32_t srcWidth, uint32_t srcHeight,
			uint8_t *dst, uint32_t dstWidth, uint32_t dstHeight,
			uint32_t channels, Filter filter, float offsetX = 0.0f, float offsetY = 0.0f);
} // namespace ImageResize

} // namespace GK3

#endif
