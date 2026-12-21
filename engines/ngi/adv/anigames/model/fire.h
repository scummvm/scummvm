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

#ifndef NGI_ADV_ANIGAMES_MODEL_FIRE_H
#define NGI_ADV_ANIGAMES_MODEL_FIRE_H

#include "ngi/adv/anigames/model/mapobjects.h"

namespace NGI {

namespace AniGames {

// The fires and epizootics of the map: they pick the cells and start the event objects
class Fire {
public:
	// the record of an event that starts a fire (the dwords +100 to +116 of the scenario events)
	struct Start {
		// 1 a fire on the first stage, 2 on the second
		int _mode = 0;
		int _x = 0;
		int _y = 0;
		int _chosen = 0;
		// the fire stays on its cell
		int _stay = 0;
	};

	Fire(MapObjects *objects, Random *random) : _objects(objects), _random(random) {}

	// Grid_hasFireTarget (441810): some cell is in an overflow zone
	bool hasTarget();
	// Fire_findTarget (441870): the epizootic starts on the cells of the zones
	void findTarget();
	// Fire_start (4419B0): the cell of the fire is chosen
	bool start(Start &event);
	// Fire_startB (441A30): the fire spreads from the cell
	void spread(const Start &event);
	// Epizootic_apply (4398B0)
	void applyEpizootic();

private:
	// Grid_randomCell (441C00)
	bool randomCell(int *x, int *y);
	// Fire_spread (441AE0)
	void burn(int x, int y);

	MapObjects *_objects;
	Random *_random;

	// dword_4830AC: the flags of the zones with cells, dword_4830B0: the flag of the cells that burn
	uint32 _zoneFlags = 0;
	uint32 _burnMask = 0;
	MapObject *_object = nullptr;
	bool _stay = false;
	bool _chain = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
