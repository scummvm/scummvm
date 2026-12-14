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
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// CHero_ctor (465960)
CHero::CHero() {
	for (int i = 0; i < 4; i++)
		_inv[i] = nullptr;

	_categoryBits = 2;
	_collideBits = -103;
}

// CHero_getInvItem (4684E0)
CAwInvItem *CHero::getInvItem(int slot) const {
	if (slot < 0)
		return nullptr;

	return _inv[slot];
}

// CHero_addInvItem (4683F0)
int CHero::addInvItem(const CAwInvItem *item) {
	int slot = 0;

	while (_inv[slot]) {
		if (++slot >= 4)
			return 0;
	}

	_inv[slot] = new CAwInvItem(*item);

	return 1;
}

// CHero_removeInvItem (468500)
int CHero::removeInvItem(int slot) {
	if (slot < 0 || !_inv[slot])
		return 0;

	delete _inv[slot];
	_inv[slot] = nullptr;

	for (int i = slot; i < 3; i++) {
		_inv[i] = _inv[i + 1];
		_inv[i + 1] = nullptr;
	}

	return 1;
}

// CHero_removeInvItemById (468580)
int CHero::removeInvItemById(const CAwInvItem *item) {
	for (int i = 0; i < 4; i++) {
		if (_inv[i] == item) {
			removeInvItem(i);
			return 1;
		}
	}

	return 0;
}

// CHero_cycleInvItem (4685B0)
int CHero::cycleInvItem(int step) {
	_curSlot += step;

	if (_curSlot > 3)
		_curSlot = 0;
	else if (_curSlot < 0)
		_curSlot = 3;

	return _curSlot;
}

int CHero_addInvItem(CHero *hero, CAwInvItem *item) {
	return hero->addInvItem(item);
}

int CHero_cycleInvItem(CHero *hero, int step) {
	return hero->cycleInvItem(step);
}

// CHero_getCurInvItem (4684D0)
CAwInvItem *CHero_getCurInvItem(CHero *hero) {
	return hero->getInvItem(hero->_curSlot);
}

int CHero_removeInvItemById(CHero *hero, CAwInvItem *item) {
	return hero->removeInvItemById(item);
}

CAwInvItem *CHero_getInvItem(CHero *hero, int slot) {
	return hero->getInvItem(slot);
}

int CHero_getCurSlot(CHero *hero) {
	return hero->_curSlot;
}

} // End of namespace Lostpilots

} // End of namespace NGI
