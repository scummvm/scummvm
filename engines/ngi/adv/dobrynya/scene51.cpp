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
	PIC_SC51_GUARD_02 = 6165,
	PIC_SC51_GUARD_01 = 6166,
	PIC_SC51_GUARD_03_04 = 6167,
	PIC_SC51_GUARD_05 = 6168,
	PIC_SC51_MOST_01 = 6169,
	PIC_SC51_MOST_02 = 6170,
	ANI_SC51_MAINGUARD = 8357,
	SND_51_035 = 8407,
	// consts end
	// local begin
	// local end
};

const char kVar_Most[] = "\xCC\xEE\xF1\xF2"; // Мост

} // End of anonymous namespace

// scene51_initScene (417820)
void scene51_initScene(Scene *scene) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	sceneObjects().push_back(depthList);

	if (Popovich::logicVar_get(kVar_Most) != 1) {
		Popovich::sound_playById(SND_51_035, 1, 0, -1);
		return;
	}

	PictureObject *picture = scene->findPictureObjectById(PIC_SC51_GUARD_01, 0);

	picture->_flags &= ~4;

	picture = scene->findPictureObjectById(PIC_SC51_GUARD_02, 0);
	picture->_flags &= ~4;

	picture = scene->findPictureObjectById(PIC_SC51_GUARD_03_04, 0);
	picture->_flags &= ~4;

	picture = scene->findPictureObjectById(PIC_SC51_GUARD_05, 0);
	picture->_flags &= ~4;

	scene->findAniObjectById(ANI_SC51_MAINGUARD, -1)->hide();

	picture = scene->findPictureObjectById(PIC_SC51_MOST_01, 0);
	picture->_flags &= ~4;

	picture = scene->findPictureObjectById(PIC_SC51_MOST_02, 0);
	picture->_flags |= 4;
	picture->_z = 50;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);
	Popovich::MctlGrid *grid = static_cast<Popovich::MctlGrid *>(Popovich::MctlCompound_getMotionController(compound, 0));

	// the cells of the bridge that is built: the cells (x, y) are open no more
	static const int kCells[][2] = {
		{ 7, 43 }, { 7, 44 }, { 7, 45 }, { 7, 46 }, { 8, 44 }, { 8, 45 }, { 9, 44 }, { 9, 45 }, { 10, 43 }, { 10, 44 }, { 11, 42 },
		{ 11, 43 }, { 12, 41 }, { 12, 42 }, { 13, 41 }, { 13, 42 }, { 14, 40 }, { 14, 41 }, { 15, 40 }, { 15, 41 }, { 15, 42 }
	};

	for (uint i = 0; i < ARRAYSIZE(kCells); i++)
		grid->setCell(kCells[i][0], kCells[i][1], 0);
}

} // End of namespace Dobrynya

} // End of namespace NGI
