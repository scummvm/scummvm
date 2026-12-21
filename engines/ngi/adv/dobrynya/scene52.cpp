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
	MSG_SC52_INCTABLESTATE = 6233,
	MSG_SC52_DECTABLESTATE = 6384,
	// consts end
	// local begin
	// local end
};

const char kVar_Nadpis[] = "\xCD\xE0\xE4\xEF\xE8\xF1\xFC"; // Надпись

} // End of anonymous namespace

// sceneHandler52 (417AE0)
int sceneHandler52(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_SC52_INCTABLESTATE)
		Popovich::logicVar_set(kVar_Nadpis, Popovich::logicVar_get(kVar_Nadpis) + 1);
	else if (cmd->_messageNum == MSG_SC52_DECTABLESTATE)
		Popovich::logicVar_set(kVar_Nadpis, Popovich::logicVar_get(kVar_Nadpis) - 1);

	return 0;
}

// scene52_initScene (417B60)
void scene52_initScene(Scene *scene, const Entrance &entrance) {
	DepthList *depthList = new DepthList();

	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	sceneObjects().push_back(depthList);
}

} // End of namespace Dobrynya

} // End of namespace NGI
