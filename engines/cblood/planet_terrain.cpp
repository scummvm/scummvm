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

#include "cblood/planet.h"

namespace CBlood {
namespace Planet {

enum {
	kPaletteMask = 0x1ff,
	kGridLevelMask = 3,
	kBandShiftMask = 31,
	kSampleMask = 0x1c,
	kShiftBands = 0x1000,
	kReverseBands = 0x0800,
	kWarpThreshold = 32,
	kWarpDirection = 0x8000,
	kWarpMagnitude = 7
};

Terrain::Terrain(byte *memory, byte *state, uint16 coordinates, uint32 &seed, Variation variation)
	: _memory(memory),
	  _field(memory + kHeader),
	  _state(state),
	  _coordinates(coordinates),
	  _seed(seed),
	  _variation(variation) {}

uint16 Terrain::seedGrid() {
	WRITE_BE_UINT16(_state + kCoordinates, _coordinates);
	_seed = READ_BE_UINT32(_state + kSelection);

	const uint16 color = nextRandom(_seed);
	_flags = nextRandom(_seed);
	uint16 samples[3];
	for (uint16 &sample : samples)
		sample = nextRandom(_seed);

	const uint16 level = nextRandom(_seed) & kGridLevelMask;
	const uint16 shift = color & kBandShiftMask;

	WRITE_BE_UINT16(_state + kGridLevel, level);
	byte *output = _state + kTerrainSamples;
	for (int i = ARRAYSIZE(samples) - 1; i >= 0; --i) {
		WRITE_BE_UINT16(output, i ? samples[i] & kSampleMask : samples[i]);
		output += sizeof(uint16);
	}

	WRITE_BE_UINT16(_state + kTerrainFlags, _flags);
	WRITE_BE_UINT16(_state + kBandShift, shift);
	WRITE_BE_UINT16(_state + kTerrainShift, shift << 8);

	if ((byte)_flags <= kWarpThreshold) {
		_warp = _flags & (kWarpDirection | kWarpMagnitude);
		if (_warp & kWarpDirection)
			_warp = kWarpDirection | (byte)-_warp;
	}

	WRITE_BE_UINT16(_state + kTerrainWarp, _warp);
	_initial.columns = 1 << level;
	_initial.rows = (kHeight / kWidth) << level;
	_initial.dx = kWidth / _initial.columns;
	_initial.dy = kArea / _initial.rows;

	for (int row = 0; row <= _initial.rows; ++row)
		for (int column = 0; column <= _initial.columns; ++column)
			_field[row * _initial.dy + column * _initial.dx] = (uint16)nextRandom(_seed) >> 6;

	return color & kPaletteMask;
}

void Terrain::midpoint(int offset, int stride, int shift, bool clearHighByte) {
	const uint16 high = (uint32)(_seed >> 16) * _coordinates + 1;
	_seed = ((uint32)high << 16) | (uint16)_seed;

	const byte average = (_field[offset] + _field[offset + stride]) >> 1;
	_midpoint = (clearHighByte ? 0 : _midpoint & 0xff00) | average;

	if (_variation == kSubtractNoise)
		_midpoint = (_midpoint & 0xff00) | (byte)(_midpoint - (high & 7));
	else
		_midpoint += (int8)high >> (_variation == kQuarterNoise ? 2 : shift);

	if ((int16)_midpoint < 0)
		_midpoint = 0;
	else if (_midpoint > 255)
		_midpoint = 0xffff;

	_field[offset + stride / 2] = (byte)_midpoint;
}

void Terrain::splitAcross(const Grid &grid, int firstRow, int rows, int shift) {
	for (int row = firstRow; row < firstRow + rows; ++row)
		for (int column = 0; column < grid.columns; ++column)
			midpoint(row * grid.dy + column * grid.dx, grid.dx, shift, true);
}

void Terrain::splitDown(const Grid &grid, int firstColumn, int columns, int shift) {
	for (int column = firstColumn; column < firstColumn + columns; ++column)
		for (int row = 0; row < grid.rows; ++row)
			midpoint(column * grid.dx + row * grid.dy, grid.dy, shift, false);
}

void Terrain::refineEdges() {
	Grid grid = _initial;
	int shift = 0;
	while (grid.dx > 1) {
		_field[kWidth] = _field[0];
		WRITE_BE_UINT16(_memory, grid.columns);
		splitAcross(grid, 0, 1, shift++);
		grid.splitColumns();
	}

	memcpy(_field + kArea, _field, kWidth);
	grid = _initial;
	shift = 0;
	while (grid.dy > kWidth) {
		WRITE_BE_UINT16(_memory + 2, grid.rows);
		splitDown(grid, 0, 1, shift++);
		grid.splitRows();
	}
}

void Terrain::writeSize(const Grid &grid) {
	WRITE_BE_UINT16(_memory, grid.columns);
	WRITE_BE_UINT16(_memory + 2, grid.rows);
}

void Terrain::refineGrid() {
	Grid grid = _initial;
	int shift = 0;
	while (grid.dx > 1) {
		writeSize(grid);
		splitAcross(grid, 1, grid.rows - 1, shift);
		grid.splitColumns();

		writeSize(grid);
		splitDown(grid, 1, grid.columns - 1, ++shift);
		grid.splitRows();
	}
}

void Terrain::shiftBands() {
	WRITE_BE_UINT32(_state + kScanCountdown, READ_BE_UINT32(_state + kScanCountdown) - 1);
	if (!(_flags & kShiftBands))
		return;

	const bool reverse = _flags & kReverseBands;
	int cursor = reverse ? kArea + kWidth : 0;
	int displacement = reverse ? -2 : 1;
	for (int band = 0; band < kWidth; ++band) {
		for (int i = 0; i < kHeight; ++i) {
			const byte value = _field[cursor + displacement];
			if (reverse)
				_field[--cursor] = value;
			else
				_field[cursor++] = value;
		}

		displacement += reverse ? -1 : 1;
	}
}

void Terrain::warpColumns() {
	if (!_warp)
		return;

	byte *scratch = _field + kScratch;
	byte index = 0;
	for (int column = 1; column < kWidth; ++column) {
		for (int row = 0; row < kHeight; ++row)
			scratch[row] = _field[column + row * kWidth];

		index += _warp;
		for (int row = 0; row < kHeight; ++row)
			_field[column + row * kWidth] = scratch[index++];
	}
}

} // namespace Planet
} // namespace CBlood
