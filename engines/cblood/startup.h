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

#ifndef CBLOOD_STARTUP_H
#define CBLOOD_STARTUP_H

#include "cblood/atari_layout.h"
#include "cblood/planar.h"
#include "cblood/upcom_data.h"
#include "common/endian.h"
#include "common/scummsys.h"

namespace CBlood {
namespace Startup {

inline uint16 fadeColor(uint16 color, int level) {
	uint16 result = 0;

	for (int shift = 0; shift <= 8; shift += 4) {
		int channel = ((color >> shift) & 7) - level;
		if (channel > 0)
			result |= channel << shift;
	}

	return result;
}

template<class Writer>
void visitRing(int size, Writer writer) {
	int x = 0, y = size - 1;

	if (!y)
		return;

	do {
		int distance = size * size - y * y;
		do {
			if (x <= 125 && y <= 160) {
				for (int swap = 0; swap < (y <= 125 ? 2 : 1); ++swap) {
					int horizontal = swap ? x : y;
					int vertical = (swap ? y : x) >> 1;
					writer(160 + horizontal, 81 + vertical);
					writer(159 - horizontal, 81 + vertical);
					writer(159 - horizontal, 81 - vertical);
					writer(160 + horizontal, 81 - vertical);
				}
			}

			++x;
		} while (x * x < distance);
		--x;
		--y;
	} while (y > x);
}

inline void ring(byte *screen, const byte *backup, int size, bool restore) {
	visitRing(size, [=](int x, int y) {
		int offset = y * Planar::kPitch + (x / 16) * Planar::kGroupBytes;

		if (restore)
			memcpy(screen + offset, backup + offset, 8);
		else
			for (int plane = 0; plane < 4; ++plane) {
				byte *word = screen + offset + plane * 2;
				WRITE_BE_UINT16(word, READ_BE_UINT16(word) | (0x8000 >> (x & 15)));
			}
	});
}

template<class Publisher>
void buttons(uint16 oldMask, uint16 requested, Publisher publish) {
	uint16 changed = oldMask ^ requested;

	for (int pass = 0; pass < 2; ++pass) {
		uint16 mask = changed & (pass ? requested : oldMask);
		for (int index = 9; index >= 0; --index) {
			if (!(mask & (1 << index)))
				continue;

			for (int step = 0; step < (pass ? 7 : 5); ++step)
				publish(index, (step & 1) == pass);
		}
	}
}

enum Language {
	kNoLanguage = -1,
	kFrench,
	kEnglish,
	kGerman
};

inline Language hitLanguage(int x, int y) {
	const int hitX = (x + 4) >> 1;

	if (y < 0x55 || y > 0x78)
		return kNoLanguage;

	if (hitX >= 0x28 && hitX <= 0x41)
		return kFrench;

	if (hitX >= 0x44 && hitX <= 0x5c)
		return kEnglish;

	if (hitX >= 0x5f && hitX <= 0x78)
		return kGerman;

	return kNoLanguage;
}

inline void selectLanguage(byte *dialogue, Language language) {
	if (language == kFrench)
		memcpy(dialogue + Dialogue::kActiveWords, dialogue + Dialogue::kFrenchWords, Dialogue::kLanguageBytes);
	else if (language == kGerman)
		memcpy(dialogue + Dialogue::kActiveWords, dialogue + Dialogue::kGermanWords, Dialogue::kLanguageBytes);
	WRITE_BE_UINT32(dialogue + Dialogue::kWordTableEnd, Dialogue::kWordTerminator);
}

inline void drawFlags(byte *screen, const byte *source) {
	for (int row = 0; row < 32; ++row) {
		byte *dst = screen + 0x3548 + row * Planar::kPitch;
		for (int group = 0; group < 10; ++group, dst += 8, source += 6) {
			memcpy(dst, source, 6);
			WRITE_BE_UINT16(dst + 6, 0);
		}
	}
}

static const int kFixedHeight = 31;

inline void restoreHand(byte *screen, const byte *saved, int destination, int16 height) {
	int16 counter = (int16)((uint16)height + 1);

	if (counter < 0)
		return;

	for (int row = 0; row <= counter; ++row)
		memcpy(screen + destination + row * Planar::kPitch, saved + row * Planar::kMaskedPitch, Planar::kMaskedPitch);
}

inline void revealOorxx(byte *screen, const byte *source, uint16 &frame) {
	++frame;

	if ((int16)(62 - frame) < 0)
		return;

	int rows = (frame < 57 ? frame : 57) + 1;

	for (int row = 0; row < rows; ++row) {
		const byte *sprite = source + (62 - frame + row) * 16;
		uint32 keep = ~READ_BE_UINT32(sprite) | READ_BE_UINT32(source + 0x3f0 + row * 4);
		uint32 replace = ~keep;
		const byte *background = source + 0x4e2 + row * 16;
		byte *dest = screen + 0x24a8 + row * Planar::kPitch;

		for (int group = 0; group < 2; ++group) {
			int shift = group ? 0 : 16;

			for (int plane = 0; plane < 3; ++plane) {
				uint16 word = (READ_BE_UINT16(background + group * Planar::kGroupBytes + plane * 2) & (keep >> shift)) |
						((READ_BE_UINT32(sprite + 4 + plane * 4) >> shift) & (replace >> shift));
				WRITE_BE_UINT16(dest + group * Planar::kGroupBytes + plane * 2, word);
			}

			WRITE_BE_UINT16(dest + group * Planar::kGroupBytes + 6,
					READ_BE_UINT16(background + group * Planar::kGroupBytes + 6) | (replace >> shift));
		}
	}
}

// Screen buffers need 32768 bytes because the hand extends below the visible rows.
inline void mergeHand(
		byte *screen, byte *saved, const byte *bloodM, int destination, int height, int shift, int topOffset) {
	int topRows = height <= 15 ? height + 1 : 16;
	Planar::mergeRows(screen, saved, bloodM + topOffset, destination, topRows, shift);

	if (height > 15) {
		byte *lower = saved ? saved + 16 * Planar::kMaskedPitch : nullptr;
		Planar::mergeRows(screen, lower, bloodM + Atari::kHandLower,
				destination + 16 * Planar::kPitch, height - 14, shift);
	}
}

inline void moveHand(int &x, int &y, int maxY, byte &held, byte &latch, int dx, int dy, byte buttons) {
	if (held != buttons) {
		held = buttons;
		latch |= buttons;
	}

	x += dx;
	y += dy;

	if (x < 0)
		x = 0;

	if (x > Planar::kHandMaxX)
		x = Planar::kHandMaxX;

	if (y < 0)
		y = 0;

	if (y > maxY)
		y = maxY;
}

} // End of namespace Startup
} // End of namespace CBlood

#endif
