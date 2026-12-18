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

void Character::draw(Game &game) {
	if (!_draw._pending || !_visible)
		return;

	if (_draw._ngb)
		game.scene()._ctx->putNgbWithShadow(*_draw._ngb);

	_draw._ngb.reset();
	_draw._pending = false;
}

void Character::update(Game &game) {
}

void Character::stop() {
}

void Character::unload() {
}

bool Character::playScript(Game &game, const Common::String &name, int approach) {
	return false;
}

void Character::endScript(Game &game) {
}

bool Character::walkTo(Game &game, int x, int y) {
	return false;
}

void Game::runStatement(const Common::String &keyword, const Common::String &args, const char *owner) {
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
