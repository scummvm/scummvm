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

#include "common/endian.h"
#include "common/util.h"
#include "ultima/ultima5/gfx/tile_animation.h"

namespace Ultima {
namespace Ultima5 {
namespace Gfx {

constexpr int EGA_TILE = 0x80;
constexpr int CGA_TILE = 0x40;
constexpr uint16 SEED_START = 0x7664;

// The patterns that the noise of the water is made from
static const byte MASK_BYTES[0x20] = {
	0x00, 0x00, 0x0F, 0x00, 0xF0, 0x00, 0xFF, 0x00, 0x00, 0x0F, 0x0F, 0x0F, 0xF0, 0x0F, 0xFF, 0x0F,
	0x00, 0xF0, 0x0F, 0xF0, 0xF0, 0xF0, 0xFF, 0xF0, 0x00, 0xFF, 0x0F, 0xFF, 0xF0, 0xFF, 0xFF, 0xFF
};

static uint16 get16(const byte *ts, int off) {
	return READ_LE_UINT16(ts + off);
}

static void put16(byte *ts, int off, uint16 value) {
	WRITE_LE_UINT16(ts + off, value);
}

static uint16 rotateRight(uint16 value, int bits) {
	return (uint16)((value >> bits) | (value << (16 - bits)));
}

// Gives the next number of the shuffle that the noise is picked from
static uint16 nextSeed(uint16 seed) {
	seed = rotateRight((uint16)(seed + 0x9248), 3);
	return (uint16)((seed ^ 0x9248) + 0x11);
}

// Moves the rows of a tile down by one, the last coming round to the top
static void shiftDown(byte *ts, int tile, int tileSize, int rowSize) {
	byte last[8];

	memcpy(last, &ts[tile + tileSize - rowSize], rowSize);
	memmove(&ts[tile + rowSize], &ts[tile], tileSize - rowSize);
	memcpy(&ts[tile], last, rowSize);
}

// What is done to the tiles of the EGA, which have a pixel in each nibble
namespace Ega {

static void swapPairs(byte *ts, int off) {
	const uint16 a0 = get16(ts, off);
	const uint16 a1 = get16(ts, off + 2);
	const uint16 b0 = get16(ts, off + 0x10);
	const uint16 b1 = get16(ts, off + 0x12);

	put16(ts, off, b0);
	put16(ts, off + 2, b1);
	put16(ts, off + 0x10, a0);
	put16(ts, off + 0x12, a1);
}

static void swapPairsTwice(byte *ts, int off) {
	swapPairs(ts, off);
	swapPairs(ts, off + 4);
}

static void maskColor(byte *ts, int off, uint16 mask, int words) {
	for (int i = 0; i < words; ++i)
		put16(ts, off + i * 2, get16(ts, off + i * 2) & mask);
}

static void maskTile(byte *ts, int dst, int src, int words) {
	for (int i = 0; i < words; ++i)
		put16(ts, dst + i * 2, get16(ts, dst + i * 2) & (uint16)~get16(ts, src + i * 2));
}

static void xorMasked(byte *ts, int dst, int mask, int noise, int count) {
	for (int i = 0; i < count; ++i)
		ts[dst + i] ^= ts[noise + i] & ts[mask + i];
}

static void xorMaskedBlocks(byte *ts, int dst, int mask, int noise, int blocks) {
	for (int block = 0; block < blocks; ++block) {
		for (int off = 0; off < EGA_TILE; ++off)
			ts[dst + block * EGA_TILE + off] ^= ts[noise + off] & ts[mask + block * EGA_TILE + off];
	}
}

static void mixTilesUsingMask(byte *ts, int dst, int mask, int src, int blocks) {
	for (int block = 0; block < blocks; ++block) {
		for (int off = 0; off < EGA_TILE; off += 2) {
			const uint16 mixed = get16(ts, mask + block * EGA_TILE + off) & get16(ts, src + off);
			put16(ts, dst + block * EGA_TILE + off, get16(ts, dst + block * EGA_TILE + off) | mixed);
		}
	}
}

static void storeSrcOrMask(byte *ts, int dst, int src, int mask, int blocks) {
	for (int block = 0; block < blocks; ++block) {
		for (int off = 0; off < EGA_TILE; off += 2)
			put16(ts, dst + block * EGA_TILE + off, get16(ts, src + block * EGA_TILE + off) | get16(ts, mask + off));
	}
}

static void invertWords(byte *ts, int off, int words) {
	for (int i = 0; i < words; ++i)
		put16(ts, off + i * 2, (uint16)~get16(ts, off + i * 2));
}

static void maskedMergeBlock(byte *ts, int dst, int src, int noise) {
	invertWords(ts, src, 0x40);
	for (int i = 0; i < EGA_TILE; ++i)
		ts[dst + i] &= ts[src + i];

	invertWords(ts, src, 0x40);
	for (int i = 0; i < EGA_TILE; ++i)
		ts[dst + i] = (byte)((ts[noise + i] & ts[src + i]) | ts[dst + i]);
}

// The scratch tiles of noise that the water is sparkled with
static void generateMasks(byte *ts, uint16 &seed) {
	int off = 0xF400;

	for (int i = 0; i < 0x20; ++i) {
		seed = nextSeed(seed);

		const byte b = (byte)seed;
		const uint16 dx = get16(MASK_BYTES, b >> 4);
		const uint16 ax = get16(MASK_BYTES, b & 0xF);

		put16(ts, off + 0x000, ax & 0xAAAA);
		put16(ts, off + 0x080, ax & 0xDDDD);
		put16(ts, off + 0x100, (ax & 0xDDDD) & 0xCCCC);
		put16(ts, off + 0x180, ax & 0x9999);
		off += 2;

		put16(ts, off + 0x000, dx & 0xAAAA);
		put16(ts, off + 0x080, dx & 0xDDDD);
		put16(ts, off + 0x100, (dx & 0xDDDD) & 0xCCCC);
		put16(ts, off + 0x180, dx & 0x9999);
		off += 2;
	}
}

static void animate(byte *ts, uint16 &seed) {
	generateMasks(ts, seed);

	// Water, three kinds of it, and lava
	shiftDown(ts, 0x0080, EGA_TILE, 8);
	shiftDown(ts, 0x0100, EGA_TILE, 8);
	shiftDown(ts, 0x0180, EGA_TILE, 8);
	shiftDown(ts, 0x4780, EGA_TILE, 8);

	maskColor(ts, 0x3000, 0x6666, 0x280);

	// The bridges
	memset(ts + 0x3500, 0, 0x10);
	memset(ts + 0x3570, 0, 0x10);
	maskTile(ts, 0x3580, 0x3D80, 0x40);
	maskColor(ts, 0x3600, 0x6666, 0x100);

	mixTilesUsingMask(ts, 0x3000, 0x3800, 0x0180, 16);

	// The sparkles of light
	maskedMergeBlock(ts, 0x8400, 0x8000, 0xF580);
	maskedMergeBlock(ts, 0xDA00, 0x8000, 0xF480);

	maskTile(ts, 0x1A00, 0x6800, 0x100);
	mixTilesUsingMask(ts, 0x1A00, 0x6800, 0x0180, 4);
	storeSrcOrMask(ts, 0x7200, 0x6800, 0x0180, 4);
	xorMaskedBlocks(ts, 0x5800, 0x6000, 0xF500, 4);
	xorMaskedBlocks(ts, 0x5E00, 0x6600, 0xF500, 4);
	xorMasked(ts, 0x6F00, 0x6100, 0xF580, 0x80);

	// Flags and fireplaces
	if (seed & 0x01)
		swapPairsTwice(ts, 0x0900);
	if (seed & 0x02)
		swapPairs(ts, 0x0A10);
	if (seed & 0x04)
		swapPairsTwice(ts, 0x0A80);
	if (seed & 0x08)
		swapPairsTwice(ts, 0x1F00);
	if (seed & 0x10)
		swapPairs(ts, 0x9088 + 4);
	if (seed & 0x20)
		swapPairs(ts, 0x9188);
	if (seed & 0x40)
		swapPairs(ts, 0x9688 + 4);
	if (seed & 0x01)
		swapPairs(ts, 0x9788);
}

} // namespace Ega

// What is done to the tiles of the CGA, which have four pixels in a byte
namespace Cga {

static void generateMasks(byte *ts, uint16 &seed) {
	int off = 0x7A00;

	for (int i = 0; i < 0x20; ++i) {
		seed = nextSeed(seed);

		put16(ts, off, seed & 0xAAAA);
		put16(ts, off + 0x80, seed & 0xAAAA);
		put16(ts, off + 0x40, seed & 0x5555);
		put16(ts, off + 0xC0, seed & 0x5555);
		off += 2;
	}
}

static void mergeTile(byte *ts, int dst, int mask, int src) {
	for (int i = 0; i < CGA_TILE; ++i)
		ts[dst + i] = (byte)((ts[dst + i] & (byte)~ts[mask + i]) | (ts[src + i] & ts[mask + i]));
}

static void xorTile(byte *ts, int dst, int mask, int noise) {
	for (int i = 0; i < CGA_TILE; ++i)
		ts[dst + i] ^= ts[noise + i] & ts[mask + i];
}

static void invertTiles(byte *ts, int off, int tiles) {
	for (int i = 0; i < tiles * CGA_TILE; ++i)
		ts[off + i] = (byte)~ts[off + i];
}

static void swapBytes(byte *ts, int off) {
	SWAP(ts[off + 1], ts[off + 9]);
}

static void swapBoth(byte *ts, int off) {
	swapBytes(ts, off);
	swapBytes(ts, off + 1);
}

static void animate(byte *ts, uint16 &seed) {
	generateMasks(ts, seed);

	// Water, three kinds of it, and lava
	shiftDown(ts, 0x0040, CGA_TILE, 4);
	shiftDown(ts, 0x0080, CGA_TILE, 4);
	shiftDown(ts, 0x00C0, CGA_TILE, 4);
	shiftDown(ts, 0x23C0, CGA_TILE, 4);

	for (int i = 0; i < 0x10; ++i)
		mergeTile(ts, 0x1800 + i * CGA_TILE, 0x1C00 + i * CGA_TILE, 0x00C0);

	mergeTile(ts, 0x4200, 0x4000, 0x7AC0);
	mergeTile(ts, 0x6D00, 0x4000, 0x7A40);

	// The water behind the bridges
	for (int i = 0; i < 4; ++i)
		mergeTile(ts, 0x0D00 + i * CGA_TILE, 0x3400 + i * CGA_TILE, 0x00C0);

	invertTiles(ts, 0x3400, 4);
	for (int i = 0; i < 4; ++i)
		mergeTile(ts, 0x3900 + i * CGA_TILE, 0x3400 + i * CGA_TILE, 0x00C0);
	invertTiles(ts, 0x3400, 4);

	// The sparkles of light
	for (int i = 0; i < 4; ++i)
		xorTile(ts, 0x2C00 + i * CGA_TILE, 0x3000 + i * CGA_TILE, 0x7A80);
	for (int i = 0; i < 4; ++i)
		xorTile(ts, 0x2F00 + i * CGA_TILE, 0x3300 + i * CGA_TILE, 0x7A80);
	xorTile(ts, 0x3780, 0x3080, 0x7AC0);

	// Flags and fireplaces
	if (seed & 0x01)
		swapBoth(ts, 0x0480);
	if (seed & 0x02)
		swapBytes(ts, 0x0508);
	if (seed & 0x04)
		swapBoth(ts, 0x0540);
	if (seed & 0x08)
		swapBoth(ts, 0x0F80);
	if (seed & 0x10)
		swapBytes(ts, 0x4844 + 1);
	if (seed & 0x20)
		swapBytes(ts, 0x48C4);
	if (seed & 0x40)
		swapBytes(ts, 0x4B44 + 1);
	if (seed & 0x01)
		swapBytes(ts, 0x4BC4);
}

} // namespace Cga

// The hands of the clock, which are set in the pictures of its two frames
namespace Clock {

static const uint16 EGA_ROW[12] = { 0x10, 0x10, 0x10, 0x18, 0x20, 0x20, 0x20, 0x20, 0x20, 0x18, 0x10, 0x10 };
static const uint16 EGA_COLUMN[12] = { 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3 };
static const byte EGA_MASK[12] = { 0xF0, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0xF0, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F };
static const uint16 CGA_ROW[12] = { 0x08, 0x08, 0x08, 0x0C, 0x10, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x08, 0x08 };
static const uint16 CGA_COLUMN[12] = { 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1 };
static const byte CGA_MASK[12] = { 0xC0, 0x30, 0x30, 0x30, 0x30, 0x30, 0xC0, 0x03, 0x03, 0x03, 0x03, 0x03 };

constexpr int EGA_CLOCK = 0x7D00;
constexpr int CGA_CLOCK = 0x3E80;

static void clearEga(byte *ts, int off) {
	static const byte OFFSETS[4] = { 0x03, 0x0B, 0x0C, 0x13 };

	for (int i = 0; i < 4; ++i)
		ts[off + OFFSETS[i]] = (byte)((ts[off + OFFSETS[i]] & 0xF0) | 0x04);

	ts[off + 0x04] = 0x44;
	ts[off + 0x14] = 0x44;
}

static void clearCga(byte *ts, int off) {
	ts[off + 1] = (byte)((ts[off + 1] & 0xFC) | 0x02);
	ts[off + 2] = 0xA0;
	ts[off + 5] = (byte)((ts[off + 5] & 0xFC) | 0x02);
	ts[off + 6] = (byte)((ts[off + 6] & 0xCF) | 0x20);
	ts[off + 9] = (byte)((ts[off + 9] & 0xFC) | 0x02);
	ts[off + 10] = 0xA0;
}

static void hand(byte *ts, bool cga, int position) {
	position %= 12;

	const int at = cga ? CGA_CLOCK + CGA_ROW[position] + CGA_COLUMN[position] : EGA_CLOCK + EGA_ROW[position] + EGA_COLUMN[position];
	const byte mask = cga ? CGA_MASK[position] : EGA_MASK[position];

	ts[at] |= mask;
	ts[at + (cga ? CGA_TILE : EGA_TILE)] |= mask;
}

} // namespace Clock

void TileAnimation::setClock(byte *tiles, uint size, bool cga, int hour, int minute) {
	if (size < (cga ? 0x8000U : 0x10000U))
		return;

	if (cga) {
		Clock::clearCga(tiles, Clock::CGA_CLOCK + 8);
		Clock::clearCga(tiles, Clock::CGA_CLOCK + CGA_TILE + 8);
	} else {
		Clock::clearEga(tiles, Clock::EGA_CLOCK + 0x10);
		Clock::clearEga(tiles, Clock::EGA_CLOCK + EGA_TILE + 0x10);
	}

	Clock::hand(tiles, cga, hour >= 12 ? hour - 12 : hour);
	Clock::hand(tiles, cga, minute / 5);
}

void TileAnimation::setLadderLines(byte *tiles, uint size, bool cga, bool apply) {
	if (size < (cga ? 0x8000U : 0x10000U))
		return;

	// A line of the top row is put over the last but one of the two pictures of the ladder, which is put back after
	static const int EGA_LINES[2][2] = { { 0x6470, 0x6400 }, { 0x8BF0, 0x8B80 } };
	static const int CGA_LINES[2][2] = { { 0x3238, 0x3200 }, { 0x45F8, 0x45C0 } };
	const int length = cga ? 4 : 8;

	for (int i = 0; i < 2; ++i) {
		const int to = cga ? CGA_LINES[i][0] : EGA_LINES[i][0];
		const int from = cga ? CGA_LINES[i][1] : EGA_LINES[i][1];

		if (apply) {
			memcpy(_ladderBackup[i], &tiles[to], length);
			memcpy(&tiles[to], &tiles[from], length);
		} else {
			memcpy(&tiles[to], _ladderBackup[i], length);
		}
	}
}

void TileAnimation::setEndingColors(byte *tiles, uint size, bool cga) {
	if (size < (cga ? 0x8000U : 0x10000U))
		return;

	if (cga) {
		// The first two colours of these are swapped
		static const uint16 TILES[22] = {
			0x1100, 0x1700, 0x1740, 0x2400, 0x2480, 0x2500, 0x2580, 0x26C0, 0x2AC0, 0x2B00, 0x2BC0,
			0x2C00, 0x2C40, 0x2FC0, 0x3700, 0x4200, 0x4380, 0x4680, 0x4E00, 0x4E40, 0x4E80, 0x4EC0
		};

		for (int i = 0; i < 22; ++i) {
			for (int j = 0; j < CGA_TILE; j += 2) {
				const uint16 value = get16(tiles, TILES[i] + j);
				put16(tiles, TILES[i] + j, (uint16)(((value & 0x5555) << 1) | ((value & 0xAAAA) >> 1)));
			}
		}
	} else {
		// These tiles are given green in place of their colours
		static const uint16 TILES[22] = {
			0x2200, 0x2E00, 0x2E80, 0x4800, 0x4900, 0x4A00, 0x4B00, 0x4D80, 0x5580, 0x5600, 0x5780,
			0x5800, 0x5880, 0x5F80, 0x6E00, 0x8400, 0x8700, 0x8D00, 0x9C00, 0x9C80, 0x9D00, 0x9D80
		};
		static const byte HIGH[16] = { 0x00, 0x50, 0x40, 0x40, 0x20, 0x10, 0x20, 0x70, 0x80, 0xC0, 0xC0, 0xC0, 0xA0, 0x90, 0xE0, 0xF0 };
		static const byte LOW[16] = { 0x00, 0x05, 0x04, 0x04, 0x02, 0x01, 0x02, 0x07, 0x08, 0x0C, 0x0C, 0x0C, 0x0A, 0x09, 0x0E, 0x0F };

		for (int i = 0; i < 22; ++i) {
			for (int j = 0; j < EGA_TILE; ++j) {
				const byte value = tiles[TILES[i] + j];
				tiles[TILES[i] + j] = HIGH[value >> 4] | LOW[value & 0xF];
			}
		}
	}
}

TileAnimation::TileAnimation() : _seed(SEED_START) {
}

void TileAnimation::reset() {
	_seed = SEED_START;
}

void TileAnimation::step(byte *tiles, uint size, bool cga) {
	if (cga) {
		if (size >= 0x8000)
			Cga::animate(tiles, _seed);
	} else if (size >= 0x10000) {
		Ega::animate(tiles, _seed);
	}
}

} // namespace Gfx
} // namespace Ultima5
} // namespace Ultima
