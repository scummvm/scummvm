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
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

int g_glassesLastLens; // 47F9D0 (word)

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_65 = 1662,
	SC_INV = 1065,
	ANI_INV_APPLE = 1610,
	ANI_INV_GLASSES = 1656,
	ANI_INV_GREENGLASS = 1719,
	ANI_INV_REDGLASS = 1683,
	ANI_INV_GLASSES_RED = 1722,
	ANI_INV_GLASSES_GREEN = 1725,
	ANI_INV_GLASSES_BOTH = 1728,
	ANI_SC65_APPLE = 1684,
	MV_SC65_APPLE = 1685,
	PIC_SC65_APPLE1 = 1665,
	PIC_SC65_3APPLES = 1673,
	PIC_SC65_BOOK = 1664,
	QU_SC65_GLASSES = 1671,
	QU_SC65_GLASSES_BOTH = 1736,
	QU_SC65_GLASSES_RED = 1737,
	QU_SC65_GLASSES_GREEN = 1738,
	QU_SC65_TIH_READ = 1740,
	QU_SC65_ENTER_FR_SC64 = 1710,
	QU_SC65_ENTER_FR_SC64_DIALOG = 2522,
	ST_AL_SW = 341,
	ST_AL_NW = 337,
	ST_TIH_NE = 1137,
	MSG_SHOW_MINISCREEN = 608,
	MSG_TIHON_READ = 2367,
	MSG_SC65_STOPMUSIC = 10063,
	MSG_SC65_STARTMUSIC = 10064,
	MSG_TIHON_OUT = 1264,
	CURSOR_HAND = 312
};

// The states of the variable of the apple garden (windows-1251)
const char kState_Ne_zahodil_v_sad[] = "\xCD\xE5 \xE7\xE0\xF5\xEE\xE4\xE8\xEB \xE2 \xF1\xE0\xE4"; // Не заходил в сад
const char kState_Zahodil_v_sad[] = "\xC7\xE0\xF5\xEE\xE4\xE8\xEB \xE2 \xF1\xE0\xE4"; // Заходил в сад
const char kState_Videl_yabloki[] = "\xC2\xE8\xE4\xE5\xEB \xFF\xE1\xEB\xEE\xEA\xE8"; // Видел яблоки

// word_470970: the lenses that are put on Alesha
const int16 kGlasses[4] = { ANI_INV_GLASSES, ANI_INV_GLASSES_RED, ANI_INV_GLASSES_GREEN, ANI_INV_GLASSES_BOTH };

PictureObject *g_apples[8]; // 47F9E0: the picture of the three apples and the 7 from PIC_SC65_APPLE1 on
PictureObject *g_book; // 47FA00: PIC_SC65_BOOK
AniObject *g_apple; // 47FA04: ANI_SC65_APPLE
MctlGrid *g_grid; // 47F9D8
MotionController *g_motion; // 47F9DC
int g_selectedGlasses; // 47FA08 (word): the lens of the inventory that is selected, 0 for none

// Scene_runQueueByIdWithAni (404000)
bool runQueueById(int queueId, int flags) {
	return Horse::runQueueCopy(queueId, flags);
}

