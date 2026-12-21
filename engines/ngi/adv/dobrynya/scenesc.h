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

#ifndef NGI_DOBRYNYA_SCENESC_H
#define NGI_DOBRYNYA_SCENESC_H

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/ui.h"

// Helpers of the scene files 41 to 56 (the code that the exe repeats in every init function)

namespace NGI {

namespace Dobrynya {

// rand() of the exe
inline int sceneRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// The companion object of the scenes 41, 45, 46, 53, 54: Elisei with the spots of the scene
inline void addElisei(Scene *scene) {
	Elisei *elisei = new Elisei(1, 0);

	elisei->loadScenePositions(scene->_sceneId);
	elisei->_hurryOffScreen = 1;
	elisei->_anyScreenSpot = 0;

	sceneObjects().push_back(elisei);
}

// A movie of a scene: ModalVideoPlayer_ctor (424510) with the field +12, the movie that the player
// below plays when this one is over (ModalVideoPlayer_dtorBody 4245B0)
class SceneVideo : public ModalVideoPlayer {
public:
	const char *_nextFile = nullptr;

	~SceneVideo() override {
		ModalVideoPlayer *player = dynamic_cast<ModalVideoPlayer *>(_parentObj);

		if (player)
			playVideo(player, _nextFile);
	}
};

// The command that a movie posts when it is over (ModalVideoPlayer_init 424640)
inline Command *createVideoEndCommand(int sceneId, int entranceId) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = kMsgPreloadScene;
	cmd->_parentId = sceneId;
	cmd->_param = entranceId;
	cmd->_excFlags = 2;

	return cmd;
}

} // End of namespace Dobrynya

} // End of namespace NGI

#endif
