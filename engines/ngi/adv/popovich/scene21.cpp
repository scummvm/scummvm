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
#include "ngi/adv/popovich/popovich.h"

namespace NGI {

namespace Popovich {

void scene21_initScene(Scene *sc, const Entrance &entrance) {
	warning("STUB/untested: scene21_initScene");
}

int sceneHandler21(Command *cmd) {
	return 0;
}

int scene21_cursorCallback(int *cursor, int objectId, CObject *arg3) {
	return 0;
}

void scene21_flickerLights() {
}

} // End of namespace Popovich

} // End of namespace NGI