// the command that clears the flag 0x100 of Alesha (Command_ctor 42FF50, kind 34)
Command *makeClearFlagCommand() {
	Command *cmd = new Command(static_cast<uint16>(g_alesha->_id), kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	cmd->_z = 256;
	cmd->_messageNum = 0;
	return cmd;
}

// scene65_sendTihonToSpot (41FD60)
void scene65_sendTihonToSpot() {
	g_motion->startMove(g_tihonAni, 980, 342, 1, ST_TIH_NE);
	tihon_clearPositions(g_tihon);
}

// scene65_tihonRead (41FDA0)
void scene65_tihonRead() {
	if (g_tihonAni->getPosX() > 960) {
		g_alesha->_flags |= 0x80;
		runQueueById(QU_SC65_TIH_READ, 0);
		return;
	}

	g_alesha->setFlags(g_alesha->_flags & 0xFEFF);
	g_tihonAni->setFlags(g_tihonAni->_flags & 0xFEFF);

	MessageQueue *queue = g_motion->startMove(g_tihonAni, 980, 342, 1, ST_TIH_NE);

	if (queue) {
		Command *cmd = new Command();

		cmd->_cmd = kCmdQueue;
		cmd->_messageNum = QU_SC65_TIH_READ;
		cmd->_wait = 1;
		queue->addCommandToEnd(cmd);
		queue->setFlags(queue->getFlags() | 1);
	}

	tihon_clearPositions(g_tihon);
	logicVar_set(kVar_Tihon, 12);

	queue = g_grid->startMove(g_alesha, SC_INV, 370, 1, ST_AL_NW);

	if (queue) {
		Command *cmd = new Command();

		cmd->_cmd = kCmdSetFlags;
		cmd->_parentId = static_cast<uint16>(g_alesha->_id);
		cmd->_messageNum = 128;
		cmd->_param = static_cast<uint16>(g_alesha->_copyId);
		cmd->_excFlags = 2;
		cmd->_wait = 1;
		queue->addCommandToEnd(cmd);
		queue->setFlags(queue->getFlags() | 1);
	}
}

// scene65_putGlasses (41FF80)
void scene65_putGlasses() {
	if (!scene65_isGlassesClickOnAlesha())
		return;

	MessageQueue *queue = g_grid->startMove(g_alesha, 330, 450, 1, ST_AL_SW);

	g_alesha->setFlags(g_alesha->_flags | 0x100);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;

	switch (static_cast<int16>(g_selectedGlasses)) {
	case ANI_INV_GLASSES:
		cmd->_messageNum = QU_SC65_GLASSES;
		break;
	case ANI_INV_GLASSES_RED:
		cmd->_messageNum = QU_SC65_GLASSES_RED;
		break;
	case ANI_INV_GLASSES_GREEN:
		cmd->_messageNum = QU_SC65_GLASSES_GREEN;
		break;
	case ANI_INV_GLASSES_BOTH:
		cmd->_messageNum = QU_SC65_GLASSES_BOTH;

		if (logicVar_get(kVar_Vedma) == 3)
			logicVar_set(kVar_Vedma, 2);

		break;
	default:
		break;
	}

	cmd->_excFlags |= 2;
	cmd->_wait = 1;
	queue->addCommandToEnd(cmd);
	queue->addCommandToEnd(makeClearFlagCommand());
	queue->setFlags(queue->getFlags() | 1);
}

// scene65_updateSelectedGlasses (420200)
void scene65_updateSelectedGlasses() {
	for (uint i = 0; i < ARRAYSIZE(kGlasses); i++) {
		if (kGlasses[i] == static_cast<int16>(g_ngi->_inventory2->getSelectedItemId())) {
			g_selectedGlasses = kGlasses[i];
			return;
		}

		g_selectedGlasses = 0;
	}
}

} // End of anonymous namespace

// scene65_isGlassesClickOnAlesha (420190)
bool scene65_isGlassesClickOnAlesha() {
	if (!static_cast<uint16>(g_selectedGlasses))
		return false;

	Scene *scene = g_ngi->_currentScene;

	if (scene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY) != g_alesha)
		return false;

	// guard: the scene may have no dialog controller
	if (scene->_popovichDialogs && scene->_popovichDialogs->isTalking(0))
		return false;

	return g_alesha->_messageQueueId <= 0;
}

// glasses_combineInventory (420250)
void glasses_combineInventory() {
	const int selected = static_cast<uint16>(g_ngi->_inventory2->getSelectedItemId());
	const int lastLens = static_cast<uint16>(g_glassesLastLens);

	if (selected == ANI_INV_GLASSES) {
		if (lastLens == ANI_INV_REDGLASS)
			inventory_joinItems(ANI_INV_GLASSES, ANI_INV_REDGLASS, ANI_INV_GLASSES_RED);
		else if (lastLens == ANI_INV_GREENGLASS)
			inventory_joinItems(ANI_INV_GLASSES, ANI_INV_GREENGLASS, ANI_INV_GLASSES_GREEN);
	} else if (selected == ANI_INV_GLASSES_RED) {
		if (lastLens == ANI_INV_GREENGLASS)
			inventory_joinItems(ANI_INV_GLASSES_RED, ANI_INV_GREENGLASS, ANI_INV_GLASSES_BOTH);
	} else if (selected == ANI_INV_GLASSES_GREEN) {
		if (lastLens == ANI_INV_REDGLASS)
			inventory_joinItems(ANI_INV_GLASSES_GREEN, ANI_INV_REDGLASS, ANI_INV_GLASSES_BOTH);
	}

	const int now = static_cast<uint16>(g_ngi->_inventory2->getSelectedItemId());

	if (now == ANI_INV_REDGLASS)
		g_glassesLastLens = (g_glassesLastLens & ~0xFFFF) | ANI_INV_REDGLASS;
	else if (now == ANI_INV_GREENGLASS)
		g_glassesLastLens = (g_glassesLastLens & ~0xFFFF) | ANI_INV_GREENGLASS;
	else
		g_glassesLastLens = g_glassesLastLens & ~0xFFFF;
}

