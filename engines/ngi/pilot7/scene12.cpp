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
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/pilot7/pilot7.h"

namespace NGI {

namespace Pilot7 {

void scene12_drawProgress() {
}

void scene12_loadSettings(Scene *sc, GameVar *var) {
	warning("STUB/untested: scene12_loadSettings");
}

void scene12_initScene(Scene *sc, int entrance) {
	warning("STUB/untested: scene12_initScene");
}

int sceneHandler12(Command *cmd) {
	return 0;
}

int scene12_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI
