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

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

bool Bar::create(Game &game) {
	warning("STUB/untested: Bar::create");

	return false;
}

void Bar::layoutInventory(Game &game) {
}

void Bar::update(Game &game) {
}

void Bar::setText(Game &game, const Common::String &text, int mode) {
}

void Bar::onClick(Game &game) {
}

void Bar::updateHover(Game &game) {
}

int Bar::addItem(Game &game, const Common::String &item, const Common::String &owner) {
	return -1;
}

void Bar::removeItem(Game &game, const Common::String &item, const Common::String &owner) {
}

void Bar::scrollToItem(Game &game, int item) {
}

void Game::setWaitCursor() {
}

void Game::updateMouse() {
}

void Game::showMenu() {
	_menuActive = 0;
	_menuPending = 0;
	_firstRun = 0;
}

} // End of namespace Newrobinson

} // End of namespace NGI
