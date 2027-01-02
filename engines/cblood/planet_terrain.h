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

#ifndef CBLOOD_PLANET_TERRAIN_H
#define CBLOOD_PLANET_TERRAIN_H

#include "cblood/planet_state.h"

namespace CBlood {
namespace Planet {

enum Variation {
	kLevelNoise,
	kQuarterNoise,
	kSubtractNoise
};

enum TerrainStage {
	kSparse,
	kEdges,
	kRefined,
	kShifted,
	kWarped
};

class Terrain {
public:
	enum {
		kWidth = 64,
		kHeight = 256,
		kArea = kWidth * kHeight,
		kHeader = 2 * sizeof(uint16),
		kScratch = kArea + kWidth + 1,
		kStorage = kHeader + kScratch + kHeight
	};

	Terrain(byte *memory, byte *state, uint16 coordinates, uint32 &seed, Variation variation);

	uint16 seedGrid();
	void refineEdges();
	void refineGrid();
	void shiftBands();
	void warpColumns();

private:
	struct Grid {
		int columns, rows, dx, dy;

		void splitColumns() {
			columns *= 2;
			dx /= 2;
		}

		void splitRows() {
			rows *= 2;
			dy /= 2;
		}
	};

	void midpoint(int offset, int stride, int shift, bool clearHighByte);
	void splitAcross(const Grid &grid, int firstRow, int rows, int shift);
	void splitDown(const Grid &grid, int firstColumn, int columns, int shift);
	void writeSize(const Grid &grid);

	byte *_memory;
	byte *_field;
	byte *_state;
	uint16 _coordinates;
	uint32 &_seed;
	Variation _variation;
	Grid _initial;
	uint16 _midpoint = 0;
	uint16 _warp = 0;
	uint16 _flags = 0;
};

template<class Checkpoint>
void terrain(byte *memory, byte *state, uint16 coordinates, uint32 &seed, uint16 &palette, Checkpoint checkpoint,
		Variation variation = kLevelNoise) {
	Terrain surface(memory, state, coordinates, seed, variation);
	palette = surface.seedGrid();
	checkpoint(kSparse);
	surface.refineEdges();
	checkpoint(kEdges);
	surface.refineGrid();
	checkpoint(kRefined);
	surface.shiftBands();
	checkpoint(kShifted);
	surface.warpColumns();
	checkpoint(kWarped);
}

} // namespace Planet
} // namespace CBlood

#endif
