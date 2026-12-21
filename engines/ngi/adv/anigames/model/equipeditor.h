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

#ifndef NGI_ADV_ANIGAMES_MODEL_EQUIPEDITOR_H
#define NGI_ADV_ANIGAMES_MODEL_EQUIPEDITOR_H

#include "ngi/adv/anigames/model/equipment.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/mapobjects.h"

namespace NGI {

namespace AniGames {

// The copy of the equipment of a patrol that the player works on (Equip 482CA0, ctor 432760)
class EquipEditor {
public:
	EquipEditor(const Equipment *equipment, const MathConstants *math, const GameClock *clock, Funds *funds, MapObjects *objects);

	EquipGrid &grid() { return _grid; }
	// +8: the patrol whose equipment is edited
	MapObject *object() const { return _object; }

	// Equip_reset (432800): the copy takes the equipment of the object with the index
	void reset(int objectIndex);
	// Equip_apply (432850)
	void apply();
	// the code at 432870: the equipment of the object becomes the one of the copy
	void commit();
	// Equip_efficiency (432880)
	double efficiency() const;
	// Equip_poacherEffect (434B20): the gain of the changed equipment over the one of the object
	double poacherEffect() const;

	// Equip_canBuy (4347B0): the item and the place (-1 for all places of the row)
	bool canBuy(int item, int slot);
	// Equip_buy (4348F0): the item of the series that the player took
	void buy(int choice);

	// the state that Equip_canBuy leaves for Equip_buy (482F00 to 482F14)
	bool _all = false;
	bool _found = false;
	int _count = 0;
	int _chain[Equipment::kItems] = { 0 };
	int _slot = 0;

private:
	const Equipment *_equipment;
	const MathConstants *_math;
	Funds *_funds;
	MapObjects *_objects;
	EquipGrid _grid;
	MapObject *_object = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
