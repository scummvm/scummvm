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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	ANI_INV_LETTER = 374,
	PIC_SC14_TREE = 5372,
	MV_AL_THROW_STICK = 6590,
	ANI_SC14_BOOK = 6641,
	ST_SC_14_WR_SPEAKS = 6679,
	ANI_SC_14_WRITER = 6681,
	ANI_SC_14_CROW = 6693,
	QU_SC14_WRT_IN = 6843
};

// the globals 47ED88 to 47ED94
PictureObject *scene14_pic; // 47ED88
AniObject *scene14_ani; // 47ED8C
AniObject *scene14_clerkAni; // 47ED90
int scene14_idleFrame; // 47ED94

}

// scene14_updateZ (40CE50)
static void scene14_updateZ() {
	if (g_alesha->getPos().y <= 450) {
		scene14_pic->_z = -2;
		scene14_ani->_z = -10;
	} else {
		scene14_pic->_z = 20;
		scene14_ani->_z = 1;
	}

	Movement *mov = g_alesha->currMovement();

	if (mov && mov->_id == MV_AL_THROW_STICK) {
		scene14_pic->_z = 20;
		scene14_ani->_z = 1;
	}
}

// scene14_clerkIdle (40CEC0)
static void scene14_clerkIdle() {
	if (!scene14_clerkAni->currMovement() && scene14_clerkAni->_messageQueueId <= 0) {
		if (scene14_clerkAni->_staticsId) {
			if (!(scene14_clerkAni->_flags & 0x100) && scene14_clerkAni->_staticsId == ST_SC_14_WR_SPEAKS) {
				if (scene14_idleFrame) {
					if (static_cast<uint>(g_ngi->_updateTicks - scene14_idleFrame) > 0xC8) {
						Horse::runQueueCopy(QU_SC14_WRT_IN, 0);
						scene14_idleFrame = 0;
					}
				} else {
					scene14_idleFrame = g_ngi->_updateTicks;
				}
			}
		}
	}

	if ((scene14_clerkAni->_flags & 0x100) || (g_alesha->_flags & 0x100))
		scene14_idleFrame = 0;
}

// scene14_updateBookCells (40CF60)
static void scene14_updateBookCells() {
	Scene *scene = g_ngi->_currentScene;
	MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);
	MctlGrid *grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));

	if (scene->findAniObjectByCopy(ANI_SC14_BOOK, -1)->_flags & 4)
		grid->fillCells(15, 48, 16, 50, 1);
	else
		grid->fillCells(15, 48, 16, 50, 0);
}

// sceneHandler14 (40CFD0)
int sceneHandler14(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate) {
		scene14_updateZ();
		scene14_updateBookCells();
		scene14_clerkIdle();
	}

	return 0;
}

// scene14_initScene (40D000)
void scene14_initScene(Scene *sc) {
	scene14_pic = sc->findPictureObjectById(PIC_SC14_TREE, 0);
	scene14_ani = sc->findAniObjectByCopy(ANI_SC_14_CROW, -1);
	scene14_clerkAni = sc->findAniObjectByCopy(ANI_SC_14_WRITER, -1);
	scene14_idleFrame = 0;

	Texture_toRle(scene14_pic->_picture);

	if ((!logicVar_get(kVar_Pisar) && static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_LETTER)) == 1) || logicVar_get(kVar_Alesha) == 9)
		logicVar_set(kVar_Pisar, 1);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	MotionController *motion = MctlCompound_getMotionController(compound, 1);

	tihon_setMotion(g_tihon, motion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, sc->_sceneId);

	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	if (logicVar_get(kVar_Yarmarka) == 1) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
	}
}

} // End of namespace Popovich

} // End of namespace NGI
