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

#ifndef NGI_ADV_ANIGAMES_MODEL_DEALTABLE_H
#define NGI_ADV_ANIGAMES_MODEL_DEALTABLE_H

#include "common/scummsys.h"

namespace NGI {

namespace AniGames {

class IniFile;

// A deal of the map objects (table 47D6F8 with 64 bytes a record, Deal_find 42E9B0)
struct DealInfo {
	// the costs are read from deals.cod
	int _fromCod;
	// the fields that only the dialogs read
	int _dialog1;
	uint32 _dialog2;
	uint32 _dialog3;
	// the type of the object that the deal needs, -1 for none
	int _object;
	int _id;
	// the flag of the object that the deal sets, the flag of its cells
	uint32 _objectFlag;
	uint32 _cellFlag;
	int _mode;
	const char *_name;
	int _dialog10;
	// the account of the costs, the adviser that speaks of the deal
	int _account;
	int _adviser;

	int _onceCost;
	int _yearCost;
	int _perUnit;
};

class DealTable {
public:
	enum {
		kCount = 32
	};

	DealTable();

	// Deals_loadCod (42EA20)
	void load(const IniFile &deals);

	// Deal_get (42E9A0), Deal_find (42E9B0), Deal_indexOf (42E9F0)
	DealInfo &get(int index) { return _deals[index]; }
	DealInfo *find(int id);
	int indexOf(int id) const;

	// dword_482F44 and dword_482F48: the profit of an ecological village
	int ecoMinProfit() const { return _ecoMin; }
	int ecoMaxProfit() const { return _ecoMax; }

private:
	DealInfo _deals[kCount];
	int _ecoMin = 0;
	int _ecoMax = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
