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

#include "ngi/adv/dobrynya/scenesc.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	// consts begin
	PIC_SC53_VAGON = 6221,
	PIC_SC53_DOOR = 6222,
	PIC_SC53_CRASH_BGR = 6224,
	PIC_SC53_CRASH_OVR = 6225,
	// consts end
	// local begin
	// local end
};

const char kVar_Dvor_usadby[] = "\xC4\xE2\xEE\xF0_\xF3\xF1\xE0\xE4\xFC\xE1\xFB"; // Двор_усадьбы
const char kVar_Dobrynya[] = "\xC4\xEE\xE1\xF0\xFB\xED\xFF"; // Добрыня

} // End of anonymous namespace

// scene53_initScene (417D70)
void scene53_initScene(Scene *scene) {
	if (Popovich::logicVar_get(kVar_Dvor_usadby) == 1) {
		scene->findPictureObjectById(PIC_SC53_DOOR, 0)->_flags &= ~4;
		scene->findPictureObjectById(PIC_SC53_CRASH_OVR, 0)->_flags |= 4;
		scene->findPictureObjectById(PIC_SC53_CRASH_BGR, 0)->_flags |= 4;
		scene->findPictureObjectById(PIC_SC53_VAGON, 0)->_flags |= 4;

		Popovich::logicVar_set(kVar_Dobrynya, 40);
	}

	addElisei(scene);
}

} // End of namespace Dobrynya

} // End of namespace NGI
