#ifndef CBLOOD_PLANAR_H
#define CBLOOD_PLANAR_H

#include "common/endian.h"

namespace CBlood {
namespace Planar {

inline void mergeRows(byte *screen, byte *saved, const byte *source,
		int destination, int rows, int shift) {
	for (int row = 0; row < rows; ++row, destination += 160) {
		if (saved) memcpy(saved + row * 24, screen + destination, 24);
		const byte *src = source + row * 16;
		const uint32 mask = READ_BE_UINT32(src);
		const uint16 masks[3] = { uint16((mask >> shift) >> 16), uint16(mask >> shift),
			uint16(mask << (16 - shift)) };
		for (int group = 0; group < 3; ++group) {
			byte *dst = screen + destination + group * 8;
			WRITE_BE_UINT16(dst + 6, READ_BE_UINT16(dst + 6) | masks[group]);
			for (int plane = 0; plane < 3; ++plane) {
				const uint32 bits = READ_BE_UINT32(src + 4 + plane * 4);
				const uint16 color = group == 0 ? uint16((bits >> shift) >> 16) :
					group == 1 ? uint16(bits >> shift) : uint16(bits << (16 - shift));
				byte *word = dst + plane * 2;
				WRITE_BE_UINT16(word, (READ_BE_UINT16(word) & ~masks[group]) | color);
			}
		}
	}
}

inline bool drawStrip(byte *screen, uint destination, uint columns, const byte *pattern) {
	if (columns > 20 || destination > 32000 - 4 * 160 - columns * 8) return false;
	for (uint row = 0; row < 5; ++row)
		for (uint column = 0; column < columns; ++column)
			memcpy(screen + destination + row * 160 + column * 8, pattern + row * 8, 8);
	return true;
}

}
}

#endif
