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
#include "ngi/adv/anigames/model/dealtable.h"

namespace NGI {

namespace AniGames {

static const DealInfo kDealInfos[DealTable::kCount] = {
	{ 0, 1, 1, 0x100, -1, 1, 0x4000, 32, 2, "poa", 71, 2, 0, 0, 0, 0 },
	{ 0, 1, 1, 0x200, -1, 2, 0, 0, 0, "edu", 73, 3, 0, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 3, 0x100000, 0, -1, "edu_lec", 0, 0, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 4, 0x200000, 0, -1, "edu_sch", 0, 0, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 5, 0x400000, 0, -1, "edu_smi", 0, 0, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 6, 0x800000, 0, -1, "edu_sep", 0, 0, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 7, 0x1000000, 0, -1, "edu_scr", 0, 0, -1, 0, 0, 0 },
	{ 0, 1, 1, 0x400, -1, 8, 0, 0, 0, "emp", 75, 3, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 9, 0x2000000, 0, -1, "emp_agr", 0, 0, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 10, 0x4000000, 0, -1, "emp_frs", 0, 0, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 11, 0x8000000, 0, -1, "emp_eco", 0, 0, -1, 0, 0, 0 },
	{ 0, 0, 1, 0x800, -1, 12, 0, 0, -1, "prk", 93, 0, -1, 0, 0, 0 },
	{ 1, 1, 0, 0, -1, 13, 0, 0, -1, "prk_rst", 0, 3, -1, 0, 0, 0 },
	{ 1, 1, 0, 0x800, -1, 14, 0, 0, 0, "prk_grt", 0, 3, 0, 0, 0, 0 },
	{ 1, 1, 0, 0, -1, 15, 0, 0, 0, "evi", 0, 4, -1, 0, 0, 0 },
	{ 1, 1, 0, 0, -1, 16, 0, 0, 0, "rcl", 0, 4, -1, 0, 0, 0 },
	{ 1, 1, 1, 0x1000, 9, 18, 0x8000, 64, 2, "fod_soy", 83, 6, 2, 0, 0, 0 },
	{ 1, 1, 1, 0x2000, 10, 19, 0x10000, 128, 2, "fod_sol", 81, 6, 2, 0, 0, 0 },
	{ 1, 1, 1, 0x4000, 12, 20, 0x20000, 0x100, 2, "fod_roe", 77, 6, 2, 0, 0, 0 },
	{ 1, 1, 1, 0x8000, 11, 21, 0x40000, 0x200, 2, "fod_mus", 79, 6, 2, 0, 0, 0 },
	{ 1, 1, 1, 0x10000, -1, 23, 0, 0, -1, "fir_tea", 97, 5, 3, 0, 0, 0 },
	{ 1, 1, 1, 0x20000, 5, 24, 0x80000, 0x400, 2, "fir_prp", 87, 5, 3, 0, 0, 0 },
	{ 1, 1, 1, 0x40000, 6, 25, 0x100000, 0x800, 2, "fir_brk", 89, 5, 3, 0, 0, 0 },
	{ 1, 1, 1, 0x80000, -1, 26, 0, 0, -1, "gen", 91, 6, -1, 0, 0, 0 },
	{ 1, 1, 1, 0x100000, -1, 27, 0x200000, 0x1000, 2, "rei", 99, 6, 1, 0, 0, 0 },
	{ 0, 1, 1, 0x200000, -1, 28, 0, 0, 1, "rsv", 103, 2, -1, 0, 0, 0 },
	{ 1, 0, 1, 0x400000, -1, 29, 0, 0, -1, "vac", 101, 0, -1, 0, 0, 0 },
	{ 1, 0, 0, 0, -1, 30, 0, 0, -1, "win", 0, 0, -1, 0, 0, 0 },
	{ 1, 0, 1, 0x800000, -1, 31, 0, 0, 0, "eco", 0, 1, -1, 0, 0, 0 },
	{ 0, 0, 0, 0, -1, 32, 0, 0, -1, "mem_prv", 0, 1, -1, 0, 0, 0 },
	{ 0, 0, 0, 0, -1, 33, 0, 0, -1, "mem_crp", 0, 1, -1, 0, 0, 0 },
	{ 0, 0, 0, 0, -1, 34, 0, 0, -1, "fnd", 0, 1, -1, 0, 0, 0 }
};

DealTable::DealTable() {
	for (int i = 0; i < kCount; i++)
		_deals[i] = kDealInfos[i];
}

// Deals_loadCod (42EA20)
void DealTable::load(const IniFile &deals) {
	for (int i = 0; i < kCount; i++) {
		DealInfo &deal = _deals[i];

		deal._onceCost = deal._fromCod ? deals.getInt(deal._name, "once_cost") : 0;
		deal._yearCost = deal._fromCod ? deals.getInt(deal._name, "year_cost") : 0;
		deal._perUnit = deal._fromCod ? deals.getInt(deal._name, "per_unit") : 0;
	}

	_ecoMin = deals.getInt("eco", "min_profit");
	_ecoMax = deals.getInt("eco", "max_profit");
}

// Deal_find (42E9B0)
DealInfo *DealTable::find(int id) {
	const int index = indexOf(id);

	return index < 0 ? nullptr : &_deals[index];
}

// Deal_indexOf (42E9F0)
int DealTable::indexOf(int id) const {
	for (int i = 0; i < kCount; i++) {
		if (_deals[i]._id == id)
			return i;
	}

	return -1;
}

} // End of namespace AniGames

} // End of namespace NGI
