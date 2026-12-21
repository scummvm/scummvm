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

#ifndef NGI_ADV_ANIGAMES_MODEL_EQUIPMENT_H
#define NGI_ADV_ANIGAMES_MODEL_EQUIPMENT_H

#include "common/array.h"
#include "common/stream.h"
#include "ngi/adv/anigames/model/gameclock.h"

namespace NGI {

namespace AniGames {

class IniFile;

// The equipment of a patrol (equip.cod, table 47E150 with 60 bytes a record, Equip_loadCod 433BA0)
struct EquipInfo {
	const char *_name;
	// the row of the grid that holds it, 0 for its own one
	int _row;
	// the item can be bought again while it is in the grid, the place of it in a series of three
	bool _renewable = false;
	int _tier = 0;
	// the item is offered in the shop of the equipment dialog
	bool _shop = true;

	int _max = 0;
	// how many of it a patrol starts with, by the difficulty
	int _count = 0;
	int _onceCost = 0;
	int _yearCost = 0;
	int _lifeYears = 0;
	float _effect = 0;
};

class Equipment {
public:
	enum {
		kItems = 18
	};

	Equipment();

	// Equip_loadCod (433BA0): the default count is the one of the difficulty
	void load(const IniFile &equip, int difficulty);

	// Equip_get (433B90)
	const EquipInfo &get(int index) const { return _items[index]; }

private:
	EquipInfo _items[kItems];
};

// The 18 rows of 10 places of a patrol (EquipGrid 433680)
class EquipGrid {
public:
	enum {
		kRows = 18,
		kColumns = 10
	};

	// a place: the item (-1 for none) and the day it was put in
	struct Slot {
		int _date = 0;
		int _item = -1;
	};

	EquipGrid(const Equipment *equipment, const GameClock *clock);

	Slot &slot(int row, int column) { return _slots[row * kColumns + column]; }
	const Slot &slot(int row, int column) const { return _slots[row * kColumns + column]; }

	// EquipSlot_age (433020): the item is new today
	void renew(Slot &slot, int item) const;
	// EquipSlot_remainingFraction (433060), EquipSlot_isExpired (4330C0)
	// EquipSlot_isNearlyExpired (433130)
	double remaining(const Slot &slot) const;
	bool isExpired(const Slot &slot) const;
	bool isNearlyExpired(const Slot &slot) const;

	// EquipGrid_hasNearlyExpired (433970)
	bool hasNearlyExpired() const;
	// EquipGrid_countLive (4339E0): the price of the items that are nearly expired
	int priceNearlyExpired() const;
	// EquipGrid_findFreeSlot (433A80): the items that are nearly expired are new today
	void renewNearlyExpired();

	// EquipGrid_recalcAndNotify (4338C0): the places of the other grid, then the sums
	void copyFrom(const EquipGrid &other);
	// EquipGrid_recalc (4337E0)
	void recalc();
	// MapObject1_equipTick (43AC60): the places of the start equipment
	void reset();

	float effect() const { return _effect; }
	int yearCost() const { return _yearCost; }
	int value() const { return _value; }

	// EquipGrid_serialize (433920)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	const Equipment *_equipment;
	const GameClock *_clock;
	Slot _slots[kRows * kColumns];
	float _effect = 0;
	int _yearCost = 0;
	int _value = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
