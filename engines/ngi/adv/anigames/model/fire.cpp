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

#include "ngi/adv/anigames/model/fire.h"

namespace NGI {

namespace AniGames {

// the zones of the prey (table 470E34): the overflow flag of the cells, the flag of the epizootic,
// the flag of the stage that follows
static const struct {
	uint32 _zone;
	uint32 _epizootic;
	uint32 _stage;
} kZones[3] = {
	{ 0x400000, 0x2000000, 0x10000000 },
	{ 0x800000, 0x4000000, 0x20000000 },
	{ 0x1000000, 0x8000000, 0x40000000 }
};

// Grid_hasFireTarget (441810)
bool Fire::hasTarget() {
	Grid *grid = _objects->env()._grid;

	_zoneFlags = 0;

	for (Cell *cell = grid->first(); cell; cell = cell->_next) {
		for (int i = 0; i < 3; i++) {
			if (kZones[i]._zone & cell->_flags)
				_zoneFlags |= kZones[i]._epizootic;
		}
	}

	return _zoneFlags != 0;
}

// Fire_findTarget (441870)
void Fire::findTarget() {
	MapObject *object = _objects->find(MapObject::kEpizootic, 0, MapObject::kRunning);

	if (!object)
		return;

	Grid *grid = _objects->env()._grid;

	object->_cells.clear();

	for (int y = 0; y < Grid::kSize; y++) {
		for (int x = 0; x < Grid::kSize; x++) {
			const uint32 flags = grid->cell(x, y)->_flags;

			if (flags & (kZones[0]._zone | kZones[1]._zone | kZones[2]._zone)) {
				CellPos pos;

				pos._x = x;
				pos._y = y;
				object->_cells.push_back(pos);
			}
		}
	}

	object->_param = _zoneFlags;
	object->start();
}

// Grid_randomCell (441C00)
bool Fire::randomCell(int *x, int *y) {
	Grid *grid = _objects->env()._grid;
	int count = 0;

	for (Cell *cell = grid->first(); cell; cell = cell->_next) {
		if ((cell->_flags & _burnMask) && !(cell->_flags & kCellBurning))
			count++;
	}

	if (!count)
		return false;

	int pick = _random->next() % count;

	for (int row = 0; row < Grid::kSize; row++) {
		for (int column = 0; column < Grid::kSize; column++) {
			const uint32 flags = grid->cell(column, row)->_flags;

			if ((flags & _burnMask) && !(flags & kCellBurning)) {
				if (pick-- == 0) {
					*x = column;
					*y = row;

					return true;
				}
			}
		}
	}

	return false;
}

// Fire_start (4419B0)
bool Fire::start(Start &event) {
	_burnMask = event._mode != 1 ? 16 : 8;

	if (!randomCell(&event._x, &event._y))
		return false;

	if (event._mode == 2 && (_objects->env()._grid->cell(event._x, event._y)->_flags & kCellStatusA) && !event._chosen) {
		event._chosen = 1;

		return true;
	}

	event._chosen = 0;

	return false;
}

// Fire_startB (441A30)
void Fire::spread(const Start &event) {
	_burnMask = event._mode != 1 ? 16 : 8;
	_stay = event._stay != 0;
	_chain = _objects->find(MapObject::kFireTeam, MapObject::kRunning, 0) != nullptr;
	_object = _objects->find(MapObject::kFire, 0, MapObject::kRunning);

	if (!_object)
		return;

	_object->_cells.clear();
	burn(event._x, event._y);
	_object->buildBorder();
	_object->start();
}

// Fire_spread (441AE0)
void Fire::burn(int x, int y) {
	Grid *grid = _objects->env()._grid;

	for (;;) {
		Cell *cell = grid->cell(x, y);

		if (!(_burnMask & cell->_flags) || (cell->_flags & kCellBurning))
			return;

		CellPos pos;

		pos._x = x;
		pos._y = y;
		_object->_cells.push_back(pos);
		cell->_flags |= kCellBurning;

		if (_chain || (cell->_flags & kCellStatusB) || _stay)
			return;

		if (cell->_neighbour[0])
			burn(x, y - 1);

		if (cell->_neighbour[4])
			burn(x, y + 1);

		if (cell->_neighbour[6])
			burn(x - 1, y);

		if (!cell->_neighbour[2])
			return;

		x++;
	}
}

// Epizootic_apply (4398B0)
void Fire::applyEpizootic() {
	Grid *grid = _objects->env()._grid;

	for (Cell *cell = grid->first(); cell; cell = cell->_next) {
		if (!(cell->_flags & (kCellOverflowMusk | kCellOverflowRoe | kCellOverflowDeer)))
			continue;

		for (int i = 0; i < 3; i++) {
			if (cell->_flags & kZones[i]._zone)
				cell->_flags |= kZones[i]._stage;
		}
	}
}

} // End of namespace AniGames

} // End of namespace NGI
