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

#include "common/config-manager.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/luntik1/module.h"
#include "ngi/luntik/luntik1/scenes.h"

namespace NGI {

namespace Luntik {

namespace Luntik1 {

namespace {

// The scenes of doSetScene (4021C0): the init function, the handler, the cursor callback and the
// frame hook
// (sceneObjects_render 40A560 for the scenes with objects that draw, else nullsub_2)
const SceneCase kSceneCases[] = {
	{ SC_10, "SC_10", sc10_init, sc10_messageHandler, nullptr, nullptr },
	{ 311, "SC_11", sc11_init, sc11_messageHandler, nullptr, sceneObjects_render },
	{ 312, "SC_12", sc12_init, sc12_messageHandler, nullptr, sceneObjects_render },
	{ SC_20, "SC_20", playroomHub_init, sc20_messageHandler, nullptr, nullptr },
	{ 321, "SC_21", sc21_init, sc21_messageHandler, nullptr, nullptr },
	{ 322, "SC_22", sc22_init, sc22_messageHandler, nullptr, nullptr },
	{ SC_30, "SC_30", playroomHub_init, sc30_messageHandler, nullptr, nullptr },
	{ 331, "SC_31", sc31_init, sc31_messageHandler, nullptr, nullptr },
	{ 332, "SC_32", sc32_init, sc32_messageHandler, nullptr, sceneObjects_render },
	{ SC_40, "SC_40", playroomHub_init, sc40_messageHandler, nullptr, nullptr },
	{ 341, "SC_41", sc41_init, sc41_messageHandler, nullptr, nullptr },
	{ 342, "SC_42", sc42_init, sc42_messageHandler, nullptr, nullptr },
	{ SC_50, "SC_50", playroomHub_init, sc50_messageHandler, nullptr, nullptr },
	{ 351, "SC_51", sc51_init, sc51_messageHandler, nullptr, sceneObjects_render },
	{ 352, "SC_52", sc52_init, sc52_messageHandler, nullptr, sceneObjects_render },
	{ SC_CREDITS, "SC_CREDITS", intro_start, common_returnFalse, cursorCallback_hide, mainmenu_drawBackground }
};

} // End of anonymous namespace

const SceneCase *Module::findSceneCase(int sceneId) const {
	for (uint i = 0; i < ARRAYSIZE(kSceneCases); i++) {
		if (kSceneCases[i]._id == sceneId)
			return &kSceneCases[i];
	}

	return nullptr;
}

// loadGam (401D00): the intro (the credits scene) or the first playroom; --boot-param=N starts in
// the scene N
void Module::startGame(int boot) {
	NGIEngine *e = g_ngi;
	const int scene = boot > 0 ? boot : (e->_flgPlayIntro ? SC_CREDITS : SC_10);
	const int entrance = bootEntrance(boot, e->_flgPlayIntro ? SC_CREDITS : QU_SC10_GAMESTART);

	e->_gameLoader->loadScene(scene);
	e->_gameLoader->setScene(scene, entrance);
}

// game_newGame (401EE0): the first playroom with the entrance of its own scene
void Module::enterNewGame() {
	g_ngi->_gameLoader->loadScene(SC_10);
	g_ngi->_gameLoader->setScene(SC_10, SC_10);
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
