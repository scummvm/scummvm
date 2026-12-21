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
#include "ngi/modal.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/dobrynya/ui.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_25 = 325,
	SC_31 = 331,
	ANI_SC25_GHOST = 781,
	MV_SC25_GHOST_DEF = 782,
	ANI_SC25_CRYPTDOOR = 787,
	MV_SC25_CRDR_CLOSED = 790,
	ANI_SC25_EFFECTS = 794,
	MV_SC25_EFFECT_SMALL = 795,
	ANI_SC25_EREMA = 763,
	PIC_SC25_GRAVE = 804,
	PIC_SC25_TREE = 803,
	SND_25_003 = 7240,
	MSG_SHOW_VIDEO = 508,
	MSG_ACHTUNG = 807
};

// the logic variable Звонок (bell) and its state Дверь_открывается (the door opens)
const char kVarZvonok[] = "\xC7\xE2\xEE\xED\xEE\xEA";
const char kStateDverOtkryvaetsya[] = "\xC4\xE2\xE5\xF0\xFC_\xEE\xF2\xEA\xF0\xFB\xE2\xE0\xE5\xF2\xF1\xFF";

// the effects animation of the scene (494BC8)
AniObject *g_sc25Effects = nullptr;

}

// scene25_initScene (40DB80)
void scene25_initScene(Scene *scene) {
	// guard: the original starts the movements of the animations without a test
	AniObject *ghost = scene->findAniObjectByCopy(ANI_SC25_GHOST, -1);

	if (ghost)
		ghost->startAnimEx(MV_SC25_GHOST_DEF, 0, -1, -1);

	g_sc25Effects = scene->findAniObjectByCopy(ANI_SC25_EFFECTS, -1);

	if (g_sc25Effects && (g_sc25Effects->_flags & 4)) {
		g_sc25Effects->startAnimEx(MV_SC25_EFFECT_SMALL, 0, -1, -1);
		Popovich::sound_playById(SND_25_003, 1, 0, -1);
	}

	DepthList *depthList = new DepthList();

	depthList->add(scene->findPictureObjectById(PIC_SC25_GRAVE, 0), false, 435);
	depthList->add(scene->findPictureObjectById(PIC_SC25_TREE, 0), false, 450);
	depthList->add(scene->findAniObjectByCopy(ANI_SC25_EREMA, -1), false, 440);
	depthList->add(g_dobAni, true, -1);

	sceneObjects().push_back(depthList);

	Elisei *elisei = new Elisei(2, 1);

	elisei->loadScenePositions(scene->_sceneId);
	elisei->_hurryOffScreen = 1;
	elisei->_anyScreenSpot = 0;

	sceneObjects().push_back(elisei);

	if (logicVar_isState(kVarZvonok, kStateDverOtkryvaetsya)) {
		AniObject *door = scene->findAniObjectByCopy(ANI_SC25_CRYPTDOOR, -1);

		if (door)
			door->show1(220, 280, MV_SC25_CRDR_CLOSED, 0);
	}
}

// sceneHandler25 (40D990)
int sceneHandler25(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == kMsgUpdate) {
		if (g_heroAni) {
			const Common::Rect &rc = g_ngi->_sceneRect;
			Common::Point pos = g_heroAni->getPos();

			// the position of a hero with the flag 0x400 is that of the perspective grid
			if (g_heroAni->_flags & 0x400)
				pos = perspectiveGrid_unprojectToInt(static_cast<uint16>(g_heroAni->_id), pos.x, pos.y);

			if (pos.x < rc.left + 200)
				g_ngi->_currentScene->_x = pos.x - rc.left - 300;

			if (pos.x > rc.right - 200)
				g_ngi->_currentScene->_x = pos.x - rc.right + 300;
		}

		return 1;
	}

	if (cmd->_messageNum != MSG_SHOW_VIDEO) {
		// guard: the original stops the animation without a test
		if (cmd->_messageNum == MSG_ACHTUNG && g_sc25Effects)
			g_sc25Effects->stopMovementClearAnimEx();

		return 0;
	}

	ModalVideoPlayer *player = new ModalVideoPlayer();

	player->_parentObj = nullptr;

	Command *end = new Command();

	end->_cmd = kCmdMessage;
	end->_messageNum = kMsgPreloadScene;
	end->_parentId = SC_25;
	end->_param = SC_31;
	end->_excFlags = 2;

	player->_endCommand = end;

	playVideo(player, "movie03.avi");

	g_ngi->_modalObject = player;

	return 0;
}

} // End of namespace Dobrynya

} // End of namespace NGI
