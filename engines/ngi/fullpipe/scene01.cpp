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
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/scenecontrollers.h"
#include "ngi/guimanager.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/help.h"
#include "ngi/fullpipe/inventorycontroller.h"
#include "ngi/fullpipe/tutorialmanager.h"
#include "ngi/input.h"
#include "ngi/inventory.h"

#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"


namespace NGI {

void scene01_fixEntrance() {
	GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES")->getSubVarByName("SAVEGAME");
	if (var->getSubVarAsInt("Entrance") == TrubaLeft)
		var->setSubVarAsInt("Entrance", TrubaRight);
}

void scene01_initObjects(Scene *sc, int entrance, bool eggUncracked) {
	g_vars->scene01_picSc01Osk = sc->findPictureObjectById(PIC_SC1_OSK, 0);
	g_vars->scene01_picSc01Osk->_flags &= 0xFFFB;

	g_vars->scene01_picSc01Osk2 = sc->findPictureObjectById(PIC_SC1_OSK2, 0);
	g_vars->scene01_picSc01Osk2->_flags &= 0xFFFB;

	if (eggUncracked || g_ngi->isAndroidFullPipe()) {
		PictureObject *pic = sc->findPictureObjectById(PIC_SC1_KUCHKA, 0);
		if (pic) {
			if (eggUncracked)
				pic->_flags &= ~4;
			else
				pic->_flags |= 4;
		}
	}

	if (entrance != TrubaLeft) {
		AniObject *bootAnim = sc->findAniObjectById(ANI_BOOT_1, -1);
		if (bootAnim)
			bootAnim->_flags &= ~0x04;
	}
}

void scene01_initScene(Scene *sc, int entrance) {
	scene01_initObjects(sc, entrance, g_ngi->getStateId(sO_EggCracker) == g_ngi->getStateValue(sO_EggCracker, sO_DidNotCrackEgg));
	if (g_ngi->isAndroidFullPipe()) {
		uint32 buttonId;
		if (g_ngi->_gameProject->_objectIds.findId("ST_LBN_2N", buttonId))
			g_ngi->lift_setButton(sO_Level2, buttonId);
		// CSc01Controller::OnShow (the scene is marked as visited by the common scene setup afterwards)
		g_ngi->_help->setChapter(1);
		g_ngi->_chapterManager->setActiveChapter(1);
		if (!g_ngi->_taskManager->isSceneVisited(sc->_sceneId)) {
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_1", true);
			g_ngi->_taskManager->activateTask("FIND_BOOT_SC4");
		}
	} else {
		g_ngi->lift_setButton(sO_Level2, ST_LBN_2N);
	}
}

int sceneHandler01(Command *cmd) {
	int res = 0;

	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (g_ngi->isAndroidFullPipe() && !cmd->_messageName.empty()) {
		// a named message goes to the scene on top of the stack (CMessageQueue::ExecuteCmdMsg)
		if (g_ngi->getCurrentScene() != g_ngi->_currentScene)
			return 0;
		if (cmd->_messageName == "MSG_ENABLE_BHV_SOUND") {
			if (g_ngi->_currentScene->_behaviorController)
				g_ngi->_currentScene->_behaviorController->enableAllMusic();
			return 0;
		}
		if (cmd->_messageName == "MSG_DISABLE_EXIT_MANAGER") {
			// CSc01Controller::OnMessage: the helper of the inventory, the exits of the scene are hidden, the skip button shows
			static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->setHelperVisible(true);
			for (uint i = 0; i < g_ngi->_exitManager->getNumExits(); i++) {
				Exit *exit = g_ngi->_exitManager->getExitNum(i);
				if (exit->getSceneId() == g_ngi->_currentScene->_sceneId)
					exit->setState(0);
			}
			if (GuiElement *skip = g_ngi->_inventory->_guiManager->getElement("BTN_SKIP"))
				skip->showAndActivate();
			return 0;
		}
		if (cmd->_messageName == "MSG_DEACT_OBJ_SC1") {
			const InventoryItem *blackEgg = g_ngi->_inventory->getItemByName("ANI_INV_EGGBLACK");
			const InventoryItem *coinEgg = g_ngi->_inventory->getItemByName("ANI_INV_EGGCOIN");
			if (blackEgg && coinEgg && !blackEgg->_counter && !coinEgg->_counter)
				g_ngi->_taskManager->deactivateTask("GET_OBJECT_SC1");
			return 0;
		}
		if (!cmd->_messageNum) {
			warning("STUB: %s", cmd->_messageName.c_str());
			return 0;
		}
	}

	if (cmd->_messageNum > MSG_SC1_SHOWOSK) {
		if (cmd->_messageNum == MSG_SC1_UTRUBACLICK)
			handleObjectInteraction(g_ngi->_aniMan, g_ngi->_currentScene->findPictureObjectById(PIC_SC1_LADDER, 0), 0);

		return 0;
	}

	if (cmd->_messageNum == MSG_SC1_SHOWOSK) {
		g_vars->scene01_picSc01Osk->_flags |= 4;

		g_vars->scene01_picSc01Osk->_z = 20;
		g_vars->scene01_picSc01Osk2->_z = 21;

		return 0;
	}

	if (cmd->_messageNum != kMsgUpdate) {
		if (cmd->_messageNum == MSG_SC1_SHOWOSK2) {
			g_vars->scene01_picSc01Osk2->_flags |= 4;
			g_vars->scene01_picSc01Osk2->_z = 20;
			g_vars->scene01_picSc01Osk->_z = 21;

			return 0;
		}

		return 0;
	}

	if (g_ngi->isAndroidFullPipe())
		return 0; // Scene::update drives timed behavior and audio.

	if (g_ngi->_aniMan2) {
		if (g_ngi->_aniMan2->_x < g_ngi->_sceneRect.left + 200) {
			g_ngi->_currentScene->_x = g_ngi->_aniMan2->_x - g_ngi->_sceneRect.left - 300;
		}

		if (g_ngi->_aniMan2->_x > g_ngi->_sceneRect.right - 200)
			g_ngi->_currentScene->_x = g_ngi->_aniMan2->_x - g_ngi->_sceneRect.right + 300;

		res = 1;
	}
	g_ngi->_behaviorManager->update();

	g_ngi->startSceneTrack();

	return res;
}

} // End of namespace NGI
