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
#include "ngi/anihandler.h"
#include "ngi/statics.h"

namespace NGI {

// AniHandler_attachObject (43FD20)
void AniHandler::attachObject(AniObject *ani) {
	int idx = getIndex(ani->_id);

	if (idx == -1) {
		_items.push_back(MGMItem());
		_items.back().objId = ani->_id;
		idx = _items.size() - 1;
	}

	resetData(idx, ani);
}

// AniHandler_resetData (43FB60): the matrix of the transitions is square, one per pair of statics
void AniHandler::resetData(int idx, AniObject *ani) {
	_items[idx].transitions.clear();
	_items[idx].statics.clear();
	_items[idx].movements.clear();
	_items[idx].visitedMovements.clear();

	for (uint i = 0; i < ani->_staticsList.size(); i++)
		_items[idx].statics.push_back(ani->_staticsList[i]);

	for (uint i = 0; i < ani->_movements.size(); i++) {
		_items[idx].movements.push_back(ani->_movements[i]);
		_items[idx].visitedMovements.push_back(0);
	}

	for (uint i = 0; i < ani->_staticsList.size() * ani->_staticsList.size(); i++)
		_items[idx].transitions.push_back(MGMSubItem());
}

} // End of namespace NGI
