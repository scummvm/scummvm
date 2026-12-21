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

#include "ngi/adv/anigames/model/equipeditor.h"

namespace NGI {

namespace AniGames {

EquipEditor::EquipEditor(const Equipment *equipment, const MathConstants *math, const GameClock *clock, Funds *funds, MapObjects *objects)
	: _equipment(equipment), _math(math), _funds(funds), _objects(objects), _grid(equipment, clock) {
}

// Equip_reset (432800)
void EquipEditor::reset(int objectIndex) {
	_object = _objects->at(objectIndex);
	_grid.copyFrom(*_object->_equip);
	_funds->resetPending();
}

// Equip_apply (432850)
void EquipEditor::apply() {
	_object = nullptr;
	_funds->resetPending();
}

// the code at 432870
void EquipEditor::commit() {
	_object->_equip->copyFrom(_grid);
}

// Equip_efficiency (432880)
double EquipEditor::efficiency() const {
	return _math->curveEfficiency((int)_object->_cells.size()) * _grid.effect() * 5.0;
}

// Equip_poacherEffect (434B20)
double EquipEditor::poacherEffect() const {
	return efficiency() - _object->efficiency();
}

// Equip_canBuy (4347B0)
bool EquipEditor::canBuy(int item, int slot) {
	int base = item;

	if (_equipment->get(item)._row)
		base = _equipment->get(item)._row;

	_all = slot == -1;

	int first = _all ? 0 : slot;
	int last = _all ? _equipment->get(base)._max - 1 : slot;

	for (int column = first; column <= last; column++) {
		const EquipGrid::Slot &place = _grid.slot(base, column);

		if (place._item != -1) {
			if (!_grid.isExpired(place)) {
				_found = true;
				break;
			}
		}

		_found = false;
	}

	_count = 1;
	_chain[0] = base;
	_slot = slot;

	if (_found)
		return _equipment->get(base)._renewable;

	if (_equipment->get(base)._tier) {
		int next = base + 1;

		do {
			_chain[_count++] = next;
		} while (_equipment->get(next++)._tier != 3);
	}

	return true;
}

// Equip_buy (4348F0)
void EquipEditor::buy(int choice) {
	const int base = _chain[0];
	const int first = _all ? 0 : _slot;
	const int last = _all ? _equipment->get(base)._max - 1 : _slot;

	for (int column = first; column <= last; column++) {
		EquipGrid::Slot &place = _grid.slot(base, column);

		if (_found)
			place._item = -1;
		else
			_grid.renew(place, _chain[choice]);
	}

	_grid.recalc();
	_funds->resetPending();

	const int once = _grid.value() - _object->_equip->value();

	if (once <= 0)
		_funds->add(Funds::kPendingYear, -once);
	else
		_funds->add(Funds::kPendingOnce, once);

	const int year = _grid.yearCost() - _object->_equip->yearCost();

	if (year > 0)
		_funds->add(Funds::kPendingUnit, year);
}

} // End of namespace AniGames

} // End of namespace NGI