// scene65_updateCursor (420320)
int scene65_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (scene65_isGlassesClickOnAlesha()) {
		*cursor = CURSOR_HAND;
		return 1;
	}

	return 0;
}

// scene65_initScene (4204F0): the entrance gets the queue that runs when the scene is entered
void scene65_initScene(Scene *sc, const Entrance &entrance) {
	g_apples[0] = sc->findPictureObjectById(PIC_SC65_3APPLES, 0);
	g_apples[0]->_flags &= ~4;

	// the pictures from the first one with PIC_SC65_APPLE1 on, the search starts at the second picture
	uint first = 1;

	while (first < sc->_pictureObjects.size() && static_cast<uint16>(sc->_pictureObjects[first]->_id) != PIC_SC65_APPLE1)
		first++;

	for (uint i = 0; i < 7 && first + i < sc->_pictureObjects.size(); i++) {
		PictureObject *picture = sc->_pictureObjects[first + i];

		picture->_flags &= ~4;
		g_apples[1 + i] = picture;
	}

	g_book = sc->findPictureObjectById(PIC_SC65_BOOK, 0);
	g_apple = sc->findAniObjectById(ANI_SC65_APPLE, -1);
	g_apple->hide();

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);

	g_motion = MctlCompound_getMotionController(compound, 1);
	g_grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));

	Scene *saved = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	g_motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = saved;

	g_glassesLastLens = g_glassesLastLens & ~0xFFFF;
	g_selectedGlasses = g_selectedGlasses & ~0xFFFF;

	const int book = logicVar_get(kVar_Kniga);

	if (!book)
		logicVar_set(kVar_Kniga, 1);
	else if (book == 2)
		logicVar_set(kVar_Tihon, 4);
	else if (book == 3)
		logicVar_set(kVar_Tihon, 12);

	Entrance &enter = const_cast<Entrance &>(entrance);

	if (static_cast<uint>(logicVar_get(kVar_Vedma)) <= 1 || logicVar_get(kVar_Yablonevyj_sad) ||
			logicVar_get(kVar_Alesha_i_Yabloki) == logicVar_getState(kVar_Alesha_i_Yabloki, kState_Videl_yabloki))
		enter._queueId = QU_SC65_ENTER_FR_SC64;
	else
		enter._queueId = QU_SC65_ENTER_FR_SC64_DIALOG;

	tihon_setMotion(g_tihon, g_motion);
	tihon_setCellGrid(g_tihon, g_grid);
	tihon_loadScenePositions(g_tihon, SC_65);

	if (logicVar_get(kVar_Alesha_i_Yabloki) == logicVar_getState(kVar_Alesha_i_Yabloki, kState_Ne_zahodil_v_sad))
		logicVar_set(kVar_Alesha_i_Yabloki, logicVar_getState(kVar_Alesha_i_Yabloki, kState_Zahodil_v_sad));

	if (logicVar_get(kVar_Alesha_i_Yabloki) == logicVar_getState(kVar_Alesha_i_Yabloki, kState_Videl_yabloki)) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
	}
}

// scene65_handler (420340)
int scene65_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_TIHON_OUT:
		scene65_sendTihonToSpot();
		return 0;
	case kMsgLButtonDown:
		scene65_putGlasses();
		return 0;
	case kMsgUpdate: {
		if (!g_heroAni)
			return 0;

		Scene *scene = g_ngi->_currentScene;

		if (g_heroAni->getPos().x < g_ngi->_sceneRect.left + 200)
			scene->_x = -300 - g_ngi->_sceneRect.left + g_heroAni->getPos().x;

		if (g_heroAni->getPos().x > g_ngi->_sceneRect.right - 200)
			scene->_x = 300 - g_ngi->_sceneRect.right + g_heroAni->getPos().x;

		glasses_combineInventory();
		scene65_updateSelectedGlasses();
		tihon_update(g_tihon);
		return 0;
	}
	case MSG_SHOW_MINISCREEN:
		for (uint i = 0; i < ARRAYSIZE(g_apples); i++)
			g_apples[i]->_flags |= 4;

		if (!static_cast<uint16>(g_ngi->_inventory2->getCountItemsWithId(ANI_INV_APPLE)) && logicVar_get(kVar_Stol) != 2)
			g_apple->show1(571, 228, MV_SC65_APPLE, 0);

		return 0;
	case MSG_TIHON_READ:
		scene65_tihonRead();
		return 0;
	case MSG_SC65_STOPMUSIC:
		stopAllSoundStreams();
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		return 0;
	case MSG_SC65_STARTMUSIC:
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
		return 0;
	default:
		return 0;
	}
}

} // End of namespace Popovich

} // End of namespace NGI
