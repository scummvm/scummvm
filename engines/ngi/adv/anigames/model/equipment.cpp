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

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/equipment.h"
#include "ngi/adv/anigames/model/fpu.h"

namespace NGI {

namespace AniGames {

static const struct {
	const char *_name;
	int _row;
	bool _renewable;
	int _tier;
} kEquipNames[Equipment::kItems] = {
	{ "track", 0, true, 0 }, { "jeep1", 0, true, 1 }, { "jeep2", 1, true, 3 }, { "snowm", 0, true, 0 }, { "cross", 0, true, 0 },
	{ "helic", 0, false, 0 }, { "hedge", 0, true, 0 }, { "pistl", 0, true, 0 }, { "rifle", 0, true, 1 }, { "carab", 8, true, 2 },
	{ "autog", 8, true, 3 }, { "rdio1", 0, true, 1 }, { "rdio2", 11, true, 3 }, { "fmbas", 0, true, 0 }, { "ntvis", 0, true, 0 },
	{ "suits", 0, false, 0 }, { "study", 0, false, 0 }, { "persn", 0, false, 0 }
};

Equipment::Equipment() {
	for (int i = 0; i < kItems; i++) {
		_items[i]._name = kEquipNames[i]._name;
		_items[i]._row = kEquipNames[i]._row;
		_items[i]._renewable = kEquipNames[i]._renewable;
		_items[i]._tier = kEquipNames[i]._tier;
		_items[i]._shop = i != 17;
	}
}

// Equip_loadCod (433BA0)
void Equipment::load(const IniFile &equip, int difficulty) {
	for (int i = 0; i < kItems; i++) {
		EquipInfo &item = _items[i];
		int defaults[3];

		item._effect = equip.getFloat(item._name, "eff");
		item._max = equip.getInt(item._name, "max");
		item._onceCost = equip.getInt(item._name, "once_cost");
		item._yearCost = equip.getInt(item._name, "year_cost");
		item._lifeYears = equip.getInt(item._name, "life_time");
		equip.getTriple(item._name, "default", defaults);
		item._count = defaults[difficulty < 0 || difficulty > 2 ? 0 : difficulty];
	}
}

EquipGrid::EquipGrid(const Equipment *equipment, const GameClock *clock) : _equipment(equipment), _clock(clock) {
}

// EquipSlot_age (433020)
void EquipGrid::renew(Slot &slot, int item) const {
	slot._item = item;
	slot._date = _clock->totalDays();
}

// EquipSlot_remainingFraction (433060)
double EquipGrid::remaining(const Slot &slot) const {
	const int age = _clock->totalDays() - slot._date;
	const int life = 365 * _equipment->get(slot._item)._lifeYears;

	if (life - age <= 0)
		return 0.0;

	return (double)(life - age) / (double)life;
}

// EquipSlot_isExpired (4330C0)
bool EquipGrid::isExpired(const Slot &slot) const {
	const int age = _clock->totalDays() - slot._date;
	const int life = 365 * _equipment->get(slot._item)._lifeYears;

	return life - age <= 0 || (double)(life - age) / (double)life == 0.0;
}

// EquipSlot_isNearlyExpired (433130)
bool EquipGrid::isNearlyExpired(const Slot &slot) const {
	const int age = _clock->totalDays() - slot._date;
	const int life = 365 * _equipment->get(slot._item)._lifeYears;

	return life - age <= 0 || (double)(life - age) / (double)life < 0.2;
}

// EquipGrid_recalcAndNotify (4338C0)
void EquipGrid::copyFrom(const EquipGrid &other) {
	for (int i = 0; i < kRows * kColumns; i++)
		_slots[i] = other._slots[i];

	recalc();
}

// EquipGrid_recalc (4337E0)
void EquipGrid::recalc() {
	_effect = 0;
	_yearCost = 0;
	_value = 0;

	for (int row = 0; row < kRows; row++) {
		for (int column = 0; column < kColumns; column++) {
			const Slot &place = slot(row, column);

			if (place._item == -1 || isExpired(place))
				continue;

			const EquipInfo &info = _equipment->get(place._item);

			_effect = (float)((double)info._effect + _effect);
			_yearCost += info._yearCost;
			_value += roundToInt(remaining(place) * (double)(float)info._onceCost);
		}
	}
}

// MapObject1_equipTick (43AC60)
void EquipGrid::reset() {
	for (int i = 0; i < kRows * kColumns; i++)
		_slots[i]._item = -1;

	for (int item = 0; item < Equipment::kItems; item++) {
		const EquipInfo &info = _equipment->get(item);
		const int row = info._row ? info._row : item;
		int count = info._count;

		for (int column = 0; column < kColumns; column++) {
			if (count-- > 0)
				renew(slot(row, column), item);
		}
	}

	recalc();
}

// EquipGrid_serialize (433920)
void EquipGrid::save(Common::WriteStream &stream) const {
	for (int i = 0; i < kRows * kColumns; i++) {
		stream.writeSint32LE(_slots[i]._item);
		stream.writeSint32LE(_slots[i]._date);
	}
}

void EquipGrid::load(Common::ReadStream &stream) {
	for (int i = 0; i < kRows * kColumns; i++) {
		_slots[i]._item = stream.readSint32LE();
		_slots[i]._date = stream.readSint32LE();
	}
}

// EquipGrid_hasNearlyExpired (433970)
bool EquipGrid::hasNearlyExpired() const {
	for (int i = 0; i < kRows * kColumns; i++) {
		if (_slots[i]._item != -1 && isNearlyExpired(_slots[i]))
			return true;
	}

	return false;
}

// EquipGrid_countLive (4339E0)
int EquipGrid::priceNearlyExpired() const {
	int price = 0;

	for (int i = 0; i < kRows * kColumns; i++) {
		if (_slots[i]._item != -1 && isNearlyExpired(_slots[i]))
			price += _equipment->get(_slots[i]._item)._onceCost;
	}

	return price;
}

// EquipGrid_findFreeSlot (433A80)
void EquipGrid::renewNearlyExpired() {
	for (int i = 0; i < kRows * kColumns; i++) {
		if (_slots[i]._item != -1 && isNearlyExpired(_slots[i]))
			renew(_slots[i], _slots[i]._item);
	}
}

} // End of namespace AniGames

} // End of namespace NGI
