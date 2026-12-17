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
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/luntik/dialogs.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/module.h"

namespace NGI {

namespace Luntik {

bool Module::doSetScene(const Entrance &entrance) {
	return Luntik::doSetScene(entrance);
}

bool Module::loadGameData(int scene) {
	return Luntik::load(scene);
}

void Module::restartGame() {
	Luntik::game_newGame();
}

void Module::restartFromLoop() {
	Luntik::game_newGame();
}

void Module::freeGameLoader() {
	Luntik::GameLoader_freeMem();
}

void Module::updateCursorCommon() {
	Luntik::updateCursorCommon();
}

void Module::closeModalObject() {
	Luntik::modalClosed();
}

// the scroll step of the engine is the global 485328
void Module::updateScrollSpeed() {
	_vm->_scrollSpeed = Dobrynya::g_scrollSpeed;
}

} // End of namespace Luntik

} // End of namespace NGI
