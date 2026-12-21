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
	QU_SC46_SC47 = 6109,
	QU_SC46_TALK = 8424,
	// consts end
	// local begin
	// local end
};

} // End of anonymous namespace

// scene46_initScene (416170)
void scene46_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	sceneObjects().push_back(depthList);

	addElisei(scene);

	if (entrance._queueId == QU_SC46_SC47) {
		MessageQueue *queue = scene->findMessageQueue(QU_SC46_SC47);

		if (queue) {
			Command *cmd = new Command();

			cmd->_cmd = kCmdQueue;
			cmd->_wait = 1;
			cmd->_messageNum = QU_SC46_TALK;
			queue->addCommandToEnd(cmd);
		}
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
