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
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/scenehelp5.h"

namespace NGI {

namespace Popovich {

int g_lastForm = 0; // 47F99C: the form that was selected at the last call of scene62_combineForms

namespace {

enum {
	// consts begin
	MV_AL_TAKE_D_6 = 1104,
	SC_62 = 1489,
	PIC_SC62_BARREL1 = 1504,
	PIC_SC62_BARREL2 = 1505,
	PIC_SC62_TREE = 1506,
	ANI_INV_FORM1 = 1509,
	ANI_INV_FORM2 = 1516,
	ANI_SC62_PILA = 1520,
	ANI_SC62_FORM = 1532,
	ST_SC62_FORM_READY = 1534,
	ANI_INV_FORM = 1559,
	ANI_SC62_CANNONBALL = 1570,
	PIC_SC62_PENEK = 2291
	// consts end
};

PictureObject *s_barrel2; // 47F968
PictureObject *s_barrel1; // 47F96C
PictureObject *s_tree; // 47F970
PictureObject *s_penek; // 47F974
AniObject *s_pila; // 47F978
AniObject *s_form; // 47F97C
AniObject *s_cannonball; // 47F980
int s_barrel2Y; // 47F984: y of the bottom of the picture
int s_barrel1Y; // 47F988
int s_treeY; // 47F98C
int s_penekY; // 47F990
int s_formY; // 47F994: 375
MctlGrid *s_grid; // 47F998

// scene62_isFormActive (41EF30)
bool scene62_isFormActive() {
	return ((s_form->_flags & 4) && s_form->_staticsId == ST_SC62_FORM_READY) || (s_cannonball->_flags & 4);
}

// scene62_updateGrid (41EF60)
void scene62_updateGrid() {
	if (scene62_isFormActive())
		s_grid->fillCells(18, 33, 20, 37, 1);
	else
		s_grid->fillCells(18, 32, 20, 37, 0);
}

// scene62_updatePriorities (41EFA0): the y of the feet plus 100, the z and the movement of Alesha
void scene62_updatePriorities(int y, int z, int movementId) {
	int v;

	if (s_treeY < y || movementId == MV_AL_TAKE_D_6) {
		s_tree->_z = z + 2;
		v = z + 1;
	} else {
		s_tree->_z = z - 1;
		v = z - 2;
	}

	s_pila->_z = v;

	v = z + 1;

	if (s_barrel2Y >= y)
		v = z - 1;

	s_barrel2->_z = v;

	v = z + 1;

	if (s_barrel1Y >= y)
		v = z - 1;

	s_barrel1->_z = v;

	v = z + 1;

	if (s_penekY >= y)
		v = z - 1;

	s_penek->_z = v;

	AniObject *ani = s_form;

	if ((s_form->_flags & 4) && s_form->_staticsId == ST_SC62_FORM_READY) {
		if (s_formY < y) {
			s_form->_z = z + 1;
			return;
		}
	} else {
		ani = s_cannonball;

		if (!(s_cannonball->_flags & 4))
			return;

		if (s_formY < y) {
			s_cannonball->_z = z + 1;
			return;
		}
	}

	ani->_z = z - 1;
}

} // End of anonymous namespace

// scene62_combineForms (41F080): the forms are joined when one is selected after the other
void scene62_combineForms() {
	Inventory2 *inventory = getGameLoaderInventory();

	if ((g_lastForm == ANI_INV_FORM1 && inventory->getSelectedItemId() == ANI_INV_FORM2)
			|| (g_lastForm == ANI_INV_FORM2 && inventory->getSelectedItemId() == ANI_INV_FORM1)) {
		inventory_joinItems(ANI_INV_FORM1, ANI_INV_FORM2, ANI_INV_FORM);
		g_lastForm = 0;
	} else if ((g_lastForm == ANI_INV_FORM1 && inventory->getSelectedItemId() != ANI_INV_FORM2)
			|| (g_lastForm == ANI_INV_FORM2 && inventory->getSelectedItemId() != ANI_INV_FORM1)) {
		g_lastForm = 0;
	}

	if (inventory->getSelectedItemId() == ANI_INV_FORM1)
		g_lastForm = ANI_INV_FORM1;

	if (inventory->getSelectedItemId() == ANI_INV_FORM2)
		g_lastForm = ANI_INV_FORM2;
}

// scene62_handler (41F150)
int scene62_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgUpdate)
		return 0;

	if (g_heroAni) {
		Scene *scene = g_ngi->_currentScene;

		if (g_heroAni->getPos().x < g_ngi->_sceneRect.left + 200)
			scene->_x = -350 - g_ngi->_sceneRect.left + g_heroAni->getPos().x;

		if (g_heroAni->getPos().x > g_ngi->_sceneRect.right - 200)
			scene->_x = 350 - g_ngi->_sceneRect.right + g_heroAni->getPos().x;
	}

	tihon_update(g_tihon);

	Movement *movement = g_alesha->currMovement();
	const int movementId = movement ? movement->_id : 0;

	scene62_updatePriorities(g_alesha->getPos().y + 100, static_cast<int>(g_alesha->_z), movementId);
	scene62_updateGrid();

	if (logicVar_get(kVar_Kovsh) != 1)
		scene62_combineForms();

	glasses_combineInventory();

	return 0;
}

// scene62_initScene (41F260)
void scene62_initScene(Scene *sc) {
	if (!logicVar_get(kVar_Kucha_uglya))
		logicVar_set(kVar_Kucha_uglya, 1);

	g_lastForm = 0;
	s_barrel2 = sc->findPictureObjectById(PIC_SC62_BARREL2, 0);
	s_barrel1 = sc->findPictureObjectById(PIC_SC62_BARREL1, 0);
	s_tree = sc->findPictureObjectById(PIC_SC62_TREE, 0);
	s_penek = sc->findPictureObjectById(PIC_SC62_PENEK, 0);
	s_pila = sc->findAniObjectById(ANI_SC62_PILA, -1);
	s_form = sc->findAniObjectById(ANI_SC62_FORM, -1);
	s_cannonball = sc->findAniObjectById(ANI_SC62_CANNONBALL, -1);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);

	s_grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));
	s_penekY = static_cast<int>(s_penek->_y) + s_penek->getFullSize().y;
	s_treeY = static_cast<int>(s_tree->_y) + s_tree->getFullSize().y;
	s_barrel2Y = static_cast<int>(s_barrel2->_y) + s_barrel2->getFullSize().y;
	s_barrel1Y = static_cast<int>(s_barrel1->_y) + s_barrel1->getFullSize().y;
	g_glassesLastLens = 0;
	s_formY = 375;

	Scene *previous = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, s_grid);
	tihon_loadScenePositions(g_tihon, SC_62);
}

} // End of namespace Popovich

} // End of namespace NGI
