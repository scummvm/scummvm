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
#include "ngi/dialogcontroller.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/luntik/dialogs.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/settings.h"
#include "ngi/luntik/luntik1/p2common.h"

namespace NGI {

namespace Luntik {

namespace Luntik1 {

void postGameMessage(int message, int word, int param) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = message;
	cmd->_parentId = word;
	cmd->_param = param;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

void forwardToObjects(Command *cmd) {
	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);
}

int gameRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

bool sceneIsTalking() {
	Scene *scene = g_ngi->_currentScene;

	return scene && scene->_dialogs && scene->_dialogs->isTalking(0);
}

void levelOpenAlbum(LevelObject *level) {
	if (level->isLevelDone())
		return;

	g_levelFlags |= 1u << level->_levelIndex;
	g_ngi->_modalObject = new AlbumDialog(level->_levelIndex);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
