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

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

// GameVar_getAttrAsInt (439670): a missing node or attribute is 0
static int attrInt(GameVar *node, const char *name) {
	return node ? node->getAttrAsInt(name) : 0;
}

// GridObject_ctor (42B460)
GridObject::GridObject() {
	_cellWidth = 0;
	_cellHeight = 0;
	_xCells = 0;
}

// the virtual setPos (42B180)
void GridObject::setPos(int x, int y) {
	_x = static_cast<float>(x);
	_y = static_cast<float>(y);
}

// GridObject_loadFromVar (42B4E0)
bool GridObject::loadFromVar(GameVar *node) {
	_id = static_cast<int16>(attrInt(node, "id"));

	// GridObject_loadFromVar (42C780): the comment of the editor is the name of the object
	if (g_ngi->usesEngine2006()) {
		const char *comment = node ? node->getAttrAsString("szComment") : nullptr;

		_title = comment ? comment : "";
	}

	const int posY = attrInt(node, "ptPosY");
	const int posX = attrInt(node, "ptPosX");
	setPos(posX, posY);
	_z = static_cast<float>(attrInt(node, "nZ"));
	_cellWidth = attrInt(node, "csCellX");
	_cellHeight = attrInt(node, "csCellY");
	_xCells = attrInt(node, "nXCells");

	const int dataSize = attrInt(node, "nDataSize");
	_cells.clear();
	_cells.resize(dataSize > 0 ? dataSize : 0);

	_flags = attrInt(node, "dwFlags");
	_objectFlags = attrInt(node, "dwPersistFlags");

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (child->_varName != "DATA")
			continue;

		const int value = attrInt(child, "nValue");

		for (uint i = attrInt(child, "iStart"); i <= static_cast<uint>(attrInt(child, "iEnd")); i++) {
			// the original writes without a test
			if (i < _cells.size())
				_cells[i] = value;
		}
	}

	return true;
}

// GridObject_getCellValue (42B770)
int GridObject::getCellValue(int x, int y) const {
	const int posX = static_cast<int>(_x);
	const int posY = static_cast<int>(_y);

	if (x < posX || y < posY)
		return 0;

	// guard: the original divides by the cell size without a test
	if (_cellWidth <= 0 || _cellHeight <= 0)
		return 0;

	const int column = (x - posX) / _cellWidth;

	if (column > _xCells - 1)
		return 0;

	const int row = (y - posY) / _cellHeight;
	const int index = row * _xCells + column;

	if (index >= static_cast<int>(_cells.size()))
		return 0;

	return _cells[index];
}

GridObjectList::~GridObjectList() {
	clear();
}

// GridObjectList_clear (42B890)
void GridObjectList::clear() {
	for (uint i = 0; i < _list.size(); i++)
		delete _list[i];

	_list.clear();
}

// GridObjectList_getById (42B8C0)
GridObject *GridObjectList::getById(int16 id) const {
	for (uint i = 0; i < _list.size(); i++) {
		if (static_cast<int16>(_list[i]->_id) == id)
			return _list[i];
	}

	return nullptr;
}

// GridObjectList_loadFromVar (42B900)
bool GridObjectList::loadFromVar(GameVar *node) {
	clear();

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (child->_varName != "GRIDOBJECT")
			continue;

		GridObject *grid = new GridObject();

		grid->loadFromVar(child);
		_list.push_back(grid);
	}

	return true;
}

} // End of namespace Popovich

} // End of namespace NGI
