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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/barmalei2000/inventory.h"

namespace NGI {

namespace Barmalei2000 {

// Inventory_ctor (4173B0)
Inventory::Inventory(Game &game) : _game(game) {
	for (int i = 0; i < kItems; i++) {
		_pictures[i] = nullptr;
		_items[i] = -1;
		_states[i] = 0;
	}

	_first = _slide = _slideRest = 0;
	(void)_game;
}

bool Inventory::isHeldPicture(int pictureId) const {
	warning("STUB/untested: Inventory_isHeldPicId");

	return false;
}

PictureObject *Inventory::iconPicture(int pictureId) {
	warning("STUB/untested: Inventory_getIconPicture");

	return nullptr;
}

PictureObject *Inventory::heldPicture(int pictureId) {
	warning("STUB/untested: Inventory_getHeldPicture");

	return nullptr;
}

int Inventory::indexOfHeldPicture(int pictureId) const {
	return -1;
}

int Inventory::iconIdOfHeldPicture(int pictureId) const {
	return 0;
}

int Inventory::countOwned() const {
	return 0;
}

bool Inventory::handleMessage(Message *message) {
	return false;
}

void Inventory::addItem(int item, bool announce) {
	warning("STUB/untested: Inventory_addItem");
}

PictureObject *Inventory::held() const {
	return _held;
}

void Inventory::compactSlots() {
}

void Inventory::dropHeld(bool used) {
}

int Inventory::heldFlag() const {
	return 0;
}

void Inventory::setItemState(int item, int state) {
	if (item >= 0 && item < kItems)
		_states[item] = state;
}

bool Inventory::isArrowOrMarker(int pictureId) const {
	return false;
}

void Inventory::setPage(int page) {
	_page = page;
}

void Inventory::hideAll() {
}

void Inventory::resetPage() {
}

int Inventory::cursor() {
	return Barmalei::kCursorPointer;
}

void Inventory::load(const Common::String &fileName) {
	warning("STUB/untested: Inventory_load %s", fileName.c_str());
}

void Inventory::save(const Common::String &fileName) {
	warning("STUB/untested: Inventory_save %s", fileName.c_str());
}

int Inventory::itemPictureId(int item, int page) const {
	return 0;
}

} // End of namespace Barmalei2000

} // End of namespace NGI
