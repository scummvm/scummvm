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

#include "common/algorithm.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/barney/barny7th.h"

namespace Topgun {

int32 Barny7thPlugin::gridCreate(int32 rows, int32 columns) {
	if (rows < 0 || columns < 0 || (int64)rows * columns > kBarny7thMaxListEntries) {
		warning("Barny7thPlugin::gridCreate(): a grid of %d rows and %d columns is not valid", rows, columns);
		return 0;
	}

	_context->grids.push_back(BarnyGrid());

	BarnyGrid &grid = _context->grids.back();
	grid.handle = ++_lastHandle;
	grid.rows = rows;
	grid.columns = columns;
	grid.entries.resize(rows * columns);

	return grid.handle;
}

int32 Barny7thPlugin::gridClear(int32 handle) {
	BarnyGrid *grid = findGrid(handle);
	if (!grid)
		return 0;

	Common::fill(grid->entries.begin(), grid->entries.end(), 0);
	return 1;
}

int32 Barny7thPlugin::gridDelete(int32 handle) {
	for (Common::List<BarnyGrid>::iterator grid = _context->grids.begin(); grid != _context->grids.end(); ++grid) {
		if (grid->handle == handle) {
			_context->grids.erase(grid);
			return 1;
		}
	}

	warning("Barny7thPlugin::gridDelete(): the grid %d does not exist", handle);
	return 0;
}

int32 Barny7thPlugin::gridSetEntry(int32 handle, uint32 row, uint32 column, int32 value) {
	BarnyGrid *grid = findGrid(handle);
	if (!grid)
		return 0;

	uint32 index = grid->columns * row + column;
	if (index >= grid->entries.size()) {
		warning("Barny7thPlugin::gridSetEntry(): the entry %d, %d is outside the grid %d", (int32)row, (int32)column, handle);
		return 1;
	}

	grid->entries[index] = value;
	return 1;
}

int32 Barny7thPlugin::gridGetEntry(int32 handle, uint32 row, uint32 column) {
	BarnyGrid *grid = findGrid(handle);
	if (!grid)
		return 0;

	return readGridEntry(*grid, grid->columns * row + column);
}

int32 Barny7thPlugin::gridEnumerate(int32 handle, int32 script) {
	if (script == 0)
		return 0;

	BarnyGrid *grid = findGrid(handle);
	if (!grid)
		return 0;

	for (uint32 row = 0; grid && row < grid->rows; row++) {
		for (uint32 column = 0; grid && column < grid->columns; column++) {
			int32 value = readGridEntry(*grid, column + row * grid->columns);
			if (value == 0)
				continue;

			int32 arguments[] = { (int32)row, (int32)column, value };
			_host->runMessage(script, arguments, ARRAYSIZE(arguments));

			grid = findGrid(handle);
		}
	}

	return 1;
}

int32 Barny7thPlugin::gridSurrounding(int32 handle, uint32 row, uint32 column) {
	BarnyGrid *grid = findGrid(handle);
	if (!grid)
		return 0;

	uint32 columns = grid->columns;
	int32 neighbors = 0;

	if (row != 0) {
		if (column != 0 && readGridEntry(*grid, columns * (row - 1) + column - 1) != 0)
			neighbors = kBarnyGridUpLeft;

		if (readGridEntry(*grid, columns * (row - 1) + column) != 0)
			neighbors |= kBarnyGridUp;

		if (columns > column + 1 && readGridEntry(*grid, columns * (row - 1) + column + 1) != 0)
			neighbors |= kBarnyGridUpRight;
	}

	if (column != 0 && readGridEntry(*grid, columns * row + column - 1) != 0)
		neighbors |= kBarnyGridLeft;

	if (columns > column + 1 && readGridEntry(*grid, columns * row + column + 1) != 0)
		neighbors |= kBarnyGridRight;

	if (grid->rows > row + 1) {
		if (column != 0 && readGridEntry(*grid, columns * (row + 1) + column - 1) != 0)
			neighbors |= kBarnyGridDownLeft;

		if (readGridEntry(*grid, columns * (row + 1) + column) != 0)
			neighbors |= kBarnyGridDown;

		if (columns > column + 1 && readGridEntry(*grid, columns * (row + 1) + column + 1) != 0)
			neighbors |= kBarnyGridDownRight;
	}

	return neighbors;
}

BarnyGrid *Barny7thPlugin::findGrid(int32 handle) {
	if (_context) {
		for (Common::List<BarnyGrid>::iterator grid = _context->grids.begin(); grid != _context->grids.end(); ++grid) {
			if (grid->handle == handle)
				return &(*grid);
		}
	}

	warning("Barny7thPlugin::findGrid(): the grid %d does not exist", handle);
	return nullptr;
}

int32 Barny7thPlugin::readGridEntry(const BarnyGrid &grid, uint32 index) const {
	if (index >= grid.entries.size()) {
		warning("Barny7thPlugin::readGridEntry(): the entry %d is outside the grid %d", (int32)index, grid.handle);
		return 0;
	}

	return grid.entries[index];
}

} // End of namespace Topgun
