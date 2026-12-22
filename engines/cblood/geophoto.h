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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_GEOPHOTO_H
#define CBLOOD_GEOPHOTO_H

#include "cblood/planar.h"
#include "common/endian.h"

namespace CBlood {

struct Geophoto {
	uint16 mode = 0, cursor = 0, sourceOffset = 0, colorStep = 0;
	uint group = 0;
	int16 bands[32] = {};
	byte samples[2176] = {};
	byte colors[32], masks[272];

	void begin(byte *phase) {
		cursor = (READ_BE_UINT16(phase) << 6) + 1;
		phase[1] -= 2;
		group = 0;
	}

	void sample(const byte *field) {
		if (!mode) {
			sourceOffset = (cursor - 0x1400) & 0x3fff;

			uint row = sourceOffset;

			for (uint y = 0; y < 8; ++y) {
				uint next = (row + 64) & 0x3fff;
				byte previous = 0;

				for (uint x = 0; x < 64; ++x) {
					uint at = y * 256 + x * 2;
					byte value = field[row + x];
					byte average = ((uint)value + field[next + x]) >> 1;
					samples[at + 128] = average;
					samples[at + 127] = ((uint)average + previous) >> 1;
					samples[at] = value;
					samples[at + 1] = ((uint)value + field[row + x + 1]) >> 1;
					previous = average;
				}

				row = next;
			}

			cursor = (cursor + 512) & 0x3fff;
		} else {
			sourceOffset = (cursor - 0x9f0) & 0x3fff;

			for (uint y = 0; y < 5; ++y) {
				uint row = (sourceOffset + y * 64) & 0x3fff;
				for (uint x = 0; x < 32; ++x) {
					uint at = y * 512 + x * 4;
					uint left = field[row + x], right = field[row + x + 1];
					uint middle = (left + right) >> 1;
					samples[at] = (left + middle) >> 1;
					samples[at + 1] = middle;
					samples[at + 2] = (middle + right) >> 1;
					samples[at + 3] = right;
				}
			}

			for (uint y = 0; y < 4; ++y) {
				for (uint x = 0; x < 128; ++x) {
					uint at = y * 512 + x;
					uint top = samples[at], bottom = samples[at + 512];
					uint middle = (top + bottom) >> 1;
					samples[at + 128] = (top + middle) >> 1;
					samples[at + 256] = middle;
					samples[at + 384] = (middle + bottom) >> 1;
				}
			}

			cursor = (cursor + 256) & 0x3fff;
		}
	}

	static uint32 rotate(uint32 value, uint shift) {
		return (value << shift) | (value >> ((32 - shift) & 31));
	}

	void mask(byte *screen, int end, uint phase, uint window) const {
		int offset = bands[window + ((phase >> 5) & 15)];

		if (!offset)
			return;

		const uint maskSize = mode ? 160 : sizeof(masks) - 160;
		const byte *descriptor = masks + (mode ? 0 : 160);
		end += offset - READ_BE_INT16(descriptor);

		if (mode) {
			end += offset;
			phase = (phase * 2) & 65535;

			if (((phase >> 4) & 1) == ((phase >> 5) & 1))
				return;
		}

		bool high = mode ? !(phase & 32) : !(phase & 16);
		const uint count = READ_BE_UINT16(descriptor + 2) + 1;

		if (count > (maskSize - 4) / 12 || end < 0 ||
				end + (count - 1) * Planar::kPitch + Planar::kGroupBytes > Planar::kScreenBytes)
			return;

		for (uint row = 0; row < count; ++row, end += Planar::kPitch) {
			const byte *data = descriptor + 4 + row * 12;
			uint32 clear = rotate(READ_BE_UINT32(data), phase & 15);
			uint32 p0 = rotate(READ_BE_UINT32(data + 4), phase & 15);
			uint32 p1 = rotate(READ_BE_UINT32(data + 8), phase & 15);

			if (high) {
				clear >>= 16;
				p0 >>= 16;
				p1 >>= 16;
			}

			for (uint plane = 0; plane < 4; ++plane) {
				byte *dest = screen + end + plane * 2;
				WRITE_BE_UINT16(dest, (READ_BE_UINT16(dest) & clear) | (plane == 0 ? p0 : plane == 1 ? p1 : 0));
			}
		}
	}

	void drawRows(byte *screen, uint first, uint end) const {
		uint dest = 20 * Planar::kPitch + group * Planar::kGroupBytes;

		for (uint y = first; y < end; ++y) {
			uint16 planes[4] = {};
			for (uint x = 0; x < 16; ++x) {
				uint value = samples[1 + y + x * 128] + (((x + y) & 1) ? 0 : 8);
				uint color = value > 255 ? 15 : value >> 4;

				if (color < 3)
					color = 3;

				for (uint plane = 0; plane < 4; ++plane)
					planes[plane] = (planes[plane] << 1) | ((color >> plane) & 1);
			}

			for (uint plane = 0; plane < 4; ++plane)
				WRITE_BE_UINT16(screen + dest + y * Planar::kPitch + plane * 2, planes[plane]);
		}
	}

	void finishStrip(byte *screen, byte *palette) {
		uint dest = 20 * Planar::kPitch + group * Planar::kGroupBytes;
		colorStep = (colorStep + 4) & 28;
		memcpy(palette + 2, colors + colorStep, 4);
		mask(screen, dest + 124 * Planar::kPitch, sourceOffset >> 5, 0);
		mask(screen, dest + 124 * Planar::kPitch, (sourceOffset >> 5) + 16, 16);
		++group;
	}

	void draw(byte *screen, byte *palette) {
		drawRows(screen, 0, 124);
		finishStrip(screen, palette);
	}
};

} // namespace CBlood

#endif
