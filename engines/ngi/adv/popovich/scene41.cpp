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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of gameobj.h
enum {
	MSG_SHOW_HORSE = 5959,
	TK_SC41_HRS_001 = 6921,
	QU_SC41_HORSE = 7557,
	QU_SC41_LOAD = 7567,
	ANI_SC41_KEY = 5406,
	ANI_SC41_KUVSH = 5404,
	PIC_SC41_HRS_BGR = 7529
};
// end ids

AniObject *g_key; // 47F440
AniObject *g_kuvsh; // 47F444
MctlGrid *g_grid; // 47F448

// scene41_updateKuvshPriority (4176F0)
void scene41_updateKuvshPriority() {
	if (g_tihonAni->getPosY() >= 390)
		g_kuvsh->_z = 5;
	else
		g_kuvsh->_z = 1;
}

// scene41_updateGrid (417720)
void scene41_updateGrid() {
	if (g_kuvsh->_flags & 4)
		g_grid->fillCells(15, 53, 18, 56, 1);
	else
		g_grid->fillCells(15, 53, 18, 56, 0);
}

} // End of anonymous namespace

// GameObject_setName (4176A0): the name at +16
void GameObject_setName(GameObject *object, const Common::String &name) {
	object->_title = name;
}

// scene41_handler (417760)
int scene41_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgUpdate) {
		tihon_update(g_tihon);
		g_tihonAni->_z = 2;
		scene41_updateKuvshPriority();
		scene41_updateGrid();

		return 0;
	}

	if (cmd->_messageNum == MSG_SHOW_HORSE) {
		g_horse = new Horse();
		g_horse->startTalk(-1, TK_SC41_HRS_001, 0);
	}

	return 0;
}

// scene41_initScene (417830)
void scene41_initScene(Scene *sc, const Entrance &entrance) {
	if (entrance._queueId == QU_SC41_HORSE)
		savegame_setEntrance(QU_SC41_LOAD);

	g_key = sc->findAniObjectById(ANI_SC41_KEY, -1);
	g_kuvsh = sc->findAniObjectById(ANI_SC41_KUVSH, -1);

	if (logicVar_get(kVar_Zamok) == 0)
		logicVar_set(kVar_Zamok, 1);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	MotionController *motion = MctlCompound_getMotionController(compound, 1);

	g_grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));
	tihon_setMotion(g_tihon, motion);
	tihon_setCellGrid(g_tihon, g_grid);
	tihon_loadScenePositions(g_tihon, sc->_sceneId);

	Scene *prev = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = prev;

	sc->findPictureObjectById(PIC_SC41_HRS_BGR, 0)->_flags &= ~4;
}

} // End of namespace Popovich

} // End of namespace NGI
