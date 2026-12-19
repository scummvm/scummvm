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
#include "ngi/adv/barmalei2000/scenes.h"

namespace NGI {

namespace Barmalei2000 {

// the code of every stage registers itself: one line for each scene file
void Game::registerScenes() {
	registerScene1673(*this);
	registerScene0106(*this);
	registerScene0568(*this);
	registerScene0135(*this);
	registerScene0183(*this);
	registerScene2860(*this);
	registerScene3180(*this);
	registerScene0842(*this);
	registerScene2835(*this);
	registerScene2917(*this);
	registerScene3229(*this);
	registerScene4747(*this);
	registerScene3403(*this);
	registerScene2962(*this);
	registerScene3331(*this);
	registerScene2950(*this);
	registerScene3418(*this);
	registerScene2937(*this);
	registerScene3404(*this);
	registerScene3330(*this);
	registerScene3104(*this);
	registerScene3105(*this);
	registerScene2805(*this);
	registerScene3106(*this);
	registerScene2886(*this);
	registerScene2887(*this);
	registerScene3242(*this);
	registerScene3290(*this);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
