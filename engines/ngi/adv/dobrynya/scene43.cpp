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
	ANI_SC43_MAINFROG = 5951,
	MV_SC43_MAINFROG_TALK = 5952,
	ANI_SC43_FROGS = 5963,
	SND_43_074 = 8325,
	// consts end
	// local begin
	// local end
};

const char kVar_Zhabe_boloto[] = "\xC6\xE0\xE1\xFC\xE5_\xE1\xEE\xEB\xEE\xF2\xEE"; // Жабье_болото

} // End of anonymous namespace

// scene43_initScene (415240)
void scene43_initScene(Scene *scene) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	sceneObjects().push_back(depthList);

	if (Popovich::logicVar_get(kVar_Zhabe_boloto) == 1) {
		scene->findAniObjectById(ANI_SC43_MAINFROG, -1)->show1(453, 384, MV_SC43_MAINFROG_TALK, 0);
		scene->findAniObjectById(ANI_SC43_FROGS, -1)->hide();

		Popovich::logicVar_set(kVar_Zhabe_boloto, 0);
	}

	if (scene->findAniObjectById(ANI_SC43_FROGS, -1)->_flags & 4)
		Popovich::sound_playById(SND_43_074, 1, 0, -1);
}

} // End of namespace Dobrynya

} // End of namespace NGI
