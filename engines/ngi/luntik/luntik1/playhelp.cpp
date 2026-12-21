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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/luntik1/playhelp.h"

namespace NGI {

namespace Luntik {

namespace Luntik1 {

namespace PlayHelp {

void postMessage(int number) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = number;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

void postMessage(int number, int param) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = number;
	cmd->_parentId = param;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

bool isTalking() {
	Scene *scene = g_ngi->_currentScene;

	// guard: the original reads the dialogs of the scene without a test
	return scene && scene->_dialogs && scene->_dialogs->isTalking(0);
}

void stopTalk() {
	Scene *scene = g_ngi->_currentScene;

	// guard: the original reads the dialogs of the scene without a test
	if (scene && scene->_dialogs)
		scene->_dialogs->stopTalk(0);
}

bool hitCursor(AniObject *ani) {
	// guard: the original tests the picture of the ani without a test of the ani
	if (!ani || (!ani->currMovement() && !ani->currStatics()))
		return false;

	return Popovich::AniObject_hitTestAlpha(ani, g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y);
}

int cRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

AniObject *copyAni(Scene *scene, int aniId) {
	AniObject *source = scene->findAniObjectById(aniId, -1);

	if (!source)
		return nullptr;

	AniObject *copy = new AniObject(source);

	scene->addStaticAni(copy, true);

	return copy;
}

void preloadScene(int sceneId, int entranceId) {
	Popovich::GameLoader_preloadScene(g_ngi->_gameLoader.get(), sceneId, entranceId);
}

} // End of namespace PlayHelp

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
