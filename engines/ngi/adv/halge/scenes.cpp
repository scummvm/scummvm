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

#include "ngi/adv/halge/game.h"
#include "ngi/adv/halge/mainroom.h"
#include "ngi/adv/halge/scenes.h"

namespace NGI {

namespace Halge {

// the table of the stages: the code of every scene registers its init here
void Game::registerScenes() {
	registerScene0001(*this);
	registerScene0046(*this);
	registerScene0055(*this);
	registerScene0108(*this);
	registerScene0164(*this);
	registerScene0179(*this);
	registerScene0381(*this);
	registerScene0123(*this);
	registerScene0202(*this);
	registerScene0266(*this);
	registerScene0286(*this);
	registerScene0326(*this);
	registerScene0337(*this);
	registerScene0345(*this);
	registerScene0427(*this);
	registerScene0529(*this);
	registerScene0565(*this);
	registerScene0659(*this);
	registerScene0699(*this);
	registerScene0700(*this);
	registerScene0701(*this);
	registerScene0702(*this);
	registerScene0809(*this);
}

// MainRoom_ctor (4183A0): the state of the main rooms goes back to the start
void Game::resetMainRoom() {
	if (_mainRoom)
		_mainRoom->reset();
	else
		_mainRoom.reset(new MainRoom(*this));
}

} // End of namespace Halge

} // End of namespace NGI
