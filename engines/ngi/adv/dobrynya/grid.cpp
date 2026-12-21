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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

// MctlGrid_ctor (44CF20)
MctlGrid::MctlGrid(int width, int height) : Popovich::MctlGrid(width, height, width, height) {
}

// MctlGrid_attachObject (44D2F0)
void MctlGrid::attachObject(AniObject *ani) {
	Popovich::MctlGrid::attachObject(ani);

	if (getObjIndex(static_cast<uint16>(ani->_id)) >= 0)
		Popovich::heroYOffset = _clickOffsetY;
}

Common::Point MctlGrid::aniPos(AniObject *ani) const {
	return ani->getPos();
}

// MctlGrid_loadXml (44FDE0)
int MctlGrid::loadXml(GameVar *var) {
	const int cellY = var->getAttrAsInt("cellY");
	const int cellX = var->getAttrAsInt("cellX");

	setCellSize(cellX, cellY);

	const int height = cellY * var->getAttrAsInt("NumCellsY");

	setGridSize(cellX * var->getAttrAsInt("NumCellsX"), height);

	_clickOffsetY = var->getAttrAsInt("nClickOffsetY");

	clearCells();

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), "CELLS")) {
			const int from = child->getAttrAsInt("iFrom");
			const int number = child->getAttrAsInt("iNumber");
			const int value = child->getAttrAsInt("iValue");

			for (int i = from; i < from + number; i++) {
				// guard: the original does not test the range
				if (i >= 0 && i < static_cast<int>(_cells.size()))
					_cells[i] = value;
			}
		}

		if (!scumm_stricmp(child->_varName.c_str(), "ANIDESC"))
			loadAniDesc(child);
	}

	return 1;
}

// MctlGrid_pointToCellFraction (450390)
int MctlGrid::pointToCellFraction(int x, int y, int *cell, float *fraction) {
	int result = 0;
	const Common::Point found = pointToCell(x, y);

	// guard: the original writes the second element without testing the pointers
	if (cell) {
		cell[0] = -1;
		cell[1] = -1;
	}

	if (fraction) {
		fraction[0] = -1.0f;
		fraction[1] = -1.0f;
	}

	if (found.x == -1)
		return result;

	result = 1;

	if (cell) {
		cell[0] = found.x;
		cell[1] = found.y;
	}

	if (!fraction)
		return result;

	const Common::Point center = cellCenter(found.x, found.y);

	fraction[0] = static_cast<double>(x - (_cellWidth / -2 + center.x)) / static_cast<double>(_cellWidth);
	fraction[1] = static_cast<double>(y - (_cellHeight / -2 + center.y)) / static_cast<double>(_cellHeight);

	return 1;
}

// MctlGrid_cellFractionToPoint (450470)
int MctlGrid::cellFractionToPoint(int *point, int col, int row, float fractionX, float fractionY) {
	float x = (static_cast<double>(col) + fractionX) * static_cast<double>(_cellWidth);
	float y = (static_cast<double>(row) + fractionY) * static_cast<double>(_cellHeight);

	if (!point)
		return 0;

	point[0] = round_float(x);
	point[1] = round_float(y);

	return 1;
}

} // End of namespace Dobrynya

} // End of namespace NGI
