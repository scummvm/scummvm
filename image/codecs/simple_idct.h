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

#ifndef IMAGE_CODECS_SIMPLE_IDCT_H
#define IMAGE_CODECS_SIMPLE_IDCT_H

#include "common/scummsys.h"

namespace Image {
namespace SimpleIDCT {

// FFmpeg's 8-bit simple IDCT, copyright (c) 2001 Michael Niedermayer (LGPL v2.1+).
// Based on the MPEG-2 IDCT by Aaron Holtzman.
template<int stride, int shift>
inline void transform1D(int16 *p, uint32 dc) {
	const uint32 w1 = 22725, w2 = 21407, w3 = 19266, w4 = 16383;
	const uint32 w5 = 12873, w6 = 8867, w7 = 4520;
	uint32 a0 = dc + w2 * p[2 * stride], a1 = dc + w6 * p[2 * stride];
	uint32 a2 = dc - w6 * p[2 * stride], a3 = dc - w2 * p[2 * stride];
	uint32 b0 = w1 * p[stride] + w3 * p[3 * stride];
	uint32 b1 = w3 * p[stride] - w7 * p[3 * stride];
	uint32 b2 = w5 * p[stride] - w1 * p[3 * stride];
	uint32 b3 = w7 * p[stride] - w5 * p[3 * stride];

	if (p[4 * stride] || p[5 * stride] || p[6 * stride] || p[7 * stride]) {
		a0 += w4 * p[4 * stride] + w6 * p[6 * stride];
		a1 -= w4 * p[4 * stride] + w2 * p[6 * stride];
		a2 += w2 * p[6 * stride] - w4 * p[4 * stride];
		a3 += w4 * p[4 * stride] - w6 * p[6 * stride];
		b0 += w5 * p[5 * stride] + w7 * p[7 * stride];
		b1 -= w1 * p[5 * stride] + w5 * p[7 * stride];
		b2 += w7 * p[5 * stride] + w3 * p[7 * stride];
		b3 += w3 * p[5 * stride] - w1 * p[7 * stride];
	}

	p[0]          = (int32)(a0 + b0) >> shift;
	p[stride]     = (int32)(a1 + b1) >> shift;
	p[2 * stride] = (int32)(a2 + b2) >> shift;
	p[3 * stride] = (int32)(a3 + b3) >> shift;
	p[4 * stride] = (int32)(a3 - b3) >> shift;
	p[5 * stride] = (int32)(a2 - b2) >> shift;
	p[6 * stride] = (int32)(a1 - b1) >> shift;
	p[7 * stride] = (int32)(a0 - b0) >> shift;
}

inline void row(int16 *p) {
	if (!(p[1] | p[2] | p[3] | p[4] | p[5] | p[6] | p[7])) {
		const int16 dc = p[0] * 8;
		for (int x = 0; x < 8; ++x)
			p[x] = dc;
	} else {
		transform1D<1, 11>(p, 16383U * p[0] + (1 << 10));
	}
}

inline void transform(int16 *block) {
	for (int y = 0; y < 8; ++y)
		row(block + y * 8);
	for (int x = 0; x < 8; ++x)
		transform1D<8, 20>(block + x, 16383U * (block[x] + 32));
}

} // End of namespace SimpleIDCT
} // End of namespace Image

#endif
