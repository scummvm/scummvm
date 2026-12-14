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

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/debugchannels.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/popovich.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	MSG_SHOW_VIDEO = 2507,
	SC_16 = 5181,
	ANI_SC16_STONE = 5202,
	MV_SC16_STONE = 5203,
	ANI_SC16_COVER = 5205,
	MV_SC16_COVER = 5206,
	QU_SC16_SC17 = 5262,
	ANI_INV_SAPS = 7438
};

// scene16_video_ctor (40DAB0), the destructor (40DAF0): the video modal of the scene, vtable 47062C
class Scene16Video : public ModalVideoPlayer {
public:
	~Scene16Video() override;
};

// the end of the video loads SC_17
Scene16Video::~Scene16Video() {
	g_ngi->_gameLoader->preloadScene(SC_16, QU_SC16_SC17);
}

}

// scene16_checkStoneTaken (40D790)
static void scene16_checkStoneTaken() {
	MessageQueue *queue = g_alesha->getMessageQueue();

	if (!queue)
		return;

	// guard: the original reads the last command of an empty queue
	if (!queue->getCount())
		return;

	Command *cmd = queue->getCommandByIndex(queue->getCount() - 1);

	if (!cmd)
		return;

	if (cmd->_cmd == kCmdObjectInteraction && cmd->_x == ANI_SC16_STONE && cmd->_y == 0)
		g_tihonAni->stopQueue();
}

// sceneHandler16 (40D7F0)
int sceneHandler16(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgUpdate) {
		tihon_update(g_tihon);
		scene16_checkStoneTaken();
		return 0;
	}

	if (cmd->_messageNum != MSG_SHOW_VIDEO)
		return 0;

	stopAllSoundStreams();
	video_clearScreen();

	Scene16Video *video = new Scene16Video();

	video->_parentObj = nullptr;
	g_ngi->_modalObject = video;

	scene_playVideo(video, "movie03.avi");

	return 0;
}

// scene16_initScene (40D8F0)
void scene16_initScene(Scene *sc) {
	if (static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_SAPS)) == 1) {
		sc->findAniObjectByCopy(ANI_SC16_COVER, -1)->show1(265, 313, MV_SC16_COVER, 0);

		MctlGrid *grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(getSc2MctlCompoundBySceneId(sc->_sceneId), 0));

		grid->fillCells(1, 45, 14, 52, 1);
		grid->fillCells(12, 49, 14, 52, 0);
		logicVar_set(kVar_Kamenschik, 3);
	}

	if (logicVar_get(kVar_Kamenschik) == 1) {
		sc->findAniObjectByCopy(ANI_SC16_STONE, -1)->show1(262, 304, MV_SC16_STONE, 0);

		MctlGrid *grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(getSc2MctlCompoundBySceneId(sc->_sceneId), 0));

		grid->fillCells(1, 45, 14, 52, 1);
		grid->fillCells(12, 49, 14, 52, 0);
	}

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
