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
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Dobrynya {

enum {
	SC_MAINMENU = 370,
	SC_DBGMENU = 371
};

// dbgMenu_ctor (420710): the buttons have the id of their picture as the message
DbgMenu::DbgMenu() {
	static const int kScenes[] = {
		301, 302, 303, 304, 305, 306, 307, 308, 309, 310,
		315, 316, 317, 318, 319, 320, 328, 329, 330,
		338, 339, 340, 348, 349, 350,
		357, 358, 359, 360, 366, 367, 368, 369, 374, 375, 376
	};

	_scene = Popovich::GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), SC_DBGMENU);

	for (uint i = 0; i < ARRAYSIZE(kScenes); i++)
		addWidget(new Popovich::UiButton(_scene, kScenes[i], kScenes[i]));
}

// dbgMenu_handleMessage (4212F0): a button picks the scene, the mouse and the keys do nothing
bool DbgMenu::handleMessage(Command *cmd) {
	if (UiScreen::handleMessage(cmd))
		return true;

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
	case kMsgLButtonUp:
	case kMsgMouseMove:
	case kMsgKeyDown:
	case kMsgKeyUp:
	case kMsgRButtonDown2004:
	case 108:
		return false;
	default:
		break;
	}

	// guard: the original reads the current scene without a test
	if (g_ngi->_currentScene && g_ngi->_currentScene->_sceneId == SC_MAINMENU)
		g_ngi->_currentScene = nullptr;

	delete _parentObj;
	_parentObj = nullptr;

	Popovich::GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_DBGMENU, cmd->_messageNum);
	_result = cmd->_messageNum;

	return false;
}

} // End of namespace Dobrynya

} // End of namespace NGI
